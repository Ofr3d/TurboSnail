#pragma once

#include <vector>
#include <memory>
#include <unordered_map>
#include "../geometry/polygon.hpp"
//#include "../parameters/print_parameters.hpp"

namespace mako {
namespace parameters {
    struct BridgingParameters {
        double bridge_detection_threshold = 2.0; // mm
        double bridge_speed = 30.0;              // mm/s
        double bridge_flow_ratio = 1.0;          // Flow multiplier
        double bridge_fan_speed = 1.0;           // Fan speed multiplier
        bool enable_bridge_detection = true;
    };
}

namespace bridging {

/**
 * @brief Bridge span information
 */
struct BridgeSpan {
    mako::geometry::Point start_point;
    mako::geometry::Point end_point;
    double length;                      // mm - Bridge span length
    double width;                       // mm - Bridge width
    double angle;                       // degrees - Bridge direction angle
    double quality_score;               // 0.0-1.0 - Bridge quality prediction
    bool is_critical;                   // Critical bridge requiring special handling
    
    // Support information
    std::vector<mako::geometry::Point> support_points;
    double overhang_angle;              // degrees - Angle of overhang
    bool has_adequate_support;          // Whether bridge has good anchor points
};

/**
 * @brief Bridge layer analysis
 */
struct BridgeLayer {
    int layer_index;
    std::vector<BridgeSpan> bridges;
    double total_bridge_area;           // mm² - Total bridging area in layer
    double max_bridge_length;           // mm - Longest bridge in layer
    bool requires_special_cooling;      // Whether layer needs extra cooling
    bool requires_speed_reduction;      // Whether to reduce speed
};

/**
 * @brief Advanced bridge detection using geometric analysis
 */
class BridgeDetector {
private:
    mako::parameters::BridgingParameters params_;
    
    // Analysis cache
    std::unordered_map<int, BridgeLayer> bridge_cache_;
    
public:
    explicit BridgeDetector(const mako::parameters::BridgingParameters& params);
    
    /**
     * @brief Detect bridges in a layer by comparing with layers below
     */
    BridgeLayer detectBridges(
        int layer_index,
        const std::vector<mako::geometry::Polygon>& current_layer_contours,
        const std::vector<mako::geometry::Polygon>& previous_layer_contours,
        double layer_height
    );
    
    /**
     * @brief Analyze bridge quality and predict printability
     */
    double calculateBridgeQuality(const BridgeSpan& bridge) const;
    
    /**
     * @brief Optimize bridge printing direction for maximum strength
     */
    double optimizeBridgeDirection(
        const mako::geometry::Polygon& bridge_region,
        const std::vector<mako::geometry::Point>& anchor_points
    ) const;
    
    /**
     * @brief Generate optimal bridge toolpath
     */
    std::vector<mako::geometry::Point> generateBridgeToolpath(
        const BridgeSpan& bridge,
        double line_spacing,
        double angle
    ) const;
    
    /**
     * @brief Check if a region requires bridging
     */
    bool requiresBridging(
        const mako::geometry::Polygon& current_contour,
        const std::vector<mako::geometry::Polygon>& support_contours,
        double threshold = 0.5  // 50% unsupported area threshold
    ) const;
    
    /**
     * @brief Calculate bridge anchor strength
     */
    double calculateAnchorStrength(
        const mako::geometry::Point& anchor_point,
        const std::vector<mako::geometry::Polygon>& support_contours
    ) const;
    
    /**
     * @brief Generate bridge cooling strategy
     */
    struct CoolingStrategy {
        int fan_speed_percentage;
        double speed_multiplier;
        int extra_cooling_layers;
    };
    
    CoolingStrategy generateCoolingStrategy(const BridgeLayer& bridge_layer) const;
    
    /**
     * @brief Detect critical bridges that may fail without intervention
     */
    std::vector<BridgeSpan> findCriticalBridges(const BridgeLayer& bridge_layer) const;
    
private:
    // Helper methods
    std::vector<mako::geometry::Point> findAnchorPoints(
        const mako::geometry::Polygon& bridge_region,
        const std::vector<mako::geometry::Polygon>& support_contours
    ) const;
    
    double calculateUnsupportedArea(
        const mako::geometry::Polygon& current_contour,
        const std::vector<mako::geometry::Polygon>& support_contours
    ) const;
    
    double calculateOptimalBridgeAngle(
        const std::vector<mako::geometry::Point>& anchor_points
    ) const;
    
    bool isPointWellSupported(
        const mako::geometry::Point& point,
        const std::vector<mako::geometry::Polygon>& support_contours,
        double min_support_distance = 2.0
    ) const;
    
    // Geometric analysis helpers
    double calculateSpanLength(
        const mako::geometry::Point& start,
        const mako::geometry::Point& end
    ) const;
    
    double calculateBridgeStress(
        double length,
        double width,
        double material_strength = 50.0  // MPa for PLA
    ) const;
};

} // namespace bridging
} // namespace mako