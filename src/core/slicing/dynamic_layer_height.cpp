/**
 * @file dynamic_layer_height.cpp
 * @brief Implementation of dynamic layer height system for scarf features
 */

#include "dynamic_layer_height.hpp"
#include <algorithm>
#include <cmath>
#include <chrono>
#include <numeric>

namespace turbo_snail {
namespace slicing {

DynamicLayerHeightGenerator::DynamicLayerHeightGenerator() {
    stats_ = AnalysisStats{};
}

DynamicLayerHeightGenerator::~DynamicLayerHeightGenerator() {
    // Cleanup
}

LayerHeightAnalysis DynamicLayerHeightGenerator::generate_adaptive_layers(
    const std::vector<geometry::Polygons>& model_contours,
    const std::vector<double>& z_positions,
    const DynamicHeightParams& params) {
    
    auto start_time = std::chrono::high_resolution_clock::now();
    
    LayerHeightAnalysis result;
    
    if (model_contours.empty() || z_positions.empty()) {
        return result;
    }
    
    update_progress(0.0);
    
    // Step 1: Analyze each layer for geometric characteristics
    std::vector<DynamicLayer> initial_layers;
    
    for (size_t i = 0; i < model_contours.size(); ++i) {
        DynamicLayer layer;
        layer.z_position = z_positions[i];
        layer.contours = model_contours[i];
        layer.z_height = (i == 0) ? z_positions[0] : z_positions[i] - z_positions[i-1];
        layer.strategy_used = params.strategy;
        
        // Analyze geometric characteristics
        layer.average_curvature = calculate_layer_curvature(layer.contours, params.analysis_resolution);
        layer.detail_density = detect_fine_details(layer.contours, params.constraints.fine_detail_threshold);
        
        if (i > 0) {
            layer.overhang_area = calculate_overhang_area(layer.contours, model_contours[i-1]);
        }
        
        initial_layers.push_back(layer);
    }
    update_progress(0.2);
    
    // Step 2: Apply height optimization strategy
    std::vector<DynamicLayer> optimized_layers = initial_layers;
    
    for (size_t i = 0; i < optimized_layers.size(); ++i) {
        auto& layer = optimized_layers[i];
        
        switch (params.strategy) {
            case HeightStrategy::ADAPTIVE_SURFACE:
                layer.z_height = analyze_surface_curvature(layer.contours, layer.z_position, params);
                break;
                
            case HeightStrategy::DETAIL_PRIORITY:
                layer.z_height = optimize_for_details(layer.contours, layer.z_height, params);
                break;
                
            case HeightStrategy::SPEED_PRIORITY:
                layer.z_height = optimize_height_for_speed(layer.contours, layer.z_height, params);
                break;
                
            case HeightStrategy::OVERHANG_OPTIMIZED:
                if (layer.overhang_area > 0) {
                    layer.z_height = std::min(layer.z_height * 0.8, params.constraints.max_height);
                }
                break;
                
            case HeightStrategy::UNIFORM:
            default:
                // Keep original height
                break;
        }
        
        // Validate and correct height if needed
        if (!validate_layer_height(layer.z_height, params.constraints)) {
            layer.z_height = correct_invalid_height(layer.z_height, params.constraints);
        }
        
        // Calculate quality metrics
        layer.surface_quality_score = predict_surface_quality(layer, params);
        layer.dimensional_accuracy = predict_dimensional_accuracy(layer, params);
        layer.print_reliability = predict_print_reliability(layer, params);
    }
    update_progress(0.5);
    
    // Step 3: Generate scarf joints if enabled
    if (params.enable_scarf_joints) {
        std::vector<DynamicLayer> scarf_layers;
        
        for (size_t i = 0; i < optimized_layers.size(); ++i) {
            scarf_layers.push_back(optimized_layers[i]);
            
            // Check if next layer needs scarf transition
            if (i < optimized_layers.size() - 1) {
                double height_diff = std::abs(optimized_layers[i+1].z_height - optimized_layers[i].z_height);
                
                if (height_diff > params.constraints.max_height_change) {
                    // Generate scarf transition
                    auto transition_layers = generate_scarf_transition(
                        optimized_layers[i], optimized_layers[i+1], 
                        params.preferred_scarf_type, params);
                    
                    scarf_layers.insert(scarf_layers.end(), 
                                       transition_layers.begin(), transition_layers.end());
                }
            }
        }
        
        optimized_layers = scarf_layers;
    }
    update_progress(0.7);
    
    // Step 4: Smooth height transitions
    if (params.enforce_gradual_transitions) {
        optimized_layers = smooth_height_transitions(optimized_layers, params.transition_smoothness);
    }
    
    // Step 5: Final validation and adjustment of Z positions
    for (size_t i = 0; i < optimized_layers.size(); ++i) {
        auto& layer = optimized_layers[i];
        
        // Recalculate Z positions based on optimized heights
        if (i == 0) {
            layer.z_position = layer.z_height;
        } else {
            layer.z_position = optimized_layers[i-1].z_position + layer.z_height;
        }
        
        // Update statistics
        if (std::abs(layer.z_height - params.constraints.nominal_height) < 0.01) {
            result.uniform_layers++;
        } else {
            result.adaptive_layers++;
        }
        
        if (layer.has_scarf_joint) {
            result.scarf_layers++;
        }
    }
    update_progress(0.9);
    
    // Step 6: Calculate global statistics and metrics
    result.layers = optimized_layers;
    
    double total_height = 0.0;
    double height_sum_squares = 0.0;
    
    for (const auto& layer : result.layers) {
        total_height += layer.z_height;
        height_sum_squares += layer.z_height * layer.z_height;
    }
    
    if (!result.layers.empty()) {
        result.average_layer_height = total_height / result.layers.size();
        double variance = (height_sum_squares / result.layers.size()) - 
                         (result.average_layer_height * result.average_layer_height);
        result.height_variation = std::sqrt(std::max(0.0, variance));
    }
    
    // Calculate quality and performance metrics
    double total_surface_quality = 0.0;
    double total_dimensional_accuracy = 0.0;
    double total_print_reliability = 0.0;
    
    for (const auto& layer : result.layers) {
        total_surface_quality += layer.surface_quality_score;
        total_dimensional_accuracy += layer.dimensional_accuracy;
        total_print_reliability += layer.print_reliability;
        
        result.total_print_time += layer.estimated_print_time;
        result.total_material += layer.material_usage;
    }
    
    if (!result.layers.empty()) {
        result.overall_surface_quality = total_surface_quality / result.layers.size();
        result.dimensional_accuracy = total_dimensional_accuracy / result.layers.size();
        result.print_success_probability = total_print_reliability / result.layers.size();
    }
    
    result.layers_optimized = result.adaptive_layers;
    result.height_optimization_ratio = static_cast<double>(result.adaptive_layers) / 
                                      std::max(1, static_cast<int>(result.layers.size()));
    
    // Add optimization notes
    if (result.adaptive_layers > 0) {
        result.optimization_notes.push_back("Applied " + std::to_string(result.adaptive_layers) + 
                                           " adaptive layer height optimizations");
    }
    if (result.scarf_layers > 0) {
        result.optimization_notes.push_back("Created " + std::to_string(result.scarf_layers) + 
                                           " scarf joint transitions");
    }
    
    auto end_time = std::chrono::high_resolution_clock::now();
    stats_.total_analysis_time = std::chrono::duration<double>(end_time - start_time).count();
    stats_.layers_analyzed = static_cast<int>(result.layers.size());
    stats_.height_adaptations = result.adaptive_layers;
    stats_.scarf_joints_created = result.scarf_layers;
    
    update_progress(1.0);
    
    return result;
}

double DynamicLayerHeightGenerator::analyze_surface_curvature(
    const geometry::Polygons& contours,
    double z_position,
    const DynamicHeightParams& params) {
    
    if (contours.empty()) return params.constraints.nominal_height;
    
    // Calculate average curvature for this layer
    double curvature = calculate_layer_curvature(contours, params.analysis_resolution);
    
    // Base height adjustment on curvature
    double base_height = params.constraints.nominal_height;
    
    if (curvature > params.constraints.curvature_threshold) {
        // High curvature - use finer layers for quality
        double curvature_factor = std::min(2.0, curvature / params.constraints.curvature_threshold);
        double height_reduction = 1.0 / (1.0 + curvature_factor * params.curvature_sensitivity);
        base_height *= height_reduction;
    } else if (curvature < params.constraints.curvature_threshold * 0.5) {
        // Low curvature - can use thicker layers for speed
        double height_increase = 1.0 + (1.0 - curvature / params.constraints.curvature_threshold) * 0.3;
        base_height *= height_increase;
    }
    
    // Apply quality vs speed priority
    double priority_adjustment = 1.0 + (params.quality_priority - 0.5) * 0.4; // ±20% adjustment
    base_height /= priority_adjustment;
    
    // Ensure within constraints
    return std::max(params.constraints.min_height,
                   std::min(params.constraints.max_height, base_height));
}

std::vector<DynamicLayer> DynamicLayerHeightGenerator::generate_scarf_transition(
    const DynamicLayer& from_layer,
    const DynamicLayer& to_layer,
    ScarfType scarf_type,
    const DynamicHeightParams& params) {
    
    std::vector<DynamicLayer> transition_layers;
    
    double height_diff = to_layer.z_height - from_layer.z_height;
    double optimal_angle = calculate_optimal_scarf_angle(from_layer, to_layer, params);
    
    // Calculate number of transition layers needed
    double transition_length = params.scarf_transition_length;
    double z_change_per_layer = transition_length * std::tan(optimal_angle);
    int num_transition_layers = std::max(1, static_cast<int>(std::abs(height_diff) / z_change_per_layer));
    
    // Generate transition profile
    auto scarf_profile = generate_scarf_profile(scarf_type, from_layer.z_height, 
                                               to_layer.z_height, transition_length);
    
    for (int i = 1; i <= num_transition_layers; ++i) {
        double progress = static_cast<double>(i) / (num_transition_layers + 1);
        
        DynamicLayer transition_layer;
        transition_layer.z_height = interpolate_height(from_layer.z_height, to_layer.z_height, 
                                                      progress, scarf_type);
        transition_layer.z_position = from_layer.z_position + transition_length * progress;
        
        // Interpolate contours (simplified - in production would use more sophisticated blending)
        transition_layer.contours = from_layer.contours; // Simplified
        
        transition_layer.has_scarf_joint = true;
        transition_layer.is_transition_layer = true;
        transition_layer.transition_progress = progress;
        transition_layer.scarf_type = scarf_type;
        transition_layer.scarf_angle = optimal_angle;
        transition_layer.strategy_used = HeightStrategy::SCARF_OPTIMIZED;
        
        // Calculate quality metrics for transition layer
        transition_layer.surface_quality_score = predict_surface_quality(transition_layer, params);
        transition_layer.dimensional_accuracy = predict_dimensional_accuracy(transition_layer, params);
        transition_layer.print_reliability = predict_print_reliability(transition_layer, params);
        
        transition_layers.push_back(transition_layer);
    }
    
    return transition_layers;
}

double DynamicLayerHeightGenerator::optimize_for_details(
    const geometry::Polygons& contours,
    double base_height,
    const DynamicHeightParams& params) {
    
    double detail_density = detect_fine_details(contours, params.constraints.fine_detail_threshold);
    
    if (detail_density > 0.1) { // Significant detail present
        double detail_factor = 1.0 + detail_density * (params.detail_enhancement_factor - 1.0);
        double optimized_height = base_height / detail_factor;
        
        // Apply quality priority influence
        optimized_height *= (1.0 - params.quality_priority * 0.3); // Up to 30% reduction for quality
        
        return std::max(params.constraints.min_height,
                       std::min(params.constraints.max_height, optimized_height));
    }
    
    return base_height;
}

std::vector<DynamicLayer> DynamicLayerHeightGenerator::smooth_height_transitions(
    const std::vector<DynamicLayer>& layers,
    double smoothing_distance) {
    
    std::vector<DynamicLayer> smoothed_layers = layers;
    
    // Apply smoothing filter to height transitions
    for (size_t i = 1; i < smoothed_layers.size() - 1; ++i) {
        DynamicLayer& current = smoothed_layers[i];
        const DynamicLayer& prev = smoothed_layers[i-1];
        const DynamicLayer& next = smoothed_layers[i+1];
        
        // Check if current layer creates abrupt transition
        double prev_diff = std::abs(current.z_height - prev.z_height);
        double next_diff = std::abs(next.z_height - current.z_height);
        
        if (prev_diff > 0.05 || next_diff > 0.05) { // Significant height change
            // Apply smoothing - weighted average with neighbors
            double smoothing_weight = std::min(1.0, smoothing_distance / 5.0);
            double neighbor_influence = smoothing_weight * 0.3;
            
            double smoothed_height = current.z_height * (1.0 - neighbor_influence * 2.0) +
                                   prev.z_height * neighbor_influence +
                                   next.z_height * neighbor_influence;
            
            // Validate smoothed height
            if (validate_layer_height(smoothed_height, LayerHeightConstraints{})) {
                current.z_height = smoothed_height;
                current.is_transition_layer = true;
            }
        }
    }
    
    // Recalculate Z positions after smoothing
    for (size_t i = 1; i < smoothed_layers.size(); ++i) {
        smoothed_layers[i].z_position = smoothed_layers[i-1].z_position + smoothed_layers[i].z_height;
    }
    
    return smoothed_layers;
}

double DynamicLayerHeightGenerator::calculate_layer_curvature(
    const geometry::Polygons& contours,
    double resolution) {
    
    if (contours.empty()) return 0.0;
    
    double total_curvature = 0.0;
    int curvature_samples = 0;
    
    for (const auto& contour : contours) {
        if (contour.size() < 3) continue;
        
        for (size_t i = 0; i < contour.size(); ++i) {
            size_t prev = (i + contour.size() - 1) % contour.size();
            size_t next = (i + 1) % contour.size();
            
            geometry::Point2D p1 = contour[prev];
            geometry::Point2D p2 = contour[i];
            geometry::Point2D p3 = contour[next];
            
            // Calculate angle change (curvature approximation)
            geometry::Point2D v1(p2.x - p1.x, p2.y - p1.y);
            geometry::Point2D v2(p3.x - p2.x, p3.y - p2.y);
            
            double dot = v1.x * v2.x + v1.y * v2.y;
            double mag1 = std::sqrt(v1.x * v1.x + v1.y * v1.y);
            double mag2 = std::sqrt(v2.x * v2.x + v2.y * v2.y);
            
            if (mag1 > 1e-6 && mag2 > 1e-6) {
                double cos_angle = dot / (mag1 * mag2);
                cos_angle = std::max(-1.0, std::min(1.0, cos_angle));
                double curvature = std::abs(M_PI - std::acos(cos_angle));
                
                total_curvature += curvature;
                curvature_samples++;
            }
        }
    }
    
    return curvature_samples > 0 ? total_curvature / curvature_samples : 0.0;
}

double DynamicLayerHeightGenerator::detect_fine_details(
    const geometry::Polygons& contours,
    double detail_threshold) {
    
    if (contours.empty()) return 0.0;
    
    int detail_segments = 0;
    int total_segments = 0;
    
    for (const auto& contour : contours) {
        for (size_t i = 0; i < contour.size(); ++i) {
            size_t next = (i + 1) % contour.size();
            double segment_length = contour[i].distance_to(contour[next]);
            
            if (segment_length < detail_threshold) {
                detail_segments++;
            }
            total_segments++;
        }
    }
    
    return total_segments > 0 ? static_cast<double>(detail_segments) / total_segments : 0.0;
}

double DynamicLayerHeightGenerator::calculate_overhang_area(
    const geometry::Polygons& current_layer,
    const geometry::Polygons& previous_layer) {
    
    // Simplified overhang calculation - in production would use more sophisticated analysis
    double current_area = 0.0;
    double previous_area = 0.0;
    
    // Calculate areas
    for (const auto& polygon : current_layer) {
        double area = 0.0;
        for (size_t i = 0; i < polygon.size(); ++i) {
            size_t next = (i + 1) % polygon.size();
            area += polygon[i].x * polygon[next].y - polygon[next].x * polygon[i].y;
        }
        current_area += std::abs(area) * 0.5;
    }
    
    for (const auto& polygon : previous_layer) {
        double area = 0.0;
        for (size_t i = 0; i < polygon.size(); ++i) {
            size_t next = (i + 1) % polygon.size();
            area += polygon[i].x * polygon[next].y - polygon[next].x * polygon[i].y;
        }
        previous_area += std::abs(area) * 0.5;
    }
    
    // Overhang area is difference between current and supported area
    return std::max(0.0, current_area - previous_area);
}

double DynamicLayerHeightGenerator::optimize_height_for_speed(
    const geometry::Polygons& contours,
    double base_height,
    const DynamicHeightParams& params) {
    
    // For speed optimization, use thicker layers where geometry allows
    double curvature = calculate_layer_curvature(contours, params.analysis_resolution);
    double detail_density = detect_fine_details(contours, params.constraints.fine_detail_threshold);
    
    if (curvature < params.constraints.curvature_threshold * 0.5 && detail_density < 0.1) {
        // Low curvature and few details - can use thicker layers
        double speed_factor = 1.0 + params.print_speed_importance * 0.5; // Up to 50% thicker
        double optimized_height = base_height * speed_factor;
        
        return std::min(params.constraints.max_height, optimized_height);
    }
    
    return base_height;
}

double DynamicLayerHeightGenerator::calculate_optimal_scarf_angle(
    const DynamicLayer& from_layer,
    const DynamicLayer& to_layer,
    const DynamicHeightParams& params) {
    
    if (params.enable_adaptive_scarf_angle) {
        // Calculate optimal angle based on layer characteristics
        double height_diff = std::abs(to_layer.z_height - from_layer.z_height);
        double quality_requirement = (from_layer.surface_quality_score + to_layer.surface_quality_score) * 0.5;
        
        // More gradual angle for higher quality requirements
        double base_angle = params.scarf_joint_angle;
        double quality_adjustment = 1.0 - quality_requirement * 0.3; // Up to 30% more gradual
        
        return base_angle * quality_adjustment;
    }
    
    return params.scarf_joint_angle;
}

std::vector<geometry::Point2D> DynamicLayerHeightGenerator::generate_scarf_profile(
    ScarfType type,
    double start_height,
    double end_height,
    double transition_length) {
    
    std::vector<geometry::Point2D> profile;
    int num_points = 20; // Resolution of scarf profile
    
    for (int i = 0; i <= num_points; ++i) {
        double t = static_cast<double>(i) / num_points;
        double x = transition_length * t;
        double y = interpolate_height(start_height, end_height, t, type);
        
        profile.push_back(geometry::Point2D(x, y));
    }
    
    return profile;
}

double DynamicLayerHeightGenerator::predict_surface_quality(
    const DynamicLayer& layer,
    const DynamicHeightParams& params) {
    
    double quality_score = 1.0;
    
    // Quality decreases with layer height
    double height_factor = params.constraints.nominal_height / layer.z_height;
    quality_score *= std::min(1.0, height_factor);
    
    // Quality decreases with curvature if layer is too thick
    if (layer.average_curvature > params.constraints.curvature_threshold) {
        double curvature_penalty = layer.average_curvature / (params.constraints.curvature_threshold * 2.0);
        quality_score *= (1.0 - curvature_penalty * 0.3);
    }
    
    // Bonus for detail preservation
    if (layer.detail_density > 0.1 && layer.z_height < params.constraints.nominal_height) {
        quality_score *= 1.1; // 10% bonus for fine layers on detailed areas
    }
    
    return std::max(0.1, std::min(1.0, quality_score));
}

double DynamicLayerHeightGenerator::predict_dimensional_accuracy(
    const DynamicLayer& layer,
    const DynamicHeightParams& params) {
    
    double accuracy = 1.0;
    
    // Accuracy generally improves with finer layers
    if (layer.z_height < params.constraints.nominal_height) {
        accuracy *= 1.0 + (params.constraints.nominal_height - layer.z_height) / params.constraints.nominal_height * 0.2;
    }
    
    // Penalty for very thick layers
    if (layer.z_height > params.constraints.nominal_height * 1.5) {
        accuracy *= 0.9;
    }
    
    return std::max(0.5, std::min(1.0, accuracy));
}

double DynamicLayerHeightGenerator::predict_print_reliability(
    const DynamicLayer& layer,
    const DynamicHeightParams& params) {
    
    double reliability = 1.0;
    
    // Reliability decreases with extreme layer heights
    if (layer.z_height < params.constraints.min_height * 1.2) {
        reliability *= 0.9; // Very thin layers can be challenging
    }
    
    if (layer.z_height > params.constraints.max_height * 0.8) {
        reliability *= 0.95; // Very thick layers can have adhesion issues
    }
    
    // Scarf joints slightly reduce reliability
    if (layer.has_scarf_joint) {
        reliability *= 0.98;
    }
    
    return std::max(0.7, std::min(1.0, reliability));
}

bool DynamicLayerHeightGenerator::validate_layer_height(
    double height, 
    const LayerHeightConstraints& constraints) {
    
    return height >= constraints.min_height && height <= constraints.max_height;
}

double DynamicLayerHeightGenerator::correct_invalid_height(
    double height,
    const LayerHeightConstraints& constraints) {
    
    return std::max(constraints.min_height, std::min(constraints.max_height, height));
}

double DynamicLayerHeightGenerator::interpolate_height(
    double from_height,
    double to_height,
    double progress,
    ScarfType transition_type) {
    
    switch (transition_type) {
        case ScarfType::LINEAR_TRANSITION:
            return from_height + (to_height - from_height) * progress;
            
        case ScarfType::CURVED_TRANSITION:
            // Smooth S-curve transition
            double smooth_progress = progress * progress * (3.0 - 2.0 * progress);
            return from_height + (to_height - from_height) * smooth_progress;
            
        case ScarfType::STEPPED_TRANSITION:
            // Step function with smoothed edges
            if (progress < 0.3) return from_height;
            else if (progress > 0.7) return to_height;
            else {
                double local_progress = (progress - 0.3) / 0.4;
                return from_height + (to_height - from_height) * local_progress;
            }
            
        case ScarfType::ADAPTIVE_TRANSITION:
        default:
            // Adaptive curve based on height difference
            double height_diff = std::abs(to_height - from_height);
            if (height_diff > 0.1) {
                // Large change - use gradual curve
                double curve_progress = std::sin(progress * M_PI * 0.5);
                return from_height + (to_height - from_height) * curve_progress;
            } else {
                // Small change - use linear
                return from_height + (to_height - from_height) * progress;
            }
    }
}

void DynamicLayerHeightGenerator::update_progress(double progress) {
    if (progress_callback_) {
        progress_callback_(progress);
    }
}

// High-level convenience functions
std::vector<double> generate_simple_adaptive_heights(
    const std::vector<geometry::Polygons>& model_contours,
    double base_height,
    double quality_focus) {
    
    DynamicLayerHeightGenerator generator;
    DynamicHeightParams params;
    params.constraints.nominal_height = base_height;
    params.quality_priority = quality_focus;
    params.strategy = HeightStrategy::ADAPTIVE_SURFACE;
    
    std::vector<double> z_positions;
    double current_z = base_height;
    for (size_t i = 0; i < model_contours.size(); ++i) {
        z_positions.push_back(current_z);
        current_z += base_height;
    }
    
    auto analysis = generator.generate_adaptive_layers(model_contours, z_positions, params);
    
    std::vector<double> heights;
    for (const auto& layer : analysis.layers) {
        heights.push_back(layer.z_height);
    }
    
    return heights;
}

std::vector<double> create_scarf_joints(
    const std::vector<double>& layer_heights,
    int scarf_start_layer,
    int scarf_end_layer,
    double scarf_angle) {
    
    std::vector<double> scarf_heights = layer_heights;
    
    if (scarf_start_layer >= 0 && scarf_end_layer < static_cast<int>(layer_heights.size()) && 
        scarf_start_layer < scarf_end_layer) {
        
        double start_height = layer_heights[scarf_start_layer];
        double end_height = layer_heights[scarf_end_layer];
        int transition_layers = scarf_end_layer - scarf_start_layer;
        
        for (int i = scarf_start_layer + 1; i < scarf_end_layer; ++i) {
            double progress = static_cast<double>(i - scarf_start_layer) / transition_layers;
            
            // Create smooth transition
            double smooth_progress = progress * progress * (3.0 - 2.0 * progress);
            scarf_heights[i] = start_height + (end_height - start_height) * smooth_progress;
        }
    }
    
    return scarf_heights;
}

double calculate_time_impact(
    const std::vector<double>& uniform_heights,
    const std::vector<double>& adaptive_heights,
    double print_speed) {
    
    if (uniform_heights.size() != adaptive_heights.size()) return 0.0;
    
    double uniform_time = 0.0;
    double adaptive_time = 0.0;
    
    // Simplified time calculation - assumes constant path length per layer
    double path_length_per_layer = 100.0; // mm - simplified assumption
    
    for (size_t i = 0; i < uniform_heights.size(); ++i) {
        uniform_time += path_length_per_layer / print_speed; // minutes
        adaptive_time += path_length_per_layer / print_speed; // Same base time
        
        // Adjust for height differences (thinner layers = slower effective speed)
        double height_ratio = adaptive_heights[i] / uniform_heights[i];
        adaptive_time *= 1.0 / height_ratio; // Inverse relationship
    }
    
    return adaptive_time - uniform_time; // Difference in minutes
}

std::vector<std::string> validate_height_sequence(
    const std::vector<double>& heights,
    const LayerHeightConstraints& constraints) {
    
    std::vector<std::string> errors;
    
    for (size_t i = 0; i < heights.size(); ++i) {
        if (heights[i] < constraints.min_height) {
            errors.push_back("Layer " + std::to_string(i) + ": Height too small (" + 
                            std::to_string(heights[i]) + "mm < " + std::to_string(constraints.min_height) + "mm)");
        }
        
        if (heights[i] > constraints.max_height) {
            errors.push_back("Layer " + std::to_string(i) + ": Height too large (" + 
                            std::to_string(heights[i]) + "mm > " + std::to_string(constraints.max_height) + "mm)");
        }
        
        if (i > 0) {
            double height_change = std::abs(heights[i] - heights[i-1]);
            if (height_change > constraints.max_height_change) {
                errors.push_back("Layer " + std::to_string(i) + ": Height change too abrupt (" + 
                                std::to_string(height_change) + "mm > " + std::to_string(constraints.max_height_change) + "mm)");
            }
        }
    }
    
    return errors;
}

double estimate_surface_quality_improvement(
    const LayerHeightAnalysis& uniform_analysis,
    const LayerHeightAnalysis& adaptive_analysis) {
    
    if (uniform_analysis.layers.empty() || adaptive_analysis.layers.empty()) {
        return 1.0;
    }
    
    return adaptive_analysis.overall_surface_quality / uniform_analysis.overall_surface_quality;
}

} // namespace slicing
} // namespace turbo_snail