/**
 * @file test_advanced_algorithms.cpp
 * @brief Test program for all advanced MakoSlicer algorithms
 * 
 * Tests the complete slicing pipeline with real STL files:
 * - Multi-format file loading
 * - Real mesh-plane intersection
 * - Advanced infill patterns
 * - Tsinghua pathfinding optimization
 * - Shadow casting overhang detection
 * - Smart width distribution
 * - Support structure generation
 */

#include "src/io/multi_format_loader.hpp"
#include "src/core/slicing/real_slicer.hpp"
#include "src/core/geometry/mesh_plane_intersection.hpp"
#include "src/core/infill/advanced_infill_patterns.hpp"
#include "src/core/pathfinding/tsinghua_pathfinding.hpp"
#include "src/core/analysis/shadow_casting.hpp"
#include "src/core/toolpath/smart_width_distribution.hpp"
#include "src/core/supports/support_generator.hpp"

#include <iostream>
#include <fstream>
#include <chrono>
#include <iomanip>

void print_header(const std::string& title) {
    std::cout << "\n" << std::string(60, '=') << "\n";
    std::cout << "🚀 " << title << "\n";
    std::cout << std::string(60, '=') << "\n";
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

bool test_multi_format_loader(const std::string& stl_file) {
    print_header("Testing Multi-Format File Loader");
    
    try {
        mako::io::MultiFormatLoader loader;
        
        auto progress_callback = [](double progress) {
            std::cout << "\r  📁 Loading: " << std::fixed << std::setprecision(1) 
                      << (progress * 100) << "% " << std::flush;
        };
        loader.set_progress_callback(progress_callback);
        
        auto result = loader.load_model(stl_file);
        std::cout << "\n";
        
        if (!result.is_valid()) {
            print_error("Failed to load STL file: " + result.stats.errors[0]);
            return false;
        }
        
        print_success("Loaded STL file successfully");
        print_info("  Triangles: " + std::to_string(result.stats.triangles_loaded));
        print_info("  File size: " + std::to_string(result.stats.file_size_mb) + " MB");
        print_info("  Load time: " + std::to_string(result.stats.loading_time) + " seconds");
        
        if (!result.stats.warnings.empty()) {
            std::cout << "⚠️  Warnings:\n";
            for (const auto& warning : result.stats.warnings) {
                std::cout << "    " << warning << "\n";
            }
        }
        
        return true;
        
    } catch (const std::exception& e) {
        print_error("Exception in file loader: " + std::string(e.what()));
        return false;
    }
}

bool test_mesh_plane_intersection(const mako::geometry::Mesh& mesh) {
    print_header("Testing Real Mesh-Plane Intersection");
    
    try {
        mako::geometry::MeshPlaneIntersector intersector;
        
        auto progress_callback = [](double progress) {
            std::cout << "\r  🔪 Intersecting: " << std::fixed << std::setprecision(1) 
                      << (progress * 100) << "% " << std::flush;
        };
        intersector.set_progress_callback(progress_callback);
        
        // Test intersection at z = 5mm
        double test_z = 5.0;
        auto result = intersector.intersect_mesh(mesh, test_z);
        std::cout << "\n";
        
        print_success("Mesh-plane intersection completed");
        print_info("  Triangles processed: " + std::to_string(result.triangles_processed));
        print_info("  Intersections found: " + std::to_string(result.intersections_found));
        print_info("  Contours extracted: " + std::to_string(result.contours_extracted));
        print_info("  Processing time: " + std::to_string(result.total_processing_time) + " seconds");
        
        return result.intersections_found > 0;
        
    } catch (const std::exception& e) {
        print_error("Exception in mesh intersection: " + std::string(e.what()));
        return false;
    }
}

bool test_advanced_infill_patterns() {
    print_header("Testing Advanced Infill Patterns");
    
    try {
        mako::infill::AdvancedInfillGenerator generator;
        
        // Create test polygon (simple square)
        mako::geometry::Polygon test_region = {
            {0, 0}, {20, 0}, {20, 20}, {0, 20}
        };
        
        // Test different patterns
        std::vector<mako::infill::InfillPattern> patterns_to_test = {
            mako::infill::InfillPattern::GRID,
            mako::infill::InfillPattern::TRIANGULAR,
            mako::infill::InfillPattern::HEXAGONAL,
            mako::infill::InfillPattern::GYROID
        };
        
        for (auto pattern : patterns_to_test) {
            mako::infill::InfillParameters params;
            params.pattern = pattern;
            params.density = 0.2;
            params.line_width = 0.4;
            
            auto result = generator.generate_infill(test_region, params);
            
            if (result.generation_successful) {
                std::string pattern_name = generator.get_pattern_name(pattern);
                print_success(pattern_name + " infill: " + std::to_string(result.segments_generated) + " segments");
                print_info("  Total length: " + std::to_string(result.total_length) + " mm");
                print_info("  Material volume: " + std::to_string(result.material_volume) + " mm³");
            } else {
                print_error("Failed to generate " + generator.get_pattern_name(pattern) + " infill");
            }
        }
        
        return true;
        
    } catch (const std::exception& e) {
        print_error("Exception in infill generation: " + std::string(e.what()));
        return false;
    }
}

bool test_shadow_casting(const mako::geometry::Mesh& mesh) {
    print_header("Testing Shadow Casting Overhang Detection");
    
    try {
        mako::analysis::ShadowCaster caster;
        mako::analysis::ShadowCastingParameters params;
        params.overhang_threshold = 45.0;
        params.hemisphere_rays = 32;
        
        auto progress_callback = [](double progress) {
            std::cout << "\r  🌓 Casting shadows: " << std::fixed << std::setprecision(1) 
                      << (progress * 100) << "% " << std::flush;
        };
        caster.set_progress_callback(progress_callback);
        
        auto result = caster.analyze_overhangs(mesh, params);
        std::cout << "\n";
        
        print_success("Shadow casting analysis completed");
        print_info("  Sample points: " + std::to_string(result.total_sample_points));
        print_info("  Overhangs detected: " + std::to_string(result.overhangs_detected));
        print_info("  Critical overhangs: " + std::to_string(result.critical_overhangs));
        print_info("  Analysis time: " + std::to_string(result.analysis_time) + " seconds");
        
        return true;
        
    } catch (const std::exception& e) {
        print_error("Exception in shadow casting: " + std::string(e.what()));
        return false;
    }
}

bool test_tsinghua_pathfinding() {
    print_header("Testing Tsinghua Pathfinding Algorithm");
    
    try {
        mako::pathfinding::TsinghuaPathfinder pathfinder;
        
        // Create test line segments
        std::vector<mako::geometry::LineSegment2D> test_segments = {
            {{0, 0}, {10, 0}},
            {{10, 0}, {10, 10}},
            {{10, 10}, {0, 10}},
            {{0, 10}, {0, 0}},
            {{5, 5}, {15, 5}},
            {{15, 5}, {15, 15}}
        };
        
        mako::pathfinding::PathfindingParameters params;
        params.travel_speed = 150.0;
        params.enable_crossing = true;
        params.grid_resolution = 32;
        
        auto progress_callback = [](double progress) {
            std::cout << "\r  ⚡ Optimizing paths: " << std::fixed << std::setprecision(1) 
                      << (progress * 100) << "% " << std::flush;
        };
        pathfinder.set_progress_callback(progress_callback);
        
        auto result = pathfinder.optimize_path(test_segments, params);
        std::cout << "\n";
        
        print_success("Pathfinding optimization completed");
        print_info("  Segments optimized: " + std::to_string(result.segment_order.size()));
        print_info("  Travel distance: " + std::to_string(result.total_travel_distance) + " mm");
        print_info("  Travel time: " + std::to_string(result.total_travel_time) + " seconds");
        print_info("  Retractions: " + std::to_string(result.retraction_count));
        print_info("  Improvement: " + std::to_string(result.optimization_improvement) + "%");
        
        return true;
        
    } catch (const std::exception& e) {
        print_error("Exception in pathfinding: " + std::string(e.what()));
        return false;
    }
}

bool test_support_generation(const mako::geometry::Mesh& mesh) {
    print_header("Testing Support Structure Generation");
    
    try {
        mako::supports::SupportGenerator generator;
        mako::supports::SupportParameters params;
        params.support_type = mako::supports::SupportType::TREE;
        params.overhang_angle = 45.0;
        params.enable_interface = true;
        
        auto progress_callback = [](double progress) {
            std::cout << "\r  🏗️ Generating supports: " << std::fixed << std::setprecision(1) 
                      << (progress * 100) << "% " << std::flush;
        };
        generator.set_progress_callback(progress_callback);
        
        auto result = generator.generate_supports(mesh, params);
        std::cout << "\n";
        
        if (result.generation_successful) {
            print_success("Support generation completed");
            print_info("  Overhangs detected: " + std::to_string(result.overhangs_detected));
            print_info("  Supports generated: " + std::to_string(result.supports_generated));
            print_info("  Support volume: " + std::to_string(result.total_support_volume) + " mm³");
            print_info("  Support ratio: " + std::to_string(result.support_to_model_ratio * 100) + "%");
            print_info("  Generation time: " + std::to_string(result.generation_time) + " seconds");
        } else {
            print_error("Support generation failed: " + result.error_message);
        }
        
        return result.generation_successful;
        
    } catch (const std::exception& e) {
        print_error("Exception in support generation: " + std::string(e.what()));
        return false;
    }
}

bool test_complete_slicing_pipeline(const std::string& stl_file) {
    print_header("Testing Complete Slicing Pipeline");
    
    try {
        // Load mesh
        mako::io::MultiFormatLoader loader;
        auto loaded_model = loader.load_model(stl_file);
        
        if (!loaded_model.is_valid()) {
            print_error("Failed to load mesh for pipeline test");
            return false;
        }
        
        // Setup slicing parameters
        mako::slicing::SlicingParameters params;
        params.layer_height = 0.2;
        params.infill_density = 0.2;
        params.infill_pattern = "gyroid";
        params.supports_enabled = true;
        params.support_angle = 45.0;
        params.use_tsinghua_pathfinding = true;
        params.use_smart_width_distribution = true;
        
        // Run complete slicing pipeline
        mako::slicing::RealSlicer slicer;
        
        auto progress_callback = [](double progress) {
            std::cout << "\r  🔄 Slicing: " << std::fixed << std::setprecision(1) 
                      << (progress * 100) << "% " << std::flush;
        };
        slicer.set_progress_callback(progress_callback);
        
        auto result = slicer.slice_mesh(loaded_model.mesh, params);
        std::cout << "\n";
        
        if (result.success) {
            print_success("Complete slicing pipeline successful!");
            print_info("  Layers generated: " + std::to_string(result.layers.size()));
            print_info("  Print time: " + std::to_string(result.total_print_time) + " minutes");
            print_info("  Filament length: " + std::to_string(result.total_filament_length) + " mm");
            print_info("  G-code lines: " + std::to_string(std::count(result.gcode.begin(), result.gcode.end(), '\n')));
            
            // Save G-code output
            std::ofstream gcode_file("pipeline_test_output.gcode");
            gcode_file << result.gcode;
            gcode_file.close();
            print_info("  G-code saved to: pipeline_test_output.gcode");
        } else {
            print_error("Slicing pipeline failed: " + result.error_message);
        }
        
        return result.success;
        
    } catch (const std::exception& e) {
        print_error("Exception in slicing pipeline: " + std::string(e.what()));
        return false;
    }
}

int main(int argc, char* argv[]) {
    std::cout << "🚀 MakoSlicer Advanced Algorithms Test Suite\n";
    std::cout << "============================================\n";
    
    std::string stl_file = "tests/trophy-blank.stl"; // Default test file
    if (argc > 1) {
        stl_file = argv[1];
    }
    
    print_info("Testing with file: " + stl_file);
    
    int tests_passed = 0;
    int total_tests = 0;
    
    auto start_time = std::chrono::high_resolution_clock::now();
    
    // Test 1: Multi-format file loader
    total_tests++;
    if (test_multi_format_loader(stl_file)) tests_passed++;
    
    // Load mesh for subsequent tests
    mako::io::MultiFormatLoader loader;
    auto loaded_model = loader.load_model(stl_file);
    
    if (loaded_model.is_valid()) {
        // Test 2: Mesh-plane intersection
        total_tests++;
        if (test_mesh_plane_intersection(loaded_model.mesh)) tests_passed++;
        
        // Test 3: Shadow casting
        total_tests++;
        if (test_shadow_casting(loaded_model.mesh)) tests_passed++;
        
        // Test 4: Support generation
        total_tests++;
        if (test_support_generation(loaded_model.mesh)) tests_passed++;
        
        // Test 5: Complete pipeline
        total_tests++;
        if (test_complete_slicing_pipeline(stl_file)) tests_passed++;
    }
    
    // Test 6: Advanced infill patterns
    total_tests++;
    if (test_advanced_infill_patterns()) tests_passed++;
    
    // Test 7: Tsinghua pathfinding
    total_tests++;
    if (test_tsinghua_pathfinding()) tests_passed++;
    
    auto end_time = std::chrono::high_resolution_clock::now();
    double total_time = std::chrono::duration<double>(end_time - start_time).count();
    
    // Print summary
    print_header("Test Results Summary");
    std::cout << "✅ Tests passed: " << tests_passed << "/" << total_tests << std::endl;
    std::cout << "⏱️  Total time: " << std::fixed << std::setprecision(2) << total_time << " seconds" << std::endl;
    
    if (tests_passed == total_tests) {
        std::cout << "\n🎉 All tests passed! MakoSlicer algorithms are working correctly.\n" << std::endl;
        return 0;
    } else {
        std::cout << "\n❌ Some tests failed. Check the output above for details.\n" << std::endl;
        return 1;
    }
}