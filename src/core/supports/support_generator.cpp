/**
 * @file support_generator.cpp
 * @brief Implementation of Advanced Support Structure Generation
 */

#include "support_generator.hpp"
#include <algorithm>
#include <cmath>
#include <chrono>
#include <random>
#include <queue>

// Mathematical constants
const double PI = 3.14159265358979323846;

namespace mako {
namespace supports {

SupportGenerator::SupportGenerator() {
    // Initialize with default state
}

SupportGenerator::~SupportGenerator() {
    // Cleanup handled by containers
}

SupportGenerationResult SupportGenerator::generate_supports(const geometry::Mesh& mesh,
                                                            const SupportParameters& params) {
    auto start_time = std::chrono::high_resolution_clock::now();
    
    SupportGenerationResult result;
    
    if (mesh.triangles.empty()) {
        set_error(result, "Empty mesh provided");
        return result;
    }
    
    if (progress_callback_) {
        progress_callback_(0.0);
    }
    
    try {
        // Phase 1: Analyze mesh for overhangs using shadow casting
        analysis::ShadowCastingParameters shadow_params;
        shadow_params.overhang_threshold = params.overhang_angle;
        shadow_params.critical_threshold = params.critical_angle;
        shadow_params.hemisphere_rays = 32;  // Balanced performance vs accuracy
        shadow_params.ray_length = 100.0;
        
        result.overhang_analysis = shadow_caster_.analyze_overhangs(mesh, shadow_params);
        result.overhangs_detected = result.overhang_analysis.overhangs_detected;
        
        if (progress_callback_) {
            progress_callback_(0.3);
        }
        
        // Phase 2: Generate supports based on type
        SupportGenerationResult support_result;
        switch (params.support_type) {
            case SupportType::TREE:
            case SupportType::ORGANIC:
                support_result = generate_tree_supports(mesh, result.overhang_analysis, params);
                break;
            case SupportType::GRID:
            case SupportType::NORMAL:
                support_result = generate_grid_supports(mesh, result.overhang_analysis, params);
                break;
            case SupportType::HYBRID:
                // Combine tree and grid supports
                support_result = generate_tree_supports(mesh, result.overhang_analysis, params);
                auto grid_result = generate_grid_supports(mesh, result.overhang_analysis, params);
                support_result.support_structures.insert(support_result.support_structures.end(),
                                                        grid_result.support_structures.begin(),
                                                        grid_result.support_structures.end());
                break;
            default:
                add_warning(result, "No supports generated - support type set to NONE");
                break;
        }
        
        result.support_structures = support_result.support_structures;
        result.supports_generated = static_cast<int>(result.support_structures.size());
        
        if (progress_callback_) {
            progress_callback_(0.8);
        }
        
        // Phase 3: Calculate statistics
        result.total_support_volume = 0.0;
        for (const auto& structure : result.support_structures) {
            result.total_support_volume += structure.total_material_volume;
        }
        
        // Estimate model volume for ratio calculation
        double model_volume = 0.0;
        for (const auto& triangle : mesh.triangles) {
            // Simplified volume calculation
            model_volume += triangle.area() * 0.2; // Assume 0.2mm average thickness
        }
        
        if (model_volume > 0.0) {
            result.support_to_model_ratio = result.total_support_volume / model_volume;
        }
        
        // Calculate timing
        auto end_time = std::chrono::high_resolution_clock::now();
        result.generation_time = std::chrono::duration<double>(end_time - start_time).count();
        
        if (progress_callback_) {
            progress_callback_(1.0);
        }
        
    } catch (const std::exception& e) {
        set_error(result, "Support generation failed: " + std::string(e.what()));
    }
    
    return result;
}

SupportGenerationResult SupportGenerator::generate_supports_for_layers(std::vector<slicing::SliceLayer>& layers,
                                                                       const SupportParameters& params) {
    SupportGenerationResult result;
    
    // Analyze each layer for support requirements
    for (size_t i = 0; i < layers.size(); ++i) {
        auto& layer = layers[i];
        
        // Simple overhang detection based on layer geometry changes
        if (i > 0) {
            const auto& prev_layer = layers[i - 1];
            
            // Compare layer areas to detect overhangs
            for (const auto& contour : layer.contours) {
                // Check if this contour extends beyond previous layer
                bool needs_support = false;
                
                // Simplified overhang detection
                double current_area = contour.area();
                double prev_total_area = 0.0;
                for (const auto& prev_contour : prev_layer.contours) {
                    prev_total_area += prev_contour.area();
                }
                
                if (current_area > prev_total_area * 1.1) { // 10% increase threshold
                    needs_support = true;
                }
                
                if (needs_support) {
                    // Create simple support structure
                    SupportStructure structure;
                    
                    auto centroid = contour.centroid();
                    
                    SupportElement element;
                    element.start_point = geometry::Point3D(centroid.x, centroid.y, 0.0); // Build plate
                    element.end_point = geometry::Point3D(centroid.x, centroid.y, layer.z_height);
                    element.diameter = params.tree_trunk_diameter;
                    element.is_trunk = true;
                    
                    structure.elements.push_back(element);
                    structure.anchor_points.push_back(element.start_point);
                    structure.contact_points.push_back(element.end_point);
                    structure.total_material_volume = calculate_support_volume(structure);
                    structure.total_height = layer.z_height;
                    
                    result.support_structures.push_back(structure);
                }
            }
        }
        
        if (progress_callback_) {
            progress_callback_(double(i + 1) / layers.size());
        }
    }
    
    result.supports_generated = static_cast<int>(result.support_structures.size());
    result.generation_successful = true;
    
    return result;
}

void SupportGenerator::add_support_blockers(const std::vector<geometry::Polygon>& blocker_regions) {
    support_blockers_ = blocker_regions;
}

void SupportGenerator::add_support_enforcers(const std::vector<geometry::Polygon>& enforcer_regions) {
    support_enforcers_ = enforcer_regions;
}

void SupportGenerator::set_progress_callback(std::function<void(double)> callback) {
    progress_callback_ = callback;
}

SupportGenerationResult SupportGenerator::generate_tree_supports(const geometry::Mesh& mesh,
                                                                 const analysis::MeshOverhangAnalysis& overhang_analysis,
                                                                 const SupportParameters& params) {
    SupportGenerationResult result;
    
    if (overhang_analysis.overhang_points.empty()) {
        add_warning(result, "No overhangs detected - no tree supports generated");
        return result;
    }
    
    // Find optimal support points
    auto support_points = find_optimal_support_points(overhang_analysis, params);
    support_points = filter_support_points(support_points, params);
    
    if (support_points.empty()) {
        add_warning(result, "No valid support points found");
        return result;
    }
    
    // Generate tree structure for each support point
    for (const auto& support_point : support_points) {
        SupportStructure structure;
        
        // Create main trunk from build plate to support point
        geometry::Point3D base_point = project_to_build_plate(support_point);
        
        SupportElement trunk;
        trunk.start_point = base_point;
        trunk.end_point = support_point;
        trunk.diameter = params.tree_trunk_diameter;
        trunk.is_trunk = true;
        trunk.stability_score = 0.9;
        trunk.removal_ease = 0.7;
        trunk.material_efficiency = 0.8;
        
        structure.elements.push_back(trunk);
        structure.anchor_points.push_back(base_point);
        structure.contact_points.push_back(support_point);
        
        // Add branching if needed
        if (params.enable_organic_branching) {
            // Generate simple Y-branch structure
            double branch_height = support_point.z * 0.7; // Branch at 70% height
            geometry::Point3D branch_point(support_point.x, support_point.y, branch_height);
            
            // Create two branches from trunk to support point
            SupportElement branch1, branch2;
            branch1.start_point = branch_point;
            branch1.end_point = geometry::Point3D(support_point.x - 1.0, support_point.y, support_point.z);
            branch1.diameter = params.tree_branch_diameter;
            branch1.is_branch = true;
            
            branch2.start_point = branch_point;
            branch2.end_point = geometry::Point3D(support_point.x + 1.0, support_point.y, support_point.z);
            branch2.diameter = params.tree_branch_diameter;
            branch2.is_branch = true;
            
            structure.elements.push_back(branch1);
            structure.elements.push_back(branch2);
            structure.contact_points.push_back(branch1.end_point);
            structure.contact_points.push_back(branch2.end_point);
        }
        
        // Calculate structure metrics
        structure.total_material_volume = calculate_support_volume(structure);
        structure.total_height = support_point.z;
        structure.base_area = PI * (params.tree_trunk_diameter / 2.0) * (params.tree_trunk_diameter / 2.0);
        structure.structural_integrity = calculate_structural_integrity(structure);
        structure.removal_difficulty = calculate_removal_difficulty(structure, params);
        structure.print_success_probability = estimate_print_success_probability(structure);
        structure.surface_quality_impact = calculate_surface_quality_impact(structure, mesh);
        
        result.support_structures.push_back(structure);
    }
    
    result.generation_successful = true;
    return result;
}

SupportGenerationResult SupportGenerator::generate_grid_supports(const geometry::Mesh& mesh,
                                                                 const analysis::MeshOverhangAnalysis& overhang_analysis,
                                                                 const SupportParameters& params) {
    SupportGenerationResult result;
    
    if (overhang_analysis.overhang_points.empty()) {
        add_warning(result, "No overhangs detected - no grid supports generated");
        return result;
    }
    
    // Create grid-based support structure
    auto mesh_bbox = mesh.get_bounding_box();
    if (!mesh_bbox.is_valid) {
        set_error(result, "Invalid mesh bounding box");
        return result;
    }
    
    double grid_spacing = 5.0; // mm between support columns
    
    // Generate grid points under overhangs
    for (const auto& overhang : overhang_analysis.overhang_points) {
        if (!overhang.needs_support) continue;
        
        // Create support column at this location
        SupportStructure structure;
        
        geometry::Point3D base_point = project_to_build_plate(overhang.position);
        
        SupportElement column;
        column.start_point = base_point;
        column.end_point = overhang.position;
        column.diameter = params.tree_trunk_diameter;
        column.is_trunk = true;
        column.stability_score = 0.95; // Grid supports are very stable
        column.removal_ease = 0.5;     // But harder to remove
        column.material_efficiency = 0.6; // Less efficient than trees
        
        structure.elements.push_back(column);
        structure.anchor_points.push_back(base_point);
        structure.contact_points.push_back(overhang.position);
        
        // Add interface if requested
        if (params.enable_interface) {
            auto interface_elements = create_interface_layers(overhang.position,
                                                            geometry::Point3D(0, 0, -1), // Downward
                                                            params);
            structure.elements.insert(structure.elements.end(),
                                    interface_elements.begin(),
                                    interface_elements.end());
        }
        
        // Calculate structure metrics
        structure.total_material_volume = calculate_support_volume(structure);
        structure.total_height = overhang.position.z;
        structure.base_area = PI * (params.tree_trunk_diameter / 2.0) * (params.tree_trunk_diameter / 2.0);
        structure.structural_integrity = calculate_structural_integrity(structure);
        structure.removal_difficulty = calculate_removal_difficulty(structure, params);
        structure.print_success_probability = estimate_print_success_probability(structure);
        structure.surface_quality_impact = calculate_surface_quality_impact(structure, mesh);
        
        result.support_structures.push_back(structure);
    }
    
    result.generation_successful = true;
    return result;
}

std::vector<geometry::Point3D> SupportGenerator::find_optimal_support_points(const analysis::MeshOverhangAnalysis& overhang_analysis,
                                                                             const SupportParameters& params) {
    std::vector<geometry::Point3D> support_points;
    
    for (const auto& overhang : overhang_analysis.overhang_points) {
        if (overhang.needs_support) {
            // Add the overhang position as a support point
            support_points.push_back(overhang.position);
            
            // If the overhang is critical, add additional nearby support points
            if (overhang.overhang_angle < params.critical_angle) {
                // Add extra support points around critical overhang
                double offset = 2.0; // mm
                support_points.push_back(geometry::Point3D(overhang.position.x + offset, overhang.position.y, overhang.position.z));
                support_points.push_back(geometry::Point3D(overhang.position.x - offset, overhang.position.y, overhang.position.z));
                support_points.push_back(geometry::Point3D(overhang.position.x, overhang.position.y + offset, overhang.position.z));
                support_points.push_back(geometry::Point3D(overhang.position.x, overhang.position.y - offset, overhang.position.z));
            }
        }
    }
    
    return support_points;
}

std::vector<geometry::Point3D> SupportGenerator::filter_support_points(const std::vector<geometry::Point3D>& candidate_points,
                                                                       const SupportParameters& params) {
    std::vector<geometry::Point3D> filtered_points;
    
    for (const auto& point : candidate_points) {
        bool valid = true;
        
        // Check support blockers
        if (is_point_in_blocker_region(point)) {
            valid = false;
        }
        
        // Check height limits
        if (point.z > params.max_support_height) {
            valid = false;
        }
        
        // Check minimum distance from other supports
        for (const auto& existing : filtered_points) {
            if (point.distance_to(existing) < params.connection_distance * 0.5) {
                valid = false;
                break;
            }
        }
        
        if (valid || is_point_in_enforcer_region(point)) {
            filtered_points.push_back(point);
        }
    }
    
    return filtered_points;
}

bool SupportGenerator::is_point_in_blocker_region(const geometry::Point3D& point) {
    geometry::Point2D point_2d(point.x, point.y);
    
    for (const auto& blocker : support_blockers_) {
        // Simple point-in-polygon test
        bool inside = false;
        for (size_t i = 0, j = blocker.size() - 1; i < blocker.size(); j = i++) {
            if (((blocker[i].y > point_2d.y) != (blocker[j].y > point_2d.y)) &&
                (point_2d.x < (blocker[j].x - blocker[i].x) * (point_2d.y - blocker[i].y) / (blocker[j].y - blocker[i].y) + blocker[i].x)) {
                inside = !inside;
            }
        }
        if (inside) return true;
    }
    
    return false;
}

bool SupportGenerator::is_point_in_enforcer_region(const geometry::Point3D& point) {
    geometry::Point2D point_2d(point.x, point.y);
    
    for (const auto& enforcer : support_enforcers_) {
        // Simple point-in-polygon test
        bool inside = false;
        for (size_t i = 0, j = enforcer.size() - 1; i < enforcer.size(); j = i++) {
            if (((enforcer[i].y > point_2d.y) != (enforcer[j].y > point_2d.y)) &&
                (point_2d.x < (enforcer[j].x - enforcer[i].x) * (point_2d.y - enforcer[i].y) / (enforcer[j].y - enforcer[i].y) + enforcer[i].x)) {
                inside = !inside;
            }
        }
        if (inside) return true;
    }
    
    return false;
}

std::vector<SupportElement> SupportGenerator::create_interface_layers(const geometry::Point3D& contact_point,
                                                                      const geometry::Point3D& support_direction,
                                                                      const SupportParameters& params) {
    std::vector<SupportElement> interface_elements;
    
    for (int i = 0; i < params.interface_layers; ++i) {
        SupportElement interface_element;
        
        double layer_offset = (i + 1) * params.interface_z_distance;
        geometry::Point3D layer_position = contact_point + support_direction * layer_offset;
        
        interface_element.start_point = layer_position;
        interface_element.end_point = layer_position + geometry::Point3D(params.support_line_width, 0, 0);
        interface_element.diameter = params.support_line_width;
        interface_element.is_interface = true;
        interface_element.stability_score = 0.8;
        interface_element.removal_ease = 0.9; // Interface layers are easier to remove
        interface_element.material_efficiency = 0.7;
        
        interface_elements.push_back(interface_element);
    }
    
    return interface_elements;
}

double SupportGenerator::calculate_support_volume(const SupportStructure& structure) {
    double total_volume = 0.0;
    
    for (const auto& element : structure.elements) {
        double length = element.start_point.distance_to(element.end_point);
        double radius = element.diameter / 2.0;
        double volume = PI * radius * radius * length;
        total_volume += volume;
    }
    
    return total_volume;
}

geometry::Point3D SupportGenerator::project_to_build_plate(const geometry::Point3D& point) {
    return geometry::Point3D(point.x, point.y, 0.0);
}

// Quality analysis functions (simplified implementations)
double SupportGenerator::calculate_structural_integrity(const SupportStructure& structure) {
    if (structure.elements.empty()) return 0.0;
    
    // Simple heuristic based on element count and base area
    double base_stability = std::min(1.0, structure.base_area / 10.0); // Normalize to 10mm² reference
    double height_penalty = std::max(0.0, 1.0 - structure.total_height / 100.0); // Penalty for tall supports
    
    return (base_stability + height_penalty) * 0.5;
}

double SupportGenerator::calculate_removal_difficulty(const SupportStructure& structure, const SupportParameters& params) {
    if (structure.elements.empty()) return 0.0;
    
    // Factors affecting removal difficulty
    double interface_bonus = structure.interface_elements > 0 ? 0.3 : 0.0; // Interface makes removal easier
    double density_penalty = params.support_density * 0.5; // Denser supports harder to remove
    double contact_area_penalty = structure.contact_points.size() * 0.1; // More contact points harder
    
    return std::max(0.0, std::min(1.0, 0.5 + density_penalty + contact_area_penalty - interface_bonus));
}

double SupportGenerator::estimate_print_success_probability(const SupportStructure& structure) {
    // Base success rate
    double base_probability = 0.85;
    
    // Adjust based on structure characteristics
    double stability_factor = structure.structural_integrity * 0.15;
    double height_factor = std::max(0.0, (100.0 - structure.total_height) / 100.0) * 0.1;
    
    return std::min(1.0, base_probability + stability_factor + height_factor);
}

double SupportGenerator::calculate_surface_quality_impact(const SupportStructure& structure, const geometry::Mesh& mesh) {
    // Simplified impact calculation based on contact points
    double impact = structure.contact_points.size() * 0.05; // Each contact affects quality
    
    // Interface layers reduce impact
    if (structure.interface_elements > 0) {
        impact *= 0.5; // 50% reduction with interface
    }
    
    return std::min(1.0, impact);
}

void SupportGenerator::add_warning(SupportGenerationResult& result, const std::string& warning) {
    result.warnings.push_back(warning);
}

void SupportGenerator::set_error(SupportGenerationResult& result, const std::string& error) {
    result.generation_successful = false;
    result.error_message = error;
}

// Convenience function implementations
std::vector<SupportStructure> generate_tree_supports(const geometry::Mesh& mesh,
                                                     double overhang_angle) {
    SupportGenerator generator;
    SupportParameters params;
    params.support_type = SupportType::TREE;
    params.overhang_angle = overhang_angle;
    
    auto result = generator.generate_supports(mesh, params);
    return result.support_structures;
}

std::vector<SupportStructure> generate_minimal_supports(const geometry::Mesh& mesh,
                                                        double critical_angle) {
    SupportGenerator generator;
    SupportParameters params;
    params.support_type = SupportType::TREE;
    params.overhang_angle = critical_angle;
    params.support_density = 0.1; // Minimal density
    
    auto result = generator.generate_supports(mesh, params);
    return result.support_structures;
}

double estimate_support_volume(const geometry::Mesh& mesh,
                              const SupportParameters& params) {
    SupportGenerator generator;
    auto result = generator.generate_supports(mesh, params);
    return result.total_support_volume;
}

bool mesh_requires_supports(const geometry::Mesh& mesh,
                           double overhang_threshold) {
    analysis::ShadowCaster caster;
    analysis::ShadowCastingParameters params;
    params.overhang_threshold = overhang_threshold;
    
    auto analysis = caster.analyze_overhangs(mesh, params);
    return analysis.overhangs_detected > 0;
}

} // namespace supports
} // namespace mako