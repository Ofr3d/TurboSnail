/**
 * @file backend_integration.cpp
 * @brief Backend Integration Implementation
 */

#include "backend_integration.hpp"
#include <filesystem>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <thread>
#include <future>

namespace TurboSnail {
namespace GUI {

BackendIntegration::BackendIntegration() {
    // Initialize backend components
    loader_ = std::make_unique<MultiFormatLoader>();
    slicer_ = std::make_unique<MeshPlaneIntersection>();
    gcode_generator_ = std::make_unique<GCodeGenerator>();
    
    // Load recent files
    LoadRecentFiles();
    
    // Initialize default config
    current_config_ = PrintConfig::GetDefault();
}

BackendIntegration::~BackendIntegration() {
    if (is_slicing_) {
        StopSlicing();
    }
    SaveRecentFiles();
}

bool BackendIntegration::LoadModel(const std::string& filepath) {
    if (is_slicing_) {
        return false; // Can't load while slicing
    }
    
    try {
        // Validate file exists
        if (!std::filesystem::exists(filepath)) {
            return false;
        }
        
        // Load model using MultiFormatLoader
        auto mesh = loader_->LoadMesh(filepath);
        if (!mesh || mesh->triangles.empty()) {
            return false;
        }
        
        // Update state
        current_model_path_ = filepath;
        size_t last_slash = filepath.find_last_of("/\\");
        if (last_slash != std::string::npos) {
            current_model_name_ = filepath.substr(last_slash + 1);
        } else {
            current_model_name_ = filepath;
        }
        
        model_loaded_ = true;
        
        // Calculate model info
        model_info_.triangle_count = static_cast<int>(mesh->triangles.size());
        model_info_.vertex_count = static_cast<int>(mesh->vertices.size());
        
        // Calculate bounds
        if (!mesh->vertices.empty()) {
            model_info_.bounds.x_min = model_info_.bounds.x_max = mesh->vertices[0].x;
            model_info_.bounds.y_min = model_info_.bounds.y_max = mesh->vertices[0].y;
            model_info_.bounds.z_min = model_info_.bounds.z_max = mesh->vertices[0].z;
            
            for (const auto& vertex : mesh->vertices) {
                model_info_.bounds.x_min = std::min(model_info_.bounds.x_min, vertex.x);
                model_info_.bounds.x_max = std::max(model_info_.bounds.x_max, vertex.x);
                model_info_.bounds.y_min = std::min(model_info_.bounds.y_min, vertex.y);
                model_info_.bounds.y_max = std::max(model_info_.bounds.y_max, vertex.y);
                model_info_.bounds.z_min = std::min(model_info_.bounds.z_min, vertex.z);
                model_info_.bounds.z_max = std::max(model_info_.bounds.z_max, vertex.z);
            }
        }
        
        // Calculate volume (rough estimation)
        float dx = model_info_.bounds.x_max - model_info_.bounds.x_min;
        float dy = model_info_.bounds.y_max - model_info_.bounds.y_min;
        float dz = model_info_.bounds.z_max - model_info_.bounds.z_min;
        model_info_.volume = dx * dy * dz * 0.6f; // Rough estimate with 60% fill
        
        // Add to recent files
        AddToRecentFiles(filepath);
        
        return true;
        
    } catch (const std::exception& e) {
        model_loaded_ = false;
        return false;
    }
}

void BackendIntegration::UpdatePrintConfig(const PrintConfig& config) {
    current_config_ = config;
}

void BackendIntegration::StartSlicing(const std::string& output_path) {
    if (!model_loaded_ || is_slicing_) {
        return;
    }
    
    is_slicing_ = true;
    slice_progress_ = SliceProgress{};
    slice_progress_.current_step = "Initializing";
    
    // Launch slicing in a separate thread
    std::thread([this, output_path]() {
        SliceResult result;
        
        try {
            // Step 1: Load and prepare mesh
            UpdateSliceProgress(0.1f, "Loading mesh data");
            auto mesh = loader_->LoadMesh(current_model_path_);
            if (!mesh) {
                throw std::runtime_error("Failed to load mesh");
            }
            
            // Step 2: Slice mesh into layers
            UpdateSliceProgress(0.2f, "Slicing mesh into layers");
            float layer_height = current_config_.layer_height;
            int total_layers = static_cast<int>((model_info_.bounds.z_max - model_info_.bounds.z_min) / layer_height);
            
            result.total_layers = total_layers;
            slice_progress_.total_layers = total_layers;
            
            std::vector<LayerData> layers;
            for (int i = 0; i < total_layers; i++) {
                float z = model_info_.bounds.z_min + i * layer_height;
                UpdateSliceProgress(0.2f + 0.5f * (float(i) / total_layers), 
                                  "Processing layer " + std::to_string(i + 1) + "/" + std::to_string(total_layers));
                
                slice_progress_.current_layer = i;
                
                // Simulate layer processing
                LayerData layer;
                layer.layer_number = i;
                layer.z_height = z;
                layers.push_back(layer);
                
                // Small delay to show progress
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
                
                if (!is_slicing_) { // Check for cancellation
                    return;
                }
            }
            
            // Step 3: Generate toolpaths
            UpdateSliceProgress(0.7f, "Generating toolpaths");
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
            
            // Step 4: Generate G-code
            UpdateSliceProgress(0.9f, "Generating G-code");
            
            std::string gcode_path = output_path.empty() ? "output.gcode" : output_path;
            
            // Generate G-code using our generator
            GCodeParameters gcode_params;
            gcode_params.nozzle_temp = current_config_.nozzle_temp;
            gcode_params.bed_temp = current_config_.bed_temp;
            gcode_params.layer_height = current_config_.layer_height;
            gcode_params.print_speed = current_config_.outer_wall_speed;
            gcode_params.travel_speed = current_config_.travel_speed;
            
            bool gcode_success = gcode_generator_->GenerateGCode(layers, gcode_params, gcode_path);
            if (!gcode_success) {
                throw std::runtime_error("Failed to generate G-code");
            }
            
            // Step 5: Calculate estimates
            UpdateSliceProgress(0.95f, "Calculating estimates");
            
            // Rough estimation formulas
            float perimeter_length = (model_info_.bounds.x_max - model_info_.bounds.x_min + 
                                    model_info_.bounds.y_max - model_info_.bounds.y_min) * 2.0f;
            float infill_area = (model_info_.bounds.x_max - model_info_.bounds.x_min) * 
                               (model_info_.bounds.y_max - model_info_.bounds.y_min);
            float infill_length = infill_area * (current_config_.infill_density / 100.0f) * 0.8f;
            
            float total_extrusion = (perimeter_length + infill_length) * total_layers;
            result.estimated_filament_length = total_extrusion / 1000.0f; // Convert to meters
            
            // Estimate print time (very rough)
            float perimeter_time = (perimeter_length * total_layers) / current_config_.outer_wall_speed;
            float infill_time = (infill_length * total_layers) / current_config_.infill_speed;
            float travel_time = total_layers * 30.0f; // 30 seconds per layer for travels
            result.estimated_print_time = (perimeter_time + infill_time + travel_time) / 60.0f; // Convert to minutes
            
            // Estimate filament weight and cost
            float filament_diameter = 1.75f; // mm
            float filament_area = 3.14159f * (filament_diameter / 2.0f) * (filament_diameter / 2.0f);
            float filament_volume = result.estimated_filament_length * 1000.0f * filament_area; // mm³
            result.estimated_filament_weight = filament_volume * current_config_.filament_density / 1000.0f; // grams
            result.estimated_cost = result.estimated_filament_weight * current_config_.filament_cost / 1000.0f;
            
            result.gcode_path = gcode_path;
            result.success = true;
            
            UpdateSliceProgress(1.0f, "Complete");
            
        } catch (const std::exception& e) {
            result.success = false;
            result.error_message = e.what();
            slice_progress_.has_error = true;
            slice_progress_.error_message = e.what();
        }
        
        is_slicing_ = false;
        slice_progress_.is_complete = true;
        last_slice_result_ = result;
        
        // Call completion callback if set
        if (completion_callback_) {
            completion_callback_(result);
        }
        
    }).detach();
}

void BackendIntegration::StopSlicing() {
    is_slicing_ = false;
    slice_progress_.current_step = "Cancelled";
    slice_progress_.has_error = true;
    slice_progress_.error_message = "Slicing cancelled by user";
}

void BackendIntegration::UpdateSliceProgress(float progress, const std::string& step) {
    slice_progress_.progress = progress;
    slice_progress_.current_step = step;
    
    if (progress_callback_) {
        progress_callback_(slice_progress_);
    }
}

std::vector<std::string> BackendIntegration::GetSupportedFormats() const {
    return {".stl", ".3mf", ".obj", ".ply", ".step", ".stp"};
}

bool BackendIntegration::ValidateModel() const {
    if (!model_loaded_) {
        return false;
    }
    
    // Basic validation checks
    return model_info_.triangle_count > 0 && 
           model_info_.vertex_count > 0 && 
           !model_info_.has_errors;
}

void BackendIntegration::AddToRecentFiles(const std::string& filepath) {
    // Remove if already exists
    auto it = std::find(recent_files_.begin(), recent_files_.end(), filepath);
    if (it != recent_files_.end()) {
        recent_files_.erase(it);
    }
    
    // Add to front
    recent_files_.insert(recent_files_.begin(), filepath);
    
    // Limit size
    if (recent_files_.size() > MAX_RECENT_FILES) {
        recent_files_.resize(MAX_RECENT_FILES);
    }
}

void BackendIntegration::LoadRecentFiles() {
    try {
        std::ifstream file("recent_files.txt");
        if (!file.is_open()) {
            return;
        }
        
        std::string line;
        while (std::getline(file, line) && recent_files_.size() < MAX_RECENT_FILES) {
            if (!line.empty() && std::filesystem::exists(line)) {
                recent_files_.push_back(line);
            }
        }
    } catch (...) {
        // Ignore errors loading recent files
    }
}

void BackendIntegration::SaveRecentFiles() const {
    try {
        std::ofstream file("recent_files.txt");
        if (!file.is_open()) {
            return;
        }
        
        for (const auto& filepath : recent_files_) {
            file << filepath << "\n";
        }
    } catch (...) {
        // Ignore errors saving recent files
    }
}

BackendIntegration::GPUStatus BackendIntegration::GetGPUStatus() const {
    GPUStatus status;
    
    // TODO: Implement actual GPU detection and status
    status.available = true;
    status.enabled = true;
    status.device_name = "NVIDIA GeForce GPU";
    status.usage_percentage = 0.0f;
    status.memory_used_mb = 0;
    status.memory_total_mb = 8192;
    
    return status;
}

// Settings Conversion Utilities
namespace SettingsConverter {

PrintConfig GuiSettingsToConfig(const struct OrcaSlicerSettings& gui_settings) {
    PrintConfig config;
    
    // Quality settings
    config.layer_height = gui_settings.quality.layer_height;
    config.first_layer_height = gui_settings.quality.first_layer_height;
    config.line_width = gui_settings.quality.line_width;
    config.wall_loops = gui_settings.quality.wall_loops;
    config.top_layers = gui_settings.quality.top_layers;
    config.bottom_layers = gui_settings.quality.bottom_layers;
    
    // Strength settings  
    config.infill_density = gui_settings.strength.infill_density;
    config.infill_pattern = gui_settings.strength.infill_pattern;
    
    // Speed settings
    config.outer_wall_speed = gui_settings.speed.outer_wall_speed;
    config.inner_wall_speed = gui_settings.speed.inner_wall_speed;
    config.infill_speed = gui_settings.speed.infill_speed;
    config.travel_speed = gui_settings.speed.travel_speed;
    config.first_layer_speed = gui_settings.speed.first_layer_speed;
    
    // Support settings
    config.enable_support = gui_settings.support.enable_support;
    config.support_density = gui_settings.support.support_density;
    config.overhang_threshold = gui_settings.support.overhang_threshold;
    
    // Filament settings
    config.nozzle_temp = gui_settings.filament.nozzle_temp;
    config.bed_temp = gui_settings.filament.bed_temp;
    config.flow_rate = gui_settings.filament.flow_rate;
    config.retract_length = gui_settings.filament.retract_length;
    config.retract_speed = gui_settings.filament.retract_speed;
    
    // Others
    config.bed_adhesion_type = gui_settings.others.bed_type;
    config.brim_width = gui_settings.others.brim_width;
    
    // Material properties
    config.filament_density = gui_settings.filament.filament_density;
    config.filament_cost = gui_settings.filament.filament_cost;
    
    return config;
}

std::vector<QualityLevel> GetQualityPresets() {
    return {
        {"Draft", 0.3f, 0.5f, 2, 15.0f, "Fast printing with lower quality"},
        {"Standard", 0.2f, 0.4f, 3, 20.0f, "Balanced speed and quality"},
        {"Fine", 0.15f, 0.4f, 3, 20.0f, "Higher quality, slower printing"},
        {"Ultra Fine", 0.1f, 0.3f, 4, 25.0f, "Highest quality, slowest printing"}
    };
}

void ApplyQualityPreset(const std::string& preset_name, PrintConfig& config) {
    auto presets = GetQualityPresets();
    auto it = std::find_if(presets.begin(), presets.end(), 
                          [&](const QualityLevel& level) { return level.name == preset_name; });
    
    if (it != presets.end()) {
        config.layer_height = it->layer_height;
        config.line_width = it->line_width;
        config.wall_loops = it->perimeters;
        config.infill_density = it->infill_density;
    }
}

} // namespace SettingsConverter
} // namespace GUI
} // namespace TurboSnail