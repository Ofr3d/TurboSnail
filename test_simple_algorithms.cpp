/**
 * @file test_simple_algorithms.cpp
 * @brief Simplified test for basic algorithm functionality
 */

#include "src/io/multi_format_loader.hpp"
#include "src/core/geometry/mesh_plane_intersection.hpp"
#include "src/core/infill/advanced_infill_patterns.hpp"

#include <iostream>
#include <fstream>
#include <chrono>

void print_header(const std::string& title) {
    std::cout << "\n" << std::string(50, '=') << "\n";
    std::cout << "🚀 " << title << "\n";
    std::cout << std::string(50, '=') << "\n";
}

void print_success(const std::string& message) {
    std::cout << "✅ " << message << std::endl;
}

void print_error(const std::string& message) {
    std::cout << "❌ " << message << std::endl;
}

void print_info(const std::string& message) {
    std::cout << "ℹ️  " << message << std::endl;
}

bool test_file_loading(const std::string& stl_file) {
    print_header("Testing File Loading");
    
    try {
        mako::io::MultiFormatLoader loader;
        auto result = loader.load_model(stl_file);
        
        if (!result.is_valid()) {
            print_error("Failed to load STL file");
            for (const auto& error : result.stats.errors) {
                std::cout << "  Error: " << error << std::endl;
            }
            return false;
        }
        
        print_success("STL file loaded successfully");
        print_info("  Triangles: " + std::to_string(result.stats.triangles_loaded));
        print_info("  File size: " + std::to_string(result.stats.file_size_mb) + " MB");
        
        return true;
        
    } catch (const std::exception& e) {
        print_error("Exception: " + std::string(e.what()));
        return false;
    }
}

bool test_infill_patterns() {
    print_header("Testing Infill Patterns");
    
    try {
        mako::infill::AdvancedInfillGenerator generator;
        
        // Create simple test square
        mako::geometry::Polygon test_region = {
            {0, 0}, {10, 0}, {10, 10}, {0, 10}
        };
        
        mako::infill::InfillParameters params;
        params.pattern = mako::infill::InfillPattern::GRID;
        params.density = 0.2;
        params.line_width = 0.4;
        
        auto result = generator.generate_infill(test_region, params);
        
        if (result.generation_successful) {
            print_success("Grid infill generated successfully");
            print_info("  Segments: " + std::to_string(result.segments_generated));
            print_info("  Total length: " + std::to_string(result.total_length) + " mm");
            return true;
        } else {
            print_error("Infill generation failed: " + result.error_message);
            return false;
        }
        
    } catch (const std::exception& e) {
        print_error("Exception: " + std::string(e.what()));
        return false;
    }
}

bool test_mesh_intersection(const mako::geometry::Mesh& mesh) {
    print_header("Testing Mesh Intersection");
    
    try {
        mako::geometry::MeshPlaneIntersector intersector;
        
        // Test at z = 5mm
        auto result = intersector.intersect_mesh(mesh, 5.0);
        
        print_success("Mesh intersection completed");
        print_info("  Triangles processed: " + std::to_string(result.triangles_processed));
        print_info("  Intersections found: " + std::to_string(result.intersections_found));
        print_info("  Processing time: " + std::to_string(result.total_processing_time) + " seconds");
        
        return result.intersections_found > 0;
        
    } catch (const std::exception& e) {
        print_error("Exception: " + std::string(e.what()));
        return false;
    }
}

int main(int argc, char* argv[]) {
    std::cout << "🚀 MakoSlicer Simple Algorithm Test\n";
    std::cout << "===================================\n";
    
    std::string stl_file = "tests/trophy-blank.stl";
    if (argc > 1) {
        stl_file = argv[1];
    }
    
    print_info("Testing with file: " + stl_file);
    
    int tests_passed = 0;
    int total_tests = 0;
    
    // Test 1: File loading
    total_tests++;
    if (test_file_loading(stl_file)) {
        tests_passed++;
        
        // Load mesh for further tests
        mako::io::MultiFormatLoader loader;
        auto loaded_model = loader.load_model(stl_file);
        
        if (loaded_model.is_valid()) {
            // Test 2: Mesh intersection
            total_tests++;
            if (test_mesh_intersection(loaded_model.mesh)) tests_passed++;
        }
    }
    
    // Test 3: Infill patterns
    total_tests++;
    if (test_infill_patterns()) tests_passed++;
    
    // Print results
    print_header("Test Results");
    std::cout << "Tests passed: " << tests_passed << "/" << total_tests << std::endl;
    
    if (tests_passed == total_tests) {
        std::cout << "\n🎉 All tests passed!\n" << std::endl;
        return 0;
    } else {
        std::cout << "\n❌ Some tests failed.\n" << std::endl;
        return 1;
    }
}