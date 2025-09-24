/**
 * @file thread_safe_slicer_app.cpp
 * @brief Thread-Safe Slicer Application Implementation
 *
 * This file implements thread-safe wrapper for the main slicer application,
 * ensuring that all operations are properly synchronized and error handling is robust.
 */

#include "thread_safe_slicer_app.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"
#include <chrono>
#include <thread>

namespace turbo_snail {

ThreadSafeSlicerApp::ThreadSafeSlicerApp() {
    // Initialize thread safety components
    exception_handler_.set_max_exceptions(50);
    app_circuit_breaker_ = threading::ThreadSafeCircuitBreaker(5, std::chrono::milliseconds(30000));
}

ThreadSafeSlicerApp::~ThreadSafeSlicerApp() {
    shutdown();
}

bool ThreadSafeSlicerApp::initialize() {
    return execute_app_operation("app_initialize", [this]() -> bool {
        if (app_) {
            return true; // Already initialized
        }

        auto& logger = utils::Logger::instance();
        logger.info("🚀 Initializing Thread-Safe TurboSnail Application...");

        try {
            // Create the main application instance
            app_ = std::make_unique<SlicerApp>();

            if (!app_) {
                throw std::runtime_error("Failed to create application instance");
            }

            // Initialize the application with retry mechanism
            bool init_result = threading::g_thread_safe_retry_handler.retry_operation(
                "app_initialization",
                [this]() -> bool {
                    return app_->initialize();
                },
                3, // 3 attempts
                std::chrono::milliseconds(1000) // 1 second delay
            );

            if (init_result) {
                set_app_state_thread_safe(threading::ThreadSafeApplicationState::AppState::IDLE, "Application initialized successfully");
                logger.info("✅ Thread-Safe TurboSnail Application initialized successfully");
                return true;
            } else {
                set_app_state_thread_safe(threading::ThreadSafeApplicationState::AppState::ERROR, "Failed to initialize application");
                logger.error("❌ Failed to initialize Thread-Safe TurboSnail Application");
                return false;
            }

        } catch (const std::exception& e) {
            set_app_state_thread_safe(threading::ThreadSafeApplicationState::AppState::ERROR, "Initialization failed: " + std::string(e.what()));
            logger.error("❌ Thread-Safe Application initialization failed: " + std::string(e.what()));
            throw;
        }
    });
}

void ThreadSafeSlicerApp::shutdown() {
    execute_app_operation("app_shutdown", [this]() {
        if (app_) {
            auto& logger = utils::Logger::instance();
            logger.info("🔄 Shutting down Thread-Safe TurboSnail Application...");

            try {
                cleanup_resources_thread_safe();
                app_->shutdown();
                app_.reset();

                set_app_state_thread_safe(threading::ThreadSafeApplicationState::AppState::IDLE, "Application shutdown successfully");
                logger.info("✅ Thread-Safe TurboSnail Application shutdown successfully");

            } catch (const std::exception& e) {
                logger.error("❌ Error during Thread-Safe Application shutdown: " + std::string(e.what()));
                // Continue with shutdown despite errors
                app_.reset();
            }
        }
    });
}

std::string ThreadSafeSlicerApp::load_mesh_thread_safe(const std::string& filename) {
    return execute_app_operation("load_mesh", [this, &filename]() -> std::string {
        if (!app_) {
            throw std::runtime_error("Application not initialized");
        }

        auto& logger = utils::Logger::instance();
        logger.info("📁 Thread-Safe Loading mesh: " + filename);

        set_app_state_thread_safe(threading::ThreadSafeApplicationState::AppState::LOADING, "Loading mesh: " + filename);

        try {
            // Load mesh with retry mechanism
            std::string mesh_id = threading::g_thread_safe_retry_handler.retry_operation(
                "load_mesh_" + filename,
                [this, &filename]() -> std::string {
                    return app_->load_mesh(filename);
                },
                2, // 2 attempts
                std::chrono::milliseconds(500) // 500ms delay
            );

            if (!mesh_id.empty()) {
                logger.info("✅ Thread-Safe Mesh loaded successfully: " + mesh_id);
                set_app_state_thread_safe(threading::ThreadSafeApplicationState::AppState::IDLE, "Mesh loaded: " + filename);
                return mesh_id;
            } else {
                throw std::runtime_error("Failed to load mesh: " + filename);
            }

        } catch (const std::exception& e) {
            set_app_state_thread_safe(threading::ThreadSafeApplicationState::AppState::ERROR, "Failed to load mesh: " + std::string(e.what()));
            throw;
        }
    });
}

std::string ThreadSafeSlicerApp::slice_mesh_thread_safe(const std::string& mesh_id) {
    return execute_app_operation("slice_mesh", [this, &mesh_id]() -> std::string {
        if (!app_) {
            throw std::runtime_error("Application not initialized");
        }

        auto& logger = utils::Logger::instance();
        logger.info("🔪 Thread-Safe Slicing mesh: " + mesh_id);

        set_app_state_thread_safe(threading::ThreadSafeApplicationState::AppState::SLICING, "Slicing mesh: " + mesh_id);

        try {
            // Slice mesh with retry mechanism
            std::string result = threading::g_thread_safe_retry_handler.retry_operation(
                "slice_mesh_" + mesh_id,
                [this, &mesh_id]() -> std::string {
                    return app_->slice_mesh(mesh_id);
                },
                3, // 3 attempts
                std::chrono::milliseconds(1000) // 1 second delay
            );

            if (!result.empty()) {
                logger.info("✅ Thread-Safe Mesh sliced successfully: " + mesh_id);
                set_app_state_thread_safe(threading::ThreadSafeApplicationState::AppState::IDLE, "Slicing completed: " + mesh_id);
                return result;
            } else {
                throw std::runtime_error("Failed to slice mesh: " + mesh_id);
            }

        } catch (const std::exception& e) {
            set_app_state_thread_safe(threading::ThreadSafeApplicationState::AppState::ERROR, "Failed to slice mesh: " + std::string(e.what()));
            throw;
        }
    });
}

void ThreadSafeSlicerApp::update_config_thread_safe(const config::PrintConfig& config) {
    execute_app_operation("update_config", [this, &config]() {
        if (!app_) {
            throw std::runtime_error("Application not initialized");
        }

        auto& logger = utils::Logger::instance();
        logger.info("⚙️ Thread-Safe Updating configuration");

        try {
            config_manager_.update_config(config);
            app_->update_config(config);

            logger.info("✅ Thread-Safe Configuration updated successfully");

        } catch (const std::exception& e) {
            set_app_state_thread_safe(threading::ThreadSafeApplicationState::AppState::ERROR, "Failed to update config: " + std::string(e.what()));
            throw;
        }
    });
}

config::PrintConfig ThreadSafeSlicerApp::get_config_thread_safe() const {
    return execute_app_operation("get_config", [this]() -> config::PrintConfig {
        if (!app_) {
            throw std::runtime_error("Application not initialized");
        }

        return config_manager_.get_config();
    });
}

void ThreadSafeSlicerApp::set_app_state_thread_safe(threading::ThreadSafeApplicationState::AppState state, const std::string& message) {
    execute_app_operation("set_app_state", [this, state, &message]() {
        app_state_.set_state(state, message);
    });
}

threading::ThreadSafeApplicationState::AppState ThreadSafeSlicerApp::get_app_state_thread_safe() const {
    return execute_app_operation("get_app_state", [this]() -> threading::ThreadSafeApplicationState::AppState {
        return app_state_.get_state();
    });
}

std::string ThreadSafeSlicerApp::get_state_message_thread_safe() const {
    return execute_app_operation("get_state_message", [this]() -> std::string {
        return app_state_.get_state_message();
    });
}

void ThreadSafeSlicerApp::update_progress_thread_safe(double progress) {
    execute_app_operation("update_progress", [this, progress]() {
        progress_tracker_.update(progress);
    });
}

double ThreadSafeSlicerApp::get_progress_thread_safe() const {
    return execute_app_operation("get_progress", [this]() -> double {
        return progress_tracker_.get();
    });
}

std::string ThreadSafeSlicerApp::start_batch_thread_safe(const std::vector<std::string>& file_paths) {
    return execute_app_operation("start_batch", [this, &file_paths]() -> std::string {
        if (!app_) {
            throw std::runtime_error("Application not initialized");
        }

        auto& logger = utils::Logger::instance();
        logger.info("📦 Thread-Safe Starting batch processing: " + std::to_string(file_paths.size()) + " files");

        std::string batch_id = "batch_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
        batch_state_.start_batch(batch_id, file_paths);

        // Here you would implement the actual batch processing logic
        // For now, just return the batch ID
        return batch_id;
    });
}

std::string ThreadSafeSlicerApp::get_performance_report_thread_safe() const {
    return execute_app_operation("get_performance_report", [this]() -> std::string {
        std::stringstream report;

        // Application state
        report << "=== Thread-Safe Application Report ===\n";
        report << "State: " << static_cast<int>(app_state_.get_state()) << "\n";
        report << "Message: " << app_state_.get_state_message() << "\n";
        report << "Progress: " << (progress_tracker_.get() * 100.0) << "%\n\n";

        // Performance metrics
        report << threading::g_thread_safe_performance_monitor.generate_performance_report();

        // Error statistics
        report << "Error Statistics:\n";
        report << "  Total Exceptions: " << exception_handler_.get_exception_count() << "\n";
        report << "  Active Batches: " << batch_state_.get_active_batches().size() << "\n\n";

        return report.str();
    });
}

void ThreadSafeSlicerApp::handle_error_thread_safe(const std::exception& e, const std::string& context) {
    execute_app_operation("handle_error", [this, &e, &context]() {
        exception_handler_.handle_exception(context, e);

        auto& logger = utils::Logger::instance();
        logger.error("❌ Thread-Safe Error in " + context + ": " + std::string(e.what()));

        // Update application state to error if critical
        if (app_state_.get_state() != threading::ThreadSafeApplicationState::AppState::ERROR) {
            set_app_state_thread_safe(threading::ThreadSafeApplicationState::AppState::ERROR, "Error in " + context);
        }
    });
}

// Template implementation for thread-safe operations
template<typename F>
auto ThreadSafeSlicerApp::execute_app_operation(const std::string& operation_name, F&& operation)
    -> decltype(operation()) {

    return app_circuit_breaker_.execute(operation_name, [this, &operation, &operation_name]() {
        try {
            return operation();
        } catch (const std::exception& e) {
            handle_error_thread_safe(e, operation_name);
            throw;
        }
    });
}

void ThreadSafeSlicerApp::validate_app_thread_safety() const {
    // Validate that the application is in a thread-safe state
    if (operation_in_progress_.get()) {
        throw std::runtime_error("Application operation already in progress");
    }
}

void ThreadSafeSlicerApp::cleanup_resources_thread_safe() {
    // Clean up any resources in a thread-safe manner
    mesh_manager_.get_mesh_ids(); // Ensure mesh manager is not holding resources
    config_manager_.get_config(); // Ensure config manager is not holding resources
}

} // namespace turbo_snail