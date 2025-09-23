/**
 * @file thread_safe_application_state.hpp
 * @brief Thread-Safe Application State Management for TurboSnail
 *
 * This module provides thread-safe management of application state,
 * ensuring that concurrent operations don't cause race conditions
 * in the main application components.
 */

#pragma once

#include "thread_safe_wrapper.hpp"
#include "../utils/error_handling.hpp"
#include "../engine/geometry/geometry_types.hpp"
#include "../config/gcode/print_config.hpp"
#include <memory>
#include <vector>
#include <string>
#include <unordered_map>

namespace turbo_snail {
namespace threading {

/**
 * @brief Thread-safe mesh data management
 */
class ThreadSafeMeshManager {
public:
    void add_mesh(const std::string& id, std::shared_ptr<geometry::Mesh> mesh) {
        std::lock_guard<std::mutex> lock(mutex_);
        meshes_[id] = mesh;
        condition_.notify_all();
    }

    std::shared_ptr<geometry::Mesh> get_mesh(const std::string& id) {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = meshes_.find(id);
        return it != meshes_.end() ? it->second : nullptr;
    }

    void remove_mesh(const std::string& id) {
        std::lock_guard<std::mutex> lock(mutex_);
        meshes_.erase(id);
    }

    std::vector<std::string> get_mesh_ids() const {
        std::lock_guard<std::mutex> lock(mutex_);
        std::vector<std::string> ids;
        for (const auto& pair : meshes_) {
            ids.push_back(pair.first);
        }
        return ids;
    }

    void wait_for_mesh(const std::string& id, std::chrono::milliseconds timeout) {
        std::unique_lock<std::mutex> lock(mutex_);
        condition_.wait_for(lock, timeout, [this, &id] {
            return meshes_.find(id) != meshes_.end();
        });
    }

private:
    mutable std::mutex mutex_;
    std::condition_variable condition_;
    std::unordered_map<std::string, std::shared_ptr<geometry::Mesh>> meshes_;
};

/**
 * @brief Thread-safe settings management
 */
class ThreadSafeSettingsManager {
public:
    void set_setting(const std::string& key, const std::string& value) {
        std::lock_guard<std::mutex> lock(mutex_);
        settings_[key] = value;
        condition_.notify_all();
    }

    std::string get_setting(const std::string& key, const std::string& default_value = "") {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = settings_.find(key);
        return it != settings_.end() ? it->second : default_value;
    }

    void set_int_setting(const std::string& key, int value) {
        set_setting(key, std::to_string(value));
    }

    int get_int_setting(const std::string& key, int default_value = 0) {
        std::string value = get_setting(key, std::to_string(default_value));
        try {
            return std::stoi(value);
        } catch (...) {
            return default_value;
        }
    }

    void set_double_setting(const std::string& key, double value) {
        set_setting(key, std::to_string(value));
    }

    double get_double_setting(const std::string& key, double default_value = 0.0) {
        std::string value = get_setting(key, std::to_string(default_value));
        try {
            return std::stod(value);
        } catch (...) {
            return default_value;
        }
    }

    void set_bool_setting(const std::string& key, bool value) {
        set_setting(key, value ? "true" : "false");
    }

    bool get_bool_setting(const std::string& key, bool default_value = false) {
        std::string value = get_setting(key, default_value ? "true" : "false");
        return value == "true" || value == "1";
    }

    void wait_for_setting(const std::string& key, std::chrono::milliseconds timeout) {
        std::unique_lock<std::mutex> lock(mutex_);
        condition_.wait_for(lock, timeout, [this, &key] {
            return settings_.find(key) != settings_.end();
        });
    }

private:
    mutable std::mutex mutex_;
    std::condition_variable condition_;
    std::unordered_map<std::string, std::string> settings_;
};

/**
 * @brief Thread-safe print configuration management
 */
class ThreadSafePrintConfigManager {
public:
    void update_config(const config::PrintConfig& config) {
        std::lock_guard<std::mutex> lock(mutex_);
        config_ = config;
        condition_.notify_all();
    }

    config::PrintConfig get_config() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return config_;
    }

    void set_layer_height(double height) {
        std::lock_guard<std::mutex> lock(mutex_);
        config_.layer_height = height;
    }

    double get_layer_height() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return config_.layer_height;
    }

    void set_infill_density(double density) {
        std::lock_guard<std::mutex> lock(mutex_);
        config_.infill_density = density;
    }

    double get_infill_density() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return config_.infill_density;
    }

    void set_print_speed(double speed) {
        std::lock_guard<std::mutex> lock(mutex_);
        config_.print_speed = speed;
    }

    double get_print_speed() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return config_.print_speed;
    }

    void wait_for_config_update(std::chrono::milliseconds timeout) {
        std::unique_lock<std::mutex> lock(mutex_);
        condition_.wait_for(lock, timeout);
    }

private:
    mutable std::mutex mutex_;
    std::condition_variable condition_;
    config::PrintConfig config_;
};

/**
 * @brief Thread-safe application state manager
 */
class ThreadSafeApplicationState {
public:
    enum class AppState {
        IDLE,
        LOADING,
        SLICING,
        GENERATING_GCODE,
        PRINTING,
        ERROR
    };

    void set_state(AppState new_state, const std::string& message = "") {
        std::lock_guard<std::mutex> lock(mutex_);

        // Validate state transitions
        if (!is_valid_transition(current_state_, new_state)) {
            utils::ErrorHandler::instance().report_error(
                utils::ErrorCategory::CONFIGURATION,
                utils::ErrorSeverity::WARNING,
                "Invalid state transition from " + state_to_string(current_state_) +
                " to " + state_to_string(new_state),
                "State validation failed",
                "ThreadSafeApplicationState::set_state"
            );
            return;
        }

        current_state_ = new_state;
        state_message_ = message;
        last_state_change_ = std::chrono::steady_clock::now();
        condition_.notify_all();
    }

    AppState get_state() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return current_state_;
    }

    std::string get_state_message() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return state_message_;
    }

    void wait_for_state(AppState target_state, std::chrono::milliseconds timeout) {
        std::unique_lock<std::mutex> lock(mutex_);
        condition_.wait_for(lock, timeout, [this, target_state] {
            return current_state_ == target_state;
        });
    }

    bool is_state(AppState state) const {
        std::lock_guard<std::mutex> lock(mutex_);
        return current_state_ == state;
    }

    std::chrono::steady_clock::time_point get_last_state_change() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return last_state_change_;
    }

private:
    bool is_valid_transition(AppState from, AppState to) const {
        // Basic state transition validation
        switch (from) {
            case AppState::IDLE:
                return to == AppState::LOADING || to == AppState::SLICING;
            case AppState::LOADING:
                return to == AppState::IDLE || to == AppState::SLICING || to == AppState::ERROR;
            case AppState::SLICING:
                return to == AppState::IDLE || to == AppState::GENERATING_GCODE || to == AppState::ERROR;
            case AppState::GENERATING_GCODE:
                return to == AppState::IDLE || to == AppState::PRINTING || to == AppState::ERROR;
            case AppState::PRINTING:
                return to == AppState::IDLE || to == AppState::ERROR;
            case AppState::ERROR:
                return to == AppState::IDLE;
            default:
                return false;
        }
    }

    std::string state_to_string(AppState state) const {
        switch (state) {
            case AppState::IDLE: return "IDLE";
            case AppState::LOADING: return "LOADING";
            case AppState::SLICING: return "SLICING";
            case AppState::GENERATING_GCODE: return "GENERATING_GCODE";
            case AppState::PRINTING: return "PRINTING";
            case AppState::ERROR: return "ERROR";
            default: return "UNKNOWN";
        }
    }

    mutable std::mutex mutex_;
    std::condition_variable condition_;
    AppState current_state_ = AppState::IDLE;
    std::string state_message_;
    std::chrono::steady_clock::time_point last_state_change_;
};

/**
 * @brief Thread-safe batch processing state
 */
class ThreadSafeBatchState {
public:
    struct BatchInfo {
        std::string batch_id;
        std::vector<std::string> file_ids;
        double progress = 0.0;
        bool completed = false;
        bool failed = false;
        std::string error_message;
    };

    void start_batch(const std::string& batch_id, const std::vector<std::string>& file_ids) {
        std::lock_guard<std::mutex> lock(mutex_);
        BatchInfo info;
        info.batch_id = batch_id;
        info.file_ids = file_ids;
        batches_[batch_id] = info;
        condition_.notify_all();
    }

    void update_batch_progress(const std::string& batch_id, double progress) {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = batches_.find(batch_id);
        if (it != batches_.end()) {
            it->second.progress = std::clamp(progress, 0.0, 1.0);
            condition_.notify_all();
        }
    }

    void complete_batch(const std::string& batch_id, bool success = true, const std::string& error = "") {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = batches_.find(batch_id);
        if (it != batches_.end()) {
            it->second.completed = true;
            it->second.failed = !success;
            it->second.error_message = error;
            condition_.notify_all();
        }
    }

    BatchInfo get_batch_info(const std::string& batch_id) const {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = batches_.find(batch_id);
        return it != batches_.end() ? it->second : BatchInfo();
    }

    std::vector<std::string> get_active_batches() const {
        std::lock_guard<std::mutex> lock(mutex_);
        std::vector<std::string> active;
        for (const auto& pair : batches_) {
            if (!pair.second.completed) {
                active.push_back(pair.first);
            }
        }
        return active;
    }

    void wait_for_batch_completion(const std::string& batch_id, std::chrono::milliseconds timeout) {
        std::unique_lock<std::mutex> lock(mutex_);
        condition_.wait_for(lock, timeout, [this, &batch_id] {
            auto it = batches_.find(batch_id);
            return it != batches_.end() && it->second.completed;
        });
    }

private:
    mutable std::mutex mutex_;
    std::condition_variable condition_;
    std::unordered_map<std::string, BatchInfo> batches_;
};

} // namespace threading
} // namespace turbo_snail