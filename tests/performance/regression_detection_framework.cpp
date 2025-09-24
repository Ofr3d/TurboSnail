/**
 * @file regression_detection_framework.cpp
 * @brief Performance regression detection framework for TurboSnail
 */

#include <gtest/gtest.h>
#include <memory>
#include <chrono>
#include <fstream>
#include <map>
#include <vector>
#include <algorithm>
#include "../test_helpers.hpp"
#include "../../engine/slice_engine.hpp"
#include "../../input/multi_format_loader.hpp"
#include "../../output/gcode_generator.hpp"
#include "../../engine/algorithms/adaptive_layer_generator.hpp"

using namespace turbo_snail;
using namespace turbo_snail::testing;

class RegressionDetectionFramework : public ::testing::Test {
protected:
    void SetUp() override {
        temp_dir_ = std::make_unique<TemporaryDirectory>("regression_test");
        loader_ = std::make_unique<io::MultiFormatLoader>();
        slicer_ = std::make_unique<engine::SliceEngine>();
        layer_generator_ = std::make_unique<engine::AdvancedLayerGenerator>();
        gcode_generator_ = std::make_unique<engine::GCodeGenerator>();

        // Load baseline performance data
        load_baseline_performance();

        // Create test files
        create_regression_test_files();
    }

    void TearDown() override {
        save_current_performance();
        generate_regression_report();
        gcode_generator_.reset();
        layer_generator_.reset();
        slicer_.reset();
        loader_.reset();
        temp_dir_.reset();
    }

    void load_baseline_performance() {
        baseline_performance_ = {
            {"mesh_loading_small_cube", {30.0, 2000, 24, 8}},
            {"mesh_loading_large_cube", {80.0, 8000, 24, 8}},
            {"slicing_small_cube", {50.0, 2000, 100, 1000}},
            {"slicing_large_sphere", {300.0, 8000, 125, 2000}},
            {"layer_generation_adaptive", {150.0, 8000, 125, 2000}},
            {"gcode_generation_simple", {30.0, 1000, 50, 200}},
            {"full_pipeline_complex", {800.0, 12000, 80, 1500}}
        };
    }

    void create_regression_test_files() {
        small_cube_stl_ = create_simple_cube_stl(temp_dir_->get_path("regression_cube_small.stl"), 10.0);
        large_cube_stl_ = create_simple_cube_stl(temp_dir_->get_path("regression_cube_large.stl"), 20.0);
        large_sphere_stl_ = create_sphere_stl(temp_dir_->get_path("regression_sphere_large.stl"), 10.0);
        complex_model_ = create_complex_obj(temp_dir_->get_path("regression_complex.obj"), 15.0);
    }

    void save_current_performance() {
        std::string results_file = temp_dir_->get_path("current_performance.json");
        std::ofstream file(results_file);

        file << "{\n";
        file << "  \"timestamp\": \"" << std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::system_clock::now().time_since_epoch()).count() << "\",\n";
        file << "  \"performance_data\": {\n";

        bool first = true;
        for (const auto& [test_name, metrics] : current_performance_) {
            if (!first) file << ",\n";
            first = false;

            file << "    \"" << test_name << "\": {\n";
            file << "      \"execution_time_ms\": " << metrics.execution_time_ms << ",\n";
            file << "      \"memory_usage_kb\": " << metrics.memory_usage_kb << ",\n";
            file << "      \"output_layers\": " << metrics.output_layers << ",\n";
            file << "      \"gcode_lines\": " << metrics.gcode_lines << "\n";
            file << "    }";
        }

        file << "\n  }\n";
        file << "}\n";
        file.close();
    }

    void generate_regression_report() {
        std::string report_file = temp_dir_->get_path("regression_report.html");
        std::ofstream file(report_file);

        file << "<!DOCTYPE html>\n";
        file << "<html>\n";
        file << "<head>\n";
        file << "<title>TurboSnail Performance Regression Report</title>\n";
        file << "<style>\n";
        file << "body { font-family: Arial, sans-serif; margin: 20px; }\n";
        file << "table { border-collapse: collapse; width: 100%; }\n";
        file << "th, td { border: 1px solid #ddd; padding: 8px; text-align: left; }\n";
        file << "th { background-color: #f2f2f2; }\n";
        file << ".pass { background-color: #d4edda; }\n";
        file << ".warning { background-color: #fff3cd; }\n";
        file << ".fail { background-color: #f8d7da; }\n";
        file << ".metric { font-weight: bold; }\n";
        file << "</style>\n";
        file << "</head>\n";
        file << "<body>\n";
        file << "<h1>TurboSnail Performance Regression Report</h1>\n";
        file << "<p>Generated: " << std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::system_clock::now().time_since_epoch()).count() << "</p>\n";
        file << "<table>\n";
        file << "<tr>\n";
        file << "<th>Test Name</th>\n";
        file << "<th>Baseline Time (ms)</th>\n";
        file << "<th>Current Time (ms)</th>\n";
        file << "<th>Regression (%)</th>\n";
        file << "<th>Status</th>\n";
        file << "<th>Notes</th>\n";
        file << "</tr>\n";

        for (const auto& [test_name, current] : current_performance_) {
            auto baseline_it = baseline_performance_.find(test_name);
            if (baseline_it != baseline_performance_.end()) {
                const auto& baseline = baseline_it->second;
                double regression = calculate_regression(baseline.execution_time_ms, current.execution_time_ms);
                std::string status = get_regression_status(regression);
                std::string css_class = get_regression_css_class(regression);

                file << "<tr class=\"" << css_class << "\">\n";
                file << "<td>" << test_name << "</td>\n";
                file << "<td>" << baseline.execution_time_ms << "</td>\n";
                file << "<td>" << current.execution_time_ms << "</td>\n";
                file << "<td class=\"metric\">" << regression << "%</td>\n";
                file << "<td>" << status << "</td>\n";
                file << "<td>Layers: " << current.output_layers << ", Lines: " << current.gcode_lines << "</td>\n";
                file << "</tr>\n";
            }
        }

        file << "</table>\n";
        file << "<h2>Regression Summary</h2>\n";
        file << "<ul>\n";
        file << "<li>Total tests: " << current_performance_.size() << "</li>\n";
        file << "<li>Regressions detected: " << regression_count_ << "</li>\n";
        file << "<li>Significant regressions: " << significant_regression_count_ << "</li>\n";
        file << "</ul>\n";
        file << "</body>\n";
        file << "</html>\n";
        file.close();
    }

    double calculate_regression(double baseline, double current) {
        if (baseline <= 0.0) return 0.0;
        return ((current - baseline) / baseline) * 100.0;
    }

    std::string get_regression_status(double regression) {
        if (regression <= 5.0) return "PASS";
        if (regression <= 15.0) return "WARNING";
        return "FAIL";
    }

    std::string get_regression_css_class(double regression) {
        if (regression <= 5.0) return "pass";
        if (regression <= 15.0) return "warning";
        return "fail";
    }

    struct PerformanceMetrics {
        double execution_time_ms = 0.0;
        size_t memory_usage_kb = 0;
        size_t output_layers = 0;
        size_t gcode_lines = 0;
    };

    void record_performance(const std::string& test_name, const PerformanceMetrics& metrics) {
        current_performance_[test_name] = metrics;

        // Check for regression
        auto baseline_it = baseline_performance_.find(test_name);
        if (baseline_it != baseline_performance_.end()) {
            double regression = calculate_regression(baseline_it->second.execution_time_ms, metrics.execution_time_ms);
            if (regression > 5.0) {
                regression_count_++;
                if (regression > 15.0) {
                    significant_regression_count_++;
                }
            }
        }
    }

    PerformanceMetrics measure_mesh_loading_performance(const std::string& filename, const std::string& test_name) {
        PerformanceTimer timer;
        auto mesh = load_test_mesh(filename);
        double elapsed = timer.elapsed_ms();

        PerformanceMetrics metrics;
        metrics.execution_time_ms = elapsed;
        metrics.memory_usage_kb = get_current_memory_usage() / 1024;
        metrics.output_layers = mesh.faces.size();

        record_performance(test_name, metrics);
        return metrics;
    }

    PerformanceMetrics measure_slicing_performance(const std::string& filename, const std::string& test_name) {
        auto mesh = load_test_mesh(filename);
        engine::SlicingParameters params;
        params.layer_height = 0.2;

        PerformanceTimer timer;
        auto slice_result = slicer_->slice_mesh(mesh, params);
        double elapsed = timer.elapsed_ms();

        PerformanceMetrics metrics;
        metrics.execution_time_ms = elapsed;
        metrics.memory_usage_kb = get_current_memory_usage() / 1024;
        metrics.output_layers = slice_result.layers.size();

        record_performance(test_name, metrics);
        return metrics;
    }

    PerformanceMetrics measure_full_pipeline_performance(const std::string& filename, const std::string& test_name) {
        auto mesh = load_test_mesh(filename);
        engine::SlicingParameters params;
        params.layer_height = 0.15;
        params.enable_adaptive_layer_height = true;

        PerformanceTimer timer;

        auto layer_result = layer_generator_->generate_layers(mesh, params);
        EXPECT_TRUE(layer_result.is_valid());

        engine::ToolpathPlanner planner;
        auto toolpath_result = planner.plan_toolpaths(layer_result.layers, params);
        EXPECT_TRUE(toolpath_result.is_valid());

        auto gcode_result = gcode_generator_->generate_gcode(toolpath_result.toolpaths, params);
        EXPECT_TRUE(gcode_result.is_valid());

        double elapsed = timer.elapsed_ms();

        PerformanceMetrics metrics;
        metrics.execution_time_ms = elapsed;
        metrics.memory_usage_kb = get_current_memory_usage() / 1024;
        metrics.output_layers = layer_result.layers.size();
        metrics.gcode_lines = gcode_result.line_count;

        record_performance(test_name, metrics);
        return metrics;
    }

    io::Mesh load_test_mesh(const std::string& filename) {
        io::LoadingParameters params;
        auto result = loader_->load_model(filename, params);
        return result.is_valid() ? result.mesh : io::Mesh();
    }

    std::string create_complex_obj(const std::string& filename, double size) {
        std::ofstream file(filename);
        file << "# Complex OBJ file for regression testing\n";

        const int components = 3;
        const int resolution = 3;

        for (int comp = 0; comp < components; ++comp) {
            double offset_x = comp * size * 1.2;
            double offset_y = comp * size * 0.3;

            for (int x = 0; x <= resolution; ++x) {
                for (int y = 0; y <= resolution; ++y) {
                    for (int z = 0; z <= resolution; ++z) {
                        file << "v " << (offset_x + x * size/resolution - size/2) << " "
                             << (offset_y + y * size/resolution - size/2) << " "
                             << (z * size/resolution - size/2) << "\n";
                    }
                }
            }
        }

        file << "\n# Faces\n";
        int vertex_offset = 0;

        for (int comp = 0; comp < components; ++comp) {
            for (int x = 0; x < resolution; ++x) {
                for (int y = 0; y < resolution; ++y) {
                    for (int z = 0; z < resolution; ++z) {
                        int base = vertex_offset + x * (resolution+1) * (resolution+1) + y * (resolution+1) + z;
                        file << "f " << (base + 1) << " " << (base + 2) << " " << (base + resolution+2) << "\n";
                        file << "f " << (base + 1) << " " << (base + resolution+2) << " " << (base + resolution+1) << "\n";
                    }
                }
            }
            vertex_offset += (resolution+1) * (resolution+1) * (resolution+1);
        }

        file.close();
        return filename;
    }

    std::unique_ptr<TemporaryDirectory> temp_dir_;
    std::unique_ptr<io::MultiFormatLoader> loader_;
    std::unique_ptr<engine::SliceEngine> slicer_;
    std::unique_ptr<engine::AdvancedLayerGenerator> layer_generator_;
    std::unique_ptr<engine::GCodeGenerator> gcode_generator_;

    std::string small_cube_stl_;
    std::string large_cube_stl_;
    std::string large_sphere_stl_;
    std::string complex_model_;

    std::map<std::string, PerformanceMetrics> baseline_performance_;
    std::map<std::string, PerformanceMetrics> current_performance_;
    int regression_count_ = 0;
    int significant_regression_count_ = 0;
};

// Test mesh loading performance regression
TURBOSNAIL_PERFORMANCE_TEST_F(RegressionDetectionFramework, MeshLoadingSmallCubeRegression, 40.0) {
    auto metrics = measure_mesh_loading_performance(small_cube_stl_, "mesh_loading_small_cube");

    EXPECT_LT(metrics.execution_time_ms, 40.0) << "Mesh loading should not regress";
    EXPECT_GT(metrics.output_layers, 0) << "Should load mesh successfully";
}

TURBOSNAIL_PERFORMANCE_TEST_F(RegressionDetectionFramework, MeshLoadingLargeCubeRegression, 100.0) {
    auto metrics = measure_mesh_loading_performance(large_cube_stl_, "mesh_loading_large_cube");

    EXPECT_LT(metrics.execution_time_ms, 100.0) << "Large mesh loading should not regress";
    EXPECT_GT(metrics.output_layers, 0) << "Should load large mesh successfully";
}

// Test slicing performance regression
TURBOSNAIL_PERFORMANCE_TEST_F(RegressionDetectionFramework, SlicingSmallCubeRegression, 70.0) {
    auto metrics = measure_slicing_performance(small_cube_stl_, "slicing_small_cube");

    EXPECT_LT(metrics.execution_time_ms, 70.0) << "Small cube slicing should not regress";
    EXPECT_GT(metrics.output_layers, 0) << "Should slice successfully";
}

TURBOSNAIL_PERFORMANCE_TEST_F(RegressionDetectionFramework, SlicingLargeSphereRegression, 400.0) {
    auto metrics = measure_slicing_performance(large_sphere_stl_, "slicing_large_sphere");

    EXPECT_LT(metrics.execution_time_ms, 400.0) << "Large sphere slicing should not regress";
    EXPECT_GT(metrics.output_layers, 0) << "Should slice successfully";
}

// Test layer generation performance regression
TURBOSNAIL_PERFORMANCE_TEST_F(RegressionDetectionFramework, LayerGenerationAdaptiveRegression, 200.0) {
    auto mesh = load_test_mesh(large_sphere_stl_);
    engine::SlicingParameters params;
    params.layer_height = 0.2;
    params.enable_adaptive_layer_height = true;

    PerformanceTimer timer;
    auto layer_result = layer_generator_->generate_layers(mesh, params);
    double elapsed = timer.elapsed_ms();

    PerformanceMetrics metrics;
    metrics.execution_time_ms = elapsed;
    metrics.memory_usage_kb = get_current_memory_usage() / 1024;
    metrics.output_layers = layer_result.layers.size();

    record_performance("layer_generation_adaptive", metrics);

    EXPECT_LT(elapsed, 200.0) << "Adaptive layer generation should not regress";
    EXPECT_TRUE(layer_result.is_valid());
}

// Test G-code generation performance regression
TURBOSNAIL_PERFORMANCE_TEST_F(RegressionDetectionFramework, GCodeGenerationSimpleRegression, 40.0) {
    auto mesh = load_test_mesh(small_cube_stl_);
    engine::SlicingParameters params;
    params.layer_height = 0.2;

    auto layer_result = layer_generator_->generate_layers(mesh, params);
    EXPECT_TRUE(layer_result.is_valid());

    engine::ToolpathPlanner planner;
    auto toolpath_result = planner.plan_toolpaths(layer_result.layers, params);
    EXPECT_TRUE(toolpath_result.is_valid());

    PerformanceTimer timer;
    auto gcode_result = gcode_generator_->generate_gcode(toolpath_result.toolpaths, params);
    double elapsed = timer.elapsed_ms();

    PerformanceMetrics metrics;
    metrics.execution_time_ms = elapsed;
    metrics.memory_usage_kb = get_current_memory_usage() / 1024;
    metrics.gcode_lines = gcode_result.line_count;

    record_performance("gcode_generation_simple", metrics);

    EXPECT_LT(elapsed, 40.0) << "G-code generation should not regress";
    EXPECT_TRUE(gcode_result.is_valid());
}

// Test full pipeline performance regression
TURBOSNAIL_PERFORMANCE_TEST_F(RegressionDetectionFramework, FullPipelineComplexRegression, 1000.0) {
    auto metrics = measure_full_pipeline_performance(complex_model_, "full_pipeline_complex");

    EXPECT_LT(metrics.execution_time_ms, 1000.0) << "Full pipeline should not regress";
    EXPECT_GT(metrics.output_layers, 0) << "Should generate layers";
    EXPECT_GT(metrics.gcode_lines, 0) << "Should generate G-code";
}

// Test memory usage regression
TURBOSNAIL_TEST_F(RegressionDetectionFramework, MemoryUsageRegression) {
    size_t baseline_memory = get_current_memory_usage();

    // Run a memory-intensive operation
    auto mesh = load_test_mesh(complex_model_);
    engine::SlicingParameters params;
    params.layer_height = 0.1; // Thin layers = more memory

    auto layer_result = layer_generator_->generate_layers(mesh, params);
    EXPECT_TRUE(layer_result.is_valid());

    size_t peak_memory = get_current_memory_usage();
    size_t memory_increase = peak_memory - baseline_memory;

    PerformanceMetrics metrics;
    metrics.execution_time_ms = 0.0; // Not measuring time here
    metrics.memory_usage_kb = memory_increase / 1024;
    metrics.output_layers = layer_result.layers.size();

    record_performance("memory_usage_regression", metrics);

    EXPECT_LT(memory_increase, 100 * 1024 * 1024) << "Memory usage should not exceed 100MB";
    EXPECT_GT(layer_result.layers.size(), 0) << "Should generate layers";
}

// Test performance stability (consistent results across runs)
TURBOSNAIL_TEST_F(RegressionDetectionFramework, PerformanceStability) {
    std::vector<double> execution_times;
    const int iterations = 5;

    for (int i = 0; i < iterations; ++i) {
        auto mesh = load_test_mesh(small_cube_stl_);
        engine::SlicingParameters params;
        params.layer_height = 0.2;

        PerformanceTimer timer;
        auto slice_result = slicer_->slice_mesh(mesh, params);
        double elapsed = timer.elapsed_ms();

        execution_times.push_back(elapsed);
        EXPECT_TRUE(slice_result.is_valid());
    }

    // Calculate standard deviation
    double mean = std::accumulate(execution_times.begin(), execution_times.end(), 0.0) / iterations;
    double variance = 0.0;
    for (double time : execution_times) {
        variance += (time - mean) * (time - mean);
    }
    variance /= iterations;
    double std_dev = std::sqrt(variance);

    // Coefficient of variation should be low (stable performance)
    double cv = (std_dev / mean) * 100.0;
    EXPECT_LT(cv, 15.0) << "Performance should be stable (CV < 15%)";
}

// Test scalability regression
TURBOSNAIL_TEST_F(RegressionDetectionFramework, ScalabilityRegression) {
    std::vector<std::pair<std::string, double>> test_cases = {
        {"small", 5.0},
        {"medium", 10.0},
        {"large", 20.0}
    };

    std::vector<double> execution_times;
    std::vector<size_t> triangle_counts;

    for (const auto& [name, size] : test_cases) {
        std::string filename = temp_dir_->get_path("scalability_" + name + ".stl");
        create_simple_cube_stl(filename, size);

        auto mesh = load_test_mesh(filename);
        engine::SlicingParameters params;
        params.layer_height = 0.2;

        PerformanceTimer timer;
        auto slice_result = slicer_->slice_mesh(mesh, params);
        double elapsed = timer.elapsed_ms();

        execution_times.push_back(elapsed);
        triangle_counts.push_back(mesh.faces.size() * 3);

        EXPECT_TRUE(slice_result.is_valid());
    }

    // Check that time scales roughly linearly with triangle count
    for (size_t i = 1; i < execution_times.size(); ++i) {
        double expected_ratio = static_cast<double>(triangle_counts[i]) / triangle_counts[i-1];
        double actual_ratio = execution_times[i] / execution_times[i-1];

        // Allow some overhead but should be roughly linear
        EXPECT_LT(actual_ratio, expected_ratio * 2.0) << "Performance should scale reasonably";
    }
}