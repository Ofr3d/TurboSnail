/**
 * @file adaptive_infill.cpp
 * @brief Implementation of adaptive infill system for part strengthening
 */

#include "adaptive_infill.hpp"
#include <algorithm>
#include <cmath>
#include <chrono>
#include <queue>

namespace turbo_snail {
namespace slicing {

AdaptiveInfillGenerator::AdaptiveInfillGenerator() {
    stats_ = AnalysisStats{};
}

AdaptiveInfillGenerator::~AdaptiveInfillGenerator() {
    // Cleanup
}

AdaptiveInfillLayer AdaptiveInfillGenerator::generate_adaptive_infill(
    const geometry::Polygons& layer_contours,
    const std::vector<geometry::Polygon>& perimeter_paths,
    double z_height,
    int layer_index,
    const AdaptiveInfillParams& params) {
    
    auto start_time = std::chrono::high_resolution_clock::now();
    
    AdaptiveInfillLayer result;
    result.average_wall_thickness = 0.0;
    
    if (layer_contours.empty()) {
        return result;
    }
    
    update_progress(0.0);
    
    // Step 1: Geometric stress analysis
    auto geometric_zones = analyze_geometric_stress(layer_contours, params);
    update_progress(0.3);
    
    // Step 2: Calculate wall thickness map for detailed analysis
    auto thickness_map = calculate_thickness_map(layer_contours, params.analysis_resolution);
    update_progress(0.5);
    
    // Step 3: Detect load paths through geometry
    auto load_path_zones = detect_load_paths(layer_contours, thickness_map, params);
    update_progress(0.7);
    
    // Step 4: Combine all zones and optimize
    std::vector<CriticalZone> all_zones = geometric_zones;
    all_zones.insert(all_zones.end(), load_path_zones.begin(), load_path_zones.end());
    
    // Merge overlapping zones
    merge_overlapping_zones(all_zones);
    
    // Optimize infill patterns for each zone
    optimize_infill_patterns(all_zones, params);
    update_progress(0.9);
    
    // Step 5: Classify zones by density for output
    result.stress_zones = all_zones;
    
    for (const auto& zone : all_zones) {
        if (zone.infill_density >= 0.6) {
            result.high_density_regions.push_back(zone.area);
        } else if (zone.infill_density >= 0.3) {
            result.medium_density_regions.push_back(zone.area);
        } else if (zone.infill_density >= 0.15) {
            result.low_density_regions.push_back(zone.area);
        } else {
            result.minimal_regions.push_back(zone.area);
        }
    }
    
    // Calculate statistics
    result.critical_zones_count = static_cast<int>(all_zones.size());
    
    // Calculate average thickness from thickness map
    double total_thickness = 0.0;
    int thickness_samples = 0;
    for (const auto& entry : thickness_map) {
        total_thickness += entry.second;
        thickness_samples++;
    }
    if (thickness_samples > 0) {
        result.average_wall_thickness = total_thickness / thickness_samples;
    }
    
    // Material optimization calculations
    double uniform_material = 0.0;
    double adaptive_material = 0.0;
    for (const auto& zone : all_zones) {
        double zone_area = 0.0;
        // Calculate polygon area using shoelace formula
        for (size_t i = 0; i < zone.area.size(); ++i) {
            size_t next = (i + 1) % zone.area.size();
            zone_area += zone.area[i].x * zone.area[next].y - zone.area[next].x * zone.area[i].y;
        }
        zone_area = std::abs(zone_area) * 0.5;
        
        uniform_material += zone_area * params.standard_infill_density;
        adaptive_material += zone_area * zone.infill_density;
    }
    
    result.material_saved = uniform_material - adaptive_material;
    result.strength_improvement = adaptive_material / uniform_material; // Simplified metric
    
    auto end_time = std::chrono::high_resolution_clock::now();
    stats_.total_analysis_time = std::chrono::duration<double>(end_time - start_time).count();
    stats_.zones_analyzed = static_cast<int>(all_zones.size());
    stats_.average_thickness = result.average_wall_thickness;
    
    update_progress(1.0);
    
    return result;
}

std::vector<CriticalZone> AdaptiveInfillGenerator::analyze_geometric_stress(
    const geometry::Polygons& contours,
    const AdaptiveInfillParams& params) {
    
    std::vector<CriticalZone> zones;
    
    for (const auto& contour : contours) {
        if (contour.size() < 3) continue;
        
        // Analyze each segment of the contour for stress characteristics
        for (size_t i = 0; i < contour.size(); ++i) {
            geometry::Point2D current = contour[i];
            
            // Calculate local properties
            double thickness = calculate_local_thickness(current, contours);
            double curvature = calculate_curvature(contour, i);
            double edge_distance = distance_to_edge(current, contours);
            
            // Classify stress level based on geometric properties
            StressLevel stress = classify_stress_level(thickness, curvature, edge_distance, params);
            
            // Create zone if stress level warrants it
            if (stress >= StressLevel::MEDIUM) {
                CriticalZone zone;
                zone.wall_thickness = thickness;
                zone.stress_level = stress;
                zone.is_thin_section = thickness < params.thin_wall_threshold;
                zone.is_load_bearing = thickness > params.thick_section_threshold;
                
                // Convert stress level to infill density
                switch (stress) {
                    case StressLevel::MAXIMUM:
                        zone.infill_density = params.max_infill_density;
                        zone.optimal_pattern = StrengthPattern::SOLID;
                        break;
                    case StressLevel::HIGH:
                        zone.infill_density = 0.7;
                        zone.optimal_pattern = StrengthPattern::GYROID;
                        break;
                    case StressLevel::MEDIUM:
                        zone.infill_density = 0.4;
                        zone.optimal_pattern = StrengthPattern::HONEYCOMB;
                        break;
                    default:
                        zone.infill_density = params.standard_infill_density;
                        zone.optimal_pattern = StrengthPattern::SPARSE_GRID;
                }
                
                // Create a small polygon around this point for the zone
                double zone_radius = std::max(2.0, thickness * 0.5);
                geometry::Polygon zone_poly;
                int circle_segments = 8;
                for (int j = 0; j < circle_segments; ++j) {
                    double angle = 2.0 * M_PI * j / circle_segments;
                    geometry::Point2D zone_point(
                        current.x + zone_radius * std::cos(angle),
                        current.y + zone_radius * std::sin(angle)
                    );
                    zone_poly.push_back(zone_point);
                }
                zone.area = zone_poly;
                
                // Calculate failure risk score
                zone.failure_risk_score = (1.0 - thickness / params.thick_section_threshold) * 
                                         (curvature / (M_PI * 0.5)); // Normalize curvature
                zone.failure_risk_score = std::max(0.0, std::min(1.0, zone.failure_risk_score));
                
                zones.push_back(zone);
            }
        }
    }
    
    return zones;
}

std::unordered_map<std::pair<int, int>, double> AdaptiveInfillGenerator::calculate_thickness_map(
    const geometry::Polygons& contours,
    double resolution) {
    
    std::unordered_map<std::pair<int, int>, double, PairHash> thickness_map;
    
    if (contours.empty()) return thickness_map;
    
    // Find bounding box of all contours
    double min_x = std::numeric_limits<double>::max();
    double max_x = std::numeric_limits<double>::lowest();
    double min_y = std::numeric_limits<double>::max();
    double max_y = std::numeric_limits<double>::lowest();
    
    for (const auto& contour : contours) {
        for (const auto& point : contour) {
            min_x = std::min(min_x, point.x);
            max_x = std::max(max_x, point.x);
            min_y = std::min(min_y, point.y);
            max_y = std::max(max_y, point.y);
        }
    }
    
    // Sample thickness at grid points
    for (double x = min_x; x <= max_x; x += resolution) {
        for (double y = min_y; y <= max_y; y += resolution) {
            geometry::Point2D sample_point(x, y);
            
            // Check if point is inside any contour (simplified point-in-polygon test)
            bool inside = false;
            for (const auto& contour : contours) {
                if (contour.size() < 3) continue;
                
                // Ray casting algorithm
                int intersections = 0;
                for (size_t i = 0; i < contour.size(); ++i) {
                    size_t next = (i + 1) % contour.size();
                    
                    if ((contour[i].y <= sample_point.y && contour[next].y > sample_point.y) ||
                        (contour[i].y > sample_point.y && contour[next].y <= sample_point.y)) {
                        
                        double intersection_x = contour[i].x + 
                            (sample_point.y - contour[i].y) / (contour[next].y - contour[i].y) * 
                            (contour[next].x - contour[i].x);
                        
                        if (sample_point.x < intersection_x) {
                            intersections++;
                        }
                    }
                }
                
                if (intersections % 2 == 1) {
                    inside = true;
                    break;
                }
            }
            
            if (inside) {
                double thickness = calculate_local_thickness(sample_point, contours);
                int grid_x = static_cast<int>(x / resolution);
                int grid_y = static_cast<int>(y / resolution);
                thickness_map[{grid_x, grid_y}] = thickness;
            }
        }
    }
    
    return thickness_map;
}

std::vector<CriticalZone> AdaptiveInfillGenerator::detect_load_paths(
    const geometry::Polygons& contours,
    const std::unordered_map<std::pair<int, int>, double>& thickness_map,
    const AdaptiveInfillParams& params) {
    
    std::vector<CriticalZone> load_path_zones;
    
    // Find connection points (areas where multiple sections meet)
    for (const auto& thickness_entry : thickness_map) {
        int grid_x = thickness_entry.first.first;
        int grid_y = thickness_entry.first.second;
        double thickness = thickness_entry.second;
        
        // Check if this is a connection point by examining neighbors
        std::vector<double> neighbor_thicknesses;
        for (int dx = -1; dx <= 1; ++dx) {
            for (int dy = -1; dy <= 1; ++dy) {
                if (dx == 0 && dy == 0) continue;
                
                auto neighbor_it = thickness_map.find({grid_x + dx, grid_y + dy});
                if (neighbor_it != thickness_map.end()) {
                    neighbor_thicknesses.push_back(neighbor_it->second);
                }
            }
        }
        
        if (neighbor_thicknesses.empty()) continue;
        
        // Calculate thickness variation
        double avg_thickness = 0.0;
        for (double t : neighbor_thicknesses) {
            avg_thickness += t;
        }
        avg_thickness /= neighbor_thicknesses.size();
        
        double thickness_variation = std::abs(thickness - avg_thickness);
        
        // If thickness varies significantly, this might be a load path
        if (thickness_variation > params.thin_wall_threshold * 0.5) {
            CriticalZone zone;
            zone.wall_thickness = thickness;
            zone.is_connection_point = true;
            zone.is_load_bearing = true;
            zone.stress_level = StressLevel::HIGH;
            zone.infill_density = std::min(params.max_infill_density, 
                                          params.standard_infill_density + params.connection_point_boost);
            zone.optimal_pattern = StrengthPattern::GYROID;
            
            // Create zone area
            double zone_radius = thickness;
            geometry::Polygon zone_poly;
            geometry::Point2D center(grid_x * params.analysis_resolution, 
                                   grid_y * params.analysis_resolution);
            
            int circle_segments = 12;
            for (int i = 0; i < circle_segments; ++i) {
                double angle = 2.0 * M_PI * i / circle_segments;
                geometry::Point2D zone_point(
                    center.x + zone_radius * std::cos(angle),
                    center.y + zone_radius * std::sin(angle)
                );
                zone_poly.push_back(zone_point);
            }
            zone.area = zone_poly;
            
            zone.failure_risk_score = thickness_variation / params.thick_section_threshold;
            zone.strength_requirement = 0.8; // High strength requirement for load paths
            
            load_path_zones.push_back(zone);
        }
    }
    
    return load_path_zones;
}

void AdaptiveInfillGenerator::optimize_infill_patterns(
    std::vector<CriticalZone>& zones,
    const AdaptiveInfillParams& params) {
    
    for (auto& zone : zones) {
        // Select optimal pattern based on stress level and characteristics
        zone.optimal_pattern = select_optimal_pattern(
            zone.stress_level, 
            zone.wall_thickness, 
            zone.load_direction_angle, 
            params
        );
        
        // Adjust density based on quality vs speed balance
        double density_adjustment = (params.quality_priority - 0.5) * 0.2; // ±10% adjustment
        zone.infill_density += density_adjustment;
        zone.infill_density = std::max(params.min_infill_density, 
                                      std::min(params.max_infill_density, zone.infill_density));
    }
}

double AdaptiveInfillGenerator::calculate_local_thickness(
    const geometry::Point2D& point,
    const geometry::Polygons& contours,
    double max_search_radius) {
    
    double min_distance_to_edge = max_search_radius;
    
    // Find minimum distance to any contour edge
    for (const auto& contour : contours) {
        for (size_t i = 0; i < contour.size(); ++i) {
            size_t next = (i + 1) % contour.size();
            
            // Distance from point to line segment
            geometry::Point2D v1 = contour[i];
            geometry::Point2D v2 = contour[next];
            
            double line_length = v1.distance_to(v2);
            if (line_length < 1e-6) {
                // Degenerate line, use point distance
                min_distance_to_edge = std::min(min_distance_to_edge, point.distance_to(v1));
                continue;
            }
            
            // Project point onto line segment
            double t = ((point.x - v1.x) * (v2.x - v1.x) + (point.y - v1.y) * (v2.y - v1.y)) / 
                      (line_length * line_length);
            t = std::max(0.0, std::min(1.0, t)); // Clamp to segment
            
            geometry::Point2D projection(v1.x + t * (v2.x - v1.x), v1.y + t * (v2.y - v1.y));
            double distance = point.distance_to(projection);
            
            min_distance_to_edge = std::min(min_distance_to_edge, distance);
        }
    }
    
    // Wall thickness is approximately 2x distance to nearest edge
    return min_distance_to_edge * 2.0;
}

StressLevel AdaptiveInfillGenerator::classify_stress_level(
    double thickness,
    double curvature,
    double proximity_to_edge,
    const AdaptiveInfillParams& params) {
    
    // Stress increases with:
    // - Thinner sections (stress concentration)
    // - Higher curvature (geometric stress)
    // - Proximity to edges (boundary effects)
    
    double stress_score = 0.0;
    
    // Thickness factor (inverse relationship)
    if (thickness < params.thin_wall_threshold) {
        stress_score += 3.0; // High stress for thin sections
    } else if (thickness < params.thin_wall_threshold * 2.0) {
        stress_score += 1.5; // Medium stress for moderately thin sections
    }
    
    // Curvature factor
    if (curvature > M_PI / 3.0) { // > 60 degrees
        stress_score += 2.0;
    } else if (curvature > M_PI / 6.0) { // > 30 degrees
        stress_score += 1.0;
    }
    
    // Edge proximity factor
    if (proximity_to_edge < thickness * 0.5) {
        stress_score += 1.5; // Close to edge
    }
    
    // Classify based on total stress score
    if (stress_score >= 4.0) {
        return StressLevel::MAXIMUM;
    } else if (stress_score >= 3.0) {
        return StressLevel::HIGH;
    } else if (stress_score >= 2.0) {
        return StressLevel::MEDIUM;
    } else if (stress_score >= 1.0) {
        return StressLevel::LOW;
    } else {
        return StressLevel::MINIMAL;
    }
}

StrengthPattern AdaptiveInfillGenerator::select_optimal_pattern(
    StressLevel stress_level,
    double thickness,
    double load_angle,
    const AdaptiveInfillParams& params) {
    
    switch (stress_level) {
        case StressLevel::MAXIMUM:
            return StrengthPattern::SOLID;
            
        case StressLevel::HIGH:
            // For high stress, use gyroid for best strength/weight
            return StrengthPattern::GYROID;
            
        case StressLevel::MEDIUM:
            // For medium stress, honeycomb provides good balance
            return StrengthPattern::HONEYCOMB;
            
        case StressLevel::LOW:
            // For low stress, consider directional loading
            if (params.use_directional_infill && std::abs(load_angle) > 0.1) {
                return StrengthPattern::CROSS_HATCH;
            } else {
                return StrengthPattern::HONEYCOMB;
            }
            
        case StressLevel::MINIMAL:
        default:
            // For minimal stress, use fastest pattern
            return StrengthPattern::SPARSE_GRID;
    }
}

void AdaptiveInfillGenerator::merge_overlapping_zones(std::vector<CriticalZone>& zones) {
    // Simple zone merging - in production would use more sophisticated algorithm
    for (size_t i = 0; i < zones.size(); ++i) {
        for (size_t j = i + 1; j < zones.size(); ++j) {
            // Check if zones overlap (simplified check using centroids)
            geometry::Point2D center_i(0, 0);
            geometry::Point2D center_j(0, 0);
            
            for (const auto& point : zones[i].area) {
                center_i.x += point.x;
                center_i.y += point.y;
            }
            center_i.x /= zones[i].area.size();
            center_i.y /= zones[i].area.size();
            
            for (const auto& point : zones[j].area) {
                center_j.x += point.x;
                center_j.y += point.y;
            }
            center_j.x /= zones[j].area.size();
            center_j.y /= zones[j].area.size();
            
            double distance = center_i.distance_to(center_j);
            double merge_threshold = (zones[i].wall_thickness + zones[j].wall_thickness) * 0.5;
            
            if (distance < merge_threshold) {
                // Merge zones - take higher stress characteristics
                zones[i].stress_level = std::max(zones[i].stress_level, zones[j].stress_level);
                zones[i].infill_density = std::max(zones[i].infill_density, zones[j].infill_density);
                zones[i].failure_risk_score = std::max(zones[i].failure_risk_score, zones[j].failure_risk_score);
                
                // Remove merged zone
                zones.erase(zones.begin() + j);
                --j; // Adjust index
            }
        }
    }
}

double AdaptiveInfillGenerator::calculate_curvature(const geometry::Polygon& contour, size_t point_index) {
    if (contour.size() < 3) return 0.0;
    
    size_t prev = (point_index + contour.size() - 1) % contour.size();
    size_t next = (point_index + 1) % contour.size();
    
    geometry::Point2D p1 = contour[prev];
    geometry::Point2D p2 = contour[point_index];
    geometry::Point2D p3 = contour[next];
    
    // Calculate vectors
    geometry::Point2D v1(p2.x - p1.x, p2.y - p1.y);
    geometry::Point2D v2(p3.x - p2.x, p3.y - p2.y);
    
    // Calculate angle between vectors
    double dot = v1.x * v2.x + v1.y * v2.y;
    double mag1 = std::sqrt(v1.x * v1.x + v1.y * v1.y);
    double mag2 = std::sqrt(v2.x * v2.x + v2.y * v2.y);
    
    if (mag1 < 1e-6 || mag2 < 1e-6) return 0.0;
    
    double cos_angle = dot / (mag1 * mag2);
    cos_angle = std::max(-1.0, std::min(1.0, cos_angle)); // Clamp
    
    return std::abs(M_PI - std::acos(cos_angle)); // Return curvature magnitude
}

double AdaptiveInfillGenerator::distance_to_edge(const geometry::Point2D& point, const geometry::Polygons& contours) {
    return calculate_local_thickness(point, contours) * 0.5;
}

void AdaptiveInfillGenerator::update_progress(double progress) {
    if (progress_callback_) {
        progress_callback_(progress);
    }
}

// High-level convenience functions
std::vector<CriticalZone> generate_simple_adaptive_infill(
    const geometry::Polygons& contours,
    double base_density) {
    
    AdaptiveInfillGenerator generator;
    AdaptiveInfillParams params;
    params.standard_infill_density = base_density;
    params.min_infill_density = base_density * 0.5;
    params.max_infill_density = base_density * 3.0;
    
    auto result = generator.generate_adaptive_infill(
        contours, std::vector<geometry::Polygon>(), 0.0, 0, params);
    
    return result.stress_zones;
}

double calculate_strength_improvement(
    double uniform_density,
    const std::vector<CriticalZone>& adaptive_zones) {
    
    if (adaptive_zones.empty()) return 1.0;
    
    // Simplified strength calculation - in reality would use FEA
    double total_strength_factor = 0.0;
    double total_area = 0.0;
    
    for (const auto& zone : adaptive_zones) {
        double zone_area = 0.0;
        // Calculate polygon area
        for (size_t i = 0; i < zone.area.size(); ++i) {
            size_t next = (i + 1) % zone.area.size();
            zone_area += zone.area[i].x * zone.area[next].y - zone.area[next].x * zone.area[i].y;
        }
        zone_area = std::abs(zone_area) * 0.5;
        
        // Strength improvement proportional to density increase
        double strength_factor = zone.infill_density / uniform_density;
        total_strength_factor += strength_factor * zone_area;
        total_area += zone_area;
    }
    
    return total_area > 0 ? total_strength_factor / total_area : 1.0;
}

double calculate_material_savings(
    double uniform_density,
    const std::vector<CriticalZone>& adaptive_zones,
    double layer_area) {
    
    double uniform_material = layer_area * uniform_density;
    double adaptive_material = 0.0;
    
    for (const auto& zone : adaptive_zones) {
        double zone_area = 0.0;
        // Calculate polygon area
        for (size_t i = 0; i < zone.area.size(); ++i) {
            size_t next = (i + 1) % zone.area.size();
            zone_area += zone.area[i].x * zone.area[next].y - zone.area[next].x * zone.area[i].y;
        }
        zone_area = std::abs(zone_area) * 0.5;
        
        adaptive_material += zone_area * zone.infill_density;
    }
    
    return uniform_material - adaptive_material;
}

} // namespace slicing
} // namespace turbo_snail