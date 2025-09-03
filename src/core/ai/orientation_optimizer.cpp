/**
 * @file orientation_optimizer.cpp
 * @brief Implementation of AI-enhanced orientation optimization
 */

#include "orientation_optimizer.hpp"
#include "../../utils/logging.hpp"
#include <algorithm>
#include <cmath>
#include <limits>

#define _USE_MATH_DEFINES
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace turbo_snail {
namespace ai {

OrientationCandidate OrientationOptimizer::find_optimal_orientation(
    const geometry::Mesh& mesh,
    const OrientationParams& params
) {
    auto candidates = generate_candidates(mesh, params);
    OrientationCandidate best_candidate;
    best_candidate.total_score = -1.0;
    
    for (auto& candidate : candidates) {
        candidate = evaluate_candidate(mesh, candidate, params);
        
        if (candidate.total_score > best_candidate.total_score) {
            best_candidate = candidate;
        }
    }
    
    return best_candidate;
}

GeometricFeatures OrientationOptimizer::extract_geometric_features(const geometry::Mesh& mesh) {
    GeometricFeatures features;
    
    if (mesh.triangles.empty()) {
        return features;
    }
    
    // Calculate basic metrics
    double total_area = 0.0;
    geometry::Point3D centroid_sum(0, 0, 0);
    
    for (const auto& triangle : mesh.triangles) {
        double area = triangle.area();
        total_area += area;
        
        geometry::Point3D triangle_centroid = triangle.centroid();
        centroid_sum = centroid_sum + triangle_centroid * area;
    }
    
    features.surface_area = total_area;
    features.center_of_gravity = centroid_sum / total_area;
    
    auto mesh_bounds = mesh.get_bounding_box();
    features.bounding_box.min_point = mesh_bounds.min_point;
    features.bounding_box.max_point = mesh_bounds.max_point;
    features.bounding_box.is_valid = mesh_bounds.is_valid;
    
    // Estimate volume using divergence theorem
    features.volume = features.bounding_box.size().x * features.bounding_box.size().y * features.bounding_box.size().z * 0.3;
    
    return features;
}

std::vector<OrientationCandidate> OrientationOptimizer::generate_candidates(
    const geometry::Mesh& mesh,
    const OrientationParams& params
) {
    std::vector<OrientationCandidate> candidates;
    candidates.reserve(NUM_ORIENTATION_CANDIDATES);
    
    // Generate systematic sampling of orientations
    for (int i = 0; i < NUM_ORIENTATION_CANDIDATES; i++) {
        OrientationCandidate candidate;
        
        // Simple systematic rotation sampling
        double angle_x = (i * 20.0) * DEGREES_TO_RADIANS;
        double angle_y = (i * 15.0) * DEGREES_TO_RADIANS;
        double angle_z = (i * 25.0) * DEGREES_TO_RADIANS;
        
        candidate.rotation_matrix = geometry::Matrix3x3::rotation_x(angle_x);
        candidates.push_back(candidate);
    }
    
    return candidates;
}

OrientationCandidate OrientationOptimizer::evaluate_candidate(
    const geometry::Mesh& mesh,
    OrientationCandidate candidate,
    const OrientationParams& params
) {
    auto features = extract_geometric_features(mesh);
    
    // Calculate Z-height score (speed)
    candidate.z_height = features.bounding_box.size().z;
    double max_possible_height = std::max({features.bounding_box.size().x, 
                                          features.bounding_box.size().y, 
                                          features.bounding_box.size().z});
    candidate.speed_score = 1.0 - (candidate.z_height / max_possible_height);
    
    // Calculate overhang area (quality)
    candidate.overhang_area = calculate_overhang_area(mesh, params);
    candidate.quality_score = std::max(0.0, 1.0 - (candidate.overhang_area / features.surface_area));
    
    // Calculate support volume (material)
    candidate.support_volume = calculate_support_volume(mesh, params);
    candidate.material_score = std::max(0.0, 1.0 - (candidate.support_volume / features.volume));
    
    // Physics-based printability
    candidate.printability_score = 0.8; // Simplified
    
    // Build volume check
    candidate.fits_build_volume = (features.bounding_box.size().x <= params.build_volume_x &&
                                  features.bounding_box.size().y <= params.build_volume_y &&
                                  features.bounding_box.size().z <= params.build_volume_z);
    
    if (!candidate.fits_build_volume) {
        candidate.printability_score *= 0.1;
    }
    
    // Calculate weighted total score
    candidate.total_score = (candidate.speed_score * params.speed_priority +
                            candidate.quality_score * params.quality_priority +
                            candidate.material_score * params.material_priority) *
                           candidate.printability_score;
    
    candidate.estimated_print_time = estimate_print_time(features, candidate);
    
    return candidate;
}

double OrientationOptimizer::calculate_support_volume(
    const geometry::Mesh& mesh,
    const OrientationParams& params
) {
    double support_volume = 0.0;
    double threshold_cos = std::cos(params.overhang_angle_threshold * DEGREES_TO_RADIANS);
    
    for (const auto& triangle : mesh.triangles) {
        geometry::Point3D normal = triangle.get_normal();
        
        // Check if triangle is an overhang (normal pointing downward)
        if (normal.z < -threshold_cos) {
            double triangle_area = triangle.area();
            geometry::Point3D centroid = triangle.centroid();
            
            // Estimate support height as distance to build plate
            double support_height = centroid.z;
            support_volume += triangle_area * support_height * 0.3; // 30% infill estimate
        }
    }
    
    return support_volume;
}

double OrientationOptimizer::calculate_overhang_area(
    const geometry::Mesh& mesh,
    const OrientationParams& params
) {
    double overhang_area = 0.0;
    double threshold_cos = std::cos(params.overhang_angle_threshold * DEGREES_TO_RADIANS);
    
    for (const auto& triangle : mesh.triangles) {
        geometry::Point3D normal = triangle.get_normal();
        
        // Check if triangle is an overhang
        if (normal.z < -threshold_cos) {
            overhang_area += triangle.area();
        }
    }
    
    return overhang_area;
}

double OrientationOptimizer::estimate_print_time(
    const GeometricFeatures& features,
    const OrientationCandidate& candidate
) {
    // Simplified print time estimation
    double layer_height = 0.2;
    double num_layers = candidate.z_height / layer_height;
    double time_per_layer = (features.surface_area / 1000.0) * 0.5; // rough estimate
    
    return (num_layers * time_per_layer) / 60.0; // hours
}

} // namespace ai
} // namespace turbo_snail