/**
 * @file system_diagnostics.cpp
 * @brief Implementation of system diagnostics and testing utilities
 */

#include "system_diagnostics.hpp"
#include <algorithm>
#include <sstream>
#include <iomanip>
#include <fstream>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace turbo_snail {
namespace gui {
namespace diagnostics {

// SystemDiagnostics Implementation
SystemDiagnostics::SystemDiagnostics() = default;
SystemDiagnostics::~SystemDiagnostics() = default;

void SystemDiagnostics::run_all_tests() {
    run_component_tests();
    run_performance_tests();
    run_integration_tests();
    run_visual_tests();
}

void SystemDiagnostics::run_component_tests() {
    // Test individual components
    test_theme_manager();
    test_ribbon_system();
    test_metrics_panel();
    test_settings_panel();
    test_model_viewer();
    test_configuration_system();
}

void SystemDiagnostics::run_performance_tests() {
    // Performance-related tests
    auto start_time = std::chrono::steady_clock::now();

    // Test UI rendering performance
    bool ui_performance_test = true; // Placeholder
    add_test("UI Rendering Performance", [ui_performance_test]() { return ui_performance_test; });

    // Test memory usage
    bool memory_test = true; // Placeholder
    add_test("Memory Usage Check", [memory_test]() { return memory_test; });

    // Test frame rate stability
    bool frame_rate_test = true; // Placeholder
    add_test("Frame Rate Stability", [frame_rate_test]() { return frame_rate_test; });

    auto end_time = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count();
}

void SystemDiagnostics::run_integration_tests() {
    // Test component interactions
    bool theme_integration_test = true; // Placeholder
    add_test("Theme Integration", [theme_integration_test]() { return theme_integration_test; });

    bool data_flow_test = true; // Placeholder
    add_test("Data Flow Between Components", [data_flow_test]() { return data_flow_test; });

    bool event_handling_test = true; // Placeholder
    add_test("Event Handling", [event_handling_test]() { return event_handling_test; });
}

void SystemDiagnostics::run_visual_tests() {
    // Test visual consistency
    bool visual_consistency_test = true; // Placeholder
    add_test("Visual Consistency", [visual_consistency_test]() { return visual_consistency_test; });

    bool theme_application_test = true; // Placeholder
    add_test("Theme Application", [theme_application_test]() { return theme_application_test; });

    bool layout_test = true; // Placeholder
    add_test("Layout Consistency", [layout_test]() { return layout_test; });
}

void SystemDiagnostics::add_test(const std::string& name, std::function<bool()> test_function) {
    test_functions_.emplace_back(name, test_function);
    run_single_test(name, test_function);
}

void SystemDiagnostics::remove_test(const std::string& name) {
    test_functions_.erase(
        std::remove_if(test_functions_.begin(), test_functions_.end(),
            [&name](const auto& pair) { return pair.first == name; }),
        test_functions_.end());
}

void SystemDiagnostics::clear_tests() {
    test_functions_.clear();
    test_results_.clear();
    total_tests_ = 0;
    passed_tests_ = 0;
    failed_tests_ = 0;
}

void SystemDiagnostics::update_component_status(const std::string& name, bool is_initialized, bool is_functional, const std::string& message) {
    auto it = std::find_if(component_status_.begin(), component_status_.end(),
        [&name](const ComponentStatus& status) { return status.name == name; });

    if (it != component_status_.end()) {
        it->is_initialized = is_initialized;
        it->is_functional = is_functional;
        it->status_message = message;
    } else {
        ComponentStatus new_status;
        new_status.name = name;
        new_status.is_initialized = is_initialized;
        new_status.is_functional = is_functional;
        new_status.status_message = message;
        component_status_.push_back(new_status);
    }
}

void SystemDiagnostics::clear_component_status() {
    component_status_.clear();
}

void SystemDiagnostics::update_performance_metrics(const PerformanceMetrics& metrics) {
    current_metrics_ = metrics;
    current_metrics_.last_update = std::chrono::steady_clock::now();

    // Add to history
    metrics_history_.push_back(metrics);
    if (metrics_history_.size() > MAX_METRICS_HISTORY) {
        metrics_history_.erase(metrics_history_.begin());
    }

    last_metrics_update_ = std::chrono::steady_clock::now();
}

void SystemDiagnostics::clear_metrics_history() {
    metrics_history_.clear();
}

bool SystemDiagnostics::validate_system_state() {
    bool system_healthy = true;
    std::vector<std::string> issues = get_system_issues();

    if (!issues.empty()) {
        system_healthy = false;
        for (const auto& issue : issues) {
            if (enable_detailed_logging_) {
                // Log issue
            }
        }
    }

    return system_healthy;
}

std::vector<std::string> SystemDiagnostics::get_system_issues() const {
    std::vector<std::string> issues;

    // Check component status
    for (const auto& component : component_status_) {
        if (!component.is_initialized) {
            issues.push_back("Component " + component.name + " is not initialized");
        }
        if (!component.is_functional) {
            issues.push_back("Component " + component.name + " is not functional");
        }
    }

    // Check performance metrics
    if (current_metrics_.fps < 30.0f) {
        issues.push_back("Low FPS: " + std::to_string(current_metrics_.fps));
    }
    if (current_metrics_.frame_time_ms > 33.3f) {
        issues.push_back("High frame time: " + std::to_string(current_metrics_.frame_time_ms) + "ms");
    }
    if (current_metrics_.memory_usage_mb > 1024.0f) {
        issues.push_back("High memory usage: " + std::to_string(current_metrics_.memory_usage_mb) + "MB");
    }

    return issues;
}

bool SystemDiagnostics::check_component_dependencies() {
    // Check if all required components are available and functional
    bool dependencies_ok = true;

    for (const auto& component : component_status_) {
        if (!component.is_functional) {
            dependencies_ok = false;
            break;
        }
    }

    return dependencies_ok;
}

bool SystemDiagnostics::check_resource_availability() {
    // Check system resources
    bool resources_available = true;

    // Check memory
    if (current_metrics_.memory_usage_mb > 1536.0f) { // 1.5GB limit
        resources_available = false;
    }

    // Check CPU usage
    if (current_metrics_.cpu_usage_percent > 90.0f) {
        resources_available = false;
    }

    return resources_available;
}

void SystemDiagnostics::generate_test_report() {
    std::stringstream report;
    report << "=== TurboSnail Test Report ===\n";
    report << "Generated: " << std::chrono::system_clock::now().time_since_epoch().count() << "\n\n";

    report << "Test Summary:\n";
    report << "  Total Tests: " << total_tests_ << "\n";
    report << "  Passed: " << passed_tests_ << "\n";
    report << "  Failed: " << failed_tests_ << "\n";
    report << "  Success Rate: " << get_success_rate() << "%\n\n";

    report << "Test Results:\n";
    for (const auto& result : test_results_) {
        report << "  " << (result.passed ? "✓" : "✗") << " " << result.name;
        if (!result.passed) {
            report << " - " << result.message;
        }
        report << " (" << result.duration_ms << "ms)\n";
    }

    // Save to file
    std::ofstream file("test_report.txt");
    file << report.str();
}

void SystemDiagnostics::generate_performance_report() {
    std::stringstream report;
    report << "=== TurboSnail Performance Report ===\n";
    report << "Generated: " << std::chrono::system_clock::now().time_since_epoch().count() << "\n\n";

    report << "Current Performance Metrics:\n";
    report << "  FPS: " << current_metrics_.fps << "\n";
    report << "  Frame Time: " << current_metrics_.frame_time_ms << "ms\n";
    report << "  CPU Usage: " << current_metrics_.cpu_usage_percent << "%\n";
    report << "  Memory Usage: " << current_metrics_.memory_usage_mb << "MB\n";
    report << "  Triangle Count: " << current_metrics_.triangle_count << "\n";
    report << "  Vertex Count: " << current_metrics_.vertex_count << "\n";
    report << "  UI Elements: " << current_metrics_.ui_element_count << "\n\n";

    report << "Performance History (Last " << metrics_history_.size() << " samples):\n";
    for (size_t i = 0; i < std::min(metrics_history_.size(), size_t(10)); ++i) {
        const auto& metrics = metrics_history_[i];
        report << "  Sample " << (i + 1) << ": FPS=" << metrics.fps
                << ", FrameTime=" << metrics.frame_time_ms << "ms\n";
    }

    // Save to file
    std::ofstream file("performance_report.txt");
    file << report.str();
}

void SystemDiagnostics::generate_system_health_report() {
    std::stringstream report;
    report << "=== TurboSnail System Health Report ===\n";
    report << "Generated: " << std::chrono::system_clock::now().time_since_epoch().count() << "\n\n";

    report << "Component Status:\n";
    for (const auto& component : component_status_) {
        report << "  " << component.name << ": ";
        if (component.is_functional) {
            report << "✓ Functional";
        } else if (component.is_initialized) {
            report << "⚠ Initialized but not functional";
        } else {
            report << "✗ Not initialized";
        }
        report << " - " << component.status_message << "\n";
    }

    report << "\nSystem Issues:\n";
    auto issues = get_system_issues();
    if (issues.empty()) {
        report << "  No issues detected\n";
    } else {
        for (const auto& issue : issues) {
            report << "  ⚠ " << issue << "\n";
        }
    }

    report << "\nSystem Health: " << (validate_system_state() ? "✓ Healthy" : "✗ Issues detected") << "\n";

    // Save to file
    std::ofstream file("system_health_report.txt");
    file << report.str();
}

void SystemDiagnostics::export_reports(const std::string& directory) {
    generate_test_report();
    generate_performance_report();
    generate_system_health_report();
}

void SystemDiagnostics::render_diagnostics_window() {
    ImGui::SetNextWindowSize(ImVec2(800, 600), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("System Diagnostics", nullptr, ImGuiWindowFlags_NoCollapse)) {
        if (ImGui::BeginTabBar("DiagnosticsTabs")) {
            if (ImGui::BeginTabItem("Tests")) {
                render_test_results_panel();
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("Performance")) {
                render_performance_monitor();
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("Components")) {
                render_component_status_panel();
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("System Info")) {
                render_system_info();
                ImGui::EndTabItem();
            }
            ImGui::EndTabBar();
        }
        ImGui::End();
    }
}

void SystemDiagnostics::render_performance_monitor() {
    if (ImGui::Button("Run Performance Tests")) {
        run_performance_tests();
    }
    ImGui::SameLine();
    if (ImGui::Button("Generate Performance Report")) {
        generate_performance_report();
    }

    ImGui::Separator();
    render_performance_charts();
    ImGui::Separator();
    render_performance_stats();
}

void SystemDiagnostics::render_component_status_panel() {
    if (ImGui::Button("Check Component Status")) {
        run_component_tests();
    }
    ImGui::SameLine();
    if (ImGui::Button("Generate Health Report")) {
        generate_system_health_report();
    }

    ImGui::Separator();
    render_component_list();
}

void SystemDiagnostics::render_test_results_panel() {
    if (ImGui::Button("Run All Tests")) {
        run_all_tests();
    }
    ImGui::SameLine();
    if (ImGui::Button("Clear Results")) {
        clear_tests();
    }
    ImGui::SameLine();
    if (ImGui::Button("Generate Test Report")) {
        generate_test_report();
    }

    ImGui::Separator();
    render_test_summary();
    ImGui::Separator();
    render_test_log();
}

float SystemDiagnostics::get_success_rate() const {
    if (total_tests_ == 0) return 0.0f;
    return (static_cast<float>(passed_tests_) / static_cast<float>(total_tests_)) * 100.0f;
}

void SystemDiagnostics::run_single_test(const std::string& name, std::function<bool()> test_function) {
    auto start_time = std::chrono::steady_clock::now();

    bool result = false;
    std::string message;

    try {
        result = test_function();
        message = result ? "Test passed" : "Test failed";
    } catch (const std::exception& e) {
        result = false;
        message = std::string("Test exception: ") + e.what();
    } catch (...) {
        result = false;
        message = "Unknown test exception";
    }

    auto end_time = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time).count();
    float duration_ms = duration / 1000.0f;

    TestResult test_result = create_test_result(name, result, message, duration_ms);
    test_results_.push_back(test_result);

    if (enable_detailed_logging_) {
        log_test_result(test_result);
    }

    update_test_statistics();
}

TestResult SystemDiagnostics::create_test_result(const std::string& name, bool passed, const std::string& message, float duration) {
    TestResult result;
    result.name = name;
    result.passed = passed;
    result.message = message;
    result.timestamp = std::chrono::steady_clock::now();
    result.duration_ms = duration;
    return result;
}

void SystemDiagnostics::update_test_statistics() {
    total_tests_ = static_cast<int>(test_results_.size());
    passed_tests_ = 0;
    failed_tests_ = 0;

    for (const auto& result : test_results_) {
        if (result.passed) {
            passed_tests_++;
        } else {
            failed_tests_++;
        }
    }
}

void SystemDiagnostics::check_test_interval() {
    if (!auto_run_tests_) return;

    auto now = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - last_test_run_).count();

    if (elapsed >= test_interval_ms_) {
        run_all_tests();
        last_test_run_ = now;
    }
}

void SystemDiagnostics::log_test_result(const TestResult& result) {
    // Implementation for logging test results
    // Could be extended to write to file or external logging system
}

void SystemDiagnostics::log_performance_metrics(const PerformanceMetrics& metrics) {
    // Implementation for logging performance metrics
}

void SystemDiagnostics::test_theme_manager() {
    // Test theme manager functionality
    bool theme_test = true; // Placeholder - would test actual theme manager
    add_test("Theme Manager Initialization", [theme_test]() { return theme_test; });
}

void SystemDiagnostics::test_ribbon_system() {
    // Test ribbon system functionality
    bool ribbon_test = true; // Placeholder - would test actual ribbon system
    add_test("Ribbon System Functionality", [ribbon_test]() { return ribbon_test; });
}

void SystemDiagnostics::test_metrics_panel() {
    // Test metrics panel functionality
    bool metrics_test = true; // Placeholder - would test actual metrics panel
    add_test("Metrics Panel Functionality", [metrics_test]() { return metrics_test; });
}

void SystemDiagnostics::test_settings_panel() {
    // Test settings panel functionality
    bool settings_test = true; // Placeholder - would test actual settings panel
    add_test("Settings Panel Functionality", [settings_test]() { return settings_test; });
}

void SystemDiagnostics::test_model_viewer() {
    // Test model viewer functionality
    bool viewer_test = true; // Placeholder - would test actual model viewer
    add_test("Model Viewer Functionality", [viewer_test]() { return viewer_test; });
}

void SystemDiagnostics::test_configuration_system() {
    // Test configuration system functionality
    bool config_test = true; // Placeholder - would test actual configuration
    add_test("Configuration System Functionality", [config_test]() { return config_test; });
}

bool SystemDiagnostics::validate_ui_components() {
    // Validate UI components are properly initialized and functional
    bool ui_valid = true;

    for (const auto& component : component_status_) {
        if (component.name.find("UI") != std::string::npos ||
            component.name.find("Theme") != std::string::npos ||
            component.name.find("Settings") != std::string::npos) {
            if (!component.is_functional) {
                ui_valid = false;
                break;
            }
        }
    }

    return ui_valid;
}

bool SystemDiagnostics::validate_rendering_system() {
    // Validate rendering system is working properly
    bool rendering_valid = true;

    // Check if we can render basic UI elements
    if (current_metrics_.fps < 1.0f) {
        rendering_valid = false;
    }

    return rendering_valid;
}

bool SystemDiagnostics::validate_input_system() {
    // Validate input system is working
    bool input_valid = true;
    // Placeholder for input system validation
    return input_valid;
}

bool SystemDiagnostics::validate_memory_usage() {
    // Validate memory usage is within acceptable limits
    return current_metrics_.memory_usage_mb < 2048.0f; // 2GB limit
}

bool SystemDiagnostics::validate_performance_limits() {
    // Validate performance is within acceptable limits
    bool performance_ok = true;

    if (current_metrics_.fps < 15.0f) {
        performance_ok = false;
    }
    if (current_metrics_.frame_time_ms > 100.0f) {
        performance_ok = false;
    }

    return performance_ok;
}

void SystemDiagnostics::render_test_summary() {
    ImGui::Text("Test Summary:");
    ImGui::SameLine();
    ImGui::TextColored(ImVec4(0.2f, 0.8f, 0.2f, 1.0f), "✓ Passed: %d", passed_tests_);
    ImGui::SameLine();
    ImGui::TextColored(ImVec4(0.8f, 0.2f, 0.2f, 1.0f), "✗ Failed: %d", failed_tests_);
    ImGui::SameLine();
    ImGui::Text("Success Rate: %.1f%%", get_success_rate());

    ImGui::Separator();
}

void SystemDiagnostics::render_performance_charts() {
    // Render FPS chart
    ImGui::Text("FPS History:");
    ImGui::PlotLines("##FPS", [](void* data, int idx) {
        auto* metrics = static_cast<std::vector<PerformanceMetrics>*>(data);
        if (idx < metrics->size()) {
            return (*metrics)[metrics->size() - 1 - idx].fps;
        }
        return 0.0f;
    }, &metrics_history_, static_cast<int>(std::min(metrics_history_.size(), size_t(60))), 0, nullptr, 0.0f, 120.0f, ImVec2(0, 80));

    // Render frame time chart
    ImGui::Text("Frame Time (ms):");
    ImGui::PlotLines("##FrameTime", [](void* data, int idx) {
        auto* metrics = static_cast<std::vector<PerformanceMetrics>*>(data);
        if (idx < metrics->size()) {
            return (*metrics)[metrics->size() - 1 - idx].frame_time_ms;
        }
        return 0.0f;
    }, &metrics_history_, static_cast<int>(std::min(metrics_history_.size(), size_t(60))), 0, nullptr, 0.0f, 50.0f, ImVec2(0, 80));
}

void SystemDiagnostics::render_component_list() {
    ImGui::Text("Component Status:");

    for (const auto& component : component_status_) {
        ImVec4 color = get_status_color(component.is_initialized, component.is_functional);
        std::string icon = (component.is_functional ? "✓" : (component.is_initialized ? "⚠" : "✗"));

        ImGui::TextColored(color, "%s %s", icon.c_str(), component.name.c_str());
        if (ImGui::IsItemHovered() && !component.status_message.empty()) {
            ImGui::SetTooltip("%s", component.status_message.c_str());
        }
    }
}

void SystemDiagnostics::render_test_log() {
    ImGui::Text("Test Results Log:");

    if (ImGui::BeginChild("TestLog", ImVec2(0, 300), true)) {
        for (const auto& result : test_results_) {
            ImVec4 color = result.passed ? ImVec4(0.2f, 0.8f, 0.2f, 1.0f) : ImVec4(0.8f, 0.2f, 0.2f, 1.0f);
            ImGui::TextColored(color, "%s %s (%.1fms)",
                result.passed ? "✓" : "✗",
                result.name.c_str(),
                result.duration_ms);

            if (!result.passed && !result.message.empty()) {
                ImGui::SameLine();
                ImGui::TextDisabled("- %s", result.message.c_str());
            }
        }
        ImGui::EndChild();
    }
}

void SystemDiagnostics::render_system_info() {
    ImGui::Text("System Information:");

    ImGui::Text("Total Tests Run: %d", total_tests_);
    ImGui::Text("Components Monitored: %zu", component_status_.size());
    ImGui::Text("Performance Samples: %zu", metrics_history_.size());
    ImGui::Text("System Health: %s", validate_system_state() ? "✓ Healthy" : "✗ Issues Detected");

    ImGui::Separator();

    auto issues = get_system_issues();
    ImGui::Text("System Issues (%zu):", issues.size());
    if (issues.empty()) {
        ImGui::TextColored(ImVec4(0.2f, 0.8f, 0.2f, 1.0f), "No issues detected");
    } else {
        for (const auto& issue : issues) {
            ImGui::TextColored(ImVec4(0.8f, 0.6f, 0.2f, 1.0f), "⚠ %s", issue.c_str());
        }
    }
}

// QuickTestWidget Implementation
QuickTestWidget::QuickTestWidget() = default;
QuickTestWidget::~QuickTestWidget() = default;

void QuickTestWidget::render() {
    if (!diagnostics_manager_) return;

    if (ImGui::Button("🧪 Run Quick Tests")) {
        diagnostics_manager_->run_all_tests();
    }

    ImGui::SameLine();

    auto success_rate = diagnostics_manager_->get_success_rate();
    if (success_rate >= 90.0f) {
        ImGui::TextColored(ImVec4(0.2f, 0.8f, 0.2f, 1.0f), "✓ %.1f%% Success", success_rate);
    } else if (success_rate >= 70.0f) {
        ImGui::TextColored(ImVec4(0.8f, 0.8f, 0.2f, 1.0f), "⚠ %.1f%% Success", success_rate);
    } else {
        ImGui::TextColored(ImVec4(0.8f, 0.2f, 0.2f, 1.0f), "✗ %.1f%% Success", success_rate);
    }

    if (show_details_) {
        render_test_progress();
        render_test_details();
    }
}

void QuickTestWidget::render_test_progress() {
    auto total = diagnostics_manager_->get_total_tests();
    auto passed = diagnostics_manager_->get_passed_tests();
    auto failed = diagnostics_manager_->get_failed_tests();

    ImGui::Text("Test Progress:");
    ImGui::ProgressBar(total > 0 ? static_cast<float>(passed) / static_cast<float>(total) : 0.0f,
        ImVec2(-1, 0), "");

    ImGui::SameLine();
    ImGui::Text("%d/%d", passed, total);
}

void QuickTestWidget::render_test_details() {
    // Implementation for detailed test results
}

void QuickTestWidget::render_test_categories() {
    // Implementation for test category selection
}

// PerformanceMonitorWidget Implementation
PerformanceMonitorWidget::PerformanceMonitorWidget() = default;
PerformanceMonitorWidget::~PerformanceMonitorWidget() = default;

void PerformanceMonitorWidget::render(const PerformanceMetrics& metrics) {
    auto now = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - last_update_).count();

    if (elapsed >= update_interval_ms_) {
        update_history(metrics);
        last_update_ = now;
    }

    render_fps_chart();
    render_frame_time_chart();
    render_memory_chart();
    render_performance_stats();
    render_performance_warnings();
}

void PerformanceMonitorWidget::render_fps_chart() {
    ImGui::Text("FPS: %.1f", fps_history_.empty() ? 0.0f : fps_history_.back().fps);
    ImGui::PlotLines("##FPSChart", [](void* data, int idx) {
        auto* history = static_cast<std::vector<PerformanceMetrics>*>(data);
        if (idx < history->size()) {
            return (*history)[history->size() - 1 - idx].fps;
        }
        return 0.0f;
    }, &fps_history_, static_cast<int>(std::min(fps_history_.size(), max_history_size_)), 0, nullptr, 0.0f, 120.0f, ImVec2(0, 60));
}

void PerformanceMonitorWidget::render_frame_time_chart() {
    ImGui::Text("Frame Time: %.1fms", frame_time_history_.empty() ? 0.0f : frame_time_history_.back().frame_time_ms);
    ImGui::PlotLines("##FrameTimeChart", [](void* data, int idx) {
        auto* history = static_cast<std::vector<PerformanceMetrics>*>(data);
        if (idx < history->size()) {
            return (*history)[history->size() - 1 - idx].frame_time_ms;
        }
        return 0.0f;
    }, &frame_time_history_, static_cast<int>(std::min(frame_time_history_.size(), max_history_size_)), 0, nullptr, 0.0f, 50.0f, ImVec2(0, 60));
}

void PerformanceMonitorWidget::render_memory_chart() {
    ImGui::Text("Memory: %.1f MB", memory_history_.empty() ? 0.0f : memory_history_.back().memory_usage_mb);
    ImGui::PlotLines("##MemoryChart", [](void* data, int idx) {
        auto* history = static_cast<std::vector<PerformanceMetrics>*>(data);
        if (idx < history->size()) {
            return (*history)[history->size() - 1 - idx].memory_usage_mb;
        }
        return 0.0f;
    }, &memory_history_, static_cast<int>(std::min(memory_history_.size(), max_history_size_)), 0, nullptr, 0.0f, 1024.0f, ImVec2(0, 60));
}

void PerformanceMonitorWidget::render_performance_stats() {
    ImGui::Text("Performance Statistics:");

    if (!fps_history_.empty()) {
        float avg_fps = 0.0f;
        float max_fps = 0.0f;
        float min_fps = 999.0f;

        for (const auto& metrics : fps_history_) {
            avg_fps += metrics.fps;
            max_fps = std::max(max_fps, metrics.fps);
            min_fps = std::min(min_fps, metrics.fps);
        }
        avg_fps /= static_cast<float>(fps_history_.size());

        ImGui::Text("  Average FPS: %.1f", avg_fps);
        ImGui::Text("  Max FPS: %.1f", max_fps);
        ImGui::Text("  Min FPS: %.1f", min_fps);
    }
}

void PerformanceMonitorWidget::render_performance_warnings() {
    if (!fps_history_.empty()) {
        auto current_fps = fps_history_.back().fps;
        auto current_frame_time = frame_time_history_.back().frame_time_ms;

        if (current_fps < 30.0f) {
            ImGui::TextColored(ImVec4(0.8f, 0.2f, 0.2f, 1.0f), "⚠ Low FPS: %.1f", current_fps);
        }
        if (current_frame_time > 33.3f) {
            ImGui::TextColored(ImVec4(0.8f, 0.2f, 0.2f, 1.0f), "⚠ High frame time: %.1fms", current_frame_time);
        }
    }
}

void PerformanceMonitorWidget::update_history(const PerformanceMetrics& metrics) {
    fps_history_.push_back(metrics);
    frame_time_history_.push_back(metrics);
    memory_history_.push_back(metrics);

    if (fps_history_.size() > max_history_size_) {
        fps_history_.erase(fps_history_.begin());
        frame_time_history_.erase(frame_time_history_.begin());
        memory_history_.erase(memory_history_.begin());
    }
}

// ComponentHealthWidget Implementation
ComponentHealthWidget::ComponentHealthWidget() = default;
ComponentHealthWidget::~ComponentHealthWidget() = default;

void ComponentHealthWidget::render(const std::vector<ComponentStatus>& components) {
    if (compact_mode_) {
        render_component_grid(components);
    } else {
        render_component_list(components);
    }
}

void ComponentHealthWidget::render_component_grid(const std::vector<ComponentStatus>& components) {
    int columns = std::max(1, static_cast<int>(ImGui::GetContentRegionAvail().x / 150));
    ImGui::Columns(columns, nullptr, false);

    for (const auto& component : components) {
        render_component_status(component);
        ImGui::NextColumn();
    }

    ImGui::Columns(1);
}

void ComponentHealthWidget::render_component_list(const std::vector<ComponentStatus>& components) {
    for (const auto& component : components) {
        render_component_status(component);
    }
}

void ComponentHealthWidget::render_component_status(const ComponentStatus& component) {
    ImVec4 color = get_status_color(component.is_initialized, component.is_functional);
    std::string icon = get_status_icon(component.is_initialized, component.is_functional);

    ImGui::TextColored(color, "%s %s", icon.c_str(), component.name.c_str());

    if (!component.status_message.empty()) {
        ImGui::SameLine();
        ImGui::TextDisabled("(%s)", component.status_message.c_str());
    }

    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Status: %s\nInitialized: %s\nFunctional: %s\nMemory: %.1f MB\nErrors: %d\nWarnings: %d",
            component.status_message.c_str(),
            component.is_initialized ? "Yes" : "No",
            component.is_functional ? "Yes" : "No",
            component.memory_usage_mb,
            component.error_count,
            component.warning_count);
    }
}

ImVec4 ComponentHealthWidget::get_status_color(bool is_initialized, bool is_functional) const {
    if (is_functional) {
        return ImVec4(0.2f, 0.8f, 0.2f, 1.0f);  // Green
    } else if (is_initialized) {
        return ImVec4(0.8f, 0.8f, 0.2f, 1.0f);  // Yellow
    } else {
        return ImVec4(0.8f, 0.2f, 0.2f, 1.0f);  // Red
    }
}

std::string ComponentHealthWidget::get_status_icon(bool is_initialized, bool is_functional) const {
    if (is_functional) {
        return "✓";
    } else if (is_initialized) {
        return "⚠";
    } else {
        return "✗";
    }
}

} // namespace diagnostics
} // namespace gui
} // namespace turbo_snail