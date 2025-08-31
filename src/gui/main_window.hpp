#pragma once

#include "../core/geometry/geometry_types.hpp"
#include "../core/config/print_config.hpp"
#include <string>
#include <vector>
#include <memory>

namespace mako {
namespace gui {

class MainWindow {
public:
    MainWindow();
    ~MainWindow();
    
    // Main application loop
    void run();
    
    // File operations
    bool load_stl_file(const std::string& file_path);
    bool save_gcode(const std::string& file_path);
    
    // Print settings
    void set_layer_height(double height);
    void set_nozzle_temperature(double temp);
    void set_bed_temperature(double temp);
    void set_print_speed(double speed);
    void set_material_type(const std::string& material);
    
    // Slicing operations
    bool slice_model();
    void preview_layers();
    
private:
    struct Impl;
    std::unique_ptr<Impl> pimpl_;
    
    // Current model and settings
    geometry::TriangleMesh current_model_;
    core::MakoSlicingConfig current_config_;
    std::string loaded_file_path_;
    std::string output_gcode_;
    
    // UI state
    bool model_loaded_ = false;
    bool slicing_in_progress_ = false;
    bool preview_available_ = false;
};

// Simple console-based GUI interface
class ConsoleInterface {
public:
    static void show_main_menu();
    static void show_file_menu();
    static void show_settings_menu();
    static void show_slice_menu();
    static void show_help();
    
    // User input helpers
    static std::string get_user_input(const std::string& prompt);
    static double get_numeric_input(const std::string& prompt, double default_value);
    static bool get_yes_no_input(const std::string& prompt);
    static int get_menu_choice(int min_option, int max_option);
    
    // File operations
    static std::string select_stl_file();
    static std::string select_output_file();
};

} // namespace gui
} // namespace mako