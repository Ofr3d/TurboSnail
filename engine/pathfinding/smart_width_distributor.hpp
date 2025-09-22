/**
 * @file smart_width_distributor.hpp
 * @brief Smart width distribution for variable-width printing (Arachne-style)
 */

#pragma once

#include "../../engine/geometry/geometry_types.hpp"
#include <vector>
#include <map>

namespace turbo_snail {
namespace algorithms {

/**
 * @brief Width distribution parameters (Phase 2 enhanced)
 */
struct WidthDistributionParams {
    double nozzle_diameter = 0.4;
    double min_width_factor = 0.3;  // Minimum width as fraction of nozzle
    double max_width_factor = 2.5;  // Maximum width as fraction of nozzle
    double transition_length = 2.0;  // Length over which to transition widths
    bool enable_thin_walls = true;
    bool enable_gap_fill = true;
    
    // Phase 2: Advanced features
    bool enable_medial_axis = true;    // Use medial axis for width calculation
    bool enable_visibility_weighting = true;  // Weight errors by visibility
    double max_deviation_angle = 30.0;  // Maximum deviation angle for smoothing
    double physics_constraint_factor = 1.2;  // Physics-based width constraints
    bool adaptive_transition_length = true;  // Adaptive transition based on geometry
};

/**
 * @brief Result of width distribution analysis
 */
struct WidthDistributionResult {
    std::vector<geometry::LineSegment2D> segments;
    std::vector<double> widths;
    std::vector<bool> is_gap_fill;
    double total_length = 0.0;
    double avg_width = 0.0;
    int transitions = 0;
};

/**
 * @brief Smart width distributor for optimal print quality
 */
class SmartWidthDistributor {
public:
    /**
     * @brief Analyze and distribute widths for layer segments
     * @param segments Input segments from layer slicing
     * @param params Distribution parameters
     * @return Optimized width distribution
     */
    static WidthDistributionResult distribute_widths(
        const std::vector<geometry::LineSegment2D>& segments,
        const WidthDistributionParams& params = WidthDistributionParams{}
    );
    
    /**
     * @brief Create variable-width perimeters
     * @param segments Input segments
     * @param widths Width for each segment
     * @return Polygon points for variable-width perimeter
     */
    static std::vector<geometry::Point2D> create_variable_perimeter(
        const std::vector<geometry::LineSegment2D>& segments,
        const std::vector<double>& widths
    );
    
    /**
     * @brief Detect thin wall regions that need special handling
     * @param segments Input segments
     * @param params Distribution parameters
     * @return Indices of segments that are thin walls
     */
    static std::vector<size_t> detect_thin_walls(
        const std::vector<geometry::LineSegment2D>& segments,
        const WidthDistributionParams& params
    );
    
    /**
     * @brief Generate gap fill for narrow regions
     * @param segments Input segments
     * @param params Distribution parameters
     * @return Gap fill segments and widths
     */
    static WidthDistributionResult generate_gap_fill(
        const std::vector<geometry::LineSegment2D>& segments,
        const WidthDistributionParams& params
    );
    
    /**
     * @brief Smooth width transitions along path
     * @param segments Input segments
     * @param widths Initial widths
     * @param params Distribution parameters
     * @return Smoothed widths
     */
    static std::vector<double> smooth_width_transitions(
        const std::vector<geometry::LineSegment2D>& segments,
        const std::vector<double>& widths,
        const WidthDistributionParams& params
    );
    
    // Phase 2: Advanced width distribution methods
    
    /**
     * @brief Calculate medial axis for optimal width distribution
     * @param segments Input segments
     * @param params Distribution parameters
     * @return Medial axis points and associated widths
     */
    static std::vector<std::pair<geometry::Point2D, double>> calculate_medial_axis(
        const std::vector<geometry::LineSegment2D>& segments,
        const WidthDistributionParams& params
    );
    
    /**
     * @brief Apply visibility-weighted error distribution
     * @param segments Input segments
     * @param widths Current widths
     * @param params Distribution parameters
     * @return Error-corrected widths
     */
    static std::vector<double> apply_visibility_weighting(
        const std::vector<geometry::LineSegment2D>& segments,
        const std::vector<double>& widths,
        const WidthDistributionParams& params
    );
    
    /**
     * @brief Helper function for point-to-line distance calculation
     * @param point Point to measure from
     * @param segment Line segment to measure to
     * @return Shortest distance from point to segment
     */
    static double point_to_line_distance(
        const geometry::Point2D& point, 
        const geometry::LineSegment2D& segment
    );
    
    /**
     * @brief Validate physics constraints for printability
     * @param segments Input segments
     * @param widths Proposed widths
     * @param params Distribution parameters
     * @return Physics-validated widths
     */
    static std::vector<double> validate_physics_constraints(
        const std::vector<geometry::LineSegment2D>& segments,
        const std::vector<double>& widths,
        const WidthDistributionParams& params
    );

private:
    /**
     * @brief Calculate segment spacing (distance to neighboring geometry)
     * @param segment Target segment
     * @param all_segments All segments in layer
     * @return Available space around segment
     */
    static double calculate_segment_spacing(
        const geometry::LineSegment2D& segment,
        const std::vector<geometry::LineSegment2D>& all_segments
    );
    
    /**
     * @brief Optimize width for single segment
     * @param segment Input segment
     * @param available_space Available space around segment
     * @param params Distribution parameters
     * @return Optimal width
     */
    static double optimize_segment_width(
        const geometry::LineSegment2D& segment,
        double available_space,
        const WidthDistributionParams& params
    );
    
    /**
     * @brief Create smooth width transition between two points
     * @param start_width Starting width
     * @param end_width Ending width
     * @param transition_length Length over which to transition
     * @param segment_length Length of current segment
     * @return Transition factor [0,1]
     */
    static double calculate_transition_factor(
        double start_width,
        double end_width,
        double transition_length,
        double segment_length
    );
    
    static constexpr double MIN_SEGMENT_LENGTH = 0.01;  // 0.01mm minimum
    static constexpr double MAX_WIDTH_CHANGE_RATE = 0.1;  // 10% per mm
};

} // namespace algorithms
} // namespace turbo_snail