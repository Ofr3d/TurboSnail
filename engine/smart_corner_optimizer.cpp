/**
 * @file smart_corner_optimizer.cpp
 * @brief Implementation of Smart Corner Handling and Overextrusion Prevention System
 */

#include "smart_corner_optimizer.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"
#include <algorithm>
#include <numeric>
#include <cmath>
#include <chrono>
#include <fstream>

namespace turbo_snail {
namespace ai {

SmartCornerOptimizer::SmartCornerOptimizer(const CornerOptimizationParams& optimization_params)
    : params_(optimization_params), is_initialized_(false) {

    utils::Logger::instance().info("🎯 Smart Corner Optimizer initialized");
}

SmartCornerOptimizer::~SmartCornerOptimizer() {
    utils::Logger::instance().info("🎯 Smart Corner Optimizer shutdown complete");
}

bool SmartCornerOptimizer::initialize() {
    auto start_time = std::chrono::high_resolution_clock::now();

    // Reserve memory for learning history
    learning_history_.reserve(params_.history_window_size);

    is_initialized_ = true;

    auto end_time = std::chrono::high_resolution_clock::now();
    double initialization_time = std::chrono::duration<double>(end_time - start_time).count();

    utils::Logger::instance().info("✅ Smart Corner Optimizer initialized successfully (" +
                                  std::to_string(initialization_time * 1000) + "ms)");

    return true;
}

std::vector<CornerAnalysis> SmartCornerOptimizer::detect_and_analyze_corners(
    const std::vector<geometry::ToolpathSegment>& segments,
    const geometry::Layer& layer_context) {

    std::vector<CornerAnalysis> corner_analyses;
    auto start_time = std::chrono::high_resolution_clock::now();

    if (segments.empty()) {
        return corner_analyses;
    }

    update_progress(0.0);
    utils::Logger::instance().info("🔍 Detecting and analyzing corners in " +
                                  std::to_string(segments.size()) + " segments");

    // Simple corner detection - look for significant direction changes
    for (size_t i = 1; i < segments.size() - 1; ++i) {
        const auto& prev_segment = segments[i - 1];
        const auto& current_segment = segments[i];
        const auto& next_segment = segments[i + 1];

        // Calculate angle between segments
        geometry::Point2D incoming_dir = (current_segment.start - prev_segment.end).normalized();
        geometry::Point2D outgoing_dir = (next_segment.start - current_segment.end).normalized();

        double angle = calculate_corner_angle(prev_segment.end, current_segment.start, next_segment.start);

        // Only process significant corners
        if (angle < params_.corner_angle_threshold) {
            CornerAnalysis analysis;
            analysis.corner_position = current_segment.start;
            analysis.entry_direction = incoming_dir;
            analysis.exit_direction = outgoing_dir;
            analysis.corner_angle = angle;

            // Calculate curvature radius
            analysis.curvature_radius = calculate_curvature_radius(prev_segment.end, current_segment.start, next_segment.start);

            // Classify corner type
            analysis.corner_type = classify_corner_type(angle, 1.0 / analysis.curvature_radius);

            // Calculate sharpness and complexity scores
            analysis.sharpness_score = std::max(0.0, (params_.corner_angle_threshold - angle) / params_.corner_angle_threshold);
            analysis.complexity_score = std::min(1.0, analysis.sharpness_score + (1.0 / analysis.curvature_radius) * 0.1);

            // Calculate optimization parameters
            analysis.optimal_speed_factor = calculate_optimal_corner_speed(analysis);
            analysis.optimal_acceleration_factor = calculate_optimal_acceleration(analysis);
            analysis.optimal_jerk_factor = params_.corner_jerk_factor;
            analysis.corner_smoothing_distance = params_.smoothing_distance_factor * analysis.curvature_radius;

            // Calculate quality predictions
            analysis.overextrusion_risk = calculate_overextrusion_risk(analysis);
            analysis.underextrusion_risk = analysis.overextrusion_risk * 0.8; // Related to overextrusion
            analysis.vibration_risk = calculate_vibration_risk(analysis);
            analysis.quality_score = 1.0 - (analysis.overextrusion_risk + analysis.vibration_risk) * 0.5;

            // Determine if special handling is needed
            analysis.needs_special_handling = (analysis.sharpness_score > 0.7 ||
                                              analysis.overextrusion_risk > params_.overextrusion_threshold ||
                                              analysis.vibration_risk > 0.6);

            if (analysis.needs_special_handling) {
                analysis.handling_strategy = determine_corner_strategy(analysis);
            }

            corner_analyses.push_back(analysis);
        }

        // Update progress
        if (i % 10 == 0) {
            update_progress(static_cast<double>(i) / segments.size());
        }
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    double detection_time = std::chrono::duration<double>(end_time - start_time).count();

    stats_.total_corners_detected += corner_analyses.size();

    update_progress(1.0);

    utils::Logger::instance().info("✅ Corner detection complete: " +
                                  std::to_string(corner_analyses.size()) + " corners found (" +
                                  std::to_string(detection_time * 1000) + "ms)");

    return corner_analyses;
}

CornerType SmartCornerOptimizer::classify_corner_type(double angle, double curvature) {
    if (angle < 30.0) {
        return CornerType::SHARP_CORNER;
    } else if (angle < 90.0) {
        return CornerType::ACUTE_CORNER;
    } else if (angle < 135.0) {
        return CornerType::OBTUSE_CORNER;
    } else if (curvature < 0.1) {
        return CornerType::GENTLE_CURVE;
    } else {
        return CornerType::COMPLEX_GEOMETRY;
    }
}

double SmartCornerOptimizer::calculate_corner_angle(const geometry::Point2D& p1,
                                                   const geometry::Point2D& p2,
                                                   const geometry::Point2D& p3) {
    geometry::Point2D v1 = (p1 - p2).normalized();
    geometry::Point2D v2 = (p3 - p2).normalized();

    double dot_product = v1.x * v2.x + v1.y * v2.y;
    dot_product = std::clamp(dot_product, -1.0, 1.0);

    return std::acos(dot_product) * 180.0 / M_PI;
}

double SmartCornerOptimizer::calculate_curvature_radius(const geometry::Point2D& p1,
                                                        const geometry::Point2D& p2,
                                                        const geometry::Point2D& p3) {
    // Calculate radius of curvature using three points
    double a = p1.distance_to(p2);
    double b = p2.distance_to(p3);
    double c = p3.distance_to(p1);

    if (a < 1e-6 || b < 1e-6 || c < 1e-6) {
        return std::numeric_limits<double>::max();
    }

    double area = 0.5 * std::abs((p1.x * (p2.y - p3.y) + p2.x * (p3.y - p1.y) + p3.x * (p1.y - p2.y)));
    double radius = (a * b * c) / (4.0 * area);

    return std::max(radius, 0.1); // Minimum radius to avoid division by zero
}

double SmartCornerOptimizer::calculate_optimal_corner_speed(const CornerAnalysis& analysis) {
    double speed_factor = 1.0;

    // Base speed factor based on corner type
    switch (analysis.corner_type) {
        case CornerType::SHARP_CORNER:
            speed_factor = params_.sharp_corner_speed_factor;
            break;
        case CornerType::ACUTE_CORNER:
            speed_factor = params_.sharp_corner_speed_factor * 1.2;
            break;
        case CornerType::OBTUSE_CORNER:
            speed_factor = params_.gentle_curve_speed_factor * 0.9;
            break;
        case CornerType::GENTLE_CURVE:
            speed_factor = params_.gentle_curve_speed_factor;
            break;
        default:
            speed_factor = 0.6;
            break;
    }

    // Adjust based on sharpness
    speed_factor *= (1.0 - analysis.sharpness_score * 0.5);

    // Adjust based on quality risk
    double quality_risk = (analysis.overextrusion_risk + analysis.vibration_risk) * 0.5;
    speed_factor *= (1.0 - quality_risk * 0.3);

    return std::max(speed_factor, params_.max_corner_slowdown);
}

double SmartCornerOptimizer::calculate_optimal_acceleration(const CornerAnalysis& analysis) {
    double accel_factor = params_.corner_acceleration_factor;

    // Further reduce acceleration for sharp corners
    if (analysis.corner_type == CornerType::SHARP_CORNER) {
        accel_factor *= 0.7;
    }

    // Adjust based on vibration risk
    accel_factor *= (1.0 - analysis.vibration_risk * 0.4);

    return std::max(accel_factor, 0.1);
}

double SmartCornerOptimizer::calculate_overextrusion_risk(const CornerAnalysis& analysis) {
    double risk = 0.0;

    // Sharp corners have higher overextrusion risk
    if (analysis.corner_type == CornerType::SHARP_CORNER) {
        risk += 0.6;
    } else if (analysis.corner_type == CornerType::ACUTE_CORNER) {
        risk += 0.4;
    }

    // Sharpness increases risk
    risk += analysis.sharpness_score * 0.3;

    // Small radius increases risk
    if (analysis.curvature_radius < 2.0) {
        risk += 0.2;
    }

    return std::min(risk, 1.0);
}

double SmartCornerOptimizer::calculate_vibration_risk(const CornerAnalysis& analysis) {
    double risk = 0.0;

    // Sharp corners cause more vibration
    risk += analysis.sharpness_score * 0.5;

    // High speed increases vibration risk
    if (analysis.optimal_speed_factor > 0.7) {
        risk += 0.3;
    }

    // Complex geometry increases risk
    risk += analysis.complexity_score * 0.2;

    return std::min(risk, 1.0);
}

std::vector<OptimizedCornerSegment> SmartCornerOptimizer::optimize_corners(
    const std::vector<geometry::ToolpathSegment>& segments,
    const std::vector<CornerAnalysis>& corner_analyses) {

    std::vector<OptimizedCornerSegment> optimized_segments;
    auto start_time = std::chrono::high_resolution_clock::now();

    if (segments.empty()) {
        return optimized_segments;
    }

    update_progress(0.0);
    utils::Logger::instance().info("🎯 Optimizing " + std::to_string(corner_analyses.size()) + " corners");

    optimized_segments.reserve(segments.size());

    // Create a map of corner positions to analyses
    std::unordered_map<geometry::Point2D, CornerAnalysis> corner_map;
    for (const auto& analysis : corner_analyses) {
        corner_map[analysis.corner_position] = analysis;
    }

    for (size_t i = 0; i < segments.size(); ++i) {
        const auto& segment = segments[i];
        OptimizedCornerSegment optimized_segment;
        static_cast<OptimizedToolpathSegment&>(optimized_segment) = OptimizedToolpathSegment();

        // Copy basic segment data
        optimized_segment.start = segment.start;
        optimized_segment.end = segment.end;
        optimized_segment.type = segment.type;
        optimized_segment.extrusion_width = segment.extrusion_width;
        optimized_segment.extrusion_height = segment.extrusion_height;
        optimized_segment.original_speed = segment.speed;
        optimized_segment.speed = segment.speed;

        // Check if this segment contains a corner
        auto corner_it = corner_map.find(segment.start);
        if (corner_it != corner_map.end()) {
            const CornerAnalysis& analysis = corner_it->second;
            optimized_segment.corner_analysis = analysis;

            // Apply corner optimization
            optimized_segment.speed = segment.speed * analysis.optimal_speed_factor;
            optimized_segment.entry_speed = optimized_segment.speed;
            optimized_segment.exit_speed = optimized_segment.speed;
            optimized_segment.corner_radius = analysis.curvature_radius;

            // Generate smoothed path if enabled
            if (params_.enable_corner_smoothing && analysis.needs_special_handling) {
                std::vector<geometry::Point2D> surrounding_points = {
                    i > 0 ? segments[i - 1].start : segment.start,
                    segment.start,
                    segment.end,
                    i < segments.size() - 1 ? segments[i + 1].end : segment.end
                };

                optimized_segment.smoothed_path = generate_smoothed_corner_path(segment, analysis);
                optimized_segment.speed_profile = calculate_corner_speed_profile(segment, analysis);
                optimized_segment.is_smoothed = true;
                stats_.corners_smoothed++;
            }

            // Apply overextrusion prevention
            if (params_.enable_overextrusion_prevention && analysis.overextrusion_risk > params_.overextrusion_threshold) {
                std::vector<double> extrusion_profile = calculate_extrusion_profile(segment, analysis);
                optimized_segment.extrusion_profile = extrusion_profile;
                optimized_segment.is_overextrusion_protected = true;
                stats_.overextrusion_prevented++;
            }

            optimized_segment.is_quality_enhanced = true;
            stats_.corners_optimized++;
        }

        optimized_segments.push_back(optimized_segment);

        // Update progress
        if (i % 10 == 0) {
            update_progress(static_cast<double>(i + 1) / segments.size());
        }
    }

    // Apply vibration damping if enabled
    if (params_.enable_vibration_damping) {
        optimized_segments = apply_vibration_damping(optimized_segments);
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    double optimization_time = std::chrono::duration<double>(end_time - start_time).count();

    stats_.last_optimization = end_time;

    update_progress(1.0);

    utils::Logger::instance().info("✅ Corner optimization complete: " +
                                  std::to_string(stats_.corners_optimized) + " corners optimized (" +
                                  std::to_string(optimization_time * 1000) + "ms)");

    return optimized_segments;
}

std::vector<geometry::Point2D> SmartCornerOptimizer::generate_smoothed_corner_path(
    const geometry::ToolpathSegment& original_segment,
    const CornerAnalysis& analysis) {

    if (!params_.enable_corner_smoothing) {
        return {original_segment.start, original_segment.end};
    }

    double smoothing_distance = std::clamp(analysis.corner_smoothing_distance,
                                          params_.minimum_smoothing_distance,
                                          params_.maximum_smoothing_distance);

    // Use Bezier smoothing for high-quality results
    std::vector<geometry::Point2D> smoothed_path = apply_bezier_smoothing(
        original_segment.start - analysis.entry_direction * smoothing_distance,
        original_segment.start,
        original_segment.end + analysis.exit_direction * smoothing_distance,
        smoothing_distance * 0.5);

    return smoothed_path;
}

std::vector<geometry::Point2D> SmartCornerOptimizer::apply_bezier_smoothing(
    const geometry::Point2D& start,
    const geometry::Point2D& corner,
    const geometry::Point2D& end,
    double smoothing_distance) {

    std::vector<geometry::Point2D> smoothed_path;
    int num_points = 20; // Number of points in the smoothed curve

    // Calculate control points for quadratic Bezier curve
    geometry::Point2D control1 = start + (corner - start) * 0.3;
    geometry::Point2D control2 = corner + (end - corner) * 0.3;

    // Generate points along the Bezier curve
    for (int i = 0; i <= num_points; ++i) {
        double t = static_cast<double>(i) / num_points;

        // Quadratic Bezier formula: B(t) = (1-t)²*P0 + 2*(1-t)*t*P1 + t²*P2
        double x = (1 - t) * (1 - t) * start.x + 2 * (1 - t) * t * corner.x + t * t * end.x;
        double y = (1 - t) * (1 - t) * start.y + 2 * (1 - t) * t * corner.y + t * t * end.y;

        smoothed_path.emplace_back(x, y);
    }

    return smoothed_path;
}

std::vector<geometry::Point2D> SmartCornerOptimizer::apply_fillet_smoothing(
    const geometry::Point2D& start,
    const geometry::Point2D& corner,
    const geometry::Point2D& end,
    double fillet_radius) {

    // Simple fillet (arc) smoothing
    std::vector<geometry::Point2D> smoothed_path;
    int num_points = 15;

    geometry::Point2D to_start = (start - corner).normalized();
    geometry::Point2D to_end = (end - corner).normalized();

    // Generate arc points
    for (int i = 0; i <= num_points; ++i) {
        double angle = M_PI * static_cast<double>(i) / num_points;
        geometry::Point2D point = corner + to_start * fillet_radius * std::cos(angle) +
                                  to_end * fillet_radius * std::sin(angle);
        smoothed_path.push_back(point);
    }

    return smoothed_path;
}

std::vector<double> SmartCornerOptimizer::calculate_corner_speed_profile(
    const geometry::ToolpathSegment& segment,
    const CornerAnalysis& analysis) {

    std::vector<double> speed_profile;
    int profile_points = 20;

    double base_speed = segment.speed * analysis.optimal_speed_factor;
    double corner_speed = base_speed * analysis.optimal_speed_factor;

    // Create speed profile: approach -> corner -> exit
    for (int i = 0; i < profile_points; ++i) {
        double t = static_cast<double>(i) / (profile_points - 1);

        if (t < 0.3) {
            // Approach phase - gradual slowdown
            double approach_factor = 1.0 - (t / 0.3) * 0.4;
            speed_profile.push_back(base_speed * approach_factor);
        } else if (t < 0.7) {
            // Corner phase - maintain corner speed
            speed_profile.push_back(corner_speed);
        } else {
            // Exit phase - gradual speedup
            double exit_factor = 0.6 + ((t - 0.7) / 0.3) * 0.4;
            speed_profile.push_back(base_speed * exit_factor);
        }
    }

    return speed_profile;
}

std::vector<OptimizedCornerSegment> SmartCornerOptimizer::apply_overextrusion_prevention(
    const std::vector<geometry::ToolpathSegment>& segments,
    const std::vector<CornerAnalysis>& corner_analyses) {

    if (!params_.enable_overextrusion_prevention) {
        // Convert to OptimizedCornerSegment without overextrusion prevention
        std::vector<OptimizedCornerSegment> result;
        for (const auto& segment : segments) {
            OptimizedCornerSegment opt_segment;
            static_cast<OptimizedToolpathSegment&>(opt_segment) = OptimizedToolpathSegment();
            opt_segment.start = segment.start;
            opt_segment.end = segment.end;
            opt_segment.type = segment.type;
            opt_segment.extrusion_width = segment.extrusion_width;
            opt_segment.extrusion_height = segment.extrusion_height;
            opt_segment.speed = segment.speed;
            opt_segment.original_speed = segment.speed;
            result.push_back(opt_segment);
        }
        return result;
    }

    utils::Logger::instance().info("🛡️ Applying overextrusion prevention to " +
                                  std::to_string(corner_analyses.size()) + " corners");

    // This would be implemented with the main optimize_corners function
    // For now, return a placeholder implementation
    return optimize_corners(segments, corner_analyses);
}

std::vector<double> SmartCornerOptimizer::calculate_extrusion_profile(
    const geometry::ToolpathSegment& segment,
    const CornerAnalysis& analysis) {

    std::vector<double> extrusion_profile;
    int profile_points = 20;

    double base_extrusion = segment.extrusion_amount;
    double corner_extrusion = base_extrusion * params_.extrusion_adjustment_factor;

    // Create extrusion profile with pressure advance compensation
    for (int i = 0; i < profile_points; ++i) {
        double t = static_cast<double>(i) / (profile_points - 1);

        if (t < 0.2) {
            // Pre-corner pressure advance
            double pressure_factor = 1.0 + (0.2 - t) / 0.2 * (params_.pressure_advance_compensation - 1.0);
            extrusion_profile.push_back(base_extrusion * pressure_factor);
        } else if (t < 0.8) {
            // Corner reduced extrusion
            extrusion_profile.push_back(corner_extrusion);
        } else {
            // Post-corner recovery
            double recovery_factor = params_.extrusion_adjustment_factor +
                                   (1.0 - params_.extrusion_adjustment_factor) * ((t - 0.8) / 0.2);
            extrusion_profile.push_back(base_extrusion * recovery_factor);
        }
    }

    return extrusion_profile;
}

std::vector<OptimizedCornerSegment> SmartCornerOptimizer::apply_vibration_damping(
    const std::vector<OptimizedCornerSegment>& segments) {

    if (!params_.enable_vibration_damping) {
        return segments;
    }

    std::vector<OptimizedCornerSegment> damped_segments = segments;

    for (auto& segment : damped_segments) {
        if (segment.corner_analysis.vibration_risk > 0.5) {
            // Apply additional damping for high-risk segments
            segment.speed *= params_.damping_factor;
            segment.adaptive_acceleration *= params_.damping_factor;
            segment.adaptive_jerk *= params_.damping_factor;
            segment.is_vibration_damped = true;
        }
    }

    return damped_segments;
}

void SmartCornerOptimizer::learn_from_feedback(int corner_id, double actual_quality,
                                              const std::vector<std::string>& defect_info) {

    if (!params_.enable_adaptive_learning) {
        return;
    }

    // Store learning data
    LearningData learning_data;
    learning_data.predicted_quality = 0.8; // Would get from actual prediction
    learning_data.actual_quality = actual_quality;
    learning_data.defects = defect_info;
    learning_data.timestamp = std::chrono::system_clock::now();

    learning_history_.push_back(learning_data);

    // Limit history size
    if (learning_history_.size() > params_.history_window_size) {
        learning_history_.erase(learning_history_.begin());
    }

    // Update statistics
    stats_.feedback_iterations++;

    // Adjust parameters based on feedback
    if (actual_quality < 0.7) {
        // Poor quality - be more conservative
        params_.sharp_corner_speed_factor *= 0.95;
        params_.overextrusion_threshold *= 0.95;
    } else if (actual_quality > 0.9) {
        // Good quality - can be more aggressive
        params_.sharp_corner_speed_factor *= 1.02;
        params_.overextrusion_threshold *= 1.01;
    }

    // Clamp values to safe ranges
    params_.sharp_corner_speed_factor = std::clamp(params_.sharp_corner_speed_factor, 0.1, 0.8);
    params_.overextrusion_threshold = std::clamp(params_.overextrusion_threshold, 0.3, 0.95);

    utils::Logger::instance().info("📚 Learning from feedback: Quality=" + std::to_string(actual_quality) +
                                  ", Adjusted parameters, Total iterations=" + std::to_string(stats_.feedback_iterations));
}

std::string SmartCornerOptimizer::determine_corner_strategy(const CornerAnalysis& analysis) {
    if (analysis.overextrusion_risk > params_.overextrusion_threshold) {
        return "Overextrusion Prevention";
    } else if (analysis.vibration_risk > 0.6) {
        return "Vibration Damping";
    } else if (analysis.sharpness_score > 0.8) {
        return "Sharp Corner Handling";
    } else if (analysis.complexity_score > 0.7) {
        return "Complex Geometry Optimization";
    } else {
        return "Standard Corner Optimization";
    }
}

SmartCornerOptimizer::CornerOptimizationStats SmartCornerOptimizer::get_statistics() const {
    return stats_;
}

void SmartCornerOptimizer::set_progress_callback(std::function<void(double)> callback) {
    progress_callback_ = callback;
}

void SmartCornerOptimizer::update_progress(double progress) {
    if (progress_callback_) {
        progress_callback_(progress);
    }
}

bool SmartCornerOptimizer::export_corner_analysis(const std::string& filepath) const {
    try {
        std::ofstream file(filepath);
        if (!file.is_open()) {
            return false;
        }

        file << "Smart Corner Optimization Analysis\n";
        file << "=================================\n";
        file << "Total Corners Detected: " << stats_.total_corners_detected << "\n";
        file << "Corners Optimized: " << stats_.corners_optimized << "\n";
        file << "Corners Smoothed: " << stats_.corners_smoothed << "\n";
        file << "Overextrusion Prevention Applied: " << stats_.overextrusion_prevented << "\n";
        file << "Average Quality Improvement: " << stats_.average_quality_improvement << "\n";
        file << "Average Speed Adjustment: " << stats_.average_speed_adjustment << "\n";
        file << "Feedback Learning Iterations: " << stats_.feedback_iterations << "\n";

        file.close();
        return true;

    } catch (const std::exception& e) {
        utils::Logger::instance().error("🚫 Corner analysis export failed: " + std::string(e.what()));
        return false;
    }
}

// Factory function implementations
std::vector<OptimizedCornerSegment> apply_basic_corner_optimization(
    const std::vector<geometry::ToolpathSegment>& segments,
    const geometry::Layer& layer_context) {

    CornerOptimizationParams params;
    params.enable_overextrusion_prevention = false;
    params.enable_vibration_damping = false;
    params.enable_corner_smoothing = false;

    SmartCornerOptimizer optimizer(params);
    optimizer.initialize();

    auto corner_analyses = optimizer.detect_and_analyze_corners(segments, layer_context);
    return optimizer.optimize_corners(segments, corner_analyses);
}

std::vector<OptimizedCornerSegment> apply_advanced_corner_optimization(
    const std::vector<geometry::ToolpathSegment>& segments,
    const geometry::Layer& layer_context) {

    CornerOptimizationParams params;
    params.enable_overextrusion_prevention = true;
    params.enable_vibration_damping = true;
    params.enable_corner_smoothing = true;
    params.enable_adaptive_learning = true;

    SmartCornerOptimizer optimizer(params);
    optimizer.initialize();

    auto corner_analyses = optimizer.detect_and_analyze_corners(segments, layer_context);
    return optimizer.optimize_corners(segments, corner_analyses);
}

std::vector<OptimizedCornerSegment> apply_ultimate_corner_optimization(
    const std::vector<geometry::ToolpathSegment>& segments,
    const geometry::Layer& layer_context) {

    CornerOptimizationParams params;
    params.enable_overextrusion_prevention = true;
    params.enable_vibration_damping = true;
    params.enable_corner_smoothing = true;
    params.enable_adaptive_learning = true;
    params.enable_quality_feedback = true;
    params.enable_predictive_damping = true;

    SmartCornerOptimizer optimizer(params);
    optimizer.initialize();

    auto corner_analyses = optimizer.detect_and_analyze_corners(segments, layer_context);
    return optimizer.optimize_corners(segments, corner_analyses);
}

} // namespace ai
} // namespace turbo_snail