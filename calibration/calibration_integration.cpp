#include "calibration_system.hpp"
#include "modules/bed_leveling_calibration.hpp"
#include "modules/extruder_calibration.hpp"
#include "storage/calibration_storage.hpp"
#include "optimization/ml_optimizer.hpp"
#include "ui/calibration_gui.hpp"
#include "integration/system_integration.hpp"
#include "templates/calibration_templates.hpp"

#include <iostream>
#include <memory>

namespace turbo_snail::calibration {

// Initialize the calibration system with all modules
bool initialize_calibration_system() {
    auto& manager = CalibrationManager::instance();

    // Register calibration modules
    auto bed_leveling = std::make_unique<BedLevelingCalibration>();
    auto extruder = std::make_unique<ExtruderCalibration>();

    manager.register_module(std::move(bed_leveling));
    manager.register_module(std::move(extruder));

    // Register wizards
    auto bed_wizard = std::make_unique<BedLevelingWizard>();
    auto extruder_wizard = std::make_unique<ExtruderWizard>();

    manager.register_wizard(std::move(bed_wizard));
    manager.register_wizard(std::move(extruder_wizard));

    // Set up storage
    auto storage = std::make_unique<FileCalibrationStorage>("calibration_data");
    manager.set_storage(std::move(storage));

    // Set up optimizer
    auto optimizer = std::make_unique<MLCalibrationOptimizer>();
    manager.set_optimizer(std::move(optimizer));

    return true;
}

// Factory function implementations
std::unique_ptr<ICalibrationModule> create_calibration_module(CalibrationType type) {
    switch (type) {
        case CalibrationType::BED_LEVELING:
            return std::make_unique<BedLevelingCalibration>();
        case CalibrationType::EXTRUDER:
            return std::make_unique<ExtruderCalibration>();
        default:
            return nullptr;
    }
}

std::unique_ptr<ICalibrationWizard> create_calibration_wizard(CalibrationType type) {
    switch (type) {
        case CalibrationType::BED_LEVELING:
            return std::make_unique<BedLevelingWizard>();
        case CalibrationType::EXTRUDER:
            return std::make_unique<ExtruderWizard>();
        default:
            return nullptr;
    }
}

std::unique_ptr<ICalibrationStorage> create_calibration_storage() {
    return std::make_unique<FileCalibrationStorage>("calibration_data");
}

std::unique_ptr<ICalibrationOptimizer> create_calibration_optimizer() {
    return std::make_unique<MLCalibrationOptimizer>();
}

// Integration manager implementation
namespace integration {

CalibrationSystemIntegration::CalibrationSystemIntegration() : initialized_(false), auto_calibration_enabled_(false) {
    calibration_manager_ = std::make_unique<CalibrationManager>();
}

CalibrationSystemIntegration::~CalibrationSystemIntegration() {
    shutdown();
}

bool CalibrationSystemIntegration::initialize() {
    if (initialized_) {
        return true;
    }

    try {
        // Initialize core systems
        if (!initialize_core_systems()) {
            return false;
        }

        // Register all modules
        if (!register_all_calibration_modules()) {
            return false;
        }

        if (!register_all_wizards()) {
            return false;
        }

        // Initialize subsystems
        if (!initialize_storage_system()) {
            return false;
        }

        if (!initialize_optimization_system()) {
            return false;
        }

        if (!initialize_gui_system()) {
            return false;
        }

        initialized_ = true;
        return true;

    } catch (const std::exception& e) {
        std::cerr << "Failed to initialize calibration system: " << e.what() << std::endl;
        return false;
    }
}

bool CalibrationSystemIntegration::shutdown() {
    if (!initialized_) {
        return true;
    }

    try {
        // Stop auto-calibration thread
        auto_calibration_enabled_ = false;
        if (auto_calibration_thread_ && auto_calibration_thread_->joinable()) {
            auto_calibration_thread_->join();
        }

        // Shutdown GUI
        if (gui_system_) {
            gui_system_->shutdown();
        }

        // Disconnect from printer
        disconnect_from_printer();

        // Clear active workflows
        active_workflows_.clear();
        completed_workflows_.clear();
        active_wizards_.clear();

        initialized_ = false;
        return true;

    } catch (const std::exception& e) {
        std::cerr << "Error during shutdown: " << e.what() << std::endl;
        return false;
    }
}

bool CalibrationSystemIntegration::is_initialized() const {
    return initialized_;
}

bool CalibrationSystemIntegration::register_all_calibration_modules() {
    // Register bed leveling module
    auto bed_leveling = std::make_unique<BedLevelingCalibration>();
    calibration_manager_->register_module(std::move(bed_leveling));

    // Register extruder module
    auto extruder = std::make_unique<ExtruderCalibration>();
    calibration_manager_->register_module(std::move(extruder));

    // Additional modules would be registered here
    // Temperature calibration, vibration calibration, etc.

    return true;
}

bool CalibrationSystemIntegration::register_all_wizards() {
    // Register bed leveling wizard
    auto bed_wizard = std::make_unique<BedLevelingWizard>();
    calibration_manager_->register_wizard(std::move(bed_wizard));

    // Register extruder wizard
    auto extruder_wizard = std::make_unique<ExtruderWizard>();
    calibration_manager_->register_wizard(std::move(extruder_wizard));

    return true;
}

bool CalibrationSystemIntegration::register_storage_system() {
    try {
        storage_system_ = std::make_unique<FileCalibrationStorage>(settings_.storage_directory);
        calibration_manager_->set_storage(std::move(storage_system_));
        return true;
    } catch (const std::exception& e) {
        std::cerr << "Failed to initialize storage system: " << e.what() << std::endl;
        return false;
    }
}

bool CalibrationSystemIntegration::register_optimization_system() {
    if (settings_.enable_ml_optimization) {
        try {
            optimizer_ = std::make_unique<MLCalibrationOptimizer>();
            calibration_manager_->set_optimizer(std::move(optimizer_));
            return true;
        } catch (const std::exception& e) {
            std::cerr << "Failed to initialize ML optimizer: " << e.what() << std::endl;
            // Fall back to simple optimizer
            optimizer_ = std::make_unique<SimpleCalibrationOptimizer>();
            calibration_manager_->set_optimizer(std::move(optimizer_));
            return true;
        }
    }
    return true;
}

bool CalibrationSystemIntegration::register_gui_system() {
    try {
        gui_system_ = ui::CalibrationGUIFactory::create_gui(settings_.gui_type);
        if (gui_system_) {
            return gui_system_->initialize();
        }
        return false;
    } catch (const std::exception& e) {
        std::cerr << "Failed to initialize GUI system: " << e.what() << std::endl;
        return false;
    }
}

bool CalibrationSystemIntegration::connect_to_printer(const std::string& printer_id) {
    if (printer_id.empty()) {
        return false;
    }

    try {
        // Connect through printer connection manager
        bool connected = calibration_manager_->connect_to_printer(printer_id);
        if (connected) {
            connected_printer_id_ = printer_id;
            return true;
        }
        return false;
    } catch (const std::exception& e) {
        std::cerr << "Failed to connect to printer: " << e.what() << std::endl;
        return false;
    }
}

void CalibrationSystemIntegration::disconnect_from_printer() {
    if (!connected_printer_id_.empty()) {
        calibration_manager_->disconnect_from_printer(connected_printer_id_);
        connected_printer_id_.clear();
    }
}

bool CalibrationSystemIntegration::is_printer_connected() const {
    return !connected_printer_id_.empty();
}

printer::PrinterInfo CalibrationSystemIntegration::get_connected_printer_info() const {
    return calibration_manager_->get_connected_printer_info();
}

std::string CalibrationSystemIntegration::start_calibration_workflow(
    CalibrationType type, const std::map<std::string, std::string>& parameters) {

    if (!is_printer_connected()) {
        std::cerr << "No printer connected for calibration" << std::endl;
        return "";
    }

    // Create calibration parameters
    CalibrationParams params;
    params.type = type;
    params.printer_id = connected_printer_id_;
    params.name = calibration_type_to_string(type) + " calibration";
    params.description = "Automated calibration workflow";

    // Apply user parameters
    for (const auto& [key, value] : parameters) {
        params.settings[key] = value;
    }

    // Apply printer profile settings
    if (!current_printer_profile_.name.empty()) {
        params.settings["printer_model"] = current_printer_profile_.model;
        params.settings["manufacturer"] = current_printer_profile_.manufacturer;
    }

    // Apply material profile settings
    if (!current_material_profile_.name.empty()) {
        params.settings["material_type"] = current_material_profile_.material_type;
        params.settings["filament_diameter"] = std::to_string(current_material_profile_.filament_diameter);
    }

    // Start calibration
    std::string workflow_id = calibration_manager_->start_calibration(
        params,
        [this](int progress, const std::string& description) {
            handle_calibration_progress(progress, description);
        },
        [this](CalibrationStatus status, const std::string& message) {
            handle_calibration_status(status, message);
        },
        [this](const CalibrationResult& result) {
            handle_calibration_result(result);
        },
        [this](const std::string& error_code, const std::string& error_message) {
            handle_calibration_error(error_code, error_message);
        });

    if (!workflow_id.empty()) {
        // Create workflow instance
        WorkflowInstance workflow;
        workflow.id = workflow_id;
        workflow.type = type;
        workflow.status = CalibrationStatus::PREPARING;
        workflow.start_time = std::chrono::system_clock::now();
        workflow.parameters = parameters;

        active_workflows_[workflow_id] = workflow;
    }

    return workflow_id;
}

bool CalibrationSystemIntegration::pause_calibration_workflow(const std::string& workflow_id) {
    auto it = active_workflows_.find(workflow_id);
    if (it != active_workflows_.end()) {
        bool success = calibration_manager_->pause_calibration(workflow_id);
        if (success) {
            it->second.status = CalibrationStatus::PAUSED;
        }
        return success;
    }
    return false;
}

bool CalibrationSystemIntegration::resume_calibration_workflow(const std::string& workflow_id) {
    auto it = active_workflows_.find(workflow_id);
    if (it != active_workflows_.end()) {
        bool success = calibration_manager_->resume_calibration(workflow_id);
        if (success) {
            it->second.status = CalibrationStatus::RUNNING;
        }
        return success;
    }
    return false;
}

bool CalibrationSystemIntegration::cancel_calibration_workflow(const std::string& workflow_id) {
    auto it = active_workflows_.find(workflow_id);
    if (it != active_workflows_.end()) {
        bool success = calibration_manager_->cancel_calibration(workflow_id);
        if (success) {
            it->second.status = CalibrationStatus::CANCELLED;
            it->second.end_time = std::chrono::system_clock::now();
        }
        return success;
    }
    return false;
}

CalibrationStatus CalibrationSystemIntegration::get_workflow_status(const std::string& workflow_id) const {
    return calibration_manager_->get_calibration_status(workflow_id);
}

int CalibrationSystemIntegration::get_workflow_progress(const std::string& workflow_id) const {
    return calibration_manager_->get_calibration_progress(workflow_id);
}

std::string CalibrationSystemIntegration::get_workflow_description(const std::string& workflow_id) const {
    return calibration_manager_->get_calibration_current_step(workflow_id);
}

CalibrationResult CalibrationSystemIntegration::get_workflow_result(const std::string& workflow_id) const {
    auto it = completed_workflows_.find(workflow_id);
    if (it != completed_workflows_.end()) {
        return it->second.result;
    }

    auto active_it = active_workflows_.find(workflow_id);
    if (active_it != active_workflows_.end()) {
        return calibration_manager_->get_calibration_result(workflow_id);
    }

    return CalibrationResult{};
}

std::vector<CalibrationResult> CalibrationSystemIntegration::get_all_results() const {
    return calibration_manager_->get_historical_results();
}

std::vector<CalibrationResult> CalibrationSystemIntegration::get_results_by_type(CalibrationType type) const {
    if (storage_system_) {
        return storage_system_->get_results_by_type(type);
    }
    return {};
}

bool CalibrationSystemIntegration::apply_calibration_to_config(const CalibrationResult& result, config::PrintConfig& config) {
    switch (result.type) {
        case CalibrationType::BED_LEVELING:
            return sync_bed_leveling_settings(result, config);
        case CalibrationType::EXTRUDER:
            return sync_extruder_settings(result, config);
        case CalibrationType::TEMPERATURE:
            return sync_temperature_settings(result, config);
        case CalibrationType::MOTION_SYSTEM:
            return sync_motion_settings(result, config);
        default:
            return false;
    }
}

bool CalibrationSystemIntegration::launch_gui(const std::string& gui_type) {
    if (gui_system_) {
        gui_system_->shutdown();
    }

    try {
        gui_system_ = ui::CalibrationGUIFactory::create_gui(gui_type);
        if (gui_system_ && gui_system_->initialize()) {
            // Set up callbacks
            gui_system_->set_calibration_start_callback(
                [this](const CalibrationParameters& params) {
                    start_calibration_workflow(params.type, params.settings);
                });

            gui_system_->set_calibration_control_callback(
                [this](const std::string& workflow_id, const std::string& action) {
                    if (action == "pause") {
                        pause_calibration_workflow(workflow_id);
                    } else if (action == "resume") {
                        resume_calibration_workflow(workflow_id);
                    } else if (action == "cancel") {
                        cancel_calibration_workflow(workflow_id);
                    }
                });

            return true;
        }
    } catch (const std::exception& e) {
        std::cerr << "Failed to launch GUI: " << e.what() << std::endl;
    }

    return false;
}

// Private implementation methods continue...
void CalibrationSystemIntegration::handle_calibration_progress(int progress, const std::string& description) {
    if (gui_system_) {
        // Update GUI with progress (implementation depends on current workflow)
        // This is a simplified version
        for (const auto& [id, workflow] : active_workflows_) {
            gui_system_->update_calibration_status(id, workflow.status, progress, description);
        }
    }
}

void CalibrationSystemIntegration::handle_calibration_status(CalibrationStatus status, const std::string& message) {
    if (gui_system_) {
        for (const auto& [id, workflow] : active_workflows_) {
            gui_system_->update_calibration_status(id, status, workflow.progress, message);
        }
    }
}

void CalibrationSystemIntegration::handle_calibration_result(const CalibrationResult& result) {
    // Move workflow from active to completed
    auto it = active_workflows_.find(result.calibration_id);
    if (it != active_workflows_.end()) {
        WorkflowInstance workflow = std::move(it->second);
        workflow.result = result;
        workflow.end_time = std::chrono::system_clock::now();
        workflow.status = CalibrationStatus::COMPLETED;

        completed_workflows_[result.calibration_id] = std::move(workflow);
        active_workflows_.erase(it);
    }

    if (gui_system_) {
        gui_system_->update_calibration_result(result);
    }

    // Apply calibration to current print config
    apply_calibration_to_config(result, current_print_config_);
}

void CalibrationSystemIntegration::handle_calibration_error(const std::string& error_code, const std::string& error_message) {
    if (gui_system_) {
        gui_system_->show_error_dialog("Calibration Error", error_message);
    }

    // Find and update the failed workflow
    for (auto& [id, workflow] : active_workflows_) {
        if (workflow.status == CalibrationStatus::FAILED) {
            workflow.end_time = std::chrono::system_clock::now();
            break;
        }
    }
}

bool CalibrationSystemIntegration::sync_bed_leveling_settings(const CalibrationResult& result, config::PrintConfig& config) {
    if (result.settings.count("bed_leveling_enabled")) {
        // Apply bed leveling settings
        if (result.settings.at("bed_leveling_enabled") == "true") {
            config.enable_support_generation = true; // Example setting
        }
    }
    return true;
}

bool CalibrationSystemIntegration::sync_extruder_settings(const CalibrationResult& result, config::PrintConfig& config) {
    if (result.settings.count("extrusion_multiplier")) {
        try {
            double multiplier = std::stod(result.settings.at("extrusion_multiplier"));
            // Apply extrusion multiplier to relevant settings
            config.line_width *= multiplier;
            config.extrusion_width = config.line_width;
        } catch (const std::exception&) {
            return false;
        }
    }
    return true;
}

bool CalibrationSystemIntegration::sync_temperature_settings(const CalibrationResult& result, config::PrintConfig& config) {
    if (result.settings.count("optimal_temperature")) {
        try {
            double temp = std::stod(result.settings.at("optimal_temperature"));
            config.nozzle_temperature = temp;
        } catch (const std::exception&) {
            return false;
        }
    }
    return true;
}

bool CalibrationSystemIntegration::sync_motion_settings(const CalibrationResult& result, config::PrintConfig& config) {
    if (result.settings.count("max_acceleration")) {
        try {
            double accel = std::stod(result.settings.at("max_acceleration"));
            config.max_acceleration = accel;
        } catch (const std::exception&) {
            return false;
        }
    }
    return true;
}

// Factory function
std::unique_ptr<CalibrationSystemIntegration> create_calibration_system_integration() {
    return std::make_unique<CalibrationSystemIntegration>();
}

} // namespace integration

} // namespace turbo_snail::calibration