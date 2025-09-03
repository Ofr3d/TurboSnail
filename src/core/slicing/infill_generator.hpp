/**
 * @file infill_generator.hpp
 * @brief Production-grade infill generation with multiple patterns
 * 
 * Implements advanced infill patterns used by modern slicers:
 * - Grid: Simple rectilinear pattern (fast, strong)
 * - Honeycomb: Hexagonal pattern (lightweight, strong)
 * - Gyroid: Mathematical surface pattern (best strength/weight)
 * - Lightning: Tree-like sparse pattern (very fast, minimal support)
 * - Triangle: Triangular mesh pattern
 * - Adaptive: Density varies based on geometry
 */

#pragma once

#include "../geometry/geometry_types.hpp"
#include "../geometry/clipper2_wrapper.hpp"
#include "../config/print_config.hpp"
#include <vector>
#include <string>
#include <memory>
#include <functional>

namespace turbo_snail {
namespace slicing {

/**
 * @brief Infill pattern types
 */
enum class InfillPattern {
    GRID,           // Rectilinear grid (0°/90° alternating)
    HONEYCOMB,      // Hexagonal honeycomb pattern
    GYROID,         // Mathematical gyroid surface
    LIGHTNING,      // Tree-like sparse internal structure
    TRIANGLE,       // Triangular mesh pattern
    CUBIC,          // Cubic 3D pattern
    CONCENTRIC,     // Concentric rings following perimeter
    HILBERT_CURVE,  // Space-filling Hilbert curve
    OCTAGRAM,       // Star-like octagonal pattern
    ADAPTIVE,       // Adaptive density based on geometry
    SUPPORT_CUBIC   // Special cubic pattern for supports
};

/**
 * @brief Individual infill path segment
 */
struct InfillPath {
    geometry::Polygon points;
    InfillPattern pattern = InfillPattern::GRID;
    double line_width = 0.4;           // mm
    double speed = 80.0;               // mm/s  
    double flow_rate = 1.0;            // Extrusion multiplier
    bool is_perimeter_connected = false; // Connects to perimeter
    
    // Pattern-specific properties
    double angle = 0.0;                // Pattern rotation angle (radians)
    double spacing = 1.0;              // Line spacing (mm)
    int layer_index = 0;               // For alternating patterns
    
    // Quality metrics
    double total_length = 0.0;
    int intersection_count = 0;        // Self-intersections (should be 0)
};

/**
 * @brief Complete infill layer result
 */
struct InfillLayer {
    std::vector<InfillPath> infill_paths;
    std::vector<InfillPath> solid_infill_paths;   // Top/bottom solid layers
    std::vector<InfillPath> support_infill_paths; // Support structure infill
    
    // Layer properties
    double layer_z_height = 0.0;
    InfillPattern pattern = InfillPattern::GRID;
    double infill_density = 0.15;     // 0.0-1.0 (0-100%)
    double infill_angle = 0.0;        // Pattern rotation
    
    // Statistics
    double total_infill_length = 0.0;
    double infill_area_covered = 0.0;
    double material_volume = 0.0;     // mm³ of material used
    int path_count = 0;
    
    // Quality metrics
    double pattern_regularity = 1.0;  // How regular the pattern is (0-1)
    bool has_void_areas = false;      // Areas not covered by infill
};

/**
 * @brief Infill generation parameters
 */
struct InfillParameters {
    // Basic infill settings
    InfillPattern pattern = InfillPattern::GRID;
    double infill_density = 0.15;          // 15% density (0.0-1.0)
    double line_width = 0.4;               // mm
    double layer_height = 0.2;             // mm
    
    // Speed settings (user-configurable)
    double infill_speed = 80.0;            // mm/s - regular infill
    double solid_infill_speed = 50.0;      // mm/s - top/bottom layers
    double sparse_infill_speed = 100.0;    // mm/s - low density areas
    
    // Pattern-specific parameters
    double infill_angle = 45.0;            // degrees - pattern rotation
    bool alternate_angles = true;           // Alternate 45°/-45° each layer
    double infill_spacing = 2.0;           // mm - line spacing
    double infill_overlap = 0.1;           // mm - overlap with perimeters
    
    // Advanced settings
    bool connect_infill_lines = true;      // Connect lines for strength
    bool avoid_crossing_perimeters = false; // Minimize perimeter crossings
    double minimum_infill_area = 1.0;      // mm² - skip tiny areas
    bool fill_gaps = true;                 // Fill small gaps in infill
    
    // Solid infill settings
    int solid_infill_threshold = 70;       // Angle threshold for solid layers
    bool enable_solid_infill_every_layers = false;
    int solid_infill_every_layers = 0;     // Every N layers
    
    // Adaptive infill settings
    bool enable_adaptive_infill = false;
    double adaptive_min_density = 0.05;    // Minimum density in adaptive mode
    double adaptive_max_density = 0.40;    // Maximum density in adaptive mode
    
    // Performance settings
    bool use_parallel_processing = true;
    int max_processing_threads = 4;
    double path_simplification_tolerance = 0.01; // mm
    
    // Quality control
    bool validate_paths = true;            // Check for self-intersections
    bool optimize_path_order = true;       // Minimize travel moves
    double max_infill_line_length = 100.0; // mm - split long lines
};

/**
 * @brief Production-grade infill generator
 * 
 * Implements multiple infill patterns with optimization for strength,
 * speed, and material usage. Patterns are based on research and
 * proven implementations from major slicers.
 */
class InfillGenerator {
public:
    /**
     * @brief Constructor
     */
    InfillGenerator();
    
    /**
     * @brief Destructor
     */
    ~InfillGenerator();
    
    /**
     * @brief Generate infill for a single layer
     * @param infill_regions Polygons defining areas to fill
     * @param perimeter_paths Perimeter paths for connection/overlap
     * @param z_height Z height of this layer
     * @param layer_index Layer number for alternating patterns
     * @param params Infill generation parameters
     * @return Complete infill layer with all paths
     */
    InfillLayer generate_infill(const geometry::Polygons& infill_regions,
                               const std::vector<geometry::Polygon>& perimeter_paths,
                               double z_height,
                               int layer_index,
                               const InfillParameters& params);
    
    /**
     * @brief Generate infill using print configuration
     * @param infill_regions Polygons defining areas to fill
     * @param perimeter_paths Perimeter paths for connection
     * @param z_height Z height of this layer
     * @param layer_index Layer number
     * @param print_config User print configuration
     * @return Complete infill layer with configured parameters
     */
    InfillLayer generate_infill_from_config(const geometry::Polygons& infill_regions,
                                           const std::vector<geometry::Polygon>& perimeter_paths,
                                           double z_height,
                                           int layer_index,
                                           const config::PrintConfig& print_config);
    
    /**
     * @brief Set progress callback for long operations
     * @param callback Function called with progress (0.0 to 1.0)
     */
    void set_progress_callback(std::function<void(double)> callback);

private:
    // Pattern generation algorithms
    std::vector<InfillPath> generate_grid_pattern(const geometry::Polygons& regions,
                                                  const InfillParameters& params,
                                                  int layer_index);
    
    std::vector<InfillPath> generate_honeycomb_pattern(const geometry::Polygons& regions,
                                                      const InfillParameters& params);
    
    std::vector<InfillPath> generate_gyroid_pattern(const geometry::Polygons& regions,
                                                   const InfillParameters& params,
                                                   double z_height);
    
    std::vector<InfillPath> generate_lightning_pattern(const geometry::Polygons& regions,
                                                      const InfillParameters& params);
    
    std::vector<InfillPath> generate_triangle_pattern(const geometry::Polygons& regions,
                                                     const InfillParameters& params,
                                                     int layer_index);
    
    std::vector<InfillPath> generate_concentric_pattern(const geometry::Polygons& regions,
                                                       const InfillParameters& params);
    
    // Grid pattern helpers
    std::vector<geometry::LineSegment2D> create_grid_lines(double x_min, double y_min,
                                                          double x_max, double y_max,
                                                          double spacing, double angle);
    
    geometry::Polygons clip_lines_to_regions(const std::vector<geometry::LineSegment2D>& lines,
                                            const geometry::Polygons& regions);
    
    // Honeycomb pattern helpers
    std::vector<geometry::Point2D> generate_hex_grid_points(double x_min, double y_min,
                                                           double x_max, double y_max,
                                                           double spacing);
    
    geometry::Polygon create_hexagon(const geometry::Point2D& center, double radius);
    
    // Gyroid pattern helpers (mathematical surface)
    double gyroid_function(double x, double y, double z, double scale);
    std::vector<geometry::Point2D> sample_gyroid_contour(double x_min, double y_min,
                                                        double x_max, double y_max,
                                                        double z_height, double scale);
    
    // Lightning pattern helpers (tree-like structure)
    struct LightningNode {
        geometry::Point2D position;
        std::vector<std::shared_ptr<LightningNode>> children;
        double radius = 1.0;
    };
    
    std::shared_ptr<LightningNode> build_lightning_tree(const geometry::Polygons& regions,
                                                       const InfillParameters& params);
    
    std::vector<InfillPath> lightning_tree_to_paths(const std::shared_ptr<LightningNode>& root,
                                                    const InfillParameters& params);
    
    // Path optimization
    void optimize_infill_paths(std::vector<InfillPath>& paths,
                              const InfillParameters& params);
    
    void connect_infill_to_perimeters(std::vector<InfillPath>& infill_paths,
                                     const std::vector<geometry::Polygon>& perimeter_paths,
                                     const InfillParameters& params);
    
    void minimize_travel_moves(std::vector<InfillPath>& paths);
    
    // Quality validation
    void validate_infill_paths(std::vector<InfillPath>& paths);
    bool has_self_intersections(const InfillPath& path);
    void fix_path_intersections(InfillPath& path);
    
    // Utility functions
    geometry::Clipper2Wrapper clipper_wrapper_;
    std::function<void(double)> progress_callback_;
    void update_progress(double progress);
    
    double calculate_optimal_spacing(double density, double line_width);
    double calculate_pattern_angle(InfillPattern pattern, int layer_index, double base_angle);
    
    // Statistics and performance tracking
    struct InfillStats {
        int total_patterns_generated = 0;
        double total_processing_time = 0.0;
        double total_infill_length = 0.0;
        int paths_optimized = 0;
    };
    
    InfillStats stats_;
};

/**
 * @brief High-level convenience functions
 */

/**
 * @brief Simple infill generation with grid pattern
 * @param regions Areas to fill with infill
 * @param density Infill density (0.0-1.0)
 * @param line_width Extrusion line width
 * @param pattern Infill pattern to use
 * @return Vector of infill paths
 */
std::vector<InfillPath> generate_simple_infill(const geometry::Polygons& regions,
                                              double density = 0.15,
                                              double line_width = 0.4,
                                              InfillPattern pattern = InfillPattern::GRID);

/**
 * @brief Convert infill paths to toolpath segments
 * @param infill_paths Input infill paths
 * @return Vector of toolpath segments for G-code generation
 */
std::vector<geometry::PathSegment> infill_to_toolpath(const std::vector<InfillPath>& infill_paths);

/**
 * @brief Calculate material usage for infill
 * @param infill_paths Infill paths to analyze
 * @param line_width Extrusion width
 * @param layer_height Layer height
 * @return Material volume in mm³
 */
double calculate_infill_material_volume(const std::vector<InfillPath>& infill_paths,
                                       double line_width,
                                       double layer_height);

} // namespace slicing
} // namespace turbo_snail