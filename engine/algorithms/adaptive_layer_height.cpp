#include "adaptive_layer_height.hpp"
#include <cmath>
#include <algorithm>
#include <numeric>
#include <unordered_map>
#include <queue>
#include <thread>
#include <mutex>
#include <fstream>
#include <sstream>
#include "../geometry/geometry.hpp"
#include "../config/print_config.hpp"
#include "../utils/logging.hpp"

namespace turbo_snail {
namespace engine {
namespace algorithms {

// ============================================================================
// AdaptiveLayerOptimizer Implementation
// ============================================================================

AdaptiveLayerOptimizer::AdaptiveLayerOptimizer(const AdaptiveLayerConfig& config)
    : config_(config), accelerator_initialized_(false) {

    initialize_acceleration_structures();
}

AdaptiveLayerOptimizer::~AdaptiveLayerOptimizer() {
    cleanup_acceleration_structures();
}

AdaptiveLayerAnalysis AdaptiveLayerOptimizer::optimize_layer_heights(
    const std::shared_ptr<geometry::Mesh>& mesh,
    const std::vector<double>& base_layer_heights,
    const config::PrintConfig& print_config) {

    AdaptiveLayerAnalysis analysis;
    analysis.layers_analyzed = base_layer_heights.size();

    utils::PerformanceTimer timer;
    timer.start();

    try {
        // Apply optimization strategy based on configuration
        switch (config_.strategy) {
            case AdaptationStrategy::QUALITY_PRIORITY:
                analysis = apply_quality_priority_strategy(mesh, base_layer_heights, print_config);
                break;
            case AdaptationStrategy::SPEED_PRIORITY:
                analysis = apply_speed_priority_strategy(mesh, base_layer_heights, print_config);
                break;
            case AdaptationStrategy::BALANCED:
                analysis = apply_balanced_strategy(mesh, base_layer_heights, print_config);
                break;
            case AdaptationStrategy::SURFACE_AWARE:
                analysis = apply_surface_aware_adaptation(mesh, base_layer_heights, print_config);
                break;
            case AdaptationStrategy::FEATURE_PRESERVING:
                // Feature preservation is integrated into other strategies
                analysis = apply_quality_priority_strategy(mesh, base_layer_heights, print_config);
                break;
            default:
                analysis = apply_balanced_strategy(mesh, base_layer_heights, print_config);
                break;
        }

        // Apply smooth transitions if enabled
        if (config_.enable_smooth_transitions && !analysis.adjustments.empty()) {
            std::vector<double> raw_heights = base_layer_heights;
            for (const auto& adjustment : analysis.adjustments) {
                if (adjustment.layer_index < raw_heights.size()) {
                    raw_heights[adjustment.layer_index] = adjustment.adjusted_height;
                }
            }

            std::vector<double> smooth_heights = apply_smooth_transitions(raw_heights, config_);

            // Update adjustments with smoothed heights
            for (auto& adjustment : analysis.adjustments) {
                if (adjustment.layer_index < smooth_heights.size()) {
                    adjustment.adjusted_height = smooth_heights[adjustment.layer_index];
                    adjustment.height_ratio = adjustment.adjusted_height / adjustment.original_height;
                }
            }
        }

        // Validate adaptation results
        if (config_.validate_adaptation) {
            std::vector<double> final_heights = base_layer_heights;
            for (const auto& adjustment : analysis.adjustments) {
                if (adjustment.layer_index < final_heights.size()) {
                    final_heights[adjustment.layer_index] = adjustment.adjusted_height;
                }
            }

            analysis.meets_printability_constraints = validate_layer_heights(final_heights, config_);
            analysis.validation_errors = identify_constraint_violations(final_heights, config_);

            if (!analysis.meets_printability_constraints) {
                analysis.adaptation_successful = false;
                analysis.recommendations.push_back("Consider relaxing adaptation constraints");
            }
        }

        // Calculate overall metrics
        analysis.overall_quality_improvement = calculate_overall_quality_improvement(analysis.adjustments);
        analysis.overall_speed_improvement = calculate_overall_speed_improvement(analysis.adjustments);
        analysis.material_savings_percent = calculate_material_savings(base_layer_heights, final_heights);

        analysis.adaptation_successful = true;

    } catch (const std::exception& e) {
        analysis.adaptation_successful = false;
        analysis.validation_errors.push_back("Optimization failed: " + std::string(e.what()));
    }

    timer.stop();
    analysis.adaptation_time_ms = timer.elapsed_ms();

    // Update statistics
    stats_.optimization_runs++;
    stats_.meshes_optimized++;
    stats_.layers_adjusted += analysis.layers_adjusted;
    stats_.total_optimization_time += analysis.adaptation_time_ms;
    if (analysis.overall_quality_improvement > 0.0) {
        stats_.average_quality_improvement =
            (stats_.average_quality_improvement * (stats_.optimization_runs - 1) + analysis.overall_quality_improvement) /
            stats_.optimization_runs;
    }
    if (analysis.overall_speed_improvement > 0.0) {
        stats_.average_speed_improvement =
            (stats_.average_speed_improvement * (stats_.optimization_runs - 1) + analysis.overall_speed_improvement) /
            stats_.optimization_runs;
    }

    return analysis;
}

AdaptiveLayerAnalysis AdaptiveLayerOptimizer::optimize_for_surface_quality(
    const std::shared_ptr<geometry::Mesh>& mesh,
    const std::vector<double>& base_layer_heights,
    const config::PrintConfig& print_config) {

    AdaptiveLayerConfig quality_config = config_;
    quality_config.strategy = AdaptationStrategy::QUALITY_PRIORITY;
    quality_config.quality_requirement = QualityRequirement::VISUAL_EXCELLENCE;
    quality_config.quality_threshold = 0.8;
    quality_config.min_layer_height = 0.04;  // Very fine layers for high quality

    AdaptiveLayerOptimizer quality_optimizer(quality_config);
    return quality_optimizer.optimize_layer_heights(mesh, base_layer_heights, print_config);
}

AdaptiveLayerAnalysis AdaptiveLayerOptimizer::optimize_for_print_speed(
    const std::shared_ptr<geometry::Mesh>& mesh,
    const std::vector<double>& base_layer_heights,
    const config::PrintConfig& print_config) {

    AdaptiveLayerConfig speed_config = config_;
    speed_config.strategy = AdaptationStrategy::SPEED_PRIORITY;
    speed_config.quality_requirement = QualityRequirement::RAPID_PRODUCTION;
    speed_config.quality_threshold = 0.5;
    speed_config.max_layer_height = 0.32;  // Maximum layer height for speed

    AdaptiveLayerOptimizer speed_optimizer(speed_config);
    return speed_optimizer.optimize_layer_heights(mesh, base_layer_heights, print_config);
}

// ============================================================================
// Optimization Strategy Implementations
// ============================================================================

AdaptiveLayerAnalysis AdaptiveLayerOptimizer::apply_quality_priority_strategy(
    const std::shared_ptr<geometry::Mesh>& mesh,
    const std::vector<double>& base_heights,
    const config::PrintConfig& print_config) {

    AdaptiveLayerAnalysis analysis;

    // Analyze surface characteristics
    std::map<size_t, double> surface_angles = analyze_surface_angles(mesh, base_heights);
    std::map<size_t, double> curvature_values = analyze_curvature_profiles(mesh, base_heights);
    std::map<size_t, double> feature_sizes = detect_feature_sizes(mesh, base_heights);

    analysis.surface_angles = surface_angles;
    analysis.curvature_values = curvature_values;
    analysis.feature_sizes = feature_sizes;

    // Generate optimized layer heights
    std::vector<double> optimized_heights = optimize_height_sequence(mesh, base_heights, print_config, analysis);

    // Create adjustment records
    for (size_t i = 0; i < base_heights.size(); ++i) {
        if (i < optimized_heights.size() && std::abs(optimized_heights[i] - base_heights[i]) > 0.001) {
            LayerHeightAdjustment adjustment;
            adjustment.layer_index = i;
            adjustment.original_height = base_heights[i];
            adjustment.adjusted_height = optimized_heights[i];
            adjustment.height_ratio = optimized_heights[i] / base_heights[i];

            // Determine trigger and quality score
            double surface_angle = (surface_angles.find(i) != surface_angles.end()) ? surface_angles.at(i) : 0.0;
            double curvature = (curvature_values.find(i) != curvature_values.end()) ? curvature_values.at(i) : 0.0;
            double feature_size = (feature_sizes.find(i) != feature_sizes.end()) ? feature_sizes.at(i) : 10.0;

            adjustment.trigger = determine_adaptation_trigger(surface_angle, curvature, feature_size, config_);
            adjustment.quality_score = calculate_quality_score(optimized_heights[i], surface_angle, curvature, feature_size, print_config);
            adjustment.speed_improvement = calculate_speed_factor(optimized_heights[i], base_heights[i], print_config);
            adjustment.reasons = generate_adjustment_reasons(base_heights[i], optimized_heights[i], adjustment.trigger, surface_angle, curvature);

            analysis.adjustments.push_back(adjustment);
            analysis.layers_adjusted++;

            if (adjustment.adjusted_height < adjustment.original_height) {
                analysis.layers_quality_optimized++;
            } else if (adjustment.adjusted_height > adjustment.original_height) {
                analysis.layers_speed_optimized++;
            }
        }
    }

    return analysis;
}

AdaptiveLayerAnalysis AdaptiveLayerOptimizer::apply_speed_priority_strategy(
    const std::shared_ptr<geometry::Mesh>& mesh,
    const std::vector<double>& base_heights,
    const config::PrintConfig& print_config) {

    AdaptiveLayerAnalysis analysis;

    // For speed priority, maximize layer heights while maintaining minimum quality
    std::vector<double> optimized_heights = base_heights;

    for (size_t i = 0; i < base_heights.size(); ++i) {
        double current_height = base_heights[i];

        // Analyze surface at this layer
        double surface_angle = calculate_surface_angle(mesh, current_height * i);
        double curvature = calculate_local_curvature(mesh, current_height * i);
        double feature_size = detect_min_feature_size(mesh, current_height * i);

        // Calculate maximum safe height for this layer
        double max_safe_height = config_.max_layer_height;

        // Reduce height for steep surfaces or fine features
        if (surface_angle > config_.surface_angle_threshold) {
            max_safe_height = std::min(max_safe_height, 0.12); // Use fine layers for steep surfaces
        }

        if (feature_size < config_.feature_size_threshold) {
            max_safe_height = std::min(max_safe_height, feature_size * 0.5); // Height proportional to feature size
        }

        if (curvature > config_.curvature_threshold) {
            max_safe_height = std::min(max_safe_height, 0.08); // Fine layers for high curvature
        }

        // Apply maximum safe height
        double optimized_height = std::min(current_height * 1.5, max_safe_height);
        optimized_height = std::max(optimized_height, config_.min_layer_height);

        if (std::abs(optimized_height - current_height) > 0.001) {
            LayerHeightAdjustment adjustment;
            adjustment.layer_index = i;
            adjustment.original_height = current_height;
            adjustment.adjusted_height = optimized_height;
            adjustment.height_ratio = optimized_height / current_height;
            adjustment.trigger = AdaptationTrigger::PERFORMANCE_TARGET;
            adjustment.quality_score = calculate_quality_score(optimized_height, surface_angle, curvature, feature_size, print_config);
            adjustment.speed_improvement = calculate_speed_factor(optimized_height, current_height, print_config);
            adjustment.reasons = {"Speed optimization: increased layer height while maintaining quality"};

            analysis.adjustments.push_back(adjustment);
            analysis.layers_adjusted++;
            analysis.layers_speed_optimized++;
            optimized_heights[i] = optimized_height;
        }
    }

    return analysis;
}

AdaptiveLayerAnalysis AdaptiveLayerOptimizer::apply_balanced_strategy(
    const std::shared_ptr<geometry::Mesh>& mesh,
    const std::vector<double>& base_heights,
    const config::PrintConfig& print_config) {

    AdaptiveLayerAnalysis analysis;

    // Analyze surface characteristics
    std::map<size_t, double> surface_angles = analyze_surface_angles(mesh, base_heights);
    std::map<size_t, double> curvature_values = analyze_curvature_profiles(mesh, base_heights);
    std::map<size_t, double> feature_sizes = detect_feature_sizes(mesh, base_heights);

    analysis.surface_angles = surface_angles;
    analysis.curvature_values = curvature_values;
    analysis.feature_sizes = feature_sizes;

    // Generate balanced optimization
    std::vector<double> optimized_heights = optimize_height_sequence(mesh, base_heights, print_config, analysis);

    // Create adjustment records
    for (size_t i = 0; i < base_heights.size(); ++i) {
        if (i < optimized_heights.size() && std::abs(optimized_heights[i] - base_heights[i]) > 0.001) {
            LayerHeightAdjustment adjustment;
            adjustment.layer_index = i;
            adjustment.original_height = base_heights[i];
            adjustment.adjusted_height = optimized_heights[i];
            adjustment.height_ratio = optimized_heights[i] / base_heights[i];

            double surface_angle = (surface_angles.find(i) != surface_angles.end()) ? surface_angles.at(i) : 0.0;
            double curvature = (curvature_values.find(i) != curvature_values.end()) ? curvature_values.at(i) : 0.0;
            double feature_size = (feature_sizes.find(i) != feature_sizes.end()) ? feature_sizes.at(i) : 10.0;

            adjustment.trigger = determine_adaptation_trigger(surface_angle, curvature, feature_size, config_);
            adjustment.quality_score = calculate_quality_score(optimized_heights[i], surface_angle, curvature, feature_size, print_config);
            adjustment.speed_improvement = calculate_speed_factor(optimized_heights[i], base_heights[i], print_config);
            adjustment.reasons = generate_adjustment_reasons(base_heights[i], optimized_heights[i], adjustment.trigger, surface_angle, curvature);

            analysis.adjustments.push_back(adjustment);
            analysis.layers_adjusted++;

            if (adjustment.adjusted_height < adjustment.original_height) {
                analysis.layers_quality_optimized++;
            } else {
                analysis.layers_speed_optimized++;
            }
        }
    }

    return analysis;
}

// ============================================================================
// Core Optimization Algorithms
// ============================================================================

std::vector<double> AdaptiveLayerOptimizer::optimize_height_sequence(
    const std::shared_ptr<geometry::Mesh>& mesh,
    const std::vector<double>& base_heights,
    const config::PrintConfig& print_config,
    AdaptiveLayerAnalysis& analysis) {

    std::vector<double> optimized_heights = base_heights;

    for (size_t i = 0; i < base_heights.size(); ++i) {
        double layer_z = i * base_heights[i]; // Approximate Z height

        // Analyze surface characteristics at this layer
        double surface_angle = calculate_surface_angle(mesh, layer_z);
        double curvature = calculate_local_curvature(mesh, layer_z);
        double feature_size = detect_min_feature_size(mesh, layer_z);

        // Store analysis data
        analysis.surface_angles[i] = surface_angle;
        analysis.curvature_values[i] = curvature;
        analysis.feature_sizes[i] = feature_size;

        // Calculate optimal height for this layer
        double optimal_height = calculate_optimal_height(surface_angle, curvature, feature_size, config_.strategy, config_);

        // Apply constraints
        optimal_height = std::clamp(optimal_height, config_.min_layer_height, config_.max_layer_height);

        // Validate wall thickness constraint
        if (config_.respect_min_wall_thickness && !validate_wall_thickness(optimal_height, print_config)) {
            optimal_height = std::min(optimal_height, config_.min_wall_thickness * 0.5);
            optimal_height = std::max(optimal_height, config_.min_layer_height);
        }

        // Apply height transition constraints
        if (i > 0 && config_.ensure_layer_adhesion) {
            double previous_height = optimized_heights[i - 1];
            double max_ratio = config_.max_height_ratio;

            if (optimal_height > previous_height * max_ratio) {
                optimal_height = previous_height * max_ratio;
            } else if (optimal_height < previous_height / max_ratio) {
                optimal_height = previous_height / max_ratio;
            }
        }

        optimized_heights[i] = optimal_height;

        // Calculate quality score for this layer
        double quality_score = calculate_quality_score(optimal_height, surface_angle, curvature, feature_size, print_config);
        analysis.layer_quality_scores[i] = quality_score;
    }

    return optimized_heights;
}

std::vector<double> AdaptiveLayerOptimizer::apply_smooth_transitions(
    const std::vector<double>& raw_heights,
    const AdaptiveLayerConfig& config) {

    if (!config.enable_smooth_transitions || raw_heights.size() <= config.transition_layers * 2) {
        return raw_heights;
    }

    std::vector<double> smooth_heights = raw_heights;
    int transition_layers = config.transition_layers;
    double smoothness = config.transition_smoothness;

    for (size_t i = transition_layers; i < raw_heights.size() - transition_layers; ++i) {
        double current_height = raw_heights[i];

        // Check if this is a transition point
        bool is_transition = false;
        for (int j = -transition_layers; j <= transition_layers; ++j) {
            if (i + j >= 0 && i + j < raw_heights.size() &&
                std::abs(raw_heights[i + j] - current_height) > current_height * 0.1) {
                is_transition = true;
                break;
            }
        }

        if (is_transition) {
            // Apply smoothing filter
            double weighted_sum = 0.0;
            double total_weight = 0.0;

            for (int j = -transition_layers; j <= transition_layers; ++j) {
                if (i + j >= 0 && i + j < raw_heights.size()) {
                    double distance = std::abs(static_cast<double>(j));
                    double weight = std::exp(-distance * distance * smoothness);
                    weighted_sum += raw_heights[i + j] * weight;
                    total_weight += weight;
                }
            }

            if (total_weight > 0.0) {
                smooth_heights[i] = weighted_sum / total_weight;
            }
        }
    }

    return smooth_heights;
}

// ============================================================================
// Surface Analysis Methods
// ============================================================================

double AdaptiveLayerOptimizer::calculate_surface_angle(
    const std::shared_ptr<geometry::Mesh>& mesh,
    double layer_height) {

    // Simplified surface angle calculation
    // In practice, this would use proper mesh slicing and normal analysis

    // Find faces that intersect with this layer height
    std::vector<geometry::Point3D> intersection_points;

    for (const auto& face : mesh->faces) {
        if (face.size() >= 3) {
            const geometry::Point3D& v0 = mesh->vertices[face[0]];
            const geometry::Point3D& v1 = mesh->vertices[face[1]];
            const geometry::Point3D& v2 = mesh->vertices[face[2]];

            // Check if face intersects with layer height
            double min_z = std::min({v0.z, v1.z, v2.z});
            double max_z = std::max({v0.z, v1.z, v2.z});

            if (layer_height >= min_z && layer_height <= max_z) {
                // Calculate face normal
                geometry::Point3D edge1 = v1 - v0;
                geometry::Point3D edge2 = v2 - v0;
                geometry::Point3D normal = edge1.cross(edge2).normalize();

                // Calculate surface angle (angle between normal and vertical)
                double angle = std::acos(std::abs(normal.z)) * 180.0 / M_PI;
                return angle;
            }
        }
    }

    return 0.0; // Default to horizontal surface
}

double AdaptiveLayerOptimizer::calculate_local_curvature(
    const std::shared_ptr<geometry::Mesh>& mesh,
    double layer_height,
    double search_radius) {

    // Simplified curvature calculation
    // Find vertices near this layer height
    std::vector<size_t> nearby_vertices;

    for (size_t i = 0; i < mesh->vertices.size(); ++i) {
        if (std::abs(mesh->vertices[i].z - layer_height) < search_radius) {
            nearby_vertices.push_back(i);
        }
    }

    if (nearby_vertices.size() < 3) {
        return 0.0;
    }

    // Calculate curvature as variance in vertex positions
    geometry::Point3D centroid(0, 0, 0);
    for (size_t idx : nearby_vertices) {
        centroid = centroid + mesh->vertices[idx];
    }
    centroid = centroid / static_cast<double>(nearby_vertices.size());

    double variance = 0.0;
    for (size_t idx : nearby_vertices) {
        double distance = mesh->vertices[idx].distance_to(centroid);
        variance += distance * distance;
    }
    variance /= nearby_vertices.size();

    return std::sqrt(variance); // Simplified curvature measure
}

double AdaptiveLayerOptimizer::detect_min_feature_size(
    const std::shared_ptr<geometry::Mesh>& mesh,
    double layer_height) {

    // Simplified feature size detection
    // Find minimum edge length near this layer height
    double min_feature_size = std::numeric_limits<double>::max();

    for (const auto& face : mesh->faces) {
        if (face.size() >= 3) {
            // Check if face is near this layer
            const geometry::Point3D& v0 = mesh->vertices[face[0]];
            const geometry::Point3D& v1 = mesh->vertices[face[1]];
            const geometry::Point3D& v2 = mesh->vertices[face[2]];

            double face_z = (v0.z + v1.z + v2.z) / 3.0;

            if (std::abs(face_z - layer_height) < 2.0) { // Within 2mm
                // Calculate edge lengths
                double edge1 = v0.distance_to(v1);
                double edge2 = v1.distance_to(v2);
                double edge3 = v2.distance_to(v0);

                double min_edge = std::min({edge1, edge2, edge3});
                min_feature_size = std::min(min_feature_size, min_edge);
            }
        }
    }

    return min_feature_size != std::numeric_limits<double>::max() ? min_feature_size : 10.0;
}

std::map<size_t, double> AdaptiveLayerOptimizer::analyze_surface_angles(
    const std::shared_ptr<geometry::Mesh>& mesh,
    const std::vector<double>& layer_heights) {

    std::map<size_t, double> angles;

    for (size_t i = 0; i < layer_heights.size(); ++i) {
        double layer_z = i * layer_heights[i];
        angles[i] = calculate_surface_angle(mesh, layer_z);
    }

    return angles;
}

std::map<size_t, double> AdaptiveLayerOptimizer::analyze_curvature_profiles(
    const std::shared_ptr<geometry::Mesh>& mesh,
    const std::vector<double>& layer_heights) {

    std::map<size_t, double> curvatures;

    for (size_t i = 0; i < layer_heights.size(); ++i) {
        double layer_z = i * layer_heights[i];
        curvatures[i] = calculate_local_curvature(mesh, layer_z);
    }

    return curvatures;
}

std::map<size_t, double> AdaptiveLayerOptimizer::detect_feature_sizes(
    const std::shared_ptr<geometry::Mesh>& mesh,
    const std::vector<double>& layer_heights) {

    std::map<size_t, double> feature_sizes;

    for (size_t i = 0; i < layer_heights.size(); ++i) {
        double layer_z = i * layer_heights[i];
        feature_sizes[i] = detect_min_feature_size(mesh, layer_z);
    }

    return feature_sizes;
}

// ============================================================================
// Quality Prediction and Optimization
// ============================================================================

double AdaptiveLayerOptimizer::calculate_optimal_height(
    double surface_angle,
    double curvature,
    double feature_size,
    AdaptationStrategy strategy,
    const AdaptiveLayerConfig& config) {

    double base_height = config.base_layer_height;
    double optimal_height = base_height;

    switch (strategy) {
        case AdaptationStrategy::QUALITY_PRIORITY:
            // Use finer layers for challenging surfaces
            if (surface_angle > config.surface_angle_threshold) {
                optimal_height = base_height * 0.5; // Half height for steep surfaces
            }
            if (curvature > config.curvature_threshold) {
                optimal_height = std::min(optimal_height, base_height * 0.4); // Even finer for high curvature
            }
            if (feature_size < config.feature_size_threshold) {
                optimal_height = std::min(optimal_height, feature_size * 0.3); // Height proportional to feature size
            }
            break;

        case AdaptationStrategy::SPEED_PRIORITY:
            // Use maximum safe height
            optimal_height = config.max_layer_height;
            if (surface_angle > config.surface_angle_threshold) {
                optimal_height = std::min(optimal_height, base_height * 0.8); // Reduce for steep surfaces
            }
            if (feature_size < config.feature_size_threshold) {
                optimal_height = std::min(optimal_height, feature_size * 0.8); // Respect feature size
            }
            break;

        case AdaptationStrategy::BALANCED:
        default:
            // Balanced approach
            if (surface_angle > config.surface_angle_threshold) {
                optimal_height = base_height * 0.7;
            }
            if (curvature > config.curvature_threshold) {
                optimal_height = std::min(optimal_height, base_height * 0.6);
            }
            if (feature_size < config.feature_size_threshold) {
                optimal_height = std::min(optimal_height, feature_size * 0.5);
            }
            break;
    }

    return optimal_height;
}

AdaptationTrigger AdaptiveLayerOptimizer::determine_adaptation_trigger(
    double surface_angle,
    double curvature,
    double feature_size,
    const AdaptiveLayerConfig& config) {

    if (surface_angle > config.surface_angle_threshold) {
        return AdaptationTrigger::SURFACE_ANGLE;
    }
    if (feature_size < config.feature_size_threshold) {
        return AdaptationTrigger::FEATURE_SIZE;
    }
    if (curvature > config.curvature_threshold) {
        return AdaptationTrigger::CURVATURE_CHANGE;
    }

    return AdaptationTrigger::QUALITY_THRESHOLD;
}

double AdaptiveLayerOptimizer::calculate_quality_score(
    double layer_height,
    double surface_angle,
    double curvature,
    double feature_size,
    const config::PrintConfig& print_config) {

    // Base quality score
    double quality_score = 0.7;

    // Adjust based on layer height vs feature size
    double height_to_feature_ratio = layer_height / feature_size;
    if (height_to_feature_ratio < 0.3) {
        quality_score += 0.2; // Good: layer much smaller than features
    } else if (height_to_feature_ratio > 0.8) {
        quality_score -= 0.3; // Poor: layer too large for features
    }

    // Adjust based on surface angle
    if (surface_angle > 60.0) {
        if (layer_height < 0.1) {
            quality_score += 0.1; // Good: fine layers for steep surfaces
        } else {
            quality_score -= 0.2; // Poor: coarse layers for steep surfaces
        }
    }

    // Adjust based on curvature
    if (curvature > 0.1) {
        if (layer_height < 0.08) {
            quality_score += 0.1; // Good: fine layers for high curvature
        } else {
            quality_score -= 0.15; // Poor: coarse layers for high curvature
        }
    }

    return std::clamp(quality_score, 0.0, 1.0);
}

double AdaptiveLayerOptimizer::calculate_speed_factor(
    double layer_height,
    double base_height,
    const config::PrintConfig& print_config) {

    // Speed improvement is proportional to layer height increase
    double height_ratio = layer_height / base_height;

    // Consider that speed can increase with layer height, but not linearly due to other constraints
    double speed_factor = std::sqrt(height_ratio); // Square root relationship

    return speed_factor - 1.0; // Return improvement factor (0.0 = no improvement)
}

std::vector<std::string> AdaptiveLayerOptimizer::generate_adjustment_reasons(
    double original_height,
    double adjusted_height,
    AdaptationTrigger trigger,
    double surface_angle,
    double curvature) {

    std::vector<std::string> reasons;

    switch (trigger) {
        case AdaptationTrigger::SURFACE_ANGLE:
            reasons.push_back("Surface angle adaptation: " + std::to_string(static_cast<int>(surface_angle)) + "° slope detected");
            break;
        case AdaptationTrigger::FEATURE_SIZE:
            reasons.push_back("Feature size adaptation: fine details detected");
            break;
        case AdaptationTrigger::CURVATURE_CHANGE:
            reasons.push_back("Curvature adaptation: high surface curvature detected");
            break;
        case AdaptationTrigger::QUALITY_THRESHOLD:
            reasons.push_back("Quality threshold adaptation: optimizing for surface quality");
            break;
        case AdaptationTrigger::PERFORMANCE_TARGET:
            reasons.push_back("Performance adaptation: optimizing for print speed");
            break;
        default:
            reasons.push_back("General adaptation: optimizing layer parameters");
            break;
    }

    if (adjusted_height < original_height) {
        reasons.push_back("Layer height reduced: " + std::to_string(original_height * 1000.0) + "μm → " +
                           std::to_string(adjusted_height * 1000.0) + "μm");
    } else if (adjusted_height > original_height) {
        reasons.push_back("Layer height increased: " + std::to_string(original_height * 1000.0) + "μm → " +
                           std::to_string(adjusted_height * 1000.0) + "μm");
    }

    return reasons;
}

// ============================================================================
// Validation and Constraint Checking
// ============================================================================

bool AdaptiveLayerOptimizer::validate_layer_heights(
    const std::vector<double>& layer_heights,
    const AdaptiveLayerConfig& config) {

    if (layer_heights.empty()) {
        return false;
    }

    // Check individual height constraints
    for (double height : layer_heights) {
        if (!validate_height_constraints(height, config)) {
            return false;
        }
    }

    // Check height transition constraints
    for (size_t i = 1; i < layer_heights.size(); ++i) {
        if (!validate_height_transition(layer_heights[i - 1], layer_heights[i], config)) {
            return false;
        }
    }

    return true;
}

bool AdaptiveLayerOptimizer::validate_height_constraints(
    double height,
    const AdaptiveLayerConfig& config) {

    return height >= config.min_layer_height && height <= config.max_layer_height;
}

bool AdaptiveLayerOptimizer::validate_height_transition(
    double current_height,
    double next_height,
    const AdaptiveLayerConfig& config) {

    if (!config.ensure_layer_adhesion) {
        return true;
    }

    double ratio = next_height / current_height;
    return ratio >= (1.0 / config.max_height_ratio) && ratio <= config.max_height_ratio;
}

bool AdaptiveLayerOptimizer::validate_wall_thickness(
    double layer_height,
    const config::PrintConfig& print_config) {

    // Simplified wall thickness validation
    double min_printable_wall = layer_height * 2.0; // Very simplified
    return min_printable_wall >= print_config.nozzle_diameter * 0.4;
}

std::vector<std::string> AdaptiveLayerOptimizer::identify_constraint_violations(
    const std::vector<double>& layer_heights,
    const AdaptiveLayerConfig& config) {

    std::vector<std::string> violations;

    for (size_t i = 0; i < layer_heights.size(); ++i) {
        double height = layer_heights[i];

        if (height < config.min_layer_height) {
            violations.push_back("Layer " + std::to_string(i) + ": height below minimum (" +
                               std::to_string(height * 1000.0) + "μm < " +
                               std::to_string(config.min_layer_height * 1000.0) + "μm)");
        }

        if (height > config.max_layer_height) {
            violations.push_back("Layer " + std::to_string(i) + ": height above maximum (" +
                               std::to_string(height * 1000.0) + "μm > " +
                               std::to_string(config.max_layer_height * 1000.0) + "μm)");
        }
    }

    for (size_t i = 1; i < layer_heights.size(); ++i) {
        if (!validate_height_transition(layer_heights[i - 1], layer_heights[i], config)) {
            violations.push_back("Transition between layers " + std::to_string(i - 1) + " and " +
                               std::to_string(i) + " exceeds maximum ratio");
        }
    }

    return violations;
}

// ============================================================================
// Performance Metrics Calculation
// ============================================================================

double AdaptiveLayerOptimizer::calculate_overall_quality_improvement(
    const std::vector<LayerHeightAdjustment>& adjustments) {

    if (adjustments.empty()) {
        return 0.0;
    }

    double total_quality_improvement = 0.0;
    for (const auto& adjustment : adjustments) {
        total_quality_improvement += (adjustment.quality_score - 0.7); // Assuming base quality of 0.7
    }

    return total_quality_improvement / adjustments.size();
}

double AdaptiveLayerOptimizer::calculate_overall_speed_improvement(
    const std::vector<LayerHeightAdjustment>& adjustments) {

    if (adjustments.empty()) {
        return 0.0;
    }

    double total_speed_improvement = 0.0;
    for (const auto& adjustment : adjustments) {
        total_speed_improvement += adjustment.speed_improvement;
    }

    return total_speed_improvement / adjustments.size();
}

double AdaptiveLayerOptimizer::calculate_material_savings(
    const std::vector<double>& original_heights,
    const std::vector<double>& adapted_heights) {

    if (original_heights.size() != adapted_heights.size()) {
        return 0.0;
    }

    double original_volume = std::accumulate(original_heights.begin(), original_heights.end(), 0.0);
    double adapted_volume = std::accumulate(adapted_heights.begin(), adapted_heights.end(), 0.0);

    if (original_volume > 0.0) {
        return (original_volume - adapted_volume) / original_volume * 100.0;
    }

    return 0.0;
}

// ============================================================================
// Configuration Management
// ============================================================================

void AdaptiveLayerOptimizer::set_config(const AdaptiveLayerConfig& config) {
    config_ = config;
}

const AdaptiveLayerConfig& AdaptiveLayerOptimizer::get_config() const {
    return config_;
}

void AdaptiveLayerOptimizer::set_adaptation_strategy(AdaptationStrategy strategy) {
    config_.strategy = strategy;
}

void AdaptiveLayerOptimizer::set_quality_requirement(QualityRequirement requirement) {
    config_.quality_requirement = requirement;
}

void AdaptiveLayerOptimizer::set_progress_callback(std::function<void(double)> callback) {
    progress_callback_ = callback;
}

void AdaptiveLayerOptimizer::set_adaptation_callback(std::function<void(const LayerHeightAdjustment&)> callback) {
    adaptation_callback_ = callback;
}

void AdaptiveLayerOptimizer::initialize_acceleration_structures() {
    // Initialize spatial acceleration structures if needed
    accelerator_initialized_ = true;
}

void AdaptiveLayerOptimizer::cleanup_acceleration_structures() {
    // Clean up acceleration structures
    accelerator_initialized_ = false;
}

void AdaptiveLayerOptimizer::update_progress(double progress) {
    if (progress_callback_) {
        progress_callback_(progress);
    }
}

void AdaptiveLayerOptimizer::notify_adaptation(const LayerHeightAdjustment& adjustment) {
    if (adaptation_callback_) {
        adaptation_callback_(adjustment);
    }
}

// ============================================================================
// Factory Functions
// ============================================================================

AdaptiveLayerConfig create_high_quality_config() {
    AdaptiveLayerConfig config;
    config.strategy = AdaptationStrategy::QUALITY_PRIORITY;
    config.quality_requirement = QualityRequirement::VISUAL_EXCELLENCE;
    config.min_layer_height = 0.04;
    config.max_layer_height = 0.16;
    config.base_layer_height = 0.08;
    config.quality_threshold = 0.85;
    config.surface_angle_threshold = 30.0;
    config.feature_size_threshold = 0.8;
    config.curvature_threshold = 0.05;
    config.enable_smooth_transitions = true;
    config.transition_smoothness = 0.7;
    return config;
}

AdaptiveLayerConfig create_speed_optimized_config() {
    AdaptiveLayerConfig config;
    config.strategy = AdaptationStrategy::SPEED_PRIORITY;
    config.quality_requirement = QualityRequirement::RAPID_PRODUCTION;
    config.min_layer_height = 0.08;
    config.max_layer_height = 0.32;
    config.base_layer_height = 0.2;
    config.quality_threshold = 0.5;
    config.surface_angle_threshold = 60.0;
    config.feature_size_threshold = 2.0;
    config.curvature_threshold = 0.2;
    config.speed_improvement_target = 0.5;
    return config;
}

AdaptiveLayerConfig create_balanced_config() {
    AdaptiveLayerConfig config;
    config.strategy = AdaptationStrategy::BALANCED;
    config.quality_requirement = QualityRequirement::PROTOTYPE_STANDARD;
    config.min_layer_height = 0.06;
    config.max_layer_height = 0.24;
    config.base_layer_height = 0.12;
    config.quality_threshold = 0.7;
    config.surface_angle_threshold = 45.0;
    config.feature_size_threshold = 1.2;
    config.curvature_threshold = 0.1;
    config.enable_smooth_transitions = true;
    return config;
}

AdaptiveLayerConfig create_feature_preserving_config() {
    AdaptiveLayerConfig config;
    config.strategy = AdaptationStrategy::FEATURE_PRESERVING;
    config.quality_requirement = QualityRequirement::FUNCTIONAL_PRECISION;
    config.min_layer_height = 0.04;
    config.max_layer_height = 0.2;
    config.base_layer_height = 0.08;
    config.feature_size_threshold = 0.5;
    config.curvature_threshold = 0.08;
    config.enable_feature_detection = true;
    config.respect_min_wall_thickness = true;
    return config;
}

AdaptiveLayerConfig create_prototype_config() {
    AdaptiveLayerConfig config;
    config.strategy = AdaptationStrategy::BALANCED;
    config.quality_requirement = QualityRequirement::CONCEPTUAL_MODEL;
    config.min_layer_height = 0.1;
    config.max_layer_height = 0.28;
    config.base_layer_height = 0.16;
    config.quality_threshold = 0.6;
    config.speed_improvement_target = 0.4;
    config.material_savings_target = 0.2;
    return config;
}

// ============================================================================
// Utility Functions
// ============================================================================

std::string adaptation_trigger_to_string(AdaptationTrigger trigger) {
    switch (trigger) {
        case AdaptationTrigger::SURFACE_ANGLE: return "Surface Angle";
        case AdaptationTrigger::FEATURE_SIZE: return "Feature Size";
        case AdaptationTrigger::CURVATURE_CHANGE: return "Curvature Change";
        case AdaptationTrigger::DETAIL_COMPLEXITY: return "Detail Complexity";
        case AdaptationTrigger::OVERHANG_DETECTION: return "Overhang Detection";
        case AdaptationTrigger::QUALITY_THRESHOLD: return "Quality Threshold";
        case AdaptationTrigger::PERFORMANCE_TARGET: return "Performance Target";
        default: return "Unknown";
    }
}

AdaptationTrigger string_to_adaptation_trigger(const std::string& str) {
    if (str == "Surface Angle") return AdaptationTrigger::SURFACE_ANGLE;
    if (str == "Feature Size") return AdaptationTrigger::FEATURE_SIZE;
    if (str == "Curvature Change") return AdaptationTrigger::CURVATURE_CHANGE;
    if (str == "Detail Complexity") return AdaptationTrigger::DETAIL_COMPLEXITY;
    if (str == "Overhang Detection") return AdaptationTrigger::OVERHANG_DETECTION;
    if (str == "Quality Threshold") return AdaptationTrigger::QUALITY_THRESHOLD;
    if (str == "Performance Target") return AdaptationTrigger::PERFORMANCE_TARGET;
    return AdaptationTrigger::QUALITY_THRESHOLD;
}

} // namespace algorithms
} // namespace engine
} // namespace turbo_snail