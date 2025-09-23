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
#include "../input/batch_loader.hpp"
#include "../config/config_integration.hpp"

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

    // Batch processing settings
    bool enable_batch_processing = false;
    std::string batch_directory;
    std::string batch_output_directory;
    io::BatchPriority batch_priority = io::BatchPriority::NORMAL;
    int max_concurrent_files = 4;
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

    // Batch processing methods
    std::string start_batch_processing(const SlicerSettings& settings);
    std::string process_directory_batch(const std::string& directory,
                                      const SlicerSettings& settings);
    std::vector<SlicingResult> get_batch_results(const std::string& batch_id) const;
    bool cancel_batch_processing(const std::string& batch_id);
    double get_batch_progress(const std::string& batch_id) const;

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

    // Batch processing pipeline
    void process_batch_files_async(const std::string& batch_id, const SlicerSettings& settings);
    SlicingResult process_single_batch_file(const std::shared_ptr<io::LoadedModel> model,
                                           const std::string& filename,
                                           const SlicerSettings& settings);
    void update_batch_processing_progress(const std::string& batch_id, double progress);

    // Helper methods
    std::vector<double> calculate_layer_heights(const SlicerSettings& settings, double model_height) const;
    void log_model_stats(const SlicingResult& result) const;
    void log_processing_summary(const SlicingResult& result) const;

    // Member variables
    utils::Logger& logger_;
    std::chrono::high_resolution_clock::time_point start_time_;

    // Configuration integration
    std::unique_ptr<config::ConfigIntegration> config_integration_;
    std::unique_ptr<config::SlicingConfigAdapter> config_adapter_;

    // Batch processing
    std::unique_ptr<io::BatchLoader> batch_loader_;
    std::unordered_map<std::string, std::vector<SlicingResult>> batch_results_;
    std::unordered_map<std::string, SlicerSettings> batch_settings_;
    mutable std::mutex batch_mutex_;

    // Configuration methods
    void initialize_config_integration();
    void setup_config_callbacks();
    void on_config_changed(const config::ConfigChangeEvent& event);
    config::PrintConfig create_print_config(const SlicerSettings& settings) const;
};

} // namespace turbo_snail