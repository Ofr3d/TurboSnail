/**
 * @file comprehensive_test_data_manager_tests.cpp
 * @brief Comprehensive test suite for the test data management system
 */

#include <gtest/gtest.h>
#include "test_data_manager.hpp"
#include "../utils/logging.hpp"
#include <filesystem>
#include <fstream>

using namespace turbo_snail::testing;

class TestDataManagerTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Initialize test environment
        ASSERT_TRUE(test_data::setup_test_environment());

        // Get test data manager instance
        manager_ = &TestDataManager::get_instance();

        // Initialize manager with temporary directory
        temp_dir_ = "test_temp_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
        ASSERT_TRUE(manager_->initialize(temp_dir_));
    }

    void TearDown() override {
        // Cleanup
        ASSERT_TRUE(test_data::cleanup_test_environment());

        // Clean up temporary directory
        if (std::filesystem::exists(temp_dir_)) {
            std::filesystem::remove_all(temp_dir_);
        }
    }

    TestDataManager* manager_;
    std::string temp_dir_;
};

// Test basic fixture creation
TEST_F(TestDataManagerTest, CreateSimpleFixture) {
    FixtureConfig config;
    config.type = FixtureType::SIMPLE_MESH;
    config.triangle_count = 100;
    config.bounding_box_size = 10.0f;

    TestData fixture = manager_->create_fixture(config);

    EXPECT_TRUE(fixture.is_valid());
    EXPECT_FALSE(fixture.vertex_data.empty());
    EXPECT_FALSE(fixture.index_data.empty());
    EXPECT_EQ(fixture.vertex_data.size() % 3, 0);
    EXPECT_EQ(fixture.index_data.size() % 3, 0);
    EXPECT_TRUE(fixture.metadata.checksum.empty() == false);
}

// Test different fixture types
TEST_F(TestDataManagerTest, CreateDifferentFixtureTypes) {
    std::vector<FixtureType> fixture_types = {
        FixtureType::SIMPLE_MESH,
        FixtureType::COMPLEX_MESH,
        FixtureType::LARGE_MESH,
        FixtureType::BROKEN_MESH
    };

    for (auto type : fixture_types) {
        FixtureConfig config;
        config.type = type;
        config.triangle_count = 1000;
        config.bounding_box_size = 20.0f;

        TestData fixture = manager_->create_fixture(config);

        EXPECT_TRUE(fixture.is_valid()) << "Failed for fixture type " << static_cast<int>(type);
        EXPECT_FALSE(fixture.vertex_data.empty());
        EXPECT_FALSE(fixture.index_data.empty());
    }
}

// Test fixture suite creation
TEST_F(TestDataManagerTest, CreateFixtureSuite) {
    std::vector<FixtureConfig> configs(3);
    configs[0].type = FixtureType::SIMPLE_MESH;
    configs[1].type = FixtureType::COMPLEX_MESH;
    configs[2].type = FixtureType::LARGE_MESH;

    for (auto& config : configs) {
        config.triangle_count = 500;
        config.bounding_box_size = 15.0f;
    }

    std::vector<TestData> fixtures = manager_->create_fixture_suite(configs);

    EXPECT_EQ(fixtures.size(), 3);
    for (const auto& fixture : fixtures) {
        EXPECT_TRUE(fixture.is_valid());
    }
}

// Test data saving and loading
TEST_F(TestDataManagerTest, SaveAndLoadTestData) {
    // Create test data
    FixtureConfig config;
    config.type = FixtureType::SIMPLE_MESH;
    config.triangle_count = 100;
    config.bounding_box_size = 10.0f;

    TestData original_data = manager_->create_fixture(config);
    std::string data_name = "test_save_load";

    // Save data
    bool save_result = manager_->save_test_data(original_data, data_name);
    EXPECT_TRUE(save_result);

    // Load data
    TestData loaded_data = manager_->load_test_data(data_name);

    EXPECT_TRUE(loaded_data.is_valid());
    EXPECT_EQ(loaded_data.vertex_data.size(), original_data.vertex_data.size());
    EXPECT_EQ(loaded_data.index_data.size(), original_data.index_data.size());
    EXPECT_EQ(loaded_data.metadata.checksum, original_data.metadata.checksum);
}

// Test random mesh generation
TEST_F(TestDataManagerTest, GenerateRandomMesh) {
    FixtureConfig config;
    config.triangle_count = 1000;
    config.bounding_box_size = 50.0f;

    TestData random_mesh = manager_->generate_random_mesh(config);

    EXPECT_TRUE(random_mesh.is_valid());
    EXPECT_EQ(random_mesh.vertex_data.size(), config.triangle_count * 3 * 3); // 3 vertices per triangle, 3 coordinates per vertex
    EXPECT_EQ(random_mesh.index_data.size(), config.triangle_count * 3);
}

// Test primitive generation
TEST_F(TestDataManagerTest, GeneratePrimitives) {
    std::vector<std::string> primitives = {"cube", "sphere", "cylinder"};

    for (const auto& primitive : primitives) {
        TestData primitive_data = manager_->generate_primitives(primitive, 2);

        EXPECT_TRUE(primitive_data.is_valid()) << "Failed for primitive: " << primitive;
        EXPECT_FALSE(primitive_data.vertex_data.empty());
        EXPECT_FALSE(primitive_data.index_data.empty());
    }
}

// Test benchmark dataset generation
TEST_F(TestDataManagerTest, GenerateBenchmarkDataset) {
    std::vector<size_t> complexity_levels = {1, 5, 10, 50};

    for (auto complexity : complexity_levels) {
        TestData benchmark_data = manager_->generate_benchmark_dataset(complexity);

        EXPECT_TRUE(benchmark_data.is_valid());
        EXPECT_EQ(benchmark_data.metadata.type, TestDataType::BENCHMARK_DATA);
        EXPECT_TRUE(benchmark_data.metadata.description.find(std::to_string(complexity)) != std::string::npos);
    }
}

// Test stress test data generation
TEST_F(TestDataManagerTest, GenerateStressTestData) {
    std::vector<size_t> scale_factors = {1, 5, 10};

    for (auto scale : scale_factors) {
        TestData stress_data = manager_->generate_stress_test_data(scale);

        EXPECT_TRUE(stress_data.is_valid());
        EXPECT_EQ(stress_data.metadata.type, TestDataType::STRESS_TEST_DATA);
        EXPECT_TRUE(stress_data.metadata.description.find(std::to_string(scale)) != std::string::npos);
    }
}

// Test edge case datasets
TEST_F(TestDataManagerTest, CreateEdgeCaseDatasets) {
    // Empty dataset
    TestData empty_data = manager_->create_empty_dataset();
    EXPECT_TRUE(empty_data.is_valid());
    EXPECT_EQ(empty_data.metadata.type, TestDataType::EDGE_CASE_DATA);
    EXPECT_TRUE(empty_data.vertex_data.empty());
    EXPECT_TRUE(empty_data.index_data.empty());

    // Corrupted data
    TestData corrupted_data = manager_->create_corrupted_data(0.5f);
    EXPECT_TRUE(corrupted_data.is_valid());
    EXPECT_EQ(corrupted_data.metadata.type, TestDataType::EDGE_CASE_DATA);

    // Extreme value dataset
    TestData extreme_data = manager_->create_extreme_value_dataset();
    EXPECT_TRUE(extreme_data.is_valid());
    EXPECT_EQ(extreme_data.metadata.type, TestDataType::EDGE_CASE_DATA);

    // Degenerate geometry
    TestData degenerate_data = manager_->create_degenerate_geometry();
    EXPECT_TRUE(degenerate_data.is_valid());
    EXPECT_EQ(degenerate_data.metadata.type, TestDataType::EDGE_CASE_DATA);
}

// Test configuration data generation
TEST_F(TestDataManagerTest, CreateConfigurationData) {
    std::vector<std::string> printer_types = {"bambu_a1", "ender_3"};
    std::vector<std::string> material_types = {"pla", "abs"};

    for (const auto& printer : printer_types) {
        TestData printer_config = manager_->create_printer_profile(printer);
        EXPECT_TRUE(printer_config.is_valid());
        EXPECT_EQ(printer_config.metadata.type, TestDataType::CONFIGURATION_DATA);
        EXPECT_FALSE(printer_config.text_data.empty());
    }

    for (const auto& material : material_types) {
        TestData material_config = manager_->create_material_profile(material);
        EXPECT_TRUE(material_config.is_valid());
        EXPECT_EQ(material_config.metadata.type, TestDataType::CONFIGURATION_DATA);
        EXPECT_FALSE(material_config.text_data.empty());
    }
}

// Test G-code sample generation
TEST_F(TestDataManagerTest, CreateGcodeSamples) {
    std::vector<std::string> patterns = {"calibration", "benchy"};

    for (const auto& pattern : patterns) {
        TestData gcode_sample = manager_->create_gcode_sample(pattern);
        EXPECT_TRUE(gcode_sample.is_valid());
        EXPECT_EQ(gcode_sample.metadata.type, TestDataType::GCODE_DATA);
        EXPECT_FALSE(gcode_sample.text_data.empty());
        EXPECT_TRUE(gcode_sample.text_data.find("G") != std::string::npos); // Should contain G-code commands
    }
}

// Test data validation
TEST_F(TestDataManagerTest, ValidateTestData) {
    // Create valid data
    FixtureConfig config;
    config.type = FixtureType::SIMPLE_MESH;
    TestData valid_data = manager_->create_fixture(config);

    EXPECT_TRUE(manager_->validate_test_data(valid_data));

    // Test invalid data (empty)
    TestData invalid_data;
    EXPECT_FALSE(manager_->validate_test_data(invalid_data));

    // Test data with incorrect vertex count
    TestData bad_vertex_data = valid_data;
    bad_vertex_data.vertex_data.push_back(1.0f); // Make vertex count not divisible by 3
    EXPECT_FALSE(manager_->validate_test_data(bad_vertex_data));
}

// Test data integrity verification
TEST_F(TestDataManagerTest, VerifyDataIntegrity) {
    FixtureConfig config;
    config.type = FixtureType::SIMPLE_MESH;
    TestData data = manager_->create_fixture(config);

    EXPECT_TRUE(manager_->verify_data_integrity(data));

    // Corrupt the data
    data.vertex_data[0] = std::numeric_limits<float>::infinity();
    EXPECT_FALSE(manager_->verify_data_integrity(data));
}

// Test data comparison with reference
TEST_F(TestDataManagerTest, CompareWithReference) {
    FixtureConfig config;
    config.type = FixtureType::SIMPLE_MESH;
    config.triangle_count = 100;
    config.bounding_box_size = 10.0f;

    TestData test_data = manager_->create_fixture(config);
    TestData reference_data = manager_->create_fixture(config); // Same configuration

    // Should be identical
    EXPECT_TRUE(manager_->compare_with_reference(test_data, reference_data, 1e-6f));

    // Modify test data slightly
    test_data.vertex_data[0] += 0.0001f;
    EXPECT_TRUE(manager_->compare_with_reference(test_data, reference_data, 1e-3f)); // Still within tolerance
    EXPECT_FALSE(manager_->compare_with_reference(test_data, reference_data, 1e-6f)); // Not within tighter tolerance
}

// Test TestFixtureBuilder
TEST_F(TestDataManagerTest, TestFixtureBuilder) {
    TestFixtureBuilder builder(*manager_);

    // Test standard fixtures
    TestData benchy = builder.build_benchy_fixture();
    EXPECT_TRUE(benchy.is_valid());
    EXPECT_TRUE(benchy.metadata.name.find("benchy") != std::string::npos);

    TestData calibration = builder.build_calibration_fixture();
    EXPECT_TRUE(calibration.is_valid());
    EXPECT_TRUE(calibration.metadata.name.find("calibration") != std::string::npos);

    // Test performance fixtures
    TestData small_perf = builder.build_small_performance_fixture();
    EXPECT_TRUE(small_perf.is_valid());
    EXPECT_EQ(small_perf.metadata.type, TestDataType::BENCHMARK_DATA);

    TestData large_perf = builder.build_large_performance_fixture();
    EXPECT_TRUE(large_perf.is_valid());
    EXPECT_EQ(large_perf.metadata.type, TestDataType::BENCHMARK_DATA);

    // Test error handling fixtures
    TestData non_manifold = builder.build_non_manifold_fixture();
    EXPECT_TRUE(non_manifold.is_valid());
    EXPECT_EQ(non_manifold.metadata.type, TestDataType::EDGE_CASE_DATA);
}

// Test fixture suites
TEST_F(TestDataManagerTest, BuildFixtureSuites) {
    TestFixtureBuilder builder(*manager_);

    auto benchmark_suite = builder.build_comprehensive_benchmark_suite();
    EXPECT_GE(benchmark_suite.size(), 4); // Should have at least 4 benchmark fixtures

    auto regression_suite = builder.build_regression_test_suite();
    EXPECT_GE(regression_suite.size(), 3); // Should have at least 3 regression test fixtures

    auto validation_suite = builder.build_validation_suite();
    EXPECT_GE(validation_suite.size(), 3); // Should have at least 3 validation fixtures
}

// Test TestDataValidator
TEST_F(TestDataManagerTest, TestDataValidator) {
    // Create test data
    FixtureConfig config;
    config.type = FixtureType::SIMPLE_MESH;
    TestData mesh_data = manager_->create_fixture(config);

    // Validate mesh data
    auto mesh_result = TestDataValidator::validate_mesh_data(mesh_data);
    EXPECT_TRUE(mesh_result.is_valid);
    EXPECT_TRUE(mesh_result.errors.empty());

    // Validate configuration data
    TestData config_data = manager_->create_printer_profile("bambu_a1");
    auto config_result = TestDataValidator::validate_configuration_data(config_data);
    EXPECT_TRUE(config_result.is_valid);

    // Validate G-code data
    TestData gcode_data = manager_->create_gcode_sample("calibration");
    auto gcode_result = TestDataValidator::validate_gcode_data(gcode_data);
    EXPECT_TRUE(gcode_result.is_valid);

    // Test degenerate geometry detection
    TestData degenerate_data = manager_->create_degenerate_geometry();
    auto degenerate_result = TestDataValidator::validate_mesh_data(degenerate_data);
    EXPECT_TRUE(degenerate_result.is_valid);
    EXPECT_FALSE(degenerate_result.warnings.empty()); // Should warn about degenerate faces
}

// Test manifold property checking
TEST_F(TestDataManagerTest, ManifoldPropertyChecking) {
    // Create manifold mesh
    FixtureConfig config;
    config.type = FixtureType::SIMPLE_MESH;
    TestData manifold_data = manager_->create_fixture(config);

    EXPECT_TRUE(TestDataValidator::check_manifold_property(
        manifold_data.vertex_data, manifold_data.index_data));

    // Create non-manifold mesh
    TestData non_manifold_data = manager_->create_degenerate_geometry();

    // This may or may not be manifold depending on the specific geometry
    // The important thing is that the function doesn't crash
    bool is_manifold = TestDataValidator::check_manifold_property(
        non_manifold_data.vertex_data, non_manifold_data.index_data);

    // No assertion on result, just that it runs without error
    SUCCEED();
}

// Test mesh metrics calculation
TEST_F(TestDataManagerTest, MeshMetricsCalculation) {
    FixtureConfig config;
    config.type = FixtureType::SIMPLE_MESH;
    config.bounding_box_size = 10.0f;
    TestData data = manager_->create_fixture(config);

    auto metrics = TestDataValidator::calculate_mesh_metrics(data.vertex_data, data.index_data);

    EXPECT_GT(metrics["vertex_count"], 0);
    EXPECT_GT(metrics["triangle_count"], 0);
    EXPECT_GT(metrics["bounding_box_volume"], 0);
    EXPECT_GT(metrics["surface_area"], 0);
    EXPECT_GT(metrics["volume"], 0);
}

// Test convenience functions
TEST_F(TestDataManagerTest, ConvenienceFunctions) {
    // Test standard test mesh creation
    TestData standard_mesh = test_data::create_standard_test_mesh();
    EXPECT_TRUE(standard_mesh.is_valid());

    // Test performance test mesh creation
    TestData perf_mesh = test_data::create_performance_test_mesh(5);
    EXPECT_TRUE(perf_mesh.is_valid());
    EXPECT_EQ(perf_mesh.metadata.type, TestDataType::BENCHMARK_DATA);

    // Test error test mesh creation
    TestData error_mesh = test_data::create_error_test_mesh("non_manifold");
    EXPECT_TRUE(error_mesh.is_valid());

    // Test comprehensive test suite creation
    auto test_suite = test_data::create_comprehensive_test_suite();
    EXPECT_GE(test_suite.size(), 5); // Should have at least 5 different test fixtures

    // Test test data integrity validation
    EXPECT_TRUE(test_data::validate_test_data_integrity());

    // Test reference data retrieval (may not exist, but shouldn't crash)
    TestData ref_data = test_data::get_reference_data("nonexistent");
    // No assertion on result, just that it runs without error
    SUCCEED();

    // Test report generation
    std::string report = test_data::generate_test_report();
    EXPECT_FALSE(report.empty());
}

// Test file I/O operations
TEST_F(TestDataManagerTest, FileIOOperations) {
    // Create test data
    FixtureConfig config;
    config.type = FixtureType::SIMPLE_MESH;
    TestData data = manager_->create_fixture(config);

    // Test STL export
    std::string stl_filename = temp_dir_ + "/test_export.stl";
    EXPECT_TRUE(manager_->export_as_stl(data, stl_filename));
    EXPECT_TRUE(std::filesystem::exists(stl_filename));

    // Test STL import
    TestData imported_data = manager_->import_from_stl(stl_filename);
    EXPECT_TRUE(imported_data.is_valid());
    EXPECT_FALSE(imported_data.vertex_data.empty());
    EXPECT_FALSE(imported_data.index_data.empty());
    EXPECT_EQ(imported_data.metadata.file_format, "stl");
}

// Test performance tracking
TEST_F(TestDataManagerTest, PerformanceTracking) {
    auto start_time = std::chrono::steady_clock::now();

    // Perform some operations
    for (int i = 0; i < 10; ++i) {
        TestData data = manager_->generate_random_mesh(FixtureConfig());
        EXPECT_TRUE(data.is_valid());
    }

    auto end_time = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

    // Performance tracking is internal, but we can verify the operations completed successfully
    EXPECT_LT(duration.count(), 5000); // Should complete within 5 seconds
}

// Test memory usage
TEST_F(TestDataManagerTest, MemoryUsage) {
    std::vector<TestData> test_data_array;

    // Create multiple large datasets
    for (int i = 0; i < 5; ++i) {
        TestData data = manager_->generate_benchmark_dataset(10);
        EXPECT_TRUE(data.is_valid());
        test_data_array.push_back(data);
    }

    // Calculate total memory usage
    size_t total_memory = 0;
    for (const auto& data : test_data_array) {
        total_memory += data.get_memory_usage();
    }

    EXPECT_GT(total_memory, 0);
    EXPECT_LT(total_memory, 100 * 1024 * 1024); // Should be less than 100MB
}

// Test data querying and searching
TEST_F(TestDataManagerTest, DataQuerying) {
    // Create various test data
    std::vector<TestData> all_data;

    all_data.push_back(manager_->create_fixture(FixtureConfig()));
    all_data.push_back(manager_->generate_benchmark_dataset(5));
    all_data.push_back(manager_->create_printer_profile("bambu_a1"));
    all_data.push_back(manager_->create_gcode_sample("calibration"));

    // Store data
    for (size_t i = 0; i < all_data.size(); ++i) {
        std::string name = "query_test_" + std::to_string(i);
        manager_->save_test_data(all_data[i], name);
    }

    // Test loading by name
    for (size_t i = 0; i < all_data.size(); ++i) {
        std::string name = "query_test_" + std::to_string(i);
        TestData loaded = manager_->load_test_data(name);
        EXPECT_TRUE(loaded.is_valid());
    }
}

// Test error handling
TEST_F(TestDataManagerTest, ErrorHandling) {
    // Test loading non-existent data
    TestData non_existent = manager_->load_test_data("definitely_does_not_exist");
    EXPECT_FALSE(non_existent.is_valid());

    // Test saving invalid data
    TestData invalid_data;
    bool save_result = manager_->save_test_data(invalid_data, "invalid_test");
    EXPECT_FALSE(save_result);

    // Test validation of invalid data
    EXPECT_FALSE(manager_->validate_test_data(invalid_data));
    EXPECT_FALSE(manager_->verify_data_integrity(invalid_data));
}

// Test data corruption simulation
TEST_F(TestDataManagerTest, DataCorruption) {
    FixtureConfig config;
    config.type = FixtureType::SIMPLE_MESH;
    TestData clean_data = manager_->create_fixture(config);

    // Test different corruption levels
    std::vector<float> corruption_levels = {0.1f, 0.5f, 0.9f};

    for (float corruption : corruption_levels) {
        TestData corrupted_data = manager_->create_corrupted_data(corruption);
        EXPECT_TRUE(corrupted_data.is_valid());
        EXPECT_EQ(corrupted_data.metadata.type, TestDataType::EDGE_CASE_DATA);

        // Corrupted data should still be loadable and saveable
        std::string name = "corrupted_" + std::to_string(corruption);
        EXPECT_TRUE(manager_->save_test_data(corrupted_data, name));

        TestData loaded_corrupted = manager_->load_test_data(name);
        EXPECT_TRUE(loaded_corrupted.is_valid());
    }
}

// Test cache functionality
TEST_F(TestDataManagerTest, CacheFunctionality) {
    // Create test data
    std::string test_name = "cache_test_data";
    FixtureConfig config;
    config.type = FixtureType::SIMPLE_MESH;
    TestData original_data = manager_->create_fixture(config);

    // Save data (should populate cache)
    EXPECT_TRUE(manager_->save_test_data(original_data, test_name));

    // Load data (should use cache)
    TestData cached_data = manager_->load_test_data(test_name);
    EXPECT_TRUE(cached_data.is_valid());

    // Verify data integrity
    EXPECT_TRUE(manager_->compare_with_reference(original_data, cached_data, 1e-6f));
}

// Test data statistics
TEST_F(TestDataManagerTest, DataStatistics) {
    // Create multiple test datasets
    for (int i = 0; i < 10; ++i) {
        TestData data = manager_->generate_benchmark_dataset(i + 1);
        std::string name = "stats_test_" + std::to_string(i);
        manager_->save_test_data(data, name);
    }

    // Test total data size
    size_t total_size = manager_->get_total_data_size();
    EXPECT_GT(total_size, 0);

    // Test data count by type
    size_t benchmark_count = manager_->get_data_count_by_type(TestDataType::BENCHMARK_DATA);
    EXPECT_EQ(benchmark_count, 10);

    // Test storage statistics
    auto storage_stats = manager_->get_storage_statistics();
    EXPECT_FALSE(storage_stats.empty());

    // Test data report generation
    std::string report = manager_->generate_data_report();
    EXPECT_FALSE(report.empty());
    EXPECT_TRUE(report.find("Test Data Report") != std::string::npos);
}

// Integration test with testing framework
TEST_F(TestDataManagerTest, IntegrationWithTestingFramework) {
    // Create test data using the test data manager
    std::vector<TestData> test_data_set = test_data::create_comprehensive_test_suite();
    EXPECT_GE(test_data_set.size(), 5);

    // Use the test data in a mock test scenario
    for (const auto& data : test_data_set) {
        // Validate the data
        EXPECT_TRUE(manager_->validate_test_data(data));

        // Simulate a test operation
        if (!data.vertex_data.empty()) {
            // Some processing operation (simplified for testing)
            size_t vertex_count = data.vertex_data.size() / 3;
            EXPECT_GT(vertex_count, 0);
        }

        // Log usage
        test_data::register_test_data_usage(data.metadata.name);
    }

    // Generate final report
    std::string final_report = test_data::generate_test_report();
    EXPECT_FALSE(final_report.empty());
}

// Performance benchmark for test data operations
TEST_F(TestDataManagerTest, PerformanceBenchmark) {
    const int iterations = 100;
    auto start_time = std::chrono::steady_clock::now();

    // Benchmark fixture creation
    for (int i = 0; i < iterations; ++i) {
        FixtureConfig config;
        config.type = FixtureType::SIMPLE_MESH;
        config.triangle_count = 1000;
        TestData data = manager_->create_fixture(config);
        EXPECT_TRUE(data.is_valid());
    }

    auto creation_time = std::chrono::steady_clock::now();
    auto creation_duration = std::chrono::duration_cast<std::chrono::milliseconds>(creation_time - start_time);

    // Benchmark data validation
    for (int i = 0; i < iterations; ++i) {
        FixtureConfig config;
        config.type = FixtureType::SIMPLE_MESH;
        TestData data = manager_->create_fixture(config);
        bool is_valid = manager_->validate_test_data(data);
        EXPECT_TRUE(is_valid);
    }

    auto validation_time = std::chrono::steady_clock::now();
    auto validation_duration = std::chrono::duration_cast<std::chrono::milliseconds>(validation_time - creation_time);

    // Log performance metrics
    std::cout << "Test Data Creation Performance: " << creation_duration.count() << "ms for " << iterations << " iterations" << std::endl;
    std::cout << "Test Data Validation Performance: " << validation_duration.count() << "ms for " << iterations << " iterations" << std::endl;

    // Performance assertions (adjust thresholds as needed)
    EXPECT_LT(creation_duration.count(), 5000); // Should complete within 5 seconds
    EXPECT_LT(validation_duration.count(), 5000); // Should complete within 5 seconds
}

// Main function for running the tests
int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);

    // Initialize logging
    turbo_snail::utils::initialize_logging();

    return RUN_ALL_TESTS();
}