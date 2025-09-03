/**
 * @file smart_width_distribution.cpp
 * @brief Implementation of smart width distribution system (Arachne algorithm)
 */

#include "smart_width_distribution.hpp"
#include <algorithm>
#include <cmath>
#include <chrono>
#include <queue>
#include <set>

namespace turbo_snail {
namespace slicing {

SmartWidthDistributor::SmartWidthDistributor() {
    stats_ = AnalysisStats{};
}

SmartWidthDistributor::~SmartWidthDistributor() {
    // Cleanup
}

WidthDistributionLayer SmartWidthDistributor::generate_width_distribution(
    const geometry::Polygons& layer_contours,
    const std::vector<geometry::Polygon>& perimeter_paths,
    const geometry::Polygons& infill_regions,
    double z_height,
    const WidthDistributionParams& params) {
    
    auto start_time = std::chrono::high_resolution_clock::now();
    
    WidthDistributionLayer result;
    
    if (layer_contours.empty()) {
        return result;
    }
    
    update_progress(0.0);
    
    // Step 1: Analyze thin walls and determine width requirements
    auto thin_wall_analysis = analyze_thin_walls(layer_contours, params);
    update_progress(0.2);
    
    // Step 2: Apply Arachne algorithm for optimal bead distribution
    if (params.enable_arachne_algorithm) {
        auto medial_axis = compute_medial_axis(layer_contours, params.analysis_resolution);
        auto arachne_paths = apply_arachne_algorithm(medial_axis, params.constraints);
        
        // Integrate Arachne results with thin wall analysis
        result.perimeter_paths.insert(result.perimeter_paths.end(), 
                                    arachne_paths.begin(), arachne_paths.end());
    }
    update_progress(0.4);
    
    // Step 3: Process perimeter paths with width optimization
    for (const auto& perimeter : perimeter_paths) {
        for (size_t i = 0; i < perimeter.size(); ++i) {
            size_t next = (i + 1) % perimeter.size();
            
            WidthPath path;
            path.start = perimeter[i];
            path.end = perimeter[next];
            path.is_perimeter = true;
            path.is_external = true; // Assume external for now
            
            // Calculate optimal width for this segment
            geometry::Point2D midpoint((path.start.x + path.end.x) * 0.5,
                                     (path.start.y + path.end.y) * 0.5);
            
            path.width = calculate_optimal_width(midpoint, layer_contours, params.constraints);
            path.flow_rate = calculate_flow_rate(path.width, params.constraints.nozzle_diameter);
            
            // Check for special conditions
            path.is_thin_wall = is_thin_wall_region(midpoint, layer_contours, 
                                                   params.constraints.thin_wall_threshold);
            
            if (path.is_thin_wall) {
                path.width *= params.thin_wall_precision; // Reduce width for precision
                path.width = std::max(path.width, params.constraints.min_width);
                path.needs_slower_speed = true;
            }
            
            // Validate and correct width if needed
            if (!validate_path_width(path, params.constraints)) {
                path = correct_invalid_width(path, params.constraints);
            }
            
            result.perimeter_paths.push_back(path);
        }
    }
    update_progress(0.6);
    
    // Step 4: Generate gap fill paths
    if (params.enable_gap_fill_detection) {
        auto gap_paths = generate_gap_fill_paths(layer_contours, result.perimeter_paths, params);
        result.gap_fill_paths = gap_paths;
        
        // Add gap fill paths to main collection
        for (auto& gap_path : gap_paths) {
            gap_path.is_gap_fill = true;
        }
    }
    update_progress(0.8);
    
    // Step 5: Smooth width transitions for quality
    if (params.enable_width_smoothing) {
        result.perimeter_paths = smooth_width_transitions(result.perimeter_paths, 
                                                        params.constraints.width_transition_length);
        result.gap_fill_paths = smooth_width_transitions(result.gap_fill_paths,
                                                       params.constraints.width_transition_length);
    }
    
    // Step 6: Calculate statistics and metrics
    result.total_path_length = 0.0;
    double total_width = 0.0;
    double width_sum_squares = 0.0;
    
    auto all_paths = result.perimeter_paths;
    all_paths.insert(all_paths.end(), result.gap_fill_paths.begin(), result.gap_fill_paths.end());
    
    for (const auto& path : all_paths) {
        double length = path.start.distance_to(path.end);
        result.total_path_length += length;
        total_width += path.width * length;
        width_sum_squares += path.width * path.width * length;
        
        if (std::abs(path.width - params.constraints.nominal_width) < 0.01) {
            result.uniform_segments++;
        } else {
            result.adaptive_segments++;
        }
        
        if (path.is_gap_fill) {
            result.gap_fill_segments++;
        }
    }
    
    if (result.total_path_length > 0) {
        result.average_width = total_width / result.total_path_length;
        double variance = (width_sum_squares / result.total_path_length) - 
                         (result.average_width * result.average_width);
        result.width_variation = std::sqrt(std::max(0.0, variance));
    }
    
    // Calculate performance metrics
    result.coverage_efficiency = calculate_coverage_efficiency(all_paths, layer_contours);
    result.quality_score = calculate_quality_score(all_paths, params);
    
    // Identify special regions
    for (const auto& path : all_paths) {
        if (path.is_thin_wall) {
            // Create small polygon around thin wall segments
            geometry::Polygon thin_region;
            geometry::Point2D offset1(path.start.x - 0.5, path.start.y - 0.5);
            geometry::Point2D offset2(path.end.x + 0.5, path.end.y + 0.5);
            thin_region.push_back(offset1);
            thin_region.push_back(geometry::Point2D(offset2.x, offset1.y));
            thin_region.push_back(offset2);
            thin_region.push_back(geometry::Point2D(offset1.x, offset2.y));
            result.thin_wall_regions.push_back(thin_region);
        }
        
        if (path.width != params.constraints.nominal_width) {
            // Mark as variable width zone
            geometry::Polygon var_region;
            geometry::Point2D offset1(path.start.x - 0.3, path.start.y - 0.3);
            geometry::Point2D offset2(path.end.x + 0.3, path.end.y + 0.3);
            var_region.push_back(offset1);
            var_region.push_back(geometry::Point2D(offset2.x, offset1.y));
            var_region.push_back(offset2);
            var_region.push_back(geometry::Point2D(offset1.x, offset2.y));
            result.variable_width_zones.push_back(var_region);
        }
    }
    
    auto end_time = std::chrono::high_resolution_clock::now();
    stats_.total_analysis_time = std::chrono::duration<double>(end_time - start_time).count();
    stats_.paths_analyzed = static_cast<int>(all_paths.size());
    
    update_progress(1.0);
    
    return result;
}

std::vector<WidthPath> SmartWidthDistributor::analyze_thin_walls(
    const geometry::Polygons& contours,
    const WidthDistributionParams& params) {
    
    std::vector<WidthPath> thin_wall_paths;
    
    for (const auto& contour : contours) {
        if (contour.size() < 3) continue;
        
        for (size_t i = 0; i < contour.size(); ++i) {
            size_t next = (i + 1) % contour.size();
            geometry::Point2D start = contour[i];
            geometry::Point2D end = contour[next];
            geometry::Point2D midpoint((start.x + end.x) * 0.5, (start.y + end.y) * 0.5);
            
            // Check if this segment is in a thin wall region
            if (is_thin_wall_region(midpoint, contours, params.constraints.thin_wall_threshold)) {
                WidthPath path;
                path.start = start;
                path.end = end;
                path.is_thin_wall = true;
                path.is_perimeter = true;
                
                // Calculate optimal width for thin wall
                double local_width = calculate_local_width(midpoint, contours);
                path.width = std::min(local_width * 0.8, params.constraints.max_width);
                path.width = std::max(path.width, params.constraints.min_width);
                
                path.flow_rate = calculate_flow_rate(path.width, params.constraints.nozzle_diameter);
                path.needs_slower_speed = true;
                path.print_quality_score = 0.9; // High quality expectation for thin walls
                
                thin_wall_paths.push_back(path);
            }
        }
    }
    
    return thin_wall_paths;
}

std::vector<WidthPath> SmartWidthDistributor::apply_arachne_algorithm(
    const std::vector<geometry::Point2D>& skeleton,
    const WidthConstraints& constraints) {
    
    std::vector<WidthPath> arachne_paths;
    
    if (skeleton.size() < 2) return arachne_paths;
    
    // Create bead nodes along skeleton
    std::vector<std::shared_ptr<BeadNode>> bead_nodes;
    
    for (size_t i = 0; i < skeleton.size(); ++i) {
        auto node = std::make_shared<BeadNode>();
        node->position = skeleton[i];
        node->is_endpoint = (i == 0 || i == skeleton.size() - 1);
        
        // Calculate optimal width at this position
        // For now, use a simplified calculation - in full Arachne this would be more complex
        node->width = constraints.nominal_width;
        node->distance_to_edge = constraints.nominal_width * 0.5;
        
        bead_nodes.push_back(node);
    }
    
    // Connect adjacent nodes
    for (size_t i = 0; i < bead_nodes.size() - 1; ++i) {
        bead_nodes[i]->connections.push_back(bead_nodes[i + 1]);
        bead_nodes[i + 1]->connections.push_back(bead_nodes[i]);
    }
    
    // Generate paths from bead network
    for (size_t i = 0; i < bead_nodes.size() - 1; ++i) {
        WidthPath path;
        path.start = bead_nodes[i]->position;
        path.end = bead_nodes[i + 1]->position;
        path.width = (bead_nodes[i]->width + bead_nodes[i + 1]->width) * 0.5;
        path.flow_rate = calculate_flow_rate(path.width, constraints.nozzle_diameter);
        path.is_perimeter = true;
        
        arachne_paths.push_back(path);
    }
    
    return arachne_paths;
}

std::vector<WidthPath> SmartWidthDistributor::generate_gap_fill_paths(
    const geometry::Polygons& contours,
    const std::vector<WidthPath>& existing_paths,
    const WidthDistributionParams& params) {
    
    std::vector<WidthPath> gap_paths;
    
    // Detect gaps that need filling
    auto gaps = detect_gaps(contours, existing_paths, params.constraints.gap_fill_threshold);
    
    // Generate fill paths for each gap
    for (const auto& gap : gaps) {
        auto fill_paths = fill_detected_gaps({gap}, params.constraints);
        gap_paths.insert(gap_paths.end(), fill_paths.begin(), fill_paths.end());
    }
    
    return gap_paths;
}

std::vector<WidthPath> SmartWidthDistributor::smooth_width_transitions(
    const std::vector<WidthPath>& paths,
    double transition_length) {
    
    std::vector<WidthPath> smoothed_paths = paths;
    
    // Simple width smoothing - look for abrupt width changes and create transitions
    for (size_t i = 0; i < smoothed_paths.size() - 1; ++i) {
        WidthPath& current = smoothed_paths[i];
        WidthPath& next = smoothed_paths[i + 1];
        
        // Check if there's a significant width change
        double width_diff = std::abs(current.width - next.width);
        if (width_diff > 0.05) { // 0.05mm threshold for smoothing
            
            // Calculate transition distance
            double path_length = current.start.distance_to(current.end);
            double transition_ratio = std::min(1.0, transition_length / path_length);
            
            // Create smooth transition over the specified length
            if (transition_ratio < 1.0) {
                double start_width = current.width;
                double end_width = next.width;
                double width_range = end_width - start_width;
                
                // Apply smooth transition (simple linear for now)
                current.width = start_width + width_range * transition_ratio * 0.5;
                next.width = start_width + width_range * (0.5 + transition_ratio * 0.5);
                
                // Update flow rates
                current.flow_rate = calculate_flow_rate(current.width, 0.40);
                next.flow_rate = calculate_flow_rate(next.width, 0.40);
            }
        }
    }
    
    return smoothed_paths;
}

std::vector<geometry::Point2D> SmartWidthDistributor::compute_medial_axis(
    const geometry::Polygons& contours,
    double resolution) {
    
    std::vector<geometry::Point2D> skeleton;
    
    if (contours.empty()) return skeleton;
    
    // Simplified medial axis computation - in production would use Voronoi diagram
    // For now, sample points along contours and find interior points
    
    for (const auto& contour : contours) {
        for (size_t i = 0; i < contour.size(); i += 3) { // Sample every 3rd point
            geometry::Point2D point = contour[i];
            
            // Check if point is sufficiently interior
            double min_distance = std::numeric_limits<double>::max();
            for (const auto& edge_contour : contours) {
                for (size_t j = 0; j < edge_contour.size(); ++j) {
                    size_t next = (j + 1) % edge_contour.size();
                    // Distance to line segment calculation would go here
                    double dist = point.distance_to(edge_contour[j]);
                    min_distance = std::min(min_distance, dist);
                }
            }
            
            // If point is interior enough, add to skeleton
            if (min_distance > resolution) {
                skeleton.push_back(point);
            }
        }
    }
    
    return skeleton;
}

double SmartWidthDistributor::calculate_optimal_width(
    const geometry::Point2D& position,
    const geometry::Polygons& boundaries,
    const WidthConstraints& constraints) {
    
    // Calculate local available width
    double local_width = calculate_local_width(position, boundaries);
    
    // Apply constraints and optimization
    double optimal_width = constraints.nominal_width;
    
    if (local_width < constraints.thin_wall_threshold) {
        // Thin wall - reduce width for better fit
        optimal_width = std::min(local_width * 0.8, constraints.nominal_width);
    } else if (local_width > constraints.nominal_width * 2.0) {
        // Wide area - can use slightly larger width for speed
        optimal_width = std::min(local_width * 0.6, constraints.max_width);
    }
    
    // Ensure within printable range
    optimal_width = std::max(constraints.min_width, 
                            std::min(constraints.max_width, optimal_width));
    
    return optimal_width;
}

bool SmartWidthDistributor::is_thin_wall_region(
    const geometry::Point2D& position,
    const geometry::Polygons& boundaries,
    double threshold) {
    
    double local_width = calculate_local_width(position, boundaries);
    return local_width < threshold;
}

double SmartWidthDistributor::calculate_local_width(
    const geometry::Point2D& position,
    const geometry::Polygons& boundaries) {
    
    double min_distance = std::numeric_limits<double>::max();
    
    // Find minimum distance to any boundary edge
    for (const auto& boundary : boundaries) {
        for (size_t i = 0; i < boundary.size(); ++i) {
            size_t next = (i + 1) % boundary.size();
            
            // Distance from point to line segment
            geometry::Point2D v1 = boundary[i];
            geometry::Point2D v2 = boundary[next];
            
            double line_length = v1.distance_to(v2);
            if (line_length < 1e-6) {
                min_distance = std::min(min_distance, position.distance_to(v1));
                continue;
            }
            
            // Project point onto line segment
            double t = ((position.x - v1.x) * (v2.x - v1.x) + (position.y - v1.y) * (v2.y - v1.y)) / 
                      (line_length * line_length);
            t = std::max(0.0, std::min(1.0, t));
            
            geometry::Point2D projection(v1.x + t * (v2.x - v1.x), v1.y + t * (v2.y - v1.y));
            double distance = position.distance_to(projection);
            
            min_distance = std::min(min_distance, distance);
        }
    }
    
    // Local width is approximately 2x distance to nearest edge
    return min_distance * 2.0;
}

geometry::Polygons SmartWidthDistributor::detect_gaps(
    const geometry::Polygons& boundaries,
    const std::vector<WidthPath>& existing_paths,
    double gap_threshold) {
    
    geometry::Polygons gaps;
    
    // Simplified gap detection - in production would use more sophisticated analysis
    // For now, identify small enclosed regions that aren't covered by existing paths
    
    for (const auto& boundary : boundaries) {
        if (boundary.size() < 3) continue;
        
        // Calculate area of this boundary
        double area = 0.0;
        for (size_t i = 0; i < boundary.size(); ++i) {
            size_t next = (i + 1) % boundary.size();
            area += boundary[i].x * boundary[next].y - boundary[next].x * boundary[i].y;
        }
        area = std::abs(area) * 0.5;
        
        // If area is small, it might be a gap
        double area_threshold = gap_threshold * gap_threshold; // Convert length to area threshold
        if (area < area_threshold) {
            // Check if any existing paths cover this region
            bool covered = false;
            geometry::Point2D center(0, 0);
            for (const auto& point : boundary) {
                center.x += point.x;
                center.y += point.y;
            }
            center.x /= boundary.size();
            center.y /= boundary.size();
            
            for (const auto& path : existing_paths) {
                double dist_to_start = center.distance_to(path.start);
                double dist_to_end = center.distance_to(path.end);
                if (dist_to_start < path.width || dist_to_end < path.width) {
                    covered = true;
                    break;
                }
            }
            
            if (!covered) {
                gaps.push_back(boundary);
            }
        }
    }
    
    return gaps;
}

std::vector<WidthPath> SmartWidthDistributor::fill_detected_gaps(
    const geometry::Polygons& gaps,
    const WidthConstraints& constraints) {
    
    std::vector<WidthPath> gap_fill_paths;
    
    for (const auto& gap : gaps) {
        if (gap.size() < 2) continue;
        
        // Create simple gap fill path across the gap
        geometry::Point2D start = gap[0];
        geometry::Point2D end = gap[gap.size() / 2]; // Opposite point
        
        WidthPath fill_path;
        fill_path.start = start;
        fill_path.end = end;
        fill_path.is_gap_fill = true;
        
        // Use minimum width for gap filling
        fill_path.width = constraints.min_width * 1.2; // Slightly larger than minimum
        fill_path.width = std::min(fill_path.width, constraints.max_width);
        
        fill_path.flow_rate = calculate_flow_rate(fill_path.width, constraints.nozzle_diameter);
        fill_path.needs_slower_speed = true; // Gap fill usually needs slower speed
        fill_path.print_quality_score = 0.8; // Good quality for gap fill
        
        gap_fill_paths.push_back(fill_path);
    }
    
    return gap_fill_paths;
}

bool SmartWidthDistributor::validate_path_width(const WidthPath& path, const WidthConstraints& constraints) {
    return path.width >= constraints.min_width && 
           path.width <= constraints.max_width &&
           is_flow_rate_printable(path.flow_rate);
}

WidthPath SmartWidthDistributor::correct_invalid_width(const WidthPath& path, const WidthConstraints& constraints) {
    WidthPath corrected = path;
    
    // Clamp width to valid range
    corrected.width = std::max(constraints.min_width, 
                              std::min(constraints.max_width, corrected.width));
    
    // Recalculate flow rate
    corrected.flow_rate = calculate_flow_rate(corrected.width, constraints.nozzle_diameter);
    
    return corrected;
}

double SmartWidthDistributor::calculate_flow_rate(double line_width, double nozzle_diameter) {
    // Flow rate is proportional to line width for constant layer height
    return line_width / nozzle_diameter;
}

bool SmartWidthDistributor::is_flow_rate_printable(double flow_rate) {
    // Typical printable range is 0.3 to 1.5
    return flow_rate >= 0.30 && flow_rate <= 1.50;
}

double SmartWidthDistributor::calculate_coverage_efficiency(
    const std::vector<WidthPath>& paths,
    const geometry::Polygons& target_area) {
    
    if (paths.empty() || target_area.empty()) return 1.0;
    
    // Simplified coverage calculation
    double total_coverage = 0.0;
    double total_target_area = 0.0;
    
    // Calculate total target area
    for (const auto& polygon : target_area) {
        double area = 0.0;
        for (size_t i = 0; i < polygon.size(); ++i) {
            size_t next = (i + 1) % polygon.size();
            area += polygon[i].x * polygon[next].y - polygon[next].x * polygon[i].y;
        }
        total_target_area += std::abs(area) * 0.5;
    }
    
    // Calculate coverage from paths
    for (const auto& path : paths) {
        double length = path.start.distance_to(path.end);
        total_coverage += length * path.width;
    }
    
    return total_target_area > 0 ? std::min(1.0, total_coverage / total_target_area) : 1.0;
}

double SmartWidthDistributor::calculate_quality_score(
    const std::vector<WidthPath>& paths,
    const WidthDistributionParams& params) {
    
    if (paths.empty()) return 1.0;
    
    double total_score = 0.0;
    double total_length = 0.0;
    
    for (const auto& path : paths) {
        double length = path.start.distance_to(path.end);
        double path_score = 1.0;
        
        // Quality factors
        if (path.is_thin_wall) {
            path_score *= 1.1; // Bonus for handling thin walls
        }
        if (path.is_gap_fill) {
            path_score *= 1.05; // Bonus for gap filling
        }
        if (path.width == params.constraints.nominal_width) {
            path_score *= 0.95; // Slight penalty for not adapting
        }
        
        total_score += path_score * length;
        total_length += length;
    }
    
    return total_length > 0 ? total_score / total_length : 1.0;
}

void SmartWidthDistributor::update_progress(double progress) {
    if (progress_callback_) {
        progress_callback_(progress);
    }
}

// High-level convenience functions
std::vector<WidthPath> optimize_path_widths(
    const std::vector<geometry::Polygon>& paths,
    const geometry::Polygons& boundaries,
    double nozzle_diameter) {
    
    SmartWidthDistributor distributor;
    WidthDistributionParams params;
    params.constraints.nozzle_diameter = nozzle_diameter;
    params.constraints.nominal_width = nozzle_diameter;
    params.constraints.min_width = nozzle_diameter * 0.3;
    params.constraints.max_width = nozzle_diameter * 1.5;
    
    std::vector<WidthPath> optimized_paths;
    
    for (const auto& path : paths) {
        for (size_t i = 0; i < path.size(); ++i) {
            size_t next = (i + 1) % path.size();
            
            WidthPath width_path;
            width_path.start = path[i];
            width_path.end = path[next];
            
            geometry::Point2D midpoint((width_path.start.x + width_path.end.x) * 0.5,
                                     (width_path.start.y + width_path.end.y) * 0.5);
            
            width_path.width = distributor.calculate_optimal_width(midpoint, boundaries, params.constraints);
            width_path.flow_rate = distributor.calculate_flow_rate(width_path.width, nozzle_diameter);
            
            optimized_paths.push_back(width_path);
        }
    }
    
    return optimized_paths;
}

double calculate_material_savings_from_widths(
    const std::vector<WidthPath>& uniform_paths,
    const std::vector<WidthPath>& optimized_paths) {
    
    double uniform_volume = 0.0;
    double optimized_volume = 0.0;
    
    for (const auto& path : uniform_paths) {
        double length = path.start.distance_to(path.end);
        uniform_volume += length * path.width * 0.2; // Assume 0.2mm layer height
    }
    
    for (const auto& path : optimized_paths) {
        double length = path.start.distance_to(path.end);
        optimized_volume += length * path.width * 0.2;
    }
    
    return uniform_volume - optimized_volume;
}

double estimate_quality_improvement_from_widths(
    const std::vector<WidthPath>& uniform_paths,
    const std::vector<WidthPath>& optimized_paths) {
    
    if (uniform_paths.empty()) return 1.0;
    
    double uniform_score = static_cast<double>(uniform_paths.size());
    double optimized_score = 0.0;
    
    for (const auto& path : optimized_paths) {
        double score = 1.0;
        if (path.is_thin_wall) score *= 1.2;
        if (path.is_gap_fill) score *= 1.1;
        optimized_score += score;
    }
    
    return optimized_score / uniform_score;
}

std::vector<std::string> validate_width_distribution(
    const std::vector<WidthPath>& paths,
    const WidthConstraints& constraints) {
    
    std::vector<std::string> errors;
    
    for (size_t i = 0; i < paths.size(); ++i) {
        const auto& path = paths[i];
        
        if (path.width < constraints.min_width) {
            errors.push_back("Path " + std::to_string(i) + ": Width too small (" + 
                            std::to_string(path.width) + "mm < " + std::to_string(constraints.min_width) + "mm)");
        }
        
        if (path.width > constraints.max_width) {
            errors.push_back("Path " + std::to_string(i) + ": Width too large (" + 
                            std::to_string(path.width) + "mm > " + std::to_string(constraints.max_width) + "mm)");
        }
        
        if (path.flow_rate < 0.3 || path.flow_rate > 1.5) {
            errors.push_back("Path " + std::to_string(i) + ": Flow rate out of range (" + 
                            std::to_string(path.flow_rate) + ")");
        }
    }
    
    return errors;
}

} // namespace slicing
} // namespace turbo_snail