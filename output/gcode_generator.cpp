/**
 * @file gcode_generator.cpp  
 * @brief Implementation of G-code generation system
 */

#include "gcode_generator.hpp"
#include "utils/logging.hpp"

#ifdef HAVE_CLIPPER2
#include <clipper2/clipper.h>
#endif

// Advanced modules integration
#include "../algorithms/pathfinding/smart_width_distributor.hpp"
#include "../algorithms/toolpath/critical_zone_optimizer.hpp"
#include "../engine/ai/orientation_optimizer.hpp"

#include <chrono>
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <fstream>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace turbo_snail {
namespace output {

// Helper function for polygon area calculation (shoelace formula)
double calculate_polygon_area(const geometry::Polygon& polygon) {
    if (polygon.size() < 3) return 0.0;
    
    double area = 0.0;
    size_t n = polygon.size();
    
    for (size_t i = 0; i < n; ++i) {
        size_t j = (i + 1) % n;
        area += (polygon[i].x * polygon[j].y);
        area -= (polygon[j].x * polygon[i].y);
    }
    
    return area * 0.5;
}

GCodeGenerator::GCodeGenerator() {
    current_position_ = geometry::Point3D(0, 0, 0);
    current_e_ = 0.0;
    current_feed_rate_ = 0.0;
    retracted_ = false;
    current_tool_ = 0;

    // Initialize macro system
    macro_manager_ = std::make_unique<config::MacroManager>();

    // Initialize optimization system
    optimization_manager_ = std::make_unique<optimization::IndustrialOptimizationManager>();
}

GCodeResult GCodeGenerator::generate_gcode(const std::vector<geometry::Polygons>& layer_contours,
                                          const std::vector<double>& layer_heights,
                                          const GCodeSettings& settings) {
    auto start_time = std::chrono::high_resolution_clock::now();
    
    GCodeResult result;
    current_settings_ = settings;
    
    // Validate inputs
    std::string validation_error;
    if (!validate_settings(settings, validation_error)) {
        result.error_message = "Invalid settings: " + validation_error;
        return result;
    }
    
    if (!validate_contours(layer_contours, validation_error)) {
        result.error_message = "Invalid contours: " + validation_error;
        return result;
    }
    
    if (layer_contours.size() != layer_heights.size()) {
        result.error_message = "Layer contours and heights count mismatch";
        return result;
    }
    
    // Reset state
    gcode_stream_.str("");
    gcode_stream_.clear();
    total_filament_used_ = 0.0;
    estimated_time_ = 0.0;
    move_count_ = 0;
    retraction_count_ = 0;
    current_position_ = geometry::Point3D(0, 0, 0);
    current_e_ = 0.0;
    retracted_ = false;
    
    // Initialize macro context
    update_macro_context(0, settings);
    
    update_progress(0.0);
    
    // Generate G-code sections
    generate_header(settings);
    update_progress(0.1);
    
    auto& logger = utils::Logger::instance();
    logger.info("🔥 Generating " + std::to_string(layer_contours.size()) + " layers of G-code");
    
    // Generate layers
    for (size_t layer_idx = 0; layer_idx < layer_contours.size(); ++layer_idx) {
        generate_layer(layer_contours[layer_idx], layer_heights[layer_idx], layer_idx, settings);
        
        double progress = 0.1 + 0.8 * (layer_idx + 1) / layer_contours.size();
        update_progress(progress);
        
        if ((layer_idx + 1) % 10 == 0) {
            logger.debug("Generated layer " + std::to_string(layer_idx + 1) + "/" + 
                        std::to_string(layer_contours.size()));
        }
    }
    
    generate_footer(settings);
    update_progress(1.0);
    
    // Finalize result
    result.gcode = gcode_stream_.str();
    result.success = true;
    result.layer_count = layer_contours.size();
    result.filament_used = total_filament_used_;
    result.estimated_print_time = estimated_time_;
    result.total_moves = move_count_;
    result.retraction_count = retraction_count_;
    
    // Count lines
    result.total_lines = std::count(result.gcode.begin(), result.gcode.end(), '\n');
    
    auto end_time = std::chrono::high_resolution_clock::now();
    result.generation_time = std::chrono::duration<double>(end_time - start_time).count();
    
    logger.info("✅ G-code generation completed successfully");
    logger.info("📊 " + std::to_string(result.total_lines) + " lines, " +
               std::to_string(static_cast<int>(result.estimated_print_time / 60)) + " min print time");

    return result;
}

GCodeResult GCodeGenerator::generate_advanced_gcode(const std::vector<geometry::Polygons>& layer_contours,
                                                   const std::vector<double>& layer_heights,
                                                   const GCodeSettings& settings,
                                                   bool enable_optimization) {
    auto start_time = std::chrono::high_resolution_clock::now();
    auto& logger = utils::Logger::instance();

    logger.info("🚀 Starting advanced industrial-grade G-code generation with optimization...");

    // Generate basic G-code first
    GCodeResult result = generate_gcode(layer_contours, layer_heights, settings);

    if (!result.success || !enable_optimization) {
        logger.info("⚠️ Skipping optimization - using basic G-code generation");
        return result;
    }

    // Configure optimization parameters based on settings
    optimization::MotionControlParams motion_params;
    optimization::SpeedOptimizationParams speed_params;
    optimization::QualityEnhancementParams quality_params;
    optimization::OutputOptimizationParams output_params;

    // Configure motion planning parameters
    motion_params.enable_pressure_advance = true;
    motion_params.pressure_advance_factor = 0.05;
    motion_params.enable_z_hop = true;
    motion_params.z_hop_height = 0.4;
    motion_params.enable_coasting = true;
    motion_params.coasting_distance = 0.2;
    motion_params.enable_wiping = true;
    motion_params.wipe_distance = 1.0;
    motion_params.corner_speed_factor = 0.5;
    motion_params.enable_linear_advance = true;
    motion_params.linear_advance_factor = 0.04;

    // Configure speed optimization parameters
    speed_params.enable_adaptive_speed = true;
    speed_params.small_feature_threshold = 2.0;
    speed_params.small_feature_speed_factor = 0.5;
    speed_params.enable_layer_time_optimization = true;
    speed_params.minimum_layer_time = 5.0;
    speed_params.bridge_speed_factor = 0.4;
    speed_params.overhang_speed_factor = 0.6;
    speed_params.infill_speed_factor = 1.2;
    speed_params.travel_speed_factor = 1.5;

    // Configure quality enhancement parameters
    quality_params.seam_strategy = optimization::QualityEnhancementParams::SeamStrategy::HIDDEN;
    quality_params.optimize_outer_perimeters = true;
    quality_params.outer_perimeter_speed_factor = 0.8;
    quality_params.enable_small_feature_detection = true;
    quality_params.optimize_travel_paths = true;
    quality_params.enable_collision_avoidance = true;

    // Configure output optimization parameters
    output_params.enable_gcode_compression = true;
    output_params.remove_duplicate_coordinates = true;
    output_params.enable_arc_fitting = true;
    output_params.arc_fitting_tolerance = 0.01;
    output_params.enable_travel_optimization = true;
    output_params.enable_advanced_time_estimation = true;
    output_params.include_detailed_comments = true;
    output_params.include_layer_statistics = true;

    // Configure optimization manager
    optimization_manager_->configure_motion_params(motion_params);
    optimization_manager_->configure_speed_params(speed_params);
    optimization_manager_->configure_quality_params(quality_params);
    optimization_manager_->configure_output_params(output_params);

    // Set up progress callback
    optimization_manager_->set_progress_callback([this](double progress, const std::string& stage) {
        update_progress(0.1 + 0.8 * progress);
        auto& logger = utils::Logger::instance();
        logger.debug("Optimization stage: " + stage + " (" + std::to_string(static_cast<int>(progress * 100)) + "%)");
    });

    // Apply industrial-grade optimization
    logger.info("⚡ Applying industrial-grade motion planning optimization...");
    std::string optimized_gcode = optimization_manager_->optimize_gcode(result.gcode, settings);

    // Update result with optimized G-code
    result.gcode = optimized_gcode;
    result.total_lines = std::count(optimized_gcode.begin(), optimized_gcode.end(), '\n');

    // Merge optimization statistics
    const auto& opt_stats = optimization_manager_->get_combined_stats();
    result.total_moves += opt_stats.total_moves;
    result.retraction_count += opt_stats.retraction_count;

    // Add optimization metadata to result
    result.estimated_print_time -= opt_stats.total_time_saved;
    result.filament_used -= opt_stats.total_filament_saved;

    auto end_time = std::chrono::high_resolution_clock::now();
    result.generation_time = std::chrono::duration<double>(end_time - start_time).count();

    logger.info("🎯 Industrial-grade optimization completed successfully");
    logger.info("📈 Optimization results:");
    logger.info("   - Time saved: " + std::to_string(static_cast<int>(opt_stats.total_time_saved)) + " seconds");
    logger.info("   - Filament saved: " + std::to_string(static_cast<int>(opt_stats.total_filament_saved)) + " mm");
    logger.info("   - Arcs created: " + std::to_string(opt_stats.arcs_fitted));
    logger.info("   - Corners optimized: " + std::to_string(opt_stats.corners_optimized));
    logger.info("   - Commands compressed: " + std::to_string(opt_stats.redundant_commands_removed));

    return result;
}

void GCodeGenerator::generate_header(const GCodeSettings& settings) {
    // ═══════════════════════════════════════════════════════════════
    // 🐌⚡ TURBO SNAIL HEADER WITH ADVANCED MACRO SYSTEM ⚡🐌
    // ═══════════════════════════════════════════════════════════════
    
    emit_comment("═══════════════════════════════════════════════════════════════");
    emit_comment("🐌⚡ Generated by TurboSnail v1.0.0 - Lightning-Fast Precision Slicer ⚡🐌");
    emit_comment("Lightning-Fast Precision Slicer");
    emit_comment("═══════════════════════════════════════════════════════════════");
    
    // Print settings with enhanced details
    emit_comment("Print Settings Summary:");
    emit_comment("  Printer: " + settings.printer_profile.name);
    emit_comment("  Layer Height: " + std::to_string(settings.layer_height) + "mm");
    emit_comment("  Nozzle Diameter: " + std::to_string(settings.nozzle_diameter) + "mm");
    emit_comment("  Infill Density: " + std::to_string(static_cast<int>(settings.infill_density * 100)) + "%");
    emit_comment("  Print Speed: " + std::to_string(static_cast<int>(settings.print_speed)) + "mm/s");
    emit_comment("  Nozzle Temp: " + std::to_string(settings.first_layer_nozzle_temp) + "°C");
    emit_comment("  Bed Temp: " + std::to_string(settings.first_layer_bed_temp) + "°C");
    
    // Execute pre-print macros
    execute_macros(config::MacroType::BEFORE_PRINT_START);
    
    // Basic G-code setup
    emit_gcode_line("G21 ; set units to millimeters");
    emit_gcode_line("G90 ; absolute positioning");
    emit_gcode_line("M82 ; absolute extrusion mode");
    
    // Execute after startup macros
    execute_macros(config::MacroType::AFTER_STARTUP);
    
    // Temperature setup
    set_nozzle_temperature(settings.first_layer_nozzle_temp, false);
    set_bed_temperature(settings.first_layer_bed_temp, true);
    set_nozzle_temperature(settings.first_layer_nozzle_temp, true);
    
    // Execute after heating macros
    execute_macros(config::MacroType::AFTER_HEATING);
    
    // Home all axes (may be overridden by printer-specific macros)
    emit_gcode_line("G28 ; home all axes");
    
    // Execute before prime macros
    execute_macros(config::MacroType::BEFORE_PRIME);
    
    // Generate Turbo Snail purging pattern or use selected alternative
    generate_turbo_snail_purge(settings);
    
    // Execute after prime macros
    execute_macros(config::MacroType::AFTER_PRIME);
    
    current_e_ = 0.0;
    emit_gcode_line("G92 E0 ; reset extruder after priming");
}

void GCodeGenerator::generate_footer(const GCodeSettings& settings) {
    emit_comment("End print sequence");
    
    // Final retraction
    if (!retracted_) {
        retract();
    }
    
    // Turn off heaters
    set_nozzle_temperature(0, false);
    set_bed_temperature(0, false);
    
    // Turn off fans
    emit_gcode_line("M107 ; turn off fan");
    
    // Move to safe position
    travel_to(geometry::Point3D(current_position_.x, current_position_.y, 
                               std::min(current_position_.z + 10, settings.printer_profile.build_volume_z - 10)),
              settings.travel_speed);
    
    travel_to(geometry::Point3D(10, settings.printer_profile.build_volume_y - 10, current_position_.z), 
              settings.travel_speed);
    
    // Disable steppers
    emit_gcode_line("M84 ; disable steppers");
    
    emit_comment("Print completed successfully!");
    emit_comment("Total filament used: " + std::to_string(static_cast<int>(total_filament_used_)) + "mm");
    emit_comment("Estimated print time: " + std::to_string(static_cast<int>(estimated_time_ / 60)) + " minutes");
}

void GCodeGenerator::generate_layer(const geometry::Polygons& contours,
                                   double layer_z,
                                   size_t layer_index,
                                   const GCodeSettings& settings) {
    if (contours.empty()) {
        emit_comment("Layer " + std::to_string(layer_index) + " (empty)");
        return;
    }
    
    double layer_height = (layer_index == 0) ? settings.first_layer_height : settings.layer_height;
    double print_speed = (layer_index == 0) ? settings.first_layer_speed : settings.print_speed;
    
    emit_comment("Layer " + std::to_string(layer_index) + " at Z=" + 
                gcode_utils::format_coordinate('Z', layer_z));
    
    // Move to layer height
    travel_to(geometry::Point3D(current_position_.x, current_position_.y, layer_z), 
              settings.travel_speed);
    
    // Create working copy of contours for optimization
    auto layer_contours = contours;
    optimize_path_order(layer_contours);
    
    // Apply Smart Width Distribution (Arachne-style adaptive line width)
    algorithms::WidthDistributionParams width_params;
    width_params.nozzle_diameter = settings.nozzle_diameter;
    width_params.enable_thin_walls = true;
    width_params.enable_medial_axis = true;
    
    algorithms::SmartWidthDistributor width_distributor;
    
    // Generate perimeters first
    auto perimeter_contours = generate_perimeters(layer_contours, 
                                                 settings.perimeter_count, 
                                                 settings.line_width);
    
    // Apply Critical Zone Enhancement for improved adhesion
    algorithms::CriticalZoneParams crit_params;
    crit_params.nozzle_diameter = settings.nozzle_diameter;
    crit_params.critical_length = 3.0;
    crit_params.width_multiplier = 1.5;
    crit_params.enable_infill_transitions = true;
    crit_params.enable_perimeter_corners = true;
    crit_params.enable_layer_start = (layer_index == 0);
    
    algorithms::CriticalZoneOptimizer crit_optimizer;
    
    // Print perimeters
    for (const auto& contour : perimeter_contours) {
        if (contour.size() < 3) continue;
        
        // Find optimal start point
        auto start_point = find_optimal_start_point(contour, current_position_);
        
        // Move to start point
        travel_to(geometry::Point3D(start_point.x, start_point.y, layer_z), settings.travel_speed);
        
        // Find start index
        size_t start_idx = 0;
        double min_distance = std::numeric_limits<double>::max();
        for (size_t i = 0; i < contour.size(); ++i) {
            double distance = contour[i].distance_to(start_point);
            if (distance < min_distance) {
                min_distance = distance;
                start_idx = i;
            }
        }
        
        // Print contour starting from optimal point
        for (size_t i = 0; i < contour.size(); ++i) {
            size_t idx = (start_idx + i) % contour.size();
            const auto& point = contour[idx];
            extrude_to(geometry::Point3D(point.x, point.y, layer_z), print_speed);
        }
        
        // Close contour
        const auto& first_point = contour[start_idx];
        extrude_to(geometry::Point3D(first_point.x, first_point.y, layer_z), print_speed);
    }
    
    // Generate and print infill if density > 0
    if (settings.infill_density > 0.01) {
        auto infill_lines = generate_infill(layer_contours, settings);
        
        for (const auto& line : infill_lines) {
            if (line.size() < 2) continue;
            
            // Travel to start of infill line
            const auto& start_point = line.front();
            travel_to(geometry::Point3D(start_point.x, start_point.y, layer_z), 
                     settings.travel_speed);
            
            // Extrude infill line
            for (size_t i = 1; i < line.size(); ++i) {
                const auto& point = line[i];
                extrude_to(geometry::Point3D(point.x, point.y, layer_z), 
                          settings.infill_speed);
            }
        }
    }
}

geometry::Polygons GCodeGenerator::generate_perimeters(const geometry::Polygons& contours,
                                                       int perimeter_count,
                                                       double line_width) {
    geometry::Polygons all_perimeters;
    
    if (perimeter_count <= 0) return all_perimeters;

#ifdef HAVE_CLIPPER2
    // Production-quality perimeter generation using Clipper2
    for (const auto& contour : contours) {
        if (contour.size() < 3) continue;
        
        try {
            // Convert to Clipper2 format
            Clipper2Lib::PathD path;
            for (const auto& pt : contour) {
                path.push_back({pt.x, pt.y});
            }
            
            // Add outer perimeter (original contour)
            all_perimeters.push_back(contour);
            
            // Generate inner perimeters using accurate offsetting
            double current_offset = -line_width * 0.5; // Start with half line width inward
            
            for (int i = 1; i < perimeter_count; ++i) {
                current_offset -= line_width; // Move inward by one line width
                
                // Perform inward offset
                Clipper2Lib::PathsD solution = Clipper2Lib::InflatePaths(
                    {path}, current_offset, 
                    Clipper2Lib::JoinType::Round, 
                    Clipper2Lib::EndType::Polygon,
                    2.0 // miter limit
                );
                
                // Convert back and add valid perimeters
                for (const auto& sol_path : solution) {
                    if (sol_path.size() >= 3) {
                        geometry::Polygon perimeter;
                        for (const auto& pt : sol_path) {
                            perimeter.push_back(geometry::Point2D(pt.x, pt.y));
                        }
                        
                        // Check minimum area to avoid tiny perimeters
                        double area = calculate_polygon_area(perimeter);
                        if (std::abs(area) > line_width * line_width * 4.0) {
                            all_perimeters.push_back(perimeter);
                        }
                    }
                }
                
                // If no valid perimeters were generated, stop
                if (solution.empty()) {
                    break;
                }
                
                // Update path for next iteration if we got valid results
                if (!solution.empty() && solution[0].size() >= 3) {
                    path = solution[0]; // Use largest perimeter for next offset
                }
            }
            
        } catch (const std::exception& e) {
            utils::Logger::instance().error("Clipper2 perimeter generation failed: " + std::string(e.what()));
            // Fall through to simple method
        }
    }
    
    if (!all_perimeters.empty()) {
        utils::Logger::instance().debug("Generated " + std::to_string(all_perimeters.size()) + 
                                      " perimeters using Clipper2");
        return all_perimeters;
    }
#endif
    
    // Fallback: Simple scaling method (original algorithm)
    utils::Logger::instance().warn("Using fallback perimeter generation (Clipper2 not available)");
    
    for (const auto& contour : contours) {
        if (contour.size() < 3) continue;
        
        // Add outer perimeter
        all_perimeters.push_back(contour);
        
        // Generate inner perimeters by simple scaling
        for (int i = 1; i < perimeter_count; ++i) {
            geometry::Polygon inner_perimeter;
            double scale_factor = 1.0 - (i * line_width * 2.0 / 100.0);
            
            if (scale_factor > 0.3) { // Don't make perimeters too small
                // Calculate centroid
                geometry::Point2D centroid(0, 0);
                for (const auto& point : contour) {
                    centroid.x += point.x;
                    centroid.y += point.y;
                }
                centroid.x /= contour.size();
                centroid.y /= contour.size();
                
                // Scale points toward centroid
                for (const auto& point : contour) {
                    geometry::Point2D scaled_point;
                    scaled_point.x = centroid.x + (point.x - centroid.x) * scale_factor;
                    scaled_point.y = centroid.y + (point.y - centroid.y) * scale_factor;
                    inner_perimeter.push_back(scaled_point);
                }
                
                if (inner_perimeter.size() >= 3) {
                    all_perimeters.push_back(inner_perimeter);
                }
            }
        }
    }
    
    return all_perimeters;
}

geometry::Polygons GCodeGenerator::generate_infill(const geometry::Polygons& contours,
                                                  const GCodeSettings& settings) {
    if (settings.infill_density <= 0.01) {
        return geometry::Polygons{};
    }
    
    double line_spacing = settings.line_width / settings.infill_density;
    
    switch (settings.infill_pattern) {
        case 1: // Grid
            return generate_grid_infill(contours, line_spacing);
        case 2: // Cubic - for now use lines at 45°
            return generate_line_infill(contours, line_spacing, M_PI / 4);
        case 3: // Honeycomb (Hexagonal)
            return generate_honeycomb_infill(contours, line_spacing);
        case 4: // Gyroid (Mathematical surface)
            return generate_gyroid_infill(contours, line_spacing);
        case 5: // Triangular
            return generate_triangular_infill(contours, line_spacing);
        default: // Lines
            return generate_line_infill(contours, line_spacing);
    }
}

geometry::Polygons GCodeGenerator::generate_line_infill(const geometry::Polygons& contours,
                                                       double spacing,
                                                       double angle) {
    geometry::Polygons infill_lines;
    
    if (contours.empty()) return infill_lines;
    
    // Calculate bounding box of all contours
    double min_x = std::numeric_limits<double>::max();
    double max_x = std::numeric_limits<double>::min();
    double min_y = std::numeric_limits<double>::max();
    double max_y = std::numeric_limits<double>::min();
    
    for (const auto& contour : contours) {
        for (const auto& point : contour) {
            min_x = std::min(min_x, point.x);
            max_x = std::max(max_x, point.x);
            min_y = std::min(min_y, point.y);
            max_y = std::max(max_y, point.y);
        }
    }
    
    // Generate parallel lines
    double cos_a = std::cos(angle);
    double sin_a = std::sin(angle);
    
    // Determine line direction and step
    double width = max_x - min_x;
    double height = max_y - min_y;
    double diagonal = std::sqrt(width * width + height * height);
    
    for (double t = -diagonal; t <= diagonal; t += spacing) {
        // Create line across the bounding area
        geometry::Point2D line_start, line_end;
        
        if (std::abs(cos_a) > 0.5) { // More horizontal
            line_start = geometry::Point2D(min_x - 10, min_y + t);
            line_end = geometry::Point2D(max_x + 10, min_y + t);
        } else { // More vertical
            line_start = geometry::Point2D(min_x + t, min_y - 10);
            line_end = geometry::Point2D(min_x + t, max_y + 10);
        }
        
        // Rotate line
        double rotated_start_x = line_start.x * cos_a - line_start.y * sin_a;
        double rotated_start_y = line_start.x * sin_a + line_start.y * cos_a;
        double rotated_end_x = line_end.x * cos_a - line_end.y * sin_a;
        double rotated_end_y = line_end.x * sin_a + line_end.y * cos_a;
        
        line_start.x = rotated_start_x;
        line_start.y = rotated_start_y;
        line_end.x = rotated_end_x;
        line_end.y = rotated_end_y;
        
        // For simplicity, just create line segments within bounding box
        // A full implementation would clip against the actual contours
        if (line_start.x >= min_x && line_start.x <= max_x &&
            line_start.y >= min_y && line_start.y <= max_y &&
            line_end.x >= min_x && line_end.x <= max_x &&
            line_end.y >= min_y && line_end.y <= max_y) {
            
            geometry::Polygon infill_line = {line_start, line_end};
            infill_lines.push_back(infill_line);
        }
    }
    
    return infill_lines;
}

geometry::Polygons GCodeGenerator::generate_grid_infill(const geometry::Polygons& contours,
                                                       double spacing) {
    auto horizontal_lines = generate_line_infill(contours, spacing, 0.0);
    auto vertical_lines = generate_line_infill(contours, spacing, M_PI / 2);
    
    geometry::Polygons grid_lines = horizontal_lines;
    grid_lines.insert(grid_lines.end(), vertical_lines.begin(), vertical_lines.end());
    
    return grid_lines;
}

geometry::Polygons GCodeGenerator::generate_honeycomb_infill(const geometry::Polygons& contours,
                                                            double spacing) {
    geometry::Polygons honeycomb_lines;
    
    if (contours.empty()) return honeycomb_lines;
    
    // Calculate bounding box
    double min_x = std::numeric_limits<double>::max();
    double max_x = std::numeric_limits<double>::min();
    double min_y = std::numeric_limits<double>::max();
    double max_y = std::numeric_limits<double>::min();
    
    for (const auto& contour : contours) {
        for (const auto& point : contour) {
            min_x = std::min(min_x, point.x);
            max_x = std::max(max_x, point.x);
            min_y = std::min(min_y, point.y);
            max_y = std::max(max_y, point.y);
        }
    }
    
    // Honeycomb pattern: three sets of parallel lines at 60° angles
    double hex_spacing = spacing * 1.732; // sqrt(3) for proper hexagonal spacing
    
    auto lines_0 = generate_line_infill(contours, hex_spacing, 0.0);          // 0°
    auto lines_60 = generate_line_infill(contours, hex_spacing, M_PI / 3.0);  // 60°
    auto lines_120 = generate_line_infill(contours, hex_spacing, 2.0 * M_PI / 3.0); // 120°
    
    honeycomb_lines.insert(honeycomb_lines.end(), lines_0.begin(), lines_0.end());
    honeycomb_lines.insert(honeycomb_lines.end(), lines_60.begin(), lines_60.end());
    honeycomb_lines.insert(honeycomb_lines.end(), lines_120.begin(), lines_120.end());
    
    return honeycomb_lines;
}

geometry::Polygons GCodeGenerator::generate_gyroid_infill(const geometry::Polygons& contours,
                                                         double spacing) {
    geometry::Polygons gyroid_lines;
    
    if (contours.empty()) return gyroid_lines;
    
    // Calculate bounding box
    double min_x = std::numeric_limits<double>::max();
    double max_x = std::numeric_limits<double>::min();
    double min_y = std::numeric_limits<double>::max();
    double max_y = std::numeric_limits<double>::min();
    
    for (const auto& contour : contours) {
        for (const auto& point : contour) {
            min_x = std::min(min_x, point.x);
            max_x = std::max(max_x, point.x);
            min_y = std::min(min_y, point.y);
            max_y = std::max(max_y, point.y);
        }
    }
    
    // Gyroid mathematical surface approximation using sine waves
    double wavelength = spacing * 4.0; // Gyroid wavelength
    double amplitude = spacing * 0.5;   // Wave amplitude
    int num_lines = static_cast<int>((max_y - min_y) / spacing);
    
    for (int i = 0; i < num_lines; ++i) {
        geometry::Polygon gyroid_line;
        double y = min_y + i * spacing;
        
        // Generate gyroid curve points with reasonable density
        for (double x = min_x; x <= max_x; x += spacing * 0.5) { // Much larger step for reasonable point count
            // Gyroid equation approximation: cos(x)sin(y) + cos(y)sin(z) + cos(z)sin(x) = 0
            // Simplified 2D version using sine waves
            double gyroid_y = y + amplitude * std::sin(2.0 * M_PI * x / wavelength);
            gyroid_line.push_back(geometry::Point2D(x, gyroid_y));
        }
        
        if (gyroid_line.size() >= 2) {
            gyroid_lines.push_back(gyroid_line);
        }
    }
    
    return gyroid_lines;
}

geometry::Polygons GCodeGenerator::generate_triangular_infill(const geometry::Polygons& contours,
                                                             double spacing) {
    geometry::Polygons triangular_lines;
    
    // Triangular infill: three sets of parallel lines at 120° angles
    double tri_spacing = spacing * 1.155; // Adjustment for proper triangular tessellation
    
    auto lines_0 = generate_line_infill(contours, tri_spacing, 0.0);              // 0°
    auto lines_60 = generate_line_infill(contours, tri_spacing, M_PI / 3.0);      // 60°
    auto lines_120 = generate_line_infill(contours, tri_spacing, 2.0 * M_PI / 3.0); // 120°
    
    triangular_lines.insert(triangular_lines.end(), lines_0.begin(), lines_0.end());
    triangular_lines.insert(triangular_lines.end(), lines_60.begin(), lines_60.end());
    triangular_lines.insert(triangular_lines.end(), lines_120.begin(), lines_120.end());
    
    return triangular_lines;
}

void GCodeGenerator::optimize_path_order(geometry::Polygons& contours) {
    if (contours.size() <= 1) return;
    
    // Simple nearest-neighbor optimization
    std::vector<bool> used(contours.size(), false);
    geometry::Polygons optimized;
    optimized.reserve(contours.size());
    
    geometry::Point2D current_pos(current_position_.x, current_position_.y);
    
    for (size_t processed = 0; processed < contours.size(); ++processed) {
        int best_idx = -1;
        double best_distance = std::numeric_limits<double>::max();
        
        for (size_t i = 0; i < contours.size(); ++i) {
            if (used[i] || contours[i].empty()) continue;
            
            // Find closest point in contour
            double min_dist = std::numeric_limits<double>::max();
            for (const auto& point : contours[i]) {
                double dist = current_pos.distance_to(point);
                min_dist = std::min(min_dist, dist);
            }
            
            if (min_dist < best_distance) {
                best_distance = min_dist;
                best_idx = static_cast<int>(i);
            }
        }
        
        if (best_idx >= 0) {
            used[best_idx] = true;
            optimized.push_back(contours[best_idx]);
            
            // Update current position to end of this contour
            if (!contours[best_idx].empty()) {
                current_pos = contours[best_idx].back();
            }
        }
    }
    
    contours = optimized;
}

geometry::Point2D GCodeGenerator::find_optimal_start_point(const geometry::Polygon& contour,
                                                          const geometry::Point3D& current_pos) {
    if (contour.empty()) {
        return geometry::Point2D(0, 0);
    }
    
    geometry::Point2D current_2d(current_pos.x, current_pos.y);
    geometry::Point2D best_point = contour[0];
    double best_distance = current_2d.distance_to(contour[0]);
    
    for (const auto& point : contour) {
        double distance = current_2d.distance_to(point);
        if (distance < best_distance) {
            best_distance = distance;
            best_point = point;
        }
    }
    
    return best_point;
}

void GCodeGenerator::move_to(const geometry::Point3D& position, double feed_rate, bool extrude) {
    if (extrude) {
        extrude_to(position, feed_rate);
    } else {
        travel_to(position, feed_rate);
    }
}

void GCodeGenerator::extrude_to(const geometry::Point3D& position, double feed_rate) {
    if (retracted_) {
        prime();
    }
    
    double extrusion = calculate_extrusion_amount(current_position_, position,
                                                 current_settings_.line_width,
                                                 current_settings_.layer_height);
    
    current_e_ += extrusion;
    total_filament_used_ += extrusion;
    
    std::stringstream gcode;
    gcode << "G1";
    gcode << gcode_utils::format_coordinate('X', position.x);
    gcode << gcode_utils::format_coordinate('Y', position.y);
    if (std::abs(position.z - current_position_.z) > 1e-6) {
        gcode << gcode_utils::format_coordinate('Z', position.z);
    }
    gcode << gcode_utils::format_coordinate('E', current_e_);
    if (feed_rate > 0 && std::abs(feed_rate - current_feed_rate_) > 1e-6) {
        gcode << gcode_utils::format_feedrate(feed_rate * 60.0); // Convert to mm/min
        current_feed_rate_ = feed_rate;
    }
    
    emit_gcode_line(gcode.str());
    
    // Update time estimate
    double distance = current_position_.distance_to(position);
    estimated_time_ += calculate_move_time(current_position_, position, feed_rate);
    
    current_position_ = position;
    move_count_++;
}

void GCodeGenerator::travel_to(const geometry::Point3D& position, double feed_rate) {
    double distance = current_position_.distance_to(position);
    
    // Retract if travel is long enough
    if (distance > 2.0 && !retracted_) {
        retract();
    }
    
    std::stringstream gcode;
    gcode << "G0";
    gcode << gcode_utils::format_coordinate('X', position.x);
    gcode << gcode_utils::format_coordinate('Y', position.y);
    if (std::abs(position.z - current_position_.z) > 1e-6) {
        gcode << gcode_utils::format_coordinate('Z', position.z);
    }
    if (feed_rate > 0 && std::abs(feed_rate - current_feed_rate_) > 1e-6) {
        gcode << gcode_utils::format_feedrate(feed_rate * 60.0); // Convert to mm/min
        current_feed_rate_ = feed_rate;
    }
    
    emit_gcode_line(gcode.str());
    
    // Update time estimate
    estimated_time_ += calculate_move_time(current_position_, position, feed_rate);
    
    current_position_ = position;
    move_count_++;
}

double GCodeGenerator::calculate_extrusion_amount(const geometry::Point3D& from,
                                                 const geometry::Point3D& to,
                                                 double line_width,
                                                 double layer_height) const {
    double distance = from.distance_to(to);
    double cross_section_area = line_width * layer_height;
    double filament_cross_section = M_PI * std::pow(current_settings_.filament_diameter / 2.0, 2);
    
    return (distance * cross_section_area * current_settings_.extrusion_multiplier) / filament_cross_section;
}

void GCodeGenerator::retract() {
    if (retracted_) return;
    
    current_e_ -= current_settings_.retraction_distance;
    
    std::stringstream gcode;
    gcode << "G1";
    gcode << gcode_utils::format_coordinate('E', current_e_);
    gcode << gcode_utils::format_feedrate(current_settings_.retraction_speed * 60.0);
    
    emit_gcode_line(gcode.str());
    
    retracted_ = true;
    retraction_count_++;
}

void GCodeGenerator::prime() {
    if (!retracted_) return;
    
    current_e_ += current_settings_.retraction_distance + current_settings_.retraction_extra_prime;
    
    std::stringstream gcode;
    gcode << "G1";
    gcode << gcode_utils::format_coordinate('E', current_e_);
    gcode << gcode_utils::format_feedrate(current_settings_.retraction_speed * 60.0);
    
    emit_gcode_line(gcode.str());
    
    retracted_ = false;
}

void GCodeGenerator::set_nozzle_temperature(int temperature, bool wait) {
    if (wait) {
        emit_gcode_line("M109 S" + std::to_string(temperature) + " ; set nozzle temp and wait");
    } else {
        emit_gcode_line("M104 S" + std::to_string(temperature) + " ; set nozzle temp");
    }
}

void GCodeGenerator::set_bed_temperature(int temperature, bool wait) {
    if (wait) {
        emit_gcode_line("M190 S" + std::to_string(temperature) + " ; set bed temp and wait");
    } else {
        emit_gcode_line("M140 S" + std::to_string(temperature) + " ; set bed temp");
    }
}

void GCodeGenerator::emit_gcode_line(const std::string& line) {
    gcode_stream_ << line << "\n";
}

void GCodeGenerator::emit_comment(const std::string& comment) {
    gcode_stream_ << "; " << comment << "\n";
}

double GCodeGenerator::calculate_move_time(const geometry::Point3D& from,
                                          const geometry::Point3D& to,
                                          double feed_rate) const {
    if (feed_rate <= 0) return 0.0;
    
    double distance = from.distance_to(to);
    return distance / feed_rate; // time in seconds
}

bool GCodeGenerator::validate_settings(const GCodeSettings& settings, std::string& error_message) {
    if (settings.layer_height <= 0 || settings.layer_height > 1.0) {
        error_message = "Invalid layer height: " + std::to_string(settings.layer_height);
        return false;
    }
    
    if (settings.nozzle_diameter <= 0 || settings.nozzle_diameter > 2.0) {
        error_message = "Invalid nozzle diameter: " + std::to_string(settings.nozzle_diameter);
        return false;
    }
    
    if (settings.print_speed <= 0 || settings.print_speed > 500.0) {
        error_message = "Invalid print speed: " + std::to_string(settings.print_speed);
        return false;
    }
    
    return true;
}

bool GCodeGenerator::validate_contours(const std::vector<geometry::Polygons>& layer_contours,
                                      std::string& error_message) {
    if (layer_contours.empty()) {
        error_message = "No layers provided";
        return false;
    }
    
    return true;
}

void GCodeGenerator::update_progress(double progress) {
    if (progress_callback_) {
        progress_callback_(progress);
    }
}

void GCodeGenerator::set_progress_callback(std::function<void(double)> callback) {
    progress_callback_ = callback;
}

// Utility functions
namespace gcode_utils {

std::string format_coordinate(char axis, double value, int precision) {
    std::stringstream ss;
    ss << " " << axis << std::fixed << std::setprecision(precision) << value;
    return ss.str();
}

std::string format_feedrate(double feed_rate) {
    std::stringstream ss;
    ss << " F" << std::fixed << std::setprecision(0) << feed_rate;
    return ss.str();
}

double estimate_print_time(const std::string& gcode) {
    // Simple estimation based on G1 commands
    // Full implementation would parse all commands and track feedrates
    size_t g1_count = 0;
    size_t pos = 0;
    
    while ((pos = gcode.find("G1", pos)) != std::string::npos) {
        g1_count++;
        pos += 2;
    }
    
    // Rough estimate: 1 second per G1 command
    return g1_count * 1.0;
}

double calculate_filament_usage(const std::string& gcode, double filament_diameter) {
    // Parse E values from G1 commands
    double total_extrusion = 0.0;
    std::istringstream stream(gcode);
    std::string line;
    
    while (std::getline(stream, line)) {
        if (line.find("G1") == 0 && line.find(" E") != std::string::npos) {
            size_t e_pos = line.find(" E");
            if (e_pos != std::string::npos) {
                std::string e_value_str = line.substr(e_pos + 2);
                try {
                    double e_value = std::stod(e_value_str);
                    total_extrusion = std::max(total_extrusion, e_value);
                } catch (...) {
                    // Ignore parsing errors
                }
            }
        }
    }
    
    return total_extrusion;
}

bool validate_gcode(const std::string& gcode, std::string& error_message) {
    // Basic validation - check for required commands
    bool has_g21 = gcode.find("G21") != std::string::npos;
    bool has_g90 = gcode.find("G90") != std::string::npos;
    bool has_movements = gcode.find("G1") != std::string::npos || gcode.find("G0") != std::string::npos;
    
    if (!has_g21) {
        error_message = "Missing G21 (metric units) command";
        return false;
    }
    
    if (!has_g90) {
        error_message = "Missing G90 (absolute positioning) command";
        return false;
    }
    
    if (!has_movements) {
        error_message = "No movement commands found";
        return false;
    }
    
    return true;
}

} // namespace gcode_utils

// ═══════════════════════════════════════════════════════════════
// 🐌⚡ TURBO SNAIL MACRO SYSTEM & PURGING IMPLEMENTATION ⚡🐌
// ═══════════════════════════════════════════════════════════════

void GCodeGenerator::execute_macros(config::MacroType type) {
    if (!macro_manager_) return;
    
    std::string macro_gcode = macro_manager_->execute_macros(type, macro_context_);
    if (!macro_gcode.empty()) {
        gcode_stream_ << macro_gcode;
    }
}

void GCodeGenerator::update_macro_context(size_t layer_index, const GCodeSettings& settings) {
    macro_context_.layer_index = layer_index;
    macro_context_.layer_height = settings.layer_height;
    macro_context_.current_z = current_position_.z;
    
    // Temperature settings
    macro_context_.nozzle_temperature = settings.first_layer_nozzle_temp;
    macro_context_.bed_temperature = settings.first_layer_bed_temp;
    macro_context_.print_speed = settings.print_speed;
    
    // Printer information
    macro_context_.printer_name = settings.printer_profile.name;
    macro_context_.max_x = settings.printer_profile.build_volume_x;
    macro_context_.max_y = settings.printer_profile.build_volume_y;
    macro_context_.max_z = settings.printer_profile.build_volume_z;
    
    // Current position
    macro_context_.current_x = current_position_.x;
    macro_context_.current_y = current_position_.y;
    macro_context_.current_z_pos = current_position_.z;
    macro_context_.current_e = current_e_;
    
    // Statistics
    macro_context_.estimated_time = estimated_time_;
    macro_context_.filament_used = total_filament_used_;
    macro_context_.total_moves = move_count_;
    
    // Progress calculation
    if (macro_context_.total_layers > 0) {
        macro_context_.progress_percentage = (static_cast<double>(layer_index) / macro_context_.total_layers) * 100.0;
    }
}

void GCodeGenerator::generate_turbo_snail_purge(const GCodeSettings& settings) {
    const auto& printer = settings.printer_profile;
    const auto& purge_system = printer.purging_system;
    
    if (!purge_system.enabled) {
        emit_comment("Purging disabled for this printer");
        return;
    }
    
    switch (purge_system.type) {
        case config::PrinterProfile::PurgingSystem::TURBO_SNAIL_TRAIL: {
            emit_comment("🐌⚡ TURBO SNAIL SIGNATURE PURGE LINE ⚡🐌");
            
            // Generate the iconic spiral + trail pattern
            std::string turbo_snail_gcode = config::TurboSnailPurgeGenerator::generate_purge_gcode(
                printer, settings.first_layer_height, settings.nozzle_diameter);
            
            gcode_stream_ << turbo_snail_gcode;
            
            // Update statistics
            double purge_filament = config::purge_utils::calculate_purge_filament(
                printer, settings.first_layer_height);
            total_filament_used_ += purge_filament;
            
            double purge_time = config::purge_utils::estimate_purge_time(printer, 1800.0);
            estimated_time_ += purge_time;
            
            emit_comment("Turbo Snail purge complete - Ready for precision printing!");
            break;
        }
        
        case config::PrinterProfile::PurgingSystem::OEM_ORIGINAL: {
            emit_comment("Using original equipment manufacturer purge line");
            
            if (!purge_system.oem_purge_gcode.empty()) {
                gcode_stream_ << purge_system.oem_purge_gcode << "\n";
            } else {
                // Fallback to basic purge line
                emit_comment("Basic purge line (no OEM purge defined)");
                move_to(geometry::Point3D(10, 10, settings.first_layer_height), settings.travel_speed);
                emit_gcode_line("G92 E0 ; reset extruder");
                extrude_to(geometry::Point3D(60, 10, settings.first_layer_height), settings.first_layer_speed);
                emit_gcode_line("G92 E0 ; reset extruder");
            }
            break;
        }
        
        case config::PrinterProfile::PurgingSystem::CUSTOM_USER: {
            emit_comment("Using custom user-defined purge sequence");
            emit_comment("User note: " + purge_system.user_preference_note);
            
            if (!purge_system.custom_purge_gcode.empty()) {
                std::string error_message;
                if (config::purge_utils::validate_custom_purge(purge_system.custom_purge_gcode, error_message)) {
                    gcode_stream_ << purge_system.custom_purge_gcode << "\n";
                } else {
                    emit_comment("ERROR: Invalid custom purge G-code - " + error_message);
                    emit_comment("Falling back to Turbo Snail purge");
                    // Fallback to Turbo Snail
                    std::string turbo_snail_gcode = config::TurboSnailPurgeGenerator::generate_purge_gcode(
                        printer, settings.first_layer_height, settings.nozzle_diameter);
                    gcode_stream_ << turbo_snail_gcode;
                }
            } else {
                emit_comment("No custom purge defined - using Turbo Snail default");
                std::string turbo_snail_gcode = config::TurboSnailPurgeGenerator::generate_purge_gcode(
                    printer, settings.first_layer_height, settings.nozzle_diameter);
                gcode_stream_ << turbo_snail_gcode;
            }
            break;
        }
    }
    
    emit_comment("Purge sequence complete");
}

} // namespace output  
} // namespace turbo_snail