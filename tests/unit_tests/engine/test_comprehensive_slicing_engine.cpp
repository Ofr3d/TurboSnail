/**
 * @file test_comprehensive_slicing_engine.cpp
 * @brief Comprehensive test suite for the TurboSnail slicing engine
 */

#include <gtest/gtest.h>
#include <memory>
#include <chrono>
#include <thread>

#include "../../../engine/slice_engine.hpp"
#include "../../../engine/layer_system.hpp"
#include "../../../engine/mesh.hpp"
#include "../../../engine/types.hpp"
#include "../../../input/multi_format_loader.hpp"
#include "../../../utils/performance_timer.hpp"

using namespace turbo_snail;

namespace {
    class ComprehensiveSlicingEngineTest : public ::testing::Test {
    protected:
        void SetUp() override {
            // Initialize test environment
            engine_ = std::make_unique<SliceEngine>();
            loader_ = std::make_unique<MultiFormatLoader>();

            // Create test configuration
            config_.layer_height = 0.2;
            config_.nozzle_diameter = 0.4;
            config_.line_width = 0.4;
            config_.infill_density = 0.2;
            config_.wall_count = 2;
            config_.top_bottom_layers = 3;
            config_.infill_pattern = InfillPattern::GRID;
        }

        void TearDown() override {
            engine_.reset();
            loader_.reset();
        }

        // Test helper methods
        std::shared_ptr<Mesh> create_test_cube_mesh(double size = 20.0) {
            auto mesh = std::make_shared<Mesh>();

            // Create cube vertices
            double half_size = size / 2.0;

            // Front face
            mesh->add_vertex(Vertex(-half_size, -half_size, half_size));
            mesh->add_vertex(Vertex(half_size, -half_size, half_size));
            mesh->add_vertex(Vertex(half_size, half_size, half_size));
            mesh->add_vertex(Vertex(-half_size, half_size, half_size));

            // Back face
            mesh->add_vertex(Vertex(-half_size, -half_size, -half_size));
            mesh->add_vertex(Vertex(half_size, -half_size, -half_size));
            mesh->add_vertex(Vertex(half_size, half_size, -half_size));
            mesh->add_vertex(Vertex(-half_size, half_size, -half_size));

            // Create faces
            mesh->add_face(Face(0, 1, 2)); // Front
            mesh->add_face(Face(0, 2, 3));
            mesh->add_face(Face(4, 7, 6)); // Back
            mesh->add_face(Face(4, 6, 5));
            mesh->add_face(Face(0, 4, 5)); // Bottom
            mesh->add_face(Face(0, 5, 1));
            mesh->add_face(Face(2, 6, 7)); // Top
            mesh->add_face(Face(2, 7, 3));
            mesh->add_face(Face(0, 3, 7)); // Left
            mesh->add_face(Face(0, 7, 4));
            mesh->add_face(Face(1, 5, 6)); // Right
            mesh->add_face(Face(1, 6, 2));

            mesh->calculate_normals();
            return mesh;
        }

        std::shared_ptr<Mesh> create_test_sphere_mesh(double radius = 10.0, int segments = 16) {
            auto mesh = std::make_shared<Mesh>();

            // Generate sphere vertices and faces
            for (int i = 0; i <= segments; ++i) {
                double phi = M_PI * i / segments;
                for (int j = 0; j <= segments; ++j) {
                    double theta = 2 * M_PI * j / segments;

                    double x = radius * sin(phi) * cos(theta);
                    double y = radius * sin(phi) * sin(theta);
                    double z = radius * cos(phi);

                    mesh->add_vertex(Vertex(x, y, z));
                }
            }

            // Generate sphere faces
            for (int i = 0; i < segments; ++i) {
                for (int j = 0; j < segments; ++j) {
                    int a = i * (segments + 1) + j;
                    int b = a + segments + 1;

                    mesh->add_face(Face(a, b, a + 1));
                    mesh->add_face(Face(b, b + 1, a + 1));
                }
            }

            mesh->calculate_normals();
            return mesh;
        }

        std::shared_ptr<Mesh> create_complex_test_mesh() {
            auto mesh = std::make_shared<Mesh>();

            // Create a more complex geometry with holes and overhangs
            // This simulates real-world models

            // Main body
            for (int i = 0; i < 50; ++i) {
                double angle = 2 * M_PI * i / 50;
                double radius = 15.0 + 5.0 * sin(4 * angle);

                double x = radius * cos(angle);
                double y = radius * sin(angle);

                mesh->add_vertex(Vertex(x, y, 0));
                mesh->add_vertex(Vertex(x, y, 20));
            }

            // Create side faces
            for (int i = 0; i < 50; ++i) {
                int next = (i + 1) % 50;
                mesh->add_face(Face(i * 2, next * 2, i * 2 + 1));
                mesh->add_face(Face(next * 2, next * 2 + 1, i * 2 + 1));
            }

            // Create top and bottom caps
            for (int i = 1; i < 49; ++i) {
                mesh->add_face(Face(0, i * 2, (i + 1) * 2));
                mesh->add_face(Face(1, (i + 1) * 2 + 1, i * 2 + 1));
            }

            mesh->calculate_normals();
            return mesh;
        }

        std::unique_ptr<SliceEngine> engine_;
        std::unique_ptr<MultiFormatLoader> loader_;
        SliceConfig config_;
    };

    // Basic slicing functionality tests
    TEST_F(ComprehensiveSlicingEngineTest, BasicCubeSlicing) {
        auto mesh = create_test_cube_mesh();
        ASSERT_NE(mesh, nullptr);

        EXPECT_EQ(mesh->get_vertex_count(), 8);
        EXPECT_EQ(mesh->get_face_count(), 12);

        auto result = engine_->slice_mesh(mesh, config_);
        ASSERT_NE(result, nullptr);

        EXPECT_GT(result->get_layer_count(), 0);
        EXPECT_GT(result->get_total_gcode_length(), 0);
        EXPECT_GT(result->get_estimated_print_time(), 0);

        // Verify layer consistency
        for (size_t i = 0; i < result->get_layer_count(); ++i) {
            auto layer = result->get_layer(i);
            EXPECT_NE(layer, nullptr);
            EXPECT_GT(layer->get_path_count(), 0);
        }
    }

    TEST_F(ComprehensiveSlicingEngineTest, SphereSlicing) {
        auto mesh = create_test_sphere_mesh();
        ASSERT_NE(mesh, nullptr);

        EXPECT_GT(mesh->get_vertex_count(), 100);
        EXPECT_GT(mesh->get_face_count(), 100);

        auto result = engine_->slice_mesh(mesh, config_);
        ASSERT_NE(result, nullptr);

        EXPECT_GT(result->get_layer_count(), 0);

        // Spheres should have varying layer heights due to curvature
        bool varying_heights = false;
        double last_height = result->get_layer(0)->get_height();

        for (size_t i = 1; i < result->get_layer_count(); ++i) {
            double current_height = result->get_layer(i)->get_height();
            if (std::abs(current_height - last_height) > 0.001) {
                varying_heights = true;
                break;
            }
            last_height = current_height;
        }

        EXPECT_TRUE(varying_heights);
    }

    TEST_F(ComprehensiveSlicingEngineTest, ComplexGeometrySlicing) {
        auto mesh = create_complex_test_mesh();
        ASSERT_NE(mesh, nullptr);

        PerformanceTimer timer;
        timer.start();

        auto result = engine_->slice_mesh(mesh, config_);

        timer.stop();
        auto duration = timer.get_duration();

        ASSERT_NE(result, nullptr);

        // Performance assertion: should complete within reasonable time
        EXPECT_LT(duration, std::chrono::milliseconds(5000));

        EXPECT_GT(result->get_layer_count(), 0);
        EXPECT_GT(result->get_total_gcode_length(), 1000);
    }

    // Parameter variation tests
    TEST_F(ComprehensiveSlicingEngineTest, LayerHeightVariation) {
        auto mesh = create_test_cube_mesh();

        std::vector<double> layer_heights = {0.1, 0.2, 0.3, 0.4, 0.5};

        for (double height : layer_heights) {
            config_.layer_height = height;

            auto result = engine_->slice_mesh(mesh, config_);
            ASSERT_NE(result, nullptr);

            size_t expected_layers = static_cast<size_t>(20.0 / height) + 1;
            EXPECT_NEAR(result->get_layer_count(), expected_layers, 2);
        }
    }

    TEST_F(ComprehensiveSlicingEngineTest, InfillDensityVariation) {
        auto mesh = create_test_cube_mesh();

        std::vector<double> infill_densities = {0.0, 0.1, 0.2, 0.5, 1.0};

        std::vector<size_t> gcode_lengths;
        for (double density : infill_densities) {
            config_.infill_density = density;

            auto result = engine_->slice_mesh(mesh, config_);
            ASSERT_NE(result, nullptr);

            gcode_lengths.push_back(result->get_total_gcode_length());
        }

        // Higher infill density should generally result in longer G-code
        for (size_t i = 1; i < gcode_lengths.size(); ++i) {
            EXPECT_GE(gcode_lengths[i], gcode_lengths[i - 1]);
        }
    }

    TEST_F(ComprehensiveSlicingEngineTest, WallCountVariation) {
        auto mesh = create_test_cube_mesh();

        std::vector<int> wall_counts = {1, 2, 3, 4, 5};

        for (int walls : wall_counts) {
            config_.wall_count = walls;

            auto result = engine_->slice_mesh(mesh, config_);
            ASSERT_NE(result, nullptr);

            EXPECT_GT(result->get_total_gcode_length(), 0);
        }
    }

    // Infill pattern tests
    TEST_F(ComprehensiveSlicingEngineTest, InfillPatterns) {
        auto mesh = create_test_cube_mesh();

        std::vector<InfillPattern> patterns = {
            InfillPattern::GRID,
            InfillPattern::LINES,
            InfillPattern::HONEYCOMB,
            InfillPattern::GYROID,
            InfillPattern::TRIANGULAR
        };

        for (auto pattern : patterns) {
            config_.infill_pattern = pattern;

            auto result = engine_->slice_mesh(mesh, config_);
            ASSERT_NE(result, nullptr);

            EXPECT_GT(result->get_layer_count(), 0);
            EXPECT_GT(result->get_total_gcode_length(), 0);
        }
    }

    // Error handling and edge cases
    TEST_F(ComprehensiveSlicingEngineTest, EmptyMesh) {
        auto mesh = std::make_shared<Mesh>();

        auto result = engine_->slice_mesh(mesh, config_);
        // Should handle empty mesh gracefully
        EXPECT_EQ(result, nullptr);
    }

    TEST_F(ComprehensiveSlicingEngineTest, InvalidConfiguration) {
        auto mesh = create_test_cube_mesh();

        // Test invalid layer height
        config_.layer_height = 0.0;
        auto result = engine_->slice_mesh(mesh, config_);
        EXPECT_EQ(result, nullptr);

        // Test negative infill density
        config_.layer_height = 0.2;
        config_.infill_density = -0.1;
        result = engine_->slice_mesh(mesh, config_);
        EXPECT_EQ(result, nullptr);
    }

    TEST_F(ComprehensiveSlicingEngineTest, LargeModelHandling) {
        // Create a large mesh to test performance and memory handling
        auto mesh = create_test_sphere_mesh(100.0, 64);

        ASSERT_NE(mesh, nullptr);
        EXPECT_GT(mesh->get_vertex_count(), 4000);
        EXPECT_GT(mesh->get_face_count(), 8000);

        PerformanceTimer timer;
        timer.start();

        auto result = engine_->slice_mesh(mesh, config_);

        timer.stop();
        auto duration = timer.get_duration();

        ASSERT_NE(result, nullptr);

        // Should complete within reasonable time
        EXPECT_LT(duration, std::chrono::milliseconds(10000));

        EXPECT_GT(result->get_layer_count(), 0);
    }

    // Memory management tests
    TEST_F(ComprehensiveSlicingEngineTest, MemoryLeakDetection) {
        // Test multiple slicing operations to check for memory leaks
        size_t initial_memory = get_current_memory_usage();

        for (int i = 0; i < 100; ++i) {
            auto mesh = create_test_cube_mesh();
            auto result = engine_->slice_mesh(mesh, config_);

            // Result should be automatically cleaned up
        }

        size_t final_memory = get_current_memory_usage();
        size_t memory_increase = final_memory - initial_memory;

        // Memory increase should be minimal (less than 10MB)
        EXPECT_LT(memory_increase, 10 * 1024 * 1024);
    }

    // Performance benchmarking tests
    TEST_F(ComprehensiveSlicingEngineTest, PerformanceBenchmark) {
        std::vector<std::shared_ptr<Mesh>> test_meshes;

        // Create test meshes of different complexities
        test_meshes.push_back(create_test_cube_mesh(10.0));
        test_meshes.push_back(create_test_cube_mesh(20.0));
        test_meshes.push_back(create_test_sphere_mesh(10.0, 32));
        test_meshes.push_back(create_test_sphere_mesh(20.0, 32));
        test_meshes.push_back(create_complex_test_mesh());

        std::vector<std::chrono::milliseconds> execution_times;

        for (auto& mesh : test_meshes) {
            PerformanceTimer timer;
            timer.start();

            auto result = engine_->slice_mesh(mesh, config_);

            timer.stop();
            execution_times.push_back(timer.get_duration());

            ASSERT_NE(result, nullptr);
        }

        // Performance should scale reasonably with complexity
        for (size_t i = 1; i < execution_times.size(); ++i) {
            EXPECT_GT(execution_times[i], std::chrono::milliseconds(0));
        }

        // Log performance metrics
        std::cout << "Performance Benchmark Results:\n";
        for (size_t i = 0; i < execution_times.size(); ++i) {
            std::cout << "Mesh " << (i + 1) << ": "
                      << execution_times[i].count() << "ms\n";
        }
    }

    // Thread safety tests
    TEST_F(ComprehensiveSlicingEngineTest, ThreadSafety) {
        const int thread_count = 4;
        const int operations_per_thread = 10;

        std::vector<std::thread> threads;
        std::vector<bool> results(thread_count * operations_per_thread, false);

        auto worker = [&](int thread_id) {
            for (int i = 0; i < operations_per_thread; ++i) {
                auto mesh = create_test_cube_mesh();
                auto result = engine_->slice_mesh(mesh, config_);

                results[thread_id * operations_per_thread + i] = (result != nullptr);

                // Small delay to increase concurrency
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }
        };

        // Start threads
        for (int i = 0; i < thread_count; ++i) {
            threads.emplace_back(worker, i);
        }

        // Wait for all threads to complete
        for (auto& thread : threads) {
            thread.join();
        }

        // All operations should succeed
        for (bool result : results) {
            EXPECT_TRUE(result);
        }
    }

    // File format integration tests
    TEST_F(ComprehensiveSlicingEngineTest, FileFormatIntegration) {
        // Test integration with file loader
        std::string test_stl_content = generate_test_stl_content();
        std::string test_obj_content = generate_test_obj_content();

        // Test STL loading and slicing
        auto mesh_from_stl = loader_->load_from_memory(test_stl_content, "stl");
        ASSERT_NE(mesh_from_stl, nullptr);

        auto result_stl = engine_->slice_mesh(mesh_from_stl, config_);
        ASSERT_NE(result_stl, nullptr);

        // Test OBJ loading and slicing
        auto mesh_from_obj = loader_->load_from_memory(test_obj_content, "obj");
        ASSERT_NE(mesh_from_obj, nullptr);

        auto result_obj = engine_->slice_mesh(mesh_from_obj, config_);
        ASSERT_NE(result_obj, nullptr);

        // Results should be similar for same geometry
        EXPECT_NEAR(result_stl->get_layer_count(), result_obj->get_layer_count(), 5);
    }

    // Advanced slicing features tests
    TEST_F(ComprehensiveSlicingEngineTest, AdaptiveLayerHeight) {
        auto mesh = create_test_sphere_mesh();

        config_.adaptive_layer_height = true;
        config_.min_layer_height = 0.1;
        config_.max_layer_height = 0.3;

        auto result = engine_->slice_mesh(mesh, config_);
        ASSERT_NE(result, nullptr);

        // Check that layer heights vary within specified range
        bool has_variation = false;
        for (size_t i = 1; i < result->get_layer_count(); ++i) {
            double height = result->get_layer(i)->get_height();
            EXPECT_GE(height, config_.min_layer_height);
            EXPECT_LE(height, config_.max_layer_height);

            if (height != result->get_layer(i - 1)->get_height()) {
                has_variation = true;
            }
        }

        EXPECT_TRUE(has_variation);
    }

    TEST_F(ComprehensiveSlicingEngineTest, SupportGeneration) {
        // Create a model with overhangs
        auto mesh = create_complex_test_mesh();

        config_.enable_supports = true;
        config_.support_angle = 45.0;

        auto result = engine_->slice_mesh(mesh, config_);
        ASSERT_NE(result, nullptr);

        // Check if support structures were generated
        bool has_supports = false;
        for (size_t i = 0; i < result->get_layer_count(); ++i) {
            auto layer = result->get_layer(i);
            if (layer->get_support_path_count() > 0) {
                has_supports = true;
                break;
            }
        }

        EXPECT_TRUE(has_supports);
    }

    // Helper functions for test data generation
    std::string generate_test_stl_content() {
        // Generate a simple STL file content for testing
        std::ostringstream oss;
        oss << "solid test_cube\n";

        // Simple cube STL data
        oss << "  facet normal 0.0 0.0 1.0\n";
        oss << "    outer loop\n";
        oss << "      vertex 0.0 0.0 10.0\n";
        oss << "      vertex 10.0 0.0 10.0\n";
        oss << "      vertex 10.0 10.0 10.0\n";
        oss << "    endloop\n";
        oss << "  endfacet\n";

        oss << "endsolid test_cube\n";
        return oss.str();
    }

    std::string generate_test_obj_content() {
        // Generate a simple OBJ file content for testing
        std::ostringstream oss;

        oss << "# Test cube OBJ\n";
        oss << "v 0.0 0.0 0.0\n";
        oss << "v 10.0 0.0 0.0\n";
        oss << "v 10.0 10.0 0.0\n";
        oss << "v 0.0 10.0 0.0\n";
        oss << "v 0.0 0.0 10.0\n";
        oss << "v 10.0 0.0 10.0\n";
        oss << "v 10.0 10.0 10.0\n";
        oss << "v 0.0 10.0 10.0\n";

        oss << "f 1 2 3 4\n";
        oss << "f 5 6 7 8\n";
        oss << "f 1 2 6 5\n";
        oss << "f 2 3 7 6\n";
        oss << "f 3 4 8 7\n";
        oss << "f 4 1 5 8\n";

        return oss.str();
    }

    size_t get_current_memory_usage() {
        // Platform-specific memory usage detection
        // This is a simplified implementation
        PROCESS_MEMORY_COUNTERS pmc;
        if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) {
            return pmc.WorkingSetSize;
        }
        return 0;
    }

} // anonymous namespace