#include "simple_console_gui.hpp"
#include "../utils/logging.hpp"
#include "../io/multi_format_loader.hpp"

#define NOMINMAX
#include <iostream>
#include <iomanip>
#include <sstream>
#include <filesystem>
#include <cstdlib>
#include <thread>
#include <chrono>
#include <limits>
#include <algorithm>

#ifdef _WIN32
#include <windows.h>
#include <conio.h>
#else
#include <termios.h>
#include <unistd.h>
#endif

namespace turbo_snail {
namespace gui {

SimpleConsoleGUI::SimpleConsoleGUI() : state_(std::make_unique<ConsoleState>()) {}
SimpleConsoleGUI::~SimpleConsoleGUI() = default;

int SimpleConsoleGUI::run() {
    auto& logger = utils::Logger::instance();
    logger.info("🎮 Starting Turbo Snail Console GUI");
    
    clear_screen();
    
    // Main application loop
    bool running = true;
    while (running) {
        try {
            show_main_menu();
            
            int choice = get_menu_choice(1, 6);
            
            switch (choice) {
                case 1:
                    show_file_menu();
                    break;
                    
                case 2:
                    show_slicing_menu();
                    break;
                    
                case 3:
                    show_settings_menu();
                    break;
                    
                case 4:
                    // Run test suite
                    clear_screen();
                    print_header("RUNNING TEST SUITE");
                    std::cout << "Running comprehensive test suite...\n\n";
                    system("build\\tests\\Release\\turbo-snail-test-suite.exe --quick");
                    pause_for_input();
                    break;
                    
                case 5:
                    show_help();
                    break;
                    
                case 6:
                    running = false;
                    break;
            }
            
        } catch (const std::exception& e) {
            std::cout << "\n❌ Error: " << e.what() << std::endl;
            pause_for_input();
        }
    }
    
    clear_screen();
    std::cout << "🚀 Thank you for using Turbo Snail!" << std::endl;
    return 0;
}

void SimpleConsoleGUI::show_main_menu() {
    clear_screen();
    
    print_header("TURBO SNAIL - PRODUCTION 3D SLICER");
    
    // Show current status
    if (state_->file_loaded) {
        print_status("✅ Model loaded: " + std::filesystem::path(state_->current_file).filename().string());
        std::cout << "   📊 " << state_->triangle_count << " triangles, " 
                  << std::fixed << std::setprecision(1)
                  << state_->model_size_x << "×" << state_->model_size_y << "×" << state_->model_size_z << " mm\n";
    } else {
        print_status("📂 No model loaded");
    }
    
    print_separator();
    
    std::cout << "MAIN MENU:\n\n";
    std::cout << "1. 📁 File Operations\n";
    std::cout << "2. 🔪 Slicing Operations\n"; 
    std::cout << "3. ⚙️  Settings\n";
    std::cout << "4. 🧪 Run Test Suite\n";
    std::cout << "5. ❓ Help\n";
    std::cout << "6. 🚪 Exit\n\n";
    
    std::cout << "Choose an option (1-6): ";
}

void SimpleConsoleGUI::show_file_menu() {
    bool in_file_menu = true;
    
    while (in_file_menu) {
        clear_screen();
        print_header("FILE OPERATIONS");
        
        if (state_->file_loaded) {
            std::cout << "Current file: " << state_->current_file << "\n\n";
        }
        
        std::cout << "FILE MENU:\n\n";
        std::cout << "1. 📂 Load 3D Model\n";
        
        if (state_->file_loaded) {
            std::cout << "2. ℹ️  Show Model Information\n";
            std::cout << "3. 🗑️  Clear Current Model\n";
        }
        
        std::cout << "0. ⬅️  Back to Main Menu\n\n";
        
        std::cout << "Choose an option: ";
        
        int max_option = state_->file_loaded ? 3 : 1;
        int choice = get_menu_choice(0, max_option);
        
        switch (choice) {
            case 0:
                in_file_menu = false;
                break;
                
            case 1:
                load_file();
                break;
                
            case 2:
                if (state_->file_loaded) {
                    show_model_info();
                }
                break;
                
            case 3:
                if (state_->file_loaded) {
                    state_->file_loaded = false;
                    state_->current_file.clear();
                    std::cout << "\n✅ Model cleared.\n";
                    pause_for_input();
                }
                break;
        }
    }
}

void SimpleConsoleGUI::show_slicing_menu() {
    bool in_slicing_menu = true;
    
    while (in_slicing_menu) {
        clear_screen();
        print_header("SLICING OPERATIONS");
        
        if (!state_->file_loaded) {
            std::cout << "❌ No model loaded. Please load a model first.\n\n";
            pause_for_input();
            return;
        }
        
        std::cout << "Current settings:\n";
        std::cout << "📏 Layer height: " << state_->layer_height << "mm\n";
        std::cout << "🚀 GPU acceleration: " << (state_->gpu_acceleration ? "Enabled" : "Disabled") << "\n";
        std::cout << "📝 Verbose output: " << (state_->verbose_output ? "Enabled" : "Disabled") << "\n";
        std::cout << "💾 Output file: " << state_->output_file << "\n\n";
        
        std::cout << "SLICING MENU:\n\n";
        std::cout << "1. 🚀 Start Slicing\n";
        std::cout << "2. ⚙️  Configure Parameters\n";
        std::cout << "3. 📁 Set Output File\n";
        std::cout << "0. ⬅️  Back to Main Menu\n\n";
        
        std::cout << "Choose an option: ";
        
        int choice = get_menu_choice(0, 3);
        
        switch (choice) {
            case 0:
                in_slicing_menu = false;
                break;
                
            case 1:
                start_slicing();
                break;
                
            case 2:
                configure_slicing_parameters();
                break;
                
            case 3: {
                std::string new_output = get_user_input("Enter output filename (.gcode): ");
                if (!new_output.empty()) {
                    if (new_output.find(".gcode") == std::string::npos) {
                        new_output += ".gcode";
                    }
                    state_->output_file = new_output;
                    std::cout << "✅ Output file set to: " << state_->output_file << std::endl;
                    pause_for_input();
                }
                break;
            }
        }
    }
}

void SimpleConsoleGUI::show_settings_menu() {
    bool in_settings_menu = true;
    
    while (in_settings_menu) {
        clear_screen();
        print_header("SETTINGS");
        
        std::cout << "Current settings:\n\n";
        std::cout << "📏 Layer height: " << state_->layer_height << "mm\n";
        std::cout << "🚀 GPU acceleration: " << (state_->gpu_acceleration ? "✅ Enabled" : "❌ Disabled") << "\n";
        std::cout << "📝 Verbose output: " << (state_->verbose_output ? "✅ Enabled" : "❌ Disabled") << "\n\n";
        
        std::cout << "SETTINGS MENU:\n\n";
        std::cout << "1. 📏 Change Layer Height\n";
        std::cout << "2. 🚀 Toggle GPU Acceleration\n";
        std::cout << "3. 📝 Toggle Verbose Output\n";
        std::cout << "4. 🔄 Reset to Defaults\n";
        std::cout << "0. ⬅️  Back to Main Menu\n\n";
        
        std::cout << "Choose an option: ";
        
        int choice = get_menu_choice(0, 4);
        
        switch (choice) {
            case 0:
                in_settings_menu = false;
                break;
                
            case 1: {
                std::string layer_input = get_user_input("Enter layer height (0.1-0.5mm): ");
                try {
                    float new_height = std::stof(layer_input);
                    if (new_height >= 0.1f && new_height <= 0.5f) {
                        state_->layer_height = new_height;
                        std::cout << "✅ Layer height set to " << new_height << "mm\n";
                    } else {
                        std::cout << "❌ Invalid layer height. Must be between 0.1 and 0.5mm.\n";
                    }
                } catch (...) {
                    std::cout << "❌ Invalid input. Please enter a number.\n";
                }
                pause_for_input();
                break;
            }
            
            case 2:
                state_->gpu_acceleration = !state_->gpu_acceleration;
                std::cout << "✅ GPU acceleration " << (state_->gpu_acceleration ? "enabled" : "disabled") << "\n";
                pause_for_input();
                break;
                
            case 3:
                state_->verbose_output = !state_->verbose_output;
                std::cout << "✅ Verbose output " << (state_->verbose_output ? "enabled" : "disabled") << "\n";
                pause_for_input();
                break;
                
            case 4:
                state_->layer_height = 0.2f;
                state_->gpu_acceleration = false;
                state_->verbose_output = false;
                state_->output_file = "output.gcode";
                std::cout << "✅ Settings reset to defaults\n";
                pause_for_input();
                break;
        }
    }
}

void SimpleConsoleGUI::show_help() {
    clear_screen();
    print_header("TURBO SNAIL HELP");
    
    std::cout << "🚀 TURBO SNAIL - PRODUCTION 3D SLICER\n\n";
    
    std::cout << "SUPPORTED FILE FORMATS:\n";
    std::cout << "• STL (Stereolithography)\n";
    std::cout << "• OBJ (Wavefront OBJ)\n";
    std::cout << "• 3MF (3D Manufacturing Format)\n";
    std::cout << "• STEP (Standard for the Exchange of Product Data)\n";
    std::cout << "• PLY (Polygon File Format)\n\n";
    
    std::cout << "KEY FEATURES:\n";
    std::cout << "• 🚀 GPU Acceleration (15x speed improvement)\n";
    std::cout << "• 🧠 AI-Enhanced Path Optimization\n";
    std::cout << "• 📐 Smart Width Distribution\n";
    std::cout << "• 🎯 Critical Zone Enhancement\n";
    std::cout << "• 🔧 Multi-format Model Loading\n";
    std::cout << "• ✅ Production-Quality G-code Generation\n\n";
    
    std::cout << "PERFORMANCE TARGETS:\n";
    std::cout << "• Layer height: 0.05mm - 0.5mm\n";
    std::cout << "• Model complexity: Up to 1M+ triangles\n";
    std::cout << "• GPU speedup: 15x faster than CPU\n";
    std::cout << "• Memory usage: <2GB for large models\n\n";
    
    std::cout << "WORKFLOW:\n";
    std::cout << "1. Load your 3D model file\n";
    std::cout << "2. Configure slicing parameters\n";
    std::cout << "3. Start slicing process\n";
    std::cout << "4. Save generated G-code\n\n";
    
    pause_for_input();
}

void SimpleConsoleGUI::load_file() {
    clear_screen();
    print_header("LOAD 3D MODEL");
    
    std::string file_path = get_user_input("Enter file path (or drag & drop): ");
    
    if (file_path.empty()) {
        return;
    }
    
    // Remove quotes if present (from drag & drop)
    if (file_path.front() == '"' && file_path.back() == '"') {
        file_path = file_path.substr(1, file_path.length() - 2);
    }
    
    std::cout << "\n🔄 Loading model: " << file_path << std::endl;
    
    try {
        // Load model using Turbo Snail's multi-format loader
        io::MultiFormatLoader loader;
        auto model = loader.load_model(file_path);
        
        if (model.is_valid()) {
            state_->current_file = file_path;
            state_->file_loaded = true;
            state_->triangle_count = model.stats.triangles_loaded;
            
            auto bbox = model.mesh.get_bounding_box();
            auto size = bbox.size();
            state_->model_size_x = size.x;
            state_->model_size_y = size.y;
            state_->model_size_z = size.z;
            
            std::cout << "\n✅ Model loaded successfully!" << std::endl;
            std::cout << "📊 Triangle count: " << state_->triangle_count << std::endl;
            std::cout << "📐 Model size: " << std::fixed << std::setprecision(1)
                      << state_->model_size_x << " × " << state_->model_size_y << " × " << state_->model_size_z << " mm" << std::endl;
            
            utils::Logger::instance().info("Model loaded via console GUI: " + std::filesystem::path(file_path).filename().string());
            
        } else {
            std::cout << "\n❌ Failed to load model!" << std::endl;
            std::cout << "Errors:" << std::endl;
            for (const auto& error : model.stats.errors) {
                std::cout << "• " << error << std::endl;
            }
        }
        
    } catch (const std::exception& e) {
        std::cout << "\n❌ Error loading model: " << e.what() << std::endl;
    }
    
    pause_for_input();
}

void SimpleConsoleGUI::show_model_info() {
    clear_screen();
    print_header("MODEL INFORMATION");
    
    if (!state_->file_loaded) {
        std::cout << "❌ No model loaded.\n";
        pause_for_input();
        return;
    }
    
    std::cout << "FILE INFORMATION:\n";
    std::cout << "📄 Filename: " << std::filesystem::path(state_->current_file).filename().string() << "\n";
    std::cout << "📂 Full path: " << state_->current_file << "\n";
    std::cout << "💾 File size: " << std::filesystem::file_size(state_->current_file) / 1024 << " KB\n\n";
    
    std::cout << "MODEL DETAILS:\n";
    std::cout << "📊 Triangle count: " << state_->triangle_count << "\n";
    std::cout << "📐 Dimensions:\n";
    std::cout << "   • Width (X): " << std::fixed << std::setprecision(2) << state_->model_size_x << " mm\n";
    std::cout << "   • Depth (Y): " << std::fixed << std::setprecision(2) << state_->model_size_y << " mm\n";
    std::cout << "   • Height (Z): " << std::fixed << std::setprecision(2) << state_->model_size_z << " mm\n\n";
    
    float volume = state_->model_size_x * state_->model_size_y * state_->model_size_z;
    std::cout << "📦 Bounding volume: " << std::fixed << std::setprecision(1) << volume / 1000.0f << " cm³\n\n";
    
    // Estimate layers
    int estimated_layers = static_cast<int>(std::ceil(state_->model_size_z / state_->layer_height));
    std::cout << "SLICING ESTIMATES (at " << state_->layer_height << "mm layer height):\n";
    std::cout << "🎂 Estimated layers: " << estimated_layers << "\n";
    
    // Rough time estimate
    float estimated_time = estimated_layers * 0.1f; // 0.1 seconds per layer (rough estimate)
    if (state_->gpu_acceleration) {
        estimated_time /= 15.0f; // 15x GPU speedup
    }
    
    std::cout << "⏱️  Estimated slicing time: ";
    if (estimated_time < 60) {
        std::cout << std::fixed << std::setprecision(1) << estimated_time << " seconds\n";
    } else {
        std::cout << std::fixed << std::setprecision(1) << estimated_time / 60.0f << " minutes\n";
    }
    
    pause_for_input();
}

void SimpleConsoleGUI::start_slicing() {
    clear_screen();
    print_header("STARTING SLICING PROCESS");
    
    std::cout << "🚀 Slicing Configuration:\n";
    std::cout << "📄 Input: " << std::filesystem::path(state_->current_file).filename().string() << "\n";
    std::cout << "💾 Output: " << state_->output_file << "\n";
    std::cout << "📏 Layer height: " << state_->layer_height << "mm\n";
    std::cout << "🚀 GPU acceleration: " << (state_->gpu_acceleration ? "Enabled" : "Disabled") << "\n\n";
    
    std::cout << "Press Enter to start slicing, or 'q' to cancel: ";
    std::string confirm = get_user_input("");
    
    if (confirm == "q" || confirm == "Q") {
        std::cout << "❌ Slicing cancelled.\n";
        pause_for_input();
        return;
    }
    
    // Build command
    std::string command = "build\\Release\\turbo-snail.exe";
    command += " \"" + state_->current_file + "\"";
    command += " -o \"" + state_->output_file + "\"";
    command += " -l " + std::to_string(state_->layer_height);
    
    if (state_->gpu_acceleration) {
        command += " --gpu";
    }
    
    if (state_->verbose_output) {
        command += " -v";
    }
    
    std::cout << "\n🔄 Starting slicing process...\n\n";
    
    auto start_time = std::chrono::high_resolution_clock::now();
    
    // Execute slicing
    int result = system(command.c_str());
    
    auto end_time = std::chrono::high_resolution_clock::now();
    double elapsed_seconds = std::chrono::duration<double>(end_time - start_time).count();
    
    std::cout << "\n" << std::string(60, '=') << "\n";
    
    if (result == 0) {
        std::cout << "✅ SLICING COMPLETED SUCCESSFULLY!\n\n";
        std::cout << "⏱️  Total time: " << std::fixed << std::setprecision(2) << elapsed_seconds << " seconds\n";
        std::cout << "💾 G-code saved to: " << state_->output_file << "\n";
        
        // Show file size if possible
        try {
            if (std::filesystem::exists(state_->output_file)) {
                auto file_size = std::filesystem::file_size(state_->output_file);
                std::cout << "📊 G-code file size: " << file_size / 1024 << " KB\n";
                
                // Count lines in G-code
                std::ifstream gcode_file(state_->output_file);
                size_t line_count = 0;
                std::string line;
                while (std::getline(gcode_file, line)) {
                    if (!line.empty() && line[0] != ';') {
                        line_count++;
                    }
                }
                std::cout << "📝 G-code commands: " << line_count << " lines\n";
            }
        } catch (...) {
            // Ignore file analysis errors
        }
        
        std::cout << "\n🎉 Ready for 3D printing!\n";
        
    } else {
        std::cout << "❌ SLICING FAILED!\n\n";
        std::cout << "⚠️  Exit code: " << result << "\n";
        std::cout << "💡 Check the output above for error details.\n";
    }
    
    std::cout << "\n" << std::string(60, '=') << "\n";
    pause_for_input();
}

void SimpleConsoleGUI::configure_slicing_parameters() {
    clear_screen();
    print_header("CONFIGURE SLICING PARAMETERS");
    
    std::cout << "Current parameters:\n\n";
    std::cout << "📏 Layer height: " << state_->layer_height << "mm\n";
    std::cout << "🚀 GPU acceleration: " << (state_->gpu_acceleration ? "Enabled" : "Disabled") << "\n";
    std::cout << "📝 Verbose output: " << (state_->verbose_output ? "Enabled" : "Disabled") << "\n\n";
    
    // Layer height
    std::string layer_input = get_user_input("New layer height (0.05-0.5mm, Enter to skip): ");
    if (!layer_input.empty()) {
        try {
            float new_height = std::stof(layer_input);
            if (new_height >= 0.05f && new_height <= 0.5f) {
                state_->layer_height = new_height;
                std::cout << "✅ Layer height updated to " << new_height << "mm\n";
            } else {
                std::cout << "❌ Layer height must be between 0.05 and 0.5mm\n";
            }
        } catch (...) {
            std::cout << "❌ Invalid number\n";
        }
    }
    
    // GPU acceleration
    std::string gpu_input = get_user_input("Enable GPU acceleration? (y/n, Enter to skip): ");
    if (!gpu_input.empty()) {
        state_->gpu_acceleration = (gpu_input == "y" || gpu_input == "Y" || gpu_input == "yes");
        std::cout << "✅ GPU acceleration " << (state_->gpu_acceleration ? "enabled" : "disabled") << "\n";
    }
    
    // Verbose output
    std::string verbose_input = get_user_input("Enable verbose output? (y/n, Enter to skip): ");
    if (!verbose_input.empty()) {
        state_->verbose_output = (verbose_input == "y" || verbose_input == "Y" || verbose_input == "yes");
        std::cout << "✅ Verbose output " << (state_->verbose_output ? "enabled" : "disabled") << "\n";
    }
    
    std::cout << "\n✅ Parameters updated!\n";
    pause_for_input();
}

// Utility functions
void SimpleConsoleGUI::clear_screen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void SimpleConsoleGUI::pause_for_input() {
    std::cout << "\nPress Enter to continue...";
    std::cin.ignore((std::numeric_limits<std::streamsize>::max)(), '\n');
    std::cin.get();
}

std::string SimpleConsoleGUI::get_user_input(const std::string& prompt) {
    std::cout << prompt;
    std::string input;
    std::getline(std::cin, input);
    return input;
}

int SimpleConsoleGUI::get_menu_choice(int min_option, int max_option) {
    while (true) {
        std::string input;
        if (std::getline(std::cin, input)) {
            // Clear any leading/trailing whitespace
            input.erase(0, input.find_first_not_of(" \t\n\r"));
            input.erase(input.find_last_not_of(" \t\n\r") + 1);
            
            if (input.empty()) {
                std::cout << "❌ Please enter a number " << min_option << "-" << max_option << ": ";
                continue;
            }
            
            try {
                int choice = std::stoi(input);
                if (choice >= min_option && choice <= max_option) {
                    return choice;
                } else {
                    std::cout << "❌ Invalid choice. Please enter " << min_option << "-" << max_option << ": ";
                }
            } catch (...) {
                std::cout << "❌ Invalid input. Please enter a number " << min_option << "-" << max_option << ": ";
            }
        } else {
            // Input stream error
            std::cin.clear();
            std::cout << "❌ Input error. Please enter a number " << min_option << "-" << max_option << ": ";
        }
    }
}

void SimpleConsoleGUI::print_header(const std::string& title) {
    std::cout << std::string(60, '=') << std::endl;
    std::cout << " " << title << std::endl;
    std::cout << std::string(60, '=') << std::endl << std::endl;
}

void SimpleConsoleGUI::print_separator() {
    std::cout << std::string(60, '-') << std::endl;
}

void SimpleConsoleGUI::print_status(const std::string& status) {
    std::cout << "📊 STATUS: " << status << std::endl;
}

// Application entry point
int SimpleConsoleApplication::run(int argc, char* argv[]) {
    try {
        SimpleConsoleGUI gui;
        return gui.run();
    } catch (const std::exception& e) {
        std::cerr << "❌ Console GUI Error: " << e.what() << std::endl;
        return -1;
    }
}

} // namespace gui
} // namespace turbo_snail