/**
 * @file comprehensive_algorithm_test_suite.hpp
 * @brief Header file for comprehensive testing framework for TurboSnail core algorithms
 */

#pragma once

#include <string>
#include <vector>
#include <chrono>
#include <memory>
#include <map>
#include <unordered_map>
#include <cmath>
#include <filesystem>

namespace turbo_snail {
namespace testing {

// Forward declarations
namespace geometry {
    struct Mesh;
    struct IntersectionResult;
}

namespace algorithms {
    struct PerimeterGenerationResult;
    struct InfillGenerationResult;
}

namespace config {
    struct PrintConfig;
}

// Test data structures
struct TestVertex {
    double x, y, z;

    TestVertex() : x(0), y(0), z(0) {}
    TestVertex(double x, double y, double z) : x(x), y(y), z(z) {}
};

struct TestTriangle {
    size_t v0, v1, v2;

    TestTriangle() : v0(0), v1(0), v2(0) {}
    TestTriangle(size_t v0, size_t v1, size_t v2) : v0(v0), v1(v1), v2(v2) {}
};

enum class MeshType {
    CUBE,
    SPHERE,
    CYLINDER,
    BENCHY,
    STRESS_TEST,
    COMPLEX
};

struct TestMeshData {
    std::string name;
    MeshType type;
    std::vector<TestVertex> vertices;
    std::vector<TestTriangle> triangles;
    double expected_volume;
    double expected_surface_area;
};

enum class InfillPattern {
    GRID,
    LINES,
    TRIANGULAR,
    HONEYCOMB,
    GYROID,
    CUBIC,
    CONCENTRIC
};

struct TestConfiguration {
    std::string name;
    config::PrintConfig print_config;
    double max_execution_time_ms;
    double geometric_tolerance;
};

// Test result structures
struct MeshPlaneIntersectionTestResult {
    std::string mesh_name;
    std::vector<int64_t> intersection_times; // microseconds
    std::vector<bool> valid_intersections;
    double success_rate;
    double average_time;
    std::vector<std::string> errors;
};

struct PerimeterConfigTestResult {
    std::string config_name;
    int64_t generation_time; // microseconds
    bool valid_perimeters;
    size_t perimeter_count;
    double total_length;
    double accuracy_score;
    std::vector<std::string> errors;
};

struct PerimeterGenerationTestResult {
    std::string mesh_name;
    std::vector<PerimeterConfigTestResult> config_results;
};

struct InfillPatternConfigTestResult {
    InfillPattern pattern;
    std::string config_name;
    int64_t generation_time; // microseconds
    bool valid_pattern;
    double density;
    double coverage;
    double structural_integrity;
    std::vector<std::string> errors;
};

struct InfillPatternTestResult {
    std::string mesh_name;
    std::vector<InfillPatternConfigTestResult> pattern_results;
};

struct AlgorithmTestResults {
    std::string test_name;
    std::chrono::high_resolution_clock::time_point start_time;
    std::chrono::high_resolution_clock::time_point end_time;
    double overall_success_rate;
    double accuracy_score;
    double density_score;
    double coverage_score;
    double total_execution_time;

    std::vector<MeshPlaneIntersectionTestResult> mesh_results;
    std::vector<PerimeterGenerationTestResult> perimeter_results;
    std::vector<InfillPatternTestResult> infill_results;
};

// Performance benchmark structures
struct MeshLoadingResult {
    std::string mesh_name;
    size_t vertex_count;
    size_t triangle_count;
    int64_t loading_time_us;
    double loading_speed_vertices_per_sec;
    double loading_speed_triangles_per_sec;
};

struct MeshLoadingBenchmark {
    std::string benchmark_name;
    std::vector<MeshLoadingResult> mesh_results;
    double average_loading_time;
    size_t total_vertices_loaded;
    size_t total_triangles_loaded;
    double overall_loading_speed;
};

struct SlicingPerformanceResult {
    std::string mesh_name;
    std::string config_name;
    size_t vertex_count;
    size_t triangle_count;
    int64_t slicing_time_us;
    double slicing_speed_vertices_per_sec;
    double slicing_speed_triangles_per_sec;
    size_t layer_count;
    bool success;
    std::string error_message;
};

struct SlicingPerformanceBenchmark {
    std::string benchmark_name;
    std::vector<SlicingPerformanceResult> slicing_results;
    double average_slicing_time;
    double success_rate;
};

struct MemoryUsageResult {
    std::string mesh_name;
    size_t vertex_count;
    size_t triangle_count;
    double peak_memory_mb;
    double memory_per_vertex;
    double memory_per_triangle;
    bool success;
    std::string error_message;
};

struct MemoryUsageBenchmark {
    std::string benchmark_name;
    std::vector<MemoryUsageResult> memory_results;
    double average_memory_usage;
    size_t total_vertices_processed;
    size_t total_triangles_processed;
};

struct CommercialSlicerComparisonResult {
    std::string mesh_name;
    double turbosnail_time_ms;
    double turbosnail_memory_mb;
    double prusaslicer_time_ms;
    double orcaslicer_time_ms;
    double cura_time_ms;
    double prusaslicer_memory_mb;
    double orcaslicer_memory_mb;
    double cura_memory_mb;
    double speedup_vs_prusaslicer;
    double speedup_vs_orcaslicer;
    double speedup_vs_cura;
    double memory_efficiency_vs_prusaslicer;
    double memory_efficiency_vs_orcaslicer;
    double memory_efficiency_vs_cura;
};

struct CommercialSlicerComparison {
    std::string benchmark_name;
    std::vector<CommercialSlicerComparisonResult> comparison_results;
    double average_speedup_vs_prusaslicer;
    double average_speedup_vs_orcaslicer;
    double average_speedup_vs_cura;
};

struct PerformanceBenchmarkResults {
    std::string test_name;
    std::chrono::high_resolution_clock::time_point start_time;
    std::chrono::high_resolution_clock::time_point end_time;
    double overall_performance_score;

    MeshLoadingBenchmark mesh_loading_benchmark;
    SlicingPerformanceBenchmark slicing_benchmark;
    MemoryUsageBenchmark memory_benchmark;
    CommercialSlicerComparison commercial_comparison;
};

struct SingleMeshPerformanceResult {
    std::string mesh_name;
    size_t vertex_count;
    size_t triangle_count;
    int64_t slicing_time_us;
    double memory_usage_mb;
    bool success;
    std::string error_message;
};

// Comprehensive test results
struct ComprehensiveTestResults {
    std::string test_session_id;
    std::chrono::high_resolution_clock::time_point start_time;
    std::chrono::high_resolution_clock::time_point end_time;
    double overall_success_rate;
    double overall_performance_score;
    std::string test_summary;

    AlgorithmTestResults mesh_intersection_results;
    AlgorithmTestResults perimeter_generation_results;
    AlgorithmTestResults infill_pattern_results;
    PerformanceBenchmarkResults performance_benchmarks;
};

/**
 * @brief Comprehensive algorithm test suite for TurboSnail
 *
 * This class provides a complete testing framework for all core slicing algorithms,
 * including mesh-plane intersection, perimeter generation, infill patterns,
 * and performance validation against commercial slicers.
 */
class AlgorithmTestSuite {
public:
    AlgorithmTestSuite();
    ~AlgorithmTestSuite() = default;

    // Test data generation
    TestMeshData generate_cube_mesh(double size, int resolution);
    TestMeshData generate_sphere_mesh(double radius, int resolution);
    TestMeshData generate_cylinder_mesh(double radius, double height, int resolution);
    TestMeshData generate_benchy_mesh();
    TestMeshData generate_stress_test_mesh(int complexity);
    TestMeshData generate_complex_mesh(double complexity);

    // Core algorithm testing
    AlgorithmTestResults test_mesh_plane_intersection();
    AlgorithmTestResults test_perimeter_generation();
    AlgorithmTestResults test_infill_patterns();

    // Performance benchmarking
    PerformanceBenchmarkResults run_performance_benchmarks();

    // Comprehensive test execution
    ComprehensiveTestResults run_comprehensive_tests();

    // Configuration management
    void add_test_configuration(const TestConfiguration& config);
    void add_test_mesh(const TestMeshData& mesh);

    // Results access
    const std::vector<TestConfiguration>& get_test_configurations() const { return test_configurations_; }
    const std::vector<TestMeshData>& get_test_meshes() const { return test_meshes_; }

private:
    // Test data
    std::vector<TestConfiguration> test_configurations_;
    std::vector<TestMeshData> test_meshes_;

    // Setup methods
    void setup_test_configurations();
    void generate_test_meshes();

    // Test data generation helpers
    void generate_cube_faces(TestMeshData& mesh, int resolution);
    void generate_sphere_faces(TestMeshData& mesh, int resolution);
    void generate_cylinder_faces(TestMeshData& mesh, int resolution);
    void merge_meshes(TestMeshData& target, const TestMeshData& source);

    // Conversion helpers
    geometry::Mesh convert_to_geometry_mesh(const TestMeshData& test_mesh);

    // Validation methods
    bool validate_intersection_result(const geometry::IntersectionResult& result,
                                   const TestMeshData& mesh, double height);
    bool validate_perimeter_generation(const algorithms::PerimeterGenerationResult& result,
                                    const TestMeshData& mesh, const TestConfiguration& config);
    bool validate_infill_pattern(const algorithms::InfillGenerationResult& result,
                                InfillPattern pattern, const TestMeshData& mesh,
                                const TestConfiguration& config);

    // Pattern-specific validation
    bool validate_regular_pattern(const algorithms::InfillGenerationResult& result,
                                InfillPattern pattern);
    bool validate_complex_pattern(const algorithms::InfillGenerationResult& result,
                                InfillPattern pattern);
    bool validate_concentric_pattern(const algorithms::InfillGenerationResult& result,
                                   InfillPattern pattern);

    // Calculation methods
    double calculate_total_perimeter_length(const algorithms::PerimeterGenerationResult& result);
    double calculate_perimeter_accuracy(const algorithms::PerimeterGenerationResult& result,
                                      const TestMeshData& mesh, const TestConfiguration& config);
    double calculate_infill_density(const algorithms::InfillGenerationResult& result);
    double calculate_infill_coverage(const algorithms::InfillGenerationResult& result,
                                  const TestMeshData& mesh);
    double calculate_structural_integrity(const algorithms::InfillGenerationResult& result,
                                        InfillPattern pattern);

    // Statistics calculation
    void calculate_perimeter_statistics(AlgorithmTestResults& results);
    void calculate_infill_statistics(AlgorithmTestResults& results);

    // Performance benchmark helpers
    MeshLoadingBenchmark benchmark_mesh_loading();
    SlicingPerformanceBenchmark benchmark_slicing_performance();
    MemoryUsageBenchmark benchmark_memory_usage();
    CommercialSlicerComparison benchmark_against_commercial_slicers();

    SingleMeshPerformanceResult benchmark_single_mesh_performance(const TestMeshData& mesh);
    double estimate_commercial_slicer_time(const TestMeshData& mesh, const std::string& slicer_name);
    double estimate_commercial_slicer_memory(const TestMeshData& mesh, const std::string& slicer_name);

    // Statistics helpers
    void calculate_slicing_statistics(SlicingPerformanceBenchmark& benchmark);
    void calculate_commercial_comparison_statistics(CommercialSlicerComparison& comparison);
    double calculate_overall_performance_score(const PerformanceBenchmarkResults& results);

    // System utilities
    size_t get_current_memory_usage();

    // Result calculation
    void calculate_overall_results(ComprehensiveTestResults& results);
    std::string generate_test_session_id();
    std::string generate_test_summary(const ComprehensiveTestResults& results);
};

} // namespace testing
} // namespace turbo_snail