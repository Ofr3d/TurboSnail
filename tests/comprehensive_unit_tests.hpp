/**
 * @file comprehensive_unit_tests.hpp
 * @brief Complete unit test suite for TurboSnail core components
 *
 * This module provides comprehensive unit testing for all core components:
 * - Geometry and mesh operations
 * - Slicing algorithms and layer generation
 * - GPU acceleration and compute shaders
 * - Toolpath planning and optimization
 * - Parameter system and validation
 * - File I/O and format handling
 * - Memory management and pooling
 */

#pragma once

#include <memory>
#include <string>
#include <vector>
#include <unordered_map>
#include <chrono>
#include <functional>
#include <random>
#include <algorithm>
#include <fstream>

#include "testing_framework.hpp"
#include "../engine/geometry/geometry_types.hpp"
#include "../engine/slice_engine.hpp"
#include "../engine/gpu_slicer.hpp"
#include "../input/multi_format_loader.hpp"
#include "../output/gcode_generator.hpp"
#include "../config/gcode/print_config.hpp"
#include "../utils/memory_pool.hpp"
#include "../utils/performance_timer.hpp"

namespace turbo_snail {
namespace testing {

/**
 * @brief Geometry and mesh operation tests
 */
class GeometryUnitTests {
public:
    static TestExecutionResult test_triangle_intersection_basic();
    static TestExecutionResult test_triangle_intersection_edge_cases();
    static TestExecutionResult test_mesh_bounding_box_calculation();
    static TestExecutionResult test_mesh_volume_calculation();
    static TestExecutionResult test_mesh_surface_area_calculation();
    static TestExecutionResult test_mesh_manifold_validation();
    static TestExecutionResult test_mesh_repair_operations();
    static TestExecutionResult test_polygon_boolean_operations();
    static TestExecutionResult test_polygon_offset_operations();
    static TestExecutionResult test_spatial_queries();

private:
    static std::vector<geometry::Triangle> generate_test_triangles(size_t count);
    static geometry::Mesh create_test_mesh(const std::string& type);
    static bool validate_intersection_result(const geometry::Point3D& intersection,
                                           const geometry::Triangle& tri);
};

/**
 * @brief Slicing algorithm tests
 */
class SlicingAlgorithmUnitTests {
public:
    static TestExecutionResult test_mesh_plane_intersection_basic();
    static TestExecutionResult test_mesh_plane_intersection_complex();
    static TestExecutionResult test_layer_generation_uniform();
    static TestExecutionResult test_layer_generation_adaptive();
    static TestExecutionResult test_perimeter_generation_simple();
    static TestExecutionResult test_perimeter_generation_complex();
    static TestExecutionResult test_infill_generation_patterns();
    static TestExecutionResult test_support_generation_algorithms();
    static TestExecutionResult test_seam_detection_and_placement();
    static TestExecutionResult test_arc_welder_algorithm();

private:
    static std::vector<geometry::Point3D> create_test_mesh_vertices();
    static std::vector<size_t> create_test_mesh_indices();
    static bool validate_contour_closure(const std::vector<geometry::Point2D>& contour);
    static bool validate_infill_pattern(const std::vector<std::vector<geometry::Point2D>>& infill,
                                       const std::string& pattern_type);
};

/**
 * @brief GPU acceleration tests
 */
class GPUAccelerationUnitTests {
public:
    static TestExecutionResult test_gpu_initialization();
    static TestExecutionResult test_gpu_buffer_management();
    static TestExecutionResult test_gpu_compute_operations();
    static TestExecutionResult test_gpu_memory_transfer();
    static TestExecutionResult test_gpu_shader_compilation();
    static TestExecutionResult test_gpu_fallback_mechanism();
    static TestExecutionResult test_gpu_performance_validation();
    static TestExecutionResult test_gpu_error_handling();
    static TestExecutionResult test_gpu_resource_cleanup();
    static TestExecutionResult test_gpu_concurrent_operations();

private:
    static bool validate_gpu_available();
    static std::vector<float> generate_test_gpu_data(size_t size);
    static bool compare_gpu_cpu_results(const std::vector<float>& gpu_result,
                                       const std::vector<float>& cpu_result,
                                       float tolerance = 1e-6f);
};

/**
 * @brief Toolpath planning tests
 */
class ToolpathPlanningUnitTests {
public:
    static TestExecutionResult test_toolpath_generation_basic();
    static TestExecutionResult test_toolpath_optimization();
    static TestExecutionResult test_travel_path_planning();
    static TestExecutionResult test_retraction_strategy();
    static TestExecutionResult test_wipe_strategy();
    static TestExecutionResult test_speed_optimization();
    static TestExecutionResult test_acceleration_planning();
    static TestExecutionResult test_pressure_advance();
    static TestExecutionResult test_linear_advance();
    static TestExecutionResult test_toolpath_validation();

private:
    static std::vector<geometry::Point2D> generate_test_contours();
    static bool validate_toolpath_continuity(const std::vector<geometry::Point2D>& toolpath);
    static bool validate_speed_transitions(const std::vector<double>& speeds);
};

/**
 * @brief Parameter system tests
 */
class ParameterSystemUnitTests {
public:
    static TestExecutionResult test_parameter_validation_basic();
    static TestExecutionResult test_parameter_dependency_resolution();
    static TestExecutionResult test_parameter_range_validation();
    static TestExecutionResult test_parameter_type_conversion();
    static TestExecutionResult test_parameter_persistence();
    static TestExecutionResult test_parameter_inheritance();
    static TestExecutionResult test_parameter_optimization();
    static TestExecutionResult test_parameter_migration();
    static TestExecutionResult test_parameter_synchronization();
    static TestExecutionResult test_parameter_error_handling();

private:
    static config::PrintConfig create_test_config();
    static bool validate_parameter_constraints(const config::PrintConfig& config);
    static bool validate_parameter_dependencies(const config::PrintConfig& config);
};

/**
 * @brief File I/O tests
 */
class FileIOUnitTests {
public:
    static TestExecutionResult test_stl_loading_binary();
    static TestExecutionResult test_stl_loading_ascii();
    static TestExecutionResult test_obj_loading();
    static TestExecutionResult test_3mf_loading();
    static TestExecutionResult test_step_loading();
    static TestExecutionResult test_ply_loading();
    static TestExecutionResult test_file_validation();
    static TestExecutionResult test_file_error_handling();
    static TestExecutionResult test_batch_loading();
    static TestExecutionResult test_file_format_detection();

private:
    static std::string create_test_stl_file(const std::string& type);
    static std::string create_test_obj_file();
    static std::string create_test_3mf_file();
    static bool validate_mesh_data(const geometry::Mesh& mesh);
};

/**
 * @brief Memory management tests
 */
class MemoryManagementUnitTests {
public:
    static TestExecutionResult test_memory_pool_allocation();
    static TestExecutionResult test_memory_pool_deallocation();
    static TestExecutionResult test_memory_pool_fragmentation();
    static TestExecutionResult test_memory_pool_efficiency();
    static TestExecutionResult test_memory_leak_detection();
    static TestExecutionResult test_memory_usage_monitoring();
    static TestExecutionResult test_memory_pressure_handling();
    static TestExecutionResult test_memory_cache_management();
    static TestExecutionResult test_memory_alignment();
    static TestExecutionResult test_memory_concurrent_access();

private:
    static utils::MemoryPool create_test_pool(size_t block_size, size_t block_count);
    static bool validate_memory_pool_integrity(const utils::MemoryPool& pool);
    static bool validate_memory_leak_free();
};

/**
 * @brief Performance micro-benchmarks
 */
class PerformanceMicroBenchmarks {
public:
    static BenchmarkResult benchmark_triangle_intersection();
    static BenchmarkResult benchmark_mesh_processing();
    static BenchmarkResult benchmark_layer_generation();
    static BenchmarkResult benchmark_perimeter_generation();
    static BenchmarkResult benchmark_infill_generation();
    static BenchmarkResult benchmark_memory_operations();
    static BenchmarkResult benchmark_file_operations();
    static BenchmarkResult benchmark_gpu_operations();
    static BenchmarkResult benchmark_parameter_validation();
    static BenchmarkResult benchmark_toolpath_optimization();

private:
    template<typename Func>
    static BenchmarkResult measure_benchmark(const std::string& name,
                                          Func operation,
                                          size_t iterations = 1000);
    static std::vector<geometry::Triangle> generate_benchmark_triangles(size_t count);
};

/**
 * @brief Algorithm validation tests
 */
class AlgorithmValidationUnitTests {
public:
    static TestExecutionResult test_bvh_construction();
    static TestExecutionResult test_bvh_queries();
    static TestExecutionResult test_spatial_indexing();
    static TestExecutionResult test_mesh_simplification();
    static TestExecutionResult test_mesh_smoothing();
    static TestExecutionResult test_mesh_decimation();
    static TestExecutionResult test_geometric_predicates();
    static TestExecutionResult test_numerical_stability();
    static TestExecutionResult test_precision_handling();
    static TestExecutionResult test_algorithm_convergence();

private:
    static bool validate_bvh_structure(const engine::spatial::BVH& bvh);
    static bool validate_spatial_query_results(const std::vector<size_t>& results,
                                             const std::vector<size_t>& expected);
    static bool validate_numerical_stability(double value, double expected, double tolerance);
};

/**
 * @brief Configuration system tests
 */
class ConfigurationSystemUnitTests {
public:
    static TestExecutionResult test_profile_loading();
    static TestExecutionResult test_profile_validation();
    static TestExecutionResult test_profile_inheritance();
    static TestExecutionResult test_profile_migration();
    static TestExecutionResult test_profile_export();
    static TestExecutionResult test_profile_import();
    static TestExecutionResult test_profile_optimization();
    static TestExecutionResult test_profile_synchronization();
    static TestExecutionResult test_profile_versioning();
    static TestExecutionResult test_profile_error_handling();

private:
    static config::PrinterProfile create_test_printer_profile();
    static config::MaterialProfile create_test_material_profile();
    static config::QualityPreset create_test_quality_preset();
    static bool validate_profile_compatibility(const config::PrinterProfile& printer,
                                             const config::MaterialProfile& material);
};

/**
 * @brief Error handling and resilience tests
 */
class ErrorHandlingUnitTests {
public:
    static TestExecutionResult test_invalid_input_handling();
    static TestExecutionResult test_corrupted_file_handling();
    static TestExecutionResult test_memory_exhaustion_handling();
    static TestExecutionResult test_gpu_failure_handling();
    static TestExecutionResult test_timeout_handling();
    static TestExecutionResult test_concurrency_error_handling();
    static TestExecutionResult test_resource_contention_handling();
    static TestExecutionResult test_network_error_handling();
    static TestExecutionResult test_file_system_error_handling();
    static TestExecutionResult test_parameter_error_handling();

private:
    static std::vector<uint8_t> generate_corrupted_data(size_t size);
    static geometry::Mesh create_invalid_mesh();
    static bool validate_error_recovery(const std::string& error_type);
};

/**
 * @brief Unit test suite orchestrator
 */
class ComprehensiveUnitTestSuite {
public:
    ComprehensiveUnitTestSuite();
    ~ComprehensiveUnitTestSuite();

    // Test execution
    bool run_all_unit_tests(const TestConfig& config = TestConfig());
    bool run_geometry_tests(const TestConfig& config = TestConfig());
    bool run_slicing_tests(const TestConfig& config = TestConfig());
    bool run_gpu_tests(const TestConfig& config = TestConfig());
    bool run_toolpath_tests(const TestConfig& config = TestConfig());
    bool run_parameter_tests(const TestConfig& config = TestConfig());
    bool run_file_io_tests(const TestConfig& config = TestConfig());
    bool run_memory_tests(const TestConfig& config = TestConfig());
    bool run_performance_benchmarks(const TestConfig& config = TestConfig());
    bool run_algorithm_tests(const TestConfig& config = TestConfig());
    bool run_configuration_tests(const TestConfig& config = TestConfig());
    bool run_error_handling_tests(const TestConfig& config = TestConfig());

    // Results and reporting
    const std::vector<TestExecutionResult>& get_results() const { return results_; }
    const std::vector<BenchmarkResult>& get_benchmark_results() const { return benchmark_results_; }
    std::string generate_unit_test_report() const;
    bool save_unit_test_report(const std::string& filename) const;

    // Test coverage
    double calculate_test_coverage() const;
    std::unordered_map<std::string, double> get_module_coverage() const;

    // Configuration
    void set_test_timeout(std::chrono::milliseconds timeout) { test_timeout_ = timeout; }
    void set_max_concurrent_tests(size_t max_tests) { max_concurrent_tests_ = max_tests; }
    void enable_memory_leak_detection(bool enable) { memory_leak_detection_enabled_ = enable; }
    void enable_performance_profiling(bool enable) { performance_profiling_enabled_ = enable; }

private:
    // Test registration
    void register_all_tests();
    void register_geometry_tests();
    void register_slicing_tests();
    void register_gpu_tests();
    void register_toolpath_tests();
    void register_parameter_tests();
    void register_file_io_tests();
    void register_memory_tests();
    void register_performance_benchmarks();
    void register_algorithm_tests();
    void register_configuration_tests();
    void register_error_handling_tests();

    // Test execution
    std::vector<TestExecutionResult> results_;
    std::vector<BenchmarkResult> benchmark_results_;
    TestSuite base_suite_;

    // Configuration
    std::chrono::milliseconds test_timeout_;
    size_t max_concurrent_tests_;
    bool memory_leak_detection_enabled_;
    bool performance_profiling_enabled_;

    // Test coverage tracking
    struct CoverageInfo {
        std::string module_name;
        size_t total_functions;
        size_t tested_functions;
        double coverage_percentage;
    };
    std::vector<CoverageInfo> coverage_info_;

    // Execution helpers
    TestExecutionResult execute_unit_test(const std::string& test_name,
                                        std::function<TestExecutionResult()> test_func);
    BenchmarkResult execute_benchmark(const std::string& benchmark_name,
                                   std::function<BenchmarkResult()> benchmark_func);

    // Coverage analysis
    void analyze_test_coverage();
    void update_coverage_info(const std::string& module_name, size_t tested, size_t total);

    // Report generation
    std::string generate_html_report() const;
    std::string generate_xml_report() const;
    std::string generate_coverage_report() const;
};

/**
 * @brief Global unit test suite instance
 */
extern ComprehensiveUnitTestSuite g_unit_test_suite;

/**
 * @brief Convenience functions for unit test execution
 */
bool run_comprehensive_unit_tests(const TestConfig& config = TestConfig());
bool validate_unit_test_coverage(double minimum_coverage = 0.9);
std::string generate_unit_test_coverage_report();

} // namespace testing
} // namespace turbo_snail