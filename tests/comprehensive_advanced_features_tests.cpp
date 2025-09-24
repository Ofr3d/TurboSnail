/**
 * @file comprehensive_advanced_features_tests.cpp
 * @brief Comprehensive test suite for advanced TurboSnail features
 *
 * This file implements comprehensive tests for all advanced features:
 * - AI Orientation Optimization
 * - Multi-Material System
 * - Calibration System
 * - Advanced Infill Patterns
 * - Surface Optimization
 * - Real-time Feedback System
 */

#include "testing_framework.hpp"
#include "../engine/ai/orientation_optimizer.hpp"
#include "../engine/multimat/multi_material_system.hpp"
#include "../engine/calibration/calibration_integration.hpp"
#include "../engine/infill/specialized_infill_patterns.hpp"
#include "../engine/surface/surface_optimizer.hpp"
#include "../engine/realtime/optimization_feedback_system.hpp"
#include "../ui/professional/advanced_features_gui.hpp"
#include "../config/print_config.hpp"
#include "../geometry/geometry_types.hpp"
#include <fstream>
#include <filesystem>

namespace turbo_snail {
namespace testing {

// =============================================================================
// AI Orientation Optimizer Tests
// =============================================================================

/**
 * @brief Test class for AI orientation optimizer
 */
class AIOrientationOptimizerTests {
public:
    static TestExecutionResult test_orientation_optimizer_initialization() {
        TestMetadata metadata;
        metadata.name = "AI_Orientation_Optimizer_Initialization";
        metadata.description = "Test AI orientation optimizer system initialization";
        metadata.category = TestCategory::UNIT;
        metadata.severity = TestSeverity::HIGH;
        metadata.timeout = std::chrono::milliseconds(10000);

        TestExecutionResult result;
        result.metadata = metadata;
        auto start_time = std::chrono::steady_clock::now();

        try {
            ai::OrientationOptimizerConfig config;
            ai::OrientationOptimizer optimizer(config);

            if (!optimizer.is_initialized()) {
                result.result = TestResult::FAILED;
                result.message = "Orientation optimizer failed to initialize";
                return result;
            }

            // Test configuration access
            const auto& retrieved_config = optimizer.get_config();
            if (retrieved_config.enable_ai_optimization != config.enable_ai_optimization) {
                result.result = TestResult::FAILED;
                result.message = "Configuration retrieval failed";
                return result;
            }

            result.result = TestResult::PASSED;
            result.message = "AI orientation optimizer initialized successfully";

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = "Exception during initialization: " + std::string(e.what());
            result.errors.push_back(e.what());
        }

        auto end_time = std::chrono::steady_clock::now();
        result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
        return result;
    }

    static TestExecutionResult test_orientation_candidate_generation() {
        TestMetadata metadata;
        metadata.name = "Orientation_Candidate_Generation";
        metadata.description = "Test generation of orientation candidates";
        metadata.category = TestCategory::UNIT;
        metadata.severity = TestSeverity::HIGH;
        metadata.timeout = std::chrono::milliseconds(15000);

        TestExecutionResult result;
        result.metadata = metadata;
        auto start_time = std::chrono::steady_clock::now();

        try {
            // Create test mesh
            geometry::Mesh test_mesh = create_test_mesh();

            ai::OrientationOptimizerConfig config;
            ai::OrientationOptimizer optimizer(config);

            auto candidates = optimizer.generate_orientation_candidates(test_mesh);

            if (candidates.size() < 10) {
                result.result = TestResult::FAILED;
                result.message = "Insufficient orientation candidates generated: " + std::to_string(candidates.size());
                return result;
            }

            // Validate candidate properties
            for (const auto& candidate : candidates) {
                if (candidate.score < 0.0 || candidate.score > 1.0) {
                    result.result = TestResult::FAILED;
                    result.message = "Invalid candidate score: " + std::to_string(candidate.score);
                    return result;
                }

                // Validate orientation matrix
                double det = candidate.orientation.determinant();
                if (std::abs(det - 1.0) > 1e-6) {
                    result.result = TestResult::FAILED;
                    result.message = "Invalid orientation matrix determinant: " + std::to_string(det);
                    return result;
                }
            }

            result.result = TestResult::PASSED;
            result.message = "Generated " + std::to_string(candidates.size()) + " orientation candidates";

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = "Exception during candidate generation: " + std::string(e.what());
            result.errors.push_back(e.what());
        }

        auto end_time = std::chrono::steady_clock::now();
        result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
        return result;
    }

    static TestExecutionResult test_orientation_scoring_system() {
        TestMetadata metadata;
        metadata.name = "Orientation_Scoring_System";
        metadata.description = "Test orientation candidate scoring algorithms";
        metadata.category = TestCategory::UNIT;
        metadata.severity = TestSeverity::MEDIUM;
        metadata.timeout = std::chrono::milliseconds(20000);

        TestExecutionResult result;
        result.metadata = metadata;
        auto start_time = std::chrono::steady_clock::now();

        try {
            geometry::Mesh test_mesh = create_test_mesh();

            ai::OrientationOptimizerConfig config;
            ai::OrientationOptimizer optimizer(config);

            auto candidates = optimizer.generate_orientation_candidates(test_mesh);

            for (const auto& candidate : candidates) {
                // Test individual scoring components
                auto metrics = optimizer.calculate_orientation_metrics(candidate, test_mesh);

                // Validate metric ranges
                if (metrics.support_score < 0.0 || metrics.support_score > 1.0) {
                    result.result = TestResult::FAILED;
                    result.message = "Invalid support score: " + std::to_string(metrics.support_score);
                    return result;
                }

                if (metrics.overhang_angle_score < 0.0 || metrics.overhang_angle_score > 1.0) {
                    result.result = TestResult::FAILED;
                    result.message = "Invalid overhang angle score: " + std::to_string(metrics.overhang_angle_score);
                    return result;
                }

                if (metrics.print_time_score < 0.0 || metrics.print_time_score > 1.0) {
                    result.result = TestResult::FAILED;
                    result.message = "Invalid print time score: " + std::to_string(metrics.print_time_score);
                    return result;
                }

                // Test composite score calculation
                double expected_composite =
                    config.weight_support * metrics.support_score +
                    config.weight_overhang * metrics.overhang_angle_score +
                    config.weight_print_time * metrics.print_time_score +
                    config.weight_strength * metrics.strength_score +
                    config.weight_surface_quality * metrics.surface_quality_score;

                if (std::abs(metrics.composite_score - expected_composite) > 1e-6) {
                    result.result = TestResult::FAILED;
                    result.message = "Composite score calculation mismatch";
                    return result;
                }
            }

            result.result = TestResult::PASSED;
            result.message = "Orientation scoring system validated for " + std::to_string(candidates.size()) + " candidates";

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = "Exception during scoring test: " + std::string(e.what());
            result.errors.push_back(e.what());
        }

        auto end_time = std::chrono::steady_clock::now();
        result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
        return result;
    }

    static TestExecutionResult test_best_orientation_selection() {
        TestMetadata metadata;
        metadata.name = "Best_Orientation_Selection";
        metadata.description = "Test selection of best orientation from candidates";
        metadata.category = TestCategory::UNIT;
        metadata.severity = TestSeverity::HIGH;
        metadata.timeout = std::chrono::milliseconds(10000);

        TestExecutionResult result;
        result.metadata = metadata;
        auto start_time = std::chrono::steady_clock::now();

        try {
            geometry::Mesh test_mesh = create_test_mesh();

            ai::OrientationOptimizerConfig config;
            ai::OrientationOptimizer optimizer(config);

            auto best_orientation = optimizer.find_best_orientation(test_mesh);

            if (!best_orientation.has_value()) {
                result.result = TestResult::FAILED;
                result.message = "No best orientation found";
                return result;
            }

            const auto& best = best_orientation.value();

            // Validate best orientation properties
            if (best.score < 0.0 || best.score > 1.0) {
                result.result = TestResult::FAILED;
                result.message = "Invalid best orientation score: " + std::to_string(best.score);
                return result;
            }

            // Validate orientation matrix
            double det = best.orientation.determinant();
            if (std::abs(det - 1.0) > 1e-6) {
                result.result = TestResult::FAILED;
                result.message = "Invalid best orientation matrix determinant: " + std::to_string(det);
                return result;
            }

            result.result = TestResult::PASSED;
            result.message = "Best orientation selected with score: " + std::to_string(best.score);

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = "Exception during best orientation selection: " + std::string(e.what());
            result.errors.push_back(e.what());
        }

        auto end_time = std::chrono::steady_clock::now();
        result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
        return result;
    }

private:
    static geometry::Mesh create_test_mesh() {
        geometry::Mesh mesh;
        // Create a simple test mesh (cube)
        std::vector<geometry::Vec3> vertices = {
            {0, 0, 0}, {1, 0, 0}, {1, 1, 0}, {0, 1, 0},  // bottom face
            {0, 0, 1}, {1, 0, 1}, {1, 1, 1}, {0, 1, 1}   // top face
        };

        std::vector<geometry::Triangle> triangles = {
            {0, 1, 2}, {0, 2, 3},  // bottom
            {4, 7, 6}, {4, 6, 5},  // top
            {0, 4, 5}, {0, 5, 1},  // front
            {2, 6, 7}, {2, 7, 3},  // back
            {0, 3, 7}, {0, 7, 4},  // left
            {1, 5, 6}, {1, 6, 2}   // right
        };

        mesh.vertices = vertices;
        mesh.triangles = triangles;
        return mesh;
    }
};

// =============================================================================
// Multi-Material System Tests
// =============================================================================

/**
 * @brief Test class for multi-material system
 */
class MultiMaterialSystemTests {
public:
    static TestExecutionResult test_multi_material_system_initialization() {
        TestMetadata metadata;
        metadata.name = "Multi_Material_System_Initialization";
        metadata.description = "Test multi-material system initialization";
        metadata.category = TestCategory::UNIT;
        metadata.severity = TestSeverity::HIGH;
        metadata.timeout = std::chrono::milliseconds(10000);

        TestExecutionResult result;
        result.metadata = metadata;
        auto start_time = std::chrono::steady_clock::now();

        try {
            multimat::MultiMaterialConfig config;
            multimat::MultiMaterialSystem system(config);

            if (!system.initialize()) {
                result.result = TestResult::FAILED;
                result.message = "Multi-material system failed to initialize";
                return result;
            }

            result.result = TestResult::PASSED;
            result.message = "Multi-material system initialized successfully";

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = "Exception during initialization: " + std::string(e.what());
            result.errors.push_back(e.what());
        }

        auto end_time = std::chrono::steady_clock::now();
        result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
        return result;
    }

    static TestExecutionResult test_material_compatibility_analysis() {
        TestMetadata metadata;
        metadata.name = "Material_Compatibility_Analysis";
        metadata.description = "Test material compatibility analysis algorithms";
        metadata.category = TestCategory::UNIT;
        metadata.severity = TestSeverity::MEDIUM;
        metadata.timeout = std::chrono::milliseconds(5000);

        TestExecutionResult result;
        result.metadata = metadata;
        auto start_time = std::chrono::steady_clock::now();

        try {
            multimat::MultiMaterialConfig config;
            multimat::MultiMaterialSystem system(config);

            // Create test materials
            std::vector<multimat::MaterialAssignment> materials = create_test_materials();

            // Test material compatibility
            for (size_t i = 0; i < materials.size(); ++i) {
                for (size_t j = i + 1; j < materials.size(); ++j) {
                    double compatibility = system.calculate_material_compatibility(materials[i], materials[j]);

                    if (compatibility < 0.0 || compatibility > 1.0) {
                        result.result = TestResult::FAILED;
                        result.message = "Invalid compatibility score between materials " +
                                       std::to_string(i) + " and " + std::to_string(j) + ": " +
                                       std::to_string(compatibility);
                        return result;
                    }
                }
            }

            result.result = TestResult::PASSED;
            result.message = "Material compatibility analysis completed for " + std::to_string(materials.size()) + " materials";

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = "Exception during compatibility analysis: " + std::string(e.what());
            result.errors.push_back(e.what());
        }

        auto end_time = std::chrono::steady_clock::now();
        result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
        return result;
    }

    static TestExecutionResult test_tool_sequence_optimization() {
        TestMetadata metadata;
        metadata.name = "Tool_Sequence_Optimization";
        metadata.description = "Test tool change sequence optimization";
        metadata.category = TestCategory::UNIT;
        metadata.severity = TestSeverity::MEDIUM;
        metadata.timeout = std::chrono::milliseconds(10000);

        TestExecutionResult result;
        result.metadata = metadata;
        auto start_time = std::chrono::steady_clock::now();

        try {
            multimat::MultiMaterialConfig config;
            multimat::MultiMaterialSystem system(config);

            // Create test job with multiple materials
            multimat::MultiMaterialJob job = create_test_job();
            auto materials = create_test_materials();

            auto optimized_sequence = system.optimize_tool_sequence(materials, job);

            if (optimized_sequence.empty()) {
                result.result = TestResult::FAILED;
                result.message = "No optimized sequence generated";
                return result;
            }

            if (optimized_sequence.size() != materials.size()) {
                result.result = TestResult::FAILED;
                result.message = "Optimized sequence length mismatch: " +
                               std::to_string(optimized_sequence.size()) + " vs " +
                               std::to_string(materials.size());
                return result;
            }

            result.result = TestResult::PASSED;
            result.message = "Tool sequence optimization completed with " + std::to_string(optimized_sequence.size()) + " tools";

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = "Exception during tool sequence optimization: " + std::string(e.what());
            result.errors.push_back(e.what());
        }

        auto end_time = std::chrono::steady_clock::now();
        result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
        return result;
    }

    static TestExecutionResult test_purge_volume_optimization() {
        TestMetadata metadata;
        metadata.name = "Purge_Volume_Optimization";
        metadata.description = "Test purge volume calculation and optimization";
        metadata.category = TestCategory::UNIT;
        metadata.severity = TestSeverity::MEDIUM;
        metadata.timeout = std::chrono::milliseconds(5000);

        TestExecutionResult result;
        result.metadata = metadata;
        auto start_time = std::chrono::steady_clock::now();

        try {
            multimat::MultiMaterialConfig config;
            multimat::MultiMaterialSystem system(config);

            auto materials = create_test_materials();

            // Test purge volume calculation between all material pairs
            for (size_t i = 0; i < materials.size(); ++i) {
                for (size_t j = 0; j < materials.size(); ++j) {
                    if (i != j) {
                        double purge_volume = system.calculate_optimal_purge_volume(materials[i], materials[j]);

                        if (purge_volume < 0.0) {
                            result.result = TestResult::FAILED;
                            result.message = "Invalid purge volume calculated";
                            return result;
                        }

                        if (purge_volume > 1000.0) { // mm³
                            result.result = TestResult::FAILED;
                            result.message = "Excessive purge volume: " + std::to_string(purge_volume) + " mm³";
                            return result;
                        }
                    }
                }
            }

            result.result = TestResult::PASSED;
            result.message = "Purge volume optimization tested for " + std::to_string(materials.size()) + " materials";

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = "Exception during purge volume optimization: " + std::string(e.what());
            result.errors.push_back(e.what());
        }

        auto end_time = std::chrono::steady_clock::now();
        result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
        return result;
    }

private:
    static std::vector<multimat::MaterialAssignment> create_test_materials() {
        std::vector<multimat::MaterialAssignment> materials;

        // PLA material
        multimat::MaterialAssignment pla;
        pla.material_index = 0;
        pla.material_name = "PLA";
        pla.material_profile = config::MaterialProfile::create_pla_profile();
        pla.purge_volume = 50.0;
        pla.transition_temperature = 200.0;
        materials.push_back(pla);

        // ABS material
        multimat::MaterialAssignment abs;
        abs.material_index = 1;
        abs.material_name = "ABS";
        abs.material_profile = config::MaterialProfile::create_abs_profile();
        abs.purge_volume = 75.0;
        abs.transition_temperature = 240.0;
        materials.push_back(abs);

        // PETG material
        multimat::MaterialAssignment petg;
        petg.material_index = 2;
        petg.material_name = "PETG";
        petg.material_profile = config::MaterialProfile::create_petg_profile();
        petg.purge_volume = 60.0;
        petg.transition_temperature = 230.0;
        materials.push_back(petg);

        return materials;
    }

    static multimat::MultiMaterialJob create_test_job() {
        multimat::MultiMaterialJob job;
        job.job_id = "test_job_001";
        job.layer_height = 0.2;
        job.infill_density = 0.2;
        job.print_speed = 50.0;
        job.quality_threshold = 0.8;
        return job;
    }
};

// =============================================================================
// Calibration System Tests
// =============================================================================

/**
 * @brief Test class for calibration system
 */
class CalibrationSystemTests {
public:
    static TestExecutionResult test_calibration_system_initialization() {
        TestMetadata metadata;
        metadata.name = "Calibration_System_Initialization";
        metadata.description = "Test calibration system initialization";
        metadata.category = TestCategory::UNIT;
        metadata.severity = TestSeverity::HIGH;
        metadata.timeout = std::chrono::milliseconds(10000);

        TestExecutionResult result;
        result.metadata = metadata;
        auto start_time = std::chrono::steady_clock::now();

        try {
            calibration::CalibrationIntegrationConfig config;
            calibration::CalibrationIntegration system(config);

            if (!system.initialize()) {
                result.result = TestResult::FAILED;
                result.message = "Calibration system failed to initialize";
                return result;
            }

            result.result = TestResult::PASSED;
            result.message = "Calibration system initialized successfully";

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = "Exception during initialization: " + std::string(e.what());
            result.errors.push_back(e.what());
        }

        auto end_time = std::chrono::steady_clock::now();
        result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
        return result;
    }

    static TestExecutionResult test_calibration_workflow_execution() {
        TestMetadata metadata;
        metadata.name = "Calibration_Workflow_Execution";
        metadata.description = "Test calibration workflow execution";
        metadata.category = TestCategory::INTEGRATION;
        metadata.severity = TestSeverity::HIGH;
        metadata.timeout = std::chrono::milliseconds(30000);

        TestExecutionResult result;
        result.metadata = metadata;
        auto start_time = std::chrono::steady_clock::now();

        try {
            calibration::CalibrationIntegrationConfig config;
            calibration::CalibrationIntegration system(config);

            auto printer = create_test_printer_profile();
            auto materials = create_test_material_profiles();

            // Test quick calibration workflow
            auto session = system.run_quick_calibration(printer, materials[0]);

            if (!session.is_completed) {
                result.result = TestResult::FAILED;
                result.message = "Quick calibration workflow did not complete";
                return result;
            }

            if (!session.was_successful) {
                result.result = TestResult::FAILED;
                result.message = "Quick calibration workflow was not successful";
                return result;
            }

            if (session.calibration_tests_performed == 0) {
                result.result = TestResult::FAILED;
                result.message = "No calibration tests were performed";
                return result;
            }

            result.result = TestResult::PASSED;
            result.message = "Calibration workflow completed with " +
                           std::to_string(session.calibration_tests_performed) + " tests";

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = "Exception during calibration workflow: " + std::string(e.what());
            result.errors.push_back(e.what());
        }

        auto end_time = std::chrono::steady_clock::now();
        result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
        return result;
    }

    static TestExecutionResult test_calibration_result_validation() {
        TestMetadata metadata;
        metadata.name = "Calibration_Result_Validation";
        metadata.description = "Test calibration result validation";
        metadata.category = TestCategory::UNIT;
        metadata.severity = TestSeverity::MEDIUM;
        metadata.timeout = std::chrono::milliseconds(10000);

        TestExecutionResult result;
        result.metadata = metadata;
        auto start_time = std::chrono::steady_clock::now();

        try {
            calibration::CalibrationIntegrationConfig config;
            calibration::CalibrationIntegration system(config);

            auto printer = create_test_printer_profile();
            auto materials = create_test_material_profiles();

            auto session = system.run_quick_calibration(printer, materials[0]);
            auto results = system.get_latest_calibration_results();

            // Validate calibration results
            if (results.overall_quality_score < 0.0 || results.overall_quality_score > 1.0) {
                result.result = TestResult::FAILED;
                result.message = "Invalid overall quality score: " + std::to_string(results.overall_quality_score);
                return result;
            }

            // Validate individual calibration results
            for (const auto& [calibration_type, cal_result] : results.calibration_results) {
                if (cal_result.success && cal_result.improvement_score < 0.0) {
                    result.result = TestResult::FAILED;
                    result.message = "Invalid improvement score for calibration type";
                    return result;
                }
            }

            result.result = TestResult::PASSED;
            result.message = "Calibration result validation completed with quality score: " +
                           std::to_string(results.overall_quality_score);

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = "Exception during result validation: " + std::string(e.what());
            result.errors.push_back(e.what());
        }

        auto end_time = std::chrono::steady_clock::now();
        result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
        return result;
    }

private:
    static config::printers::PrinterProfile create_test_printer_profile() {
        return config::printers::PrinterProfile::create_generic_profile();
    }

    static std::vector<config::MaterialProfile> create_test_material_profiles() {
        return {
            config::MaterialProfile::create_pla_profile(),
            config::MaterialProfile::create_abs_profile(),
            config::MaterialProfile::create_petg_profile()
        };
    }
};

// =============================================================================
// Advanced Infill Pattern Tests
// =============================================================================

/**
 * @brief Test class for advanced infill patterns
 */
class AdvancedInfillTests {
public:
    static TestExecutionResult test_infill_generator_initialization() {
        TestMetadata metadata;
        metadata.name = "Advanced_Infill_Generator_Initialization";
        metadata.description = "Test advanced infill pattern generator initialization";
        metadata.category = TestCategory::UNIT;
        metadata.severity = TestSeverity::MEDIUM;
        metadata.timeout = std::chrono::milliseconds(5000);

        TestExecutionResult result;
        result.metadata = metadata;
        auto start_time = std::chrono::steady_clock::now();

        try {
            infill::SpecializedInfillConfig config;
            infill::SpecializedInfillGenerator generator(config);

            result.result = TestResult::PASSED;
            result.message = "Advanced infill generator initialized successfully";

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = "Exception during initialization: " + std::string(e.what());
            result.errors.push_back(e.what());
        }

        auto end_time = std::chrono::steady_clock::now();
        result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
        return result;
    }

    static TestExecutionResult test_aerospace_infill_generation() {
        TestMetadata metadata;
        metadata.name = "Aerospace_Infill_Generation";
        metadata.description = "Test aerospace infill pattern generation";
        metadata.category = TestCategory::UNIT;
        metadata.severity = TestSeverity::MEDIUM;
        metadata.timeout = std::chrono::milliseconds(10000);

        TestExecutionResult result;
        result.metadata = metadata;
        auto start_time = std::chrono::steady_clock::now();

        try {
            infill::SpecializedInfillConfig config;
            config.category = infill::SpecializedInfillCategory::AEROSPACE;
            infill::SpecializedInfillGenerator generator(config);

            auto boundaries = create_test_boundaries();

            // Test honeycomb core generation
            auto result_honeycomb = generator.generate_honeycomb_core(boundaries, 5.0, 0.4, 0.0);

            if (result_honeycomb.infill_segments.empty()) {
                result.result = TestResult::FAILED;
                result.message = "No honeycomb infill segments generated";
                return result;
            }

            // Validate performance metrics
            if (result_honeycomb.weight_reduction_percentage < 0.0 || result_honeycomb.weight_reduction_percentage > 100.0) {
                result.result = TestResult::FAILED;
                result.message = "Invalid weight reduction percentage: " + std::to_string(result_honeycomb.weight_reduction_percentage);
                return result;
            }

            if (result_honeycomb.strength_efficiency < 0.0) {
                result.result = TestResult::FAILED;
                result.message = "Invalid strength efficiency: " + std::to_string(result_honeycomb.strength_efficiency);
                return result;
            }

            result.result = TestResult::PASSED;
            result.message = "Aerospace infill generated " + std::to_string(result_honeycomb.total_segments) + " segments";

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = "Exception during aerospace infill generation: " + std::string(e.what());
            result.errors.push_back(e.what());
        }

        auto end_time = std::chrono::steady_clock::now();
        result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
        return result;
    }

    static TestExecutionResult test_medical_infill_generation() {
        TestMetadata metadata;
        metadata.name = "Medical_Infill_Generation";
        metadata.description = "Test medical infill pattern generation";
        metadata.category = TestCategory::UNIT;
        metadata.severity = TestSeverity::MEDIUM;
        metadata.timeout = std::chrono::milliseconds(10000);

        TestExecutionResult result;
        result.metadata = metadata;
        auto start_time = std::chrono::steady_clock::now();

        try {
            infill::SpecializedInfillConfig config;
            config.category = infill::SpecializedInfillCategory::MEDICAL;
            infill::SpecializedInfillGenerator generator(config);

            auto boundaries = create_test_boundaries();

            // Test porous structure generation
            auto result_porous = generator.generate_porous_structure(boundaries, 1.0, 0.7, 0.0);

            if (result_porous.infill_segments.empty()) {
                result.result = TestResult::FAILED;
                result.message = "No porous infill segments generated";
                return result;
            }

            // Validate medical-specific properties
            if (result_porous.manufacturing_feasibility < 0.0 || result_porous.manufacturing_feasibility > 1.0) {
                result.result = TestResult::FAILED;
                result.message = "Invalid manufacturing feasibility: " + std::to_string(result_porous.manufacturing_feasibility);
                return result;
            }

            result.result = TestResult::PASSED;
            result.message = "Medical infill generated " + std::to_string(result_porous.total_segments) + " segments";

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = "Exception during medical infill generation: " + std::string(e.what());
            result.errors.push_back(e.what());
        }

        auto end_time = std::chrono::steady_clock::now();
        result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
        return result;
    }

private:
    static geometry::Polygons create_test_boundaries() {
        geometry::Polygons boundaries;
        geometry::Polygon boundary;

        // Create a simple rectangular boundary
        boundary.points = {
            {0, 0}, {100, 0}, {100, 100}, {0, 100}
        };

        boundaries.push_back(boundary);
        return boundaries;
    }
};

// =============================================================================
// Surface Optimization Tests
// =============================================================================

/**
 * @brief Test class for surface optimization
 */
class SurfaceOptimizationTests {
public:
    static TestExecutionResult test_surface_optimizer_initialization() {
        TestMetadata metadata;
        metadata.name = "Surface_Optimizer_Initialization";
        metadata.description = "Test surface optimizer initialization";
        metadata.category = TestCategory::UNIT;
        metadata.severity = TestSeverity::MEDIUM;
        metadata.timeout = std::chrono::milliseconds(5000);

        TestExecutionResult result;
        result.metadata = metadata;
        auto start_time = std::chrono::steady_clock::now();

        try {
            surface::SurfaceOptimizerConfig config;
            surface::SurfaceOptimizer optimizer(config);

            result.result = TestResult::PASSED;
            result.message = "Surface optimizer initialized successfully";

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = "Exception during initialization: " + std::string(e.what());
            result.errors.push_back(e.what());
        }

        auto end_time = std::chrono::steady_clock::now();
        result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
        return result;
    }

    static TestExecutionResult test_seam_optimization() {
        TestMetadata metadata;
        metadata.name = "Seam_Optimization";
        metadata.description = "Test seam placement optimization";
        metadata.category = TestCategory::UNIT;
        metadata.severity = TestSeverity::MEDIUM;
        metadata.timeout = std::chrono::milliseconds(10000);

        TestExecutionResult result;
        result.metadata = metadata;
        auto start_time = std::chrono::steady_clock::now();

        try {
            surface::SurfaceOptimizerConfig config;
            surface::SurfaceOptimizer optimizer(config);

            auto toolpath = create_test_toolpath();
            auto mesh = create_test_mesh();
            auto layers = create_test_layers();

            auto optimization_result = optimizer.optimize_surface(toolpath, mesh, layers);

            if (optimization_result.optimized_segments.empty()) {
                result.result = TestResult::FAILED;
                result.message = "No optimized segments generated";
                return result;
            }

            // Validate seam placement quality
            if (optimization_result.seam_hiding_score < 0.0 || optimization_result.seam_hiding_score > 1.0) {
                result.result = TestResult::FAILED;
                result.message = "Invalid seam hiding score: " + std::to_string(optimization_result.seam_hiding_score);
                return result;
            }

            result.result = TestResult::PASSED;
            result.message = "Seam optimization completed with score: " + std::to_string(optimization_result.seam_hiding_score);

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = "Exception during seam optimization: " + std::string(e.what());
            result.errors.push_back(e.what());
        }

        auto end_time = std::chrono::steady_clock::now();
        result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
        return result;
    }

private:
    static std::vector<geometry::PathSegment> create_test_toolpath() {
        std::vector<geometry::PathSegment> toolpath;
        // Create a simple circular toolpath
        const int num_points = 100;
        const double radius = 50.0;

        for (int i = 0; i < num_points; ++i) {
            double angle = 2.0 * M_PI * i / num_points;
            geometry::PathSegment segment;
            segment.start = {radius * cos(angle), radius * sin(angle), 0.0};
            segment.end = {radius * cos(angle + 2.0 * M_PI / num_points),
                          radius * sin(angle + 2.0 * M_PI / num_points), 0.0};
            toolpath.push_back(segment);
        }

        return toolpath;
    }

    static geometry::Mesh create_test_mesh() {
        geometry::Mesh mesh;
        // Create a simple cylinder mesh
        // ... implementation simplified for brevity
        return mesh;
    }

    static geometry::Layers create_test_layers() {
        geometry::Layers layers;
        // Create test layers
        // ... implementation simplified for brevity
        return layers;
    }
};

// =============================================================================
// Real-time Optimization Feedback Tests
// =============================================================================

/**
 * @brief Test class for real-time optimization feedback system
 */
class RealtimeFeedbackTests {
public:
    static TestExecutionResult test_feedback_system_initialization() {
        TestMetadata metadata;
        metadata.name = "Realtime_Feedback_System_Initialization";
        metadata.description = "Test real-time feedback system initialization";
        metadata.category = TestCategory::UNIT;
        metadata.severity = TestSeverity::HIGH;
        metadata.timeout = std::chrono::milliseconds(10000);

        TestExecutionResult result;
        result.metadata = metadata;
        auto start_time = std::chrono::steady_clock::now();

        try {
            realtime::FeedbackSystemConfig config;
            realtime::OptimizationFeedbackSystem system(config);

            if (!system.initialize()) {
                result.result = TestResult::FAILED;
                result.message = "Real-time feedback system failed to initialize";
                return result;
            }

            result.result = TestResult::PASSED;
            result.message = "Real-time feedback system initialized successfully";

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = "Exception during initialization: " + std::string(e.what());
            result.errors.push_back(e.what());
        }

        auto end_time = std::chrono::steady_clock::now();
        result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
        return result;
    }

    static TestExecutionResult test_real_time_monitoring() {
        TestMetadata metadata;
        metadata.name = "Real_Time_Monitoring";
        metadata.description = "Test real-time monitoring and feedback generation";
        metadata.category = TestCategory::INTEGRATION;
        metadata.severity = TestSeverity::HIGH;
        metadata.timeout = std::chrono::milliseconds(15000);

        TestExecutionResult result;
        result.metadata = metadata;
        auto start_time = std::chrono::steady_clock::now();

        try {
            realtime::FeedbackSystemConfig config;
            realtime::OptimizationFeedbackSystem system(config);

            // Start monitoring
            system.start_real_time_monitoring();

            if (!system.is_monitoring_active()) {
                result.result = TestResult::FAILED;
                result.message = "Real-time monitoring failed to start";
                return result;
            }

            // Simulate sensor data processing
            std::string job_id = "test_job_001";
            std::map<std::string, double> sensor_data = {
                {"temperature", 210.5},
                {"print_speed", 50.0},
                {"flow_rate", 0.95},
                {"layer_height", 0.2}
            };

            system.process_sensor_data(job_id, sensor_data);

            // Generate optimization feedback
            auto feedback = system.generate_optimization_feedback(job_id);

            if (feedback.empty()) {
                result.result = TestResult::FAILED;
                result.message = "No optimization feedback generated";
                return result;
            }

            // Validate feedback structure
            for (const auto& feedback_item : feedback) {
                if (feedback_item.confidence_score < 0.0 || feedback_item.confidence_score > 1.0) {
                    result.result = TestResult::FAILED;
                    result.message = "Invalid feedback confidence score";
                    return result;
                }
            }

            // Stop monitoring
            system.stop_real_time_monitoring();

            result.result = TestResult::PASSED;
            result.message = "Real-time monitoring completed with " + std::to_string(feedback.size()) + " feedback items";

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = "Exception during real-time monitoring: " + std::string(e.what());
            result.errors.push_back(e.what());
        }

        auto end_time = std::chrono::steady_clock::now();
        result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
        return result;
    }

    static TestExecutionResult test_predictive_optimization() {
        TestMetadata metadata;
        metadata.name = "Predictive_Optimization";
        metadata.description = "Test predictive optimization algorithms";
        metadata.category = TestCategory::UNIT;
        metadata.severity = TestSeverity::MEDIUM;
        metadata.timeout = std::chrono::milliseconds(10000);

        TestExecutionResult result;
        result.metadata = metadata;
        auto start_time = std::chrono::steady_clock::now();

        try {
            realtime::FeedbackSystemConfig config;
            realtime::OptimizationFeedbackSystem system(config);

            std::string job_id = "test_job_001";

            // Test future issue prediction
            auto future_issues = system.predict_future_issues(job_id, 300.0); // 5 minutes lookahead

            // Validate prediction results
            for (const auto& issue : future_issues) {
                if (issue.confidence_score < 0.0 || issue.confidence_score > 1.0) {
                    result.result = TestResult::FAILED;
                    result.message = "Invalid prediction confidence score";
                    return result;
                }

                if (issue.urgency_score < 0.0 || issue.urgency_score > 1.0) {
                    result.result = TestResult::FAILED;
                    result.message = "Invalid prediction urgency score";
                    return result;
                }
            }

            // Test quality prediction
            double predicted_quality = system.predict_quality_at_completion(job_id);

            if (predicted_quality < 0.0 || predicted_quality > 1.0) {
                result.result = TestResult::FAILED;
                result.message = "Invalid predicted quality score: " + std::to_string(predicted_quality);
                return result;
            }

            result.result = TestResult::PASSED;
            result.message = "Predictive optimization completed with " + std::to_string(future_issues.size()) + " predicted issues";

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = "Exception during predictive optimization: " + std::string(e.what());
            result.errors.push_back(e.what());
        }

        auto end_time = std::chrono::steady_clock::now();
        result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
        return result;
    }
};

// =============================================================================
// Integration Tests
// =============================================================================

/**
 * @brief Integration tests for all advanced features
 */
class AdvancedFeaturesIntegrationTests {
public:
    static TestExecutionResult test_full_optimization_pipeline() {
        TestMetadata metadata;
        metadata.name = "Full_Optimization_Pipeline";
        metadata.description = "Test complete optimization pipeline integration";
        metadata.category = TestCategory::INTEGRATION;
        metadata.severity = TestSeverity::HIGH;
        metadata.timeout = std::chrono::milliseconds(60000);

        TestExecutionResult result;
        result.metadata = metadata;
        auto start_time = std::chrono::steady_clock::now();

        try {
            // Initialize all systems
            ai::OrientationOptimizerConfig ai_config;
            ai::OrientationOptimizer orientation_optimizer(ai_config);

            multimat::MultiMaterialConfig mm_config;
            multimat::MultiMaterialSystem multi_material_system(mm_config);

            calibration::CalibrationIntegrationConfig cal_config;
            calibration::CalibrationIntegration calibration_system(cal_config);

            realtime::FeedbackSystemConfig feedback_config;
            realtime::OptimizationFeedbackSystem feedback_system(feedback_config);

            // Create test data
            auto test_mesh = AIOrientationOptimizerTests::create_test_mesh();
            auto test_materials = MultiMaterialSystemTests::create_test_materials();
            auto test_printer = CalibrationSystemTests::create_test_printer_profile();

            // Test orientation optimization
            auto best_orientation = orientation_optimizer.find_best_orientation(test_mesh);
            if (!best_orientation.has_value()) {
                result.result = TestResult::FAILED;
                result.message = "Orientation optimization failed";
                return result;
            }

            // Test multi-material optimization
            multimat::MultiMaterialJob mm_job;
            mm_job.job_id = "integration_test_job";
            mm_job.materials = test_materials;

            auto mm_result = multi_material_system.optimize_job(mm_job);
            if (!mm_result.optimization_successful) {
                result.result = TestResult::FAILED;
                result.message = "Multi-material optimization failed";
                return result;
            }

            // Test calibration
            auto test_material_profiles = CalibrationSystemTests::create_test_material_profiles();
            auto calibration_session = calibration_system.run_quick_calibration(test_printer, test_material_profiles[0]);

            if (!calibration_session.was_successful) {
                result.result = TestResult::FAILED;
                result.message = "Calibration failed";
                return result;
            }

            // Test real-time feedback
            feedback_system.start_real_time_monitoring();

            std::map<std::string, double> sensor_data = {
                {"print_quality", best_orientation.value().score},
                {"material_efficiency", mm_result.material_savings_percentage / 100.0},
                {"calibration_quality", calibration_session.overall_quality_improvement}
            };

            feedback_system.process_sensor_data("integration_test_job", sensor_data);
            auto feedback = feedback_system.generate_optimization_feedback("integration_test_job");

            feedback_system.stop_real_time_monitoring();

            result.result = TestResult::PASSED;
            result.message = "Full optimization pipeline completed successfully with " +
                           std::to_string(feedback.size()) + " optimization suggestions";

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = "Exception during full pipeline test: " + std::string(e.what());
            result.errors.push_back(e.what());
        }

        auto end_time = std::chrono::steady_clock::now();
        result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
        return result;
    }

    static TestExecutionResult test_performance_benchmarks() {
        TestMetadata metadata;
        metadata.name = "Advanced_Features_Performance_Benchmarks";
        metadata.description = "Performance benchmarks for all advanced features";
        metadata.category = TestCategory::PERFORMANCE;
        metadata.severity = TestSeverity::MEDIUM;
        metadata.timeout = std::chrono::milliseconds(120000);

        TestExecutionResult result;
        result.metadata = metadata;
        auto start_time = std::chrono::steady_clock::now();

        try {
            std::vector<std::pair<std::string, double>> benchmark_results;

            // Benchmark orientation optimization
            auto test_mesh = AIOrientationOptimizerTests::create_test_mesh();
            ai::OrientationOptimizerConfig ai_config;
            ai::OrientationOptimizer orientation_optimizer(ai_config);

            auto orientation_start = std::chrono::steady_clock::now();
            auto orientation_result = orientation_optimizer.find_best_orientation(test_mesh);
            auto orientation_end = std::chrono::steady_clock::now();

            double orientation_time = std::chrono::duration<double, std::milli>(orientation_end - orientation_start).count();
            benchmark_results.emplace_back("Orientation Optimization", orientation_time);

            // Benchmark multi-material optimization
            auto test_materials = MultiMaterialSystemTests::create_test_materials();
            multimat::MultiMaterialConfig mm_config;
            multimat::MultiMaterialSystem multi_material_system(mm_config);

            multimat::MultiMaterialJob mm_job;
            mm_job.job_id = "benchmark_job";
            mm_job.materials = test_materials;

            auto mm_start = std::chrono::steady_clock::now();
            auto mm_result = multi_material_system.optimize_job(mm_job);
            auto mm_end = std::chrono::steady_clock::now();

            double mm_time = std::chrono::duration<double, std::milli>(mm_end - mm_start).count();
            benchmark_results.emplace_back("Multi-Material Optimization", mm_time);

            // Benchmark calibration
            auto test_printer = CalibrationSystemTests::create_test_printer_profile();
            auto test_material_profiles = CalibrationSystemTests::create_test_material_profiles();
            calibration::CalibrationIntegrationConfig cal_config;
            calibration::CalibrationIntegration calibration_system(cal_config);

            auto cal_start = std::chrono::steady_clock::now();
            auto cal_session = calibration_system.run_quick_calibration(test_printer, test_material_profiles[0]);
            auto cal_end = std::chrono::steady_clock::now();

            double cal_time = std::chrono::duration<double, std::milli>(cal_end - cal_start).count();
            benchmark_results.emplace_back("Calibration", cal_time);

            // Validate performance targets
            const double max_orientation_time = 5000.0; // 5 seconds
            const double max_multimaterial_time = 3000.0; // 3 seconds
            const double max_calibration_time = 10000.0; // 10 seconds

            if (orientation_time > max_orientation_time) {
                result.result = TestResult::FAILED;
                result.message = "Orientation optimization too slow: " + std::to_string(orientation_time) + " ms";
                return result;
            }

            if (mm_time > max_multimaterial_time) {
                result.result = TestResult::FAILED;
                result.message = "Multi-material optimization too slow: " + std::to_string(mm_time) + " ms";
                return result;
            }

            if (cal_time > max_calibration_time) {
                result.result = TestResult::FAILED;
                result.message = "Calibration too slow: " + std::to_string(cal_time) + " ms";
                return result;
            }

            result.result = TestResult::PASSED;
            std::string summary = "Performance benchmarks completed:\n";
            for (const auto& [name, time] : benchmark_results) {
                summary += "  " + name + ": " + std::to_string(time) + " ms\n";
            }
            result.message = summary;

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = "Exception during performance benchmarks: " + std::string(e.what());
            result.errors.push_back(e.what());
        }

        auto end_time = std::chrono::steady_clock::now();
        result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
        return result;
    }
};

// =============================================================================
// Test Registration Function
// =============================================================================

/**
 * @brief Register all advanced features tests
 */
void register_advanced_features_tests(TestSuite& suite) {
    // AI Orientation Optimizer Tests
    TestMetadata ai_init_meta;
    ai_init_meta.name = "AI_Orientation_Optimizer_Initialization";
    ai_init_meta.description = "Test AI orientation optimizer initialization";
    ai_init_meta.category = TestCategory::UNIT;
    ai_init_meta.severity = TestSeverity::HIGH;
    suite.register_test(ai_init_meta, AIOrientationOptimizerTests::test_orientation_optimizer_initialization);

    TestMetadata ai_candidates_meta;
    ai_candidates_meta.name = "Orientation_Candidate_Generation";
    ai_candidates_meta.description = "Test generation of orientation candidates";
    ai_candidates_meta.category = TestCategory::UNIT;
    ai_candidates_meta.severity = TestSeverity::HIGH;
    suite.register_test(ai_candidates_meta, AIOrientationOptimizerTests::test_orientation_candidate_generation);

    TestMetadata ai_scoring_meta;
    ai_scoring_meta.name = "Orientation_Scoring_System";
    ai_scoring_meta.description = "Test orientation candidate scoring algorithms";
    ai_scoring_meta.category = TestCategory::UNIT;
    ai_scoring_meta.severity = TestSeverity::MEDIUM;
    suite.register_test(ai_scoring_meta, AIOrientationOptimizerTests::test_orientation_scoring_system);

    TestMetadata ai_selection_meta;
    ai_selection_meta.name = "Best_Orientation_Selection";
    ai_selection_meta.description = "Test selection of best orientation from candidates";
    ai_selection_meta.category = TestCategory::UNIT;
    ai_selection_meta.severity = TestSeverity::HIGH;
    suite.register_test(ai_selection_meta, AIOrientationOptimizerTests::test_best_orientation_selection);

    // Multi-Material System Tests
    TestMetadata mm_init_meta;
    mm_init_meta.name = "Multi_Material_System_Initialization";
    mm_init_meta.description = "Test multi-material system initialization";
    mm_init_meta.category = TestCategory::UNIT;
    mm_init_meta.severity = TestSeverity::HIGH;
    suite.register_test(mm_init_meta, MultiMaterialSystemTests::test_multi_material_system_initialization);

    TestMetadata mm_compatibility_meta;
    mm_compatibility_meta.name = "Material_Compatibility_Analysis";
    mm_compatibility_meta.description = "Test material compatibility analysis algorithms";
    mm_compatibility_meta.category = TestCategory::UNIT;
    mm_compatibility_meta.severity = TestSeverity::MEDIUM;
    suite.register_test(mm_compatibility_meta, MultiMaterialSystemTests::test_material_compatibility_analysis);

    TestMetadata mm_sequence_meta;
    mm_sequence_meta.name = "Tool_Sequence_Optimization";
    mm_sequence_meta.description = "Test tool change sequence optimization";
    mm_sequence_meta.category = TestCategory::UNIT;
    mm_sequence_meta.severity = TestSeverity::MEDIUM;
    suite.register_test(mm_sequence_meta, MultiMaterialSystemTests::test_tool_sequence_optimization);

    TestMetadata mm_purge_meta;
    mm_purge_meta.name = "Purge_Volume_Optimization";
    mm_purge_meta.description = "Test purge volume calculation and optimization";
    mm_purge_meta.category = TestCategory::UNIT;
    mm_purge_meta.severity = TestSeverity::MEDIUM;
    suite.register_test(mm_purge_meta, MultiMaterialSystemTests::test_purge_volume_optimization);

    // Calibration System Tests
    TestMetadata cal_init_meta;
    cal_init_meta.name = "Calibration_System_Initialization";
    cal_init_meta.description = "Test calibration system initialization";
    cal_init_meta.category = TestCategory::UNIT;
    cal_init_meta.severity = TestSeverity::HIGH;
    suite.register_test(cal_init_meta, CalibrationSystemTests::test_calibration_system_initialization);

    TestMetadata cal_workflow_meta;
    cal_workflow_meta.name = "Calibration_Workflow_Execution";
    cal_workflow_meta.description = "Test calibration workflow execution";
    cal_workflow_meta.category = TestCategory::INTEGRATION;
    cal_workflow_meta.severity = TestSeverity::HIGH;
    suite.register_test(cal_workflow_meta, CalibrationSystemTests::test_calibration_workflow_execution);

    TestMetadata cal_validation_meta;
    cal_validation_meta.name = "Calibration_Result_Validation";
    cal_validation_meta.description = "Test calibration result validation";
    cal_validation_meta.category = TestCategory::UNIT;
    cal_validation_meta.severity = TestSeverity::MEDIUM;
    suite.register_test(cal_validation_meta, CalibrationSystemTests::test_calibration_result_validation);

    // Advanced Infill Tests
    TestMetadata infill_init_meta;
    infill_init_meta.name = "Advanced_Infill_Generator_Initialization";
    infill_init_meta.description = "Test advanced infill pattern generator initialization";
    infill_init_meta.category = TestCategory::UNIT;
    infill_init_meta.severity = TestSeverity::MEDIUM;
    suite.register_test(infill_init_meta, AdvancedInfillTests::test_infill_generator_initialization);

    TestMetadata infill_aerospace_meta;
    infill_aerospace_meta.name = "Aerospace_Infill_Generation";
    infill_aerospace_meta.description = "Test aerospace infill pattern generation";
    infill_aerospace_meta.category = TestCategory::UNIT;
    infill_aerospace_meta.severity = TestSeverity::MEDIUM;
    suite.register_test(infill_aerospace_meta, AdvancedInfillTests::test_aerospace_infill_generation);

    TestMetadata infill_medical_meta;
    infill_medical_meta.name = "Medical_Infill_Generation";
    infill_medical_meta.description = "Test medical infill pattern generation";
    infill_medical_meta.category = TestCategory::UNIT;
    infill_medical_meta.severity = TestSeverity::MEDIUM;
    suite.register_test(infill_medical_meta, AdvancedInfillTests::test_medical_infill_generation);

    // Surface Optimization Tests
    TestMetadata surface_init_meta;
    surface_init_meta.name = "Surface_Optimizer_Initialization";
    surface_init_meta.description = "Test surface optimizer initialization";
    surface_init_meta.category = TestCategory::UNIT;
    surface_init_meta.severity = TestSeverity::MEDIUM;
    suite.register_test(surface_init_meta, SurfaceOptimizationTests::test_surface_optimizer_initialization);

    TestMetadata surface_seam_meta;
    surface_seam_meta.name = "Seam_Optimization";
    surface_seam_meta.description = "Test seam placement optimization";
    surface_seam_meta.category = TestCategory::UNIT;
    surface_seam_meta.severity = TestSeverity::MEDIUM;
    suite.register_test(surface_seam_meta, SurfaceOptimizationTests::test_seam_optimization);

    // Real-time Feedback Tests
    TestMetadata feedback_init_meta;
    feedback_init_meta.name = "Realtime_Feedback_System_Initialization";
    feedback_init_meta.description = "Test real-time feedback system initialization";
    feedback_init_meta.category = TestCategory::UNIT;
    feedback_init_meta.severity = TestSeverity::HIGH;
    suite.register_test(feedback_init_meta, RealtimeFeedbackTests::test_feedback_system_initialization);

    TestMetadata feedback_monitoring_meta;
    feedback_monitoring_meta.name = "Real_Time_Monitoring";
    feedback_monitoring_meta.description = "Test real-time monitoring and feedback generation";
    feedback_monitoring_meta.category = TestCategory::INTEGRATION;
    feedback_monitoring_meta.severity = TestSeverity::HIGH;
    suite.register_test(feedback_monitoring_meta, RealtimeFeedbackTests::test_real_time_monitoring);

    TestMetadata feedback_predictive_meta;
    feedback_predictive_meta.name = "Predictive_Optimization";
    feedback_predictive_meta.description = "Test predictive optimization algorithms";
    feedback_predictive_meta.category = TestCategory::UNIT;
    feedback_predictive_meta.severity = TestSeverity::MEDIUM;
    suite.register_test(feedback_predictive_meta, RealtimeFeedbackTests::test_predictive_optimization);

    // Integration Tests
    TestMetadata integration_pipeline_meta;
    integration_pipeline_meta.name = "Full_Optimization_Pipeline";
    integration_pipeline_meta.description = "Test complete optimization pipeline integration";
    integration_pipeline_meta.category = TestCategory::INTEGRATION;
    integration_pipeline_meta.severity = TestSeverity::HIGH;
    suite.register_test(integration_pipeline_meta, AdvancedFeaturesIntegrationTests::test_full_optimization_pipeline);

    TestMetadata integration_performance_meta;
    integration_performance_meta.name = "Advanced_Features_Performance_Benchmarks";
    integration_performance_meta.description = "Performance benchmarks for all advanced features";
    integration_performance_meta.category = TestCategory::PERFORMANCE;
    integration_performance_meta.severity = TestSeverity::MEDIUM;
    suite.register_test(integration_performance_meta, AdvancedFeaturesIntegrationTests::test_performance_benchmarks);
}

} // namespace testing
} // namespace turbo_snail