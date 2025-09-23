#include "calibration_system.hpp"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <random>
#include <algorithm>
#include <cmath>
#include <filesystem>

#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace turbo_snail::calibration {

// Utility function implementations
std::string calibration_type_to_string(CalibrationType type) {
    switch (type) {
        case CalibrationType::BED_LEVELING: return "bed_leveling";
        case CalibrationType::EXTRUDER: return "extruder";
        case CalibrationType::TEMPERATURE: return "temperature";
        case CalibrationType::LINEAR_ADVANCE: return "linear_advance";
        case CalibrationType::VIBRATION: return "vibration";
        case CalibrationType::GEOMETRY: return "geometry";
        case CalibrationType::MULTI_MATERIAL: return "multi_material";
        case CalibrationType::MOTION_SYSTEM: return "motion_system";
        case CalibrationType::NOZZLE_OFFSET: return "nozzle_offset";
        case CalibrationType::COMPLETE_SYSTEM: return "complete_system";
        default: return "unknown";
    }
}

CalibrationType string_to_calibration_type(const std::string& str) {
    if (str == "bed_leveling") return CalibrationType::BED_LEVELING;
    if (str == "extruder") return CalibrationType::EXTRUDER;
    if (str == "temperature") return CalibrationType::TEMPERATURE;
    if (str == "linear_advance") return CalibrationType::LINEAR_ADVANCE;
    if (str == "vibration") return CalibrationType::VIBRATION;
    if (str == "geometry") return CalibrationType::GEOMETRY;
    if (str == "multi_material") return CalibrationType::MULTI_MATERIAL;
    if (str == "motion_system") return CalibrationType::MOTION_SYSTEM;
    if (str == "nozzle_offset") return CalibrationType::NOZZLE_OFFSET;
    if (str == "complete_system") return CalibrationType::COMPLETE_SYSTEM;
    return CalibrationType::COMPLETE_SYSTEM;
}

std::string calibration_status_to_string(CalibrationStatus status) {
    switch (status) {
        case CalibrationStatus::NOT_STARTED: return "not_started";
        case CalibrationStatus::PREPARING: return "preparing";
        case CalibrationStatus::RUNNING: return "running";
        case CalibrationStatus::PAUSED: return "paused";
        case CalibrationStatus::COMPLETED: return "completed";
        case CalibrationStatus::FAILED: return "failed";
        case CalibrationStatus::CANCELLED: return "cancelled";
        case CalibrationStatus::VALIDATING: return "validating";
        default: return "unknown";
    }
}

CalibrationStatus string_to_calibration_status(const std::string& str) {
    if (str == "not_started") return CalibrationStatus::NOT_STARTED;
    if (str == "preparing") return CalibrationStatus::PREPARING;
    if (str == "running") return CalibrationStatus::RUNNING;
    if (str == "paused") return CalibrationStatus::PAUSED;
    if (str == "completed") return CalibrationStatus::COMPLETED;
    if (str == "failed") return CalibrationStatus::FAILED;
    if (str == "cancelled") return CalibrationStatus::CANCELLED;
    if (str == "validating") return CalibrationStatus::VALIDATING;
    return CalibrationStatus::NOT_STARTED;
}

std::string calibration_quality_to_string(CalibrationQuality quality) {
    switch (quality) {
        case CalibrationQuality::EXCELLENT: return "excellent";
        case CalibrationQuality::GOOD: return "good";
        case CalibrationQuality::ACCEPTABLE: return "acceptable";
        case CalibrationQuality::POOR: return "poor";
        case CalibrationQuality::FAILED: return "failed";
        default: return "unknown";
    }
}

CalibrationQuality string_to_calibration_quality(const std::string& str) {
    if (str == "excellent") return CalibrationQuality::EXCELLENT;
    if (str == "good") return CalibrationQuality::GOOD;
    if (str == "acceptable") return CalibrationQuality::ACCEPTABLE;
    if (str == "poor") return CalibrationQuality::POOR;
    if (str == "failed") return CalibrationQuality::FAILED;
    return CalibrationQuality::FAILED;
}

// Validation helpers
bool validate_temperature_range(double temperature, double min_temp, double max_temp) {
    return temperature >= min_temp && temperature <= max_temp;
}

bool validate_movement_parameters(double speed, double acceleration, const printer::PrinterCapabilities& caps) {
    // Basic validation - can be enhanced with specific printer limits
    return speed > 0 && speed <= 200.0 && acceleration > 0 && acceleration <= 10000.0;
}

bool validate_safety_limits(const CalibrationParameters::SafetyLimits& limits, const printer::PrinterCapabilities& caps) {
    if (limits.max_temperature > caps.max_nozzle_temp) return false;
    if (limits.max_temperature > caps.max_bed_temp + 200) return false;

    if (limits.max_print_area_x > caps.max_build_volume_x) return false;
    if (limits.max_print_area_y > caps.max_build_volume_y) return false;
    if (limits.max_print_area_z > caps.max_build_volume_z) return false;

    return true;
}

// Calibration Manager implementation
CalibrationManager& CalibrationManager::instance() {
    static CalibrationManager instance;
    return instance;
}

bool CalibrationManager::register_module(std::unique_ptr<ICalibrationModule> module) {
    if (!module) return false;

    std::lock_guard<std::mutex> lock(modules_mutex_);
    CalibrationType type = module->get_type();
    modules_[type] = std::move(module);
    return true;
}

bool CalibrationManager::unregister_module(CalibrationType type) {
    std::lock_guard<std::mutex> lock(modules_mutex_);
    auto it = modules_.find(type);
    if (it != modules_.end()) {
        modules_.erase(it);
        return true;
    }
    return false;
}

std::vector<CalibrationType> CalibrationManager::get_available_modules() const {
    std::lock_guard<std::mutex> lock(modules_mutex_);
    std::vector<CalibrationType> types;
    for (const auto& [type, module] : modules_) {
        types.push_back(type);
    }
    return types;
}

std::shared_ptr<ICalibrationModule> CalibrationManager::get_module(CalibrationType type) const {
    std::lock_guard<std::mutex> lock(modules_mutex_);
    auto it = modules_.find(type);
    if (it != modules_.end()) {
        return it->second;
    }
    return nullptr;
}

std::string CalibrationManager::start_calibration(const CalibrationParameters& params,
                                                 CalibrationProgressCallback progress,
                                                 CalibrationStatusCallback status,
                                                 CalibrationResultCallback result,
                                                 CalibrationErrorCallback error) {

    // Validate parameters
    if (!validate_calibration_prerequisites(params)) {
        if (error) {
            error("INVALID_PARAMETERS", "Calibration parameters do not meet prerequisites");
        }
        return "";
    }

    // Get module
    auto module = get_module(params.type);
    if (!module) {
        if (error) {
            error("MODULE_NOT_FOUND", "Calibration module not found for type: " + calibration_type_to_string(params.type));
        }
        return "";
    }

    // Validate printer compatibility
    if (connected_printer_info_.model.empty()) {
        if (error) {
            error("NO_PRINTER_CONNECTED", "No printer connected for calibration");
        }
        return "";
    }

    printer::PrinterCapabilities caps;
    if (!module->can_calibrate(caps)) {
        if (error) {
            error("PRINTER_INCOMPATIBLE", "Printer does not support this calibration type");
        }
        return "";
    }

    // Generate calibration ID and register
    std::string calibration_id = generate_calibration_id();
    {
        std::lock_guard<std::mutex> lock(active_calibrations_mutex_);
        ActiveCalibration active_cal;
        active_cal.id = calibration_id;
        active_cal.type = params.type;
        active_cal.module = module;
        active_cal.status = CalibrationStatus::PREPARING;
        active_cal.progress = 0;
        active_cal.start_time = std::chrono::system_clock::now();
        active_calibrations_[calibration_id] = active_cal;
    }

    // Start calibration
    bool success = module->start_calibration(params, progress, status,
        [this, calibration_id, result](const CalibrationResult& cal_result) {
            // Handle result completion
            {
                std::lock_guard<std::mutex> lock(active_calibrations_mutex_);
                auto it = active_calibrations_.find(calibration_id);
                if (it != active_calibrations_.end()) {
                    it->second.status = CalibrationStatus::COMPLETED;
                    it->second.progress = 100;
                }
            }

            // Save to storage if available
            if (storage_) {
                storage_->save_result(cal_result);
            }

            if (result) {
                result(cal_result);
            }
        },
        [this, calibration_id, error](const std::string& error_code, const std::string& error_message) {
            // Handle error
            {
                std::lock_guard<std::mutex> lock(active_calibrations_mutex_);
                auto it = active_calibrations_.find(calibration_id);
                if (it != active_calibrations_.end()) {
                    it->second.status = CalibrationStatus::FAILED;
                }
            }

            if (error) {
                error(error_code, error_message);
            }
        });

    if (!success) {
        std::lock_guard<std::mutex> lock(active_calibrations_mutex_);
        active_calibrations_.erase(calibration_id);
        return "";
    }

    {
        std::lock_guard<std::mutex> lock(active_calibrations_mutex_);
        auto it = active_calibrations_.find(calibration_id);
        if (it != active_calibrations_.end()) {
            it->second.status = CalibrationStatus::RUNNING;
        }
    }

    return calibration_id;
}

bool CalibrationManager::pause_calibration(const std::string& calibration_id) {
    std::lock_guard<std::mutex> lock(active_calibrations_mutex_);
    auto it = active_calibrations_.find(calibration_id);
    if (it != active_calibrations_.end()) {
        return it->second.module->pause_calibration();
    }
    return false;
}

bool CalibrationManager::resume_calibration(const std::string& calibration_id) {
    std::lock_guard<std::mutex> lock(active_calibrations_mutex_);
    auto it = active_calibrations_.find(calibration_id);
    if (it != active_calibrations_.end()) {
        return it->second.module->resume_calibration();
    }
    return false;
}

bool CalibrationManager::cancel_calibration(const std::string& calibration_id) {
    std::lock_guard<std::mutex> lock(active_calibrations_mutex_);
    auto it = active_calibrations_.find(calibration_id);
    if (it != active_calibrations_.end()) {
        bool success = it->second.module->cancel_calibration();
        if (success) {
            it->second.status = CalibrationStatus::CANCELLED;
        }
        return success;
    }
    return false;
}

CalibrationStatus CalibrationManager::get_calibration_status(const std::string& calibration_id) const {
    std::lock_guard<std::mutex> lock(active_calibrations_mutex_);
    auto it = active_calibrations_.find(calibration_id);
    if (it != active_calibrations_.end()) {
        return it->second.module->get_status();
    }
    return CalibrationStatus::NOT_STARTED;
}

int CalibrationManager::get_calibration_progress(const std::string& calibration_id) const {
    std::lock_guard<std::mutex> lock(active_calibrations_mutex_);
    auto it = active_calibrations_.find(calibration_id);
    if (it != active_calibrations_.end()) {
        return it->second.module->get_progress();
    }
    return 0;
}

std::string CalibrationManager::get_calibration_current_step(const std::string& calibration_id) const {
    std::lock_guard<std::mutex> lock(active_calibrations_mutex_);
    auto it = active_calibrations_.find(calibration_id);
    if (it != active_calibrations_.end()) {
        return it->second.module->get_current_step();
    }
    return "";
}

CalibrationResult CalibrationManager::get_calibration_result(const std::string& calibration_id) const {
    std::lock_guard<std::mutex> lock(active_calibrations_mutex_);
    auto it = active_calibrations_.find(calibration_id);
    if (it != active_calibrations_.end()) {
        return it->second.module->get_result();
    }
    return CalibrationResult{};
}

std::vector<std::string> CalibrationManager::get_active_calibrations() const {
    std::lock_guard<std::mutex> lock(active_calibrations_mutex_);
    std::vector<std::string> ids;
    for (const auto& [id, cal] : active_calibrations_) {
        if (cal.status == CalibrationStatus::RUNNING || cal.status == CalibrationStatus::PAUSED) {
            ids.push_back(id);
        }
    }
    return ids;
}

bool CalibrationManager::register_wizard(std::unique_ptr<ICalibrationWizard> wizard) {
    if (!wizard) return false;

    std::lock_guard<std::mutex> lock(wizards_mutex_);
    CalibrationType type = wizard->get_calibration_type();
    wizards_[type] = std::move(wizard);
    return true;
}

std::shared_ptr<ICalibrationWizard> CalibrationManager::get_wizard(CalibrationType type) const {
    std::lock_guard<std::mutex> lock(wizards_mutex_);
    auto it = wizards_.find(type);
    if (it != wizards_.end()) {
        return it->second;
    }
    return nullptr;
}

std::vector<CalibrationType> CalibrationManager::get_available_wizards() const {
    std::lock_guard<std::mutex> lock(wizards_mutex_);
    std::vector<CalibrationType> types;
    for (const auto& [type, wizard] : wizards_) {
        types.push_back(type);
    }
    return types;
}

void CalibrationManager::set_storage(std::unique_ptr<ICalibrationStorage> storage) {
    storage_ = std::move(storage);
}

std::vector<CalibrationResult> CalibrationManager::get_historical_results(CalibrationType type) const {
    if (storage_) {
        return storage_->get_results_by_type(type);
    }
    return {};
}

void CalibrationManager::set_optimizer(std::unique_ptr<ICalibrationOptimizer> optimizer) {
    optimizer_ = std::move(optimizer);
}

CalibrationParameters CalibrationManager::get_optimized_parameters(const CalibrationParameters& params) {
    if (optimizer_ && storage_) {
        auto historical_data = storage_->get_results_by_type(params.type);
        return optimizer_->optimize_parameters(params, historical_data);
    }
    return params;
}

bool CalibrationManager::connect_to_printer(const std::string& printer_id) {
    std::lock_guard<std::mutex> lock(printer_mutex_);
    connected_printer_id_ = printer_id;
    // In a real implementation, this would connect to the printer
    // and populate connected_printer_info_
    return true;
}

void CalibrationManager::disconnect_from_printer(const std::string& printer_id) {
    std::lock_guard<std::mutex> lock(printer_mutex_);
    if (connected_printer_id_ == printer_id) {
        connected_printer_id_.clear();
        connected_printer_info_ = printer::PrinterInfo{};
    }
}

printer::PrinterInfo CalibrationManager::get_connected_printer_info() const {
    std::lock_guard<std::mutex> lock(printer_mutex_);
    return connected_printer_info_;
}

std::map<std::string, CalibrationParameters> CalibrationManager::get_calibration_templates() const {
    // Return predefined templates
    std::map<std::string, CalibrationParameters> templates;

    // Quick bed leveling template
    CalibrationParameters quick_bed;
    quick_bed.type = CalibrationType::BED_LEVELING;
    quick_bed.name = "Quick Bed Leveling";
    quick_bed.description = "Fast 3-point bed leveling for routine maintenance";
    quick_bed.user_preferences.auto_validate = true;
    quick_bed.user_preferences.save_results = true;
    templates["quick_bed"] = quick_bed;

    // Precision extruder template
    CalibrationParameters precision_extruder;
    precision_extruder.type = CalibrationType::EXTRUDER;
    precision_extruder.name = "Precision Extruder Calibration";
    precision_extruder.description = "High-precision E-steps and flow rate calibration";
    precision_extruder.user_preferences.confidence_threshold = 95;
    precision_extruder.user_preferences.optimization_strategy = "conservative";
    templates["precision_extruder"] = precision_extruder;

    return templates;
}

bool CalibrationManager::save_calibration_template(const std::string& name, const CalibrationParameters& params) {
    // Implementation would save to file/database
    return true;
}

bool CalibrationManager::load_calibration_template(const std::string& name, CalibrationParameters& params) const {
    auto templates = get_calibration_templates();
    auto it = templates.find(name);
    if (it != templates.end()) {
        params = it->second;
        return true;
    }
    return false;
}

bool CalibrationManager::validate_printer_compatibility(const std::string& printer_id, CalibrationType type) const {
    auto module = get_module(type);
    if (!module) return false;

    // Get printer capabilities and check compatibility
    printer::PrinterCapabilities caps;
    return module->can_calibrate(caps);
}

std::vector<std::string> CalibrationManager::get_system_requirements(CalibrationType type) const {
    auto module = get_module(type);
    if (module) {
        return module->get_prerequisites();
    }
    return {};
}

// Private helper methods
std::string CalibrationManager::generate_calibration_id() {
    static std::atomic<int> counter{0};
    auto now = std::chrono::system_clock::now();
    auto timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();
    return "cal_" + std::to_string(timestamp) + "_" + std::to_string(++counter);
}

std::map<CalibrationType, std::string> CalibrationManager::get_default_module_settings() const {
    std::map<CalibrationType, std::string> settings;

    // Default settings for each calibration type
    settings[CalibrationType::BED_LEVELING] = R"({"method": "3_point", "safety_height": 5.0})";
    settings[CalibrationType::EXTRUDER] = R"({"test_length": 100.0, "precision": "high"})";
    settings[CalibrationType::TEMPERATURE] = R"({"test_duration": 300, "cycles": 3})";
    settings[CalibrationType::LINEAR_ADVANCE] = R"({"test_patterns": ["line", "circle"], "speed_range": [20, 80]})";
    settings[CalibrationType::VIBRATION] = R"({"frequency_range": [10, 100], "amplitude": 1.0})";
    settings[CalibrationType::GEOMETRY] = R"({"test_object": "20mm_cube", "measurements": ["x", "y", "z"]})";

    return settings;
}

bool CalibrationManager::validate_calibration_prerequisites(const CalibrationParameters& params) const {
    // Basic validation
    if (params.type == CalibrationType::COMPLETE_SYSTEM) return false;

    // Check if printer is connected
    if (connected_printer_id_.empty()) {
        return false;
    }

    // Validate safety limits
    printer::PrinterCapabilities caps;
    if (!validate_safety_limits(params.safety_limits, caps)) {
        return false;
    }

    return true;
}

// Factory implementations (would be implemented in separate files)
std::unique_ptr<ICalibrationModule> create_calibration_module(CalibrationType type) {
    // This would create specific calibration modules
    // For now, return nullptr - modules will be created separately
    return nullptr;
}

std::unique_ptr<ICalibrationWizard> create_calibration_wizard(CalibrationType type) {
    // This would create specific calibration wizards
    return nullptr;
}

std::unique_ptr<ICalibrationStorage> create_calibration_storage() {
    // This would create the calibration storage implementation
    return nullptr;
}

std::unique_ptr<ICalibrationOptimizer> create_calibration_optimizer() {
    // This would create the ML optimizer implementation
    return nullptr;
}

} // namespace turbo_snail::calibration