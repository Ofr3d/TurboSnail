/**
 * @file professional_demo.cpp
 * @brief Demo application showcasing the ProfessionalMainWindow system
 *
 * This is a standalone demo that demonstrates the unified professional interface
 * framework with all integrated components.
 */

#include <windows.h>
#include <iostream>
#include <memory>

#include "ui/imgui/professional_main_window.hpp"
#include "ui/imgui/complete_tabbed_settings.hpp"
#include "ui/imgui/top_ribbon_system.hpp"
#include "ui/imgui/theme_manager.hpp"
#include "utils/logging.hpp"

using namespace turbo_snail;
using namespace turbo_snail::gui::professional;

class ProfessionalDemoApp {
public:
    ProfessionalDemoApp() : logger_(utils::Logger::instance()) {}

    bool initialize() {
        try {
            logger_.info("🚀 Initializing Professional Demo Application...");

            // Create ProfessionalMainWindow with default configuration
            ProfessionalWindowConfig config;
            config.window_title = "TurboSnail Professional - Demo";
            config.window_size = ImVec2(1400, 900);
            config.start_maximized = false;
            config.enable_d3d11_debug = false;
            config.enable_vsync = true;
            config.default_layout_mode = LayoutConfig::Mode::DEFAULT;

            main_window_ = ProfessionalMainWindowFactory::create_window(config);
            if (!main_window_) {
                logger_.error("Failed to create ProfessionalMainWindow");
                return false;
            }

            // Setup demo-specific callbacks
            setup_demo_callbacks();

            // Initialize demo data
            initialize_demo_data();

            logger_.info("✅ Professional Demo Application initialized successfully");
            return true;

        } catch (const std::exception& e) {
            logger_.error("💥 Exception during initialization: " + std::string(e.what()));
            return false;
        }
    }

    int run() {
        if (!main_window_) {
            logger_.error("Cannot run: ProfessionalMainWindow not initialized");
            return -1;
        }

        try {
            logger_.info("🏃 Starting Professional Demo Application...");
            return main_window_->run_message_loop();

        } catch (const std::exception& e) {
            logger_.error("💥 Exception during run: " + std::string(e.what()));
            return -1;
        }
    }

    void shutdown() {
        if (main_window_) {
            logger_.info("🔄 Shutting down Professional Demo Application...");
            main_window_->shutdown();
            main_window_.reset();
            logger_.info("✅ Professional Demo Application shutdown complete");
        }
    }

private:
    std::unique_ptr<ProfessionalMainWindow> main_window_;
    utils::Logger& logger_;

    void setup_demo_callbacks() {
        // Model loading callback
        main_window_->set_on_model_loaded([this](const std::string& filepath) {
            logger_.info("📁 Model loaded: " + filepath);
            main_window_->add_notification("Model loaded: " + filepath,
                                          ribbon::SystemNotification::Type::SUCCESS);
        });

        // Slicing callbacks
        main_window_->set_on_slicing_started([this]() {
            logger_.info("🔪 Slicing started");
            main_window_->set_status_message("Slicing in progress...", 0.0f);
        });

        main_window_->set_on_slicing_complete([this]() {
            logger_.info("✅ Slicing completed");
            main_window_->set_status_message("Slicing completed successfully!");
            main_window_->add_notification("Slicing completed successfully!",
                                          ribbon::SystemNotification::Type::SUCCESS);
        });

        main_window_->set_on_slicing_progress([this](float progress) {
            main_window_->set_status_message("Slicing in progress...", progress);
            logger_.info("⏳ Slicing progress: " + std::to_string(static_cast<int>(progress * 100)) + "%");
        });

        // Window closed callback
        main_window_->set_on_window_closed([this]() {
            logger_.info("👋 Window closed");
        });
    }

    void initialize_demo_data() {
        // Setup demo themes
        setup_demo_themes();

        // Setup demo settings
        setup_demo_settings();

        // Add demo ribbon actions
        setup_demo_ribbon_actions();

        logger_.info("Demo data initialized");
    }

    void setup_demo_themes() {
        auto* theme_manager = main_window_->get_theme_manager();
        if (!theme_manager) return;

        // Add demo-specific theme configurations
        logger_.info("Demo themes configured");
    }

    void setup_demo_settings() {
        auto* settings_panel = main_window_->get_settings_panel();
        if (!settings_panel) return;

        // Configure demo-specific settings
        logger_.info("Demo settings configured");
    }

    void setup_demo_ribbon_actions() {
        auto* ribbon_system = main_window_->get_ribbon_system();
        if (!ribbon_system) return;

        // Add demo-specific quick actions
        ribbon::QuickAction demo_action;
        demo_action.id = "demo_action";
        demo_action.label = "Demo Action";
        demo_action.tooltip = "Perform a demo action";
        demo_action.icon = "🎯";
        demo_action.enabled = true;
        demo_action.on_click = [this]() {
            perform_demo_action();
        };

        ribbon_system->add_quick_action(demo_action);

        logger_.info("Demo ribbon actions configured");
    }

    void perform_demo_action() {
        logger_.info("🎯 Performing demo action");

        // Simulate some processing
        main_window_->set_status_message("Performing demo action...");

        // Show demo notification
        main_window_->add_notification("Demo action completed!",
                                      ribbon::SystemNotification::Type::SUCCESS);

        // Toggle demo mode
        static bool demo_mode = false;
        demo_mode = !demo_mode;

        if (demo_mode) {
            main_window_->set_status_message("Demo mode enabled");
            main_window_->show_panel("settings_panel");
        } else {
            main_window_->set_status_message("Demo mode disabled");
        }
    }
};

// ═══════════════════════════════════════════════════════════════════════════
// Entry Point
// ═══════════════════════════════════════════════════════════════════════════

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    // Initialize logging
    auto& logger = utils::Logger::instance();
    logger.set_level(utils::LogLevel::INFO);

    logger.info("🎬 TurboSnail Professional Demo Starting...");

    ProfessionalDemoApp app;

    try {
        if (!app.initialize()) {
            logger.error("Failed to initialize Professional Demo Application");
            return -1;
        }

        int result = app.run();
        app.shutdown();

        logger.info("🏁 TurboSnail Professional Demo Finished");
        return result;

    } catch (const std::exception& e) {
        logger.error("💥 Fatal exception: " + std::string(e.what()));
        return -1;
    }
}