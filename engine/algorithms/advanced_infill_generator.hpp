/**
 * @file advanced_infill_generator.hpp
 * @brief Industrial-grade advanced infill pattern generation
 *
 * This module implements professional infill generation algorithms including:
 * - Mathematical gyroid infill with proper 3D connectivity
 * - Hexagonal honeycomb patterns with variable density
 * - 3D infill patterns (cubic, concentric, etc.)
 * - Density-based optimization and adaptive infill
 * - Infill overlap and connection handling
 */

#ifndef ADVANCED_INFILL_GENERATOR_HPP
#define ADVANCED_INFILL_GENERATOR_HPP

#include "../geometry/geometry_types.hpp"
#include "../config/print_config.hpp"
#include "../utils/performance_timer.hpp"
#include "../utils/logging.hpp"
#include <vector>
#include <memory>
#include <functional>
#include <unordered_map>

#ifdef HAVE_CLIPPER2
#include <clipper2/clipper.h>
#endif

namespace turbo_snail {
namespace algorithms {

/**
 * @brief Advanced infill pattern types
 */
enum class InfillPattern {
    LINES = 0,           // Simple parallel lines
    GRID = 1,            // Orthogonal grid pattern
    TRIANGLES = 2,       // Triangular/hexagonal pattern
    CONCENTRIC = 3,      // Concentric contours
    HONEYCOMB = 4,       // Hexagonal honeycomb
    GYROID = 5,          // Mathematical gyroid surface
    CUBIC = 6,           // 3D cubic pattern
    ADAPTIVE = 7,        // Density-adaptive infill
    LIGHTNING = 8,       // Lightning/tree-like infill
    VORONOI = 9,         // Voronoi diagram based
    CROSS = 10,          // Cross-hatch pattern
    ZIGZAG = 11,        // Zigzag pattern
    STAR = 12,           // Star pattern
    SPIRAL = 13,         // Spiral infill
    CUSTOM = 99          // User-defined pattern
};

/**
 * @brief Infill generation configuration
 */
struct InfillGenConfig {
    // Basic infill settings
    InfillPattern pattern = InfillPattern::GYROID;
    double density = 0.20;                  // Infill density (0.0-1.0)
    double line_width = 0.45;               // Infill line width (mm)
    double layer_height = 0.20;             // Layer height for 3D patterns

    // Pattern-specific parameters
    double gyroid_period = 8.0;             // Gyroid wavelength (mm)
    double honeycomb_cell_size = 6.0;       // Honeycomb cell size (mm)
    double cubic_cell_size = 8.0;           // Cubic cell size (mm)
    double concentric_spacing = 2.0;        // Concentric line spacing (mm)

    // Advanced density control
    bool enable_adaptive_density = true;    // Variable density based on stress
    bool enable_gradient_density = false;   // Gradient density from surface to core
    double core_density_factor = 0.5;       // Core density multiplier
    double surface_density_factor = 1.5;   // Surface density multiplier
    double transition_width = 5.0;          // Width of density transition (mm)

    // Overlap and connection settings
    double perimeter_overlap = 0.15;       // Overlap with perimeters (ratio of line width)
    double infill_overlap = 0.1;            // Overlap between infill lines (ratio)
    bool enable_overfill_compensation = true; // Compensate for over-extrusion
    double overfill_factor = 0.95;          // Overfill compensation factor

    // Quality optimization
    bool smooth_infill_joints = true;       // Smooth infill line connections
    double joint_smoothing_radius = 0.5;   // Joint smoothing radius (mm)
    bool remove_short_segments = true;      // Remove very short infill segments
    double min_segment_length = 1.0;        // Minimum segment length (mm)

    // 3D pattern settings
    bool enable_3d_patterns = true;         // Enable 3D infill patterns
    double z_scaling = 1.0;                 // Z-axis scaling for 3D patterns
    bool interlayer_connectivity = true;     // Connect infill between layers
    double connection_strength = 0.8;       // Interlayer connection strength (0.0-1.0)

    // Performance settings
    bool use_gpu_acceleration = false;      // GPU acceleration for complex patterns
    bool use_parallel_processing = true;    // Multi-threaded generation
    int max_threads = 4;                     // Maximum threads
    bool cache_pattern_calculations = true;  // Cache pattern calculations

    // Quality of service settings
    double resolution_multiplier = 1.0;      // Pattern resolution (0.5-2.0)
    bool enable_pattern_optimization = true;  // Optimize pattern for printability
    bool enforce_manifold_geometry = true;    // Ensure watertight geometry

    InfillGenConfig() = default;
};

/**
 * @brief Adaptive infill density zone
 */
struct DensityZone {
    geometry::Point2D center;
    double radius;
    double density_factor;                    // Density multiplier for this zone
    bool is_high_stress;                     // Whether this zone needs more infill

    DensityZone() : radius(0.0), density_factor(1.0), is_high_stress(false) {}
};

/**
 * @brief Infill generation result with detailed information
 */
struct InfillResult {
    std::vector<geometry::Polygons> infill_layers;
    std::vector<std::vector<geometry::LineSegment2D>> infill_segments;
    std::vector<DensityZone> density_zones;

    // Statistics
    double total_infill_length = 0.0;
    double estimated_material_usage = 0.0;
    int total_segments = 0;
    double generation_time_ms = 0.0;
    double density_efficiency = 0.0;        // Actual vs target density

    // Quality metrics
    double connectivity_score = 0.0;        // How well infill connects
    double uniformity_score = 0.0;          // Uniformity of infill distribution
    double printability_score = 0.0;       // Ease of printing

    InfillResult() : total_infill_length(0.0), estimated_material_usage(0.0),
                    total_segments(0), generation_time_ms(0.0), density_efficiency(0.0),
                    connectivity_score(0.0), uniformity_score(0.0), printability_score(0.0) {}
};

/**
 * @brief Industrial-grade advanced infill generator
 *
 * This class implements sophisticated infill generation algorithms that
 * produce production-quality patterns with optimal material usage and
 * structural properties.
 */
class AdvancedInfillGenerator {
public:
    explicit AdvancedInfillGenerator(const InfillGenConfig& config = InfillGenConfig());
    ~AdvancedInfillGenerator();

    // Main generation methods
    InfillResult generate_infill(
        const geometry::Polygons& boundaries,
        double layer_z = 0.0,
        double layer_index = 0.0
    );

    InfillResult generate_multi_layer_infill(
        const geometry::Polygons& boundaries,
        const std::vector<double>& layer_heights
    );

    // Pattern-specific generation methods
    std::vector<geometry::LineSegment2D> generate_gyroid_infill(
        const geometry::Polygons& boundaries,
        double layer_z
    );

    std::vector<geometry::LineSegment2D> generate_honeycomb_infill(
        const geometry::Polygons& boundaries,
        double layer_z
    );

    std::vector<geometry::LineSegment2D> generate_3d_cubic_infill(
        const geometry::Polygons& boundaries,
        double layer_z,
        double layer_index
    );

    std::vector<geometry::LineSegment2D> generate_adaptive_infill(
        const geometry::Polygons& boundaries,
        const std::vector<DensityZone>& zones,
        double layer_z
    );

    // Density analysis and optimization
    std::vector<DensityZone> analyze_density_requirements(
        const geometry::Polygons& boundaries
    );

    std::vector<double> calculate_optimal_density_map(
        const geometry::Polygons& boundaries,
        const std::vector<DensityZone>& zones
    );

    // Advanced infill operations
    std::vector<geometry::LineSegment2D> apply_infill_overlap(
        const std::vector<geometry::LineSegment2D>& segments,
        const geometry::Polygons& perimeters,
        double overlap_ratio
    );

    std::vector<geometry::LineSegment2D> optimize_infill_connectivity(
        const std::vector<geometry::LineSegment2D>& segments
    );

    std::vector<geometry::LineSegment2D> smooth_infill_joints(
        const std::vector<geometry::LineSegment2D>& segments,
        double smoothing_radius
    );

    // Quality analysis
    double calculate_infill_density(
        const std::vector<geometry::LineSegment2D>& segments,
        const geometry::Polygons& boundaries
    );

    double calculate_structural_efficiency(const InfillResult& result);
    bool validate_infill_integrity(const InfillResult& result);

    // Utility methods
    void set_config(const InfillGenConfig& config);
    const InfillGenConfig& get_config() const;
    void set_progress_callback(std::function<void(double)> callback);

    // Statistics and debugging
    void print_generation_report(const InfillResult& result) const;
    std::string get_algorithm_stats() const;
    void enable_debug_mode(bool enable);

private:
    // Core pattern generation algorithms
    std::vector<geometry::LineSegment2D> generate_lines_infill(
        const geometry::Polygons& boundaries,
        double angle,
        double spacing
    );

    std::vector<geometry::LineSegment2D> generate_grid_infill(
        const geometry::Polygons& boundaries,
        double spacing
    );

    std::vector<geometry::LineSegment2D> generate_triangular_infill(
        const geometry::Polygons& boundaries,
        double spacing
    );

    std::vector<geometry::LineSegment2D> generate_concentric_infill(
        const geometry::Polygons& boundaries,
        double spacing
    );

    std::vector<geometry::LineSegment2D> generate_cross_infill(
        const geometry::Polygons& boundaries,
        double spacing,
        double angle_offset
    );

    // Mathematical pattern generation
    std::vector<geometry::LineSegment2D> generate_mathematical_gyroid(
        const geometry::Polygons& boundaries,
        double layer_z,
        double period,
        double amplitude
    );

    std::vector<geometry::LineSegment2D> generate_hexagonal_honeycomb(
        const geometry::Polygons& boundaries,
        double cell_size,
        double wall_thickness
    );

    std::vector<geometry::LineSegment2D> generate_voronoi_infill(
        const geometry::Polygons& boundaries,
        int num_sites
    );

    // 3D pattern generation
    std::vector<geometry::LineSegment2D> generate_interconnected_3d_pattern(
        const std::vector<geometry::LineSegment2D>& base_pattern,
        const std::vector<geometry::LineSegment2D>& previous_layer,
        double connection_strength
    );

    // Adaptive density algorithms
    std::vector<DensityZone> detect_high_stress_zones(
        const geometry::Polygons& boundaries
    );

    std::vector<double> calculate_density_gradient(
        const geometry::Polygons& boundaries,
        double core_density,
        double surface_density,
        double transition_width
    );

    // Clipping and boundary handling
#ifdef HAVE_CLIPPER2
    std::vector<geometry::LineSegment2D> clip_segments_to_boundaries(
        const std::vector<geometry::LineSegment2D>& segments,
        const geometry::Polygons& boundaries
    );
#endif

    std::vector<geometry::LineSegment2D> clip_segments_to_polygon(
        const std::vector<geometry::LineSegment2D>& segments,
        const geometry::Polygon& boundary
    );

    // Quality optimization
    std::vector<geometry::LineSegment2D> remove_short_infill_segments(
        const std::vector<geometry::LineSegment2D>& segments,
        double min_length
    );

    std::vector<geometry::LineSegment2D> optimize_segment_order(
        const std::vector<geometry::LineSegment2D>& segments,
        const geometry::Point2D& start_position
    );

    // Utility functions
    double calculate_infill_spacing(double density, double line_width) const;
    geometry::Point2D calculate_pattern_origin(const geometry::Polygons& boundaries) const;
    std::vector<double> calculate_optimal_angles(double layer_z, double layer_index) const;

    // GPU acceleration methods (if available)
    void initialize_gpu_acceleration();
    void shutdown_gpu_acceleration();
    bool gpu_acceleration_available() const;

    // Progress and threading
    void update_progress(double progress);
    void process_patterns_parallel(
        const std::vector<geometry::Polygons>& boundary_sets,
        std::vector<std::vector<geometry::LineSegment2D>>& results
    );

    // Member variables
    InfillGenConfig config_;
    std::function<void(double)> progress_callback_;
    bool debug_mode_;

    // Performance tracking
    mutable struct {
        size_t patterns_generated = 0;
        size_t segments_created = 0;
        size_t density_zones_created = 0;
        size_t optimization_passes = 0;
        double total_generation_time = 0.0;
        double pattern_generation_time = 0.0;
        double clipping_time = 0.0;
        double optimization_time = 0.0;
    } stats_;

    // Cache for pattern calculations
    std::unordered_map<std::string, std::vector<geometry::LineSegment2D>> pattern_cache_;
    std::vector<geometry::LineSegment2D> previous_layer_segments_;

    // GPU resources (if enabled)
    void* gpu_context_ = nullptr;
    bool gpu_initialized_ = false;

    // Helper methods
    std::vector<geometry::LineSegment2D> generate_hexagon_outline(
        const geometry::Point2D& center,
        double size,
        double thickness
    );

    geometry::Polygons offset_polygons(
        const geometry::Polygons& polygons,
        double offset_distance
    );

    double calculate_polygon_area(const geometry::Polygon& polygon);
    geometry::Point2D calculate_polygon_centroid(const geometry::Polygon& polygon);
    void calculate_bounding_box(
        const geometry::Polygons& polygons,
        geometry::Point2D& min_point,
        geometry::Point2D& max_point
    );

    std::vector<geometry::LineSegment2D> rotate_segments(
        const std::vector<geometry::LineSegment2D>& segments,
        double angle
    );
};

// Factory functions for common configurations
InfillGenConfig create_strength_infill_config();
InfillGenConfig create_lightweight_infill_config();
InfillGenConfig create_balanced_infill_config();
InfillGenConfig create_visual_infill_config();
InfillGenConfig create_engineering_infill_config();

// Utility functions
double calculate_optimal_infill_density(const geometry::Polygons& boundaries, const std::string& usage_type);
std::vector<geometry::Point2D> generate_voronoi_sites(const geometry::Polygons& boundaries, int num_sites);
double estimate_infill_print_time(const std::vector<geometry::LineSegment2D>& segments, double print_speed);
bool validate_infill_configuration(const InfillGenConfig& config);

} // namespace algorithms
} // namespace turbo_snail

#endif // ADVANCED_INFILL_GENERATOR_HPP