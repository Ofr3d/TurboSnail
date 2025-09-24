/**
 * @file toolpath_planner.hpp
 * @brief Toolpath Planning System for 3D Printing
 *
 * Converts layer contours into optimized toolpaths for 3D printing,
 * including perimeters, infill, and support structures.
 */

#pragma once

#include "geometry_types.hpp"
#include "layer_generator.hpp"
#include <vector>
#include <memory>
#include <functional>
#include <unordered_map>

namespace turbo_snail {
namespace geometry {

/**
 * @brief Toolpath types
 */
enum class ToolpathType {
    PERIMETER,         // Outer perimeter
    INNER_PERIMETER,    // Inner perimeters
    INFILL,            // Infill patterns
    SUPPORT,           // Support structures
    TRAVEL,           // Travel moves
    SKIRT,            // Skirt/brim
    WIPE_TOWER,       // Wipe tower moves
    SPIRAL,           // Continuous spiral (vase mode)
    CUSTOM            // Custom toolpaths
};

/**
 * @brief Parameters for toolpath planning
 */
struct ToolpathParameters {
    // Perimeter settings
    double nozzle_diameter = 0.4;          // Nozzle diameter (mm)
    double filament_diameter = 1.75;       // Filament diameter (mm)
    int perimeter_count = 2;                // Number of perimeters
    double perimeter_extrusion_width = 0.45; // Perimeter extrusion width (mm)
    double outer_perimeter_extrusion_width = 0.45; // Outer perimeter extrusion width (mm)

    // Infill settings
    double infill_density = 0.2;            // Infill density (0.0-1.0)
    int infill_pattern = 0;                 // 0=Grid, 1=Lines, 2=Honeycomb, 3=Gyroid
    double infill_extrusion_width = 0.45;   // Infill extrusion width (mm)
    double infill_overlap = 0.3;            // Infill overlap with perimeters (ratio)

    // Support settings
    bool generate_support = false;          // Generate support structures
    double support_density = 0.15;          // Support density
    double support_gap = 0.2;               // Gap between support and model (mm)
    double support_angle_threshold = 45.0;  // Overhang angle threshold (degrees)

    // Speed settings
    double perimeter_speed = 60.0;          // Perimeter print speed (mm/s)
    double infill_speed = 80.0;             // Infill print speed (mm/s)
    double travel_speed = 120.0;            // Travel speed (mm/s)
    double support_speed = 50.0;            // Support print speed (mm/s)

    // Quality settings
    double layer_height = 0.2;               // Layer height (mm)
    double tolerance = 1e-6;                 // Geometric tolerance
    bool optimize_toolpaths = true;         // Optimize for shorter paths
    bool avoid_crossing_perimeters = true;  // Avoid crossing perimeters in travel moves
    bool retract_when_crossing = true;      // Retract filament when crossing perimeters

    // Advanced settings
    double wipe_distance = 2.0;            // Distance to wipe nozzle after extrusion (mm)
    double retraction_distance = 1.0;       // Retraction distance (mm)
    double retraction_speed = 25.0;         // Retraction speed (mm/s)
    double z_hop = 0.2;                     // Z lift during travel (mm)
    bool coasting = false;                  // Enable coasting at end of perimeters
    double coasting_distance = 0.5;          // Coasting distance (mm)
};

/**
 * @brief Individual toolpath segment with full printing information
 */
struct ToolpathSegment {
    Point2D start, end;                     // Start and end points
    ToolpathType type;                      // Type of toolpath
    double extrusion_width;                 // Width of extrusion (mm)
    double extrusion_height;                // Height of extrusion (mm)
    double speed;                          // Print speed (mm/s)
    double extrusion_amount;               // Amount of filament to extrude (mm³)
    bool is_travel;                         // Is this a travel move?
    bool is_retracted;                      // Should we retract before this move?
    bool should_z_hop;                      // Should we lift Z during this move?

    // Additional information
    int layer_index;                       // Layer index
    int perimeter_index;                    // Perimeter index (if applicable)
    int infill_index;                      // Infill index (if applicable)

    ToolpathSegment(const Point2D& s = Point2D(), const Point2D& e = Point2D(),
                   ToolpathType t = ToolpathType::PERIMETER,
                   double ew = 0.45, double eh = 0.2, double sp = 60.0)
        : start(s), end(e), type(t), extrusion_width(ew), extrusion_height(eh),
          speed(sp), extrusion_amount(0.0), is_travel(false), is_retracted(false),
          should_z_hop(false), layer_index(-1), perimeter_index(-1), infill_index(-1) {}
};

/**
 * @brief Complete toolpath for a single layer
 */
struct LayerToolpath {
    std::vector<ToolpathSegment> segments;  // All toolpath segments
    double z_height;                        // Z height of this layer
    double layer_height;                    // Height of this layer
    int layer_index;                        // Layer index
    double total_length = 0.0;              // Total length of all extrusion moves
    double total_extrusion = 0.0;           // Total filament extruded
    double estimated_time = 0.0;            // Estimated print time for this layer

    // Organized toolpaths by type
    std::vector<ToolpathSegment> perimeters;
    std::vector<ToolpathSegment> infill;
    std::vector<ToolpathSegment> support;
    std::vector<ToolpathSegment> travel_moves;

    LayerToolpath(double z = 0.0, double lh = 0.2, int li = 0)
        : z_height(z), layer_height(lh), layer_index(li) {}
};

/**
 * @brief Complete toolpath planning result
 */
struct ToolpathPlanningResult {
    std::vector<LayerToolpath> layer_toolpaths; // Toolpaths for all layers
    std::vector<double> z_heights;              // Z heights for all layers

    // Overall statistics
    double total_layers = 0;
    double total_print_time = 0.0;             // Total estimated print time
    double total_filament_used = 0.0;           // Total filament used (mm³)
    double total_travel_distance = 0.0;         // Total travel distance
    double total_extrusion_distance = 0.0;      // Total extrusion distance

    // Quality metrics
    double average_layer_time = 0.0;
    double longest_layer_time = 0.0;
    double shortest_layer_time = 0.0;
    int retraction_count = 0;

    // Performance metrics
    double processing_time = 0.0;
    size_t memory_used_mb = 0;
};

/**
 * @brief Toolpath Planning System
 *
 * Converts layer contours into optimized toolpaths for 3D printing,
 * handling perimeters, infill, support structures, and travel moves.
 */
class ToolpathPlanner {
public:
    /**
     * @brief Constructor
     */
    ToolpathPlanner();

    /**
     * @brief Destructor
     */
    ~ToolpathPlanner();

    /**
     * @brief Plan toolpaths for all layers
     * @param layers Input layers with contours
     * @param params Toolpath planning parameters
     * @return Complete toolpath planning result
     */
    ToolpathPlanningResult plan_toolpaths(const std::vector<Layer>& layers,
                                         const ToolpathParameters& params = ToolpathParameters{});

    /**
     * @brief Plan toolpaths for a single layer
     * @param layer Input layer with contours
     * @param layer_index Index of this layer
     * @param params Toolpath planning parameters
     * @return Toolpath for this layer
     */
    LayerToolpath plan_layer_toolpath(const Layer& layer,
                                      int layer_index,
                                      const ToolpathParameters& params);

    /**
     * @brief Set progress callback for long operations
     * @param callback Function called with progress (0.0 to 1.0)
     */
    void set_progress_callback(std::function<void(double)> callback);

private:
    // Perimeter generation
    std::vector<ToolpathSegment> generate_perimeters(const Layer& layer,
                                                    int layer_index,
                                                    const ToolpathParameters& params);
    std::vector<Polygon> offset_contours(const Polygons& contours, double distance);
    std::vector<ToolpathSegment> create_perimeter_segments(const Polygons& perimeters,
                                                          int layer_index,
                                                          const ToolpathParameters& params);

    // Infill generation
    std::vector<ToolpathSegment> generate_infill(const Layer& layer,
                                               int layer_index,
                                               const ToolpathParameters& params);
    std::vector<ToolpathSegment> generate_grid_infill(const Polygons& contours,
                                                      double spacing,
                                                      const ToolpathParameters& params);
    std::vector<ToolpathSegment> generate_lines_infill(const Polygons& contours,
                                                       double spacing,
                                                       double angle,
                                                       const ToolpathParameters& params);
    std::vector<ToolpathSegment> generate_honeycomb_infill(const Polygons& contours,
                                                          double spacing,
                                                          const ToolpathParameters& params);
    std::vector<ToolpathSegment> generate_gyroid_infill(const Polygons& contours,
                                                        double spacing,
                                                        const ToolpathParameters& params);

    // Support generation
    std::vector<ToolpathSegment> generate_support(const Layer& layer,
                                                 int layer_index,
                                                 const ToolpathParameters& params);
    std::vector<Polygon> detect_support_areas(const Layer& layer,
                                             double angle_threshold,
                                             const ToolpathParameters& params);

    // Travel move optimization
    std::vector<ToolpathSegment> optimize_travel_moves(const std::vector<ToolpathSegment>& extrusion_moves,
                                                     const Layer& layer,
                                                     const ToolpathParameters& params);
    std::vector<Point2D> find_travel_path(const Point2D& start,
                                        const Point2D& end,
                                        const Polygons& obstacles,
                                        const ToolpathParameters& params);
    bool line_intersects_polygon(const Point2D& start,
                               const Point2D& end,
                               const Polygon& polygon);

    // Extrusion calculations
    double calculate_extrusion_amount(const ToolpathSegment& segment,
                                    const ToolpathParameters& params);
    double calculate_segment_length(const ToolpathSegment& segment);
    double calculate_print_time(const ToolpathSegment& segment,
                              const ToolpathParameters& params);

    // Toolpath optimization
    void optimize_toolpath_order(std::vector<ToolpathSegment>& segments,
                               const ToolpathParameters& params);
    void merge_adjacent_segments(std::vector<ToolpathSegment>& segments,
                               double tolerance);
    void remove_redundant_travel_moves(std::vector<ToolpathSegment>& segments);

    // Validation and quality control
    bool validate_toolpath(const LayerToolpath& toolpath,
                         const ToolpathParameters& params);
    void fix_toolpath_issues(LayerToolpath& toolpath,
                           const ToolpathParameters& params);
    void ensure_toolpath_continuity(std::vector<LayerToolpath>& toolpaths);

    // Progress tracking
    std::function<void(double)> progress_callback_;
    void update_progress(double progress);

    // Caching for performance
    void cache_infill_pattern(const Polygons& contours,
                            double spacing,
                            int pattern_type,
                            const std::vector<ToolpathSegment>& pattern);
    std::vector<ToolpathSegment> get_cached_infill_pattern(const Polygons& contours,
                                                         double spacing,
                                                         int pattern_type);
    void clear_cache();

    struct InfillCache {
        struct CacheKey {
            double bounding_box_area;
            double spacing;
            int pattern_type;

            bool operator==(const CacheKey& other) const {
                return std::abs(bounding_box_area - other.bounding_box_area) < 1e-6 &&
                       std::abs(spacing - other.spacing) < 1e-6 &&
                       pattern_type == other.pattern_type;
            }
        };

        struct CacheHash {
            size_t operator()(const CacheKey& key) const {
                return std::hash<double>()(key.bounding_box_area) ^
                       std::hash<double>()(key.spacing) ^
                       std::hash<int>()(key.pattern_type);
            }
        };

        std::unordered_map<CacheKey, std::vector<ToolpathSegment>, CacheHash> cache;
        size_t max_cache_size = 50;

        void add_pattern(const Polygons& contours, double spacing, int pattern_type,
                        const std::vector<ToolpathSegment>& pattern);
        bool get_pattern(const Polygons& contours, double spacing, int pattern_type,
                        std::vector<ToolpathSegment>& out_pattern);
        void clear();
    };

    InfillCache infill_cache_;
};

/**
 * @brief High-level convenience functions
 */

/**
 * @brief Simple toolpath planning with default parameters
 * @param layers Input layers
 * @return Toolpaths for all layers
 */
std::vector<LayerToolpath> plan_simple_toolpaths(const std::vector<Layer>& layers);

/**
 * @brief Plan toolpaths optimized for quality
 * @param layers Input layers
 * @return Quality-optimized toolpaths
 */
std::vector<LayerToolpath> plan_quality_toolpaths(const std::vector<Layer>& layers);

/**
 * @brief Plan toolpaths optimized for speed
 * @param layers Input layers
 * @return Speed-optimized toolpaths
 */
std::vector<LayerToolpath> plan_speed_toolpaths(const std::vector<Layer>& layers);

/**
 * @brief Estimate print time from toolpaths
 * @param toolpaths Complete toolpaths
 * @return Estimated print time in seconds
 */
double estimate_toolpath_print_time(const std::vector<LayerToolpath>& toolpaths);

/**
 * @brief Estimate filament usage from toolpaths
 * @param toolpaths Complete toolpaths
 * @param filament_diameter Filament diameter (mm)
 * @return Estimated filament usage in mm
 */
double estimate_toolpath_filament_usage(const std::vector<LayerToolpath>& toolpaths,
                                        double filament_diameter = 1.75);

/**
 * @brief Get recommended toolpath parameters for mesh
 * @param layers Input layers
 * @return Recommended parameters
 */
ToolpathParameters get_recommended_toolpath_parameters(const std::vector<Layer>& layers);

} // namespace geometry
} // namespace turbo_snail