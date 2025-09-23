/**
 * @file auto_save_system.cpp
 * @brief Implementation of auto-save system
 */

#include "auto_save_system.hpp"
#include "../utils/logging.hpp"
#include "../utils/error_handling.hpp"
#include <algorithm>
#include <sstream>
#include <iomanip>

namespace turbo_snail {
namespace config {

AutoSaveSystem::AutoSaveSystem()
    : auto_save_running_(false),
      settings_changed_(false),
      save_requested_(false),
      idle_save_requested_(false),
      file_manager_(std::make_unique<SettingsFileManager>()) {

    current_session_id_ = generate_session_id();
    last_save_time_ = std::chrono::system_clock::now();
    last_change_time_ = last_save_time_;
    next_scheduled_save_ = calculate_next_save_time();

    ensure_directory_exists();
}

AutoSaveSystem::~AutoSaveSystem() {
    stop_auto_save_thread();
    cleanup_resources();
}

void AutoSaveSystem::configure(const AutoSaveConfig& config) {
    std::lock_guard<std::mutex> lock(config_mutex_);
    config_ = config;

    if (config.enabled && !auto_save_running_) {
        start_auto_save_thread();
    } else if (!config.enabled && auto_save_running_) {
        stop_auto_save_thread();
    }

    ensure_directory_exists();
    utils::Logger::instance().info("Auto-save system configured with interval: " +
                                   std::to_string(config.interval.count()) + " seconds");
}

AutoSaveConfig AutoSaveSystem::get_configuration() const {
    std::lock_guard<std::mutex> lock(config_mutex_);
    return config_;
}

void AutoSaveSystem::enable(bool enable) {
    std::lock_guard<std::mutex> lock(config_mutex_);
    config_.enabled = enable;

    if (enable && !auto_save_running_) {
        start_auto_save_thread();
    } else if (!enable && auto_save_running_) {
        stop_auto_save_thread();
    }

    utils::Logger::instance().info("Auto-save system " + std::string(enable ? "enabled" : "disabled"));
}

bool AutoSaveSystem::is_enabled() const {
    std::lock_guard<std::mutex> lock(config_mutex_);
    return config_.enabled;
}

void AutoSaveSystem::set_interval(std::chrono::seconds interval) {
    std::lock_guard<std::mutex> lock(config_mutex_);
    config_.interval = interval;
    next_scheduled_save_ = calculate_next_save_time();

    utils::Logger::instance().info("Auto-save interval set to: " +
                                   std::to_string(interval.count()) + " seconds");
}

std::chrono::seconds AutoSaveSystem::get_interval() const {
    std::lock_guard<std::mutex> lock(config_mutex_);
    return config_.interval;
}

void AutoSaveSystem::add_trigger(AutoSaveTrigger trigger) {
    std::lock_guard<std::mutex> lock(config_mutex_);

    if (std::find(config_.triggers.begin(), config_.triggers.end(), trigger) == config_.triggers.end()) {
        config_.triggers.push_back(trigger);
        utils::Logger::instance().info("Added auto-save trigger: " + trigger_to_string(trigger));
    }
}

void AutoSaveSystem::remove_trigger(AutoSaveTrigger trigger) {
    std::lock_guard<std::mutex> lock(config_mutex_);

    auto it = std::find(config_.triggers.begin(), config_.triggers.end(), trigger);
    if (it != config_.triggers.end()) {
        config_.triggers.erase(it);
        utils::Logger::instance().info("Removed auto-save trigger: " + trigger_to_string(trigger));
    }
}

bool AutoSaveSystem::has_trigger(AutoSaveTrigger trigger) const {
    std::lock_guard<std::mutex> lock(config_mutex_);
    return std::find(config_.triggers.begin(), config_.triggers.end(), trigger) != config_.triggers.end();
}

std::vector<AutoSaveTrigger> AutoSaveSystem::get_active_triggers() const {
    std::lock_guard<std::mutex> lock(config_mutex_);
    return config_.triggers;
}

bool AutoSaveSystem::trigger_auto_save(AutoSaveTrigger trigger) {
    if (!is_enabled()) {
        return false;
    }

    return perform_auto_save(trigger);
}

bool AutoSaveSystem::trigger_immediate_save() {
    return trigger_auto_save(AutoSaveTrigger::MANUAL);
}

void AutoSaveSystem::request_save_on_idle() {
    idle_save_requested_ = true;
    auto_save_condition_.notify_one();
}

void AutoSaveSystem::schedule_save_after(std::chrono::seconds delay) {
    next_scheduled_save_ = std::chrono::system_clock::now() + delay;
    auto_save_condition_.notify_one();
}

void AutoSaveSystem::update_settings(const std::unordered_map<std::string, ConfigValue>& settings) {
    std::lock_guard<std::mutex> lock(settings_mutex_);

    if (current_settings_ != settings) {
        current_settings_ = settings;
        settings_changed_ = true;
        last_change_time_ = std::chrono::system_clock::now();

        if (has_trigger(AutoSaveTrigger::ON_CHANGE)) {
            handle_change_trigger();
        }
    }
}

void AutoSaveSystem::update_setting(const std::string& key, const ConfigValue& value) {
    std::lock_guard<std::mutex> lock(settings_mutex_);

    auto it = current_settings_.find(key);
    if (it == current_settings_.end() || it->second != value) {
        current_settings_[key] = value;
        settings_changed_ = true;
        last_change_time_ = std::chrono::system_clock::now();

        if (has_trigger(AutoSaveTrigger::ON_CHANGE)) {
            handle_change_trigger();
        }
    }
}

void AutoSaveSystem::mark_settings_changed() {
    settings_changed_ = true;
    last_change_time_ = std::chrono::system_clock::now();
}

bool AutoSaveSystem::has_settings_changed() const {
    return settings_changed_;
}

void AutoSaveSystem::clear_changed_flag() {
    settings_changed_ = false;
}

void AutoSaveSystem::register_callback(AutoSaveCallback callback) {
    std::lock_guard<std::mutex> lock(callback_mutex_);
    callbacks_.push_back(callback);
}

void AutoSaveSystem::unregister_callback(AutoSaveCallback callback) {
    std::lock_guard<std::mutex> lock(callback_mutex_);
    callbacks_.erase(std::remove(callbacks_.begin(), callbacks_.end(), callback), callbacks_.end());
}

void AutoSaveSystem::clear_callbacks() {
    std::lock_guard<std::mutex> lock(callback_mutex_);
    callbacks_.clear();
}

std::vector<AutoSaveEvent> AutoSaveSystem::get_save_history(size_t limit) const {
    std::lock_guard<std::mutex> lock(history_mutex_);

    auto history = save_history_;
    if (history.size() > limit) {
        history.resize(limit);
    }
    return history;
}

AutoSaveEvent AutoSaveSystem::get_last_save_event() const {
    std::lock_guard<std::mutex> lock(history_mutex_);

    if (save_history_.empty()) {
        return AutoSaveEvent{};
    }
    return save_history_.back();
}

void AutoSaveSystem::clear_save_history() {
    std::lock_guard<std::mutex> lock(history_mutex_);
    save_history_.clear();
}

AutoSaveStats AutoSaveSystem::get_statistics() const {
    std::lock_guard<std::mutex> lock(stats_mutex_);
    return statistics_;
}

void AutoSaveSystem::reset_statistics() {
    std::lock_guard<std::mutex> lock(stats_mutex_);
    statistics_ = AutoSaveStats{};
}

double AutoSaveSystem::get_success_rate() const {
    std::lock_guard<std::mutex> lock(stats_mutex_);

    if (statistics_.total_saves == 0) {
        return 0.0;
    }
    return static_cast<double>(statistics_.successful_saves) / statistics_.total_saves;
}

std::chrono::system_clock::time_point AutoSaveSystem::get_next_scheduled_save() const {
    return next_scheduled_save_;
}

std::vector<std::filesystem::path> AutoSaveSystem::get_auto_save_backups() const {
    return find_auto_save_files();
}

bool AutoSaveSystem::restore_from_auto_save(const std::filesystem::path& backup_path) {
    try {
        if (!std::filesystem::exists(backup_path)) {
            return false;
        }

        auto settings = load_auto_save_file(backup_path);
        if (settings.empty()) {
            return false;
        }

        update_settings(settings);
        return true;
    } catch (const std::exception& e) {
        utils::Logger::instance().warning("Failed to restore from auto-save: " + std::string(e.what()));
        return false;
    }
}

bool AutoSaveSystem::cleanup_old_backups(size_t keep_count) {
    try {
        auto backups = find_auto_save_files();

        // Sort by modification time (newest first)
        std::sort(backups.begin(), backups.end(),
                  [](const auto& a, const auto& b) {
                      return std::filesystem::last_write_time(a) > std::filesystem::last_write_time(b);
                  });

        size_t files_to_keep = keep_count > 0 ? keep_count : config_.max_backup_count;
        if (backups.size() > files_to_keep) {
            for (size_t i = files_to_keep; i < backups.size(); ++i) {
                std::filesystem::remove(backups[i]);
            }
        }

        return true;
    } catch (const std::exception& e) {
        utils::Logger::instance().warning("Failed to cleanup old backups: " + std::string(e.what()));
        return false;
    }
}

bool AutoSaveSystem::prune_corrupted_backups() {
    try {
        auto backups = find_auto_save_files();
        size_t pruned_count = 0;

        for (const auto& backup : backups) {
            if (!validate_auto_save_file(backup)) {
                if (std::filesystem::remove(backup)) {
                    pruned_count++;
                }
            }
        }

        utils::Logger::instance().info("Pruned " + std::to_string(pruned_count) + " corrupted auto-save files");
        return true;
    } catch (const std::exception& e) {
        utils::Logger::instance().warning("Failed to prune corrupted backups: " + std::string(e.what()));
        return false;
    }
}

bool AutoSaveSystem::has_crash_recovery_backup() const {
    auto recovery_path = get_crash_recovery_path();
    return std::filesystem::exists(recovery_path) && validate_auto_save_file(recovery_path);
}

bool AutoSaveSystem::restore_from_crash_recovery() {
    auto recovery_path = get_crash_recovery_path();
    if (!has_crash_recovery_backup()) {
        return false;
    }

    bool success = restore_from_auto_save(recovery_path);
    if (success) {
        std::filesystem::remove(recovery_path);
        utils::Logger::instance().info("Successfully restored from crash recovery backup");
    }

    return success;
}

void AutoSaveSystem::create_crash_recovery_backup() {
    auto recovery_path = get_crash_recovery_path();

    try {
        std::lock_guard<std::mutex> lock(settings_mutex_);
        save_settings_to_file(recovery_path);
        utils::Logger::instance().info("Created crash recovery backup");
    } catch (const std::exception& e) {
        utils::Logger::instance().warning("Failed to create crash recovery backup: " + std::string(e.what()));
    }
}

void AutoSaveSystem::enable_compression(bool enable) {
    std::lock_guard<std::mutex> lock(config_mutex_);
    config_.compress_backups = enable;
}

void AutoSaveSystem::set_maximum_file_size(size_t max_size_bytes) {
    std::lock_guard<std::mutex> lock(config_mutex_);
    // Note: This would need to be integrated with SettingsFileManager
}

void AutoSaveSystem::optimize_backup_storage() {
    cleanup_old_backups();
    prune_corrupted_backups();
}

size_t AutoSaveSystem::get_total_backup_size() const {
    try {
        auto backups = find_auto_save_files();
        size_t total_size = 0;

        for (const auto& backup : backups) {
            total_size += std::filesystem::file_size(backup);
        }

        return total_size;
    } catch (const std::exception& e) {
        utils::Logger::instance().warning("Failed to calculate total backup size: " + std::string(e.what()));
        return 0;
    }
}

void AutoSaveSystem::on_application_start() {
    // Check for crash recovery
    if (has_crash_recovery_backup()) {
        utils::Logger::instance().info("Crash recovery backup detected");
        // In a real implementation, you might want to prompt the user
    }

    start_auto_save_thread();
}

void AutoSaveSystem::on_application_exit() {
    if (has_trigger(AutoSaveTrigger::ON_EXIT)) {
        handle_exit_trigger();
    }

    stop_auto_save_thread();
    cleanup_resources();
}

void AutoSaveSystem::on_settings_changed(const std::string& key) {
    if (has_trigger(AutoSaveTrigger::ON_CHANGE)) {
        handle_change_trigger();
    }
}

void AutoSaveSystem::on_idle_state_entered() {
    if (has_trigger(AutoSaveTrigger::ON_IDLE)) {
        handle_idle_trigger();
    }
}

void AutoSaveSystem::on_low_memory_warning() {
    if (has_trigger(AutoSaveTrigger::LOW_MEMORY)) {
        trigger_auto_save(AutoSaveTrigger::LOW_MEMORY);
    }
}

void AutoSaveSystem::on_before_critical_operation() {
    create_crash_recovery_backup();
}

void AutoSaveSystem::force_save_now() {
    trigger_immediate_save();
}

void AutoSaveSystem::simulate_crash() {
    create_crash_recovery_backup();
    utils::Logger::instance().warning("Crash simulation - recovery backup created");
}

std::string AutoSaveSystem::get_diagnostic_info() const {
    std::stringstream ss;

    ss << "Auto-Save System Diagnostics:\n";
    ss << "  Enabled: " << (is_enabled() ? "Yes" : "No") << "\n";
    ss << "  Interval: " << get_interval().count() << " seconds\n";
    ss << "  Settings changed: " << (has_settings_changed() ? "Yes" : "No") << "\n";
    ss << "  Running: " << (auto_save_running_ ? "Yes" : "No") << "\n";

    auto stats = get_statistics();
    ss << "  Total saves: " << stats.total_saves << "\n";
    ss << "  Successful saves: " << stats.successful_saves << "\n";
    ss << "  Success rate: " << (get_success_rate() * 100.0) << "%\n";

    auto backups = get_auto_save_backups();
    ss << "  Backup files: " << backups.size() << "\n";
    ss << "  Total backup size: " << get_total_backup_size() << " bytes\n";

    return ss.str();
}

bool AutoSaveSystem::validate_backup_integrity() const {
    auto backups = find_auto_save_files();

    for (const auto& backup : backups) {
        if (!validate_auto_save_file(backup)) {
            return false;
        }
    }

    return true;
}

void AutoSaveSystem::auto_save_worker() {
    utils::Logger::instance().info("Auto-save worker thread started");

    while (auto_save_running_) {
        std::unique_lock<std::mutex> lock(thread_mutex_);

        auto next_wake_time = next_scheduled_save_;
        auto now = std::chrono::system_clock::now();

        if (now >= next_wake_time) {
            // Time to check if we should save
            if (should_save_now()) {
                lock.unlock();
                if (has_trigger(AutoSaveTrigger::TIMER)) {
                    handle_timer_trigger();
                }
                lock.lock();
            }

            // Calculate next save time
            next_scheduled_save_ = calculate_next_save_time();
            next_wake_time = next_scheduled_save_;
        }

        // Wait until next save time or condition notification
        auto_save_condition_.wait_until(lock, next_wake_time, [this]() {
            return !auto_save_running_ || save_requested_ || idle_save_requested_;
        });

        // Handle requested saves
        if (save_requested_) {
            lock.unlock();
            trigger_immediate_save();
            lock.lock();
            save_requested_ = false;
        }

        if (idle_save_requested_) {
            lock.unlock();
            if (has_trigger(AutoSaveTrigger::ON_IDLE)) {
                handle_idle_trigger();
            }
            lock.lock();
            idle_save_requested_ = false;
        }
    }

    utils::Logger::instance().info("Auto-save worker thread stopped");
}

void AutoSaveSystem::start_auto_save_thread() {
    if (!auto_save_running_) {
        auto_save_running_ = true;
        auto_save_thread_ = std::thread(&AutoSaveSystem::auto_save_worker, this);
        utils::Logger::instance().info("Auto-save thread started");
    }
}

void AutoSaveSystem::stop_auto_save_thread() {
    if (auto_save_running_) {
        auto_save_running_ = false;
        auto_save_condition_.notify_all();

        if (auto_save_thread_.joinable()) {
            auto_save_thread_.join();
        }

        utils::Logger::instance().info("Auto-save thread stopped");
    }
}

bool AutoSaveSystem::perform_auto_save(AutoSaveTrigger trigger) {
    AutoSaveEvent event;
    event.trigger = trigger;
    event.timestamp = std::chrono::system_clock::now();
    event.description = "Auto-save triggered by " + trigger_to_string(trigger);

    try {
        auto start_time = std::chrono::high_resolution_clock::now();

        if (config_.validate_before_save) {
            // Validate settings before saving
            // Note: Add validation logic here
        }

        auto file_path = generate_auto_save_path();
        bool success = save_settings_to_file(file_path);

        auto end_time = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

        event.successful = success;
        event.bytes_saved = success ? std::filesystem::file_size(file_path) : 0;
        event.file_path = file_path;

        if (success) {
            {
                std::lock_guard<std::mutex> lock(settings_mutex_);
                last_saved_settings_ = current_settings_;
                settings_changed_ = false;
            }

            last_save_time_ = event.timestamp;
            utils::Logger::instance().info("Auto-save completed successfully: " + file_path.string());
        } else {
            event.error_message = "Failed to save settings";
            utils::Logger::instance().warning("Auto-save failed: " + event.error_message);
        }

        update_statistics(event);
        add_to_history(event);
        notify_callbacks(event);

        // Cleanup old backups
        cleanup_old_backups();

        return success;

    } catch (const std::exception& e) {
        event.successful = false;
        event.error_message = "Exception during auto-save: " + std::string(e.what());

        update_statistics(event);
        add_to_history(event);
        notify_callbacks(event);

        utils::Logger::instance().error("Auto-save exception: " + event.error_message);
        return false;
    }
}

bool AutoSaveSystem::save_settings_to_file(const std::filesystem::path& file_path) {
    std::lock_guard<std::mutex> lock(settings_mutex_);

    if (current_settings_.empty()) {
        return false;
    }

    try {
        SettingsFileFormat format;
        format.pretty_print = true;
        format.include_metadata = true;
        format.include_version = true;
        format.compress = config_.compress_backups;

        auto result = file_manager_->save_settings(current_settings_, file_path, format);
        return result.success;
    } catch (const std::exception& e) {
        utils::Logger::instance().warning("Failed to save settings to file: " + std::string(e.what()));
        return false;
    }
}

std::filesystem::path AutoSaveSystem::generate_auto_save_path() const {
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);

    std::stringstream ss;
    ss << config_.file_prefix;
    ss << std::put_time(std::localtime(&time_t), "%Y%m%d_%H%M%S");
    ss << "_" << current_session_id_;
    ss << ".json";

    return auto_save_directory_ / ss.str();
}

std::string AutoSaveSystem::generate_session_id() const {
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);

    std::stringstream ss;
    ss << std::put_time(std::localtime(&time_t), "%Y%m%d_%H%M%S");
    ss << "_" << std::hash<std::thread::id>{}(std::this_thread::get_id());

    return ss.str();
}

void AutoSaveSystem::handle_timer_trigger() {
    if (is_save_needed()) {
        perform_auto_save(AutoSaveTrigger::TIMER);
    }
}

void AutoSaveSystem::handle_change_trigger() {
    auto now = std::chrono::system_clock::now();
    auto time_since_change = std::chrono::duration_cast<std::chrono::seconds>(now - last_change_time_);

    if (time_since_change >= config_.minimum_change_interval) {
        perform_auto_save(AutoSaveTrigger::ON_CHANGE);
    }
}

void AutoSaveSystem::handle_idle_trigger() {
    if (is_save_needed()) {
        perform_auto_save(AutoSaveTrigger::ON_IDLE);
    }
}

void AutoSaveSystem::handle_exit_trigger() {
    if (is_save_needed()) {
        perform_auto_save(AutoSaveTrigger::ON_EXIT);
    }
}

std::filesystem::path AutoSaveSystem::get_crash_recovery_path() const {
    return auto_save_directory_ / (config_.file_prefix + "crash_recovery_" + current_session_id_ + ".json");
}

std::vector<std::filesystem::path> AutoSaveSystem::find_auto_save_files() const {
    std::vector<std::filesystem::path> files;

    try {
        if (!std::filesystem::exists(auto_save_directory_)) {
            return files;
        }

        for (const auto& entry : std::filesystem::directory_iterator(auto_save_directory_)) {
            if (is_auto_save_file(entry.path())) {
                files.push_back(entry.path());
            }
        }

    } catch (const std::exception& e) {
        utils::Logger::instance().warning("Failed to find auto-save files: " + std::string(e.what()));
    }

    return files;
}

bool AutoSaveSystem::is_auto_save_file(const std::filesystem::path& file_path) const {
    std::string filename = file_path.filename().string();
    return filename.starts_with(config_.file_prefix) &&
           filename.ends_with(".json") &&
           filename != (config_.file_prefix + "crash_recovery_" + current_session_id_ + ".json");
}

std::chrono::system_clock::time_point AutoSaveSystem::get_file_timestamp(const std::filesystem::path& file_path) const {
    try {
        return std::filesystem::last_write_time(file_path);
    } catch (const std::exception&) {
        return std::chrono::system_clock::time_point{};
    }
}

bool AutoSaveSystem::validate_auto_save_file(const std::filesystem::path& file_path) const {
    try {
        std::vector<std::string> errors;
        return file_manager_->validate_settings_file(file_path, errors);
    } catch (const std::exception& e) {
        utils::Logger::instance().warning("Failed to validate auto-save file: " + std::string(e.what()));
        return false;
    }
}

bool AutoSaveSystem::repair_auto_save_file(const std::filesystem::path& file_path) {
    try {
        std::vector<std::string> repairs_made;
        return file_manager_->repair_settings_file(file_path, repairs_made);
    } catch (const std::exception& e) {
        utils::Logger::instance().warning("Failed to repair auto-save file: " + std::string(e.what()));
        return false;
    }
}

std::unordered_map<std::string, ConfigValue> AutoSaveSystem::load_auto_save_file(const std::filesystem::path& file_path) const {
    std::unordered_map<std::string, ConfigValue> settings;

    try {
        auto result = file_manager_->load_settings(settings, file_path);
        if (!result.success) {
            utils::Logger::instance().warning("Failed to load auto-save file: " + result.error_message);
            return {};
        }
    } catch (const std::exception& e) {
        utils::Logger::instance().warning("Failed to load auto-save file: " + std::string(e.what()));
        return {};
    }

    return settings;
}

void AutoSaveSystem::notify_callbacks(const AutoSaveEvent& event) {
    std::lock_guard<std::mutex> lock(callback_mutex_);

    for (const auto& callback : callbacks_) {
        try {
            callback(event);
        } catch (const std::exception& e) {
            utils::Logger::instance().warning("Auto-save callback exception: " + std::string(e.what()));
        }
    }
}

void AutoSaveSystem::update_statistics(const AutoSaveEvent& event) {
    std::lock_guard<std::mutex> lock(stats_mutex_);

    statistics_.total_saves++;

    if (event.successful) {
        statistics_.successful_saves++;
        statistics_.last_successful_save_time = event.timestamp;
    } else {
        statistics_.failed_saves++;
        statistics_.last_failed_save_time = event.timestamp;
        statistics_.last_error_message = event.error_message;
    }

    statistics_.trigger_counts[event.trigger]++;

    // Update average save time
    auto now = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(now - event.timestamp);

    if (statistics_.total_saves == 1) {
        statistics_.average_save_time_ms = duration.count();
    } else {
        statistics_.average_save_time_ms =
            (statistics_.average_save_time_ms * (statistics_.total_saves - 1) + duration.count()) / statistics_.total_saves;
    }
}

void AutoSaveSystem::add_to_history(const AutoSaveEvent& event) {
    std::lock_guard<std::mutex> lock(history_mutex_);

    save_history_.push_back(event);

    // Keep only the last 1000 events
    if (save_history_.size() > 1000) {
        save_history_.erase(save_history_.begin());
    }
}

std::string AutoSaveSystem::trigger_to_string(AutoSaveTrigger trigger) const {
    switch (trigger) {
        case AutoSaveTrigger::TIMER: return "Timer";
        case AutoSaveTrigger::ON_CHANGE: return "On Change";
        case AutoSaveTrigger::ON_EXIT: return "On Exit";
        case AutoSaveTrigger::ON_IDLE: return "On Idle";
        case AutoSaveTrigger::MANUAL: return "Manual";
        case AutoSaveTrigger::CRASH_RECOVERY: return "Crash Recovery";
        case AutoSaveTrigger::LOW_MEMORY: return "Low Memory";
        case AutoSaveTrigger::USER_ACTION: return "User Action";
        default: return "Unknown";
    }
}

bool AutoSaveSystem::should_save_now() const {
    return is_save_needed() &&
           std::chrono::system_clock::now() >= next_scheduled_save_;
}

bool AutoSaveSystem::is_save_needed() const {
    if (config_.save_only_changed_settings) {
        return settings_changed_;
    }
    return true;
}

std::chrono::system_clock::time_point AutoSaveSystem::calculate_next_save_time() const {
    return std::chrono::system_clock::now() + config_.interval;
}

void AutoSaveSystem::cleanup_resources() {
    try {
        cleanup_old_backups();

        // Remove crash recovery file if it exists and was used successfully
        auto recovery_path = get_crash_recovery_path();
        if (std::filesystem::exists(recovery_path)) {
            std::filesystem::remove(recovery_path);
        }
    } catch (const std::exception& e) {
        utils::Logger::instance().warning("Failed to cleanup resources: " + std::string(e.what()));
    }
}

void AutoSaveSystem::ensure_directory_exists() {
    try {
        if (!std::filesystem::exists(auto_save_directory_)) {
            std::filesystem::create_directories(auto_save_directory_);
        }
    } catch (const std::exception& e) {
        utils::Logger::instance().warning("Failed to create auto-save directory: " + std::string(e.what()));
    }
}

void AutoSaveSystem::remove_old_files(const std::filesystem::path& directory, size_t keep_count) {
    try {
        std::vector<std::filesystem::path> files;

        for (const auto& entry : std::filesystem::directory_iterator(directory)) {
            if (entry.is_regular_file()) {
                files.push_back(entry.path());
            }
        }

        // Sort by modification time (oldest first)
        std::sort(files.begin(), files.end(),
                  [](const auto& a, const auto& b) {
                      return std::filesystem::last_write_time(a) < std::filesystem::last_write_time(b);
                  });

        // Remove oldest files
        if (files.size() > keep_count) {
            for (size_t i = 0; i < files.size() - keep_count; ++i) {
                std::filesystem::remove(files[i]);
            }
        }
    } catch (const std::exception& e) {
        utils::Logger::instance().warning("Failed to remove old files: " + std::string(e.what()));
    }
}

} // namespace config
} // namespace turbo_snail