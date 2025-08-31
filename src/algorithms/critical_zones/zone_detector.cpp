#include "zone_detector.hpp"
#include "../../utils/logging.hpp"
#include "../../utils/performance_timer.hpp"
#include "../../utils/math_utils.hpp"
#include <algorithm>
#include <cmath>
#include <unordered_set>

namespace mako::algorithms {

ZoneDetector::DetectionResult ZoneDetector::detect_critical_zones(
    const geometry::ToolPath& toolpath, const geometry::Layers& layers,
    const geometry::Mesh& original_mesh, double layer_height) {
    
    DetectionResult result;
    
    utils::PerformanceTimer timer;
    timer.start("critical_zone_detection");
    
    utils::Logger::instance().info("Starting critical zone detection on " + 
                                  std::to_string(toolpath.size()) + " path segments across " +
                                  std::to_string(layers.size()) + " layers");
    
    // Step 1: Detect infill-to-wall transitions (highest priority)
    auto infill_zones = detect_infill_transitions(toolpath, layers);
    result.critical_zones.insert(result.critical_zones.end(), infill_zones.begin(), infill_zones.end());
    
    // Step 2: Detect overhang start points
    auto overhang_zones = detect_overhang_start_points(toolpath, original_mesh, 45.0);
    result.critical_zones.insert(result.critical_zones.end(), overhang_zones.begin(), overhang_zones.end());
    
    // Step 3: Detect layer transitions
    auto layer_zones = detect_layer_transitions(layers, layer_height);
    result.critical_zones.insert(result.critical_zones.end(), layer_zones.begin(), layer_zones.end());
    
    // Step 4: Detect corner junctions
    auto corner_zones = detect_corner_junctions(toolpath, 30.0);
    result.critical_zones.insert(result.critical_zones.end(), corner_zones.begin(), corner_zones.end());
    
    // Step 5: Calculate severity scores and enhance zones
    for (auto& zone : result.critical_zones) {
        zone.severity_score = calculate_zone_severity(zone, toolpath, layers);
        zone.recommended_width_multiplier = calculate_optimal_width_multiplier(zone);
        zone.enhancement_length = calculate_enhancement_length(zone.type, zone.severity_score);
        
        // Risk assessments
        zone.adhesion_risk = assess_adhesion_risk(zone.location, layers.empty() ? geometry::Layer(0) : layers[0]);
        zone.strength_risk = assess_structural_risk(zone.location, toolpath);
        
        // Set enhancement parameters based on zone type and severity
        switch (zone.type) {
            case CriticalZoneType::INFILL_TO_WALL_TRANSITION:
                zone.optimal_temperature_boost = zone.severity_score * 5.0; // Up to 5°C
                zone.optimal_speed_reduction = zone.severity_score * 20.0;   // Up to 20% slower
                break;
            case CriticalZoneType::OVERHANG_START_POINT:
                zone.optimal_temperature_boost = zone.severity_score * 3.0;
                zone.optimal_speed_reduction = zone.severity_score * 15.0;
                zone.requires_cooling_delay = zone.severity_score > 0.6;
                break;
            default:
                zone.optimal_temperature_boost = zone.severity_score * 2.0;
                zone.optimal_speed_reduction = zone.severity_score * 10.0;
                break;
        }
    }
    
    // Step 6: Merge nearby zones and prioritize
    result.critical_zones = merge_nearby_zones(result.critical_zones, 1.0);
    prioritize_zones_by_impact(result.critical_zones);
    
    // Step 7: Calculate overall metrics
    result.zones_detected = static_cast<int>(result.critical_zones.size());
    result.high_priority_zones = static_cast<int>(
        std::count_if(result.critical_zones.begin(), result.critical_zones.end(),
                     [](const CriticalZone& zone) { return zone.severity_score > 0.7; }));
    
    // Calculate overall risk and improvement estimates
    if (!result.critical_zones.empty()) {
        double total_severity = 0.0;
        double total_adhesion_risk = 0.0;
        
        for (const auto& zone : result.critical_zones) {
            total_severity += zone.severity_score;
            total_adhesion_risk += zone.adhesion_risk;
        }
        
        result.overall_risk_score = std::min(1.0, total_severity / result.critical_zones.size());
        result.estimated_strength_gain = std::min(30.0, result.high_priority_zones * 5.0); // Up to 30%
        result.adhesion_improvement = std::min(25.0, (total_adhesion_risk / result.critical_zones.size()) * 35.0);
    }
    
    result.detection_time_ms = timer.end("critical_zone_detection");
    result.detection_success = true;
    
    utils::Logger::instance().info("Critical zone detection complete: " + 
                                  std::to_string(result.zones_detected) + " zones detected (" +
                                  std::to_string(result.high_priority_zones) + " high priority), " +
                                  std::to_string(result.estimated_strength_gain) + "% strength gain expected");
    
    return result;
}

std::vector<CriticalZone> ZoneDetector::detect_infill_transitions(
    const geometry::ToolPath& toolpath, const geometry::Layers& layers) {
    
    std::vector<CriticalZone> zones;
    
    if (toolpath.empty()) return zones;
    
    // Analyze each path segment for infill-to-wall transitions
    for (size_t i = 0; i < toolpath.size() - 1; ++i) {
        const auto& current_seg = toolpath[i];
        const auto& next_seg = toolpath[i + 1];
        
        // Check if this is an infill-to-wall transition
        if (is_infill_to_wall_transition(current_seg, next_seg)) {
            CriticalZone zone;
            zone.type = CriticalZoneType::INFILL_TO_WALL_TRANSITION;
            zone.location = next_seg.start; // Transition point
            zone.affected_segments.push_back(i + 1);
            
            // Initial severity based on transition characteristics
            double flow_continuity = calculate_material_flow_continuity(zone.location, toolpath, 2.0);
            zone.severity_score = 1.0 - flow_continuity; // Higher discontinuity = higher severity
            
            zones.push_back(zone);
        }
    }
    
    utils::Logger::instance().debug("Detected " + std::to_string(zones.size()) + " infill transition zones");
    return zones;
}

std::vector<CriticalZone> ZoneDetector::detect_overhang_start_points(
    const geometry::ToolPath& toolpath, const geometry::Mesh& mesh, double overhang_threshold) {
    
    std::vector<CriticalZone> zones;
    
    // Use ray-casting to detect overhang regions
    geometry::RayCaster ray_caster;
    ray_caster.build_from_mesh(mesh);
    
    for (size_t i = 0; i < toolpath.size(); ++i) {
        const auto& segment = toolpath[i];
        
        // Cast ray downward to check for support
        geometry::Point3D ray_origin(segment.start.x, segment.start.y, 10.0); // High Z
        geometry::Point3D ray_direction(0, 0, -1); // Downward
        geometry::Ray ray(ray_origin, ray_direction);
        
        auto intersection = ray_caster.cast_ray(ray);
        
        if (!intersection.hit || intersection.distance > 5.0) { // No support within 5mm
            CriticalZone zone;
            zone.type = CriticalZoneType::OVERHANG_START_POINT;
            zone.location = segment.start;
            zone.affected_segments.push_back(i);
            zone.severity_score = std::min(1.0, intersection.distance / 5.0); // Farther = more severe
            
            zones.push_back(zone);
        }
    }
    
    utils::Logger::instance().debug("Detected " + std::to_string(zones.size()) + " overhang start zones");
    return zones;
}

std::vector<CriticalZone> ZoneDetector::detect_layer_transitions(
    const geometry::Layers& layers, double layer_height) {
    
    std::vector<CriticalZone> zones;
    
    for (size_t layer_idx = 1; layer_idx < layers.size(); ++layer_idx) {
        const auto& current_layer = layers[layer_idx];
        const auto& previous_layer = layers[layer_idx - 1];
        
        // Find areas where new layer starts without good adhesion to previous layer
        for (const auto& perimeter : current_layer.outer_perimeters) {
            if (perimeter.empty()) continue;
            
            // Check first point of each perimeter
            geometry::Point2D start_point = perimeter[0];
            
            // Check if there's good support from previous layer
            double support_coverage = 0.0;
            for (const auto& prev_perimeter : previous_layer.outer_perimeters) {
                for (const auto& prev_point : prev_perimeter) {
                    if (start_point.distance_to(prev_point) < 0.5) { // Within 0.5mm
                        support_coverage += 0.1;
                    }
                }
            }
            
            if (support_coverage < 0.3) { // Less than 30% support
                CriticalZone zone;
                zone.type = CriticalZoneType::LAYER_TRANSITION;
                zone.location = start_point;
                zone.severity_score = 1.0 - support_coverage;
                
                zones.push_back(zone);
            }
        }
    }
    
    utils::Logger::instance().debug("Detected " + std::to_string(zones.size()) + " layer transition zones");
    return zones;
}

std::vector<CriticalZone> ZoneDetector::detect_corner_junctions(
    const geometry::ToolPath& toolpath, double angle_threshold) {
    
    std::vector<CriticalZone> zones;
    
    for (size_t i = 1; i < toolpath.size() - 1; ++i) {
        const auto& prev_seg = toolpath[i - 1];
        const auto& current_seg = toolpath[i];
        const auto& next_seg = toolpath[i + 1];
        
        // Calculate angle between segments
        geometry::Point2D vec1(current_seg.start.x - prev_seg.end.x,
                              current_seg.start.y - prev_seg.end.y);
        geometry::Point2D vec2(next_seg.start.x - current_seg.end.x,
                              next_seg.start.y - current_seg.end.y);
        
        double dot_product = vec1.x * vec2.x + vec1.y * vec2.y;
        double mag1 = std::sqrt(vec1.x * vec1.x + vec1.y * vec1.y);
        double mag2 = std::sqrt(vec2.x * vec2.x + vec2.y * vec2.y);
        
        if (mag1 > 0 && mag2 > 0) {
            double angle = std::acos(std::max(-1.0, std::min(1.0, dot_product / (mag1 * mag2))));
            double angle_degrees = angle * 180.0 / utils::MathUtils::PI;
            
            if (angle_degrees < angle_threshold) { // Sharp corner
                CriticalZone zone;
                zone.type = CriticalZoneType::CORNER_JUNCTION;
                zone.location = current_seg.end;
                zone.affected_segments.push_back(i);
                zone.severity_score = 1.0 - (angle_degrees / angle_threshold);
                
                zones.push_back(zone);
            }
        }
    }
    
    utils::Logger::instance().debug("Detected " + std::to_string(zones.size()) + " corner junction zones");
    return zones;
}

// Helper function implementations
bool ZoneDetector::is_infill_to_wall_transition(const geometry::PathSegment& segment,
                                               const geometry::PathSegment& next_segment) {
    // Simplified detection - in practice would analyze segment properties more thoroughly
    // Look for changes in line width or speed that indicate infill-to-perimeter transition
    
    double width_change = std::abs(segment.width - next_segment.width);
    double speed_change = std::abs(segment.speed - next_segment.speed);
    
    // Significant changes in width or speed indicate transition
    return (width_change > 0.1 || speed_change > 5.0);
}

double ZoneDetector::calculate_material_flow_continuity(const geometry::Point2D& location,
                                                      const geometry::ToolPath& toolpath,
                                                      double search_radius) {
    double continuity_score = 0.0;
    int nearby_segments = 0;
    
    for (const auto& segment : toolpath) {
        double dist_start = location.distance_to(segment.start);
        double dist_end = location.distance_to(segment.end);
        double min_distance = std::min(dist_start, dist_end);
        
        if (min_distance <= search_radius) {
            nearby_segments++;
            // Higher continuity for closer segments with similar properties
            continuity_score += (search_radius - min_distance) / search_radius;
        }
    }
    
    return nearby_segments > 0 ? continuity_score / nearby_segments : 0.0;
}

double ZoneDetector::calculate_zone_severity(const CriticalZone& zone,
                                           const geometry::ToolPath& toolpath,
                                           const geometry::Layers& layers) {
    double base_severity = zone.severity_score;
    
    // Adjust based on local geometry complexity
    double complexity = analyze_local_geometry_complexity(zone.location, toolpath, 3.0);
    
    // More complex areas are more prone to issues
    double adjusted_severity = base_severity + (complexity * 0.3);
    
    return std::min(1.0, adjusted_severity);
}

double ZoneDetector::assess_adhesion_risk(const geometry::Point2D& location,
                                        const geometry::Layers& current_layer,
                                        const geometry::Layers* previous_layer) {
    // Simplified adhesion risk assessment
    // In practice would consider temperature history, cooling, etc.
    
    double risk = 0.2; // Base risk
    
    // Higher risk if no previous layer support
    if (previous_layer == nullptr) {
        risk += 0.3;
    }
    
    return std::min(1.0, risk);
}

double ZoneDetector::assess_structural_risk(const geometry::Point2D& location,
                                          const geometry::ToolPath& toolpath,
                                          double search_radius) {
    // Count nearby segments for structural support assessment
    int support_segments = 0;
    
    for (const auto& segment : toolpath) {
        if (location.distance_to(segment.start) <= search_radius ||
            location.distance_to(segment.end) <= search_radius) {
            support_segments++;
        }
    }
    
    // More surrounding material = lower structural risk
    double risk = std::max(0.0, 1.0 - (support_segments * 0.1));
    return risk;
}

double ZoneDetector::analyze_local_geometry_complexity(const geometry::Point2D& location,
                                                     const geometry::ToolPath& toolpath,
                                                     double analysis_radius) {
    std::vector<double> angles;
    
    // Analyze angles in nearby segments
    for (size_t i = 0; i < toolpath.size(); ++i) {
        const auto& segment = toolpath[i];
        
        if (location.distance_to(segment.start) <= analysis_radius) {
            // Calculate segment angle
            double dx = segment.end.x - segment.start.x;
            double dy = segment.end.y - segment.start.y;
            double angle = std::atan2(dy, dx);
            angles.push_back(angle);
        }
    }
    
    if (angles.size() < 2) return 0.0;
    
    // Calculate angle variation as complexity measure
    double angle_variance = 0.0;
    for (size_t i = 1; i < angles.size(); ++i) {
        double angle_diff = std::abs(angles[i] - angles[i-1]);
        angle_variance += angle_diff;
    }
    
    return std::min(1.0, angle_variance / angles.size());
}

double ZoneDetector::calculate_optimal_width_multiplier(const CriticalZone& zone, double base_width) {
    // Calculate optimal width multiplier based on zone type and severity
    double base_multiplier = 1.0;
    
    switch (zone.type) {
        case CriticalZoneType::INFILL_TO_WALL_TRANSITION:
            base_multiplier = 1.5; // 50% wider for critical transitions
            break;
        case CriticalZoneType::OVERHANG_START_POINT:
            base_multiplier = 1.3;
            break;
        case CriticalZoneType::CORNER_JUNCTION:
            base_multiplier = 1.4;
            break;
        default:
            base_multiplier = 1.2;
            break;
    }
    
    // Adjust based on severity
    double severity_adjustment = zone.severity_score * 0.5; // Up to 50% additional width
    return std::min(2.0, base_multiplier + severity_adjustment);
}

double ZoneDetector::calculate_enhancement_length(CriticalZoneType type, double severity_score) {
    double base_length = 2.0; // Base 2mm enhancement
    
    switch (type) {
        case CriticalZoneType::INFILL_TO_WALL_TRANSITION:
            base_length = 3.0; // Longer enhancement for critical transitions
            break;
        case CriticalZoneType::OVERHANG_START_POINT:
            base_length = 2.5;
            break;
        default:
            base_length = 2.0;
            break;
    }
    
    return base_length * (1.0 + severity_score); // Up to 2x length for severe zones
}

std::vector<CriticalZone> ZoneDetector::merge_nearby_zones(const std::vector<CriticalZone>& zones,
                                                         double merge_distance) {
    std::vector<CriticalZone> merged;
    std::vector<bool> merged_flags(zones.size(), false);
    
    for (size_t i = 0; i < zones.size(); ++i) {
        if (merged_flags[i]) continue;
        
        CriticalZone combined_zone = zones[i];
        merged_flags[i] = true;
        
        // Find nearby zones to merge
        for (size_t j = i + 1; j < zones.size(); ++j) {
            if (merged_flags[j]) continue;
            
            if (zones[i].location.distance_to(zones[j].location) <= merge_distance &&
                zones[i].type == zones[j].type) {
                
                // Merge zones - take higher severity and combine segments
                combined_zone.severity_score = std::max(combined_zone.severity_score, zones[j].severity_score);
                combined_zone.affected_segments.insert(combined_zone.affected_segments.end(),
                                                     zones[j].affected_segments.begin(),
                                                     zones[j].affected_segments.end());
                merged_flags[j] = true;
            }
        }
        
        merged.push_back(combined_zone);
    }
    
    return merged;
}

void ZoneDetector::prioritize_zones_by_impact(std::vector<CriticalZone>& zones) {
    // Sort zones by impact priority (severity * type importance)
    std::sort(zones.begin(), zones.end(), [](const CriticalZone& a, const CriticalZone& b) {
        double impact_a = a.severity_score;
        double impact_b = b.severity_score;
        
        // Boost priority for critical types
        if (a.type == CriticalZoneType::INFILL_TO_WALL_TRANSITION) impact_a += 0.3;
        if (b.type == CriticalZoneType::INFILL_TO_WALL_TRANSITION) impact_b += 0.3;
        
        return impact_a > impact_b;
    });
}

} // namespace mako::algorithms