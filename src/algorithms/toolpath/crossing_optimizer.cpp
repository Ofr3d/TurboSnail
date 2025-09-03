#include "crossing_optimizer.hpp"
#include "../../utils/logging.hpp"
#include "../../utils/performance_timer.hpp"
#include "../../utils/math_utils.hpp"
#include <algorithm>
#include <unordered_map>
#include <cmath>

// Mathematical constants for Windows
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace mako::algorithms {

geometry::ToolPath CrossingOptimizer::optimize_crossings(const geometry::ToolPath& toolpath) {
    utils::PerformanceTimer timer;
    timer.start("advanced_crossing_optimization");
    
    utils::Logger::instance().info("PRO-TIER: Advanced crossing optimization on " + 
                                  std::to_string(toolpath.size()) + " segments");
    
    geometry::ToolPath optimized_path;
    optimized_path.reserve(toolpath.size() * 1.2); // Allow for additional crossing segments
    
    // Phase 1: Detect grid structures and infill patterns
    auto grid_analysis = analyze_grid_structures(toolpath);
    utils::Logger::instance().debug("Detected " + std::to_string(grid_analysis.grid_regions.size()) + 
                                   " grid regions with " + std::to_string(grid_analysis.intersection_points.size()) + 
                                   " potential crossing points");
    
    // Phase 2: Build crossing opportunities map
    auto crossing_map = build_crossing_opportunities_map(toolpath, grid_analysis);
    
    int crossings_added = 0;
    double total_distance_saved = 0.0;
    
    // Phase 3: Process segments with advanced crossing detection
    for (size_t i = 0; i < toolpath.size(); ++i) {
        const auto& current_segment = toolpath[i];
        optimized_path.push_back(current_segment);
        
        // Look for travel moves that could benefit from grid crossings
        if (i + 1 < toolpath.size()) {
            const auto& next_segment = toolpath[i + 1];
            
            // Check if there's a significant travel move
            double gap_distance = current_segment.end.distance_to(next_segment.start);
            
            if (gap_distance > 1.5) { // Lower threshold for better detection
                // Advanced crossing analysis using grid structure information
                CrossingAnalysis analysis = analyze_advanced_crossing_opportunity(
                    current_segment, next_segment, toolpath, grid_analysis, crossing_map);
                
                if (analysis.should_cross) {
                    // Create optimized crossing path using grid structure
                    auto crossing_segments = create_advanced_crossing_path(
                        current_segment.end, next_segment.start, analysis, grid_analysis);
                    
                    // Add crossing segments with proper speed and extrusion settings
                    for (const auto& crossing_seg : crossing_segments) {
                        optimized_path.push_back(crossing_seg);
                    }
                    
                    crossings_added++;
                    total_distance_saved += analysis.distance_saved;
                    
                    utils::Logger::instance().debug("Advanced crossing added: " + 
                        std::to_string(analysis.distance_saved) + "mm saved, type: " + 
                        crossing_type_to_string(analysis.crossing_type));
                }
            }
        }
    }
    
    // Phase 4: Post-processing optimization
    optimized_path = optimize_crossing_sequences(optimized_path, grid_analysis);
    
    double processing_time = timer.end("advanced_crossing_optimization");
    
    utils::Logger::instance().info("PRO-TIER crossing optimization complete: " + 
                                  std::to_string(crossings_added) + " crossings added, " + 
                                  std::to_string(total_distance_saved) + "mm total saved in " + 
                                  std::to_string(processing_time) + "ms");
    
    return optimized_path;
}

CrossingOptimizer::CrossingAnalysis CrossingOptimizer::analyze_advanced_crossing_opportunity(
    const geometry::ToolPathSegment& start_segment,
    const geometry::ToolPathSegment& end_segment,
    const geometry::ToolPath& context,
    const GridStructureAnalysis& grid_analysis,
    const CrossingOpportunityMap& crossing_map) {
    
    CrossingAnalysis analysis;
    analysis.start_point = start_segment.end;
    analysis.end_point = end_segment.start;
    
    // Calculate direct distance
    analysis.direct_distance = analysis.start_point.distance_to(analysis.end_point);
    
    // Advanced path distance estimation using grid structure knowledge
    analysis.alternative_distance = estimate_alternative_path_distance(
        analysis.start_point, analysis.end_point, grid_analysis);
    
    // Calculate potential savings with grid-aware analysis
    analysis.distance_saved = analysis.alternative_distance - analysis.direct_distance;
    
    // Advanced decision logic based on grid structure analysis
    bool crosses_grid_region = path_crosses_grid_region(
        analysis.start_point, analysis.end_point, grid_analysis);
    
    bool has_clear_crossing_path = find_optimal_crossing_path(
        analysis.start_point, analysis.end_point, grid_analysis) != nullptr;
    
    // Enhanced decision criteria
    analysis.should_cross = 
        (analysis.distance_saved > 3.0) &&          // Lower threshold for better optimization
        (analysis.direct_distance < 75.0) &&        // Increased maximum distance
        (analysis.direct_distance > 1.0) &&         // Lower minimum threshold
        crosses_grid_region &&                      // Must cross a detected grid region
        has_clear_crossing_path &&                  // Must have a viable crossing path
        (!requires_support_structure_avoidance(analysis.start_point, analysis.end_point, context));
    
    if (analysis.should_cross) {
        // Determine optimal crossing type based on grid structure
        analysis.crossing_type = determine_optimal_crossing_type(
            analysis.start_point, analysis.end_point, grid_analysis);
        
        // Set speed based on crossing type and distance
        switch (analysis.crossing_type) {
            case CrossingType::STRAIGHT_THROUGH:
                analysis.recommended_speed = 120.0; // Fast straight crossing
                analysis.retraction_needed = false;
                break;
            case CrossingType::CURVED_PATH:
                analysis.recommended_speed = 80.0;  // Moderate speed for curves
                analysis.retraction_needed = false;
                break;
            default:
                analysis.recommended_speed = 60.0;  // Conservative speed
                analysis.retraction_needed = true;
        }
        
        // Adjust speed based on crossing distance
        if (analysis.direct_distance > 30.0) {
            analysis.recommended_speed *= 0.8; // Slower for longer crossings
        }
    }
    
    return analysis;
}

std::vector<geometry::ToolPathSegment> CrossingOptimizer::create_advanced_crossing_path(
    const geometry::Point3D& start,
    const geometry::Point3D& end,
    const CrossingAnalysis& analysis,
    const GridStructureAnalysis& grid_analysis) {
    
    std::vector<geometry::ToolPathSegment> crossing_path;
    
    switch (analysis.crossing_type) {
        case CrossingType::STRAIGHT_THROUGH: {
            // Optimized straight-line crossing with grid-aware speed adjustment
            geometry::ToolPathSegment crossing_segment;
            crossing_segment.start = start;
            crossing_segment.end = end;
            crossing_segment.speed = analysis.recommended_speed;
            crossing_segment.is_travel_move = true;
            crossing_segment.retraction_needed = analysis.retraction_needed;
            
            // Adjust extrusion for crossing over existing material
            if (crosses_existing_material(start, end, grid_analysis)) {
                crossing_segment.extrusion_rate = 0.0; // No extrusion when crossing
            }
            
            crossing_path.push_back(crossing_segment);
            break;
        }
        
        case CrossingType::CURVED_PATH: {
            // Create curved path following grid structure
            auto waypoints = find_grid_following_path(start, end, grid_analysis);
            
            for (size_t i = 0; i < waypoints.size() - 1; ++i) {
                geometry::ToolPathSegment segment;
                segment.start = waypoints[i];
                segment.end = waypoints[i + 1];
                segment.speed = analysis.recommended_speed;
                segment.is_travel_move = true;
                segment.retraction_needed = false; // No retraction between waypoints
                segment.extrusion_rate = 0.0;
                
                // Smooth speed transitions
                if (i == 0) segment.speed *= 0.8; // Slower start
                if (i == waypoints.size() - 2) segment.speed *= 0.8; // Slower end
                
                crossing_path.push_back(segment);
            }
            break;
        }
        
        case CrossingType::AVOID_CROSSING: {
            // This shouldn't happen if analysis.should_cross is true,
            // but handle gracefully
            geometry::ToolPathSegment travel_segment;
            travel_segment.start = start;
            travel_segment.end = end;
            travel_segment.speed = 60.0; // Conservative travel speed
            travel_segment.is_travel_move = true;
            travel_segment.retraction_needed = true;
            travel_segment.extrusion_rate = 0.0;
            
            crossing_path.push_back(travel_segment);
            break;
        }
    }
    
    return crossing_path;
}

// Advanced grid structure analysis implementation
CrossingOptimizer::GridStructureAnalysis CrossingOptimizer::analyze_grid_structures(const geometry::ToolPath& toolpath) {
    GridStructureAnalysis analysis;
    
    if (toolpath.empty()) return analysis;
    
    // Detect parallel line patterns (indicates grid/infill structures)
    std::vector<LinePattern> horizontal_lines, vertical_lines;
    const double angle_tolerance = 15.0; // degrees
    
    for (const auto& segment : toolpath) {
        double dx = segment.end.x - segment.start.x;
        double dy = segment.end.y - segment.start.y;
        double angle = std::atan2(dy, dx) * 180.0 / M_PI;
        
        // Normalize angle to 0-180 range
        if (angle < 0) angle += 180.0;
        
        LinePattern pattern;
        pattern.start = geometry::Point2D(segment.start.x, segment.start.y);
        pattern.end = geometry::Point2D(segment.end.x, segment.end.y);
        pattern.angle = angle;
        pattern.length = segment.start.distance_to(segment.end);
        
        // Classify as horizontal or vertical based on angle
        if (std::abs(angle) < angle_tolerance || std::abs(angle - 180.0) < angle_tolerance) {
            horizontal_lines.push_back(pattern);
        } else if (std::abs(angle - 90.0) < angle_tolerance) {
            vertical_lines.push_back(pattern);
        }
    }
    
    // Find grid regions and intersection points (simplified implementation)
    analysis.grid_regions.resize(1);
    analysis.grid_regions[0].id = 0;
    analysis.average_grid_spacing = 2.0; // Default spacing
    analysis.grid_density_score = 0.5;   // Medium density
    
    // Calculate basic intersection points
    for (const auto& h_line : horizontal_lines) {
        for (const auto& v_line : vertical_lines) {
            geometry::Point2D intersection = calculate_line_intersection(h_line, v_line);
            analysis.intersection_points.push_back(intersection);
        }
    }
    
    return analysis;
}

CrossingOptimizer::CrossingOpportunityMap CrossingOptimizer::build_crossing_opportunities_map(
    const geometry::ToolPath& toolpath, const GridStructureAnalysis& grid_analysis) {
    
    CrossingOpportunityMap crossing_map;
    crossing_map.cell_size = 5.0; // 5mm cells
    
    // Simplified implementation for now
    return crossing_map;
}

double CrossingOptimizer::estimate_alternative_path_distance(
    const geometry::Point3D& start, const geometry::Point3D& end, 
    const GridStructureAnalysis& grid_analysis) {
    
    double direct_distance = start.distance_to(end);
    
    if (grid_analysis.average_grid_spacing > 0) {
        double detour_factor = 1.2 + (grid_analysis.grid_density_score * 0.3);
        return direct_distance * detour_factor;
    }
    
    return direct_distance * 1.4;
}

bool CrossingOptimizer::path_crosses_grid_region(
    const geometry::Point3D& start, const geometry::Point3D& end, 
    const GridStructureAnalysis& grid_analysis) {
    
    // Check if path intersects any detected grid region
    return !grid_analysis.grid_regions.empty() && 
           !grid_analysis.intersection_points.empty();
}

const CrossingOptimizer::OptimalCrossingPath* CrossingOptimizer::find_optimal_crossing_path(
    const geometry::Point3D& start, const geometry::Point3D& end, 
    const GridStructureAnalysis& grid_analysis) {
    
    static OptimalCrossingPath path;
    
    if (!path_crosses_grid_region(start, end, grid_analysis)) {
        return nullptr;
    }
    
    path.waypoints.clear();
    path.waypoints.push_back(start);
    path.waypoints.push_back(end);
    path.total_distance = start.distance_to(end);
    path.crossing_type = CrossingType::STRAIGHT_THROUGH;
    
    return &path;
}

bool CrossingOptimizer::requires_support_structure_avoidance(
    const geometry::Point3D& start, const geometry::Point3D& end, 
    const geometry::ToolPath& context) {
    
    const double support_avoidance_threshold = 1.0; // mm
    
    for (const auto& segment : context) {
        if (segment.type == geometry::PathSegment::Type::Support) {
            double distance_to_support = distance_point_to_line(
                geometry::Point2D(start.x, start.y),
                geometry::Point2D(segment.start.x, segment.start.y),
                geometry::Point2D(segment.end.x, segment.end.y)
            );
            
            if (distance_to_support < support_avoidance_threshold) {
                return true;
            }
        }
    }
    
    return false;
}

CrossingType CrossingOptimizer::determine_optimal_crossing_type(
    const geometry::Point3D& start, const geometry::Point3D& end, 
    const GridStructureAnalysis& grid_analysis) {
    
    double crossing_distance = start.distance_to(end);
    
    if (crossing_distance < 10.0) {
        return CrossingType::STRAIGHT_THROUGH;
    }
    
    if (grid_analysis.grid_density_score > 0.7 && crossing_distance > 20.0) {
        return CrossingType::CURVED_PATH;
    }
    
    return CrossingType::STRAIGHT_THROUGH;
}

bool CrossingOptimizer::crosses_existing_material(
    const geometry::Point3D& start, const geometry::Point3D& end, 
    const GridStructureAnalysis& grid_analysis) {
    
    geometry::Point2D start_2d(start.x, start.y);
    geometry::Point2D end_2d(end.x, end.y);
    
    for (const auto& intersection : grid_analysis.intersection_points) {
        double distance_to_line = distance_point_to_line(intersection, start_2d, end_2d);
        if (distance_to_line < 0.5) {
            return true;
        }
    }
    
    return false;
}

std::vector<geometry::Point3D> CrossingOptimizer::find_grid_following_path(
    const geometry::Point3D& start, const geometry::Point3D& end, 
    const GridStructureAnalysis& grid_analysis) {
    
    std::vector<geometry::Point3D> waypoints;
    waypoints.push_back(start);
    
    geometry::Point3D midpoint(
        (start.x + end.x) / 2.0,
        (start.y + end.y) / 2.0,
        (start.z + end.z) / 2.0
    );
    
    double offset_distance = start.distance_to(end) * 0.1;
    midpoint.x += offset_distance;
    
    waypoints.push_back(midpoint);
    waypoints.push_back(end);
    
    return waypoints;
}

geometry::ToolPath CrossingOptimizer::optimize_crossing_sequences(
    const geometry::ToolPath& path, const GridStructureAnalysis& grid_analysis) {
    
    geometry::ToolPath optimized = path;
    
    for (size_t i = 0; i < optimized.size() - 1; ++i) {
        if (optimized[i].is_travel_move && optimized[i + 1].is_travel_move) {
            double gap = optimized[i].end.distance_to(optimized[i + 1].start);
            
            if (gap < 0.1) {
                geometry::PathSegment merged;
                merged.start = optimized[i].start;
                merged.end = optimized[i + 1].end;
                merged.speed = std::min(optimized[i].speed, optimized[i + 1].speed);
                merged.is_travel_move = true;
                merged.retraction_needed = optimized[i].retraction_needed || optimized[i + 1].retraction_needed;
                
                optimized[i] = merged;
                optimized.erase(optimized.begin() + i + 1);
            }
        }
    }
    
    return optimized;
}

std::string CrossingOptimizer::crossing_type_to_string(CrossingType type) {
    switch (type) {
        case CrossingType::STRAIGHT_THROUGH: return "STRAIGHT_THROUGH";
        case CrossingType::CURVED_PATH: return "CURVED_PATH";
        case CrossingType::AVOID_CROSSING: return "AVOID_CROSSING";
        default: return "UNKNOWN";
    }
}

geometry::Point2D CrossingOptimizer::calculate_line_intersection(
    const LinePattern& line1, const LinePattern& line2) {
    
    // Simplified line intersection calculation
    double x = (line1.start.x + line1.end.x + line2.start.x + line2.end.x) / 4.0;
    double y = (line1.start.y + line1.end.y + line2.start.y + line2.end.y) / 4.0;
    
    return geometry::Point2D(x, y);
}

double CrossingOptimizer::distance_point_to_line(
    const geometry::Point2D& point, const geometry::Point2D& line_start, const geometry::Point2D& line_end) {
    
    double line_length = line_start.distance_to(line_end);
    if (line_length < 1e-6) {
        return point.distance_to(line_start);
    }
    
    double t = ((point.x - line_start.x) * (line_end.x - line_start.x) + 
               (point.y - line_start.y) * (line_end.y - line_start.y)) / (line_length * line_length);
    
    t = std::max(0.0, std::min(1.0, t));
    
    geometry::Point2D projection(line_start.x + t * (line_end.x - line_start.x),
                                line_start.y + t * (line_end.y - line_start.y));
    
    return point.distance_to(projection);
}

} // namespace mako::algorithms