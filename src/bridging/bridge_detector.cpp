#include "bridge_detector.hpp"
#include <algorithm>
#include <cmath>
#include <numeric>

namespace mako {
namespace bridging {

BridgeDetector::BridgeDetector(const mako::parameters::BridgingParameters& params)
    : params_(params) {
}

BridgeLayer BridgeDetector::detectBridges(
    int layer_index,
    const std::vector<mako::geometry::Polygon>& current_layer_contours,
    const std::vector<mako::geometry::Polygon>& previous_layer_contours,
    double layer_height
) {
    BridgeLayer bridge_layer;
    bridge_layer.layer_index = layer_index;
    bridge_layer.total_bridge_area = 0.0;
    bridge_layer.max_bridge_length = 0.0;
    
    // Check each contour in current layer for bridging regions
    for (const auto& current_contour : current_layer_contours) {
        if (requiresBridging(current_contour, previous_layer_contours)) {
            // Find anchor points where this contour is supported
            auto anchor_points = findAnchorPoints(current_contour, previous_layer_contours);
            
            if (anchor_points.size() >= 2) {
                // Create bridge span between furthest anchor points
                BridgeSpan bridge;
                bridge.start_point = anchor_points[0];
                bridge.end_point = anchor_points[anchor_points.size() - 1];
                bridge.length = calculateSpanLength(bridge.start_point, bridge.end_point);
                
                // Only consider bridges above minimum threshold
                if (bridge.length >= params_.bridge_detection_threshold) {
                    bridge.angle = optimizeBridgeDirection(current_contour, anchor_points);
                    bridge.quality_score = calculateBridgeQuality(bridge);
                    bridge.support_points = anchor_points;
                    bridge.has_adequate_support = anchor_points.size() >= 2;
                    bridge.is_critical = bridge.length > 15.0 || bridge.quality_score < 0.3;
                    
                    // Estimate bridge width (simplified)
                    bridge.width = std::sqrt(current_contour.area()) / bridge.length;
                    
                    bridge_layer.bridges.push_back(bridge);
                    bridge_layer.total_bridge_area += bridge.length * bridge.width;
                    bridge_layer.max_bridge_length = std::max(bridge_layer.max_bridge_length, bridge.length);
                }
            }
        }
    }
    
    // Determine cooling and speed requirements
    bridge_layer.requires_special_cooling = bridge_layer.max_bridge_length > 10.0;
    bridge_layer.requires_speed_reduction = bridge_layer.max_bridge_length > 5.0;
    
    // Cache results
    bridge_cache_[layer_index] = bridge_layer;
    
    return bridge_layer;
}

double BridgeDetector::calculateBridgeQuality(const BridgeSpan& bridge) const {
    double quality = 1.0;
    
    // Penalize longer bridges
    if (bridge.length > 10.0) {
        quality *= 0.8;
    }
    if (bridge.length > 20.0) {
        quality *= 0.6;
    }
    
    // Reward good anchor support
    if (bridge.has_adequate_support && bridge.support_points.size() > 2) {
        quality *= 1.2;
    }
    
    // Consider bridge stress
    double stress = calculateBridgeStress(bridge.length, bridge.width);
    if (stress > 30.0) { // MPa - threshold for PLA
        quality *= 0.7;
    }
    
    return std::clamp(quality, 0.0, 1.0);
}

double BridgeDetector::optimizeBridgeDirection(
    const mako::geometry::Polygon& bridge_region,
    const std::vector<mako::geometry::Point>& anchor_points
) const {
    if (params_.bridge_direction_mode == "custom") {
        return params_.custom_bridge_angle;
    }
    
    if (params_.bridge_direction_mode == "shortest") {
        return calculateOptimalBridgeAngle(anchor_points);
    }
    
    // Default to strongest direction (perpendicular to longest edge)
    double longest_edge_angle = 0.0;
    double longest_edge_length = 0.0;
    
    auto& points = bridge_region.points;
    for (size_t i = 0; i < points.size(); ++i) {
        size_t next_i = (i + 1) % points.size();
        double dx = points[next_i].x - points[i].x;
        double dy = points[next_i].y - points[i].y;
        double length = std::sqrt(dx * dx + dy * dy);
        
        if (length > longest_edge_length) {
            longest_edge_length = length;
            longest_edge_angle = std::atan2(dy, dx) * 180.0 / M_PI;
        }
    }
    
    return longest_edge_angle + 90.0; // Perpendicular to longest edge
}

std::vector<mako::geometry::Point> BridgeDetector::generateBridgeToolpath(
    const BridgeSpan& bridge,
    double line_spacing,
    double angle
) const {
    std::vector<mako::geometry::Point> toolpath;
    
    double rad_angle = angle * M_PI / 180.0;
    double dx = std::cos(rad_angle);
    double dy = std::sin(rad_angle);
    
    // Generate parallel lines across the bridge
    int num_lines = static_cast<int>(bridge.width / line_spacing);
    
    for (int i = 0; i < num_lines; ++i) {
        double offset = (i - num_lines / 2.0) * line_spacing;
        
        mako::geometry::Point start = {
            bridge.start_point.x + offset * (-dy),
            bridge.start_point.y + offset * dx
        };
        
        mako::geometry::Point end = {
            bridge.end_point.x + offset * (-dy),
            bridge.end_point.y + offset * dx
        };
        
        toolpath.push_back(start);
        toolpath.push_back(end);
    }
    
    return toolpath;
}

bool BridgeDetector::requiresBridging(
    const mako::geometry::Polygon& current_contour,
    const std::vector<mako::geometry::Polygon>& support_contours,
    double threshold
) const {
    double unsupported_area = calculateUnsupportedArea(current_contour, support_contours);
    double total_area = current_contour.area();
    
    return (unsupported_area / total_area) > threshold;
}

BridgeDetector::CoolingStrategy BridgeDetector::generateCoolingStrategy(const BridgeLayer& bridge_layer) const {
    CoolingStrategy strategy;
    strategy.fan_speed_percentage = params_.bridge_fan_speed;
    strategy.speed_multiplier = 1.0;
    strategy.extra_cooling_layers = 0;
    
    if (bridge_layer.max_bridge_length > 15.0) {
        strategy.fan_speed_percentage = 100;
        strategy.speed_multiplier = 0.7;
        strategy.extra_cooling_layers = 2;
    } else if (bridge_layer.max_bridge_length > 8.0) {
        strategy.speed_multiplier = 0.85;
        strategy.extra_cooling_layers = 1;
    }
    
    return strategy;
}

std::vector<BridgeSpan> BridgeDetector::findCriticalBridges(const BridgeLayer& bridge_layer) const {
    std::vector<BridgeSpan> critical_bridges;
    
    for (const auto& bridge : bridge_layer.bridges) {
        if (bridge.is_critical || bridge.quality_score < 0.4 || bridge.length > 20.0) {
            critical_bridges.push_back(bridge);
        }
    }
    
    return critical_bridges;
}

// Helper method implementations
std::vector<mako::geometry::Point> BridgeDetector::findAnchorPoints(
    const mako::geometry::Polygon& bridge_region,
    const std::vector<mako::geometry::Polygon>& support_contours
) const {
    std::vector<mako::geometry::Point> anchor_points;
    
    // Check each point of the bridge region for support
    for (const auto& point : bridge_region.points) {
        if (isPointWellSupported(point, support_contours)) {
            anchor_points.push_back(point);
        }
    }
    
    return anchor_points;
}

double BridgeDetector::calculateUnsupportedArea(
    const mako::geometry::Polygon& current_contour,
    const std::vector<mako::geometry::Polygon>& support_contours
) const {
    // Simplified calculation - in real implementation would use proper polygon intersection
    double total_area = current_contour.area();
    double supported_area = 0.0;
    
    for (const auto& support : support_contours) {
        // Approximate intersection area
        supported_area += std::min(total_area * 0.1, support.area() * 0.1);
    }
    
    return std::max(0.0, total_area - supported_area);
}

double BridgeDetector::calculateOptimalBridgeAngle(
    const std::vector<mako::geometry::Point>& anchor_points
) const {
    if (anchor_points.size() < 2) return 0.0;
    
    // Find the two furthest anchor points
    double max_distance = 0.0;
    mako::geometry::Point best_start, best_end;
    
    for (size_t i = 0; i < anchor_points.size(); ++i) {
        for (size_t j = i + 1; j < anchor_points.size(); ++j) {
            double distance = calculateSpanLength(anchor_points[i], anchor_points[j]);
            if (distance > max_distance) {
                max_distance = distance;
                best_start = anchor_points[i];
                best_end = anchor_points[j];
            }
        }
    }
    
    // Calculate angle between best anchor points
    double dx = best_end.x - best_start.x;
    double dy = best_end.y - best_start.y;
    return std::atan2(dy, dx) * 180.0 / M_PI;
}

bool BridgeDetector::isPointWellSupported(
    const mako::geometry::Point& point,
    const std::vector<mako::geometry::Polygon>& support_contours,
    double min_support_distance
) const {
    for (const auto& support : support_contours) {
        if (support.contains(point)) {
            return true;
        }
        
        // Check if point is within support distance
        for (const auto& support_point : support.points) {
            double distance = calculateSpanLength(point, support_point);
            if (distance <= min_support_distance) {
                return true;
            }
        }
    }
    
    return false;
}

double BridgeDetector::calculateSpanLength(
    const mako::geometry::Point& start,
    const mako::geometry::Point& end
) const {
    double dx = end.x - start.x;
    double dy = end.y - start.y;
    return std::sqrt(dx * dx + dy * dy);
}

double BridgeDetector::calculateBridgeStress(
    double length,
    double width,
    double material_strength
) const {
    // Simplified beam stress calculation (σ = M*c/I)
    // For rectangular beam: I = b*h³/12, M = w*L²/8
    double thickness = 0.2; // mm - typical layer height
    double load = 0.1; // N/mm - distributed load
    
    double moment = load * length * length / 8.0;
    double section_modulus = width * thickness * thickness / 6.0;
    
    return moment / section_modulus; // MPa
}

} // namespace bridging
} // namespace mako