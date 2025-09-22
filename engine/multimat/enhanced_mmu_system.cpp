#include "enhanced_mmu_system.hpp"
#include "../../../src/utils/logging.hpp"
#include <sstream>
#include <thread>
#include <chrono>
#include <fstream>
#include <algorithm>
#include <cmath>
#include <random>

namespace turbo_snail {
namespace engine {
namespace multimat {

// EnhancedMMUSystem implementation
EnhancedMMUSystem::EnhancedMMUSystem() : is_running_(false), shutdown_requested_(false) {
    // Initialize to default state
}

EnhancedMMUSystem::~EnhancedMMUSystem() {
    shutdown();
}

bool EnhancedMMUSystem::initialize(const MMUConfiguration& config) {
    if (is_running_) {
        utils::Logger::instance().warning("MMU system already initialized");
        return true;
    }

    utils::Logger::instance().info("Initializing enhanced MMU system");

    // Validate configuration
    if (config.max_slots <= 0 || config.max_slots > MAX_MMU_SLOTS) {
        utils::Logger::instance().error("Invalid number of MMU slots: " + std::to_string(config.max_slots));
        return false;
    }

    // Create implementation
    pimpl_ = std::make_unique<Implementation>();
    pimpl_->config = config;
    pimpl_->is_initialized = true;

    // Initialize systems
    initialize_health_monitoring();
    start_background_tasks();

    is_running_ = true;
    shutdown_requested_ = false;

    utils::Logger::instance().info("Enhanced MMU system initialized successfully with " +
                                  std::to_string(config.max_slots) + " slots");
    return true;
}

bool EnhancedMMUSystem::shutdown() {
    if (!is_running_) {
        return true;
    }

    utils::Logger::instance().info("Shutting down enhanced MMU system");

    shutdown_requested_ = true;
    stop_background_tasks();

    if (pimpl_) {
        pimpl_->is_initialized = false;
        pimpl_.reset();
    }

    is_running_ = false;
    utils::Logger::instance().info("MMU system shutdown completed");
    return true;
}

bool EnhancedMMUSystem::is_initialized() const {
    return pimpl_ && pimpl_->is_initialized;
}

// MMU status and monitoring
MMUHealthMetrics EnhancedMMUSystem::get_health_metrics() const {
    std::lock_guard<std::mutex> lock(health_mutex_);
    if (!pimpl_) return MMUHealthMetrics();

    return pimpl_->health_metrics;
}

std::vector<MMUFilamentStatus> EnhancedMMUSystem::get_all_filament_status() const {
    std::lock_guard<std::mutex> lock(status_mutex_);
    if (!pimpl_) return {};

    std::vector<MMUFilamentStatus> status;
    for (const auto& [slot, filament] : pimpl_->filament_status) {
        status.push_back(filament);
    }
    return status;
}

MMUFilamentStatus EnhancedMMUSystem::get_filament_status(int slot_index) const {
    std::lock_guard<std::mutex> lock(status_mutex_);
    if (!pimpl_) return MMUFilamentStatus();

    auto it = pimpl_->filament_status.find(slot_index);
    if (it != pimpl_->filament_status.end()) {
        return it->second;
    }

    utils::Logger::instance().warning("Filament status not found for slot " + std::to_string(slot_index));
    return MMUFilamentStatus();
}

bool EnhancedMMUSystem::update_filament_status(int slot_index, const MMUFilamentStatus& status) {
    std::lock_guard<std::mutex> lock(status_mutex_);
    if (!pimpl_) return false;

    pimpl_->filament_status[slot_index] = status;
    utils::Logger::instance().info("Updated filament status for slot " + std::to_string(slot_index));

    if (status_callback_) {
        status_callback_(get_all_filament_status());
    }

    return true;
}

// Enhanced bowden compensation
bool EnhancedMMUSystem::configure_bowden_compensation(const MMUBowdenCompensation& config) {
    std::lock_guard<std::mutex> lock(config_mutex_);
    if (!pimpl_) return false;

    pimpl_->bowden_config = config;
    utils::Logger::instance().info("Configured bowden compensation with " +
                                  std::to_string(config.bowden_length_mm) + "mm length");
    return true;
}

double EnhancedMMUSystem::calculate_bowden_compensation(int slot_index, double extrusion_length,
                                                      double print_speed, double temperature) const {
    if (!pimpl_) return extrusion_length;

    const auto& config = pimpl_->bowden_config;
    double compensation = extrusion_length;

    // Base compensation factor
    compensation *= config.compensation_factor;

    // Material-specific compensation
    auto material_it = config.material_specific_factors.find("default");
    if (slot_index < static_cast<int>(pimpl_->filament_status.size())) {
        const auto& status = pimpl_->filament_status.at(slot_index);
        material_it = config.material_specific_factors.find(status.material_type);
    }
    if (material_it != config.material_specific_factors.end()) {
        compensation *= material_it->second;
    }

    // Temperature-based compensation
    auto temp_it = config.temperature_based_factors.find(temperature);
    if (temp_it != config.temperature_based_factors.end()) {
        compensation *= temp_it->second;
    } else {
        // Interpolate between known temperature points
        compensation *= 1.0 + (temperature - 220.0) * 0.001; // Simple linear compensation
    }

    // Speed-based compensation
    double speed_factor = 1.0;
    if (print_speed > 50.0) { // Above 50mm/s
        speed_factor = 1.0 + (print_speed - 50.0) * 0.002;
    }
    compensation *= speed_factor;

    // Pressure advance compensation
    compensation *= config.pressure_advance_factor;

    // Ensure compensation is within reasonable bounds
    compensation = std::min(compensation, extrusion_length * MAX_COMPENSATION_FACTOR);
    compensation = std::max(compensation, extrusion_length * 0.5);

    return compensation;
}

bool EnhancedMMUSystem::apply_adaptive_compensation(int slot_index, double& extrusion_length,
                                                   double print_speed, double temperature) {
    if (!pimpl_) return false;

    // Get historical compensation data
    std::vector<double> history = pimpl_->bowden_config.historical_compensation_values;
    if (history.size() >= 3) {
        // Calculate average and standard deviation
        double sum = std::accumulate(history.begin(), history.end(), 0.0);
        double mean = sum / history.size();

        double variance = 0.0;
        for (double val : history) {
            variance += (val - mean) * (val - mean);
        }
        double std_dev = std::sqrt(variance / history.size());

        // Adjust compensation based on consistency
        double consistency_factor = 1.0;
        if (std_dev < 0.1) { // Very consistent
            consistency_factor = 0.95; // Reduce compensation slightly
        } else if (std_dev > 0.5) { // Inconsistent
            consistency_factor = 1.05; // Increase compensation slightly
        }

        double compensated = calculate_bowden_compensation(slot_index, extrusion_length, print_speed, temperature);
        extrusion_length = compensated * consistency_factor;

        return true;
    }

    // Fallback to basic compensation
    extrusion_length = calculate_bowden_compensation(slot_index, extrusion_length, print_speed, temperature);
    return true;
}

bool EnhancedMMUSystem::learn_compensation_parameters(int slot_index, double actual_used_length,
                                                      double target_length) {
    if (!pimpl_) return false;

    double error = actual_used_length - target_length;
    double error_rate = error / target_length;

    // Update learning with adaptive rate
    double learning_rate = pimpl_->bowden_config.learning_rate;
    if (std::abs(error_rate) > 0.1) { // Large error
        learning_rate *= 2.0; // Learn faster
    }

    // Update compensation factor
    double old_factor = pimpl_->bowden_config.compensation_factor;
    double new_factor = old_factor * (1.0 - error_rate * learning_rate);
    new_factor = std::clamp(new_factor, 0.5, 2.0);

    pimpl_->bowden_config.compensation_factor = new_factor;

    // Store in history
    pimpl_->bowden_config.historical_compensation_values.push_back(error_rate);
    if (pimpl_->bowden_config.historical_compensation_values.size() > 100) {
        pimpl_->bowden_config.historical_compensation_values.erase(
            pimpl_->bowden_config.historical_compensation_values.begin());
    }

    utils::Logger::instance().debug("Learned compensation: " + std::to_string(old_factor) +
                                   " -> " + std::to_string(new_factor) +
                                   " (error: " + std::to_string(error_rate * 100) + "%)");

    return true;
}

bool EnhancedMMUSystem::auto_calibrate_bowden_compensation() {
    if (!pimpl_) return false;

    utils::Logger::instance().info("Starting auto-calibration of bowden compensation");

    // This would perform actual calibration by running test patterns
    // For now, simulate calibration process
    std::this_thread::sleep_for(std::chrono::milliseconds(2000));

    // Update calibration data
    pimpl_->bowden_config.auto_calibration_enabled = true;
    pimpl_->bowden_config.compensation_factor = 1.15; // Example calibrated value

    utils::Logger::instance().info("Bowden compensation auto-calibration completed");
    return true;
}

std::map<std::string, double> EnhancedMMUSystem::get_compensation_factors() const {
    if (!pimpl_) return {};

    std::map<std::string, double> factors;
    const auto& config = pimpl_->bowden_config;

    factors["base_compensation"] = config.compensation_factor;
    factors["pressure_advance"] = config.pressure_advance_factor;
    factors["retraction_compensation"] = config.retraction_compensation_mm;
    factors["learning_rate"] = config.learning_rate;

    // Add material-specific factors
    for (const auto& [material, factor] : config.material_specific_factors) {
        factors["material_" + material] = factor;
    }

    return factors;
}

// Failure detection and recovery
bool EnhancedMMUSystem::configure_failure_recovery(const MMUFailureRecovery& config) {
    std::lock_guard<std::mutex> lock(config_mutex_);
    if (!pimpl_) return false;

    pimpl_->recovery_config = config;
    utils::Logger::instance().info("Configured failure recovery with " +
                                  std::to_string(config.max_recovery_attempts) + " max attempts");
    return true;
}

bool EnhancedMMUSystem::detect_filament_jam(int slot_index) const {
    if (!pimpl_) return false;

    auto it = pimpl_->filament_status.find(slot_index);
    if (it == pimpl_->filament_status.end()) return false;

    const auto& status = it->second;

    // Check for jam indicators
    if (status.is_jammed) return true;

    // Analyze load failure pattern
    if (status.load_failure_count > 3 &&
        status.average_load_time_seconds > 10.0) {
        return true;
    }

    // Check for unusual force requirements (simulated)
    std::random_device rd;
    std::mt19937 gen(rd());
    std::normal_distribution<> force_dist(100.0, 20.0);
    double simulated_force = force_dist(gen);

    if (simulated_force > 150.0) { // Unusually high force
        return true;
    }

    return false;
}

bool EnhancedMMUSystem::detect_filament_runout(int slot_index) const {
    if (!pimpl_) return false;

    auto it = pimpl_->filament_status.find(slot_index);
    if (it == pimpl_->filament_status.end()) return false;

    const auto& status = it->second;

    // Check for runout indicators
    if (status.has_runout) return true;

    // Check filament length
    if (status.filament_length_remaining_mm < 100.0) { // Less than 100mm remaining
        return true;
    }

    // Simulate runout sensor
    std::random_device rd;
    std::mt19937 gen(rd());
    std::bernoulli_distribution runout_dist(0.02); // 2% chance of runout
    return runout_dist(gen);
}

bool EnhancedMMUSystem::detect_selector_misalignment() const {
    if (!pimpl_) return false;

    // Simulate selector position checking
    std::random_device rd;
    std::mt19937 gen(rd());
    std::normal_distribution<> selector_dist(0.0, 0.5); // Standard deviation in mm

    double position_error = std::abs(selector_dist(gen));
    return position_error > 2.0; // More than 2mm error
}

bool EnhancedMMUSystem::detect_idler_misalignment() const {
    if (!pimpl_) return false;

    // Simulate idler position checking
    std::random_device rd;
    std::mt19937 gen(rd());
    std::normal_distribution<> idler_dist(0.0, 0.3); // Standard deviation in mm

    double position_error = std::abs(idler_dist(gen));
    return position_error > 1.5; // More than 1.5mm error
}

bool EnhancedMMUSystem::handle_load_failure(int slot_index) {
    if (!pimpl_) return false;

    utils::Logger::instance().warning("Handling load failure for slot " + std::to_string(slot_index));

    // Update failure count
    auto& status = pimpl_->filament_status[slot_index];
    status.load_failure_count++;
    status.last_error_time = std::chrono::system_clock::now();

    // Classify error type
    std::string error_type = classify_error_type(status.error_message);

    // Execute recovery strategy
    bool recovery_success = execute_recovery_strategy(error_type, slot_index);

    // Notify callback
    if (error_callback_) {
        error_callback_(slot_index, "Load failure: " + status.error_message);
    }

    return recovery_success;
}

bool EnhancedMMUSystem::handle_unload_failure(int slot_index) {
    if (!pimpl_) return false;

    utils::Logger::instance().warning("Handling unload failure for slot " + std::to_string(slot_index));

    // Update failure count
    auto& status = pimpl_->filament_status[slot_index];
    status.unload_failure_count++;
    status.last_error_time = std::chrono::system_clock::now();

    // Classify error type
    std::string error_type = classify_error_type(status.error_message);

    // Execute recovery strategy
    bool recovery_success = execute_recovery_strategy(error_type, slot_index);

    // Notify callback
    if (error_callback_) {
        error_callback_(slot_index, "Unload failure: " + status.error_message);
    }

    return recovery_success;
}

bool EnhancedMMUSystem::handle_tool_change_failure(int from_tool, int to_tool) {
    if (!pimpl_) return false;

    utils::Logger::instance().warning("Handling tool change failure from " +
                                    std::to_string(from_tool) + " to " + std::to_string(to_tool));

    // Simulate tool change recovery
    std::string error_type = "tool_change_misalignment";
    bool recovery_success = execute_recovery_strategy(error_type, to_tool);

    // Notify callback
    if (error_callback_) {
        error_callback_(to_tool, "Tool change failure from " + std::to_string(from_tool));
    }

    return recovery_success;
}

bool EnhancedMMUSystem::execute_recovery_strategy(const std::string& error_type, int slot_index) {
    if (!pimpl_) return false;

    const auto& config = pimpl_->recovery_config;

    // Check if auto recovery is enabled
    if (!config.auto_recovery_enabled) {
        utils::Logger::instance().warning("Auto recovery disabled, manual intervention required");
        return false;
    }

    // Check max recovery attempts
    auto& attempts = pimpl_->recovery_attempts[error_type];
    if (attempts >= config.max_recovery_attempts) {
        utils::Logger::instance().error("Max recovery attempts reached for " + error_type);
        return false;
    }

    attempts++;

    // Execute specific recovery strategy
    bool success = false;

    if (error_type == "load_failure") {
        success = attempt_load_recovery(slot_index);
    } else if (error_type == "unload_failure") {
        success = attempt_unload_recovery(slot_index);
    } else if (error_type == "tool_change_misalignment") {
        success = attempt_tool_change_recovery(-1, slot_index); // from_tool not known
    } else if (error_type == "filament_jam") {
        success = attempt_jam_recovery(slot_index);
    } else {
        // Generic recovery
        utils::Logger::instance().info("Attempting generic recovery for " + error_type);
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
        success = true; // Simulate success
    }

    // Update recovery statistics
    if (success) {
        config.recovery_success_counts[error_type]++;
        utils::Logger::instance().info("Recovery successful for " + error_type);
    } else {
        config.recovery_failure_counts[error_type]++;
        utils::Logger::instance().error("Recovery failed for " + error_type);
    }

    // Notify callback
    if (recovery_callback_) {
        recovery_callback_(slot_index, error_type, success);
    }

    return success;
}

bool EnhancedMMUSystem::emergency_stop() {
    if (!pimpl_) return false;

    utils::Logger::instance().error("EMERGENCY STOP triggered");

    // Execute emergency procedures
    execute_emergency_procedures();

    // Update status
    pimpl_->health_metrics.requires_immediate_attention = true;
    pimpl_->health_metrics.critical_issues.push_back("Emergency stop triggered");

    // Notify callback
    if (error_callback_) {
        error_callback_(-1, "EMERGENCY STOP");
    }

    return true;
}

bool EnhancedMMUSystem::reset_from_emergency() {
    if (!pimpl_) return false;

    utils::Logger::instance().info("Resetting from emergency stop");

    // Clear emergency state
    pimpl_->health_metrics.requires_immediate_attention = false;
    pimpl_->health_metrics.critical_issues.clear();

    // Reset recovery attempts
    pimpl_->recovery_attempts.clear();

    // Re-initialize systems
    initialize_health_monitoring();

    utils::Logger::instance().info("Emergency reset completed");
    return true;
}

std::vector<std::string> EnhancedMMUSystem::get_active_errors() const {
    if (!pimpl_) return {};

    std::vector<std::string> errors;

    // Check for critical issues
    for (const auto& issue : pimpl_->health_metrics.critical_issues) {
        errors.push_back("CRITICAL: " + issue);
    }

    // Check filament status for errors
    for (const auto& [slot, status] : pimpl_->filament_status) {
        if (status.is_jammed) {
            errors.push_back("Jam in slot " + std::to_string(slot));
        }
        if (status.has_runout) {
            errors.push_back("Runout in slot " + std::to_string(slot));
        }
        if (!status.error_message.empty()) {
            errors.push_back("Slot " + std::to_string(slot) + ": " + status.error_message);
        }
    }

    return errors;
}

// Advanced MMU operations
bool EnhancedMMUSystem::optimized_tool_change(int from_tool, int to_tool, double purge_volume) {
    if (!pimpl_) return false;

    utils::Logger::instance().info("Optimized tool change from " + std::to_string(from_tool) +
                                  " to " + std::to_string(to_tool));

    // Calculate optimal parameters
    double optimal_purge = purge_volume;
    if (pimpl_->bowden_config.adaptive_compensation_enabled) {
        optimal_purge *= 1.1; // 10% extra for safety
    }

    // Execute optimized sequence
    bool success = true;

    // Step 1: Retract from current tool
    if (from_tool >= 0) {
        // Simulate retraction
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }

    // Step 2: Move selector to new tool
    // Simulate selector movement
    std::this_thread::sleep_for(std::chrono::milliseconds(800));

    // Step 3: Engage idler
    // Simulate idler engagement
    std::this_thread::sleep_for(std::chrono::milliseconds(300));

    // Step 4: Load new filament
    success = smart_filament_load(to_tool, optimal_purge);

    // Step 5: Purge if needed
    if (success && optimal_purge > 0) {
        success = precision_purge(to_tool, optimal_purge, 25.0); // 25mm/s purge speed
    }

    return success;
}

bool EnhancedMMUSystem::smart_filament_load(int slot_index, double target_length) {
    if (!pimpl_) return false;

    utils::Logger::instance().info("Smart filament load for slot " + std::to_string(slot_index));

    // Check if filament is available
    auto it = pimpl_->filament_status.find(slot_index);
    if (it == pimpl_->filament_status.end() || !it->second.is_available) {
        utils::Logger::instance().error("Filament not available in slot " + std::to_string(slot_index));
        return false;
    }

    auto start_time = std::chrono::system_clock::now();

    // Simulate smart loading with monitoring
    bool loading = true;
    double loaded_length = 0.0;
    const double load_speed = 15.0; // mm/s
    const double check_interval = 0.1; // seconds

    while (loading && loaded_length < target_length) {
        // Check for jams
        if (detect_filament_jam(slot_index)) {
            it->second.is_jammed = true;
            it->second.error_message = "Jam detected during loading";
            return handle_load_failure(slot_index);
        }

        // Check for runout
        if (detect_filament_runout(slot_index)) {
            it->second.has_runout = true;
            it->second.error_message = "Runout detected during loading";
            return handle_load_failure(slot_index);
        }

        // Simulate loading progress
        std::this_thread::sleep_for(std::chrono::milliseconds(static_cast<int>(check_interval * 1000)));
        loaded_length += load_speed * check_interval;

        // Check timeout
        auto current_time = std::chrono::system_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(current_time - start_time);
        if (elapsed.count() > 30) { // 30 second timeout
            it->second.error_message = "Load timeout";
            return handle_load_failure(slot_index);
        }
    }

    // Update status
    auto end_time = std::chrono::system_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

    it->second.last_load_time = end_time;
    it->second.average_load_time_seconds =
        (it->second.average_load_time_seconds * 0.8) + (duration.count() / 1000.0 * 0.2);

    it->second.filament_length_remaining_mm -= target_length;
    it->second.is_loaded = true;

    utils::Logger::instance().info("Smart load completed in " + std::to_string(duration.count() / 1000.0) + "s");
    return true;
}

bool EnhancedMMUSystem::smart_filament_unload(int slot_index) {
    if (!pimpl_) return false;

    utils::Logger::instance().info("Smart filament unload for slot " + std::to_string(slot_index));

    auto it = pimpl_->filament_status.find(slot_index);
    if (it == pimpl_->filament_status.end()) {
        utils::Logger::instance().error("Filament status not found for slot " + std::to_string(slot_index));
        return false;
    }

    auto start_time = std::chrono::system_clock::now();

    // Simulate smart unloading
    bool unloading = true;
    double unload_duration = 0.0;
    const double max_unload_time = 15.0; // seconds
    const double check_interval = 0.1; // seconds

    while (unloading && unload_duration < max_unload_time) {
        // Check for jams
        if (detect_filament_jam(slot_index)) {
            it->second.is_jammed = true;
            it->second.error_message = "Jam detected during unloading";
            return handle_unload_failure(slot_index);
        }

        // Simulate unloading progress
        std::this_thread::sleep_for(std::chrono::milliseconds(static_cast<int>(check_interval * 1000)));
        unload_duration += check_interval;

        // Check if unload complete (simulated)
        if (unload_duration > 8.0) { // Assume complete after 8 seconds
            unloading = false;
        }
    }

    // Update status
    auto end_time = std::chrono::system_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

    it->second.last_load_time = end_time;
    it->second.average_unload_time_seconds =
        (it->second.average_unload_time_seconds * 0.8) + (duration.count() / 1000.0 * 0.2);

    it->second.is_loaded = false;

    utils::Logger::instance().info("Smart unload completed in " + std::to_string(duration.count() / 1000.0) + "s");
    return true;
}

bool EnhancedMMUSystem::precision_purge(int tool_index, double purge_volume, double purge_speed) {
    if (!pimpl_) return false;

    utils::Logger::instance().info("Precision purge for tool " + std::to_string(tool_index) +
                                  " volume: " + std::to_string(purge_volume) + "mm³");

    // Calculate purge length
    double filament_diameter = 1.75; // mm
    if (tool_index < static_cast<int>(pimpl_->filament_status.size())) {
        filament_diameter = pimpl_->filament_status[tool_index].filament_diameter_mm;
    }

    double purge_length = purge_volume / (3.14159 * (filament_diameter / 2) * (filament_diameter / 2));

    // Apply bowden compensation
    if (pimpl_->bowden_config.supports_bowden_compensation) {
        purge_length = calculate_bowden_compensation(tool_index, purge_length, purge_speed, 220.0);
    }

    // Simulate precision purging
    std::this_thread::sleep_for(std::chrono::milliseconds(static_cast<int>(purge_length / purge_speed * 1000)));

    utils::Logger::instance().info("Precision purge completed");
    return true;
}

// Private helper methods
void EnhancedMMUSystem::initialize_health_monitoring() {
    if (!pimpl_) return;

    // Initialize health metrics
    pimpl_->health_metrics = MMUHealthMetrics();
    pimpl_->health_metrics.overall_health_score = 100.0;
    pimpl_->health_metrics.mechanical_wear_level = 0.0;
    pimpl_->health_metrics.success_rate_percent = 100.0;
    pimpl_->health_metrics.next_maintenance_due =
        std::chrono::system_clock::now() + pimpl_->config.maintenance_interval;

    // Initialize filament status
    for (int i = 0; i < pimpl_->config.max_slots; i++) {
        MMUFilamentStatus status;
        status.slot_index = i;
        status.is_loaded = false;
        status.is_available = true;
        status.filament_length_remaining_mm = 1000000.0; // 1km default
        status.filament_diameter_mm = 1.75;
        status.material_type = "PLA";
        status.color_hex = "#FFFFFF";
        status.temperature_coefficient = 1.0;
        status.flow_rate_compensation = 1.0;
        status.is_jammed = false;
        status.has_runout = false;
        status.load_failure_count = 0;
        status.unload_failure_count = 0;
        status.average_load_time_seconds = 5.0;
        status.average_unload_time_seconds = 4.0;

        pimpl_->filament_status[i] = status;
    }

    // Initialize bowden compensation
    pimpl_->bowden_config = MMUBowdenCompensation();
    pimpl_->bowden_config.bowden_length_mm = pimpl_->config.bowden_tube_length_mm;
    pimpl_->bowden_config.compensation_factor = 1.1;
    pimpl_->bowden_config.pressure_advance_factor = 1.05;
    pimpl_->bowden_config.retraction_compensation_mm = 0.8;
    pimpl_->bowden_config.extra_prime_amount_mm3 = 5.0;
    pimpl_->bowden_config.adaptive_compensation_enabled = true;
    pimpl_->bowden_config.learning_rate = 0.1;
    pimpl_->bowden_config.auto_calibration_enabled = false;

    // Initialize failure recovery
    pimpl_->recovery_config = MMUFailureRecovery();
    pimpl_->recovery_config.auto_recovery_enabled = true;
    pimpl_->recovery_config.max_recovery_attempts = 3;
    pimpl_->recovery_config.recovery_timeout_seconds = 30.0;
    pimpl_->recovery_config.supported_recovery_strategies = {
        "retry", "reverse_and_retry", "purge_and_retry", "manual_intervention"
    };
    pimpl_->recovery_config.success_rate_threshold = 0.8;
    pimpl_->recovery_config.emergency_stop_on_critical = true;

    utils::Logger::instance().info("Health monitoring initialized");
}

void EnhancedMMUSystem::start_background_tasks() {
    if (!pimpl_) return;

    // Start background threads
    health_thread_ = std::thread(&EnhancedMMUSystem::health_monitoring_task, this);
    monitoring_thread_ = std::thread(&EnhancedMMUSystem::filament_monitoring_task, this);
    predictive_thread_ = std::thread(&EnhancedMMUSystem::predictive_analysis_task, this);
    queue_thread_ = std::thread(&EnhancedMMUSystem::queue_processing_task, this);
    learning_thread_ = std::thread(&EnhancedMMUSystem::compensation_learning_task, this);

    utils::Logger::instance().info("Background tasks started");
}

void EnhancedMMUSystem::stop_background_tasks() {
    if (!pimpl_) return;

    shutdown_requested_ = true;

    // Wait for threads to finish
    if (health_thread_.joinable()) health_thread_.join();
    if (monitoring_thread_.joinable()) monitoring_thread_.join();
    if (predictive_thread_.joinable()) predictive_thread_.join();
    if (queue_thread_.joinable()) queue_thread_.join();
    if (learning_thread_.joinable()) learning_thread_.join();

    utils::Logger::instance().info("Background tasks stopped");
}

void EnhancedMMUSystem::health_monitoring_task() {
    while (!shutdown_requested_) {
        std::this_thread::sleep_for(std::chrono::seconds(10));

        if (!pimpl_) continue;

        update_health_metrics();
        check_predictive_maintenance();

        if (health_callback_) {
            health_callback_(pimpl_->health_metrics);
        }
    }
}

void EnhancedMMUSystem::filament_monitoring_task() {
    while (!shutdown_requested_) {
        std::this_thread::sleep_for(std::chrono::seconds(2));

        if (!pimpl_) continue;

        // Monitor all filament slots
        for (auto& [slot, status] : pimpl_->filament_status) {
            if (status.is_loaded) {
                // Check for jams and runouts
                if (detect_filament_jam(slot)) {
                    status.is_jammed = true;
                    status.error_message = "Jam detected by monitoring";
                    if (error_callback_) error_callback_(slot, "Jam detected");
                }

                if (detect_filament_runout(slot)) {
                    status.has_runout = true;
                    status.error_message = "Runout detected by monitoring";
                    if (error_callback_) error_callback_(slot, "Runout detected");
                }
            }
        }

        if (status_callback_) {
            status_callback_(get_all_filament_status());
        }
    }
}

void EnhancedMMUSystem::predictive_analysis_task() {
    while (!shutdown_requested_) {
        std::this_thread::sleep_for(std::chrono::minutes(5));

        if (!pimpl_) continue;

        // Analyze wear patterns and predict maintenance needs
        predict_maintenance_needs();
        analyze_failure_patterns();

        utils::Logger::instance().debug("Predictive analysis completed");
    }
}

void EnhancedMMUSystem::queue_processing_task() {
    while (!shutdown_requested_) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));

        if (!pimpl_) continue;

        process_operation_queue();
    }
}

void EnhancedMMUSystem::compensation_learning_task() {
    while (!shutdown_requested_) {
        std::this_thread::sleep_for(std::chrono::seconds(30));

        if (!pimpl_) continue;

        // Continuously optimize compensation parameters
        optimize_compensation_parameters();

        utils::Logger::instance().debug("Compensation learning completed");
    }
}

// Additional helper method implementations
bool EnhancedMMUSystem::attempt_jam_recovery(int slot_index) {
    utils::Logger::instance().info("Attempting jam recovery for slot " + std::to_string(slot_index));

    // Try reverse movement
    std::this_thread::sleep_for(std::chrono::milliseconds(500));

    // Try forward movement with increased force
    std::this_thread::sleep_for(std::chrono::milliseconds(800));

    // Check if jam cleared
    auto& status = pimpl_->filament_status[slot_index];
    if (!detect_filament_jam(slot_index)) {
        status.is_jammed = false;
        status.error_message.clear();
        utils::Logger::instance().info("Jam recovery successful");
        return true;
    }

    utils::Logger::instance().error("Jam recovery failed");
    return false;
}

void EnhancedMMUSystem::update_health_metrics() {
    if (!pimpl_) return;

    auto& metrics = pimpl_->health_metrics;

    // Calculate overall health score
    double mechanical_score = 100.0 - (metrics.mechanical_wear_level * 2.0);
    double success_score = metrics.success_rate_percent;
    double sensor_score = (metrics.selector_accuracy_percent + metrics.idler_accuracy_percent) / 2.0;

    metrics.overall_health_score = (mechanical_score + success_score + sensor_score) / 3.0;
    metrics.overall_health_score = std::clamp(metrics.overall_health_score, 0.0, 100.0);

    // Update maintenance recommendations
    if (metrics.overall_health_score < 70.0) {
        metrics.maintenance_recommendations.push_back("Schedule maintenance soon");
    }

    if (metrics.overall_health_score < 50.0) {
        metrics.requires_immediate_attention = true;
        metrics.critical_issues.push_back("Low health score - immediate maintenance required");
    }
}

void EnhancedMMUSystem::check_predictive_maintenance() {
    if (!pimpl_) return;

    auto& metrics = pimpl_->health_metrics;
    auto now = std::chrono::system_clock::now();

    // Check if maintenance is due
    if (now >= metrics.next_maintenance_due) {
        metrics.maintenance_recommendations.push_back("Scheduled maintenance due");
        metrics.requires_immediate_attention = true;
    }

    // Check operation counts
    if (metrics.total_operations > 10000) {
        metrics.maintenance_recommendations.push_back("High operation count - inspect mechanical components");
    }
}

std::string EnhancedMMUSystem::classify_error_type(const std::string& error_message) const {
    if (error_message.find("jam") != std::string::npos) return "filament_jam";
    if (error_message.find("runout") != std::string::npos) return "filament_runout";
    if (error_message.find("load") != std::string::npos) return "load_failure";
    if (error_message.find("unload") != std::string::npos) return "unload_failure";
    if (error_message.find("selector") != std::string::npos) return "selector_misalignment";
    if (error_message.find("idler") != std::string::npos) return "idler_misalignment";
    if (error_message.find("timeout") != std::string::npos) return "timeout";
    return "unknown";
}

bool EnhancedMMUSystem::execute_emergency_procedures() {
    utils::Logger::instance().info("Executing emergency procedures");

    // Stop all operations
    if (pimpl_) {
        pimpl_->operation_queue.clear();
    }

    // Emergency retract (simulated)
    std::this_thread::sleep_for(std::chrono::milliseconds(500));

    // Disengage selector and idler
    std::this_thread::sleep_for(std::chrono::milliseconds(300));

    utils::Logger::instance().info("Emergency procedures completed");
    return true;
}

bool EnhancedMMUSystem::process_operation_queue() {
    if (!pimpl_ || pimpl_->operation_queue.empty()) return true;

    // Process operations in queue
    auto operation = pimpl_->operation_queue.front();

    // Validate operation
    if (!validate_operation(operation)) {
        utils::Logger::instance().error("Invalid operation in queue");
        pimpl_->operation_queue.pop_front();
        return false;
    }

    // Execute operation (simulated)
    bool success = true;
    auto start_time = std::chrono::system_clock::now();

    switch (operation.operation_type) {
        case MMUOperationType::LOAD_FILAMENT:
            success = smart_filament_load(operation.slot_index, operation.parameter);
            break;
        case MMUOperationType::UNLOAD_FILAMENT:
            success = smart_filament_unload(operation.slot_index);
            break;
        case MMUOperationType::CHANGE_TOOL:
            success = optimized_tool_change(operation.from_tool, operation.to_tool, operation.parameter);
            break;
        default:
            utils::Logger::instance().warning("Unsupported operation type");
            success = false;
            break;
    }

    // Update statistics
    log_operation_result(operation, success);

    // Remove from queue
    pimpl_->operation_queue.pop_front();

    // Notify callback
    if (operation_callback_) {
        operation_callback_(operation, success);
    }

    return success;
}

bool EnhancedMMUSystem::validate_operation(const MMUOperation& operation) const {
    // Validate slot index
    if (operation.slot_index >= pimpl_->config.max_slots) {
        return false;
    }

    // Validate tool indices
    if (operation.from_tool >= pimpl_->config.max_tools) {
        return false;
    }
    if (operation.to_tool >= pimpl_->config.max_tools) {
        return false;
    }

    return true;
}

void EnhancedMMUSystem::log_operation_result(const MMUOperation& operation, bool success) {
    if (!pimpl_) return;

    auto& metrics = pimpl_->health_metrics;
    metrics.total_operations++;

    if (success) {
        metrics.successful_operations++;
    } else {
        metrics.failed_operations++;
    }

    metrics.success_rate_percent = (static_cast<double>(metrics.successful_operations) /
                                   static_cast<double>(metrics.total_operations)) * 100.0;
}

// MMUFactory implementation
std::unique_ptr<EnhancedMMUSystem> MMUFactory::create_prusa_mmu3_system() {
    auto system = std::make_unique<EnhancedMMUSystem>();

    MMUConfiguration config;
    config.max_slots = 5;
    config.supports_selector_sensor = true;
    config.supports_idler_sensor = true;
    config.supports_filament_runout = true;
    config.supports_jam_detection = true;
    config.supports_bowden_compensation = true;
    config.supports_pressure_advance = true;
    config.supports_automatic_recovery = true;
    config.bowden_tube_length_mm = 350.0;
    config.max_filament_diameter_mm = 1.75;
    config.min_filament_diameter_mm = 1.75;
    config.supported_materials = {"PLA", "PETG", "ABS", "ASA", "FLEX", "PC"};
    config.firmware_version = "3.0.1";
    config.maintenance_interval = std::chrono::hours(200);

    system->initialize(config);
    return system;
}

std::unique_ptr<EnhancedMMUSystem> MMUFactory::create_prusa_mmu2s_system() {
    auto system = std::make_unique<EnhancedMMUSystem>();

    MMUConfiguration config;
    config.max_slots = 5;
    config.supports_selector_sensor = true;
    config.supports_idler_sensor = true;
    config.supports_filament_runout = true;
    config.supports_jam_detection = false; // MMU2S has limited jam detection
    config.supports_bowden_compensation = true;
    config.supports_pressure_advance = false;
    config.supports_automatic_recovery = true;
    config.bowden_tube_length_mm = 380.0;
    config.max_filament_diameter_mm = 1.75;
    config.min_filament_diameter_mm = 1.75;
    config.supported_materials = {"PLA", "PETG", "ABS"};
    config.firmware_version = "1.0.6";
    config.maintenance_interval = std::chrono::hours(150);

    system->initialize(config);
    return system;
}

std::unique_ptr<EnhancedMMUSystem> MMUFactory::create_generic_mmu_system() {
    auto system = std::make_unique<EnhancedMMUSystem>();

    MMUConfiguration config;
    config.max_slots = 4;
    config.supports_selector_sensor = false;
    config.supports_idler_sensor = false;
    config.supports_filament_runout = true;
    config.supports_jam_detection = false;
    config.supports_bowden_compensation = true;
    config.supports_pressure_advance = false;
    config.supports_automatic_recovery = true;
    config.bowden_tube_length_mm = 400.0;
    config.max_filament_diameter_mm = 1.75;
    config.min_filament_diameter_mm = 1.75;
    config.supported_materials = {"PLA", "PETG", "ABS"};
    config.firmware_version = "generic";
    config.maintenance_interval = std::chrono::hours(100);

    system->initialize(config);
    return system;
}

std::unique_ptr<EnhancedMMUSystem> MMUFactory::create_custom_mmu_system(const std::string& config) {
    // Parse custom configuration and create system
    // For now, return generic system
    return create_generic_mmu_system();
}

std::vector<std::string> MMUFactory::get_supported_mmu_types() {
    return {"Prusa MMU3S", "Prusa MMU2S", "Generic MMU"};
}

bool MMUFactory::is_mmu_supported(const std::string& mmu_type) {
    auto supported = get_supported_mmu_types();
    return std::find(supported.begin(), supported.end(), mmu_type) != supported.end();
}

MMUConfiguration MMUFactory::get_default_config(const std::string& mmu_type) {
    if (mmu_type == "Prusa MMU3S") {
        MMUConfiguration config;
        config.max_slots = 5;
        config.supports_selector_sensor = true;
        config.supports_idler_sensor = true;
        config.bowden_tube_length_mm = 350.0;
        return config;
    } else if (mmu_type == "Prusa MMU2S") {
        MMUConfiguration config;
        config.max_slots = 5;
        config.bowden_tube_length_mm = 380.0;
        return config;
    }

    // Generic default
    MMUConfiguration config;
    config.max_slots = 4;
    config.bowden_tube_length_mm = 400.0;
    return config;
}

// MMUAnalytics implementation
double MMUAnalytics::calculate_reliability_score(const MMUHealthMetrics& metrics) {
    double score = metrics.success_rate_percent * 0.7;
    score += (100.0 - metrics.mechanical_wear_level) * 0.2;
    score += (metrics.selector_accuracy_percent + metrics.idler_accuracy_percent) * 0.05;
    score += metrics.filament_sensor_reliability * 0.05;

    return std::clamp(score, 0.0, 100.0);
}

std::vector<std::string> MMUAnalytics::generate_maintenance_schedule(const MMUHealthMetrics& metrics) {
    std::vector<std::string> schedule;

    if (metrics.overall_health_score < 80.0) {
        schedule.push_back("Inspect mechanical components");
    }

    if (metrics.selector_accuracy_percent < 95.0) {
        schedule.push_back("Calibrate selector sensor");
    }

    if (metrics.idler_accuracy_percent < 95.0) {
        schedule.push_back("Calibrate idler sensor");
    }

    auto now = std::chrono::system_clock::now();
    auto time_until_maintenance = std::chrono::duration_cast<std::chrono::hours>(
        metrics.next_maintenance_due - now);

    if (time_until_maintenance.count() < 24) { // Less than 24 hours
        schedule.push_back("Scheduled maintenance due");
    }

    return schedule;
}

// MMUMaterialDatabase implementation
bool MMUMaterialDatabase::is_compatible_with_mmu(const std::string& material_type) {
    static const std::vector<std::string> compatible_materials = {
        "PLA", "PETG", "ABS", "ASA", "FLEX", "PC", "PA", "HIPS"
    };

    return std::find(compatible_materials.begin(), compatible_materials.end(), material_type)
           != compatible_materials.end();
}

std::vector<std::string> MMUMaterialDatabase::get_mmu_compatible_materials() {
    return {"PLA", "PETG", "ABS", "ASA", "FLEX", "PC", "PA", "HIPS", "PVA"};
}

double MMUMaterialDatabase::get_optimal_bowden_compensation(const std::string& material_type) {
    static const std::map<std::string, double> compensation_factors = {
        {"PLA", 1.05},
        {"PETG", 1.10},
        {"ABS", 1.12},
        {"ASA", 1.11},
        {"FLEX", 1.20},
        {"PC", 1.15},
        {"PA", 1.18},
        {"HIPS", 1.08}
    };

    auto it = compensation_factors.find(material_type);
    return it != compensation_factors.end() ? it->second : 1.10;
}

bool MMUMaterialDatabase::validate_material_combination_for_mmu(const std::vector<std::string>& materials) {
    // Check for incompatible combinations
    static const std::vector<std::vector<std::string>> incompatible_combinations = {
        {"FLEX", "PLA"},  // Flexible and rigid materials
        {"FLEX", "PETG"},
        {"FLEX", "ABS"}
    };

    for (const auto& combo : incompatible_combinations) {
        bool has_first = std::find(materials.begin(), materials.end(), combo[0]) != materials.end();
        bool has_second = std::find(materials.begin(), materials.end(), combo[1]) != materials.end();

        if (has_first && has_second) {
            return false;
        }
    }

    return true;
}

// Implementation structure
struct EnhancedMMUSystem::Implementation {
    MMUConfiguration config;
    MMUBowdenCompensation bowden_config;
    MMUFailureRecovery recovery_config;
    MMUHealthMetrics health_metrics;
    std::map<int, MMUFilamentStatus> filament_status;
    std::map<std::string, int> recovery_attempts;
    std::deque<MMUOperation> operation_queue;
    bool is_initialized = false;
};

} // namespace multimat
} // namespace engine
} // namespace turbo_snail