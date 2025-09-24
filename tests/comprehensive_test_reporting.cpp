/**
 * @file comprehensive_test_reporting.cpp
 * @brief Implementation of comprehensive test reporting and analytics system for TurboSnail
 */

#include "comprehensive_test_reporting.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"
#include <sstream>
#include <iomanip>
#include <cmath>
#include <algorithm>
#include <fstream>
#include <regex>

namespace turbo_snail {
namespace testing {

// ========== TestDataVisualizer Implementation ==========

std::string TestDataVisualizer::generate_line_chart(const std::vector<AnalyticsDataPoint>& data_points,
                                                   const std::string& title,
                                                   const std::string& x_axis_label,
                                                   const std::string& y_axis_label) {
    std::stringstream ss;
    std::string chart_id = "chart_" + std::to_string(std::hash<std::string>{}(title));

    ss << generate_chart_container("line", chart_id, title);
    ss << "        data: " << generate_chart_data(data_points) << ",\n";
    ss << "        options: " << generate_chart_options(x_axis_label, y_axis_label) << "\n";
    ss << "    });\n";
    ss << "</script>\n";

    return ss.str();
}

std::string TestDataVisualizer::generate_bar_chart(const std::unordered_map<std::string, double>& data,
                                                   const std::string& title,
                                                   const std::string& x_axis_label,
                                                   const std::string& y_axis_label) {
    std::stringstream ss;
    std::string chart_id = "chart_" + std::to_string(std::hash<std::string>{}(title));

    ss << generate_chart_container("bar", chart_id, title);

    // Convert unordered_map to chart data
    ss << "        data: {\n";
    ss << "            labels: [";
    for (const auto& [label, value] : data) {
        ss << "\"" << label << "\",";
    }
    ss << "],\n";
    ss << "            datasets: [{\n";
    ss << "                label: \"" << title << "\",\n";
    ss << "                data: [";
    for (const auto& [label, value] : data) {
        ss << value << ",";
    }
    ss << "],\n";
    ss << "                backgroundColor: 'rgba(54, 162, 235, 0.8)',\n";
    ss << "                borderColor: 'rgba(54, 162, 235, 1)',\n";
    ss << "                borderWidth: 1\n";
    ss << "            }]\n";
    ss << "        },\n";
    ss << "        options: " << generate_chart_options(x_axis_label, y_axis_label) << "\n";
    ss << "    });\n";
    ss << "</script>\n";

    return ss.str();
}

std::string TestDataVisualizer::generate_pie_chart(const std::unordered_map<std::string, double>& data,
                                                   const std::string& title) {
    std::stringstream ss;
    std::string chart_id = "chart_" + std::to_string(std::hash<std::string>{}(title));

    ss << generate_chart_container("pie", chart_id, title);

    // Generate colors for pie slices
    std::vector<std::string> colors = {
        "rgba(255, 99, 132, 0.8)",
        "rgba(54, 162, 235, 0.8)",
        "rgba(255, 205, 86, 0.8)",
        "rgba(75, 192, 192, 0.8)",
        "rgba(153, 102, 255, 0.8)",
        "rgba(255, 159, 64, 0.8)"
    };

    ss << "        data: {\n";
    ss << "            labels: [";
    for (const auto& [label, value] : data) {
        ss << "\"" << label << "\",";
    }
    ss << "],\n";
    ss << "            datasets: [{\n";
    ss << "                data: [";
    for (const auto& [label, value] : data) {
        ss << value << ",";
    }
    ss << "],\n";
    ss << "                backgroundColor: [";
    size_t color_index = 0;
    for (size_t i = 0; i < data.size(); ++i) {
        ss << "\"" << colors[color_index % colors.size()] << "\",";
        color_index++;
    }
    ss << "]\n";
    ss << "            }]\n";
    ss << "        },\n";
    ss << "        options: {\n";
    ss << "            responsive: true,\n";
    ss << "            plugins: {\n";
    ss << "                legend: {\n";
    ss << "                    position: 'top',\n";
    ss << "                },\n";
    ss << "                title: {\n";
    ss << "                    display: true,\n";
    ss << "                    text: \"" << title << "\"\n";
    ss << "                }\n";
    ss << "            }\n";
    ss << "        }\n";
    ss << "    });\n";
    ss << "</script>\n";

    return ss.str();
}

std::string TestDataVisualizer::generate_heat_map(const std::vector<std::vector<double>>& matrix,
                                                   const std::vector<std::string>& row_labels,
                                                   const std::vector<std::string>& column_labels,
                                                   const std::string& title) {
    std::stringstream ss;
    std::string chart_id = "heatmap_" + std::to_string(std::hash<std::string>{}(title));

    ss << "<div class=\"chart-container\">\n";
    ss << "    <h3>" << title << "</h3>\n";
    ss << "    <table class=\"heatmap-table\">\n";
    ss << "        <tr><th></th>";
    for (const auto& col : column_labels) {
        ss << "<th>" << col << "</th>";
    }
    ss << "</tr>\n";

    for (size_t i = 0; i < matrix.size(); ++i) {
        ss << "        <tr><th>" << row_labels[i] << "</th>";
        for (size_t j = 0; j < matrix[i].size(); ++j) {
            double intensity = matrix[i][j];
            std::string color_class = intensity > 0.8 ? "high" : intensity > 0.5 ? "medium" : "low";
            ss << "<td class=\"heatmap-cell " << color_class << "\">" << std::fixed << std::setprecision(2) << intensity << "</td>";
        }
        ss << "</tr>\n";
    }

    ss << "    </table>\n";
    ss << "</div>\n";

    return ss.str();
}

std::string TestDataVisualizer::generate_dashboard_view(const std::vector<VisualizationType>& chart_types,
                                                       const std::vector<std::vector<AnalyticsDataPoint>>& data_sets) {
    std::stringstream ss;

    ss << "<div class=\"dashboard-container\">\n";
    ss << "    <h2>TurboSnail Test Analytics Dashboard</h2>\n";
    ss << "    <div class=\"dashboard-grid\">\n";

    for (size_t i = 0; i < chart_types.size() && i < data_sets.size(); ++i) {
        ss << "        <div class=\"dashboard-item\">\n";

        switch (chart_types[i]) {
            case VisualizationType::LINE_CHART:
                ss << generate_line_chart(data_sets[i], "Performance Trends", "Time", "Score");
                break;
            case VisualizationType::BAR_CHART:
                if (!data_sets[i].empty()) {
                    std::unordered_map<std::string, double> bar_data;
                    for (const auto& point : data_sets[i]) {
                        bar_data[point.metric_name] = point.value;
                    }
                    ss << generate_bar_chart(bar_data, "Metric Comparison", "Metric", "Value");
                }
                break;
            case VisualizationType::PIE_CHART:
                if (!data_sets[i].empty()) {
                    std::unordered_map<std::string, double> pie_data;
                    for (const auto& point : data_sets[i]) {
                        pie_data[point.category] += point.value;
                    }
                    ss << generate_pie_chart(pie_data, "Category Distribution");
                }
                break;
            default:
                ss << "<p>Chart type not implemented</p>";
                break;
        }

        ss << "        </div>\n";
    }

    ss << "    </div>\n";
    ss << "</div>\n";

    return ss.str();
}

std::string TestDataVisualizer::generate_chart_container(const std::string& chart_type,
                                                        const std::string& chart_id,
                                                        const std::string& title) {
    std::stringstream ss;

    ss << "<div class=\"chart-container\">\n";
    ss << "    <h3>" << title << "</h3>\n";
    ss << "    <canvas id=\"" << chart_id << "\"></canvas>\n";
    ss << "    <script>\n";
    ss << "    const ctx_" << chart_id << " = document.getElementById('" << chart_id << "').getContext('2d');\n";
    ss << "    new Chart(ctx_" << chart_id << ", {\n";
    ss << "        type: '" << chart_type << "',\n";

    return ss.str();
}

std::string TestDataVisualizer::generate_chart_data(const std::vector<AnalyticsDataPoint>& data_points) {
    std::stringstream ss;

    ss << "{\n";
    ss << "            labels: [";
    for (const auto& point : data_points) {
        auto time_t = std::chrono::system_clock::to_time_t(point.timestamp);
        std::tm tm = *std::localtime(&time_t);
        ss << "\"" << std::put_time(&tm, "%H:%M:%S") << "\",";
    }
    ss << "],\n";
    ss << "            datasets: [{\n";
    ss << "                label: '" << (data_points.empty() ? "Metric" : data_points[0].metric_name) << "',\n";
    ss << "                data: [";
    for (const auto& point : data_points) {
        ss << point.value << ",";
    }
    ss << "],\n";
    ss << "                borderColor: 'rgba(75, 192, 192, 1)',\n";
    ss << "                backgroundColor: 'rgba(75, 192, 192, 0.2)',\n";
    ss << "                tension: 0.1\n";
    ss << "            }]\n";
    ss << "        }";

    return ss.str();
}

std::string TestDataVisualizer::generate_chart_options(const std::string& x_axis_label,
                                                      const std::string& y_axis_label) {
    std::stringstream ss;

    ss << "{\n";
    ss << "            responsive: true,\n";
    ss << "            scales: {\n";
    ss << "                x: {\n";
    ss << "                    display: true,\n";
    ss << "                    title: {\n";
    ss << "                        display: true,\n";
    ss << "                        text: '" << x_axis_label << "'\n";
    ss << "                    }\n";
    ss << "                },\n";
    ss << "                y: {\n";
    ss << "                    display: true,\n";
    ss << "                    title: {\n";
    ss << "                        display: true,\n";
    ss << "                        text: '" << y_axis_label << "'\n";
    ss << "                    }\n";
    ss << "                }\n";
    ss << "            },\n";
    ss << "            plugins: {\n";
    ss << "                legend: {\n";
    ss << "                    display: true\n";
    ss << "                }\n";
    ss << "            }\n";
    ss << "        }";

    return ss.str();
}

// ========== TrendAnalyzer Implementation ==========

TrendAnalysisResult TrendAnalyzer::analyze_metric_trend(const std::string& metric_name,
                                                       const std::vector<AnalyticsDataPoint>& historical_data) {
    TrendAnalysisResult result;
    result.metric_name = metric_name;

    if (historical_data.size() < 2) {
        result.trend_direction = "insufficient_data";
        return result;
    }

    // Extract data
    std::vector<double> time_values = extract_time_values(historical_data);
    std::vector<double> metric_values = extract_metric_values(historical_data);

    // Calculate trend
    result.trend_slope = calculate_linear_regression_slope(time_values, metric_values);
    result.trend_correlation = calculate_correlation_coefficient(time_values, metric_values);
    result.confidence_level = calculate_confidence_level(metric_values, result.trend_slope);

    // Store historical data
    result.historical_values = metric_values;
    result.timestamps.reserve(historical_data.size());
    for (const auto& point : historical_data) {
        result.timestamps.push_back(point.timestamp);
    }

    // Categorize trend
    result.trend_direction = categorize_trend(result.trend_slope, result.trend_correlation);

    // Generate forecast
    result.forecasted_value = predict_future_value(metric_values, 5); // 5 periods ahead
    result.forecast_period = "Next 5 measurements";

    // Generate insights
    if (result.confidence_level > 0.8) {
        result.insights.push_back("High confidence in trend analysis");
        if (result.trend_direction == "improving") {
            result.insights.push_back("Metric shows consistent improvement");
            result.recommendations.push_back("Continue current optimization strategies");
        } else if (result.trend_direction == "declining") {
            result.insights.push_back("Metric shows concerning decline");
            result.recommendations.push_back("Investigate root causes and implement corrective actions");
        }
    } else {
        result.insights.push_back("Low confidence in trend - more data needed");
        result.recommendations.push_back("Increase monitoring frequency");
    }

    return result;
}

std::vector<TrendAnalysisResult> TrendAnalyzer::analyze_all_trends(const std::vector<AnalyticsDataPoint>& data_points) {
    std::unordered_map<std::string, std::vector<AnalyticsDataPoint>> metric_data;

    // Group by metric name
    for (const auto& point : data_points) {
        metric_data[point.metric_name].push_back(point);
    }

    std::vector<TrendAnalysisResult> results;
    for (const auto& [metric_name, data] : metric_data) {
        if (data.size() >= 2) {
            results.push_back(analyze_metric_trend(metric_name, data));
        }
    }

    return results;
}

std::vector<std::string> TrendAnalyzer::generate_trend_insights(const std::vector<TrendAnalysisResult>& trend_results) {
    std::vector<std::string> insights;

    int improving_count = 0;
    int declining_count = 0;
    int stable_count = 0;

    for (const auto& result : trend_results) {
        if (result.trend_direction == "improving") improving_count++;
        else if (result.trend_direction == "declining") declining_count++;
        else stable_count++;
    }

    insights.push_back("Trend Analysis Summary:");
    insights.push_back("- " + std::to_string(improving_count) + " metrics showing improvement");
    insights.push_back("- " + std::to_string(declining_count) + " metrics showing decline");
    insights.push_back("- " + std::to_string(stable_count) + " metrics stable");

    if (declining_count > improving_count) {
        insights.push_back("⚠️  More metrics declining than improving - attention required");
    }

    return insights;
}

std::vector<std::string> TrendAnalyzer::predict_future_trends(const std::vector<TrendAnalysisResult>& current_trends) {
    std::vector<std::string> predictions;

    for (const auto& trend : current_trends) {
        if (trend.confidence_level > 0.7) {
            std::string prediction = trend.metric_name + ": ";
            if (trend.trend_direction == "improving") {
                prediction += "Expected to continue improving, forecasted value: " + std::to_string(trend.forecasted_value);
            } else if (trend.trend_direction == "declining") {
                prediction += "Expected to continue declining, forecasted value: " + std::to_string(trend.forecasted_value);
            } else {
                prediction += "Expected to remain stable";
            }
            predictions.push_back(prediction);
        }
    }

    return predictions;
}

double TrendAnalyzer::calculate_linear_regression_slope(const std::vector<double>& x_values, const std::vector<double>& y_values) {
    if (x_values.size() != y_values.size() || x_values.empty()) return 0.0;

    size_t n = x_values.size();
    double sum_x = 0.0, sum_y = 0.0, sum_xy = 0.0, sum_x2 = 0.0;

    for (size_t i = 0; i < n; ++i) {
        sum_x += x_values[i];
        sum_y += y_values[i];
        sum_xy += x_values[i] * y_values[i];
        sum_x2 += x_values[i] * x_values[i];
    }

    double denominator = n * sum_x2 - sum_x * sum_x;
    if (std::abs(denominator) < 1e-10) return 0.0;

    return (n * sum_xy - sum_x * sum_y) / denominator;
}

double TrendAnalyzer::calculate_correlation_coefficient(const std::vector<double>& x_values, const std::vector<double>& y_values) {
    if (x_values.size() != y_values.size() || x_values.size() < 2) return 0.0;

    size_t n = x_values.size();
    double sum_x = 0.0, sum_y = 0.0, sum_xy = 0.0, sum_x2 = 0.0, sum_y2 = 0.0;

    for (size_t i = 0; i < n; ++i) {
        sum_x += x_values[i];
        sum_y += y_values[i];
        sum_xy += x_values[i] * y_values[i];
        sum_x2 += x_values[i] * x_values[i];
        sum_y2 += y_values[i] * y_values[i];
    }

    double denominator = std::sqrt((n * sum_x2 - sum_x * sum_x) * (n * sum_y2 - sum_y * sum_y));
    if (std::abs(denominator) < 1e-10) return 0.0;

    return (n * sum_xy - sum_x * sum_y) / denominator;
}

double TrendAnalyzer::calculate_confidence_level(const std::vector<double>& values, const double slope) {
    if (values.size() < 3) return 0.0;

    // Simple confidence calculation based on variance and trend strength
    double mean = std::accumulate(values.begin(), values.end(), 0.0) / values.size();
    double variance = 0.0;

    for (double val : values) {
        variance += (val - mean) * (val - mean);
    }
    variance /= (values.size() - 1);

    double standard_deviation = std::sqrt(variance);
    double trend_strength = std::abs(slope) / (standard_deviation + 1e-10);

    return std::min(1.0, trend_strength * 0.8 + 0.2); // Normalize to 0-1 range
}

std::vector<double> TrendAnalyzer::extract_time_values(const std::vector<AnalyticsDataPoint>& data_points) {
    std::vector<double> time_values;
    auto base_time = data_points[0].timestamp;

    for (const auto& point : data_points) {
        auto duration = std::chrono::duration_cast<std::chrono::hours>(point.timestamp - base_time);
        time_values.push_back(static_cast<double>(duration.count()));
    }

    return time_values;
}

std::vector<double> TrendAnalyzer::extract_metric_values(const std::vector<AnalyticsDataPoint>& data_points) {
    std::vector<double> metric_values;
    metric_values.reserve(data_points.size());

    for (const auto& point : data_points) {
        metric_values.push_back(point.value);
    }

    return metric_values;
}

std::string TrendAnalyzer::categorize_trend(double slope, double correlation) {
    if (std::abs(correlation) < 0.3) return "stable";
    if (slope > 0.1) return "improving";
    if (slope < -0.1) return "declining";
    return "stable";
}

double TrendAnalyzer::predict_future_value(const std::vector<double>& historical_values, int periods_ahead) {
    if (historical_values.empty()) return 0.0;

    // Simple linear extrapolation
    double recent_trend = 0.0;
    if (historical_values.size() >= 2) {
        recent_trend = historical_values.back() - historical_values[historical_values.size() - 2];
    }

    return historical_values.back() + (recent_trend * periods_ahead);
}

// ========== QualityMetricsCalculator Implementation ==========

QualityMetricsSummary QualityMetricsCalculator::calculate_quality_metrics(
    const std::vector<TestExecutionResult>& test_results,
    const std::vector<BenchmarkResult>& benchmark_results,
    const std::vector<RegressionDetectionResult>& regression_results) {

    QualityMetricsSummary metrics;

    // Test coverage metrics
    metrics.overall_test_coverage_percent = calculate_test_coverage(test_results);
    metrics.unit_test_coverage_percent = calculate_test_coverage_by_category(test_results, "unit");
    metrics.integration_test_coverage_percent = calculate_test_coverage_by_category(test_results, "integration");
    metrics.performance_test_coverage_percent = calculate_test_coverage_by_category(test_results, "performance");

    // Test execution metrics
    metrics.test_success_rate_percent = calculate_success_rate(test_results);
    metrics.average_test_execution_time_ms = calculate_average_execution_time(test_results);
    metrics.total_tests_executed = test_results.size();
    metrics.critical_tests_passed = count_critical_tests_passed(test_results);

    // Performance metrics
    metrics.average_performance_score = calculate_performance_score(benchmark_results);
    metrics.performance_regression_rate_percent = calculate_regression_rate(regression_results);
    metrics.memory_efficiency_score = calculate_memory_efficiency_score(benchmark_results);

    // Code quality metrics (simplified - would integrate with static analysis tools)
    metrics.code_quality_score = calculate_code_quality_score(test_results, regression_results);
    metrics.static_analysis_violations = count_static_analysis_violations();
    metrics.security_vulnerabilities = count_security_vulnerabilities();

    // Reliability metrics
    metrics.mean_time_between_failures_hours = calculate_mtb_f(test_results);
    metrics.system_availability_percent = calculate_availability(test_results);
    metrics.production_incidents = count_production_incidents(regression_results);

    // Quality trend
    metrics.quality_trend = assess_quality_trend(test_results);
    metrics.quality_improvement_rate_percent = calculate_improvement_rate(test_results);

    return metrics;
}

double QualityMetricsCalculator::calculate_test_coverage(const std::vector<TestExecutionResult>& test_results) {
    if (test_results.empty()) return 0.0;

    size_t passed_tests = 0;
    for (const auto& result : test_results) {
        if (result.result == TestResult::PASSED) {
            passed_tests++;
        }
    }

    return (static_cast<double>(passed_tests) / test_results.size()) * 100.0;
}

double QualityMetricsCalculator::calculate_performance_score(const std::vector<BenchmarkResult>& benchmark_results) {
    if (benchmark_results.empty()) return 0.0;

    double total_score = 0.0;
    for (const auto& benchmark : benchmark_results) {
        total_score += benchmark.performance_score;
    }

    return total_score / benchmark_results.size();
}

double QualityMetricsCalculator::calculate_reliability_score(const std::vector<TestExecutionResult>& test_results) {
    if (test_results.empty()) return 0.0;

    size_t reliable_tests = 0;
    for (const auto& result : test_results) {
        if (result.result == TestResult::PASSED && result.execution_time_ms < 10000) { // Less than 10 seconds
            reliable_tests++;
        }
    }

    return (static_cast<double>(reliable_tests) / test_results.size()) * 100.0;
}

double QualityMetricsCalculator::calculate_quality_trend(const std::vector<QualityMetricsSummary>& historical_metrics) {
    if (historical_metrics.size() < 2) return 0.0;

    const auto& current = historical_metrics.back();
    const auto& previous = historical_metrics[historical_metrics.size() - 2];

    double current_score = (current.overall_test_coverage_percent + current.test_success_rate_percent) / 2.0;
    double previous_score = (previous.overall_test_coverage_percent + previous.test_success_rate_percent) / 2.0;

    return ((current_score - previous_score) / previous_score) * 100.0;
}

std::vector<std::string> QualityMetricsCalculator::generate_quality_insights(const QualityMetricsSummary& metrics) {
    std::vector<std::string> insights;

    insights.push_back("Quality Analysis Summary:");

    // Coverage insights
    if (metrics.overall_test_coverage_percent > 90) {
        insights.push_back("✅ Excellent test coverage achieved");
    } else if (metrics.overall_test_coverage_percent > 75) {
        insights.push_back("✓ Good test coverage, room for improvement");
    } else {
        insights.push_back("⚠️  Test coverage below target - increase testing");
    }

    // Performance insights
    if (metrics.average_performance_score > 85) {
        insights.push_back("✅ Strong performance across all benchmarks");
    } else if (metrics.average_performance_score > 70) {
        insights.push_back("✓ Acceptable performance, optimization opportunities exist");
    } else {
        insights.push_back("⚠️  Performance below target - optimization needed");
    }

    // Reliability insights
    if (metrics.test_success_rate_percent > 95) {
        insights.push_back("✅ Excellent test success rate");
    } else if (metrics.test_success_rate_percent > 85) {
        insights.push_back("✓ Good success rate, investigate failures");
    } else {
        insights.push_back("⚠️  Low success rate - immediate attention required");
    }

    return insights;
}

std::vector<std::string> QualityMetricsCalculator::generate_quality_recommendations(const QualityMetricsSummary& metrics) {
    std::vector<std::string> recommendations;

    // Coverage recommendations
    if (metrics.unit_test_coverage_percent < 80) {
        recommendations.push_back("Increase unit test coverage to 80%+");
    }

    if (metrics.integration_test_coverage_percent < 70) {
        recommendations.push_back("Expand integration test coverage");
    }

    // Performance recommendations
    if (metrics.performance_regression_rate_percent > 5) {
        recommendations.push_back("Investigate and address performance regressions");
    }

    if (metrics.memory_efficiency_score < 70) {
        recommendations.push_back("Optimize memory usage and implement memory pooling");
    }

    // Quality recommendations
    if (metrics.code_quality_score < 80) {
        recommendations.push_back("Improve code quality through refactoring and best practices");
    }

    if (metrics.production_incidents > 0) {
        recommendations.push_back("Address production incidents and improve testing");
    }

    return recommendations;
}

double QualityMetricsCalculator::calculate_success_rate(const std::vector<TestExecutionResult>& results) {
    if (results.empty()) return 0.0;

    size_t passed = 0;
    for (const auto& result : results) {
        if (result.result == TestResult::PASSED) {
            passed++;
        }
    }

    return (static_cast<double>(passed) / results.size()) * 100.0;
}

double QualityMetricsCalculator::calculate_average_execution_time(const std::vector<TestExecutionResult>& results) {
    if (results.empty()) return 0.0;

    double total_time = 0.0;
    for (const auto& result : results) {
        total_time += result.execution_time_ms;
    }

    return total_time / results.size();
}

double QualityMetricsCalculator::calculate_coverage_percentage(size_t covered_items, size_t total_items) {
    if (total_items == 0) return 0.0;
    return (static_cast<double>(covered_items) / total_items) * 100.0;
}

std::string QualityMetricsCalculator::assess_quality_level(double overall_score) {
    if (overall_score >= 90) return "Excellent";
    if (overall_score >= 80) return "Good";
    if (overall_score >= 70) return "Acceptable";
    if (overall_score >= 60) return "Needs Improvement";
    return "Poor";
}

// Helper methods
double QualityMetricsCalculator::calculate_test_coverage_by_category(const std::vector<TestExecutionResult>& test_results, const std::string& category) {
    std::vector<TestExecutionResult> category_results;
    for (const auto& result : test_results) {
        if (result.test_name.find(category) != std::string::npos) {
            category_results.push_back(result);
        }
    }
    return calculate_test_coverage(category_results);
}

size_t QualityMetricsCalculator::count_critical_tests_passed(const std::vector<TestExecutionResult>& test_results) {
    size_t count = 0;
    for (const auto& result : test_results) {
        if (result.result == TestResult::PASSED && result.test_name.find("critical") != std::string::npos) {
            count++;
        }
    }
    return count;
}

double QualityMetricsCalculator::calculate_regression_rate(const std::vector<RegressionDetectionResult>& regression_results) {
    if (regression_results.empty()) return 0.0;

    size_t regression_count = 0;
    for (const auto& result : regression_results) {
        if (result.severity >= RegressionSeverity::HIGH) {
            regression_count++;
        }
    }

    return (static_cast<double>(regression_count) / regression_results.size()) * 100.0;
}

double QualityMetricsCalculator::calculate_memory_efficiency_score(const std::vector<BenchmarkResult>& benchmark_results) {
    if (benchmark_results.empty()) return 0.0;

    double total_memory_score = 0.0;
    for (const auto& benchmark : benchmark_results) {
        // Simple memory efficiency calculation based on execution time and memory usage
        double memory_efficiency = 100.0 - (benchmark.memory_usage_mb / 100.0); // Normalize to 100MB
        total_memory_score += std::max(0.0, memory_efficiency);
    }

    return total_memory_score / benchmark_results.size();
}

double QualityMetricsCalculator::calculate_code_quality_score(const std::vector<TestExecutionResult>& test_results, const std::vector<RegressionDetectionResult>& regression_results) {
    double test_score = calculate_success_rate(test_results);
    double regression_penalty = regression_results.size() * 5.0; // 5% penalty per regression

    return std::max(0.0, test_score - regression_penalty);
}

size_t QualityMetricsCalculator::count_static_analysis_violations() {
    // Placeholder - would integrate with static analysis tools
    return 0;
}

size_t QualityMetricsCalculator::count_security_vulnerabilities() {
    // Placeholder - would integrate with security scanning tools
    return 0;
}

double QualityMetricsCalculator::calculate_mtb_f(const std::vector<TestExecutionResult>& test_results) {
    // Simplified MTBF calculation
    size_t total_time = 0;
    size_t failures = 0;

    for (const auto& result : test_results) {
        total_time += result.execution_time_ms;
        if (result.result == TestResult::FAILED) {
            failures++;
        }
    }

    if (failures == 0) return 999.0; // High value if no failures

    return static_cast<double>(total_time) / (failures * 3600000.0); // Convert to hours
}

double QualityMetricsCalculator::calculate_availability(const std::vector<TestExecutionResult>& test_results) {
    double success_rate = calculate_success_rate(test_results);
    return success_rate; // Simple availability based on test success rate
}

size_t QualityMetricsCalculator::count_production_incidents(const std::vector<RegressionDetectionResult>& regression_results) {
    size_t count = 0;
    for (const auto& result : regression_results) {
        if (result.severity >= RegressionSeverity::CRITICAL) {
            count++;
        }
    }
    return count;
}

std::string QualityMetricsCalculator::assess_quality_trend(const std::vector<TestExecutionResult>& test_results) {
    // Simple trend assessment based on recent test results
    if (test_results.size() < 10) return "insufficient_data";

    size_t recent_failures = 0;
    for (size_t i = test_results.size() - 10; i < test_results.size(); ++i) {
        if (test_results[i].result == TestResult::FAILED) {
            recent_failures++;
        }
    }

    if (recent_failures == 0) return "improving";
    if (recent_failures <= 2) return "stable";
    return "declining";
}

double QualityMetricsCalculator::calculate_improvement_rate(const std::vector<TestExecutionResult>& test_results) {
    if (test_results.size() < 20) return 0.0;

    size_t first_half_failures = 0;
    size_t second_half_failures = 0;
    size_t half_size = test_results.size() / 2;

    for (size_t i = 0; i < half_size; ++i) {
        if (test_results[i].result == TestResult::FAILED) {
            first_half_failures++;
        }
    }

    for (size_t i = half_size; i < test_results.size(); ++i) {
        if (test_results[i].result == TestResult::FAILED) {
            second_half_failures++;
        }
    }

    double improvement = static_cast<double>(first_half_failures - second_half_failures) / half_size * 100.0;
    return improvement;
}

// ========== ComparativeAnalyzer Implementation ==========

ComparativeAnalysisResult ComparativeAnalyzer::compare_versions(
    const QualityMetricsSummary& baseline_metrics,
    const QualityMetricsSummary& current_metrics,
    const std::string& baseline_version,
    const std::string& current_version) {

    ComparativeAnalysisResult result;
    result.baseline_version = baseline_version;
    result.current_version = current_version;
    result.comparison_date = std::chrono::system_clock::now();

    // Store baseline and current metrics
    result.baseline_metrics = {
        {"test_coverage", baseline_metrics.overall_test_coverage_percent},
        {"success_rate", baseline_metrics.test_success_rate_percent},
        {"performance_score", baseline_metrics.average_performance_score},
        {"quality_score", baseline_metrics.code_quality_score},
        {"reliability_score", baseline_metrics.mean_time_between_failures_hours}
    };

    result.current_metrics = {
        {"test_coverage", current_metrics.overall_test_coverage_percent},
        {"success_rate", current_metrics.test_success_rate_percent},
        {"performance_score", current_metrics.average_performance_score},
        {"quality_score", current_metrics.code_quality_score},
        {"reliability_score", current_metrics.mean_time_between_failures_hours}
    };

    // Calculate improvements and regressions
    for (const auto& [metric, baseline_value] : result.baseline_metrics) {
        auto current_value = result.current_metrics[metric];
        double percentage_change = calculate_percentage_change(baseline_value, current_value);

        if (percentage_change > 0) {
            result.improvement_percentages[metric] = percentage_change;
            if (percentage_change > 5.0) {
                result.significant_improvements.push_back(metric + " improved by " + std::to_string(percentage_change) + "%");
            }
        } else if (percentage_change < 0) {
            result.regression_percentages[metric] = std::abs(percentage_change);
            if (std::abs(percentage_change) > 5.0) {
                result.concerning_regressions.push_back(metric + " regressed by " + std::to_string(std::abs(percentage_change)) + "%");
            }
        } else {
            result.neutral_changes.push_back(metric + " remained stable");
        }
    }

    // Calculate overall improvement score
    result.overall_improvement_score = calculate_overall_improvement_score(result);

    // Generate overall assessment
    if (result.overall_improvement_score > 10) {
        result.overall_assessment = "Significant improvement in quality metrics";
    } else if (result.overall_improvement_score > 0) {
        result.overall_assessment = "Modest improvement in quality metrics";
    } else if (result.overall_improvement_score > -10) {
        result.overall_assessment = "Minor decline in quality metrics";
    } else {
        result.overall_assessment = "Significant decline in quality metrics";
    }

    return result;
}

std::vector<ComparativeAnalysisResult> ComparativeAnalyzer::compare_multiple_versions(
    const std::vector<std::pair<std::string, QualityMetricsSummary>>& version_metrics) {

    std::vector<ComparativeAnalysisResult> results;

    if (version_metrics.size() < 2) return results;

    for (size_t i = 1; i < version_metrics.size(); ++i) {
        const auto& [current_version, current_metrics] = version_metrics[i];
        const auto& [baseline_version, baseline_metrics] = version_metrics[i - 1];

        results.push_back(compare_versions(baseline_metrics, current_metrics, baseline_version, current_version));
    }

    return results;
}

std::string ComparativeAnalyzer::generate_comparative_report(const ComparativeAnalysisResult& comparison) {
    std::stringstream ss;

    ss << "Comparative Analysis Report\n";
    ss << "==========================\n\n";
    ss << "Baseline Version: " << comparison.baseline_version << "\n";
    ss << "Current Version: " << comparison.current_version << "\n";
    ss << "Comparison Date: " << std::chrono::system_clock::to_time_t(comparison.comparison_date) << "\n\n";

    ss << "Overall Assessment: " << comparison.overall_assessment << "\n";
    ss << "Overall Improvement Score: " << comparison.overall_improvement_score << "%\n\n";

    ss << "Significant Improvements:\n";
    for (const auto& improvement : comparison.significant_improvements) {
        ss << "  ✓ " << improvement << "\n";
    }

    ss << "\nConcerning Regressions:\n";
    for (const auto& regression : comparison.concerning_regressions) {
        ss << "  ⚠️  " << regression << "\n";
    }

    ss << "\nNeutral Changes:\n";
    for (const auto& change : comparison.neutral_changes) {
        ss << "  • " << change << "\n";
    }

    return ss.str();
}

std::vector<std::string> ComparativeAnalyzer::identify_significant_changes(const ComparativeAnalysisResult& comparison) {
    std::vector<std::string> significant_changes;

    // Combine improvements and regressions that are significant
    for (const auto& improvement : comparison.significant_improvements) {
        significant_changes.push_back("IMPROVEMENT: " + improvement);
    }

    for (const auto& regression : comparison.concerning_regressions) {
        significant_changes.push_back("REGRESSION: " + regression);
    }

    return significant_changes;
}

double ComparativeAnalyzer::calculate_percentage_change(double baseline, double current) {
    if (baseline == 0) return 0.0;
    return ((current - baseline) / baseline) * 100.0;
}

std::string ComparativeAnalyzer::categorize_change(double percentage_change) {
    if (percentage_change > 10) return "major_improvement";
    if (percentage_change > 5) return "minor_improvement";
    if (percentage_change > -5) return "neutral";
    if (percentage_change > -10) return "minor_regression";
    return "major_regression";
}

double ComparativeAnalyzer::calculate_overall_improvement_score(const ComparativeAnalysisResult& comparison) {
    double total_improvement = 0.0;
    double total_regression = 0.0;

    for (const auto& [metric, improvement] : comparison.improvement_percentages) {
        total_improvement += improvement;
    }

    for (const auto& [metric, regression] : comparison.regression_percentages) {
        total_regression += regression;
    }

    return total_improvement - total_regression;
}

// ========== ReportGenerator Implementation ==========

std::string ReportGenerator::generate_html_report(const ReportGenerationConfig& config,
                                                 const std::vector<TestExecutionResult>& test_results,
                                                 const std::vector<BenchmarkResult>& benchmark_results,
                                                 const std::vector<RegressionDetectionResult>& regression_results) {

    // Calculate quality metrics
    QualityMetricsSummary metrics = QualityMetricsCalculator::calculate_quality_metrics(test_results, benchmark_results, regression_results);

    // Generate analytics data
    std::vector<AnalyticsDataPoint> analytics_data = generate_analytics_data(test_results, benchmark_results);

    // Analyze trends
    std::vector<TrendAnalysisResult> trends = TrendAnalyzer::analyze_all_trends(analytics_data);

    // Generate recommendations
    std::vector<std::string> recommendations = QualityMetricsCalculator::generate_quality_recommendations(metrics);

    std::stringstream ss;

    ss << generate_html_header(config);

    // Executive summary
    if (config.include_executive_summary) {
        ss << generate_html_summary_section(metrics);
    }

    // Detailed results
    if (config.include_detailed_metrics) {
        ss << generate_html_detailed_section(test_results);
    }

    // Visualizations
    if (config.include_visualizations) {
        ss << generate_html_visualization_section(analytics_data);
    }

    // Recommendations
    if (config.include_recommendations) {
        ss << generate_html_recommendations_section(recommendations);
    }

    ss << generate_html_footer(config);

    return ss.str();
}

std::string ReportGenerator::generate_json_report(const ReportGenerationConfig& config,
                                                const std::vector<TestExecutionResult>& test_results,
                                                const std::vector<BenchmarkResult>& benchmark_results,
                                                const std::vector<RegressionDetectionResult>& regression_results) {

    QualityMetricsSummary metrics = QualityMetricsCalculator::calculate_quality_metrics(test_results, benchmark_results, regression_results);

    std::stringstream ss;
    ss << "{\n";
    ss << "  \"report_type\": \"" << static_cast<int>(config.type) << "\",\n";
    ss << "  \"format\": \"" << static_cast<int>(config.format) << "\",\n";
    ss << "  \"generation_time\": \"" << std::chrono::system_clock::to_time_t(std::chrono::system_clock::now()) << "\",\n";
    ss << "  \"title\": \"" << config.report_title << "\",\n";

    ss << "  \"quality_metrics\": {\n";
    ss << "    \"test_coverage_percent\": " << metrics.overall_test_coverage_percent << ",\n";
    ss << "    \"success_rate_percent\": " << metrics.test_success_rate_percent << ",\n";
    ss << "    \"performance_score\": " << metrics.average_performance_score << ",\n";
    ss << "    \"quality_score\": " << metrics.code_quality_score << ",\n";
    ss << "    \"total_tests_executed\": " << metrics.total_tests_executed << "\n";
    ss << "  },\n";

    ss << "  \"test_results\": [\n";
    for (size_t i = 0; i < test_results.size(); ++i) {
        const auto& result = test_results[i];
        ss << "    {\n";
        ss << "      \"test_name\": \"" << result.test_name << "\",\n";
        ss << "      \"result\": \"" << static_cast<int>(result.result) << "\",\n";
        ss << "      \"execution_time_ms\": " << result.execution_time_ms << ",\n";
        ss << "      \"memory_usage_mb\": " << result.memory_usage_mb << "\n";
        ss << "    }" << (i < test_results.size() - 1 ? "," : "") << "\n";
    }
    ss << "  ],\n";

    ss << "  \"benchmark_results\": [\n";
    for (size_t i = 0; i < benchmark_results.size(); ++i) {
        const auto& benchmark = benchmark_results[i];
        ss << "    {\n";
        ss << "      \"benchmark_name\": \"" << benchmark.benchmark_name << "\",\n";
        ss << "      \"performance_score\": " << benchmark.performance_score << ",\n";
        ss << "      \"execution_time_ms\": " << benchmark.execution_time_ms << "\n";
        ss << "    }" << (i < benchmark_results.size() - 1 ? "," : "") << "\n";
    }
    ss << "  ]\n";
    ss << "}";

    return ss.str();
}

std::string ReportGenerator::generate_xml_report(const ReportGenerationConfig& config,
                                               const std::vector<TestExecutionResult>& test_results,
                                               const std::vector<BenchmarkResult>& benchmark_results,
                                               const std::vector<RegressionDetectionResult>& regression_results) {

    QualityMetricsSummary metrics = QualityMetricsCalculator::calculate_quality_metrics(test_results, benchmark_results, regression_results);

    std::stringstream ss;
    ss << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
    ss << "<report>\n";
    ss << "  <type>" << static_cast<int>(config.type) << "</type>\n";
    ss << "  <format>" << static_cast<int>(config.format) << "</format>\n";
    ss << "  <title>" << config.report_title << "</title>\n";
    ss << "  <generation_time>" << std::chrono::system_clock::to_time_t(std::chrono::system_clock::now()) << "</generation_time>\n";

    ss << "  <quality_metrics>\n";
    ss << "    <test_coverage_percent>" << metrics.overall_test_coverage_percent << "</test_coverage_percent>\n";
    ss << "    <success_rate_percent>" << metrics.test_success_rate_percent << "</success_rate_percent>\n";
    ss << "    <performance_score>" << metrics.average_performance_score << "</performance_score>\n";
    ss << "    <quality_score>" << metrics.code_quality_score << "</quality_score>\n";
    ss << "    <total_tests_executed>" << metrics.total_tests_executed << "</total_tests_executed>\n";
    ss << "  </quality_metrics>\n";

    ss << "  <test_results>\n";
    for (const auto& result : test_results) {
        ss << "    <test>\n";
        ss << "      <name>" << result.test_name << "</name>\n";
        ss << "      <result>" << static_cast<int>(result.result) << "</result>\n";
        ss << "      <execution_time_ms>" << result.execution_time_ms << "</execution_time_ms>\n";
        ss << "      <memory_usage_mb>" << result.memory_usage_mb << "</memory_usage_mb>\n";
        ss << "    </test>\n";
    }
    ss << "  </test_results>\n";

    ss << "</report>";

    return ss.str();
}

std::string ReportGenerator::generate_executive_summary(const QualityMetricsSummary& metrics,
                                                      const std::vector<TrendAnalysisResult>& trends) {

    std::stringstream ss;

    ss << "Executive Summary\n";
    ss << "=================\n\n";

    ss << "Overall Quality Score: " << (metrics.overall_test_coverage_percent + metrics.test_success_rate_percent) / 2.0 << "%\n";
    ss << "Test Coverage: " << metrics.overall_test_coverage_percent << "%\n";
    ss << "Success Rate: " << metrics.test_success_rate_percent << "%\n";
    ss << "Performance Score: " << metrics.average_performance_score << "\n";
    ss << "Quality Trend: " << metrics.quality_trend << "\n\n";

    ss << "Key Findings:\n";
    if (metrics.overall_test_coverage_percent > 90) {
        ss << "✅ Excellent test coverage achieved\n";
    }
    if (metrics.test_success_rate_percent > 95) {
        ss << "✅ High test success rate\n";
    }
    if (metrics.performance_regression_rate_percent < 5) {
        ss << "✅ Low performance regression rate\n";
    }

    ss << "\nRecommendations:\n";
    if (metrics.overall_test_coverage_percent < 85) {
        ss << "• Increase test coverage to 85%+\n";
    }
    if (metrics.performance_regression_rate_percent > 5) {
        ss << "• Address performance regressions\n";
    }
    if (metrics.production_incidents > 0) {
        ss << "• Reduce production incidents\n";
    }

    return ss.str();
}

std::string ReportGenerator::generate_dashboard_data(const ReportGenerationConfig& config,
                                                    const std::vector<AnalyticsDataPoint>& analytics_data) {

    std::stringstream ss;
    ss << "{\n";
    ss << "  \"dashboard_data\": {\n";
    ss << "    \"metrics\": [\n";

    for (size_t i = 0; i < analytics_data.size(); ++i) {
        const auto& point = analytics_data[i];
        ss << "      {\n";
        ss << "        \"name\": \"" << point.metric_name << "\",\n";
        ss << "        \"value\": " << point.value << ",\n";
        ss << "        \"unit\": \"" << point.unit << "\",\n";
        ss << "        \"timestamp\": \"" << std::chrono::system_clock::to_time_t(point.timestamp) << "\"\n";
        ss << "      }" << (i < analytics_data.size() - 1 ? "," : "") << "\n";
    }

    ss << "    ]\n";
    ss << "  }\n";
    ss << "}";

    return ss.str();
}

std::string ReportGenerator::generate_html_header(const ReportGenerationConfig& config) {
    std::stringstream ss;

    ss << "<!DOCTYPE html>\n";
    ss << "<html lang=\"en\">\n";
    ss << "<head>\n";
    ss << "    <meta charset=\"UTF-8\">\n";
    ss << "    <meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">\n";
    ss << "    <title>" << config.report_title << "</title>\n";
    ss << "    <style>\n";
    ss << "        body { font-family: Arial, sans-serif; margin: 20px; background-color: #f5f5f5; }\n";
    ss << "        .container { max-width: 1200px; margin: 0 auto; background-color: white; padding: 20px; border-radius: 8px; box-shadow: 0 2px 4px rgba(0,0,0,0.1); }\n";
    ss << "        h1, h2, h3 { color: #333; }\n";
    ss << "        .metric { background-color: #f8f9fa; padding: 15px; margin: 10px 0; border-radius: 5px; border-left: 4px solid #007bff; }\n";
    ss << "        .success { border-left-color: #28a745; }\n";
    ss << "        .warning { border-left-color: #ffc107; }\n";
    ss << "        .danger { border-left-color: #dc3545; }\n";
    ss << "        .chart-container { margin: 20px 0; padding: 20px; background-color: #fff; border-radius: 5px; box-shadow: 0 1px 3px rgba(0,0,0,0.1); }\n";
    ss << "        .recommendation { background-color: #e7f3ff; padding: 15px; margin: 10px 0; border-radius: 5px; border-left: 4px solid #17a2b8; }\n";
    ss << "        table { width: 100%; border-collapse: collapse; margin: 20px 0; }\n";
    ss << "        th, td { padding: 12px; text-align: left; border-bottom: 1px solid #ddd; }\n";
    ss << "        th { background-color: #f8f9fa; }\n";
    ss << "        .heatmap-table { border-collapse: collapse; }\n";
    ss << "        .heatmap-cell { width: 30px; height: 30px; text-align: center; color: white; font-weight: bold; }\n";
    ss << "        .high { background-color: #dc3545; }\n";
    ss << "        .medium { background-color: #ffc107; }\n";
    ss << "        .low { background-color: #28a745; }\n";
    ss << "    </style>\n";
    ss << "    <script src=\"https://cdn.jsdelivr.net/npm/chart.js\"></script>\n";
    ss << "</head>\n";
    ss << "<body>\n";
    ss << "<div class=\"container\">\n";
    ss << "    <h1>" << config.report_title << "</h1>\n";
    ss << "    <p>" << config.report_subtitle << "</p>\n";
    ss << "    <p>Generated on: " << std::chrono::system_clock::to_time_t(std::chrono::system_clock::now()) << "</p>\n";
    ss << "    <hr>\n";

    return ss.str();
}

std::string ReportGenerator::generate_html_footer(const ReportGenerationConfig& config) {
    std::stringstream ss;

    ss << "    <hr>\n";
    ss << "    <footer>\n";
    ss << "        <p>Report generated by TurboSnail Comprehensive Test Reporting System</p>\n";
    ss << "        <p>Configuration: " << static_cast<int>(config.type) << " | Format: " << static_cast<int>(config.format) << "</p>\n";
    ss << "    </footer>\n";
    ss << "</div>\n";
    ss << "</body>\n";
    ss << "</html>";

    return ss.str();
}

std::string ReportGenerator::generate_html_summary_section(const QualityMetricsSummary& metrics) {
    std::stringstream ss;

    ss << "    <h2>Executive Summary</h2>\n";

    ss << "    <div class=\"metric\">\n";
    ss << "        <h3>Overall Quality Score: " << (metrics.overall_test_coverage_percent + metrics.test_success_rate_percent) / 2.0 << "%</h3>\n";
    ss << "        <p>Test Coverage: " << metrics.overall_test_coverage_percent << "% | ";
    ss << "Success Rate: " << metrics.test_success_rate_percent << "% | ";
    ss << "Performance Score: " << metrics.average_performance_score << "</p>\n";
    ss << "    </div>\n";

    // Key metrics
    ss << "    <div class=\"metric success\">\n";
    ss << "        <h3>Test Coverage</h3>\n";
    ss << "        <p>Overall: " << metrics.overall_test_coverage_percent << "% | ";
    ss << "Unit Tests: " << metrics.unit_test_coverage_percent << "% | ";
    ss << "Integration Tests: " << metrics.integration_test_coverage_percent << "%</p>\n";
    ss << "    </div>\n";

    ss << "    <div class=\"metric " << (metrics.test_success_rate_percent > 90 ? "success" : metrics.test_success_rate_percent > 75 ? "warning" : "danger") << "\">\n";
    ss << "        <h3>Test Success Rate</h3>\n";
    ss << "        <p>" << metrics.test_success_rate_percent << "% (" << metrics.critical_tests_passed << "/" << metrics.total_tests_executed << " tests passed)</p>\n";
    ss << "    </div>\n";

    ss << "    <div class=\"metric " << (metrics.average_performance_score > 80 ? "success" : metrics.average_performance_score > 60 ? "warning" : "danger") << "\">\n";
    ss << "        <h3>Performance</h3>\n";
    ss << "        <p>Average Score: " << metrics.average_performance_score << " | ";
    ss << "Regression Rate: " << metrics.performance_regression_rate_percent << "%</p>\n";
    ss << "    </div>\n";

    return ss.str();
}

std::string ReportGenerator::generate_html_detailed_section(const std::vector<TestExecutionResult>& results) {
    std::stringstream ss;

    ss << "    <h2>Detailed Test Results</h2>\n";
    ss << "    <table>\n";
    ss << "        <tr>\n";
    ss << "            <th>Test Name</th>\n";
    ss << "            <th>Result</th>\n";
    ss << "            <th>Execution Time (ms)</th>\n";
    ss << "            <th>Memory Usage (MB)</th>\n";
    ss << "        </tr>\n";

    for (const auto& result : results) {
        std::string result_class = result.result == TestResult::PASSED ? "success" : "danger";
        std::string result_text = result.result == TestResult::PASSED ? "PASSED" : "FAILED";

        ss << "        <tr class=\"" << result_class << "\">\n";
        ss << "            <td>" << result.test_name << "</td>\n";
        ss << "            <td>" << result_text << "</td>\n";
        ss << "            <td>" << result.execution_time_ms << "</td>\n";
        ss << "            <td>" << result.memory_usage_mb << "</td>\n";
        ss << "        </tr>\n";
    }

    ss << "    </table>\n";

    return ss.str();
}

std::string ReportGenerator::generate_html_visualization_section(const std::vector<AnalyticsDataPoint>& data) {
    std::stringstream ss;

    ss << "    <h2>Visualizations</h2>\n";

    // Generate line chart for trends
    ss << TestDataVisualizer::generate_line_chart(data, "Test Performance Trends", "Time", "Score");

    return ss.str();
}

std::string ReportGenerator::generate_html_recommendations_section(const std::vector<std::string>& recommendations) {
    std::stringstream ss;

    ss << "    <h2>Recommendations</h2>\n";

    for (const auto& recommendation : recommendations) {
        ss << "    <div class=\"recommendation\">\n";
        ss << "        <p>• " << recommendation << "</p>\n";
        ss << "    </div>\n";
    }

    return ss.str();
}

std::string ReportGenerator::format_timestamp(std::chrono::system_clock::time_point time) {
    auto time_t = std::chrono::system_clock::to_time_t(time);
    std::tm tm = *std::localtime(&time_t);
    std::stringstream ss;
    ss << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");
    return ss.str();
}

std::string ReportGenerator::format_percentage(double value) {
    std::stringstream ss;
    ss << std::fixed << std::setprecision(1) << value << "%";
    return ss.str();
}

std::string ReportGenerator::format_duration(std::chrono::milliseconds duration) {
    auto seconds = std::chrono::duration_cast<std::chrono::seconds>(duration);
    std::stringstream ss;
    ss << seconds.count() << "s";
    return ss.str();
}

std::string ReportGenerator::color_code_metric(double value, double target, double threshold) {
    if (value >= target) return "success";
    if (value >= threshold) return "warning";
    return "danger";
}

// Helper method
std::vector<AnalyticsDataPoint> ReportGenerator::generate_analytics_data(
    const std::vector<TestExecutionResult>& test_results,
    const std::vector<BenchmarkResult>& benchmark_results) {

    std::vector<AnalyticsDataPoint> analytics_data;
    auto now = std::chrono::system_clock::now();

    // Test success rate
    AnalyticsDataPoint success_rate;
    success_rate.metric_name = "Test Success Rate";
    success_rate.value = QualityMetricsCalculator::calculate_success_rate(test_results);
    success_rate.unit = "%";
    success_rate.timestamp = now;
    success_rate.target_value = 95.0;
    success_rate.threshold_value = 85.0;
    analytics_data.push_back(success_rate);

    // Average performance score
    if (!benchmark_results.empty()) {
        AnalyticsDataPoint performance_score;
        performance_score.metric_name = "Performance Score";
        performance_score.value = QualityMetricsCalculator::calculate_performance_score(benchmark_results);
        performance_score.unit = "score";
        performance_score.timestamp = now;
        performance_score.target_value = 85.0;
        performance_score.threshold_value = 70.0;
        analytics_data.push_back(performance_score);
    }

    return analytics_data;
}

// ========== RealTimeReporter Implementation ==========

std::unordered_map<std::string, std::function<void(const std::string&)>> RealTimeReporter::subscribers_;
bool RealTimeReporter::is_reporting_active_ = false;
std::string RealTimeReporter::websocket_url_;

void RealTimeReporter::start_real_time_reporting(const std::string& websocket_url) {
    is_reporting_active_ = true;
    websocket_url_ = websocket_url;

    LOG_INFO("Real-time reporting started on: " + websocket_url);
}

void RealTimeReporter::stop_real_time_reporting() {
    is_reporting_active_ = false;
    subscribers_.clear();

    LOG_INFO("Real-time reporting stopped");
}

void RealTimeReporter::send_test_update(const TestExecutionResult& result) {
    if (!is_reporting_active_) return;

    std::string message = "{\"type\":\"test_update\",\"data\":{";
    message += "\"test_name\":\"" + result.test_name + "\",";
    message += "\"result\":" + std::to_string(static_cast<int>(result.result)) + ",";
    message += "\"execution_time_ms\":" + std::to_string(result.execution_time_ms) + ",";
    message += "\"memory_usage_mb\":" + std::to_string(result.memory_usage_mb);
    message += "}}";

    broadcast_update("test_update", message);
}

void RealTimeReporter::send_performance_update(const BenchmarkResult& result) {
    if (!is_reporting_active_) return;

    std::string message = "{\"type\":\"performance_update\",\"data\":{";
    message += "\"benchmark_name\":\"" + result.benchmark_name + "\",";
    message += "\"performance_score\":" + std::to_string(result.performance_score) + ",";
    message += "\"execution_time_ms\":" + std::to_string(result.execution_time_ms);
    message += "}}";

    broadcast_update("performance_update", message);
}

void RealTimeReporter::send_regression_alert(const RegressionDetectionResult& result) {
    if (!is_reporting_active_) return;

    std::string message = "{\"type\":\"regression_alert\",\"data\":{";
    message += "\"regression_id\":\"" + result.regression_id + "\",";
    message += "\"severity\":" + std::to_string(static_cast<int>(result.severity)) + ",";
    message += "\"component_name\":\"" + result.component_name + "\",";
    message += "\"description\":\"" + result.description + "\"";
    message += "}}";

    broadcast_update("regression_alert", message);
}

void RealTimeReporter::send_quality_update(const QualityMetricsSummary& metrics) {
    if (!is_reporting_active_) return;

    std::string message = "{\"type\":\"quality_update\",\"data\":{";
    message += "\"test_coverage_percent\":" + std::to_string(metrics.overall_test_coverage_percent) + ",";
    message += "\"success_rate_percent\":" + std::to_string(metrics.test_success_rate_percent) + ",";
    message += "\"performance_score\":" + std::to_string(metrics.average_performance_score);
    message += "}}";

    broadcast_update("quality_update", message);
}

void RealTimeReporter::subscribe_to_updates(const std::string& client_id, std::function<void(const std::string&)> callback) {
    subscribers_[client_id] = callback;
    LOG_INFO("Client subscribed to real-time updates: " + client_id);
}

void RealTimeReporter::unsubscribe_from_updates(const std::string& client_id) {
    subscribers_.erase(client_id);
    LOG_INFO("Client unsubscribed from real-time updates: " + client_id);
}

void RealTimeReporter::broadcast_update(const std::string& update_type, const std::string& data) {
    for (const auto& [client_id, callback] : subscribers_) {
        try {
            callback(data);
        } catch (const std::exception& e) {
            LOG_ERROR("Error sending update to client " + client_id + ": " + e.what());
        }
    }
}

// ========== ComprehensiveTestReportingSystem Implementation ==========

ComprehensiveTestReportingSystem::ComprehensiveTestReportingSystem()
    : automatic_reporting_enabled_(false), scheduling_active_(false) {

    LOG_INFO("Initializing Comprehensive Test Reporting System");
    initialize_output_directory();
}

ComprehensiveTestReportingSystem::~ComprehensiveTestReportingSystem() {
    if (scheduling_active_) {
        cancel_scheduled_reports();
    }

    if (automatic_reporting_enabled_) {
        save_historical_data();
    }

    LOG_INFO("Comprehensive Test Reporting System destroyed");
}

std::string ComprehensiveTestReportingSystem::generate_report(const ReportGenerationConfig& config,
                                                            const std::vector<TestExecutionResult>& test_results,
                                                            const std::vector<BenchmarkResult>& benchmark_results,
                                                            const std::vector<RegressionDetectionResult>& regression_results) {

    std::string report_content;

    switch (config.format) {
        case ReportFormat::HTML:
            report_content = ReportGenerator::generate_html_report(config, test_results, benchmark_results, regression_results);
            break;
        case ReportFormat::JSON:
            report_content = ReportGenerator::generate_json_report(config, test_results, benchmark_results, regression_results);
            break;
        case ReportFormat::XML:
            report_content = ReportGenerator::generate_xml_report(config, test_results, benchmark_results, regression_results);
            break;
        case ReportFormat::EXECUTIVE_SUMMARY: {
            QualityMetricsSummary metrics = QualityMetricsCalculator::calculate_quality_metrics(test_results, benchmark_results, regression_results);
            std::vector<TrendAnalysisResult> trends = TrendAnalyzer::analyze_all_trends(generate_analytics_data(test_results, benchmark_results));
            report_content = ReportGenerator::generate_executive_summary(metrics, trends);
            break;
        }
        case ReportFormat::DASHBOARD_DATA: {
            std::vector<AnalyticsDataPoint> analytics_data = generate_analytics_data(test_results, benchmark_results);
            report_content = ReportGenerator::generate_dashboard_data(config, analytics_data);
            break;
        }
        default:
            LOG_ERROR("Unsupported report format: " + std::to_string(static_cast<int>(config.format)));
            return "";
    }

    if (config.save_to_file) {
        std::string filename = generate_report_filename(config);
        std::ofstream file(filename);
        if (file.is_open()) {
            file << report_content;
            file.close();
            LOG_INFO("Report saved to: " + filename);
        } else {
            LOG_ERROR("Failed to save report to: " + filename);
        }
    }

    return report_content;
}

std::string ComprehensiveTestReportingSystem::generate_comprehensive_report(
    const std::vector<TestExecutionResult>& test_results,
    const std::vector<BenchmarkResult>& benchmark_results,
    const std::vector<RegressionDetectionResult>& regression_results) {

    ReportGenerationConfig config;
    config.format = ReportFormat::HTML;
    config.type = ReportType::COMPREHENSIVE_REPORT;
    config.report_title = "TurboSnail Comprehensive Test Report";
    config.report_subtitle = "Complete Test Analysis and Quality Metrics";
    config.include_executive_summary = true;
    config.include_detailed_metrics = true;
    config.include_visualizations = true;
    config.include_recommendations = true;
    config.include_trend_analysis = true;
    config.include_comparative_analysis = true;

    return generate_report(config, test_results, benchmark_results, regression_results);
}

std::string ComprehensiveTestReportingSystem::generate_executive_dashboard_report() {
    // Generate a simplified dashboard report for executives
    ReportGenerationConfig config;
    config.format = ReportFormat::HTML;
    config.type = ReportType::EXECUTIVE_REPORT;
    config.report_title = "TurboSnail Executive Dashboard";
    config.report_subtitle = "Key Quality Metrics and Performance Indicators";
    config.for_executive_audience = true;
    config.include_detailed_metrics = false;
    config.include_visualizations = true;

    // Use latest data
    std::vector<TestExecutionResult> empty_test_results; // Would be populated from database
    std::vector<BenchmarkResult> empty_benchmark_results;
    std::vector<RegressionDetectionResult> empty_regression_results;

    return generate_report(config, empty_test_results, empty_benchmark_results, empty_regression_results);
}

std::string ComprehensiveTestReportingSystem::generate_development_team_report() {
    // Generate a detailed report for the development team
    ReportGenerationConfig config;
    config.format = ReportFormat::HTML;
    config.type = ReportType::COMPREHENSIVE_REPORT;
    config.report_title = "TurboSnail Development Team Report";
    config.report_subtitle = "Detailed Test Results and Performance Analysis";
    config.for_development_team = true;
    config.include_detailed_metrics = true;
    config.include_raw_data = true;

    // Use latest data
    std::vector<TestExecutionResult> empty_test_results; // Would be populated from database
    std::vector<BenchmarkResult> empty_benchmark_results;
    std::vector<RegressionDetectionResult> empty_regression_results;

    return generate_report(config, empty_test_results, empty_benchmark_results, empty_regression_results);
}

std::string ComprehensiveTestReportingSystem::generate_quality_assurance_report() {
    // Generate a QA-focused report
    ReportGenerationConfig config;
    config.format = ReportFormat::HTML;
    config.type = ReportType::QUALITY_REPORT;
    config.report_title = "TurboSnail Quality Assurance Report";
    config.report_subtitle = "Quality Metrics, Test Coverage, and Compliance";
    config.for_quality_assurance = true;
    config.include_recommendations = true;
    config.include_trend_analysis = true;

    // Use latest data
    std::vector<TestExecutionResult> empty_test_results; // Would be populated from database
    std::vector<BenchmarkResult> empty_benchmark_results;
    std::vector<RegressionDetectionResult> empty_regression_results;

    return generate_report(config, empty_test_results, empty_benchmark_results, empty_regression_results);
}

QualityMetricsSummary ComprehensiveTestReportingSystem::calculate_quality_metrics(
    const std::vector<TestExecutionResult>& test_results,
    const std::vector<BenchmarkResult>& benchmark_results,
    const std::vector<RegressionDetectionResult>& regression_results) {

    return QualityMetricsCalculator::calculate_quality_metrics(test_results, benchmark_results, regression_results);
}

std::vector<TrendAnalysisResult> ComprehensiveTestReportingSystem::analyze_trends(
    const std::vector<AnalyticsDataPoint>& historical_data) {

    return TrendAnalyzer::analyze_all_trends(historical_data);
}

ComparativeAnalysisResult ComprehensiveTestReportingSystem::compare_with_baseline(
    const QualityMetricsSummary& current_metrics) {

    // Get baseline metrics (would be from database or configuration)
    QualityMetricsSummary baseline_metrics;
    baseline_metrics.overall_test_coverage_percent = 85.0;
    baseline_metrics.test_success_rate_percent = 90.0;
    baseline_metrics.average_performance_score = 75.0;
    baseline_metrics.code_quality_score = 80.0;

    return ComparativeAnalyzer::compare_versions(baseline_metrics, current_metrics, "v1.0", "current");
}

void ComprehensiveTestReportingSystem::enable_real_time_reporting(const std::string& websocket_url) {
    RealTimeReporter::start_real_time_reporting(websocket_url);
}

void ComprehensiveTestReportingSystem::disable_real_time_reporting() {
    RealTimeReporter::stop_real_time_reporting();
}

void ComprehensiveTestReportingSystem::broadcast_update(const std::string& update_type, const std::string& data) {
    RealTimeReporter::broadcast_update(update_type, data);
}

void ComprehensiveTestReportingSystem::store_analytics_data(const std::vector<AnalyticsDataPoint>& data_points) {
    std::lock_guard<std::mutex> lock(data_mutex_);

    for (const auto& point : data_points) {
        historical_data_.push_back(point);
    }

    if (automatic_reporting_enabled_) {
        save_historical_data();
    }
}

std::vector<AnalyticsDataPoint> ComprehensiveTestReportingSystem::retrieve_historical_data(
    const std::string& metric_name,
    std::chrono::system_clock::time_point start_time,
    std::chrono::system_clock::time_point end_time) {

    std::lock_guard<std::mutex> lock(data_mutex_);
    std::vector<AnalyticsDataPoint> filtered_data;

    for (const auto& point : historical_data_) {
        if (metric_name.empty() || point.metric_name == metric_name) {
            if (point.timestamp >= start_time && point.timestamp <= end_time) {
                filtered_data.push_back(point);
            }
        }
    }

    return filtered_data;
}

void ComprehensiveTestReportingSystem::schedule_report_generation(std::chrono::hours interval) {
    if (scheduling_active_) {
        cancel_scheduled_reports();
    }

    scheduling_active_ = true;
    initialize_scheduling();

    LOG_INFO("Scheduled report generation every " + std::to_string(interval.count()) + " hours");
}

void ComprehensiveTestReportingSystem::cancel_scheduled_reports() {
    if (scheduling_active_) {
        scheduling_active_ = false;
        scheduling_cv_.notify_all();

        if (scheduling_thread_.joinable()) {
            scheduling_thread_.join();
        }

        LOG_INFO("Scheduled report generation cancelled");
    }
}

void ComprehensiveTestReportingSystem::integrate_with_dashboard(const std::string& dashboard_url) {
    dashboard_url_ = dashboard_url;
    LOG_INFO("Integrated with dashboard: " + dashboard_url);
}

void ComprehensiveTestReportingSystem::integrate_with_analytics_platform(const std::string& platform_api_key) {
    analytics_platform_api_key_ = platform_api_key;
    LOG_INFO("Integrated with analytics platform");
}

// Private methods

void ComprehensiveTestReportingSystem::initialize_output_directory() {
    if (!std::filesystem::exists(output_directory_)) {
        std::filesystem::create_directories(output_directory_);
    }
}

void ComprehensiveTestReportingSystem::initialize_scheduling() {
    scheduling_thread_ = std::thread(&ComprehensiveTestReportingSystem::scheduling_loop, this);
}

std::string ComprehensiveTestReportingSystem::assemble_report_content(
    const ReportGenerationConfig& config,
    const QualityMetricsSummary& metrics,
    const std::vector<TrendAnalysisResult>& trends,
    const ComparativeAnalysisResult& comparison) {

    std::stringstream ss;

    ss << "# " << config.report_title << "\n\n";
    ss << "## Quality Metrics Summary\n\n";
    ss << "- Overall Test Coverage: " << metrics.overall_test_coverage_percent << "%\n";
    ss << "- Test Success Rate: " << metrics.test_success_rate_percent << "%\n";
    ss << "- Performance Score: " << metrics.average_performance_score << "\n";
    ss << "- Code Quality Score: " << metrics.code_quality_score << "\n\n";

    ss << "## Trend Analysis\n\n";
    for (const auto& trend : trends) {
        ss << "- " << trend.metric_name << ": " << trend.trend_direction << " (confidence: " << trend.confidence_level << ")\n";
    }

    ss << "\n## Comparative Analysis\n\n";
    ss << "Overall Improvement Score: " << comparison.overall_improvement_score << "%\n";
    ss << "Assessment: " << comparison.overall_assessment << "\n\n";

    return ss.str();
}

std::vector<std::string> ComprehensiveTestReportingSystem::generate_recommendations(
    const QualityMetricsSummary& metrics,
    const std::vector<TrendAnalysisResult>& trends) {

    std::vector<std::string> recommendations = QualityMetricsCalculator::generate_quality_recommendations(metrics);

    for (const auto& trend : trends) {
        for (const auto& recommendation : trend.recommendations) {
            recommendations.push_back(recommendation);
        }
    }

    return recommendations;
}

void ComprehensiveTestReportingSystem::scheduling_loop() {
    while (scheduling_active_) {
        auto next_report_time = calculate_next_report_time();
        auto now = std::chrono::system_clock::now();

        if (now >= next_report_time) {
            // Generate scheduled report
            auto report_content = generate_comprehensive_report({}, {}, {});
            LOG_INFO("Generated scheduled report");

            // Push to dashboard if configured
            if (!dashboard_url_.empty()) {
                push_to_dashboard(report_content);
            }

            // Reset for next interval
            next_report_time = calculate_next_report_time();
        }

        // Wait until next report time or stop signal
        std::unique_lock<std::mutex> lock(data_mutex_);
        scheduling_cv_.wait_until(lock, next_report_time, [this] { return !scheduling_active_; });
    }
}

std::chrono::system_clock::time_point ComprehensiveTestReportingSystem::calculate_next_report_time() const {
    auto now = std::chrono::system_clock::now();
    auto interval = std::chrono::hours(24); // Default: daily reports
    return now + interval;
}

void ComprehensiveTestReportingSystem::save_historical_data() {
    std::lock_guard<std::mutex> lock(data_mutex_);

    std::string filename = output_directory_ + "/historical_data.json";
    std::ofstream file(filename);

    if (file.is_open()) {
        file << "[";
        for (size_t i = 0; i < historical_data_.size(); ++i) {
            const auto& point = historical_data_[i];
            file << "{\"metric_name\":\"" << point.metric_name << "\",";
            file << "\"value\":" << point.value << ",";
            file << "\"unit\":\"" << point.unit << "\",";
            file << "\"timestamp\":\"" << std::chrono::system_clock::to_time_t(point.timestamp) << "\"}";
            if (i < historical_data_.size() - 1) file << ",";
        }
        file << "]";
        file.close();
    }
}

void ComprehensiveTestReportingSystem::load_historical_data() {
    std::string filename = output_directory_ + "/historical_data.json";
    std::ifstream file(filename);

    if (file.is_open()) {
        // Implementation would parse JSON and populate historical_data_
        file.close();
    }
}

void ComprehensiveTestReportingSystem::cleanup_old_data(std::chrono::hours max_age) {
    std::lock_guard<std::mutex> lock(data_mutex_);

    auto cutoff_time = std::chrono::system_clock::now() - max_age;
    historical_data_.erase(
        std::remove_if(historical_data_.begin(), historical_data_.end(),
            [cutoff_time](const AnalyticsDataPoint& point) {
                return point.timestamp < cutoff_time;
            }),
        historical_data_.end());
}

void ComprehensiveTestReportingSystem::push_to_dashboard(const std::string& dashboard_data) {
    // Implementation would send data to dashboard via HTTP/WebSocket
    LOG_INFO("Pushing data to dashboard: " + dashboard_url_);
}

void ComprehensiveTestReportingSystem::push_to_analytics_platform(const std::vector<AnalyticsDataPoint>& data) {
    // Implementation would send data to analytics platform
    LOG_INFO("Pushing data to analytics platform");
}

std::string ComprehensiveTestReportingSystem::generate_report_filename(const ReportGenerationConfig& config) const {
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    std::tm tm = *std::localtime(&time_t);

    std::stringstream ss;
    ss << output_directory_ << "/report_";
    ss << std::put_time(&tm, "%Y%m%d_%H%M%S");

    switch (config.format) {
        case ReportFormat::HTML: ss << ".html"; break;
        case ReportFormat::JSON: ss << ".json"; break;
        case ReportFormat::XML: ss << ".xml"; break;
        case ReportFormat::CSV: ss << ".csv"; break;
        default: ss << ".txt"; break;
    }

    return ss.str();
}

std::vector<AnalyticsDataPoint> ComprehensiveTestReportingSystem::generate_analytics_data(
    const std::vector<TestExecutionResult>& test_results,
    const std::vector<BenchmarkResult>& benchmark_results) {

    std::vector<AnalyticsDataPoint> analytics_data;
    auto now = std::chrono::system_clock::now();

    // Test success rate
    AnalyticsDataPoint success_rate;
    success_rate.metric_name = "Test Success Rate";
    success_rate.value = QualityMetricsCalculator::calculate_success_rate(test_results);
    success_rate.unit = "%";
    success_rate.timestamp = now;
    success_rate.target_value = 95.0;
    success_rate.threshold_value = 85.0;
    analytics_data.push_back(success_rate);

    // Average performance score
    if (!benchmark_results.empty()) {
        AnalyticsDataPoint performance_score;
        performance_score.metric_name = "Performance Score";
        performance_score.value = QualityMetricsCalculator::calculate_performance_score(benchmark_results);
        performance_score.unit = "score";
        performance_score.timestamp = now;
        performance_score.target_value = 85.0;
        performance_score.threshold_value = 70.0;
        analytics_data.push_back(performance_score);
    }

    return analytics_data;
}

// Global instance
ComprehensiveTestReportingSystem g_test_reporting_system;

// Convenience functions
std::string generate_test_report(const std::vector<TestExecutionResult>& test_results) {
    ReportGenerationConfig config;
    config.format = ReportFormat::HTML;
    config.type = ReportType::UNIT_TEST_REPORT;
    config.report_title = "TurboSnail Test Report";

    return g_test_reporting_system.generate_report(config, test_results, {}, {});
}

std::string generate_performance_report(const std::vector<BenchmarkResult>& benchmark_results) {
    ReportGenerationConfig config;
    config.format = ReportFormat::HTML;
    config.type = ReportType::PERFORMANCE_REPORT;
    config.report_title = "TurboSnail Performance Report";

    return g_test_reporting_system.generate_report(config, {}, benchmark_results, {});
}

std::string generate_quality_report(const QualityMetricsSummary& metrics) {
    ReportGenerationConfig config;
    config.format = ReportFormat::EXECUTIVE_SUMMARY;
    config.type = ReportType::QUALITY_REPORT;
    config.report_title = "TurboSnail Quality Report";

    std::vector<TestExecutionResult> empty_test_results;
    std::vector<BenchmarkResult> empty_benchmark_results;
    std::vector<RegressionDetectionResult> empty_regression_results;

    return g_test_reporting_system.generate_report(config, empty_test_results, empty_benchmark_results, empty_regression_results);
}

bool enable_real_time_reporting(const std::string& websocket_url) {
    g_test_reporting_system.enable_real_time_reporting(websocket_url);
    return true;
}

std::string generate_executive_summary() {
    return g_test_reporting_system.generate_executive_dashboard_report();
}

} // namespace testing
} // namespace turbo_snail