# TurboSnail Testing Framework and Quality Assurance

---

## 📚 **DOCUMENTATION NAVIGATION**

### 🚀 **Quick Navigation**
- **[← Back to Documentation Index](README.md)** - Return to main documentation
- **[User Manual](../USER_MANUAL.md)** - For end users
- **[API Documentation](../API_DOCUMENTATION.md)** - Developer API reference
- **[Algorithm Documentation](../ALGORITHM_DOCUMENTATION.md)** - Technical algorithms
- **[Code Examples](../CODE_EXAMPLES.md)** - Implementation examples

### 📑 **Related Sections**
- **[Unit Testing](#unit-testing-framework)** - Unit test examples
- **[Performance Testing](#performance-testing)** - Performance guides
- **[Quality Assurance](#quality-assurance)** - QA procedures
- **[Best Practices](#testing-best-practices)** - Testing guidelines

---

## Overview

This document provides comprehensive documentation for TurboSnail's testing framework and quality assurance systems. The testing strategy ensures reliability, performance, and consistency across all components of the 3D slicing engine.

## Table of Contents

1. [Testing Philosophy](#testing-philosophy)
2. [Unit Testing Framework](#unit-testing-framework)
3. [Integration Testing](#integration-testing)
4. [Performance Testing](#performance-testing)
5. [Regression Testing](#regression-testing)
6. [Quality Assurance](#quality-assurance)
7. [Test Data Management](#test-data-management)
8. [Continuous Integration](#continuous-integration)
9. [Test Reporting and Metrics](#test-reporting-and-metrics)
10. [Testing Best Practices](#testing-best-practices)

---

## Testing Philosophy

### Core Principles

1. **Test-Driven Development**: Write tests before implementation
2. **Comprehensive Coverage**: Aim for 90%+ code coverage
3. **Fast Feedback**: Unit tests should run in seconds
4. **Isolated Tests**: Each test should be independent
5. **Meaningful Assertions**: Test behavior, not implementation
6. **Continuous Integration**: Automated testing on all changes

### Testing Pyramid

```
                  ┌─────────────────┐
                  │  E2E Tests      │ ← 5% (Slow, comprehensive)
                  │  (Integration)  │
                  ├─────────────────┤
                  │ Integration     │ ← 15% (Medium speed)
                  │  Tests          │
                  ├─────────────────┤
                  │ Unit Tests      │ ← 80% (Fast, focused)
                  │                 │
                  └─────────────────┘
```

### Test Categories

| Category | Purpose | Tools | Frequency |
|----------|---------|-------|-----------|
| Unit Tests | Verify individual components | Google Test | Every commit |
| Integration Tests | Verify component interactions | Custom Framework | Every PR |
| Performance Tests | Verify performance requirements | Google Benchmark | Daily |
| Regression Tests | Prevent regression issues | Test Data | Every build |
| E2E Tests | Verify complete workflows | Custom Framework | Weekly |

---

## Unit Testing Framework

### Google Test Integration

```cpp
#include <gtest/gtest.h>
#include <gmock/gmock.h>

// Test fixture for geometry operations
class GeometryTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Setup test data
        test_triangle_ = geometry::Triangle(
            geometry::Point3D(0, 0, 0),
            geometry::Point3D(1, 0, 0),
            geometry::Point3D(0, 1, 0)
        );
    }

    geometry::Triangle test_triangle_;
    geometry::Mesh test_mesh_;
};

// Basic unit test
TEST_F(GeometryTest, TriangleAreaCalculation) {
    double area = test_triangle_.area();
    EXPECT_DOUBLE_EQ(area, 0.5);
}

// Test with parameterized inputs
class TriangleAreaParametrizedTest : public ::testing::TestWithParam<std::tuple<double, double, double>> {
protected:
    geometry::Triangle create_triangle_from_params() {
        auto [base, height, expected_area] = GetParam();
        return geometry::Triangle(
            geometry::Point3D(0, 0, 0),
            geometry::Point3D(base, 0, 0),
            geometry::Point3D(0, height, 0)
        );
    }
};

TEST_P(TriangleAreaParametrizedTest, AreaCalculation) {
    auto triangle = create_triangle_from_params();
    auto [base, height, expected_area] = GetParam();
    EXPECT_DOUBLE_EQ(triangle.area(), expected_area);
}

INSTANTIATE_TEST_SUITE_P(
    TriangleAreaTests,
    TriangleAreaParametrizedTest,
    ::testing::Values(
        std::make_tuple(1.0, 1.0, 0.5),
        std::make_tuple(2.0, 3.0, 3.0),
        std::make_tuple(10.0, 5.0, 25.0)
    )
);
```

### Mock Objects for Dependencies

```cpp
// Mock interface for file operations
class MockFileLoader {
public:
    MOCK_METHOD(std::optional<geometry::Mesh>, load_mesh, (const std::string&));
    MOCK_METHOD(bool, save_mesh, (const geometry::Mesh&, const std::string&));
    MOCK_METHOD(std::vector<std::string>, get_supported_formats, ());
};

// Mock for GPU operations
class MockGPUDevice {
public:
    MOCK_METHOD(bool, initialize, ());
    MOCK_METHOD(std::vector<GPUDeviceInfo>, get_devices, ());
    MOCK_METHOD(GPUResult, process_mesh, (const geometry::Mesh&));
    MOCK_METHOD(void*, allocate_memory, (size_t));
    MOCK_METHOD(void, free_memory, (void*));
};

// Using mocks in tests
class MeshProcessorTest : public ::testing::Test {
protected:
    MockFileLoader mock_loader_;
    MockGPUDevice mock_gpu_;
    MeshProcessor processor_;

    void SetUp() override {
        processor_.set_file_loader(&mock_loader_);
        processor_.set_gpu_device(&mock_gpu_);
    }
};

TEST_F(MeshProcessorTest, ProcessMeshWithGPUIfAvailable) {
    // Setup expected calls
    geometry::Mesh test_mesh = create_test_mesh();
    EXPECT_CALL(mock_loader_, load_mesh("test.stl"))
        .WillOnce(::testing::Return(test_mesh));
    EXPECT_CALL(mock_gpu_, initialize())
        .WillOnce(::testing::Return(true));
    EXPECT_CALL(mock_gpu_, process_mesh(::testing::_))
        .WillOnce(::testing::Return(GPUResult::success()));

    // Execute test
    auto result = processor_.process_file("test.stl");

    // Verify results
    EXPECT_TRUE(result.success);
    EXPECT_EQ(result.mesh.triangle_count(), test_mesh.triangle_count());
}
```

### Custom Test Utilities

```cpp
// Test utility for creating test meshes
class TestMeshFactory {
public:
    static geometry::Mesh create_cube(double size = 1.0) {
        geometry::Mesh cube;
        // Create 12 triangles for cube faces
        cube.triangles = {
            // Front face
            geometry::Triangle({0,0,0}, {size,0,0}, {0,size,0}),
            geometry::Triangle({size,0,0}, {size,size,0}, {0,size,0}),
            // Back face
            geometry::Triangle({0,0,size}, {0,size,size}, {size,0,size}),
            geometry::Triangle({0,size,size}, {size,size,size}, {size,0,size}),
            // ... other faces
        };
        cube.calculate_bounds();
        return cube;
    }

    static geometry::Mesh create_sphere(double radius = 1.0, int segments = 16) {
        geometry::Mesh sphere;
        // Generate sphere triangles
        for (int i = 0; i < segments; ++i) {
            for (int j = 0; j < segments; ++j) {
                // Calculate sphere vertices and triangles
                // ...
            }
        }
        sphere.calculate_bounds();
        return sphere;
    }

    static geometry::Mesh create_benchy() {
        geometry::Mesh benchy;
        // Load or generate 3D Benchy test model
        return benchy;
    }
};

// Custom assertions for geometry operations
MATCHER_P(IsPointNear, expected_point, "") {
    double tolerance = 1e-6;
    return std::abs(arg.x - expected_point.x) < tolerance &&
           std::abs(arg.y - expected_point.y) < tolerance &&
           std::abs(arg.z - expected_point.z) < tolerance;
}

MATCHER_P(IsMeshValid, "", "") {
    return !arg.triangles.empty() &&
           arg.bounds.is_valid &&
           arg.triangle_count() > 0;
}

// Custom test macros
#define EXPECT_MESH_EQ(expected, actual) \
    EXPECT_EQ(expected.triangle_count(), actual.triangle_count()); \
    EXPECT_THAT(expected.bounds.min_point, IsPointNear(actual.bounds.min_point)); \
    EXPECT_THAT(expected.bounds.max_point, IsPointNear(actual.bounds.max_point))

#define EXPECT_TRIANGLE_VALID(triangle) \
    EXPECT_FALSE(triangle.is_degenerate()); \
    EXPECT_GT(triangle.area(), 0.0)
```

---

## Integration Testing

### Integration Test Framework

```cpp
class IntegrationTestFramework {
public:
    struct TestScenario {
        std::string name;
        std::string description;
        std::function<void()> test_function;
        std::chrono::milliseconds timeout{5000};
    };

    void register_test(const TestScenario& scenario);
    void run_all_tests();
    TestResults run_specific_test(const std::string& name);

private:
    std::vector<TestScenario> test_scenarios_;
    TestResults current_results_;

    void setup_test_environment();
    void teardown_test_environment();
    void validate_test_results(const TestScenario& scenario);
};

// Slicing workflow integration test
TEST(IntegrationTest, CompleteSlicingWorkflow) {
    IntegrationTestFramework framework;

    framework.register_test({
        "Complete Slicing Workflow",
        "Test complete slicing from STL to G-code",
        []() {
            // 1. Load test model
            auto loader = io::MultiFormatLoader();
            auto model = loader.load_model("test_data/benchy.stl");
            ASSERT_TRUE(model.is_valid());

            // 2. Configure print settings
            config::PrintConfig config;
            config.set_layer_height(0.2);
            config.set_infill_density(0.15);
            config.set_perimeter_count(3);

            // 3. Slice model
            slicing::SlicingEngine slicer;
            auto layers = slicer.slice_mesh(model.mesh, config.to_slicing_params());
            ASSERT_FALSE(layers.empty());

            // 4. Generate G-code
            output::GCodeGenerator gcode_gen;
            auto gcode = gcode_gen.generate(layers);
            ASSERT_FALSE(gcode.empty());

            // 5. Validate output
            EXPECT_TRUE(gcode_contains_required_commands(gcode));
            EXPECT_GT(calculate_print_time(gcode), 0);
            EXPECT_GT(calculate_material_usage(gcode), 0);
        },
        std::chrono::milliseconds{30000}  // 30 second timeout
    });

    framework.run_all_tests();
}
```

### Component Integration Tests

```cpp
// Test integration between loader and slicer
TEST(IntegrationTest, LoaderSlicerIntegration) {
    // Setup test environment
    TestEnvironment env;
    env.setup_test_files();

    // Create components
    io::MultiFormatLoader loader;
    slicing::SlicingEngine slicer;

    // Test multiple file formats
    std::vector<std::string> test_files = {
        "test_data/cube.stl",
        "test_data/sphere.obj",
        "test_data/complex.3mf"
    };

    for (const auto& filename : test_files) {
        SCOPED_TRACE("Testing file: " + filename);

        // Load model
        auto model = loader.load_model(filename);
        ASSERT_TRUE(model.is_valid()) << "Failed to load: " << filename;

        // Slice with multiple configurations
        std::vector<config::PrintConfig> configs = {
            create_fast_config(),
            create_quality_config(),
            create_balanced_config()
        };

        for (const auto& config : configs) {
            SCOPED_TRACE("Testing config: " + config.get_name());

            auto layers = slicer.slice_mesh(model.mesh, config.to_slicing_params());
            EXPECT_FALSE(layers.empty());
            EXPECT_GT(layers.size(), 10);  // Minimum layer count

            // Validate layer consistency
            validate_layer_consistency(layers);
        }
    }
}

// GPU-CPU integration test
TEST(IntegrationTest, GPUCPUFallback) {
    // Test GPU acceleration with fallback to CPU
    gpu::GPUComputeFramework gpu_framework;

    // Initialize GPU
    bool gpu_available = gpu_framework.initialize();

    geometry::Mesh test_mesh = TestMeshFactory::create_complex_mesh();

    if (gpu_available) {
        // Test GPU path
        auto gpu_result = test_gpu_processing(test_mesh, gpu_framework);
        ASSERT_TRUE(gpu_result.success);

        // Force CPU fallback
        gpu_framework.simulate_gpu_failure();

        // Test CPU fallback
        auto cpu_result = test_cpu_processing(test_mesh);
        ASSERT_TRUE(cpu_result.success);

        // Compare results
        EXPECT_NEAR(gpu_result.processing_time,
                   cpu_result.processing_time * 0.5,  // GPU should be faster
                   cpu_result.processing_time * 0.1);  // 10% tolerance
    } else {
        // Test CPU-only path
        auto cpu_result = test_cpu_processing(test_mesh);
        ASSERT_TRUE(cpu_result.success);
    }
}
```

### Real-world Scenario Tests

```cpp
// Test with real-world models and scenarios
class RealWorldTestSuite : public ::testing::Test {
protected:
    std::vector<geometry::Mesh> real_world_models_;

    void SetUp() override {
        // Load various real-world models
        real_world_models_ = {
            load_real_model("benchy"),
            load_real_model("calibration_cube"),
            load_real_model("mechanical_part"),
            load_real_model("artistic_sculpture")
        };
    }

    geometry::Mesh load_real_model(const std::string& model_name) {
        // Load from test data directory
        std::string filename = "test_data/real_world/" + model_name + ".stl";
        io::MultiFormatLoader loader;
        return loader.load_model(filename).mesh;
    }
};

TEST_F(RealWorldTestSuite, PrintQualityOptimization) {
    for (const auto& model : real_world_models_) {
        SCOPED_TRACE("Testing model with " +
                    std::to_string(model.triangle_count()) + " triangles");

        // Test quality optimization
        ai::AIOrientationOptimizer optimizer;
        auto result = optimizer.optimize_orientation(
            model,
            ai::OptimizationObjectives::quality_focused()
        );

        EXPECT_TRUE(result.success);
        EXPECT_GT(result.quality_score, 0.7);
        EXPECT_LT(result.support_volume, model.bounds.volume() * 0.3);
    }
}

TEST_F(RealWorldTestSuite, PerformanceBenchmark) {
    PerformanceMetricsCollector metrics;

    for (const auto& model : real_world_models_) {
        auto start_time = std::chrono::high_resolution_clock::now();

        // Perform complete slicing workflow
        auto result = slice_model_with_default_settings(model);

        auto end_time = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(
            end_time - start_time);

        metrics.record_timing(model.triangle_count(), duration.count());

        // Performance assertions
        EXPECT_LT(duration.count(), 30000);  // 30 seconds max
        EXPECT_GT(result.layers.size(), 10);
        EXPECT_GT(result.estimated_print_time, 60);  // 1 minute minimum
    }

    // Generate performance report
    metrics.generate_report();
}
```

---

## Performance Testing

### Google Benchmark Integration

```cpp
#include <benchmark/benchmark.h>

// Benchmark mesh loading
static void BM_MeshLoading(benchmark::State& state) {
    io::MultiFormatLoader loader;
    std::string filename = "test_data/large_model.stl";

    for (auto _ : state) {
        auto result = loader.try_load_model(filename);
        benchmark::DoNotOptimize(result);
    }
}
BENCHMARK(BM_MeshLoading)->Unit(benchmark::kMillisecond);

// Benchmark slicing with different layer heights
static void BM_SlicingLayerHeight(benchmark::State& state) {
    auto mesh = TestMeshFactory::create_complex_mesh();
    slicing::SlicingEngine slicer;

    double layer_height = static_cast<double>(state.range(0)) / 1000.0; // Convert to mm

    for (auto _ : state) {
        slicing::SlicingParameters params;
        params.layer_height = layer_height;
        params.perimeter_count = 3;
        params.infill_density = 0.2;

        auto layers = slicer.slice_mesh(mesh, params);
        benchmark::DoNotOptimize(layers);
    }
}
BENCHMARK(BM_SlicingLayerHeight)->Range(50, 400)->Unit(benchmark::kMillisecond);

// Benchmark GPU vs CPU performance
static void BM_GPUvsCPUSlicing(benchmark::State& state) {
    auto mesh = TestMeshFactory::create_large_mesh();
    bool use_gpu = state.range(0);

    if (use_gpu) {
        gpu::GPUComputeFramework gpu_framework;
        if (!gpu_framework.initialize()) {
            state.SkipWithError("GPU not available");
            return;
        }

        gpu::GPUSlicer gpu_slicer(gpu_framework);

        for (auto _ : state) {
            auto result = gpu_slicer.slice_mesh(mesh, default_slicing_params());
            benchmark::DoNotOptimize(result);
        }
    } else {
        slicing::SlicingEngine cpu_slicer;

        for (auto _ : state) {
            auto result = cpu_slicer.slice_mesh(mesh, default_slicing_params());
            benchmark::DoNotOptimize(result);
        }
    }
}
BENCHMARK(BM_GPUvsCPUSlicing)->ArgName("CPU")->Arg(0);
BENCHMARK(BM_GPUvsCPUSlicing)->ArgName("GPU")->Arg(1);

// Custom benchmark fixture
class SlicingBenchmark : public benchmark::Fixture {
public:
    void SetUp(const benchmark::State& state) override {
        mesh_ = TestMeshFactory::create_mesh_with_triangles(state.range(0));
    }

    void TearDown(const benchmark::State& state) override {
        // Cleanup
    }

protected:
    geometry::Mesh mesh_;
};

BENCHMARK_DEFINE_F(SlicingBenchmark, TriangleScaling)(benchmark::State& state) {
    slicing::SlicingEngine slicer;

    for (auto _ : state) {
        auto layers = slicer.slice_mesh(mesh_, default_slicing_params());
        benchmark::DoNotOptimize(layers);
    }
}
BENCHMARK_REGISTER_F(SlicingBenchmark, TriangleScaling)
    ->Range(1000, 1000000)
    ->Unit(benchmark::kMillisecond);
```

### Performance Analysis Tools

```cpp
class PerformanceAnalyzer {
public:
    struct PerformanceProfile {
        std::string algorithm_name;
        std::vector<double> execution_times;
        double mean_time;
        double median_time;
        double std_deviation;
        double min_time;
        double max_time;
        std::map<std::string, double> sub_operation_times;
    };

    PerformanceProfile analyze_algorithm(
        const std::string& algorithm_name,
        std::function<void()> algorithm_function,
        int iterations = 100
    );

    void compare_algorithms(
        const std::vector<std::pair<std::string, std::function<void()>>>& algorithms
    );

    void generate_performance_report(const std::string& output_file);

private:
    std::map<std::string, PerformanceProfile> profiles_;

    double calculate_mean(const std::vector<double>& values);
    double calculate_median(std::vector<double> values);
    double calculate_std_deviation(const std::vector<double>& values, double mean);
};

// Memory usage benchmark
class MemoryBenchmark {
public:
    struct MemoryUsage {
        size_t peak_memory_mb;
        size_t current_memory_mb;
        std::vector<size_t> memory_timeline;
        std::chrono::milliseconds duration;
    };

    MemoryUsage benchmark_memory_usage(
        std::function<void()> operation,
        const std::string& operation_name
    );

private:
    size_t get_current_memory_usage();
    void track_memory_usage(std::vector<size_t>& timeline);
};

// Cache performance testing
class CachePerformanceTester {
public:
    struct CacheMetrics {
        double hit_rate;
        double miss_rate;
        double average_access_time;
        size_t total_accesses;
        size_t cache_hits;
        size_t cache_misses;
    };

    CacheMetrics test_cache_performance(
        size_t cache_size,
        std::function<std::string(int)> key_generator,
        std::function<int(const std::string&)> value_computer,
        int test_iterations = 10000
    );
};
```

### Performance Regression Testing

```cpp
class PerformanceRegressionTest {
public:
    struct PerformanceBaseline {
        std::string test_name;
        double max_execution_time;
        double max_memory_usage;
        double max_cpu_usage;
        std::chrono::system_clock::time_point baseline_date;
    };

    void load_baselines(const std::string& baseline_file);
    void run_regression_tests();
    void update_baselines();

private:
    std::vector<PerformanceBaseline> baselines_;
    TestResults current_results_;

    bool check_regression(const PerformanceBaseline& baseline,
                         const TestResult& current);
    void generate_regression_report();
};

// Automated performance monitoring
class PerformanceMonitor {
public:
    void start_monitoring();
    void stop_monitoring();
    PerformanceReport get_report();

private:
    std::thread monitor_thread_;
    std::atomic<bool> monitoring_{false};
    PerformanceData current_data_;

    void monitor_loop();
    void collect_system_metrics();
    void collect_application_metrics();
};
```

---

## Regression Testing

### Regression Test Framework

```cpp
class RegressionTestManager {
public:
    struct RegressionTest {
        std::string name;
        std::string description;
        std::string input_file;
        std::string expected_output_file;
        double tolerance = 1e-6;
        std::chrono::milliseconds timeout{10000};
        bool critical = false;  // Critical tests block releases
    };

    void load_test_suite(const std::string& test_directory);
    TestResults run_regression_tests();
    void generate_regression_report(const std::string& output_file);
    void update_baselines();

private:
    std::vector<RegressionTest> tests_;
    std::string baseline_directory_;

    bool run_single_test(const RegressionTest& test);
    bool compare_with_baseline(const std::string& actual,
                              const std::string& expected,
                              double tolerance);
    void handle_test_failure(const RegressionTest& test,
                           const std::string& error_message);
};

// Geometry regression tests
class GeometryRegressionTest {
public:
    void run_all_geometry_regression_tests();

private:
    void test_triangle_operations();
    void test_mesh_operations();
    void test_bounding_box_calculations();
    void test_transformation_matrices();
};

void GeometryRegressionTest::test_triangle_operations() {
    struct TriangleTestCase {
        std::string name;
        geometry::Triangle triangle;
        double expected_area;
        geometry::Point3D expected_normal;
    };

    std::vector<TriangleTestCase> test_cases = {
        {
            "Unit Right Triangle",
            geometry::Triangle({0,0,0}, {1,0,0}, {0,1,0}),
            0.5,
            geometry::Point3D(0, 0, 1)
        },
        {
            "Equilateral Triangle",
            geometry::Triangle({0,0,0}, {1,0,0}, {0.5, std::sqrt(3)/2, 0}),
            std::sqrt(3)/4,
            geometry::Point3D(0, 0, 1)
        }
    };

    for (const auto& test_case : test_cases) {
        SCOPED_TRACE("Testing: " + test_case.name);

        double actual_area = test_case.triangle.area();
        geometry::Point3D actual_normal = test_case.triangle.normal();

        EXPECT_NEAR(actual_area, test_case.expected_area, 1e-10);
        EXPECT_THAT(actual_normal, IsPointNear(test_case.expected_normal));
    }
}
```

### Automated Baseline Management

```cpp
class BaselineManager {
public:
    struct BaselineEntry {
        std::string test_name;
        std::string test_hash;
        std::string baseline_data;
        std::chrono::system_clock::time_point created;
        std::string version;
        std::string environment_info;
    };

    void load_baselines(const std::string& baseline_file);
    void save_baselines(const std::string& baseline_file);
    std::optional<BaselineEntry> get_baseline(const std::string& test_name);
    void update_baseline(const std::string& test_name,
                        const std::string& baseline_data,
                        bool force_update = false);

    bool validate_baselines();
    void cleanup_old_baselines();

private:
    std::unordered_map<std::string, BaselineEntry> baselines_;
    std::string baseline_file_;

    std::string calculate_test_hash(const std::string& test_name);
    std::string get_environment_info();
    bool is_baseline_outdated(const BaselineEntry& baseline);
};

// Output comparison utilities
class OutputComparator {
public:
    struct ComparisonResult {
        bool identical;
        std::vector<std::string> differences;
        double similarity_score;
        std::string summary;
    };

    ComparisonResult compare_gcode_files(
        const std::string& file1,
        const std::string& file2
    );

    ComparisonResult compare_mesh_files(
        const std::string& file1,
        const std::string& file2,
        double tolerance = 1e-6
    );

    ComparisonResult compare_layer_slices(
        const std::vector<slicing::LayerSlice>& layers1,
        const std::vector<slicing::LayerSlice>& layers2
    );

private:
    bool compare_gcode_commands(const std::string& cmd1, const std::string& cmd2);
    bool compare_triangles(const geometry::Triangle& tri1,
                          const geometry::Triangle& tri2,
                          double tolerance);
};
```

### Visual Regression Testing

```cpp
class VisualRegressionTest {
public:
    struct VisualTestResult {
        bool passed;
        double pixel_difference;
        std::string difference_image_path;
        std::string baseline_image_path;
        std::string actual_image_path;
    };

    VisualTestResult test_slicer_visual_output(
        const geometry::Mesh& mesh,
        const config::PrintConfig& config,
        const std::string& test_name
    );

    void generate_baseline_images(const std::string& output_directory);

private:
    std::string generate_preview_image(
        const geometry::Mesh& mesh,
        const config::PrintConfig& config
    );

    double calculate_image_difference(
        const std::string& image1_path,
        const std::string& image2_path
    );

    void save_difference_image(
        const std::string& image1_path,
        const std::string& image2_path,
        const std::string& output_path
    );
};
```

---

## Quality Assurance

### Code Quality Metrics

```cpp
class CodeQualityAnalyzer {
public:
    struct QualityMetrics {
        double test_coverage;
        double code_complexity;
        double maintainability_index;
        int cyclomatic_complexity;
        int lines_of_code;
        int comment_ratio;
        std::vector<std::string> issues;
    };

    QualityMetrics analyze_code_quality(const std::string& source_directory);
    void generate_quality_report(const QualityMetrics& metrics);
    bool meets_quality_thresholds(const QualityMetrics& metrics);

private:
    std::vector<std::string> analyze_test_coverage();
    std::vector<std::string> analyze_code_complexity();
    double calculate_maintainability_index();
};

// Static analysis integration
class StaticAnalyzer {
public:
    struct AnalysisResult {
        std::vector<std::string> errors;
        std::vector<std::string> warnings;
        std::vector<std::string> suggestions;
        bool passes_analysis;
    };

    AnalysisResult run_static_analysis(const std::string& source_file);
    AnalysisResult run_clang_tidy(const std::string& source_file);
    AnalysisResult run_cppcheck(const std::string& source_file);

private:
    std::string execute_command(const std::string& command);
    void parse_analysis_output(const std::string& output, AnalysisResult& result);
};
```

### Continuous Quality Monitoring

```cpp
class QualityMonitor {
public:
    struct QualityReport {
        double overall_score;
        std::map<std::string, double> category_scores;
        std::vector<QualityIssue> issues;
        std::vector<QualityRecommendation> recommendations;
        std::chrono::system_clock::time_point generated_at;
    };

    void start_monitoring();
    QualityReport generate_quality_report();
    void set_quality_thresholds(const QualityThresholds& thresholds);

private:
    QualityThresholds thresholds_;
    std::thread monitor_thread_;
    std::atomic<bool> monitoring_{false};

    void monitor_loop();
    std::vector<QualityMetric> collect_quality_metrics();
    std::vector<QualityIssue> detect_quality_issues();
    std::vector<QualityRecommendation> generate_recommendations();
};
```

### Test Environment Management

```cpp
class TestEnvironment {
public:
    void setup();
    void teardown();
    void reset();

    template<typename T>
    T get_test_resource(const std::string& resource_name);

    std::string get_temp_directory();
    std::string get_test_data_directory();

private:
    std::string temp_directory_;
    std::string test_data_directory_;
    std::unordered_map<std::string, std::any> resources_;

    void create_temp_directory();
    void cleanup_temp_directory();
    void load_test_resources();
};

// Test data management
class TestDataManager {
public:
    void generate_test_data(const std::string& output_directory);
    void validate_test_data(const std::string& data_directory);
    std::vector<std::string> get_test_models();
    std::vector<std::string> get_test_configurations();

private:
    std::string data_directory_;
    std::vector<std::string> test_models_;
    std::vector<std::string> test_configs_;

    void generate_test_meshes();
    void generate_test_configurations();
    void create_test_index();
};
```

---

## Test Data Management

### Test Data Generation

```cpp
class TestDataGenerator {
public:
    struct GeneratedData {
        std::string name;
        std::string file_path;
        std::string description;
        std::map<std::string, std::string> metadata;
    };

    std::vector<GeneratedData> generate_test_dataset(
        const std::string& output_directory,
        const TestDataConfig& config
    );

private:
    void generate_geometric_shapes(const std::string& output_dir);
    void generate_real_world_models(const std::string& output_dir);
    void generate_edge_cases(const std::string& output_dir);
    void generate_performance_test_data(const std::string& output_dir);
};

// Parametric test data generation
class ParametricTestGenerator {
public:
    template<typename T>
    std::vector<T> generate_parameter_range(
        T start, T end, T step,
        std::function<T(T)> transform = [](T x) { return x; }
    );

    std::vector<config::PrintConfig> generate_config_variations();
    std::vector<geometry::Mesh> generate_mesh_variations();
    std::vector<slicing::SlicingParameters> generate_slicing_variations();
};
```

### Test Data Validation

```cpp
class TestDataManager {
public:
    struct ValidationResult {
        bool is_valid;
        std::vector<std::string> errors;
        std::vector<std::string> warnings;
        double completeness_score;
    };

    ValidationResult validate_test_data(const std::string& data_directory);
    void repair_test_data(const std::string& data_directory);
    void generate_data_report(const std::string& data_directory);

private:
    bool validate_mesh_files(const std::string& directory);
    bool validate_config_files(const std::string& directory);
    bool validate_baseline_files(const std::string& directory);
};
```

---

## Continuous Integration

### CI/CD Pipeline Configuration

```yaml
# .github/workflows/ci.yml
name: TurboSnail CI Pipeline

on:
  push:
    branches: [ main, develop ]
  pull_request:
    branches: [ main ]

jobs:
  test:
    runs-on: ${{ matrix.os }}
    strategy:
      matrix:
        os: [windows-latest, ubuntu-latest]
        build_type: [Debug, Release]
        compiler: [gcc, clang]

    steps:
    - uses: actions/checkout@v3

    - name: Setup Dependencies
      run: |
        ./scripts/setup_dependencies.sh

    - name: Configure CMake
      run: |
        cmake -B build \
              -DCMAKE_BUILD_TYPE=${{ matrix.build_type }} \
              -DTURBOSNAIL_ENABLE_TESTS=ON \
              -DTURBOSNAIL_ENABLE_BENCHMARKS=ON

    - name: Build
      run: |
        cmake --build build --config ${{ matrix.build_type }}

    - name: Run Unit Tests
      run: |
        ctest --test-dir build -C ${{ matrix.build_type }} --output-on-failure

    - name: Run Integration Tests
      run: |
        ./scripts/run_integration_tests.sh

    - name: Run Performance Tests
      run: |
        ./scripts/run_performance_tests.sh

    - name: Run Regression Tests
      run: |
        ./scripts/run_regression_tests.sh

    - name: Generate Coverage Report
      if: matrix.os == 'ubuntu-latest' && matrix.build_type == 'Debug'
      run: |
        ./scripts/generate_coverage.sh

    - name: Upload Coverage
      if: matrix.os == 'ubuntu-latest' && matrix.build_type == 'Debug'
      uses: codecov/codecov-action@v3

  quality:
    runs-on: ubuntu-latest
    steps:
    - uses: actions/checkout@v3

    - name: Run Static Analysis
      run: |
        ./scripts/run_static_analysis.sh

    - name: Check Code Style
      run: |
        ./scripts/check_code_style.sh

    - name: Security Scan
      run: |
        ./scripts/security_scan.sh
```

### Automated Testing Scripts

```bash
#!/bin/bash
# scripts/run_all_tests.sh

set -e

echo "=== TurboSnail Test Suite ==="

# Setup
echo "Setting up test environment..."
./scripts/setup_test_env.sh

# Unit tests
echo "Running unit tests..."
ctest --test-dir build --output-on-failure --timeout 300

# Integration tests
echo "Running integration tests..."
./build/tests/integration_tests --gtest_output=xml:test_results/integration.xml

# Performance tests
echo "Running performance tests..."
./build/tests/performance_tests --benchmark_out=test_results/performance.json

# Regression tests
echo "Running regression tests..."
python scripts/run_regression_tests.py

# Code coverage
if [[ "$RUN_COVERAGE" == "true" ]]; then
    echo "Generating coverage report..."
    lcov --capture --directory build --output-file coverage.info
    lcov --remove coverage.info '/usr/*' --output-file coverage.info
    genhtml coverage.info --output-directory coverage_report
fi

echo "=== Test Suite Complete ==="
```

---

## Test Reporting and Metrics

### Test Result Aggregation

```cpp
class TestResultAggregator {
public:
    struct AggregatedResults {
        int total_tests;
        int passed_tests;
        int failed_tests;
        int skipped_tests;
        double pass_rate;
        std::chrono::milliseconds total_duration;
        std::vector<TestSuiteResult> suite_results;
        std::vector<TestFailure> failures;
    };

    AggregatedResults aggregate_results(const std::string& results_directory);
    void generate_html_report(const AggregatedResults& results,
                               const std::string& output_file);
    void generate_xml_report(const AggregatedResults& results,
                            const std::string& output_file);

private:
    std::vector<TestSuiteResult> parse_test_results(const std::string& directory);
    TestSuiteResult parse_gtest_xml(const std::string& xml_file);
    TestSuiteResult parse_benchmark_json(const std::string& json_file);
};
```

### Performance Trend Analysis

```cpp
class PerformanceTrendAnalyzer {
public:
    struct TrendData {
        std::string test_name;
        std::vector<PerformanceDataPoint> data_points;
        TrendDirection trend;
        double regression_threshold;
        bool regression_detected;
    };

    void load_historical_data(const std::string& data_directory);
    std::vector<TrendData> analyze_trends();
    void generate_trend_report(const std::string& output_file);
    void alert_on_regression();

private:
    std::map<std::string, std::vector<PerformanceDataPoint>> historical_data_;

    TrendDirection calculate_trend(const std::vector<PerformanceDataPoint>& data);
    bool detect_regression(const std::vector<PerformanceDataPoint>& data,
                          double threshold);
};
```

### Dashboard Generation

```cpp
class TestDashboard {
public:
    void generate_dashboard(const std::string& output_directory);
    void update_dashboard(const TestResults& new_results);

private:
    void generate_html_dashboard();
    void generate_charts_and_graphs();
    void generate_summary_statistics();

    std::string dashboard_directory_;
    TestResults latest_results_;
};
```

---

## Testing Best Practices

### Test Organization Guidelines

```cpp
// File organization example
tests/
├── unit/
│   ├── geometry/
│   │   ├── test_triangle.cpp
│   │   ├── test_mesh.cpp
│   │   └── test_transformation.cpp
│   ├── slicing/
│   │   ├── test_layer_generation.cpp
│   │   ├── test_perimeter_generation.cpp
│   │   └── test_infill_generation.cpp
│   ├── io/
│   │   ├── test_mesh_loader.cpp
│   │   └── test_gcode_generator.cpp
│   └── utils/
│       ├── test_math.cpp
│       └── test_memory_pool.cpp
├── integration/
│   ├── test_complete_workflow.cpp
│   ├── test_gpu_integration.cpp
│   └── test_file_format_integration.cpp
├── performance/
│   ├── test_slicing_performance.cpp
│   ├── test_memory_usage.cpp
│   └── test_gpu_performance.cpp
├── regression/
│   ├── test_geometry_regression.cpp
│   ├── test_slicing_regression.cpp
│   └── test_output_regression.cpp
└── data/
    ├── meshes/
    ├── configs/
    └── baselines/
```

### Test Naming Conventions

```cpp
// Good test naming examples
TEST(GeometryTest, TriangleAreaCalculation_WithValidTriangle_ReturnsCorrectArea);
TEST(GeometryTest, TriangleNormalCalculation_WithDegenerateTriangle_ThrowsException);
TEST(SlicingTest, LayerGeneration_WithValidMesh_ProducesCorrectLayerCount);
TEST(SlicingTest, LayerGeneration_WithEmptyMesh_ReturnsEmptyLayers);
TEST(PerformanceTest, MeshLoading_WithLargeModel_CompletesWithinTimeout);
TEST(RegressionTest, GCodeGeneration_WithBenchyModel_MatchesBaseline);

// Test fixture naming
class MeshLoaderTest : public ::testing::Test {};
class SlicingEnginePerformanceTest : public ::testing::Test {};
class FileFormatRegressionTest : public ::testing::Test {};
```

### Test Data Management Best Practices

```cpp
// Test data best practices
class TestDataExample {
public:
    // Use factory methods for test data creation
    static geometry::Mesh create_simple_cube() { /* ... */ }
    static geometry::Mesh create_complex_mesh() { /* ... */ }
    static config::PrintConfig create_standard_config() { /* ... */ }

    // Use test data builders
    class MeshBuilder {
    public:
        MeshBuilder& add_triangle(const geometry::Triangle& tri);
        MeshBuilder& set_bounds(const geometry::BoundingBox& bounds);
        geometry::Mesh build();
    };

private:
    // Keep test data small and focused
    // Use deterministic generation
    // Document test data characteristics
};
```

### Continuous Testing Practices

```bash
# Pre-commit hook example
#!/bin/bash
# .git/hooks/pre-commit

echo "Running pre-commit tests..."

# Quick unit tests
ctest --test-dir build --output-on-failure --timeout 60

# Code style check
./scripts/check_code_style.sh

# Static analysis (quick scan)
./scripts/quick_static_analysis.sh

# Basic compilation test
cmake --build build --config Release

echo "Pre-commit checks passed!"
```

This comprehensive testing framework documentation ensures that TurboSnail maintains high quality, reliability, and performance throughout its development lifecycle. The testing strategy covers all aspects of the 3D slicing engine, from individual components to complete workflows, with automated regression prevention and performance monitoring.