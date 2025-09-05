/**
 * @file integrated_dashboard_backend.hpp
 * @brief Backend integration layer for TurboSnail Dashboard
 */

#pragma once

#include "../../io/multi_format_loader.hpp"
#include "../../core/slicing/mesh_plane_intersection.hpp"
#include "../../output/gcode_generator.hpp"
#include "../../core/config/quality_preset.hpp"
#include "../../core/config/material_profile.hpp"
#include "../../core/config/printer_profile.hpp"
#include "../../core/ai/orientation_optimizer.hpp"
#include "../../gpu/gpu_slicer.hpp"
#include "../../utils/logging.hpp"
#include "../../utils/performance_timer.hpp"

#include <string>
#include <vector>
#include <memory>
#include <thread>
#include <mutex>
#include <atomic>
#include <queue>
#include <functional>

namespace turbo_snail {
namespace gui {

// Real-time slicing job structure
struct SlicingJob {
    std::string model_path;
    std::string output_path;
    std::string preset_name;
    std::string material_name;
    std::string printer_name;
    
    // Job status
    enum class Status {
        QUEUED,
        LOADING_MODEL,
        ANALYZING_GEOMETRY, 
        OPTIMIZING_ORIENTATION,
        SLICING_LAYERS,
        GENERATING_GCODE,
        COMPLETED,
        FAILED
    };
    
    Status status = Status::QUEUED;
    float progress = 0.0f;
    std::string status_message;
    std::string error_message;
    
    // Results
    io::LoadedModel loaded_model;
    double slice_time = 0.0;
    int layers_generated = 0;
    int gcode_lines = 0;
    double estimated_print_time = 0.0;
    double filament_used = 0.0;
    
    // Threading
    std::unique_ptr<std::thread> worker_thread;
    std::atomic<bool> should_cancel{false};
};

// Real-time system monitoring
struct SystemMetrics {
    double cpu_usage = 0.0;
    double memory_usage = 0.0;
    double disk_usage = 0.0;
    double gpu_usage = 0.0;
    double gpu_memory_usage = 0.0;
    bool gpu_available = false;
    
    // Slicer-specific metrics
    int total_models_processed = 0;
    double total_slice_time = 0.0;
    double average_slice_time = 0.0;
    int successful_slices = 0;
    int failed_slices = 0;
    double success_rate = 0.0;
    
    // Recent performance history
    std::vector<double> slice_time_history;
    std::vector<double> cpu_history;
    std::vector<double> memory_history;
    
    void update_history() {
        const size_t MAX_HISTORY = 100;
        
        // Keep only recent history
        if (slice_time_history.size() > MAX_HISTORY) {
            slice_time_history.erase(slice_time_history.begin());
        }
        if (cpu_history.size() > MAX_HISTORY) {
            cpu_history.erase(cpu_history.begin());
        }
        if (memory_history.size() > MAX_HISTORY) {
            memory_history.erase(memory_history.begin());
        }
        
        cpu_history.push_back(cpu_usage);
        memory_history.push_back(memory_usage);
    }
};

// File browser integration
struct FileBrowserState {
    std::string current_directory;
    std::vector<std::string> directory_contents;
    std::vector<std::string> supported_extensions = {".stl", ".obj", ".3mf", ".ply", ".step"};
    std::string selected_file;
    bool show_browser = false;
    
    void refresh_directory();
    bool is_supported_file(const std::string& filename);
};

// Recent files management
struct RecentFilesManager {
    std::vector<std::string> recent_files;
    const size_t MAX_RECENT_FILES = 10;
    
    void add_recent_file(const std::string& filepath);
    void load_recent_files();
    void save_recent_files();
    void clear_recent_files();
};

// Configuration management
struct ConfigurationManager {
    std::vector<config::QualityPreset> quality_presets;
    std::vector<config::MaterialProfile> material_profiles;
    std::vector<config::PrinterProfile> printer_profiles;
    
    config::QualityPreset* active_preset = nullptr;
    config::MaterialProfile* active_material = nullptr;
    config::PrinterProfile* active_printer = nullptr;
    
    void load_all_configurations();
    void save_all_configurations();
    void reset_to_defaults();
    
    // Preset management
    void create_custom_preset(const std::string& name);
    void delete_preset(const std::string& name);
    void export_preset(const std::string& name, const std::string& filepath);
    void import_preset(const std::string& filepath);
};

// Live 3D model preview
struct ModelPreview {
    bool show_preview = true;
    bool show_wireframe = false;
    bool show_normals = false;
    bool auto_rotate = false;
    
    // View transformation
    float rotation_x = 0.0f;
    float rotation_y = 0.0f;
    float rotation_z = 0.0f;
    float zoom = 1.0f;
    
    // Rendering options
    bool show_bounding_box = true;
    bool show_build_plate = true;
    bool show_supports = false;
    
    // Model analysis overlay
    bool show_overhangs = false;
    bool show_thin_walls = false;
    bool show_thickness_map = false;
    
    void reset_view();
    void fit_to_view(const geometry::Mesh::BoundingBox& bbox);
};

// Print simulation
struct PrintSimulation {
    bool simulation_active = false;
    float simulation_progress = 0.0f;
    int current_layer = 0;
    int total_layers = 0;
    
    // Simulation playback
    bool is_playing = false;
    float playback_speed = 1.0f;
    
    // Layer visualization
    bool show_current_layer_only = false;
    bool show_layer_transitions = true;
    bool show_toolpath = true;
    bool show_travels = false;
    
    void start_simulation();
    void pause_simulation();
    void reset_simulation();
    void set_layer(int layer_index);
};

// Main dashboard backend controller
class DashboardBackend {
private:
    mutable std::mutex jobs_mutex_;
    std::queue<std::shared_ptr<SlicingJob>> job_queue_;
    std::vector<std::shared_ptr<SlicingJob>> active_jobs_;
    std::vector<std::shared_ptr<SlicingJob>> completed_jobs_;
    
    std::atomic<bool> backend_running_{true};
    std::thread monitoring_thread_;
    std::thread job_processor_thread_;
    
    // Backend systems
    std::unique_ptr<io::MultiFormatLoader> model_loader_;
    std::unique_ptr<slicing::MeshPlaneIntersector> mesh_intersector_;
    std::unique_ptr<output::GCodeGenerator> gcode_generator_;
    std::unique_ptr<ai::OrientationOptimizer> orientation_optimizer_;
    std::unique_ptr<gpu::GPUSlicer> gpu_slicer_;
    
public:
    // State managers
    SystemMetrics system_metrics;
    FileBrowserState file_browser;
    RecentFilesManager recent_files;
    ConfigurationManager config_manager;
    ModelPreview model_preview;
    PrintSimulation print_simulation;
    
    // Current model state
    std::shared_ptr<io::LoadedModel> current_model;
    std::string current_model_path;
    
    DashboardBackend();
    ~DashboardBackend();
    
    // Lifecycle
    bool initialize();
    void shutdown();
    
    // Job management
    std::shared_ptr<SlicingJob> queue_slicing_job(
        const std::string& model_path,
        const std::string& preset_name = "default",
        const std::string& output_path = ""
    );
    
    void cancel_job(std::shared_ptr<SlicingJob> job);
    void clear_completed_jobs();
    std::vector<std::shared_ptr<SlicingJob>> get_active_jobs() const;
    std::vector<std::shared_ptr<SlicingJob>> get_completed_jobs() const;
    
    // Model operations
    bool load_model(const std::string& filepath);
    bool reload_current_model();
    void unload_current_model();
    
    // Slicing operations
    bool slice_current_model(const std::string& output_path = "");
    bool slice_model_with_preset(const std::string& model_path, 
                                const std::string& preset_name,
                                const std::string& output_path = "");
    
    // Configuration
    void refresh_configurations();
    bool set_active_preset(const std::string& preset_name);
    bool set_active_material(const std::string& material_name);
    bool set_active_printer(const std::string& printer_name);
    
    // System monitoring
    void update_system_metrics();
    double get_current_memory_usage();
    double get_current_cpu_usage();
    bool is_gpu_available();
    
    // File operations
    std::vector<std::string> scan_directory(const std::string& directory);
    bool is_supported_file_format(const std::string& filepath);
    
    // Analytics and statistics
    struct Statistics {
        int total_models_loaded = 0;
        int total_slices_completed = 0;
        double total_slicing_time = 0.0;
        double average_slice_time = 0.0;
        double fastest_slice_time = std::numeric_limits<double>::max();
        double slowest_slice_time = 0.0;
        int total_layers_generated = 0;
        int total_gcode_lines = 0;
        double total_print_time_estimated = 0.0;
        double total_filament_estimated = 0.0;
        double success_rate = 0.0;
    };
    
    Statistics get_statistics() const;
    void reset_statistics();
    void export_statistics(const std::string& filepath);
    
private:
    // Background processing
    void job_processor_loop();
    void system_monitoring_loop();
    void process_slicing_job(std::shared_ptr<SlicingJob> job);
    
    // Job execution phases
    void execute_model_loading(std::shared_ptr<SlicingJob> job);
    void execute_geometry_analysis(std::shared_ptr<SlicingJob> job);
    void execute_orientation_optimization(std::shared_ptr<SlicingJob> job);
    void execute_layer_slicing(std::shared_ptr<SlicingJob> job);
    void execute_gcode_generation(std::shared_ptr<SlicingJob> job);
    
    // Utilities
    void update_job_progress(std::shared_ptr<SlicingJob> job, float progress, const std::string& message);
    void complete_job_with_success(std::shared_ptr<SlicingJob> job);
    void complete_job_with_error(std::shared_ptr<SlicingJob> job, const std::string& error);
    
    std::atomic<int> job_id_counter_{0};
};

// Global dashboard backend instance
extern std::unique_ptr<DashboardBackend> g_dashboard_backend;

// Convenience functions for GUI integration
namespace dashboard_api {
    // Quick operations
    bool load_and_slice_model(const std::string& filepath, const std::string& output_path = "");
    bool quick_slice_with_defaults(const std::string& filepath);
    
    // Status queries
    bool is_slicing_active();
    float get_current_slicing_progress();
    std::string get_current_slicing_status();
    
    // Statistics
    int get_models_processed_today();
    double get_total_slicing_time_today();
    double get_average_performance_score();
    
    // File management
    std::vector<std::string> get_recent_models();
    std::vector<std::string> get_favorite_models();
    void add_model_to_favorites(const std::string& filepath);
    void remove_model_from_favorites(const std::string& filepath);
    
    // Configuration shortcuts
    std::vector<std::string> get_available_presets();
    std::vector<std::string> get_available_materials();
    std::vector<std::string> get_available_printers();
    
    bool apply_preset(const std::string& name);
    bool apply_material(const std::string& name);
    bool apply_printer(const std::string& name);
    
    // Emergency operations
    void emergency_stop_all_jobs();
    void clear_all_queues();
    bool force_restart_backend();
}

} // namespace gui
} // namespace turbo_snail