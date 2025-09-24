/**
 * @file mesh_repair_validation_tests.cpp
 * @brief Comprehensive mesh repair validation test suite
 *
 * This test suite provides thorough validation of mesh repair algorithms
 * including non-manifold edge repair, hole filling, degenerate triangle removal,
 * and mesh optimization operations.
 */

#include "mesh_repair_validation_tests.hpp"
#include <random>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>

namespace turbo_snail {
namespace qa {

// Mesh Repair Validation Test Suite Implementation
void MeshRepairValidationTestSuite::SetUp() {
    setup_test_meshes();
    setup_repair_tools();
}

void MeshRepairValidationTestSuite::TearDown() {
    cleanup_test_meshes();
    cleanup_repair_tools();
}

void MeshRepairValidationTestSuite::setup_test_meshes() {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<float> dis(-10.0f, 10.0f);

    // Create a cube with intentional defects
    std::vector<Triangle> defective_cube = {
        {{0, 0, 0}, {1, 0, 0}, {1, 1, 0}},
        {{0, 0, 0}, {1, 1, 0}, {0, 1, 0}},
        {{0, 0, 1}, {0, 1, 1}, {1, 1, 1}},
        {{0, 0, 1}, {1, 1, 1}, {1, 0, 1}},
        {{0, 0, 0}, {0, 0, 1}, {1, 0, 1}},
        {{0, 0, 0}, {1, 0, 1}, {1, 0, 0}},
        {{1, 0, 0}, {1, 0, 1}, {1, 1, 1}},
        {{1, 0, 0}, {1, 1, 1}, {1, 1, 0}},
        {{0, 1, 0}, {1, 1, 0}, {1, 1, 1}},
        {{0, 1, 0}, {1, 1, 1}, {0, 1, 1}},
        // Missing top face - creates a hole
        // {{0, 0, 0}, {0, 1, 0}, {0, 1, 1}},
        // {{0, 0, 0}, {0, 1, 1}, {0, 0, 1}}
    };

    test_meshes_["defective_cube"] = std::make_shared<Mesh>(defective_cube);

    // Create mesh with degenerate triangles
    std::vector<Triangle> degenerate_mesh;
    for (int i = 0; i < 100; ++i) {
        if (i % 10 == 0) {
            // Add degenerate triangles
            degenerate_mesh.push_back({{0, 0, 0}, {0, 0, 0}, {0, 0, 0}});
            degenerate_mesh.push_back({{1, 0, 0}, {2, 0, 0}, {3, 0, 0}});
        } else {
            // Add valid triangles
            Vec3f v1 = {dis(gen), dis(gen), dis(gen)};
            Vec3f v2 = {dis(gen), dis(gen), dis(gen)};
            Vec3f v3 = {dis(gen), dis(gen), dis(gen)};
            degenerate_mesh.push_back({v1, v2, v3});
        }
    }

    test_meshes_["degenerate_mesh"] = std::make_shared<Mesh>(degenerate_mesh);

    // Create mesh with non-manifold edges
    std::vector<Triangle> non_manifold_mesh = {
        // Two triangles sharing an edge in opposite orientations
        {{0, 0, 0}, {1, 0, 0}, {0, 1, 0}},
        {{1, 0, 0}, {0, 0, 0}, {0, 1, 0}}, // Non-manifold edge
        {{0, 0, 1}, {0, 1, 1}, {1, 1, 1}},
        {{0, 0, 1}, {1, 1, 1}, {1, 0, 1}}
    };

    test_meshes_["non_manifold_mesh"] = std::make_shared<Mesh>(non_manifold_mesh);

    // Load complex test model if available
    if (std::filesystem::exists("tests/complex_defect_model.stl")) {
        MultiFormatLoader loader;
        auto complex_mesh = loader.load_mesh("tests/complex_defect_model.stl");
        if (complex_mesh) {
            test_meshes_["complex_defect_model"] = complex_mesh;
        }
    }
}

void MeshRepairValidationTestSuite::cleanup_test_meshes() {
    test_meshes_.clear();
}

void MeshRepairValidationTestSuite::setup_repair_tools() {
    mesh_repairer_ = std::make_unique<MeshRepair>();
    mesh_validator_ = std::make_unique<MeshValidator>();
}

void MeshRepairValidationTestSuite::cleanup_repair_tools() {
    mesh_repairer_.reset();
    mesh_validator_.reset();
}

// Test implementations
ValidationResult MeshRepairValidationTestSuite::TestNonManifoldEdgeRepair() {
    ValidationResult result;
    result.test_name = "Non-Manifold Edge Repair";
    result.passed = false;
    result.repaired_issues = 0;
    result.repair_time_ms = 0.0;

    if (test_meshes_.find("non_manifold_mesh") == test_meshes_.end()) {
        result.details = "Test mesh not found";
        return result;
    }

    auto mesh = test_meshes_["non_manifold_mesh"];

    // Count initial non-manifold edges
    auto start_time = std::chrono::high_resolution_clock::now();
    size_t initial_issues = mesh_validator_->count_non_manifold_edges(*mesh);

    // Repair non-manifold edges
    size_t repaired = mesh_repairer_->repair_non_manifold_edges(*mesh);

    // Count remaining issues
    size_t remaining_issues = mesh_validator_->count_non_manifold_edges(*mesh);
    auto end_time = std::chrono::high_resolution_clock::now();

    result.repair_time_ms = std::chrono::duration_cast<std::chrono::microseconds>(
        end_time - start_time).count() / 1000.0;
    result.repaired_issues = repaired;

    // Validation criteria
    result.passed = (remaining_issues == 0) && (repaired > 0);
    result.details = "Initial: " + std::to_string(initial_issues) +
                    " non-manifold edges, Repaired: " + std::to_string(repaired) +
                    ", Remaining: " + std::to_string(remaining_issues);

    std::cout << "  Non-manifold edge repair: " << (result.passed ? "PASSED" : "FAILED")
              << " - " << result.details << " (" << result.repair_time_ms << "ms)\n";

    return result;
}

ValidationResult MeshRepairValidationTestSuite::TestHoleRepair() {
    ValidationResult result;
    result.test_name = "Hole Repair";
    result.passed = false;
    result.repaired_issues = 0;
    result.repair_time_ms = 0.0;

    if (test_meshes_.find("defective_cube") == test_meshes_.end()) {
        result.details = "Test mesh not found";
        return result;
    }

    auto mesh = test_meshes_["defective_cube"];

    auto start_time = std::chrono::high_resolution_clock::now();

    // Count initial holes
    size_t initial_holes = mesh_validator_->count_holes(*mesh);

    // Repair holes
    size_t repaired = mesh_repairer_->repair_holes(*mesh);

    // Count remaining holes
    size_t remaining_holes = mesh_validator_->count_holes(*mesh);
    auto end_time = std::chrono::high_resolution_clock::now();

    result.repair_time_ms = std::chrono::duration_cast<std::chrono::microseconds>(
        end_time - start_time).count() / 1000.0;
    result.repaired_issues = repaired;

    // Validation criteria
    result.passed = (remaining_holes == 0) && (repaired > 0);
    result.details = "Initial: " + std::to_string(initial_holes) +
                    " holes, Repaired: " + std::to_string(repaired) +
                    ", Remaining: " + std::to_string(remaining_holes);

    std::cout << "  Hole repair: " << (result.passed ? "PASSED" : "FAILED")
              << " - " << result.details << " (" << result.repair_time_ms << "ms)\n";

    return result;
}

ValidationResult MeshRepairValidationTestSuite::TestDegenerateTriangleRepair() {
    ValidationResult result;
    result.test_name = "Degenerate Triangle Repair";
    result.passed = false;
    result.repaired_issues = 0;
    result.repair_time_ms = 0.0;

    if (test_meshes_.find("degenerate_mesh") == test_meshes_.end()) {
        result.details = "Test mesh not found";
        return result;
    }

    auto mesh = test_meshes_["degenerate_mesh"];

    auto start_time = std::chrono::high_resolution_clock::now();

    // Count initial degenerate triangles
    size_t initial_degenerate = mesh_validator_->count_degenerate_triangles(*mesh);

    // Remove degenerate triangles
    size_t repaired = mesh_repairer_->remove_degenerate_triangles(*mesh);

    // Count remaining degenerate triangles
    size_t remaining_degenerate = mesh_validator_->count_degenerate_triangles(*mesh);
    auto end_time = std::chrono::high_resolution_clock::now();

    result.repair_time_ms = std::chrono::duration_cast<std::chrono::microseconds>(
        end_time - start_time).count() / 1000.0;
    result.repaired_issues = repaired;

    // Validation criteria
    result.passed = (remaining_degenerate == 0) && (repaired > 0);
    result.details = "Initial: " + std::to_string(initial_degenerate) +
                    " degenerate triangles, Removed: " + std::to_string(repaired) +
                    ", Remaining: " + std::to_string(remaining_degenerate);

    std::cout << "  Degenerate triangle repair: " << (result.passed ? "PASSED" : "FAILED")
              << " - " << result.details << " (" << result.repair_time_ms << "ms)\n";

    return result;
}

ValidationResult MeshRepairValidationTestSuite::TestMeshOrientationRepair() {
    ValidationResult result;
    result.test_name = "Mesh Orientation Repair";
    result.passed = false;
    result.repaired_issues = 0;
    result.repair_time_ms = 0.0;

    // Create a mesh with mixed orientations
    std::vector<Triangle> mixed_orientation = {
        {{0, 0, 0}, {1, 0, 0}, {1, 1, 0}},  // Counter-clockwise
        {{1, 0, 0}, {0, 0, 0}, {1, 1, 0}},  // Clockwise
        {{0, 0, 1}, {1, 1, 1}, {0, 1, 1}},  // Mixed
        {{0, 1, 0}, {1, 1, 0}, {1, 1, 1}}   // Counter-clockwise
    };

    Mesh test_mesh(mixed_orientation);

    auto start_time = std::chrono::high_resolution_clock::now();

    // Count initial orientation issues
    size_t initial_issues = mesh_validator_->count_orientation_issues(test_mesh);

    // Fix mesh orientation
    size_t repaired = mesh_repairer_->fix_mesh_orientation(test_mesh);

    // Count remaining orientation issues
    size_t remaining_issues = mesh_validator_->count_orientation_issues(test_mesh);
    auto end_time = std::chrono::high_resolution_clock::now();

    result.repair_time_ms = std::chrono::duration_cast<std::chrono::microseconds>(
        end_time - start_time).count() / 1000.0;
    result.repaired_issues = repaired;

    // Validation criteria
    result.passed = (remaining_issues == 0) && (repaired > 0);
    result.details = "Initial: " + std::to_string(initial_issues) +
                    " orientation issues, Fixed: " + std::to_string(repaired) +
                    ", Remaining: " + std::to_string(remaining_issues);

    std::cout << "  Mesh orientation repair: " << (result.passed ? "PASSED" : "FAILED")
              << " - " << result.details << " (" << result.repair_time_ms << "ms)\n";

    return result;
}

ValidationResult MeshRepairValidationTestSuite::TestMeshBooleanRepair() {
    ValidationResult result;
    result.test_name = "Mesh Boolean Repair";
    result.passed = false;
    result.repaired_issues = 0;
    result.repair_time_ms = 0.0;

    // Create overlapping meshes that need boolean operations
    std::vector<Triangle> mesh1_triangles = {
        {{0, 0, 0}, {2, 0, 0}, {2, 2, 0}},
        {{0, 0, 0}, {2, 2, 0}, {0, 2, 0}}
    };

    std::vector<Triangle> mesh2_triangles = {
        {{1, 1, 0}, {3, 1, 0}, {3, 3, 0}},
        {{1, 1, 0}, {3, 3, 0}, {1, 3, 0}}
    };

    Mesh mesh1(mesh1_triangles);
    Mesh mesh2(mesh2_triangles);

    auto start_time = std::chrono::high_resolution_clock::now();

    // Perform boolean union to combine overlapping meshes
    Mesh result_mesh = mesh_repairer_->boolean_union(mesh1, mesh2);

    // Validate result
    bool is_valid = mesh_validator_->is_watertight(result_mesh);
    bool is_manifold = mesh_validator_->is_manifold(result_mesh);
    auto end_time = std::chrono::high_resolution_clock::now();

    result.repair_time_ms = std::chrono::duration_cast<std::chrono::microseconds>(
        end_time - start_time).count() / 1000.0;
    result.repaired_issues = (is_valid && is_manifold) ? 1 : 0;

    // Validation criteria
    result.passed = is_valid && is_manifold && (result_mesh.get_triangles().size() > 0);
    result.details = "Boolean union result: " + std::to_string(result_mesh.get_triangles().size()) +
                    " triangles, Watertight: " + (is_valid ? "Yes" : "No") +
                    ", Manifold: " + (is_manifold ? "Yes" : "No");

    std::cout << "  Mesh boolean repair: " << (result.passed ? "PASSED" : "FAILED")
              << " - " << result.details << " (" << result.repair_time_ms << "ms)\n";

    return result;
}

ValidationResult MeshRepairValidationTestSuite::TestMeshSimplification() {
    ValidationResult result;
    result.test_name = "Mesh Simplification";
    result.passed = false;
    result.repaired_issues = 0;
    result.repair_time_ms = 0.0;

    if (test_meshes_.find("complex_defect_model") == test_meshes_.end()) {
        // Create a complex mesh for simplification
        std::vector<Triangle> complex_triangles;
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_real_distribution<float> dis(-10.0f, 10.0f);

        for (int i = 0; i < 5000; ++i) {
            Vec3f v1 = {dis(gen), dis(gen), dis(gen)};
            Vec3f v2 = {dis(gen), dis(gen), dis(gen)};
            Vec3f v3 = {dis(gen), dis(gen), dis(gen)};
            complex_triangles.push_back({v1, v2, v3});
        }

        auto complex_mesh = std::make_shared<Mesh>(complex_triangles);
        test_meshes_["generated_complex"] = complex_mesh;
    }

    auto mesh = test_meshes_.count("complex_defect_model") ?
                test_meshes_["complex_defect_model"] :
                test_meshes_["generated_complex"];

    size_t original_triangles = mesh->get_triangles().size();

    auto start_time = std::chrono::high_resolution_clock::now();

    // Simplify mesh to 50% of original triangles
    Mesh simplified_mesh = mesh_repairer_->simplify_mesh(*mesh, 0.5);

    size_t simplified_triangles = simplified_mesh.get_triangles().size();
    bool is_valid = mesh_validator_->is_manifold(simplified_mesh);
    auto end_time = std::chrono::high_resolution_clock::now();

    result.repair_time_ms = std::chrono::duration_cast<std::chrono::microseconds>(
        end_time - start_time).count() / 1000.0;
    result.repaired_issues = original_triangles - simplified_triangles;

    // Validation criteria: should reduce triangle count while maintaining validity
    double reduction_ratio = 1.0 - (double)simplified_triangles / original_triangles;
    result.passed = is_valid && (reduction_ratio >= 0.4) && (reduction_ratio <= 0.6);
    result.details = "Original: " + std::to_string(original_triangles) +
                    " triangles, Simplified: " + std::to_string(simplified_triangles) +
                    " triangles (" + std::to_string(reduction_ratio * 100) + "% reduction)";

    std::cout << "  Mesh simplification: " << (result.passed ? "PASSED" : "FAILED")
              << " - " << result.details << " (" << result.repair_time_ms << "ms)\n";

    return result;
}

ValidationResult MeshRepairValidationTestSuite::TestMeshSmoothing() {
    ValidationResult result;
    result.test_name = "Mesh Smoothing";
    result.passed = false;
    result.repaired_issues = 0;
    result.repair_time_ms = 0.0;

    // Create a noisy mesh
    std::vector<Triangle> noisy_triangles;
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<float> dis(-1.0f, 1.0f);

    // Create a sphere with noise
    const int segments = 20;
    const float radius = 5.0f;

    for (int i = 0; i < segments; ++i) {
        for (int j = 0; j < segments; ++j) {
            float theta1 = (float)i * 2.0f * M_PI / segments;
            float theta2 = (float)(i + 1) * 2.0f * M_PI / segments;
            float phi1 = (float)j * M_PI / segments;
            float phi2 = (float)(j + 1) * M_PI / segments;

            // Add noise to vertices
            Vec3f v1 = {radius * sin(phi1) * cos(theta1) + dis(gen) * 0.1f,
                       radius * sin(phi1) * sin(theta1) + dis(gen) * 0.1f,
                       radius * cos(phi1) + dis(gen) * 0.1f};
            Vec3f v2 = {radius * sin(phi1) * cos(theta2) + dis(gen) * 0.1f,
                       radius * sin(phi1) * sin(theta2) + dis(gen) * 0.1f,
                       radius * cos(phi1) + dis(gen) * 0.1f};
            Vec3f v3 = {radius * sin(phi2) * cos(theta2) + dis(gen) * 0.1f,
                       radius * sin(phi2) * sin(theta2) + dis(gen) * 0.1f,
                       radius * cos(phi2) + dis(gen) * 0.1f};

            noisy_triangles.push_back({v1, v2, v3});
            noisy_triangles.push_back({v1, v3, {radius * sin(phi2) * cos(theta1) + dis(gen) * 0.1f,
                                                  radius * sin(phi2) * sin(theta1) + dis(gen) * 0.1f,
                                                  radius * cos(phi2) + dis(gen) * 0.1f}});
        }
    }

    Mesh noisy_mesh(noisy_triangles);

    auto start_time = std::chrono::high_resolution_clock::now();

    // Apply smoothing
    Mesh smoothed_mesh = mesh_repairer_->smooth_mesh(noisy_mesh, 3);

    // Calculate smoothness improvement
    double original_roughness = mesh_validator_->calculate_surface_roughness(noisy_mesh);
    double smoothed_roughness = mesh_validator_->calculate_surface_roughness(smoothed_mesh);
    bool is_valid = mesh_validator_->is_manifold(smoothed_mesh);
    auto end_time = std::chrono::high_resolution_clock::now();

    result.repair_time_ms = std::chrono::duration_cast<std::chrono::microseconds>(
        end_time - start_time).count() / 1000.0;
    result.repaired_issues = (smoothed_roughness < original_roughness) ? 1 : 0;

    // Validation criteria: should reduce surface roughness while maintaining validity
    double improvement_ratio = 1.0 - (smoothed_roughness / original_roughness);
    result.passed = is_valid && (improvement_ratio > 0.1);
    result.details = "Original roughness: " + std::to_string(original_roughness) +
                    ", Smoothed roughness: " + std::to_string(smoothed_roughness) +
                    " (" + std::to_string(improvement_ratio * 100) + "% improvement)";

    std::cout << "  Mesh smoothing: " << (result.passed ? "PASSED" : "FAILED")
              << " - " << result.details << " (" << result.repair_time_ms << "ms)\n";

    return result;
}

ValidationResult MeshRepairValidationTestSuite::TestMeshDecimation() {
    ValidationResult result;
    result.test_name = "Mesh Decimation";
    result.passed = false;
    result.repaired_issues = 0;
    result.repair_time_ms = 0.0;

    // Create a high-poly mesh
    std::vector<Triangle> high_poly_triangles;
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<float> dis(-20.0f, 20.0f);

    for (int i = 0; i < 10000; ++i) {
        Vec3f v1 = {dis(gen), dis(gen), dis(gen)};
        Vec3f v2 = {dis(gen), dis(gen), dis(gen)};
        Vec3f v3 = {dis(gen), dis(gen), dis(gen)};
        high_poly_triangles.push_back({v1, v2, v3});
    }

    Mesh high_poly_mesh(high_poly_triangles);
    size_t original_triangles = high_poly_mesh.get_triangles().size();

    auto start_time = std::chrono::high_resolution_clock::now();

    // Decimate to 10% of original triangles
    Mesh decimated_mesh = mesh_repairer_->decimate_mesh(high_poly_mesh, 0.1);

    size_t decimated_triangles = decimated_mesh.get_triangles().size();
    bool is_valid = mesh_validator_->is_manifold(decimated_mesh);
    bool is_watertight = mesh_validator_->is_watertight(decimated_mesh);
    auto end_time = std::chrono::high_resolution_clock::now();

    result.repair_time_ms = std::chrono::duration_cast<std::chrono::microseconds>(
        end_time - start_time).count() / 1000.0;
    result.repaired_issues = original_triangles - decimated_triangles;

    // Validation criteria: aggressive decimation while maintaining basic validity
    double decimation_ratio = 1.0 - (double)decimated_triangles / original_triangles;
    result.passed = is_valid && (decimation_ratio >= 0.85) && (decimation_ratio <= 0.95);
    result.details = "Original: " + std::to_string(original_triangles) +
                    " triangles, Decimated: " + std::to_string(decimated_triangles) +
                    " triangles (" + std::to_string(decimation_ratio * 100) + "% reduction)";

    std::cout << "  Mesh decimation: " << (result.passed ? "PASSED" : "FAILED")
              << " - " << result.details << " (" << result.repair_time_ms << "ms)\n";

    return result;
}

ValidationResult MeshRepairValidationTestSuite::TestMeshRemeshing() {
    ValidationResult result;
    result.test_name = "Mesh Remeshing";
    result.passed = false;
    result.repaired_issues = 0;
    result.repair_time_ms = 0.0;

    // Create an irregular mesh
    std::vector<Triangle> irregular_triangles;
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<float> dis(-5.0f, 5.0f);

    for (int i = 0; i < 2000; ++i) {
        Vec3f v1 = {dis(gen), dis(gen), dis(gen)};
        Vec3f v2 = {dis(gen), dis(gen), dis(gen)};
        Vec3f v3 = {dis(gen), dis(gen), dis(gen)};
        irregular_triangles.push_back({v1, v2, v3});
    }

    Mesh irregular_mesh(irregular_triangles);
    size_t original_triangles = irregular_mesh.get_triangles().size();

    auto start_time = std::chrono::high_resolution_clock::now();

    // Remesh to improve triangle quality
    Mesh remeshed_mesh = mesh_repairer_->remesh_mesh(irregular_mesh);

    size_t remeshed_triangles = remeshed_mesh.get_triangles().size();
    bool is_valid = mesh_validator_->is_manifold(remeshed_mesh);

    // Calculate triangle quality improvement
    double original_quality = mesh_validator_->calculate_average_triangle_quality(irregular_mesh);
    double remeshed_quality = mesh_validator_->calculate_average_triangle_quality(remeshed_mesh);
    auto end_time = std::chrono::high_resolution_clock::now();

    result.repair_time_ms = std::chrono::duration_cast<std::chrono::microseconds>(
        end_time - start_time).count() / 1000.0;
    result.repaired_issues = (remeshed_quality > original_quality) ? 1 : 0;

    // Validation criteria: should improve triangle quality
    double quality_improvement = (remeshed_quality - original_quality) / original_quality;
    result.passed = is_valid && (quality_improvement > 0.1);
    result.details = "Original quality: " + std::to_string(original_quality) +
                    ", Remeshed quality: " + std::to_string(remeshed_quality) +
                    " (" + std::to_string(quality_improvement * 100) + "% improvement)";

    std::cout << "  Mesh remeshing: " << (result.passed ? "PASSED" : "FAILED")
              << " - " << result.details << " (" << result.repair_time_ms << "ms)\n";

    return result;
}

ValidationResult MeshRepairValidationTestSuite::TestMeshValidation() {
    ValidationResult result;
    result.test_name = "Mesh Validation";
    result.passed = false;
    result.repaired_issues = 0;
    result.repair_time_ms = 0.0;

    if (test_meshes_.empty()) {
        result.details = "No test meshes available";
        return result;
    }

    auto start_time = std::chrono::high_resolution_clock::now();

    // Validate all test meshes
    std::vector<std::string> validation_results;
    int valid_meshes = 0;
    int total_issues = 0;

    for (const auto& [name, mesh] : test_meshes_) {
        MeshValidationReport report = mesh_validator_->validate_mesh(*mesh);

        std::string mesh_result = name + ": ";
        if (report.is_valid) {
            mesh_result += "VALID";
            valid_meshes++;
        } else {
            mesh_result += "INVALID (" + std::to_string(report.issues.size()) + " issues)";
            total_issues += report.issues.size();
        }
        validation_results.push_back(mesh_result);
    }

    auto end_time = std::chrono::high_resolution_clock::now();

    result.repair_time_ms = std::chrono::duration_cast<std::chrono::microseconds>(
        end_time - start_time).count() / 1000.0;
    result.repaired_issues = total_issues;

    // Validation criteria: should successfully validate all meshes
    double validity_ratio = (double)valid_meshes / test_meshes_.size();
    result.passed = validity_ratio >= 0.8; // Allow some test meshes to be invalid by design
    result.details = "Validated " + std::to_string(valid_meshes) + "/" +
                    std::to_string(test_meshes_.size()) + " meshes (" +
                    std::to_string(total_issues) + " total issues found)";

    std::cout << "  Mesh validation: " << (result.passed ? "PASSED" : "FAILED")
              << " - " << result.details << " (" << result.repair_time_ms << "ms)\n";

    // Print detailed validation results
    for (const auto& res : validation_results) {
        std::cout << "    " << res << "\n";
    }

    return result;
}

// Run all mesh repair validation tests
std::vector<ValidationResult> MeshRepairValidationTestSuite::RunAllTests() {
    std::cout << "\n=== Running Mesh Repair Validation Tests ===\n";

    std::vector<ValidationResult> results;

    // Run all validation tests
    results.push_back(TestNonManifoldEdgeRepair());
    results.push_back(TestHoleRepair());
    results.push_back(TestDegenerateTriangleRepair());
    results.push_back(TestMeshOrientationRepair());
    results.push_back(TestMeshBooleanRepair());
    results.push_back(TestMeshSimplification());
    results.push_back(TestMeshSmoothing());
    results.push_back(TestMeshDecimation());
    results.push_back(TestMeshRemeshing());
    results.push_back(TestMeshValidation());

    // Print summary
    std::cout << "\nMesh Repair Validation Summary:\n";
    int passed_tests = 0;
    double total_repair_time = 0.0;
    int total_issues_repaired = 0;

    for (const auto& result : results) {
        if (result.passed) passed_tests++;
        total_repair_time += result.repair_time_ms;
        total_issues_repaired += result.repaired_issues;

        std::cout << "  " << result.test_name << ": "
                  << (result.passed ? "PASS" : "FAIL") << " - "
                  << result.details << "\n";
    }

    double pass_rate = (double)passed_tests / results.size() * 100.0;
    std::cout << "\nOverall Results:\n";
    std::cout << "  Pass Rate: " << pass_rate << "% (" << passed_tests << "/" << results.size() << " tests)\n";
    std::cout << "  Total Repair Time: " << total_repair_time << "ms\n";
    std::cout << "  Total Issues Repaired: " << total_issues_repaired << "\n";

    return results;
}

} // namespace qa
} // namespace turbo_snail