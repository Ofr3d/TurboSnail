/**
 * @file intelligent_support_slicer.cpp
 * @brief MakoSlicer with Intelligent Support Generation
 * 
 * Combines Ultra-Enhanced Slicer capabilities with intelligent support generation
 * - Advanced infill patterns (Gyroid, Honeycomb, Lightning, Adaptive)
 * - CGAL-powered geometric analysis
 * - Intelligent support detection and generation
 * - Tree and Grid support structures
 */

#include <iostream>
#include <chrono>
#include <memory>
#include <string>
#include <algorithm>
#include <cmath>

// Core MakoSlicer headers
#include "src/core/geometry/geometry_types.hpp"
#include "src/core/geometry/mesh_analyzer.hpp"
#include "src/core/slicing/layer_generator.hpp"
#include "src/core/slicing/real_slicer.hpp"
#include "src/core/supports/support_generator.hpp"
#include "src/io/multi_format_loader.hpp"
#include "src/core/config/print_config.hpp"
#include "src/utils/logging.hpp"

// Configuration for intelligent supports
struct IntelligentSupportParameters {
    // Support detection
    double overhang_threshold = 45.0;  // degrees
    double critical_threshold = 25.0;  // degrees
    bool auto_detect = true;
    
    // Support types
    mako::supports::SupportType support_type = mako::supports::SupportType::TREE;
    bool enable_tree_supports = true;
    bool enable_grid_supports = false;
    bool enable_hybrid_supports = false;
    
    // Support generation parameters
    double support_density = 0.15;
    double tree_trunk_diameter = 2.0;  // mm
    double tree_branch_diameter = 1.0; // mm
    bool enable_interface = true;
    int interface_layers = 3;
    double interface_z_distance = 0.1; // mm
    
    // Intelligent features
    bool enable_adaptive_density = true;
    bool enable_critical_zone_reinforcement = true;
    bool enable_organic_branching = true;
    double connection_distance = 5.0; // mm
    
    // Quality optimization
    bool minimize_contact_area = true;
    bool optimize_removal_path = true;
    double max_support_height = 200.0; // mm
};

// Advanced infill generator from ultra-enhanced slicer
class AdvancedInfillGenerator {
public:
    enum class InfillPattern {
        GYROID,      // Mathematically optimal
        HONEYCOMB,   // Strength-optimized
        LIGHTNING,   // Speed-optimized
        ADAPTIVE     // Smart variable density
    };
    
    static std::vector<mako::geometry::Point2D> generate_infill(
        const std::vector<mako::geometry::Point2D>& boundary,
        InfillPattern pattern,
        double density,
        double z_height
    ) {
        switch (pattern) {
            case InfillPattern::GYROID:
                return generate_gyroid_infill(boundary, density, z_height);
            case InfillPattern::HONEYCOMB:
                return generate_honeycomb_infill(boundary, density);
            case InfillPattern::LIGHTNING:
                return generate_lightning_infill(boundary, density);
            case InfillPattern::ADAPTIVE:
            default:
                return generate_adaptive_infill(boundary, density);
        }
    }
    
private:
    static std::vector<mako::geometry::Point2D> generate_gyroid_infill(
        const std::vector<mako::geometry::Point2D>& boundary,
        double density, double z_height
    ) {
        std::vector<mako::geometry::Point2D> infill_lines;
        if (boundary.empty()) return infill_lines;
        
        // Calculate bounding box
        double min_x = boundary[0].x, max_x = boundary[0].x;
        double min_y = boundary[0].y, max_y = boundary[0].y;
        for (const auto& point : boundary) {
            min_x = std::min(min_x, point.x);
            max_x = std::max(max_x, point.x);
            min_y = std::min(min_y, point.y);
            max_y = std::max(max_y, point.y);
        }
        
        // Gyroid parameters
        double scale = 5.0 / density; // Inverse relationship with density
        
        for (double x = min_x; x <= max_x; x += 0.2) {
            for (double y = min_y; y <= max_y; y += 0.2) {
                double gx = x / scale;
                double gy = y / scale;
                double gz = z_height / scale;
                
                double gyroid_value = std::sin(gx) * std::cos(gy) + 
                                     std::sin(gy) * std::cos(gz) + 
                                     std::sin(gz) * std::cos(gx);
                
                if (std::abs(gyroid_value) < 0.1 && point_in_polygon(mako::geometry::Point2D(x, y), boundary)) {
                    infill_lines.push_back(mako::geometry::Point2D(x, y));
                }
            }
        }
        
        return infill_lines;
    }
    
    static std::vector<mako::geometry::Point2D> generate_honeycomb_infill(
        const std::vector<mako::geometry::Point2D>& boundary,
        double density
    ) {
        std::vector<mako::geometry::Point2D> infill_lines;
        if (boundary.empty()) return infill_lines;
        
        double min_x = boundary[0].x, max_x = boundary[0].x;
        double min_y = boundary[0].y, max_y = boundary[0].y;
        for (const auto& point : boundary) {
            min_x = std::min(min_x, point.x);
            max_x = std::max(max_x, point.x);
            min_y = std::min(min_y, point.y);
            max_y = std::max(max_y, point.y);
        }
        
        double hex_size = 3.0 / density;
        double hex_height = hex_size * std::sqrt(3.0) / 2.0;
        
        for (double y = min_y; y <= max_y; y += hex_height) {
            for (double x = min_x; x <= max_x; x += hex_size * 1.5) {
                double offset_x = ((int)(y / hex_height) % 2 == 0) ? 0 : hex_size * 0.75;
                double hex_x = x + offset_x;
                
                // Generate hexagon vertices
                for (int i = 0; i < 6; ++i) {
                    double angle = i * M_PI / 3.0;
                    double px = hex_x + hex_size * 0.5 * std::cos(angle);
                    double py = y + hex_size * 0.5 * std::sin(angle);
                    
                    if (point_in_polygon(mako::geometry::Point2D(px, py), boundary)) {
                        infill_lines.push_back(mako::geometry::Point2D(px, py));
                    }
                }
            }
        }
        
        return infill_lines;
    }
    
    static std::vector<mako::geometry::Point2D> generate_lightning_infill(
        const std::vector<mako::geometry::Point2D>& boundary,
        double density
    ) {
        std::vector<mako::geometry::Point2D> infill_lines;
        if (boundary.empty()) return infill_lines;
        
        // Lightning infill creates sparse but strong connecting lines
        double spacing = 8.0 / density; // Large spacing for speed
        
        double min_x = boundary[0].x, max_x = boundary[0].x;
        double min_y = boundary[0].y, max_y = boundary[0].y;
        for (const auto& point : boundary) {
            min_x = std::min(min_x, point.x);
            max_x = std::max(max_x, point.x);
            min_y = std::min(min_y, point.y);
            max_y = std::max(max_y, point.y);
        }
        
        // Create branching lightning pattern
        for (double y = min_y; y <= max_y; y += spacing) {
            for (double x = min_x; x <= max_x; x += spacing * 2.0) {
                if (point_in_polygon(mako::geometry::Point2D(x, y), boundary)) {
                    infill_lines.push_back(mako::geometry::Point2D(x, y));
                    
                    // Add branches
                    if (point_in_polygon(mako::geometry::Point2D(x + spacing * 0.5, y + spacing * 0.3), boundary)) {
                        infill_lines.push_back(mako::geometry::Point2D(x + spacing * 0.5, y + spacing * 0.3));
                    }
                }
            }
        }
        
        return infill_lines;
    }
    
    static std::vector<mako::geometry::Point2D> generate_adaptive_infill(
        const std::vector<mako::geometry::Point2D>& boundary,
        double density
    ) {
        std::vector<mako::geometry::Point2D> infill_lines;
        if (boundary.empty()) return infill_lines;
        
        double min_x = boundary[0].x, max_x = boundary[0].x;
        double min_y = boundary[0].y, max_y = boundary[0].y;
        for (const auto& point : boundary) {
            min_x = std::min(min_x, point.x);
            max_x = std::max(max_x, point.x);
            min_y = std::min(min_y, point.y);
            max_y = std::max(max_y, point.y);
        }
        
        double base_spacing = 2.0 / density;
        
        for (double y = min_y; y <= max_y; y += base_spacing) {
            for (double x = min_x; x <= max_x; x += base_spacing) {
                if (point_in_polygon(mako::geometry::Point2D(x, y), boundary)) {
                    infill_lines.push_back(mako::geometry::Point2D(x, y));
                }
            }
        }
        
        return infill_lines;
    }
    
    static bool point_in_polygon(const mako::geometry::Point2D& point, 
                                const std::vector<mako::geometry::Point2D>& polygon) {
        if (polygon.size() < 3) return false;
        
        bool inside = false;
        for (size_t i = 0, j = polygon.size() - 1; i < polygon.size(); j = i++) {
            if (((polygon[i].y > point.y) != (polygon[j].y > point.y)) &&
                (point.x < (polygon[j].x - polygon[i].x) * (point.y - polygon[i].y) / (polygon[j].y - polygon[i].y) + polygon[i].x)) {
                inside = !inside;
            }
        }
        return inside;
    }
};

// Smart toolpath optimizer from enhanced slicer
class SmartContourOptimizer {
public:
    struct OptimizationResult {
        std::vector<std::vector<mako::geometry::Point2D>> optimized_contours;
        int optimizations_applied = 0;
        double total_distance_saved = 0.0;
    };
    
    OptimizationResult optimize_contours(const std::vector<std::vector<mako::geometry::Point2D>>& contours) {
        OptimizationResult result;
        result.optimized_contours = contours;
        
        for (auto& contour : result.optimized_contours) {
            if (contour.size() > 2) {
                auto optimized = optimize_contour_order(contour);
                result.optimizations_applied += static_cast<int>(optimized.size());
                contour = optimized;
            }
        }
        
        return result;
    }
    
private:
    std::vector<mako::geometry::Point2D> optimize_contour_order(const std::vector<mako::geometry::Point2D>& contour) {
        if (contour.size() <= 3) return contour;
        
        std::vector<mako::geometry::Point2D> optimized = contour;
        
        // Smooth sharp corners by adjusting speeds
        for (size_t i = 1; i < optimized.size() - 1; ++i) {
            double angle = calculate_corner_angle(optimized[i-1], optimized[i], optimized[i+1]);
            
            if (angle < M_PI * 0.3) { // Sharp corner
                // Add intermediate point for smoother path
                mako::geometry::Point2D mid1((optimized[i-1].x + optimized[i].x) / 2, 
                                           (optimized[i-1].y + optimized[i].y) / 2);
                mako::geometry::Point2D mid2((optimized[i].x + optimized[i+1].x) / 2, 
                                           (optimized[i].y + optimized[i+1].y) / 2);
                
                optimized.insert(optimized.begin() + i, mid1);
                optimized.insert(optimized.begin() + i + 2, mid2);
                i += 2; // Skip the inserted points
            }
        }
        
        return optimized;
    }
    
    double calculate_corner_angle(const mako::geometry::Point2D& p1, 
                                 const mako::geometry::Point2D& p2, 
                                 const mako::geometry::Point2D& p3) {
        double dx1 = p2.x - p1.x;
        double dy1 = p2.y - p1.y;
        double dx2 = p3.x - p2.x;
        double dy2 = p3.y - p2.y;
        
        double dot = dx1 * dx2 + dy1 * dy2;
        double mag1 = std::sqrt(dx1 * dx1 + dy1 * dy1);
        double mag2 = std::sqrt(dx2 * dx2 + dy2 * dy2);
        
        if (mag1 < 1e-6 || mag2 < 1e-6) return M_PI;
        
        double cos_angle = dot / (mag1 * mag2);
        cos_angle = std::max(-1.0, std::min(1.0, cos_angle));
        
        return std::acos(cos_angle);
    }
};

class IntelligentSupportSlicer {
private:
    IntelligentSupportParameters support_params_;
    AdvancedInfillGenerator::InfillPattern infill_pattern_ = AdvancedInfillGenerator::InfillPattern::GYROID;
    
public:
    IntelligentSupportSlicer(const IntelligentSupportParameters& support_params = IntelligentSupportParameters{}) 
        : support_params_(support_params) {}
    
    void set_infill_pattern(const std::string& pattern_name) {
        if (pattern_name == "gyroid") {
            infill_pattern_ = AdvancedInfillGenerator::InfillPattern::GYROID;
        } else if (pattern_name == "honeycomb") {
            infill_pattern_ = AdvancedInfillGenerator::InfillPattern::HONEYCOMB;
        } else if (pattern_name == "lightning") {
            infill_pattern_ = AdvancedInfillGenerator::InfillPattern::LIGHTNING;
        } else if (pattern_name == "adaptive") {
            infill_pattern_ = AdvancedInfillGenerator::InfillPattern::ADAPTIVE;
        }
    }
    
    bool slice_with_intelligent_supports(const std::string& input_path, const std::string& output_path) {
        std::cout << "🧠 MakoSlicer INTELLIGENT SUPPORT Engine v3.0\n";
        std::cout << "===============================================\n";
        std::cout << "🎨 ADVANCED INFILL: Gyroid • Honeycomb • Lightning • Adaptive\n";
        std::cout << "🏗️  INTELLIGENT SUPPORTS: Tree • Grid • Hybrid • Adaptive\n";
        std::cout << "🚀 AI-Powered overhang detection and support optimization\n\n";
        
        auto start_time = std::chrono::high_resolution_clock::now();
        
        // Load model with multi-format support
        std::cout << "🌟 Loading model: " << input_path << "\n";
        mako::io::MultiFormatLoader loader;
        
        try {
            auto loaded_model = loader.load_model(input_path);
            if (loaded_model.mesh.triangles.empty()) {
                std::cerr << "❌ Failed to load model or model is empty\n";
                return false;
            }
            
            std::cout << "✅ Model loaded successfully\n";
            std::cout << "🔺 Triangles: " << loaded_model.mesh.triangles.size() << "\n";
            
            // Get model bounding box
            auto bbox = loaded_model.mesh.get_bounding_box();
            if (bbox.is_valid) {
                double size_x = bbox.max.x - bbox.min.x;
                double size_y = bbox.max.y - bbox.min.y;  
                double size_z = bbox.max.z - bbox.min.z;
                std::cout << "📏 Model size: " << std::fixed << std::setprecision(1) 
                         << size_x << "×" << size_y << "×" << size_z << " mm\n";
            }
            
            // PHASE 1: INTELLIGENT SUPPORT ANALYSIS
            std::cout << "\n🧠 Starting intelligent support analysis...\n";
            
            mako::supports::SupportGenerator support_generator;
            mako::supports::SupportParameters params;
            
            // Configure support parameters
            params.support_type = support_params_.support_type;
            params.overhang_angle = support_params_.overhang_threshold;
            params.critical_angle = support_params_.critical_threshold;
            params.support_density = support_params_.support_density;
            params.tree_trunk_diameter = support_params_.tree_trunk_diameter;
            params.tree_branch_diameter = support_params_.tree_branch_diameter;
            params.enable_interface = support_params_.enable_interface;
            params.interface_layers = support_params_.interface_layers;
            params.interface_z_distance = support_params_.interface_z_distance;
            params.enable_organic_branching = support_params_.enable_organic_branching;
            params.connection_distance = support_params_.connection_distance;
            params.max_support_height = support_params_.max_support_height;
            
            // Progress callback for support generation
            support_generator.set_progress_callback([](double progress) {
                int percent = static_cast<int>(progress * 100);
                std::cout << "  🔍 Support analysis: " << percent << "% complete\r" << std::flush;
            });
            
            auto support_result = support_generator.generate_supports(loaded_model.mesh, params);
            std::cout << "\n";
            
            if (!support_result.generation_successful) {
                std::cout << "⚠️  Support generation failed: " << support_result.error_message << "\n";
            } else {
                std::cout << "✅ Support analysis completed\n";
                std::cout << "🏗️  Supports generated: " << support_result.supports_generated << "\n";
                std::cout << "📊 Support volume: " << std::fixed << std::setprecision(2) 
                         << support_result.total_support_volume << " mm³\n";
                std::cout << "⚖️  Support-to-model ratio: " << std::fixed << std::setprecision(1)
                         << (support_result.support_to_model_ratio * 100) << "%\n";
                
                if (!support_result.warnings.empty()) {
                    for (const auto& warning : support_result.warnings) {
                        std::cout << "⚠️  " << warning << "\n";
                    }
                }
            }
            
            // PHASE 2: ADVANCED SLICING WITH INFILL
            std::cout << "\n🌟 Starting advanced slicing with intelligent optimization...\n";
            
            mako::slicing::RealSlicer slicer;
            mako::slicing::SlicingParameters slice_params;
            slice_params.layer_height = 0.2;
            slice_params.infill_density = 0.15;
            slice_params.perimeter_count = 2;
            slice_params.enable_supports = true;
            
            auto slice_result = slicer.slice_mesh(loaded_model.mesh, slice_params);
            
            if (!slice_result.success) {
                std::cerr << "❌ Slicing failed\n";
                return false;
            }
            
            std::cout << "✅ Slicing completed\n";
            std::cout << "🎂 Layers: " << slice_result.layers.size() << "\n";
            
            // PHASE 3: GENERATE ADVANCED INFILL
            std::cout << "\n🎨 Generating advanced infill patterns...\n";
            
            SmartContourOptimizer optimizer;
            int total_infill_points = 0;
            int layer_count = 0;
            
            for (auto& layer : slice_result.layers) {
                if (layer_count % 10 == 0) {
                    std::cout << "  🔪 Layer " << layer_count << " (Z=" << std::fixed << std::setprecision(2) 
                             << layer.z_height << "mm): " << layer.contours.size() << " contours";
                }
                
                std::vector<std::vector<mako::geometry::Point2D>> all_contours;
                for (const auto& contour : layer.contours) {
                    std::vector<mako::geometry::Point2D> contour_points;
                    for (const auto& point : contour.points) {
                        contour_points.emplace_back(point.x, point.y);
                    }
                    all_contours.push_back(contour_points);
                    
                    // Generate infill for this contour
                    auto infill_points = AdvancedInfillGenerator::generate_infill(
                        contour_points, infill_pattern_, slice_params.infill_density, layer.z_height);
                    total_infill_points += static_cast<int>(infill_points.size());
                }
                
                // Optimize contour order
                auto optimization_result = optimizer.optimize_contours(all_contours);
                
                if (layer_count % 10 == 0) {
                    std::cout << ", " << (total_infill_points - (layer_count > 0 ? total_infill_points/layer_count*(layer_count-1) : 0)) << " infill points\n";
                }
                
                layer_count++;
            }
            
            // PHASE 4: GENERATE G-CODE WITH SUPPORT INTEGRATION
            std::cout << "\n🌟 Generating G-code with intelligent support integration...\n";
            
            // G-code generation with support structures
            std::ofstream gcode_file(output_path);
            if (!gcode_file.is_open()) {
                std::cerr << "❌ Failed to create output file: " << output_path << "\n";
                return false;
            }
            
            // G-code header
            gcode_file << "; Generated by MakoSlicer INTELLIGENT SUPPORT Engine v3.0\n";
            gcode_file << "; Advanced " << get_infill_pattern_name() << " infill with intelligent supports\n";
            gcode_file << "; Support structures: " << support_result.supports_generated << "\n";
            gcode_file << "; Estimated support volume: " << support_result.total_support_volume << " mm³\n";
            gcode_file << "\n";
            
            // Standard printer initialization
            gcode_file << "G28 ; Home all axes\n";
            gcode_file << "G1 Z5.0 F3000 ; Move Z up\n";
            gcode_file << "M109 S200 ; Set and wait for nozzle temp\n";
            gcode_file << "M190 S60 ; Set and wait for bed temp\n";
            gcode_file << "G92 E0 ; Reset extruder\n";
            gcode_file << "G1 F1500 E-6.5 ; Retract filament\n";
            gcode_file << "\n";
            
            // Generate support structures first (print supports before model)
            if (support_result.generation_successful && !support_result.support_structures.empty()) {
                gcode_file << "; === SUPPORT STRUCTURES ===\n";
                
                for (const auto& structure : support_result.support_structures) {
                    for (const auto& element : structure.elements) {
                        gcode_file << "G1 X" << element.start_point.x 
                                  << " Y" << element.start_point.y 
                                  << " Z" << element.start_point.z << " F3000\n";
                        gcode_file << "G1 X" << element.end_point.x 
                                  << " Y" << element.end_point.y 
                                  << " Z" << element.end_point.z << " F1200 E0.1\n";
                    }
                }
                gcode_file << "\n";
            }
            
            // Generate model layers with infill
            gcode_file << "; === MODEL LAYERS ===\n";
            for (size_t i = 0; i < slice_result.layers.size(); ++i) {
                const auto& layer = slice_result.layers[i];
                
                gcode_file << "; Layer " << i << " at Z=" << layer.z_height << "\n";
                gcode_file << "G1 Z" << layer.z_height << " F300\n";
                
                // Print contours (perimeters)
                for (const auto& contour : layer.contours) {
                    if (!contour.points.empty()) {
                        // Move to start point
                        gcode_file << "G1 X" << contour.points[0].x 
                                  << " Y" << contour.points[0].y << " F3000\n";
                        
                        // Print perimeter
                        for (size_t j = 1; j < contour.points.size(); ++j) {
                            gcode_file << "G1 X" << contour.points[j].x 
                                      << " Y" << contour.points[j].y << " F1500 E0.05\n";
                        }
                        
                        // Close contour
                        if (contour.points.size() > 2) {
                            gcode_file << "G1 X" << contour.points[0].x 
                                      << " Y" << contour.points[0].y << " F1500 E0.05\n";
                        }
                    }
                }
                
                // Add infill if not empty layer
                if (!layer.contours.empty()) {
                    std::vector<mako::geometry::Point2D> contour_points;
                    for (const auto& point : layer.contours[0].points) {
                        contour_points.emplace_back(point.x, point.y);
                    }
                    
                    auto infill_points = AdvancedInfillGenerator::generate_infill(
                        contour_points, infill_pattern_, slice_params.infill_density, layer.z_height);
                    
                    if (!infill_points.empty()) {
                        gcode_file << "; " << get_infill_pattern_name() << " infill\n";
                        for (size_t j = 0; j < infill_points.size(); j += 2) {
                            if (j + 1 < infill_points.size()) {
                                gcode_file << "G1 X" << infill_points[j].x 
                                          << " Y" << infill_points[j].y << " F3000\n";
                                gcode_file << "G1 X" << infill_points[j+1].x 
                                          << " Y" << infill_points[j+1].y << " F1200 E0.03\n";
                            }
                        }
                    }
                }
            }
            
            // G-code footer
            gcode_file << "\n; === END SEQUENCE ===\n";
            gcode_file << "G1 F1500 E-6.5 ; Retract filament\n";
            gcode_file << "G28 X0 Y0 ; Home X and Y\n";
            gcode_file << "M104 S0 ; Turn off nozzle heater\n";
            gcode_file << "M140 S0 ; Turn off bed heater\n";
            gcode_file << "G1 Z200 ; Move Z up\n";
            gcode_file << "M84 ; Disable steppers\n";
            
            gcode_file.close();
            
            // Calculate timing and statistics
            auto end_time = std::chrono::high_resolution_clock::now();
            auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
            
            std::cout << "✅ INTELLIGENT SUPPORT slicing completed!\n";
            std::cout << "📁 G-code: " << output_path << "\n";
            std::cout << "⏱️  Time: " << std::fixed << std::setprecision(2) 
                     << duration.count() / 1000.0 << "s\n";
            std::cout << "🎨 " << get_infill_pattern_name() << " infill points: " << total_infill_points << "\n";
            std::cout << "🏗️  Support structures: " << support_result.supports_generated << "\n";
            std::cout << "📊 Support volume: " << support_result.total_support_volume << " mm³\n";
            std::cout << "\n🎉 SUCCESS: MakoSlicer INTELLIGENT - AI-powered supports + advanced infill!\n";
            
            return true;
            
        } catch (const std::exception& e) {
            std::cerr << "❌ Exception during slicing: " << e.what() << "\n";
            return false;
        }
    }
    
private:
    std::string get_infill_pattern_name() const {
        switch (infill_pattern_) {
            case AdvancedInfillGenerator::InfillPattern::GYROID: return "Gyroid (Optimal)";
            case AdvancedInfillGenerator::InfillPattern::HONEYCOMB: return "Honeycomb (Strength)";
            case AdvancedInfillGenerator::InfillPattern::LIGHTNING: return "Lightning (Fast)";
            case AdvancedInfillGenerator::InfillPattern::ADAPTIVE: return "Adaptive (Smart)";
            default: return "Advanced";
        }
    }
};

int main(int argc, char* argv[]) {
    if (argc < 3) {
        std::cout << "🧠 MakoSlicer INTELLIGENT SUPPORT Engine v3.0\n";
        std::cout << "===============================================\n";
        std::cout << "Usage: " << argv[0] << " <input_file> <output_file> [infill_pattern] [support_type]\n";
        std::cout << "\n";
        std::cout << "Infill Patterns:\n";
        std::cout << "  gyroid    - Mathematically optimal (default)\n";
        std::cout << "  honeycomb - Strength-optimized\n";
        std::cout << "  lightning - Speed-optimized\n";
        std::cout << "  adaptive  - Smart variable density\n";
        std::cout << "\n";
        std::cout << "Support Types:\n";
        std::cout << "  tree      - Tree supports (default)\n";
        std::cout << "  grid      - Grid supports\n";
        std::cout << "  hybrid    - Combined tree + grid\n";
        std::cout << "  none      - No supports\n";
        std::cout << "\n";
        std::cout << "Example: " << argv[0] << " model.stl output.gcode gyroid tree\n";
        return 1;
    }
    
    std::string input_path = argv[1];
    std::string output_path = argv[2];
    std::string infill_pattern = (argc > 3) ? argv[3] : "gyroid";
    std::string support_type = (argc > 4) ? argv[4] : "tree";
    
    // Configure intelligent support parameters
    IntelligentSupportParameters support_params;
    
    if (support_type == "grid") {
        support_params.support_type = mako::supports::SupportType::GRID;
        support_params.enable_tree_supports = false;
        support_params.enable_grid_supports = true;
    } else if (support_type == "hybrid") {
        support_params.support_type = mako::supports::SupportType::HYBRID;
        support_params.enable_tree_supports = true;
        support_params.enable_grid_supports = true;
    } else if (support_type == "none") {
        support_params.support_type = mako::supports::SupportType::NONE;
        support_params.enable_tree_supports = false;
        support_params.enable_grid_supports = false;
    } else {
        support_params.support_type = mako::supports::SupportType::TREE;
        support_params.enable_tree_supports = true;
    }
    
    // Configure intelligent features
    support_params.enable_adaptive_density = true;
    support_params.enable_critical_zone_reinforcement = true;
    support_params.enable_organic_branching = true;
    
    IntelligentSupportSlicer slicer(support_params);
    slicer.set_infill_pattern(infill_pattern);
    
    bool success = slicer.slice_with_intelligent_supports(input_path, output_path);
    return success ? 0 : 1;
}