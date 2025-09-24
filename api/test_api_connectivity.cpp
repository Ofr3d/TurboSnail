/**
 * @file test_api_connectivity.cpp
 * @brief Test API connectivity and basic functionality
 * @author TurboSnail Development Team
 *
 * This file provides basic tests for API connectivity and functionality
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
#include <cassert>

using namespace TurboSnail::API;

/**
 * @brief Test basic REST API functionality
 */
bool test_rest_api() {
    Logging::get().info("Testing REST API functionality...");

    try {
        // Create REST API instance
        auto rest_api = std::make_unique<RestAPIFramework>();

        // Test initialization
        if (!rest_api->initialize(8080)) {
            Logging::get().error("Failed to initialize REST API");
            return false;
        }

        Logging::get().info("REST API initialized successfully");

        // Test printer management
        RestAPIFramework::PrinterStatus test_printer;
        test_printer.id = "test_printer_1";
        test_printer.name = "Test Printer";
        test_printer.status = "idle";
        test_printer.progress = 0.0;
        test_printer.temperature_bed = 25.0;
        test_printer.temperature_extruder = 25.0;
        test_printer.time_remaining = 0.0;
        test_printer.current_file = "";
        test_printer.error_message = "";
        test_printer.last_update = std::chrono::system_clock::now();

        rest_api->add_printer(test_printer);
        Logging::get().info("Test printer added successfully");

        // Test model management
        RestAPIFramework::ModelInfo test_model;
        test_model.id = "test_model_1";
        test_model.filename = "test_cube.stl";
        test_model.file_path = "/models/test_cube.stl";
        test_model.file_size = 12543;
        test_model.triangle_count = 12;
        test_model.volume = 1.0;
        test_model.bounding_box[0] = -10.0; test_model.bounding_box[1] = 10.0;
        test_model.bounding_box[2] = -10.0; test_model.bounding_box[3] = 10.0;
        test_model.bounding_box[4] = 0.0; test_model.bounding_box[5] = 10.0;
        test_model.uploaded_at = std::chrono::system_clock::now();

        rest_api->add_model(test_model);
        Logging::get().info("Test model added successfully");

        // Test print job management
        RestAPIFramework::PrintJob test_job;
        test_job.id = "test_job_1";
        test_job.model_file = "test_cube.stl";
        test_job.gcode_file = "test_cube.gcode";
        test_job.status = "queued";
        test_job.created_at = std::chrono::system_clock::now();

        rest_api->add_print_job(test_job);
        Logging::get().info("Test print job added successfully");

        // Test JSON serialization
        std::string printer_json = serialize_to_json(test_printer);
        std::string model_json = serialize_to_json(test_model);
        std::string job_json = serialize_to_json(test_job);

        Logging::get().debug("Printer JSON: {}", printer_json);
        Logging::get().debug("Model JSON: {}", model_json);
        Logging::get().debug("Job JSON: {}", job_json);

        // Test authentication
        rest_api->set_auth_token("test_token_12345");
        Logging::get().info("Authentication token set");

        // Shutdown
        rest_api->shutdown();
        Logging::get().info("REST API shutdown successfully");

        return true;

    } catch (const std::exception& e) {
        Logging::get().error("REST API test failed: {}", e.what());
        return false;
    }
}

/**
 * @brief Test real-time synchronization system
 */
bool test_realtime_sync() {
    Logging::get().info("Testing real-time synchronization system...");

    try {
        // Create real-time sync instance
        auto sync_system = std::make_unique<RealtimeSyncSystem>();

        // Test initialization
        if (!sync_system->initialize(8081)) {
            Logging::get().error("Failed to initialize real-time sync system");
            return false;
        }

        Logging::get().info("Real-time sync system initialized successfully");

        // Test client management
        RealtimeSyncSystem::WebSocketClient test_client;
        test_client.id = "test_client_1";
        test_client.client_type = "mobile";
        test_client.user_id = "test_user_1";
        test_client.device_id = "test_device_1";
        test_client.is_authenticated = false;
        test_client.connected_at = std::chrono::system_clock::now();
        test_client.last_activity = test_client.connected_at;

        std::string client_id = sync_system->add_client(test_client);
        Logging::get().info("Test client added with ID: {}", client_id);

        // Test subscription management
        sync_system->subscribe(client_id, "printer_updates");
        sync_system->subscribe(client_id, "print_jobs");

        auto subscriptions = sync_system->get_subscriptions(client_id);
        Logging::get().info("Client subscriptions: {}", subscriptions.size());

        // Test message sending
        RealtimeSyncSystem::SyncMessage test_message;
        test_message.id = sync_system->generate_message_id();
        test_message.type = "test_message";
        test_message.target = "client";
        test_message.target_id = client_id;
        test_message.data = "Hello, World!";
        test_message.timestamp = std::chrono::system_clock::now();

        bool sent = sync_system->send_message(client_id, test_message);
        Logging::get().info("Test message sent: {}", sent);

        // Test statistics
        auto stats = sync_system->get_stats();
        Logging::get().info("System stats - Connections: {}, Messages Sent: {}, Messages Received: {}",
                          stats.total_connections, stats.messages_sent, stats.messages_received);

        // Test push notifications
        sync_system->send_print_notification("test_user_1", "info", "This is a test notification");
        Logging::get().info("Test notification sent");

        // Shutdown
        sync_system->shutdown();
        Logging::get().info("Real-time sync system shutdown successfully");

        return true;

    } catch (const std::exception& e) {
        Logging::get().error("Real-time sync test failed: {}", e.what());
        return false;
    }
}

/**
 * @brief Test mobile endpoints
 */
bool test_mobile_endpoints() {
    Logging::get().info("Testing mobile endpoints...");

    try {
        // Create REST API and sync system instances
        auto rest_api = std::make_unique<RestAPIFramework>();
        auto sync_system = std::make_unique<RealtimeSyncSystem>();

        // Initialize components
        if (!rest_api->initialize(8080)) {
            Logging::get().error("Failed to initialize REST API");
            return false;
        }

        if (!sync_system->initialize(8081)) {
            Logging::get().error("Failed to initialize real-time sync system");
            return false;
        }

        // Create mobile endpoints
        auto mobile_endpoints = std::make_unique<MobileEndpoints>(rest_api, sync_system);
        Logging::get().info("Mobile endpoints created successfully");

        // Test device registration
        MobileEndpoints::MobileDevice test_device;
        test_device.id = "test_device_1";
        test_device.user_id = "test_user_1";
        test_device.device_type = "ios";
        test_device.device_model = "iPhone 14";
        test_device.os_version = "17.0";
        test_device.app_version = "1.0.0";
        test_device.push_token = "test_push_token_12345";
        test_device.locale = "en";
        test_device.timezone = "UTC";
        test_device.registered_at = std::chrono::system_clock::now();
        test_device.last_activity = test_device.registered_at;
        test_device.is_enabled = true;
        test_device.is_background = false;
        test_device.battery_level = 100.0;
        test_device.network_type = "wifi";
        test_device.signal_strength = 100;

        bool registered = mobile_endpoints->register_device(test_device);
        Logging::get().info("Device registration: {}", registered);

        // Test print job creation
        MobileEndpoints::MobilePrintJob test_job;
        test_job.id = "mobile_job_1";
        test_job.user_id = "test_user_1";
        test_job.device_id = "test_device_1";
        test_job.model_file = "test_cube.stl";
        test_job.printer_id = "test_printer_1";
        test_job.status = "queued";
        test_job.progress = 0.0;
        test_job.created_at = std::chrono::system_clock::now();
        test_job.is_prioritized = false;
        test_job.is_background = false;

        std::string job_id = mobile_endpoints->create_mobile_print_job(test_job);
        Logging::get().info("Mobile print job created with ID: {}", job_id);

        // Test network conditions
        MobileEndpoints::NetworkCondition network_condition;
        network_condition.type = "wifi";
        network_condition.signal_strength = 85;
        network_condition.bandwidth_mbps = 50.0;
        network_condition.latency_ms = 25;
        network_condition.is_metered = false;
        network_condition.is_roaming = false;

        mobile_endpoints->update_network_condition("test_device_1", network_condition);
        Logging::get().info("Network condition updated");

        // Test compression settings
        bool should_compress = mobile_endpoints->should_use_compressed_data("test_device_1");
        bool should_reduce_quality = mobile_endpoints->should_reduce_quality("test_device_1");

        Logging::get().info("Compression settings - Compress: {}, Reduce Quality: {}",
                          should_compress, should_reduce_quality);

        // Test mobile settings
        std::map<std::string, std::string> mobile_settings = {
            {"auto_optimize", "true"},
            {"background_sync", "true"},
            {"battery_optimization", "true"},
            {"high_quality_previews", "true"}
        };

        mobile_endpoints->sync_mobile_settings("test_device_1", mobile_settings);
        Logging::get().info("Mobile settings synchronized");

        // Shutdown
        mobile_endpoints.reset();
        sync_system->shutdown();
        rest_api->shutdown();

        Logging::get().info("Mobile endpoints test completed successfully");
        return true;

    } catch (const std::exception& e) {
        Logging::get().error("Mobile endpoints test failed: {}", e.what());
        return false;
    }
}

/**
 * @brief Test push notification system
 */
bool test_push_notifications() {
    Logging::get().info("Testing push notification system...");

    try {
        // Create push notification system
        auto push_system = std::make_unique<PushNotificationSystem>();

        // Test initialization
        if (!push_system->initialize()) {
            Logging::get().error("Failed to initialize push notification system");
            return false;
        }

        Logging::get().info("Push notification system initialized successfully");

        // Test provider management
        PushNotificationSystem::PushProvider test_provider;
        test_provider.name = "test_provider";
        test_provider.type = "fcm";
        test_provider.is_enabled = true;
        test_provider.api_key = "test_api_key";
        test_provider.endpoint_url = "https://test.endpoint.com";
        test_provider.last_used = std::chrono::system_clock::now();
        test_provider.success_count = 0;
        test_provider.failure_count = 0;

        push_system->add_provider(test_provider);
        Logging::get().info("Test provider added successfully");

        // Test message creation
        PushNotificationSystem::PushMessage test_message;
        test_message.id = push_system->generate_message_id();
        test_message.title = "Test Notification";
        test_message.body = "This is a test notification";
        test_message.type = "info";
        test_message.category = "system";
        test_message.user_id = "test_user_1";
        test_message.device_id = "test_device_1";
        test_message.priority = "normal";
        test_message.sound = "default";
        test_message.created_at = std::chrono::system_clock::now();
        test_message.ttl = 3600;
        test_message.is_silent = false;
        test_message.is_background = false;
        test_message.requires_ack = false;

        std::string message_id = push_system->send_message(test_message);
        Logging::get().info("Test push message sent with ID: {}", message_id);

        // Test print-specific notifications
        push_system->send_print_job_started("test_user_1", "test_job_1", "Test Cube");
        push_system->send_print_job_completed("test_user_1", "test_job_1", "Test Cube");
        push_system->send_print_job_failed("test_user_1", "test_job_1", "Test error message");
        push_system->send_print_job_paused("test_user_1", "test_job_1", "Test pause reason");

        Logging::get().info("Print-specific notifications sent");

        // Test system notifications
        push_system->send_system_update_available("test_user_1", "1.0.1", "Test changelog");
        push_system->send_maintenance_reminder("test_user_1", "test_printer_1", "nozzle_cleaning");
        push_system->send_storage_warning("test_user_1", 80.0, 100.0);

        Logging::get().info("System notifications sent");

        // Test statistics
        auto stats = push_system->get_stats();
        Logging::get().info("Push notification stats - Sent: {}, Delivered: {}, Failed: {}",
                          stats.total_sent, stats.total_delivered, stats.total_failed);

        // Shutdown
        push_system->shutdown();
        Logging::get().info("Push notification system shutdown successfully");

        return true;

    } catch (const std::exception& e) {
        Logging::get().error("Push notification system test failed: {}", e.what());
        return false;
    }
}

/**
 * @brief Performance test
 */
bool test_performance() {
    Logging::get().info("Testing API performance...");

    try {
        PerformanceTimer timer;
        const int test_iterations = 1000;

        // Test REST API performance
        timer.start();
        for (int i = 0; i < test_iterations; ++i) {
            // Simulate API operations
            auto rest_api = std::make_unique<RestAPIFramework>();
            rest_api->initialize(8080 + i % 100);
            rest_api->shutdown();
        }
        double rest_api_time = timer.stop();

        Logging::get().info("REST API performance: {} operations in {:.2f} ms ({:.2f} ops/sec)",
                          test_iterations, rest_api_time, test_iterations / (rest_api_time / 1000.0));

        // Test real-time sync performance
        timer.start();
        auto sync_system = std::make_unique<RealtimeSyncSystem>();
        sync_system->initialize(8081);

        for (int i = 0; i < test_iterations; ++i) {
            RealtimeSyncSystem::SyncMessage message;
            message.id = sync_system->generate_message_id();
            message.type = "test_message";
            message.data = "Performance test data";
            message.timestamp = std::chrono::system_clock::now();

            sync_system->queue_message(message);
        }

        double sync_time = timer.stop();
        sync_system->shutdown();

        Logging::get().info("Real-time sync performance: {} operations in {:.2f} ms ({:.2f} ops/sec)",
                          test_iterations, sync_time, test_iterations / (sync_time / 1000.0));

        return true;

    } catch (const std::exception& e) {
        Logging::get().error("Performance test failed: {}", e.what());
        return false;
    }
}

/**
 * @brief Main test function
 */
int main() {
    // Initialize logging
    Logging::get().set_level(Logging::Level::INFO);
    Logging::get().info("Starting TurboSnail API connectivity tests...");

    bool all_tests_passed = true;

    // Run individual tests
    if (!test_rest_api()) {
        Logging::get().error("REST API test failed");
        all_tests_passed = false;
    }

    if (!test_realtime_sync()) {
        Logging::get().error("Real-time sync test failed");
        all_tests_passed = false;
    }

    if (!test_mobile_endpoints()) {
        Logging::get().error("Mobile endpoints test failed");
        all_tests_passed = false;
    }

    if (!test_push_notifications()) {
        Logging::get().error("Push notification system test failed");
        all_tests_passed = false;
    }

    if (!test_performance()) {
        Logging::get().error("Performance test failed");
        all_tests_passed = false;
    }

    // Final result
    if (all_tests_passed) {
        Logging::get().info("All API connectivity tests passed!");
        return 0;
    } else {
        Logging::get().error("Some tests failed!");
        return 1;
    }
}