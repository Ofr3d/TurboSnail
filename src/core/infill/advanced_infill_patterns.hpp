/**
 * @file advanced_infill_patterns.hpp
 * @brief Advanced Infill Pattern Generation
 * 
 * Implementation of sophisticated infill patterns for 3D printing including:
 * - Gyroid (triply periodic minimal surface)
 * - Honeycomb (hexagonal cellular structure) 
 * - Triangular (triangular grid pattern)
 * - Voronoi (cellular automata based)
 * - Lightning (sparse support-style infill)
 * - Adaptive (density-varying based on stress analysis)
 * 
 * Key Features:
 * - Mathematically precise pattern generation
 * - Variable density support
 * - Optimized for mechanical strength vs material usage
 * - Integration with stress analysis for adaptive patterns
 */

#pragma once

#include "../geometry/geometry_types.hpp"
#include <vector>
#include <memory>
#include <functional>
#include <string>

namespace turbo_snail {
namespace infill {

/**
 * @brief Available infill pattern types
 */
enum class InfillPattern {
    GRID,           // Basic rectilinear grid (existing)
    LINES,          // Simple parallel lines
    TRIANGULAR,     // Triangular tessellation
    HEXAGONAL,      // Hexagonal honeycomb
    GYROID,         // Gyroid triply periodic minimal surface
    CONCENTRIC,     // Concentric circles/polygons
    HILBERT_CURVE,  // Space-filling Hilbert curve
    OCTAGRAM_SPIRAL, // Octagram spiral pattern
    VORONOI,        // Voronoi cellular pattern
    LIGHTNING,      // Sparse lightning-style support
    ADAPTIVE,       // Density-varying adaptive pattern
    SUPERCHARGED_ADAPTIVE, // Intelligent multi-pattern combination
    CUBIC,          // 3D cubic lattice
    CROSS,          // Cross-hatch pattern
    GYROID_INFILL   // Optimized gyroid for infill
};

/**
 * @brief Infill generation parameters
 */
struct InfillParameters {
    InfillPattern pattern = InfillPattern::GRID;
    double density = 0.2;               // 0.0 to 1.0 (20% default)
    double line_width = 0.4;            // mm - extrusion width
    double layer_height = 0.2;          // mm - layer thickness
    
    // Pattern-specific parameters
    double grid_spacing = 2.0;          // mm - spacing for grid patterns
    double honeycomb_size = 3.0;        // mm - hexagon size for honeycomb
    double gyroid_scale = 4.0;          // mm - gyroid pattern scale
    double voronoi_seed_density = 0.5;  // seeds per mm²
    
    // Quality and performance
    double curve_resolution = 0.1;      // mm - resolution for curved patterns
    bool optimize_for_strength = true;  // Prioritize mechanical strength
    bool optimize_for_speed = false;    // Prioritize print speed
    double overhang_angle = 45.0;       // degrees - consider overhang support
    
    // Advanced options
    bool variable_density = false;      // Enable adaptive density
    double min_density = 0.05;          // Minimum density for adaptive
    double max_density = 0.8;           // Maximum density for adaptive
    bool enable_bridging = true;        // Consider bridging requirements
    double bridging_threshold = 5.0;    // mm - max unsupported span
    
    // Supercharged adaptive options
    bool enable_multi_pattern_fusion = false;  // Combine multiple patterns intelligently
    double strength_priority = 0.5;            // 0.0-1.0: material savings vs strength
    double critical_zone_threshold = 0.3;      // Percentage of area considered critical
    bool use_gyroid_in_core = true;            // Use gyroid for interior strength
    bool use_honeycomb_perimeter = true;       // Use honeycomb near walls
    bool use_lightning_sparse = true;          // Use lightning for non-critical areas
    
    // 3D infill options (for thick layers or vase mode)
    bool enable_3d_infill = false;      // Generate 3D lattice structures
    double infill_overlap = 0.15;       // overlap with perimeters (mm)
    bool connect_infill_lines = true;   // Connect separate infill regions
};

/**
 * @brief Generated infill result
 */
struct InfillResult {
    std::vector<geometry::LineSegment2D> infill_lines;
    std::vector<geometry::Polygon> infill_regions;  // For solid infill areas
    
    // Statistics
    double total_length = 0.0;          // mm - total infill line length
    double infill_area = 0.0;           // mm² - area covered by infill
    double actual_density = 0.0;        // Achieved density ratio
    double material_volume = 0.0;       // mm³ - estimated material usage
    
    // Quality metrics
    double average_spacing = 0.0;       // mm - average line spacing
    double pattern_regularity = 1.0;    // 0-1, pattern uniformity score
    double bridging_support = 0.0;      // 0-1, bridging coverage score
    double mechanical_strength = 0.0;   // 0-1, estimated strength score
    
    // Performance data
    double generation_time = 0.0;       // seconds
    int segments_generated = 0;
    bool generation_successful = true;
    std::string error_message;
};

/**
 * @brief Advanced Infill Pattern Generator
 * 
 * Generates sophisticated infill patterns using mathematical algorithms.
 * Supports various pattern types with optimization for different priorities
 * (strength, speed, material usage).
 */
class AdvancedInfillGenerator {
public:
    /**
     * @brief Constructor
     */
    AdvancedInfillGenerator();
    
    /**
     * @brief Destructor
     */
    ~AdvancedInfillGenerator();
    
    /**
     * @brief Generate infill pattern for given region
     * @param region Polygon region to fill with infill
     * @param params Infill generation parameters
     * @return Generated infill pattern
     */
    InfillResult generate_infill(const geometry::Polygon& region,
                                const InfillParameters& params);
    
    /**
     * @brief Generate infill for multiple regions
     * @param regions Vector of polygon regions to fill
     * @param params Infill generation parameters  
     * @return Combined infill result
     */
    InfillResult generate_infill_multi(const std::vector<geometry::Polygon>& regions,
                                      const InfillParameters& params);
    
    /**
     * @brief Get list of available infill patterns
     * @return Vector of supported pattern types
     */
    std::vector<InfillPattern> get_available_patterns() const;
    
    // Zone analysis for supercharged adaptive
    struct ZoneAnalysis {
        std::vector<geometry::Polygon> critical_zones;    // High stress areas
        std::vector<geometry::Polygon> strength_zones;    // Medium stress areas  
        std::vector<geometry::Polygon> sparse_zones;      // Low stress areas
        double perimeter_distance = 2.0;                 // Distance from walls considered critical
    };
    
    ZoneAnalysis analyze_strength_zones(const geometry::Polygon& region, const InfillParameters& params);
    
    /**
     * @brief Get human-readable pattern name
     * @param pattern Pattern type
     * @return Display name for pattern
     */
    std::string get_pattern_name(InfillPattern pattern) const;
    
    /**
     * @brief Get pattern description and characteristics
     * @param pattern Pattern type
     * @return Description of pattern properties
     */
    std::string get_pattern_description(InfillPattern pattern) const;
    
    /**
     * @brief Set progress callback for long operations
     * @param callback Function called with progress (0.0 to 1.0)
     */
    void set_progress_callback(std::function<void(double)> callback);

private:
    // Pattern generation methods
    InfillResult generate_grid_infill(const geometry::Polygon& region, const InfillParameters& params);
    InfillResult generate_triangular_infill(const geometry::Polygon& region, const InfillParameters& params);
    InfillResult generate_hexagonal_infill(const geometry::Polygon& region, const InfillParameters& params);
    InfillResult generate_gyroid_infill(const geometry::Polygon& region, const InfillParameters& params);
    InfillResult generate_concentric_infill(const geometry::Polygon& region, const InfillParameters& params);
    InfillResult generate_hilbert_infill(const geometry::Polygon& region, const InfillParameters& params);
    InfillResult generate_voronoi_infill(const geometry::Polygon& region, const InfillParameters& params);
    InfillResult generate_lightning_infill(const geometry::Polygon& region, const InfillParameters& params);
    InfillResult generate_adaptive_infill(const geometry::Polygon& region, const InfillParameters& params);
    InfillResult generate_supercharged_adaptive_infill(const geometry::Polygon& region, const InfillParameters& params);
    
    // Mathematical pattern functions
    std::vector<geometry::Point2D> generate_triangular_grid(const geometry::Polygon& region, double spacing);
    std::vector<geometry::Point2D> generate_hexagonal_grid(const geometry::Polygon& region, double spacing);
    std::vector<geometry::LineSegment2D> generate_gyroid_contours(const geometry::Polygon& region, 
                                                                 double scale, double threshold);
    std::vector<geometry::Point2D> generate_hilbert_curve(const geometry::Polygon& region, int order);
    std::vector<geometry::Point2D> generate_voronoi_seeds(const geometry::Polygon& region, double density);
    
    // Gyroid mathematical functions
    double gyroid_function(double x, double y, double z, double scale);
    std::vector<geometry::LineSegment2D> extract_gyroid_isoline(const geometry::Polygon& region,
                                                               double z_height, double scale, 
                                                               double iso_value);
    
    // Voronoi diagram generation
    struct VoronoiCell {
        geometry::Point2D seed;
        geometry::Polygon cell_boundary;
    };
    
    std::vector<VoronoiCell> generate_voronoi_diagram(const geometry::Polygon& region,
                                                     const std::vector<geometry::Point2D>& seeds);
    std::vector<geometry::LineSegment2D> voronoi_to_infill(const std::vector<VoronoiCell>& cells,
                                                          const InfillParameters& params);
    
    // Lightning infill algorithm
    struct LightningNode {
        geometry::Point2D position;
        std::vector<int> connections;
        bool is_root = false;
    };
    
    std::vector<geometry::LineSegment2D> generate_lightning_tree(const geometry::Polygon& region,
                                                                double density);
    std::vector<LightningNode> create_lightning_nodes(const geometry::Polygon& region, double spacing);
    void connect_lightning_nodes(std::vector<LightningNode>& nodes, const geometry::Polygon& region);
    
    // Adaptive density calculation
    std::vector<std::vector<double>> calculate_stress_field(const geometry::Polygon& region,
                                                           const InfillParameters& params);
    double calculate_density_at_point(const geometry::Point2D& point, 
                                     const std::vector<std::vector<double>>& stress_field,
                                     const InfillParameters& params);
    
    // Utility functions
    std::vector<geometry::LineSegment2D> clip_lines_to_polygon(
        const std::vector<geometry::LineSegment2D>& lines,
        const geometry::Polygon& polygon);
    
    // Helper function for zone analysis
    double point_to_line_distance(const geometry::Point2D& point,
                                 const geometry::Point2D& line_start,
                                 const geometry::Point2D& line_end);
    
    bool point_in_polygon(const geometry::Point2D& point, const geometry::Polygon& polygon);
    
    std::vector<geometry::Point2D> polygon_line_intersections(
        const geometry::LineSegment2D& line,
        const geometry::Polygon& polygon);
    
    void optimize_infill_connectivity(std::vector<geometry::LineSegment2D>& infill_lines,
                                     const InfillParameters& params);
    
    // Quality analysis
    double calculate_pattern_regularity(const std::vector<geometry::LineSegment2D>& lines);
    double calculate_bridging_support(const std::vector<geometry::LineSegment2D>& lines,
                                     const InfillParameters& params);
    double estimate_mechanical_strength(const std::vector<geometry::LineSegment2D>& lines,
                                       InfillPattern pattern);
    
    // Performance optimization
    void enable_parallel_processing(bool enable) { parallel_processing_ = enable; }
    void set_thread_count(int count) { thread_count_ = count; }
    
    // Internal state
    std::function<void(double)> progress_callback_;
    bool parallel_processing_ = true;
    int thread_count_ = 8;
    
    // Caching for expensive operations
    struct PatternCache {
        InfillPattern cached_pattern = InfillPattern::GRID;
        double cached_spacing = 0.0;
        geometry::Polygon cached_region;
        std::vector<geometry::LineSegment2D> cached_result;
        bool cache_valid = false;
    };
    
    PatternCache pattern_cache_;
    void invalidate_cache() { pattern_cache_.cache_valid = false; }
    
    // Error handling
    void set_error(InfillResult& result, const std::string& error);
    void add_warning(const std::string& warning);
    std::vector<std::string> warnings_;
};

/**
 * @brief High-level convenience functions
 */

/**
 * @brief Generate simple grid infill for region
 * @param region Polygon to fill
 * @param spacing Grid line spacing
 * @param density Infill density (0.0 to 1.0)
 * @return Vector of infill line segments
 */
std::vector<geometry::LineSegment2D> generate_simple_grid_infill(
    const geometry::Polygon& region, 
    double spacing = 2.0, 
    double density = 0.2);

/**
 * @brief Generate honeycomb infill for region
 * @param region Polygon to fill
 * @param hexagon_size Size of hexagonal cells
 * @param density Infill density (0.0 to 1.0)
 * @return Vector of infill line segments
 */
std::vector<geometry::LineSegment2D> generate_honeycomb_infill(
    const geometry::Polygon& region,
    double hexagon_size = 3.0,
    double density = 0.2);

/**
 * @brief Generate gyroid infill for region
 * @param region Polygon to fill
 * @param scale Gyroid pattern scale
 * @param density Infill density (0.0 to 1.0)
 * @return Vector of infill line segments
 */
std::vector<geometry::LineSegment2D> generate_gyroid_infill(
    const geometry::Polygon& region,
    double scale = 4.0,
    double density = 0.2);

/**
 * @brief Calculate optimal infill pattern for given requirements
 * @param region Region to analyze
 * @param priority_strength Weight for mechanical strength (0.0 to 1.0)
 * @param priority_speed Weight for print speed (0.0 to 1.0) 
 * @param priority_material Weight for material efficiency (0.0 to 1.0)
 * @return Recommended infill pattern
 */
InfillPattern recommend_infill_pattern(const geometry::Polygon& region,
                                      double priority_strength = 0.5,
                                      double priority_speed = 0.3,
                                      double priority_material = 0.2);

} // namespace infill
} // namespace turbo_snail