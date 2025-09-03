/**
 * @file pro_support_optimizer.cpp
 * @brief Implementation of Pro-Tier Support Optimization
 */

#include "pro_support_optimizer.hpp"
#include <algorithm>
#include <cmath>
#include <chrono>
#include <random>

// Mathematical constants for Windows
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace mako {
namespace supports {

ProSupportOptimizer::ProSupportOptimizer() {
    // Initialize with default state
}

ProSupportOptimizer::~ProSupportOptimizer() {
    // Cleanup handled by containers
}

ProSupportStructure ProSupportOptimizer::optimize_for_easy_removal(
    const SupportStructure& basic_structure,
    const geometry::Mesh& mesh,
    const SupportParameters& params
) {
    auto start_time = std::chrono::high_resolution_clock::now();
    
    ProSupportStructure pro_structure;
    
    // Copy basic structure data
    pro_structure.elements = basic_structure.elements;
    pro_structure.anchor_points = basic_structure.anchor_points;
    pro_structure.contact_points = basic_structure.contact_points;
    pro_structure.total_material_volume = basic_structure.total_material_volume;
    pro_structure.total_height = basic_structure.total_height;
    
    update_progress(0.0);
    
    // Phase 1: Surface Quality Analysis (25%)
    pro_structure.quality_analysis = analyze_surface_quality_impact(mesh, basic_structure.contact_points);
    update_progress(0.25);
    
    // Phase 2: Optimize Contact Points (50%)
    pro_structure.optimized_contacts = generate_optimal_contact_points(
        basic_structure.contact_points, mesh, params
    );
    update_progress(0.50);
    
    // Phase 3: Generate Smart Breakaway Points (75%)
    std::vector<geometry::Point3D> support_path;
    for (const auto& element : pro_structure.elements) {
        support_path.push_back(element.start_point);
        support_path.push_back(element.end_point);
    }
    
    auto breakaway_points = generate_smart_breakaway_points(support_path, 3.0);
    for (auto& point : breakaway_points) {
        point.is_breakaway_point = true;
        pro_structure.optimized_contacts.push_back(point);
    }
    update_progress(0.75);
    
    // Phase 4: Calculate Pro-tier Metrics (100%)
    pro_structure.easy_removal_score = calculate_easy_removal_score(pro_structure);
    pro_structure.post_processing_time_estimate = estimate_post_processing_time(pro_structure);
    pro_structure.surface_finish_quality = predict_surface_finish_quality(
        pro_structure, pro_structure.quality_analysis
    );
    
    // Performance optimization flags
    pro_structure.uses_sparse_sampling = mesh.triangles.size() > 5000;
    pro_structure.has_smart_breakaways = !breakaway_points.empty();
    pro_structure.optimization_iterations = pro_structure.uses_sparse_sampling ? 5 : 10;
    
    update_progress(1.0);
    
    return pro_structure;
}

SurfaceQualityAnalysis ProSupportOptimizer::analyze_surface_quality_impact(
    const geometry::Mesh& mesh,
    const std::vector<geometry::Point3D>& contact_points
) {
    SurfaceQualityAnalysis analysis;
    
    // Calculate surface curvature using Eigen
    Eigen::VectorXd curvature = calculate_surface_curvature(mesh);
    analysis.curvature_map.resize(curvature.size());
    for (int i = 0; i < curvature.size(); ++i) {
        analysis.curvature_map[i] = curvature(i);
    }
    
    // Calculate visibility scores
    analysis.visibility_scores = calculate_visibility_scores(mesh);
    
    // Identify critical detail areas
    analysis.critical_detail_areas = identify_critical_details(mesh);
    
    // Calculate quality metrics
    double total_curvature = 0.0;
    for (double curv : analysis.curvature_map) {
        total_curvature += std::abs(curv);
    }
    analysis.average_surface_roughness = total_curvature / analysis.curvature_map.size() * 0.1;
    
    // Count high visibility contacts
    auto bounding_box = mesh.get_bounding_box();
    for (const auto& contact : contact_points) {
        // Simple visibility check - points higher than 50% of model height are more visible
        if (contact.z > bounding_box.max_point.z * 0.5) {
            analysis.high_visibility_contacts++;
        }
    }
    
    // Detail preservation score based on contact proximity to critical areas
    int contacts_near_details = 0;
    for (const auto& contact : contact_points) {
        for (const auto& detail : analysis.critical_detail_areas) {
            double distance = std::sqrt(
                std::pow(contact.x - detail.x, 2) +
                std::pow(contact.y - detail.y, 2) +
                std::pow(contact.z - detail.z, 2)
            );
            if (distance < 5.0) { // Within 5mm of critical detail
                contacts_near_details++;
                break;
            }
        }
    }
    
    analysis.detail_preservation_score = 1.0 - (double(contacts_near_details) / contact_points.size());
    
    return analysis;
}

std::vector<OptimalContactPoint> ProSupportOptimizer::generate_optimal_contact_points(
    const std::vector<geometry::Point3D>& overhangs,
    const geometry::Mesh& mesh,
    const SupportParameters& params
) {
    std::vector<OptimalContactPoint> optimal_points;
    
    SurfaceQualityAnalysis quality_analysis = analyze_surface_quality_impact(mesh, overhangs);
    
    for (size_t i = 0; i < overhangs.size(); ++i) {
        const auto& overhang = overhangs[i];
        
        // Find closest triangle for surface normal
        geometry::Point3D surface_normal(0.0, 0.0, 1.0); // Default upward
        double min_distance = std::numeric_limits<double>::max();
        
        for (const auto& triangle : mesh.triangles) {
            geometry::Point3D center = triangle.centroid();
            double distance = std::sqrt(
                std::pow(overhang.x - center.x, 2) +
                std::pow(overhang.y - center.y, 2) +
                std::pow(overhang.z - center.z, 2)
            );
            
            if (distance < min_distance) {
                min_distance = distance;
                surface_normal = triangle.get_normal();
            }
        }
        
        // Create optimal contact point
        OptimalContactPoint optimal_contact = optimize_contact_geometry(
            overhang, surface_normal, quality_analysis
        );
        
        // Calculate removal force estimate
        optimal_contact.removal_force_estimate = estimate_removal_force(
            optimal_contact, optimal_contact.breakaway_direction
        );
        
        optimal_points.push_back(optimal_contact);
    }
    
    return optimal_points;
}

std::vector<OptimalContactPoint> ProSupportOptimizer::generate_smart_breakaway_points(
    const std::vector<geometry::Point3D>& support_path,
    double target_force
) {
    std::vector<OptimalContactPoint> breakaway_points;
    
    // Generate breakaway points every 10mm along support paths
    const double breakaway_interval = 10.0; // mm
    
    for (size_t i = 0; i < support_path.size() - 1; ++i) {
        const auto& start = support_path[i];
        const auto& end = support_path[i + 1];
        
        double segment_length = std::sqrt(
            std::pow(end.x - start.x, 2) +
            std::pow(end.y - start.y, 2) +
            std::pow(end.z - start.z, 2)
        );
        
        int num_breakaways = std::max(1, static_cast<int>(segment_length / breakaway_interval));
        
        for (int j = 1; j < num_breakaways; ++j) {
            double t = double(j) / num_breakaways;
            
            OptimalContactPoint breakaway;
            breakaway.position.x = start.x + t * (end.x - start.x);
            breakaway.position.y = start.y + t * (end.y - start.y);
            breakaway.position.z = start.z + t * (end.z - start.z);
            
            // Optimize for target removal force
            breakaway.contact_radius = std::min(1.0, target_force / 5.0); // Smaller contact = easier removal
            breakaway.taper_angle = 45.0 + (target_force * 10.0); // Steeper taper for easier removal
            breakaway.removal_force_estimate = target_force;
            breakaway.is_breakaway_point = true;
            
            // Calculate optimal removal direction (perpendicular to support)
            Eigen::Vector3d support_direction(end.x - start.x, end.y - start.y, end.z - start.z);
            support_direction.normalize();
            
            // Choose perpendicular direction with smallest Z component for easy access
            Eigen::Vector3d removal_dir(-support_direction.y(), support_direction.x(), 0.0);
            removal_dir.normalize();
            
            breakaway.breakaway_direction = geometry::Point3D(
                removal_dir.x(), removal_dir.y(), removal_dir.z()
            );
            
            breakaway_points.push_back(breakaway);
        }
    }
    
    return breakaway_points;
}

// Private implementation methods

Eigen::VectorXd ProSupportOptimizer::calculate_surface_curvature(const geometry::Mesh& mesh) {
    Eigen::VectorXd curvature(mesh.triangles.size());
    
    // Simple curvature estimation based on angle between adjacent triangles
    for (size_t i = 0; i < mesh.triangles.size(); ++i) {
        const auto& triangle = mesh.triangles[i];
        double total_angle_change = 0.0;
        int adjacent_count = 0;
        
        // Find adjacent triangles (simplified - check shared vertices)
        for (size_t j = 0; j < mesh.triangles.size(); ++j) {
            if (i == j) continue;
            
            const auto& other = mesh.triangles[j];
            int shared_vertices = 0;
            
            // Check for shared vertices (simplified approach)
            if ((triangle.v1.x == other.v1.x && triangle.v1.y == other.v1.y) ||
                (triangle.v1.x == other.v2.x && triangle.v1.y == other.v2.y) ||
                (triangle.v1.x == other.v3.x && triangle.v1.y == other.v3.y)) {
                shared_vertices++;
            }
            if ((triangle.v2.x == other.v1.x && triangle.v2.y == other.v1.y) ||
                (triangle.v2.x == other.v2.x && triangle.v2.y == other.v2.y) ||
                (triangle.v2.x == other.v3.x && triangle.v2.y == other.v3.y)) {
                shared_vertices++;
            }
            if ((triangle.v3.x == other.v1.x && triangle.v3.y == other.v1.y) ||
                (triangle.v3.x == other.v2.x && triangle.v3.y == other.v2.y) ||
                (triangle.v3.x == other.v3.x && triangle.v3.y == other.v3.y)) {
                shared_vertices++;
            }
            
            if (shared_vertices >= 2) { // Adjacent triangles share an edge (2 vertices)
                // Calculate angle between normals
                auto n1 = triangle.get_normal();
                auto n2 = other.get_normal();
                
                double dot_product = n1.x * n2.x + n1.y * n2.y + n1.z * n2.z;
                dot_product = std::max(-1.0, std::min(1.0, dot_product)); // Clamp to [-1, 1]
                
                double angle = std::acos(dot_product);
                total_angle_change += angle;
                adjacent_count++;
            }
        }
        
        curvature(i) = adjacent_count > 0 ? total_angle_change / adjacent_count : 0.0;
    }
    
    return curvature;
}

std::vector<double> ProSupportOptimizer::calculate_visibility_scores(const geometry::Mesh& mesh) {
    std::vector<double> visibility_scores(mesh.triangles.size());
    
    // Simple visibility scoring based on triangle orientation and position
    for (size_t i = 0; i < mesh.triangles.size(); ++i) {
        const auto& triangle = mesh.triangles[i];
        auto normal = triangle.get_normal();
        auto centroid = triangle.centroid();
        
        // Score based on upward-facing normal (more visible)
        double orientation_score = std::max(0.0, normal.z);
        
        // Score based on height (higher = more visible)
        auto bounding_box = mesh.get_bounding_box();
        double height_ratio = (centroid.z - bounding_box.min_point.z) / 
                             (bounding_box.max_point.z - bounding_box.min_point.z);
        
        // Combined visibility score
        visibility_scores[i] = 0.6 * orientation_score + 0.4 * height_ratio;
    }
    
    return visibility_scores;
}

std::vector<geometry::Point3D> ProSupportOptimizer::identify_critical_details(const geometry::Mesh& mesh) {
    std::vector<geometry::Point3D> critical_areas;
    
    // Identify areas with high curvature as critical details
    auto curvature = calculate_surface_curvature(mesh);
    double mean_curvature = curvature.mean();
    double curvature_threshold = mean_curvature + curvature.maxCoeff() * 0.5;
    
    for (size_t i = 0; i < mesh.triangles.size(); ++i) {
        if (curvature(i) > curvature_threshold) {
            critical_areas.push_back(mesh.triangles[i].centroid());
        }
    }
    
    return critical_areas;
}

OptimalContactPoint ProSupportOptimizer::optimize_contact_geometry(
    const geometry::Point3D& contact_point,
    const geometry::Point3D& surface_normal,
    const SurfaceQualityAnalysis& quality_analysis
) {
    OptimalContactPoint optimal;
    optimal.position = contact_point;
    optimal.surface_normal = surface_normal;
    
    // Minimize contact area for easier removal
    optimal.contact_area = 0.5; // mm² - small contact area
    optimal.contact_radius = std::sqrt(optimal.contact_area / M_PI);
    
    // Optimize taper angle (steeper = easier removal, but less stable)
    optimal.taper_angle = 60.0; // degrees - good balance
    
    // Calculate surface quality impact
    double visibility_impact = 0.3; // Default moderate impact
    for (size_t i = 0; i < quality_analysis.visibility_scores.size(); ++i) {
        // Simplified distance check to triangle centroid
        if (i < quality_analysis.curvature_map.size()) {
            visibility_impact = std::max(visibility_impact, quality_analysis.visibility_scores[i] * 0.5);
        }
    }
    optimal.surface_quality_impact = visibility_impact;
    
    // Calculate optimal removal direction using Eigen
    Eigen::Vector3d normal_vec(surface_normal.x, surface_normal.y, surface_normal.z);
    Eigen::Vector3d removal_direction = calculate_optimal_removal_direction(
        Eigen::Vector3d(contact_point.x, contact_point.y, contact_point.z),
        normal_vec
    );
    
    optimal.breakaway_direction = geometry::Point3D(
        removal_direction.x(), removal_direction.y(), removal_direction.z()
    );
    
    return optimal;
}

Eigen::Vector3d ProSupportOptimizer::calculate_optimal_removal_direction(
    const Eigen::Vector3d& contact_position,
    const Eigen::Vector3d& surface_normal
) {
    // Optimal removal direction is slightly angled from the surface normal
    // to reduce shear stress and enable clean breakage
    
    Eigen::Vector3d up_vector(0.0, 0.0, 1.0);
    Eigen::Vector3d tangent = surface_normal.cross(up_vector);
    
    if (tangent.norm() < 1e-6) {
        // Surface is horizontal, use any horizontal direction
        tangent = Eigen::Vector3d(1.0, 0.0, 0.0);
    } else {
        tangent.normalize();
    }
    
    // Angle removal direction 30 degrees from normal toward tangent
    double angle = M_PI / 6.0; // 30 degrees
    Eigen::Vector3d removal_dir = std::cos(angle) * surface_normal + std::sin(angle) * tangent;
    removal_dir.normalize();
    
    return removal_dir;
}

double ProSupportOptimizer::estimate_removal_force(
    const OptimalContactPoint& contact,
    const geometry::Point3D& removal_direction
) {
    // Simple force estimation based on contact area and material adhesion
    double base_adhesion_strength = 2.0; // N/mm² for PLA
    double contact_force = contact.contact_area * base_adhesion_strength;
    
    // Adjust for taper angle (steeper taper = easier removal)
    double taper_factor = std::sin(contact.taper_angle * M_PI / 180.0);
    contact_force *= (2.0 - taper_factor); // Reduce force for steeper tapers
    
    // Ensure force is within reasonable range
    return std::max(0.5, std::min(10.0, contact_force));
}

double ProSupportOptimizer::calculate_easy_removal_score(const ProSupportStructure& structure) {
    if (structure.optimized_contacts.empty()) {
        return 0.5; // Default moderate score
    }
    
    double total_score = 0.0;
    for (const auto& contact : structure.optimized_contacts) {
        // Score based on removal force (lower = better)
        double force_score = 1.0 - std::min(1.0, contact.removal_force_estimate / 10.0);
        
        // Score based on contact area (smaller = better)  
        double area_score = 1.0 - std::min(1.0, contact.contact_area / 2.0);
        
        // Score based on surface quality impact (lower = better)
        double quality_score = 1.0 - contact.surface_quality_impact;
        
        // Weighted combination
        double contact_score = 0.4 * force_score + 0.3 * area_score + 0.3 * quality_score;
        total_score += contact_score;
    }
    
    return total_score / structure.optimized_contacts.size();
}

double ProSupportOptimizer::estimate_post_processing_time(const ProSupportStructure& structure) {
    // Base time estimation
    double base_time = 10.0; // minutes for standard supports
    
    // Reduction based on easy removal optimizations
    double easy_removal_reduction = structure.easy_removal_score * 0.8; // Up to 80% reduction
    
    // Additional reduction for smart breakaways
    double breakaway_reduction = structure.has_smart_breakaways ? 0.2 : 0.0; // 20% additional
    
    double total_reduction = std::min(0.9, easy_removal_reduction + breakaway_reduction); // Max 90% reduction
    
    return base_time * (1.0 - total_reduction);
}

double ProSupportOptimizer::predict_surface_finish_quality(
    const ProSupportStructure& structure,
    const SurfaceQualityAnalysis& analysis
) {
    // Base quality score from surface analysis
    double base_quality = analysis.detail_preservation_score;
    
    // Improvement from optimized contacts
    double contact_improvement = 0.0;
    if (!structure.optimized_contacts.empty()) {
        double total_quality_impact = 0.0;
        for (const auto& contact : structure.optimized_contacts) {
            total_quality_impact += contact.surface_quality_impact;
        }
        double average_impact = total_quality_impact / structure.optimized_contacts.size();
        contact_improvement = 0.3 * (1.0 - average_impact); // Convert impact to improvement
    }
    
    return std::min(1.0, base_quality + contact_improvement);
}

void ProSupportOptimizer::update_progress(double progress) {
    if (progress_callback_) {
        progress_callback_(progress);
    }
}

// High-level convenience functions

ProSupportStructure generate_pro_easy_removal_supports(
    const geometry::Mesh& mesh,
    double overhang_angle
) {
    // Generate basic supports first
    SupportGenerator basic_generator;
    SupportParameters params;
    params.overhang_angle = overhang_angle;
    params.support_type = SupportType::TREE; // Tree supports work better for easy removal
    
    auto basic_result = basic_generator.generate_supports(mesh, params);
    if (!basic_result.generation_successful || basic_result.support_structures.empty()) {
        ProSupportStructure empty_structure;
        return empty_structure;
    }
    
    // Apply Pro-tier optimizations
    ProSupportOptimizer pro_optimizer;
    return pro_optimizer.optimize_for_easy_removal(basic_result.support_structures[0], mesh, params);
}

double calculate_removal_difficulty(const ProSupportStructure& structure) {
    return 1.0 - structure.easy_removal_score;
}

double estimate_post_processing_time_savings(
    const ProSupportStructure& pro_structure,
    double standard_volume
) {
    double standard_time = 15.0; // minutes for standard supports
    double pro_time = pro_structure.post_processing_time_estimate;
    
    return std::max(0.0, standard_time - pro_time);
}

} // namespace supports
} // namespace mako