/**
 * @file test_analytics_dashboard.cpp
 * @brief Automated test reporting and analytics dashboard system
 */

#include <gtest/gtest.h>
#include <memory>
#include <chrono>
#include <fstream>
#include <map>
#include <vector>
#include <algorithm>
#include <numeric>
#include <iomanip>

#include "../testing_framework.hpp"
#include "../comprehensive_qa_framework.hpp"

using namespace turbo_snail;

namespace {
    class TestAnalyticsDashboard : public ::testing::Test {
    protected:
        void SetUp() override {
            dashboard_ = std::make_unique<TestAnalyticsDashboard>();
            setup_test_data();
        }

        void TearDown() override {
            generate_dashboard_report();
            dashboard_.reset();
        }

        void setup_test_data() {
            // Generate comprehensive test results data
            generate_unit_test_results();
            generate_integration_test_results();
            generate_performance_test_results();
            generate_memory_test_results();
            generate_security_test_results();
        }

        void generate_unit_test_results() {
            std::vector<std::string> test_modules = {
                "Engine", "Input", "Output", "Config", "Utils", "GPU"
            };

            for (const auto& module : test_modules) {
                TestSuiteResult result;
                result.suite_name = module + " Unit Tests";
                result.level = QALevel::UNIT;
                result.priority = TestPriority::CRITICAL;
                result.total_tests = 50 + rand() % 100;
                result.passed_tests = result.total_tests - (rand() % 5);
                result.failed_tests = result.total_tests - result.passed_tests;
                result.pass_rate = (result.passed_tests * 100.0) / result.total_tests;
                result.execution_time = std::chrono::milliseconds(100 + rand() % 1000);
                result.passed_quality_gates = result.pass_rate >= 95.0;

                unit_test_results_.push_back(result);
            }
        }

        void generate_integration_test_results() {
            std::vector<std::string> integration_scenarios = {
                "Input-Engine Integration", "Engine-Output Integration",
                "Multi-format Processing", "Material-Printer Integration",
                "Concurrent Operations", "Error Handling"
            };

            for (const auto& scenario : integration_scenarios) {
                TestSuiteResult result;
                result.suite_name = scenario;
                result.level = QALevel::INTEGRATION;
                result.priority = TestPriority::HIGH;
                result.total_tests = 10 + rand() % 20;
                result.passed_tests = result.total_tests - (rand() % 3);
                result.failed_tests = result.total_tests - result.passed_tests;
                result.pass_rate = (result.passed_tests * 100.0) / result.total_tests;
                result.execution_time = std::chrono::milliseconds(500 + rand() % 2000);
                result.passed_quality_gates = result.pass_rate >= 90.0;

                integration_test_results_.push_back(result);
            }
        }

        void generate_performance_test_results() {
            std::vector<std::string> performance_tests = {
                "Small Model Slicing", "Large Model Processing",
                "Memory Usage Profiling", "Multi-threading Performance",
                "Algorithm Efficiency", "Scalability Analysis"
            };

            for (const auto& test : performance_tests) {
                TestSuiteResult result;
                result.suite_name = test;
                result.level = QALevel::PERFORMANCE;
                result.priority = TestPriority::HIGH;
                result.total_tests = 5 + rand() % 10;
                result.passed_tests = result.total_tests - (rand() % 2);
                result.failed_tests = result.total_tests - result.passed_tests;
                result.pass_rate = (result.passed_tests * 100.0) / result.total_tests;
                result.execution_time = std::chrono::milliseconds(1000 + rand() % 5000);
                result.passed_quality_gates = result.pass_rate >= 85.0;

                // Add performance-specific metrics
                result.performance_regression_detected = (rand() % 100) < 10; // 10% chance
                if (result.performance_regression_detected) {
                    result.performance_issues.push_back("Performance regression detected");
                }

                performance_test_results_.push_back(result);
            }
        }

        void generate_memory_test_results() {
            std::vector<std::string> memory_tests = {
                "Memory Leak Detection", "Memory Pool Efficiency",
                "Concurrent Operations Memory", "Long-running Stability",
                "Edge Case Handling", "Memory Fragmentation"
            };

            for (const auto& test : memory_tests) {
                TestSuiteResult result;
                result.suite_name = test;
                result.level = QALevel::MEMORY;
                result.priority = TestPriority::HIGH;
                result.total_tests = 3 + rand() % 7;
                result.passed_tests = result.total_tests - (rand() % 2);
                result.failed_tests = result.total_tests - result.passed_tests;
                result.pass_rate = (result.passed_tests * 100.0) / result.total_tests;
                result.execution_time = std::chrono::milliseconds(2000 + rand() % 3000);
                result.passed_quality_gates = result.pass_rate >= 95.0;

                memory_test_results_.push_back(result);
            }
        }

        void generate_security_test_results() {
            std::vector<std::string> security_tests = {
                "Input Validation", "Buffer Overflow", "CodeQL Analysis",
                "Static Analysis", "Dependency Scanning", "Access Control"
            };

            for (const auto& test : security_tests) {
                TestSuiteResult result;
                result.suite_name = test;
                result.level = QALevel::SECURITY;
                result.priority = TestPriority::CRITICAL;
                result.total_tests = 5 + rand() % 15;
                result.passed_tests = result.total_tests - (rand() % 1); // Security tests should rarely fail
                result.failed_tests = result.total_tests - result.passed_tests;
                result.pass_rate = (result.passed_tests * 100.0) / result.total_tests;
                result.execution_time = std::chrono::milliseconds(500 + rand() % 1500);
                result.passed_quality_gates = result.pass_rate >= 100.0; // Security requires 100% pass rate

                // Add security-specific metrics
                result.security_vulnerabilities = result.failed_tests;
                result.critical_vulnerabilities = (rand() % 100) < 5 ? result.failed_tests : 0; // 5% chance

                security_test_results_.push_back(result);
            }
        }

        void generate_dashboard_report() {
            auto overall_report = dashboard_->generate_overall_report(
                unit_test_results_, integration_test_results_, performance_test_results_,
                memory_test_results_, security_test_results_
            );

            dashboard_->save_html_report(overall_report, "test_analytics_dashboard.html");
            dashboard_->save_json_report(overall_report, "test_analytics_dashboard.json");
        }

        struct TestAnalyticsDashboard {
            struct TestMetrics {
                size_t total_tests = 0;
                size_t passed_tests = 0;
                size_t failed_tests = 0;
                double pass_rate = 0.0;
                std::chrono::milliseconds total_execution_time{0};
                size_t quality_gates_passed = 0;
                size_t critical_issues = 0;
            };

            struct ModuleMetrics {
                std::string module_name;
                TestMetrics metrics;
                double trend = 0.0; // Performance trend
                std::vector<std::string> recommendations;
            };

            QAReport generate_overall_report(
                const std::vector<TestSuiteResult>& unit_results,
                const std::vector<TestSuiteResult>& integration_results,
                const std::vector<TestSuiteResult>& performance_results,
                const std::vector<TestSuiteResult>& memory_results,
                const std::vector<TestSuiteResult>& security_results
            ) {
                QAReport report;
                report.report_id = "QA_DASHBOARD_" + std::to_string(std::chrono::system_clock::now().time_since_epoch().count());
                report.generated_at = std::chrono::system_clock::now();
                report.project_version = "1.0.0";
                report.build_configuration = "Release";

                // Aggregate all results
                std::vector<TestSuiteResult> all_results = unit_results;
                all_results.insert(all_results.end(), integration_results.begin(), integration_results.end());
                all_results.insert(all_results.end(), performance_results.begin(), performance_results.end());
                all_results.insert(all_results.end(), memory_results.begin(), memory_results.end());
                all_results.insert(all_results.end(), security_results.begin(), security_results.end());

                // Calculate overall metrics
                for (const auto& result : all_results) {
                    report.total_tests += result.total_tests;
                    report.passed_tests += result.passed_tests;
                    report.failed_tests += result.failed_tests;
                    report.total_test_time += std::chrono::duration_cast<std::chrono::seconds>(result.execution_time);
                    report.suite_results.push_back(result);

                    if (!result.passed_quality_gates) {
                        report.critical_issues.push_back(result.suite_name + " failed quality gates");
                    }

                    if (result.security_vulnerabilities > 0) {
                        report.total_vulnerabilities += result.security_vulnerabilities;
                        if (result.critical_vulnerabilities > 0) {
                            report.critical_vulnerabilities += result.critical_vulnerabilities;
                        }
                    }

                    if (result.performance_regression_detected) {
                        report.performance_regression = true;
                    }
                }

                if (report.total_tests > 0) {
                    report.overall_pass_rate = (report.passed_tests * 100.0) / report.total_tests;
                }

                // Calculate quality score
                report.overall_quality_score = calculate_quality_score(all_results);
                report.release_ready = assess_release_readiness(report);
                report.recommendations = generate_recommendations(report);

                // Calculate estimated code coverage (simulated)
                report.overall_code_coverage = estimate_code_coverage(unit_results);

                return report;
            }

            void save_html_report(const QAReport& report, const std::string& filename) {
                std::ofstream file(filename);
                if (!file.is_open()) return;

                file << generate_html_dashboard(report);
                file.close();
            }

            void save_json_report(const QAReport& report, const std::string& filename) {
                std::ofstream file(filename);
                if (!file.is_open()) return;

                file << generate_json_report(report);
                file.close();
            }

        private:
            double calculate_quality_score(const std::vector<TestSuiteResult>& results) {
                if (results.empty()) return 0.0;

                double total_weight = 0.0;
                double weighted_score = 0.0;

                for (const auto& result : results) {
                    double weight = get_priority_weight(result.priority);
                    double score = result.passed_quality_gates ? result.pass_rate : 0.0;
                    weighted_score += score * weight;
                    total_weight += weight;
                }

                return total_weight > 0 ? weighted_score / total_weight : 0.0;
            }

            double get_priority_weight(TestPriority priority) {
                switch (priority) {
                    case TestPriority::CRITICAL: return 3.0;
                    case TestPriority::HIGH: return 2.0;
                    case TestPriority::MEDIUM: return 1.0;
                    case TestPriority::LOW: return 0.5;
                    case TestPriority::MAINTENANCE: return 0.2;
                    default: return 1.0;
                }
            }

            bool assess_release_readiness(const QAReport& report) {
                // Check critical requirements
                if (report.overall_pass_rate < 90.0) return false;
                if (report.critical_vulnerabilities > 0) return false;
                if (report.performance_regression) return false;
                if (report.overall_quality_score < 85.0) return false;

                // Check that all critical tests passed
                for (const auto& suite : report.suite_results) {
                    if (suite.priority == TestPriority::CRITICAL && !suite.passed_quality_gates) {
                        return false;
                    }
                }

                return true;
            }

            std::vector<std::string> generate_recommendations(const QAReport& report) {
                std::vector<std::string> recommendations;

                // Overall quality recommendations
                if (report.overall_pass_rate < 95.0) {
                    recommendations.push_back("Improve overall test pass rate to 95% or higher");
                }

                if (report.overall_quality_score < 90.0) {
                    recommendations.push_back("Focus on improving test quality and coverage");
                }

                // Performance recommendations
                if (report.performance_regression) {
                    recommendations.push_back("Investigate and resolve performance regressions");
                }

                // Security recommendations
                if (report.critical_vulnerabilities > 0) {
                    recommendations.push_back("Address critical security vulnerabilities immediately");
                }

                if (report.total_vulnerabilities > 0) {
                    recommendations.push_back("Review and fix all security vulnerabilities");
                }

                // Coverage recommendations
                if (report.overall_code_coverage < 85.0) {
                    recommendations.push_back("Increase code coverage to 85% or higher");
                }

                return recommendations;
            }

            double estimate_code_coverage(const std::vector<TestSuiteResult>& unit_results) {
                // Simulate code coverage based on unit test results
                double base_coverage = 70.0; // Base coverage
                double bonus = 0.0;

                for (const auto& result : unit_results) {
                    if (result.pass_rate >= 95.0) {
                        bonus += 2.0;
                    } else if (result.pass_rate >= 90.0) {
                        bonus += 1.0;
                    }
                }

                return std::min(95.0, base_coverage + bonus);
            }

            std::string generate_html_dashboard(const QAReport& report) {
                std::ostringstream oss;

                oss << R"(<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>TurboSnail Test Analytics Dashboard</title>
    <style>
        body { font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif; margin: 0; padding: 20px; background-color: #f5f5f5; }
        .header { background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); color: white; padding: 30px; border-radius: 10px; margin-bottom: 30px; box-shadow: 0 4px 6px rgba(0,0,0,0.1); }
        .header h1 { margin: 0; font-size: 2.5em; font-weight: 300; }
        .header p { margin: 10px 0 0 0; opacity: 0.9; }
        .metrics-grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(250px, 1fr)); gap: 20px; margin-bottom: 30px; }
        .metric-card { background: white; padding: 25px; border-radius: 10px; box-shadow: 0 2px 10px rgba(0,0,0,0.1); text-align: center; transition: transform 0.3s ease; }
        .metric-card:hover { transform: translateY(-5px); }
        .metric-value { font-size: 2.5em; font-weight: bold; margin: 10px 0; }
        .metric-label { color: #666; font-size: 0.9em; text-transform: uppercase; letter-spacing: 1px; }
        .success { color: #27ae60; }
        .warning { color: #f39c12; }
        .danger { color: #e74c3c; }
        .info { color: #3498db; }
        .chart-container { background: white; padding: 30px; border-radius: 10px; box-shadow: 0 2px 10px rgba(0,0,0,0.1); margin-bottom: 30px; }
        .chart-title { font-size: 1.3em; font-weight: 600; margin-bottom: 20px; color: #333; }
        .test-table { width: 100%; border-collapse: collapse; background: white; border-radius: 10px; overflow: hidden; box-shadow: 0 2px 10px rgba(0,0,0,0.1); }
        .test-table th { background: #34495e; color: white; padding: 15px; text-align: left; font-weight: 600; }
        .test-table td { padding: 15px; border-bottom: 1px solid #eee; }
        .test-table tr:hover { background-color: #f8f9fa; }
        .status-badge { padding: 5px 10px; border-radius: 20px; font-size: 0.8em; font-weight: 600; text-transform: uppercase; }
        .status-passed { background-color: #d4edda; color: #155724; }
        .status-failed { background-color: #f8d7da; color: #721c24; }
        .progress-bar { width: 100%; height: 20px; background-color: #e0e0e0; border-radius: 10px; overflow: hidden; margin: 10px 0; }
        .progress-fill { height: 100%; background: linear-gradient(90deg, #27ae60, #2ecc71); transition: width 0.3s ease; }
        .recommendations { background: white; padding: 30px; border-radius: 10px; box-shadow: 0 2px 10px rgba(0,0,0,0.1); }
        .recommendations h3 { color: #333; margin-bottom: 20px; }
        .recommendations ul { list-style: none; padding: 0; }
        .recommendations li { padding: 10px 0; border-bottom: 1px solid #eee; position: relative; padding-left: 30px; }
        .recommendations li:before { content: "⚠️"; position: absolute; left: 0; top: 10px; }
    </style>
</head>
<body>
    <div class="header">
        <h1>🚀 TurboSnail Test Analytics Dashboard</h1>
        <p>Comprehensive Testing & Quality Assurance Metrics</p>
        <p>Generated: " << std::put_time(std::localtime(&std::chrono::system_clock::to_time_t(report.generated_at)), "%Y-%m-%d %H:%M:%S") << R"(</p>
    </div>

    <div class="metrics-grid">)";

                // Add metric cards
                oss << generate_metric_card("Total Tests", std::to_string(report.total_tests), "#3498db");
                oss << generate_metric_card("Pass Rate", std::to_string(static_cast<int>(report.overall_pass_rate)) + "%", report.overall_pass_rate >= 90.0 ? "#27ae60" : "#f39c12");
                oss << generate_metric_card("Quality Score", std::to_string(static_cast<int>(report.overall_quality_score)) + "/100", report.overall_quality_score >= 85.0 ? "#27ae60" : "#e74c3c");
                oss << generate_metric_card("Code Coverage", std::to_string(static_cast<int>(report.overall_code_coverage)) + "%", report.overall_code_coverage >= 85.0 ? "#27ae60" : "#f39c12");
                oss << generate_metric_card("Critical Issues", std::to_string(report.critical_issues.size()), report.critical_issues.empty() ? "#27ae60" : "#e74c3c");
                oss << generate_metric_card("Release Ready", report.release_ready ? "✅ YES" : "❌ NO", report.release_ready ? "#27ae60" : "#e74c3c");

                oss << R"(</div>

    <div class="chart-container">
        <div class="chart-title">📊 Test Suite Results</div>
        <table class="test-table">
            <thead>
                <tr>
                    <th>Test Suite</th>
                    <th>Level</th>
                    <th>Priority</th>
                    <th>Tests</th>
                    <th>Pass Rate</th>
                    <th>Execution Time</th>
                    <th>Status</th>
                </tr>
            </thead>
            <tbody>)";

                for (const auto& suite : report.suite_results) {
                    oss << "<tr>";
                    oss << "<td>" << suite.suite_name << "</td>";
                    oss << "<td>" << get_level_string(suite.level) << "</td>";
                    oss << "<td>" << get_priority_string(suite.priority) << "</td>";
                    oss << "<td>" << suite.passed_tests << "/" << suite.total_tests << "</td>";
                    oss << "<td>" << generate_progress_bar(suite.pass_rate) << " " << std::fixed << std::setprecision(1) << suite.pass_rate << "%</td>";
                    oss << "<td>" << std::chrono::duration_cast<std::chrono::milliseconds>(suite.execution_time).count() << "ms</td>";
                    oss << "<td><span class='status-badge " << (suite.passed_quality_gates ? "status-passed" : "status-failed") << "'>"
                         << (suite.passed_quality_gates ? "PASSED" : "FAILED") << "</span></td>";
                    oss << "</tr>";
                }

                oss << R"(</tbody>
        </table>
    </div>)";

                if (!report.recommendations.empty()) {
                    oss << R"(
    <div class="recommendations">
        <h3>🎯 Recommendations</h3>
        <ul>)";
                    for (const auto& rec : report.recommendations) {
                        oss << "<li>" << rec << "</li>";
                    }
                    oss << "</ul>\n    </div>";
                }

                oss << R"(
    <script>
        // Add some interactivity
        document.addEventListener('DOMContentLoaded', function() {
            // Animate progress bars
            const progressBars = document.querySelectorAll('.progress-fill');
            progressBars.forEach(bar => {
                const width = bar.style.width;
                bar.style.width = '0%';
                setTimeout(() => {
                    bar.style.width = width;
                }, 100);
            });
        });
    </script>
</body>
</html>)";

                return oss.str();
            }

            std::string generate_json_report(const QAReport& report) {
                std::ostringstream oss;
                oss << std::fixed << std::setprecision(2);

                oss << "{\n";
                oss << "  \"dashboard_id\": \"" << report.report_id << "\",\n";
                oss << "  \"generated_at\": \"" << std::chrono::system_clock::to_time_t(report.generated_at) << "\",\n";
                oss << "  \"project_version\": \"" << report.project_version << "\",\n";
                oss << "  \"summary\": {\n";
                oss << "    \"total_tests\": " << report.total_tests << ",\n";
                oss << "    \"passed_tests\": " << report.passed_tests << ",\n";
                oss << "    \"failed_tests\": " << report.failed_tests << ",\n";
                oss << "    \"overall_pass_rate\": " << report.overall_pass_rate << ",\n";
                oss << "    \"overall_quality_score\": " << report.overall_quality_score << ",\n";
                oss << "    \"code_coverage\": " << report.overall_code_coverage << ",\n";
                oss << "    \"release_ready\": " << (report.release_ready ? "true" : "false") << ",\n";
                oss << "    \"total_execution_time_seconds\": " << report.total_test_time.count() << "\n";
                oss << "  },\n";
                oss << "  \"quality_metrics\": {\n";
                oss << "    \"total_vulnerabilities\": " << report.total_vulnerabilities << ",\n";
                oss << "    \"critical_vulnerabilities\": " << report.critical_vulnerabilities << ",\n";
                oss << "    \"performance_regression_detected\": " << (report.performance_regression ? "true" : "false") << "\n";
                oss << "  },\n";
                oss << "  \"test_suites\": [\n";

                for (size_t i = 0; i < report.suite_results.size(); ++i) {
                    const auto& suite = report.suite_results[i];
                    if (i > 0) oss << ",\n";
                    oss << "    {\n";
                    oss << "      \"name\": \"" << suite.suite_name << "\",\n";
                    oss << "      \"level\": \"" << get_level_string(suite.level) << "\",\n";
                    oss << "      \"priority\": \"" << get_priority_string(suite.priority) << "\",\n";
                    oss << "      \"total_tests\": " << suite.total_tests << ",\n";
                    oss << "      \"passed_tests\": " << suite.passed_tests << ",\n";
                    oss << "      \"failed_tests\": " << suite.failed_tests << ",\n";
                    oss << "      \"pass_rate\": " << suite.pass_rate << ",\n";
                    oss << "      \"execution_time_ms\": " << std::chrono::duration_cast<std::chrono::milliseconds>(suite.execution_time).count() << ",\n";
                    oss << "      \"passed_quality_gates\": " << (suite.passed_quality_gates ? "true" : "false") << "\n";
                    oss << "    }";
                }

                oss << "\n  ],\n";
                oss << "  \"critical_issues\": [";
                for (size_t i = 0; i < report.critical_issues.size(); ++i) {
                    if (i > 0) oss << ",";
                    oss << "\"" << report.critical_issues[i] << "\"";
                }
                oss << "],\n";
                oss << "  \"recommendations\": [";
                for (size_t i = 0; i < report.recommendations.size(); ++i) {
                    if (i > 0) oss << ",";
                    oss << "\"" << report.recommendations[i] << "\"";
                }
                oss << "]\n";
                oss << "}";

                return oss.str();
            }

            std::string generate_metric_card(const std::string& label, const std::string& value, const std::string& color) {
                std::ostringstream oss;
                oss << "<div class='metric-card'>";
                oss << "<div class='metric-label'>" << label << "</div>";
                oss << "<div class='metric-value' style='color: " << color << "'>" << value << "</div>";
                oss << "</div>";
                return oss.str();
            }

            std::string generate_progress_bar(double percentage) {
                std::ostringstream oss;
                oss << "<div class='progress-bar'><div class='progress-fill' style='width: " << percentage << "%'></div></div>";
                return oss.str();
            }

            std::string get_level_string(QALevel level) {
                switch (level) {
                    case QALevel::UNIT: return "Unit";
                    case QALevel::INTEGRATION: return "Integration";
                    case QALevel::PERFORMANCE: return "Performance";
                    case QALevel::MEMORY: return "Memory";
                    case QALevel::SECURITY: return "Security";
                    case QALevel::SYSTEM: return "System";
                    default: return "Unknown";
                }
            }

            std::string get_priority_string(TestPriority priority) {
                switch (priority) {
                    case TestPriority::CRITICAL: return "Critical";
                    case TestPriority::HIGH: return "High";
                    case TestPriority::MEDIUM: return "Medium";
                    case TestPriority::LOW: return "Low";
                    case TestPriority::MAINTENANCE: return "Maintenance";
                    default: return "Unknown";
                }
            }
        };

        std::unique_ptr<TestAnalyticsDashboard> dashboard_;

        std::vector<TestSuiteResult> unit_test_results_;
        std::vector<TestSuiteResult> integration_test_results_;
        std::vector<TestSuiteResult> performance_test_results_;
        std::vector<TestSuiteResult> memory_test_results_;
        std::vector<TestSuiteResult> security_test_results_;
    };

    // Test dashboard generation
    TEST_F(TestAnalyticsDashboard, GenerateComprehensiveDashboard) {
        std::cout << "Generating comprehensive test analytics dashboard...\n";

        // Generate the overall report
        auto overall_report = dashboard_->generate_overall_report(
            unit_test_results_, integration_test_results_, performance_test_results_,
            memory_test_results_, security_test_results_
        );

        // Validate report structure
        EXPECT_GT(overall_report.total_tests, 0);
        EXPECT_GT(overall_report.passed_tests, 0);
        EXPECT_GE(overall_report.overall_pass_rate, 0.0);
        EXPECT_LE(overall_report.overall_pass_rate, 100.0);
        EXPECT_GE(overall_report.overall_quality_score, 0.0);
        EXPECT_LE(overall_report.overall_quality_score, 100.0);
        EXPECT_FALSE(overall_report.suite_results.empty());

        std::cout << "Dashboard generated successfully:\n";
        std::cout << "  Total Tests: " << overall_report.total_tests << "\n";
        std::cout << "  Pass Rate: " << std::fixed << std::setprecision(1) << overall_report.overall_pass_rate << "%\n";
        std::cout << "  Quality Score: " << overall_report.overall_quality_score << "/100\n";
        std::cout << "  Release Ready: " << (overall_report.release_ready ? "YES" : "NO") << "\n";
    }

    // Test HTML report generation
    TEST_F(TestAnalyticsDashboard, HtmlReportGeneration) {
        auto overall_report = dashboard_->generate_overall_report(
            unit_test_results_, integration_test_results_, performance_test_results_,
            memory_test_results_, security_test_results_
        );

        dashboard_->save_html_report(overall_report, "test_dashboard.html");

        // Verify HTML file was created
        std::ifstream html_file("test_dashboard.html");
        ASSERT_TRUE(html_file.is_open());

        std::string html_content((std::istreambuf_iterator<char>(html_file)),
                                std::istreambuf_iterator<char>());
        html_file.close();

        // Check for key HTML elements
        EXPECT_TRUE(html_content.find("TurboSnail Test Analytics Dashboard") != std::string::npos);
        EXPECT_TRUE(html_content.find("<!DOCTYPE html>") != std::string::npos);
        EXPECT_TRUE(html_content.find("</html>") != std::string::npos);
        EXPECT_TRUE(html_content.find("Total Tests") != std::string::npos);
        EXPECT_TRUE(html_content.find("Pass Rate") != std::string::npos);

        std::cout << "HTML report generated successfully\n";
    }

    // Test JSON report generation
    TEST_F(TestAnalyticsDashboard, JsonReportGeneration) {
        auto overall_report = dashboard_->generate_overall_report(
            unit_test_results_, integration_test_results_, performance_test_results_,
            memory_test_results_, security_test_results_
        );

        dashboard_->save_json_report(overall_report, "test_dashboard.json");

        // Verify JSON file was created
        std::ifstream json_file("test_dashboard.json");
        ASSERT_TRUE(json_file.is_open());

        std::string json_content((std::istreambuf_iterator<char>(json_file),
                                std::istreambuf_iterator<char>());
        json_file.close();

        // Check for key JSON elements
        EXPECT_TRUE(json_content.find("\"dashboard_id\"") != std::string::npos);
        EXPECT_TRUE(json_content.find("\"summary\"") != std::string::npos);
        EXPECT_TRUE(json_content.find("\"test_suites\"") != std::string::npos);
        EXPECT_TRUE(json_content.find("\"total_tests\"") != std::string::npos);
        EXPECT_TRUE(json_content.find("\"overall_pass_rate\"") != std::string::npos);

        std::cout << "JSON report generated successfully\n";
    }

    // Test metrics calculation
    TEST_F(TestAnalyticsDashboard, MetricsCalculation) {
        auto overall_report = dashboard_->generate_overall_report(
            unit_test_results_, integration_test_results_, performance_test_results_,
            memory_test_results_, security_test_results_
        );

        // Verify metrics are calculated correctly
        size_t expected_total = 0;
        size_t expected_passed = 0;

        for (const auto& suite : unit_test_results_) {
            expected_total += suite.total_tests;
            expected_passed += suite.passed_tests;
        }
        // Add other test categories...

        EXPECT_EQ(overall_report.total_tests, expected_total); // This will be updated when we include all categories
        EXPECT_EQ(overall_report.passed_tests, expected_passed);
        EXPECT_DOUBLE_EQ(overall_report.overall_pass_rate, (expected_passed * 100.0) / expected_total);

        std::cout << "Metrics calculation verified\n";
    }

    // Test recommendations generation
    TEST_F(TestAnalyticsDashboard, RecommendationsGeneration) {
        // Create a scenario that should trigger recommendations
        TestSuiteResult poor_result;
        poor_result.suite_name = "Poor Performing Tests";
        poor_result.total_tests = 100;
        poor_result.passed_tests = 80; // 80% pass rate
        poor_result.pass_rate = 80.0;
        poor_result.passed_quality_gates = false;
        poor_result.priority = TestPriority::HIGH;

        std::vector<TestSuiteResult> poor_results = {poor_result};

        auto report = dashboard_->generate_overall_report(
            poor_results, {}, {}, {}, {}
        );

        // Should have recommendations for poor performance
        EXPECT_FALSE(report.recommendations.empty());

        // Check for specific recommendations
        bool has_improvement_recommendation = false;
        for (const auto& rec : report.recommendations) {
            if (rec.find("pass rate") != std::string::npos) {
                has_improvement_recommendation = true;
                break;
            }
        }

        EXPECT_TRUE(has_improvement_recommendation);
        std::cout << "Recommendations generation working correctly\n";
    }

    // Test release readiness assessment
    TEST_F(TestAnalyticsDashboard, ReleaseReadinessAssessment) {
        // Test with good results (should be release ready)
        TestSuiteResult good_result;
        good_result.suite_name = "Good Tests";
        good_result.total_tests = 100;
        good_result.passed_tests = 98;
        good_result.pass_rate = 98.0;
        good_result.passed_quality_gates = true;
        good_result.priority = TestPriority::CRITICAL;

        auto good_report = dashboard_->generate_overall_report(
            {good_result}, {}, {}, {}, {}
        );

        EXPECT_TRUE(good_report.release_ready);

        // Test with poor results (should not be release ready)
        TestSuiteResult bad_result;
        bad_result.suite_name = "Bad Tests";
        bad_result.total_tests = 100;
        bad_result.passed_tests = 85;
        bad_result.pass_rate = 85.0;
        bad_result.passed_quality_gates = false;
        bad_result.priority = TestPriority::CRITICAL;

        auto bad_report = dashboard_->generate_overall_report(
            {bad_result}, {}, {}, {}, {}
        );

        EXPECT_FALSE(bad_report.release_ready);

        std::cout << "Release readiness assessment working correctly\n";
    }

} // anonymous namespace