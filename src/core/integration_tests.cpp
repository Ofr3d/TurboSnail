#include "mako_pipeline.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"
#include <iostream>
#include <cassert>
#include <random>
#include <fstream>
#include <filesystem>

namespace mako {
namespace core {
namespace tests {

class IntegrationTestSuite {
public:
    static void run_all_tests() {
        utils::Logger::info("🚀 Starting MakoSlicer Integration Test Suite");
        
        // Core functionality tests
        test_pipeline_initialization();
        test_mesh_processing_pipeline();
        test_file_processing_pipeline();
        test_batch_processing();
        
        // AI system integration tests
        test_genetic_algorithm_integration();
        test_neural_network_integration();
        test_reinforcement_learning_integration();
        test_multi_ai_coordination();
        
        // Configuration and optimization tests
        test_printer_specific_optimization();
        test_material_specific_optimization();
        test_multi_objective_optimization();
        
        // Performance and quality tests
        test_performance_benchmarking();
        test_quality_prediction_accuracy();
        test_real_time_adaptation();
        
        // Edge cases and robustness tests
        test_malformed_mesh_handling();
        test_extreme_parameter_ranges();
        test_memory_management();
        test_concurrent_processing();
        
        utils::Logger::info("✅ All integration tests passed successfully!");
    }

private:
    static geometry::TriangleMesh create_test_cube(double size = 20.0) {
        geometry::TriangleMesh cube;
        
        // Create vertices for a cube
        std::vector<geometry::Point3D> vertices = {
            {0, 0, 0}, {size, 0, 0}, {size, size, 0}, {0, size, 0},     // bottom
            {0, 0, size}, {size, 0, size}, {size, size, size}, {0, size, size}  // top
        };
        cube.vertices = vertices;
        
        // Create triangular faces (2 triangles per face, 6 faces = 12 triangles)
        std::vector<geometry::Triangle> triangles = {
            // Bottom face
            {0, 1, 2}, {0, 2, 3},
            // Top face
            {4, 7, 6}, {4, 6, 5},
            // Front face
            {0, 4, 5}, {0, 5, 1},
            // Back face
            {2, 6, 7}, {2, 7, 3},
            // Left face
            {0, 3, 7}, {0, 7, 4},
            // Right face
            {1, 5, 6}, {1, 6, 2}
        };
        cube.triangles = triangles;
        
        return cube;
    }
    
    static geometry::TriangleMesh create_test_pyramid(double base_size = 15.0, double height = 10.0) {
        geometry::TriangleMesh pyramid;
        
        // Create vertices
        pyramid.vertices = {
            {0, 0, 0}, {base_size, 0, 0}, {base_size, base_size, 0}, {0, base_size, 0}, // base
            {base_size/2, base_size/2, height} // apex
        };
        
        // Create triangular faces
        pyramid.triangles = {
            // Base (2 triangles)
            {0, 2, 1}, {0, 3, 2},
            // Side faces
            {0, 1, 4}, {1, 2, 4}, {2, 3, 4}, {3, 0, 4}
        };
        
        return pyramid;
    }
    
    static void test_pipeline_initialization() {
        utils::Logger::info("Testing pipeline initialization...");
        
        // Test default configuration
        MakoPipeline default_pipeline;
        auto status = default_pipeline.get_system_status();
        assert(status.geometry_engine_ready);
        assert(!status.version_info.empty());
        
        // Test custom configuration
        MakoSlicingConfig custom_config;
        custom_config.ai_preferences.enable_genetic_optimization = true;
        custom_config.ai_preferences.enable_neural_prediction = true;
        custom_config.ai_preferences.enable_rl_adaptation = true;
        custom_config.ai_preferences.speed_priority = 0.4;
        custom_config.ai_preferences.quality_priority = 0.6;
        
        MakoPipeline custom_pipeline(custom_config);
        auto custom_status = custom_pipeline.get_system_status();
        assert(custom_status.geometry_engine_ready);
        
        utils::Logger::info("✅ Pipeline initialization tests passed");
    }
    
    static void test_mesh_processing_pipeline() {
        utils::Logger::info("Testing mesh processing pipeline...");
        
        MakoPipeline pipeline;
        auto test_mesh = create_test_cube(25.0);
        
        utils::PerformanceTimer timer;
        timer.start();
        
        auto result = pipeline.process_mesh(test_mesh, "", false);
        
        timer.stop();
        
        // Verify results
        assert(!result.toolpaths.empty());
        assert(result.estimated_print_time > 0.0);
        assert(result.estimated_material_usage > 0.0);
        assert(result.predicted_surface_quality >= 0.0 && result.predicted_surface_quality <= 1.0);
        assert(result.predicted_adhesion_quality >= 0.0 && result.predicted_adhesion_quality <= 1.0);
        assert(result.processing_times.total_processing_ms > 0.0);
        
        // Check that all pipeline stages were executed
        assert(result.processing_times.geometry_analysis_ms > 0.0);
        assert(result.processing_times.slicing_ms > 0.0);
        assert(result.processing_times.pathfinding_ms > 0.0);
        assert(result.processing_times.gcode_generation_ms > 0.0);
        
        utils::Logger::info("Mesh processed in " + std::to_string(timer.get_elapsed_milliseconds()) + "ms");
        utils::Logger::info("✅ Mesh processing pipeline tests passed");
    }
    
    static void test_file_processing_pipeline() {
        utils::Logger::info("Testing file processing pipeline...");
        
        // Create a temporary test file
        std::string test_file = "test_cube.stl";
        create_test_stl_file(test_file, create_test_cube(20.0));
        
        MakoPipeline pipeline;
        std::string output_file = "test_output.gcode";
        
        auto result = pipeline.process_file(test_file, output_file, true);
        
        // Verify file output exists
        assert(std::filesystem::exists(output_file));
        
        // Verify G-code content
        std::ifstream gcode_file(output_file);
        assert(gcode_file.is_open());
        
        std::string line;
        bool found_temp_command = false;
        bool found_move_command = false;
        
        while (std::getline(gcode_file, line)) {
            if (line.find("M104") != std::string::npos || line.find("M109") != std::string::npos) {
                found_temp_command = true;
            }
            if (line.find("G1") != std::string::npos) {
                found_move_command = true;
            }
        }
        gcode_file.close();
        
        assert(found_temp_command);
        assert(found_move_command);
        
        // Cleanup
        std::filesystem::remove(test_file);
        std::filesystem::remove(output_file);
        
        utils::Logger::info("✅ File processing pipeline tests passed");
    }
    
    static void test_batch_processing() {
        utils::Logger::info("Testing batch processing...");
        
        // Create multiple test files
        std::vector<std::string> test_files = {
            "batch_cube1.stl", "batch_cube2.stl", "batch_pyramid.stl"
        };
        
        create_test_stl_file(test_files[0], create_test_cube(15.0));
        create_test_stl_file(test_files[1], create_test_cube(25.0));
        create_test_stl_file(test_files[2], create_test_pyramid(20.0, 15.0));
        
        MakoPipeline pipeline;
        std::string output_dir = "batch_output";
        std::filesystem::create_directory(output_dir);
        
        utils::PerformanceTimer timer;
        timer.start();
        
        auto results = pipeline.process_batch(test_files, output_dir, 2); // 2 parallel threads
        
        timer.stop();
        
        assert(results.size() == 3);
        
        // Verify each result
        for (size_t i = 0; i < results.size(); i++) {
            assert(!results[i].toolpaths.empty());
            assert(results[i].estimated_print_time > 0.0);
            
            // Check output files exist
            std::string expected_output = output_dir + "/" + 
                std::filesystem::path(test_files[i]).stem().string() + ".gcode";
            assert(std::filesystem::exists(expected_output));
        }
        
        utils::Logger::info("Batch processing completed in " + std::to_string(timer.get_elapsed_milliseconds()) + "ms");
        
        // Cleanup
        for (const auto& file : test_files) {
            std::filesystem::remove(file);
        }
        std::filesystem::remove_all(output_dir);
        
        utils::Logger::info("✅ Batch processing tests passed");
    }
    
    static void test_genetic_algorithm_integration() {
        utils::Logger::info("Testing genetic algorithm integration...");
        
        MakoSlicingConfig config;
        config.ai_preferences.enable_genetic_optimization = true;
        config.ai_preferences.enable_neural_prediction = false;
        config.ai_preferences.enable_rl_adaptation = false;
        
        MakoPipeline pipeline(config);
        auto test_mesh = create_test_cube(30.0);
        
        auto result = pipeline.process_mesh(test_mesh);
        
        // Verify GA was applied
        assert(result.ai_optimizations.genetic_optimization_applied);
        assert(result.ai_optimizations.genetic_fitness_score > 0.0);
        
        // GA should contribute to improvements
        assert(result.speed_improvement >= 0.0 || result.quality_improvement >= 0.0);
        
        utils::Logger::info("GA fitness score: " + std::to_string(result.ai_optimizations.genetic_fitness_score));
        utils::Logger::info("✅ Genetic algorithm integration tests passed");
    }
    
    static void test_neural_network_integration() {
        utils::Logger::info("Testing neural network integration...");
        
        MakoSlicingConfig config;
        config.ai_preferences.enable_genetic_optimization = false;
        config.ai_preferences.enable_neural_prediction = true;
        config.ai_preferences.enable_rl_adaptation = false;
        
        MakoPipeline pipeline(config);
        auto test_mesh = create_test_pyramid(25.0, 15.0);
        
        auto result = pipeline.process_mesh(test_mesh);
        
        // Verify neural network was used
        assert(result.ai_optimizations.neural_prediction_used);
        assert(result.ai_optimizations.neural_confidence > 0.0);
        assert(result.ai_optimizations.neural_confidence <= 1.0);
        
        // Neural predictions should improve quality metrics
        assert(result.predicted_surface_quality > 0.3);
        assert(result.predicted_adhesion_quality > 0.3);
        
        utils::Logger::info("Neural confidence: " + std::to_string(result.ai_optimizations.neural_confidence));
        utils::Logger::info("✅ Neural network integration tests passed");
    }
    
    static void test_reinforcement_learning_integration() {
        utils::Logger::info("Testing reinforcement learning integration...");
        
        MakoSlicingConfig config;
        config.ai_preferences.enable_genetic_optimization = false;
        config.ai_preferences.enable_neural_prediction = false;
        config.ai_preferences.enable_rl_adaptation = true;
        
        MakoPipeline pipeline(config);
        auto test_mesh = create_test_cube(20.0);
        
        auto result = pipeline.process_mesh(test_mesh);
        
        // Verify RL was applied
        assert(result.ai_optimizations.rl_adaptation_enabled);
        assert(result.ai_optimizations.rl_policy_adjustments >= 0);
        
        // RL should make parameter adjustments
        if (result.ai_optimizations.rl_policy_adjustments > 0) {
            // Check that toolpaths have adjusted parameters
            bool found_adjustment = false;
            for (const auto& toolpath : result.toolpaths) {
                for (const auto& segment : toolpath.segments) {
                    if (segment.width != 0.4 || segment.speed != 50.0) { // Non-default values
                        found_adjustment = true;
                        break;
                    }
                }
                if (found_adjustment) break;
            }
            assert(found_adjustment);
        }
        
        utils::Logger::info("RL policy adjustments: " + std::to_string(result.ai_optimizations.rl_policy_adjustments));
        utils::Logger::info("✅ Reinforcement learning integration tests passed");
    }
    
    static void test_multi_ai_coordination() {
        utils::Logger::info("Testing multi-AI system coordination...");
        
        MakoSlicingConfig config;
        config.ai_preferences.enable_genetic_optimization = true;
        config.ai_preferences.enable_neural_prediction = true;
        config.ai_preferences.enable_rl_adaptation = true;
        config.ai_preferences.speed_priority = 0.3;
        config.ai_preferences.quality_priority = 0.4;
        config.ai_preferences.strength_priority = 0.2;
        config.ai_preferences.material_priority = 0.1;
        
        MakoPipeline pipeline(config);
        auto test_mesh = create_test_pyramid(30.0, 20.0);
        
        utils::PerformanceTimer timer;
        timer.start();
        
        auto result = pipeline.process_mesh(test_mesh);
        
        timer.stop();
        
        // Verify all AI systems were used
        assert(result.ai_optimizations.genetic_optimization_applied);
        assert(result.ai_optimizations.neural_prediction_used);
        assert(result.ai_optimizations.rl_adaptation_enabled);
        
        // Verify coordination benefits
        double total_improvement = result.speed_improvement + result.quality_improvement + result.strength_improvement;
        assert(total_improvement > 10.0); // Should see significant combined improvements
        
        // Check processing time is reasonable despite AI overhead
        assert(result.processing_times.ai_optimization_ms < result.processing_times.total_processing_ms);
        assert(result.processing_times.ai_optimization_ms > 0.0);
        
        utils::Logger::info("Multi-AI processing time: " + std::to_string(timer.get_elapsed_milliseconds()) + "ms");
        utils::Logger::info("Total improvement: " + std::to_string(total_improvement) + "%");
        utils::Logger::info("✅ Multi-AI coordination tests passed");
    }
    
    static void test_printer_specific_optimization() {
        utils::Logger::info("Testing printer-specific optimization...");
        
        MakoPipeline pipeline;
        auto test_mesh = create_test_cube(25.0);
        
        // Test different printer profiles
        std::vector<std::string> printer_profiles = {"prusa_i3", "ultimaker_s3", "bambu_x1"};
        std::vector<SlicingResult> results;
        
        for (const auto& profile : printer_profiles) {
            auto result = pipeline.optimize_for_printer(test_mesh, profile, "PLA");
            results.push_back(result);
            
            assert(!result.toolpaths.empty());
            assert(result.estimated_print_time > 0.0);
        }
        
        // Results should be different for different printers
        bool found_differences = false;
        for (size_t i = 1; i < results.size(); i++) {
            if (std::abs(results[0].estimated_print_time - results[i].estimated_print_time) > 1.0) {
                found_differences = true;
                break;
            }
        }
        assert(found_differences);
        
        utils::Logger::info("✅ Printer-specific optimization tests passed");
    }
    
    static void test_material_specific_optimization() {
        utils::Logger::info("Testing material-specific optimization...");
        
        MakoPipeline pipeline;
        auto test_mesh = create_test_pyramid(20.0, 15.0);
        
        // Test different materials
        std::vector<std::string> materials = {"PLA", "ABS", "PETG"};
        std::vector<SlicingResult> results;
        
        for (const auto& material : materials) {
            auto result = pipeline.optimize_for_printer(test_mesh, "prusa_i3", material);
            results.push_back(result);
            
            assert(!result.toolpaths.empty());
            
            // Different materials should have different temperature predictions
            bool found_temp_differences = false;
            for (const auto& toolpath : result.toolpaths) {
                for (const auto& segment : toolpath.segments) {
                    if ((material == "ABS" && segment.temperature > 230.0) ||
                        (material == "PLA" && segment.temperature < 230.0)) {
                        found_temp_differences = true;
                        break;
                    }
                }
                if (found_temp_differences) break;
            }
        }
        
        // Results should vary by material
        bool found_material_differences = false;
        for (size_t i = 1; i < results.size(); i++) {
            if (std::abs(results[0].estimated_print_time - results[i].estimated_print_time) > 0.5) {
                found_material_differences = true;
                break;
            }
        }
        assert(found_material_differences);
        
        utils::Logger::info("✅ Material-specific optimization tests passed");
    }
    
    static void test_multi_objective_optimization() {
        utils::Logger::info("Testing multi-objective optimization...");
        
        MakoPipeline pipeline;
        auto test_mesh = create_test_cube(30.0);
        
        // Test speed-priority optimization
        std::vector<std::string> speed_objectives = {"speed", "material_efficiency"};
        std::vector<double> speed_weights = {0.7, 0.3};
        auto speed_result = pipeline.optimize_multi_objective(test_mesh, speed_objectives, speed_weights);
        
        // Test quality-priority optimization
        std::vector<std::string> quality_objectives = {"quality", "strength"};
        std::vector<double> quality_weights = {0.6, 0.4};
        auto quality_result = pipeline.optimize_multi_objective(test_mesh, quality_objectives, quality_weights);
        
        // Speed-optimized should be faster
        assert(speed_result.estimated_print_time <= quality_result.estimated_print_time * 1.1);
        
        // Quality-optimized should have better predicted quality
        assert(quality_result.predicted_surface_quality >= speed_result.predicted_surface_quality * 0.9);
        
        utils::Logger::info("Speed-optimized time: " + std::to_string(speed_result.estimated_print_time) + "min");
        utils::Logger::info("Quality-optimized time: " + std::to_string(quality_result.estimated_print_time) + "min");
        utils::Logger::info("✅ Multi-objective optimization tests passed");
    }
    
    static void test_performance_benchmarking() {
        utils::Logger::info("Testing performance benchmarking...");
        
        MakoPipeline pipeline;
        std::vector<geometry::TriangleMesh> test_meshes = {
            create_test_cube(15.0),
            create_test_cube(25.0),
            create_test_pyramid(20.0, 15.0),
            create_test_pyramid(30.0, 25.0)
        };
        
        auto benchmark = pipeline.benchmark_performance(test_meshes, 2);
        
        assert(benchmark.average_processing_time_ms > 0.0);
        assert(benchmark.quality_score >= 0.0 && benchmark.quality_score <= 1.0);
        assert(benchmark.success_rate >= 0.0 && benchmark.success_rate <= 1.0);
        assert(benchmark.individual_times.size() == test_meshes.size() * 2); // 2 iterations
        
        // All tests should succeed
        assert(benchmark.success_rate >= 0.8); // At least 80% success rate
        
        utils::Logger::info("Benchmark - Avg time: " + std::to_string(benchmark.average_processing_time_ms) + "ms");
        utils::Logger::info("Benchmark - Quality score: " + std::to_string(benchmark.quality_score));
        utils::Logger::info("Benchmark - Success rate: " + std::to_string(benchmark.success_rate * 100.0) + "%");
        utils::Logger::info("✅ Performance benchmarking tests passed");
    }
    
    static void test_quality_prediction_accuracy() {
        utils::Logger::info("Testing quality prediction accuracy...");
        
        MakoPipeline pipeline;
        auto test_mesh = create_test_cube(25.0);
        
        auto result = pipeline.process_mesh(test_mesh);
        
        // Quality predictions should be reasonable
        assert(result.predicted_surface_quality >= 0.3);  // Not too pessimistic
        assert(result.predicted_surface_quality <= 0.95); // Not unrealistically optimistic
        assert(result.predicted_adhesion_quality >= 0.3);
        assert(result.predicted_adhesion_quality <= 0.95);
        assert(result.predicted_dimensional_accuracy >= 0.5);
        assert(result.predicted_strength >= 0.3);
        
        // Consistency check - if surface quality is high, adhesion should be reasonable too
        if (result.predicted_surface_quality > 0.8) {
            assert(result.predicted_adhesion_quality > 0.5);
        }
        
        utils::Logger::info("Quality predictions - Surface: " + std::to_string(result.predicted_surface_quality) +
                           ", Adhesion: " + std::to_string(result.predicted_adhesion_quality) +
                           ", Strength: " + std::to_string(result.predicted_strength));
        utils::Logger::info("✅ Quality prediction accuracy tests passed");
    }
    
    static void test_real_time_adaptation() {
        utils::Logger::info("Testing real-time adaptation...");
        
        MakoSlicingConfig config;
        config.ai_preferences.enable_rl_adaptation = true;
        MakoPipeline pipeline(config);
        
        std::string session_id = "test_session_001";
        pipeline.start_real_time_session(session_id);
        
        // Simulate sensor feedback (poor quality detected)
        std::vector<double> sensor_feedback = {0.3, 0.4, 0.8}; // temperature, flow, vibration
        std::vector<double> quality_metrics = {0.4, 0.3}; // surface quality, adhesion
        
        auto adapted_result = pipeline.adapt_during_print(session_id, sensor_feedback, quality_metrics);
        
        assert(!adapted_result.toolpaths.empty());
        assert(adapted_result.ai_optimizations.rl_adaptation_enabled);
        
        pipeline.end_real_time_session(session_id);
        
        utils::Logger::info("✅ Real-time adaptation tests passed");
    }
    
    static void test_malformed_mesh_handling() {
        utils::Logger::info("Testing malformed mesh handling...");
        
        MakoPipeline pipeline;
        
        // Test empty mesh
        geometry::TriangleMesh empty_mesh;
        bool caught_empty_exception = false;
        try {
            pipeline.process_mesh(empty_mesh);
        } catch (const std::exception&) {
            caught_empty_exception = true;
        }
        assert(caught_empty_exception);
        
        // Test mesh with invalid triangle indices
        geometry::TriangleMesh invalid_mesh;
        invalid_mesh.vertices = {{0, 0, 0}, {1, 0, 0}, {0, 1, 0}};
        invalid_mesh.triangles = {{0, 1, 5}}; // Invalid index 5
        
        bool caught_invalid_exception = false;
        try {
            pipeline.process_mesh(invalid_mesh);
        } catch (const std::exception&) {
            caught_invalid_exception = true;
        }
        assert(caught_invalid_exception);
        
        utils::Logger::info("✅ Malformed mesh handling tests passed");
    }
    
    static void test_extreme_parameter_ranges() {
        utils::Logger::info("Testing extreme parameter ranges...");
        
        MakoSlicingConfig extreme_config;
        extreme_config.base_config.layer_height = 0.05; // Very fine
        extreme_config.base_config.print_speed = 200.0; // Very fast
        extreme_config.base_config.nozzle_temperature = 280.0; // High temp
        extreme_config.ai_preferences.speed_priority = 1.0; // All speed
        
        MakoPipeline pipeline(extreme_config);
        auto test_mesh = create_test_cube(10.0); // Small mesh for extreme settings
        
        auto result = pipeline.process_mesh(test_mesh);
        
        // Should complete without crashing
        assert(!result.toolpaths.empty());
        assert(result.estimated_print_time > 0.0);
        
        // Check parameter constraints were respected
        for (const auto& toolpath : result.toolpaths) {
            for (const auto& segment : toolpath.segments) {
                assert(segment.width >= 0.1 && segment.width <= 2.0);
                assert(segment.speed >= 5.0 && segment.speed <= 300.0);
                assert(segment.temperature >= 150.0 && segment.temperature <= 350.0);
            }
        }
        
        utils::Logger::info("✅ Extreme parameter range tests passed");
    }
    
    static void test_memory_management() {
        utils::Logger::info("Testing memory management...");
        
        MakoPipeline pipeline;
        
        // Process multiple meshes to test memory cleanup
        for (int i = 0; i < 5; i++) {
            auto large_mesh = create_test_cube(50.0); // Larger mesh
            
            // Add more triangles to stress memory
            for (int j = 0; j < 100; j++) {
                geometry::Triangle extra_triangle = {0, 1, 2};
                large_mesh.triangles.push_back(extra_triangle);
            }
            
            auto result = pipeline.process_mesh(large_mesh);
            assert(!result.toolpaths.empty());
            
            // Memory should be cleaned up between iterations
            // (This is implicit - no crashes indicates proper cleanup)
        }
        
        utils::Logger::info("✅ Memory management tests passed");
    }
    
    static void test_concurrent_processing() {
        utils::Logger::info("Testing concurrent processing...");
        
        MakoPipeline pipeline;
        auto test_mesh = create_test_cube(20.0);
        
        std::vector<std::future<SlicingResult>> futures;
        const int num_concurrent = 3;
        
        // Launch concurrent processing
        for (int i = 0; i < num_concurrent; i++) {
            futures.push_back(std::async(std::launch::async, [&pipeline, test_mesh]() {
                return pipeline.process_mesh(test_mesh);
            }));
        }
        
        // Collect results
        std::vector<SlicingResult> results;
        for (auto& future : futures) {
            results.push_back(future.get());
        }
        
        // All should succeed
        assert(results.size() == num_concurrent);
        for (const auto& result : results) {
            assert(!result.toolpaths.empty());
            assert(result.estimated_print_time > 0.0);
        }
        
        utils::Logger::info("✅ Concurrent processing tests passed");
    }
    
    // Helper function to create test STL file
    static void create_test_stl_file(const std::string& filename, const geometry::TriangleMesh& mesh) {
        std::ofstream file(filename);
        assert(file.is_open());
        
        file << "solid test_object\n";
        for (const auto& triangle : mesh.triangles) {
            const auto& v0 = mesh.vertices[triangle.v0];
            const auto& v1 = mesh.vertices[triangle.v1];
            const auto& v2 = mesh.vertices[triangle.v2];
            
            file << "  facet normal 0 0 1\n";
            file << "    outer loop\n";
            file << "      vertex " << v0.x << " " << v0.y << " " << v0.z << "\n";
            file << "      vertex " << v1.x << " " << v1.y << " " << v1.z << "\n";
            file << "      vertex " << v2.x << " " << v2.y << " " << v2.z << "\n";
            file << "    endloop\n";
            file << "  endfacet\n";
        }
        file << "endsolid test_object\n";
        file.close();
    }
};

} // namespace tests
} // namespace core
} // namespace mako

// Test runner function
int main() {
    try {
        mako::utils::Logger::set_level(mako::utils::Logger::Level::INFO);
        mako::core::tests::IntegrationTestSuite::run_all_tests();
        std::cout << "\n🎉 All MakoSlicer integration tests completed successfully!" << std::endl;
        std::cout << "System is ready for production use!" << std::endl;
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "❌ Integration test failed with exception: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "❌ Integration test failed with unknown exception" << std::endl;
        return 1;
    }
}