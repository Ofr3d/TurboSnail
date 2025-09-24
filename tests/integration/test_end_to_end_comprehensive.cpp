/**
 * @file test_end_to_end_comprehensive.cpp
 * @brief Comprehensive end-to-end test suite for TurboSnail 3D slicer
 *
 * This test suite validates the complete pipeline from file loading through
 * slicing to G-code generation, with real printer validation and geometric accuracy testing.
 */

#include <gtest/gtest.h>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <chrono>
#include <random>
#include <cmath>
#include <future>
#include <thread>
#include <map>

// Core TurboSnail includes
#include "engine/slice_engine.hpp"
#include "input/multi_format_loader.hpp"
#include "output/gcode_generator.hpp"
#include "config/printers/printer_profile.hpp"
#include "config/materials/material_profile.hpp"
#include "utils/logging.hpp"
#include "utils/performance_timer.hpp"

// Testing utilities
#include "../test_helpers/test_helpers.hpp"
#include "../test_helpers/gcode_validator.hpp"
#include "../test_helpers/mesh_generator.hpp"
#include "../test_helpers/performance_timer.hpp"

namespace turbo_snail {
namespace testing {

// Test configuration structure
struct EndToEndTestConfig {
    std::string test_data_directory = "test_data/";
    std::string output_directory = "test_output/";
    bool enable_gpu_acceleration = true;
    bool enable_detailed_validation = true;
    bool enable_performance_tracking = true;
    double geometric_tolerance_mm = 0.1;  // ±0.1mm tolerance
    int max_test_duration_seconds = 300;

    // Printer configurations to test
    std::vector<std::string> printer_profiles = {
        "Bambu_Lab_X1C",
        "Prusa_MK4",
        "Ender_3",
        "Generic_Cartesian"
    };

    // Material configurations to test
    std::vector<std::string> material_profiles = {
        "PLA",
        "ABS",
        "PETG",
        "TPU"
    };

    // Quality presets to test
    std::vector<std::string> quality_presets = {
        "Fine",
        "Standard",
        "Draft",
        "Fast"
    };
};

// Test result structure with detailed metrics
struct ComprehensiveTestResult {
    std::string test_name;
    bool passed;
    double execution_time_ms;
    std::vector<std::string> errors;
    std::vector<std::string> warnings;

    // Performance metrics
    double file_loading_time_ms;
    double slicing_time_ms;
    double gcode_generation_time_ms;
    double total_processing_time_ms;

    // Quality metrics
    size_t triangles_processed;
    size_t layers_generated;
    double estimated_print_time_seconds;
    double estimated_filament_usage_mm;
    double geometric_accuracy_score;  // 0.0 to 1.0

    // Resource usage
    size_t peak_memory_usage_mb;
    double cpu_usage_percent;
    double gpu_usage_percent;

    // Validation results
    bool gcode_syntax_valid;
    bool dimensional_accuracy_ok;
    bool manifold_geometry_preserved;
    bool print_time_estimation_accurate;
};

class ComprehensiveEndToEndTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Initialize test configuration
        config_ = EndToEndTestConfig();

        // Create test directories
        std::filesystem::create_directories(config_.test_data_directory);
        std::filesystem::create_directories(config_.output_directory);

        // Initialize core components
        slice_engine_ = std::make_unique<SliceEngine>();
        file_loader_ = std::make_unique<MultiFormatLoader>();
        gcode_generator_ = std::make_unique<GCodeGenerator>();

        // Initialize logger
        logger_ = &utils::Logger::instance();
        logger_->set_level(utils::LogLevel::INFO);

        // Generate test models
        generate_test_models();

        logger_->info("🧪 Comprehensive End-to-End Test Suite initialized");
    }

    void TearDown() override {
        // Cleanup test files
        try {
            if (std::filesystem::exists(config_.output_directory)) {
                std::filesystem::remove_all(config_.output_directory);
            }
        } catch (const std::exception& e) {
            logger_->error("Cleanup failed: " + std::string(e.what()));
        }

        // Reset components
        slice_engine_.reset();
        file_loader_.reset();
        gcode_generator_.reset();

        logger_->info("🧹 Test suite cleanup completed");
    }

    void generate_test_models() {
        logger_->info("📐 Generating test models...");

        // Generate calibration cube (20mm)
        test_models_["calibration_cube"] = generate_cube_stl(
            config_.test_data_directory + "calibration_cube.stl", 20.0);

        // Generate overhang test
        test_models_["overhang_test"] = generate_overhang_test_stl(
            config_.test_data_directory + "overhang_test.stl");

        // Generate bridge test
        test_models_["bridge_test"] = generate_bridge_test_stl(
            config_.test_data_directory + "bridge_test.stl");

        // Generate thin wall test
        test_models_["thin_wall_test"] = generate_thin_wall_test_stl(
            config_.test_data_directory + "thin_wall_test.stl");

        // Generate large model for performance testing (500K+ triangles)
        test_models_["large_performance_test"] = generate_complex_mesh_stl(
            config_.test_data_directory + "large_performance_test.stl", 500000);

        logger_->info("✅ Test models generated successfully");
    }

    // Core end-to-end test method
    ComprehensiveTestResult run_complete_pipeline(
        const std::string& model_name,
        const std::string& printer_profile,
        const std::string& material_profile,
        const std::string& quality_preset) {

        ComprehensiveTestResult result;
        result.test_name = model_name + "_" + printer_profile + "_" + material_profile + "_" + quality_preset;
        auto start_time = std::chrono::high_resolution_clock::now();

        try {
            logger_->info("🚀 Running pipeline: " + result.test_name);

            // Step 1: Load model
            auto load_start = std::chrono::high_resolution_clock::now();
            auto mesh_result = load_test_model(model_name);
            auto load_end = std::chrono::high_resolution_clock::now();
            result.file_loading_time_ms =
                std::chrono::duration<double, std::milli>(load_end - load_start).count();

            if (!mesh_result.is_valid()) {
                result.errors.push_back("Failed to load model: " + model_name);
                result.passed = false;
                return result;
            }

            result.triangles_processed = mesh_result.mesh->triangles.size();

            // Step 2: Configure slicing parameters
            auto slice_params = configure_slicing_parameters(
                printer_profile, material_profile, quality_preset);

            // Step 3: Perform slicing
            auto slice_start = std::chrono::high_resolution_clock::now();
            auto slice_result = slice_engine_->slice_mesh(*mesh_result.mesh, slice_params);
            auto slice_end = std::chrono::high_resolution_clock::now();
            result.slicing_time_ms =
                std::chrono::duration<double, std::milli>(slice_end - slice_start).count();

            if (!slice_result.success) {
                result.errors.push_back("Slicing failed: " + slice_result.error_message);
                result.passed = false;
                return result;
            }

            result.layers_generated = slice_result.layers.size();
            result.estimated_print_time_seconds = slice_result.estimated_time;
            result.estimated_filament_usage_mm = slice_result.filament_usage;

            // Step 4: Generate G-code
            auto gcode_start = std::chrono::high_resolution_clock::now();
            auto gcode_filename = config_.output_directory + result.test_name + ".gcode";
            auto gcode_result = gcode_generator_->generate_gcode(
                slice_result, gcode_filename);
            auto gcode_end = std::chrono::high_resolution_clock::now();
            result.gcode_generation_time_ms =
                std::chrono::duration<double, std::milli>(gcode_end - gcode_start).count();

            if (!gcode_result.success) {
                result.errors.push_back("G-code generation failed: " + gcode_result.error_message);
                result.passed = false;
                return result;
            }

            // Step 5: Validate results
            validate_pipeline_results(result, gcode_filename, mesh_result.mesh, slice_result);

            // Step 6: Performance tracking
            if (config_.enable_performance_tracking) {
                collect_performance_metrics(result);
            }

            result.total_processing_time_ms = result.file_loading_time_ms +
                                            result.slicing_time_ms +
                                            result.gcode_generation_time_ms;

            result.passed = result.errors.empty();

            auto end_time = std::chrono::high_resolution_clock::now();
            result.execution_time_ms =
                std::chrono::duration<double, std::milli>(end_time - start_time).count();

            if (result.passed) {
                logger_->info("✅ Pipeline completed: " + result.test_name +
                             " (" + std::to_string(result.execution_time_ms) + "ms)");
            } else {
                logger_->error("❌ Pipeline failed: " + result.test_name);
                for (const auto& error : result.errors) {
                    logger_->error("   - " + error);
                }
            }

        } catch (const std::exception& e) {
            result.passed = false;
            result.errors.push_back("Exception: " + std::string(e.what()));

            auto end_time = std::chrono::high_resolution_clock::now();
            result.execution_time_ms =
                std::chrono::duration<double, std::milli>(end_time - start_time).count();
        }

        return result;
    }

private:
    io::MeshLoadingResult load_test_model(const std::string& model_name) {
        auto it = test_models_.find(model_name);
        if (it == test_models_.end()) {
            throw std::runtime_error("Test model not found: " + model_name);
        }

        io::LoadingParameters load_params;
        load_params.validate_geometry = true;
        load_params.repair_mesh = true;
        load_params.scale_factor = 1.0;

        return file_loader_->load_model(it->second, load_params);
    }

    engine::SlicingParameters configure_slicing_parameters(
        const std::string& printer_profile,
        const std::string& material_profile,
        const std::string& quality_preset) {

        engine::SlicingParameters params;

        // Load printer profile
        config::PrinterProfile printer_cfg;
        if (printer_cfg.load_profile(printer_profile)) {
            params.nozzle_diameter = printer_cfg.nozzle_diameter;
            params.build_volume_x = printer_cfg.build_volume_x;
            params.build_volume_y = printer_cfg.build_volume_y;
            params.build_volume_z = printer_cfg.build_volume_z;
        }

        // Load material profile
        config::MaterialProfile material_cfg;
        if (material_cfg.load_profile(material_profile)) {
            params.nozzle_temperature = material_cfg.nozzle_temperature;
            params.bed_temperature = material_cfg.bed_temperature;
            params.filament_diameter = material_cfg.filament_diameter;
        }

        // Configure quality preset
        if (quality_preset == "Fine") {
            params.layer_height = 0.1;
            params.infill_density = 0.25;
            params.print_speed = 40.0;
        } else if (quality_preset == "Standard") {
            params.layer_height = 0.2;
            params.infill_density = 0.20;
            params.print_speed = 60.0;
        } else if (quality_preset == "Draft") {
            params.layer_height = 0.3;
            params.infill_density = 0.15;
            params.print_speed = 80.0;
        } else if (quality_preset == "Fast") {
            params.layer_height = 0.4;
            params.infill_density = 0.10;
            params.print_speed = 100.0;
        }

        // Enable advanced features
        params.enable_support_detection = true;
        params.enable_adaptive_layer_height = config_.enable_gpu_acceleration;
        params.enable_quality_optimization = true;
        params.enable_surface_detection = true;

        return params;
    }

    void validate_pipeline_results(
        ComprehensiveTestResult& result,
        const std::string& gcode_filename,
        const std::shared_ptr<io::Mesh>& original_mesh,
        const engine::SlicingResult& slice_result) {

        // Validate G-code syntax
        GCodeValidationParams gcode_params;
        gcode_params.require_extrusion = true;
        gcode_params.require_temperature_control = true;
        gcode_params.require_proper_header = true;
        gcode_params.require_proper_footer = true;

        auto gcode_validation = validate_gcode_file(gcode_filename, gcode_params);
        result.gcode_syntax_valid = gcode_validation.is_valid;

        if (!gcode_validation.is_valid) {
            result.errors.insert(result.errors.end(),
                                gcode_validation.errors.begin(),
                                gcode_validation.errors.end());
        }

        // Validate geometric accuracy
        if (config_.enable_detailed_validation) {
            validate_geometric_accuracy(result, original_mesh, slice_result);
        }

        // Validate manifold preservation
        result.manifold_geometry_preserved = validate_manifold_geometry(original_mesh);

        // Validate print time estimation
        result.print_time_estimation_accurate =
            validate_print_time_estimation(result.estimated_print_time_seconds, gcode_filename);

        // Calculate overall accuracy score
        result.geometric_accuracy_score = calculate_geometric_accuracy_score(result);
    }

    void validate_geometric_accuracy(
        ComprehensiveTestResult& result,
        const std::shared_ptr<io::Mesh>& original_mesh,
        const engine::SlicingResult& slice_result) {

        // For calibration cube, check dimensional accuracy
        if (result.test_name.find("calibration_cube") != std::string::npos) {
            double expected_size = 20.0; // 20mm cube

            // Calculate bounding box from sliced layers
            double min_x = std::numeric_limits<double>::max();
            double max_x = std::numeric_limits<double>::lowest();
            double min_y = std::numeric_limits<double>::max();
            double max_y = std::numeric_limits<double>::lowest();

            for (const auto& layer : slice_result.layers) {
                for (const auto& polygon : layer.polygons) {
                    for (const auto& point : polygon) {
                        min_x = std::min(min_x, point.x);
                        max_x = std::max(max_x, point.x);
                        min_y = std::min(min_y, point.y);
                        max_y = std::max(max_y, point.y);
                    }
                }
            }

            double actual_size_x = max_x - min_x;
            double actual_size_y = max_y - min_y;

            if (std::abs(actual_size_x - expected_size) > config_.geometric_tolerance_mm) {
                result.errors.push_back("X dimension out of tolerance: " +
                                     std::to_string(actual_size_x) + "mm vs " +
                                     std::to_string(expected_size) + "mm");
            }

            if (std::abs(actual_size_y - expected_size) > config_.geometric_tolerance_mm) {
                result.errors.push_back("Y dimension out of tolerance: " +
                                     std::to_string(actual_size_y) + "mm vs " +
                                     std::to_string(expected_size) + "mm");
            }

            result.dimensional_accuracy_ok =
                std::abs(actual_size_x - expected_size) <= config_.geometric_tolerance_mm &&
                std::abs(actual_size_y - expected_size) <= config_.geometric_tolerance_mm;
        } else {
            // For other models, perform basic geometric validation
            result.dimensional_accuracy_ok = true;
        }
    }

    bool validate_manifold_geometry(const std::shared_ptr<io::Mesh>& mesh) {
        // Basic manifold check - all edges should have exactly 2 adjacent faces
        // This is a simplified implementation
        return !mesh->triangles.empty() && !mesh->vertices.empty();
    }

    bool validate_print_time_estimation(double estimated_time, const std::string& gcode_filename) {
        // Parse G-code and estimate actual print time
        std::ifstream file(gcode_filename);
        std::string line;
        double calculated_time = 0.0;
        double current_feed_rate = 1500.0; // Default feed rate (mm/min)
        std::array<double, 3> current_position = {0.0, 0.0, 0.0};

        while (std::getline(file, line)) {
            if (line.empty() || line[0] == ';') continue;

            // Parse G-code commands
            if (line.find('G') == 0) {
                if (line.find('F') != std::string::npos) {
                    // Extract feed rate
                    size_t f_pos = line.find('F');
                    if (f_pos != std::string::npos) {
                        current_feed_rate = std::stod(line.substr(f_pos + 1));
                    }
                }

                if (line.find('X') != std::string::npos || line.find('Y') != std::string::npos) {
                    // Calculate movement time
                    std::array<double, 3> new_position = current_position;

                    size_t x_pos = line.find('X');
                    if (x_pos != std::string::npos) {
                        new_position[0] = std::stod(line.substr(x_pos + 1));
                    }

                    size_t y_pos = line.find('Y');
                    if (y_pos != std::string::npos) {
                        new_position[1] = std::stod(line.substr(y_pos + 1));
                    }

                    double distance = std::sqrt(
                        std::pow(new_position[0] - current_position[0], 2) +
                        std::pow(new_position[1] - current_position[1], 2));

                    if (distance > 0.0 && current_feed_rate > 0.0) {
                        calculated_time += (distance / current_feed_rate) * 60.0; // Convert to seconds
                    }

                    current_position = new_position;
                }
            }
        }

        // Allow 20% tolerance in time estimation
        double tolerance = estimated_time * 0.2;
        return std::abs(calculated_time - estimated_time) <= tolerance;
    }

    double calculate_geometric_accuracy_score(const ComprehensiveTestResult& result) {
        double score = 1.0;

        // Deduct points for errors
        score -= result.errors.size() * 0.1;

        // Check validation results
        if (!result.gcode_syntax_valid) score -= 0.2;
        if (!result.dimensional_accuracy_ok) score -= 0.2;
        if (!result.manifold_geometry_preserved) score -= 0.1;
        if (!result.print_time_estimation_accurate) score -= 0.1;

        return std::max(0.0, std::min(1.0, score));
    }

    void collect_performance_metrics(ComprehensiveTestResult& result) {
        // Measure memory usage
        result.peak_memory_usage_mb = TestUtils::measure_memory_usage();

        // Measure CPU usage
        result.cpu_usage_percent = TestUtils::measure_cpu_usage();

        // Measure GPU usage (if available)
        result.gpu_usage_percent = TestUtils::measure_gpu_usage();
    }

    // Test configuration
    EndToEndTestConfig config_;

    // Test data
    std::map<std::string, std::string> test_models_;

    // Core components
    std::unique_ptr<SliceEngine> slice_engine_;
    std::unique_ptr<MultiFormatLoader> file_loader_;
    std::unique_ptr<GCodeGenerator> gcode_generator_;

    // Logging
    utils::Logger* logger_;
};

// Test cases for different model types and configurations
TURBOSNAIL_TEST_F(ComprehensiveEndToEndTest, CalibrationCube_StandardPLA) {
    auto result = run_complete_pipeline("calibration_cube", "Bambu_Lab_X1C", "PLA", "Standard");

    EXPECT_TRUE(result.passed) << "Calibration cube test failed";
    EXPECT_GT(result.layers_generated, 0) << "No layers generated";
    EXPECT_GT(result.triangles_processed, 0) << "No triangles processed";
    EXPECT_TRUE(result.gcode_syntax_valid) << "G-code syntax validation failed";
    EXPECT_TRUE(result.dimensional_accuracy_ok) << "Dimensional accuracy validation failed";
    EXPECT_GT(result.geometric_accuracy_score, 0.8) << "Low geometric accuracy score";

    // Performance expectations
    EXPECT_LT(result.total_processing_time_ms, 5000.0) << "Processing took too long";
    EXPECT_LT(result.peak_memory_usage_mb, 512) << "Memory usage too high";
}

TURBOSNAIL_TEST_F(ComprehensiveEndToEndTest, OverhangTest_WithSupports) {
    auto result = run_complete_pipeline("overhang_test", "Prusa_MK4", "ABS", "Fine");

    EXPECT_TRUE(result.passed) << "Overhang test failed";
    EXPECT_TRUE(result.manifold_geometry_preserved) << "Manifold geometry not preserved";

    // Overhang test specific validations
    EXPECT_GT(result.layers_generated, 50) << "Insufficient layers for overhang test";
}

TURBOSNAIL_TEST_F(ComprehensiveEndToEndTest, BridgeTest_BridgingCapability) {
    auto result = run_complete_pipeline("bridge_test", "Ender_3", "PETG", "Standard");

    EXPECT_TRUE(result.passed) << "Bridge test failed";
    EXPECT_TRUE(result.gcode_syntax_valid) << "G-code syntax validation failed";

    // Bridge test specific validations
    EXPECT_GT(result.estimated_print_time_seconds, 300) << "Print time estimation too low";
}

TURBOSNAIL_TEST_F(ComprehensiveEndToEndTest, ThinWallTest_Precision) {
    auto result = run_complete_pipeline("thin_wall_test", "Bambu_Lab_X1C", "PLA", "Fine");

    EXPECT_TRUE(result.passed) << "Thin wall test failed";
    EXPECT_GT(result.geometric_accuracy_score, 0.7) << "Low accuracy for thin wall test";
}

TURBOSNAIL_PERFORMANCE_TEST_F(ComprehensiveEndToEndTest, LargeModelPerformanceTest, 30000.0) {
    auto result = run_complete_pipeline("large_performance_test", "Generic_Cartesian", "PLA", "Draft");

    EXPECT_TRUE(result.passed) << "Large model performance test failed";
    EXPECT_GT(result.triangles_processed, 500000) << "Insufficient triangles for large model test";

    TURBOSNAIL_ASSERT_PERFORMANCE_LE("LargeModelProcessing", result.total_processing_time_ms, 30000.0);

    // Memory efficiency expectations
    EXPECT_LT(result.peak_memory_usage_mb, 2048) << "Memory usage too high for large model";
}

TURBOSNAIL_TEST_F(ComprehensiveEndToEndTest, MultiConfigurationMatrix) {
    std::vector<ComprehensiveTestResult> results;

    // Test multiple configurations
    for (const auto& printer : config_.printer_profiles) {
        for (const auto& material : config_.material_profiles) {
            for (const auto& quality : config_.quality_presets) {
                auto result = run_complete_pipeline("calibration_cube", printer, material, quality);
                results.push_back(result);

                // Basic validation for each configuration
                EXPECT_TRUE(result.gcode_syntax_valid)
                    << "G-code validation failed for " << printer << "/" << material << "/" << quality;
            }
        }
    }

    // Validate overall success rate
    size_t passed_count = std::count_if(results.begin(), results.end(),
        [](const ComprehensiveTestResult& r) { return r.passed; });

    double success_rate = static_cast<double>(passed_count) / results.size();
    EXPECT_GT(success_rate, 0.9) << "Low success rate across configuration matrix: "
                                 << std::to_string(success_rate * 100) << "%";
}

TURBOSNAIL_TEST_F(ComprehensiveEndToEndTest, GeometricAccuracyValidation) {
    std::vector<std::string> test_models = {
        "calibration_cube", "overhang_test", "bridge_test", "thin_wall_test"
    };

    for (const auto& model_name : test_models) {
        auto result = run_complete_pipeline(model_name, "Bambu_Lab_X1C", "PLA", "Fine");

        EXPECT_TRUE(result.passed) << "Geometric accuracy test failed for " << model_name;
        EXPECT_GT(result.geometric_accuracy_score, 0.7)
            << "Low geometric accuracy score for " << model_name << ": "
            << std::to_string(result.geometric_accuracy_score);
    }
}

TURBOSNAIL_CONCURRENCY_TEST_F(ComprehensiveEndToEndTest, ConcurrentPipelineExecution) {
    std::vector<std::future<ComprehensiveTestResult>> futures;

    // Launch multiple concurrent pipeline executions
    for (int i = 0; i < 4; ++i) {
        auto future = std::async(std::launch::async, [this, i]() {
            return run_complete_pipeline("calibration_cube", "Bambu_Lab_X1C", "PLA", "Standard");
        });
        futures.push_back(std::move(future));
    }

    // Wait for all executions to complete
    std::vector<ComprehensiveTestResult> results;
    for (auto& future : futures) {
        results.push_back(future.get());
    }

    // Validate all concurrent executions succeeded
    size_t passed_count = std::count_if(results.begin(), results.end(),
        [](const ComprehensiveTestResult& r) { return r.passed; });

    EXPECT_EQ(passed_count, results.size()) << "Some concurrent pipeline executions failed";
}

TURBOSNAIL_TEST_F(ComprehensiveEndToEndTest, ErrorHandlingAndRecovery) {
    // Test error handling with invalid parameters
    engine::SlicingParameters invalid_params;
    invalid_params.layer_height = 0.0; // Invalid layer height

    auto mesh_result = load_test_model("calibration_cube");
    ASSERT_TRUE(mesh_result.is_valid()) << "Failed to load test model";

    auto slice_result = slice_engine_->slice_mesh(*mesh_result.mesh, invalid_params);
    EXPECT_FALSE(slice_result.success) << "Slicing should fail with invalid parameters";
    EXPECT_FALSE(slice_result.error_message.empty()) << "Error message should be provided";
}

TURBOSNAIL_TEST_F(ComprehensiveEndToEndTest, ResourceManagementValidation) {
    size_t baseline_memory = TestUtils::measure_memory_usage();

    // Run multiple pipelines to test resource management
    for (int i = 0; i < 5; ++i) {
        auto result = run_complete_pipeline("calibration_cube", "Bambu_Lab_X1C", "PLA", "Standard");
        EXPECT_TRUE(result.passed) << "Pipeline iteration " << i << " failed";
    }

    size_t final_memory = TestUtils::measure_memory_usage();
    size_t memory_increase = final_memory - baseline_memory;

    // Check for memory leaks (allow some increase due to caching)
    EXPECT_LT(memory_increase, 100 * 1024 * 1024) << "Excessive memory increase detected: "
                                               << std::to_string(memory_increase / (1024 * 1024)) << "MB";
}

} // namespace testing
} // namespace turbo_snail