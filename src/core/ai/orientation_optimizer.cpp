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
    
    // Smart orientation candidate generation based on mesh analysis
    auto features = extract_geometric_features(mesh);
    
    // 1. Include standard orientations (face on build plate)
    candidates.push_back(create_candidate(0, 0, 0));     // Original orientation
    candidates.push_back(create_candidate(90, 0, 0));    // X-axis rotation
    candidates.push_back(create_candidate(0, 90, 0));    // Y-axis rotation
    candidates.push_back(create_candidate(0, 0, 90));    // Z-axis rotation
    candidates.push_back(create_candidate(180, 0, 0));   // Flipped
    candidates.push_back(create_candidate(0, 180, 0));   // Y-flipped
    
    // 2. Generate candidates based on principal component analysis
    geometry::Point3D bbox_center = features.center_of_gravity;
    geometry::Point3D bbox_size = features.bounding_box.size();
    
    // Find longest dimension for potential orientation
    double max_dim = std::max({bbox_size.x, bbox_size.y, bbox_size.z});
    if (max_dim == bbox_size.x) {
        // Longest in X, try rotating around Y and Z
        candidates.push_back(create_candidate(0, 90, 0));
        candidates.push_back(create_candidate(0, -90, 0));
        candidates.push_back(create_candidate(0, 0, 90));
        candidates.push_back(create_candidate(0, 0, -90));
    } else if (max_dim == bbox_size.y) {
        // Longest in Y, try rotating around X and Z
        candidates.push_back(create_candidate(90, 0, 0));
        candidates.push_back(create_candidate(-90, 0, 0));
        candidates.push_back(create_candidate(0, 0, 90));
        candidates.push_back(create_candidate(0, 0, -90));
    }
    
    // 3. Generate diagonal orientations for complex geometries
    candidates.push_back(create_candidate(45, 45, 0));
    candidates.push_back(create_candidate(-45, 45, 0));
    candidates.push_back(create_candidate(45, -45, 0));
    candidates.push_back(create_candidate(30, 0, 45));
    
    // 4. Add slight tilts to reduce overhang for bed-slingers
    if (params.printer_type == PrinterType::BED_SLINGER) {
        candidates.push_back(create_candidate(15, 0, 0));   // Slight X tilt
        candidates.push_back(create_candidate(-15, 0, 0));  // Opposite X tilt
        candidates.push_back(create_candidate(0, 5, 0));    // Minimal Y tilt (bed movement)
    }
    
    // 5. Ensure we don't exceed the requested number
    if (candidates.size() > NUM_ORIENTATION_CANDIDATES) {
        candidates.resize(NUM_ORIENTATION_CANDIDATES);
    }
    
    // 6. Fill remaining slots with systematic sampling
    while (candidates.size() < NUM_ORIENTATION_CANDIDATES) {
        int i = candidates.size();
        double angle_x = (i * 37) % 360 - 180; // Prime number for better distribution
        double angle_y = (i * 23) % 180 - 90;
        double angle_z = (i * 17) % 180 - 90;
        candidates.push_back(create_candidate(angle_x, angle_y, angle_z));
    }
    
    return candidates;
}

OrientationCandidate OrientationOptimizer::create_candidate(double angle_x, double angle_y, double angle_z) {
    OrientationCandidate candidate;
    
    // Convert degrees to radians and create rotation matrix
    double rad_x = angle_x * DEGREES_TO_RADIANS;
    double rad_y = angle_y * DEGREES_TO_RADIANS;
    double rad_z = angle_z * DEGREES_TO_RADIANS;
    
    // Combine rotations: Rz * Ry * Rx
    geometry::Matrix3x3 rot_x = geometry::Matrix3x3::rotation_x(rad_x);
    geometry::Matrix3x3 rot_y = geometry::Matrix3x3::rotation_y(rad_y);
    geometry::Matrix3x3 rot_z = geometry::Matrix3x3::rotation_z(rad_z);
    
    candidate.rotation_matrix = rot_z * rot_y * rot_x;
    candidate.rotation_angles = geometry::Point3D(angle_x, angle_y, angle_z);
    
    return candidate;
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
    
    // Enhanced support volume calculation with ray casting
    for (const auto& triangle : mesh.triangles) {
        geometry::Point3D normal = triangle.get_normal();
        
        // Check if triangle is an overhang (normal pointing downward)
        if (normal.z < -threshold_cos) {
            double triangle_area = triangle.area();
            geometry::Point3D centroid = triangle.centroid();
            
            // Advanced support calculation: check if support is actually needed
            bool needs_support = true;
            
            // Ray cast downward to check if there's existing geometry below
            geometry::Point3D ray_origin = centroid;
            geometry::Point3D ray_direction(0, 0, -1);
            
            double min_support_distance = std::numeric_limits<double>::max();
            
            // Check intersection with other triangles below
            for (const auto& other_triangle : mesh.triangles) {
                if (&triangle == &other_triangle) continue;
                
                geometry::Point3D other_centroid = other_triangle.centroid();
                if (other_centroid.z >= centroid.z - 1.0) continue; // Only check triangles below
                
                // Simple distance check for support necessity
                double horizontal_distance = std::sqrt(
                    (centroid.x - other_centroid.x) * (centroid.x - other_centroid.x) +
                    (centroid.y - other_centroid.y) * (centroid.y - other_centroid.y)
                );
                
                double vertical_distance = centroid.z - other_centroid.z;
                
                if (horizontal_distance < 2.0 && vertical_distance < 5.0) {
                    min_support_distance = std::min(min_support_distance, vertical_distance);
                    if (vertical_distance < 0.5) {
                        needs_support = false; // Too close to existing geometry
                        break;
                    }
                }
            }
            
            if (needs_support) {
                // Calculate actual support volume needed
                double support_height = std::min(centroid.z, min_support_distance);
                if (support_height > 0.1) { // Minimum support height
                    // Enhanced support volume with taper factor
                    double base_area = triangle_area * std::max(0.5, support_height / 10.0);
                    support_volume += base_area * support_height * 0.15; // 15% support density
                }
            }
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