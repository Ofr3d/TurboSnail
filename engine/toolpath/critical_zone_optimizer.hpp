/**
 * @file critical_zone_optimizer.hpp
 * @brief Critical zone enhancement for improved adhesion and print quality
 */

#pragma once

#include "../../engine/geometry/geometry_types.hpp"
#include <vector>
#include <map>

namespace turbo_snail {
namespace algorithms {

/**
 * @brief Critical zone parameters
 */
struct CriticalZoneParams {
    double nozzle_diameter = 0.4;
    double critical_length = 3.0;      // Length of critical zone in mm
    double width_multiplier = 1.5;     // Width multiplier for critical zones
    double max_critical_width = 0.8;   // Maximum width for critical extrusion
    bool enable_infill_transitions = true;    // Enhance infill start points
    bool enable_perimeter_corners = true;     // Enhance sharp corners
    bool enable_layer_start = true;           // Enhance layer start points
    double corner_angle_threshold = 60.0;     // Degrees for sharp corner detection
};

/**
 * @brief Critical zone analysis result
 */
struct CriticalZoneResult {
    std::vector<geometry::LineSegment2D> enhanced_segments;
    std::vector<double> enhanced_widths;
    std::vector<bool> is_critical_zone;
    int critical_zones_detected = 0;
    double total_enhanced_length = 0.0;
};

/**
 * @brief Critical zone optimizer for improved adhesion
 */
class CriticalZoneOptimizer {
public:
    /**
     * @brief Analyze and enhance critical zones in layer
     * @param segments Input toolpath segments
     * @param widths Current segment widths
     * @param params Critical zone parameters
     * @return Enhanced toolpath with critical zone improvements
     */
    static CriticalZoneResult enhance_critical_zones(
        const std::vector<geometry::LineSegment2D>& segments,
        const std::vector<double>& widths,
        const CriticalZoneParams& params = CriticalZoneParams{}
    );
    
    /**
     * @brief Detect infill-to-wall transitions
     * @param segments Input segments
     * @param params Critical zone parameters
     * @return Indices of segments that are infill transitions
     */
    static std::vector<size_t> detect_infill_transitions(
        const std::vector<geometry::LineSegment2D>& segments,
        const CriticalZoneParams& params
    );
    
    /**
     * @brief Detect sharp corners that need enhancement
     * @param segments Input segments
     * @param params Critical zone parameters
     * @return Indices of segments that are sharp corners
     */
    static std::vector<size_t> detect_sharp_corners(
        const std::vector<geometry::LineSegment2D>& segments,
        const CriticalZoneParams& params
    );
    
    /**
     * @brief Detect layer start points
     * @param segments Input segments
     * @param params Critical zone parameters
     * @return Indices of segments that are layer starts
     */
    static std::vector<size_t> detect_layer_starts(
        const std::vector<geometry::LineSegment2D>& segments,
        const CriticalZoneParams& params
    );
    
    /**
     * @brief Apply width enhancement to critical zones
     * @param segments Input segments
     * @param widths Current widths
     * @param critical_indices Indices of critical segments
     * @param params Critical zone parameters
     * @return Enhanced widths
     */
    static std::vector<double> apply_width_enhancement(
        const std::vector<geometry::LineSegment2D>& segments,
        const std::vector<double>& widths,
        const std::vector<size_t>& critical_indices,
        const CriticalZoneParams& params
    );

private:
    /**
     * @brief Calculate angle between two segments
     * @param seg1 First segment
     * @param seg2 Second segment
     * @return Angle in degrees
     */
    static double calculate_angle_between_segments(
        const geometry::LineSegment2D& seg1,
        const geometry::LineSegment2D& seg2
    );
    
    /**
     * @brief Check if point is near perimeter-infill boundary
     * @param point Point to check
     * @param segments All segments in layer
     * @param threshold Distance threshold
     * @return True if near boundary
     */
    static bool is_near_boundary(
        const geometry::Point2D& point,
        const std::vector<geometry::LineSegment2D>& segments,
        double threshold
    );
    
    /**
     * @brief Apply gradual width transition over critical length
     * @param segments Input segments
     * @param widths Current widths
     * @param start_index Starting index for transition
     * @param enhanced_width Target enhanced width
     * @param params Critical zone parameters
     * @return Modified widths
     */
    static std::vector<double> apply_gradual_transition(
        const std::vector<geometry::LineSegment2D>& segments,
        const std::vector<double>& widths,
        size_t start_index,
        double enhanced_width,
        const CriticalZoneParams& params
    );
    
    static constexpr double DEGREES_TO_RADIANS = 0.017453292519943295;
    static constexpr double RADIANS_TO_DEGREES = 57.29577951308232;
};

} // namespace algorithms
} // namespace turbo_snail