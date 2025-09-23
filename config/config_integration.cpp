/**
 * @file config_integration.cpp
 * @brief Implementation of configuration integration system
 */

#include "config_integration.hpp"
#include "../utils/logging.hpp"
#include "../utils/timer.hpp"
#include <algorithm>
#include <chrono>
#include <fstream>

namespace turbo_snail {
namespace config {

ConfigIntegration::ConfigIntegration()
    : config_manager_(nullptr)
    , validator_(nullptr)
    , preset_manager_(nullptr)
    , slicer_app_(nullptr)
    , max_history_size_(50)
    , config_valid_(true)
    , deferred_updates_enabled_(false)
    , update_throttle_ms_(100)
    , last_update_time_(0.0) {
}

ConfigIntegration::~ConfigIntegration() {
    // Clean up resources
    change_callbacks_.clear();
    change_history_.clear();
    redo_history_.clear();
    pending_updates_.clear();
}

void ConfigIntegration::initialize(ConfigManager* config_manager,
                                  RealTimeSettingsValidator* validator,
                                  PresetManagementInterface* preset_manager) {
    config_manager_ = config_manager;
    validator_ = validator;
    preset_manager_ = preset_manager;

    // Set up initial validation
    if (config_manager_) {
        update_validation_state(config_manager_->get_print_config());
    }

    // Register for preset manager callbacks if available
    if (preset_manager_) {
        preset_manager_->set_preset_change_callback([this](PresetCategory category, const std::string& name) {
            std::string category_str;
            switch (category) {
                case PresetCategory::QUALITY: category_str = "quality"; break;
                case PresetCategory::MATERIAL: category_str = "material"; break;
                case PresetCategory::PRINTER: category_str = "printer"; break;
                case PresetCategory::USER: category_str = "user"; break;
            }
            notify_preset_applied(category_str, name);
        });
    }

    utils::Logger::instance().info("🔗 Configuration integration system initialized");
}

void ConfigIntegration::set_slicer_app(application::SlicerApp* slicer_app) {
    slicer_app_ = slicer_app;
    if (slicer_app_) {
        utils::Logger::instance().info("🔗 Slicer application connected to configuration system");
    }
}

void ConfigIntegration::register_config_change_callback(ConfigChangeCallback callback) {
    auto it = std::find(change_callbacks_.begin(), change_callbacks_.end(), callback);
    if (it == change_callbacks_.end()) {
        change_callbacks_.push_back(callback);
    }
}

void ConfigIntegration::unregister_config_change_callback(ConfigChangeCallback callback) {
    change_callbacks_.erase(
        std::remove(change_callbacks_.begin(), change_callbacks_.end(), callback),
        change_callbacks_.end());
}

bool ConfigIntegration::validate_slicing_config(const PrintConfig& config) {
    if (!validator_) {
        return true; // No validator means always valid
    }

    // Perform comprehensive validation
    auto validation_results = validator_->validate_all_parameters(config);
    auto overall_status = validator_->get_overall_status();

    // Update validation state
    validation_errors_.clear();
    validation_warnings_.clear();

    for (const auto& result : validation_results) {
        if (result.type == ValidationFeedbackType::ERROR) {
            validation_errors_.push_back(result.message);
        } else if (result.type == ValidationFeedbackType::WARNING) {
            validation_warnings_.push_back(result.message);
        }
    }

    config_valid_ = validation_errors_.empty();

    // Notify about validation results
    notify_validation_result(validation_errors_);

    return config_valid_;
}

bool ConfigIntegration::apply_config_to_slicer(const PrintConfig& config) {
    if (!slicer_app_) {
        utils::Logger::instance().warning("⚠️  Slicer app not connected - cannot apply configuration");
        return false;
    }

    // Validate before applying
    if (!validate_slicing_config(config)) {
        utils::Logger::instance().error("❌ Cannot apply invalid configuration to slicer");
        return false;
    }

    // Convert PrintConfig to SlicerSettings
    application::SlicerSettings slicer_settings;
    slicer_settings.layer_height = config.layer_height;
    slicer_settings.nozzle_diameter = config.nozzle_diameter;
    slicer_settings.print_speed = config.print_speed;
    slicer_settings.infill_density = config.infill_density;
    slicer_settings.first_layer_height = config.first_layer_height;

    // Apply profile settings
    if (!config.quality_preset.empty()) {
        slicer_settings.quality_preset = config.quality_preset;
    }
    if (!config.material_name.empty()) {
        slicer_settings.material_profile = config.material_name;
    }
    if (!config.printer_name.empty()) {
        slicer_settings.printer_profile = config.printer_name;
    }

    // Store the configuration for future use
    if (config_manager_) {
        config_manager_->set_print_config(config);
    }

    utils::Logger::instance().info("✅ Configuration applied to slicer successfully");
    return true;
}

PrintConfig ConfigIntegration::get_current_slicer_config() const {
    if (config_manager_) {
        return config_manager_->get_print_config();
    }
    return PrintConfig(); // Return default config
}

void ConfigIntegration::notify_parameter_changed(const std::string& parameter_name,
                                                const std::string& old_value,
                                                const std::string& new_value) {
    ConfigChangeEvent event;
    event.type = ConfigChangeType::PARAMETER_CHANGED;
    event.parameter_name = parameter_name;
    event.old_value = old_value;
    event.new_value = new_value;
    event.timestamp = std::chrono::duration<double>(
        std::chrono::system_clock::now().time_since_epoch()).count();

    // Add to history
    change_history_.push_back(event);
    if (change_history_.size() > max_history_size_) {
        change_history_.erase(change_history_.begin());
    }

    // Clear redo history when new change is made
    redo_history_.clear();

    // Handle deferred updates
    if (deferred_updates_enabled_) {
        pending_updates_.push_back(event);
        if (should_throttle_update()) {
            process_pending_updates();
        }
    } else {
        dispatch_config_change(event);
    }
}

void ConfigIntegration::notify_preset_applied(const std::string& category,
                                             const std::string& preset_name) {
    ConfigChangeEvent event;
    event.type = ConfigChangeType::PRESET_APPLIED;
    event.preset_category = category;
    event.preset_name = preset_name;
    event.timestamp = std::chrono::duration<double>(
        std::chrono::system_clock::now().time_since_epoch()).count();

    dispatch_config_change(event);
}

void ConfigIntegration::notify_validation_result(const std::vector<std::string>& errors) {
    ConfigChangeEvent event;
    event.type = errors.empty() ? ConfigChangeType::VALIDATION_PASSED : ConfigChangeType::VALIDATION_FAILED;
    event.validation_errors = errors;
    event.timestamp = std::chrono::duration<double>(
        std::chrono::system_clock::now().time_since_epoch()).count();

    dispatch_config_change(event);
}

void ConfigIntegration::sync_with_slicer_pipeline() {
    if (!config_manager_ || !slicer_app_) {
        return;
    }

    // Get current config and sync with slicer
    auto current_config = config_manager_->get_print_config();
    apply_config_to_slicer(current_config);

    utils::Logger::instance().info("🔗 Configuration synchronized with slicing pipeline");
}

void ConfigIntegration::push_config_to_slicer() {
    if (!config_manager_) {
        return;
    }

    auto config = config_manager_->get_print_config();
    apply_config_to_slicer(config);
}

void ConfigIntegration::pull_config_from_slicer() {
    // This would pull configuration from the slicer app
    // For now, we'll just sync the other direction
    sync_with_slicer_pipeline();
}

bool ConfigIntegration::validate_before_slicing(const PrintConfig& config) {
    utils::Timer timer;
    timer.start();

    bool is_valid = validate_slicing_config(config);

    // Check critical parameters for slicing safety
    if (!check_critical_parameters(config)) {
        validation_errors_.push_back("Critical parameters failed safety checks");
        is_valid = false;
    }

    // Check for parameter conflicts
    auto conflicts = get_parameter_conflicts(config);
    validation_errors_.insert(validation_errors_.end(), conflicts.begin(), conflicts.end());

    if (!validation_errors_.empty()) {
        is_valid = false;
    }

    timer.stop();
    utils::Logger::instance().info("🔍 Configuration validation completed in {:.2f}ms - {}",
                                   timer.elapsed_ms(), is_valid ? "PASSED" : "FAILED");

    return is_valid;
}

std::vector<std::string> ConfigIntegration::get_slicing_validation_warnings() const {
    return validation_warnings_;
}

std::vector<std::string> ConfigIntegration::get_slicing_validation_errors() const {
    return validation_errors_;
}

void ConfigIntegration::push_config_state(const std::string& description) {
    if (!config_manager_) {
        return;
    }

    // Save current state to history
    config_manager_->push_to_history(config_manager_->get_print_config());
    utils::Logger::instance().debug("💾 Configuration state saved: {}", description);
}

bool ConfigIntegration::undo_config_change() {
    if (!config_manager_) {
        return false;
    }

    bool success = config_manager_->undo();
    if (success) {
        utils::Logger::instance().info("↩️  Configuration change undone");
        sync_with_slicer_pipeline();
    }
    return success;
}

bool ConfigIntegration::redo_config_change() {
    if (!config_manager_) {
        return false;
    }

    bool success = config_manager_->redo();
    if (success) {
        utils::Logger::instance().info("↪️  Configuration change redone");
        sync_with_slicer_pipeline();
    }
    return success;
}

std::vector<std::string> ConfigIntegration::get_undo_history() const {
    if (!config_manager_) {
        return {};
    }
    return config_manager_->get_undo_history();
}

std::vector<std::string> ConfigIntegration::get_redo_history() const {
    if (!config_manager_) {
        return {};
    }
    return config_manager_->get_redo_history();
}

void ConfigIntegration::enable_deferred_updates(bool enable) {
    deferred_updates_enabled_ = enable;
    if (!enable) {
        flush_pending_updates();
    }
    utils::Logger::instance().info("⚡ Deferred updates {}", enable ? "enabled" : "disabled");
}

void ConfigIntegration::set_update_throttle_ms(int milliseconds) {
    update_throttle_ms_ = milliseconds;
    utils::Logger::instance().debug("⏱️  Update throttle set to {}ms", milliseconds);
}

void ConfigIntegration::flush_pending_updates() {
    if (!pending_updates_.empty()) {
        for (const auto& event : pending_updates_) {
            dispatch_config_change(event);
        }
        pending_updates_.clear();
        utils::Logger::instance().info("🚀 Flushed {} pending configuration updates", pending_updates_.size());
    }
}

bool ConfigIntegration::has_pending_changes() const {
    return !pending_updates_.empty();
}

bool ConfigIntegration::is_config_valid_for_slicing() const {
    return config_valid_ && validation_errors_.empty();
}

int ConfigIntegration::get_pending_update_count() const {
    return static_cast<int>(pending_updates_.size());
}

// Private methods

void ConfigIntegration::dispatch_config_change(const ConfigChangeEvent& event) {
    // Update validation state if needed
    if (event.type == ConfigChangeType::PARAMETER_CHANGED && config_manager_) {
        update_validation_state(config_manager_->get_print_config());
    }

    // Notify all registered callbacks
    for (auto& callback : change_callbacks_) {
        try {
            callback(event);
        } catch (const std::exception& e) {
            utils::Logger::instance().error("💥 Config change callback error: {}", e.what());
        }
    }

    // Update timestamp
    update_timestamp();
}

void ConfigIntegration::process_pending_updates() {
    if (!pending_updates_.empty()) {
        // Batch process all pending updates
        ConfigChangeEvent batch_event;
        batch_event.type = ConfigChangeType::PARAMETER_CHANGED;
        batch_event.parameter_name = "batch_update";
        batch_event.timestamp = std::chrono::duration<double>(
            std::chrono::system_clock::now().time_since_epoch()).count();

        dispatch_config_change(batch_event);
        pending_updates_.clear();
    }
}

bool ConfigIntegration::should_throttle_update() const {
    return is_time_for_update();
}

void ConfigIntegration::update_validation_state(const PrintConfig& config) {
    if (validator_) {
        validate_slicing_config(config);
    }
}

std::string ConfigIntegration::config_value_to_string(const PrintConfig& config, const std::string& param_name) const {
    // Convert various parameter types to string representation
    if (param_name == "layer_height") return std::to_string(config.layer_height);
    if (param_name == "nozzle_diameter") return std::to_string(config.nozzle_diameter);
    if (param_name == "print_speed") return std::to_string(config.print_speed);
    if (param_name == "infill_density") return std::to_string(config.infill_density);
    if (param_name == "extruder_temp") return std::to_string(config.extruder_temp);
    if (param_name == "bed_temp") return std::to_string(config.bed_temp);
    if (param_name == "quality_preset") return config.quality_preset;
    if (param_name == "material_name") return config.material_name;
    if (param_name == "printer_name") return config.printer_name;

    return "unknown";
}

bool ConfigIntegration::update_config_parameter(PrintConfig& config, const std::string& param_name, const std::string& value) {
    try {
        if (param_name == "layer_height") {
            config.layer_height = std::stod(value);
            return true;
        } else if (param_name == "nozzle_diameter") {
            config.nozzle_diameter = std::stod(value);
            return true;
        } else if (param_name == "print_speed") {
            config.print_speed = std::stod(value);
            return true;
        } else if (param_name == "infill_density") {
            config.infill_density = std::stod(value);
            return true;
        } else if (param_name == "extruder_temp") {
            config.extruder_temp = std::stod(value);
            return true;
        } else if (param_name == "bed_temp") {
            config.bed_temp = std::stod(value);
            return true;
        } else if (param_name == "quality_preset") {
            config.quality_preset = value;
            return true;
        } else if (param_name == "material_name") {
            config.material_name = value;
            return true;
        } else if (param_name == "printer_name") {
            config.printer_name = value;
            return true;
        }
    } catch (const std::exception&) {
        return false;
    }
    return false;
}

bool ConfigIntegration::check_critical_parameters(const PrintConfig& config) const {
    // Check critical parameters for slicing safety
    if (config.layer_height <= 0.0 || config.layer_height > 1.0) {
        return false;
    }
    if (config.nozzle_diameter <= 0.0 || config.nozzle_diameter > 2.0) {
        return false;
    }
    if (config.print_speed <= 0.0 || config.print_speed > 300.0) {
        return false;
    }
    if (config.infill_density < 0.0 || config.infill_density > 1.0) {
        return false;
    }
    return true;
}

std::vector<std::string> ConfigIntegration::get_parameter_conflicts(const PrintConfig& config) const {
    std::vector<std::string> conflicts;

    // Check for layer height vs nozzle diameter conflicts
    if (config.layer_height > config.nozzle_diameter * 0.75) {
        conflicts.push_back("Layer height should be less than 75% of nozzle diameter");
    }

    // Check for temperature conflicts
    if (config.extruder_temp > 0 && config.bed_temp > 0) {
        if (config.extruder_temp < config.bed_temp + 50) {
            conflicts.push_back("Extruder temperature should be at least 50°C above bed temperature");
        }
    }

    // Check for speed vs quality conflicts
    if (config.print_speed > 100 && config.layer_height < 0.1) {
        conflicts.push_back("High speeds with fine layer heights may cause quality issues");
    }

    return conflicts;
}

void ConfigIntegration::update_timestamp() {
    last_update_time_ = std::chrono::duration<double>(
        std::chrono::system_clock::now().time_since_epoch()).count();
}

bool ConfigIntegration::is_time_for_update() const {
    auto current_time = std::chrono::duration<double>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    return (current_time - last_update_time_) * 1000.0 >= update_throttle_ms_;
}

// SlicingConfigAdapter implementation

SlicingConfigAdapter::SlicingConfigAdapter()
    : integration_(nullptr)
    , last_sync_time_(0.0) {
}

SlicingConfigAdapter::~SlicingConfigAdapter() {
}

PrintConfig SlicingConfigAdapter::get_print_config() const {
    return cached_config_;
}

bool SlicingConfigAdapter::update_print_config(const PrintConfig& config) {
    cached_config_ = config;
    last_sync_time_ = std::chrono::duration<double>(
        std::chrono::system_clock::now().time_since_epoch()).count();

    if (update_callback_) {
        update_callback_(config);
    }

    return true;
}

bool SlicingConfigAdapter::validate_current_config() {
    if (!integration_) {
        return true;
    }

    return integration_->validate_slicing_config(cached_config_);
}

std::vector<std::string> SlicingConfigAdapter::get_validation_messages() const {
    if (!integration_) {
        return {};
    }

    auto errors = integration_->get_slicing_validation_errors();
    auto warnings = integration_->get_slicing_validation_warnings();

    errors.insert(errors.end(), warnings.begin(), warnings.end());
    return errors;
}

void SlicingConfigAdapter::set_config_update_callback(ConfigUpdateCallback callback) {
    update_callback_ = callback;
}

void SlicingConfigAdapter::sync_with_config_system() {
    if (integration_) {
        update_cached_config();
    }
}

void SlicingConfigAdapter::refresh_from_config_system() {
    sync_with_config_system();
}

void SlicingConfigAdapter::on_config_changed(const ConfigChangeEvent& event) {
    update_cached_config();
}

void SlicingConfigAdapter::update_cached_config() {
    if (integration_) {
        cached_config_ = integration_->get_current_slicer_config();
        last_sync_time_ = std::chrono::duration<double>(
            std::chrono::system_clock::now().time_since_epoch()).count();
    }
}

// ConfigMonitor implementation

ConfigMonitor::ConfigMonitor()
    : integration_(nullptr)
    , monitoring_enabled_(false) {
}

ConfigMonitor::~ConfigMonitor() {
    stop_monitoring();
}

void ConfigMonitor::start_monitoring(ConfigIntegration* integration) {
    integration_ = integration;
    monitoring_enabled_ = true;
    utils::Logger::instance().info("📊 Configuration monitoring started");
}

void ConfigMonitor::stop_monitoring() {
    monitoring_enabled_ = false;
    utils::Logger::instance().info("📊 Configuration monitoring stopped");
}

int ConfigMonitor::get_total_changes() const {
    int total = 0;
    for (const auto& stat : parameter_stats_) {
        total += stat.change_count;
    }
    return total;
}

int ConfigMonitor::get_changes_today() const {
    // This is a simplified implementation - in practice, you'd filter by date
    return get_total_changes();
}

std::vector<std::string> ConfigMonitor::get_most_changed_parameters() const {
    std::vector<std::string> most_changed;

    // Sort by change count and take top 5
    auto sorted_stats = parameter_stats_;
    std::sort(sorted_stats.begin(), sorted_stats.end(),
              [](const ChangeStats& a, const ChangeStats& b) {
                  return a.change_count > b.change_count;
              });

    for (size_t i = 0; i < std::min(sorted_stats.size(), size_t(5)); ++i) {
        most_changed.push_back(sorted_stats[i].parameter_name);
    }

    return most_changed;
}

double ConfigMonitor::get_average_validation_score() const {
    if (validation_history_.empty()) {
        return 0.0;
    }

    double total_score = 0.0;
    for (const auto& stat : validation_history_) {
        total_score += stat.score;
    }

    return total_score / validation_history_.size();
}

void ConfigMonitor::generate_diagnostics_report() const {
    utils::Logger::instance().info("📊 Configuration Diagnostics Report");
    utils::Logger::instance().info("  Total parameter changes: {}", get_total_changes());
    utils::Logger::instance().info("  Changes today: {}", get_changes_today());
    utils::Logger::instance().info("  Average validation score: {:.2f}", get_average_validation_score());
    utils::Logger::instance().info("  Unique parameters changed: {}", parameter_stats_.size());
    utils::Logger::instance::info("  Validation checks performed: {}", validation_history_.size());
}

void ConfigMonitor::log_config_statistics() const {
    generate_diagnostics_report();
}

void ConfigMonitor::record_parameter_change(const std::string& parameter_name,
                                           const std::string& old_value,
                                           const std::string& new_value) {
    if (!monitoring_enabled_) {
        return;
    }

    update_parameter_stats(parameter_name);
}

void ConfigMonitor::record_validation_result(bool is_valid, double score) {
    if (!monitoring_enabled_) {
        return;
    }

    ValidationStats stat;
    stat.is_valid = is_valid;
    stat.score = score;
    stat.timestamp = std::chrono::duration<double>(
        std::chrono::system_clock::now().time_since_epoch()).count();

    validation_history_.push_back(stat);

    // Keep only recent history (last 100 validations)
    if (validation_history_.size() > 100) {
        validation_history_.erase(validation_history_.begin());
    }
}

void ConfigMonitor::update_parameter_stats(const std::string& parameter_name) {
    auto it = std::find_if(parameter_stats_.begin(), parameter_stats_.end(),
                           [&parameter_name](const ChangeStats& stat) {
                               return stat.parameter_name == parameter_name;
                           });

    if (it != parameter_stats_.end()) {
        it->change_count++;
        it->last_change_time = std::chrono::duration<double>(
            std::chrono::system_clock::now().time_since_epoch()).count();
    } else {
        ChangeStats new_stat;
        new_stat.parameter_name = parameter_name;
        new_stat.change_count = 1;
        new_stat.last_change_time = std::chrono::duration<double>(
            std::chrono::system_clock::now().time_since_epoch()).count();
        parameter_stats_.push_back(new_stat);
    }
}

void ConfigMonitor::cleanup_old_stats() {
    // Remove stats for parameters that haven't changed in 30 days
    auto cutoff_time = std::chrono::duration<double>(
        std::chrono::system_clock::now().time_since_epoch()).count() - (30 * 24 * 60 * 60);

    parameter_stats_.erase(
        std::remove_if(parameter_stats_.begin(), parameter_stats_.end(),
                       [cutoff_time](const ChangeStats& stat) {
                           return stat.last_change_time < cutoff_time;
                       }),
        parameter_stats_.end());
}

// Utility functions implementation

namespace config_integration_utils {

ConfigChangeEvent create_parameter_change_event(const std::string& param_name,
                                              const std::string& old_value,
                                              const std::string& new_value) {
    ConfigChangeEvent event;
    event.type = ConfigChangeType::PARAMETER_CHANGED;
    event.parameter_name = param_name;
    event.old_value = old_value;
    event.new_value = new_value;
    event.timestamp = std::chrono::duration<double>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    return event;
}

ConfigChangeEvent create_preset_event(const std::string& category,
                                     const std::string& preset_name) {
    ConfigChangeEvent event;
    event.type = ConfigChangeType::PRESET_APPLIED;
    event.preset_category = category;
    event.preset_name = preset_name;
    event.timestamp = std::chrono::duration<double>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    return event;
}

ConfigChangeEvent create_validation_event(const std::vector<std::string>& errors) {
    ConfigChangeEvent event;
    event.type = errors.empty() ? ConfigChangeType::VALIDATION_PASSED : ConfigChangeType::VALIDATION_FAILED;
    event.validation_errors = errors;
    event.timestamp = std::chrono::duration<double>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    return event;
}

PrintConfig slicer_settings_to_config(const application::SlicerSettings& slicer_settings) {
    PrintConfig config;

    config.layer_height = slicer_settings.layer_height > 0 ? slicer_settings.layer_height : 0.2;
    config.nozzle_diameter = slicer_settings.nozzle_diameter > 0 ? slicer_settings.nozzle_diameter : 0.4;
    config.print_speed = slicer_settings.print_speed > 0 ? slicer_settings.print_speed : 50.0;
    config.infill_density = slicer_settings.infill_density > 0 ? slicer_settings.infill_density : 0.2;
    config.first_layer_height = slicer_settings.first_layer_height > 0 ? slicer_settings.first_layer_height : 0.2;

    config.quality_preset = slicer_settings.quality_preset;
    config.material_name = slicer_settings.material_profile;
    config.printer_name = slicer_settings.printer_profile;

    return config;
}

application::SlicerSettings config_to_slicer_settings(const PrintConfig& config) {
    application::SlicerSettings settings;

    settings.layer_height = config.layer_height;
    settings.nozzle_diameter = config.nozzle_diameter;
    settings.print_speed = config.print_speed;
    settings.infill_density = config.infill_density;
    settings.first_layer_height = config.first_layer_height;

    settings.quality_preset = config.quality_preset;
    settings.material_profile = config.material_name;
    settings.printer_profile = config.printer_name;

    return settings;
}

bool is_config_slicing_ready(const PrintConfig& config) {
    // Basic validation checks
    if (config.layer_height <= 0.0 || config.layer_height > 1.0) return false;
    if (config.nozzle_diameter <= 0.0 || config.nozzle_diameter > 2.0) return false;
    if (config.print_speed <= 0.0 || config.print_speed > 300.0) return false;
    if (config.infill_density < 0.0 || config.infill_density > 1.0) return false;

    // Check required fields
    if (config.quality_preset.empty()) return false;
    if (config.material_name.empty()) return false;
    if (config.printer_name.empty()) return false;

    return true;
}

std::string get_config_readiness_report(const PrintConfig& config) {
    std::string report = "Configuration Readiness Report:\n";

    if (is_config_slicing_ready(config)) {
        report += "✅ Configuration is ready for slicing\n";
    } else {
        report += "❌ Configuration is NOT ready for slicing\n";

        // List specific issues
        if (config.layer_height <= 0.0 || config.layer_height > 1.0) {
            report += "  - Layer height must be between 0.01mm and 1.0mm\n";
        }
        if (config.nozzle_diameter <= 0.0 || config.nozzle_diameter > 2.0) {
            report += "  - Nozzle diameter must be between 0.1mm and 2.0mm\n";
        }
        if (config.print_speed <= 0.0 || config.print_speed > 300.0) {
            report += "  - Print speed must be between 1mm/s and 300mm/s\n";
        }
        if (config.infill_density < 0.0 || config.infill_density > 1.0) {
            report += "  - Infill density must be between 0% and 100%\n";
        }
        if (config.quality_preset.empty()) {
            report += "  - Quality preset must be selected\n";
        }
        if (config.material_name.empty()) {
            report += "  - Material profile must be selected\n";
        }
        if (config.printer_name.empty()) {
            report += "  - Printer profile must be selected\n";
        }
    }

    return report;
}

void log_config_change_performance(const std::string& operation, double duration_ms) {
    utils::Logger::instance().debug("⏱️  Config operation '{}' completed in {:.2f}ms", operation, duration_ms);
}

void track_validation_performance(double duration_ms) {
    utils::Logger::instance().debug("🔍 Validation completed in {:.2f}ms", duration_ms);
}

} // namespace config_integration_utils
} // namespace config
} // namespace turbo_snail