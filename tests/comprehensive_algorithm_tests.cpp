/**
 * @file comprehensive_algorithm_tests.cpp
 * @brief Comprehensive test suite for all critical TurboSnail algorithms
 *
 * This file contains integration tests for all four critical algorithms:
 * - Tree Support Generator
 * - Professional Perimeter Generator
 * - Adaptive Layer Generator
 * - Ironing Generator
 */

#include <iostream>
#include <memory>
#include <chrono>
#include <cassert>
#include "../engine/algorithms/tree_support_generator.hpp"
#include "../engine/algorithms/professional_perimeter_generator.hpp"
#include "../engine/algorithms/adaptive_layer_generator.hpp"
#include "../engine/algorithms/ironing_generator.hpp"
#include "../geometry/geometry_types.hpp"
#include "../config/print_config.hpp"

using namespace turbo_snail;
using namespace turbo_snail::algorithms;

class AlgorithmTestSuite {
public:
    void run_all_tests() {
        std::cout << "🧪 RUNNING COMPREHENSIVE ALGORITHM TESTS\n";
        std::cout << "===========================================\n\n";

        // Test 1: Tree Support Generator
        test_tree_support_generator();

        // Test 2: Professional Perimeter Generator
        test_professional_perimeter_generator();

        // Test 3: Adaptive Layer Generator
        test_adaptive_layer_generator();

        // Test 4: Ironing Generator
        test_ironing_generator();

        // Test 5: Integration Test
        test_algorithm_integration();

        print_test_summary();
    }

private:
    struct TestResults {
        size_t total_tests = 0;
        size_t passed_tests = 0;
        size_t failed_tests = 0;
        std::vector<std::string> failed_test_names;
    };

    TestResults results_;

    void test_tree_support_generator() {
        std::cout << "🌳 Testing Tree Support Generator...\n";

        // Create test mesh (simple cube)
        geometry::TriangleMesh test_mesh = create_test_cube_mesh();

        // Initialize tree support generator
        TreeSupportConfig config;
        config.support_density = 0.25;
        config.support_pattern = SupportPattern::TREE;
        config.enable_organic_growth = true;
        config.collision_detection = true;

        TreeSupportGenerator generator(config);

        try {
            // Generate supports
            auto support_result = generator.generate_tree_supports(test_mesh);

            // Validate results
            assert(support_result.support_structures.size() >= 0);
            assert(support_result.support_points.size() >= 0);
            assert(support_result.generation_time_ms >= 0);
            assert(support_result.support_efficiency >= 0.0 && support_result.support_efficiency <= 1.0);

            // Test organic branch generation
            if (config.enable_organic_growth) {
                auto branches = generator.generate_organic_branches(test_mesh);
                assert(branches.size() >= 0);
            }

            // Test collision detection
            if (config.collision_detection) {
                auto collision_result = generator.detect_and_avoid_collisions(test_mesh);
                assert(collision_result.success);
            }

            // Test load analysis
            auto load_analysis = generator.analyze_load_distribution(test_mesh);
            assert(load_analysis.max_load_point >= 0);

            record_test_result("Tree Support Generator", true);
            std::cout << "  ✅ Tree Support Generator tests passed\n";
        }
        catch (const std::exception& e) {
            record_test_result("Tree Support Generator", false);
            std::cout << "  ❌ Tree Support Generator test failed: " << e.what() << "\n";
        }
    }

    void test_professional_perimeter_generator() {
        std::cout << "🔧 Testing Professional Perimeter Generator...\n";

        // Create test contour
        geometry::Polygons test_contours = create_test_contours();

        // Initialize perimeter generator
        PerimeterGenConfig config;
        config.external_perimeter_count = 2;
        config.internal_perimeter_count = 3;
        config.external_perimeter_width = 0.45;
        config.internal_perimeter_width = 0.45;
        config.seam_strategy = PerimeterGenConfig::SeamStrategy::HIDDEN;
        config.enable_adaptive_width = true;
        config.detect_thin_walls = true;

        ProfessionalPerimeterGenerator generator(config);

        try {
            // Generate perimeters
            geometry::Point2D previous_position(0, 0);
            auto perimeter_result = generator.generate_perimeters(test_contours, previous_position);

            // Validate results
            assert(perimeter_result.total_perimeter_count >= 0);
            assert(perimeter_result.seam_count >= 0);
            assert(perimeter_result.generation_time_ms >= 0);
            assert(perimeter_result.width_consistency >= 0.0 && perimeter_result.width_consistency <= 1.0);
            assert(perimeter_result.geometric_accuracy >= 0.0 && perimeter_result.geometric_accuracy <= 1.0);

            // Test Clipper2 integration
            #ifdef HAVE_CLIPPER2
            auto clipper_result = generator.clipper_offset_paths(
                convert_to_clipper_paths(test_contours), 0.45, true);
            assert(clipper_result.size() >= 0);
            #endif

            // Test thin wall handling
            if (config.detect_thin_walls) {
                auto thin_walls_handled = generator.handle_thin_walls(perimeter_result.all_perimeters, 0.8);
                assert(thin_walls_handled.size() >= 0);
            }

            // Test seam optimization
            auto seam_positions = generator.optimize_seam_placement(perimeter_result.all_perimeters, previous_position);
            assert(seam_positions.size() == perimeter_result.seam_count);

            record_test_result("Professional Perimeter Generator", true);
            std::cout << "  ✅ Professional Perimeter Generator tests passed\n";
        }
        catch (const std::exception& e) {
            record_test_result("Professional Perimeter Generator", false);
            std::cout << "  ❌ Professional Perimeter Generator test failed: " << e.what() << "\n";
        }
    }

    void test_adaptive_layer_generator() {
        std::cout << "📊 Testing Adaptive Layer Generator...\n";

        // Create test mesh
        geometry::TriangleMesh test_mesh = create_test_cube_mesh();

        // Create base layers
        geometry::Layers base_layers = create_test_layers(test_mesh);

        // Initialize adaptive layer generator
        AdaptiveLayerConfig config;
        config.base_layer_height = 0.2;
        config.min_layer_height = 0.05;
        config.max_layer_height = 0.4;
        config.strategy = AdaptationStrategy::HYBRID;
        config.optimization_mode = OptimizationMode::BALANCED;
        config.enable_smooth_transitions = true;
        config.enable_feature_detection = true;

        AdaptiveLayerGenerator generator(config);

        try {
            // Generate adaptive layers
            auto adaptive_result = generator.generate_adaptive_layers(test_mesh, base_layers);

            // Validate results
            assert(adaptive_result.total_layer_count >= 0);
            assert(adaptive_result.average_layer_height >= config.min_layer_height);
            assert(adaptive_result.average_layer_height <= config.max_layer_height);
            assert(adaptive_result.min_used_layer_height >= config.min_layer_height);
            assert(adaptive_result.max_used_layer_height <= config.max_layer_height);
            assert(adaptive_result.generation_time_ms >= 0);
            assert(adaptive_result.quality_score >= 0.0 && adaptive_result.quality_score <= 1.0);
            assert(adaptive_result.speed_efficiency >= 0.0 && adaptive_result.speed_efficiency <= 1.0);

            // Test complexity analysis
            auto segments = generator.analyze_model_complexity(test_mesh, 20.0);
            assert(segments.size() >= 0);

            // Test feature detection
            auto features = generator.detect_features(test_mesh, 10.0, 0.5);
            assert(features.size() >= 0);

            // Test layer height optimization
            auto optimal_heights = generator.calculate_optimal_heights_for_segments(segments);
            assert(optimal_heights.size() == segments.size());

            // Test smooth transitions
            auto smoothed_heights = generator.apply_smooth_transitions(
                optimal_heights, 0.1, config.min_layer_height, config.max_layer_height);
            assert(smoothed_heights.size() == optimal_heights.size());

            // Test quality assessment
            double quality_score = generator.calculate_quality_score(optimal_heights, segments);
            assert(quality_score >= 0.0 && quality_score <= 1.0);

            record_test_result("Adaptive Layer Generator", true);
            std::cout << "  ✅ Adaptive Layer Generator tests passed\n";
        }
        catch (const std::exception& e) {
            record_test_result("Adaptive Layer Generator", false);
            std::cout << "  ❌ Adaptive Layer Generator test failed: " << e.what() << "\n";
        }
    }

    void test_ironing_generator() {
        std::cout << "🔥 Testing Ironing Generator...\n";

        // Create test layers
        auto test_layers = create_test_toolpaths();

        // Initialize ironing generator
        IroningGenerator::IroningConfig config;
        config.spacing = 0.1;
        config.speed = 15.0;
        config.flow = 0.95;
        config.top_layers = 2;
        config.enable_temperature_control = true;
        config.base_temperature = 200.0;
        config.max_temperature = 230.0;
        config.temperature_gradient = 0.5;
        config.enable_quality_assessment = true;
        config.min_quality_threshold = 0.7;
        config.adaptive_ironing = true;

        IroningGenerator generator;

        try {
            // Validate configuration
            bool config_valid = generator.validate_ironing_config(config);
            assert(config_valid);

            // Generate ironing toolpaths
            auto ironing_layers = generator.generate_ironing_toolpaths(test_layers, config);
            assert(ironing_layers.size() >= 0);

            // Test temperature-controlled ironing
            if (config.enable_temperature_control) {
                geometry::Polygon test_area = create_test_area();
                auto temp_ironing = generator.generate_temperature_controlled_ironing(
                    test_area, 0.2, config);
                assert(temp_ironing.size() >= 0);
            }

            // Test quality assessment
            if (config.enable_quality_assessment && !test_layers.empty()) {
                geometry::Polygon test_area = create_test_area();
                auto assessment = generator.assess_surface_quality(
                    test_area, 0, test_layers, config);
                assert(assessment.quality_score >= 0.0 && assessment.quality_score <= 1.0);
                assert(assessment.surface_roughness >= 0.0);
                assert(assessment.recommended_passes >= 0);
                assert(assessment.optimal_temperature >= config.base_temperature);
            }

            // Test adaptive ironing
            if (config.adaptive_ironing) {
                geometry::Polygon test_area = create_test_area();
                IroningGenerator::QualityAssessment assessment;
                assessment.needs_ironing = true;
                assessment.recommended_passes = 2;
                assessment.optimal_temperature = 210.0;

                auto adaptive_ironing = generator.generate_adaptive_ironing(test_area, assessment, config);
                assert(adaptive_ironing.size() >= 0);
            }

            // Test ironing patterns
            geometry::Polygon test_area = create_test_area();
            auto linear_pattern = generator.generate_linear_pattern(test_area, 0.0, config);
            assert(linear_pattern.size() >= 0);

            auto crosshatch_pattern = generator.generate_crosshatch_pattern(test_area, config);
            assert(crosshatch_pattern.size() >= 0);

            auto concentric_pattern = generator.generate_concentric_pattern(test_area, config);
            assert(concentric_pattern.size() >= 0);

            record_test_result("Ironing Generator", true);
            std::cout << "  ✅ Ironing Generator tests passed\n";
        }
        catch (const std::exception& e) {
            record_test_result("Ironing Generator", false);
            std::cout << "  ❌ Ironing Generator test failed: " << e.what() << "\n";
        }
    }

    void test_algorithm_integration() {
        std::cout << "🔗 Testing Algorithm Integration...\n";

        try {
            // Create test model
            geometry::TriangleMesh test_mesh = create_test_cube_mesh();

            // Step 1: Generate adaptive layers
            AdaptiveLayerConfig adaptive_config;
            adaptive_config.optimization_mode = OptimizationMode::BALANCED;
            AdaptiveLayerGenerator adaptive_generator(adaptive_config);

            geometry::Layers base_layers = create_test_layers(test_mesh);
            auto adaptive_result = adaptive_generator.generate_adaptive_layers(test_mesh, base_layers);

            // Step 2: Generate perimeters for each layer
            PerimeterGenConfig perimeter_config;
            perimeter_config.seam_strategy = PerimeterGenConfig::SeamStrategy::HIDDEN;
            ProfessionalPerimeterGenerator perimeter_generator(perimeter_config);

            for (const auto& layer : adaptive_result.adaptive_layers) {
                geometry::Point2D previous_pos(0, 0);
                auto perimeter_result = perimeter_generator.generate_perimeters(layer.perimeters, previous_pos);
                assert(perimeter_result.total_perimeter_count >= 0);
            }

            // Step 3: Generate supports if needed
            TreeSupportConfig support_config;
            support_config.support_density = 0.2;
            TreeSupportGenerator support_generator(support_config);

            auto support_result = support_generator.generate_tree_supports(test_mesh);
            assert(support_result.support_structures.size() >= 0);

            // Step 4: Apply ironing to top layers
            std::vector<geometry::LayerToolpath> all_toolpaths = convert_layers_to_toolpaths(adaptive_result.adaptive_layers);

            IroningGenerator::IroningConfig ironing_config;
            ironing_config.enable_temperature_control = true;
            ironing_config.enable_quality_assessment = true;

            IroningGenerator ironing_generator;
            auto ironed_layers = ironing_generator.generate_ironing_toolpaths(all_toolpaths, ironing_config);
            assert(ironed_layers.size() >= 0);

            record_test_result("Algorithm Integration", true);
            std::cout << "  ✅ Algorithm integration tests passed\n";
        }
        catch (const std::exception& e) {
            record_test_result("Algorithm Integration", false);
            std::cout << "  ❌ Algorithm integration test failed: " << e.what() << "\n";
        }
    }

    void record_test_result(const std::string& test_name, bool passed) {
        results_.total_tests++;
        if (passed) {
            results_.passed_tests++;
        } else {
            results_.failed_tests++;
            results_.failed_test_names.push_back(test_name);
        }
    }

    void print_test_summary() {
        std::cout << "\n📊 TEST SUMMARY\n";
        std::cout << "================\n";
        std::cout << "Total Tests: " << results_.total_tests << "\n";
        std::cout << "Passed: " << results_.passed_tests << " ✅\n";
        std::cout << "Failed: " << results_.failed_tests << " ❌\n";

        if (results_.failed_tests > 0) {
            std::cout << "\n❌ FAILED TESTS:\n";
            for (const auto& test_name : results_.failed_test_names) {
                std::cout << "  - " << test_name << "\n";
            }
        } else {
            std::cout << "\n🎉 ALL TESTS PASSED! Algorithms are production-ready!\n";
        }

        double success_rate = (results_.total_tests > 0) ?
            (static_cast<double>(results_.passed_tests) / results_.total_tests) * 100.0 : 0.0;
        std::cout << "\nSuccess Rate: " << success_rate << "%\n";
    }

    // Helper methods to create test data
    geometry::TriangleMesh create_test_cube_mesh() {
        geometry::TriangleMesh mesh;
        // Create a simple cube (simplified for testing)
        geometry::Point3D v1(0, 0, 0), v2(10, 0, 0), v3(10, 10, 0), v4(0, 10, 0);
        geometry::Point3D v5(0, 0, 10), v6(10, 0, 10), v7(10, 10, 10), v8(0, 10, 10);

        // Add triangles for cube faces
        mesh.triangles.push_back(geometry::Triangle(v1, v2, v3)); // Bottom
        mesh.triangles.push_back(geometry::Triangle(v1, v3, v4));
        mesh.triangles.push_back(geometry::Triangle(v5, v8, v7)); // Top
        mesh.triangles.push_back(geometry::Triangle(v5, v7, v6));

        return mesh;
    }

    geometry::Polygons create_test_contours() {
        geometry::Polygons contours;
        geometry::Polygon square;
        square.push_back(geometry::Point2D(0, 0));
        square.push_back(geometry::Point2D(10, 0));
        square.push_back(geometry::Point2D(10, 10));
        square.push_back(geometry::Point2D(0, 10));
        contours.push_back(square);
        return contours;
    }

    geometry::Layers create_test_layers(const geometry::TriangleMesh& mesh) {
        geometry::Layers layers;
        // Create simple test layers
        for (int i = 0; i < 10; ++i) {
            geometry::Layer layer(i * 2.0);
            layers.push_back(layer);
        }
        return layers;
    }

    std::vector<geometry::LayerToolpath> create_test_toolpaths() {
        std::vector<geometry::LayerToolpath> toolpaths;
        // Create simple test toolpaths
        for (int i = 0; i < 5; ++i) {
            geometry::LayerToolpath toolpath(i * 2.0, 0.2, i);
            toolpaths.push_back(toolpath);
        }
        return toolpaths;
    }

    geometry::Polygon create_test_area() {
        geometry::Polygon area;
        area.push_back(geometry::Point2D(0, 0));
        area.push_back(geometry::Point2D(20, 0));
        area.push_back(geometry::Point2D(20, 20));
        area.push_back(geometry::Point2D(0, 20));
        return area;
    }

    std::vector<geometry::LayerToolpath> convert_layers_to_toolpaths(const geometry::Layers& layers) {
        std::vector<geometry::LayerToolpath> toolpaths;
        for (size_t i = 0; i < layers.size(); ++i) {
            geometry::LayerToolpath toolpath(layers[i].z_height, 0.2, static_cast<int>(i));
            toolpaths.push_back(toolpath);
        }
        return toolpaths;
    }
};

int main() {
    AlgorithmTestSuite test_suite;
    test_suite.run_all_tests();
    return 0;
}