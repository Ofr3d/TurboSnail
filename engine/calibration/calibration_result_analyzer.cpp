/**
 * @file calibration_result_analyzer.cpp
 * @brief Comprehensive calibration result analysis and optimization system
 *
 * Implements advanced algorithms for analyzing calibration results, generating recommendations,
 * and providing quality assessments for TurboSnail calibration workflows.
 */

#include "calibration_result_analyzer.hpp"
#include <cmath>
#include <algorithm>
#include <numeric>
#include <sstream>
#include <iomanip>
#include <random>
#include <chrono>

namespace turbo_snail {
namespace calibration {

CalibrationResultAnalyzer::CalibrationResultAnalyzer() {
    // Initialize analyzer configuration
    default_config_.enable_trend_analysis = true;
    default_config_.enable_prediction = true;
    default_config_.quality_threshold = 0.8;
    default_config_.confidence_threshold = 0.7;
    default_config_.historical_data_points = 10;
    default_config_.enable_ml_optimization = false;  // Disabled for now, can be enabled later
}

double CalibrationResultAnalyzer::calculate_overall_quality_score(
    const MultiMaterialCalibrationResult& result) const {

    if (result.calibration_results.empty()) {
        return 0.0;
    }

    // Calculate weighted quality score based on calibration types
    std::map<EnhancedCalibrationType, double> weights = {
        {EnhancedCalibrationType::FLOW_CALIBRATION, 0.25},
        {EnhancedCalibrationType::TEMPERATURE_CALIBRATION, 0.25},
        {EnhancedCalibrationType::PRESSURE_ADVANCE, 0.20},
        {EnhancedCalibrationType::RETRACTION_CALIBRATION, 0.15},
        {EnhancedCalibrationType::BED_LEVELING, 0.15}
    };

    double total_weight = 0.0;
    double weighted_quality = 0.0;

    for (const auto& [cal_type, opt_result] : result.calibration_results) {
        auto weight_it = weights.find(cal_type);
        if (weight_it != weights.end()) {
            double weight = weight_it->second;
            weighted_quality += opt_result.quality_score * weight;
            total_weight += weight;
        }
    }

    // If no weighted calibrations found, use simple average
    if (total_weight == 0.0) {
        double sum_quality = 0.0;
        for (const auto& [cal_type, opt_result] : result.calibration_results) {
            sum_quality += opt_result.quality_score;
        }
        return result.calibration_results.empty() ? 0.0 : sum_quality / result.calibration_results.size();
    }

    return weighted_quality / total_weight;
}

std::vector<std::string> CalibrationResultAnalyzer::generate_recommendations(
    const CalibrationOptimizationResult& result) const {

    std::vector<std::string> recommendations;

    // Quality-based recommendations
    if (result.quality_score < 0.6) {
        recommendations.push_back("⚠️  Low calibration quality detected - Consider re-running calibration");
        recommendations.push_back("   Check printer maintenance and environmental conditions");
    } else if (result.quality_score < 0.8) {
        recommendations.push_back("⚡ Moderate calibration quality - Room for improvement");
    } else if (result.quality_score >= 0.9) {
        recommendations.push_back("✅ Excellent calibration quality achieved");
    }

    // Confidence-based recommendations
    if (result.confidence_score < 0.6) {
        recommendations.push_back("🔍 Low confidence in results - Verify measurement conditions");
        recommendations.push_back("   Ensure stable temperature and consistent filament");
    }

    // Improvement-based recommendations
    if (result.improvement_percentage > 15) {
        recommendations.push_back("🚀 Significant improvement achieved - Calibration was needed");
    } else if (result.improvement_percentage < 3) {
        recommendations.push_back("📊 Minimal improvement - Original settings were reasonable");
    }

    // Convergence-based recommendations
    if (!result.has_converged) {
        recommendations.push_back("⚙️  Optimization did not converge - Consider more iterations");
    }

    // Calibration type-specific recommendations
    switch (result.calibration_type) {
        case EnhancedCalibrationType::FLOW_CALIBRATION:
            recommendations.push_back("🎯 Flow calibration complete - Check extruder tension if quality is low");
            break;
        case EnhancedCalibrationType::TEMPERATURE_CALIBRATION:
            recommendations.push_back("🌡️  Temperature calibration complete - Monitor bed adhesion");
            break;
        case EnhancedCalibrationType::PRESSURE_ADVANCE:
            recommendations.push_back("💨 Pressure advance calibration complete - Test corner quality");
            break;
        case EnhancedCalibrationType::BED_LEVELING:
            recommendations.push_back("📐 Bed leveling complete - Verify first layer adhesion");
            break;
        default:
            recommendations.push_back("🔧 Calibration complete - Validate with test print");
            break;
    }

    return recommendations;
}

std::vector<std::string> CalibrationResultAnalyzer::identify_calibration_issues(
    const MultiMaterialCalibrationResult& result) const {

    std::vector<std::string> issues;

    // Check overall quality
    if (result.overall_quality_score < default_config_.quality_threshold) {
        issues.push_back("Overall calibration quality below threshold");
    }

    // Check individual calibration results
    for (const auto& [cal_type, opt_result] : result.calibration_results) {
        if (opt_result.quality_score < default_config_.quality_threshold) {
            std::string issue = get_calibration_type_name(cal_type) + " calibration quality low";
            issues.push_back(issue);
        }

        if (opt_result.confidence_score < default_config_.confidence_threshold) {
            std::string issue = get_calibration_type_name(cal_type) + " calibration confidence low";
            issues.push_back(issue);
        }

        if (!opt_result.is_valid) {
            std::string issue = get_calibration_type_name(cal_type) + " calibration validation failed";
            issues.push_back(issue);
        }

        // Check for extreme parameter values
        for (const auto& [param, value] : opt_result.optimized_parameters) {
            if (!is_parameter_value_reasonable(cal_type, param, value)) {
                std::string issue = get_calibration_type_name(cal_type) + " parameter '" + param +
                                  "' has unusual value: " + std::to_string(value);
                issues.push_back(issue);
            }
        }
    }

    // Check for parameter conflicts between different calibrations
    auto conflicts = detect_parameter_conflicts(result.calibration_results);
    issues.insert(issues.end(), conflicts.begin(), conflicts.end());

    return issues;
}

std::map<std::string, double> CalibrationResultAnalyzer::calculate_parameter_statistics(
    const std::vector<CalibrationMeasurement>& measurements) const {

    std::map<std::string, double> stats;

    if (measurements.empty()) {
        return stats;
    }

    // Extract all measurement values
    std::vector<double> values;
    for (const auto& measurement : measurements) {
        values.push_back(measurement.measured_value);
    }

    // Calculate basic statistics
    if (!values.empty()) {
        double sum = std::accumulate(values.begin(), values.end(), 0.0);
        double mean = sum / values.size();

        double sum_squared_diff = 0.0;
        for (double value : values) {
            sum_squared_diff += (value - mean) * (value - mean);
        }
        double variance = sum_squared_diff / values.size();
        double std_dev = std::sqrt(variance);

        stats["count"] = static_cast<double>(values.size());
        stats["mean"] = mean;
        stats["min"] = *std::min_element(values.begin(), values.end());
        stats["max"] = *std::max_element(values.begin(), values.end());
        stats["std_dev"] = std_dev;
        stats["variance"] = variance;

        // Calculate additional statistics
        if (values.size() > 1) {
            std::vector<double> sorted_values = values;
            std::sort(sorted_values.begin(), sorted_values.end());

            size_t mid = sorted_values.size() / 2;
            if (sorted_values.size() % 2 == 1) {
                stats["median"] = sorted_values[mid];
            } else {
                stats["median"] = (sorted_values[mid - 1] + sorted_values[mid]) / 2.0;
            }

            // Calculate percentiles
            stats["p25"] = sorted_values[sorted_values.size() / 4];
            stats["p75"] = sorted_values[3 * sorted_values.size() / 4];
        }
    }

    return stats;
}

double CalibrationResultAnalyzer::calculate_measurement_consistency(
    const std::vector<CalibrationMeasurement>& measurements) const {

    if (measurements.size() < 2) {
        return 1.0;  // Perfect consistency with insufficient data
    }

    // Calculate coefficient of variation (CV)
    std::vector<double> values;
    for (const auto& measurement : measurements) {
        values.push_back(measurement.measured_value);
    }

    double mean = std::accumulate(values.begin(), values.end(), 0.0) / values.size();
    if (std::abs(mean) < 1e-10) {
        return 0.0;
    }

    double sum_squared_diff = 0.0;
    for (double value : values) {
        sum_squared_diff += (value - mean) * (value - mean);
    }
    double std_dev = std::sqrt(sum_squared_diff / values.size());
    double cv = std_dev / std::abs(mean);

    // Convert CV to consistency score (lower CV = higher consistency)
    double consistency_score = std::exp(-cv * 5);  // Exponential decay with CV

    return std::clamp(consistency_score, 0.0, 1.0);
}

double CalibrationResultAnalyzer::calculate_calibration_reliability(
    const MultiMaterialCalibrationResult& result) const {

    if (result.calibration_results.empty()) {
        return 0.0;
    }

    // Calculate reliability based on multiple factors
    double quality_factor = result.overall_quality_score;

    // Confidence factor
    double confidence_sum = 0.0;
    for (const auto& [cal_type, opt_result] : result.calibration_results) {
        confidence_sum += opt_result.confidence_score;
    }
    double confidence_factor = confidence_sum / result.calibration_results.size();

    // Validation factor
    double valid_count = 0.0;
    for (const auto& [cal_type, opt_result] : result.calibration_results) {
        if (opt_result.is_valid) {
            valid_count++;
        }
    }
    double validation_factor = valid_count / result.calibration_results.size();

    // Convergence factor
    double converged_count = 0.0;
    for (const auto& [cal_type, opt_result] : result.calibration_results) {
        if (opt_result.has_converged) {
            converged_count++;
        }
    }
    double convergence_factor = converged_count / result.calibration_results.size();

    // Measurement consistency factor
    std::vector<double> all_measurements;
    for (const auto& [cal_type, opt_result] : result.calibration_results) {
        for (const auto& measurement : opt_result.measurements) {
            all_measurements.push_back(measurement.measured_value);
        }
    }
    double consistency_factor = 1.0;
    if (!all_measurements.empty()) {
        consistency_factor = calculate_data_consistency(all_measurements);
    }

    // Combine factors with weights
    double reliability = (quality_factor * 0.3 + confidence_factor * 0.25 +
                         validation_factor * 0.2 + convergence_factor * 0.15 +
                         consistency_factor * 0.1);

    return std::clamp(reliability, 0.0, 1.0);
}

std::map<std::string, double> CalibrationResultAnalyzer::analyze_calibration_trends(
    const std::vector<MultiMaterialCalibrationResult>& history) const {

    std::map<std::string, double> trends;

    if (history.size() < 2) {
        return trends;
    }

    // Analyze overall quality trends
    std::vector<double> quality_scores;
    for (const auto& result : history) {
        quality_scores.push_back(result.overall_quality_score);
    }

    trends["quality_trend"] = calculate_linear_trend(quality_scores);
    trends["quality_stability"] = calculate_stability_score(quality_scores);

    // Analyze individual calibration type trends
    std::map<EnhancedCalibrationType, std::vector<double>> type_scores;
    for (const auto& result : history) {
        for (const auto& [cal_type, opt_result] : result.calibration_results) {
            type_scores[cal_type].push_back(opt_result.quality_score);
        }
    }

    for (const auto& [cal_type, scores] : type_scores) {
        if (scores.size() >= 2) {
            std::string trend_key = get_calibration_type_name(cal_type) + "_trend";
            trends[trend_key] = calculate_linear_trend(scores);

            std::string stability_key = get_calibration_type_name(cal_type) + "_stability";
            trends[stability_key] = calculate_stability_score(scores);
        }
    }

    // Analyze time between calibrations
    std::vector<double> time_intervals;
    for (size_t i = 1; i < history.size(); ++i) {
        auto duration = history[i].start_time - history[i-1].start_time;
        double hours = std::chrono::duration_cast<std::chrono::hours>(duration).count();
        time_intervals.push_back(hours);
    }

    if (!time_intervals.empty()) {
        trends["avg_calibration_interval_hours"] =
            std::accumulate(time_intervals.begin(), time_intervals.end(), 0.0) / time_intervals.size();
        trends["calibration_frequency_trend"] = calculate_linear_trend(time_intervals);
    }

    return trends;
}

std::chrono::system_clock::time_point CalibrationResultAnalyzer::predict_next_calibration(
    const std::vector<MultiMaterialCalibrationResult>& history) const {

    if (history.empty()) {
        // Default prediction: 1 week from now
        return std::chrono::system_clock::now() + std::chrono::hours(24 * 7);
    }

    // Analyze historical calibration intervals
    std::vector<double> intervals_hours;
    for (size_t i = 1; i < history.size(); ++i) {
        auto duration = history[i].start_time - history[i-1].start_time;
        double hours = std::chrono::duration_cast<std::chrono::hours>(duration).count();
        intervals_hours.push_back(hours);
    }

    if (intervals_hours.empty()) {
        return std::chrono::system_clock::now() + std::chrono::hours(24 * 7);
    }

    // Calculate average interval and trend
    double avg_interval = std::accumulate(intervals_hours.begin(), intervals_hours.end(), 0.0) /
                          intervals_hours.size();

    double interval_trend = calculate_linear_trend(intervals_hours);

    // Predict next interval (considering trend)
    double predicted_interval = avg_interval + interval_trend;

    // Adjust based on latest quality
    double latest_quality = history.back().overall_quality_score;
    if (latest_quality < 0.7) {
        predicted_interval *= 0.7;  // Sooner calibration for poor quality
    } else if (latest_quality > 0.9) {
        predicted_interval *= 1.3;  // Later calibration for excellent quality
    }

    // Ensure reasonable bounds
    predicted_interval = std::clamp(predicted_interval, 24.0, 24.0 * 30);  // 1 day to 30 days

    return history.back().start_time + std::chrono::hours(static_cast<long>(predicted_interval));
}

double CalibrationResultAnalyzer::predict_calibration_degradation(
    const std::vector<MultiMaterialCalibrationResult>& history) const {

    if (history.size() < 3) {
        return 0.1;  // Default degradation rate
    }

    // Analyze quality degradation over time
    std::vector<double> quality_scores;
    std::vector<double> time_points;

    auto first_time = history.front().start_time;
    for (const auto& result : history) {
        quality_scores.push_back(result.overall_quality_score);
        auto duration = result.start_time - first_time;
        double days = std::chrono::duration_cast<std::chrono::hours>(duration).count() / 24.0;
        time_points.push_back(days);
    }

    // Fit linear model to quality trend
    double slope = calculate_linear_trend(quality_scores);

    // Convert slope to degradation rate (negative slope = degradation)
    double degradation_rate = std::abs(slope);

    // Normalize to degradation per week
    double avg_interval = (time_points.back() - time_points.front()) / (time_points.size() - 1);
    degradation_rate = degradation_rate * 7.0 / avg_interval;

    return std::clamp(degradation_rate, 0.0, 1.0);
}

std::map<std::string, double> CalibrationResultAnalyzer::compare_calibrations(
    const MultiMaterialCalibrationResult& before,
    const MultiMaterialCalibrationResult& after) const {

    std::map<std::string, double> comparison;

    // Overall quality comparison
    comparison["quality_improvement"] = after.overall_quality_score - before.overall_quality_score;
    comparison["quality_improvement_percent"] =
        (after.overall_quality_score - before.overall_quality_score) / before.overall_quality_score * 100.0;

    // Individual calibration type comparisons
    for (const auto& [cal_type, after_result] : after.calibration_results) {
        auto before_it = before.calibration_results.find(cal_type);
        if (before_it != before.calibration_results.end()) {
            const auto& before_result = before_it->second;

            std::string type_name = get_calibration_type_name(cal_type);
            comparison[type_name + "_quality_improvement"] =
                after_result.quality_score - before_result.quality_score;

            comparison[type_name + "_confidence_change"] =
                after_result.confidence_score - before_result.confidence_score;

            // Parameter changes
            for (const auto& [param, after_value] : after_result.optimized_parameters) {
                auto param_it = before_result.optimized_parameters.find(param);
                if (param_it != before_result.optimized_parameters.end()) {
                    double before_value = param_it->second;
                    std::string param_key = type_name + "_" + param + "_change";
                    comparison[param_key] = after_value - before_value;
                    comparison[param_key + "_percent"] =
                        (after_value - before_value) / std::abs(before_value) * 100.0;
                }
            }
        }
    }

    // Time comparison
    auto duration = after.end_time - after.start_time;
    comparison["calibration_duration_minutes"] =
        std::chrono::duration_cast<std::chrono::minutes>(duration).count();

    return comparison;
}

double CalibrationResultAnalyzer::calculate_improvement_percentage(
    const CalibrationOptimizationResult& before,
    const CalibrationOptimizationResult& after) const {

    if (before.quality_score < 1e-10) {
        return 0.0;  // Avoid division by zero
    }

    double improvement = (after.quality_score - before.quality_score) / before.quality_score * 100.0;
    return improvement;
}

std::string CalibrationResultAnalyzer::generate_detailed_report(
    const MultiMaterialCalibrationResult& result) const {

    std::stringstream report;
    report << "=== CALIBRATION DETAILED REPORT ===\n\n";
    report << "Session ID: " << result.calibration_session_id << "\n";
    report << "Start Time: " << format_timestamp(result.start_time) << "\n";
    report << "End Time: " << format_timestamp(result.end_time) << "\n";

    auto duration = result.end_time - result.start_time;
    report << "Duration: " << std::chrono::duration_cast<std::chrono::minutes>(duration).count() << " minutes\n\n";

    report << "=== OVERALL QUALITY ===\n";
    report << "Overall Quality Score: " << std::fixed << std::setprecision(2) << result.overall_quality_score << "\n";
    report << "Estimated Quality Improvement: " << result.estimated_quality_improvement << "%\n";
    report << "Estimated Time Savings: " << result.estimated_time_savings << "%\n";
    report << "Estimated Material Savings: " << result.estimated_material_savings << "%\n\n";

    report << "=== INDIVIDUAL CALIBRATIONS ===\n";
    for (const auto& [cal_type, opt_result] : result.calibration_results) {
        report << "\n" << get_calibration_type_name(cal_type) << ":\n";
        report << "  Quality Score: " << opt_result.quality_score << "\n";
        report << "  Confidence Score: " << opt_result.confidence_score << "\n";
        report << "  Improvement: " << opt_result.improvement_percentage << "%\n";
        report << "  Status: " << (opt_result.is_valid ? "VALID" : "INVALID") << "\n";

        report << "  Optimized Parameters:\n";
        for (const auto& [param, value] : opt_result.optimized_parameters) {
            report << "    " << param << ": " << std::fixed << std::setprecision(4) << value << "\n";
        }

        if (!opt_result.validation_errors.empty()) {
            report << "  Validation Errors:\n";
            for (const auto& error : opt_result.validation_errors) {
                report << "    - " << error << "\n";
            }
        }

        if (!opt_result.recommendations.empty()) {
            report << "  Recommendations:\n";
            for (const auto& rec : opt_result.recommendations) {
                report << "    - " << rec << "\n";
            }
        }
    }

    report << "\n=== GLOBAL RECOMMENDATIONS ===\n";
    for (const auto& rec : result.global_recommendations) {
        report << "- " << rec << "\n";
    }

    // Add analysis
    auto issues = identify_calibration_issues(result);
    if (!issues.empty()) {
        report << "\n=== IDENTIFIED ISSUES ===\n";
        for (const auto& issue : issues) {
            report << "- " << issue << "\n";
        }
    }

    double reliability = calculate_calibration_reliability(result);
    report << "\n=== CALIBRATION RELIABILITY ===\n";
    report << "Overall Reliability Score: " << std::fixed << std::setprecision(2) << reliability << "\n";
    report << "Reliability Assessment: " << get_reliability_assessment(reliability) << "\n";

    return report.str();
}

std::string CalibrationResultAnalyzer::generate_summary_report(
    const std::vector<MultiMaterialCalibrationResult>& results) const {

    std::stringstream report;
    report << "=== CALIBRATION SUMMARY REPORT ===\n\n";

    if (results.empty()) {
        report << "No calibration results available.\n";
        return report.str();
    }

    // Basic statistics
    double total_quality = 0.0;
    double total_reliability = 0.0;
    int total_calibrations = 0;

    for (const auto& result : results) {
        total_quality += result.overall_quality_score;
        total_reliability += calculate_calibration_reliability(result);
        total_calibrations += result.calibration_results.size();
    }

    double avg_quality = total_quality / results.size();
    double avg_reliability = total_reliability / results.size();

    report << "Total Calibration Sessions: " << results.size() << "\n";
    report << "Total Individual Calibrations: " << total_calibrations << "\n";
    report << "Average Quality Score: " << std::fixed << std::setprecision(2) << avg_quality << "\n";
    report << "Average Reliability Score: " << std::fixed << std::setprecision(2) << avg_reliability << "\n\n";

    // Trend analysis
    auto trends = analyze_calibration_trends(results);
    report << "=== QUALITY TRENDS ===\n";
    for (const auto& [key, value] : trends) {
        if (key.find("trend") != std::string::npos) {
            report << key << ": " << std::fixed << std::setprecision(4) << value;
            report << " (" << get_trend_description(value) << ")\n";
        }
    }

    // Best and worst sessions
    auto best_session = *std::max_element(results.begin(), results.end(),
        [](const auto& a, const auto& b) {
            return a.overall_quality_score < b.overall_quality_score;
        });

    auto worst_session = *std::min_element(results.begin(), results.end(),
        [](const auto& a, const auto& b) {
            return a.overall_quality_score < b.overall_quality_score;
        });

    report << "\n=== BEST CALIBRATION SESSION ===\n";
    report << "Session ID: " << best_session.calibration_session_id << "\n";
    report << "Quality Score: " << best_session.overall_quality_score << "\n";
    report << "Date: " << format_timestamp(best_session.start_time) << "\n";

    report << "\n=== WORST CALIBRATION SESSION ===\n";
    report << "Session ID: " << worst_session.calibration_session_id << "\n";
    report << "Quality Score: " << worst_session.overall_quality_score << "\n";
    report << "Date: " << format_timestamp(worst_session.start_time) << "\n";

    // Next calibration prediction
    auto next_calibration = predict_next_calibration(results);
    auto now = std::chrono::system_clock::now();
    auto days_until_next = std::chrono::duration_cast<std::chrono::hours>(next_calibration - now).count() / 24.0;

    report << "\n=== NEXT CALIBRATION PREDICTION ===\n";
    report << "Recommended Next Calibration: " << format_timestamp(next_calibration) << "\n";
    report << "Days Until Next: " << std::fixed << std::setprecision(1) << days_until_next << "\n";

    double degradation_rate = predict_calibration_degradation(results);
    report << "Estimated Degradation Rate: " << std::fixed << std::setprecision(3) << degradation_rate << " per week\n";

    return report.str();
}

// Private helper methods
std::string CalibrationResultAnalyzer::get_calibration_type_name(EnhancedCalibrationType type) const {
    switch (type) {
        case EnhancedCalibrationType::FLOW_CALIBRATION: return "Flow Rate";
        case EnhancedCalibrationType::PRESSURE_ADVANCE: return "Pressure Advance";
        case EnhancedCalibrationType::TEMPERATURE_CALIBRATION: return "Temperature";
        case EnhancedCalibrationType::BED_LEVELING: return "Bed Leveling";
        case EnhancedCalibrationType::VIBRATION_CALIBRATION: return "Vibration Compensation";
        case EnhancedCalibrationType::RETRACTION_CALIBRATION: return "Retraction";
        case EnhancedCalibrationType::TOOL_CHANGE_CALIBRATION: return "Tool Change";
        case EnhancedCalibrationType::MATERIAL_TRANSITION: return "Material Transition";
        case EnhancedCalibrationType::EXTRUDER_CALIBRATION: return "Extruder";
        case EnhancedCalibrationType::AXIS_ALIGNMENT: return "Axis Alignment";
        default: return "Unknown";
    }
}

bool CalibrationResultAnalyzer::is_parameter_value_reasonable(
    EnhancedCalibrationType cal_type, const std::string& param, double value) const {

    // Define reasonable ranges for different parameters
    std::map<std::pair<EnhancedCalibrationType, std::string>, std::pair<double, double>> reasonable_ranges = {
        {{EnhancedCalibrationType::FLOW_CALIBRATION, "flow_rate"}, {0.7, 1.3}},
        {{EnhancedCalibrationType::TEMPERATURE_CALIBRATION, "temperature"}, {150.0, 300.0}},
        {{EnhancedCalibrationType::PRESSURE_ADVANCE, "pressure_advance"}, {0.0, 0.3}},
        {{EnhancedCalibrationType::RETRACTION_CALIBRATION, "retraction_distance"}, {0.5, 10.0}},
        {{EnhancedCalibrationType::RETRACTION_CALIBRATION, "retraction_speed"}, {20.0, 100.0}}
    };

    auto key = std::make_pair(cal_type, param);
    auto it = reasonable_ranges.find(key);

    if (it != reasonable_ranges.end()) {
        auto [min_val, max_val] = it->second;
        return value >= min_val && value <= max_val;
    }

    return true;  // Unknown parameter, assume it's reasonable
}

std::vector<std::string> CalibrationResultAnalyzer::detect_parameter_conflicts(
    const std::map<EnhancedCalibrationType, CalibrationOptimizationResult>& results) const {

    std::vector<std::string> conflicts;

    // Check for temperature vs flow rate conflicts
    auto temp_it = results.find(EnhancedCalibrationType::TEMPERATURE_CALIBRATION);
    auto flow_it = results.find(EnhancedCalibrationType::FLOW_CALIBRATION);

    if (temp_it != results.end() && flow_it != results.end()) {
        double temp = temp_it->second.optimized_parameters["temperature"];
        double flow = flow_it->second.optimized_parameters["flow_rate"];

        // High temperature with low flow rate can cause issues
        if (temp > 240.0 && flow < 0.9) {
            conflicts.push_back("High temperature with low flow rate may cause over-extrusion");
        }

        // Low temperature with high flow rate can cause issues
        if (temp < 190.0 && flow > 1.1) {
            conflicts.push_back("Low temperature with high flow rate may cause under-extrusion");
        }
    }

    // Check for pressure advance vs retraction conflicts
    auto pressure_it = results.find(EnhancedCalibrationType::PRESSURE_ADVANCE);
    auto retraction_it = results.find(EnhancedCalibrationType::RETRACTION_CALIBRATION);

    if (pressure_it != results.end() && retraction_it != results.end()) {
        double pressure = pressure_it->second.optimized_parameters["pressure_advance"];
        double retraction_dist = retraction_it->second.optimized_parameters["retraction_distance"];

        // High pressure advance with high retraction can cause issues
        if (pressure > 0.1 && retraction_dist > 6.0) {
            conflicts.push_back("High pressure advance with high retraction may cause filament grinding");
        }
    }

    return conflicts;
}

double CalibrationResultAnalyzer::calculate_data_consistency(const std::vector<double>& values) const {
    if (values.size() < 2) {
        return 1.0;
    }

    double mean = std::accumulate(values.begin(), values.end(), 0.0) / values.size();
    if (std::abs(mean) < 1e-10) {
        return 0.0;
    }

    double sum_squared_diff = 0.0;
    for (double value : values) {
        sum_squared_diff += (value - mean) * (value - mean);
    }
    double std_dev = std::sqrt(sum_squared_diff / values.size());
    double cv = std_dev / std::abs(mean);

    return std::exp(-cv * 3);  // Exponential consistency score
}

double CalibrationResultAnalyzer::calculate_linear_trend(const std::vector<double>& values) const {
    if (values.size() < 2) {
        return 0.0;
    }

    // Simple linear regression to find trend
    double n = static_cast<double>(values.size());
    double sum_x = n * (n - 1) / 2;  // Sum of 0, 1, 2, ..., n-1
    double sum_y = std::accumulate(values.begin(), values.end(), 0.0);
    double sum_xy = 0.0;
    double sum_xx = 0.0;

    for (size_t i = 0; i < values.size(); ++i) {
        sum_xy += static_cast<double>(i) * values[i];
        sum_xx += static_cast<double>(i) * static_cast<double>(i);
    }

    double denominator = n * sum_xx - sum_x * sum_x;
    if (std::abs(denominator) < 1e-10) {
        return 0.0;
    }

    double slope = (n * sum_xy - sum_x * sum_y) / denominator;
    return slope;
}

double CalibrationResultAnalyzer::calculate_stability_score(const std::vector<double>& values) const {
    if (values.size() < 3) {
        return 1.0;
    }

    // Calculate stability as inverse of volatility
    std::vector<double> differences;
    for (size_t i = 1; i < values.size(); ++i) {
        differences.push_back(std::abs(values[i] - values[i-1]));
    }

    double avg_diff = std::accumulate(differences.begin(), differences.end(), 0.0) / differences.size();
    double max_diff = *std::max_element(differences.begin(), differences.end());

    // Stability decreases with larger differences
    double stability = std::exp(-(avg_diff * 2 + max_diff * 3));
    return std::clamp(stability, 0.0, 1.0);
}

std::string CalibrationResultAnalyzer::format_timestamp(
    const std::chrono::system_clock::time_point& time_point) const {

    auto time_t = std::chrono::system_clock::to_time_t(time_point);
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
    return ss.str();
}

std::string CalibrationResultAnalyzer::get_reliability_assessment(double reliability) const {
    if (reliability >= 0.9) return "Excellent";
    if (reliability >= 0.8) return "Very Good";
    if (reliability >= 0.7) return "Good";
    if (reliability >= 0.6) return "Fair";
    if (reliability >= 0.5) return "Poor";
    return "Very Poor";
}

std::string CalibrationResultAnalyzer::get_trend_description(double trend) const {
    if (trend > 0.01) return "Improving";
    if (trend < -0.01) return "Declining";
    return "Stable";
}

void CalibrationResultAnalyzer::set_configuration(const AnalyzerConfig& config) {
    default_config_ = config;
}

} // namespace calibration
} // namespace turbo_snail