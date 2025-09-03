/**
 * @file perimeter_generator.hpp
 * @brief Production-grade perimeter generation using Clipper2 offsetting
 * 
 * Generates multiple perimeter walls from layer contours with:
 * - Robust polygon offsetting using Clipper2 (industry standard)
 * - Support for external/internal perimeter ordering
 * - Gap fill detection and handling for thin walls
 * - Overlap control for proper bonding
 * - Seam positioning and hiding strategies
 */

#pragma once

#include "../geometry/geometry_types.hpp"
#include "../geometry/clipper2_wrapper.hpp"
#include "../config/print_config.hpp"
#include <vector>
#include <memory>

namespace turbo_snail {
namespace slicing {

/**
 * @brief Individual perimeter path segment
 */
struct PerimeterPath {
    geometry::Polygon points;
    bool is_external = false;       // External vs internal perimeter
    bool is_hole = false;           // Hole vs outer boundary
    int perimeter_index = 0;        // 0=external, 1=first internal, etc.
    double width = 0.4;             // Line width for this perimeter
    double speed = 50.0;            // Print speed (mm/s)
    
    // Seam information
    size_t seam_position = 0;       // Index in points array for seam
    double seam_quality_score = 0.0; // Higher = better seam location
    
    // Path quality metrics
    double total_length = 0.0;
    bool has_thin_sections = false;
    std::vector<size_t> thin_section_indices;
};

/**
 * @brief Complete perimeter layer result
 */
struct PerimeterLayer {
    std::vector<PerimeterPath> external_perimeters;  // Outer walls (visible)
    std::vector<PerimeterPath> internal_perimeters;  // Inner walls (strength)
    std::vector<PerimeterPath> gap_fill_paths;       // Thin wall gap filling
    
    // Layer statistics
    double total_perimeter_length = 0.0;
    int perimeter_count = 0;
    double layer_z_height = 0.0;
    
    // Quality metrics
    int thin_wall_sections = 0;
    double average_line_width = 0.0;
    bool has_overhangs = false;
};

/**
 * @brief Perimeter generation parameters
 */
struct PerimeterParameters {
    // Basic settings from print config
    int perimeter_count = 2;
    double line_width = 0.4;                    // mm
    double nozzle_diameter = 0.4;               // mm
    double perimeter_overlap = 0.1;             // mm overlap between perimeters
    bool external_perimeters_first = false;    // Print order
    
    // Speed settings (user-configurable)
    double outer_perimeter_speed = 30.0;        // mm/s - quality critical
    double inner_perimeter_speed = 45.0;        // mm/s - can be faster
    double gap_fill_speed = 20.0;               // mm/s - precision required
    
    // Quality settings
    double min_perimeter_width = 0.1;           // mm - minimum printable width
    double max_perimeter_width = 0.8;           // mm - maximum single extrusion
    bool enable_gap_fill = true;                // Fill thin wall gaps
    double gap_fill_threshold = 0.8;            // Width threshold for gap fill
    
    // Seam control
    enum class SeamPosition {
        RANDOM,      // Random seam placement
        ALIGNED,     // Align seams vertically
        REAR,        // Place seams at back
        SHARPEST_CORNER, // Place at sharpest corner
        HIDDEN       // Hide seams in concave areas
    };
    SeamPosition seam_position = SeamPosition::ALIGNED;
    double seam_gap = 0.0;                      // mm gap at seam
    
    // Advanced settings
    bool detect_thin_walls = true;              // Detect walls thinner than 2*line_width
    double thin_wall_min_width = 0.2;           // mm - minimum printable thin wall
    bool merge_overlapping_lines = true;        // Merge overlapping extrusions
    double overlap_merge_threshold = 0.1;       // mm threshold for merging
    
    // Performance settings
    double simplification_tolerance = 0.01;     // mm - polygon simplification
    bool optimize_seam_travel = true;           // Minimize travel between seams
    int max_processing_threads = 4;             // Parallel processing
};

/**
 * @brief Production-grade perimeter generator
 * 
 * Uses Clipper2 for robust polygon offsetting and implements advanced
 * perimeter generation strategies used by professional slicers.
 */
class PerimeterGenerator {
public:
    /**
     * @brief Constructor
     */
    PerimeterGenerator();
    
    /**
     * @brief Destructor  
     */
    ~PerimeterGenerator();
    
    /**
     * @brief Generate perimeters for a single layer
     * @param layer_contours Input polygons from layer slicing
     * @param z_height Z height of this layer
     * @param params Perimeter generation parameters
     * @return Complete perimeter layer with all paths
     */
    PerimeterLayer generate_perimeters(const geometry::Polygons& layer_contours,
                                      double z_height,
                                      const PerimeterParameters& params);
    
    /**
     * @brief Generate perimeters using print configuration
     * @param layer_contours Input polygons from layer slicing
     * @param z_height Z height of this layer  
     * @param print_config User print configuration
     * @return Complete perimeter layer with configured parameters
     */
    PerimeterLayer generate_perimeters_from_config(const geometry::Polygons& layer_contours,
                                                   double z_height,
                                                   const config::PrintConfig& print_config);
    
    /**
     * @brief Set progress callback for long operations
     * @param callback Function called with progress (0.0 to 1.0)
     */
    void set_progress_callback(std::function<void(double)> callback);

private:
    // Core perimeter generation algorithms
    std::vector<PerimeterPath> generate_perimeter_paths(const geometry::Polygons& contours,
                                                        const PerimeterParameters& params);
    
    PerimeterPath create_perimeter_from_polygon(const geometry::Polygon& polygon,
                                               int perimeter_index,
                                               bool is_external,
                                               bool is_hole,
                                               const PerimeterParameters& params);
    
    // Offsetting operations (using Clipper2)
    geometry::Polygons offset_polygons_inward(const geometry::Polygons& polygons,
                                             double offset_distance,
                                             const PerimeterParameters& params);
    
    geometry::Polygons offset_polygons_outward(const geometry::Polygons& polygons,
                                              double offset_distance,
                                              const PerimeterParameters& params);
    
    // Thin wall detection and gap filling
    std::vector<PerimeterPath> detect_and_fill_gaps(const geometry::Polygons& outer_contours,
                                                    const geometry::Polygons& inner_contours,
                                                    const PerimeterParameters& params);
    
    std::vector<geometry::LineSegment2D> find_thin_wall_segments(const geometry::Polygons& contours,
                                                                const PerimeterParameters& params);
    
    bool is_thin_wall_section(const geometry::Polygon& contour,
                             size_t start_idx,
                             size_t end_idx,
                             const PerimeterParameters& params);
    
    // Seam optimization
    size_t find_optimal_seam_position(const geometry::Polygon& perimeter,
                                     const PerimeterParameters& params,
                                     const geometry::Point2D& previous_seam_position);
    
    double calculate_seam_quality_score(const geometry::Polygon& perimeter,
                                       size_t position,
                                       const PerimeterParameters& params);
    
    size_t find_sharpest_corner(const geometry::Polygon& perimeter);
    size_t find_most_hidden_position(const geometry::Polygon& perimeter);
    
    // Path optimization
    void optimize_perimeter_order(std::vector<PerimeterPath>& perimeters,
                                 const PerimeterParameters& params);
    
    void simplify_perimeter_paths(std::vector<PerimeterPath>& perimeters,
                                 double tolerance);
    
    void merge_overlapping_segments(std::vector<PerimeterPath>& perimeters,
                                   const PerimeterParameters& params);
    
    // Quality validation
    void validate_perimeter_widths(std::vector<PerimeterPath>& perimeters,
                                  const PerimeterParameters& params);
    
    bool is_perimeter_printable(const PerimeterPath& perimeter,
                               const PerimeterParameters& params);
    
    void remove_degenerate_perimeters(std::vector<PerimeterPath>& perimeters);
    
    // Utility functions
    geometry::Clipper2Wrapper clipper_wrapper_;
    std::function<void(double)> progress_callback_;
    void update_progress(double progress);
    
    // Statistics tracking
    struct PerimeterStats {
        int total_perimeters_generated = 0;
        int thin_walls_detected = 0;
        int gap_fills_created = 0;
        double total_processing_time = 0.0;
    };
    
    PerimeterStats stats_;
};

/**
 * @brief High-level convenience functions
 */

/**
 * @brief Simple perimeter generation from contours
 * @param contours Layer contour polygons
 * @param perimeter_count Number of perimeter walls
 * @param line_width Extrusion line width
 * @return Vector of perimeter paths
 */
std::vector<PerimeterPath> generate_simple_perimeters(const geometry::Polygons& contours,
                                                     int perimeter_count = 2,
                                                     double line_width = 0.4);

/**
 * @brief Convert perimeter paths to toolpath segments
 * @param perimeters Input perimeter paths
 * @return Vector of toolpath segments for G-code generation
 */
std::vector<geometry::PathSegment> perimeters_to_toolpath(const std::vector<PerimeterPath>& perimeters);

} // namespace slicing
} // namespace turbo_snail