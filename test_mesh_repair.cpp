/**
 * @file test_mesh_repair.cpp
 * @brief Test program for mesh repair algorithms
 */

#include "mesh_repair.hpp"
#include <iostream>
#include <fstream>
#include <chrono>

void PrintValidationResult(const MeshValidationResult& result) {
    std::cout << "\n=== Mesh Validation Results ===" << std::endl;
    std::cout << "Mesh Quality Score: " << (result.mesh_quality_score * 100.0f) << "%" << std::endl;
    std::cout << "Is Valid: " << (result.is_valid ? "Yes" : "No") << std::endl;
    std::cout << "Is Watertight: " << (result.is_watertight ? "Yes" : "No") << std::endl;
    std::cout << "Triangles: " << result.triangle_count << std::endl;
    std::cout << "Vertices: " << result.vertex_count << std::endl;
    std::cout << "Edges: " << result.edge_count << std::endl;

    std::cout << "\nIssues Detected:" << std::endl;
    if (result.has_degenerate_triangles) {
        std::cout << "  - Degenerate triangles: " << result.degenerate_triangle_count << std::endl;
    }
    if (result.has_non_manifold_edges) {
        std::cout << "  - Non-manifold edges: " << result.non_manifold_edge_count << std::endl;
    }
    if (result.has_holes) {
        std::cout << "  - Holes: " << result.hole_count << std::endl;
    }
    if (result.has_self_intersections) {
        std::cout << "  - Self-intersections: " << result.self_intersection_count << std::endl;
    }
    if (result.has_inconsistent_normals) {
        std::cout << "  - Inconsistent normals: " << result.inconsistent_normal_count << std::endl;
    }

    if (result.issues.empty()) {
        std::cout << "  No issues detected" << std::endl;
    }

    if (!result.warnings.empty()) {
        std::cout << "\nWarnings:" << std::endl;
        for (const auto& warning : result.warnings) {
            std::cout << "  - " << warning << std::endl;
        }
    }
}

void PrintQualityAssessment(const MeshQualityAssessment& assessment) {
    std::cout << "\n=== Quality Assessment ===" << std::endl;
    std::cout << "Printability Score: " << (assessment.printability_score * 100.0f) << "%" << std::endl;
    std::cout << "Is Printable: " << (assessment.is_printable ? "Yes" : "No") << std::endl;
    std::cout << "Surface Quality: " << (assessment.surface_quality * 100.0f) << "%" << std::endl;
    std::cout << "Wall Thickness Score: " << (assessment.wall_thickness_score * 100.0f) << "%" << std::endl;
    std::cout << "Structural Integrity: " << (assessment.structural_integrity * 100.0f) << "%" << std::endl;
    std::cout << "Overhang Risk: " << (assessment.overhang_risk * 100.0f) << "%" << std::endl;

    std::cout << "\nFeatures:" << std::endl;
    std::cout << "  - Has thin walls: " << (assessment.has_thin_walls ? "Yes" : "No") << std::endl;
    std::cout << "  - Has overhangs: " << (assessment.has_overhangs ? "Yes" : "No") << std::endl;
    std::cout << "  - Needs supports: " << (assessment.needs_supports ? "Yes" : "No") << std::endl;
    std::cout << "  - Support complexity: " << (assessment.support_complexity * 100.0f) << "%" << std::endl;

    if (!assessment.recommendations.empty()) {
        std::cout << "\nRecommendations:" << std::endl;
        for (const auto& rec : assessment.recommendations) {
            std::cout << "  - " << rec << std::endl;
        }
    }

    if (!assessment.critical_issues.empty()) {
        std::cout << "\nCritical Issues:" << std::endl;
        for (const auto& issue : assessment.critical_issues) {
            std::cout << "  - " << issue << std::endl;
        }
    }
}

void PrintRepairStats(const MeshRepairStats& stats) {
    std::cout << "\n=== Repair Statistics ===" << std::endl;
    std::cout << "Repair Time: " << stats.repair_time_ms << " ms" << std::endl;
    std::cout << "Holes Filled: " << stats.holes_filled << std::endl;
    std::cout << "Degenerate Triangles Removed: " << stats.degenerate_triangles_removed << std::endl;
    std::cout << "Vertices Merged: " << stats.vertices_merged << std::endl;
    std::cout << "Non-manifold Edges Fixed: " << stats.non_manifold_edges_fixed << std::endl;
    std::cout << "Self-intersections Resolved: " << stats.self_intersections_resolved << std::endl;
    std::cout << "Triangles Added: " << stats.triangles_added << std::endl;
    std::cout << "Triangles Removed: " << stats.triangles_removed << std::endl;
}

// Create a test model with known issues
Model3D CreateTestModelWithIssues() {
    Model3D model;

    // Add some valid triangles
    Triangle tri1 = {
        {0.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f}, {0.5f, 1.0f, 0.0f},
        {0.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 1.0f}
    };
    model.triangles.push_back(tri1);

    // Add a degenerate triangle (zero area)
    Triangle tri2 = {
        {1.0f, 1.0f, 0.0f}, {1.0f, 1.0f, 0.0f}, {1.0f, 1.0f, 0.0f},
        {0.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 1.0f}
    };
    model.triangles.push_back(tri2);

    // Add a triangle with inconsistent normal
    Triangle tri3 = {
        {2.0f, 0.0f, 0.0f}, {3.0f, 0.0f, 0.0f}, {2.5f, 1.0f, 0.0f},
        {0.0f, 0.0f, -1.0f}, {0.0f, 0.0f, -1.0f}, {0.0f, 0.0f, -1.0f}  // Wrong normal direction
    };
    model.triangles.push_back(tri3);

    // Update bounds and metrics
    for (const auto& tri : model.triangles) {
        for (int j = 0; j < 3; j++) {
            model.bounds_min[j] = std::min(model.bounds_min[j], tri.v1[j]);
            model.bounds_min[j] = std::min(model.bounds_min[j], tri.v2[j]);
            model.bounds_min[j] = std::min(model.bounds_min[j], tri.v3[j]);
            model.bounds_max[j] = std::max(model.bounds_max[j], tri.v1[j]);
            model.bounds_max[j] = std::max(model.bounds_max[j], tri.v2[j]);
            model.bounds_max[j] = std::max(model.bounds_max[j], tri.v3[j]);
        }
    }

    model.triangle_count = model.triangles.size();
    return model;
}

int main() {
    std::cout << "TurboSnail Mesh Repair System Test" << std::endl;
    std::cout << "=================================" << std::endl;

    MeshRepair repair;

    // Test 1: Create a model with known issues
    std::cout << "\nTest 1: Creating model with known issues..." << std::endl;
    Model3D test_model = CreateTestModelWithIssues();
    std::cout << "Created test model with " << test_model.triangles.size() << " triangles" << std::endl;

    // Test 2: Validate the model
    std::cout << "\nTest 2: Validating model..." << std::endl;
    auto start_time = std::chrono::high_resolution_clock::now();
    MeshValidationResult validation = repair.ValidateMesh(test_model);
    auto end_time = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

    PrintValidationResult(validation);
    std::cout << "Validation completed in " << duration.count() << " ms" << std::endl;

    // Test 3: Perform quality assessment
    std::cout << "\nTest 3: Quality assessment..." << std::endl;
    MeshQualityAssessment assessment = repair.AssessMeshQuality(test_model);
    PrintQualityAssessment(assessment);

    // Test 4: Repair the model
    std::cout << "\nTest 4: Repairing model..." << std::endl;
    start_time = std::chrono::high_resolution_clock::now();
    MeshRepairStats stats = repair.RepairMesh(test_model, validation);
    end_time = std::chrono::high_resolution_clock::now();
    duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

    PrintRepairStats(stats);
    std::cout << "Repair completed in " << duration.count() << " ms" << std::endl;

    // Test 5: Re-validate after repair
    std::cout << "\nTest 5: Re-validating after repair..." << std::endl;
    MeshValidationResult post_repair_validation = repair.ValidateMesh(test_model);
    PrintValidationResult(post_repair_validation);

    // Test 6: Final quality assessment
    std::cout << "\nTest 6: Final quality assessment..." << std::endl;
    MeshQualityAssessment post_repair_assessment = repair.AssessMeshQuality(test_model);
    PrintQualityAssessment(post_repair_assessment);

    // Summary
    std::cout << "\n=== Test Summary ===" << std::endl;
    std::cout << "Initial Quality: " << (validation.mesh_quality_score * 100.0f) << "%" << std::endl;
    std::cout << "Final Quality: " << (post_repair_validation.mesh_quality_score * 100.0f) << "%" << std::endl;
    std::cout << "Quality Improvement: " << ((post_repair_validation.mesh_quality_score - validation.mesh_quality_score) * 100.0f) << "%" << std::endl;
    std::cout << "Issues Resolved: " << (stats.holes_filled + stats.degenerate_triangles_removed + stats.self_intersections_resolved) << std::endl;

    if (post_repair_assessment.is_printable) {
        std::cout << "✓ Model is now ready for 3D printing!" << std::endl;
    } else {
        std::cout << "⚠ Model still has issues that may affect printing" << std::endl;
    }

    return 0;
}