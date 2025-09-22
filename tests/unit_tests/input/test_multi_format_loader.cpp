/**
 * @file test_multi_format_loader.cpp
 * @brief Unit tests for multi-format loader functionality
 */

#include <gtest/gtest.h>
#include "test_helpers.hpp"
#include "mesh_generator.hpp"
#include "gcode_validator.hpp"
#include "input/multi_format_loader.hpp"

using namespace turbo_snail::testing;

class MultiFormatLoaderTest : public ::testing::Test {
protected:
    void SetUp() override {
        temp_dir_ = std::make_unique<TemporaryDirectory>("loader_test");

        // Create test files
        cube_stl_ = generate_cube_stl(temp_dir_->get_path("test_cube.stl"), 10.0);
        cube_obj_ = generate_cube_obj(temp_dir_->get_path("test_cube.obj"), 10.0);

        loader_ = std::make_unique<io::MultiFormatLoader>();
    }

    void TearDown() override {
        loader_.reset();
        temp_dir_.reset();
    }

    std::unique_ptr<TemporaryDirectory> temp_dir_;
    std::unique_ptr<io::MultiFormatLoader> loader_;
    std::string cube_stl_;
    std::string cube_obj_;
};

// Test basic file format detection
TURBOSNAIL_TEST_F(MultiFormatLoaderTest, DetectFileFormat_STL) {
    auto format = loader_->detect_file_format(cube_stl_);
    EXPECT_EQ(format, io::FileFormat::STL);
}

TURBOSNAIL_TEST_F(MultiFormatLoaderTest, DetectFileFormat_OBJ) {
    auto format = loader_->detect_file_format(cube_obj_);
    EXPECT_EQ(format, io::FileFormat::OBJ);
}

TURBOSNAIL_TEST_F(MultiFormatLoaderTest, DetectFileFormat_Unknown) {
    std::string unknown_file = temp_dir_->create_file("unknown.xyz", "unknown content");
    auto format = loader_->detect_file_format(unknown_file);
    EXPECT_EQ(format, io::FileFormat::UNKNOWN);
}

// Test STL loading functionality
TURBOSNAIL_TEST_F(MultiFormatLoaderTest, LoadSTL_ValidFile) {
    io::LoadingParameters params;
    params.repair_mesh = false;
    params.validate_normals = false;
    params.scale_to_mm = false;

    auto result = loader_->load_model(cube_stl_, params);

    TURBOSNAIL_ASSERT_SUCCESS(result.is_valid());
    EXPECT_GT(result.stats.triangles_loaded, 0);
    EXPECT_GT(result.stats.model_size.x, 0);
    EXPECT_GT(result.stats.model_size.y, 0);
    EXPECT_GT(result.stats.model_size.z, 0);
}

TURBOSNAIL_TEST_F(MultiFormatLoaderTest, LoadSTL_NonExistentFile) {
    io::LoadingParameters params;
    auto result = loader_->load_model("nonexistent.stl", params);

    TURBOSNAIL_ASSERT_FAILS(result.is_valid());
    EXPECT_FALSE(result.stats.errors.empty());
}

// Test OBJ loading functionality
TURBOSNAIL_TEST_F(MultiFormatLoaderTest, LoadOBJ_ValidFile) {
    io::LoadingParameters params;
    params.repair_mesh = false;
    params.validate_normals = false;
    params.scale_to_mm = false;

    auto result = loader_->load_model(cube_obj_, params);

    TURBOSNAIL_ASSERT_SUCCESS(result.is_valid());
    EXPECT_GT(result.stats.triangles_loaded, 0);
    EXPECT_GT(result.stats.model_size.x, 0);
    EXPECT_GT(result.stats.model_size.y, 0);
    EXPECT_GT(result.stats.model_size.z, 0);
}

// Test file validation
TURBOSNAIL_TEST_F(MultiFormatLoaderTest, ValidateSTL_CorruptedFile) {
    std::string corrupted_file = temp_dir_->create_file("corrupted.stl", "corrupted content");

    auto result = loader_->validate_file(corrupted_file);
    EXPECT_FALSE(result.is_valid);
    EXPECT_FALSE(result.errors.empty());
}

TURBOSNAIL_TEST_F(MultiFormatLoaderTest, ValidateSTL_ValidFile) {
    auto result = loader_->validate_file(cube_stl_);
    EXPECT_TRUE(result.is_valid);
    EXPECT_TRUE(result.errors.empty());
    EXPECT_GT(result.triangle_count, 0);
}

// Test loading with different parameters
TURBOSNAIL_TEST_F(MultiFormatLoaderTest, LoadWithRepairEnabled) {
    io::LoadingParameters params;
    params.repair_mesh = true;
    params.validate_normals = true;
    params.scale_to_mm = true;

    auto result = loader_->load_model(cube_stl_, params);

    TURBOSNAIL_ASSERT_SUCCESS(result.is_valid());
    EXPECT_GT(result.stats.triangles_loaded, 0);
}

TURBOSNAIL_TEST_F(MultiFormatLoaderTest, LoadWithoutRepair) {
    io::LoadingParameters params;
    params.repair_mesh = false;
    params.validate_normals = false;
    params.scale_to_mm = false;

    auto result = loader_->load_model(cube_stl_, params);

    TURBOSNAIL_ASSERT_SUCCESS(result.is_valid());
    EXPECT_GT(result.stats.triangles_loaded, 0);
}

// Test error handling
TURBOSNAIL_TEST_F(MultiFormatLoaderTest, LoadEmptyFile) {
    std::string empty_file = temp_dir_->create_file("empty.stl", "");

    io::LoadingParameters params;
    auto result = loader_->load_model(empty_file, params);

    TURBOSNAIL_ASSERT_FAILS(result.is_valid());
    EXPECT_FALSE(result.stats.errors.empty());
}

TURBOSNAIL_TEST_F(MultiFormatLoaderTest, LoadInvalidExtension) {
    std::string invalid_file = temp_dir_->create_file("test.invalid", "some content");

    io::LoadingParameters params;
    auto result = loader_->load_model(invalid_file, params);

    TURBOSNAIL_ASSERT_FAILS(result.is_valid());
    EXPECT_FALSE(result.stats.errors.empty());
}

// Test mesh statistics
TURBOSNAIL_TEST_F(MultiFormatLoaderTest, CalculateMeshStatistics) {
    io::LoadingParameters params;
    auto result = loader_->load_model(cube_stl_, params);

    TURBOSNAIL_ASSERT_SUCCESS(result.is_valid());

    // Check that statistics are reasonable
    EXPECT_GT(result.stats.model_size.x, 5.0);  // Should be close to 10mm
    EXPECT_LT(result.stats.model_size.x, 15.0);
    EXPECT_GT(result.stats.model_size.y, 5.0);
    EXPECT_LT(result.stats.model_size.y, 15.0);
    EXPECT_GT(result.stats.model_size.z, 5.0);
    EXPECT_LT(result.stats.model_size.z, 15.0);

    EXPECT_GT(result.stats.bounding_volume, 0.0);
    EXPECT_GT(result.stats.surface_area, 0.0);
}

// Test multiple file loading
TURBOSNAIL_TEST_F(MultiFormatLoaderTest, LoadMultipleFiles) {
    std::vector<std::string> files = {cube_stl_, cube_obj_};
    std::vector<io::ModelLoadingResult> results;

    io::LoadingParameters params;
    for (const auto& file : files) {
        results.push_back(loader_->load_model(file, params));
    }

    EXPECT_EQ(results.size(), 2);

    for (const auto& result : results) {
        TURBOSNAIL_ASSERT_SUCCESS(result.is_valid());
        EXPECT_GT(result.stats.triangles_loaded, 0);
    }
}

// Test performance with large files
TURBOSNAIL_PERFORMANCE_TEST_F(MultiFormatLoaderTest, LoadLargeFilePerformance, 100.0) {
    // Generate a larger STL file
    std::string large_file = temp_dir_->get_path("large_cube.stl");
    generate_cube_stl(large_file, 50.0, testing::test_models::SUBDIVIDED_CUBE);

    io::LoadingParameters params;

    PerformanceTimer timer;
    auto result = loader_->load_model(large_file, params);
    double elapsed = timer.elapsed_ms();

    TURBOSNAIL_ASSERT_PERFORMANCE_LE("LoadLargeFilePerformance", elapsed, 100.0);
    TURBOSNAIL_ASSERT_SUCCESS(result.is_valid());
}

// Test concurrent loading
TURBOSNAIL_CONCURRENCY_TEST_F(MultiFormatLoaderTest, ConcurrentLoading) {
    std::vector<std::future<io::ModelLoadingResult>> futures;

    io::LoadingParameters params;

    // Launch multiple concurrent loading operations
    for (int i = 0; i < 4; ++i) {
        std::string test_file = temp_dir_->get_path("concurrent_test_" + std::to_string(i) + ".stl");
        generate_cube_stl(test_file, 10.0 + i);

        futures.push_back(std::async(std::launch::async, [this, test_file, &params]() {
            return loader_->load_model(test_file, params);
        }));
    }

    // Wait for all operations to complete
    bool all_success = true;
    for (auto& future : futures) {
        auto result = future.get();
        if (!result.is_valid()) {
            all_success = false;
        }
    }

    EXPECT_TRUE(all_success) << "Some concurrent loading operations failed";
}

// Test memory usage
TURBOSNAIL_TEST_F(MultiFormatLoaderTest, MemoryUsageReasonable) {
    // Generate a test file and check memory usage
    std::string test_file = temp_dir_->get_path("memory_test.stl");
    generate_cube_stl(test_file, 20.0);

    io::LoadingParameters params;
    auto result = loader_->load_model(test_file, params);

    TURBOSNAIL_ASSERT_SUCCESS(result.is_valid());

    // Check that memory usage is reasonable (this is a rough estimate)
    // A simple cube should not use excessive memory
    EXPECT_LT(result.stats.triangles_loaded, 1000);
}

// Test file format support
TURBOSNAIL_TEST_F(MultiFormatLoaderTest, SupportedFormats) {
    auto supported_formats = loader_->get_supported_formats();

    EXPECT_FALSE(supported_formats.empty());

    // Check that common formats are supported
    bool has_stl = false;
    bool has_obj = false;

    for (const auto& format : supported_formats) {
        if (format.extension == ".stl" || format.extension == ".STL") {
            has_stl = true;
        }
        if (format.extension == ".obj" || format.extension == ".OBJ") {
            has_obj = true;
        }
    }

    EXPECT_TRUE(has_stl) << "STL format should be supported";
    EXPECT_TRUE(has_obj) << "OBJ format should be supported";
}

// Test file extension case insensitivity
TURBOSNAIL_TEST_F(MultiFormatLoaderTest, CaseInsensitiveExtensions) {
    // Create files with different case extensions
    std::string stl_upper = temp_dir_->get_path("test.STL");
    std::string obj_upper = temp_dir_->get_path("test.OBJ");

    generate_cube_stl(stl_upper, 10.0);
    generate_cube_obj(obj_upper, 10.0);

    io::LoadingParameters params;

    auto stl_result = loader_->load_model(stl_upper, params);
    auto obj_result = loader_->load_model(obj_upper, params);

    TURBOSNAIL_ASSERT_SUCCESS(stl_result.is_valid());
    TURBOSNAIL_ASSERT_SUCCESS(obj_result.is_valid());
}

// Test loading progress callback
TURBOSNAIL_TEST_F(MultiFormatLoaderTest, LoadingProgressCallback) {
    bool callback_called = false;
    double last_progress = 0.0;

    io::LoadingParameters params;
    params.progress_callback = [&](double progress) {
        callback_called = true;
        last_progress = progress;
        EXPECT_GE(progress, 0.0);
        EXPECT_LE(progress, 1.0);
    };

    auto result = loader_->load_model(cube_stl_, params);

    TURBOSNAIL_ASSERT_SUCCESS(result.is_valid());
    EXPECT_TRUE(callback_called);
    EXPECT_EQ(last_progress, 1.0);
}

// Test invalid file paths
TURBOSNAIL_TEST_F(MultiFormatLoaderTest, InvalidFilePaths) {
    std::vector<std::string> invalid_paths = {
        "",
        "   ",
        "/invalid/path/file.stl",
        "C:\\nonexistent\\directory\\file.stl",
        "file_without_extension",
        "file.with.multiple.dots.stl"
    };

    io::LoadingParameters params;

    for (const auto& path : invalid_paths) {
        auto result = loader_->load_model(path, params);
        TURBOSNAIL_ASSERT_FAILS(result.is_valid());
    }
}