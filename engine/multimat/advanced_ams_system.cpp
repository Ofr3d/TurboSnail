#include "advanced_ams_system.hpp"
#include "../../src/utils/logging.hpp"
#include <algorithm>
#include <sstream>
#include <iomanip>
#include <fstream>
#include <thread>
#include <chrono>
#include <cmath>
#include <random>

namespace turbo_snail {
namespace engine {
namespace multimat {

// AdvancedAMSSystem Implementation
struct AdvancedAMSSystem::Implementation {
    AMSConfiguration config;
    std::vector<AMSSlotStatus> slots;
    AMSHealthMetrics health_metrics;
    std::map<int, AMSFilamentInfo> filament_database;
    std::map<std::string, std::vector<std::string>> material_compatibility;
    std::map<std::string, double> performance_history;
    std::chrono::system_clock::time_point last_update;
    std::vector<std::string> system_logs;
    bool initialized;
    int error_count;
    int success_count;
};

AdvancedAMSSystem::AdvancedAMSSystem()
    : pimpl_(std::make_unique<Implementation>()),
      is_running_(false),
      shutdown_requested_(false) {

    pimpl_->initialized = false;
    pimpl_->error_count = 0;
    pimpl_->success_count = 0;

    utils::Logger::instance().info("Advanced AMS System initialized");
}

AdvancedAMSSystem::~AdvancedAMSSystem() {
    shutdown();
    utils::Logger::instance().info("Advanced AMS System destroyed");
}

bool AdvancedAMSSystem::initialize(const AMSConfiguration& config) {
    std::lock_guard<std::mutex> lock(config_mutex_);

    utils::Logger::instance().info("Initializing Advanced AMS System with " +
                                  std::to_string(config.max_slots) + " slots");

    // Validate configuration
    if (config.max_slots <= 0 || config.max_slots > MAX_AMS_SLOTS) {
        utils::Logger::instance().error("Invalid AMS configuration: max_slots must be between 1 and " +
                                       std::to_string(MAX_AMS_SLOTS));
        return false;
    }

    pimpl_->config = config;
    pimpl_->slots.resize(config.max_slots);

    // Initialize slots
    for (int i = 0; i < config.max_slots; ++i) {
        pimpl_->slots[i] = AMSSlotStatus();
        pimpl_->slots[i].slot_index = i;
        pimpl_->slots[i].is_loaded = false;
        pimpl_->slots[i].is_active = false;
        pimpl_->slots[i].humidity_percent = 45.0; // Default humidity
        pimpl_->slots[i].temperature_c = 25.0; // Default temperature
        pimpl_->slots[i].load_cycle_count = 0;
        pimpl_->slots[i].last_maintenance = std::chrono::system_clock::now();
    }

    // Initialize health metrics
    pimpl_->health_metrics = AMSHealthMetrics();
    pimpl_->health_metrics.overall_health_score = 100.0;
    pimpl_->health_metrics.total_operating_hours = 0;
    pimpl_->health_metrics.filament_changes_count = 0;
    pimpl_->health_metrics.success_rate_percent = 100.0;
    pimpl_->health_metrics.requires_immediate_attention = false;
    pimpl_->health_metrics.next_maintenance_due = std::chrono::system_clock::now() + config.maintenance_interval;

    // Initialize material compatibility database
    initialize_material_compatibility();

    pimpl_->initialized = true;
    pimpl_->last_update = std::chrono::system_clock::now();

    utils::Logger::instance().info("Advanced AMS System initialized successfully");

    // Start background tasks
    start_background_tasks();

    return true;
}

bool AdvancedAMSSystem::shutdown() {
    if (!pimpl_->initialized) {
        return true;
    }

    utils::Logger::instance().info("Shutting down Advanced AMS System");

    shutdown_requested_ = true;

    // Stop background threads
    stop_background_tasks();

    // Save final state
    update_health_metrics();

    pimpl_->initialized = false;
    is_running_ = false;

    utils::Logger::instance().info("Advanced AMS System shut down successfully");
    return true;
}

bool AdvancedAMSSystem::is_initialized() const {
    return pimpl_->initialized;
}

AMSHealthMetrics AdvancedAMSSystem::get_health_metrics() const {
    std::lock_guard<std::mutex> lock(health_mutex_);
    return pimpl_->health_metrics;
}

std::vector<AMSSlotStatus> AdvancedAMSSystem::get_all_slot_status() const {
    std::lock_guard<std::mutex> lock(status_mutex_);
    return pimpl_->slots;
}

AMSSlotStatus AdvancedAMSSystem::get_slot_status(int slot_index) const {
    std::lock_guard<std::mutex> lock(status_mutex_);

    if (slot_index < 0 || slot_index >= static_cast<int>(pimpl_->slots.size())) {
        utils::Logger::instance().error("Invalid slot index: " + std::to_string(slot_index));
        return AMSSlotStatus();
    }

    return pimpl_->slots[slot_index];
}

bool AdvancedAMSSystem::update_slot_status(int slot_index, const AMSSlotStatus& status) {
    std::lock_guard<std::mutex> lock(status_mutex_);

    if (slot_index < 0 || slot_index >= static_cast<int>(pimpl_->slots.size())) {
        utils::Logger::instance().error("Invalid slot index: " + std::to_string(slot_index));
        return false;
    }

    pimpl_->slots[slot_index] = status;
    pimpl_->last_update = std::chrono::system_clock::now();

    // Notify callback if set
    if (status_callback_) {
        status_callback_(pimpl_->slots);
    }

    return true;
}

bool AdvancedAMSSystem::load_filament(int slot_index, const AMSFilamentInfo& filament_info) {
    std::lock_guard<std::mutex> lock(status_mutex_);

    if (slot_index < 0 || slot_index >= static_cast<int>(pimpl_->slots.size())) {
        utils::Logger::instance().error("Invalid slot index: " + std::to_string(slot_index));
        return false;
    }

    // Validate filament data
    if (!validate_filament_data(filament_info)) {
        utils::Logger::instance().error("Invalid filament data for slot " + std::to_string(slot_index));
        return false;
    }

    // Check material compatibility
    if (!validate_filament_compatibility(slot_index, filament_info.material_type)) {
        utils::Logger::instance().error("Material not compatible with AMS: " + filament_info.material_type);
        return false;
    }

    utils::Logger::instance().info("Loading filament into slot " + std::to_string(slot_index) +
                                  ": " + filament_info.material_type);

    // Update slot status
    pimpl_->slots[slot_index].is_loaded = true;
    pimpl_->slots[slot_index].filament_info = filament_info;
    pimpl_->slots[slot_index].has_filament_runout = false;
    pimpl_->slots[slot_index].is_jammed = false;
    pimpl_->slots[slot_index].load_cycle_count++;
    pimpl_->slots[slot_index].last_maintenance = std::chrono::system_clock::now();

    // Update filament database
    pimpl_->filament_database[slot_index] = filament_info;

    // Update health metrics
    pimpl_->health_metrics.filament_changes_count++;
    pimpl_->success_count++;

    // Calculate load time (simulate)
    auto start_time = std::chrono::system_clock::now();
    std::this_thread::sleep_for(std::chrono::milliseconds(500)); // Simulate load time
    auto end_time = std::chrono::system_clock::now();

    double load_time = std::chrono::duration<double>(end_time - start_time).count();
    pimpl_->health_metrics.average_load_time_seconds =
        (pimpl_->health_metrics.average_load_time_seconds * (pimpl_->health_metrics.filament_changes_count - 1) + load_time) /
        pimpl_->health_metrics.filament_changes_count;

    utils::Logger::instance().info("Filament loaded successfully into slot " + std::to_string(slot_index));

    // Notify callback
    if (status_callback_) {
        status_callback_(pimpl_->slots);
    }

    return true;
}

bool AdvancedAMSSystem::unload_filament(int slot_index) {
    std::lock_guard<std::mutex> lock(status_mutex_);

    if (slot_index < 0 || slot_index >= static_cast<int>(pimpl_->slots.size())) {
        utils::Logger::instance().error("Invalid slot index: " + std::to_string(slot_index));
        return false;
    }

    if (!pimpl_->slots[slot_index].is_loaded) {
        utils::Logger::instance().warning("Slot " + std::to_string(slot_index) + " is already empty");
        return true;
    }

    utils::Logger::instance().info("Unloading filament from slot " + std::to_string(slot_index));

    // Record final usage
    auto& slot = pimpl_->slots[slot_index];
    slot.filament_info.total_used_length_mm += slot.filament_info.remaining_length_mm;
    slot.filament_info.usage_count++;

    // Clear slot
    slot.is_loaded = false;
    slot.is_active = false;
    slot.filament_info = AMSFilamentInfo();
    slot.remaining_length_mm = 0.0;
    slot.estimated_remaining_print_time_hours = 0.0;

    // Remove from database
    pimpl_->filament_database.erase(slot_index);

    // Update metrics
    pimpl_->health_metrics.filament_changes_count++;
    pimpl_->success_count++;

    utils::Logger::instance().info("Filament unloaded successfully from slot " + std::to_string(slot_index));

    // Notify callback
    if (status_callback_) {
        status_callback_(pimpl_->slots);
    }

    return true;
}

bool AdvancedAMSSystem::update_filament_usage(int slot_index, double used_length_mm) {
    std::lock_guard<std::mutex> lock(status_mutex_);

    if (slot_index < 0 || slot_index >= static_cast<int>(pimpl_->slots.size())) {
        utils::Logger::instance().error("Invalid slot index: " + std::to_string(slot_index));
        return false;
    }

    if (!pimpl_->slots[slot_index].is_loaded) {
        utils::Logger::instance().error("Cannot update usage: slot " + std::to_string(slot_index) + " is empty");
        return false;
    }

    auto& slot = pimpl_->slots[slot_index];

    // Update remaining length
    slot.filament_info.remaining_length_mm -= used_length_mm;
    slot.filament_info.total_used_length_mm += used_length_mm;
    slot.filament_info.last_used_date = std::chrono::system_clock::now();

    // Check for filament runout
    if (slot.filament_info.remaining_length_mm <= 100.0) { // 100mm threshold
        slot.has_filament_runout = true;
        slot.status_message = "Low filament warning";
        utils::Logger::instance().warning("Filament runout detected in slot " + std::to_string(slot_index));

        if (error_callback_) {
            error_callback_(slot_index, "Filament runout detected");
        }
    }

    // Recalculate estimated print time
    if (slot.filament_info.remaining_length_mm > 0) {
        // Estimate based on typical print speeds (simplified)
        double average_print_speed_mm_per_s = 50.0; // 50mm/s typical
        double estimated_seconds = slot.filament_info.remaining_length_mm / average_print_speed_mm_per_s;
        slot.estimated_remaining_print_time_hours = estimated_seconds / 3600.0;
    } else {
        slot.estimated_remaining_print_time_hours = 0.0;
    }

    log_filament_usage(slot_index, used_length_mm);

    return true;
}

bool AdvancedAMSSystem::validate_filament_compatibility(int slot_index, const std::string& material_type) const {
    (void)slot_index; // Unused parameter

    if (!pimpl_->config.supports_humidity_monitoring && material_type == "NYLON") {
        utils::Logger::instance().warning("Nylon requires humidity monitoring which is not supported");
        return false;
    }

    // Check if material is in supported list
    auto it = std::find(pimpl_->config.supported_materials.begin(),
                       pimpl_->config.supported_materials.end(), material_type);

    if (it == pimpl_->config.supported_materials.end()) {
        utils::Logger::instance().error("Material not supported by this AMS: " + material_type);
        return false;
    }

    return true;
}

std::vector<std::string> AdvancedAMSSystem::get_maintenance_recommendations() const {
    std::lock_guard<std::mutex> lock(health_mutex_);
    return pimpl_->health_metrics.maintenance_recommendations;
}

bool AdvancedAMSSystem::requires_maintenance() const {
    std::lock_guard<std::mutex> lock(health_mutex_);
    return pimpl_->health_metrics.requires_immediate_attention ||
           std::chrono::system_clock::now() >= pimpl_->health_metrics.next_maintenance_due;
}

bool AdvancedAMSSystem::run_diagnostics() {
    utils::Logger::instance().info("Running AMS diagnostics");

    std::vector<std::string> issues;

    // Check all slots
    for (size_t i = 0; i < pimpl_->slots.size(); ++i) {
        const auto& slot = pimpl_->slots[i];

        // Check humidity
        if (slot.humidity_percent > pimpl_->config.humidity_critical_threshold) {
            issues.push_back("Slot " + std::to_string(i) + ": Critical humidity level");
        }

        // Check temperature
        if (slot.temperature_c > pimpl_->config.temperature_critical_threshold) {
            issues.push_back("Slot " + std::to_string(i) + ": Critical temperature level");
        }

        // Check load cycles
        if (slot.load_cycle_count > pimpl_->config.max_load_cycles_before_maintenance) {
            issues.push_back("Slot " + std::to_string(i) + ": Exceeded maximum load cycles");
        }
    }

    // Update health metrics
    {
        std::lock_guard<std::mutex> lock(health_mutex_);
        pimpl_->health_metrics.maintenance_recommendations = issues;
        pimpl_->health_metrics.requires_immediate_attention = !issues.empty();
    }

    bool passed = issues.empty();
    utils::Logger::instance().info("Diagnostics " + std::string(passed ? "passed" : "failed") +
                                  " with " + std::to_string(issues.size()) + " issues");

    return passed;
}

bool AdvancedAMSSystem::calibrate_system() {
    utils::Logger::instance().info("Starting AMS system calibration");

    // Simulate calibration process
    std::this_thread::sleep_for(std::chrono::seconds(2));

    // Update slot calibration data
    for (auto& slot : pimpl_->slots) {
        slot.last_maintenance = std::chrono::system_clock::now();
        slot.load_cycle_count = 0; // Reset cycle count after calibration
        slot.warnings.clear();
        slot.errors.clear();
    }

    // Schedule next maintenance
    pimpl_->health_metrics.next_maintenance_due =
        std::chrono::system_clock::now() + pimpl_->config.maintenance_interval;

    utils::Logger::instance().info("AMS system calibration completed successfully");
    return true;
}

std::map<std::string, double> AdvancedAMSSystem::predict_filament_lifetime(int slot_index) const {
    std::map<std::string, double> predictions;

    if (slot_index < 0 || slot_index >= static_cast<int>(pimpl_->slots.size())) {
        return predictions;
    }

    const auto& slot = pimpl_->slots[slot_index];
    if (!slot.is_loaded) {
        return predictions;
    }

    // Calculate based on usage patterns and environmental conditions
    double humidity_factor = 1.0 - (slot.humidity_percent / 100.0) * 0.3; // Humidity reduces lifetime
    double temperature_factor = 1.0 - ((slot.temperature_c - 20.0) / 60.0) * 0.2; // Temperature affects lifetime
    double age_factor = 1.0; // Could calculate based on manufacturing date

    double remaining_lifetime_months = 12.0 * humidity_factor * temperature_factor * age_factor;

    predictions["remaining_lifetime_months"] = remaining_lifetime_months;
    predictions["confidence_score"] = std::min(1.0, remaining_lifetime_months / 6.0); // 6 months = 100% confidence
    predictions["estimated_usage_hours"] = slot.filament_info.remaining_length_mm / 1000.0; // Rough estimate
    predictions["degradation_rate_per_month"] = 1.0 / remaining_lifetime_months;

    return predictions;
}

bool AdvancedAMSSystem::enable_humidity_control(bool enable) {
    if (!pimpl_->config.supports_humidity_monitoring) {
        utils::Logger::instance().error("Humidity control not supported by this AMS");
        return false;
    }

    utils::Logger::instance().info("Humidity control " + std::string(enable ? "enabled" : "disabled"));
    return true;
}

bool AdvancedAMSSystem::set_humidity_target(double target_humidity) {
    if (!pimpl_->config.supports_humidity_monitoring) {
        utils::Logger::instance().error("Humidity control not supported by this AMS");
        return false;
    }

    if (target_humidity < 0.0 || target_humidity > 100.0) {
        utils::Logger::instance().error("Invalid humidity target: " + std::to_string(target_humidity));
        return false;
    }

    utils::Logger::instance().info("Setting humidity target to " + std::to_string(target_humidity) + "%");
    return true;
}

double AdvancedAMSSystem::get_current_humidity(int slot_index) const {
    std::lock_guard<std::mutex> lock(status_mutex_);

    if (slot_index < 0 || slot_index >= static_cast<int>(pimpl_->slots.size())) {
        return 0.0;
    }

    return pimpl_->slots[slot_index].humidity_percent;
}

std::vector<std::string> AdvancedAMSSystem::get_humidity_warnings() const {
    std::vector<std::string> warnings;

    for (const auto& slot : pimpl_->slots) {
        if (slot.humidity_percent > pimpl_->config.humidity_warning_threshold) {
            std::string warning = "Slot " + std::to_string(slot.slot_index) +
                                 " humidity: " + std::to_string(slot.humidity_percent) + "%";
            warnings.push_back(warning);
        }
    }

    return warnings;
}

bool AdvancedAMSSystem::optimize_filament_sequence(const std::vector<int>& required_materials,
                                                 std::vector<int>& optimized_sequence) {
    if (required_materials.empty()) {
        utils::Logger::instance().warning("No materials specified for optimization");
        return false;
    }

    // Simple optimization: minimize tool changes and group similar materials
    optimized_sequence = required_materials;

    // Group by material type
    std::map<std::string, std::vector<int>> material_groups;
    for (int slot : required_materials) {
        if (slot >= 0 && slot < static_cast<int>(pimpl_->slots.size()) && pimpl_->slots[slot].is_loaded) {
            const auto& material = pimpl_->slots[slot].filament_info.material_type;
            material_groups[material].push_back(slot);
        }
    }

    // Reorganize sequence by material groups
    optimized_sequence.clear();
    for (const auto& [material, slots] : material_groups) {
        optimized_sequence.insert(optimized_sequence.end(), slots.begin(), slots.end());
    }

    utils::Logger::instance().info("Optimized filament sequence for " +
                                  std::to_string(required_materials.size()) + " materials");

    return true;
}

bool AdvancedAMSSystem::prepare_for_print(const std::vector<int>& material_requirements) {
    utils::Logger::instance().info("Preparing AMS for multi-material print");

    // Validate all required materials are available
    for (int slot : material_requirements) {
        if (slot < 0 || slot >= static_cast<int>(pimpl_->slots.size()) || !pimpl_->slots[slot].is_loaded) {
            utils::Logger::instance().error("Required material not available in slot " + std::to_string(slot));
            return false;
        }
    }

    // Pre-heat materials if needed
    for (int slot : material_requirements) {
        auto& slot_info = pimpl_->slots[slot];
        if (slot_info.filament_info.requires_drying) {
            utils::Logger::instance().info("Pre-drying material in slot " + std::to_string(slot));
            // Simulate drying process
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
    }

    // Check humidity levels
    for (int slot : material_requirements) {
        if (pimpl_->slots[slot].humidity_percent > pimpl_->config.humidity_warning_threshold) {
            utils::Logger::instance().warning("High humidity in slot " + std::to_string(slot) +
                                             ": " + std::to_string(pimpl_->slots[slot].humidity_percent) + "%");
        }
    }

    utils::Logger::instance().info("AMS preparation completed successfully");
    return true;
}

bool AdvancedAMSSystem::execute_tool_change(int from_slot, int to_slot, double purge_volume) {
    utils::Logger::instance().info("Executing tool change from slot " + std::to_string(from_slot) +
                                  " to slot " + std::to_string(to_slot));

    // Validate slots
    if (from_slot < 0 || from_slot >= static_cast<int>(pimpl_->slots.size()) ||
        to_slot < 0 || to_slot >= static_cast<int>(pimpl_->slots.size())) {
        utils::Logger::instance().error("Invalid slot indices for tool change");
        return false;
    }

    if (!pimpl_->slots[to_slot].is_loaded) {
        utils::Logger::instance().error("Target slot " + std::to_string(to_slot) + " is not loaded");
        return false;
    }

    // Simulate tool change process
    auto start_time = std::chrono::system_clock::now();

    // Execute tool change sequence
    utils::Logger::instance().debug("Retracting filament from slot " + std::to_string(from_slot));
    std::this_thread::sleep_for(std::chrono::milliseconds(200));

    utils::Logger::instance().debug("Loading filament from slot " + std::to_string(to_slot));
    std::this_thread::sleep_for(std::chrono::milliseconds(300));

    // Execute purge if needed
    if (purge_volume > 0) {
        utils::Logger::instance().debug("Purging " + std::to_string(purge_volume) + "mm³");
        std::this_thread::sleep_for(std::chrono::milliseconds(static_cast<int>(purge_volume / 10.0)));
    }

    // Update slot status
    if (from_slot >= 0 && from_slot < static_cast<int>(pimpl_->slots.size())) {
        pimpl_->slots[from_slot].is_active = false;
    }
    pimpl_->slots[to_slot].is_active = true;

    auto end_time = std::chrono::system_clock::now();
    double tool_change_time = std::chrono::duration<double>(end_time - start_time).count();

    utils::Logger::instance().info("Tool change completed in " + std::to_string(tool_change_time) + " seconds");

    // Update metrics
    pimpl_->health_metrics.filament_changes_count++;
    pimpl_->success_count++;

    return true;
}

bool AdvancedAMSSystem::handle_filament_error(int slot_index, const std::string& error_type) {
    utils::Logger::instance().error("Filament error in slot " + std::to_string(slot_index) +
                                  ": " + error_type);

    if (slot_index < 0 || slot_index >= static_cast<int>(pimpl_->slots.size())) {
        return false;
    }

    auto& slot = pimpl_->slots[slot_index];

    // Handle different error types
    if (error_type == "jammed") {
        slot.is_jammed = true;
        slot.errors.push_back("Filament jam detected");
    } else if (error_type == "runout") {
        slot.has_filament_runout = true;
        slot.errors.push_back("Filament runout detected");
    } else if (error_type == "load_failure") {
        slot.errors.push_back("Failed to load filament");
    } else {
        slot.errors.push_back("Unknown error: " + error_type);
    }

    pimpl_->error_count++;

    // Attempt recovery
    return initiate_recovery_sequence(slot_index);
}

bool AdvancedAMSSystem::enable_cloud_sync(bool enable) {
    if (!pimpl_->config.supports_cloud_sync) {
        utils::Logger::instance().error("Cloud sync not supported by this AMS");
        return false;
    }

    utils::Logger::instance().info("Cloud sync " + std::string(enable ? "enabled" : "disabled"));
    return true;
}

bool AdvancedAMSSystem::sync_to_cloud() {
    if (!pimpl_->config.supports_cloud_sync) {
        return false;
    }

    utils::Logger::instance().info("Syncing AMS data to cloud");

    // Simulate cloud sync
    std::this_thread::sleep_for(std::chrono::milliseconds(500));

    utils::Logger::instance().info("Cloud sync completed successfully");
    return true;
}

bool AdvancedAMSSystem::download_from_cloud() {
    if (!pimpl_->config.supports_cloud_sync) {
        return false;
    }

    utils::Logger::instance().info("Downloading AMS data from cloud");

    // Simulate cloud download
    std::this_thread::sleep_for(std::chrono::milliseconds(500));

    utils::Logger::instance().info("Cloud download completed successfully");
    return true;
}

std::string AdvancedAMSSystem::generate_usage_report() const {
    std::lock_guard<std::mutex> lock(status_mutex_);

    std::stringstream ss;
    ss << "AMS Usage Report\n";
    ss << "=================\n\n";

    ss << "System Overview:\n";
    ss << "  Total Slots: " << pimpl_->slots.size() << "\n";
    ss << "  Loaded Slots: " << std::count_if(pimpl_->slots.begin(), pimpl_->slots.end(),
        [](const AMSSlotStatus& s) { return s.is_loaded; }) << "\n";
    ss << "  Total Operating Hours: " << pimpl_->health_metrics.total_operating_hours << "\n";
    ss << "  Filament Changes: " << pimpl_->health_metrics.filament_changes_count << "\n";
    ss << "  Success Rate: " << std::fixed << std::setprecision(2)
       << pimpl_->health_metrics.success_rate_percent << "%\n\n";

    ss << "Slot Details:\n";
    for (const auto& slot : pimpl_->slots) {
        ss << "  Slot " << slot.slot_index << ":\n";
        ss << "    Loaded: " << (slot.is_loaded ? "Yes" : "No") << "\n";
        ss << "    Active: " << (slot.is_active ? "Yes" : "No") << "\n";
        if (slot.is_loaded) {
            ss << "    Material: " << slot.filament_info.material_type << "\n";
            ss << "    Remaining: " << std::fixed << std::setprecision(2)
               << slot.filament_info.remaining_length_mm << " mm\n";
            ss << "    Humidity: " << std::fixed << std::setprecision(1)
               << slot.humidity_percent << "%\n";
        }
        ss << "    Load Cycles: " << slot.load_cycle_count << "\n";
        ss << "    Warnings: " << slot.warnings.size() << "\n";
        ss << "    Errors: " << slot.errors.size() << "\n\n";
    }

    return ss.str();
}

std::string AdvancedAMSSystem::generate_health_report() const {
    std::lock_guard<std::mutex> lock(health_mutex_);

    std::stringstream ss;
    ss << "AMS Health Report\n";
    ss << "=================\n\n";

    ss << "Health Metrics:\n";
    ss << "  Overall Health Score: " << std::fixed << std::setprecision(2)
       << pimpl_->health_metrics.overall_health_score << "/100\n";
    ss << "  System Temperature: " << std::fixed << std::setprecision(1)
       << pimpl_->health_metrics.system_temperature_c << "°C\n";
    ss << "  Power Consumption: " << std::fixed << std::setprecision(2)
       << pimpl_->health_metrics.power_consumption_watts << "W\n";
    ss << "  Vibration Level: " << std::fixed << std::setprecision(3)
       << pimpl_->health_metrics.motor_vibration_level << "g\n";
    ss << "  Noise Level: " << std::fixed << std::setprecision(1)
       << pimpl_->health_metrics.noise_level_db << "dB\n";
    ss << "  Average Load Time: " << std::fixed << std::setprecision(3)
       << pimpl_->health_metrics.average_load_time_seconds << "s\n";

    auto next_maintenance = std::chrono::system_clock::now() - pimpl_->health_metrics.next_maintenance_due;
    ss << "  Next Maintenance Due: " << std::chrono::duration_cast<std::chrono::hours>(next_maintenance).count() << " hours\n";

    ss << "\nMaintenance Recommendations:\n";
    for (const auto& recommendation : pimpl_->health_metrics.maintenance_recommendations) {
        ss << "  - " << recommendation << "\n";
    }

    if (pimpl_->health_metrics.requires_immediate_attention) {
        ss << "\n⚠️  IMMEDIATE ATTENTION REQUIRED\n";
    }

    for (const auto& issue : pimpl_->health_metrics.critical_issues) {
        ss << "  CRITICAL: " << issue << "\n";
    }

    return ss.str();
}

void AdvancedAMSSystem::set_status_callback(std::function<void(const std::vector<AMSSlotStatus>&)> callback) {
    status_callback_ = callback;
}

void AdvancedAMSSystem::set_error_callback(std::function<void(int, const std::string&)> callback) {
    error_callback_ = callback;
}

void AdvancedAMSSystem::set_maintenance_callback(std::function<void(const std::vector<std::string>&)> callback) {
    maintenance_callback_ = callback;
}

void AdvancedAMSSystem::set_health_callback(std::function<void(const AMSHealthMetrics&)> callback) {
    health_callback_ = callback;
}

bool AdvancedAMSSystem::update_configuration(const AMSConfiguration& new_config) {
    std::lock_guard<std::mutex> lock(config_mutex_);

    if (!validate_configuration(new_config)) {
        utils::Logger::instance().error("Invalid configuration update");
        return false;
    }

    pimpl_->config = new_config;
    utils::Logger::instance().info("AMS configuration updated successfully");
    return true;
}

AMSConfiguration AdvancedAMSSystem::get_configuration() const {
    std::lock_guard<std::mutex> lock(config_mutex_);
    return pimpl_->config;
}

bool AdvancedAMSSystem::save_configuration(const std::string& filepath) const {
    std::lock_guard<std::mutex> lock(config_mutex_);

    std::ofstream file(filepath);
    if (!file.is_open()) {
        utils::Logger::instance().error("Cannot save configuration to " + filepath);
        return false;
    }

    file << "# TurboSnail AMS Configuration\n";
    file << "max_slots=" << pimpl_->config.max_slots << "\n";
    file << "supports_humidity_monitoring=" << (pimpl_->config.supports_humidity_monitoring ? "true" : "false") << "\n";
    file << "supports_temperature_monitoring=" << (pimpl_->config.supports_temperature_monitoring ? "true" : "false") << "\n";
    file << "supports_predictive_maintenance=" << (pimpl_->config.supports_predictive_maintenance ? "true" : "false") << "\n";
    file << "firmware_version=" << pimpl_->config.firmware_version << "\n";
    file << "maintenance_interval_hours=" << std::chrono::duration_cast<std::chrono::hours>(pimpl_->config.maintenance_interval).count() << "\n";

    file.close();
    utils::Logger::instance().info("Configuration saved to " + filepath);
    return true;
}

bool AdvancedAMSSystem::load_configuration(const std::string& filepath) {
    std::lock_guard<std::mutex> lock(config_mutex_);

    std::ifstream file(filepath);
    if (!file.is_open()) {
        utils::Logger::instance().error("Cannot load configuration from " + filepath);
        return false;
    }

    // Simplified configuration loading
    AMSConfiguration new_config = pimpl_->config;

    std::string line;
    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#') continue;

        size_t equals_pos = line.find('=');
        if (equals_pos != std::string::npos) {
            std::string key = line.substr(0, equals_pos);
            std::string value = line.substr(equals_pos + 1);

            if (key == "max_slots") {
                new_config.max_slots = std::stoi(value);
            } else if (key == "supports_humidity_monitoring") {
                new_config.supports_humidity_monitoring = (value == "true");
            } else if (key == "supports_temperature_monitoring") {
                new_config.supports_temperature_monitoring = (value == "true");
            } else if (key == "supports_predictive_maintenance") {
                new_config.supports_predictive_maintenance = (value == "true");
            } else if (key == "firmware_version") {
                new_config.firmware_version = value;
            } else if (key == "maintenance_interval_hours") {
                new_config.maintenance_interval = std::chrono::hours(std::stoi(value));
            }
        }
    }

    file.close();

    if (validate_configuration(new_config)) {
        pimpl_->config = new_config;
        utils::Logger::instance().info("Configuration loaded from " + filepath);
        return true;
    }

    return false;
}

std::map<std::string, double> AdvancedAMSSystem::get_usage_statistics() const {
    std::map<std::string, double> stats;

    // Calculate usage statistics
    double total_filament_used = 0.0;
    int total_load_cycles = 0;
    double total_operating_time = 0.0;

    for (const auto& slot : pimpl_->slots) {
        if (slot.is_loaded) {
            total_filament_used += slot.filament_info.total_used_length_mm;
            total_load_cycles += slot.load_cycle_count;
        }
    }

    stats["total_filament_used_mm"] = total_filament_used;
    stats["total_load_cycles"] = static_cast<double>(total_load_cycles);
    stats["average_filament_per_load"] = total_load_cycles > 0 ? total_filament_used / total_load_cycles : 0.0;
    stats["total_operating_hours"] = pimpl_->health_metrics.total_operating_hours;
    stats["success_rate_percent"] = pimpl_->health_metrics.success_rate_percent;
    stats["average_load_time_seconds"] = pimpl_->health_metrics.average_load_time_seconds;

    return stats;
}

std::map<std::string, double> AdvancedAMSSystem::get_performance_metrics() const {
    std::map<std::string, double> metrics;

    metrics["health_score"] = pimpl_->health_metrics.overall_health_score;
    metrics["power_consumption_watts"] = pimpl_->health_metrics.power_consumption_watts;
    metrics["vibration_level_g"] = pimpl_->health_metrics.motor_vibration_level;
    metrics["noise_level_db"] = pimpl_->health_metrics.noise_level_db;
    metrics["efficiency_score"] = pimpl_->health_metrics.success_rate_percent;
    metrics["reliability_score"] = 100.0 - (static_cast<double>(pimpl_->error_count) /
                                          static_cast<double>(pimpl_->success_count + pimpl_->error_count)) * 100.0;

    return metrics;
}

std::vector<std::string> AdvancedAMSSystem::get_optimization_recommendations() const {
    std::vector<std::string> recommendations;

    // Analyze current state and provide recommendations
    for (const auto& slot : pimpl_->slots) {
        if (slot.is_loaded) {
            if (slot.humidity_percent > pimpl_->config.humidity_warning_threshold) {
                recommendations.push_back("Consider drying filament in slot " + std::to_string(slot.slot_index));
            }

            if (slot.filament_info.remaining_length_mm < 1000.0) {
                recommendations.push_back("Low filament in slot " + std::to_string(slot.slot_index) +
                                       " - consider replacement");
            }

            if (slot.load_cycle_count > pimpl_->config.max_load_cycles_before_maintenance * 0.8) {
                recommendations.push_back("Slot " + std::to_string(slot.slot_index) +
                                       " approaching maintenance threshold");
            }
        }
    }

    return recommendations;
}

bool AdvancedAMSSystem::is_material_supported(const std::string& material_type) const {
    auto it = std::find(pimpl_->config.supported_materials.begin(),
                       pimpl_->config.supported_materials.end(), material_type);
    return it != pimpl_->config.supported_materials.end();
}

std::vector<std::string> AdvancedAMSSystem::get_compatible_materials(int slot_index) const {
    (void)slot_index; // Unused parameter
    return pimpl_->config.supported_materials;
}

bool AdvancedAMSSystem::validate_material_combination(const std::vector<std::string>& materials) const {
    // Check for incompatible material combinations
    std::vector<std::string> incompatible_pairs = {
        "PVA,ABS",  // PVA and ABS are incompatible
        "PVA,PLA",  // PVA and PLA can have issues
        "TPU,PC"    // Flexible and rigid materials may not print well together
    };

    for (const auto& pair : incompatible_pairs) {
        size_t comma_pos = pair.find(',');
        if (comma_pos != std::string::npos) {
            std::string mat1 = pair.substr(0, comma_pos);
            std::string mat2 = pair.substr(comma_pos + 1);

            bool has_mat1 = std::find(materials.begin(), materials.end(), mat1) != materials.end();
            bool has_mat2 = std::find(materials.begin(), materials.end(), mat2) != materials.end();

            if (has_mat1 && has_mat2) {
                utils::Logger::instance().warning("Incompatible material combination detected: " + mat1 + " + " + mat2);
                return false;
            }
        }
    }

    return true;
}

// Private implementation methods
void AdvancedAMSSystem::initialize_material_compatibility() {
    // Initialize material compatibility database
    pimpl_->config.supported_materials = {
        "PLA", "PETG", "ABS", "TPU", "ASA", "PC", "PA", "CF", "PVA", "HIPS", "Nylon", "PP"
    };

    // Material-specific parameters
    pimpl_->config.material_specific_parameters = {
        {"PLA", 220.0},     // Optimal temperature
        {"PETG", 250.0},
        {"ABS", 270.0},
        {"TPU", 240.0},
        {"ASA", 260.0},
        {"PC", 300.0},
        {"PA", 280.0},
        {"CF", 290.0}
    };
}

void AdvancedAMSSystem::start_background_tasks() {
    if (!pimpl_->initialized) return;

    is_running_ = true;

    // Start humidity monitoring thread
    if (pimpl_->config.supports_humidity_monitoring) {
        humidity_thread_ = std::thread(&AdvancedAMSSystem::humidity_monitoring_task, this);
    }

    // Start health monitoring thread
    if (pimpl_->config.supports_predictive_maintenance) {
        health_thread_ = std::thread(&AdvancedAMSSystem::health_monitoring_task, this);
        predictive_thread_ = std::thread(&AdvancedAMSSystem::predictive_analysis_task, this);
    }

    // Start cloud sync thread
    if (pimpl_->config.supports_cloud_sync) {
        cloud_thread_ = std::thread(&AdvancedAMSSystem::cloud_sync_task, this);
    }
}

void AdvancedAMSSystem::stop_background_tasks() {
    shutdown_requested_ = true;

    // Join all threads
    if (humidity_thread_.joinable()) {
        humidity_thread_.join();
    }

    if (health_thread_.joinable()) {
        health_thread_.join();
    }

    if (predictive_thread_.joinable()) {
        predictive_thread_.join();
    }

    if (cloud_thread_.joinable()) {
        cloud_thread_.join();
    }
}

void AdvancedAMSSystem::humidity_monitoring_task() {
    utils::Logger::instance().info("Starting humidity monitoring task");

    while (!shutdown_requested_ && is_running_) {
        std::this_thread::sleep_for(std::chrono::seconds(30)); // Check every 30 seconds

        // Simulate humidity monitoring
        std::lock_guard<std::mutex> lock(status_mutex_);
        for (auto& slot : pimpl_->slots) {
            if (slot.is_loaded && slot.filament_info.is_hygroscopic) {
                // Simulate humidity changes
                double humidity_change = (rand() % 21 - 10) / 10.0; // ±1.0% change
                slot.humidity_percent = std::max(0.0, std::min(100.0, slot.humidity_percent + humidity_change));

                // Check thresholds
                if (slot.humidity_percent > pimpl_->config.humidity_critical_threshold) {
                    if (error_callback_) {
                        error_callback_(slot.slot_index, "Critical humidity level detected");
                    }
                } else if (slot.humidity_percent > pimpl_->config.humidity_warning_threshold) {
                    slot.warnings.push_back("High humidity level");
                }
            }
        }
    }

    utils::Logger::instance().info("Humidity monitoring task stopped");
}

void AdvancedAMSSystem::health_monitoring_task() {
    utils::Logger::instance().info("Starting health monitoring task");

    while (!shutdown_requested_ && is_running_) {
        std::this_thread::sleep_for(std::chrono::minutes(5)); // Check every 5 minutes

        update_health_metrics();
        check_predictive_maintenance();

        // Notify callback if set
        if (health_callback_) {
            health_callback_(pimpl_->health_metrics);
        }
    }

    utils::Logger::instance().info("Health monitoring task stopped");
}

void AdvancedAMSSystem::predictive_analysis_task() {
    utils::Logger::instance().info("Starting predictive analysis task");

    while (!shutdown_requested_ && is_running_) {
        std::this_thread::sleep_for(std::chrono::hours(1)); // Run every hour

        // Analyze trends and predict issues
        std::vector<std::string> predictions;

        for (const auto& slot : pimpl_->slots) {
            if (slot.is_loaded) {
                // Predict remaining lifetime
                auto lifetime = predict_filament_lifetime(slot.slot_index);
                if (lifetime["remaining_lifetime_months"] < 1.0) {
                    predictions.push_back("Slot " + std::to_string(slot.slot_index) +
                                       " filament approaching end of life");
                }
            }
        }

        if (!predictions.empty() && maintenance_callback_) {
            maintenance_callback_(predictions);
        }
    }

    utils::Logger::instance().info("Predictive analysis task stopped");
}

void AdvancedAMSSystem::cloud_sync_task() {
    utils::Logger::instance().info("Starting cloud sync task");

    while (!shutdown_requested_ && is_running_) {
        std::this_thread::sleep_for(std::chrono::minutes(30)); // Sync every 30 minutes

        // Perform cloud sync
        if (!sync_to_cloud()) {
            utils::Logger::instance().error("Cloud sync failed");
        }
    }

    utils::Logger::instance().info("Cloud sync task stopped");
}

void AdvancedAMSSystem::update_health_metrics() {
    std::lock_guard<std::mutex> lock(health_mutex_);

    // Calculate overall health score
    double health_score = 100.0;

    // Factor in humidity issues
    int humidity_issues = 0;
    for (const auto& slot : pimpl_->slots) {
        if (slot.humidity_percent > pimpl_->config.humidity_warning_threshold) {
            humidity_issues++;
        }
    }
    health_score -= humidity_issues * 5.0; // 5 points per humidity issue

    // Factor in errors
    health_score -= pimpl_->error_count * 2.0; // 2 points per error

    // Factor in load cycles
    int max_cycles = 0;
    for (const auto& slot : pimpl_->slots) {
        max_cycles = std::max(max_cycles, slot.load_cycle_count);
    }
    if (max_cycles > pimpl_->config.max_load_cycles_before_maintenance * 0.8) {
        health_score -= 10.0; // 10 points for approaching maintenance
    }

    pimpl_->health_metrics.overall_health_score = std::max(0.0, std::min(100.0, health_score));

    // Update success rate
    int total_operations = pimpl_->success_count + pimpl_->error_count;
    if (total_operations > 0) {
        pimpl_->health_metrics.success_rate_percent =
            (static_cast<double>(pimpl_->success_count) / static_cast<double>(total_operations)) * 100.0;
    }

    // Update operating hours (simplified)
    auto now = std::chrono::system_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::hours>(now - pimpl_->last_update);
    pimpl_->health_metrics.total_operating_hours += elapsed.count();
    pimpl_->last_update = now;
}

void AdvancedAMSSystem::check_predictive_maintenance() {
    std::vector<std::string> recommendations;

    // Check maintenance due date
    auto now = std::chrono::system_clock::now();
    if (now >= pimpl_->health_metrics.next_maintenance_due) {
        recommendations.push_back("Scheduled maintenance is due");
        pimpl_->health_metrics.requires_immediate_attention = true;
    }

    // Check load cycles
    for (const auto& slot : pimpl_->slots) {
        if (slot.load_cycle_count > pimpl_->config.max_load_cycles_before_maintenance) {
            recommendations.push_back("Slot " + std::to_string(slot.slot_index) +
                                   " exceeded maximum load cycles");
            pimpl_->health_metrics.requires_immediate_attention = true;
        }
    }

    // Check humidity levels
    for (const auto& slot : pimpl_->slots) {
        if (slot.humidity_percent > pimpl_->config.humidity_critical_threshold) {
            recommendations.push_back("Critical humidity in slot " + std::to_string(slot.slot_index));
            pimpl_->health_metrics.requires_immediate_attention = true;
        }
    }

    pimpl_->health_metrics.maintenance_recommendations = recommendations;

    if (!recommendations.empty() && maintenance_callback_) {
        maintenance_callback_(recommendations);
    }
}

void AdvancedAMSSystem::log_filament_usage(int slot_index, double used_length) {
    std::stringstream ss;
    ss << "Slot " << slot_index << " used " << std::fixed << std::setprecision(2)
       << used_length << "mm filament";

    pimpl_->system_logs.push_back(ss.str());

    // Keep only last 1000 logs
    if (pimpl_->system_logs.size() > 1000) {
        pimpl_->system_logs.erase(pimpl_->system_logs.begin());
    }
}

bool AdvancedAMSSystem::validate_configuration(const AMSConfiguration& config) {
    if (config.max_slots <= 0 || config.max_slots > MAX_AMS_SLOTS) {
        return false;
    }

    if (config.humidity_warning_threshold >= config.humidity_critical_threshold) {
        return false;
    }

    if (config.temperature_warning_threshold >= config.temperature_critical_threshold) {
        return false;
    }

    return true;
}

bool AdvancedAMSSystem::validate_filament_data(const AMSFilamentInfo& info) const {
    if (info.material_type.empty()) {
        return false;
    }

    if (info.filament_diameter_mm <= 0.0) {
        return false;
    }

    if (info.density_g_per_cm3 <= 0.0) {
        return false;
    }

    if (info.remaining_length_mm < 0.0) {
        return false;
    }

    return true;
}

bool AdvancedAMSSystem::initiate_recovery_sequence(int slot_index) {
    utils::Logger::instance().info("Initiating recovery sequence for slot " + std::to_string(slot_index));

    // Simulate recovery process
    std::this_thread::sleep_for(std::chrono::milliseconds(500));

    auto& slot = pimpl_->slots[slot_index];

    // Clear minor errors
    if (!slot.errors.empty() && slot.errors.back().find("load_failure") != std::string::npos) {
        slot.errors.pop_back();
        utils::Logger::instance().info("Recovery successful for slot " + std::to_string(slot_index));
        return true;
    }

    // For serious errors like jams, manual intervention might be needed
    utils::Logger::instance().warning("Recovery sequence completed for slot " + std::to_string(slot_index) +
                                     " - manual intervention may be required");

    return false;
}

// AMS Factory Implementation
std::unique_ptr<AdvancedAMSSystem> AMSFactory::create_bambu_ams_system() {
    auto system = std::make_unique<AdvancedAMSSystem>();

    AMSConfiguration config;
    config.max_slots = 4;
    config.supports_humidity_monitoring = true;
    config.supports_temperature_monitoring = true;
    config.supports_filament_detection = true;
    config.supports_automatic_reloading = true;
    config.supports_predictive_maintenance = true;
    config.supports_remote_monitoring = true;
    config.supports_cloud_sync = true;
    config.humidity_warning_threshold = 60.0;
    config.humidity_critical_threshold = 80.0;
    config.temperature_warning_threshold = 40.0;
    config.temperature_critical_threshold = 60.0;
    config.firmware_version = "01.06.00.00";
    config.hardware_version = "AMS-001";
    config.maintenance_interval = std::chrono::hours(500);
    config.max_load_cycles_before_maintenance = 1000;

    if (system->initialize(config)) {
        return system;
    }

    return nullptr;
}

std::unique_ptr<AdvancedAMSSystem> AMSFactory::create_generic_ams_system() {
    auto system = std::make_unique<AdvancedAMSSystem>();

    AMSConfiguration config;
    config.max_slots = 4;
    config.supports_humidity_monitoring = false;
    config.supports_temperature_monitoring = false;
    config.supports_filament_detection = true;
    config.supports_automatic_reloading = false;
    config.supports_predictive_maintenance = false;
    config.supports_remote_monitoring = false;
    config.supports_cloud_sync = false;
    config.humidity_warning_threshold = 70.0;
    config.humidity_critical_threshold = 90.0;
    config.temperature_warning_threshold = 50.0;
    config.temperature_critical_threshold = 70.0;
    config.firmware_version = "1.0.0";
    config.hardware_version = "GENERIC-001";
    config.maintenance_interval = std::chrono::hours(1000);
    config.max_load_cycles_before_maintenance = 500;

    if (system->initialize(config)) {
        return system;
    }

    return nullptr;
}

std::unique_ptr<AdvancedAMSSystem> AMSFactory::create_custom_ams_system(const std::string& config) {
    // Implementation would parse config string and create custom AMS
    utils::Logger::instance().info("Creating custom AMS system with config: " + config);
    return create_generic_ams_system();
}

std::vector<std::string> AMSFactory::get_supported_ams_types() {
    return {"bambu_ams", "generic_ams", "custom_ams"};
}

bool AMSFactory::is_ams_supported(const std::string& ams_type) {
    auto supported = get_supported_ams_types();
    return std::find(supported.begin(), supported.end(), ams_type) != supported.end();
}

AMSConfiguration AMSFactory::get_default_config(const std::string& ams_type) {
    if (ams_type == "bambu_ams") {
        AMSConfiguration config;
        config.max_slots = 4;
        config.supports_humidity_monitoring = true;
        config.supports_temperature_monitoring = true;
        config.supports_predictive_maintenance = true;
        config.firmware_version = "01.06.00.00";
        return config;
    } else {
        AMSConfiguration config;
        config.max_slots = 4;
        config.supports_humidity_monitoring = false;
        config.supports_temperature_monitoring = false;
        config.supports_predictive_maintenance = false;
        config.firmware_version = "1.0.0";
        return config;
    }
}

// AMS Analytics Implementation
double AMSAnalytics::calculate_efficiency_score(const AMSHealthMetrics& metrics) {
    // Calculate efficiency based on multiple factors
    double score = 100.0;

    // Deduct for poor success rate
    score *= metrics.success_rate_percent / 100.0;

    // Deduct for long load times
    if (metrics.average_load_time_seconds > 10.0) {
        score -= (metrics.average_load_time_seconds - 10.0) * 2.0;
    }

    // Deduct for maintenance requirements
    if (metrics.requires_immediate_attention) {
        score -= 20.0;
    }

    return std::max(0.0, std::min(100.0, score));
}

double AMSAnalytics::estimate_remaining_filament_lifetime(const AMSSlotStatus& slot) {
    if (!slot.is_loaded) {
        return 0.0;
    }

    // Estimate based on environmental conditions and usage patterns
    double base_lifetime_months = 12.0; // Base lifetime

    // Adjust for humidity
    double humidity_factor = 1.0 - (slot.humidity_percent / 100.0) * 0.5;

    // Adjust for temperature
    double temp_factor = 1.0 - ((slot.temperature_c - 20.0) / 60.0) * 0.3;

    // Adjust for usage
    double usage_factor = 1.0 - (slot.load_cycle_count / 1000.0) * 0.2;

    return base_lifetime_months * humidity_factor * temp_factor * usage_factor;
}

std::vector<std::string> AMSAnalytics::generate_maintenance_schedule(const AMSHealthMetrics& metrics) {
    std::vector<std::string> schedule;

    if (metrics.requires_immediate_attention) {
        schedule.push_back("Immediate maintenance required");
    } else {
        auto time_until_maintenance = metrics.next_maintenance_due - std::chrono::system_clock::now();
        auto days_until = std::chrono::duration_cast<std::chrono::hours>(time_until_maintenance).count() / 24.0;

        if (days_until < 7) {
            schedule.push_back("Maintenance due within 1 week");
        } else if (days_until < 30) {
            schedule.push_back("Maintenance due within 1 month");
        } else {
            schedule.push_back("Maintenance due in " + std::to_string(static_cast<int>(days_until)) + " days");
        }
    }

    return schedule;
}

std::map<std::string, double> AMSAnalytics::calculate_cost_savings(const std::map<std::string, double>& usage_stats) {
    std::map<std::string, double> savings;

    // Calculate potential savings from optimized usage
    double total_filament_used = 0.0;
    if (usage_stats.count("total_filament_used_mm")) {
        total_filament_used = usage_stats.at("total_filament_used_mm");
    }

    // Assume 10% savings through optimization
    double optimization_savings = total_filament_used * 0.1 * 0.05; // $0.05 per mm
    savings["optimization_savings_usd"] = optimization_savings;

    // Calculate maintenance savings
    double maintenance_savings = 50.0; // $50 per maintenance cycle avoided
    savings["maintenance_savings_usd"] = maintenance_savings;

    return savings;
}

std::string AMSAnalytics::generate_performance_report(const AMSHealthMetrics& metrics,
                                                     const std::vector<AMSSlotStatus>& slots) {
    std::stringstream ss;

    ss << "AMS Performance Report\n";
    ss << "======================\n\n";

    ss << "Overall Health: " << std::fixed << std::setprecision(1)
       << metrics.overall_health_score << "/100\n";
    ss << "Efficiency Score: " << calculate_efficiency_score(metrics) << "/100\n";
    ss << "Success Rate: " << metrics.success_rate_percent << "%\n";
    ss << "Average Load Time: " << metrics.average_load_time_seconds << "s\n";

    int loaded_slots = std::count_if(slots.begin(), slots.end(),
        [](const AMSSlotStatus& s) { return s.is_loaded; });
    ss << "Loaded Slots: " << loaded_slots << "/" << slots.size() << "\n";

    // Calculate total remaining filament
    double total_remaining = 0.0;
    for (const auto& slot : slots) {
        if (slot.is_loaded) {
            total_remaining += slot.filament_info.remaining_length_mm;
        }
    }
    ss << "Total Remaining Filament: " << std::fixed << std::setprecision(0)
       << total_remaining << " mm\n";

    auto maintenance_schedule = generate_maintenance_schedule(metrics);
    ss << "\nMaintenance Schedule:\n";
    for (const auto& item : maintenance_schedule) {
        ss << "  - " << item << "\n";
    }

    return ss.str();
}

bool AMSAnalytics::predict_potential_failures(const AMSHealthMetrics& metrics) {
    // Predict potential failures based on health metrics
    if (metrics.overall_health_score < 50.0) {
        return true;
    }

    if (metrics.success_rate_percent < 90.0) {
        return true;
    }

    if (metrics.power_consumption_watts > 100.0) {
        return true;
    }

    if (metrics.motor_vibration_level > 1.5) {
        return true;
    }

    return false;
}

std::vector<std::string> AMSAnalytics::get_optimization_suggestions(const std::vector<AMSSlotStatus>& slots) {
    std::vector<std::string> suggestions;

    // Analyze slot usage patterns
    std::vector<int> low_usage_slots;
    std::vector<int> high_humidity_slots;
    std::vector<int> high_error_slots;

    for (const auto& slot : slots) {
        if (slot.is_loaded) {
            if (slot.filament_info.remaining_length_mm < 500.0) {
                low_usage_slots.push_back(slot.slot_index);
            }

            if (slot.humidity_percent > 60.0) {
                high_humidity_slots.push_back(slot.slot_index);
            }

            if (!slot.errors.empty()) {
                high_error_slots.push_back(slot.slot_index);
            }
        }
    }

    if (!low_usage_slots.empty()) {
        suggestions.push_back("Consider consolidating materials in slots: " +
                             std::accumulate(low_usage_slots.begin(), low_usage_slots.end(), std::string(),
                                 [](const std::string& a, int b) {
                                     return a + (a.empty() ? "" : ", ") + std::to_string(b);
                                 }));
    }

    if (!high_humidity_slots.empty()) {
        suggestions.push_back("Enable humidity control for slots: " +
                             std::accumulate(high_humidity_slots.begin(), high_humidity_slots.end(), std::string(),
                                 [](const std::string& a, int b) {
                                     return a + (a.empty() ? "" : ", ") + std::to_string(b);
                                 }));
    }

    if (!high_error_slots.empty()) {
        suggestions.push_back("Perform maintenance on error-prone slots: " +
                             std::accumulate(high_error_slots.begin(), high_error_slots.end(), std::string(),
                                 [](const std::string& a, int b) {
                                     return a + (a.empty() ? "" : ", ") + std::to_string(b);
                                 }));
    }

    return suggestions;
}

// Material Database Implementation
bool AMSMaterialDatabase::is_compatible_with_ams(const std::string& material_type) {
    // Most materials are compatible with AMS
    std::vector<std::string> incompatible_materials = {
        "MAGNETIC", "CONDUCTIVE", "SPECIALTY"
    };

    return std::find(incompatible_materials.begin(), incompatible_materials.end(), material_type) ==
           incompatible_materials.end();
}

std::vector<std::string> AMSMaterialDatabase::get_ams_compatible_materials() {
    return {
        "PLA", "PETG", "ABS", "TPU", "ASA", "PC", "PA", "CF", "PVA", "HIPS",
        "Nylon", "PP", "PEEK", "PEKK", "PVDF", "ETFE", "FEP"
    };
}

double AMSMaterialDatabase::get_optimal_humidity(const std::string& material_type) {
    std::map<std::string, double> optimal_humidity = {
        {"PLA", 40.0},
        {"PETG", 45.0},
        {"ABS", 30.0},
        {"TPU", 35.0},
        {"Nylon", 30.0},
        {"PC", 40.0},
        {"PVA", 35.0}
    };

    auto it = optimal_humidity.find(material_type);
    return it != optimal_humidity.end() ? it->second : 40.0;
}

double AMSMaterialDatabase::get_max_temperature(const std::string& material_type) {
    std::map<std::string, double> max_temps = {
        {"PLA", 60.0},
        {"PETG", 80.0},
        {"ABS", 70.0},
        {"TPU", 50.0},
        {"Nylon", 80.0},
        {"PC", 90.0},
        {"PVA", 40.0}
    };

    auto it = max_temps.find(material_type);
    return it != max_temps.end() ? it->second : 60.0;
}

bool AMSMaterialDatabase::requires_special_handling(const std::string& material_type) {
    std::vector<std::string> special_materials = {
        "NYLON", "TPU", "PVA", "PEEK", "PEKK", "CF"
    };

    return std::find(special_materials.begin(), special_materials.end(), material_type) !=
           special_materials.end();
}

std::vector<std::string> AMSMaterialDatabase::get_handling_requirements(const std::string& material_type) {
    if (material_type == "NYLON") {
        return {"Dry before use", "Store in sealed container", "Keep humidity < 30%"};
    } else if (material_type == "TPU") {
        return {"Slow print speeds", "Direct drive recommended", "Keep dry"};
    } else if (material_type == "PVA") {
        return {"Store in sealed bag with desiccant", "Print immediately after opening"};
    } else if (material_type == "CF") {
        return {"Wear nozzle protection", "Hardened nozzle required", "High temperatures"};
    }

    return {};
}

bool AMSMaterialDatabase::validate_material_combination(const std::vector<std::string>& materials) {
    // Check for incompatible combinations
    std::vector<std::string> incompatible_pairs = {
        "PVA,ABS", "PVA,PLA", "TPU,PC"
    };

    for (const auto& pair : incompatible_pairs) {
        size_t comma_pos = pair.find(',');
        if (comma_pos != std::string::npos) {
            std::string mat1 = pair.substr(0, comma_pos);
            std::string mat2 = pair.substr(comma_pos + 1);

            bool has_mat1 = std::find(materials.begin(), materials.end(), mat1) != materials.end();
            bool has_mat2 = std::find(materials.begin(), materials.end(), mat2) != materials.end();

            if (has_mat1 && has_mat2) {
                return false;
            }
        }
    }

    return true;
}

std::map<std::string, double> AMSMaterialDatabase::get_material_properties(const std::string& material_type) {
    std::map<std::string, double> properties;

    // Common material properties
    if (material_type == "PLA") {
        properties = {
            {"density", 1.24},
            {"optimal_temp", 220.0},
            {"bed_temp", 60.0},
            {"max_speed", 80.0},
            {"retraction", 1.0}
        };
    } else if (material_type == "PETG") {
        properties = {
            {"density", 1.27},
            {"optimal_temp", 250.0},
            {"bed_temp", 80.0},
            {"max_speed", 60.0},
            {"retraction", 2.0}
        };
    } else if (material_type == "ABS") {
        properties = {
            {"density", 1.04},
            {"optimal_temp", 270.0},
            {"bed_temp", 100.0},
            {"max_speed", 50.0},
            {"retraction", 3.0}
        };
    } else {
        // Default properties
        properties = {
            {"density", 1.20},
            {"optimal_temp", 220.0},
            {"bed_temp", 60.0},
            {"max_speed", 50.0},
            {"retraction", 1.0}
        };
    }

    return properties;
}

} // namespace multimat
} // namespace engine
} // namespace turbo_snail