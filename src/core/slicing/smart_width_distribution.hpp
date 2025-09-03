/**
 * @file smart_width_distribution.hpp
 * @brief Smart width distribution system based on Arachne algorithm
 * 
 * Implements adaptive line width distribution for:
 * - Thin wall optimization (variable width perimeters)
 * - Gap filling with optimal line widths
 * - Precision detail handling (fine features)
 * - Overhang quality improvement
 * - Print speed optimization through smart width selection
 */

#pragma once

#include "../geometry/geometry_types.hpp"
#include "../config/print_config.hpp"
#include <vector>
#include <unordered_map>
#include <memory>

namespace turbo_snail {
namespace slicing {

/**
 * @brief Width distribution strategy modes
 */
enum class WidthStrategy {
    UNIFORM,            // Standard fixed width (traditional slicing)
    ADAPTIVE,           // Arachne-style adaptive width distribution
    THIN_WALL_PRIORITY, // Optimize for thin wall quality
    SPEED_PRIORITY,     // Optimize for printing speed
    DETAIL_PRIORITY     // Optimize for fine detail resolution
};

/**
 * @brief Line width constraints for printability
 */
struct WidthConstraints {
    double min_width = 0.12;        // mm - minimum printable width (30% of 0.4mm nozzle)
    double max_width = 0.60;        // mm - maximum printable width (150% of 0.4mm nozzle)
    double nominal_width = 0.40;    // mm - preferred/nominal width
    double nozzle_diameter = 0.40;  // mm - actual nozzle diameter
    
    // Arachne-specific constraints
    double min_width_factor = 0.30; // Minimum as factor of nozzle diameter
    double max_width_factor = 1.50; // Maximum as factor of nozzle diameter
    
    // Quality thresholds
    double thin_wall_threshold = 1.0;   // mm - below this requires special handling
    double detail_threshold = 0.5;      // mm - below this needs precision mode
    double gap_fill_threshold = 0.8;    // mm - gaps smaller than this get filled
    
    // Performance settings
    double width_transition_length = 2.0; // mm - distance for smooth width changes
    bool enable_smooth_transitions = true;
    bool enable_gap_fill_optimization = true;
};

/**
 * @brief Width-distributed path segment
 */
struct WidthPath {
    geometry::Point2D start;
    geometry::Point2D end;
    double width = 0.40;               // mm - actual line width for this segment
    double flow_rate = 1.0;           // Flow multiplier (0.5-1.5 typical range)
    
    // Path characteristics
    bool is_perimeter = false;        // Perimeter vs infill path
    bool is_external = false;         // External perimeter (quality critical)
    bool is_thin_wall = false;        // Thin wall segment (needs precision)
    bool is_gap_fill = false;         // Gap filling segment
    bool is_detail_area = false;      // Fine detail area
    
    // Quality metrics
    double coverage_efficiency = 1.0; // How well this width covers the intended area
    double print_quality_score = 1.0; // Expected quality (0.0-1.0)
    double print_speed_factor = 1.0;  // Speed multiplier vs standard width
    
    // Path optimization
    geometry::Point2D control_point;  // For curved width transitions
    double curvature = 0.0;          // Path curvature (affects width limits)
    bool needs_slower_speed = false;  // Requires reduced print speed
};

/**
 * @brief Layer result from width distribution analysis
 */
struct WidthDistributionLayer {
    std::vector<WidthPath> perimeter_paths;    // Width-optimized perimeter paths
    std::vector<WidthPath> infill_paths;       // Width-optimized infill paths
    std::vector<WidthPath> gap_fill_paths;     // Specialized gap filling paths
    
    // Analysis results
    geometry::Polygons thin_wall_regions;     // Areas requiring thin wall handling
    geometry::Polygons detail_regions;        // Fine detail areas
    geometry::Polygons variable_width_zones;  // Areas with adaptive width
    
    // Optimization metrics
    double total_path_length = 0.0;          // mm - total toolpath length
    double average_width = 0.40;             // mm - average line width used
    double width_variation = 0.0;            // Standard deviation of widths
    double coverage_efficiency = 1.0;        // Area coverage vs material used
    
    // Performance estimates
    double estimated_print_time = 0.0;       // minutes - time estimate
    double material_usage = 0.0;             // mm³ - material volume
    double quality_score = 1.0;              // Overall quality prediction
    
    // Statistics
    int uniform_segments = 0;                // Segments using standard width
    int adaptive_segments = 0;               // Segments with variable width
    int gap_fill_segments = 0;               // Gap filling segments
};

/**
 * @brief Smart width distribution parameters
 */
struct WidthDistributionParams {
    // Strategy selection
    WidthStrategy strategy = WidthStrategy::ADAPTIVE;
    bool enable_arachne_algorithm = true;
    bool enable_thin_wall_optimization = true;
    bool enable_gap_fill_detection = true;
    
    // Width constraints
    WidthConstraints constraints;
    
    // Quality vs speed balance
    double quality_priority = 0.7;           // 0.0=speed, 1.0=quality
    double detail_enhancement = 1.2;         // Width reduction factor for details
    double thin_wall_precision = 1.5;        // Precision factor for thin walls
    
    // Arachne algorithm parameters
    double bead_width_threshold = 0.8;        // Threshold for single vs multi-bead
    double discretization_step = 0.1;         // mm - path discretization resolution
    bool enable_bead_count_optimization = true;
    bool enable_width_smoothing = true;
    
    // Advanced features
    bool enable_overhang_optimization = true; // Reduce width for overhangs
    bool enable_bridge_optimization = true;   // Optimize width for bridging
    bool enable_corner_optimization = true;   // Adjust width at corners
    double overhang_width_factor = 0.8;      // Width reduction for overhangs
    
    // Performance settings
    bool enable_parallel_processing = true;
    double analysis_resolution = 0.2;        // mm - analysis grid resolution
    int max_width_variations = 50;           // Limit complexity per layer
    
    // Validation and safety
    bool validate_flow_rates = true;         // Ensure printable flow rates
    bool clamp_extreme_widths = true;        // Prevent unprintable widths
    double safety_margin = 0.05;            // mm - safety margin for constraints
};

/**
 * @brief Smart width distribution generator implementing Arachne algorithm
 */
class SmartWidthDistributor {
public:
    /**
     * @brief Constructor
     */
    SmartWidthDistributor();
    
    /**
     * @brief Destructor  
     */
    ~SmartWidthDistributor();
    
    /**
     * @brief Generate width-distributed toolpaths for a layer
     * @param layer_contours Layer boundary polygons
     * @param perimeter_paths Input perimeter paths (uniform width)
     * @param infill_regions Infill areas to process
     * @param z_height Current layer height
     * @param params Width distribution parameters
     * @return Complete width-distributed layer with optimized paths
     */
    WidthDistributionLayer generate_width_distribution(
        const geometry::Polygons& layer_contours,
        const std::vector<geometry::Polygon>& perimeter_paths,
        const geometry::Polygons& infill_regions,
        double z_height,
        const WidthDistributionParams& params
    );
    
    /**
     * @brief Analyze thin walls and determine optimal width distribution
     * @param contours Layer boundary polygons
     * @param params Analysis parameters
     * @return Vector of width paths optimized for thin walls
     */
    std::vector<WidthPath> analyze_thin_walls(
        const geometry::Polygons& contours,
        const WidthDistributionParams& params
    );
    
    /**
     * @brief Implement Arachne algorithm for optimal bead placement
     * @param skeleton Medial axis/skeleton of the region
     * @param constraints Width constraints
     * @return Optimally distributed width paths
     */
    std::vector<WidthPath> apply_arachne_algorithm(
        const std::vector<geometry::Point2D>& skeleton,
        const WidthConstraints& constraints
    );
    
    /**
     * @brief Detect and optimize gap filling regions
     * @param contours Layer boundaries
     * @param existing_paths Already planned paths
     * @param params Gap fill parameters
     * @return Gap filling paths with optimal widths
     */
    std::vector<WidthPath> generate_gap_fill_paths(
        const geometry::Polygons& contours,
        const std::vector<WidthPath>& existing_paths,
        const WidthDistributionParams& params
    );
    
    /**
     * @brief Smooth width transitions between path segments
     * @param paths Input paths with potentially abrupt width changes
     * @param transition_length Distance over which to smooth transitions
     * @return Smoothed paths with gradual width changes
     */
    std::vector<WidthPath> smooth_width_transitions(
        const std::vector<WidthPath>& paths,
        double transition_length
    );

private:
    // Core Arachne algorithm implementation
    struct BeadNode {
        geometry::Point2D position;
        double width = 0.40;
        double distance_to_edge = 0.0;
        std::vector<std::shared_ptr<BeadNode>> connections;
        bool is_endpoint = false;
        bool is_junction = false;
    };
    
    // Medial axis computation
    std::vector<geometry::Point2D> compute_medial_axis(
        const geometry::Polygons& contours,
        double resolution
    );
    
    // Bead width calculation
    double calculate_optimal_width(
        const geometry::Point2D& position,
        const geometry::Polygons& boundaries,
        const WidthConstraints& constraints
    );
    
    // Multi-bead distribution
    std::vector<WidthPath> distribute_multiple_beads(
        const geometry::Point2D& start,
        const geometry::Point2D& end,
        double available_width,
        const WidthConstraints& constraints
    );
    
    // Thin wall analysis
    bool is_thin_wall_region(
        const geometry::Point2D& position,
        const geometry::Polygons& boundaries,
        double threshold
    );
    
    double calculate_local_width(
        const geometry::Point2D& position,
        const geometry::Polygons& boundaries
    );
    
    // Gap detection and filling
    geometry::Polygons detect_gaps(
        const geometry::Polygons& boundaries,
        const std::vector<WidthPath>& existing_paths,
        double gap_threshold
    );
    
    std::vector<WidthPath> fill_detected_gaps(
        const geometry::Polygons& gaps,
        const WidthConstraints& constraints
    );
    
    // Width optimization algorithms
    double optimize_width_for_quality(
        double base_width,
        const geometry::Point2D& position,
        const WidthDistributionParams& params
    );
    
    double optimize_width_for_speed(
        double base_width,
        const geometry::Point2D& position,
        const WidthDistributionParams& params
    );
    
    // Path validation and correction
    bool validate_path_width(const WidthPath& path, const WidthConstraints& constraints);
    WidthPath correct_invalid_width(const WidthPath& path, const WidthConstraints& constraints);
    
    // Flow rate calculations
    double calculate_flow_rate(double line_width, double nozzle_diameter);
    bool is_flow_rate_printable(double flow_rate);
    
    // Transition smoothing
    std::vector<WidthPath> create_smooth_transition(
        const WidthPath& from_path,
        const WidthPath& to_path,
        double transition_length
    );
    
    // Quality and performance metrics
    double calculate_coverage_efficiency(
        const std::vector<WidthPath>& paths,
        const geometry::Polygons& target_area
    );
    
    double estimate_print_time(
        const std::vector<WidthPath>& paths,
        const config::PrintConfig& print_config
    );
    
    double calculate_quality_score(
        const std::vector<WidthPath>& paths,
        const WidthDistributionParams& params
    );
    
    // Statistics and debugging
    struct AnalysisStats {
        int paths_analyzed = 0;
        int width_adjustments = 0;
        int gap_fills_generated = 0;
        double total_analysis_time = 0.0;
        double average_width_deviation = 0.0;
        double coverage_improvement = 0.0;
    };
    
    AnalysisStats stats_;
    
    // Progress reporting
    std::function<void(double)> progress_callback_;
    void update_progress(double progress);
};

/**
 * @brief High-level convenience functions for common width distribution tasks
 */

/**
 * @brief Simple width optimization with automatic parameters
 * @param paths Input uniform-width paths
 * @param boundaries Layer boundaries for analysis
 * @param nozzle_diameter Printer nozzle diameter
 * @return Width-optimized paths
 */
std::vector<WidthPath> optimize_path_widths(
    const std::vector<geometry::Polygon>& paths,
    const geometry::Polygons& boundaries,
    double nozzle_diameter = 0.40
);

/**
 * @brief Calculate material savings from width optimization
 * @param uniform_paths Original uniform-width paths
 * @param optimized_paths Width-optimized paths
 * @return Material volume saved (mm³)
 */
double calculate_material_savings_from_widths(
    const std::vector<WidthPath>& uniform_paths,
    const std::vector<WidthPath>& optimized_paths
);

/**
 * @brief Estimate quality improvement from width optimization
 * @param uniform_paths Original uniform-width paths
 * @param optimized_paths Width-optimized paths
 * @return Quality improvement factor (1.0 = no change, >1.0 = improvement)
 */
double estimate_quality_improvement_from_widths(
    const std::vector<WidthPath>& uniform_paths,
    const std::vector<WidthPath>& optimized_paths
);

/**
 * @brief Validate width distribution for printability
 * @param paths Width-distributed paths
 * @param constraints Printability constraints
 * @return Vector of validation errors (empty if all paths are valid)
 */
std::vector<std::string> validate_width_distribution(
    const std::vector<WidthPath>& paths,
    const WidthConstraints& constraints
);

} // namespace slicing
} // namespace turbo_snail