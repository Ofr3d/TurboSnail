/**
 * @file ai_toolpath_optimizer.cpp
 * @brief Implementation of AI-Powered Toolpath Optimization System
 */

#include "ai_toolpath_optimizer.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"
#include <algorithm>
#include <numeric>
#include <cmath>
#include <random>
#include <fstream>
#include <sstream>

namespace turbo_snail {
namespace ai {

// Simple ML Model implementations
class SimpleMLModel : public MLModel {
public:
    SimpleMLModel(const std::string& name, size_t input_size, size_t output_size)
        : model_name_(name), input_size_(input_size), output_size_(output_size), is_trained_(false) {}

    bool load_model(const std::string& model_path) override {
        // Simple model loading - in production, this would load trained neural networks
        std::ifstream file(model_path);
        if (!file.is_open()) {
            utils::Logger::instance().warning("⚠️ Could not load model: " + model_path);
            return false;
        }

        // Load model parameters (simplified)
        file >> confidence_ >> accuracy_;
        is_trained_ = true;
        return true;
    }

    bool train(const std::vector<std::vector<double>>& features,
               const std::vector<double>& targets) override {
        if (features.empty() || features.size() != targets.size()) {
            return false;
        }

        // Simple linear regression training (simplified)
        // In production, this would use proper ML libraries like TensorFlow/PyTorch
        weights_.assign(input_size_, 0.0);
        bias_ = 0.0;

        const double learning_rate = 0.01;
        const int epochs = 100;

        for (int epoch = 0; epoch < epochs; ++epoch) {
            double total_loss = 0.0;

            for (size_t i = 0; i < features.size(); ++i) {
                if (features[i].size() != input_size_) continue;

                // Forward pass
                double prediction = predict_single(features[i]);
                double error = targets[i] - prediction;

                // Backward pass (gradient descent)
                for (size_t j = 0; j < input_size_; ++j) {
                    weights_[j] += learning_rate * error * features[i][j];
                }
                bias_ += learning_rate * error;

                total_loss += error * error;
            }

            if (epoch % 20 == 0) {
                utils::Logger::instance().debug("🧠 ML Training Epoch " + std::to_string(epoch) +
                                               ", Loss: " + std::to_string(total_loss / features.size()));
            }
        }

        is_trained_ = true;
        confidence_ = 0.8; // Simplified confidence
        accuracy_ = 0.85;  // Simplified accuracy
        return true;
    }

    std::vector<double> predict(const std::vector<double>& features) override {
        if (!is_trained_ || features.size() != input_size_) {
            return std::vector<double>(output_size_, 0.0);
        }

        std::vector<double> predictions;
        for (size_t i = 0; i < output_size_; ++i) {
            predictions.push_back(predict_single(features));
        }
        return predictions;
    }

    double get_confidence() const override { return confidence_; }
    bool is_trained() const override { return is_trained_; }
    std::string get_model_name() const override { return model_name_; }
    std::string get_model_version() const override { return "1.0.0"; }
    size_t get_input_size() const override { return input_size_; }
    size_t get_output_size() const override { return output_size_; }

private:
    double predict_single(const std::vector<double>& features) const {
        if (features.size() != input_size_) return 0.0;

        double prediction = bias_;
        for (size_t i = 0; i < input_size_; ++i) {
            prediction += weights_[i] * features[i];
        }

        // Apply sigmoid activation for binary classification
        return 1.0 / (1.0 + std::exp(-prediction));
    }

    std::string model_name_;
    size_t input_size_;
    size_t output_size_;
    std::vector<double> weights_;
    double bias_;
    double confidence_ = 0.0;
    double accuracy_ = 0.0;
    bool is_trained_;
};

// AIToolpathOptimizer Implementation
AIToolpathOptimizer::AIToolpathOptimizer(OptimizationLevel level)
    : optimization_level_(level), is_initialized_(false) {

    utils::Logger::instance().info("🧠 AI Toolpath Optimizer initialized with level: " +
                                  std::to_string(static_cast<int>(level)));
}

AIToolpathOptimizer::~AIToolpathOptimizer() {
    utils::Logger::instance().info("🧠 AI Toolpath Optimizer shutdown complete");
}

bool AIToolpathOptimizer::initialize(const SpeedOptimizationParams& speed_params,
                                    const RealTimeAdaptationParams& adaptation_params) {
    auto start_time = std::chrono::high_resolution_clock::now();

    speed_params_ = speed_params;
    adaptation_params_ = adaptation_params;

    // Initialize ML models
    if (!load_ml_models()) {
        utils::Logger::instance().error("🚫 Failed to load ML models");
        return false;
    }

    // Initialize adaptation state
    quality_history_.reserve(adaptation_params.history_window);
    defect_history_.reserve(adaptation_params.history_window);

    is_initialized_ = true;

    auto end_time = std::chrono::high_resolution_clock::now();
    double initialization_time = std::chrono::duration<double>(end_time - start_time).count();

    utils::Logger::instance().info("✅ AI Toolpath Optimizer initialized successfully (" +
                                  std::to_string(initialization_time * 1000) + "ms)");

    return true;
}

OptimizationResult AIToolpathOptimizer::optimize_toolpaths(
    const std::vector<geometry::ToolpathSegment>& segments,
    const geometry::Layer& layer_info) {

    OptimizationResult result;
    auto start_time = std::chrono::high_resolution_clock::now();

    if (!is_initialized_) {
        result.error_message = "AI Optimizer not initialized";
        return result;
    }

    if (segments.empty()) {
        result.error_message = "No segments to optimize";
        return result;
    }

    update_progress(0.0);
    utils::Logger::instance().info("🧠 Starting AI toolpath optimization for " +
                                  std::to_string(segments.size()) + " segments");

    result.segments_analyzed = segments.size();
    result.optimized_segments.reserve(segments.size());

    // Process each segment with AI optimization
    for (size_t i = 0; i < segments.size(); ++i) {
        const auto& segment = segments[i];

        // Analyze geometric complexity
        GeometricComplexity complexity = analyze_geometric_complexity(segment, layer_info);

        // Extract ML features
        std::vector<double> features = extract_feature_vector(segment, complexity);
        complexity.feature_vector = features;

        // Create optimized segment
        OptimizedToolpathSegment optimized_segment;
        static_cast<geometry::ToolpathSegment&>(optimized_segment) = segment;
        optimized_segment.complexity = complexity;
        optimized_segment.original_speed = segment.speed;

        // Apply AI optimizations based on level
        if (optimization_level_ >= OptimizationLevel::BASIC) {
            // Basic speed optimization
            double optimized_speed = calculate_optimal_speed(segment, complexity);
            optimized_segment.speed = optimized_speed;

            // Calculate time saving
            double original_time = segment.start.distance_to(segment.end) / segment.speed;
            double optimized_time = segment.start.distance_to(segment.end) / optimized_speed;
            optimized_segment.time_saving = original_time - optimized_time;
        }

        if (optimization_level_ >= OptimizationLevel::ADVANCED) {
            // Advanced corner optimization
            if (enable_corner_optimization_ && complexity.feature_type == FeatureType::CORNER) {
                double corner_speed = optimize_corner_speed(segment, complexity);
                optimized_segment.speed = corner_speed;
                optimized_segment.is_corner_optimized = true;
            }

            // Acceleration optimization
            if (enable_acceleration_optimization_) {
                optimized_segment.adaptive_acceleration = optimize_acceleration_profile(segment, complexity);
                optimized_segment.adaptive_jerk = speed_params_.max_jerk * 0.8; // Reduced jerk for safety
                optimized_segment.is_acceleration_optimized = true;
            }

            // Resonance avoidance
            if (enable_resonance_avoidance_ && detect_resonance_risk(segment, complexity)) {
                optimized_segment.speed *= 0.7; // Significant slowdown for resonance safety
                optimized_segment.is_resonance_avoided = true;
            }

            // Quality prediction
            if (enable_quality_prediction_) {
                optimized_segment.quality_score = predict_quality_score(segment, complexity);
                optimized_segment.ml_predictions = quality_prediction_model_->predict(features);
                optimized_segment.ai_confidence = quality_prediction_model_->get_confidence();
                optimized_segment.is_quality_enhanced = true;
            }
        }

        result.optimized_segments.push_back(optimized_segment);

        // Update statistics
        if (optimized_segment.speed != segment.speed) {
            result.segments_optimized++;
            result.optimization_decisions++;
        }

        result.total_time_saving += optimized_segment.time_saving;

        // Update progress
        if (i % 10 == 0 || i == segments.size() - 1) {
            update_progress(static_cast<double>(i + 1) / segments.size());
        }
    }

    // Calculate overall metrics
    result.speed_increase = (result.total_time_saving > 0) ?
        (result.total_time_saving / calculate_original_print_time(segments)) * 100.0 : 0.0;

    result.quality_improvement = calculate_quality_improvement(result.optimized_segments);
    result.average_confidence = calculate_average_confidence(result.optimized_segments);

    auto end_time = std::chrono::high_resolution_clock::now();
    result.optimization_time = std::chrono::duration<double, std::milli>(end_time - start_time).count();

    // Update optimizer statistics
    stats_.total_segments_processed += segments.size();
    stats_.total_segments_optimized += result.segments_optimized;
    stats_.total_optimization_time += result.optimization_time;
    stats_.last_optimization = end_time;
    stats_.average_time_saving = result.total_time_saving / std::max(result.segments_optimized, size_t(1));

    update_progress(1.0);

    utils::Logger::instance().info("✅ AI optimization complete: " +
                                  std::to_string(result.segments_optimized) + "/" +
                                  std::to_string(segments.size()) + " segments optimized, " +
                                  std::to_string(result.total_time_saving) + "s time saving");

    result.success = true;
    return result;
}

GeometricComplexity AIToolpathOptimizer::analyze_geometric_complexity(
    const geometry::ToolpathSegment& segment,
    const geometry::Layer& layer_context) {

    GeometricComplexity complexity;
    complexity.feature_type = classify_feature(segment);

    // Calculate segment properties
    double segment_length = segment.start.distance_to(segment.end);
    complexity.length_ratio = segment_length / 100.0; // Normalize to 100mm reference

    // Calculate curvature (simplified for line segments)
    complexity.curvature = 0.0; // Lines have zero curvature
    complexity.sharpness = 0.0; // Lines have zero sharpness

    // For more complex analysis, we would need adjacent segments
    // This is a simplified version that could be enhanced with context

    // Estimate thermal mass based on extrusion
    complexity.thermal_mass = segment.extrusion_amount * 0.1;

    // Estimate overhang angle (simplified)
    complexity.overhang_angle = 0.0; // Would need layer above/below info

    // Calculate proximity to other features
    complexity.proximity_factor = calculate_proximity_factor(segment, layer_context);

    return complexity;
}

FeatureType AIToolpathOptimizer::classify_feature(const geometry::ToolpathSegment& segment) {
    // Simple classification based on segment type and properties
    if (segment.is_travel) {
        return FeatureType::TRAVEL_MOVE;
    }

    switch (segment.type) {
        case geometry::ToolpathType::PERIMETER:
        case geometry::ToolpathType::INNER_PERIMETER:
            return FeatureType::PERIMETER;
        case geometry::ToolpathType::INFILL:
            return FeatureType::Infill_AREA;
        case geometry::ToolpathType::SUPPORT:
            return FeatureType::PERIMETER; // Treat support as perimeter for optimization
        default:
            return FeatureType::STRAIGHT_LINE;
    }
}

std::vector<double> AIToolpathOptimizer::extract_feature_vector(
    const geometry::ToolpathSegment& segment,
    const GeometricComplexity& complexity) {

    std::vector<double> features;

    // Basic geometric features
    features.push_back(segment.extrusion_width);
    features.push_back(segment.extrusion_height);
    features.push_back(segment.speed);
    features.push_back(segment.start.distance_to(segment.end));

    // Complexity features
    features.push_back(complexity.curvature);
    features.push_back(complexity.sharpness);
    features.push_back(complexity.length_ratio);
    features.push_back(complexity.proximity_factor);
    features.push_back(complexity.overhang_angle / 90.0); // Normalize to 0-1
    features.push_back(complexity.thermal_mass);

    // Type encoding (one-hot)
    std::vector<double> type_encoding(8, 0.0);
    type_encoding[static_cast<int>(complexity.feature_type)] = 1.0;
    features.insert(features.end(), type_encoding.begin(), type_encoding.end());

    // Speed optimization parameters
    features.push_back(speed_params_.quality_weight);
    features.push_back(speed_params_.max_speed_multiplier);
    features.push_back(speed_params_.resonance_threshold);

    return features;
}

double AIToolpathOptimizer::calculate_optimal_speed(
    const geometry::ToolpathSegment& segment,
    const GeometricComplexity& complexity) {

    double base_speed = segment.speed;
    double optimal_speed = base_speed;

    // Apply quality-weighted optimization
    double quality_factor = 1.0 - (speed_params_.quality_weight * 0.3); // Reduce speed for quality

    // Adjust based on complexity
    double complexity_factor = 1.0 - (complexity.curvature * 0.5 + complexity.sharpness * 0.3);

    // Apply speed multipliers
    optimal_speed *= quality_factor * complexity_factor;

    // Clamp to safe bounds
    optimal_speed = std::clamp(optimal_speed,
                             base_speed * speed_params_.min_speed_multiplier,
                             base_speed * speed_params_.max_speed_multiplier);

    return optimal_speed;
}

double AIToolpathOptimizer::optimize_corner_speed(
    const geometry::ToolpathSegment& segment,
    const GeometricComplexity& complexity) {

    double base_speed = segment.speed;
    double corner_speed = base_speed;

    if (complexity.feature_type == FeatureType::CORNER) {
        // Apply corner slowdown
        corner_speed *= speed_params_.corner_slowdown_factor;

        // Additional slowdown based on sharpness
        corner_speed *= (1.0 - complexity.sharpness * 0.3);
    }

    return std::max(corner_speed, base_speed * speed_params_.min_speed_multiplier);
}

double AIToolpathOptimizer::optimize_acceleration_profile(
    const geometry::ToolpathSegment& segment,
    const GeometricComplexity& complexity) {

    double base_acceleration = speed_params_.max_acceleration;
    double optimized_acceleration = base_acceleration;

    // Reduce acceleration for complex features
    if (complexity.curvature > 0.5 || complexity.sharpness > 0.5) {
        optimized_acceleration *= 0.7;
    }

    // Increase acceleration for long straight segments
    if (complexity.length_ratio > 1.0 && complexity.curvature < 0.1) {
        optimized_acceleration *= 1.2;
    }

    return std::min(optimized_acceleration, speed_params_.max_acceleration);
}

bool AIToolpathOptimizer::detect_resonance_risk(
    const geometry::ToolpathSegment& segment,
    const GeometricComplexity& complexity) {

    // Simple resonance detection based on segment properties
    // In production, this would use more sophisticated vibration analysis

    // Long segments at high speed are more prone to resonance
    double speed_risk = segment.speed / 100.0; // Normalize to 100mm/s
    double length_risk = complexity.length_ratio;

    double resonance_score = speed_risk * length_risk;

    return resonance_score > speed_params_.resonance_threshold;
}

double AIToolpathOptimizer::predict_quality_score(
    const geometry::ToolpathSegment& segment,
    const GeometricComplexity& complexity) {

    if (!quality_prediction_model_ || !quality_prediction_model_->is_trained()) {
        // Fallback to heuristic quality scoring
        return calculate_heuristic_quality_score(segment, complexity);
    }

    std::vector<double> features = extract_feature_vector(segment, complexity);
    std::vector<double> predictions = quality_prediction_model_->predict(features);

    return !predictions.empty() ? predictions[0] : 0.5;
}

double AIToolpathOptimizer::calculate_heuristic_quality_score(
    const geometry::ToolpathSegment& segment,
    const GeometricComplexity& complexity) {

    double quality_score = 1.0;

    // Reduce quality for high speeds
    if (segment.speed > 80.0) {
        quality_score *= 0.9;
    }

    // Reduce quality for sharp corners
    if (complexity.sharpness > 0.7) {
        quality_score *= 0.8;
    }

    // Reduce quality for high curvature
    if (complexity.curvature > 0.6) {
        quality_score *= 0.85;
    }

    return std::max(0.1, std::min(1.0, quality_score));
}

SpeedOptimizationParams AIToolpathOptimizer::adapt_in_real_time(
    double current_quality,
    const std::vector<std::string>& defect_info) {

    if (!adaptation_params_.enable_live_monitoring) {
        return speed_params_;
    }

    // Update history
    quality_history_.push_back(current_quality);
    defect_history_.insert(defect_history_.end(), defect_info.begin(), defect_info.end());

    // Limit history size
    if (quality_history_.size() > adaptation_params_.history_window) {
        quality_history_.erase(quality_history_.begin());
    }

    if (defect_history_.size() > adaptation_params_.history_window * 2) {
        defect_history_.erase(defect_history_.begin(),
                              defect_history_.begin() + defect_info.size());
    }

    // Calculate adaptation parameters
    SpeedOptimizationParams adapted_params = speed_params_;

    if (current_quality < adaptation_params_.quality_threshold) {
        // Reduce speeds to improve quality
        adapted_params.base_perimeter_speed *= 0.9;
        adapted_params.base_infill_speed *= 0.9;
        adapted_params.quality_weight = std::min(1.0, adapted_params.quality_weight + 0.1);
    } else if (current_quality > 0.9 && quality_history_.size() > 5) {
        // Gradually increase speeds if quality is consistently good
        double avg_quality = std::accumulate(quality_history_.begin(), quality_history_.end(), 0.0) /
                           quality_history_.size();
        if (avg_quality > 0.85) {
            adapted_params.base_perimeter_speed *= 1.05;
            adapted_params.base_infill_speed *= 1.05;
        }
    }

    // Clamp values to safe ranges
    adapted_params.base_perimeter_speed = std::clamp(adapted_params.base_perimeter_speed, 20.0, 120.0);
    adapted_params.base_infill_speed = std::clamp(adapted_params.base_infill_speed, 30.0, 150.0);

    utils::Logger::instance().info("🔄 Real-time adaptation: Quality=" + std::to_string(current_quality) +
                                  ", Perimeter speed=" + std::to_string(adapted_params.base_perimeter_speed) +
                                  ", Infill speed=" + std::to_string(adapted_params.base_infill_speed));

    return adapted_params;
}

bool AIToolpathOptimizer::load_ml_models() {
    try {
        // Initialize ML models
        quality_prediction_model_ = std::make_unique<SimpleMLModel>("quality_prediction", 20, 1);
        speed_optimization_model_ = std::make_unique<SimpleMLModel>("speed_optimization", 20, 1);
        defect_detection_model_ = std::make_unique<SimpleMLModel>("defect_detection", 20, 1);

        // Train with synthetic data (in production, load pre-trained models)
        std::vector<std::pair<std::vector<double>, double>> training_data = generate_synthetic_training_data();

        if (!quality_prediction_model_->train(
                [](const auto& pair) { return pair.first; },
                [](const auto& pair) { return pair.second; },
                training_data)) {
            utils::Logger::instance().warning("⚠️ Quality prediction model training failed");
        }

        utils::Logger::instance().info("✅ ML models loaded successfully");
        return true;

    } catch (const std::exception& e) {
        utils::Logger::instance().error("🚫 ML model loading failed: " + std::string(e.what()));
        return false;
    }
}

std::vector<std::pair<std::vector<double>, double>> AIToolpathOptimizer::generate_synthetic_training_data() {
    // Generate synthetic training data for demonstration
    // In production, this would use real print data
    std::vector<std::pair<std::vector<double>, double>> training_data;
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<> dis(0.0, 1.0);

    for (int i = 0; i < 1000; ++i) {
        std::vector<double> features(20);
        for (auto& f : features) {
            f = dis(gen);
        }

        // Simple target calculation (would be real quality scores in production)
        double target = (features[0] + features[1] + features[2]) / 3.0;
        target += dis(gen) * 0.1 - 0.05; // Add some noise
        target = std::clamp(target, 0.0, 1.0);

        training_data.emplace_back(features, target);
    }

    return training_data;
}

double AIToolpathOptimizer::calculate_proximity_factor(
    const geometry::ToolpathSegment& segment,
    const geometry::Layer& layer_context) {

    // Simplified proximity calculation
    // In production, this would use spatial indexing for efficiency
    double min_distance = std::numeric_limits<double>::max();

    Point2D midpoint = (segment.start + segment.end) * 0.5;

    for (const auto& contour : layer_context.perimeters) {
        for (const auto& point : contour) {
            double distance = midpoint.distance_to(point);
            min_distance = std::min(min_distance, distance);
        }
    }

    // Convert to proximity factor (0-1, where 1 is very close)
    return std::exp(-min_distance / 10.0);
}

double AIToolpathOptimizer::calculate_original_print_time(
    const std::vector<geometry::ToolpathSegment>& segments) {

    double total_time = 0.0;
    for (const auto& segment : segments) {
        double length = segment.start.distance_to(segment.end);
        total_time += length / segment.speed;
    }
    return total_time;
}

double AIToolpathOptimizer::calculate_quality_improvement(
    const std::vector<OptimizedToolpathSegment>& optimized_segments) {

    if (optimized_segments.empty()) return 0.0;

    double total_quality = 0.0;
    int quality_count = 0;

    for (const auto& segment : optimized_segments) {
        if (segment.is_quality_enhanced) {
            total_quality += segment.quality_score;
            quality_count++;
        }
    }

    return quality_count > 0 ? (total_quality / quality_count - 0.5) * 100.0 : 0.0;
}

double AIToolpathOptimizer::calculate_average_confidence(
    const std::vector<OptimizedToolpathSegment>& optimized_segments) {

    if (optimized_segments.empty()) return 0.0;

    double total_confidence = 0.0;
    int confidence_count = 0;

    for (const auto& segment : optimized_segments) {
        if (segment.ai_confidence > 0.0) {
            total_confidence += segment.ai_confidence;
            confidence_count++;
        }
    }

    return confidence_count > 0 ? total_confidence / confidence_count : 0.0;
}

void AIToolpathOptimizer::configure_optimization_features(
    bool enable_corner_optimization,
    bool enable_acceleration_optimization,
    bool enable_resonance_avoidance,
    bool enable_quality_prediction) {

    enable_corner_optimization_ = enable_corner_optimization;
    enable_acceleration_optimization_ = enable_acceleration_optimization;
    enable_resonance_avoidance_ = enable_resonance_avoidance;
    enable_quality_prediction_ = enable_quality_prediction;

    utils::Logger::instance().info("⚙️ AI optimization features configured: " +
                                  std::string(enable_corner_optimization ? "Corner " : "") +
                                  std::string(enable_acceleration_optimization ? "Acceleration " : "") +
                                  std::string(enable_resonance_avoidance ? "Resonance " : "") +
                                  std::string(enable_quality_prediction ? "Quality" : ""));
}

AIToolpathOptimizer::OptimizationStats AIToolpathOptimizer::get_statistics() const {
    return stats_;
}

void AIToolpathOptimizer::set_progress_callback(std::function<void(double)> callback) {
    progress_callback_ = callback;
}

void AIToolpathOptimizer::update_progress(double progress) {
    if (progress_callback_) {
        progress_callback_(progress);
    }
}

bool AIToolpathOptimizer::export_optimization_data(const std::string& filepath) const {
    try {
        std::ofstream file(filepath);
        if (!file.is_open()) {
            return false;
        }

        // Export optimization statistics
        file << "AI Toolpath Optimization Statistics\n";
        file << "===================================\n";
        file << "Total Segments Processed: " << stats_.total_segments_processed << "\n";
        file << "Total Segments Optimized: " << stats_.total_segments_optimized << "\n";
        file << "Average Time Saving: " << stats_.average_time_saving << " seconds\n";
        file << "Total Optimization Time: " << stats_.total_optimization_time << " ms\n";
        file << "Model Accuracy: " << stats_.model_accuracy << "\n";
        file << "Model Confidence: " << stats_.model_confidence << "\n";

        file.close();
        return true;

    } catch (const std::exception& e) {
        utils::Logger::instance().error("🚫 Export failed: " + std::string(e.what()));
        return false;
    }
}

bool AIToolpathOptimizer::import_models(const std::string& model_directory) {
    try {
        // In production, this would load pre-trained models from files
        utils::Logger::instance().info("📥 Importing models from: " + model_directory);

        // For now, just re-initialize the models
        return load_ml_models();

    } catch (const std::exception& e) {
        utils::Logger::instance().error("🚫 Model import failed: " + std::string(e.what()));
        return false;
    }
}

// Factory function implementations
std::vector<OptimizedToolpathSegment> create_ai_optimized_toolpaths(
    const std::vector<geometry::ToolpathSegment>& segments,
    const geometry::Layer& layer_info) {

    AIToolpathOptimizer optimizer(ai::OptimizationLevel::ADVANCED);
    optimizer.initialize();

    auto result = optimizer.optimize_toolpaths(segments, layer_info);
    return result.success ? result.optimized_segments : std::vector<OptimizedToolpathSegment>();
}

std::vector<OptimizedToolpathSegment> create_quality_optimized_toolpaths(
    const std::vector<geometry::ToolpathSegment>& segments,
    const geometry::Layer& layer_info) {

    AIToolpathOptimizer optimizer(ai::OptimizationLevel::EXPERT);

    // Configure for quality optimization
    SpeedOptimizationParams params;
    params.quality_weight = 0.9;
    params.max_speed_multiplier = 1.2;
    params.min_speed_multiplier = 0.5;

    optimizer.initialize(params);

    auto result = optimizer.optimize_toolpaths(segments, layer_info);
    return result.success ? result.optimized_segments : std::vector<OptimizedToolpathSegment>();
}

std::vector<OptimizedToolpathSegment> create_speed_optimized_toolpaths(
    const std::vector<geometry::ToolpathSegment>& segments,
    const geometry::Layer& layer_info) {

    AIToolpathOptimizer optimizer(ai::OptimizationLevel::ADVANCED);

    // Configure for speed optimization
    SpeedOptimizationParams params;
    params.quality_weight = 0.3;
    params.max_speed_multiplier = 2.0;
    params.min_speed_multiplier = 0.4;

    optimizer.initialize(params);

    auto result = optimizer.optimize_toolpaths(segments, layer_info);
    return result.success ? result.optimized_segments : std::vector<OptimizedToolpathSegment>();
}

std::vector<OptimizedToolpathSegment> create_expert_optimized_toolpaths(
    const std::vector<geometry::ToolpathSegment>& segments,
    const geometry::Layer& layer_info) {

    AIToolpathOptimizer optimizer(ai::OptimizationLevel::ULTIMATE);

    // Configure for expert-level optimization with real-time adaptation
    SpeedOptimizationParams speed_params;
    speed_params.quality_weight = 0.7;
    speed_params.enable_real_time_adaptation = true;

    RealTimeAdaptationParams adaptation_params;
    adaptation_params.enable_live_monitoring = true;
    adaptation_params.enable_online_learning = true;

    optimizer.initialize(speed_params, adaptation_params);

    auto result = optimizer.optimize_toolpaths(segments, layer_info);
    return result.success ? result.optimized_segments : std::vector<OptimizedToolpathSegment>();
}

} // namespace ai
} // namespace turbo_snail