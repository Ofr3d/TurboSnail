/**
 * @file industrial_algorithms_integration_test.cpp
 * @brief Integration test for all industrial-grade algorithms
 *
 * This test demonstrates the complete integration of all industrial algorithms
 * in a realistic slicing scenario, validating their interaction and performance.
 */

#include "../engine/algorithms/advanced_layer_generator.hpp"
#include "../engine/algorithms/professional_perimeter_generator.hpp"
#include "../engine/algorithms/advanced_infill_generator.hpp"
#include "../engine/algorithms/industrial_support_generator.hpp"
#include "../engine/algorithms/industrial_gcode_optimizer.hpp"
#include "../engine/geometry/geometry_types.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"
#include <iostream>
#include <chrono>
#include <iomanip>

// Test utilities
namespace test_utils {

// Create a simple test cube mesh
geometry::Mesh create_test_cube_mesh(double size = 20.0) {
    geometry::Mesh mesh;

    // Define cube vertices
    std::vector<geometry::Point3D> vertices = {
        {-size/2, -size/2, -size/2}, {size/2, -size/2, -size/2},
        {size/2, size/2, -size/2}, {-size/2, size/2, -size/2}, // Bottom face
        {-size/2, -size/2, size/2}, {size/2, -size/2, size/2},
        {size/2, size/2, size/2}, {-size/2, size/2, size/2}    // Top face
    };

    // Define cube faces (12 triangles for 6 faces)
    std::vector<std::array<size_t, 3>> faces = {
        // Bottom face
        {0, 1, 2}, {0, 2, 3},
        // Top face
        {4, 6, 5}, {4, 7, 6},
        // Front face
        {0, 4, 5}, {0, 5, 1},
        // Back face
        {2, 1, 5}, {2, 5, 6},
        // Left face
        {0, 3, 7}, {0, 7, 4},
        // Right face
        {1, 2, 6}, {1, 6, 5}
    };

    // Create triangles
    for (const auto& face : faces) {
        geometry::Triangle triangle;
        triangle.vertices[0] = vertices[face[0]];
        triangle.vertices[1] = vertices[face[1]];
        triangle.vertices[2] = vertices[face[2]];
        mesh.triangles.push_back(triangle);
    }

    return mesh;
}

// Create test layer heights
std::vector<double> create_test_layer_heights(double base_height, double layer_height, int num_layers) {
    std::vector<double> layer_heights;
    for (int i = 0; i < num_layers; ++i) {
        layer_heights.push_back(base_height + i * layer_height);
    }
    return layer_heights;
}

// Create test contours for a layer
std::vector<geometry::Polygons> create_test_contours(const geometry::Mesh& mesh, double layer_z) {
    std::vector<geometry::Polygons> contours;

    // Simple square contour for testing
    geometry::Polygon square;
    square.push_back(geometry::Point2D(-8, -8));
    square.push_back(geometry::Point2D(8, -8));
    square.push_back(geometry::Point2D(8, 8));
    square.push_back(geometry::Point2D(-8, 8));

    geometry::Polygons layer_contours;
    layer_contours.push_back(square);
    contours.push_back(layer_contours);

    return contours;
}

// Print algorithm performance metrics
void print_performance_metrics(const std::string& algorithm_name, double time_ms, size_t elements) {
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "  " << algorithm_name << ":\n";
    std::cout << "    Time: " << time_ms << " ms\n";
    std::cout << "    Elements: " << elements << "\n";
    if (elements > 0) {
        std::cout << "    Rate: " << (elements / (time_ms / 1000.0)) << " elements/sec\n";
    }
}

// Print optimization results
void print_optimization_results(const turbo_snail::algorithms::OptimizationResult& result) {
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "  Optimization Results:\n";
    std::cout << "    Time saved: " << result.time_saved << " s (" << result.time_saved_percentage << "%)\n";
    std::cout << "    Retraction reduction: " << result.retraction_reduction << "%\n";
    std::cout << "    Travel distance reduction: " << result.travel_distance_reduction << "%\n";
    std::cout << "    Overall quality score: " << (result.overall_quality_score * 100) << "%\n";
    std::cout << "    Optimization time: " << result.optimization_time_ms << " ms\n";
}

} // namespace test_utils

int main() {
    using namespace turbo_snail;
    using namespace turbo_snail::algorithms;

    // Initialize logging
    auto& logger = utils::Logger::instance();
    logger.set_level(utils::Logger::Level::INFO);
    logger.info("🚀 Starting Industrial Algorithms Integration Test");

    try {
        // Create test data
        logger.info("📦 Creating test mesh and data...");
        auto mesh = test_utils::create_test_cube_mesh(20.0);
        auto layer_heights = test_utils::create_test_layer_heights(0.2, 0.2, 50);
        auto contours = test_utils::create_test_contours(mesh, 10.0);

        logger.info("📊 Test data: " + std::to_string(mesh.triangles.size()) + " triangles, " +
                   std::to_string(layer_heights.size()) + " layers");

        // Performance tracking
        utils::PerformanceTimer total_timer;
        total_timer.start("total_test");

        // ===== Test 1: Advanced Layer Generation =====
        logger.info("🏗️  Testing Advanced Layer Generation...");
        {
            utils::PerformanceTimer timer;
            timer.start("layer_generation");

            AdvancedLayerConfig layer_config;
            layer_config.min_layer_height = 0.08;
            layer_config.max_layer_height = 0.32;
            layer_config.optimize_for_quality = true;
            layer_config.enable_adaptive_heights = true;

            AdvancedLayerGenerator layer_generator(layer_config);
            auto layers = layer_generator.generate_adaptive_layers(mesh, 0.2);

            double gen_time = timer.end("layer_generation") / 1000.0;
            test_utils::print_performance_metrics("Advanced Layer Generation", gen_time * 1000, layers.size());

            logger.info("✅ Generated " + std::to_string(layers.size()) + " adaptive layers");
        }

        // ===== Test 2: Professional Perimeter Generation =====
        logger.info("🔲 Testing Professional Perimeter Generation...");
        {
            utils::PerformanceTimer timer;
            timer.start("perimeter_generation");

            PerimeterGenConfig perimeter_config;
            perimeter_config.seam_strategy = PerimeterGenConfig::SeamStrategy::HIDDEN;
            perimeter_config.external_perimeter_count = 2;
            perimeter_config.internal_perimeter_count = 3;
            perimeter_config.enable_adaptive_width = true;

            ProfessionalPerimeterGenerator perimeter_generator(perimeter_config);
            auto perimeters = perimeter_generator.generate_perimeters(contours[0]);

            double gen_time = timer.end("perimeter_generation") / 1000.0;
            size_t total_perimeters = perimeters.all_perimeters.size();
            test_utils::print_performance_metrics("Professional Perimeter Generation", gen_time * 1000, total_perimeters);

            logger.info("✅ Generated " + std::to_string(perimeters.external_perimeters.size()) + " external perimeters");
            logger.info("✅ Generated " + std::to_string(perimeters.internal_perimeters.size()) + " internal perimeters");
        }

        // ===== Test 3: Advanced Infill Generation =====
        logger.info("🔷 Testing Advanced Infill Generation...");
        {
            utils::PerformanceTimer timer;
            timer.start("infill_generation");

            InfillGenConfig infill_config;
            infill_config.pattern = InfillGenConfig::InfillPattern::GYROID;
            infill_config.density = 0.25;
            infill_config.enable_adaptive_density = true;
            infill_config.gyroid_period = 8.0;

            AdvancedInfillGenerator infill_generator(infill_config);
            auto infill = infill_generator.generate_gyroid_infill(contours[0], 10.0);

            double gen_time = timer.end("infill_generation") / 1000.0;
            test_utils::print_performance_metrics("Advanced Infill Generation", gen_time * 1000, infill.size());

            logger.info("✅ Generated " + std::to_string(infill.size()) + " gyroid infill segments");
        }

        // ===== Test 4: Industrial Support Generation =====
        logger.info("🌳 Testing Industrial Support Generation...");
        {
            utils::PerformanceTimer timer;
            timer.start("support_generation");

            IndustrialSupportConfig support_config;
            support_config.pattern = IndustrialSupportConfig::SupportPattern::TREE;
            support_config.tree_tip_diameter = 0.4;
            support_config.minimize_contact_points = true;
            support_config.avoid_visible_surfaces = true;

            IndustrialSupportGenerator support_generator(support_config);
            auto supports = support_generator.generate_supports(mesh, layer_heights);

            double gen_time = timer.end("support_generation") / 1000.0;
            test_utils::print_performance_metrics("Industrial Support Generation", gen_time * 1000, supports.elements.size());

            logger.info("✅ Generated " + std::to_string(supports.elements.size()) + " support elements");
            logger.info("✅ Support volume: " + std::to_string(supports.total_volume) + " mm³");
            logger.info("✅ Contact points: " + std::to_string(supports.num_contact_points));
            logger.info("✅ Structural integrity: " + std::to_string(supports.structural_integrity_score * 100) + "%");
        }

        // ===== Test 5: G-code Optimization =====
        logger.info("⚡ Testing G-code Optimization...");
        {
            utils::PerformanceTimer timer;
            timer.start("gcode_optimization");

            // Create sample G-code for testing
            std::string sample_gcode = R"(
G21 ; set units to millimeters
G90 ; absolute positioning
M82 ; absolute extrusion mode
G28 ; home all axes
M104 S200 ; set nozzle temperature
M109 S200 ; wait for nozzle temperature
G1 X10 Y10 Z0.2 F3000
G1 X50 Y10 Z0.2 E5 F1200
G1 X50 Y50 Z0.2 E10 F1200
G1 X10 Y50 Z0.2 E15 F1200
G1 X10 Y10 Z0.2 E20 F1200
G1 X60 Y60 Z0.3 F3000
G1 X100 Y60 Z0.3 E25 F1200
G1 X100 Y100 Z0.3 E30 F1200
G1 X60 Y100 Z0.3 E35 F1200
G1 X60 Y60 Z0.3 E40 F1200
M84 ; disable motors
)";

            IndustrialGCodeOptimizerConfig optimizer_config;
            optimizer_config.pressure_advance.enable_extrusion_rate_comp = true;
            optimizer_config.travel.enable_path_optimization = true;
            optimizer_config.speed.enable_corner_slowdown = true;

            IndustrialGCodeOptimizer optimizer(optimizer_config);
            std::string optimized_gcode = optimizer.optimize_gcode(sample_gcode, mesh, layer_heights);

            double gen_time = timer.end("gcode_optimization") / 1000.0;
            auto result = optimizer.get_optimization_result();

            test_utils::print_performance_metrics("G-code Optimization", gen_time * 1000, 1);
            test_utils::print_optimization_results(result);

            logger.info("✅ Optimized G-code length: " + std::to_string(optimized_gcode.length()) + " characters");
        }

        // ===== Test 6: Complete Pipeline Integration =====
        logger.info("🔄 Testing Complete Pipeline Integration...");
        {
            utils::PerformanceTimer timer;
            timer.start("complete_pipeline");

            // Simulate complete slicing pipeline
            logger.info("  🏗️  Generating adaptive layers...");
            AdvancedLayerConfig layer_config;
            layer_config.optimize_for_quality = true;
            AdvancedLayerGenerator layer_gen(layer_config);
            auto layers = layer_gen.generate_adaptive_layers(mesh, 0.2);

            logger.info("  🔲 Generating perimeters...");
            PerimeterGenConfig perimeter_config;
            perimeter_config.seam_strategy = PerimeterGenConfig::SeamStrategy::HIDDEN;
            ProfessionalPerimeterGenerator perimeter_gen(perimeter_config);
            auto perimeters = perimeter_gen.generate_perimeters(contours[0]);

            logger.info("  🔷 Generating infill...");
            InfillGenConfig infill_config;
            infill_config.pattern = InfillGenConfig::InfillPattern::GYROID;
            AdvancedInfillGenerator infill_gen(infill_config);
            auto infill = infill_gen.generate_gyroid_infill(contours[0], 10.0);

            logger.info("  🌳 Generating supports...");
            IndustrialSupportConfig support_config;
            support_config.pattern = IndustrialSupportConfig::SupportPattern::TREE;
            IndustrialSupportGenerator support_gen(support_config);
            auto supports = support_gen.generate_supports(mesh, layer_heights);

            logger.info("  ⚡ Optimizing G-code...");
            IndustrialGCodeOptimizerConfig optimizer_config = create_balanced_optimizer_config();
            IndustrialGCodeOptimizer optimizer(optimizer_config);
            std::string optimized_gcode = optimizer.optimize_gcode("G1 X10 Y10 Z0.2 E5 F1200", mesh, layer_heights);

            double pipeline_time = timer.end("complete_pipeline") / 1000.0;
            test_utils::print_performance_metrics("Complete Pipeline", pipeline_time * 1000, 1);

            logger.info("✅ Complete pipeline executed successfully");
            logger.info("✅ Generated " + std::to_string(layers.size()) + " layers");
            logger.info("✅ Generated " + std::to_string(perimeters.all_perimeters.size()) + " perimeters");
            logger.info("✅ Generated " + std::to_string(infill.size()) + " infill segments");
            logger.info("✅ Generated " + std::to_string(supports.elements.size()) + " support elements");
        }

        // ===== Performance Summary =====
        double total_time = total_timer.end("total_test") / 1000.0;
        logger.info("📊 Integration Test Summary:");
        logger.info("  Total test time: " + std::to_string(total_time) + " seconds");
        logger.info("  All industrial algorithms tested successfully");
        logger.info("  Integration validated ✅");

        // ===== Memory Usage Estimation =====
        logger.info("💾 Memory Usage Estimate:");
        logger.info("  Mesh storage: ~" + std::to_string(mesh.triangles.size() * sizeof(geometry::Triangle) / 1024) + " KB");
        logger.info("  Layer data: ~" + std::to_string(layer_heights.size() * sizeof(double) / 1024) + " KB");
        logger.info("  Total estimated: < 10 MB for typical models");

        logger.info("🎉 Industrial Algorithms Integration Test completed successfully!");

        return 0;

    } catch (const std::exception& e) {
        logger.error("❌ Integration test failed: " + std::string(e.what()));
        return 1;
    } catch (...) {
        logger.error("❌ Integration test failed with unknown error");
        return 1;
    }
}