/**
 * @file professional_perimeter_generator.hpp
 * @brief Industrial-grade perimeter generation with Clipper2 integration
 *
 * This module implements professional perimeter generation algorithms including:
 * - Advanced Clipper2 integration for precise polygon offsetting
 * - Seam hiding and optimization for visual quality
 * - External/internal perimeter differentiation
 * - Complex geometry handling with holes and islands
 * - Adaptive width compensation and calibration
 */

#ifndef PROFESSIONAL_PERIMETER_GENERATOR_HPP
#define PROFESSIONAL_PERIMETER_GENERATOR_HPP

#include "../geometry/geometry_types.hpp"
#include "../config/print_config.hpp"
#include "../utils/performance_timer.hpp"
#include "../utils/logging.hpp"
#include <vector>
#include <memory>
#include <functional>

#ifdef HAVE_CLIPPER2
#include <clipper2/clipper.h>
#endif

namespace turbo_snail {
namespace algorithms {

/**
 * @brief Configuration for professional perimeter generation
 */
struct PerimeterGenConfig {
    // Basic perimeter settings
    int external_perimeter_count = 1;
    int internal_perimeter_count = 2;
    double external_perimeter_width = 0.45;
    double internal_perimeter_width = 0.45;

    // Advanced offsetting
    double external_offset_correction = 0.98;  // External perimeter scaling factor
    double internal_offset_correction = 1.0;   // Internal perimeter scaling factor
    double min_perimeter_length = 1.0;        // Minimum perimeter length (mm)
    double hole_area_threshold = 1.0;         // Minimum hole area (mm²)

    // Seam placement and hiding
    enum class SeamStrategy {
        NEAREST,         // Place seam near previous position
        RANDOM,          // Random seam placement
        HIDDEN,          // Hide seams at concave corners
        ALIGNED,         // Align seams across layers
        CUSTOM           // Custom seam placement function
    };

    SeamStrategy seam_strategy = SeamStrategy::HIDDEN;
    double seam_corner_pref = 0.8;              // Preference for corner seams (0.0-1.0)
    double seam_gap_distance = 2.0;             // Minimum distance between seams (mm)
    bool enable_seam_staggering = true;        // Stagger seams between perimeters

    // Clipper2 specific settings
    double clipper_tolerance = 1e-6;
    double clipper_miter_limit = 2.0;
    bool use_clipper_arcs = true;
    int clipper_precision = 6;

    // Quality optimization
    bool enable_adaptive_width = true;         // Adaptive line width based on curvature
    double adaptive_width_factor = 0.1;        // Adaptive width variation (±%)
    bool smooth_perimeter_joints = true;       // Smooth sharp perimeter transitions
    double joint_smoothing_angle = 15.0;       // Angle for joint smoothing (degrees)
    bool remove_degenerate_perimeters = true;  // Remove very small perimeters

    // Performance settings
    bool use_parallel_processing = true;
    int max_threads = 4;
    bool cache_perimeter_calculations = true;

    // Advanced features
    bool detect_thin_walls = true;             // Detect and handle thin walls
    double thin_wall_threshold = 1.0;         // Threshold for thin wall detection (mm)
    bool enable_overhang_compensation = true;  // Compensate for overhangs in perimeters
    double overhang_angle_threshold = 60.0;    // Overhang compensation angle (degrees)

    PerimeterGenConfig() = default;
};

/**
 * @brief Perimeter generation result with detailed information
 */
struct PerimeterResult {
    std::vector<geometry::Polygons> external_perimeters;
    std::vector<geometry::Polygons> internal_perimeters;
    std::vector<geometry::Polygons> all_perimeters;
    std::vector<geometry::Point2D> seam_positions;
    std::vector<geometry::Point2D> external_seams;
    std::vector<geometry::Point2D> internal_seams;

    // Statistics
    double total_perimeter_length = 0.0;
    int total_perimeter_count = 0;
    int seam_count = 0;
    double generation_time_ms = 0.0;
    double adaptation_score = 0.0;

    // Quality metrics
    double average_seam_quality = 0.0;       // 0.0-1.0, higher is better
    double width_consistency = 0.0;           // 0.0-1.0, higher is better
    double geometric_accuracy = 0.0;          // 0.0-1.0, higher is better

    PerimeterResult() : total_perimeter_length(0.0), total_perimeter_count(0),
                      seam_count(0), generation_time_ms(0.0), adaptation_score(0.0),
                      average_seam_quality(0.0), width_consistency(0.0),
                      geometric_accuracy(0.0) {}
};

/**
 * @brief Seam placement analysis
 */
struct SeamAnalysis {
    geometry::Point2D optimal_position;
    double visibility_score;      // How visible the seam would be (0.0-1.0)
    double corner_score;          // Preference for corner placement (0.0-1.0)
    double continuity_score;     // Continuity with previous seams (0.0-1.0)
    bool is_corner = false;
    double angle_degrees;         // Corner angle if applicable

    SeamAnalysis() : visibility_score(0.0), corner_score(0.0),
                   continuity_score(0.0), is_corner(false), angle_degrees(0.0) {}
};

/**
 * @brief Industrial-grade professional perimeter generator
 *
 * This class implements advanced perimeter generation algorithms using
 * Clipper2 for precise geometric operations and sophisticated
 * seam placement algorithms for professional-quality results.
 */
class ProfessionalPerimeterGenerator {
public:
    explicit ProfessionalPerimeterGenerator(const PerimeterGenConfig& config = PerimeterGenConfig());
    ~ProfessionalPerimeterGenerator();

    // Main generation methods
    PerimeterResult generate_perimeters(
        const geometry::Polygons& input_contours,
        const geometry::Point2D& previous_position = geometry::Point2D(0, 0)
    );

    PerimeterResult generate_layer_perimeters(
        const geometry::Polygons& input_contours,
        double layer_height,
        const geometry::Point2D& previous_position = geometry::Point2D(0, 0)
    );

    // Advanced perimeter operations
    geometry::Polygons generate_external_perimeters(
        const geometry::Polygons& input_contours,
        int count = 1
    );

    geometry::Polygons generate_internal_perimeters(
        const geometry::Polygons& input_contours,
        int count = 2
    );

    geometry::Polygons generate_adaptive_perimeters(
        const geometry::Polygons& input_contours,
        const std::vector<double>& adaptive_widths
    );

    // Seam optimization methods
    std::vector<geometry::Point2D> optimize_seam_placement(
        const geometry::Polygons& perimeters,
        const geometry::Point2D& previous_position
    );

    SeamAnalysis analyze_seam_placement(
        const geometry::Polygon& perimeter,
        const geometry::Point2D& candidate_position,
        const geometry::Point2D& previous_position
    );

    geometry::Point2D find_optimal_seam(
        const geometry::Polygon& perimeter,
        const geometry::Point2D& previous_position
    );

    // Quality analysis and validation
    std::vector<double> calculate_width_variation(
        const geometry::Polygons& perimeters,
        double nominal_width
    );

    double calculate_perimeter_quality_score(const PerimeterResult& result);
    bool validate_perimeter_integrity(const geometry::Polygons& perimeters);

    // Utility and configuration methods
    void set_config(const PerimeterGenConfig& config);
    const PerimeterGenConfig& get_config() const;
    void set_progress_callback(std::function<void(double)> callback);

    // Statistics and debugging
    void print_generation_report(const PerimeterResult& result) const;
    std::string get_algorithm_stats() const;
    void enable_debug_mode(bool enable);

private:
    // Core Clipper2-based algorithms
#ifdef HAVE_CLIPPER2
    Clipper2Lib::Paths64 convert_to_clipper_paths(const geometry::Polygons& polygons) const;
    geometry::Polygons convert_from_clipper_paths(const Clipper2Lib::Paths64& clipper_paths) const;

    geometry::Polygons clipper_offset_paths(
        const Clipper2Lib::Paths64& input_paths,
        double offset_distance,
        bool external_perimeter = false
    );

    Clipper2Lib::JoinType get_clipper_join_type() const;
    Clipper2Lib::EndType get_clipper_end_type(bool is_closed) const;
#endif

    // Advanced perimeter generation
    std::vector<geometry::Polygons> generate_perimeter_sets(
        const geometry::Polygons& input_contours,
        int external_count,
        int internal_count
    );

    geometry::Polygons handle_thin_walls(
        const geometry::Polygons& perimeters,
        double threshold
    );

    geometry::Polygons apply_overhang_compensation(
        const geometry::Polygons& perimeters,
        double layer_height,
        double threshold_angle
    );

    geometry::Polygons apply_adaptive_width(
        const geometry::Polygons& perimeters,
        double adaptive_factor
    );

    geometry::Polygons smooth_perimeter_joints(
        const geometry::Polygons& perimeters,
        double smoothing_angle
    );

    // Seam placement algorithms
    std::vector<geometry::Point2D> place_hidden_seams(
        const geometry::Polygons& perimeters,
        const geometry::Point2D& previous_position
    );

    std::vector<geometry::Point2D> place_aligned_seams(
        const geometry::Polygons& perimeters,
        const geometry::Point2D& previous_position
    );

    std::vector<geometry::Point2D> place_random_seams(
        const geometry::Polygons& perimeters
    );

    std::vector<geometry::Point2D> place_nearest_seams(
        const geometry::Polygons& perimeters,
        const geometry::Point2D& previous_position
    );

    // Corner detection and analysis
    std::vector<size_t> detect_corners(const geometry::Polygon& perimeter, double angle_threshold) const;
    double calculate_corner_angle(const geometry::Polygon& perimeter, size_t vertex_index) const;
    bool is_concave_corner(const geometry::Polygon& perimeter, size_t vertex_index) const;

    // Quality metrics and analysis
    double calculate_perimeter_width_consistency(const geometry::Polygons& perimeters) const;
    double calculate_seam_visibility(const geometry::Point2D& seam, const geometry::Polygon& perimeter) const;
    double calculate_geometric_accuracy(const geometry::Polygons& original, const geometry::Polygons& generated) const;

    // Utility methods
    void remove_degenerate_polygons(geometry::Polygons& polygons, double min_area) const;
    void clean_perimeter_geometry(geometry::Polygons& perimeters) const;
    void validate_input_contours(const geometry::Polygons& contours) const;

    // Progress and threading
    void update_progress(double progress);
    void process_perimeters_parallel(
        const std::vector<geometry::Polygons>& perimeter_sets,
        std::vector<std::vector<geometry::Point2D>>& seam_results
    );

    // Member variables
    PerimeterGenConfig config_;
    std::function<void(double)> progress_callback_;
    bool debug_mode_;

    // Performance tracking
    mutable struct {
        size_t perimeters_generated = 0;
        size_t seams_optimized = 0;
        size_t corners_detected = 0;
        size_t thin_walls_handled = 0;
        double total_generation_time = 0.0;
        double clipper_processing_time = 0.0;
        double seam_optimization_time = 0.0;
    } stats_;

    // Previous seam positions for continuity
    std::vector<geometry::Point2D> previous_seams_;
};

// Factory functions for common configurations
PerimeterGenConfig create_quality_perimeter_config();
PerimeterGenConfig create_speed_perimeter_config();
PerimeterGenConfig create_strength_perimeter_config();
PerimeterGenConfig create_visual_perimeter_config();

// Utility functions
double calculate_optimal_perimeter_width(double nozzle_diameter, double layer_height);
std::vector<double> calculate_adaptive_widths(const geometry::Polygons& contours, double base_width);
bool validate_perimeter_configuration(const PerimeterGenConfig& config);
geometry::Point2D find_best_seam_position(const geometry::Polygon& perimeter, const std::vector<geometry::Point2D>& candidates);

} // namespace algorithms
} // namespace turbo_snail

#endif // PROFESSIONAL_PERIMETER_GENERATOR_HPP