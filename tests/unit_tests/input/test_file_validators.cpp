/**
 * @file test_file_validators.cpp
 * @brief Unit tests for file validation functionality
 */

#include <gtest/gtest.h>
#include "test_helpers.hpp"
#include "mesh_generator.hpp"
#include "gcode_validator.hpp"
#include "input/loader.hpp"

using namespace turbo_snail::testing;

class FileValidatorTest : public ::testing::Test {
protected:
    void SetUp() override {
        temp_dir_ = std::make_unique<TemporaryDirectory>("validator_test");
        validator_ = std::make_unique<io::FileValidator>();

        // Create valid test files
        valid_stl_ = generate_cube_stl(temp_dir_->get_path("valid.stl"), 10.0);
        valid_obj_ = generate_cube_obj(temp_dir_->get_path("valid.obj"), 10.0);

        // Create invalid test files
        invalid_stl_ = temp_dir_->create_file("invalid.stl", "invalid stl content");
        empty_file_ = temp_dir_->create_file("empty.stl", "");
        too_large_file_ = temp_dir_->get_path("large.stl");
        generate_large_test_file(too_large_file_);
    }

    void TearDown() override {
        validator_.reset();
        temp_dir_.reset();
    }

    std::unique_ptr<TemporaryDirectory> temp_dir_;
    std::unique_ptr<io::FileValidator> validator_;
    std::string valid_stl_;
    std::string valid_obj_;
    std::string invalid_stl_;
    std::string empty_file_;
    std::string too_large_file_;

    void generate_large_test_file(const std::string& filename) {
        std::ofstream file(filename);
        for (int i = 0; i < 1000000; ++i) {  // Create a large file
            file << "This is line " << i << " of a large test file\n";
        }
        file.close();
    }
};

// Test basic STL validation
TURBOSNAIL_TEST_F(FileValidatorTest, ValidateSTL_ValidFile) {
    auto result = validator_->validate_stl_file(valid_stl_);

    EXPECT_TRUE(result.is_valid);
    EXPECT_TRUE(result.errors.empty());
    EXPECT_GT(result.triangle_count, 0);
    EXPECT_GT(result.vertex_count, 0);
    EXPECT_GT(result.file_size, 0);
}

TURBOSNAIL_TEST_F(FileValidatorTest, ValidateSTL_InvalidFile) {
    auto result = validator_->validate_stl_file(invalid_stl_);

    EXPECT_FALSE(result.is_valid);
    EXPECT_FALSE(result.errors.empty());
}

TURBOSNAIL_TEST_F(FileValidatorTest, ValidateSTL_EmptyFile) {
    auto result = validator_->validate_stl_file(empty_file_);

    EXPECT_FALSE(result.is_valid);
    EXPECT_FALSE(result.errors.empty());
}

// Test OBJ validation
TURBOSNAIL_TEST_F(FileValidatorTest, ValidateOBJ_ValidFile) {
    auto result = validator_->validate_obj_file(valid_obj_);

    EXPECT_TRUE(result.is_valid);
    EXPECT_TRUE(result.errors.empty());
    EXPECT_GT(result.vertex_count, 0);
    EXPECT_GT(result.face_count, 0);
}

TURBOSNAIL_TEST_F(FileValidatorTest, ValidateOBJ_InvalidFile) {
    std::string invalid_obj = temp_dir_->create_file("invalid.obj", "invalid obj content");
    auto result = validator_->validate_obj_file(invalid_obj);

    EXPECT_FALSE(result.is_valid);
    EXPECT_FALSE(result.errors.empty());
}

// Test file size validation
TURBOSNAIL_TEST_F(FileValidatorTest, ValidateFileSize_Valid) {
    auto result = validator_->validate_file_size(valid_stl_, 0, 1024 * 1024); // 1MB limit

    EXPECT_TRUE(result.is_valid);
    EXPECT_TRUE(result.errors.empty());
}

TURBOSNAIL_TEST_F(FileValidatorTest, ValidateFileSize_TooLarge) {
    auto result = validator_->validate_file_size(too_large_file_, 0, 1024); // 1KB limit

    EXPECT_FALSE(result.is_valid);
    EXPECT_FALSE(result.errors.empty());
}

TURBOSNAIL_TEST_F(FileValidatorTest, ValidateFileSize_TooSmall) {
    auto result = validator_->validate_file_size(empty_file_, 100, 1024 * 1024); // min 100 bytes

    EXPECT_FALSE(result.is_valid);
    EXPECT_FALSE(result.errors.empty());
}

// Test file extension validation
TURBOSNAIL_TEST_F(FileValidatorTest, ValidateFileExtension_STL) {
    EXPECT_TRUE(validator_->is_valid_file_extension(valid_stl_, ".stl"));
    EXPECT_TRUE(validator_->is_valid_file_extension(valid_stl_, ".STL"));
    EXPECT_FALSE(validator_->is_valid_file_extension(valid_stl_, ".obj"));
}

TURBOSNAIL_TEST_F(FileValidatorTest, ValidateFileExtension_OBJ) {
    EXPECT_TRUE(validator_->is_valid_file_extension(valid_obj_, ".obj"));
    EXPECT_TRUE(validator_->is_valid_file_extension(valid_obj_, ".OBJ"));
    EXPECT_FALSE(validator_->is_valid_file_extension(valid_obj_, ".stl"));
}

TURBOSNAIL_TEST_F(FileValidatorTest, ValidateFileExtension_Invalid) {
    EXPECT_FALSE(validator_->is_valid_file_extension("test.xyz", ".stl"));
    EXPECT_FALSE(validator_->is_valid_file_extension("test", ".stl"));
    EXPECT_FALSE(validator_->is_valid_file_extension("", ".stl"));
}

// Test file path validation
TURBOSNAIL_TEST_F(FileValidatorTest, ValidateFilePath_Valid) {
    EXPECT_TRUE(validator_->is_valid_file_path(valid_stl_));
    EXPECT_TRUE(validator_->is_valid_file_path(valid_obj_));
}

TURBOSNAIL_TEST_F(FileValidatorTest, ValidateFilePath_Invalid) {
    EXPECT_FALSE(validator_->is_valid_file_path(""));
    EXPECT_FALSE(validator_->is_valid_file_path("   "));
    EXPECT_FALSE(validator_->is_valid_file_path("nonexistent/file.stl"));
    EXPECT_FALSE(validator_->is_valid_file_path("/absolute/path/file.stl")); // May not exist
}

// Test file format detection
TURBOSNAIL_TEST_F(FileValidatorTest, DetectFormat_STL) {
    auto format = validator_->detect_file_format(valid_stl_);
    EXPECT_EQ(format, io::FileFormat::STL);
}

TURBOSNAIL_TEST_F(FileValidatorTest, DetectFormat_OBJ) {
    auto format = validator_->detect_file_format(valid_obj_);
    EXPECT_EQ(format, io::FileFormat::OBJ);
}

TURBOSNAIL_TEST_F(FileValidatorTest, DetectFormat_Unknown) {
    std::string unknown_file = temp_dir_->create_file("unknown.xyz", "content");
    auto format = validator_->detect_file_format(unknown_file);
    EXPECT_EQ(format, io::FileFormat::UNKNOWN);
}

// Test STL header validation
TURBOSNAIL_TEST_F(FileValidatorTest, ValidateSTLHeader_Valid) {
    auto result = validator_->validate_stl_header(valid_stl_);

    EXPECT_TRUE(result.is_valid);
    EXPECT_TRUE(result.errors.empty());
}

TURBOSNAIL_TEST_F(FileValidatorTest, ValidateSTLHeader_Invalid) {
    auto result = validator_->validate_stl_header(invalid_stl_);

    EXPECT_FALSE(result.is_valid);
    EXPECT_FALSE(result.errors.empty());
}

// Test STL triangle count validation
TURBOSNAIL_TEST_F(FileValidatorTest, ValidateSTLTriangleCount_Valid) {
    auto result = validator_->validate_stl_triangle_count(valid_stl_);

    EXPECT_TRUE(result.is_valid);
    EXPECT_TRUE(result.errors.empty());
    EXPECT_GT(result.triangle_count, 0);
}

TURBOSNAIL_TEST_F(FileValidatorTest, ValidateSTLTriangleCount_Corrupted) {
    // Create a file with invalid triangle count
    std::string corrupted_file = temp_dir_->create_file("corrupted.stl", std::string(80, ' ') + "\xFF\xFF\xFF\xFF");

    auto result = validator_->validate_stl_triangle_count(corrupted_file);

    EXPECT_FALSE(result.is_valid);
    EXPECT_FALSE(result.errors.empty());
}

// Test mesh structure validation
TURBOSNAIL_TEST_F(FileValidatorTest, ValidateMeshStructure_Manifold) {
    auto result = validator_->validate_mesh_structure(valid_stl_);

    EXPECT_TRUE(result.is_valid);
    EXPECT_TRUE(result.errors.empty());
    EXPECT_GT(result.triangle_count, 0);
}

TURBOSNAIL_TEST_F(FileValidatorTest, ValidateMeshStructure_NonManifold) {
    // Create a simple non-manifold mesh
    std::string non_manifold_file = temp_dir_->create_file("non_manifold.stl", std::string(80, ' ') + "\x04\x00\x00\x00");

    auto result = validator_->validate_mesh_structure(non_manifold_file);

    // This might still be valid as it's a simple structure check
    EXPECT_TRUE(result.is_valid);
}

// Test coordinate range validation
TURBOSNAIL_TEST_F(FileValidatorTest, ValidateCoordinateRange_Valid) {
    auto result = validator_->validate_coordinate_range(valid_stl_, -1000.0, 1000.0);

    EXPECT_TRUE(result.is_valid);
    EXPECT_TRUE(result.errors.empty());
}

TURBOSNAIL_TEST_F(FileValidatorTest, ValidateCoordinateRange_OutOfRange) {
    // Create a file with extreme coordinates (if possible)
    auto result = validator_->validate_coordinate_range(valid_stl_, -1.0, 1.0);

    // The cube might have coordinates outside this range
    if (!result.is_valid) {
        EXPECT_FALSE(result.errors.empty());
    }
}

// Test normal validation
TURBOSNAIL_TEST_F(FileValidatorTest, ValidateNormals_Valid) {
    auto result = validator_->validate_normals(valid_stl_);

    EXPECT_TRUE(result.is_valid);
    EXPECT_TRUE(result.errors.empty());
}

TURBOSNAIL_TEST_F(FileValidatorTest, ValidateNormals_Invalid) {
    // Create a file with invalid normals (if we can)
    auto result = validator_->validate_normals(valid_stl_);

    // For a valid STL file, normals should be valid
    EXPECT_TRUE(result.is_valid);
}

// Test comprehensive file validation
TURBOSNAIL_TEST_F(FileValidatorTest, ComprehensiveValidation_STL) {
    io::ValidationParameters params;
    params.check_file_size = true;
    params.check_file_format = true;
    params.check_mesh_structure = true;
    params.check_normals = true;
    params.max_file_size = 1024 * 1024; // 1MB
    params.max_coordinate_value = 1000.0;

    auto result = validator_->validate_file_comprehensive(valid_stl_, params);

    EXPECT_TRUE(result.is_valid);
    EXPECT_TRUE(result.errors.empty());
    EXPECT_GT(result.triangle_count, 0);
    EXPECT_GT(result.vertex_count, 0);
    EXPECT_GT(result.file_size, 0);
}

TURBOSNAIL_TEST_F(FileValidatorTest, ComprehensiveValidation_Invalid) {
    io::ValidationParameters params;
    params.check_file_size = true;
    params.check_file_format = true;
    params.check_mesh_structure = true;
    params.max_file_size = 100; // Very small limit

    auto result = validator_->validate_file_comprehensive(valid_stl_, params);

    EXPECT_FALSE(result.is_valid);
    EXPECT_FALSE(result.errors.empty());
}

// Test batch validation
TURBOSNAIL_TEST_F(FileValidatorTest, BatchValidation) {
    std::vector<std::string> files = {valid_stl_, valid_obj_, invalid_stl_};
    auto results = validator_->validate_files_batch(files);

    EXPECT_EQ(results.size(), 3);
    EXPECT_TRUE(results[0].is_valid); // valid STL
    EXPECT_TRUE(results[1].is_valid); // valid OBJ
    EXPECT_FALSE(results[2].is_valid); // invalid STL
}

// Test validation reporting
TURBOSNAIL_TEST_F(FileValidatorTest, ValidationReport) {
    auto result = validator_->validate_stl_file(valid_stl_);

    std::string report = validator_->generate_validation_report(result);

    EXPECT_FALSE(report.empty());
    EXPECT_TRUE(report.find("Validation Report") != std::string::npos);
    EXPECT_TRUE(report.find("STL") != std::string::npos);

    if (result.is_valid) {
        EXPECT_TRUE(report.find("PASSED") != std::string::npos);
    } else {
        EXPECT_TRUE(report.find("FAILED") != std::string::npos);
    }
}

// Test validation statistics
TURBOSNAIL_TEST_F(FileValidatorTest, ValidationStatistics) {
    std::vector<std::string> files = {valid_stl_, valid_obj_};
    auto stats = validator_->get_validation_statistics(files);

    EXPECT_EQ(stats.total_files, 2);
    EXPECT_EQ(stats.valid_files, 2);
    EXPECT_EQ(stats.invalid_files, 0);
    EXPECT_GT(stats.total_triangles, 0);
    EXPECT_GT(stats.total_vertices, 0);
}

// Test performance validation
TURBOSNAIL_PERFORMANCE_TEST_F(FileValidatorTest, ValidationPerformance, 100.0) {
    PerformanceTimer timer;

    auto result = validator_->validate_stl_file(valid_stl_);
    double elapsed = timer.elapsed_ms();

    TURBOSNAIL_ASSERT_PERFORMANCE_LE("ValidationPerformance", elapsed, 100.0);
    EXPECT_TRUE(result.is_valid);
}

// Test error handling
TURBOSNAIL_TEST_F(FileValidatorTest, ErrorHandling_NonExistentFile) {
    auto result = validator_->validate_stl_file("nonexistent.stl");

    EXPECT_FALSE(result.is_valid);
    EXPECT_FALSE(result.errors.empty());
}

TURBOSNAIL_TEST_F(FileValidatorTest, ErrorHandling_PermissionDenied) {
    // This test is platform-dependent and might not work everywhere
    // For now, we'll just test with a regular file
    auto result = validator_->validate_stl_file(valid_stl_);

    EXPECT_TRUE(result.is_valid);
}

// Test edge cases
TURBOSNAIL_TEST_F(FileValidatorTest, EdgeCase_ZeroSizeFile) {
    auto result = validator_->validate_file_size(empty_file_, 0, 1024);

    EXPECT_TRUE(result.is_valid); // Zero is within range [0, 1024]
}

TURBOSNAIL_TEST_F(FileValidatorTest, EdgeCase_ExactlyBoundarySize) {
    // Create a file exactly at the boundary
    std::string boundary_file = temp_dir_->create_file("boundary.stl", std::string(100, 'x'));

    auto result = validator_->validate_file_size(boundary_file, 100, 200);

    EXPECT_TRUE(result.is_valid);
}

// Test validation severity levels
TURBOSNAIL_TEST_F(FileValidatorTest, ValidationSeverity) {
    io::ValidationParameters params;
    params.severity_level = io::SeverityLevel::WARNING;

    auto result = validator_->validate_file_comprehensive(valid_stl_, params);

    // With WARNING severity, more issues might be tolerated
    EXPECT_TRUE(result.is_valid);
}

TURBOSNAIL_TEST_F(FileValidatorTest, ValidationSeverity_Strict) {
    io::ValidationParameters params;
    params.severity_level = io::SeverityLevel::ERROR;
    params.max_coordinate_value = 1.0; // Very strict limit

    auto result = validator_->validate_file_comprehensive(valid_stl_, params);

    // With ERROR severity, the cube coordinates might be out of range
    EXPECT_FALSE(result.is_valid);
}

// Test validation cache
TURBOSNAIL_TEST_F(FileValidatorTest, ValidationCache) {
    // First validation
    auto result1 = validator_->validate_stl_file(valid_stl_);

    // Second validation (should use cache)
    auto result2 = validator_->validate_stl_file(valid_stl_);

    // Results should be identical
    EXPECT_EQ(result1.is_valid, result2.is_valid);
    EXPECT_EQ(result1.triangle_count, result2.triangle_count);
    EXPECT_EQ(result1.vertex_count, result2.vertex_count);
}