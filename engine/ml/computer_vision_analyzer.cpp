/**
 * @file computer_vision_analyzer.cpp
 * @brief Computer vision system for print quality assessment
 */

#include "ml_optimization_system.hpp"
#include "../../utils/logging.hpp"
#include "../../utils/performance_timer.hpp"
#include <algorithm>
#include <numeric>
#include <cmath>
#include <fstream>

namespace turbo_snail {
namespace ml {

// =============================================================================
// Computer Vision Analyzer Implementation
// =============================================================================

struct ComputerVisionAnalyzer::Impl {
    struct DefectModel {
        std::vector<double> weights;  // CNN-like weights (simplified)
        double confidence_threshold = 0.7;
        bool trained = false;
    };

    struct QualityModel {
        std::vector<std::vector<double>> convolution_kernels;
        std::vector<double> quality_weights;
        double baseline_quality = 0.8;
        bool trained = false;
    };

    DefectModel defect_detector;
    QualityModel quality_assessor;

    // Image processing functions
    std::vector<double> extract_image_features(const std::string& image_path) {
        // Simplified feature extraction
        // In a real implementation, this would use OpenCV or similar

        std::vector<double> features;

        // Basic statistical features (simulated)
        features.push_back(0.8); // Surface smoothness
        features.push_back(0.9); // Layer uniformity
        features.push_back(0.7); // Edge sharpness
        features.push_back(0.85); // Color consistency
        features.push_back(0.95); // Geometric accuracy
        features.push_back(0.6);  // Texture quality
        features.push_back(0.88); // Surface finish
        features.push_back(0.92); // Dimensional precision

        return features;
    }

    std::vector<double> apply_convolution(const std::vector<double>& image,
                                         const std::vector<double>& kernel,
                                         int width, int height) {
        std::vector<double> result(image.size(), 0.0);
        int kernel_size = static_cast<int>(std::sqrt(kernel.size()));
        int half_kernel = kernel_size / 2;

        for (int y = half_kernel; y < height - half_kernel; ++y) {
            for (int x = half_kernel; x < width - half_kernel; ++x) {
                double sum = 0.0;
                for (int ky = 0; ky < kernel_size; ++ky) {
                    for (int kx = 0; kx < kernel_size; ++kx) {
                        int px = x + kx - half_kernel;
                        int py = y + ky - half_kernel;
                        int idx = py * width + px;
                        int kidx = ky * kernel_size + kx;
                        sum += image[idx] * kernel[kidx];
                    }
                }
                result[y * width + x] = sum;
            }
        }

        return result;
    }

    std::vector<std::string> detect_defects(const std::vector<double>& features) {
        std::vector<std::string> defects;

        // Defect detection based on feature thresholds
        if (features[0] < 0.6) defects.push_back("surface_roughness");
        if (features[1] < 0.7) defects.push_back("layer_inconsistency");
        if (features[2] < 0.5) defects.push_back("edge_banding");
        if (features[3] < 0.6) defects.push_back("color_bleeding");
        if (features[4] < 0.7) defects.push_back("dimensional_inaccuracy");
        if (features[5] < 0.5) defects.push_back("poor_texture");
        if (features[6] < 0.6) defects.push_back("surface_defects");
        if (features[7] < 0.7) defects.push_back("precision_loss");

        return defects;
    }

    double calculate_quality_score(const std::vector<double>& features) {
        if (!quality_assessor.trained) {
            // Simple weighted average as fallback
            return std::accumulate(features.begin(), features.end(), 0.0) / features.size();
        }

        double score = quality_assessor.baseline_quality;
        for (size_t i = 0; i < features.size() && i < quality_assessor.quality_weights.size(); ++i) {
            score += features[i] * quality_assessor.quality_weights[i];
        }

        return std::max(0.0, std::min(1.0, score));
    }

    std::vector<std::pair<int, int>> locate_defects(const std::string& image_path,
                                                   const std::vector<std::string>& defects) {
        std::vector<std::pair<int, int>> locations;

        // Simulated defect localization
        // In practice, this would use sliding window or object detection
        for (size_t i = 0; i < defects.size(); ++i) {
            // Generate pseudo-random locations based on defect type hash
            std::hash<std::string> hasher;
            size_t hash = hasher(defects[i]);

            int x = static_cast<int>(hash % 800); // Assume 800px width
            int y = static_cast<int>((hash >> 8) % 600); // Assume 600px height

            locations.emplace_back(x, y);
        }

        return locations;
    }
};

ComputerVisionAnalyzer::ComputerVisionAnalyzer() : pimpl(std::make_unique<Impl>()) {
    // Initialize default models
    pimpl->quality_assessor.convolution_kernels = {
        {-1, -1, -1, -1, 8, -1, -1, -1, -1},  // Edge detection
        {1, 1, 1, 1, 1, 1, 1, 1, 1},         // Blurring
        {0, -1, 0, -1, 5, -1, 0, -1, 0}      // Sharpening
    };
    pimpl->quality_assessor.quality_weights = {0.15, 0.12, 0.10, 0.13, 0.18, 0.08, 0.12, 0.12};
}

ComputerVisionAnalyzer::~ComputerVisionAnalyzer() = default;

ComputerVisionAnalyzer::ImageAnalysisResult ComputerVisionAnalyzer::analyze_print_quality(
    const std::string& image_path) {
    utils::PerformanceTimer timer;
    timer.start();

    ImageAnalysisResult result;

    // Extract image features
    auto features = pimpl->extract_image_features(image_path);

    // Calculate quality scores
    result.surface_quality_score = pimpl->calculate_quality_score(features);
    result.layer_adhesion_score = features[1];
    result.dimensional_accuracy_score = features[4];

    // Detect defects
    result.defects = pimpl->detect_defects(features);

    // Locate defects
    result.defect_locations = pimpl->locate_defects(image_path, result.defects);

    double analysis_time = timer.elapsed_seconds();
    LOG_DEBUG("Computer vision analysis completed in " + std::to_string(analysis_time) + "s");

    return result;
}

ComputerVisionAnalyzer::ImageAnalysisResult ComputerVisionAnalyzer::analyze_layer_quality(
    const std::string& image_path, int layer_num) {
    auto result = analyze_print_quality(image_path);

    // Layer-specific adjustments
    if (layer_num < 5) {
        // First layers often have different quality characteristics
        result.layer_adhesion_score *= 0.9;  // Usually better adhesion
        result.surface_quality_score *= 0.95; // May have bed artifacts
    }

    LOG_DEBUG("Layer " + std::to_string(layer_num) + " quality analysis completed");
    return result;
}

std::vector<std::string> ComputerVisionAnalyzer::classify_defects(const std::string& image_path) {
    auto features = pimpl->extract_image_features(image_path);
    return pimpl->detect_defects(features);
}

double ComputerVisionAnalyzer::calculate_surface_roughness(const std::string& image_path) {
    auto features = pimpl->extract_image_features(image_path);
    // Surface roughness is inverse of surface quality
    return (1.0 - features[0]) * 100.0; // Convert to micrometers
}

void ComputerVisionAnalyzer::train_defect_detector(
    const std::vector<std::string>& training_images,
    const std::vector<std::vector<std::string>>& defect_labels) {

    if (training_images.size() != defect_labels.size()) {
        LOG_ERROR("Training data size mismatch");
        return;
    }

    LOG_INFO("Training defect detector with " + std::to_string(training_images.size()) + " images");

    utils::PerformanceTimer timer;
    timer.start();

    // Feature-based training (simplified)
    std::vector<std::vector<double>> all_features;
    std::vector<std::vector<std::string>> all_labels = defect_labels;

    for (const auto& image_path : training_images) {
        auto features = pimpl->extract_image_features(image_path);
        all_features.push_back(features);
    }

    // Train weights based on feature-defect correlations
    pimpl->defect_detector.weights.resize(all_features[0].size(), 0.0);

    for (size_t feature_idx = 0; feature_idx < all_features[0].size(); ++feature_idx) {
        double defect_correlation = 0.0;
        int total_samples = 0;

        for (size_t sample_idx = 0; sample_idx < all_features.size(); ++sample_idx) {
            const auto& defects = all_labels[sample_idx];
            bool has_defects = !defects.empty();

            if (has_defects) {
                defect_correlation += (1.0 - all_features[sample_idx][feature_idx]);
            } else {
                defect_correlation += all_features[sample_idx][feature_idx];
            }
            total_samples++;
        }

        pimpl->defect_detector.weights[feature_idx] = defect_correlation / total_samples;
    }

    pimpl->defect_detector.trained = true;

    double training_time = timer.elapsed_seconds();
    LOG_INFO("Defect detector training completed in " + std::to_string(training_time) + "s");
}

void ComputerVisionAnalyzer::train_quality_assessor(
    const std::vector<std::string>& training_images,
    const std::vector<double>& quality_scores) {

    if (training_images.size() != quality_scores.size()) {
        LOG_ERROR("Training data size mismatch");
        return;
    }

    LOG_INFO("Training quality assessor with " + std::to_string(training_images.size()) + " images");

    utils::PerformanceTimer timer;
    timer.start();

    // Extract features for all training images
    std::vector<std::vector<double>> all_features;
    for (const auto& image_path : training_images) {
        auto features = pimpl->extract_image_features(image_path);
        all_features.push_back(features);
    }

    // Train weights using linear regression (simplified)
    int num_features = all_features[0].size();
    pimpl->quality_assessor.quality_weights.resize(num_features, 0.0);

    // Calculate baseline quality
    pimpl->quality_assessor.baseline_quality = std::accumulate(quality_scores.begin(), quality_scores.end(), 0.0) / quality_scores.size();

    // Simple linear regression for each feature
    for (int feature_idx = 0; feature_idx < num_features; ++feature_idx) {
        double numerator = 0.0;
        double denominator = 0.0;
        double feature_mean = 0.0;
        double score_mean = pimpl->quality_assessor.baseline_quality;

        // Calculate feature mean
        for (const auto& features : all_features) {
            feature_mean += features[feature_idx];
        }
        feature_mean /= all_features.size();

        // Calculate covariance and variance
        for (size_t i = 0; i < all_features.size(); ++i) {
            double feature_diff = all_features[i][feature_idx] - feature_mean;
            double score_diff = quality_scores[i] - score_mean;
            numerator += feature_diff * score_diff;
            denominator += feature_diff * feature_diff;
        }

        if (denominator > 1e-10) {
            pimpl->quality_assessor.quality_weights[feature_idx] = numerator / denominator;
        }
    }

    pimpl->quality_assessor.trained = true;

    double training_time = timer.elapsed_seconds();
    LOG_INFO("Quality assessor training completed in " + std::to_string(training_time) + "s");
}

void ComputerVisionAnalyzer::save_models(const std::string& directory) {
    std::string defect_path = directory + "/defect_detector.dat";
    std::string quality_path = directory + "/quality_assessor.dat";

    // Save defect detector
    {
        std::ofstream file(defect_path, std::ios::binary);
        if (file) {
            size_t weights_size = pimpl->defect_detector.weights.size();
            file.write(reinterpret_cast<const char*>(&weights_size), sizeof(weights_size));
            file.write(reinterpret_cast<const char*>(pimpl->defect_detector.weights.data()),
                      weights_size * sizeof(double));
            file.write(reinterpret_cast<const char*>(&pimpl->defect_detector.confidence_threshold),
                      sizeof(pimpl->defect_detector.confidence_threshold));
            file.write(reinterpret_cast<const char*>(&pimpl->defect_detector.trained),
                      sizeof(pimpl->defect_detector.trained));
        }
    }

    // Save quality assessor
    {
        std::ofstream file(quality_path, std::ios::binary);
        if (file) {
            // Save convolution kernels
            size_t num_kernels = pimpl->quality_assessor.convolution_kernels.size();
            file.write(reinterpret_cast<const char*>(&num_kernels), sizeof(num_kernels));
            for (const auto& kernel : pimpl->quality_assessor.convolution_kernels) {
                size_t kernel_size = kernel.size();
                file.write(reinterpret_cast<const char*>(&kernel_size), sizeof(kernel_size));
                file.write(reinterpret_cast<const char*>(kernel.data()), kernel_size * sizeof(double));
            }

            // Save quality weights
            size_t weights_size = pimpl->quality_assessor.quality_weights.size();
            file.write(reinterpret_cast<const char*>(&weights_size), sizeof(weights_size));
            file.write(reinterpret_cast<const char*>(pimpl->quality_assessor.quality_weights.data()),
                      weights_size * sizeof(double));

            file.write(reinterpret_cast<const char*>(&pimpl->quality_assessor.baseline_quality),
                      sizeof(pimpl->quality_assessor.baseline_quality));
            file.write(reinterpret_cast<const char*>(&pimpl->quality_assessor.trained),
                      sizeof(pimpl->quality_assessor.trained));
        }
    }

    LOG_INFO("Computer vision models saved to " + directory);
}

void ComputerVisionAnalyzer::load_models(const std::string& directory) {
    std::string defect_path = directory + "/defect_detector.dat";
    std::string quality_path = directory + "/quality_assessor.dat";

    // Load defect detector
    {
        std::ifstream file(defect_path, std::ios::binary);
        if (file) {
            size_t weights_size;
            file.read(reinterpret_cast<char*>(&weights_size), sizeof(weights_size));
            pimpl->defect_detector.weights.resize(weights_size);
            file.read(reinterpret_cast<char*>(pimpl->defect_detector.weights.data()),
                     weights_size * sizeof(double));
            file.read(reinterpret_cast<char*>(&pimpl->defect_detector.confidence_threshold),
                     sizeof(pimpl->defect_detector.confidence_threshold));
            file.read(reinterpret_cast<char*>(&pimpl->defect_detector.trained),
                     sizeof(pimpl->defect_detector.trained));
        }
    }

    // Load quality assessor
    {
        std::ifstream file(quality_path, std::ios::binary);
        if (file) {
            size_t num_kernels;
            file.read(reinterpret_cast<char*>(&num_kernels), sizeof(num_kernels));
            pimpl->quality_assessor.convolution_kernels.resize(num_kernels);
            for (auto& kernel : pimpl->quality_assessor.convolution_kernels) {
                size_t kernel_size;
                file.read(reinterpret_cast<char*>(&kernel_size), sizeof(kernel_size));
                kernel.resize(kernel_size);
                file.read(reinterpret_cast<char*>(kernel.data()), kernel_size * sizeof(double));
            }

            size_t weights_size;
            file.read(reinterpret_cast<char*>(&weights_size), sizeof(weights_size));
            pimpl->quality_assessor.quality_weights.resize(weights_size);
            file.read(reinterpret_cast<char*>(pimpl->quality_assessor.quality_weights.data()),
                     weights_size * sizeof(double));

            file.read(reinterpret_cast<char*>(&pimpl->quality_assessor.baseline_quality),
                     sizeof(pimpl->quality_assessor.baseline_quality));
            file.read(reinterpret_cast<char*>(&pimpl->quality_assessor.trained),
                     sizeof(pimpl->quality_assessor.trained));
        }
    }

    LOG_INFO("Computer vision models loaded from " + directory);
}

// =============================================================================
// Time Series Analyzer Implementation
// =============================================================================

struct TimeSeriesAnalyzer::Impl {
    std::vector<PerformanceMetrics> historical_data;
    std::vector<double> temperature_model;
    std::vector<double> vibration_model;
    std::vector<double> power_model;
    bool models_trained = false;

    struct ARIMAModel {
        double ar_coef = 0.8;      // Autoregressive coefficient
        double ma_coef = 0.2;      // Moving average coefficient
        double intercept = 0.0;
        double residual_variance = 1.0;
    };

    ARIMAModel temp_arima, vib_arima, power_arima;

    std::vector<double> difference_series(const std::vector<double>& series) {
        std::vector<double> diff;
        for (size_t i = 1; i < series.size(); ++i) {
            diff.push_back(series[i] - series[i-1]);
        }
        return diff;
    }

    double arima_forecast(const std::vector<double>& series, const ARIMAModel& model, int steps_ahead) {
        if (series.empty()) return model.intercept;

        double forecast = model.intercept;

        // Autoregressive component
        for (int i = 0; i < std::min(steps_ahead, static_cast<int>(series.size())); ++i) {
            forecast += model.ar_coef * (series[series.size() - 1 - i] - model.intercept);
        }

        return forecast;
    }

    double detect_anomaly_score(const std::vector<double>& recent_values,
                               const std::vector<double>& history,
                               const ARIMAModel& model) {
        if (recent_values.empty() || history.size() < 10) return 0.0;

        double mean = std::accumulate(history.begin(), history.end(), 0.0) / history.size();
        double variance = 0.0;
        for (double val : history) {
            variance += (val - mean) * (val - mean);
        }
        variance /= history.size();
        double std_dev = std::sqrt(variance);

        // Z-score based anomaly detection
        double recent_mean = std::accumulate(recent_values.begin(), recent_values.end(), 0.0) / recent_values.size();
        double z_score = std::abs(recent_mean - mean) / (std_dev + 1e-10);

        return std::min(1.0, z_score / 3.0); // Normalize to 0-1
    }

    void train_arima_model(const std::vector<double>& series, ARIMAModel& model) {
        if (series.size() < 20) return;

        // Simplified ARIMA parameter estimation
        // In practice, this would use maximum likelihood estimation

        double mean = std::accumulate(series.begin(), series.end(), 0.0) / series.size();
        model.intercept = mean;

        // Estimate AR coefficient using autocorrelation
        double autocovariance = 0.0;
        double variance = 0.0;

        for (size_t i = 1; i < series.size(); ++i) {
            autocovariance += (series[i] - mean) * (series[i-1] - mean);
            variance += (series[i] - mean) * (series[i] - mean);
        }

        if (variance > 1e-10) {
            model.ar_coef = autocovariance / variance;
            model.ar_coef = std::max(-0.99, std::min(0.99, model.ar_coef));
        }

        // Set MA coefficient as complementary
        model.ma_coef = 1.0 - std::abs(model.ar_coef);

        // Estimate residual variance
        std::vector<double> residuals;
        for (size_t i = 1; i < series.size(); ++i) {
            double predicted = model.intercept + model.ar_coef * (series[i-1] - model.intercept);
            residuals.push_back(series[i] - predicted);
        }

        double residual_variance = 0.0;
        for (double r : residuals) {
            residual_variance += r * r;
        }
        model.residual_variance = residual_variance / residuals.size();
    }
};

TimeSeriesAnalyzer::TimeSeriesAnalyzer() : pimpl(std::make_unique<Impl>()) {}

TimeSeriesAnalyzer::~TimeSeriesAnalyzer() = default;

void TimeSeriesAnalyzer::add_performance_data(const PerformanceMetrics& metrics) {
    pimpl->historical_data.push_back(metrics);

    // Keep only recent data (last 1000 entries)
    if (pimpl->historical_data.size() > 1000) {
        pimpl->historical_data.erase(pimpl->historical_data.begin());
    }

    // Retrain models periodically
    if (pimpl->historical_data.size() % 100 == 0) {
        train_anomaly_detector(pimpl->historical_data);
    }
}

TimeSeriesAnalyzer::AnomalyDetectionResult TimeSeriesAnalyzer::detect_anomalies() {
    AnomalyDetectionResult result;

    if (pimpl->historical_data.empty() || !pimpl->models_trained) {
        return result;
    }

    const auto& recent_data = pimpl->historical_data.back();

    // Check each metric for anomalies
    std::vector<double> anomaly_scores;

    if (!recent_data.temperature_readings.empty()) {
        std::vector<double> temp_history;
        for (const auto& metrics : pimpl->historical_data) {
            if (!metrics.temperature_readings.empty()) {
                temp_history.push_back(metrics.temperature_readings.back());
            }
        }
        double temp_score = pimpl->detect_anomaly_score(recent_data.temperature_readings,
                                                       temp_history, pimpl->temp_arima);
        anomaly_scores.push_back(temp_score);
    }

    if (!recent_data.vibration_levels.empty()) {
        std::vector<double> vib_history;
        for (const auto& metrics : pimpl->historical_data) {
            if (!metrics.vibration_levels.empty()) {
                vib_history.push_back(metrics.vibration_levels.back());
            }
        }
        double vib_score = pimpl->detect_anomaly_score(recent_data.vibration_levels,
                                                      vib_history, pimpl->vib_arima);
        anomaly_scores.push_back(vib_score);
    }

    if (!recent_data.power_consumption.empty()) {
        std::vector<double> power_history;
        for (const auto& metrics : pimpl->historical_data) {
            if (!metrics.power_consumption.empty()) {
                power_history.push_back(metrics.power_consumption.back());
            }
        }
        double power_score = pimpl->detect_anomaly_score(recent_data.power_consumption,
                                                        power_history, pimpl->power_arima);
        anomaly_scores.push_back(power_score);
    }

    // Calculate overall anomaly score
    if (!anomaly_scores.empty()) {
        result.anomaly_score = std::accumulate(anomaly_scores.begin(), anomaly_scores.end(), 0.0) / anomaly_scores.size();
    }

    result.anomaly_detected = result.anomaly_score > 0.7;
    result.detection_time = std::chrono::system_clock::now();
    result.severity_score = result.anomaly_score;

    if (result.anomaly_detected) {
        result.anomaly_type = "Performance anomaly detected";
        result.possible_causes = {"Temperature fluctuation", "Mechanical vibration", "Power instability"};
    }

    return result;
}

std::vector<TimeSeriesAnalyzer::AnomalyDetectionResult> TimeSeriesAnalyzer::detect_anomalies_in_window(
    const std::chrono::system_clock::time_point& start,
    const std::chrono::system_clock::time_point& end) {

    std::vector<AnomalyDetectionResult> results;

    for (const auto& metrics : pimpl->historical_data) {
        if (!metrics.timestamps.empty()) {
            auto timestamp = metrics.timestamps.back();
            if (timestamp >= start && timestamp <= end) {
                // Create temporary historical data up to this point
                auto temp_historical = pimpl->historical_data;
                auto it = std::find_if(temp_historical.begin(), temp_historical.end(),
                    [&timestamp](const PerformanceMetrics& m) {
                        return !m.timestamps.empty() && m.timestamps.back() >= timestamp;
                    });
                if (it != temp_historical.end()) {
                    temp_historical.erase(it, temp_historical.end());
                }

                // Swap temporarily for analysis
                std::swap(pimpl->historical_data, temp_historical);
                auto result = detect_anomalies();
                std::swap(pimpl->historical_data, temp_historical);

                if (result.anomaly_detected) {
                    results.push_back(result);
                }
            }
        }
    }

    return results;
}

double TimeSeriesAnalyzer::predict_print_time_remaining(const PerformanceMetrics& current_metrics) {
    if (!pimpl->models_trained || current_metrics.layer_times.empty()) {
        return 0.0;
    }

    // Simple linear regression based on layer times
    double avg_layer_time = std::accumulate(current_metrics.layer_times.begin(),
                                           current_metrics.layer_times.end(), 0.0) /
                            current_metrics.layer_times.size();

    // Estimate remaining layers based on historical patterns
    double estimated_layers_remaining = 50.0; // Default fallback
    if (!pimpl->historical_data.empty()) {
        const auto& last_metrics = pimpl->historical_data.back();
        if (!last_metrics.layer_times.empty()) {
            // Assume similar print complexity
            estimated_layers_remaining = 100.0 - current_metrics.layer_times.size();
        }
    }

    return avg_layer_time * estimated_layers_remaining / 3600.0; // Convert to hours
}

double TimeSeriesAnalyzer::predict_material_usage(const PerformanceMetrics& current_metrics) {
    if (!pimpl->models_trained || current_metrics.material_flow_rates.empty()) {
        return 0.0;
    }

    // Predict based on current flow rate and historical usage patterns
    double avg_flow_rate = std::accumulate(current_metrics.material_flow_rates.begin(),
                                          current_metrics.material_flow_rates.end(), 0.0) /
                          current_metrics.material_flow_rates.size();

    // Estimate remaining print time and calculate material usage
    double remaining_time = predict_print_time_remaining(current_metrics);
    double density = 1.24; // g/cm³ for PLA (default)
    double nozzle_area = 3.14159 * 0.2 * 0.2; // mm² for 0.4mm nozzle

    return avg_flow_rate * nozzle_area * density * remaining_time * 3600.0 / 1000.0; // grams
}

double TimeSeriesAnalyzer::predict_failure_probability(const PerformanceMetrics& current_metrics) {
    if (!pimpl->models_trained) {
        return 0.1; // Default low probability
    }

    // Check multiple risk factors
    double risk_score = 0.0;

    // Temperature stability
    if (!current_metrics.temperature_readings.empty()) {
        double temp_variance = 0.0;
        double temp_mean = std::accumulate(current_metrics.temperature_readings.begin(),
                                          current_metrics.temperature_readings.end(), 0.0) /
                              current_metrics.temperature_readings.size();
        for (double temp : current_metrics.temperature_readings) {
            temp_variance += (temp - temp_mean) * (temp - temp_mean);
        }
        temp_variance /= current_metrics.temperature_readings.size();
        risk_score += std::min(0.3, temp_variance / 100.0); // Max 0.3 for temperature
    }

    // Vibration levels
    if (!current_metrics.vibration_levels.empty()) {
        double max_vibration = *std::max_element(current_metrics.vibration_levels.begin(),
                                               current_metrics.vibration_levels.end());
        risk_score += std::min(0.3, max_vibration / 10.0); // Max 0.3 for vibration
    }

    // Power consumption stability
    if (!current_metrics.power_consumption.empty()) {
        double power_variance = 0.0;
        double power_mean = std::accumulate(current_metrics.power_consumption.begin(),
                                           current_metrics.power_consumption.end(), 0.0) /
                               current_metrics.power_consumption.size();
        for (double power : current_metrics.power_consumption) {
            power_variance += (power - power_mean) * (power - power_mean);
        }
        power_variance /= current_metrics.power_consumption.size();
        risk_score += std::min(0.4, power_variance / 50.0); // Max 0.4 for power
    }

    return std::min(1.0, risk_score);
}

std::vector<std::string> TimeSeriesAnalyzer::identify_performance_patterns() {
    std::vector<std::string> patterns;

    if (pimpl->historical_data.size() < 10) {
        patterns.push_back("Insufficient data for pattern analysis");
        return patterns;
    }

    // Analyze temperature patterns
    std::vector<double> temp_trends;
    for (const auto& metrics : pimpl->historical_data) {
        if (!metrics.temperature_readings.empty()) {
            double avg_temp = std::accumulate(metrics.temperature_readings.begin(),
                                             metrics.temperature_readings.end(), 0.0) /
                              metrics.temperature_readings.size();
            temp_trends.push_back(avg_temp);
        }
    }

    if (temp_trends.size() >= 10) {
        double first_half = std::accumulate(temp_trends.begin(), temp_trends.begin() + temp_trends.size()/2, 0.0) / (temp_trends.size()/2);
        double second_half = std::accumulate(temp_trends.begin() + temp_trends.size()/2, temp_trends.end(), 0.0) / (temp_trends.size() - temp_trends.size()/2);

        if (second_half > first_half * 1.1) {
            patterns.push_back("Temperature trending upward");
        } else if (second_half < first_half * 0.9) {
            patterns.push_back("Temperature trending downward");
        } else {
            patterns.push_back("Temperature stable");
        }
    }

    // Analyze print speed patterns
    std::vector<double> speed_patterns;
    for (const auto& metrics : pimpl->historical_data) {
        if (!metrics.print_speeds.empty()) {
            double avg_speed = std::accumulate(metrics.print_speeds.begin(),
                                               metrics.print_speeds.end(), 0.0) /
                                metrics.print_speeds.size();
            speed_patterns.push_back(avg_speed);
        }
    }

    if (!speed_patterns.empty()) {
        double speed_variance = 0.0;
        double speed_mean = std::accumulate(speed_patterns.begin(), speed_patterns.end(), 0.0) / speed_patterns.size();
        for (double speed : speed_patterns) {
            speed_variance += (speed - speed_mean) * (speed - speed_mean);
        }
        speed_variance /= speed_patterns.size();

        if (speed_variance > speed_mean * speed_mean * 0.1) {
            patterns.push_back("High print speed variability");
        } else {
            patterns.push_back("Consistent print speeds");
        }
    }

    return patterns;
}

std::vector<std::string> TimeSeriesAnalyzer::recommend_parameter_adjustments() {
    std::vector<std::string> recommendations;
    auto patterns = identify_performance_patterns();

    for (const auto& pattern : patterns) {
        if (pattern.find("Temperature trending upward") != std::string::npos) {
            recommendations.push_back("Consider reducing nozzle temperature by 5-10°C");
        } else if (pattern.find("Temperature trending downward") != std::string::npos) {
            recommendations.push_back("Consider increasing nozzle temperature by 5-10°C");
        } else if (pattern.find("High print speed variability") != std::string::npos) {
            recommendations.push_back("Reduce print speed variation for better quality");
        }
    }

    // Check recent anomalies
    if (!pimpl->historical_data.empty()) {
        auto recent_anomaly = detect_anomalies();
        if (recent_anomaly.anomaly_detected) {
            if (recent_anomaly.anomaly_score > 0.8) {
                recommendations.push_back("Stop print and check hardware immediately");
            } else {
                recommendations.push_back("Monitor print closely, consider reducing speed");
            }
        }
    }

    if (recommendations.empty()) {
        recommendations.push_back("Current parameters appear optimal");
    }

    return recommendations;
}

void TimeSeriesAnalyzer::train_anomaly_detector(const std::vector<PerformanceMetrics>& training_data) {
    if (training_data.size() < 20) {
        LOG_WARNING("Insufficient training data for anomaly detector");
        return;
    }

    LOG_INFO("Training anomaly detector with " + std::to_string(training_data.size()) + " samples");

    // Extract time series for each metric
    std::vector<double> temp_series, vib_series, power_series;

    for (const auto& metrics : training_data) {
        if (!metrics.temperature_readings.empty()) {
            temp_series.push_back(metrics.temperature_readings.back());
        }
        if (!metrics.vibration_levels.empty()) {
            vib_series.push_back(metrics.vibration_levels.back());
        }
        if (!metrics.power_consumption.empty()) {
            power_series.push_back(metrics.power_consumption.back());
        }
    }

    // Train ARIMA models
    if (temp_series.size() >= 20) {
        pimpl->train_arima_model(temp_series, pimpl->temp_arima);
    }
    if (vib_series.size() >= 20) {
        pimpl->train_arima_model(vib_series, pimpl->vib_arima);
    }
    if (power_series.size() >= 20) {
        pimpl->train_arima_model(power_series, pimpl->power_arima);
    }

    pimpl->models_trained = true;
    LOG_INFO("Anomaly detector training completed");
}

void TimeSeriesAnalyzer::save_model(const std::string& filepath) {
    std::ofstream file(filepath, std::ios::binary);
    if (!file) {
        LOG_ERROR("Cannot save time series model to " + filepath);
        return;
    }

    // Save ARIMA model parameters
    file.write(reinterpret_cast<const char*>(&pimpl->temp_arima), sizeof(pimpl->temp_arima));
    file.write(reinterpret_cast<const char*>(&pimpl->vib_arima), sizeof(pimpl->vib_arima));
    file.write(reinterpret_cast<const char*>(&pimpl->power_arima), sizeof(pimpl->power_arima));
    file.write(reinterpret_cast<const char*>(&pimpl->models_trained), sizeof(pimpl->models_trained));

    LOG_INFO("Time series model saved to " + filepath);
}

void TimeSeriesAnalyzer::load_model(const std::string& filepath) {
    std::ifstream file(filepath, std::ios::binary);
    if (!file) {
        LOG_ERROR("Cannot load time series model from " + filepath);
        return;
    }

    // Load ARIMA model parameters
    file.read(reinterpret_cast<char*>(&pimpl->temp_arima), sizeof(pimpl->temp_arima));
    file.read(reinterpret_cast<char*>(&pimpl->vib_arima), sizeof(pimpl->vib_arima));
    file.read(reinterpret_cast<char*>(&pimpl->power_arima), sizeof(pimpl->power_arima));
    file.read(reinterpret_cast<char*>(&pimpl->models_trained), sizeof(pimpl->models_trained));

    LOG_INFO("Time series model loaded from " + filepath);
}

} // namespace ml
} // namespace turbo_snail