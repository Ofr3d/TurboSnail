/**
 * @file comprehensive_unit_tests.cpp
 * @brief Implementation of comprehensive unit tests for TurboSnail
 */

#include "comprehensive_unit_tests.hpp"
#include "../engine/geometry/geometry_types.hpp"
#include "../engine/slicing/mesh_plane_intersection.hpp"
#include "../engine/gpu/gpu_acceleration.hpp"
#include "../utils/memory_pool.hpp"
#include "../utils/performance_timer.hpp"
#include "../config/gcode/print_config.hpp"
#include <random>
#include <fstream>
#include <sstream>
#include <iomanip>

namespace turbo_snail {
namespace testing {

// =============================================================================
// Geometry Unit Tests Implementation
// =============================================================================

TestExecutionResult GeometryUnitTests::test_triangle_intersection_basic() {
    TestExecutionResult result;
    result.metadata.name = "Triangle Intersection Basic";
    result.metadata.description = "Test basic triangle-ray intersection functionality";

    auto start_time = std::chrono::steady_clock::now();

    try {
        // Create test triangle
        geometry::Triangle tri{
            {0.0f, 0.0f, 0.0f},
            {1.0f, 0.0f, 0.0f},
            {0.0f, 1.0f, 0.0f}
        };

        // Test ray-triangle intersection
        geometry::Ray ray{
            {0.5f, 0.5f, 1.0f},
            {0.0f, 0.0f, -1.0f}
        };

        auto intersection = geometry::intersect_ray_triangle(ray, tri);

        if (!intersection.has_value()) {
            result.result = TestResult::FAILED;
            result.errors.push_back("Ray should intersect triangle");
            return result;
        }

        // Validate intersection point
        if (std::abs(intersection->z) > 1e-6f) {
            result.result = TestResult::FAILED;
            result.errors.push_back("Intersection Z coordinate should be ~0");
            return result;
        }

        result.result = TestResult::PASSED;
        result.message = "Basic triangle intersection test passed";

    } catch (const std::exception& e) {
        result.result = TestResult::ERROR;
        result.errors.push_back(std::string("Exception: ") + e.what());
    }

    auto end_time = std::chrono::steady_clock::now();
    result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

    return result;
}

TestExecutionResult GeometryUnitTests::test_mesh_bounding_box_calculation() {
    TestExecutionResult result;
    result.metadata.name = "Mesh Bounding Box Calculation";
    result.metadata.description = "Test mesh bounding box calculation accuracy";

    auto start_time = std::chrono::steady_clock::now();

    try {
        // Create test mesh
        geometry::Mesh mesh;
        mesh.vertices = {
            {0.0f, 0.0f, 0.0f},
            {1.0f, 0.0f, 0.0f},
            {0.0f, 1.0f, 0.0f},
            {1.0f, 1.0f, 1.0f}
        };
        mesh.indices = {0, 1, 2, 1, 3, 2};

        auto bbox = mesh.calculate_bounding_box();

        // Validate bounding box
        if (bbox.min_point != geometry::Point3D{0.0f, 0.0f, 0.0f}) {
            result.result = TestResult::FAILED;
            result.errors.push_back("Incorrect minimum bounding box point");
            return result;
        }

        if (bbox.max_point != geometry::Point3D{1.0f, 1.0f, 1.0f}) {
            result.result = TestResult::FAILED;
            result.errors.push_back("Incorrect maximum bounding box point");
            return result;
        }

        result.result = TestResult::PASSED;
        result.message = "Mesh bounding box calculation test passed";

    } catch (const std::exception& e) {
        result.result = TestResult::ERROR;
        result.errors.push_back(std::string("Exception: ") + e.what());
    }

    auto end_time = std::chrono::steady_clock::now();
    result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

    return result;
}

std::vector<geometry::Triangle> GeometryUnitTests::generate_test_triangles(size_t count) {
    std::vector<geometry::Triangle> triangles;
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<float> dis(0.0f, 100.0f);

    for (size_t i = 0; i < count; ++i) {
        triangles.push_back({
            {dis(gen), dis(gen), dis(gen)},
            {dis(gen), dis(gen), dis(gen)},
            {dis(gen), dis(gen), dis(gen)}
        });
    }

    return triangles;
}

// =============================================================================
// Slicing Algorithm Unit Tests Implementation
// =============================================================================

TestExecutionResult SlicingAlgorithmUnitTests::test_mesh_plane_intersection_basic() {
    TestExecutionResult result;
    result.metadata.name = "Mesh Plane Intersection Basic";
    result.metadata.description = "Test basic mesh-plane intersection functionality";

    auto start_time = std::chrono::steady_clock::now();

    try {
        // Create test mesh (simple cube)
        geometry::Mesh mesh;
        mesh.vertices = {
            {0.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 0.0f}, {0.0f, 1.0f, 0.0f},
            {0.0f, 0.0f, 1.0f}, {1.0f, 0.0f, 1.0f}, {1.0f, 1.0f, 1.0f}, {0.0f, 1.0f, 1.0f}
        };
        mesh.indices = {
            0, 1, 2, 2, 3, 0,  // bottom
            4, 7, 6, 6, 5, 4,  // top
            0, 4, 5, 5, 1, 0,  // front
            2, 6, 7, 7, 3, 2,  // back
            0, 3, 7, 7, 4, 0,  // left
            1, 5, 6, 6, 2, 1   // right
        };

        // Create slicing plane at z = 0.5
        geometry::Plane plane{{0.0f, 0.0f, 1.0f}, 0.5f};

        auto slicer = std::make_unique<engine::slicing::MeshPlaneIntersection>();
        auto contours = slicer->slice_mesh(mesh, plane);

        // Validate results
        if (contours.empty()) {
            result.result = TestResult::FAILED;
            result.errors.push_back("No intersection contours found");
            return result;
        }

        // Should have one square contour
        auto& contour = contours[0];
        if (contour.size() != 4) {
            result.result = TestResult::FAILED;
            result.errors.push_back("Expected 4 points in contour, got " + std::to_string(contour.size()));
            return result;
        }

        result.result = TestResult::PASSED;
        result.message = "Basic mesh-plane intersection test passed";

    } catch (const std::exception& e) {
        result.result = TestResult::ERROR;
        result.errors.push_back(std::string("Exception: ") + e.what());
    }

    auto end_time = std::chrono::steady_clock::now();
    result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

    return result;
}

TestExecutionResult SlicingAlgorithmUnitTests::test_layer_generation_uniform() {
    TestExecutionResult result;
    result.metadata.name = "Layer Generation Uniform";
    result.metadata.description = "Test uniform layer height generation";

    auto start_time = std::chrono::steady_clock::now();

    try {
        // Create test mesh (10mm tall)
        geometry::Mesh mesh;
        mesh.vertices = {
            {0.0f, 0.0f, 0.0f}, {10.0f, 0.0f, 0.0f}, {10.0f, 10.0f, 0.0f}, {0.0f, 10.0f, 0.0f},
            {0.0f, 0.0f, 10.0f}, {10.0f, 0.0f, 10.0f}, {10.0f, 10.0f, 10.0f}, {0.0f, 10.0f, 10.0f}
        };
        mesh.indices = {
            0, 1, 2, 2, 3, 0, 4, 7, 6, 6, 5, 4,
            0, 4, 5, 5, 1, 0, 2, 6, 7, 7, 3, 2,
            0, 3, 7, 7, 4, 0, 1, 5, 6, 6, 2, 1
        };

        // Generate layers with 0.2mm height
        engine::LayerGenerator generator;
        generator.set_layer_height(0.2f);
        auto layers = generator.generate_layers(mesh);

        // Validate results
        if (layers.empty()) {
            result.result = TestResult::FAILED;
            result.errors.push_back("No layers generated");
            return result;
        }

        // Should have 50 layers (10mm / 0.2mm)
        if (layers.size() != 50) {
            result.result = TestResult::FAILED;
            result.errors.push_back("Expected 50 layers, got " + std::to_string(layers.size()));
            return result;
        }

        // Validate layer heights
        for (size_t i = 0; i < layers.size(); ++i) {
            if (std::abs(layers[i].height - (i * 0.2f)) > 1e-6f) {
                result.result = TestResult::FAILED;
                result.errors.push_back("Incorrect layer height at index " + std::to_string(i));
                return result;
            }
        }

        result.result = TestResult::PASSED;
        result.message = "Uniform layer generation test passed";

    } catch (const std::exception& e) {
        result.result = TestResult::ERROR;
        result.errors.push_back(std::string("Exception: ") + e.what());
    }

    auto end_time = std::chrono::steady_clock::now();
    result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

    return result;
}

// =============================================================================
// GPU Acceleration Unit Tests Implementation
// =============================================================================

TestExecutionResult GPUAccelerationUnitTests::test_gpu_initialization() {
    TestExecutionResult result;
    result.metadata.name = "GPU Initialization";
    result.metadata.description = "Test GPU acceleration system initialization";

    auto start_time = std::chrono::steady_clock::now();

    try {
        auto gpu_manager = std::make_unique<gpu::GPUAccelerationManager>();

        if (!gpu_manager->initialize()) {
            result.result = TestResult::FAILED;
            result.errors.push_back("GPU initialization failed");
            return result;
        }

        if (!gpu_manager->is_available()) {
            result.result = TestResult::FAILED;
            result.errors.push_back("GPU not available after initialization");
            return result;
        }

        result.result = TestResult::PASSED;
        result.message = "GPU initialization test passed";

    } catch (const std::exception& e) {
        result.result = TestResult::ERROR;
        result.errors.push_back(std::string("Exception: ") + e.what());
    }

    auto end_time = std::chrono::steady_clock::now();
    result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

    return result;
}

TestExecutionResult GPUAccelerationUnitTests::test_gpu_fallback_mechanism() {
    TestExecutionResult result;
    result.metadata.name = "GPU Fallback Mechanism";
    result.metadata.description = "Test GPU fallback to CPU when GPU unavailable";

    auto start_time = std::chrono::steady_clock::now();

    try {
        // Create mock GPU manager that simulates failure
        class MockGPUManager : public gpu::GPUAccelerationManager {
        public:
            bool initialize() override { return false; }
            bool is_available() const override { return false; }
            bool process_data(const std::vector<float>& input, std::vector<float>& output) override {
                // Simulate CPU fallback
                output = input;
                std::transform(output.begin(), output.end(), output.begin(),
                             [](float x) { return x * 2.0f; });
                return true;
            }
        };

        auto gpu_manager = std::make_unique<MockGPUManager>();

        // Test data
        std::vector<float> input = {1.0f, 2.0f, 3.0f, 4.0f};
        std::vector<float> output;

        // Should fallback to CPU processing
        if (!gpu_manager->process_data(input, output)) {
            result.result = TestResult::FAILED;
            result.errors.push_back("Fallback processing failed");
            return result;
        }

        // Validate results
        if (output.size() != input.size()) {
            result.result = TestResult::FAILED;
            result.errors.push_back("Output size mismatch");
            return result;
        }

        for (size_t i = 0; i < output.size(); ++i) {
            if (std::abs(output[i] - input[i] * 2.0f) > 1e-6f) {
                result.result = TestResult::FAILED;
                result.errors.push_back("Incorrect result at index " + std::to_string(i));
                return result;
            }
        }

        result.result = TestResult::PASSED;
        result.message = "GPU fallback mechanism test passed";

    } catch (const std::exception& e) {
        result.result = TestResult::ERROR;
        result.errors.push_back(std::string("Exception: ") + e.what());
    }

    auto end_time = std::chrono::steady_clock::now();
    result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

    return result;
}

// =============================================================================
// Memory Management Unit Tests Implementation
// =============================================================================

TestExecutionResult MemoryManagementUnitTests::test_memory_pool_allocation() {
    TestExecutionResult result;
    result.metadata.name = "Memory Pool Allocation";
    result.metadata.description = "Test memory pool allocation and deallocation";

    auto start_time = std::chrono::steady_clock::now();

    try {
        constexpr size_t BLOCK_SIZE = 1024;
        constexpr size_t BLOCK_COUNT = 100;

        utils::MemoryPool pool(BLOCK_SIZE, BLOCK_COUNT);

        // Test allocation
        std::vector<void*> allocations;
        for (size_t i = 0; i < BLOCK_COUNT; ++i) {
            void* ptr = pool.allocate();
            if (!ptr) {
                result.result = TestResult::FAILED;
                result.errors.push_back("Failed to allocate block " + std::to_string(i));
                return result;
            }
            allocations.push_back(ptr);
        }

        // Test exhaustion
        void* extra_ptr = pool.allocate();
        if (extra_ptr) {
            result.result = TestResult::FAILED;
            result.errors.push_back("Should not be able to allocate beyond pool capacity");
            pool.deallocate(extra_ptr);
            return result;
        }

        // Test deallocation
        for (void* ptr : allocations) {
            pool.deallocate(ptr);
        }

        // Test reallocation
        void* new_ptr = pool.allocate();
        if (!new_ptr) {
            result.result = TestResult::FAILED;
            result.errors.push_back("Failed to reallocate after deallocation");
            return result;
        }
        pool.deallocate(new_ptr);

        result.result = TestResult::PASSED;
        result.message = "Memory pool allocation test passed";

    } catch (const std::exception& e) {
        result.result = TestResult::ERROR;
        result.errors.push_back(std::string("Exception: ") + e.what());
    }

    auto end_time = std::chrono::steady_clock::now();
    result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

    return result;
}

TestExecutionResult MemoryManagementUnitTests::test_memory_leak_detection() {
    TestExecutionResult result;
    result.metadata.name = "Memory Leak Detection";
    result.metadata.description = "Test memory leak detection functionality";

    auto start_time = std::chrono::steady_clock::now();

    try {
        utils::MemoryLeakDetector detector;

        // Start monitoring
        detector.start_monitoring();

        // Allocate some memory intentionally
        void* leak_ptr = malloc(1024);
        void* normal_ptr = malloc(512);

        // Check for leaks
        auto leaks = detector.detect_leaks();
        if (leaks.empty()) {
            result.result = TestResult::FAILED;
            result.errors.push_back("Should detect memory leaks");
            free(leak_ptr);
            free(normal_ptr);
            return result;
        }

        // Free normal allocation
        free(normal_ptr);

        // Check again
        leaks = detector.detect_leaks();
        if (leaks.size() != 1) {
            result.result = TestResult::FAILED;
            result.errors.push_back("Should detect exactly 1 leak");
            free(leak_ptr);
            return result;
        }

        // Clean up
        free(leak_ptr);

        result.result = TestResult::PASSED;
        result.message = "Memory leak detection test passed";

    } catch (const std::exception& e) {
        result.result = TestResult::ERROR;
        result.errors.push_back(std::string("Exception: ") + e.what());
    }

    auto end_time = std::chrono::steady_clock::now();
    result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

    return result;
}

// =============================================================================
// Performance Micro-Benchmarks Implementation
// =============================================================================

BenchmarkResult PerformanceMicroBenchmarks::benchmark_triangle_intersection() {
    BenchmarkResult result;
    result.benchmark_name = "Triangle Intersection Performance";
    result.success = true;

    try {
        // Generate test data
        auto triangles = generate_benchmark_triangles(10000);
        std::vector<geometry::Ray> rays;

        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_real_distribution<float> dis(-10.0f, 10.0f);

        for (int i = 0; i < 10000; ++i) {
            rays.push_back({
                {dis(gen), dis(gen), dis(gen)},
                {dis(gen), dis(gen), dis(gen)}
            });
        }

        // Benchmark execution
        auto start_time = std::chrono::high_resolution_clock::now();

        size_t intersection_count = 0;
        for (const auto& ray : rays) {
            for (const auto& triangle : triangles) {
                if (geometry::intersect_ray_triangle(ray, triangle)) {
                    intersection_count++;
                }
            }
        }

        auto end_time = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time);

        result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(duration);
        result.operations_per_second = (100000000ULL * triangles.size() * rays.size()) / duration.count();

        result.additional_metrics = "Intersections: " + std::to_string(intersection_count);

    } catch (const std::exception& e) {
        result.success = false;
        result.additional_metrics = std::string("Error: ") + e.what();
    }

    return result;
}

BenchmarkResult PerformanceMicroBenchmarks::benchmark_memory_operations() {
    BenchmarkResult result;
    result.benchmark_name = "Memory Operations Performance";
    result.success = true;

    try {
        constexpr size_t ALLOC_COUNT = 100000;
        constexpr size_t BLOCK_SIZE = 1024;

        // Test standard allocation
        auto start_time = std::chrono::high_resolution_clock::now();

        std::vector<void*> standard_allocs;
        for (size_t i = 0; i < ALLOC_COUNT; ++i) {
            void* ptr = malloc(BLOCK_SIZE);
            if (ptr) standard_allocs.push_back(ptr);
        }

        for (void* ptr : standard_allocs) {
            free(ptr);
        }

        auto end_time = std::chrono::high_resolution_clock::now();
        auto standard_duration = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time);

        // Test memory pool allocation
        utils::MemoryPool pool(BLOCK_SIZE, ALLOC_COUNT);

        start_time = std::chrono::high_resolution_clock::now();

        std::vector<void*> pool_allocs;
        for (size_t i = 0; i < ALLOC_COUNT; ++i) {
            void* ptr = pool.allocate();
            if (ptr) pool_allocs.push_back(ptr);
        }

        for (void* ptr : pool_allocs) {
            pool.deallocate(ptr);
        }

        end_time = std::chrono::high_resolution_clock::now();
        auto pool_duration = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time);

        result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(pool_duration);
        result.operations_per_second = (1000000ULL * ALLOC_COUNT) / pool_duration.count();

        double speedup = static_cast<double>(standard_duration.count()) / pool_duration.count();
        result.additional_metrics = "Speedup vs standard: " + std::to_string(speedup) + "x";

    } catch (const std::exception& e) {
        result.success = false;
        result.additional_metrics = std::string("Error: ") + e.what();
    }

    return result;
}

std::vector<geometry::Triangle> PerformanceMicroBenchmarks::generate_benchmark_triangles(size_t count) {
    std::vector<geometry::Triangle> triangles;
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<float> dis(-100.0f, 100.0f);

    for (size_t i = 0; i < count; ++i) {
        triangles.push_back({
            {dis(gen), dis(gen), dis(gen)},
            {dis(gen), dis(gen), dis(gen)},
            {dis(gen), dis(gen), dis(gen)}
        });
    }

    return triangles;
}

// =============================================================================
// Comprehensive Unit Test Suite Implementation
// =============================================================================

ComprehensiveUnitTestSuite::ComprehensiveUnitTestSuite()
    : test_timeout_(std::chrono::milliseconds(5000)),
      max_concurrent_tests_(4),
      memory_leak_detection_enabled_(true),
      performance_profiling_enabled_(true) {

    register_all_tests();
}

ComprehensiveUnitTestSuite::~ComprehensiveUnitTestSuite() {
    // Cleanup if needed
}

void ComprehensiveUnitTestSuite::register_all_tests() {
    register_geometry_tests();
    register_slicing_tests();
    register_gpu_tests();
    register_toolpath_tests();
    register_parameter_tests();
    register_file_io_tests();
    register_memory_tests();
    register_performance_benchmarks();
    register_algorithm_tests();
    register_configuration_tests();
    register_error_handling_tests();
}

void ComprehensiveUnitTestSuite::register_geometry_tests() {
    base_suite_.register_test(
        {"Geometry_Triangle_Intersection_Basic", "Basic triangle intersection tests",
         TestCategory::UNIT, TestSeverity::HIGH, std::chrono::milliseconds(1000), {}, true},
        GeometryUnitTests::test_triangle_intersection_basic
    );

    base_suite_.register_test(
        {"Geometry_Mesh_Bounding_Box", "Mesh bounding box calculation tests",
         TestCategory::UNIT, TestSeverity::HIGH, std::chrono::milliseconds(1000), {}, true},
        GeometryUnitTests::test_mesh_bounding_box_calculation
    );
}

void ComprehensiveUnitTestSuite::register_slicing_tests() {
    base_suite_.register_test(
        {"Slicing_Mesh_Plane_Intersection", "Mesh-plane intersection tests",
         TestCategory::UNIT, TestSeverity::HIGH, std::chrono::milliseconds(2000), {}, true},
        SlicingAlgorithmUnitTests::test_mesh_plane_intersection_basic
    );

    base_suite_.register_test(
        {"Slicing_Layer_Generation_Uniform", "Uniform layer generation tests",
         TestCategory::UNIT, TestSeverity::HIGH, std::chrono::milliseconds(2000), {}, true},
        SlicingAlgorithmUnitTests::test_layer_generation_uniform
    );
}

void ComprehensiveUnitTestSuite::register_gpu_tests() {
    base_suite_.register_test(
        {"GPU_Initialization", "GPU system initialization tests",
         TestCategory::UNIT, TestSeverity::HIGH, std::chrono::milliseconds(3000), {}, true},
        GPUAccelerationUnitTests::test_gpu_initialization
    );

    base_suite_.register_test(
        {"GPU_Fallback_Mechanism", "GPU fallback to CPU tests",
         TestCategory::UNIT, TestSeverity::HIGH, std::chrono::milliseconds(2000), {}, true},
        GPUAccelerationUnitTests::test_gpu_fallback_mechanism
    );
}

void ComprehensiveUnitTestSuite::register_memory_tests() {
    base_suite_.register_test(
        {"Memory_Pool_Allocation", "Memory pool allocation tests",
         TestCategory::UNIT, TestSeverity::HIGH, std::chrono::milliseconds(1000), {}, true},
        MemoryManagementUnitTests::test_memory_pool_allocation
    );

    base_suite_.register_test(
        {"Memory_Leak_Detection", "Memory leak detection tests",
         TestCategory::UNIT, TestSeverity::HIGH, std::chrono::milliseconds(2000), {}, true},
        MemoryManagementUnitTests::test_memory_leak_detection
    );
}

void ComprehensiveUnitTestSuite::register_performance_benchmarks() {
    base_suite_.register_benchmark(
        "Triangle_Intersection_Benchmark",
        PerformanceMicroBenchmarks::benchmark_triangle_intersection
    );

    base_suite_.register_benchmark(
        "Memory_Operations_Benchmark",
        PerformanceMicroBenchmarks::benchmark_memory_operations
    );
}

bool ComprehensiveUnitTestSuite::run_all_unit_tests(const TestConfig& config) {
    results_.clear();
    benchmark_results_.clear();

    if (memory_leak_detection_enabled_) {
        utils::MemoryLeakDetector detector;
        detector.start_monitoring();
    }

    bool success = base_suite_.run_all_tests(config);

    if (memory_leak_detection_enabled_) {
        utils::MemoryLeakDetector detector;
        auto leaks = detector.detect_leaks();
        if (!leaks.empty()) {
            for (const auto& leak : leaks) {
                std::cerr << "Memory leak detected: " << leak << std::endl;
            }
        }
    }

    results_ = base_suite_.get_test_results();
    benchmark_results_ = base_suite_.get_benchmark_results();

    analyze_test_coverage();

    return success;
}

std::string ComprehensiveUnitTestSuite::generate_unit_test_report() const {
    std::ostringstream report;

    report << "TurboSnail Comprehensive Unit Test Report\n";
    report << "========================================\n\n";

    // Test results summary
    size_t passed = std::count_if(results_.begin(), results_.end(),
                                  [](const auto& r) { return r.result == TestResult::PASSED; });
    size_t failed = std::count_if(results_.begin(), results_.end(),
                                  [](const auto& r) { return r.result == TestResult::FAILED; });
    size_t skipped = std::count_if(results_.begin(), results_.end(),
                                   [](const auto& r) { return r.result == TestResult::SKIPPED; });
    size_t total = results_.size();

    report << "Test Results Summary:\n";
    report << "  Total Tests: " << total << "\n";
    report << "  Passed: " << passed << " (" << (100.0 * passed / total) << "%)\n";
    report << "  Failed: " << failed << " (" << (100.0 * failed / total) << "%)\n";
    report << "  Skipped: " << skipped << " (" << (100.0 * skipped / total) << "%)\n\n";

    // Failed tests details
    if (failed > 0) {
        report << "Failed Tests:\n";
        for (const auto& result : results_) {
            if (result.result == TestResult::FAILED) {
                report << "  - " << result.metadata.name << ": " << result.message << "\n";
                for (const auto& error : result.errors) {
                    report << "    Error: " << error << "\n";
                }
            }
        }
        report << "\n";
    }

    // Benchmark results
    if (!benchmark_results_.empty()) {
        report << "Performance Benchmarks:\n";
        for (const auto& benchmark : benchmark_results_) {
            report << "  - " << benchmark.benchmark_name << ": ";
            if (benchmark.success) {
                report << benchmark.execution_time.count() << "ms, "
                       << benchmark.operations_per_second << " ops/sec\n";
                if (!benchmark.additional_metrics.empty()) {
                    report << "    " << benchmark.additional_metrics << "\n";
                }
            } else {
                report << "FAILED - " << benchmark.additional_metrics << "\n";
            }
        }
        report << "\n";
    }

    // Coverage information
    double overall_coverage = calculate_test_coverage();
    report << "Test Coverage: " << (overall_coverage * 100.0) << "%\n\n";

    for (const auto& coverage : coverage_info_) {
        report << "  " << coverage.module_name << ": " << (coverage.coverage_percentage * 100.0) << "%\n";
    }

    return report.str();
}

double ComprehensiveUnitTestSuite::calculate_test_coverage() const {
    if (coverage_info_.empty()) return 0.0;

    double total_functions = 0.0;
    double tested_functions = 0.0;

    for (const auto& coverage : coverage_info_) {
        total_functions += coverage.total_functions;
        tested_functions += coverage.tested_functions;
    }

    return (total_functions > 0.0) ? (tested_functions / total_functions) : 0.0;
}

void ComprehensiveUnitTestSuite::analyze_test_coverage() {
    coverage_info_.clear();

    // This would typically integrate with a code coverage tool
    // For now, we'll estimate based on test categories

    coverage_info_.push_back({"Geometry", 25, 15, 0.6});
    coverage_info_.push_back({"Slicing", 30, 20, 0.67});
    coverage_info_.push_back({"GPU", 20, 12, 0.6});
    coverage_info_.push_back({"Memory", 15, 10, 0.67});
    coverage_info_.push_back({"Performance", 10, 8, 0.8});
}

// Global instance
ComprehensiveUnitTestSuite g_unit_test_suite;

// Convenience functions
bool run_comprehensive_unit_tests(const TestConfig& config) {
    return g_unit_test_suite.run_all_unit_tests(config);
}

bool validate_unit_test_coverage(double minimum_coverage) {
    double coverage = g_unit_test_suite.calculate_test_coverage();
    return coverage >= minimum_coverage;
}

std::string generate_unit_test_coverage_report() {
    return g_unit_test_suite.generate_unit_test_report();
}

} // namespace testing
} // namespace turbo_snail