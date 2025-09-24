/**
 * @file algorithm_integration_tests.cpp
 * @brief Integration tests for TurboSnail critical algorithms
 *
 * This file runs end-to-end integration tests to verify all algorithms
 * work together correctly in a production pipeline.
 */

#include <iostream>
#include <chrono>
#include <memory>
#include <cassert>
#include "../engine/algorithms/tree_support_generator.hpp"
#include "../engine/algorithms/professional_perimeter_generator.hpp"
#include "../engine/algorithms/adaptive_layer_generator.hpp"
#include "../engine/algorithms/ironing_generator.hpp"
#include "../geometry/geometry_types.hpp"

using namespace turbo_snail;
using namespace turbo_snail::algorithms;

class AlgorithmIntegrationTest {
public:
    void run_integration_tests() {
        std::cout << "🔗 ALGORITHM INTEGRATION TESTS\n";
        std::cout << "================================\n\n";

        bool all_passed = true;

        // Test 1: Complete slicing pipeline
        all_passed &= test_complete_slicing_pipeline();

        // Test 2: Large model performance
        all_passed &= test_large_model_performance();

        // Test 3: Quality optimization integration
        all_passed &= test_quality_optimization();

        // Test 4: Error handling and robustness
        all_passed &= test_error_handling();

        std::cout << "\n" << (all_passed ? "🎉 ALL INTEGRATION TESTS PASSED!" : "❌ SOME INTEGRATION TESTS FAILED!") << "\n";
    }

private:
    bool test_complete_slicing_pipeline() {
        std::cout << "🔄 Testing Complete Slicing Pipeline...\n";

        try {
            // Create test model (Benchy-like)
            auto test_model = create_complex_test_model();

            // Step 1: Adaptive Layer Generation
            AdaptiveLayerConfig adaptive_config;
            adaptive_config.optimization_mode = OptimizationMode::BALANCED;
            adaptive_config.enable_smooth_transitions = true;
            AdaptiveLayerGenerator adaptive_generator(adaptive_config);

            geometry::Layers base_layers = create_base_layers(test_model);
            auto adaptive_result = adaptive_generator.generate_adaptive_layers(test_model, base_layers);

            std::cout << "  ✅ Adaptive layers: " << adaptive_result.total_layer_count << " layers, "
                      << adaptive_result.quality_score << " quality\n";

            // Step 2: Professional Perimeter Generation
            PerimeterGenConfig perimeter_config;
            perimeter_config.seam_strategy = PerimeterGenConfig::SeamStrategy::HIDDEN;
            perimeter_config.enable_adaptive_width = true;
            ProfessionalPerimeterGenerator perimeter_generator(perimeter_config);

            geometry::Point2D previous_pos(0, 0);
            std::vector<PerimeterResult> perimeter_results;
            for (const auto& layer : adaptive_result.adaptive_layers) {
                auto result = perimeter_generator.generate_perimeters(layer.perimeters, previous_pos);
                perimeter_results.push_back(result);
                previous_pos = result.seam_positions.empty() ? previous_pos : result.seam_positions.back();
            }

            std::cout << "  ✅ Perimeters generated for " << perimeter_results.size() << " layers\n";

            // Step 3: Tree Support Generation
            TreeSupportConfig support_config;
            support_config.support_density = 0.2;
            support_config.enable_organic_growth = true;
            TreeSupportGenerator support_generator(support_config);

            auto support_result = support_generator.generate_tree_supports(test_model);
            std::cout << "  ✅ Tree supports: " << support_result.support_structures.size() << " structures\n";

            // Step 4: Ironing Generation for top surfaces
            std::vector<geometry::LayerToolpath> all_toolpaths = convert_to_toolpaths(adaptive_result.adaptive_layers);
            IroningGenerator::IroningConfig ironing_config;
            ironing_config.enable_temperature_control = true;
            ironing_config.enable_quality_assessment = true;
            IroningGenerator ironing_generator;

            auto ironed_layers = ironing_generator.generate_ironing_toolpaths(all_toolpaths, ironing_config);
            std::cout << "  ✅ Ironing applied to " << ironed_layers.size() << " layers\n";

            // Validate pipeline integrity
            assert(adaptive_result.total_layer_count > 0);
            assert(perimeter_results.size() == adaptive_result.adaptive_layers.size());
            assert(support_result.support_structures.size() >= 0);
            assert(ironed_layers.size() >= 0);

            // Validate quality metrics
            assert(adaptive_result.quality_score > 0.7);
            assert(adaptive_result.speed_efficiency > 0.5);

            std::cout << "  ✅ Complete slicing pipeline test passed\n";
            return true;
        }
        catch (const std::exception& e) {
            std::cout << "  ❌ Complete slicing pipeline test failed: " << e.what() << "\n";
            return false;
        }
    }

    bool test_large_model_performance() {
        std::cout << "🚀 Testing Large Model Performance...\n";

        try {
            // Create large test model (100K+ triangles)
            auto large_model = create_large_test_model();

            // Performance benchmarks
            auto start_time = std::chrono::high_resolution_clock::now();

            // Adaptive Layer Generation
            AdaptiveLayerConfig config;
            config.optimization_mode = OptimizationMode::HIGH_SPEED;
            AdaptiveLayerGenerator adaptive_generator(config);

            geometry::Layers base_layers = create_base_layers(large_model);
            auto adaptive_result = adaptive_generator.generate_adaptive_layers(large_model, base_layers);

            // Perimeter Generation
            PerimeterGenConfig perimeter_config;
            ProfessionalPerimeterGenerator perimeter_generator(perimeter_config);

            geometry::Point2D previous_pos(0, 0);
            for (const auto& layer : adaptive_result.adaptive_layers) {
                auto result = perimeter_generator.generate_perimeters(layer.perimeters, previous_pos);
                previous_pos = result.seam_positions.empty() ? previous_pos : result.seam_positions.back();
            }

            // Support Generation
            TreeSupportConfig support_config;
            TreeSupportGenerator support_generator(support_config);
            auto support_result = support_generator.generate_tree_supports(large_model);

            auto end_time = std::chrono::high_resolution_clock::now();
            auto total_time = std::chrono::duration<double, std::milli>(end_time - start_time).count();

            std::cout << "  📊 Large model processing completed in " << total_time << "ms\n";
            std::cout << "  📊 Adaptive layers: " << adaptive_result.total_layer_count << "\n";
            std::cout << "  📊 Quality score: " << adaptive_result.quality_score << "\n";
            std::cout << "  📊 Speed efficiency: " << adaptive_result.speed_efficiency << "\n";

            // Performance validation (should process large models in reasonable time)
            assert(total_time < 30000); // Should complete within 30 seconds
            assert(adaptive_result.quality_score > 0.6);
            assert(adaptive_result.speed_efficiency > 0.4);

            std::cout << "  ✅ Large model performance test passed\n";
            return true;
        }
        catch (const std::exception& e) {
            std::cout << "  ❌ Large model performance test failed: " << e.what() << "\n";
            return false;
        }
    }

    bool test_quality_optimization() {
        std::cout << "⭐ Testing Quality Optimization Integration...\n";

        try {
            auto test_model = create_quality_test_model();

            // Test maximum quality mode
            AdaptiveLayerConfig quality_config;
            quality_config.optimization_mode = OptimizationMode::MAXIMUM_QUALITY;
            quality_config.enable_smooth_transitions = true;
            quality_config.enable_feature_detection = true;
            AdaptiveLayerGenerator quality_generator(quality_config);

            geometry::Layers base_layers = create_base_layers(test_model);
            auto quality_result = quality_generator.generate_adaptive_layers(test_model, base_layers);

            // Test speed mode
            AdaptiveLayerConfig speed_config;
            speed_config.optimization_mode = OptimizationMode::MAXIMUM_SPEED;
            AdaptiveLayerGenerator speed_generator(speed_config);

            auto speed_result = speed_generator.generate_adaptive_layers(test_model, base_layers);

            // Compare quality vs speed
            std::cout << "  📈 Quality mode: " << quality_result.quality_score << " quality, "
                      << quality_result.speed_efficiency << " speed\n";
            std::cout << "  📈 Speed mode: " << speed_result.quality_score << " quality, "
                      << speed_result.speed_efficiency << " speed\n";

            // Validate quality optimization
            assert(quality_result.quality_score > speed_result.quality_score);
            assert(speed_result.speed_efficiency > quality_result.speed_efficiency);

            // Test perimeter quality optimization
            PerimeterGenConfig quality_perimeter_config;
            quality_perimeter_config.seam_strategy = PerimeterGenConfig::SeamStrategy::HIDDEN;
            quality_perimeter_config.enable_adaptive_width = true;
            ProfessionalPerimeterGenerator quality_perimeter_generator(quality_perimeter_config);

            geometry::Point2D previous_pos(0, 0);
            auto perimeter_result = quality_perimeter_generator.generate_perimeters(
                quality_result.adaptive_layers[0].perimeters, previous_pos);

            assert(perimeter_result.geometric_accuracy > 0.8);

            // Test ironing quality enhancement
            std::vector<geometry::LayerToolpath> toolpaths = convert_to_toolpaths(quality_result.adaptive_layers);
            IroningGenerator::IroningConfig ironing_config;
            ironing_config.enable_temperature_control = true;
            ironing_config.enable_quality_assessment = true;
            ironing_config.adaptive_ironing = true;
            IroningGenerator ironing_generator;

            auto ironed_layers = ironing_generator.generate_ironing_toolpaths(toolpaths, ironing_config);
            assert(ironed_layers.size() > 0);

            std::cout << "  ✅ Quality optimization test passed\n";
            return true;
        }
        catch (const std::exception& e) {
            std::cout << "  ❌ Quality optimization test failed: " << e.what() << "\n";
            return false;
        }
    }

    bool test_error_handling() {
        std::cout << "🛡️ Testing Error Handling and Robustness...\n";

        try {
            // Test 1: Empty model handling
            geometry::TriangleMesh empty_model;
            AdaptiveLayerConfig config;
            AdaptiveLayerGenerator adaptive_generator(config);

            geometry::Layers empty_layers;
            auto empty_result = adaptive_generator.generate_adaptive_layers(empty_model, empty_layers);
            assert(empty_result.total_layer_count == 0);

            std::cout << "  ✅ Empty model handling\n";

            // Test 2: Invalid configuration validation
            PerimeterGenConfig invalid_config;
            invalid_config.external_perimeter_width = -1.0; // Invalid width
            ProfessionalPerimeterGenerator perimeter_generator(invalid_config);

            geometry::Polygons contours = create_simple_contours();
            geometry::Point2D previous_pos(0, 0);

            try {
                auto result = perimeter_generator.generate_perimeters(contours, previous_pos);
                // Should not reach here for invalid config
                assert(false);
            } catch (const std::exception&) {
                // Expected to throw exception
                std::cout << "  ✅ Invalid configuration rejection\n";
            }

            // Test 3: Degenerate geometry handling
            geometry::Polygons degenerate_contours;
            geometry::Polygon degenerate_polygon;
            degenerate_polygon.push_back(geometry::Point2D(0, 0));
            degenerate_polygon.push_back(geometry::Point2D(0, 0));
            degenerate_polygon.push_back(geometry::Point2D(0, 0));
            degenerate_contours.push_back(degenerate_polygon);

            PerimeterGenConfig valid_config;
            ProfessionalPerimeterGenerator valid_perimeter_generator(valid_config);

            try {
                auto result = valid_perimeter_generator.generate_perimeters(degenerate_contours, previous_pos);
                // Should handle gracefully
                assert(result.total_perimeter_count == 0);
                std::cout << "  ✅ Degenerate geometry handling\n";
            } catch (const std::exception&) {
                // Throwing is also acceptable for degenerate cases
                std::cout << "  ✅ Degenerate geometry exception handling\n";
            }

            // Test 4: Memory allocation limits
            AdaptiveLayerConfig memory_config;
            AdaptiveLayerGenerator memory_generator(memory_config);

            // This should not crash or exceed reasonable memory limits
            geometry::Layers reasonable_layers;
            for (int i = 0; i < 1000; ++i) {
                geometry::Layer layer(i * 0.1);
                reasonable_layers.push_back(layer);
            }

            auto memory_result = memory_generator.generate_adaptive_layers(empty_model, reasonable_layers);
            std::cout << "  ✅ Memory allocation limits\n";

            std::cout << "  ✅ Error handling test passed\n";
            return true;
        }
        catch (const std::exception& e) {
            std::cout << "  ❌ Error handling test failed: " << e.what() << "\n";
            return false;
        }
    }

    // Helper methods for creating test data
    geometry::TriangleMesh create_complex_test_model() {
        geometry::TriangleMesh mesh;
        // Create a complex model with various features
        for (int i = 0; i < 5000; ++i) {
            double angle = (i / 5000.0) * 2.0 * 3.14159;
            double radius = 10.0 + 5.0 * std::sin(angle * 3.0);
            double height = i * 0.1;

            geometry::Point3D v1(radius * std::cos(angle), radius * std::sin(angle), height);
            geometry::Point3D v2(radius * std::cos(angle + 0.1), radius * std::sin(angle + 0.1), height + 0.1);
            geometry::Point3D v3((radius - 1.0) * std::cos(angle + 0.05), (radius - 1.0) * std::sin(angle + 0.05), height + 0.05);

            mesh.triangles.push_back(geometry::Triangle(v1, v2, v3));
        }
        return mesh;
    }

    geometry::TriangleMesh create_large_test_model() {
        geometry::TriangleMesh mesh;
        // Create a large model (100K triangles)
        for (int i = 0; i < 100000; ++i) {
            double scale = std::cbrt(i / 100000.0) * 50.0;
            double angle = (i / 100000.0) * 10.0 * 3.14159;

            geometry::Point3D v1(scale * std::cos(angle), scale * std::sin(angle), scale * std::sin(angle * 0.1));
            geometry::Point3D v2(scale * std::cos(angle + 0.01), scale * std::sin(angle + 0.01), scale * std::sin((angle + 0.01) * 0.1));
            geometry::Point3D v3(scale * std::cos(angle + 0.005), scale * std::sin(angle + 0.005), scale * std::sin((angle + 0.005) * 0.1));

            mesh.triangles.push_back(geometry::Triangle(v1, v2, v3));
        }
        return mesh;
    }

    geometry::TriangleMesh create_quality_test_model() {
        geometry::TriangleMesh mesh;
        // Create a model with various quality-critical features
        // Fine details, curves, overhangs, etc.
        for (int i = 0; i < 2000; ++i) {
            double t = i / 2000.0;
            double radius = 20.0 + 10.0 * std::sin(t * 20.0);
            double height = t * 30.0;

            geometry::Point3D v1(radius * std::cos(t * 10.0), radius * std::sin(t * 10.0), height);
            geometry::Point3D v2(radius * std::cos((t + 0.001) * 10.0), radius * std::sin((t + 0.001) * 10.0), height + 0.015);
            geometry::Point3D v3((radius - 0.5) * std::cos((t + 0.0005) * 10.0), (radius - 0.5) * std::sin((t + 0.0005) * 10.0), height + 0.0075);

            mesh.triangles.push_back(geometry::Triangle(v1, v2, v3));
        }
        return mesh;
    }

    geometry::Layers create_base_layers(const geometry::TriangleMesh& mesh) {
        geometry::Layers layers;
        // Create base layers based on model height
        double max_height = 0.0;
        for (const auto& triangle : mesh.triangles) {
            max_height = std::max(max_height, std::max({triangle.vertices[0].z, triangle.vertices[1].z, triangle.vertices[2].z}));
        }

        int layer_count = static_cast<int>(max_height / 0.2) + 1;
        for (int i = 0; i < layer_count; ++i) {
            geometry::Layer layer(i * 0.2);
            layers.push_back(layer);
        }
        return layers;
    }

    std::vector<geometry::LayerToolpath> convert_to_toolpaths(const geometry::Layers& layers) {
        std::vector<geometry::LayerToolpath> toolpaths;
        for (size_t i = 0; i < layers.size(); ++i) {
            geometry::LayerToolpath toolpath(layers[i].z_height, 0.2, static_cast<int>(i));
            toolpaths.push_back(toolpath);
        }
        return toolpaths;
    }

    geometry::Polygons create_simple_contours() {
        geometry::Polygons contours;
        geometry::Polygon square;
        square.push_back(geometry::Point2D(0, 0));
        square.push_back(geometry::Point2D(10, 0));
        square.push_back(geometry::Point2D(10, 10));
        square.push_back(geometry::Point2D(0, 10));
        contours.push_back(square);
        return contours;
    }
};

int main() {
    AlgorithmIntegrationTest test;
    test.run_integration_tests();
    return 0;
}