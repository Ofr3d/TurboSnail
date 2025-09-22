/**
 * @file backend_integration.hpp
 * @brief Backend Integration for GUI Settings to Slicing Engine
 * 
 * Connects the comprehensive GUI settings to the TurboSnail slicing backend
 * Provides real-time slicing capabilities and parameter synchronization
 */

#pragma once

#include <string>
#include <vector>
#include <memory>
#include <functional>
#include "../io/multi_format_loader.hpp"
#include "../engine/slicing/mesh_plane_intersection.hpp"
#include "../output/gcode_generator.hpp"
#include "../utils/logging.hpp"
#include "../engine/config/print_config.hpp"

namespace TurboSnail {
namespace GUI {

struct SliceResult {
    bool success = false;
    int total_layers = 0;
    float estimated_print_time = 0.0f; // minutes
    float estimated_filament_length = 0.0f; // meters
    float estimated_filament_weight = 0.0f; // grams
    float estimated_cost = 0.0f; // currency units
    std::string gcode_path;
    std::string error_message;
    
    struct Statistics {
        int perimeter_lines = 0;
        int infill_lines = 0;
        int support_lines = 0;
        float total_extrusion_length = 0.0f;
        float total_travel_distance = 0.0f;
        int retraction_count = 0;
        float layer_change_count = 0;
    } stats;
};

struct SliceProgress {
    float progress = 0.0f; // 0.0 to 1.0
    std::string current_step;
    int current_layer = 0;
    int total_layers = 0;
    bool is_complete = false;
    bool has_error = false;
    std::string error_message;
};

class BackendIntegration {
public:
    BackendIntegration();
    ~BackendIntegration();
    
    // Model Management
    bool LoadModel(const std::string& filepath);
    bool IsModelLoaded() const { return model_loaded_; }
    const std::string& GetCurrentModelPath() const { return current_model_path_; }
    const std::string& GetCurrentModelName() const { return current_model_name_; }
    
    // Model Information
    struct ModelInfo {
        int triangle_count = 0;
        int vertex_count = 0;
        struct {
            float x_min, x_max;
            float y_min, y_max;
            float z_min, z_max;
        } bounds;
        float volume = 0.0f; // cubic mm
        float surface_area = 0.0f; // square mm
        bool is_manifold = true;
        bool has_errors = false;
        std::vector<std::string> error_list;
    };
    
    ModelInfo GetModelInfo() const { return model_info_; }
    
    // Settings Management
    void UpdatePrintConfig(const PrintConfig& config);
    const PrintConfig& GetCurrentConfig() const { return current_config_; }
    
    // Slicing Operations
    void StartSlicing(const std::string& output_path = "");
    void StopSlicing();
    bool IsSlicing() const { return is_slicing_; }
    
    SliceProgress GetSliceProgress() const { return slice_progress_; }
    SliceResult GetLastSliceResult() const { return last_slice_result_; }
    
    // Progress Callbacks
    using ProgressCallback = std::function<void(const SliceProgress&)>;
    using CompletionCallback = std::function<void(const SliceResult&)>;
    
    void SetProgressCallback(ProgressCallback callback) { progress_callback_ = callback; }
    void SetCompletionCallback(CompletionCallback callback) { completion_callback_ = callback; }
    
    // Utility Functions
    std::vector<std::string> GetSupportedFormats() const;
    bool ValidateModel() const;
    void RepairModel();
    
    // Preview Generation
    struct LayerPreview {
        int layer_number;
        std::vector<struct {
            float x1, y1, x2, y2;
            int type; // 0=perimeter, 1=infill, 2=support, 3=travel
            float speed;
            float extrusion_rate;
        }> paths;
    };
    
    std::vector<LayerPreview> GenerateLayerPreviews(int max_layers = 100) const;
    LayerPreview GetLayerPreview(int layer_number) const;
    
    // Recent Files Management
    void AddToRecentFiles(const std::string& filepath);
    std::vector<std::string> GetRecentFiles() const { return recent_files_; }
    void ClearRecentFiles();
    
    // Settings Persistence
    void SaveSettings(const std::string& filepath = "") const;
    void LoadSettings(const std::string& filepath = "");
    
    // GPU Status
    struct GPUStatus {
        bool available = false;
        bool enabled = false;
        std::string device_name;
        float usage_percentage = 0.0f;
        int memory_used_mb = 0;
        int memory_total_mb = 0;
    };
    
    GPUStatus GetGPUStatus() const;
    void EnableGPUAcceleration(bool enable);
    
private:
    void UpdateSliceProgress(float progress, const std::string& step);
    void OnSliceComplete(const SliceResult& result);
    void LoadRecentFiles();
    void SaveRecentFiles() const;
    
    // State
    bool model_loaded_ = false;
    std::string current_model_path_;
    std::string current_model_name_;
    ModelInfo model_info_;
    
    PrintConfig current_config_;
    
    bool is_slicing_ = false;
    SliceProgress slice_progress_;
    SliceResult last_slice_result_;
    
    // Callbacks
    ProgressCallback progress_callback_;
    CompletionCallback completion_callback_;
    
    // Recent files
    std::vector<std::string> recent_files_;
    static const size_t MAX_RECENT_FILES = 10;
    
    // Backend components
    std::unique_ptr<MultiFormatLoader> loader_;
    std::unique_ptr<MeshPlaneIntersection> slicer_;
    std::unique_ptr<GCodeGenerator> gcode_generator_;
};

// Settings Conversion Utilities
namespace SettingsConverter {
    
    // Convert GUI OrcaSlicer settings to internal PrintConfig
    PrintConfig GuiSettingsToConfig(const struct OrcaSlicerSettings& gui_settings);
    
    // Convert internal PrintConfig to GUI settings
    struct OrcaSlicerSettings ConfigToGuiSettings(const PrintConfig& config);
    
    // Preset Management
    std::vector<std::string> GetAvailablePresets(const std::string& type); // "printer", "filament", "process"
    bool LoadPreset(const std::string& type, const std::string& name, PrintConfig& config);
    bool SavePreset(const std::string& type, const std::string& name, const PrintConfig& config);
    
    // Quality Level Conversion
    struct QualityLevel {
        std::string name;
        float layer_height;
        float line_width;
        int perimeters;
        float infill_density;
        std::string description;
    };
    
    std::vector<QualityLevel> GetQualityPresets();
    void ApplyQualityPreset(const std::string& preset_name, PrintConfig& config);
}

} // namespace GUI
} // namespace TurboSnail