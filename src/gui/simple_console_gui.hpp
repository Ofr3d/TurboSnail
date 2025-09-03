#pragma once

#include <string>
#include <vector>
#include <memory>
#include <functional>

namespace turbo_snail {
namespace gui {

// Simple console-based GUI for demonstration
class SimpleConsoleGUI {
public:
    SimpleConsoleGUI();
    ~SimpleConsoleGUI();
    
    // Run the console GUI
    int run();
    
private:
    struct ConsoleState {
        std::string current_file;
        bool file_loaded = false;
        
        // Slicing parameters
        float layer_height = 0.2f;
        bool gpu_acceleration = false;
        bool verbose_output = false;
        std::string output_file = "output.gcode";
        
        // Model info
        size_t triangle_count = 0;
        float model_size_x = 0.0f;
        float model_size_y = 0.0f;
        float model_size_z = 0.0f;
    };
    
    std::unique_ptr<ConsoleState> state_;
    
    // Menu functions
    void show_main_menu();
    void show_file_menu();
    void show_slicing_menu();
    void show_settings_menu();
    void show_help();
    
    // File operations
    void load_file();
    void show_model_info();
    
    // Slicing operations
    void start_slicing();
    void configure_slicing_parameters();
    
    // Utility functions
    void clear_screen();
    void pause_for_input();
    std::string get_user_input(const std::string& prompt);
    int get_menu_choice(int min_option, int max_option);
    
    // Console UI helpers
    void print_header(const std::string& title);
    void print_separator();
    void print_status(const std::string& status);
};

// Console application entry point
class SimpleConsoleApplication {
public:
    static int run(int argc, char* argv[]);
};

} // namespace gui
} // namespace turbo_snail