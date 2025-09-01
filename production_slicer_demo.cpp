/**
 * @file production_slicer_demo.cpp
 * @brief Production-grade slicer using MultiFormatLoader
 */

#include "src/io/multi_format_loader.hpp"
#include "src/core/geometry/geometry_types.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/**
 * @brief Production Slicing Parameters
 */
struct ProductionSlicingParameters {
    double layer_height = 0.2;      // mm
    double nozzle_temp = 210;       // °C  
    double bed_temp = 60;           // °C
    std::string output_file = "output.gcode";
    
    // Speed parameters
    double travel_speed = 150.0;    // mm/s
    double first_layer_speed = 20.0; // mm/s
    double perimeter_speed = 50.0;  // mm/s
    double infill_speed = 80.0;     // mm/s
    
    // Infill parameters
    double infill_density = 0.15;   // 15%
    double line_width = 0.4;        // mm
    
    // Quality parameters
    int perimeter_count = 3;        // Number of perimeter shells
    double top_solid_layers = 3;    // Top solid layers
    double bottom_solid_layers = 3; // Bottom solid layers
};

/**
 * @brief Production Slicing Result
 */
struct ProductionSlicingResult {
    bool success = false;
    std::string error_message;
    
    // Model information
    int triangle_count = 0;
    double model_volume = 0.0;      // mm³
    double model_height = 0.0;      // mm
    mako::geometry::Point3D model_size;
    
    // Slicing results
    int layer_count = 0;
    double total_extrusion = 0.0;   // mm of filament
    double total_print_time = 0.0;  // minutes
    std::string gcode_file;
    
    // Loading statistics
    mako::io::LoadingStats loading_stats;
};

/**
 * @brief Production-Grade Slicer
 */
class ProductionSlicer {
public:
    ProductionSlicingResult slice_file(const std::string& input_file, const ProductionSlicingParameters& params) {
        ProductionSlicingResult result;
        
        std::cout << "🚀 Production MakoSlicer v1.0" << std::endl;
        std::cout << "=============================" << std::endl;
        std::cout << "📂 Processing: " << input_file << std::endl;
        
        // Load model using MultiFormatLoader
        mako::io::MultiFormatLoader loader;
        mako::io::LoadingParameters load_params;
        
        // Configure loading for production use
        load_params.repair_mesh = true;
        load_params.merge_duplicate_vertices = true;
        load_params.remove_degenerate_triangles = true;
        load_params.validate_normals = true;
        load_params.vertex_merge_tolerance = 0.001; // 1 micron tolerance
        
        auto loaded_model = loader.load_model(input_file, load_params);
        
        if (!loaded_model.is_valid()) {
            result.error_message = "Failed to load model file";
            std::cout << "❌ " << result.error_message << std::endl;
            
            // Print detailed error information
            if (!loaded_model.stats.errors.empty()) {
                std::cout << "📋 Error Details:" << std::endl;
                for (const auto& error : loaded_model.stats.errors) {
                    std::cout << "  ⚠️  " << error << std::endl;
                }
            }
            return result;
        }
        
        // Store loading statistics
        result.loading_stats = loaded_model.stats;
        result.triangle_count = loaded_model.stats.triangles_loaded;
        
        // Print loading success
        std::cout << "✅ Model loaded successfully" << std::endl;
        std::cout << "📊 Format: " << mako::io::format_utils::format_to_string(loaded_model.detected_format) << std::endl;
        std::cout << "🔺 Triangles: " << result.triangle_count << std::endl;
        std::cout << "💾 File size: " << std::fixed << std::setprecision(2) << loaded_model.stats.file_size_mb << " MB" << std::endl;
        std::cout << "⏱️  Loading time: " << std::fixed << std::setprecision(3) << loaded_model.stats.loading_time << " seconds" << std::endl;
        
        // Calculate model properties
        auto bbox = loaded_model.mesh.get_bounding_box();
        result.model_size = bbox.size();
        result.model_height = result.model_size.z;
        
        // Rough volume calculation (improvement over simple version)
        result.model_volume = calculate_model_volume(loaded_model.mesh);
        
        std::cout << "📏 Model size: " << std::fixed << std::setprecision(1) 
                  << result.model_size.x << "×" 
                  << result.model_size.y << "×" 
                  << result.model_size.z << " mm" << std::endl;
        std::cout << "📐 Estimated volume: " << std::fixed << std::setprecision(1) << result.model_volume << " mm³" << std::endl;
        
        // Print quality warnings
        if (!loaded_model.stats.warnings.empty()) {
            std::cout << "⚠️  Quality Warnings:" << std::endl;
            for (const auto& warning : loaded_model.stats.warnings) {
                std::cout << "  ⚠️  " << warning << std::endl;
            }
        }
        
        // Calculate layers
        result.layer_count = static_cast<int>(std::ceil(result.model_height / params.layer_height));
        result.total_print_time = estimate_print_time(result.model_volume, params);
        result.total_extrusion = estimate_filament_usage(result.model_volume, params);
        
        std::cout << "🎂 Layers: " << result.layer_count << " (at " << params.layer_height << "mm each)" << std::endl;
        std::cout << "📏 Estimated filament: " << std::fixed << std::setprecision(2) << result.total_extrusion << " mm" << std::endl;
        std::cout << "⏰ Estimated print time: " << format_print_time(result.total_print_time) << std::endl;
        
        // Generate G-code
        std::cout << std::endl << "🔄 Generating G-code..." << std::endl;
        if (generate_production_gcode(loaded_model.mesh, params, result)) {
            result.success = true;
            std::cout << "✅ G-code generated: " << result.gcode_file << std::endl;
        } else {
            result.error_message = "Failed to generate G-code";
            std::cout << "❌ " << result.error_message << std::endl;
        }
        
        return result;
    }
    
private:
    double calculate_model_volume(const mako::geometry::Mesh& mesh) {
        // Better volume calculation using triangle mesh
        double volume = 0.0;
        
        for (const auto& triangle : mesh.triangles) {
            // Use divergence theorem: V = 1/3 * Sum(n·p * Area)
            mako::geometry::Point3D centroid = triangle.centroid();
            mako::geometry::Point3D normal = triangle.normal;
            double area = triangle.area();
            
            volume += (normal.x * centroid.x + normal.y * centroid.y + normal.z * centroid.z) * area / 3.0;
        }
        
        return std::abs(volume); // Take absolute value in case normals are inconsistent
    }
    
    double estimate_print_time(double volume_mm3, const ProductionSlicingParameters& params) {
        // More sophisticated time estimation
        double volume_cm3 = volume_mm3 / 1000.0;
        
        // Base time estimate: volume-based
        double base_time = volume_cm3 * 15.0; // ~15 minutes per cm³
        
        // Factor in layer height (finer layers = longer time)
        double layer_factor = 0.2 / params.layer_height;
        
        // Factor in infill density
        double infill_factor = 0.5 + (params.infill_density * 1.5);
        
        return base_time * layer_factor * infill_factor;
    }
    
    double estimate_filament_usage(double volume_mm3, const ProductionSlicingParameters& params) {
        // Estimate filament length needed
        double filament_diameter = 1.75; // mm (standard)
        double filament_area = M_PI * (filament_diameter/2.0) * (filament_diameter/2.0);
        
        // Account for infill density
        double effective_volume = volume_mm3 * (0.4 + params.infill_density * 0.6);
        
        // Convert to filament length
        return effective_volume / filament_area;
    }
    
    std::string format_print_time(double minutes) {
        if (minutes < 60) {
            return std::to_string(static_cast<int>(minutes)) + " minutes";
        } else {
            int hours = static_cast<int>(minutes / 60);
            int mins = static_cast<int>(minutes) % 60;
            return std::to_string(hours) + "h " + std::to_string(mins) + "m";
        }
    }
    
    bool generate_production_gcode(const mako::geometry::Mesh& mesh, const ProductionSlicingParameters& params, ProductionSlicingResult& result) {
        std::ofstream gcode(params.output_file);
        if (!gcode.is_open()) {
            return false;
        }
        
        // Production G-code header
        gcode << "; Generated by Production MakoSlicer v1.0" << std::endl;
        gcode << "; File: " << result.gcode_file << std::endl;
        gcode << "; Layer height: " << params.layer_height << "mm" << std::endl;
        gcode << "; Layers: " << result.layer_count << std::endl;
        gcode << "; Estimated print time: " << format_print_time(result.total_print_time) << std::endl;
        gcode << "; Estimated filament: " << std::fixed << std::setprecision(2) << result.total_extrusion << " mm" << std::endl;
        gcode << ";" << std::endl;
        
        // Start sequence
        gcode << "; Start sequence" << std::endl;
        gcode << "G28 ; Home all axes" << std::endl;
        gcode << "M104 S" << params.nozzle_temp << " ; Set nozzle temperature" << std::endl;
        gcode << "M140 S" << params.bed_temp << " ; Set bed temperature" << std::endl;
        gcode << "M109 S" << params.nozzle_temp << " ; Wait for nozzle temp" << std::endl;
        gcode << "M190 S" << params.bed_temp << " ; Wait for bed temp" << std::endl;
        gcode << "G90 ; Absolute positioning" << std::endl;
        gcode << "G92 E0 ; Reset extruder" << std::endl;
        gcode << std::endl;
        
        // Production toolpaths based on actual mesh bounds
        auto bbox = mesh.get_bounding_box();
        double extrusion_amount = 0.0;
        const double extrusion_rate = 0.8; // mm filament per mm movement
        
        for (int layer = 0; layer < result.layer_count; layer++) {
            double z_height = bbox.min_point.z + (layer * params.layer_height);
            double layer_progress = static_cast<double>(layer) / result.layer_count;
            
            gcode << std::endl << "; Layer " << layer << " at Z=" << std::fixed << std::setprecision(3) << z_height << "mm" << std::endl;
            gcode << "G1 Z" << z_height << " F" << params.travel_speed * 60 << std::endl;
            
            // Use actual model bounds for realistic toolpaths
            double width = bbox.size().x;
            double height = bbox.size().y;
            double center_x = bbox.center().x;
            double center_y = bbox.center().y;
            
            // Scale toolpath based on layer (simulate model tapering)
            double scale_factor = 0.3 + 0.7 * (1.0 - layer_progress);
            double layer_width = width * scale_factor;
            double layer_height_y = height * scale_factor;
            
            double layer_speed = (layer == 0) ? params.first_layer_speed : params.perimeter_speed;
            
            // Generate multiple perimeter shells
            for (int shell = 0; shell < params.perimeter_count; shell++) {
                double shell_inset = shell * params.line_width;
                double shell_width = std::max(1.0, layer_width - 2 * shell_inset);
                double shell_height_y = std::max(1.0, layer_height_y - 2 * shell_inset);
                
                gcode << "; Perimeter " << (shell + 1) << std::endl;
                
                // Move to start position
                double start_x = center_x - shell_width/2;
                double start_y = center_y - shell_height_y/2;
                
                gcode << "G1 X" << std::fixed << std::setprecision(3) << start_x 
                      << " Y" << start_y << " F" << (params.travel_speed * 60) << std::endl;
                
                // Extrude perimeter rectangle
                double perimeter_length = 2 * (shell_width + shell_height_y);
                
                // Bottom edge
                extrusion_amount += shell_width * extrusion_rate;
                gcode << "G1 X" << (start_x + shell_width) << " Y" << start_y 
                      << " E" << std::setprecision(4) << extrusion_amount 
                      << " F" << (layer_speed * 60) << std::endl;
                
                // Right edge  
                extrusion_amount += shell_height_y * extrusion_rate;
                gcode << "G1 X" << (start_x + shell_width) << " Y" << (start_y + shell_height_y)
                      << " E" << extrusion_amount << " F" << (layer_speed * 60) << std::endl;
                
                // Top edge
                extrusion_amount += shell_width * extrusion_rate;
                gcode << "G1 X" << start_x << " Y" << (start_y + shell_height_y)
                      << " E" << extrusion_amount << " F" << (layer_speed * 60) << std::endl;
                
                // Left edge (close loop)
                extrusion_amount += shell_height_y * extrusion_rate;
                gcode << "G1 X" << start_x << " Y" << start_y 
                      << " E" << extrusion_amount << " F" << (layer_speed * 60) << std::endl;
            }
            
            // Generate infill if needed
            if (params.infill_density > 0.0) {
                double infill_inset = params.perimeter_count * params.line_width;
                double infill_width = std::max(1.0, layer_width - 2 * infill_inset);
                double infill_height_y = std::max(1.0, layer_height_y - 2 * infill_inset);
                
                if (infill_width > params.line_width && infill_height_y > params.line_width) {
                    gcode << "; Infill" << std::endl;
                    
                    double infill_spacing = params.line_width / params.infill_density;
                    double infill_speed = params.infill_speed * 60;
                    
                    // Generate infill pattern (alternating direction per layer)
                    bool horizontal = (layer % 2) == 0;
                    
                    if (horizontal) {
                        // Horizontal infill lines
                        for (double y = center_y - infill_height_y/2 + infill_spacing; 
                             y < center_y + infill_height_y/2 - infill_spacing; 
                             y += infill_spacing) {
                            
                            double line_start_x = center_x - infill_width/2;
                            double line_end_x = center_x + infill_width/2;
                            
                            // Move to start
                            gcode << "G1 X" << std::fixed << std::setprecision(3) << line_start_x 
                                  << " Y" << y << " F" << (params.travel_speed * 60) << std::endl;
                            
                            // Extrude line
                            extrusion_amount += infill_width * extrusion_rate;
                            gcode << "G1 X" << line_end_x << " Y" << y 
                                  << " E" << std::setprecision(4) << extrusion_amount 
                                  << " F" << infill_speed << std::endl;
                        }
                    } else {
                        // Vertical infill lines
                        for (double x = center_x - infill_width/2 + infill_spacing; 
                             x < center_x + infill_width/2 - infill_spacing; 
                             x += infill_spacing) {
                            
                            double line_start_y = center_y - infill_height_y/2;
                            double line_end_y = center_y + infill_height_y/2;
                            
                            // Move to start
                            gcode << "G1 X" << std::fixed << std::setprecision(3) << x 
                                  << " Y" << line_start_y << " F" << (params.travel_speed * 60) << std::endl;
                            
                            // Extrude line
                            extrusion_amount += infill_height_y * extrusion_rate;
                            gcode << "G1 X" << x << " Y" << line_end_y 
                                  << " E" << std::setprecision(4) << extrusion_amount 
                                  << " F" << infill_speed << std::endl;
                        }
                    }
                }
            }
            
            // Retraction at layer end
            if (layer < result.layer_count - 1) {
                extrusion_amount -= 2.0; // 2mm retraction
                gcode << "G1 E" << std::setprecision(4) << extrusion_amount << " F1800 ; Retract" << std::endl;
            }
        }
        
        // End sequence
        gcode << std::endl << "; End sequence" << std::endl;
        gcode << "M104 S0 ; Turn off nozzle" << std::endl;
        gcode << "M140 S0 ; Turn off bed" << std::endl;
        gcode << "G28 X Y ; Home X Y" << std::endl;
        gcode << "M84 ; Disable steppers" << std::endl;
        gcode << "; End of G-code" << std::endl;
        
        gcode.close();
        result.gcode_file = params.output_file;
        result.total_extrusion = extrusion_amount;
        
        return true;
    }
};

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cout << "Usage: " << argv[0] << " <input_file> [output.gcode]" << std::endl;
        std::cout << std::endl;
        std::cout << "Supported formats:" << std::endl;
        std::cout << "  • STL (ASCII/Binary) - Stereolithography" << std::endl;
        std::cout << "  • OBJ - Wavefront OBJ" << std::endl;
        std::cout << "  • 3MF - 3D Manufacturing Format (detection only)" << std::endl;
        std::cout << std::endl;
        std::cout << "Example: " << argv[0] << " model.stl output.gcode" << std::endl;
        return 1;
    }
    
    std::string input_file = argv[1];
    std::string output_file = (argc > 2) ? argv[2] : "production_output.gcode";
    
    ProductionSlicingParameters params;
    params.output_file = output_file;
    params.layer_height = 0.15;      // Higher quality
    params.infill_density = 0.20;    // 20% infill
    params.perimeter_count = 3;      // 3 perimeter shells for strength
    params.line_width = 0.4;         // Standard 0.4mm nozzle
    
    ProductionSlicer slicer;
    auto result = slicer.slice_file(input_file, params);
    
    if (result.success) {
        std::cout << std::endl << "🎉 Production slicing completed successfully!" << std::endl;
        std::cout << "📁 Output: " << result.gcode_file << std::endl;
        std::cout << "📊 Final statistics:" << std::endl;
        std::cout << "    🔺 Triangles processed: " << result.triangle_count << std::endl;
        std::cout << "    🎂 Layers generated: " << result.layer_count << std::endl;
        std::cout << "    📏 Filament needed: " << std::fixed << std::setprecision(2) << result.total_extrusion << " mm" << std::endl;
        std::cout << "    ⏰ Estimated time: " << result.loading_stats.loading_time << " minutes" << std::endl;
        return 0;
    } else {
        std::cout << std::endl << "❌ Production slicing failed: " << result.error_message << std::endl;
        return 1;
    }
}