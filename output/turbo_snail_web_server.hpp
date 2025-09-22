/**
 * @file turbo_snail_web_server.hpp
 * @brief Web server application combining slicer backend with React UI
 * @author TurboSnail Real-time Integration Specialist
 */

#pragma once

#include "../interop/websocket_server.hpp"
#include "../engine/config/print_config.hpp"
#include "../engine/config/quality_preset.hpp"
#include "../io/multi_format_loader.hpp"
#include "../engine/slicing/mesh_plane_intersection.hpp"
#include "../output/gcode_generator.hpp"
#include "../printer/bambu_printer.hpp"
#include <memory>
#include <string>
#include <functional>
#include <atomic>
#include <thread>

namespace turbo_snail {

/**
 * @brief Main web server application for TurboSnail with real-time React integration
 * 
 * This class orchestrates the entire real-time slicer system:
 * - WebSocket server for instant UI communication
 * - File loading with live progress updates  
 * - Real-time slicing with layer-by-layer feedback
 * - Dynamic parameter validation and preview updates
 * - Live printer status monitoring
 * - 3D model manipulation with immediate visual feedback
 */
class TurboSnailWebServer {
private:
    // Core components
    std::shared_ptr<WebSocketServer> websocket_server_;
    std::shared_ptr<ProgressTracker> progress_tracker_;
    
    // Configuration
    PrintConfig current_config_;
    QualityPreset current_preset_;
    
    // Processing state
    std::shared_ptr<Mesh> current_mesh_;
    std::string current_filename_;
    std::atomic<bool> is_processing_{false};
    std::atomic<bool> server_running_{false};
    
    // Background processing
    std::thread processing_thread_;
    
    // Printer integration
    std::shared_ptr<BambuPrinter> bambu_printer_;
    std::thread printer_monitoring_thread_;
    
public:
    explicit TurboSnailWebServer(uint16_t port = 8080);
    ~TurboSnailWebServer();
    
    // Server lifecycle
    bool start();
    void stop();
    bool is_running() const { return server_running_.load(); }
    
    // Configuration management
    void set_quality_preset(const std::string& preset_name);
    void set_material_profile(const std::string& material_name);
    void set_printer_profile(const std::string& printer_name);
    
    // File operations with real-time feedback
    void load_model_file(const std::string& filename);
    void slice_current_model();
    void export_gcode(const std::string& output_path);
    
    // Real-time parameter updates
    void update_layer_height(double height);
    void update_infill_density(double density);
    void update_print_speed(double speed);
    void update_nozzle_diameter(double diameter);
    
    // 3D model manipulation
    void rotate_model(double x, double y, double z);
    void scale_model(double scale_factor);
    void translate_model(double x, double y, double z);
    void reset_model_transform();
    
    // Printer integration
    void connect_bambu_printer(const std::string& ip, const std::string& access_code);
    void disconnect_printer();
    void send_gcode_to_printer(const std::string& gcode_path);
    
    // Performance monitoring
    struct SystemStats {
        WebSocketServer::PerformanceStats websocket_stats;
        size_t memory_usage_mb;
        double cpu_usage_percent;
        std::string current_operation;
        bool printer_connected;
    };
    
    SystemStats get_system_stats() const;
    
private:
    // WebSocket message handlers
    void handle_websocket_message(const WebSocketMessage& message, std::shared_ptr<WebSocketSession> session);
    void handle_parameter_update(const boost::json::object& data);
    void handle_file_load_request(const boost::json::object& data);
    void handle_slice_request(const boost::json::object& data);
    void handle_model_manipulation(const boost::json::object& data);
    void handle_printer_command(const boost::json::object& data);
    
    // Background processing
    void process_file_loading(const std::string& filename);
    void process_slicing();
    void monitor_printer_status();
    
    // Real-time validation
    void validate_parameters();
    void send_parameter_validation_result(bool valid, const std::string& message);
    
    // Model updates
    void send_model_update();
    void send_slicing_estimates();
    
    // Error handling
    void send_error(const std::string& message, const std::string& details = "");
    void send_success(const std::string& message, const boost::json::object& data = {});
    
    // Utility functions
    boost::json::object mesh_to_json() const;
    boost::json::object config_to_json() const;
    boost::json::object printer_status_to_json() const;
};

/**
 * @brief Real-time file loader with progress updates
 */
class RealtimeFileLoader {
private:
    std::shared_ptr<ProgressTracker> progress_tracker_;
    
public:
    explicit RealtimeFileLoader(std::shared_ptr<ProgressTracker> tracker)
        : progress_tracker_(std::move(tracker)) {}
    
    std::shared_ptr<Mesh> load_file(const std::string& filename) {
        progress_tracker_->update_file_progress(0.0, filename, "Starting load...");
        
        // Use MultiFormatLoader with progress callbacks
        MultiFormatLoader loader;
        
        // Set up progress callback
        loader.set_progress_callback([this, filename](double progress, const std::string& status) {
            progress_tracker_->update_file_progress(progress, filename, status);
        });
        
        auto mesh = loader.load_mesh(filename);
        
        if (mesh) {
            progress_tracker_->update_file_progress(1.0, filename, "Load complete");
        } else {
            progress_tracker_->update_file_progress(1.0, filename, "Load failed");
        }
        
        return mesh;
    }
};

/**
 * @brief Real-time slicer with layer-by-layer progress
 */
class RealtimeSlicer {
private:
    std::shared_ptr<ProgressTracker> progress_tracker_;
    
public:
    explicit RealtimeSlicer(std::shared_ptr<ProgressTracker> tracker)
        : progress_tracker_(std::move(tracker)) {}
    
    std::string slice_mesh(const std::shared_ptr<Mesh>& mesh, const PrintConfig& config) {
        if (!mesh) return "";
        
        progress_tracker_->update_slicing_progress(0.0, 0, 0, "Initializing...");
        
        // Initialize slicer components
        MeshPlaneIntersection intersector;
        GCodeGenerator generator(config);
        
        // Calculate layer count
        auto bounds = mesh->get_bounding_box();
        int total_layers = static_cast<int>(std::ceil((bounds.max.z - bounds.min.z) / config.layer_height));
        
        progress_tracker_->update_slicing_progress(0.1, 0, total_layers, "Calculating layers...");
        
        std::string gcode;
        
        // Process layers with real-time updates
        for (int layer = 0; layer < total_layers; ++layer) {
            double z = bounds.min.z + layer * config.layer_height;
            
            // Update progress
            double progress = 0.1 + (static_cast<double>(layer) / total_layers) * 0.9;
            
            // Estimate remaining time (simplified calculation)
            std::string estimated_time = "Calculating...";
            if (layer > 0) {
                // Simple time estimation based on layers processed
                double layers_per_second = static_cast<double>(layer) / 1.0; // Placeholder
                double remaining_seconds = (total_layers - layer) / layers_per_second;
                estimated_time = std::to_string(static_cast<int>(remaining_seconds)) + "s";
            }
            
            progress_tracker_->update_slicing_progress(progress, layer + 1, total_layers, estimated_time);
            
            // Perform actual slicing for this layer
            auto layer_polygons = intersector.slice_mesh_at_z(*mesh, z);
            
            // Generate G-code for this layer
            if (!layer_polygons.empty()) {
                gcode += generator.generate_layer_gcode(layer_polygons, layer);
            }
            
            // Small delay to prevent overwhelming the UI with updates
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        
        progress_tracker_->update_slicing_progress(1.0, total_layers, total_layers, "Complete");
        
        return gcode;
    }
};

} // namespace turbo_snail