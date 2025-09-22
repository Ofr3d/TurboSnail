/**
 * @file slicer_app.hpp
 * @brief Main application class for TurboSnail slicing engine
 */

#pragma once

#include <string>
#include <vector>
#include <memory>
#include <chrono>
#include <filesystem>

#include "utils/logging.hpp"
#include "utils/error_handling.hpp"

namespace turbo_snail {

struct SlicerSettings {
    std::string input_file;
    std::string output_file;

    // Profile-based settings
    std::string quality_preset = "PLA Standard - Standard";
    std::string material_profile = "";
    std::string printer_profile = "";

    // Manual override settings (0 = use profile defaults)
    double layer_height = 0.0;
    double nozzle_diameter = 0.0;
    double infill_density = 0.0;
    int infill_pattern = -1;
    double print_speed = 0.0;
    double first_layer_height = 0.0;

    // Control flags
    bool verbose = false;
    bool gpu_acceleration = false;
    bool list_profiles = false;
    bool list_materials = false;
    bool list_printers = false;
    bool auto_recommend = false;
};

struct SlicingResult {
    bool success = false;
    std::string error_message;
    std::string gcode_content;
    size_t total_lines = 0;
    size_t total_layers = 0;
    double estimated_print_time = 0.0;
    double filament_used = 0.0;
    double processing_time = 0.0;

    // Model statistics
    size_t triangles_loaded = 0;
    struct {
        double x, y, z;
    } model_size{0, 0, 0};
    size_t total_contours = 0;

    // Mesh and slice data
    std::shared_ptr<geometry::Mesh> mesh_data;
    std::vector<std::vector<geometry::Polygon>> slice_data;
};

class SlicerApp {
public:
    SlicerApp();
    ~SlicerApp();

    // Main entry point
    SlicingResult run_slicing(const SlicerSettings& settings);

    // Configuration queries
    std::vector<std::string> get_available_presets() const;
    std::vector<std::string> get_available_materials() const;
    std::vector<std::string> get_available_printers() const;

    // Utility functions
    void print_usage(const std::string& program_name) const;
    SlicerSettings parse_arguments(int argc, char* argv[]) const;

private:
    // Core slicing pipeline
    SlicingResult execute_slicing_pipeline(const SlicerSettings& settings);

    // Pipeline stages
    bool load_model(const std::string& input_file, SlicingResult& result);
    bool optimize_orientation(const SlicerSettings& settings, SlicingResult& result);
    bool perform_slicing(const SlicerSettings& settings, SlicingResult& result);
    bool generate_gcode(const SlicerSettings& settings, SlicingResult& result);
    bool save_output(const std::string& output_file, const SlicingResult& result);

    // Helper methods
    std::vector<double> calculate_layer_heights(const SlicerSettings& settings, double model_height) const;
    void log_model_stats(const SlicingResult& result) const;
    void log_processing_summary(const SlicingResult& result) const;

    // Member variables
    utils::Logger& logger_;
    std::chrono::high_resolution_clock::time_point start_time_;
};

} // namespace turbo_snail