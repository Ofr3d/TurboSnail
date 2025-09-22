/**
 * @file test_loader_interface.cpp
 * @brief Unit tests for loader interface
 */

#include <gtest/gtest.h>
#include "test_helpers.hpp"
#include "mesh_generator.hpp"
#include "gcode_validator.hpp"
#include "input/loader.hpp"

using namespace turbo_snail::testing;

class LoaderInterfaceTest : public ::testing::Test {
protected:
    void SetUp() override {
        temp_dir_ = std::make_unique<TemporaryDirectory>("loader_test");
        loader_ = std::make_unique<io::Loader>();

        // Create test files
        cube_stl_ = generate_cube_stl(temp_dir_->get_path("test_cube.stl"), 10.0);
        cube_obj_ = generate_cube_obj(temp_dir_->get_path("test_cube.obj"), 10.0);
    }

    void TearDown() override {
        loader_.reset();
        temp_dir_.reset();
    }

    std::unique_ptr<TemporaryDirectory> temp_dir_;
    std::unique_ptr<io::Loader> loader_;
    std::string cube_stl_;
    std::string cube_obj_;
};

// Test Loader initialization
TURBOSNAIL_TEST_F(LoaderInterfaceTest, Loader_Initialization) {
    EXPECT_TRUE(loader_->is_initialized());
    EXPECT_TRUE(loader_->get_supported_formats().empty());
    EXPECT_EQ(loader_->get_status(), io::LoaderStatus::READY);
}

// Test Supported formats
TURBOSNAIL_TEST_F(LoaderInterfaceTest, Loader_SupportedFormats) {
    // Register STL format
    loader_->register_format(io::FileFormat::STL, {".stl", ".STL"});
    auto formats = loader_->get_supported_formats();

    EXPECT_EQ(formats.size(), 1);
    EXPECT_EQ(formats[0].format, io::FileFormat::STL);
    EXPECT_TRUE(formats[0].extensions.count(".stl"));
    EXPECT_TRUE(formats[0].extensions.count(".STL"));

    // Register OBJ format
    loader_->register_format(io::FileFormat::OBJ, {".obj", ".OBJ"});
    formats = loader_->get_supported_formats();

    EXPECT_EQ(formats.size(), 2);
    bool has_obj = false;
    for (const auto& format : formats) {
        if (format.format == io::FileFormat::OBJ) {
            has_obj = true;
            EXPECT_TRUE(format.extensions.count(".obj"));
            EXPECT_TRUE(format.extensions.count(".OBJ"));
        }
    }
    EXPECT_TRUE(has_obj);
}

// Test Format detection
TURBOSNAIL_TEST_F(LoaderInterfaceTest, Loader_FormatDetection) {
    loader_->register_format(io::FileFormat::STL, {".stl", ".STL"});
    loader_->register_format(io::FileFormat::OBJ, {".obj", ".OBJ"});

    // Test STL detection
    auto stl_format = loader_->detect_format(cube_stl_);
    EXPECT_EQ(stl_format, io::FileFormat::STL);

    // Test OBJ detection
    auto obj_format = loader_->detect_format(cube_obj_);
    EXPECT_EQ(obj_format, io::FileFormat::OBJ);

    // Test unknown format
    std::string unknown_file = temp_dir_->create_file("test.xyz", "unknown content");
    auto unknown_format = loader_->detect_format(unknown_file);
    EXPECT_EQ(unknown_format, io::FileFormat::UNKNOWN);

    // Test non-existent file
    auto nonexistent_format = loader_->detect_format("nonexistent.stl");
    EXPECT_EQ(nonexistent_format, io::FileFormat::UNKNOWN);
}

// Test File validation
TURBOSNAIL_TEST_F(LoaderInterfaceTest, Loader_FileValidation) {
    loader_->register_format(io::FileFormat::STL, {".stl", ".STL"});

    // Test valid STL file
    auto stl_validation = loader_->validate_file(cube_stl_);
    EXPECT_TRUE(stl_validation.is_valid);
    EXPECT_TRUE(stl_validation.errors.empty());
    EXPECT_GT(stl_validation.file_size, 0);

    // Test invalid STL file
    std::string invalid_stl = temp_dir_->create_file("invalid.stl", "invalid content");
    auto invalid_validation = loader_->validate_file(invalid_stl);
    EXPECT_FALSE(invalid_validation.is_valid);
    EXPECT_FALSE(invalid_validation.errors.empty());

    // Test non-existent file
    auto nonexistent_validation = loader_->validate_file("nonexistent.stl");
    EXPECT_FALSE(nonexistent_validation.is_valid);
    EXPECT_FALSE(nonexistent_validation.errors.empty());
}

// Test Basic loading
TURBOSNAIL_TEST_F(LoaderInterfaceTest, Loader_BasicLoading) {
    loader_->register_format(io::FileFormat::STL, {".stl", ".STL"});

    // Test loading STL file
    auto result = loader_->load_file(cube_stl_);
    EXPECT_TRUE(result.is_valid());
    EXPECT_TRUE(result.errors.empty());
    EXPECT_GT(result.mesh.vertices.size(), 0);
    EXPECT_GT(result.mesh.triangles.size(), 0);

    // Test mesh properties
    EXPECT_GT(result.mesh.get_triangle_count(), 0);
    EXPECT_GT(result.mesh.get_vertex_count(), 0);
    EXPECT_GT(result.mesh.get_bounding_box().volume(), 0.0);
}

// Test Loading with parameters
TURBOSNAIL_TEST_F(LoaderInterfaceTest, Loader_WithParameters) {
    loader_->register_format(io::FileFormat::STL, {".stl", ".STL"});

    io::LoadingParameters params;
    params.validate_mesh = true;
    params.repair_mesh = true;
    params.calculate_normals = true;
    params.center_mesh = false;
    params.scale_to_mm = true;

    auto result = loader_->load_file(cube_stl_, params);
    EXPECT_TRUE(result.is_valid());
    EXPECT_GT(result.mesh.get_triangle_count(), 0);

    // Check that normals were calculated
    bool has_normals = false;
    for (const auto& vertex : result.mesh.vertices) {
        if (vertex.normal.magnitude() > 0) {
            has_normals = true;
            break;
        }
    }
    EXPECT_TRUE(has_normals);
}

// Test Loading options
TURBOSNAIL_TEST_F(LoaderInterfaceTest, Loader_LoadingOptions) {
    loader_->register_format(io::FileFormat::STL, {".stl", ".STL"});

    // Test with validation enabled
    io::LoadingOptions options;
    options.validate = true;
    options.repair = true;
    options.verbose = true;

    auto result = loader_->load_file(cube_stl_, options);
    EXPECT_TRUE(result.is_valid());
    EXPECT_GT(result.mesh.get_triangle_count(), 0);
}

// Test Error handling
TURBOSNAIL_TEST_F(LoaderInterfaceTest, Loader_ErrorHandling) {
    loader_->register_format(io::FileFormat::STL, {".stl", ".STL"});

    // Test non-existent file
    auto result = loader_->load_file("nonexistent.stl");
    EXPECT_FALSE(result.is_valid());
    EXPECT_FALSE(result.errors.empty());

    // Test empty file
    std::string empty_file = temp_dir_->create_file("empty.stl", "");
    auto empty_result = loader_->load_file(empty_file);
    EXPECT_FALSE(empty_result.is_valid());
    EXPECT_FALSE(empty_result.errors.empty());

    // Test unsupported format
    std::string unsupported_file = temp_dir_->create_file("test.xyz", "content");
    auto unsupported_result = loader_->load_file(unsupported_file);
    EXPECT_FALSE(unsupported_result.is_valid());
    EXPECT_FALSE(unsupported_result.errors.empty());
}

// Test Progress callback
TURBOSNAIL_TEST_F(LoaderInterfaceTest, Loader_ProgressCallback) {
    loader_->register_format(io::FileFormat::STL, {".stl", ".STL"});

    std::vector<double> progress_values;
    bool callback_called = false;

    auto progress_callback = [&](double progress) {
        callback_called = true;
        progress_values.push_back(progress);
        EXPECT_GE(progress, 0.0);
        EXPECT_LE(progress, 1.0);
    };

    loader_->set_progress_callback(progress_callback);

    auto result = loader_->load_file(cube_stl_);
    EXPECT_TRUE(result.is_valid());
    EXPECT_TRUE(callback_called);
    EXPECT_FALSE(progress_values.empty());

    // Check that progress increased monotonically
    for (size_t i = 1; i < progress_values.size(); ++i) {
        EXPECT_GE(progress_values[i], progress_values[i - 1]);
    }

    // Final progress should be 1.0
    EXPECT_NEAR(progress_values.back(), 1.0, 1e-6);
}

// Test Multiple file loading
TURBOSNAIL_TEST_F(LoaderInterfaceTest, Loader_MultipleFiles) {
    loader_->register_format(io::FileFormat::STL, {".stl", ".STL"});

    std::vector<std::string> files = {cube_stl_};

    // Create additional test files
    files.push_back(temp_dir_->get_path("cube2.stl"));
    generate_cube_stl(files.back(), 15.0);

    files.push_back(temp_dir_->get_path("cube3.stl"));
    generate_cube_stl(files.back(), 20.0);

    // Load multiple files
    auto results = loader_->load_files(files);
    EXPECT_EQ(results.size(), 3);

    for (const auto& result : results) {
        EXPECT_TRUE(result.is_valid());
        EXPECT_GT(result.mesh.get_triangle_count(), 0);
    }

    // Check that different sized cubes were loaded
    EXPECT_NE(results[0].mesh.get_bounding_box().volume(),
              results[1].mesh.get_bounding_box().volume());
    EXPECT_NE(results[1].mesh.get_bounding_box().volume(),
              results[2].mesh.get_bounding_box().volume());
}

// Test Batch validation
TURBOSNAIL_TEST_F(LoaderInterfaceTest, Loader_BatchValidation) {
    loader_->register_format(io::FileFormat::STL, {".stl", ".STL"});

    std::vector<std::string> files = {cube_stl_};

    // Create additional test files
    files.push_back(temp_dir_->get_path("valid2.stl"));
    generate_cube_stl(files.back(), 10.0);

    files.push_back(temp_dir_->create_file("invalid.stl", "invalid content"));

    auto results = loader_->validate_files(files);
    EXPECT_EQ(results.size(), 3);

    // First two should be valid
    EXPECT_TRUE(results[0].is_valid);
    EXPECT_TRUE(results[1].is_valid);

    // Third should be invalid
    EXPECT_FALSE(results[2].is_valid);
}

// Test File format plugins
TURBOSNAIL_TEST_F(LoaderInterfaceTest, Loader_FormatPlugins) {
    // Test plugin registration
    auto stl_plugin = std::make_shared<io::STLFormatPlugin>();
    EXPECT_TRUE(loader_->register_plugin(stl_plugin));

    auto formats = loader_->get_supported_formats();
    EXPECT_GT(formats.size(), 0);

    // Test plugin unregistration
    EXPECT_TRUE(loader_->unregister_plugin(io::FileFormat::STL));
    formats = loader_->get_supported_formats();

    bool has_stl = false;
    for (const auto& format : formats) {
        if (format.format == io::FileFormat::STL) {
            has_stl = true;
            break;
        }
    }
    EXPECT_FALSE(has_stl);
}

// Test Loader statistics
TURBOSNAIL_TEST_F(LoaderInterfaceTest, Loader_Statistics) {
    loader_->register_format(io::FileFormat::STL, {".stl", ".STL"});

    auto initial_stats = loader_->get_statistics();
    EXPECT_EQ(initial_stats.files_loaded, 0);
    EXPECT_EQ(initial_stats.total_triangles, 0);
    EXPECT_EQ(initial_stats.total_vertices, 0);
    EXPECT_EQ(initial_stats.errors_count, 0);

    // Load a file
    auto result = loader_->load_file(cube_stl_);
    EXPECT_TRUE(result.is_valid());

    auto updated_stats = loader_->get_statistics();
    EXPECT_EQ(updated_stats.files_loaded, 1);
    EXPECT_GT(updated_stats.total_triangles, 0);
    EXPECT_GT(updated_stats.total_vertices, 0);
    EXPECT_EQ(updated_stats.errors_count, 0);

    // Try to load an invalid file
    std::string invalid_file = temp_dir_->create_file("invalid.stl", "invalid");
    auto invalid_result = loader_->load_file(invalid_file);
    EXPECT_FALSE(invalid_result.is_valid());

    auto final_stats = loader_->get_statistics();
    EXPECT_EQ(final_stats.files_loaded, 1); // Only successful loads count
    EXPECT_GT(final_stats.errors_count, 0);
}

// Test Loader reset
TURBOSNAIL_TEST_F(LoaderInterfaceTest, Loader_Reset) {
    loader_->register_format(io::FileFormat::STL, {".stl", ".STL"});

    // Load some files
    loader_->load_file(cube_stl_);
    auto stats = loader_->get_statistics();
    EXPECT_EQ(stats.files_loaded, 1);

    // Reset loader
    loader_->reset();

    // Check that statistics are reset
    auto reset_stats = loader_->get_statistics();
    EXPECT_EQ(reset_stats.files_loaded, 0);
    EXPECT_EQ(reset_stats.total_triangles, 0);
    EXPECT_EQ(reset_stats.total_vertices, 0);
    EXPECT_EQ(reset_stats.errors_count, 0);

    // Check that settings are reset
    EXPECT_TRUE(loader_->get_supported_formats().empty());
}

// Test Performance monitoring
TURBOSNAIL_TEST_F(LoaderInterfaceTest, Loader_PerformanceMonitoring) {
    loader_->register_format(io::FileFormat::STL, {".stl", ".STL"});

    auto perf = loader_->get_performance_metrics();
    EXPECT_EQ(perf.load_count, 0);
    EXPECT_EQ(perf.total_load_time_ms, 0.0);
    EXPECT_EQ(perf.average_load_time_ms, 0.0);

    // Load a file
    auto result = loader_->load_file(cube_stl_);
    EXPECT_TRUE(result.is_valid());

    auto updated_perf = loader_->get_performance_metrics();
    EXPECT_EQ(updated_perf.load_count, 1);
    EXPECT_GT(updated_perf.total_load_time_ms, 0.0);
    EXPECT_GT(updated_perf.average_load_time_ms, 0.0);
}

// Test Memory usage
TURBOSNAIL_TEST_F(LoaderInterfaceTest, Loader_MemoryUsage) {
    loader_->register_format(io::FileFormat::STL, {".stl", ".STL"});

    auto initial_memory = loader_->get_memory_usage();
    EXPECT_GT(initial_memory.current_usage_mb, 0.0);
    EXPECT_GT(initial_memory.peak_usage_mb, 0.0);

    // Load a large file
    std::string large_file = temp_dir_->get_path("large_cube.stl");
    generate_cube_stl(large_file, 50.0, testing::test_models::SUBDIVIDED_CUBE);

    auto result = loader_->load_file(large_file);
    EXPECT_TRUE(result.is_valid());

    auto updated_memory = loader_->get_memory_usage();
    EXPECT_GT(updated_memory.current_usage_mb, initial_memory.current_usage_mb);
    EXPECT_GT(updated_memory.peak_usage_mb, initial_memory.peak_usage_mb);
}

// Test Error recovery
TURBOSNAIL_TEST_F(LoaderInterfaceTest, Loader_ErrorRecovery) {
    loader_->register_format(io::FileFormat::STL, {".stl", ".STL"});

    // Load a valid file first
    auto valid_result = loader_->load_file(cube_stl_);
    EXPECT_TRUE(valid_result.is_valid());

    // Try to load an invalid file
    std::string invalid_file = temp_dir_->create_file("invalid.stl", "invalid");
    auto invalid_result = loader_->load_file(invalid_file);
    EXPECT_FALSE(invalid_result.is_valid());

    // Try to load another valid file - should still work
    std::string valid_file2 = temp_dir_->get_path("valid2.stl");
    generate_cube_stl(valid_file2, 10.0);

    auto valid_result2 = loader_->load_file(valid_file2);
    EXPECT_TRUE(valid_result2.is_valid());
}

// Test Performance benchmarks
TURBOSNAIL_PERFORMANCE_TEST_F(LoaderInterfaceTest, LoadFilePerformance, 50.0) {
    loader_->register_format(io::FileFormat::STL, {".stl", ".STL"});

    PerformanceTimer timer;
    auto result = loader_->load_file(cube_stl_);
    double elapsed = timer.elapsed_ms();

    TURBOSNAIL_ASSERT_PERFORMANCE_LE("LoadFilePerformance", elapsed, 50.0);
    EXPECT_TRUE(result.is_valid());
}

TURBOSNAIL_PERFORMANCE_TEST_F(LoaderInterfaceTest, LoadMultipleFilesPerformance, 100.0) {
    loader_->register_format(io::FileFormat::STL, {".stl", ".STL"});

    std::vector<std::string> files;
    for (int i = 0; i < 5; ++i) {
        std::string file = temp_dir_->get_path("test_cube_" + std::to_string(i) + ".stl");
        generate_cube_stl(file, 10.0 + i);
        files.push_back(file);
    }

    PerformanceTimer timer;
    auto results = loader_->load_files(files);
    double elapsed = timer.elapsed_ms();

    TURBOSNAIL_ASSERT_PERFORMANCE_LE("LoadMultipleFilesPerformance", elapsed, 100.0);
    EXPECT_EQ(results.size(), 5);
    for (const auto& result : results) {
        EXPECT_TRUE(result.is_valid());
    }
}

// Test Concurrency
TURBOSNAIL_CONCURRENCY_TEST_F(LoaderInterfaceTest, ConcurrentLoading) {
    loader_->register_format(io::FileFormat::STL, {".stl", ".STL"});

    std::vector<std::future<bool>> futures;

    // Launch multiple concurrent loading operations
    for (int i = 0; i < 4; ++i) {
        futures.push_back(std::async(std::launch::async, [this, i]() {
            std::string test_file = temp_dir_->get_path("concurrent_test_" + std::to_string(i) + ".stl");
            generate_cube_stl(test_file, 10.0 + i);

            auto result = loader_->load_file(test_file);
            return result.is_valid();
        }));
    }

    // Wait for all operations to complete
    bool all_success = true;
    for (auto& future : futures) {
        if (!future.get()) {
            all_success = false;
        }
    }

    EXPECT_TRUE(all_success) << "Some concurrent loading operations failed";
}