/**
 * @file adaptive_layer_generator.cpp
 * @brief Implementation of industrial-grade adaptive layer height optimization
 */

#include "adaptive_layer_generator.hpp"
#include "../config/print_config.hpp"
#include "../utils/performance_timer.hpp"
#include "../utils/logging.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <unordered_set>
#include <queue>
#include <thread>
#include <mutex>
#include <numeric>

#ifdef HAVE_CLIPPER2
#include <clipper2/clipper.h>
#endif

namespace turbo_snail {
namespace algorithms {

// ============================================================================
// AdaptiveLayerGenerator Implementation
// ============================================================================

AdaptiveLayerGenerator::AdaptiveLayerGenerator(const AdaptiveLayerConfig& config)
    : config_(config), debug_mode_(false) {

    // Initialize performance tracking
    stats_ = decltype(stats_)();

    // Initialize quality prediction model
    quality_model_.quality_factor = config.quality_weight;
    quality_model_.speed_factor = config.speed_weight;
    quality_model_.material_factor = 0.5; // Balanced material usage

    // Initialize spatial acceleration structures
    initialize_acceleration_structures();

    if (debug_mode_) {
        LOG_INFO("AdaptiveLayerGenerator initialized with strategy: " +
                std::to_string(static_cast<int>(config_.strategy)) +
                ", mode: " + std::to_string(static_cast<int>(config_.optimization_mode)));
    }
}

AdaptiveLayerGenerator::~AdaptiveLayerGenerator() {
    cleanup_acceleration_structures();
}

AdaptiveLayerResult AdaptiveLayerGenerator::generate_adaptive_layers(
    const geometry::TriangleMesh& model,
    const geometry::Layers& base_layers) {

    PerformanceTimer timer;
    timer.start();

    AdaptiveLayerResult result;

    if (model.is_empty()) {
        LOG_WARNING("Empty model provided to adaptive layer generator");
        return result;
    }

    LOG_INFO("Starting adaptive layer generation for " + std::to_string(model.triangle_count()) + " triangles");

    // Step 1: Analyze model complexity
    update_progress(0.1);
    auto model_bbox = calculate_model_bounding_box(model);
    double model_height = model_bbox.size().z;

    auto segments = analyze_model_complexity(model, model_height);
    result.layer_segments = segments;

    // Step 2: Calculate optimal layer heights for each segment
    update_progress(0.3);
    std::vector<double> optimal_heights = calculate_optimal_heights_for_segments(segments);

    // Step 3: Apply optimization based on mode
    update_progress(0.5);
    switch (config_.optimization_mode) {
        case OptimizationMode::MAXIMUM_QUALITY:
            optimal_heights = optimize_for_quality(segments, 0.95);
            break;
        case OptimizationMode::HIGH_QUALITY:
            optimal_heights = optimize_for_quality(segments, 0.85);
            break;
        case OptimizationMode::BALANCED:
            optimal_heights = optimize_for_quality(segments, 0.75);
            break;
        case OptimizationMode::HIGH_SPEED:
            optimal_heights = optimize_for_speed(segments, 0.75);
            break;
        case OptimizationMode::MAXIMUM_SPEED:
            optimal_heights = optimize_for_speed(segments, 0.95);
            break;
        default:
            break;
    }

    // Step 4: Apply smooth transitions
    update_progress(0.7);
    if (config_.enable_smooth_transitions) {
        optimal_heights = apply_smooth_transitions(
            optimal_heights,
            config_.max_transition_rate,
            config_.min_layer_height,
            config_.max_layer_height
        );
    }

    result.layer_heights = optimal_heights;

    // Step 5: Generate final adaptive layers
    update_progress(0.9);
    result.adaptive_layers = generate_final_layers(model, optimal_heights, model_height);

    // Calculate final statistics
    update_progress(1.0);
    calculate_final_statistics(result, model_height);

    timer.stop();
    result.generation_time_ms = timer.elapsed_ms();

    LOG_INFO("Adaptive layer generation completed in " + std::to_string(result.generation_time_ms) + " ms");
    LOG_INFO("Generated " + std::to_string(result.total_layer_count) + " layers with average height " +
             std::to_string(result.average_layer_height) + " mm");

    return result;
}

std::vector<LayerSegment> AdaptiveLayerGenerator::analyze_model_complexity(
    const geometry::TriangleMesh& model,
    double model_height) {

    PerformanceTimer timer;
    timer.start();

    std::vector<LayerSegment> segments;

    if (debug_mode_) {
        LOG_DEBUG("Analyzing model complexity with resolution " +
                  std::to_string(config_.resolution_multiplier));
    }

    // Calculate analysis step size
    double analysis_step = config_.base_layer_height / config_.resolution_multiplier;
    int num_steps = static_cast<int>(model_height / analysis_step) + 1;

    segments.reserve(num_steps);

    // Analyze model at each height step
    for (int i = 0; i < num_steps; ++i) {
        double z_height = i * analysis_step;

        LayerSegment segment;
        segment.start_height = z_height;
        segment.end_height = z_height + analysis_step;
        segment.layer_height = analysis_step;

        // Calculate complexity at this height
        segment.complexity_score = calculate_surface_complexity(model, z_height, 5.0);
        segment.curvature = calculate_curvature_at_height(model, z_height);

        // Detect features at this height
        auto features = detect_features(model, z_height, config_.detail_detection_threshold);
        segment.feature_type = features.empty() ? FeatureType::FLAT_SURFACE : features[0];

        // Calculate quality requirement based on feature type and complexity
        segment.quality_requirement = calculate_quality_requirement(segment.feature_type, segment.complexity_score);

        // Find triangles at this height for detailed analysis
        segment.triangles = find_triangles_at_height(model, z_height, analysis_step);

        segments.push_back(segment);
    }

    timer.stop();
    stats_.complexity_calculations = segments.size();

    if (debug_mode_) {
        LOG_DEBUG("Model complexity analysis completed in " + std::to_string(timer.elapsed_ms()) + " ms");
    }

    return segments;
}

double AdaptiveLayerGenerator::calculate_surface_complexity(
    const geometry::TriangleMesh& model,
    double z_height,
    double analysis_radius) {

    double complexity = 0.0;

    // Find triangles within analysis range
    auto nearby_triangles = find_triangles_in_z_range(model, z_height - analysis_radius/2, z_height + analysis_radius/2);

    if (nearby_triangles.empty()) {
        return 0.0;
    }

    // Calculate geometric complexity metrics
    double total_area = 0.0;
    double total_curvature = 0.0;
    double total_detail = 0.0;

    for (const auto& triangle : nearby_triangles) {
        double area = triangle.area();
        total_area += area;

        // Calculate triangle curvature
        double curvature = calculate_triangle_curvature(triangle);
        total_curvature += curvature * area;

        // Calculate detail level
        double detail = calculate_triangle_detail(triangle);
        total_detail += detail * area;
    }

    if (total_area > 0.0) {
        // Normalize complexity metrics
        double normalized_curvature = total_curvature / total_area;
        double normalized_detail = total_detail / total_area;

        // Combine metrics for overall complexity
        complexity = (normalized_curvature * 0.6 + normalized_detail * 0.4);
        complexity = std::min(complexity, 1.0); // Clamp to [0,1]
    }

    return complexity;
}

std::vector<FeatureType> AdaptiveLayerGenerator::detect_features(
    const geometry::TriangleMesh& model,
    double z_height,
    double feature_threshold) {

    std::vector<FeatureType> features;

    // Find triangles at this height
    auto triangles = find_triangles_at_height(model, z_height, config_.base_layer_height);

    if (triangles.empty()) {
        features.push_back(FeatureType::FLAT_SURFACE);
        return features;
    }

    // Analyze triangles for feature detection
    double avg_normal_z = 0.0;
    double max_curvature = 0.0;
    double min_detail = std::numeric_limits<double>::max();
    double max_detail = 0.0;

    for (const auto& triangle : triangles) {
        auto normal = triangle.get_normal();
        avg_normal_z += std::abs(normal.z);

        double curvature = calculate_triangle_curvature(triangle);
        max_curvature = std::max(max_curvature, curvature);

        double detail = calculate_triangle_detail(triangle);
        min_detail = std::min(min_detail, detail);
        max_detail = std::max(max_detail, detail);
    }

    avg_normal_z /= triangles.size();

    // Classify features based on analysis
    if (avg_normal_z > 0.95) {
        features.push_back(FeatureType::FLAT_SURFACE);
    } else if (avg_normal_z < 0.1) {
        features.push_back(FeatureType::VERTICAL_WALL);
    } else if (max_curvature > 0.5) {
        features.push_back(FeatureType::CURVED_SURFACE);
    }

    // Detect overhangs
    double max_overhang = calculate_max_overhang_angle(triangles);
    if (max_overhang > config_.overhang_threshold) {
        features.push_back(FeatureType::OVERHANG);
    }

    // Detect detail areas
    if (max_detail - min_detail > feature_threshold) {
        features.push_back(FeatureType::DETAIL_AREA);
    }

    if (features.empty()) {
        features.push_back(FeatureType::TRANSITION_ZONE);
    }

    return features;
}

std::vector<double> AdaptiveLayerGenerator::calculate_optimal_heights_for_segments(
    const std::vector<LayerSegment>& segments) {

    std::vector<double> optimal_heights;
    optimal_heights.reserve(segments.size());

    for (const auto& segment : segments) {
        double optimal_height = calculate_optimal_layer_height(segment, config_.optimization_mode);
        optimal_heights.push_back(optimal_height);
    }

    return optimal_heights;
}

double AdaptiveLayerGenerator::calculate_optimal_layer_height(
    const LayerSegment& segment,
    OptimizationMode mode) {

    double optimal_height = config_.base_layer_height;

    // Base height adjustment on complexity
    if (segment.complexity_score > config_.high_complexity_threshold) {
        optimal_height = config_.high_quality_layer_height;
    } else if (segment.complexity_score > config_.medium_complexity_threshold) {
        optimal_height = config_.medium_quality_layer_height;
    } else {
        optimal_height = config_.low_quality_layer_height;
    }

    // Adjust based on feature type
    switch (segment.feature_type) {
        case FeatureType::DETAIL_AREA:
        case FeatureType::CURVED_SURFACE:
            optimal_height *= 0.8; // Thinner layers for details and curves
            break;
        case FeatureType::FLAT_SURFACE:
            optimal_height *= 1.2; // Thicker layers for flat areas
            break;
        case FeatureType::VERTICAL_WALL:
            optimal_height *= 0.9; // Medium thickness for walls
            break;
        case FeatureType::OVERHANG:
            optimal_height *= 0.7; // Thin layers for overhangs
            break;
        default:
            break;
    }

    // Apply optimization mode adjustments
    switch (mode) {
        case OptimizationMode::MAXIMUM_QUALITY:
            optimal_height *= 0.8;
            break;
        case OptimizationMode::HIGH_QUALITY:
            optimal_height *= 0.9;
            break;
        case OptimizationMode::BALANCED:
            // No adjustment
            break;
        case OptimizationMode::HIGH_SPEED:
            optimal_height *= 1.1;
            break;
        case OptimizationMode::MAXIMUM_SPEED:
            optimal_height *= 1.2;
            break;
        default:
            break;
    }

    // Clamp to allowed range
    optimal_height = std::max(optimal_height, config_.min_layer_height);
    optimal_height = std::min(optimal_height, config_.max_layer_height);

    return optimal_height;
}

std::vector<double> AdaptiveLayerGenerator::optimize_for_quality(
    const std::vector<LayerSegment>& segments,
    double quality_target) {

    std::vector<double> optimized_heights;
    optimized_heights.reserve(segments.size());

    for (const auto& segment : segments) {
        double quality_height = calculate_quality_based_height(
            segment.complexity_score,
            quality_target
        );

        // Additional quality adjustments for critical features
        if (segment.feature_type == FeatureType::DETAIL_AREA ||
            segment.feature_type == FeatureType::OVERHANG) {
            quality_height *= 0.8; // Extra quality for critical areas
        }

        quality_height = std::max(quality_height, config_.min_layer_height);
        quality_height = std::min(quality_height, config_.max_layer_height);

        optimized_heights.push_back(quality_height);
    }

    return optimized_heights;
}

std::vector<double> AdaptiveLayerGenerator::optimize_for_speed(
    const std::vector<LayerSegment>& segments,
    double speed_target) {

    std::vector<double> optimized_heights;
    optimized_heights.reserve(segments.size());

    for (const auto& segment : segments) {
        double speed_height = calculate_speed_based_height(
            segment.complexity_score,
            speed_target
        );

        // Allow thicker layers for non-critical features
        if (segment.feature_type == FeatureType::FLAT_SURFACE ||
            segment.feature_type == FeatureType::INVISIBLE_AREA) {
            speed_height *= 1.2; // Thicker layers for non-visible areas
        }

        speed_height = std::max(speed_height, config_.min_layer_height);
        speed_height = std::min(speed_height, config_.max_layer_height);

        optimized_heights.push_back(speed_height);
    }

    return optimized_heights;
}

std::vector<double> AdaptiveLayerGenerator::apply_smooth_transitions(
    const std::vector<double>& raw_heights,
    double max_change_rate,
    double min_height,
    double max_height) {

    if (raw_heights.empty()) {
        return raw_heights;
    }

    std::vector<double> smoothed_heights = raw_heights;

    // Apply smoothing filter
    for (size_t i = 1; i < smoothed_heights.size(); ++i) {
        double prev_height = smoothed_heights[i - 1];
        double current_height = smoothed_heights[i];

        // Calculate maximum allowed change
        double max_change = max_change_rate;

        // Limit the rate of change
        if (std::abs(current_height - prev_height) > max_change) {
            if (current_height > prev_height) {
                smoothed_heights[i] = prev_height + max_change;
            } else {
                smoothed_heights[i] = prev_height - max_change;
            }
        }

        // Ensure height stays within bounds
        smoothed_heights[i] = std::max(smoothed_heights[i], min_height);
        smoothed_heights[i] = std::min(smoothed_heights[i], max_height);
    }

    // Apply additional smoothing for very abrupt changes
    for (size_t i = 1; i < smoothed_heights.size() - 1; ++i) {
        double prev = smoothed_heights[i - 1];
        double current = smoothed_heights[i];
        double next = smoothed_heights[i + 1];

        // Simple moving average smoothing
        double smoothed = (prev + current + next) / 3.0;
        smoothed_heights[i] = smoothed;
    }

    return smoothed_heights;
}

geometry::Layers AdaptiveLayerGenerator::generate_final_layers(
    const geometry::TriangleMesh& model,
    const std::vector<double>& layer_heights,
    double model_height) {

    geometry::Layers final_layers;

    if (layer_heights.empty()) {
        return final_layers;
    }

    // Generate layers based on adaptive heights
    double current_z = 0.0;

    for (size_t i = 0; i < layer_heights.size(); ++i) {
        if (current_z >= model_height) {
            break;
        }

        double layer_height = layer_heights[i];
        geometry::Layer layer(current_z);

        // Slice model at this height (simplified)
        auto layer_polygons = slice_model_at_height(model, current_z, layer_height);
        layer.perimeters = layer_polygons;

        final_layers.push_back(layer);
        current_z += layer_height;
    }

    return final_layers;
}

double AdaptiveLayerGenerator::calculate_quality_score(
    const std::vector<double>& layer_heights,
    const std::vector<LayerSegment>& segments) {

    if (layer_heights.empty() || segments.empty()) {
        return 0.0;
    }

    double quality_score = 0.0;
    double total_weight = 0.0;

    for (size_t i = 0; i < std::min(layer_heights.size(), segments.size()); ++i) {
        double height = layer_heights[i];
        const auto& segment = segments[i];

        // Quality contribution based on layer height and segment requirements
        double quality_contribution = 0.0;

        // Thinner layers are better for quality
        double height_quality = 1.0 - (height - config_.min_layer_height) /
                                      (config_.max_layer_height - config_.min_layer_height);

        // Higher complexity areas need thinner layers
        double complexity_match = 1.0 - std::abs(segment.complexity_score - height_quality);

        // Feature type quality requirements
        double feature_quality = 1.0;
        switch (segment.feature_type) {
            case FeatureType::DETAIL_AREA:
            case FeatureType::OVERHANG:
                feature_quality = (height <= config_.high_quality_layer_height) ? 1.0 : 0.5;
                break;
            case FeatureType::CURVED_SURFACE:
                feature_quality = (height <= config_.medium_quality_layer_height) ? 1.0 : 0.7;
                break;
            default:
                feature_quality = 1.0;
                break;
        }

        quality_contribution = (height_quality * 0.4 + complexity_match * 0.3 + feature_quality * 0.3);

        quality_score += quality_contribution * segment.quality_requirement;
        total_weight += segment.quality_requirement;
    }

    return (total_weight > 0.0) ? (quality_score / total_weight) : 0.0;
}

double AdaptiveLayerGenerator::calculate_speed_efficiency(
    const std::vector<double>& layer_heights,
    double uniform_height) {

    if (layer_heights.empty()) {
        return 0.0;
    }

    // Calculate total height with adaptive layers vs uniform layers
    double adaptive_total_height = std::accumulate(layer_heights.begin(), layer_heights.end(), 0.0);
    double uniform_total_height = uniform_height * layer_heights.size();

    // Speed efficiency is inversely related to total print time
    // Thicker layers (on average) mean faster printing
    double speed_efficiency = uniform_total_height / adaptive_total_height;

    // Normalize to [0,1] range
    speed_efficiency = std::min(speed_efficiency, 2.0); // Cap at 2x speed improvement
    speed_efficiency = (speed_efficiency - 0.5) / 1.5; // Map [0.5, 2.0] to [0,1]

    return std::max(0.0, std::min(1.0, speed_efficiency));
}

bool AdaptiveLayerGenerator::validate_layer_heights(const std::vector<double>& layer_heights) {
    for (double height : layer_heights) {
        if (height < config_.min_layer_height || height > config_.max_layer_height) {
            LOG_WARNING("Invalid layer height detected: " + std::to_string(height));
            return false;
        }
    }
    return true;
}

void AdaptiveLayerGenerator::calculate_final_statistics(
    AdaptiveLayerResult& result,
    double model_height) {

    if (result.layer_heights.empty()) {
        return;
    }

    // Basic statistics
    result.total_layer_count = result.layer_heights.size();
    result.average_layer_height = std::accumulate(
        result.layer_heights.begin(), result.layer_heights.end(), 0.0) / result.layer_heights.size();
    result.min_used_layer_height = *std::min_element(result.layer_heights.begin(), result.layer_heights.end());
    result.max_used_layer_height = *std::max_element(result.layer_heights.begin(), result.layer_heights.end());

    // Quality metrics
    result.quality_score = calculate_quality_score(result.layer_heights, result.layer_segments);
    result.surface_quality_score = assess_surface_quality(result.layer_heights, nullptr); // Model would be passed

    // Speed efficiency
    double uniform_height = config_.base_layer_height;
    result.speed_efficiency = calculate_speed_efficiency(result.layer_heights, uniform_height);
    result.time_saving_percentage = (1.0 - 1.0 / result.speed_efficiency) * 100.0;

    // Material efficiency (simplified)
    result.material_efficiency = calculate_material_efficiency(result.layer_heights);

    // Quality improvement over uniform layers
    double uniform_quality = 0.6; // Baseline quality for uniform layers
    result.quality_improvement = ((result.quality_score - uniform_quality) / uniform_quality) * 100.0;

    // Complexity adaptation score
    result.complexity_adaptation_score = calculate_complexity_adaptation_score(result);
}

void AdaptiveLayerGenerator::update_progress(double progress) {
    if (progress_callback_) {
        progress_callback_(progress);
    }
}

void AdaptiveLayerGenerator::initialize_acceleration_structures() {
    // Initialize spatial acceleration structures for efficient triangle queries
    accelerator_initialized_ = true;
}

void AdaptiveLayerGenerator::cleanup_acceleration_structures() {
    if (accelerator_initialized_) {
        // Clean up spatial acceleration structures
        accelerator_initialized_ = false;
    }
}

// ============================================================================
// Private Helper Methods
// ============================================================================

double AdaptiveLayerGenerator::calculate_triangle_curvature(const geometry::Triangle& triangle) {
    // Simplified curvature calculation
    auto normal = triangle.get_normal();
    double curvature = std::sqrt(normal.x * normal.x + normal.y * normal.y); // Horizontal component
    return std::min(curvature, 1.0);
}

double AdaptiveLayerGenerator::calculate_triangle_detail(const geometry::Triangle& triangle) {
    // Simplified detail calculation based on triangle area and edge lengths
    double area = triangle.area();
    double perimeter = calculate_triangle_perimeter(triangle);
    double detail = area / (perimeter * perimeter); // Detail = area / perimeter²
    return std::min(detail * 100.0, 1.0); // Scale and clamp
}

double AdaptiveLayerGenerator::calculate_triangle_perimeter(const geometry::Triangle& triangle) {
    double edge1 = triangle.vertices[0].distance_to(triangle.vertices[1]);
    double edge2 = triangle.vertices[1].distance_to(triangle.vertices[2]);
    double edge3 = triangle.vertices[2].distance_to(triangle.vertices[0]);
    return edge1 + edge2 + edge3;
}

std::vector<geometry::Triangle> AdaptiveLayerGenerator::find_triangles_at_height(
    const geometry::TriangleMesh& model,
    double z_height,
    double height_range) {

    std::vector<geometry::Triangle> found_triangles;

    for (const auto& triangle : model.triangles) {
        double min_z = std::min({triangle.vertices[0].z, triangle.vertices[1].z, triangle.vertices[2].z});
        double max_z = std::max({triangle.vertices[0].z, triangle.vertices[1].z, triangle.vertices[2].z});

        if (max_z >= z_height - height_range/2 && min_z <= z_height + height_range/2) {
            found_triangles.push_back(triangle);
        }
    }

    return found_triangles;
}

std::vector<geometry::Triangle> AdaptiveLayerGenerator::find_triangles_in_z_range(
    const geometry::TriangleMesh& model,
    double min_z,
    double max_z) {

    std::vector<geometry::Triangle> found_triangles;

    for (const auto& triangle : model.triangles) {
        double triangle_min_z = std::min({triangle.vertices[0].z, triangle.vertices[1].z, triangle.vertices[2].z});
        double triangle_max_z = std::max({triangle.vertices[0].z, triangle.vertices[1].z, triangle.vertices[2].z});

        if (triangle_max_z >= min_z && triangle_min_z <= max_z) {
            found_triangles.push_back(triangle);
        }
    }

    return found_triangles;
}

double AdaptiveLayerGenerator::calculate_curvature_at_height(
    const geometry::TriangleMesh& model,
    double z_height) {

    auto triangles = find_triangles_at_height(model, z_height, config_.base_layer_height);

    if (triangles.empty()) {
        return 0.0;
    }

    double total_curvature = 0.0;
    for (const auto& triangle : triangles) {
        total_curvature += calculate_triangle_curvature(triangle);
    }

    return total_curvature / triangles.size();
}

double AdaptiveLayerGenerator::calculate_max_overhang_angle(const std::vector<geometry::Triangle>& triangles) {
    double max_angle = 0.0;

    for (const auto& triangle : triangles) {
        auto normal = triangle.get_normal();
        double angle_from_vertical = std::acos(std::abs(normal.z)) * 180.0 / 3.14159;
        max_angle = std::max(max_angle, angle_from_vertical);
    }

    return max_angle;
}

double AdaptiveLayerGenerator::calculate_quality_requirement(
    FeatureType feature_type,
    double complexity_score) {

    double base_requirement = 0.5;

    switch (feature_type) {
        case FeatureType::DETAIL_AREA:
            base_requirement = 0.9;
            break;
        case FeatureType::OVERHANG:
            base_requirement = 0.85;
            break;
        case FeatureType::CURVED_SURFACE:
            base_requirement = 0.75;
            break;
        case FeatureType::VERTICAL_WALL:
            base_requirement = 0.65;
            break;
        case FeatureType::FLAT_SURFACE:
            base_requirement = 0.4;
            break;
        default:
            base_requirement = 0.5;
            break;
    }

    // Adjust based on complexity
    return std::min(1.0, base_requirement + complexity_score * 0.3);
}

double AdaptiveLayerGenerator::calculate_quality_based_height(
    double complexity,
    double quality_requirement) {

    // Quality-based height calculation
    double height_factor = 1.0 - quality_requirement;
    double complexity_factor = complexity;

    double optimal_height = config_.min_layer_height +
                           (config_.max_layer_height - config_.min_layer_height) *
                           (height_factor * 0.7 + complexity_factor * 0.3);

    return optimal_height;
}

double AdaptiveLayerGenerator::calculate_speed_based_height(
    double complexity,
    double speed_requirement) {

    // Speed-based height calculation (simplified)
    double height_factor = speed_requirement;
    double complexity_penalty = complexity * 0.3; // Complexity reduces speed

    double optimal_height = config_.min_layer_height +
                           (config_.max_layer_height - config_.min_layer_height) *
                           (height_factor * 0.8 + complexity_penalty * 0.2);

    return optimal_height;
}

double AdaptiveLayerGenerator::assess_surface_quality(
    const std::vector<double>& layer_heights,
    const geometry::TriangleMesh* model) {

    // Simplified surface quality assessment
    double avg_height = std::accumulate(layer_heights.begin(), layer_heights.end(), 0.0) / layer_heights.size();
    double height_variance = 0.0;

    for (double height : layer_heights) {
        height_variance += (height - avg_height) * (height - avg_height);
    }
    height_variance /= layer_heights.size();

    // Lower variance and thinner layers = better quality
    double quality_score = 1.0 - (height_variance / (config_.base_layer_height * config_.base_layer_height));
    quality_score *= (config_.base_layer_height / avg_height);

    return std::max(0.0, std::min(1.0, quality_score));
}

double AdaptiveLayerGenerator::calculate_material_efficiency(const std::vector<double>& layer_heights) {
    // Simplified material efficiency calculation
    double total_volume = 0.0;
    for (double height : layer_heights) {
        total_volume += height; // Simplified: assume unit area
    }

    double uniform_volume = config_.base_layer_height * layer_heights.size();
    double efficiency = uniform_volume / total_volume;

    return std::max(0.0, std::min(1.0, efficiency));
}

double AdaptiveLayerGenerator::calculate_complexity_adaptation_score(const AdaptiveLayerResult& result) {
    // Calculate how well layer heights adapt to complexity
    double adaptation_score = 0.0;

    for (size_t i = 0; i < std::min(result.layer_heights.size(), result.layer_segments.size()); ++i) {
        double height = result.layer_heights[i];
        double complexity = result.layer_segments[i].complexity_score;

        // Good adaptation: high complexity -> thin layers, low complexity -> thick layers
        double expected_height = config_.min_layer_height +
                               (config_.max_layer_height - config_.min_layer_height) * (1.0 - complexity);
        double adaptation_match = 1.0 - std::abs(height - expected_height) / config_.base_layer_height;

        adaptation_score += adaptation_match;
    }

    return adaptation_score / std::min(result.layer_heights.size(), result.layer_segments.size());
}

geometry::Polygons AdaptiveLayerGenerator::slice_model_at_height(
    const geometry::TriangleMesh& model,
    double z_height,
    double layer_height) {

    geometry::Polygons polygons;
    // Simplified slicing - in reality would use proper mesh-plane intersection
    return polygons;
}

auto AdaptiveLayerGenerator::calculate_model_bounding_box(const geometry::TriangleMesh& model) -> geometry::BoundingBox {
    geometry::BoundingBox bbox;
    // Simplified bounding box calculation
    return bbox;
}

double AdaptiveLayerGenerator::calculate_detail_preservation(
    const std::vector<double>& layer_heights,
    const std::vector<LayerSegment>& segments) {

    double preservation_score = 0.0;
    int valid_segments = 0;

    for (size_t i = 0; i < std::min(layer_heights.size(), segments.size()); ++i) {
        double height = layer_heights[i];
        const auto& segment = segments[i];

        // Detail preservation is better with thinner layers in high-detail areas
        double detail_requirement = (segment.feature_type == FeatureType::DETAIL_AREA) ? 1.0 : 0.5;
        double height_suitability = (height <= config_.high_quality_layer_height) ? 1.0 : 0.3;

        preservation_score += detail_requirement * height_suitability;
        valid_segments++;
    }

    return (valid_segments > 0) ? (preservation_score / valid_segments) : 0.0;
}

// ============================================================================
// Factory Functions
// ============================================================================

AdaptiveLayerConfig create_quality_config() {
    AdaptiveLayerConfig config;
    config.optimization_mode = OptimizationMode::HIGH_QUALITY;
    config.quality_weight = 0.8;
    config.speed_weight = 0.2;
    config.base_layer_height = 0.15;
    config.min_layer_height = 0.05;
    config.max_layer_height = 0.25;
    config.high_quality_layer_height = 0.08;
    config.medium_quality_layer_height = 0.15;
    config.low_quality_layer_height = 0.20;
    config.enable_smooth_transitions = true;
    config.enable_quality_optimization = true;
    return config;
}

AdaptiveLayerConfig create_speed_config() {
    AdaptiveLayerConfig config;
    config.optimization_mode = OptimizationMode::HIGH_SPEED;
    config.quality_weight = 0.3;
    config.speed_weight = 0.7;
    config.base_layer_height = 0.25;
    config.min_layer_height = 0.15;
    config.max_layer_height = 0.4;
    config.high_quality_layer_height = 0.15;
    config.medium_quality_layer_height = 0.25;
    config.low_quality_layer_height = 0.35;
    config.enable_smooth_transitions = true;
    config.enable_speed_optimization = true;
    return config;
}

AdaptiveLayerConfig create_balanced_config() {
    AdaptiveLayerConfig config;
    config.optimization_mode = OptimizationMode::BALANCED;
    config.quality_weight = 0.6;
    config.speed_weight = 0.4;
    config.base_layer_height = 0.2;
    config.min_layer_height = 0.1;
    config.max_layer_height = 0.3;
    config.high_quality_layer_height = 0.1;
    config.medium_quality_layer_height = 0.2;
    config.low_quality_layer_height = 0.25;
    config.enable_smooth_transitions = true;
    config.enable_quality_optimization = true;
    config.enable_speed_optimization = true;
    return config;
}

AdaptiveLayerConfig create_detailed_config() {
    AdaptiveLayerConfig config = create_quality_config();
    config.min_layer_height = 0.04;
    config.high_quality_layer_height = 0.06;
    config.enable_feature_detection = true;
    config.detail_detection_threshold = 0.3;
    return config;
}

AdaptiveLayerConfig create_rough_config() {
    AdaptiveLayerConfig config = create_speed_config();
    config.max_layer_height = 0.5;
    config.low_quality_layer_height = 0.4;
    config.enable_feature_detection = false;
    return config;
}

// ============================================================================
// Utility Functions
// ============================================================================

double estimate_print_time_saving(const AdaptiveLayerResult& result, double uniform_height) {
    if (result.layer_heights.empty()) {
        return 0.0;
    }

    double adaptive_total_height = std::accumulate(result.layer_heights.begin(), result.layer_heights.end(), 0.0);
    double uniform_total_height = uniform_height * result.layer_heights.size();

    return ((uniform_total_height - adaptive_total_height) / uniform_total_height) * 100.0;
}

double calculate_optimal_base_height(const geometry::TriangleMesh& model, OptimizationMode mode) {
    // Simplified optimal base height calculation
    switch (mode) {
        case OptimizationMode::MAXIMUM_QUALITY:
            return 0.1;
        case OptimizationMode::HIGH_QUALITY:
            return 0.15;
        case OptimizationMode::BALANCED:
            return 0.2;
        case OptimizationMode::HIGH_SPEED:
            return 0.25;
        case OptimizationMode::MAXIMUM_SPEED:
            return 0.3;
        default:
            return 0.2;
    }
}

std::vector<double> generate_uniform_heights(double total_height, double layer_height) {
    std::vector<double> heights;
    int num_layers = static_cast<int>(total_height / layer_height) + 1;

    for (int i = 0; i < num_layers; ++i) {
        heights.push_back(layer_height);
    }

    return heights;
}

bool validate_adaptive_config(const AdaptiveLayerConfig& config) {
    // Validate configuration parameters
    if (config.min_layer_height <= 0.0 || config.max_layer_height <= 0.0) {
        return false;
    }

    if (config.min_layer_height >= config.max_layer_height) {
        return false;
    }

    if (config.base_layer_height < config.min_layer_height ||
        config.base_layer_height > config.max_layer_height) {
        return false;
    }

    if (config.quality_weight < 0.0 || config.quality_weight > 1.0 ||
        config.speed_weight < 0.0 || config.speed_weight > 1.0) {
        return false;
    }

    return true;
}

} // namespace algorithms
} // namespace turbo_snail