/**
 * @file main.cpp
 * @brief Unified entry point for TurboSnail 3D Slicer
 *
 * This is the main entry point that consolidates all TurboSnail functionality
 * into a single application with multiple modes:
 * - CLI mode for command-line slicing
 * - GUI mode for interactive use (Simple/Advanced)
 * - Viewer mode for 3D model inspection
 */

#include <windows.h>
#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <filesystem>
#include <algorithm>
#include <cctype>

#include "application/slicer_app.hpp"
#include "application/cli_application.hpp"
#include "application/gui_application.hpp"
#include "application/viewer_application.hpp"
#include "utils/logging.hpp"

using namespace turbo_snail;

/**
 * @enum ApplicationMode
 * @brief Different application modes supported by TurboSnail
 */
enum class ApplicationMode {
    CLI,        ///< Command-line interface for batch processing
    GUI_SIMPLE, ///< Simple GUI for basic slicing operations
    GUI_ADVANCED,///< Advanced GUI with professional features
    VIEWER      ///< 3D model viewer for inspection
};

/**
 * @struct CommandLineArgs
 * @brief Parsed command line arguments
 */
struct CommandLineArgs {
    ApplicationMode mode = ApplicationMode::GUI_ADVANCED;  // Default to advanced GUI
    std::string input_file;
    std::string output_file;
    std::string mode_flag;
    bool show_help = false;
    bool show_version = false;
    bool verbose = false;

    // Slicing settings (will be passed to SlicerApp)
    SlicerSettings slicer_settings;

    // GUI-specific settings
    int window_width = 1400;
    int window_height = 900;
    std::string theme = "default";

    // Global settings for backward compatibility
    static SlicerSettings& global_settings() {
        static SlicerSettings instance;
        return instance;
    }
};

/**
 * @brief Print application version and usage information
 */
void print_version() {
    std::cout << "TurboSnail v1.0.0 - Production-Grade 3D Slicer\n";
    std::cout << "Built with CMake, vcpkg, and modern C++\n";
    std::cout << "Supports: STL, OBJ, 3MF, PLY, STEP files\n\n";
}

/**
 * @brief Print detailed help information
 */
void print_help() {
    print_version();

    std::cout << "Usage: turbo_snail [MODE] [OPTIONS]\n\n";

    std::cout << "Modes:\n";
    std::cout << "  --cli, -c              Command-line interface mode\n";
    std::cout << "  --gui-simple, -gs      Simple GUI mode\n";
    std::cout << "  --gui-advanced, -ga    Advanced GUI mode (default)\n";
    std::cout << "  --viewer, -v           3D model viewer mode\n\n";

    std::cout << "General Options:\n";
    std::cout << "  --help, -h             Show this help message\n";
    std::cout << "  --version              Show version information\n";
    std::cout << "  --verbose, -V          Enable verbose logging\n\n";

    std::cout << "CLI Mode Options:\n";
    std::cout << "  --input FILE, -i FILE  Input 3D model file\n";
    std::cout << "  --output FILE, -o FILE Output G-code file\n";
    std::cout << "  --preset NAME, -p NAME Quality preset name\n";
    std::cout << "  --material NAME, -m NAME Material profile\n";
    std::cout << "  --printer NAME, -P NAME Printer profile\n";
    std::cout << "  --list-presets         List available quality presets\n";
    std::cout << "  --list-materials       List available materials\n";
    std::cout << "  --list-printers        List available printers\n";
    std::cout << "  --batch DIR            Enable batch processing\n\n";

    std::cout << "GUI Mode Options:\n";
    std::cout << "  --width N              Window width (default: 1400)\n";
    std::cout << "  --height N             Window height (default: 900)\n";
    std::cout << "  --theme NAME           UI theme (dark, light, professional)\n\n";

    std::cout << "Examples:\n";
    std::cout << "  turbo_snail                           # Launch advanced GUI\n";
    std::cout << "  turbo_snail --cli --input model.stl   # Slice via CLI\n";
    std::cout << "  turbo_snail --viewer model.stl        # View 3D model\n";
    std::cout << "  turbo_snail --gui-simple              # Launch simple GUI\n";
    std::cout << "  turbo_snail --batch ./models/         # Batch process directory\n\n";

    std::cout << "For more detailed information, visit: https://github.com/yourusername/turbo-snail\n";
}

/**
 * @brief Parse command line arguments
 */
CommandLineArgs parse_arguments(int argc, char* argv[]) {
    CommandLineArgs args;

    if (argc == 1) {
        // No arguments - use default mode (advanced GUI)
        return args;
    }

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];

        // Convert to lowercase for case-insensitive comparison
        std::string arg_lower = arg;
        std::transform(arg_lower.begin(), arg_lower.end(), arg_lower.begin(),
                      [](unsigned char c) { return std::tolower(c); });

        // Mode selection
        if (arg == "--cli" || arg == "-c") {
            args.mode = ApplicationMode::CLI;
            args.mode_flag = "cli";
        } else if (arg == "--gui-simple" || arg == "-gs") {
            args.mode = ApplicationMode::GUI_SIMPLE;
            args.mode_flag = "simple";
        } else if (arg == "--gui-advanced" || arg == "-ga") {
            args.mode = ApplicationMode::GUI_ADVANCED;
            args.mode_flag = "advanced";
        } else if (arg == "--viewer" || arg == "-v") {
            args.mode = ApplicationMode::VIEWER;
            args.mode_flag = "viewer";
        } else if (arg == "--help" || arg == "-h") {
            args.show_help = true;
        } else if (arg == "--version") {
            args.show_version = true;
        } else if (arg == "--verbose" || arg == "-V") {
            args.verbose = true;
            args.slicer_settings.verbose = true;
        } else if (arg == "--input" || arg == "-i") {
            if (i + 1 < argc) args.input_file = argv[++i];
        } else if (arg == "--output" || arg == "-o") {
            if (i + 1 < argc) args.output_file = argv[++i];
        } else if (arg == "--width") {
            if (i + 1 < argc) args.window_width = std::stoi(argv[++i]);
        } else if (arg == "--height") {
            if (i + 1 < argc) args.window_height = std::stoi(argv[++i]);
        } else if (arg == "--theme") {
            if (i + 1 < argc) args.theme = argv[++i];
        }
        // Slicer settings that map to SlicerSettings
        else if (arg == "--preset" || arg == "-p") {
            if (i + 1 < argc) args.slicer_settings.quality_preset = argv[++i];
        } else if (arg == "--material" || arg == "-m") {
            if (i + 1 < argc) args.slicer_settings.material_profile = argv[++i];
        } else if (arg == "--printer" || arg == "-P") {
            if (i + 1 < argc) args.slicer_settings.printer_profile = argv[++i];
        } else if (arg == "--list-presets") {
            args.slicer_settings.list_profiles = true;
        } else if (arg == "--list-materials") {
            args.slicer_settings.list_materials = true;
        } else if (arg == "--list-printers") {
            args.slicer_settings.list_printers = true;
        } else if (arg == "--batch") {
            args.slicer_settings.enable_batch_processing = true;
        } else if (arg == "--batch-output") {
            if (i + 1 < argc) args.slicer_settings.batch_output_directory = argv[++i];
        } else if (arg == "--layer-height") {
            if (i + 1 < argc) args.slicer_settings.layer_height = std::stod(argv[++i]);
        } else if (arg == "--infill") {
            if (i + 1 < argc) args.slicer_settings.infill_density = std::stod(argv[++i]);
        } else if (arg == "--speed") {
            if (i + 1 < argc) args.slicer_settings.print_speed = std::stod(argv[++i]);
        } else if (arg == "--gpu") {
            args.slicer_settings.gpu_acceleration = true;
        } else if (arg[0] != '-') {
            // Positional argument - treat as input file
            if (args.input_file.empty()) {
                args.input_file = arg;
            } else if (args.slicer_settings.enable_batch_processing && args.slicer_settings.batch_directory.empty()) {
                args.slicer_settings.batch_directory = arg;
            }
        } else {
            std::cerr << "Warning: Unknown option '" << arg << "' -- use --help for usage\n";
        }
    }

    return args;
}

/**
 * @brief Handle profile listing commands (legacy compatibility)
 */
bool handle_profile_commands(const SlicerSettings& settings) {
    if (settings.list_profiles) {
        std::cout << "📋 Available Quality Presets:\n\n";
        auto categorized = config::QualityPresetManager::get_categorized_presets();
        for (const auto& [category, presets] : categorized) {
            std::cout << "  " << category << ":\n";
            for (const auto& preset_name : presets) {
                auto preset = config::QualityPresetManager::get_quality_preset(preset_name);
                std::cout << "    • " << preset_name << "\n";
                std::cout << "      " << preset.description << "\n";
                std::cout << "      Layer: " << preset.layer_height << "mm, Speed: " << preset.print_speed << "mm/s\n\n";
            }
        }
        return true;
    }

    if (settings.list_materials) {
        std::cout << "🧪 Available Materials:\n\n";
        auto materials = config::MaterialProfileManager::load_material_database();
        std::string current_type = "";
        for (const auto& material : materials) {
            if (material.material_type != current_type) {
                current_type = material.material_type;
                std::cout << "  " << current_type << ":\n";
            }
            std::cout << "    • " << material.name << " (" << material.manufacturer << ")\n";
            std::cout << "      Temp: " << material.thermal.nozzle_temperature << "°C / "
                     << material.thermal.bed_temperature << "°C\n";
        }
        return true;
    }

    if (settings.list_printers) {
        std::cout << "🖨️  Available Printers:\n\n";
        auto printers = config::PrinterProfileManager::load_printer_database();
        for (const auto& printer : printers) {
            std::cout << "  • " << printer.name << " (" << printer.manufacturer << ")\n";
            std::cout << "    Build Volume: " << printer.build_volume_x << " x "
                     << printer.build_volume_y << " x " << printer.build_volume_z << " mm\n";
            std::cout << "    Firmware: " << printer.firmware_type << "\n\n";
        }
        return true;
    }

    return false;
}

/**
 * @brief Run CLI application mode
 */
int run_cli_mode(const CommandLineArgs& args) {
    std::cout << "🐚 TurboSnail CLI Mode\n";

    try {
        // Initialize CLI Application
        auto cli_app = std::make_unique<CLIApplication>();

        if (!cli_app->initialize()) {
            std::cerr << "Failed to initialize CLI application\n";
            return 1;
        }

        // Handle profile listing commands first
        if (args.slicer_settings.list_profiles) {
            cli_app->list_presets();
            return 0;
        }

        if (args.slicer_settings.list_materials) {
            cli_app->list_materials();
            return 0;
        }

        if (args.slicer_settings.list_printers) {
            cli_app->list_printers();
            return 0;
        }

        // Prepare settings with input/output files
        SlicerSettings settings = args.slicer_settings;
        settings.input_file = args.input_file;
        settings.output_file = args.output_file;

        // Generate output filename if not specified
        if (!settings.enable_batch_processing && settings.output_file.empty() && !settings.input_file.empty()) {
            std::filesystem::path input_path(settings.input_file);
            settings.output_file = input_path.stem().string() + ".gcode";
        }

        // Store in global settings for backward compatibility
        CommandLineArgs::global_settings() = settings;

        // Run CLI application
        return cli_app->run(settings);

    } catch (const std::exception& e) {
        std::cerr << "💥 Fatal error: " << e.what() << "\n";
        return 1;
    }
}

/**
 * @brief Run GUI application mode
 */
int run_gui_mode(const CommandLineArgs& args) {
    std::cout << "🖥️  TurboSnail GUI Mode (" << args.mode_flag << ")\n";

    try {
        // Configure GUI application
        GUIConfig gui_config;
        gui_config.mode = (args.mode == ApplicationMode::GUI_SIMPLE) ? GUIMode::SIMPLE : GUIMode::ADVANCED;
        gui_config.window_width = args.window_width;
        gui_config.window_height = args.window_height;
        gui_config.theme = args.theme;

        if (gui_config.mode == GUIMode::SIMPLE) {
            gui_config.window_title = "TurboSnail - Simple 3D Slicer";
        } else {
            gui_config.window_title = "TurboSnail - Professional 3D Slicer";
        }

        // Initialize and run GUI application
        auto gui_app = std::make_unique<GUIApplication>(gui_config);

        if (!gui_app->initialize()) {
            std::cerr << "Failed to initialize GUI application\n";
            return 1;
        }

        std::cout << "Launching GUI with window size: " << args.window_width << "x" << args.window_height << "\n";

        return gui_app->run();

    } catch (const std::exception& e) {
        std::cerr << "💥 GUI initialization failed: " << e.what() << "\n";
        return 1;
    }
}

/**
 * @brief Run viewer application mode
 */
int run_viewer_mode(const CommandLineArgs& args) {
    std::cout << "👁️  TurboSnail Viewer Mode\n";

    if (args.input_file.empty()) {
        std::cerr << "Error: Viewer mode requires an input file\n";
        std::cerr << "Usage: turbo_snail --viewer model.stl\n";
        return 1;
    }

    try {
        // Configure viewer application
        ViewerConfig viewer_config;
        viewer_config.window_width = args.window_width;
        viewer_config.window_height = args.window_height;
        viewer_config.model_file = args.input_file;

        // Initialize and run viewer application
        auto viewer_app = std::make_unique<ViewerApplication>(viewer_config);

        if (!viewer_app->initialize()) {
            std::cerr << "Failed to initialize viewer application\n";
            return 1;
        }

        std::cout << "Launching 3D viewer for: " << args.input_file << "\n";
        std::cout << "Window size: " << args.window_width << "x" << args.window_height << "\n";

        return viewer_app->run();

    } catch (const std::exception& e) {
        std::cerr << "💥 Viewer initialization failed: " << e.what() << "\n";
        return 1;
    }
}

/**
 * @brief Main entry point
 */
int main(int argc, char* argv[]) {
    // Parse command line arguments
    auto args = parse_arguments(argc, argv);

    // Handle help and version requests
    if (args.show_help) {
        print_help();
        return 0;
    }

    if (args.show_version) {
        print_version();
        return 0;
    }

    // Initialize logging system
    auto& logger = utils::Logger::instance();
    if (args.verbose) {
        logger.set_level(utils::LogLevel::DEBUG);
    } else {
        logger.set_level(utils::LogLevel::INFO);
    }

    logger.info("🚀 TurboSnail starting in " + args.mode_flag + " mode");

    // Run appropriate application mode
    int exit_code = 0;

    switch (args.mode) {
        case ApplicationMode::CLI:
            exit_code = run_cli_mode(args);
            break;

        case ApplicationMode::GUI_SIMPLE:
        case ApplicationMode::GUI_ADVANCED:
            exit_code = run_gui_mode(args);
            break;

        case ApplicationMode::VIEWER:
            exit_code = run_viewer_mode(args);
            break;
    }

    logger.info("👋 TurboSnail exiting with code: " + std::to_string(exit_code));
    return exit_code;
}