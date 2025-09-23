/**
 * @file system_diagnostics.hpp
 * @brief System diagnostics and testing utilities for TurboSnail UI
 *
 * Provides comprehensive diagnostics for testing UI components and system functionality.
 */

#pragma once

#include <imgui.h>
#include <string>
#include <vector>
#include <chrono>
#include <functional>

namespace turbo_snail {
namespace gui {
namespace diagnostics {

/**
 * @brief Test result
 */
struct TestResult {
    std::string name;
    bool passed = true;
    std::string message;
    std::chrono::steady_clock::time_point timestamp;
    float duration_ms = 0.0f;
};

/**
 * @brief System component status
 */
struct ComponentStatus {
    std::string name;
    bool is_initialized = false;
    bool is_functional = false;
    std::string status_message;
    float memory_usage_mb = 0.0f;
    int error_count = 0;
    int warning_count = 0;
};

/**
 * @brief Performance metrics
 */
struct PerformanceMetrics {
    float fps = 0.0f;
    float frame_time_ms = 0.0f;
    float cpu_usage_percent = 0.0f;
    float memory_usage_mb = 0.0f;
    int triangle_count = 0;
    int vertex_count = 0;
    int ui_element_count = 0;
    std::chrono::steady_clock::time_point last_update;
};

/**
 * @brief System diagnostics manager
 */
class SystemDiagnostics {
public:
    SystemDiagnostics();
    ~SystemDiagnostics();

    // Main testing interface
    void run_all_tests();
    void run_component_tests();
    void run_performance_tests();
    void run_integration_tests();
    void run_visual_tests();

    // Test management
    void add_test(const std::string& name, std::function<bool()> test_function);
    void remove_test(const std::string& name);
    void clear_tests();
    const std::vector<TestResult>& get_test_results() const { return test_results_; }

    // Component status monitoring
    void update_component_status(const std::string& name, bool is_initialized, bool is_functional, const std::string& message = "");
    const std::vector<ComponentStatus>& get_component_status() const { return component_status_; }
    void clear_component_status();

    // Performance monitoring
    void update_performance_metrics(const PerformanceMetrics& metrics);
    const PerformanceMetrics& get_current_metrics() const { return current_metrics_; }
    const std::vector<PerformanceMetrics>& get_metrics_history() const { return metrics_history_; }
    void clear_metrics_history();

    // Validation and checking
    bool validate_system_state();
    std::vector<std::string> get_system_issues() const;
    bool check_component_dependencies();
    bool check_resource_availability();

    // Reporting
    void generate_test_report();
    void generate_performance_report();
    void generate_system_health_report();
    void export_reports(const std::string& directory);

    // UI rendering
    void render_diagnostics_window();
    void render_performance_monitor();
    void render_component_status_panel();
    void render_test_results_panel();

    // Configuration
    void set_auto_run_tests(bool enable) { auto_run_tests_ = enable; }
    void set_test_interval_ms(int interval) { test_interval_ms_ = interval; }
    void set_performance_monitoring(bool enable) { enable_performance_monitoring_ = enable; }
    void set_detailed_logging(bool enable) { enable_detailed_logging_ = enable; }

    // Data access
    int get_total_tests() const { return total_tests_; }
    int get_passed_tests() const { return passed_tests_; }
    int get_failed_tests() const { return failed_tests_; }
    float get_success_rate() const;

private:
    // Test data
    std::vector<std::pair<std::string, std::function<bool()>>> test_functions_;
    std::vector<TestResult> test_results_;

    // Component status
    std::vector<ComponentStatus> component_status_;

    // Performance data
    PerformanceMetrics current_metrics_;
    std::vector<PerformanceMetrics> metrics_history_;
    static const size_t MAX_METRICS_HISTORY = 100;

    // Test statistics
    int total_tests_ = 0;
    int passed_tests_ = 0;
    int failed_tests_ = 0;

    // Configuration
    bool auto_run_tests_ = false;
    int test_interval_ms_ = 5000;  // 5 seconds
    bool enable_performance_monitoring_ = true;
    bool enable_detailed_logging_ = false;

    // Timing
    std::chrono::steady_clock::time_point last_test_run_;
    std::chrono::steady_clock::time_point last_metrics_update_;

    // Internal methods
    void run_single_test(const std::string& name, std::function<bool()> test_function);
    TestResult create_test_result(const std::string& name, bool passed, const std::string& message, float duration);
    void update_test_statistics();
    void check_test_interval();
    void log_test_result(const TestResult& result);
    void log_performance_metrics(const PerformanceMetrics& metrics);

    // Validation helpers
    bool validate_ui_components();
    bool validate_rendering_system();
    bool validate_input_system();
    bool validate_memory_usage();
    bool validate_performance_limits();

    // Test helpers
    void test_theme_manager();
    void test_ribbon_system();
    void test_metrics_panel();
    void test_settings_panel();
    void test_model_viewer();
    void test_configuration_system();

    // Rendering helpers
    void render_test_summary();
    void render_performance_charts();
    void render_component_list();
    void render_test_log();
    void render_system_info();
};

/**
 * @brief Quick test runner widget
 */
class QuickTestWidget {
public:
    QuickTestWidget();
    ~QuickTestWidget();

    void render();
    void set_diagnostics_manager(SystemDiagnostics* manager) { diagnostics_manager_ = manager; }

private:
    SystemDiagnostics* diagnostics_manager_ = nullptr;
    bool show_details_ = false;
    std::string selected_test_category_;
    int selected_test_index_ = 0;

    void render_test_buttons();
    void render_test_progress();
    void render_test_details();
    void render_test_categories();
};

/**
 * @brief Performance monitor widget
 */
class PerformanceMonitorWidget {
public:
    PerformanceMonitorWidget();
    ~PerformanceMonitorWidget();

    void render(const PerformanceMetrics& metrics);
    void set_history_size(size_t size) { max_history_size_ = size; }
    void set_update_interval_ms(int interval) { update_interval_ms_ = interval; }

private:
    size_t max_history_size_ = 60;
    int update_interval_ms_ = 1000;
    std::vector<PerformanceMetrics> fps_history_;
    std::vector<PerformanceMetrics> frame_time_history_;
    std::vector<PerformanceMetrics> memory_history_;
    std::chrono::steady_clock::time_point last_update_;

    void render_fps_chart();
    void render_frame_time_chart();
    void render_memory_chart();
    void render_performance_stats();
    void render_performance_warnings();
    void update_history(const PerformanceMetrics& metrics);
};

/**
 * @brief Component health widget
 */
class ComponentHealthWidget {
public:
    ComponentHealthWidget();
    ~ComponentHealthWidget();

    void render(const std::vector<ComponentStatus>& components);
    void set_compact_mode(bool compact) { compact_mode_ = compact; }

private:
    bool compact_mode_ = false;

    void render_component_grid(const std::vector<ComponentStatus>& components);
    void render_component_list(const std::vector<ComponentStatus>& components);
    void render_component_status(const ComponentStatus& component);
    ImVec4 get_status_color(bool is_initialized, bool is_functional) const;
    std::string get_status_icon(bool is_initialized, bool is_functional) const;
};

} // namespace diagnostics
} // namespace gui
} // namespace turbo_snail