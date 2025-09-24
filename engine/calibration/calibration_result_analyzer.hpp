/**
 * @file calibration_result_analyzer.hpp
 * @brief Comprehensive calibration result analysis and optimization system
 *
 * Provides advanced algorithms for analyzing calibration results, generating recommendations,
 * and providing quality assessments for TurboSnail calibration workflows.
 */

#pragma once

#include "enhanced_calibration_system.hpp"
#include <vector>
#include <string>
#include <map>
#include <chrono>

namespace turbo_snail {
namespace calibration {

/**
 * @brief Analyzer configuration
 */
struct AnalyzerConfig {
    bool enable_trend_analysis = true;                    // Enable trend analysis
    bool enable_prediction = true;                        // Enable prediction algorithms
    double quality_threshold = 0.8;                       // Minimum acceptable quality
    double confidence_threshold = 0.7;                    // Minimum acceptable confidence
    int historical_data_points = 10;                      // Number of historical points to consider
    bool enable_ml_optimization = false;                  // Enable ML-based optimization
    bool enable_detailed_statistics = true;               // Enable detailed statistical analysis

    AnalyzerConfig() = default;
};

/**
 * @brief Comprehensive calibration result analyzer
 *
 * This class provides advanced analysis capabilities for calibration results including:
 * - Quality assessment and scoring
 * - Statistical analysis of measurements
 * - Trend analysis and prediction
 * - Reliability assessment
 * - Parameter conflict detection
 * - Comprehensive reporting
 */
class CalibrationResultAnalyzer {
public:
    CalibrationResultAnalyzer();

    // Quality assessment
    double calculate_overall_quality_score(const MultiMaterialCalibrationResult& result) const;
    std::vector<std::string> generate_recommendations(const CalibrationOptimizationResult& result) const;
    std::vector<std::string> identify_calibration_issues(const MultiMaterialCalibrationResult& result) const;

    // Statistical analysis
    std::map<std::string, double> calculate_parameter_statistics(
        const std::vector<CalibrationMeasurement>& measurements) const;

    double calculate_measurement_consistency(const std::vector<CalibrationMeasurement>& measurements) const;
    double calculate_calibration_reliability(const MultiMaterialCalibrationResult& result) const;

    // Trend analysis and prediction
    std::map<std::string, double> analyze_calibration_trends(
        const std::vector<MultiMaterialCalibrationResult>& history) const;

    std::chrono::system_clock::time_point predict_next_calibration(
        const std::vector<MultiMaterialCalibrationResult>& history) const;

    double predict_calibration_degradation(const std::vector<MultiMaterialCalibrationResult>& history) const;

    // Comparative analysis
    std::map<std::string, double> compare_calibrations(
        const MultiMaterialCalibrationResult& before,
        const MultiMaterialCalibrationResult& after) const;

    double calculate_improvement_percentage(
        const CalibrationOptimizationResult& before,
        const CalibrationOptimizationResult& after) const;

    // Reporting
    std::string generate_detailed_report(const MultiMaterialCalibrationResult& result) const;
    std::string generate_summary_report(const std::vector<MultiMaterialCalibrationResult>& results) const;

    // Configuration
    void set_configuration(const AnalyzerConfig& config);

private:
    // Helper methods
    std::string get_calibration_type_name(EnhancedCalibrationType type) const;
    bool is_parameter_value_reasonable(EnhancedCalibrationType cal_type, const std::string& param, double value) const;
    std::vector<std::string> detect_parameter_conflicts(
        const std::map<EnhancedCalibrationType, CalibrationOptimizationResult>& results) const;

    // Statistical utilities
    double calculate_data_consistency(const std::vector<double>& values) const;
    double calculate_linear_trend(const std::vector<double>& values) const;
    double calculate_stability_score(const std::vector<double>& values) const;

    // Formatting utilities
    std::string format_timestamp(const std::chrono::system_clock::time_point& time_point) const;
    std::string get_reliability_assessment(double reliability) const;
    std::string get_trend_description(double trend) const;

    // Member variables
    AnalyzerConfig default_config_;
};

} // namespace calibration
} // namespace turbo_snail