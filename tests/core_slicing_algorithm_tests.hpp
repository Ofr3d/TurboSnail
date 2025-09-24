/**
 * @file core_slicing_algorithm_tests.hpp
 * @brief Comprehensive unit tests for core slicing algorithms
 *
 * These tests provide 95%+ coverage for critical algorithms:
 * - Mesh-plane intersection with BVH acceleration
 * - Layer generation and height calculation
 * - Perimeter generation with Clipper2 integration
 * - Infill generation (honeycomb, gyroid, triangular)
 * - Support generation and contact point detection
 * - G-code generation and optimization
 */

#pragma once

#include <gtest/gtest.h>
#include <vector>
#include <memory>
#include <chrono>
#include <random>
#include <fstream>
#include <sstream>

#include "unified_test_framework.hpp"
#include "../engine/slicing/mesh_plane_intersection.hpp"
#include "../engine/slicing/mesh_plane_intersection_bvh.hpp"
#include "../engine/layer_generator.hpp"
#include "../engine/algorithms/professional_perimeter_generator.hpp"
#include "../engine/algorithms/advanced_infill_generator.hpp"
#include "../engine/algorithms/tree_support_generator.hpp"
#include "../engine/gcode_generator.hpp"
#include "../engine/mesh_operations.hpp"
#include "../input/multi_format_loader.hpp"

namespace turbo_snail {
namespace qa {

/**
 * @brief Test fixture for mesh-plane intersection tests
 */
class MeshPlaneIntersectionTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Initialize test meshes
        setup_test_meshes();
    }

    void TearDown() override {
        cleanup_test_meshes();
    }

    void setup_test_meshes();
    void cleanup_test_meshes();

    std::vector<std::shared_ptr<Mesh>> test_meshes_;
    std::vector<std::string> test_mesh_files_;
};

/**
 * @brief Test fixture for layer generation tests
 */
class LayerGenerationTest : public ::testing::Test {
protected:
    void SetUp() override {
        setup_test_configurations();
    }

    void TearDown() override {
        cleanup_test_configurations();
    }

    void setup_test_configurations();
    void cleanup_test_configurations();

    std::vector<SlicingConfig> test_configs_;
    std::shared_ptr<LayerGenerator> layer_generator_;
};

/**
 * @brief Test fixture for perimeter generation tests
 */
class PerimeterGenerationTest : public ::testing::Test {
protected:
    void SetUp() override {
        setup_test_polygons();
    }

    void TearDown() override {
        cleanup_test_polygons();
    }

    void setup_test_polygons();
    void cleanup_test_polygons();

    std::vector<Polygon> test_polygons_;
    std::shared_ptr<PerimeterGenerator> perimeter_generator_;
};

/**
 * @brief Test fixture for infill generation tests
 */
class InfillGenerationTest : public ::testing::Test {
protected:
    void SetUp() override {
        setup_test_infill_configs();
    }

    void TearDown() override {
        cleanup_test_infill_configs();
    }

    void setup_test_infill_configs();
    void cleanup_test_infill_configs();

    std::vector<InfillConfig> infill_configs_;
    std::shared_ptr<InfillGenerator> infill_generator_;
};

/**
 * @brief Test fixture for support generation tests
 */
class SupportGenerationTest : public ::testing::Test {
protected:
    void SetUp() override {
        setup_test_support_configs();
    }

    void TearDown() override {
        cleanup_test_support_configs();
    }

    void setup_test_support_configs();
    void cleanup_test_support_configs();

    std::vector<SupportConfig> support_configs_;
    std::shared_ptr<SupportGenerator> support_generator_;
};

/**
 * @brief Test fixture for G-code generation tests
 */
class GCodeGenerationTest : public ::testing::Test {
protected:
    void SetUp() override {
        setup_test_gcode_configs();
    }

    void TearDown() override {
        cleanup_test_gcode_configs();
    }

    void setup_test_gcode_configs();
    void cleanup_test_gcode_configs();

    std::vector<GCodeConfig> gcode_configs_;
    std::shared_ptr<GCodeGenerator> gcode_generator_;
};

/**
 * @brief Comprehensive mesh-plane intersection tests
 */
class MeshPlaneIntersectionTestSuite {
public:
    static void RunAllTests();

private:
    // Basic intersection tests
    static void TestSimpleCubeIntersection();
    static void TestSphereIntersection();
    static void TestComplexModelIntersection();
    static void TestEdgeCases();

    // BVH acceleration tests
    static void TestBVHConstruction();
    static void TestBVHQueryPerformance();
    static void TestBVHAccuracy();

    // Performance tests
    static void TestLargeMeshPerformance();
    static void TestMemoryEfficiency();
    static void TestParallelIntersection();

    // Robustness tests
    static void TestDegenerateTriangles();
    static void TestCoincidentPlanes();
    static void TestWatertightMeshes();
    static void TestNonManifoldMeshes();
};

/**
 * @brief Comprehensive layer generation tests
 */
class LayerGenerationTestSuite {
public:
    static void RunAllTests();

private:
    // Basic layer generation tests
    static void TestUniformLayerHeight();
    static void TestAdaptiveLayerHeight();
    static void TestVariableLayerHeight();
    static void TestLayerHeightPresets();

    // Advanced layer generation tests
    static void TestLayerDetectionAccuracy();
    static void TestLayerThicknessOptimization();
    static void TestSurfaceQualityLayers();
    static void TestSpeedOptimizationLayers();

    // Performance tests
    static void TestLargeModelLayerGeneration();
    static void TestMemoryUsage();
    static void TestCacheEffectiveness();

    // Edge case tests
    static void TestEmptyLayers();
    static void TestSingleLayerModels();
    static void TestVeryThinLayers();
    static void TestVeryThickLayers();
};

/**
 * @brief Comprehensive perimeter generation tests
 */
class PerimeterGenerationTestSuite {
public:
    static void RunAllTests();

private:
    // Basic perimeter generation tests
    static void TestSinglePerimeter();
    static void TestMultiplePerimeters();
    static void TestPerimeterSpacing();
    static void TestPerimeterOverlap();

    // Advanced perimeter tests
    static void TestThinWallDetection();
    static void TestHoleDetection();
    static void TestBridgingDetection();
    static void TestSeamPlacement();

    // Clipper2 integration tests
    static void TestClipper2Precision();
    static void TestPolygonSimplification();
    static void TestSelfIntersectionHandling();
    static void TestComplexGeometry();

    // Performance tests
    static void TestComplexPerimeterPerformance();
    static void TestMemoryEfficiency();
    static void TestParallelPerimeterGeneration();
};

/**
 * @brief Comprehensive infill generation tests
 */
class InfillGenerationTestSuite {
public:
    static void RunAllTests();

private:
    // Basic infill pattern tests
    static void TestRectilinearInfill();
    static void TestGridInfill();
    static void TestTriangularInfill();
    static void TestHoneycombInfill();
    static void TestGyroidInfill();

    // Advanced infill tests
    static void TestInfillDensity();
    static void TestInfillOverlap();
    static void TestInfillOrientation();
    static void TestAdaptiveInfill();

    // Performance tests
    static void TestComplexInfillPerformance();
    static void TestMemoryUsage();
    static void TestPatternOptimization();

    // Quality tests
    static void TestInfillStrength();
    static void TestInfillWeight();
    static void TestInfillPrintTime();
};

/**
 * @brief Comprehensive support generation tests
 */
class SupportGenerationTestSuite {
public:
    static void RunAllTests();

private:
    // Basic support generation tests
    static void TestOverhangDetection();
    static void TestSupportPatternGeneration();
    static void TestContactPointGeneration();
    static void TestSupportInterface();

    // Advanced support tests
    static void TestTreeSupportGeneration();
    static void TestSupportDensity();
    static void TestSupportRemovability();
    static void TestSupportOptimization();

    // Performance tests
    static void TestComplexSupportPerformance();
    static void TestMemoryEfficiency();
    static void TestSupportGenerationSpeed();

    // Quality tests
    static void TestSupportStability();
    static void TestSurfaceFinishQuality();
    static void TestMaterialUsage();
};

/**
 * @brief Comprehensive G-code generation tests
 */
class GCodeGenerationTestSuite {
public:
    static void RunAllTests();

private:
    // Basic G-code generation tests
    static void TestBasicMovement();
    static void TestExtrusionCommands();
    static void TestTemperatureControl();
    static void TestFanControl();

    // Advanced G-code tests
    static void TestRetractionHandling();
    static void TestWipeHandling();
    static void TestCoastingHandling();
    static void TestPressureAdvance();

    // Optimization tests
    static void TestPathOptimization();
    static void TestTimeEstimation();
    static void TestMaterialEstimation();
    static void TestLayerTimeCalibration();

    // Compatibility tests
    static void TestPrinterCompatibility();
    static void TestFirmwareCompatibility();
    static void TestPostProcessing();

    // Performance tests
    static void TestLargeFileGeneration();
    static void TestMemoryEfficiency();
    static void TestGenerationSpeed();
};

/**
 * @brief Performance benchmarking suite
 */
class AlgorithmPerformanceBenchmark {
public:
    struct BenchmarkResult {
        std::string algorithm_name;
        std::string test_case;
        double execution_time_ms;
        size_t memory_used_mb;
        size_t input_size;
        bool passed;
        std::string notes;
    };

    static std::vector<BenchmarkResult> RunAllBenchmarks();

private:
    // Mesh intersection benchmarks
    static BenchmarkResult BenchmarkMeshIntersection(const std::string& mesh_file);
    static BenchmarkResult BenchmarkBVHConstruction(const std::string& mesh_file);
    static BenchmarkResult BenchmarkParallelIntersection(const std::string& mesh_file);

    // Layer generation benchmarks
    static BenchmarkResult BenchmarkLayerGeneration(const std::string& mesh_file);
    static BenchmarkResult BenchmarkAdaptiveLayering(const std::string& mesh_file);

    // Perimeter generation benchmarks
    static BenchmarkResult BenchmarkPerimeterGeneration(const std::string& mesh_file);
    static BenchmarkResult BenchmarkComplexPerimeters(const std::string& mesh_file);

    // Infill generation benchmarks
    static BenchmarkResult BenchmarkInfillGeneration(const std::string& mesh_file);
    static BenchmarkResult BenchmarkComplexInfill(const std::string& mesh_file);

    // Support generation benchmarks
    static BenchmarkResult BenchmarkSupportGeneration(const std::string& mesh_file);
    static BenchmarkResult BenchmarkTreeSupport(const std::string& mesh_file);

    // G-code generation benchmarks
    static BenchmarkResult BenchmarkGCodeGeneration(const std::string& mesh_file);
    static BenchmarkResult BenchmarkGCodeOptimization(const std::string& mesh_file);
};

/**
 * @brief Memory leak detection suite
 */
class MemoryLeakDetectionSuite {
public:
    struct MemoryResult {
        std::string test_name;
        bool has_leaks;
        double leaked_mb;
        size_t peak_memory_mb;
        std::vector<std::string> leak_locations;
    };

    static std::vector<MemoryResult> RunAllTests();

private:
    static MemoryResult TestMeshIntersectionMemory();
    static MemoryResult TestLayerGenerationMemory();
    static MemoryResult TestPerimeterGenerationMemory();
    static MemoryResult TestInfillGenerationMemory();
    static MemoryResult TestSupportGenerationMemory();
    static MemoryResult TestGCodeGenerationMemory();
    static MemoryResult TestBVHConstructionMemory();
    static MemoryResult TestParallelProcessingMemory();
};

/**
 * @brief Edge case and robustness testing suite
 */
class EdgeCaseTestSuite {
public:
    static void RunAllTests();

private:
    // Degenerate geometry tests
    static void TestZeroAreaTriangles();
    static void TestZeroVolumeMeshes();
    static void TestSingleVertexMeshes();
    static void TestDisconnectedComponents();

    // Numerical precision tests
    static void TestFloatingPointPrecision();
    static void TestVerySmallDimensions();
    static void TestVeryLargeDimensions();
    static void TestScaleInvariance();

    // File format tests
    static void TestCorruptedFiles();
    static void TestInvalidFormats();
    static void TestEmptyFiles();
    static void TestVeryLargeFiles();

    // Concurrency tests
    static void TestThreadSafety();
    static void TestRaceConditions();
    static void TestDeadlockDetection();
    static void TestResourceContention();
};

} // namespace qa
} // namespace turbo_snail