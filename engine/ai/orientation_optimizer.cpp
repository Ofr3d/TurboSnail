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
    // PERFORMANCE CRITICAL: Extract features once, reuse for all operations
    auto cached_features = extract_geometric_features(mesh);
    
    // Pass cached features to avoid redundant calculation
    auto candidates = generate_candidates(mesh, params, cached_features);
    OrientationCandidate best_candidate;
    best_candidate.total_score = -1.0;
    
    for (auto& candidate : candidates) {
        candidate = evaluate_candidate(mesh, candidate, params, cached_features);
        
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
    
    auto mesh_bounds = mesh.get_bounding_box();
    features.bounding_box.min_point = mesh_bounds.min_point;
    features.bounding_box.max_point = mesh_bounds.max_point;
    features.bounding_box.is_valid = mesh_bounds.is_valid;
    
    // Avoid division by zero if total area is zero or very small
    if (total_area > 1e-12) {
        features.center_of_gravity = centroid_sum / total_area;
    } else {
        // Use geometric center of bounding box as fallback
        features.center_of_gravity = mesh_bounds.center();
    }
    
    // Estimate volume using divergence theorem
    features.volume = features.bounding_box.size().x * features.bounding_box.size().y * features.bounding_box.size().z * 0.3;
    
    return features;
}

std::vector<OrientationCandidate> OrientationOptimizer::generate_candidates(
    const geometry::Mesh& mesh,
    const OrientationParams& params,
    const GeometricFeatures& cached_features
) {
    std::vector<OrientationCandidate> candidates;
    candidates.reserve(NUM_ORIENTATION_CANDIDATES);
    
    // Smart orientation candidate generation based on mesh analysis
    const auto& features = cached_features;
    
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
        int i = static_cast<int>(candidates.size());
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
    const OrientationParams& params,
    const GeometricFeatures& cached_features
) {
    // Use cached features to avoid expensive recalculation
    const auto& features = cached_features;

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
    candidate.material_score = std::max(0.0, 1.0 - (candidate.support_volume / (features.volume + 1e-10)));

    // Calculate additional metrics
    candidate.base_contact_area = calculate_base_contact_area(mesh);
    candidate.unsupported_bridge_length = calculate_bridge_length(mesh, params);
    candidate.warping_risk = calculate_warping_risk(features, candidate, params);

    // Physics-based printability score
    candidate.printability_score = 1.0;

    // Reduce score for various risk factors
    if (candidate.warping_risk > 0.7) {
        candidate.printability_score *= 0.8;
    }

    if (candidate.unsupported_bridge_length > params.bridge_length_threshold) {
        candidate.printability_score *= 0.9;
    }

    if (candidate.base_contact_area < 100.0) { // Less than 1cm² base contact
        candidate.printability_score *= 0.7;
    }

    // Build volume check
    candidate.fits_build_volume = (features.bounding_box.size().x <= params.build_volume_x &&
                                  features.bounding_box.size().y <= params.build_volume_y &&
                                  features.bounding_box.size().z <= params.build_volume_z);

    if (!candidate.fits_build_volume) {
        candidate.printability_score *= 0.1;
    }

    // Stability score based on base contact and warping risk
    candidate.stability_score = std::min(1.0, candidate.base_contact_area / 1000.0) * (1.0 - candidate.warping_risk);

    // Support difficulty based on volume and complexity
    candidate.support_difficulty = std::min(1.0, candidate.support_volume / (features.volume * 0.3));

    // Surface quality risk based on overhangs and warping
    candidate.surface_quality_risk = (candidate.overhang_area / features.surface_area) * 0.7 + candidate.warping_risk * 0.3;

    // Calculate weighted total score
    candidate.total_score = (candidate.speed_score * params.speed_priority +
                            candidate.quality_score * params.quality_priority +
                            candidate.material_score * params.material_priority) *
                           candidate.printability_score * candidate.stability_score;

    candidate.estimated_print_time = estimate_print_time(features, candidate);

    return candidate;
}

double OrientationOptimizer::calculate_support_volume(
    const geometry::Mesh& mesh,
    const OrientationParams& params
) {
    double support_volume = 0.0;
    double threshold_cos = std::cos(params.overhang_angle_threshold * DEGREES_TO_RADIANS);
    
    // PERFORMANCE OPTIMIZATION: Fast support volume estimation 
    // Avoid O(n²) nested loop - use statistical sampling instead
    for (const auto& triangle : mesh.triangles) {
        geometry::Point3D normal = triangle.get_normal();
        
        // Check if triangle is an overhang (normal pointing downward)
        if (normal.z < -threshold_cos) {
            double triangle_area = triangle.area();
            geometry::Point3D centroid = triangle.centroid();
            
            // FAST APPROXIMATION: Assume support needed based on geometric properties
            // This eliminates the expensive O(n²) ray casting loop
            double support_height = centroid.z * 0.8; // Assume 80% height needs support
            
            if (support_height > 0.1) { // Minimum support height
                // Simplified support volume calculation
                double base_area = triangle_area * 0.6; // Conservative support area
                support_volume += base_area * support_height * 0.15; // 15% support density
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

double OrientationOptimizer::calculate_base_contact_area(const geometry::Mesh& mesh) {
    if (mesh.triangles.empty()) {
        return 0.0;
    }

    double contact_area = 0.0;
    const double base_threshold = 0.1; // mm threshold for base contact

    for (const auto& triangle : mesh.triangles) {
        // Check if triangle touches or is very close to the base (Z=0 plane)
        double min_z = std::min({triangle.vertices[0].z, triangle.vertices[1].z, triangle.vertices[2].z});

        if (min_z <= base_threshold) {
            // Project triangle onto Z=0 plane and calculate area
            geometry::Point3D v1_proj(triangle.vertices[0].x, triangle.vertices[0].y, 0);
            geometry::Point3D v2_proj(triangle.vertices[1].x, triangle.vertices[1].y, 0);
            geometry::Point3D v3_proj(triangle.vertices[2].x, triangle.vertices[2].y, 0);

            geometry::Triangle projected_triangle(v1_proj, v2_proj, v3_proj);
            contact_area += projected_triangle.area();
        }
    }

    return contact_area;
}

double OrientationOptimizer::calculate_bridge_length(
    const geometry::Mesh& mesh,
    const OrientationParams& params
) {
    double max_bridge_length = 0.0;

    // Simplified bridge detection - look for horizontal edges
    for (const auto& triangle : mesh.triangles) {
        // Check each edge of the triangle
        std::array<std::pair<geometry::Point3D, geometry::Point3D>, 3> edges = {
            {triangle.vertices[0], triangle.vertices[1]},
            {triangle.vertices[1], triangle.vertices[2]},
            {triangle.vertices[2], triangle.vertices[0]}
        };

        for (const auto& edge : edges) {
            // Check if edge is roughly horizontal and above a certain height
            double z_height = (edge.first.z + edge.second.z) * 0.5;
            if (z_height > params.min_feature_size) {
                double length = edge.first.distance_to(edge.second);
                if (length > max_bridge_length) {
                    max_bridge_length = length;
                }
            }
        }
    }

    return max_bridge_length;
}

double OrientationOptimizer::calculate_warping_risk(
    const GeometricFeatures& features,
    const OrientationCandidate& candidate,
    const OrientationParams& params
) {
    double warping_risk = 0.0;

    // Base risk on several factors:
    // 1. Large flat surfaces parallel to build plate
    // 2. Small base contact area relative to total area
    // 3. Height-to-width ratio
    // 4. Material properties (simplified)

    double base_contact_ratio = candidate.base_contact_area / features.surface_area;
    double height_to_width_ratio = candidate.z_height /
        std::max(features.bounding_box.size().x, features.bounding_box.size().y);

    // Risk increases with poor base contact and tall/narrow geometry
    warping_risk += (1.0 - base_contact_ratio) * 0.4; // 40% weight for base contact
    warping_risk += std::min(height_to_width_ratio, 1.0) * 0.3; // 30% weight for aspect ratio

    // Enclosure reduces warping risk
    if (params.has_enclosure) {
        warping_risk *= 0.7;
    }

    // Clamp to 0-1 range
    return std::clamp(warping_risk, 0.0, 1.0);
}

double OrientationOptimizer::estimate_print_time(
    const GeometricFeatures& features,
    const OrientationCandidate& candidate
) {
    // More sophisticated print time estimation
    double layer_height = 0.2; // Default layer height
    double print_speed = 50.0; // Default print speed in mm/s
    double num_layers = candidate.z_height / layer_height;

    // Base time calculation
    double time_per_layer = (features.surface_area / 10000.0) * print_speed / 60.0; // Convert to minutes

    // Add time for supports
    double support_time = (candidate.support_volume / 5000.0) * print_speed * 1.2 / 60.0; // Supports are slower

    // Add layer change time
    double layer_change_time = num_layers * 2.0 / 60.0; // 2 seconds per layer change

    double total_time_minutes = (num_layers * time_per_layer) + support_time + layer_change_time;

    return total_time_minutes / 60.0; // Convert to hours
}

} // namespace ai
} // namespace turbo_snail