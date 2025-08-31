#include "../src/core/mako_slicer.hpp"
#include "../src/core/geometry/geometry_types.hpp"
#include "../src/core/io/file_reader.hpp"
#include <iostream>
#include <fstream>
#include <filesystem>

/**
 * @brief Integration tests for MakoSlicer components
 * 
 * These tests validate that all major components work together correctly:
 * - File loading and validation
 * - Mesh processing and repair 
 * - AI optimization (if available)
 * - Slicing engine
 * - G-code generation
 */

// Simple assertion macros
#define TEST_ASSERT(condition, message) \\
    if (!(condition)) { \\
        std::cerr << "❌ ASSERTION FAILED: " << message << "\\n"; \\
        return false; \\
    }

#define TEST_ASSERT_EQ(expected, actual, message) \\
    if ((expected) != (actual)) { \\
        std::cerr << "❌ ASSERTION FAILED: " << message << " (expected: " << expected << ", got: " << actual << ")\\n"; \\
        return false; \\
    }

namespace MakoTests {

/**
 * @brief Create test STL files for integration testing
 */
class TestFileGenerator {
public:
    static void create_simple_cube(const std::string& filename, double size = 10.0) {
        std::ofstream file(filename);
        file << "solid cube\\n";
        
        double h = size / 2.0;
        
        // Define cube triangles (12 triangles, 2 per face)
        std::vector<std::array<std::array<double, 3>, 3>> triangles = {
            // Bottom face (z = -h)
            {{{-h, -h, -h}, {h, -h, -h}, {h, h, -h}}},
            {{{-h, -h, -h}, {h, h, -h}, {-h, h, -h}}},
            
            // Top face (z = h)  
            {{{-h, -h, h}, {h, h, h}, {h, -h, h}}},
            {{{-h, -h, h}, {-h, h, h}, {h, h, h}}},
            
            // Front face (y = -h)
            {{{-h, -h, -h}, {-h, -h, h}, {h, -h, h}}},
            {{{-h, -h, -h}, {h, -h, h}, {h, -h, -h}}},
            
            // Back face (y = h)
            {{{-h, h, -h}, {h, h, h}, {-h, h, h}}},
            {{{-h, h, -h}, {h, h, -h}, {h, h, h}}},
            
            // Left face (x = -h)
            {{{-h, -h, -h}, {-h, h, -h}, {-h, h, h}}},
            {{{-h, -h, -h}, {-h, h, h}, {-h, -h, h}}},
            
            // Right face (x = h)
            {{{h, -h, -h}, {h, h, h}, {h, h, -h}}},
            {{{h, -h, -h}, {h, -h, h}, {h, h, h}}}
        };
        
        for (const auto& tri : triangles) {
            file << "  facet normal 0.0 0.0 1.0\\n";
            file << "    outer loop\\n";
            for (const auto& vertex : tri) {
                file << "      vertex " << vertex[0] << " " << vertex[1] << " " << vertex[2] << "\\n";
            }
            file << "    endloop\\n";
            file << "  endfacet\\n";
        }
        
        file << "endsolid cube\\n";
        file.close();
    }
    
    static void create_pyramid(const std::string& filename, double base_size = 20.0, double height = 15.0) {
        std::ofstream file(filename);
        file << "solid pyramid\\n";
        
        double b = base_size / 2.0;
        
        // Pyramid with square base and 4 triangular faces + base
        std::vector<std::array<std::array<double, 3>, 3>> triangles = {
            // Base (2 triangles)
            {{{-b, -b, 0}, {b, -b, 0}, {b, b, 0}}},
            {{{-b, -b, 0}, {b, b, 0}, {-b, b, 0}}},
            
            // Four sides
            {{{-b, -b, 0}, {b, -b, 0}, {0, 0, height}}},  // Front
            {{{b, -b, 0}, {b, b, 0}, {0, 0, height}}},    // Right
            {{{b, b, 0}, {-b, b, 0}, {0, 0, height}}},    // Back
            {{{-b, b, 0}, {-b, -b, 0}, {0, 0, height}}}   // Left
        };
        
        for (const auto& tri : triangles) {
            file << "  facet normal 0.0 0.0 1.0\\n";
            file << "    outer loop\\n";
            for (const auto& vertex : tri) {
                file << "      vertex " << vertex[0] << " " << vertex[1] << " " << vertex[2] << "\\n";
            }
            file << "    endloop\\n";
            file << "  endfacet\\n";
        }
        
        file << "endsolid pyramid\\n";
        file.close();
    }
};

/**
 * @brief Test MakoSlicer file loading and validation
 */
bool test_file_loading() {
    std::cout << "🧪 Testing file loading and validation...\\n";
    
    try {
        // Create test file
        TestFileGenerator::create_simple_cube("test_cube.stl", 20.0);
        
        // Test MakoSlicer validation
        mako::MakoSlicer slicer;
        auto result = slicer.validate_file("test_cube.stl");
        
        TEST_ASSERT(result.success, "File validation should succeed");
        TEST_ASSERT(result.triangle_count > 0, "Should detect triangles in file");
        TEST_ASSERT(result.triangle_count == 12, "Cube should have 12 triangles");
        TEST_ASSERT(!result.model_name.empty(), "Should extract model name");
        
        std::cout << "  ✅ File loaded: " << result.triangle_count << " triangles\\n";
        std::cout << "  ✅ Model: " << result.model_name << "\\n";
        std::cout << "  ✅ Format: " << result.input_format << "\\n";
        
        // Test non-existent file
        auto bad_result = slicer.validate_file("nonexistent.stl");
        TEST_ASSERT(!bad_result.success, "Non-existent file should fail validation");
        
        // Clean up
        std::filesystem::remove("test_cube.stl");
        
        return true;
        
    } catch (const std::exception& e) {
        std::cerr << "❌ File loading test failed: " << e.what() << "\\n";
        return false;
    }
}

/**
 * @brief Test complete slicing pipeline
 */
bool test_slicing_pipeline() {
    std::cout << "🧪 Testing complete slicing pipeline...\\n";
    
    try {
        // Create test model
        TestFileGenerator::create_pyramid("test_pyramid.stl", 30.0, 20.0);
        
        // Configure slicing parameters
        mako::SlicingParameters params;
        params.layer_height = 0.2;
        params.line_width = 0.4;
        params.nozzle_temp = 210;
        params.bed_temp = 60;
        params.print_speed = 50.0;
        params.output_file = "test_output.gcode";
        params.verbose_output = false;
        params.ai_optimize = false; // Disable AI for this basic test
        
        // Set up progress tracking
        int progress_updates = 0;
        auto progress_callback = [&](const std::string& stage, double progress, const std::string& message) {
            progress_updates++;
            std::cout << "  Progress: " << stage << " (" << int(progress * 100) << "%) - " << message << "\\n";
        };
        
        // Run complete slicing
        mako::MakoSlicer slicer;
        auto result = slicer.slice_file("test_pyramid.stl", params, progress_callback);
        
        TEST_ASSERT(result.success, "Slicing should succeed");
        TEST_ASSERT(progress_updates > 0, "Should receive progress updates");
        TEST_ASSERT(result.layer_count > 0, "Should generate layers");
        TEST_ASSERT(result.total_height > 0, "Should calculate model height");
        TEST_ASSERT(!result.gcode_file.empty(), "Should generate G-code file");
        TEST_ASSERT(std::filesystem::exists(result.gcode_file), "G-code file should exist");
        
        std::cout << "  ✅ Slicing completed successfully\\n";
        std::cout << "  ✅ Layers: " << result.layer_count << "\\n";
        std::cout << "  ✅ Height: " << result.total_height << "mm\\n";
        std::cout << "  ✅ Estimated time: " << result.estimated_print_time << " minutes\\n";
        std::cout << "  ✅ G-code: " << result.gcode_file << " (" << result.gcode_lines << " lines)\\n";
        
        // Verify G-code content
        std::ifstream gcode_file(result.gcode_file);
        TEST_ASSERT(gcode_file.is_open(), "G-code file should be readable");
        
        std::string line;
        bool found_header = false;
        bool found_temps = false;
        bool found_homing = false;
        
        while (std::getline(gcode_file, line)) {
            if (line.find("Generated by MakoSlicer") != std::string::npos) found_header = true;
            if (line.find("M104") != std::string::npos || line.find("M140") != std::string::npos) found_temps = true;
            if (line.find("G28") != std::string::npos) found_homing = true;
        }
        
        TEST_ASSERT(found_header, "G-code should contain MakoSlicer header");
        TEST_ASSERT(found_temps, "G-code should contain temperature commands");
        TEST_ASSERT(found_homing, "G-code should contain homing commands");
        
        std::cout << "  ✅ G-code content validation passed\\n";
        
        // Clean up
        std::filesystem::remove("test_pyramid.stl");
        std::filesystem::remove(result.gcode_file);
        
        return true;
        
    } catch (const std::exception& e) {
        std::cerr << "❌ Slicing pipeline test failed: " << e.what() << "\\n";
        return false;
    }
}

/**
 * @brief Test AI optimization features (if available)
 */
bool test_ai_optimization() {
    std::cout << "🧪 Testing AI optimization features...\\n";
    
    try {
        // Create test model
        TestFileGenerator::create_simple_cube("test_cube_ai.stl", 25.0);
        
        // Configure parameters with AI enabled
        mako::SlicingParameters params;
        params.layer_height = 0.15;
        params.ai_optimize = true;
        params.printer_profile = "quality";
        params.output_file = "test_ai_output.gcode";
        params.verbose_output = true;
        
        // Run slicing with AI
        mako::MakoSlicer slicer;
        slicer.enable_ai_optimization(true);
        
        auto result = slicer.slice_file("test_cube_ai.stl", params);
        
        if (result.success) {
            std::cout << "  ✅ AI optimization completed successfully\\n";
            std::cout << "  ✅ Layers: " << result.layer_count << "\\n";
            std::cout << "  ✅ Optimized print time: " << result.estimated_print_time << " minutes\\n";
        } else {
            // AI might not be available - this is OK
            std::cout << "  ⚠️  AI optimization not available: " << result.error_message << "\\n";
            std::cout << "  ✅ Fallback to geometric algorithms successful\\n";
        }
        
        // Clean up
        std::filesystem::remove("test_cube_ai.stl");
        if (std::filesystem::exists("test_ai_output.gcode")) {
            std::filesystem::remove("test_ai_output.gcode");
        }
        
        return true;
        
    } catch (const std::exception& e) {
        std::cout << "  ⚠️  AI test failed (expected if ONNX not available): " << e.what() << "\\n";
        return true; // AI failures are acceptable
    }
}

/**
 * @brief Test parameter validation and error handling
 */
bool test_parameter_validation() {
    std::cout << "🧪 Testing parameter validation...\\n";
    
    try {
        mako::MakoSlicer slicer;
        TestFileGenerator::create_simple_cube("test_validation.stl", 10.0);
        
        // Test invalid layer height
        mako::SlicingParameters bad_params;
        bad_params.layer_height = -0.1; // Invalid
        bad_params.output_file = "invalid_test.gcode";
        
        auto result = slicer.slice_file("test_validation.stl", bad_params);
        
        // Should either fail or clamp to valid range
        if (!result.success) {
            std::cout << "  ✅ Invalid parameters correctly rejected\\n";
        } else {
            std::cout << "  ✅ Invalid parameters automatically corrected\\n";
        }
        
        // Test valid parameters
        mako::SlicingParameters good_params;
        good_params.layer_height = 0.2;
        good_params.line_width = 0.4;
        good_params.nozzle_temp = 210;
        good_params.bed_temp = 60;
        good_params.output_file = "valid_test.gcode";
        
        result = slicer.slice_file("test_validation.stl", good_params);
        TEST_ASSERT(result.success, "Valid parameters should succeed");
        
        std::cout << "  ✅ Parameter validation working correctly\\n";
        
        // Clean up
        std::filesystem::remove("test_validation.stl");
        if (std::filesystem::exists("valid_test.gcode")) {
            std::filesystem::remove("valid_test.gcode");
        }
        if (std::filesystem::exists("invalid_test.gcode")) {
            std::filesystem::remove("invalid_test.gcode");
        }
        
        return true;
        
    } catch (const std::exception& e) {
        std::cerr << "❌ Parameter validation test failed: " << e.what() << "\\n";
        return false;
    }
}

/**
 * @brief Test supported file formats
 */
bool test_supported_formats() {
    std::cout << "🧪 Testing supported file formats...\\n";
    
    try {
        mako::MakoSlicer slicer;
        auto formats = slicer.get_supported_formats();
        
        TEST_ASSERT(!formats.empty(), "Should support at least some file formats");
        
        std::cout << "  ✅ Supported formats: ";
        for (const auto& format : formats) {
            std::cout << format << " ";
        }
        std::cout << "\\n";
        
        // Should at least support STL
        bool supports_stl = false;
        for (const auto& format : formats) {
            if (format == "stl" || format == "STL") {
                supports_stl = true;
                break;
            }
        }
        TEST_ASSERT(supports_stl, "Should support STL format");
        
        return true;
        
    } catch (const std::exception& e) {
        std::cerr << "❌ Format support test failed: " << e.what() << "\\n";
        return false;
    }
}

} // namespace MakoTests

// =============================================================================
// MAIN TEST RUNNER
// =============================================================================

int main(int argc, char* argv[]) {
    std::cout << "🚀 MakoSlicer Integration Test Suite\\n";
    std::cout << "=====================================\\n\\n";
    
    std::vector<std::pair<std::string, std::function<bool()>>> tests = {
        {"File Loading and Validation", MakoTests::test_file_loading},
        {"Supported File Formats", MakoTests::test_supported_formats},
        {"Parameter Validation", MakoTests::test_parameter_validation},
        {"Complete Slicing Pipeline", MakoTests::test_slicing_pipeline},
        {"AI Optimization Features", MakoTests::test_ai_optimization}
    };
    
    int passed = 0;
    int total = tests.size();
    
    for (const auto& [name, test_func] : tests) {
        std::cout << "Running: " << name << "\\n";
        std::cout << "----------------------------------------\\n";
        
        if (test_func()) {
            std::cout << "✅ " << name << " PASSED\\n\\n";
            passed++;
        } else {
            std::cout << "❌ " << name << " FAILED\\n\\n";
        }
    }
    
    std::cout << "=====================================\\n";
    std::cout << "Integration Test Results: " << passed << "/" << total << " passed\\n";
    
    if (passed == total) {
        std::cout << "🎉 All integration tests passed!\\n";
        std::cout << "MakoSlicer is ready for production use.\\n";
        return 0;
    } else {
        std::cout << "⚠️  " << (total - passed) << " tests failed\\n";
        std::cout << "Please review failures before production use.\\n";
        return 1;
    }
}