/**
 * @file arc_welder.cpp
 * @brief Implementation of industrial-grade arc welding algorithm
 */

#include "arc_welder.hpp"
#include <algorithm>
#include <limits>
#include <stdexcept>
#include <cmath>
#include <unordered_set>
#include <thread>
#include <mutex>

namespace turbo_snail {
namespace algorithms {

// Helper constants
constexpr double PI = 3.14159265358979323846;
constexpr double DEG_TO_RAD = PI / 180.0;
constexpr double RAD_TO_DEG = 180.0 / PI;
constexpr double EPSILON = 1e-10;

// =============================================================================
// ArcWelder Implementation
// =============================================================================

ArcWelder::ArcWelder(const ArcWeldConfig& config)
    : config_(config), debug_mode_(false) {

    // Initialize validation context
    validation_context_.max_radius_error = config_.arc_tolerance;
    validation_context_.max_positional_error = config_.arc_tolerance;
    validation_context_.max_continuity_error = config_.continuity_tolerance;

    // Initialize acceleration structures if needed
    if (config_.use_parallel_processing) {
        initialize_acceleration_structures();
    }

    LOG_INFO("ArcWelder initialized with strategy: " +
             std::to_string(static_cast<int>(config_.fitting_strategy)));
}

ArcWelder::~ArcWelder() {
    cleanup_acceleration_structures();
}

// =============================================================================
// Main Welding Methods
// =============================================================================

ArcWeldResult ArcWelder::weld_arcs(
    const std::vector<geometry::PathSegment>& toolpath,
    const geometry::Layers& layers) {

    PerformanceTimer timer;
    ArcWeldResult result;

    LOG_DEBUG("Starting arc welding for toolpath with " + std::to_string(toolpath.size()) + " segments");

    try {
        // Detect corners in the toolpath
        auto corners = detect_corners(toolpath, config_.corner_threshold);
        stats_.corners_detected = corners.size();

        // Fit arcs to corners
        std::vector<ArcSegment> arc_segments;
        for (const auto& corner : corners) {
            auto arc = fit_arc_to_corner(corner, config_.smoothing_factor);
            if (validate_arc_geometry(arc)) {
                arc_segments.push_back(arc);
                stats_.arcs_generated++;
            }
        }

        // Optimize arc sequence
        if (config_.enable_arc_merging) {
            arc_segments = merge_consecutive_arcs(arc_segments, config_.arc_tolerance);
        }

        if (config_.enable_arc_pruning) {
            arc_segments = prune_unnecessary_arcs(arc_segments, config_.min_arc_length);
        }

        // Generate optimized path
        result.arc_segments = arc_segments;
        result.corner_count = corners.size();
        result.arc_count = arc_segments.size();

        // Calculate quality metrics
        result.smoothness_improvement = calculate_smoothness_score(arc_segments, toolpath);
        result.accuracy_score = calculate_geometric_accuracy(arc_segments, toolpath);

        // Calculate path statistics
        result.total_path_length = calculate_total_path_length(toolpath);
        result.path_length_reduction = calculate_path_length_reduction(arc_segments, toolpath);

        // Calculate generation time
        result.generation_time_ms = timer.elapsed_milliseconds();
        stats_.total_generation_time += result.generation_time_ms;

        LOG_INFO("Arc welding completed: " + std::to_string(result.arc_count) +
                " arcs generated from " + std::to_string(result.corner_count) + " corners");

    } catch (const std::exception& e) {
        LOG_ERROR("Arc welding failed: " + std::string(e.what()));
        result.generation_time_ms = timer.elapsed_milliseconds();
    }

    update_progress(1.0);
    return result;
}

ArcWeldResult ArcWelder::weld_layer_arcs(
    const std::vector<geometry::PathSegment>& layer_toolpath,
    double layer_height,
    size_t layer_index) {

    // Layer-specific arc welding with height-aware optimizations
    ArcWeldResult result = weld_arcs(layer_toolpath, {});

    // Apply layer-specific adjustments
    for (auto& arc : result.arc_segments) {
        // Adjust arc parameters based on layer height
        arc.feed_rate *= (1.0 + layer_height * 0.1); // Speed adjustment for layer height
    }

    return result;
}

// =============================================================================
// Corner Detection and Analysis
// =============================================================================

std::vector<PathCorner> ArcWelder::detect_corners(
    const std::vector<geometry::PathSegment>& toolpath,
    double angle_threshold) {

    std::vector<PathCorner> corners;

    if (toolpath.size() < 2) return corners;

    for (size_t i = 1; i < toolpath.size() - 1; ++i) {
        const auto& prev_segment = toolpath[i - 1];
        const auto& curr_segment = toolpath[i];
        const auto& next_segment = toolpath[i + 1];

        // Calculate incoming and outgoing directions
        geometry::Point3D incoming_dir = (curr_segment.start - prev_segment.start).normalized();
        geometry::Point3D outgoing_dir = (next_segment.end - curr_segment.start).normalized();

        // Calculate corner angle
        double dot_product = incoming_dir.dot(outgoing_dir);
        dot_product = std::max(-1.0, std::min(1.0, dot_product)); // Clamp to [-1, 1]
        double angle = std::acos(dot_product) * RAD_TO_DEG;

        // Check if angle exceeds threshold
        if (angle >= angle_threshold) {
            PathCorner corner;
            corner.position = curr_segment.start;
            corner.incoming_direction = incoming_dir;
            corner.outgoing_direction = outgoing_dir;
            corner.corner_angle = angle;
            corner.curvature = calculate_local_curvature(curr_segment.start,
                {prev_segment.start, curr_segment.start, next_segment.end});
            corner.required_smoothness = calculate_required_smoothness(angle);

            corners.push_back(corner);
        }
    }

    return corners;
}

PathCorner ArcWelder::analyze_corner(
    const geometry::Point3D& corner_point,
    const geometry::Point3D& incoming_direction,
    const geometry::Point3D& outgoing_direction) {

    PathCorner corner;
    corner.position = corner_point;
    corner.incoming_direction = incoming_direction.normalized();
    corner.outgoing_direction = outgoing_direction.normalized();

    // Calculate corner angle
    double dot_product = corner.incoming_direction.dot(corner.outgoing_direction);
    dot_product = std::max(-1.0, std::min(1.0, dot_product));
    corner.corner_angle = std::acos(dot_product) * RAD_TO_DEG;

    // Calculate curvature (simplified)
    geometry::Point3D bisector = (corner.incoming_direction + corner.outgoing_direction).normalized();
    corner.curvature = 2.0 * std::sin(corner.corner_angle * 0.5 * DEG_TO_RAD);

    corner.required_smoothness = calculate_required_smoothness(corner.corner_angle);

    return corner;
}

// =============================================================================
// Arc Fitting Methods
// =============================================================================

ArcSegment ArcWelder::fit_arc_to_corner(
    const PathCorner& corner,
    double smoothing_factor) {

    PerformanceTimer timer;
    ArcSegment arc;

    switch (config_.fitting_strategy) {
        case FittingStrategy::TANGENT_ARC:
            arc = fit_tangent_arc(corner, smoothing_factor);
            break;
        case FittingStrategy::CURVATURE_BASED:
            arc = fit_curvature_based_arc(corner.position,
                                       corner.position + corner.outgoing_direction * 10.0,
                                       corner.position + corner.incoming_direction * 10.0);
            break;
        case FittingStrategy::ERROR_MINIMIZATION:
            // For error minimization, we need more context points
            arc = fit_error_minimizing_arc({
                corner.position + corner.incoming_direction * -5.0,
                corner.position,
                corner.position + corner.outgoing_direction * 5.0
            }, config_.arc_tolerance);
            break;
        case FittingStrategy::HYBRID:
        default:
            arc = fit_hybrid_arc(corner, smoothing_factor);
            break;
    }

    // Apply optimization based on mode
    optimize_arc_for_mode(arc, config_.optimization_mode);

    // Validate the arc
    if (!validate_arc_geometry(arc)) {
        LOG_WARNING("Generated arc failed validation, using fallback");
        arc = create_fallback_arc(corner);
    }

    arc.fitting_error = calculate_fitting_error(arc, corner.position);
    arc.smoothness_score = calculate_arc_smoothness(arc);

    stats_.fitting_operations++;
    stats_.fitting_time += timer.elapsed_milliseconds();

    return arc;
}

std::vector<ArcSegment> ArcWelder::fit_arcs_to_path(
    const std::vector<geometry::PathSegment>& toolpath,
    FittingStrategy strategy) {

    std::vector<ArcSegment> arcs;
    auto corners = detect_corners(toolpath, config_.corner_threshold);

    for (const auto& corner : corners) {
        auto arc = fit_arc_to_corner(corner, config_.smoothing_factor);
        if (validate_arc_geometry(arc)) {
            arcs.push_back(arc);
        }
    }

    return arcs;
}

// =============================================================================
// Path Optimization Methods
// =============================================================================

ArcWeldResult ArcWelder::optimize_path_with_arcs(
    const std::vector<geometry::PathSegment>& original_path,
    OptimizationMode mode) {

    ArcWeldResult result;

    // Fit arcs to the path
    auto arcs = fit_arcs_to_path(original_path, config_.fitting_strategy);

    // Apply optimization based on mode
    for (auto& arc : arcs) {
        optimize_arc_for_mode(arc, mode);
    }

    // Merge and prune arcs
    if (config_.enable_arc_merging) {
        arcs = merge_consecutive_arcs(arcs, config_.arc_tolerance);
    }

    if (config_.enable_arc_pruning) {
        arcs = prune_unnecessary_arcs(arcs, config_.min_arc_length);
    }

    result.arc_segments = arcs;
    result.arc_count = arcs.size();

    // Calculate quality metrics
    result.smoothness_improvement = calculate_smoothness_score(arcs, original_path);
    result.accuracy_score = calculate_geometric_accuracy(arcs, original_path);

    return result;
}

std::vector<ArcSegment> ArcWelder::merge_consecutive_arcs(
    const std::vector<ArcSegment>& arcs,
    double merge_tolerance) {

    if (arcs.size() < 2) return arcs;

    std::vector<ArcSegment> merged;
    merged.push_back(arcs[0]);

    for (size_t i = 1; i < arcs.size(); ++i) {
        const auto& current = arcs[i];
        const auto& last = merged.back();

        // Check if arcs can be merged
        if (arcs_are_compatible(last, current, merge_tolerance)) {
            // Merge arcs
            ArcSegment merged_arc = merge_two_arcs(last, current);
            merged.back() = merged_arc;
        } else {
            merged.push_back(current);
        }
    }

    return merged;
}

std::vector<ArcSegment> ArcWelder::prune_unnecessary_arcs(
    const std::vector<ArcSegment>& arcs,
    double min_length) {

    std::vector<ArcSegment> pruned;

    for (const auto& arc : arcs) {
        double arc_length = calculate_arc_length(arc);

        // Keep arc if it meets minimum length requirement
        if (arc_length >= min_length) {
            pruned.push_back(arc);
        }
    }

    return pruned;
}

// =============================================================================
// G-code Generation
// =============================================================================

std::string ArcWelder::generate_arc_gcode(const ArcSegment& arc) const {
    std::stringstream gcode;

    // Determine G-code command
    std::string command = (arc.direction == ArcDirection::CLOCKWISE) ? "G2" : "G3";

    // Format endpoints
    gcode << command << " ";
    gcode << "X" << std::fixed << std::setprecision(3) << arc.end.x << " ";
    gcode << "Y" << std::fixed << std::setprecision(3) << arc.end.y << " ";

    // Add Z coordinate if not in XY plane
    if (arc.plane != ArcPlane::XY_PLANE) {
        gcode << "Z" << std::fixed << std::setprecision(3) << arc.end.z << " ";
    }

    // Add center point (I, J, K offsets)
    geometry::Point3D center_offset = arc.center - arc.start;
    gcode << "I" << std::fixed << std::setprecision(3) << center_offset.x << " ";
    gcode << "J" << std::fixed << std::setprecision(3) << center_offset.y << " ";

    if (arc.plane != ArcPlane::XY_PLANE) {
        gcode << "K" << std::fixed << std::setprecision(3) << center_offset.z << " ";
    }

    // Add feed rate
    gcode << "F" << std::fixed << std::setprecision(1) << arc.feed_rate;

    return gcode.str();
}

std::vector<std::string> ArcWelder::generate_arc_gcode_batch(
    const std::vector<ArcSegment>& arcs) const {

    std::vector<std::string> gcode_lines;

    for (const auto& arc : arcs) {
        gcode_lines.push_back(generate_arc_gcode(arc));
    }

    return gcode_lines;
}

// =============================================================================
// Motion Planning for Arcs
// =============================================================================

double ArcWelder::calculate_arc_feedrate(
    const ArcSegment& arc,
    double base_feedrate,
    double max_acceleration) {

    if (!config_.enable_adaptive_feedrate) {
        return base_feedrate;
    }

    // Calculate centripetal acceleration
    double centripetal_acc = calculate_centripetal_acceleration(arc, base_feedrate);

    // Reduce feed rate if centripetal acceleration is too high
    if (centripetal_acc > max_acceleration) {
        double max_safe_feedrate = base_feedrate * std::sqrt(max_acceleration / centripetal_acc);
        return max_safe_feedrate * config_.arc_feedrate_multiplier;
    }

    return base_feedrate * config_.arc_feedrate_multiplier;
}

std::vector<double> ArcWelder::calculate_arc_acceleration_profile(
    const ArcSegment& arc,
    double entry_speed,
    double exit_speed,
    double max_acceleration) {

    std::vector<double> profile;
    double arc_length = calculate_arc_length(arc);

    // Simple trapezoidal acceleration profile
    double acceleration_distance = 0.5 * (exit_speed * exit_speed - entry_speed * entry_speed) / max_acceleration;

    if (acceleration_distance > arc_length * 0.5) {
        // Triangular profile (not enough distance for full acceleration)
        acceleration_distance = arc_length * 0.5;
    }

    // Generate profile points
    int num_points = static_cast<int>(arc_length);
    for (int i = 0; i < num_points; ++i) {
        double position = static_cast<double>(i) / static_cast<double>(num_points);
        double speed;

        if (position < acceleration_distance / arc_length) {
            // Acceleration phase
            speed = entry_speed + (exit_speed - entry_speed) * position / (acceleration_distance / arc_length);
        } else if (position > 1.0 - acceleration_distance / arc_length) {
            // Deceleration phase
            double decel_position = (position - (1.0 - acceleration_distance / arc_length)) / (acceleration_distance / arc_length);
            speed = exit_speed + (exit_speed - entry_speed) * (1.0 - decel_position);
        } else {
            // Constant speed phase
            speed = exit_speed;
        }

        profile.push_back(speed);
    }

    return profile;
}

// =============================================================================
// Quality Assessment
// =============================================================================

double ArcWelder::calculate_fitting_error(
    const ArcSegment& arc,
    const geometry::Point3D& target_point) {

    // Calculate distance from target point to arc
    double distance_to_center = target_point.distance_to(arc.center);
    return std::abs(distance_to_center - arc.radius);
}

double ArcWelder::calculate_smoothness_score(
    const std::vector<ArcSegment>& arcs,
    const std::vector<geometry::PathSegment>& original_path) {

    if (arcs.empty()) return 0.0;

    double total_smoothness = 0.0;

    for (const auto& arc : arcs) {
        total_smoothness += arc.smoothness_score;
    }

    return total_smoothness / static_cast<double>(arcs.size());
}

double ArcWelder::assess_corner_quality(
    const PathCorner& corner,
    const ArcSegment& fitted_arc) {

    // Assess how well the arc fits the corner
    double fitting_quality = 1.0 - (fitted_arc.fitting_error / config_.arc_tolerance);
    fitting_quality = std::max(0.0, std::min(1.0, fitting_quality));

    // Assess smoothness improvement
    double smoothness_improvement = 1.0 - (corner.corner_angle / 180.0);

    // Combine metrics
    return (fitting_quality * 0.6 + smoothness_improvement * 0.4);
}

// =============================================================================
// Validation Methods
// =============================================================================

bool ArcWelder::validate_arc_geometry(const ArcSegment& arc) {
    if (!config_.validate_arcs) return true;

    // Check radius bounds
    if (arc.radius < config_.min_arc_radius || arc.radius > config_.max_arc_radius) {
        return false;
    }

    // Check arc length
    double arc_length = calculate_arc_length(arc);
    if (arc_length < config_.min_arc_length) {
        return false;
    }

    // Check center distance
    double start_to_center = arc.start.distance_to(arc.center);
    double end_to_center = arc.end.distance_to(arc.center);

    if (std::abs(start_to_center - arc.radius) > validation_context_.max_radius_error ||
        std::abs(end_to_center - arc.radius) > validation_context_.max_radius_error) {
        return false;
    }

    // Check angle validity
    double angle_span = std::abs(arc.end_angle - arc.start_angle);
    if (angle_span < EPSILON || angle_span > 2.0 * PI) {
        return false;
    }

    return true;
}

bool ArcWelder::check_path_continuity(const std::vector<ArcSegment>& arcs) {
    if (arcs.size() < 2) return true;

    for (size_t i = 1; i < arcs.size(); ++i) {
        const auto& prev = arcs[i - 1];
        const auto& curr = arcs[i];

        // Check endpoint continuity
        double distance = prev.end.distance_to(curr.start);
        if (distance > validation_context_.max_continuity_error) {
            return false;
        }
    }

    return true;
}

bool ArcWelder::verify_motion_constraints(const ArcSegment& arc, double max_acceleration) {
    double max_feasible_speed = std::sqrt(max_acceleration * arc.radius);
    return arc.feed_rate <= max_feasible_speed;
}

// =============================================================================
// Configuration and Utility Methods
// =============================================================================

void ArcWelder::set_config(const ArcWeldConfig& config) {
    config_ = config;
    validation_context_.max_radius_error = config_.arc_tolerance;
    validation_context_.max_positional_error = config_.arc_tolerance;
    validation_context_.max_continuity_error = config_.continuity_tolerance;
}

const ArcWeldConfig& ArcWelder::get_config() const {
    return config_;
}

void ArcWelder::set_progress_callback(std::function<void(double)> callback) {
    progress_callback_ = callback;
}

// =============================================================================
// Statistics and Debugging
// =============================================================================

void ArcWelder::print_welding_report(const ArcWeldResult& result) const {
    std::cout << "=== Arc Welding Report ===" << std::endl;
    std::cout << "Arcs generated: " << result.arc_count << std::endl;
    std::cout << "Corners processed: " << result.corner_count << std::endl;
    std::cout << "Total path length: " << result.total_path_length << " mm" << std::endl;
    std::cout << "Smoothness improvement: " << (result.smoothness_improvement * 100.0) << "%" << std::endl;
    std::cout << "Accuracy score: " << (result.accuracy_score * 100.0) << "%" << std::endl;
    std::cout << "Generation time: " << result.generation_time_ms << " ms" << std::endl;
    std::cout << "========================" << std::endl;
}

std::string ArcWelder::get_algorithm_stats() const {
    std::stringstream ss;
    ss << "ArcWelder Statistics:\n";
    ss << "  Arcs generated: " << stats_.arcs_generated << "\n";
    ss << "  Corners detected: " << stats_.corners_detected << "\n";
    ss << "  Fitting operations: " << stats_.fitting_operations << "\n";
    ss << "  Optimization passes: " << stats_.optimization_passes << "\n";
    ss << "  Total generation time: " << stats_.total_generation_time << " ms\n";
    ss << "  Fitting time: " << stats_.fitting_time << " ms\n";
    ss << "  Optimization time: " << stats_.optimization_time << " ms\n";
    ss << "  Validation time: " << stats_.validation_time << " ms";
    return ss.str();
}

void ArcWelder::enable_debug_mode(bool enable) {
    debug_mode_ = enable;
}

// =============================================================================
// Export and Analysis
// =============================================================================

std::vector<ArcSegment> ArcWelder::get_optimized_arcs() const {
    // This would typically return cached results
    return std::vector<ArcSegment>();
}

std::map<ArcDirection, size_t> ArcWelder::get_arc_direction_stats() const {
    std::map<ArcDirection, size_t> stats;
    // This would typically return cached statistics
    return stats;
}

std::vector<double> ArcWelder::get_smoothness_profile() const {
    // This would typically return cached smoothness data
    return std::vector<double>();
}

// =============================================================================
// Private Implementation Methods
// =============================================================================

ArcSegment ArcWelder::fit_tangent_arc(
    const PathCorner& corner,
    double smoothing_factor) {

    ArcSegment arc;

    // Calculate bisector direction
    geometry::Point3D bisector = (corner.incoming_direction + corner.outgoing_direction).normalized();

    // Calculate arc radius based on corner angle and smoothing factor
    arc.radius = std::tan(corner.corner_angle * 0.5 * DEG_TO_RAD) * smoothing_factor * 10.0;
    arc.radius = std::max(config_.min_arc_radius, std::min(config_.max_arc_radius, arc.radius));

    // Calculate arc center
    double offset_distance = arc.radius / std::tan(corner.corner_angle * 0.5 * DEG_TO_RAD);
    arc.center = corner.position + bisector * offset_distance;

    // Calculate start and end points
    geometry::Point3D perpendicular = geometry::Point3D(-bisector.y, bisector.x, 0).normalized();
    arc.start = corner.position - perpendicular * arc.radius;
    arc.end = corner.position + perpendicular * arc.radius;

    // Calculate angles
    arc.start_angle = std::atan2(arc.start.y - arc.center.y, arc.start.x - arc.center.x);
    arc.end_angle = std::atan2(arc.end.y - arc.center.y, arc.end.x - arc.center.x);

    // Determine direction
    double cross_product = bisector.x * perpendicular.y - bisector.y * perpendicular.x;
    arc.direction = (cross_product > 0) ? ArcDirection::COUNTER_CLOCKWISE : ArcDirection::CLOCKWISE;

    // Set plane
    arc.plane = config_.default_plane;

    // Set default motion parameters
    arc.feed_rate = 50.0; // Default feed rate
    arc.acceleration = config_.max_acceleration;

    return arc;
}

ArcSegment ArcWelder::fit_curvature_based_arc(
    const geometry::Point3D& start,
    const geometry::Point3D& end,
    const geometry::Point3D& control_point) {

    ArcSegment arc;

    // Calculate radius based on curvature
    double chord_length = start.distance_to(end);
    double sagitta = calculate_sagitta(start, end, control_point);
    arc.radius = (chord_length * chord_length + 4 * sagitta * sagitta) / (8 * sagitta);
    arc.radius = std::max(config_.min_arc_radius, std::min(config_.max_arc_radius, arc.radius));

    // Calculate center point
    geometry::Point3D midpoint = (start + end) * 0.5;
    geometry::Point3D direction = (end - start).normalized();
    geometry::Point3D perpendicular = geometry::Point3D(-direction.y, direction.x, 0).normalized();

    double center_distance = std::sqrt(arc.radius * arc.radius - (chord_length * 0.5) * (chord_length * 0.5));
    arc.center = midpoint + perpendicular * center_distance;

    // Set arc properties
    arc.start = start;
    arc.end = end;
    arc.start_angle = std::atan2(start.y - arc.center.y, start.x - arc.center.x);
    arc.end_angle = std::atan2(end.y - arc.center.y, end.x - arc.center.x);
    arc.direction = ArcDirection::COUNTER_CLOCKWISE;
    arc.plane = config_.default_plane;

    // Set default motion parameters
    arc.feed_rate = 50.0;
    arc.acceleration = config_.max_acceleration;

    return arc;
}

ArcSegment ArcWelder::fit_error_minimizing_arc(
    const std::vector<geometry::Point3D>& points,
    double tolerance) {

    // Simplified error minimization using circle fitting
    if (points.size() < 3) {
        return ArcSegment(); // Return empty arc
    }

    // Calculate centroid
    geometry::Point3D centroid;
    for (const auto& point : points) {
        centroid = centroid + point;
    }
    centroid = centroid / static_cast<double>(points.size());

    // Calculate best-fit circle using least squares (simplified)
    double sum_x = 0, sum_y = 0, sum_xx = 0, sum_yy = 0, sum_xy = 0;
    double sum_xxx = 0, sum_xyy = 0, sum_yyy = 0, sum_xxy = 0;

    for (const auto& point : points) {
        double x = point.x - centroid.x;
        double y = point.y - centroid.y;

        sum_x += x;
        sum_y += y;
        sum_xx += x * x;
        sum_yy += y * y;
        sum_xy += x * y;
        sum_xxx += x * x * x;
        sum_xyy += x * y * y;
        sum_yyy += y * y * y;
        sum_xxy += x * x * y;
    }

    // Solve for circle center (simplified calculation)
    double A = sum_xx;
    double B = sum_xy;
    double C = sum_yy;
    double D = 0.5 * (sum_xxx + sum_xyy);
    double E = 0.5 * (sum_xxy + sum_yyy);

    double det = A * C - B * B;
    if (std::abs(det) < EPSILON) {
        return ArcSegment(); // Degenerate case
    }

    double center_x = (C * D - B * E) / det;
    double center_y = (A * E - B * D) / det;

    ArcSegment arc;
    arc.center = geometry::Point3D(center_x + centroid.x, center_y + centroid.y, points[0].z);
    arc.radius = arc.center.distance_to(points[0]);

    // Find start and end points
    arc.start = points.front();
    arc.end = points.back();

    // Calculate angles
    arc.start_angle = std::atan2(arc.start.y - arc.center.y, arc.start.x - arc.center.x);
    arc.end_angle = std::atan2(arc.end.y - arc.center.y, arc.end.x - arc.center.x);
    arc.direction = ArcDirection::COUNTER_CLOCKWISE;
    arc.plane = config_.default_plane;

    // Set default motion parameters
    arc.feed_rate = 50.0;
    arc.acceleration = config_.max_acceleration;

    return arc;
}

// =============================================================================
// Utility Functions
// =============================================================================

double ArcWelder::calculate_total_path_length(const std::vector<geometry::PathSegment>& path) {
    double total_length = 0.0;
    for (const auto& segment : path) {
        total_length += segment.length();
    }
    return total_length;
}

double ArcWelder::calculate_path_length_reduction(
    const std::vector<ArcSegment>& arcs,
    const std::vector<geometry::PathSegment>& original_path) {

    double arc_length = 0.0;
    for (const auto& arc : arcs) {
        arc_length += calculate_arc_length(arc);
    }

    double original_length = calculate_total_path_length(original_path);

    if (original_length < EPSILON) return 0.0;

    return (original_length - arc_length) / original_length * 100.0;
}

double ArcWelder::calculate_arc_length(const ArcSegment& arc) {
    double angle_span = std::abs(arc.end_angle - arc.start_angle);
    return arc.radius * angle_span;
}

geometry::Point3D ArcWelder::point_on_arc(const ArcSegment& arc, double angle) {
    return geometry::Point3D(
        arc.center.x + arc.radius * std::cos(angle),
        arc.center.y + arc.radius * std::sin(angle),
        arc.center.z
    );
}

double ArcWelder::calculate_sagitta(
    const geometry::Point3D& start,
    const geometry::Point3D& end,
    const geometry::Point3D& control_point) {

    geometry::Point3D midpoint = (start + end) * 0.5;
    return control_point.distance_to(midpoint);
}

double ArcWelder::calculate_required_smoothness(double corner_angle) {
    // Higher smoothness requirement for sharper corners
    return std::min(1.0, corner_angle / 90.0);
}

double ArcWelder::calculate_local_curvature(
    const geometry::Point3D& point,
    const std::vector<geometry::Point3D>& neighborhood) {

    if (neighborhood.size() < 3) return 0.0;

    // Simplified curvature calculation using three points
    const auto& p1 = neighborhood[0];
    const auto& p2 = neighborhood[1];
    const auto& p3 = neighborhood[2];

    double a = p1.distance_to(p2);
    double b = p2.distance_to(p3);
    double c = p3.distance_to(p1);

    double s = (a + b + c) / 2.0;
    double area = std::sqrt(s * (s - a) * (s - b) * (s - c));

    if (area < EPSILON) return 0.0;

    return (4 * area) / (a * b * c);
}

double ArcWelder::calculate_arc_smoothness(const ArcSegment& arc) {
    // Smoothness based on radius and angle span
    double radius_factor = std::min(1.0, arc.radius / config_.max_arc_radius);
    double angle_factor = 1.0 - std::abs(arc.end_angle - arc.start_angle) / (2.0 * PI);

    return (radius_factor * 0.6 + angle_factor * 0.4);
}

double ArcWelder::calculate_centripetal_acceleration(
    const ArcSegment& arc,
    double feed_rate) {

    double linear_velocity = feed_rate / 60.0; // Convert mm/min to mm/s
    return (linear_velocity * linear_velocity) / arc.radius;
}

void ArcWelder::optimize_arc_for_mode(ArcSegment& arc, OptimizationMode mode) {
    switch (mode) {
        case OptimizationMode::SMOOTHNESS:
            arc.radius = std::min(arc.radius * 1.2, config_.max_arc_radius);
            break;
        case OptimizationMode::ACCURACY:
            arc.radius = std::max(arc.radius * 0.8, config_.min_arc_radius);
            break;
        case OptimizationMode::SPEED:
            arc.feed_rate *= 1.1;
            break;
        case OptimizationMode::BALANCED:
        default:
            // No changes needed for balanced mode
            break;
    }
}

ArcSegment ArcWelder::fit_hybrid_arc(
    const PathCorner& corner,
    double smoothing_factor) {

    // Try tangent arc first
    auto tangent_arc = fit_tangent_arc(corner, smoothing_factor);

    // If error is too high, try error minimization
    if (tangent_arc.fitting_error > config_.arc_tolerance) {
        std::vector<geometry::Point3D> points = {
            corner.position + corner.incoming_direction * -5.0,
            corner.position,
            corner.position + corner.outgoing_direction * 5.0
        };
        auto error_arc = fit_error_minimizing_arc(points, config_.arc_tolerance);

        // Use the arc with better error
        if (error_arc.fitting_error < tangent_arc.fitting_error) {
            return error_arc;
        }
    }

    return tangent_arc;
}

ArcSegment ArcWelder::merge_two_arcs(
    const ArcSegment& arc1,
    const ArcSegment& arc2) {

    // Simplified arc merging - create a new arc that encompasses both
    ArcSegment merged;

    // Use the center point that minimizes overall error
    geometry::Point3D combined_center = (arc1.center + arc2.center) * 0.5;

    // Calculate encompassing radius
    double max_dist = std::max({
        arc1.start.distance_to(combined_center),
        arc1.end.distance_to(combined_center),
        arc2.start.distance_to(combined_center),
        arc2.end.distance_to(combined_center)
    });

    merged.center = combined_center;
    merged.radius = max_dist;
    merged.start = arc1.start;
    merged.end = arc2.end;
    merged.direction = arc1.direction;
    merged.plane = arc1.plane;

    // Calculate angles
    merged.start_angle = std::atan2(merged.start.y - merged.center.y, merged.start.x - merged.center.x);
    merged.end_angle = std::atan2(merged.end.y - merged.center.y, merged.end.x - merged.center.x);

    // Average motion parameters
    merged.feed_rate = (arc1.feed_rate + arc2.feed_rate) * 0.5;
    merged.acceleration = (arc1.acceleration + arc2.acceleration) * 0.5;

    return merged;
}

ArcSegment ArcWelder::create_fallback_arc(const PathCorner& corner) {
    // Create a simple arc as fallback
    ArcSegment arc;
    arc.radius = config_.min_arc_radius;
    arc.center = corner.position + geometry::Point3D(0, config_.min_arc_radius, 0);
    arc.start = corner.position + geometry::Point3D(-config_.min_arc_radius, 0, 0);
    arc.end = corner.position + geometry::Point3D(config_.min_arc_radius, 0, 0);
    arc.start_angle = PI;
    arc.end_angle = 0.0;
    arc.direction = ArcDirection::CLOCKWISE;
    arc.plane = ArcPlane::XY_PLANE;
    arc.feed_rate = 50.0;
    arc.acceleration = config_.max_acceleration;

    return arc;
}

void ArcWelder::initialize_acceleration_structures() {
    // Initialize spatial acceleration structures for parallel processing
    // This is a placeholder for actual GPU/OpenCL initialization
    accelerator_initialized_ = true;
}

void ArcWelder::cleanup_acceleration_structures() {
    // Clean up acceleration structures
    if (accelerator_initialized_) {
        accelerator_initialized_ = false;
    }
}

void ArcWelder::update_progress(double progress) {
    if (progress_callback_) {
        progress_callback_(progress);
    }
}

// =============================================================================
// Factory Functions
// =============================================================================

ArcWeldConfig create_smooth_config() {
    ArcWeldConfig config;
    config.fitting_strategy = FittingStrategy::TANGENT_ARC;
    config.optimization_mode = OptimizationMode::SMOOTHNESS;
    config.enable_corner_smoothing = true;
    config.smoothing_factor = 0.5;
    config.arc_tolerance = 0.1;
    return config;
}

ArcWeldConfig create_accuracy_config() {
    ArcWeldConfig config;
    config.fitting_strategy = FittingStrategy::ERROR_MINIMIZATION;
    config.optimization_mode = OptimizationMode::ACCURACY;
    config.arc_tolerance = 0.02;
    config.corner_threshold = 10.0;
    config.enable_adaptive_tolerance = true;
    return config;
}

ArcWeldConfig create_speed_config() {
    ArcWeldConfig config;
    config.fitting_strategy = FittingStrategy::CURVATURE_BASED;
    config.optimization_mode = OptimizationMode::SPEED;
    config.arc_feedrate_multiplier = 1.2;
    config.enable_acceleration_control = true;
    config.max_acceleration = 2000.0;
    return config;
}

ArcWeldConfig create_balanced_config() {
    ArcWeldConfig config;
    config.fitting_strategy = FittingStrategy::HYBRID;
    config.optimization_mode = OptimizationMode::BALANCED;
    config.smoothing_factor = 0.3;
    config.arc_tolerance = 0.05;
    config.corner_threshold = 15.0;
    return config;
}

ArcWeldConfig create_high_quality_config() {
    ArcWeldConfig config;
    config.fitting_strategy = FittingStrategy::ERROR_MINIMIZATION;
    config.optimization_mode = OptimizationMode::SMOOTHNESS;
    config.arc_tolerance = 0.01;
    config.corner_threshold = 5.0;
    config.smoothing_factor = 0.4;
    config.enable_adaptive_tolerance = true;
    config.validate_arcs = true;
    config.enforce_continuity = true;
    return config;
}

// =============================================================================
// Utility Functions
// =============================================================================

bool arcs_are_compatible(const ArcSegment& arc1, const ArcSegment& arc2, double tolerance) {
    // Check if arcs have similar properties for merging
    double radius_diff = std::abs(arc1.radius - arc2.radius);
    double center_distance = arc1.center.distance_to(arc2.center);

    return radius_diff < tolerance && center_distance < tolerance;
}

double estimate_arc_time_saving(const ArcWeldResult& result, const std::vector<geometry::PathSegment>& original_path) {
    // Estimate time saving from arc optimization
    if (original_path.empty()) return 0.0;

    double original_time = 0.0;
    for (const auto& segment : original_path) {
        original_time += segment.length() / segment.speed;
    }

    double arc_time = 0.0;
    for (const auto& arc : result.arc_segments) {
        arc_time += calculate_arc_length(arc) / arc.feed_rate;
    }

    if (original_time < EPSILON) return 0.0;

    return (original_time - arc_time) / original_time * 100.0;
}

bool validate_arc_configuration(const ArcWeldConfig& config) {
    // Validate configuration parameters
    if (config.min_arc_radius >= config.max_arc_radius) return false;
    if (config.arc_tolerance <= 0.0) return false;
    if (config.corner_threshold <= 0.0) return false;
    if (config.arc_feedrate_multiplier <= 0.0 || config.arc_feedrate_multiplier > 2.0) return false;
    if (config.max_acceleration <= 0.0) return false;
    if (config.smoothing_factor < 0.0 || config.smoothing_factor > 1.0) return false;
    if (config.min_arc_length <= 0.0) return false;

    return true;
}

} // namespace algorithms
} // namespace turbo_snail