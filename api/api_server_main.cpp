/**
 * @file api_server_main.cpp
 * @brief TurboSnail API Server Main Entry Point
 * @author TurboSnail Development Team
 *
 * This file provides the main entry point for the TurboSnail API server,
 * which handles REST API requests and WebSocket connections for mobile clients.
 */

#include "rest_api_framework.hpp"
#include "realtime_sync.hpp"
#include "mobile_endpoints.hpp"
#include "push_notifications.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"

#include <iostream>
#include <string>
#include <thread>
#include <chrono>
#include <csignal>
#include <boost/program_options.hpp>

namespace po = boost::program_options;
using namespace TurboSnail::API;

// Global variables for signal handling
std::atomic<bool> g_running(true);
std::unique_ptr<RestAPIFramework> g_rest_api;
std::unique_ptr<RealtimeSyncSystem> g_realtime_sync;
std::unique_ptr<MobileEndpoints> g_mobile_endpoints;
std::unique_ptr<PushNotificationSystem> g_push_notifications;

// Signal handler for graceful shutdown
void signal_handler(int signal) {
    Logging::get().info("Received signal {}, shutting down...", signal);
    g_running = false;
}

// Initialize logging system
void initialize_logging(const std::string& log_level, const std::string& log_file) {
    if (log_level == "debug") {
        Logging::get().set_level(Logging::Level::DEBUG);
    } else if (log_level == "info") {
        Logging::get().set_level(Logging::Level::INFO);
    } else if (log_level == "warning") {
        Logging::get().set_level(Logging::Level::WARNING);
    } else if (log_level == "error") {
        Logging::get().set_level(Logging::Level::ERROR);
    } else {
        Logging::get().set_level(Logging::Level::INFO);
    }

    if (!log_file.empty()) {
        Logging::get().add_file_sink(log_file);
    }

    Logging::get().info("TurboSnail API Server starting...");
}

// Initialize push notification providers
void initialize_push_providers() {
    // Configure FCM (Firebase Cloud Messaging) for Android
    PushProvider fcm_provider;
    fcm_provider.name = "fcm";
    fcm_provider.type = "fcm";
    fcm_provider.is_enabled = true;
    fcm_provider.api_key = "your-fcm-server-key";
    fcm_provider.endpoint_url = "https://fcm.googleapis.com/fcm/send";
    fcm_provider.last_used = std::chrono::system_clock::now();
    fcm_provider.success_count = 0;
    fcm_provider.failure_count = 0;

    // Configure APNs (Apple Push Notification Service) for iOS
    PushProvider apns_provider;
    apns_provider.name = "apns";
    apns_provider.type = "apns";
    apns_provider.is_enabled = true;
    apns_provider.auth_token = "your-apns-auth-token";
    apns_provider.endpoint_url = "https://api.push.apple.com/3/device";
    apns_provider.last_used = std::chrono::system_clock::now();
    apns_provider.success_count = 0;
    apns_provider.failure_count = 0;

    // Add providers to the push notification system
    g_push_notifications->add_provider(fcm_provider);
    g_push_notifications->add_provider(apns_provider);

    Logging::get().info("Initialized push notification providers");
}

// Start background monitoring tasks
void start_monitoring_tasks() {
    std::thread([]() {
        while (g_running) {
            try {
                // Monitor system performance
                auto stats = g_realtime_sync->get_stats();

                // Log periodic status
                Logging::get().debug("System stats - Connections: {}, Messages Sent: {}, Messages Received: {}",
                                  stats.total_connections, stats.messages_sent, stats.messages_received);

                // Check for cleanup opportunities
                if (stats.total_connections > 1000) {
                    Logging::get().warning("High connection count detected, consider scaling");
                }

                std::this_thread::sleep_for(std::chrono::minutes(1));
            } catch (const std::exception& e) {
                Logging::get().error("Monitoring task error: {}", e.what());
            }
        }
    }).detach();

    std::thread([]() {
        while (g_running) {
            try {
                // Rotate log files if needed
                Logging::get().rotate_logs();
                std::this_thread::sleep_for(std::chrono::hours(24));
            } catch (const std::exception& e) {
                Logging::get().error("Log rotation error: {}", e.what());
            }
        }
    }).detach();

    Logging::get().info("Started background monitoring tasks");
}

// Initialize test data for development
void initialize_test_data() {
    // Add test printer
    RestAPIFramework::PrinterStatus test_printer;
    test_printer.id = "prt_test_12345";
    test_printer.name = "Test Printer";
    test_printer.status = "idle";
    test_printer.progress = 0.0;
    test_printer.temperature_bed = 25.0;
    test_printer.temperature_extruder = 25.0;
    test_printer.time_remaining = 0.0;
    test_printer.current_file = "";
    test_printer.error_message = "";
    test_printer.last_update = std::chrono::system_clock::now();

    g_rest_api->add_printer(test_printer);

    // Add test model
    RestAPIFramework::ModelInfo test_model;
    test_model.id = "mdl_test_12345";
    test_model.filename = "test_cube.stl";
    test_model.file_path = "/models/test_cube.stl";
    test_model.file_size = 12543;
    test_model.triangle_count = 12;
    test_model.volume = 1.0;
    test_model.bounding_box[0] = -10.0; test_model.bounding_box[1] = 10.0; // min_x, max_x
    test_model.bounding_box[2] = -10.0; test_model.bounding_box[3] = 10.0; // min_y, max_y
    test_model.bounding_box[4] = 0.0; test_model.bounding_box[5] = 10.0;   // min_z, max_z
    test_model.uploaded_at = std::chrono::system_clock::now();

    g_rest_api->add_model(test_model);

    Logging::get().info("Initialized test data for development");
}

// Main application entry point
int main(int argc, char* argv[]) {
    // Set up signal handlers
    std::signal(SIGINT, signal_handler);
    std::signal(SIGTERM, signal_handler);

#ifdef _WIN32
    std::signal(SIGBREAK, signal_handler);
#endif

    try {
        // Parse command line options
        po::options_description desc("TurboSnail API Server Options");
        desc.add_options()
            ("help,h", "Show help message")
            ("port,p", po::value<int>()->default_value(8080), "API server port")
            ("websocket-port,w", po::value<int>()->default_value(8081), "WebSocket server port")
            ("log-level,l", po::value<std::string>()->default_value("info"), "Log level (debug, info, warning, error)")
            ("log-file,f", po::value<std::string>()->default_value(""), "Log file path")
            ("data-dir,d", po::value<std::string>()->default_value("./data"), "Data directory")
            ("config-file,c", po::value<std::string>()->default_value("./config/api_server.json"), "Configuration file")
            ("test-mode,t", po::bool_switch()->default_value(false), "Enable test mode with sample data")
            ("enable-cors", po::bool_switch()->default_value(true), "Enable CORS headers")
            ("max-connections,m", po::value<int>()->default_value(1000), "Maximum concurrent connections")
            ("auth-token,a", po::value<std::string>()->default_value(""), "Authentication token for API access")
        ;

        po::variables_map vm;
        po::store(po::parse_command_line(argc, argv, desc), vm);
        po::notify(vm);

        if (vm.count("help")) {
            std::cout << desc << "\n";
            return 0;
        }

        // Extract configuration
        int port = vm["port"].as<int>();
        int websocket_port = vm["websocket-port"].as<int>();
        std::string log_level = vm["log-level"].as<std::string>();
        std::string log_file = vm["log-file"].as<std::string>();
        std::string data_dir = vm["data-dir"].as<std::string>();
        std::string config_file = vm["config-file"].as<std::string>();
        bool test_mode = vm["test-mode"].as<bool>();
        bool enable_cors = vm["enable-cors"].as<bool>();
        int max_connections = vm["max-connections"].as<int>();
        std::string auth_token = vm["auth-token"].as<std::string>();

        // Initialize logging
        initialize_logging(log_level, log_file);

        Logging::get().info("TurboSnail API Server Configuration:");
        Logging::get().info("  Port: {}", port);
        Logging::get().info("  WebSocket Port: {}", websocket_port);
        Logging::get().info("  Log Level: {}", log_level);
        Logging::get().info("  Data Directory: {}", data_dir);
        Logging::get().info("  Config File: {}", config_file);
        Logging::get().info("  Test Mode: {}", test_mode ? "enabled" : "disabled");
        Logging::get().info("  CORS: {}", enable_cors ? "enabled" : "disabled");
        Logging::get().info("  Max Connections: {}", max_connections);

        // Create data directory if it doesn't exist
        std::filesystem::create_directories(data_dir);

        // Initialize core components
        g_rest_api = std::make_unique<RestAPIFramework>();
        g_realtime_sync = std::make_unique<RealtimeSyncSystem>();
        g_push_notifications = std::make_unique<PushNotificationSystem>();

        // Set authentication token if provided
        if (!auth_token.empty()) {
            g_rest_api->set_auth_token(auth_token);
            Logging::get().info("Authentication token configured");
        }

        // Initialize push notification providers
        initialize_push_providers();

        // Create mobile endpoints
        g_mobile_endpoints = std::make_unique<MobileEndpoints>(g_rest_api, g_realtime_sync);

        // Start push notification system
        if (!g_push_notifications->initialize()) {
            Logging::get().error("Failed to initialize push notification system");
            return 1;
        }

        // Start REST API server
        if (!g_rest_api->initialize(port)) {
            Logging::get().error("Failed to initialize REST API server on port {}", port);
            return 1;
        }

        // Start WebSocket server
        if (!g_realtime_sync->initialize(websocket_port)) {
            Logging::get().error("Failed to initialize WebSocket server on port {}", websocket_port);
            return 1;
        }

        // Initialize test data if in test mode
        if (test_mode) {
            initialize_test_data();
        }

        // Start background monitoring tasks
        start_monitoring_tasks();

        Logging::get().info("TurboSnail API Server started successfully");
        Logging::get().info("REST API listening on port {}", port);
        Logging::get().info("WebSocket server listening on port {}", websocket_port);
        Logging::get().info("Press Ctrl+C to shutdown");

        // Main server loop
        while (g_running) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }

        // Graceful shutdown
        Logging::get().info("Shutting down TurboSnail API Server...");

        // Shutdown components in reverse order
        if (g_mobile_endpoints) {
            g_mobile_endpoints.reset();
        }

        if (g_push_notifications) {
            g_push_notifications->shutdown();
            g_push_notifications.reset();
        }

        if (g_realtime_sync) {
            g_realtime_sync->shutdown();
            g_realtime_sync.reset();
        }

        if (g_rest_api) {
            g_rest_api->shutdown();
            g_rest_api.reset();
        }

        Logging::get().info("TurboSnail API Server shutdown complete");

        return 0;

    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "Unknown fatal error occurred" << std::endl;
        return 1;
    }
}