/**
 * @file test_slicing_engine.cpp
 * @brief Test the TurboSnail slicing engine with 3D Benchy model
 *
 * This test validates that the core slicing functionality works correctly
 * with a complex real-world model (3D Benchy with 225K+ triangles).
 */

#include "../engine/slice_engine.hpp"
#include "../config/gcode/print_config.hpp"
#include "../input/stl_loader.hpp"
#include "../utils/logging.hpp"
#include <iostream>
#include <chrono>
#include <iomanip>

using namespace turbo_snail;

int main() {
    auto& logger = utils::Logger::instance();
    logger.info("🚀 Starting TurboSnail Slicing Engine Test");
    logger.info("📊 Test Model: 3D Benchy (225K+ triangles)");

    try {
        // 1. Load the 3D Benchy model
        logger.info("📂 Loading 3D Benchy model...");
        auto load_start = std::chrono::high_resolution_clock::now();

        input::STLLoader stl_loader;
        geometry::Mesh benchy_mesh = stl_loader.load_stl("tests/3dbenchy.stl");

        auto load_end = std::chrono::high_resolution_clock::now();
        auto load_time = std::chrono::duration<double>(load_end - load_start).count();

        logger.info("✅ Model loaded successfully");
        logger.info("   - Triangles: " + std::to_string(benchy_mesh.triangles.size()));
        logger.info("   - Load time: " + std::to_string(load_time) + " seconds");

        if (benchy_mesh.triangles.empty()) {
            logger.error("❌ Failed to load model or model is empty");
            return 1;
        }

        // Calculate mesh statistics
        benchy_mesh.calculate_bounding_box();
        auto bbox = benchy_mesh.get_bounding_box();
        auto size = bbox.size();

        logger.info("📐 Mesh dimensions:");
        logger.info("   - Size: " + std::to_string(size.x) + " x " + std::to_string(size.y) + " x " + std::to_string(size.z) + " mm");
        logger.info("   - Bounding box: (" + std::to_string(bbox.min_point.x) + ", " +
                   std::to_string(bbox.min_point.y) + ", " + std::to_string(bbox.min_point.z) + ") to (" +
                   std::to_string(bbox.max_point.x) + ", " + std::to_string(bbox.max_point.y) + ", " +
                   std::to_string(bbox.max_point.z) + ")");

        // 2. Configure print settings
        logger.info("⚙️ Configuring print settings...");
        config::PrintConfig print_config;

        // Basic settings
        print_config.layer_height = 0.2;
        print_config.first_layer_height = 0.25;
        print_config.nozzle_diameter = 0.4;
        print_config.line_width = 0.4;
        print_config.perimeter_count = 2;
        print_config.infill_density = 0.15; // 15% infill
        print_config.infill_pattern = "grid";
        print_config.print_speed = 50.0;
        print_config.first_layer_speed = 25.0;

        // Support settings
        print_config.enable_support = true;
        print_config.enable_support_generation = true;
        print_config.support_threshold = 5.0; // 5mm overhang threshold

        logger.info("   - Layer height: " + std::to_string(print_config.layer_height) + " mm");
        logger.info("   - Perimeters: " + std::to_string(print_config.perimeter_count));
        logger.info("   - Infill: " + std::to_string(print_config.infill_density * 100) + "%");
        logger.info("   - Supports: " + std::string(print_config.enable_support ? "Enabled" : "Disabled"));

        // 3. Initialize slicing engine
        logger.info("🔧 Initializing slicing engine...");
        engine::SliceEngineConfig engine_config;
        engine_config.use_parallel_processing = true;
        engine_config.max_threads = 4;
        engine_config.enable_progress_tracking = true;
        engine_config.enable_detailed_logging = true;

        engine::SliceEngine slicer(engine_config);

        // Set up progress callback
        slicer.set_progress_callback([](double progress, const std::string& stage) {
            std::cout << "Progress: " << std::fixed << std::setprecision(1) << (progress * 100.0)
                      << "% - " << stage << std::endl;
        });

        logger.info("✅ Slicing engine initialized");

        // 4. Perform slicing
        logger.info("🔪 Starting slicing operation...");
        auto slice_start = std::chrono::high_resolution_clock::now();

        engine::SliceResult slice_result = slicer.slice_mesh(benchy_mesh, print_config);

        auto slice_end = std::chrono::high_resolution_clock::now();
        auto slice_time = std::chrono::duration<double>(slice_end - slice_start).count();

        // 5. Analyze results
        logger.info("📊 Slicing completed - Analyzing results...");

        if (slice_result.success) {
            logger.info("✅ Slicing successful!");
            logger.info("   - Total layers: " + std::to_string(slice_result.total_layers));
            logger.info("   - Total height: " + std::to_string(slice_result.total_height) + " mm");
            logger.info("   - Total print time: " + std::to_string(slice_result.total_print_time) + " minutes");
            logger.info("   - Total material usage: " + std::to_string(slice_result.total_material_usage) + " mm³");
            logger.info("   - Slicing time: " + std::to_string(slice_time) + " seconds");
            logger.info("   - Performance: " + std::to_string(slice_result.total_layers / slice_time) + " layers/second");

            // Layer-by-layer analysis
            int layers_with_contours = 0;
            int layers_with_perimeters = 0;
            int layers_with_infill = 0;
            int layers_with_supports = 0;
            double total_contour_area = 0.0;

            for (const auto& layer : slice_result.layers) {
                if (!layer.raw_contours.empty()) layers_with_contours++;
                if (!layer.perimeters.empty()) layers_with_perimeters++;
                if (!layer.infill_areas.empty()) layers_with_infill++;
                if (!layer.support_areas.empty()) layers_with_supports++;
                total_contour_area += layer.contour_area;
            }

            logger.info("📈 Layer analysis:");
            logger.info("   - Layers with contours: " + std::to_string(layers_with_contours) + "/" + std::to_string(slice_result.total_layers));
            logger.info("   - Layers with perimeters: " + std::to_string(layers_with_perimeters) + "/" + std::to_string(slice_result.total_layers));
            logger.info("   - Layers with infill: " + std::to_string(layers_with_infill) + "/" + std::to_string(slice_result.total_layers));
            logger.info("   - Layers with supports: " + std::to_string(layers_with_supports) + "/" + std::to_string(slice_result.total_layers));
            logger.info("   - Average contour area: " + std::to_string(total_contour_area / slice_result.total_layers) + " mm²");

            // Performance analysis
            logger.info("⚡ Performance breakdown:");
            logger.info("   - Intersection time: " + std::to_string(slice_result.intersection_time) + " seconds");
            logger.info("   - Perimeter time: " + std::to_string(slice_result.perimeter_time) + " seconds");
            logger.info("   - Infill time: " + std::to_string(slice_result.infill_time) + " seconds");
            logger.info("   - Support time: " + std::to_string(slice_result.support_time) + " seconds");

            // Quality metrics
            logger.info("🎯 Quality metrics:");
            logger.info("   - Geometric accuracy: " + std::to_string(slice_result.geometric_accuracy));
            logger.info("   - Path quality score: " + std::to_string(slice_result.path_quality_score));
            logger.info("   - Support efficiency: " + std::to_string(slice_result.support_efficiency));

            // Success criteria
            bool test_passed = true;
            if (slice_result.total_layers < 10) {
                logger.warn("⚠️ Too few layers generated: " + std::to_string(slice_result.total_layers));
                test_passed = false;
            }
            if (layers_with_contours < slice_result.total_layers * 0.5) {
                logger.warn("⚠️ Too many empty layers: " + std::to_string(layers_with_contours) + "/" + std::to_string(slice_result.total_layers));
                test_passed = false;
            }
            if (slice_time > 60.0) { // More than 1 minute
                logger.warn("⚠️ Slicing took too long: " + std::to_string(slice_time) + " seconds");
                test_passed = false;
            }

            if (test_passed) {
                logger.info("🎉 ALL TESTS PASSED! TurboSnail slicing engine is working correctly.");
                return 0;
            } else {
                logger.error("❌ Some tests failed. Check warnings above.");
                return 1;
            }

        } else {
            logger.error("❌ Slicing failed: " + slice_result.error_message);
            return 1;
        }

    } catch (const std::exception& e) {
        logger.error("💥 Exception during test: " + std::string(e.what()));
        return 1;
    } catch (...) {
        logger.error("💥 Unknown exception during test");
        return 1;
    }
}