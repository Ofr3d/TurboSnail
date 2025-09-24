/**
 * @file comprehensive_memory_leak_tests.cpp
 * @brief Comprehensive memory leak detection and testing system
 */

#include <gtest/gtest.h>
#include <memory>
#include <chrono>
#include <thread>
#include <vector>
#include <map>
#include <fstream>
#include <iomanip>
#include "../test_helpers.hpp"
#include "../../engine/slice_engine.hpp"
#include "../../input/multi_format_loader.hpp"
#include "../../output/gcode_generator.hpp"
#include "../../engine/algorithms/adaptive_layer_generator.hpp"
#include "../../engine/geometry/advanced_polygon_ops.hpp"
#include "../../utils/memory_leak_detector.hpp"
#include "../../utils/memory_pool.hpp"

using namespace turbo_snail;
using namespace turbo_snail::testing;

class ComprehensiveMemoryLeakTests : public ::testing::Test {
protected:
    void SetUp() override {
        temp_dir_ = std::make_unique<TemporaryDirectory>("memory_leak_test");
        loader_ = std::make_unique<io::MultiFormatLoader>();
        slicer_ = std::make_unique<engine::SliceEngine>();
        layer_generator_ = std::make_unique<engine::AdvancedLayerGenerator>();
        gcode_generator_ = std::make_unique<engine::GCodeGenerator>();

        // Initialize memory leak detector
        memory_detector_ = std::make_unique<utils::MemoryLeakDetector>();
        memory_detector_->start_detection();

        // Create test files
        create_memory_test_files();
        record_baseline_memory();
    }

    void TearDown() override {
        // Generate memory leak report
        generate_memory_leak_report();

        // Stop memory detection
        if (memory_detector_) {
            memory_detector_->stop_detection();
        }

        gcode_generator_.reset();
        layer_generator_.reset();
        slicer_.reset();
        loader_.reset();
        temp_dir_.reset();
    }

    void create_memory_test_files() {
        // Create test files of varying sizes
        small_stl_ = create_simple_cube_stl(temp_dir_->get_path("small.stl"), 5.0);
        medium_stl_ = create_simple_cube_stl(temp_dir_->get_path("medium.stl"), 15.0);
        large_stl_ = create_simple_cube_stl(temp_dir_->get_path("large.stl"), 30.0);

        // Create complex test file
        complex_obj_ = create_complex_obj(temp_dir_->get_path("complex.obj"), 20.0);
        very_large_obj_ = create_very_large_obj(temp_dir_->get_path("very_large.obj"), 40.0);
    }

    void record_baseline_memory() {
        baseline_memory_ = get_current_memory_usage();
        std::cout << "Baseline memory usage: " << baseline_memory_ << " bytes\n";
    }

    void generate_memory_leak_report() {
        std::string report_file = temp_dir_->get_path("memory_leak_report.html");
        std::ofstream file(report_file);

        file << "<!DOCTYPE html>\n";
        file << "<html>\n";
        file << "<head>\n";
        file << "<title>TurboSnail Memory Leak Detection Report</title>\n";
        file << "<style>\n";
        file << "body { font-family: Arial, sans-serif; margin: 20px; }\n";
        file << "table { border-collapse: collapse; width: 100%; }\n";
        file << "th, td { border: 1px solid #ddd; padding: 8px; text-align: left; }\n";
        file << "th { background-color: #f2f2f2; }\n";
        file << ".pass { background-color: #d4edda; }\n";
        file << ".warning { background-color: #fff3cd; }\n";
        file << ".fail { background-color: #f8d7da; }\n";
        file << ".metric { font-weight: bold; }\n";
        file << "</style>\n";
        file << "</head>\n";
        file << "<body>\n";
        file << "<h1>TurboSnail Memory Leak Detection Report</h1>\n";
        file << "<p>Generated: " << std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::system_clock::now().time_since_epoch()).count() << "</p>\n";
        file << "<p>Baseline Memory: " << baseline_memory_ << " bytes</p>\n";

        if (memory_detector_) {
            auto leak_analysis = memory_detector_->analyze_leaks();
            file << "<p>Total Leaked Allocations: " << leak_analysis.total_leaked_allocations << "</p>\n";
            file << "<p>Total Leaked Memory: " << leak_analysis.total_leaked_bytes << " bytes</p>\n";
        }

        file << "<h2>Memory Test Results</h2>\n";
        file << "<table>\n";
        file << "<tr>\n";
        file << "<th>Test Name</th>\n";
        file << "<th>Memory Increase (KB)</th>\n";
        file << "<th>Leaked Allocations</th>\n";
        file << "<th>Peak Memory (KB)</th>\n";
        file << "<th>Status</th>\n";
        file << "<th>Notes</th>\n";
        file << "</tr>\n";

        for (const auto& result : memory_test_results_) {
            std::string status_class = result.status == "PASS" ? "pass" :
                                      result.status == "WARNING" ? "warning" : "fail";
            file << "<tr class=\"" << status_class << "\">\n";
            file << "<td>" << result.test_name << "</td>\n";
            file << "<td>" << result.memory_increase_kb << "</td>\n";
            file << "<td>" << result.leaked_allocations << "</td>\n";
            file << "<td>" << result.peak_memory_kb << "</td>\n";
            file << "<td>" << result.status << "</td>\n";
            file << "<td>" << result.notes << "</td>\n";
            file << "</tr>\n";
        }

        file << "</table>\n";
        file << "<h2>Summary</h2>\n";
        file << "<ul>\n";
        file << "<li>Total tests: " << memory_test_results_.size() << "</li>\n";
        file << "<li>Passed: " << passed_count_ << "</li>\n";
        file << "<li>Warnings: " << warning_count_ << "</li>\n";
        file << "<li>Failed: " << failed_count_ << "</li>\n";
        file << "</ul>\n";
        file << "</body>\n";
        file << "</html>\n";
        file.close();
    }

    struct MemoryTestResult {
        std::string test_name;
        size_t memory_increase_kb = 0;
        size_t leaked_allocations = 0;
        size_t peak_memory_kb = 0;
        std::string status = "PASS";
        std::string notes;
    };

    void record_memory_test(const std::string& test_name, size_t memory_increase_kb,
                         size_t leaked_allocations, size_t peak_memory_kb,
                         const std::string& notes = "") {
        MemoryTestResult result;
        result.test_name = test_name;
        result.memory_increase_kb = memory_increase_kb;
        result.leaked_allocations = leaked_allocations;
        result.peak_memory_kb = peak_memory_kb;
        result.notes = notes;

        // Determine status based on thresholds
        if (memory_increase_kb > 10240) { // 10MB
            result.status = "FAIL";
            failed_count_++;
        } else if (memory_increase_kb > 5120) { // 5MB
            result.status = "WARNING";
            warning_count_++;
        } else {
            result.status = "PASS";
            passed_count_++;
        }

        if (leaked_allocations > 0) {
            result.status = "FAIL";
            failed_count_++;
        }

        memory_test_results_.push_back(result);
    }

    size_t get_current_memory_usage() {
        // Platform-specific memory usage detection
#ifdef _WIN32
        PROCESS_MEMORY_COUNTERS pmc;
        if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) {
            return pmc.WorkingSetSize;
        }
#else
        // Linux/macOS implementation would go here
        FILE* file = fopen("/proc/self/status", "r");
        if (file) {
            char line[128];
            while (fgets(line, sizeof(line), file)) {
                if (strncmp(line, "VmRSS:", 6) == 0) {
                    fclose(file);
                    return atoi(line + 6) * 1024; // KB to bytes
                }
            }
            fclose(file);
        }
#endif
        return 0;
    }

    std::string create_complex_obj(const std::string& filename, double size) {
        std::ofstream file(filename);
        file << "# Complex OBJ file for memory testing\n";

        const int components = 4;
        const int resolution = 5;

        for (int comp = 0; comp < components; ++comp) {
            double offset_x = comp * size * 1.2;
            double offset_y = comp * size * 0.3;

            for (int x = 0; x <= resolution; ++x) {
                for (int y = 0; y <= resolution; ++y) {
                    for (int z = 0; z <= resolution; ++z) {
                        file << "v " << (offset_x + x * size/resolution - size/2) << " "
                             << (offset_y + y * size/resolution - size/2) << " "
                             << (z * size/resolution - size/2) << "\n";
                    }
                }
            }
        }

        file << "\n# Faces\n";
        int vertex_offset = 0;

        for (int comp = 0; comp < components; ++comp) {
            for (int x = 0; x < resolution; ++x) {
                for (int y = 0; y < resolution; ++y) {
                    for (int z = 0; z < resolution; ++z) {
                        int base = vertex_offset + x * (resolution+1) * (resolution+1) + y * (resolution+1) + z;
                        file << "f " << (base + 1) << " " << (base + 2) << " " << (base + resolution+2) << "\n";
                        file << "f " << (base + 1) << " " << (base + resolution+2) << " " << (base + resolution+1) << "\n";
                    }
                }
            }
            vertex_offset += (resolution+1) * (resolution+1) * (resolution+1);
        }

        file.close();
        return filename;
    }

    std::string create_very_large_obj(const std::string& filename, double size) {
        std::ofstream file(filename);
        file << "# Very large OBJ file for stress testing\n";

        const int grid_size = 20;

        for (int x = 0; x <= grid_size; ++x) {
            for (int y = 0; y <= grid_size; ++y) {
                for (int z = 0; z <= grid_size; ++z) {
                    file << "v " << (x * size/grid_size - size/2) << " "
                         << (y * size/grid_size - size/2) << " "
                         << (z * size/grid_size - size/2) << "\n";
                }
            }
        }

        file << "\n# Faces\n";

        for (int x = 0; x < grid_size; ++x) {
            for (int y = 0; y < grid_size; ++y) {
                for (int z = 0; z < grid_size; ++z) {
                    int base = x * (grid_size+1) * (grid_size+1) + y * (grid_size+1) + z;
                    file << "f " << (base + 1) << " " << (base + 2) << " " << (base + grid_size+2) << "\n";
                }
            }
        }

        file.close();
        return filename;
    }

    io::Mesh load_test_mesh(const std::string& filename) {
        io::LoadingParameters params;
        auto result = loader_->load_model(filename, params);
        return result.is_valid() ? result.mesh : io::Mesh();
    }

    void test_memory_usage(const std::string& test_name, std::function<void()> test_function) {
        size_t memory_before = get_current_memory_usage();
        size_t peak_memory = memory_before;

        if (memory_detector_) {
            memory_detector_->checkpoint();
        }

        test_function();

        size_t memory_after = get_current_memory_usage();
        peak_memory = std::max(peak_memory, memory_after);

        size_t memory_increase = memory_after - memory_before;
        size_t leaked_allocations = 0;

        if (memory_detector_) {
            auto analysis = memory_detector_->analyze_leaks();
            leaked_allocations = analysis.total_leaked_allocations;
        }

        record_memory_test(test_name, memory_increase / 1024, leaked_allocations, peak_memory / 1024);

        EXPECT_LE(memory_increase, 10 * 1024 * 1024) << "Memory increase should be less than 10MB for " << test_name;
        EXPECT_EQ(leaked_allocations, 0) << "No memory leaks should be detected for " << test_name;
    }

    std::unique_ptr<TemporaryDirectory> temp_dir_;
    std::unique_ptr<io::MultiFormatLoader> loader_;
    std::unique_ptr<engine::SliceEngine> slicer_;
    std::unique_ptr<engine::AdvancedLayerGenerator> layer_generator_;
    std::unique_ptr<engine::GCodeGenerator> gcode_generator_;
    std::unique_ptr<utils::MemoryLeakDetector> memory_detector_;

    std::string small_stl_;
    std::string medium_stl_;
    std::string large_stl_;
    std::string complex_obj_;
    std::string very_large_obj_;

    size_t baseline_memory_ = 0;
    std::vector<MemoryTestResult> memory_test_results_;
    int passed_count_ = 0;
    int warning_count_ = 0;
    int failed_count_ = 0;
};

// Test memory usage in mesh loading
TURBOSNAIL_TEST_F(ComprehensiveMemoryLeakTests, MeshLoading_MemoryUsage) {
    test_memory_usage("MeshLoading_MemoryUsage", [this]() {
        auto mesh1 = load_test_mesh(small_stl_);
        auto mesh2 = load_test_mesh(medium_stl_);
        auto mesh3 = load_test_mesh(large_stl_);
        auto mesh4 = load_test_mesh(complex_obj_);

        EXPECT_GT(mesh1.vertices.size(), 0);
        EXPECT_GT(mesh2.vertices.size(), mesh1.vertices.size());
        EXPECT_GT(mesh3.vertices.size(), mesh2.vertices.size());
        EXPECT_GT(mesh4.vertices.size(), mesh3.vertices.size());
    });
}

// Test memory usage in mesh slicing
TURBOSNAIL_TEST_F(ComprehensiveMemoryLeakTests, MeshSlicing_MemoryUsage) {
    test_memory_usage("MeshSlicing_MemoryUsage", [this]() {
        auto mesh = load_test_mesh(large_stl_);
        engine::SlicingParameters params;
        params.layer_height = 0.1;

        // Slice multiple times
        for (int i = 0; i < 10; ++i) {
            auto result = slicer_->slice_mesh(mesh, params);
            EXPECT_TRUE(result.is_valid());
        }
    });
}

// Test memory usage in layer generation
TURBOSNAIL_TEST_F(ComprehensiveMemoryLeakTests, LayerGeneration_MemoryUsage) {
    test_memory_usage("LayerGeneration_MemoryUsage", [this]() {
        auto mesh = load_test_mesh(complex_obj_);
        engine::SlicingParameters params;
        params.layer_height = 0.1;
        params.enable_adaptive_layer_height = true;

        // Generate layers multiple times
        for (int i = 0; i < 5; ++i) {
            auto result = layer_generator_->generate_layers(mesh, params);
            EXPECT_TRUE(result.is_valid());
        }
    });
}

// Test memory usage in G-code generation
TURBOSNAIL_TEST_F(ComprehensiveMemoryLeakTests, GCodeGeneration_MemoryUsage) {
    test_memory_usage("GCodeGeneration_MemoryUsage", [this]() {
        auto mesh = load_test_mesh(large_stl_);
        engine::SlicingParameters params;
        params.layer_height = 0.1;

        auto layer_result = layer_generator_->generate_layers(mesh, params);
        EXPECT_TRUE(layer_result.is_valid());

        engine::ToolpathPlanner planner;
        auto toolpath_result = planner.plan_toolpaths(layer_result.layers, params);
        EXPECT_TRUE(toolpath_result.is_valid());

        // Generate G-code multiple times
        for (int i = 0; i < 5; ++i) {
            auto gcode_result = gcode_generator_->generate_gcode(toolpath_result.toolpaths, params);
            EXPECT_TRUE(gcode_result.is_valid());
        }
    });
}

// Test memory usage with very large meshes
TURBOSNAIL_TEST_F(ComprehensiveMemoryLeakTests, LargeMesh_MemoryUsage) {
    test_memory_usage("LargeMesh_MemoryUsage", [this]() {
        auto mesh = load_test_mesh(very_large_obj_);
        EXPECT_GT(mesh.vertices.size(), 1000);

        engine::SlicingParameters params;
        params.layer_height = 0.2;

        auto result = slicer_->slice_mesh(mesh, params);
        EXPECT_TRUE(result.is_valid());
    });
}

// Test memory usage in concurrent operations
TURBOSNAIL_TEST_F(ComprehensiveMemoryLeakTests, ConcurrentOperations_MemoryUsage) {
    test_memory_usage("ConcurrentOperations_MemoryUsage", [this]() {
        std::vector<std::future<void>> futures;
        std::vector<std::string> test_files = {small_stl_, medium_stl_, large_stl_, complex_obj_};

        for (const auto& file : test_files) {
            futures.push_back(std::async(std::launch::async, [this, file]() {
                auto mesh = load_test_mesh(file);
                engine::SlicingParameters params;
                params.layer_height = 0.2;

                for (int i = 0; i < 3; ++i) {
                    auto result = slicer_->slice_mesh(mesh, params);
                    EXPECT_TRUE(result.is_valid());
                }
            }));
        }

        // Wait for all to complete
        for (auto& future : futures) {
            future.wait();
        }
    });
}

// Test memory pool efficiency
TURBOSNAIL_TEST_F(ComprehensiveMemoryLeakTests, MemoryPool_Efficiency) {
    test_memory_usage("MemoryPool_Efficiency", [this]() {
        // Create and use memory pools
        utils::MemoryPool<float> pool(1024);

        std::vector<float*> allocations;
        for (int i = 0; i < 100; ++i) {
            float* ptr = pool.allocate();
            *ptr = static_cast<float>(i);
            allocations.push_back(ptr);
        }

        // Deallocate all allocations
        for (auto ptr : allocations) {
            pool.deallocate(ptr);
        }

        // Reuse memory
        for (int i = 0; i < 50; ++i) {
            float* ptr = pool.allocate();
            *ptr = static_cast<float>(i * 2);
            EXPECT_NE(ptr, nullptr);
            pool.deallocate(ptr);
        }
    });
}

// Test memory usage with repeated operations
TURBOSNAIL_TEST_F(ComprehensiveMemoryLeakTests, RepeatedOperations_MemoryUsage) {
    test_memory_usage("RepeatedOperations_MemoryUsage", [this]() {
        auto mesh = load_test_mesh(medium_stl_);

        for (int iteration = 0; iteration < 20; ++iteration) {
            engine::SlicingParameters params;
            params.layer_height = 0.1 + (iteration * 0.01);

            auto slice_result = slicer_->slice_mesh(mesh, params);
            EXPECT_TRUE(slice_result.is_valid());

            auto layer_result = layer_generator_->generate_layers(mesh, params);
            EXPECT_TRUE(layer_result.is_valid());

            engine::ToolpathPlanner planner;
            auto toolpath_result = planner.plan_toolpaths(layer_result.layers, params);
            EXPECT_TRUE(toolpath_result.is_valid());

            auto gcode_result = gcode_generator_->generate_gcode(toolpath_result.toolpaths, params);
            EXPECT_TRUE(gcode_result.is_valid());
        }
    });
}

// Test memory usage with different quality settings
TURBOSNAIL_TEST_F(ComprehensiveMemoryLeakTests, QualityVariations_MemoryUsage) {
    test_memory_usage("QualityVariations_MemoryUsage", [this]() {
        auto mesh = load_test_mesh(large_stl_);

        std::vector<double> layer_heights = {0.3, 0.2, 0.1, 0.05};

        for (double layer_height : layer_heights) {
            engine::SlicingParameters params;
            params.layer_height = layer_height;

            auto slice_result = slicer_->slice_mesh(mesh, params);
            EXPECT_TRUE(slice_result.is_valid());
        }
    });
}

// Test memory usage stress test
TURBOSNAIL_STRESS_TEST_F(ComprehensiveMemoryLeakTests, StressTest_MemoryUsage) {
    test_memory_usage("StressTest_MemoryUsage", [this]() {
        std::vector<io::Mesh> meshes;
        std::vector<engine::SlicingParameters> params_list;

        // Create many test cases
        for (int i = 0; i < 10; ++i) {
            std::string filename = temp_dir_->get_path("stress_test_" + std::to_string(i) + ".stl");
            create_simple_cube_stl(filename, 5.0 + i * 2.0);

            auto mesh = load_test_mesh(filename);
            meshes.push_back(mesh);

            engine::SlicingParameters params;
            params.layer_height = 0.1 + (i * 0.02);
            params_list.push_back(params);
        }

        // Process all meshes
        for (size_t i = 0; i < meshes.size(); ++i) {
            auto slice_result = slicer_->slice_mesh(meshes[i], params_list[i]);
            EXPECT_TRUE(slice_result.is_valid());

            auto layer_result = layer_generator_->generate_layers(meshes[i], params_list[i]);
            EXPECT_TRUE(layer_result.is_valid());
        }
    });
}

// Test memory usage with adaptive features
TURBOSNAIL_TEST_F(ComprehensiveMemoryLeakTests, AdaptiveFeatures_MemoryUsage) {
    test_memory_usage("AdaptiveFeatures_MemoryUsage", [this]() {
        auto mesh = load_test_mesh(complex_obj_);

        // Test various adaptive features
        std::vector<engine::SlicingParameters> params_list;

        engine::SlicingParameters base_params;
        base_params.layer_height = 0.2;

        // Adaptive layer height
        engine::SlicingParameters adaptive_params = base_params;
        adaptive_params.enable_adaptive_layer_height = true;
        adaptive_params.adaptive_quality = engine::AdaptiveQuality::HIGH;
        params_list.push_back(adaptive_params);

        // Support detection
        engine::SlicingParameters support_params = base_params;
        support_params.enable_support_detection = true;
        support_params.support_angle_threshold = 45.0;
        params_list.push_back(support_params);

        // Surface detection
        engine::SlicingParameters surface_params = base_params;
        surface_params.enable_surface_detection = true;
        surface_params.detect_curvature = true;
        params_list.push_back(surface_params);

        // Multi-material
        engine::SlicingParameters multi_params = base_params;
        multi_params.enable_multi_material = true;
        multi_params.material_count = 2;
        params_list.push_back(multi_params);

        // Test all parameter sets
        for (const auto& params : params_list) {
            auto slice_result = slicer_->slice_mesh(mesh, params);
            EXPECT_TRUE(slice_result.is_valid());

            auto layer_result = layer_generator_->generate_layers(mesh, params);
            EXPECT_TRUE(layer_result.is_valid());
        }
    });
}

// Test memory cleanup after errors
TURBOSNAIL_TEST_F(ComprehensiveMemoryLeakTests, ErrorHandling_MemoryUsage) {
    test_memory_usage("ErrorHandling_MemoryUsage", [this]() {
        // Test memory cleanup when operations fail
        io::Mesh invalid_mesh;

        for (int i = 0; i < 5; ++i) {
            engine::SlicingParameters params;
            params.layer_height = 0.2;

            auto slice_result = slicer_->slice_mesh(invalid_mesh, params);
            // Should fail gracefully without memory leaks
        }

        // Test with invalid parameters
        auto mesh = load_test_mesh(small_stl_);
        for (int i = 0; i < 5; ++i) {
            engine::SlicingParameters invalid_params;
            invalid_params.layer_height = 0.0; // Invalid

            auto slice_result = slicer_->slice_mesh(mesh, invalid_params);
            // Should fail gracefully without memory leaks
        }
    });
}