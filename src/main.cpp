/**
 * @file main.cpp
 * @brief Main entry point for TurboSnail GUI application
 *
 * This is the new modular entry point that replaces the monolithic
 * turbo_snail_main.cpp with a clean, maintainable architecture.
 */

#include "gui/application_manager.hpp"
#include "../utils/logging.hpp"
#include "../utils/error_handling.hpp"

#include <iostream>
#include <memory>

/**
 * @brief Application entry point
 *
 * Replaces the monolithic 2,383-line turbo_snail_main.cpp with a clean,
 * modular architecture that properly separates concerns and uses the
 * existing excellent SlicerApp class as the core engine.
 */
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    try {
        // Initialize logging system
        utils::Logger& logger = utils::Logger::instance();
        logger.info("🚀 TurboSnail v1.0.0 - Industrial 3D Slicer starting...");

        // Create and initialize application manager
        auto app_manager = std::make_unique<turbo_snail::gui::ApplicationManager>();

        // Set up error handling callback
        app_manager->set_on_error_callback([&logger](const std::string& error) {
            logger.error("❌ Application Error: {}", error);
        });

        // Initialize the application
        if (!app_manager->initialize(hInstance, nCmdShow)) {
            logger.error("❌ Failed to initialize application");
            return 1;
        }

        logger.info("✅ Application initialized successfully");

        // Run the main message loop
        int result = app_manager->run_message_loop();

        logger.info("🏁 Application shutting down gracefully");
        return result;

    } catch (const std::exception& e) {
        // Handle any uncaught exceptions
        std::string error_msg = "Fatal error: " + std::string(e.what());

        // Try to use logging system if available
        try {
            utils::Logger::instance().error("💥 {}", error_msg);
        } catch (...) {
            // Fallback to console if logging fails
            std::cerr << "💥 " << error_msg << std::endl;
        }

        // Show error message box
        MessageBoxA(nullptr, error_msg.c_str(), "TurboSnail - Fatal Error", MB_ICONERROR | MB_OK);

        return 1;

    } catch (...) {
        // Handle unknown exceptions
        std::string error_msg = "Unknown fatal error occurred";

        try {
            utils::Logger::instance().error("💥 {}", error_msg);
        } catch (...) {
            std::cerr << "💥 " << error_msg << std::endl;
        }

        MessageBoxA(nullptr, error_msg.c_str(), "TurboSnail - Fatal Error", MB_ICONERROR | MB_OK);

        return 1;
    }
}