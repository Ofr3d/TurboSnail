/**
 * @file professional_perimeter_generator.cpp
 * @brief Implementation of industrial-grade perimeter generation
 */

#include "professional_perimeter_generator.hpp"
#include <algorithm>
#include <cmath>
#include <chrono>
#include <thread>
#include <atomic>
#include <queue>
#include <unordered_map>
#include <sstream>
#include <iostream>
#include <limits>

#define _USE_MATH_DEFINES
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace turbo_snail {
namespace algorithms {

// =============================================================================
// ProfessionalPerimeterGenerator Implementation
// =============================================================================

ProfessionalPerimeterGenerator::ProfessionalPerimeterGenerator(const PerimeterGenConfig& config)
    : config_(config), debug_mode_(false) {

    auto& logger = utils::Logger::instance();
    logger.info("🔧 Initializing Professional Perimeter Generator");

#ifdef HAVE_CLIPPER2
    logger.info("✅ Clipper2 integration available");
#else
    logger.warn("⚠️ Clipper2 not available - using fallback algorithms");
#endif

    logger.info("✅ Professional Perimeter Generator ready");
    logger.info("   - External perimeters: " + std::to_string(config.external_perimeter_count));
    logger.info("   - Internal perimeters: " + std::to_string(config.internal_perimeter_count));
    logger.info("   - Seam strategy: " + std::to_string(static_cast<int>(config.seam_strategy)));
    logger.info("   - Adaptive width: " + std::string(config.enable_adaptive_width ? "Enabled" : "Disabled"));
}

ProfessionalPerimeterGenerator::~ProfessionalPerimeterGenerator() {
    // Cleanup resources if needed
}

PerimeterResult ProfessionalPerimeterGenerator::generate_perimeters(
    const geometry::Polygons& input_contours,
    const geometry::Point2D& previous_position
) {
    auto& logger = utils::Logger::instance();
    utils::PerformanceTimer timer;
    timer.start("perimeter_generation");

    logger.info("🔄 Generating perimeters for " + std::to_string(input_contours.size()) + " contours");

    PerimeterResult result;

    if (input_contours.empty()) {
        logger.warn("⚠️ Empty input contours provided");
        return result;
    }

    validate_input_contours(input_contours);
    update_progress(0.1);

    // Generate perimeter sets
    std::vector<geometry::Polygons> perimeter_sets = generate_perimeter_sets(
        input_contours,
        config_.external_perimeter_count,
        config_.internal_perimeter_count
    );

    update_progress(0.4);

    // Separate external and internal perimeters
    if (!perimeter_sets.empty()) {
        result.external_perimeters.push_back(perimeter_sets[0]); // First set is external
        result.internal_perimeters.insert(result.internal_perimeters.end(),
                                       perimeter_sets.begin() + 1, perimeter_sets.end()); // Rest are internal
    }

    // Combine all perimeters
    for (const auto& set : perimeter_sets) {
        result.all_perimeters.insert(result.all_perimeters.end(), set.begin(), set.end());
    }

    update_progress(0.6);

    // Apply advanced processing
    if (config_.detect_thin_walls) {
        result.all_perimeters = handle_thin_walls(result.all_perimeters, config_.thin_wall_threshold);
    }

    if (config_.enable_adaptive_width) {
        result.all_perimeters = apply_adaptive_width(result.all_perimeters, config_.adaptive_width_factor);
    }

    if (config_.smooth_perimeter_joints) {
        result.all_perimeters = smooth_perimeter_joints(result.all_perimeters, config_.joint_smoothing_angle);
    }

    update_progress(0.7);

    // Optimize seam placement
    result.seam_positions = optimize_seam_placement(result.all_perimeters, previous_position);

    // Separate external and internal seams
    if (!result.external_perimeters.empty() && !result.seam_positions.empty()) {
        result.external_seams.push_back(result.seam_positions[0]);
    }
    if (result.seam_positions.size() > 1) {
        result.internal_seams.insert(result.internal_seams.end(),
                                    result.seam_positions.begin() + 1, result.seam_positions.end());
    }

    update_progress(0.9);

    // Calculate statistics and quality metrics
    result.total_perimeter_count = static_cast<int>(result.all_perimeters.size());
    result.seam_count = static_cast<int>(result.seam_positions.size());

    for (const auto& perimeter : result.all_perimeters) {
        result.total_perimeter_length += calculate_perimeter_length(perimeter);
    }

    result.width_consistency = calculate_perimeter_width_consistency(result.all_perimeters);
    result.geometric_accuracy = 1.0; // Simplified - would need original contours for comparison
    result.adaptation_score = calculate_perimeter_quality_score(result);

    // Update statistics
    result.generation_time_ms = timer.end("perimeter_generation");
    stats_.perimeters_generated += result.total_perimeter_count;
    stats_.seams_optimized += result.seam_count;
    stats_.total_generation_time += result.generation_time_ms;

    update_progress(1.0);

    logger.info("✅ Perimeter generation completed");
    logger.info("   - Generated " + std::to_string(result.total_perimeter_count) + " perimeters");
    logger.info("   - Total length: " + std::to_string(result.total_perimeter_length) + " mm");
    logger.info("   - Seams placed: " + std::to_string(result.seam_count));
    logger.info("   - Generation time: " + std::to_string(result.generation_time_ms) + " ms");

    return result;
}

PerimeterResult ProfessionalPerimeterGenerator::generate_layer_perimeters(
    const geometry::Polygons& input_contours,
    double layer_height,
    const geometry::Point2D& previous_position
) {
    PerimeterResult result = generate_perimeters(input_contours, previous_position);

    // Apply layer-specific processing
    if (config_.enable_overhang_compensation) {
        result.all_perimeters = apply_overhang_compensation(
            result.all_perimeters,
            layer_height,
            config_.overhang_angle_threshold
        );
    }

    return result;
}

// =============================================================================
// Advanced Perimeter Generation Methods
// =============================================================================

std::vector<geometry::Polygons> ProfessionalPerimeterGenerator::generate_perimeter_sets(
    const geometry::Polygons& input_contours,
    int external_count,
    int internal_count
) {
    std::vector<geometry::Polygons> perimeter_sets;

#ifdef HAVE_CLIPPER2
    // Use Clipper2 for professional-quality offsetting
    Clipper2Lib::PathsD clipper_contours = convert_to_clipper_paths(input_contours);

    if (clipper_contours.empty()) {
        return perimeter_sets;
    }

    // Generate external perimeters
    if (external_count > 0) {
        double external_offset = config_.external_perimeter_width * config_.external_offset_correction;
        geometry::Polygons external = clipper_offset_paths(clipper_contours, external_offset, true);
        clean_perimeter_geometry(external);
        perimeter_sets.push_back(external);
    }

    // Generate internal perimeters
    double internal_offset = config_.internal_perimeter_width * config_.internal_offset_correction;
    Clipper2Lib::PathsD current_contours = clipper_contours;

    for (int i = 0; i < internal_count; ++i) {
        double offset_distance = (i == 0 && external_count > 0) ?
            internal_offset + external_offset : internal_offset;

        geometry::Polygons internal = clipper_offset_paths(current_contours, -offset_distance, false);
        clean_perimeter_geometry(internal);

        if (!internal.empty()) {
            perimeter_sets.push_back(internal);

            // Update current contours for next iteration
            current_contours = convert_to_clipper_paths(internal);
            if (current_contours.empty()) {
                break; // No more valid contours to offset
            }
        } else {
            break; // No more valid internal perimeters
        }
    }

#else
    // Fallback implementation without Clipper2
    auto& logger = utils::Logger::instance();
    logger.warn("⚠️ Using fallback perimeter generation (Clipper2 not available)");

    // Simple scaling-based perimeter generation
    if (external_count > 0) {
        geometry::Polygons external = generate_simple_offset(input_contours, config_.external_perimeter_width * 0.5);
        perimeter_sets.push_back(external);
    }

    for (int i = 0; i < internal_count; ++i) {
        double scale_factor = 1.0 - ((i + 1) * config_.internal_perimeter_width * 2.0 / 100.0);
        if (scale_factor > 0.3) {
            geometry::Polygons internal = generate_simple_offset(input_contours, config_.internal_perimeter_width * (i + 1) * 0.5);
            perimeter_sets.push_back(internal);
        }
    }
#endif

    return perimeter_sets;
}

geometry::Polygons ProfessionalPerimeterGenerator::generate_external_perimeters(
    const geometry::Polygons& input_contours,
    int count
) {
    auto result = generate_perimeter_sets(input_contours, count, 0);
    return result.empty() ? geometry::Polygons() : result[0];
}

geometry::Polygons ProfessionalPerimeterGenerator::generate_internal_perimeters(
    const geometry::Polygons& input_contours,
    int count
) {
    auto result = generate_perimeter_sets(input_contours, 0, count);
    geometry::Polygons internal_perimeters;
    for (const auto& set : result) {
        internal_perimeters.insert(internal_perimeters.end(), set.begin(), set.end());
    }
    return internal_perimeters;
}

geometry::Polygons ProfessionalPerimeterGenerator::generate_adaptive_perimeters(
    const geometry::Polygons& input_contours,
    const std::vector<double>& adaptive_widths
) {
    // Adaptive perimeter generation with variable widths
    // This is a simplified implementation - a full implementation would require
    // sophisticated width analysis and compensation

    if (adaptive_widths.empty()) {
        return generate_perimeters(input_contours).all_perimeters;
    }

    geometry::Polygons adaptive_perimeters;
    double base_width = config_.external_perimeter_width;

    for (size_t i = 0; i < input_contours.size(); ++i) {
        double width_factor = (i < adaptive_widths.size()) ? adaptive_widths[i] : 1.0;
        double adaptive_width = base_width * width_factor;

        // Generate perimeter with adaptive width
        auto contour_result = generate_perimeters({input_contours[i]});
        if (!contour_result.all_perimeters.empty()) {
            adaptive_perimeters.push_back(contour_result.all_perimeters[0]);
        }
    }

    return adaptive_perimeters;
}

// =============================================================================
// Seam Optimization Methods
// =============================================================================

std::vector<geometry::Point2D> ProfessionalPerimeterGenerator::optimize_seam_placement(
    const geometry::Polygons& perimeters,
    const geometry::Point2D& previous_position
) {
    std::vector<geometry::Point2D> seam_positions;

    if (perimeters.empty()) {
        return seam_positions;
    }

    switch (config_.seam_strategy) {
        case PerimeterGenConfig::SeamStrategy::NEAREST:
            seam_positions = place_nearest_seams(perimeters, previous_position);
            break;
        case PerimeterGenConfig::SeamStrategy::RANDOM:
            seam_positions = place_random_seams(perimeters);
            break;
        case PerimeterGenConfig::SeamStrategy::HIDDEN:
            seam_positions = place_hidden_seams(perimeters, previous_position);
            break;
        case PerimeterGenConfig::SeamStrategy::ALIGNED:
            seam_positions = place_aligned_seams(perimeters, previous_position);
            break;
        default:
            seam_positions = place_hidden_seams(perimeters, previous_position);
            break;
    }

    // Store for next iteration continuity
    previous_seams_ = seam_positions;

    return seam_positions;
}

std::vector<geometry::Point2D> ProfessionalPerimeterGenerator::place_hidden_seams(
    const geometry::Polygons& perimeters,
    const geometry::Point2D& previous_position
) {
    std::vector<geometry::Point2D> seam_positions;

    for (const auto& perimeter : perimeters) {
        if (perimeter.size() < 3) continue;

        geometry::Point2D optimal_seam = find_optimal_seam(perimeter, previous_position);
        seam_positions.push_back(optimal_seam);
    }

    return seam_positions;
}

std::vector<geometry::Point2D> ProfessionalPerimeterGenerator::place_aligned_seams(
    const geometry::Polygons& perimeters,
    const geometry::Point2D& previous_position
) {
    std::vector<geometry::Point2D> seam_positions;

    if (previous_seams_.empty()) {
        // First iteration, use hidden seam placement
        return place_hidden_seams(perimeters, previous_position);
    }

    // Try to align seams with previous layer
    for (size_t i = 0; i < perimeters.size() && i < previous_seams_.size(); ++i) {
        const auto& perimeter = perimeters[i];
        const auto& previous_seam = previous_seams_[i];

        if (perimeter.size() < 3) continue;

        // Find closest point on current perimeter to previous seam
        geometry::Point2D best_seam = perimeter[0];
        double min_distance = previous_seam.distance_to(best_seam);

        for (const auto& point : perimeter) {
            double distance = previous_seam.distance_to(point);
            if (distance < min_distance) {
                min_distance = distance;
                best_seam = point;
            }
        }

        seam_positions.push_back(best_seam);
    }

    return seam_positions;
}

std::vector<geometry::Point2D> ProfessionalPerimeterGenerator::place_random_seams(
    const geometry::Polygons& perimeters
) {
    std::vector<geometry::Point2D> seam_positions;

    for (const auto& perimeter : perimeters) {
        if (perimeter.empty()) continue;

        // Random selection with some intelligence (avoid very sharp corners)
        std::vector<size_t> valid_indices;
        for (size_t i = 0; i < perimeter.size(); ++i) {
            if (!is_sharp_corner(perimeter, i)) {
                valid_indices.push_back(i);
            }
        }

        if (valid_indices.empty()) {
            valid_indices.push_back(0); // Fallback
        }

        size_t random_index = valid_indices[std::rand() % valid_indices.size()];
        seam_positions.push_back(perimeter[random_index]);
    }

    return seam_positions;
}

std::vector<geometry::Point2D> ProfessionalPerimeterGenerator::place_nearest_seams(
    const geometry::Polygons& perimeters,
    const geometry::Point2D& previous_position
) {
    std::vector<geometry::Point2D> seam_positions;

    for (const auto& perimeter : perimeters) {
        geometry::Point2D best_seam = find_optimal_seam(perimeter, previous_position);
        seam_positions.push_back(best_seam);
    }

    return seam_positions;
}

geometry::Point2D ProfessionalPerimeterGenerator::find_optimal_seam(
    const geometry::Polygon& perimeter,
    const geometry::Point2D& previous_position
) {
    if (perimeter.size() < 3) {
        return perimeter.empty() ? geometry::Point2D(0, 0) : perimeter[0];
    }

    geometry::Point2D best_seam = perimeter[0];
    double best_score = -1.0;

    // Evaluate each vertex as a potential seam location
    for (size_t i = 0; i < perimeter.size(); ++i) {
        SeamAnalysis analysis = analyze_seam_placement(perimeter, perimeter[i], previous_position);

        // Calculate combined score (lower is better for seams)
        double distance_weight = 0.3;
        double visibility_weight = 0.4;
        double corner_weight = 0.3;

        double distance_score = std::min(1.0, perimeter[i].distance_to(previous_position) / 50.0);
        double visibility_score = analysis.visibility_score;
        double corner_score = analysis.is_corner ? (1.0 - analysis.corner_score) : 0.5;

        double combined_score = (distance_score * distance_weight) +
                              (visibility_score * visibility_weight) +
                              (corner_score * corner_weight);

        if (combined_score < best_score || best_score < 0) {
            best_score = combined_score;
            best_seam = perimeter[i];
        }
    }

    return best_seam;
}

SeamAnalysis ProfessionalPerimeterGenerator::analyze_seam_placement(
    const geometry::Polygon& perimeter,
    const geometry::Point2D& candidate_position,
    const geometry::Point2D& previous_position
) {
    SeamAnalysis analysis;
    analysis.optimal_position = candidate_position;

    // Calculate visibility score
    analysis.visibility_score = calculate_seam_visibility(candidate_position, perimeter);

    // Calculate corner score
    size_t vertex_index = 0;
    for (size_t i = 0; i < perimeter.size(); ++i) {
        if (perimeter[i].distance_to(candidate_position) < 1e-6) {
            vertex_index = i;
            break;
        }
    }

    analysis.angle_degrees = calculate_corner_angle(perimeter, vertex_index);
    analysis.is_corner = is_concave_corner(perimeter, vertex_index);

    if (analysis.is_corner) {
        // Prefer concave corners for seam hiding
        analysis.corner_score = std::min(1.0, (180.0 - analysis.angle_degrees) / 90.0);
    } else {
        analysis.corner_score = 0.1; // Low preference for convex corners
    }

    // Calculate continuity score with previous seams
    if (!previous_seams_.empty()) {
        double min_distance = std::numeric_limits<double>::max();
        for (const auto& prev_seam : previous_seams_) {
            double distance = candidate_position.distance_to(prev_seam);
            min_distance = std::min(min_distance, distance);
        }
        analysis.continuity_score = std::min(1.0, min_distance / config_.seam_gap_distance);
    } else {
        analysis.continuity_score = 0.5; // Neutral score for first layer
    }

    return analysis;
}

// =============================================================================
// Corner Detection and Analysis
// =============================================================================

std::vector<size_t> ProfessionalPerimeterGenerator::detect_corners(
    const geometry::Polygon& perimeter,
    double angle_threshold
) const {
    std::vector<size_t> corners;

    if (perimeter.size() < 3) {
        return corners;
    }

    double angle_threshold_rad = angle_threshold * M_PI / 180.0;

    for (size_t i = 0; i < perimeter.size(); ++i) {
        double angle = calculate_corner_angle(perimeter, i);
        if (std::abs(angle - M_PI) > angle_threshold_rad) { // Not straight
            corners.push_back(i);
        }
    }

    stats_.corners_detected += corners.size();
    return corners;
}

double ProfessionalPerimeterGenerator::calculate_corner_angle(
    const geometry::Polygon& perimeter,
    size_t vertex_index
) const {
    if (perimeter.size() < 3) {
        return M_PI; // Straight line
    }

    size_t prev_index = (vertex_index + perimeter.size() - 1) % perimeter.size();
    size_t next_index = (vertex_index + 1) % perimeter.size();

    geometry::Point2D prev = perimeter[prev_index];
    geometry::Point2D current = perimeter[vertex_index];
    geometry::Point2D next = perimeter[next_index];

    // Calculate vectors
    geometry::Point2D v1 = prev - current;
    geometry::Point2D v2 = next - current;

    // Calculate angle using dot product
    double dot_product = v1.x * v2.x + v1.y * v2.y;
    double cross_product = v1.x * v2.y - v1.y * v2.x;

    double angle = std::atan2(cross_product, dot_product);
    return std::abs(angle);
}

bool ProfessionalPerimeterGenerator::is_concave_corner(
    const geometry::Polygon& perimeter,
    size_t vertex_index
) const {
    if (perimeter.size() < 3) {
        return false;
    }

    size_t prev_index = (vertex_index + perimeter.size() - 1) % perimeter.size();
    size_t next_index = (vertex_index + 1) % perimeter.size();

    geometry::Point2D prev = perimeter[prev_index];
    geometry::Point2D current = perimeter[vertex_index];
    geometry::Point2D next = perimeter[next_index];

    // Calculate cross product to determine concavity
    double cross = (next.x - current.x) * (prev.y - current.y) - (next.y - current.y) * (prev.x - current.x);
    return cross > 0; // Positive cross product indicates concave corner
}

bool ProfessionalPerimeterGenerator::is_sharp_corner(
    const geometry::Polygon& perimeter,
    size_t vertex_index
) const {
    double angle = calculate_corner_angle(perimeter, vertex_index);
    return angle < M_PI / 4.0; // Less than 45 degrees
}

// =============================================================================
// Advanced Processing Methods
// =============================================================================

geometry::Polygons ProfessionalPerimeterGenerator::handle_thin_walls(
    const geometry::Polygons& perimeters,
    double threshold
) {
    geometry::Polygons processed_perimeters;

    for (const auto& perimeter : perimeters) {
        double perimeter_length = calculate_perimeter_length(perimeter);

        if (perimeter_length < threshold * 2.0) {
            // This is a thin wall - handle specially
            stats_.thin_walls_handled++;

            // For thin walls, we might want to adjust the width or add reinforcement
            // For now, just keep it but mark it for special processing
            processed_perimeters.push_back(perimeter);
        } else {
            processed_perimeters.push_back(perimeter);
        }
    }

    return processed_perimeters;
}

geometry::Polygons ProfessionalPerimeterGenerator::apply_overhang_compensation(
    const geometry::Polygons& perimeters,
    double layer_height,
    double threshold_angle
) {
    // Overhang compensation would require mesh analysis
    // For now, this is a placeholder implementation
    // In a full implementation, this would adjust perimeter positions based on overhang detection

    geometry::Polygons compensated_perimeters;

    for (const auto& perimeter : perimeters) {
        // Simplified compensation - just ensure minimum perimeter width
        double perimeter_length = calculate_perimeter_length(perimeter);
        double min_length = 4.0 * config_.external_perimeter_width; // Minimum closed loop

        if (perimeter_length >= min_length) {
            compensated_perimeters.push_back(perimeter);
        }
    }

    return compensated_perimeters;
}

geometry::Polygons ProfessionalPerimeterGenerator::apply_adaptive_width(
    const geometry::Polygons& perimeters,
    double adaptive_factor
) {
    // Adaptive width would require detailed curvature analysis
    // For now, return perimeters unchanged
    // In a full implementation, this would adjust line widths based on local curvature

    return perimeters;
}

geometry::Polygons ProfessionalPerimeterGenerator::smooth_perimeter_joints(
    const geometry::Polygons& perimeters,
    double smoothing_angle
) {
    geometry::Polygons smoothed_perimeters;

    for (const auto& perimeter : perimeters) {
        if (perimeter.size() < 4) {
            smoothed_perimeters.push_back(perimeter);
            continue;
        }

        geometry::Polygon smoothed = perimeter;
        double angle_threshold_rad = smoothing_angle * M_PI / 180.0;

        // Apply simple smoothing by averaging sharp corners
        for (size_t i = 1; i < smoothed.size() - 1; ++i) {
            double angle = calculate_corner_angle(smoothed, i);

            if (angle < angle_threshold_rad) {
                // Smooth this corner by averaging with neighbors
                geometry::Point2D prev = smoothed[i - 1];
                geometry::Point2D current = smoothed[i];
                geometry::Point2D next = smoothed[i + 1];

                // Move current point towards average of neighbors
                geometry::Point2D average((prev.x + next.x) / 2.0, (prev.y + next.y) / 2.0);
                double smoothing_factor = 0.3; // 30% smoothing

                smoothed[i].x = current.x * (1.0 - smoothing_factor) + average.x * smoothing_factor;
                smoothed[i].y = current.y * (1.0 - smoothing_factor) + average.y * smoothing_factor;
            }
        }

        smoothed_perimeters.push_back(smoothed);
    }

    return smoothed_perimeters;
}

// =============================================================================
// Clipper2 Integration Methods
// =============================================================================

#ifdef HAVE_CLIPPER2
Clipper2Lib::Paths64 ProfessionalPerimeterGenerator::convert_to_clipper_paths(
    const geometry::Polygons& polygons
) const {
    Clipper2Lib::Paths64 clipper_paths;
    const double scale = 1000.0; // Scale factor for precision

    for (const auto& polygon : polygons) {
        Clipper2Lib::Path64 clipper_path;
        for (const auto& point : polygon) {
            clipper_path.push_back(Clipper2Lib::Point64(
                static_cast<int64_t>(point.x * scale),
                static_cast<int64_t>(point.y * scale)
            ));
        }
        clipper_paths.push_back(clipper_path);
    }

    return clipper_paths;
}

geometry::Polygons ProfessionalPerimeterGenerator::convert_from_clipper_paths(
    const Clipper2Lib::Paths64& clipper_paths
) const {
    geometry::Polygons polygons;
    const double scale = 1.0 / 1000.0; // Scale factor back to original

    for (const auto& clipper_path : clipper_paths) {
        geometry::Polygon polygon;
        for (const auto& point : clipper_path) {
            polygon.push_back(geometry::Point2D(
                static_cast<double>(point.x) * scale,
                static_cast<double>(point.y) * scale
            ));
        }
        polygons.push_back(polygon);
    }

    return polygons;
}

geometry::Polygons ProfessionalPerimeterGenerator::clipper_offset_paths(
    const Clipper2Lib::Paths64& input_paths,
    double offset_distance,
    bool external_perimeter
) {
    auto& logger = utils::Logger::instance();
    utils::PerformanceTimer timer;
    timer.start("clipper_offset");

    Clipper2Lib::Paths64 result;

    try {
        Clipper2Lib::ClipperOffset clipper_offset;
        clipper_offset.PreserveCollinear(false);
        clipper_offset.ReverseSolution(false);

        // Set join and end types
        Clipper2Lib::JoinType join_type = get_clipper_join_type();
        Clipper2Lib::EndType end_type = get_clipper_end_type(true);

        // Add paths with appropriate parameters
        clipper_offset.AddPaths(input_paths, join_type, end_type);

        // Execute offsetting (scale offset distance)
        double delta = offset_distance * 1000.0 * (external_perimeter ? 1.0 : -1.0);
        clipper_offset.Execute(delta, result);

        stats_.clipper_processing_time += timer.end("clipper_offset");

    } catch (const std::exception& e) {
        logger.error("🚫 Clipper2 offset failed: " + std::string(e.what()));
        // Return empty result on error
    }

    return convert_from_clipper_paths(result);
}

Clipper2Lib::JoinType ProfessionalPerimeterGenerator::get_clipper_join_type() const {
    switch (config_.seam_strategy) {
        case PerimeterGenConfig::SeamStrategy::HIDDEN:
            return Clipper2Lib::JoinType::Round; // Smooth joints for hidden seams
        default:
            return Clipper2Lib::JoinType::Miter; // Sharp joints for other strategies
    }
}

Clipper2Lib::EndType ProfessionalPerimeterGenerator::get_clipper_end_type(bool is_closed) const {
    if (is_closed) {
        return Clipper2Lib::EndType::Polygon;
    } else {
        return Clipper2Lib::EndType::Butt;
    }
}
#endif

// =============================================================================
// Quality Analysis Methods
// =============================================================================

std::vector<double> ProfessionalPerimeterGenerator::calculate_width_variation(
    const geometry::Polygons& perimeters,
    double nominal_width
) {
    std::vector<double> variations;

    // Simplified width variation analysis
    // In a full implementation, this would analyze actual extrusion widths
    for (const auto& perimeter : perimeters) {
        double length = calculate_perimeter_length(perimeter);
        double expected_length = length; // Simplified
        double variation = std::abs(length - expected_length) / expected_length;
        variations.push_back(std::clamp(variation, 0.0, 1.0));
    }

    return variations;
}

double ProfessionalPerimeterGenerator::calculate_perimeter_quality_score(const PerimeterResult& result) {
    if (result.total_perimeter_count == 0) {
        return 0.0;
    }

    // Calculate quality score based on multiple factors
    double width_score = result.width_consistency * 0.4;
    double seam_score = result.average_seam_quality * 0.3;
    double geometric_score = result.geometric_accuracy * 0.3;

    return std::clamp(width_score + seam_score + geometric_score, 0.0, 1.0);
}

double ProfessionalPerimeterGenerator::calculate_perimeter_width_consistency(
    const geometry::Polygons& perimeters
) const {
    if (perimeters.empty()) {
        return 0.0;
    }

    // Simplified consistency calculation
    // In a full implementation, this would analyze actual width variations
    double total_consistency = 0.0;

    for (const auto& perimeter : perimeters) {
        // Calculate perimeter regularity (simplified)
        double length = calculate_perimeter_length(perimeter);
        double expected_variation = 0.05; // 5% expected variation
        total_consistency += 1.0 - expected_variation;
    }

    return std::clamp(total_consistency / perimeters.size(), 0.0, 1.0);
}

double ProfessionalPerimeterGenerator::calculate_seam_visibility(
    const geometry::Point2D& seam,
    const geometry::Polygon& perimeter
) {
    // Calculate how visible a seam would be at this position
    // Lower scores are better (less visible)

    double visibility_score = 0.5; // Default visibility

    // Check if seam is at a corner (good for hiding)
    for (size_t i = 0; i < perimeter.size(); ++i) {
        if (perimeter[i].distance_to(seam) < 1e-6) {
            if (is_concave_corner(perimeter, i)) {
                visibility_score = 0.1; // Concave corners hide seams well
            } else {
                visibility_score = 0.8; // Convex corners make seams more visible
            }
            break;
        }
    }

    return visibility_score;
}

double ProfessionalPerimeterGenerator::calculate_geometric_accuracy(
    const geometry::Polygons& original,
    const geometry::Polygons& generated
) const {
    // Simplified geometric accuracy calculation
    // In a full implementation, this would compare original vs generated geometry
    return 0.9; // Placeholder high accuracy
}

bool ProfessionalPerimeterGenerator::validate_perimeter_integrity(
    const geometry::Polygons& perimeters
) {
    for (const auto& perimeter : perimeters) {
        if (perimeter.size() < 3) {
            return false; // Invalid polygon
        }

        // Check for self-intersection (simplified)
        double area = calculate_polygon_area(perimeter);
        if (std::abs(area) < config_.hole_area_threshold) {
            return false; // Degenerate polygon
        }
    }

    return true;
}

// =============================================================================
// Utility Methods
// =============================================================================

double ProfessionalPerimeterGenerator::calculate_perimeter_length(
    const geometry::Polygon& perimeter
) const {
    if (perimeter.size() < 2) {
        return 0.0;
    }

    double length = 0.0;
    for (size_t i = 0; i < perimeter.size(); ++i) {
        size_t next = (i + 1) % perimeter.size();
        length += perimeter[i].distance_to(perimeter[next]);
    }

    return length;
}

double ProfessionalPerimeterGenerator::calculate_polygon_area(
    const geometry::Polygon& polygon
) const {
    if (polygon.size() < 3) {
        return 0.0;
    }

    double area = 0.0;
    for (size_t i = 0; i < polygon.size(); ++i) {
        size_t next = (i + 1) % polygon.size();
        area += polygon[i].x * polygon[next].y - polygon[next].x * polygon[i].y;
    }

    return std::abs(area) * 0.5;
}

geometry::Polygons ProfessionalPerimeterGenerator::generate_simple_offset(
    const geometry::Polygons& input_contours,
    double offset_distance
) {
    geometry::Polygons offset_contours;

    for (const auto& contour : input_contours) {
        if (contour.size() < 3) continue;

        geometry::Polygon offset_contour;
        geometry::Point2D centroid(0, 0);

        // Calculate centroid
        for (const auto& point : contour) {
            centroid.x += point.x;
            centroid.y += point.y;
        }
        centroid.x /= contour.size();
        centroid.y /= contour.size();

        // Offset points by scaling from centroid
        double scale_factor = 1.0 + (offset_distance * 2.0 / 100.0);
        for (const auto& point : contour) {
            geometry::Point2D offset_point;
            offset_point.x = centroid.x + (point.x - centroid.x) * scale_factor;
            offset_point.y = centroid.y + (point.y - centroid.y) * scale_factor;
            offset_contour.push_back(offset_point);
        }

        offset_contours.push_back(offset_contour);
    }

    return offset_contours;
}

void ProfessionalPerimeterGenerator::remove_degenerate_polygons(
    geometry::Polygons& polygons,
    double min_area
) const {
    auto it = std::remove_if(polygons.begin(), polygons.end(),
        [min_area, this](const geometry::Polygon& polygon) {
            return polygon.size() < 3 || std::abs(calculate_polygon_area(polygon)) < min_area;
        });

    polygons.erase(it, polygons.end());
}

void ProfessionalPerimeterGenerator::clean_perimeter_geometry(
    geometry::Polygons& perimeters
) const {
    if (config_.remove_degenerate_perimeters) {
        remove_degenerate_polygons(perimeters, config_.hole_area_threshold);
    }
}

void ProfessionalPerimeterGenerator::validate_input_contours(
    const geometry::Polygons& contours
) const {
    for (const auto& contour : contours) {
        if (contour.size() < 3) {
            throw std::invalid_argument("Input contours must have at least 3 points");
        }
    }
}

// =============================================================================
// Public Interface Methods
// =============================================================================

void ProfessionalPerimeterGenerator::set_config(const PerimeterGenConfig& config) {
    config_ = config;
}

const PerimeterGenConfig& ProfessionalPerimeterGenerator::get_config() const {
    return config_;
}

void ProfessionalPerimeterGenerator::set_progress_callback(std::function<void(double)> callback) {
    progress_callback_ = callback;
}

void ProfessionalPerimeterGenerator::print_generation_report(const PerimeterResult& result) const {
    auto& logger = utils::Logger::instance();

    logger.info("📊 PROFESSIONAL PERIMETER GENERATION REPORT");
    logger.info("═══════════════════════════════════════════════════════");
    logger.info("Total Perimeters: " + std::to_string(result.total_perimeter_count));
    logger.info("External Perimeters: " + std::to_string(result.external_perimeters.size()));
    logger.info("Internal Perimeters: " + std::to_string(result.internal_perimeters.size()));
    logger.info("Total Length: " + std::to_string(result.total_perimeter_length) + " mm");
    logger.info("Seams Placed: " + std::to_string(result.seam_count));
    logger.info("Generation Time: " + std::to_string(result.generation_time_ms) + " ms");

    logger.info("Quality Metrics:");
    logger.info("  Width Consistency: " + std::to_string(result.width_consistency));
    logger.info("  Geometric Accuracy: " + std::to_string(result.geometric_accuracy));
    logger.info("  Adaptation Score: " + std::to_string(result.adaptation_score));
}

std::string ProfessionalPerimeterGenerator::get_algorithm_stats() const {
    std::stringstream ss;
    ss << "ProfessionalPerimeterGenerator Statistics:\n";
    ss << "  Perimeters Generated: " << stats_.perimeters_generated << "\n";
    ss << "  Seams Optimized: " << stats_.seams_optimized << "\n";
    ss << "  Corners Detected: " << stats_.corners_detected << "\n";
    ss << "  Thin Walls Handled: " << stats_.thin_walls_handled << "\n";
    ss << "  Total Generation Time: " << stats_.total_generation_time << " ms\n";
    ss << "  Clipper Processing Time: " << stats_.clipper_processing_time << " ms\n";
    ss << "  Seam Optimization Time: " << stats_.seam_optimization_time << " ms\n";
    return ss.str();
}

void ProfessionalPerimeterGenerator::enable_debug_mode(bool enable) {
    debug_mode_ = enable;
}

void ProfessionalPerimeterGenerator::update_progress(double progress) {
    if (progress_callback_) {
        progress_callback_(progress);
    }
}

// =============================================================================
// Factory Functions
// =============================================================================

PerimeterGenConfig create_quality_perimeter_config() {
    PerimeterGenConfig config;
    config.external_perimeter_count = 2;
    config.internal_perimeter_count = 3;
    config.external_perimeter_width = 0.45;
    config.internal_perimeter_width = 0.45;
    config.seam_strategy = PerimeterGenConfig::SeamStrategy::HIDDEN;
    config.seam_corner_pref = 0.9;
    config.enable_adaptive_width = true;
    config.adaptive_width_factor = 0.15;
    config.smooth_perimeter_joints = true;
    config.joint_smoothing_angle = 10.0;
    config.detect_thin_walls = true;
    config.thin_wall_threshold = 0.8;
    config.use_clipper_arcs = true;
    return config;
}

PerimeterGenConfig create_speed_perimeter_config() {
    PerimeterGenConfig config;
    config.external_perimeter_count = 1;
    config.internal_perimeter_count = 1;
    config.external_perimeter_width = 0.45;
    config.internal_perimeter_width = 0.45;
    config.seam_strategy = PerimeterGenConfig::SeamStrategy::NEAREST;
    config.seam_corner_pref = 0.3;
    config.enable_adaptive_width = false;
    config.smooth_perimeter_joints = false;
    config.detect_thin_walls = false;
    config.use_clipper_arcs = false;
    return config;
}

PerimeterGenConfig create_strength_perimeter_config() {
    PerimeterGenConfig config;
    config.external_perimeter_count = 3;
    config.internal_perimeter_count = 4;
    config.external_perimeter_width = 0.48;
    config.internal_perimeter_width = 0.48;
    config.seam_strategy = PerimeterGenConfig::SeamStrategy::ALIGNED;
    config.seam_corner_pref = 0.5;
    config.enable_adaptive_width = false;
    config.smooth_perimeter_joints = true;
    config.joint_smoothing_angle = 20.0;
    config.detect_thin_walls = true;
    config.thin_wall_threshold = 1.2;
    return config;
}

PerimeterGenConfig create_visual_perimeter_config() {
    PerimeterGenConfig config;
    config.external_perimeter_count = 2;
    config.internal_perimeter_count = 2;
    config.external_perimeter_width = 0.42;
    config.internal_perimeter_width = 0.42;
    config.seam_strategy = PerimeterGenConfig::SeamStrategy::HIDDEN;
    config.seam_corner_pref = 1.0;
    config.enable_adaptive_width = true;
    config.adaptive_width_factor = 0.1;
    config.smooth_perimeter_joints = true;
    config.joint_smoothing_angle = 5.0;
    config.detect_thin_walls = true;
    config.thin_wall_threshold = 0.6;
    config.use_clipper_arcs = true;
    return config;
}

// =============================================================================
// Utility Functions
// =============================================================================

double calculate_optimal_perimeter_width(double nozzle_diameter, double layer_height) {
    // Calculate optimal perimeter width based on nozzle diameter and layer height
    // This is a simplified calculation - real slicers use more complex formulas
    double base_width = nozzle_diameter * 1.0; // Base width equals nozzle diameter
    double height_factor = std::sqrt(layer_height / 0.2); // Adjustment for layer height
    return base_width * height_factor;
}

std::vector<double> calculate_adaptive_widths(const geometry::Polygons& contours, double base_width) {
    std::vector<double> adaptive_widths;

    for (const auto& contour : contours) {
        // Calculate curvature-based width adjustment (simplified)
        double perimeter_length = 0.0;
        for (size_t i = 0; i < contour.size(); ++i) {
            size_t next = (i + 1) % contour.size();
            perimeter_length += contour[i].distance_to(contour[next]);
        }

        // Adjust width based on perimeter size (smaller perimeters get slightly thinner)
        double size_factor = std::clamp(perimeter_length / 50.0, 0.8, 1.2);
        double adaptive_width = base_width * size_factor;
        adaptive_widths.push_back(adaptive_width);
    }

    return adaptive_widths;
}

bool validate_perimeter_configuration(const PerimeterGenConfig& config) {
    if (config.external_perimeter_count < 0 || config.internal_perimeter_count < 0) {
        return false;
    }
    if (config.external_perimeter_width <= 0 || config.internal_perimeter_width <= 0) {
        return false;
    }
    if (config.min_perimeter_length <= 0) {
        return false;
    }
    return true;
}

geometry::Point2D find_best_seam_position(const geometry::Polygon& perimeter, const std::vector<geometry::Point2D>& candidates) {
    if (candidates.empty()) {
        return perimeter.empty() ? geometry::Point2D(0, 0) : perimeter[0];
    }

    if (perimeter.empty()) {
        return candidates[0];
    }

    // Find the candidate that's closest to the perimeter
    geometry::Point2D best_candidate = candidates[0];
    double min_distance = std::numeric_limits<double>::max();

    for (const auto& candidate : candidates) {
        for (const auto& point : perimeter) {
            double distance = candidate.distance_to(point);
            if (distance < min_distance) {
                min_distance = distance;
                best_candidate = candidate;
            }
        }
    }

    return best_candidate;
}

} // namespace algorithms
} // namespace turbo_snail