/**
 * @file enhanced_purge_tower.cpp
 * @brief Implementation of enhanced purge tower optimization engine
 */

#include "enhanced_purge_tower.hpp"
#include <algorithm>
#include <cmath>
#include <random>
#include <chrono>
#include <sstream>
#include <iomanip>

namespace turbo_snail {
namespace multimat {

// EnhancedPurgeTowerOptimizer implementation
EnhancedPurgeTowerOptimizer::EnhancedPurgeTowerOptimizer() {
    // Initialize default configuration
    config_.enhancement_strategy = PurgeEnhancementStrategy::HYBRID_STRATEGY;
    config_.target_waste_percentage = 5.0;
    config_.maximum_tower_height = 50.0;
    config_.minimum_tower_stability = 0.8;
    config_.enable_shape_optimization = true;
    config_.enable_placement_optimization = true;
    config_.minimum_clearance = 5.0;
    config_.enable_quality_validation = true;
    config_.minimum_purge_confidence = 0.9;

    // Build material compatibility database
    build_material_compatibility_database();
}

PurgeTowerOptimizationResult EnhancedPurgeTowerOptimizer::optimize_purge_tower(
    const PurgeTowerConfig& base_config,
    const MultiMaterialMesh& mesh,
    const std::vector<config::MaterialProfile>& materials,
    const std::vector<ToolChange>& tool_changes) {

    update_progress(0.0);

    PurgeTowerOptimizationResult result;

    try {
        // Convert base config to enhanced config
        EnhancedPurgeTowerConfig enhanced_config;
        static_cast<PurgeTowerConfig&>(enhanced_config) = base_config;
        enhanced_config.enhancement_strategy = config_.enhancement_strategy;

        // Analyze material transitions
        auto material_transitions = analyze_material_transitions(materials, tool_changes);

        // Optimize based on strategy
        switch (enhanced_config.enhancement_strategy) {
            case PurgeEnhancementStrategy::MINIMAL_WASTE:
                result = optimize_minimal_waste(base_config, mesh, materials);
                break;
            case PurgeEnhancementStrategy::QUALITY_PRIORITY:
                result = optimize_quality_priority(base_config, mesh, materials);
                break;
            case PurgeEnhancementStrategy::SPEED_OPTIMIZED:
                result = optimize_speed_efficient(base_config, mesh, materials);
                break;
            default:
                result = optimize_with_strategy(enhanced_config.enhancement_strategy, base_config, mesh, materials);
                break;
        }

        // Store material transitions
        result.material_transitions = material_transitions;

        // Optimize tower geometry
        geometry::Point3D model_min = mesh.bounds.min;
        geometry::Point3D model_max = mesh.bounds.max;
        result.optimal_geometry = optimize_tower_geometry(base_config, model_min, model_max);

        // Optimize placement
        result.optimal_geometry = optimize_placement(result.optimal_geometry, model_min, model_max);

        // Validate results
        result.is_optimization_successful = validate_purge_effectiveness(result, materials);

        // Calculate baseline comparison
        result.baseline_waste_percentage = calculate_baseline_waste_percentage(base_config, tool_changes);
        result.waste_reduction_percentage = (result.baseline_waste_percentage - result.waste_percentage) / result.baseline_waste_percentage * 100.0;

        update_progress(1.0);

    } catch (const std::exception& e) {
        log_debug_message("Error in purge tower optimization: " + std::string(e.what()));
        result.is_optimization_successful = false;
        result.validation_warnings.push_back("Optimization failed: " + std::string(e.what()));
    }

    return result;
}

PurgeTowerOptimizationResult EnhancedPurgeTowerOptimizer::optimize_with_strategy(
    PurgeEnhancementStrategy strategy,
    const PurgeTowerConfig& base_config,
    const MultiMaterialMesh& mesh,
    const std::vector<config::MaterialProfile>& materials) {

    PurgeTowerOptimizationResult result;
    result.optimized_config = static_cast<EnhancedPurgeTowerConfig>(base_config);
    result.optimized_config.enhancement_strategy = strategy;

    update_progress(0.1);

    // Strategy-specific optimization logic
    switch (strategy) {
        case PurgeEnhancementStrategy::MATERIAL_AWARE:
            result = optimize_material_aware(base_config, mesh, materials);
            break;
        case PurgeEnhancementStrategy::ADAPTIVE_PURGING:
            result = optimize_adaptive_purging(base_config, mesh, materials);
            break;
        case PurgeEnhancementStrategy::HYBRID_STRATEGY:
            result = optimize_hybrid_strategy(base_config, mesh, materials);
            break;
        default:
            // Default to minimal waste optimization
            result = optimize_minimal_waste(base_config, mesh, materials);
            break;
    }

    return result;
}

PurgeTowerOptimizationResult EnhancedPurgeTowerOptimizer::optimize_minimal_waste(
    const PurgeTowerConfig& base_config,
    const MultiMaterialMesh& mesh,
    const std::vector<config::MaterialProfile>& materials) {

    PurgeTowerOptimizationResult result;
    result.optimized_config = static_cast<EnhancedPurgeTowerConfig>(base_config);
    result.optimized_config.enhancement_strategy = PurgeEnhancementStrategy::MINIMAL_WASTE;

    update_progress(0.2);

    // Calculate minimum required purge volumes
    std::vector<MaterialTransition> transitions;
    for (size_t i = 0; i < materials.size(); ++i) {
        for (size_t j = 0; j < materials.size(); ++j) {
            if (i != j) {
                MaterialTransition transition;
                transition.from_material = materials[i].material_type;
                transition.to_material = materials[j].material_type;
                transition.required_purge_volume = calculate_minimal_required_purge(materials[i], materials[j]);
                transition.compatibility_score = calculate_material_compatibility_score(materials[i], materials[j]);
                transitions.push_back(transition);
            }
        }
    }

    result.material_transitions = transitions;

    // Optimize purge volumes for minimal waste
    double total_waste = 0.0;
    for (auto& transition : transitions) {
        transition.optimized_purge_volume = std::max(
            transition.required_purge_volume * 0.7, // 30% reduction
            transition.required_purge_volume - 50.0  // Minimum 50mm³
        );
        total_waste += transition.optimized_purge_volume;
    }

    result.total_purge_volume = total_waste;
    result.waste_percentage = (total_waste / calculate_total_material_volume(mesh)) * 100.0;

    // Optimize tower geometry for minimal space
    result.optimal_geometry = optimize_compact_geometry(total_waste);

    update_progress(1.0);

    return result;
}

PurgeTowerOptimizationResult EnhancedPurgeTowerOptimizer::optimize_quality_priority(
    const PurgeTowerConfig& base_config,
    const MultiMaterialMesh& mesh,
    const std::vector<config::MaterialProfile>& materials) {

    PurgeTowerOptimizationResult result;
    result.optimized_config = static_cast<EnhancedPurgeTowerConfig>(base_config);
    result.optimized_config.enhancement_strategy = PurgeEnhancementStrategy::QUALITY_PRIORITY;

    update_progress(0.2);

    // Calculate conservative purge volumes for quality
    std::vector<MaterialTransition> transitions;
    for (size_t i = 0; i < materials.size(); ++i) {
        for (size_t j = 0; j < materials.size(); ++j) {
            if (i != j) {
                MaterialTransition transition;
                transition.from_material = materials[i].material_type;
                transition.to_material = materials[j].material_type;
                transition.required_purge_volume = calculate_quality_assured_purge(materials[i], materials[j]);
                transition.compatibility_score = calculate_material_compatibility_score(materials[i], materials[j]);
                transition.optimized_purge_volume = transition.required_purge_volume; // No reduction for quality
                transitions.push_back(transition);
            }
        }
    }

    result.material_transitions = transitions;

    // Calculate total purge volume
    double total_purge = 0.0;
    for (const auto& transition : transitions) {
        total_purge += transition.optimized_purge_volume;
    }

    result.total_purge_volume = total_purge;
    result.waste_percentage = (total_purge / calculate_total_material_volume(mesh)) * 100.0;

    // Optimize tower geometry for stability and quality
    result.optimal_geometry = optimize_stable_geometry(total_purge);

    // High quality score for this strategy
    result.overall_quality_score = 0.95;

    update_progress(1.0);

    return result;
}

PurgeTowerOptimizationResult EnhancedPurgeTowerOptimizer::optimize_speed_efficient(
    const PurgeTowerConfig& base_config,
    const MultiMaterialMesh& mesh,
    const std::vector<config::MaterialProfile>& materials) {

    PurgeTowerOptimizationResult result;
    result.optimized_config = static_cast<EnhancedPurgeTowerConfig>(base_config);
    result.optimized_config.enhancement_strategy = PurgeEnhancementStrategy::SPEED_OPTIMIZED;

    update_progress(0.2);

    // Balance between speed and quality
    std::vector<MaterialTransition> transitions;
    for (size_t i = 0; i < materials.size(); ++i) {
        for (size_t j = 0; j < materials.size(); ++j) {
            if (i != j) {
                MaterialTransition transition;
                transition.from_material = materials[i].material_type;
                transition.to_material = materials[j].material_type;
                double minimal_purge = calculate_minimal_required_purge(materials[i], materials[j]);
                double quality_purge = calculate_quality_assured_purge(materials[i], materials[j]);

                // Use 80% of quality purge for speed optimization
                transition.required_purge_volume = quality_purge;
                transition.optimized_purge_volume = minimal_purge + (quality_purge - minimal_purge) * 0.8;
                transition.compatibility_score = calculate_material_compatibility_score(materials[i], materials[j]);
                transitions.push_back(transition);
            }
        }
    }

    result.material_transitions = transitions;

    // Calculate total purge volume
    double total_purge = 0.0;
    for (const auto& transition : transitions) {
        total_purge += transition.optimized_purge_volume;
    }

    result.total_purge_volume = total_purge;
    result.waste_percentage = (total_purge / calculate_total_material_volume(mesh)) * 100.0;

    // Optimize tower geometry for fast printing
    result.optimal_geometry = optimize_fast_printing_geometry(total_purge);

    // Moderate quality score
    result.overall_quality_score = 0.75;

    update_progress(1.0);

    return result;
}

std::vector<MaterialTransition> EnhancedPurgeTowerOptimizer::analyze_material_transitions(
    const std::vector<config::MaterialProfile>& materials,
    const std::vector<ToolChange>& tool_changes) {

    std::vector<MaterialTransition> transitions;

    for (const auto& tool_change : tool_changes) {
        // Find material profiles for this tool change
        config::MaterialProfile from_material, to_material;

        // This is simplified - in real implementation, we'd map tool indices to materials
        if (!materials.empty()) {
            from_material = materials[0]; // Simplified
            to_material = materials[0];   // Simplified
        }

        MaterialTransition transition;
        transition.from_material = from_material.material_type;
        transition.to_material = to_material.material_type;
        transition.required_purge_volume = calculate_optimal_purge_volume(
            analyze_single_transition(from_material, to_material),
            config_);

        transition.compatibility_score = calculate_material_compatibility_score(from_material, to_material);
        transition.contamination_risk = calculate_contamination_risk(from_material, to_material);
        transition.optimal_temperature_change = std::abs(
            from_material.thermal.nozzle_temperature - to_material.thermal.nozzle_temperature);

        // Calculate material property differences
        transition.viscosity_difference = std::abs(from_material.flow.viscosity_factor - to_material.flow.viscosity_factor);
        transition.color_difference = calculate_color_difference(from_material.color, to_material.color);
        transition.thermal_expansion_difference = std::abs(
            from_material.dimensional.thermal_expansion - to_material.dimensional.thermal_expansion);

        // Optimization potential
        transition.can_use_reduced_purge = transition.compatibility_score > 0.7;
        if (transition.can_use_reduced_purge) {
            transition.optimized_purge_volume = transition.required_purge_volume * 0.8;
            transition.optimization_reasons.push_back("High material compatibility");
        } else {
            transition.optimized_purge_volume = transition.required_purge_volume;
        }

        transitions.push_back(transition);
    }

    return transitions;
}

MaterialTransition EnhancedPurgeTowerOptimizer::analyze_single_transition(
    const config::MaterialProfile& from_material,
    const config::MaterialProfile& to_material) {

    MaterialTransition transition;
    transition.from_material = from_material.material_type;
    transition.to_material = to_material.material_type;

    // Calculate required purge volume based on material properties
    double base_purge = 50.0; // Base purge volume (mm³)

    // Temperature difference factor
    double temp_diff = std::abs(from_material.thermal.nozzle_temperature - to_material.thermal.nozzle_temperature);
    double temp_factor = 1.0 + (temp_diff / 100.0) * 0.5; // 0.5% per 10°C

    // Viscosity difference factor
    double visc_diff = std::abs(from_material.flow.viscosity_factor - to_material.flow.viscosity_factor);
    double visc_factor = 1.0 + visc_diff * 0.3; // 30% for full viscosity difference

    // Color difference factor
    double color_diff = calculate_color_difference(from_material.color, to_material.color);
    double color_factor = 1.0 + color_diff * 0.2; // 20% for full color difference

    // Compatibility score
    transition.compatibility_score = calculate_material_compatibility_score(from_material, to_material);

    // Calculate final purge volume
    transition.required_purge_volume = base_purge * temp_factor * visc_factor * color_factor;
    transition.contamination_risk = (1.0 - transition.compatibility_score) * 0.8; // Risk based on compatibility

    return transition;
}

PurgeTowerGeometry EnhancedPurgeTowerOptimizer::optimize_tower_geometry(
    const PurgeTowerConfig& config,
    const geometry::Point3D& model_bounds_min,
    const geometry::Point3D& model_bounds_max) {

    PurgeTowerGeometry geometry;

    // Calculate required volume
    double required_volume = config.base_purge_volume * config.volume_multiplier;

    // Optimize shape
    geometry.shape = PurgeTowerGeometry::TowerShape::RECTANGULAR;

    // Calculate base dimensions
    double base_area = required_volume / config.layer_height;
    double side_length = std::sqrt(base_area);

    geometry.size = geometry::Point3D{side_length, side_length, config.layer_height * 10}; // 10 layers
    geometry.base_area = base_area;
    geometry.volume = required_volume;

    // Optimize for structural stability
    geometry.has_hollow_core = required_volume > 1000.0; // Hollow core for large towers
    geometry.core_diameter = side_length * 0.3; // 30% of side length
    geometry.has_ribs = required_volume > 500.0; // Ribs for medium+ towers
    geometry.rib_count = 4;
    geometry.rib_thickness = 2.0;

    // Calculate stability score
    geometry.stability_score = calculate_tower_stability(geometry);
    geometry.is_structurally_sound = geometry.stability_score >= config_.minimum_tower_stability;

    // Add optimization notes
    geometry.optimization_notes.push_back("Geometry optimized for stability");
    if (geometry.has_hollow_core) {
        geometry.optimization_notes.push_back("Hollow core reduces material usage");
    }

    return geometry;
}

PurgeTowerGeometry EnhancedPurgeTowerOptimizer::optimize_placement(
    const PurgeTowerGeometry& base_geometry,
    const geometry::Point3D& model_bounds_min,
    const geometry::Point3D& model_bounds_max) {

    PurgeTowerGeometry optimized_geometry = base_geometry;

    // Calculate optimal position with minimum clearance
    double clearance = config_.minimum_clearance;

    // Try corner placement first (most efficient space usage)
    std::vector<geometry::Point3D> candidate_positions = {
        geometry::Point3D{model_bounds_min.x - base_geometry.size.x - clearance, model_bounds_min.y - clearance, 0},
        geometry::Point3D{model_bounds_max.x + clearance, model_bounds_min.y - clearance, 0},
        geometry::Point3D{model_bounds_min.x - base_geometry.size.x - clearance, model_bounds_max.y + clearance, 0},
        geometry::Point3D{model_bounds_max.x + clearance, model_bounds_max.y + clearance, 0}
    };

    // Select position with maximum clearance from model
    geometry::Point3D best_position = candidate_positions[0];
    double max_clearance = 0.0;

    for (const auto& pos : candidate_positions) {
        double clearance_score = calculate_clearance_score(pos, model_bounds_min, model_bounds_max);
        if (clearance_score > max_clearance) {
            max_clearance = clearance_score;
            best_position = pos;
        }
    }

    optimized_geometry.position = best_position;
    optimized_geometry.optimization_notes.push_back("Placement optimized for maximum clearance");

    return optimized_geometry;
}

std::vector<PurgeLayerOptimization> EnhancedPurgeTowerOptimizer::optimize_layers(
    const PurgeTowerConfig& config,
    const std::vector<MaterialTransition>& transitions,
    const std::vector<double>& layer_heights) {

    std::vector<PurgeLayerOptimization> layer_optimizations;

    for (size_t i = 0; i < layer_heights.size(); ++i) {
        PurgeLayerOptimization layer_opt;
        layer_opt.layer_index = static_cast<int>(i);
        layer_opt.layer_height = layer_heights[i];

        // Calculate purge volume for this layer
        double layer_purge_volume = 0.0;
        if (i < transitions.size()) {
            layer_purge_volume = transitions[i].optimized_purge_volume;
        }

        layer_opt.purge_volume = layer_purge_volume;

        // Optimize infill based on purge volume
        if (layer_purge_volume < 20.0) {
            layer_opt.optimized_infill_density = 0.2; // Low infill for small purge
        } else if (layer_purge_volume < 50.0) {
            layer_opt.optimized_infill_density = 0.4; // Medium infill
        } else {
            layer_opt.optimized_infill_density = 0.6; // High infill for large purge
        }

        layer_opt.infill_pattern = "grid"; // Simple pattern for reliability
        layer_opt.print_speed = 50.0; // Moderate speed

        // Calculate quality metrics
        layer_opt.purge_effectiveness = std::min(1.0, layer_purge_volume / 30.0); // Normalize to 30mm³
        layer_opt.waste_efficiency = 1.0 - (layer_purge_volume / 100.0); // Higher efficiency for less waste

        layer_optimizations.push_back(layer_opt);
    }

    return layer_optimizations;
}

double EnhancedPurgeTowerOptimizer::calculate_optimal_purge_volume(
    const MaterialTransition& transition,
    const PurgeTowerConfig& config) {

    double optimal_volume = transition.required_purge_volume;

    // Apply material-specific multipliers
    auto material_key = std::make_pair(transition.from_material, transition.to_material);
    if (config_.material_purge_multipliers.find(transition.from_material) != config_.material_purge_multipliers.end()) {
        optimal_volume *= config_.material_purge_multipliers.at(transition.from_material);
    }

    // Apply strategy-specific adjustments
    switch (config_.enhancement_strategy) {
        case PurgeEnhancementStrategy::MINIMAL_WASTE:
            optimal_volume *= 0.7; // 30% reduction
            break;
        case PurgeEnhancementStrategy::QUALITY_PRIORITY:
            optimal_volume *= 1.2; // 20% increase for quality
            break;
        case PurgeEnhancementStrategy::SPEED_OPTIMIZED:
            optimal_volume *= 0.9; // 10% reduction for speed
            break;
        default:
            break;
    }

    return std::max(optimal_volume, 10.0); // Minimum 10mm³
}

bool EnhancedPurgeTowerOptimizer::validate_purge_effectiveness(
    const PurgeTowerOptimizationResult& result,
    const std::vector<config::MaterialProfile>& materials) {

    bool is_valid = true;

    // Check waste percentage
    if (result.waste_percentage > config_.target_waste_percentage * 1.5) {
        result.validation_warnings.push_back("Waste percentage exceeds target by 50%");
        is_valid = false;
    }

    // Check quality score
    if (result.overall_quality_score < config_.minimum_purge_confidence) {
        result.validation_warnings.push_back("Quality score below minimum threshold");
        is_valid = false;
    }

    // Check structural integrity
    if (!result.optimal_geometry.is_structurally_sound) {
        result.validation_warnings.push_back("Tower structure may be unstable");
        is_valid = false;
    }

    // Check material compatibility
    for (const auto& transition : result.material_transitions) {
        if (transition.compatibility_score < 0.3) {
            result.validation_warnings.push_back(
                "Low compatibility between " + transition.from_material + " and " + transition.to_material);
            is_valid = false;
        }
    }

    return is_valid;
}

std::vector<std::string> EnhancedPurgeTowerOptimizer::generate_quality_report(
    const PurgeTowerOptimizationResult& result) {

    std::vector<std::string> report;

    report.push_back("=== Purge Tower Optimization Report ===");
    report.push_back("Strategy: " + std::to_string(static_cast<int>(result.optimized_config.enhancement_strategy)));
    report.push_back("Total purge volume: " + std::to_string(result.total_purge_volume) + " mm³");
    report.push_back("Waste percentage: " + std::to_string(result.waste_percentage) + "%");
    report.push_back("Overall quality score: " + std::to_string(result.overall_quality_score));

    if (result.is_optimization_successful) {
        report.push_back("Status: OPTIMIZATION SUCCESSFUL");
    } else {
        report.push_back("Status: OPTIMIZATION FAILED");
        for (const auto& warning : result.validation_warnings) {
            report.push_back("Warning: " + warning);
        }
    }

    report.push_back("Waste reduction: " + std::to_string(result.waste_reduction_percentage) + "%");
    report.push_back("Material transitions analyzed: " + std::to_string(result.material_transitions.size()));

    return report;
}

// Private implementation methods
void EnhancedPurgeTowerOptimizer::build_material_compatibility_database() {
    // Build a simple compatibility database
    // In a real implementation, this would be based on actual material testing data

    // High compatibility materials
    material_compatibility_cache_[std::make_pair("PLA", "PLA")] = 1.0;
    material_compatibility_cache_[std::make_pair("PETG", "PETG")] = 1.0;
    material_compatibility_cache_[std::make_pair("ABS", "ABS")] = 1.0;

    // Medium compatibility materials
    material_compatibility_cache_[std::make_pair("PLA", "PETG")] = 0.7;
    material_compatibility_cache_[std::make_pair("PETG", "PLA")] = 0.7;
    material_compatibility_cache_[std::make_pair("PLA", "TPU")] = 0.6;
    material_compatibility_cache_[std::make_pair("TPU", "PLA")] = 0.6;

    // Low compatibility materials
    material_compatibility_cache_[std::make_pair("PLA", "ABS")] = 0.3;
    material_compatibility_cache_[std::make_pair("ABS", "PLA")] = 0.3;
    material_compatibility_cache_[std::make_pair("PETG", "ABS")] = 0.4;
    material_compatibility_cache_[std::make_pair("ABS", "PETG")] = 0.4;
}

double EnhancedPurgeTowerOptimizer::calculate_material_compatibility_score(
    const config::MaterialProfile& mat1,
    const config::MaterialProfile& mat2) const {

    auto key = std::make_pair(mat1.material_type, mat2.material_type);
    auto it = material_compatibility_cache_.find(key);

    if (it != material_compatibility_cache_.end()) {
        return it->second;
    }

    // Calculate compatibility based on material properties
    double temp_compatibility = calculate_thermal_compatibility(mat1, mat2);
    double visc_compatibility = calculate_viscosity_compatibility(mat1, mat2);

    return (temp_compatibility + visc_compatibility) / 2.0;
}

double EnhancedPurgeTowerOptimizer::calculate_thermal_compatibility(
    const config::MaterialProfile& mat1,
    const config::MaterialProfile& mat2) const {

    double temp_diff = std::abs(mat1.thermal.nozzle_temperature - mat2.thermal.nozzle_temperature);
    double bed_temp_diff = std::abs(mat1.thermal.bed_temperature - mat2.thermal.bed_temperature);

    // Temperature compatibility score (lower difference = higher compatibility)
    double temp_score = std::max(0.0, 1.0 - temp_diff / 100.0); // Normalize to 100°C difference
    double bed_score = std::max(0.0, 1.0 - bed_temp_diff / 50.0);   // Normalize to 50°C difference

    return (temp_score + bed_score) / 2.0;
}

double EnhancedPurgeTowerOptimizer::calculate_viscosity_compatibility(
    const config::MaterialProfile& mat1,
    const config::MaterialProfile& mat2) const {

    double visc_diff = std::abs(mat1.flow.viscosity_factor - mat2.flow.viscosity_factor);
    return std::max(0.0, 1.0 - visc_diff); // Direct difference score
}

double EnhancedPurgeTowerOptimizer::calculate_color_difference(
    const std::string& color1,
    const std::string& color2) const {

    // Simplified color difference calculation
    // In a real implementation, this would use proper color space calculations
    if (color1 == color2) {
        return 0.0;
    }

    // Simple heuristic based on color names
    if (color1 == "Natural" || color2 == "Natural") {
        return 0.8; // High difference for natural vs colored
    }

    return 0.5; // Default moderate difference
}

double EnhancedPurgeTowerOptimizer::calculate_contamination_risk(
    const config::MaterialProfile& mat1,
    const config::MaterialProfile& mat2) const {

    double compatibility = calculate_material_compatibility_score(mat1, mat2);
    return (1.0 - compatibility) * 0.8; // Risk inversely related to compatibility
}

double EnhancedPurgeTowerOptimizer::calculate_minimal_required_purge(
    const config::MaterialProfile& from_material,
    const config::MaterialProfile& to_material) const {

    // Base minimal purge volume
    double base_purge = 30.0; // mm³

    // Adjust for material compatibility
    double compatibility = calculate_material_compatibility_score(from_material, to_material);
    double compatibility_factor = 1.0 + (1.0 - compatibility) * 0.5; // Up to 50% increase for low compatibility

    return base_purge * compatibility_factor;
}

double EnhancedPurgeTowerOptimizer::calculate_quality_assured_purge(
    const config::MaterialProfile& from_material,
    const config::MaterialProfile& to_material) const {

    // Base quality purge volume
    double base_purge = 80.0; // mm³

    // Adjust for material compatibility
    double compatibility = calculate_material_compatibility_score(from_material, to_material);
    double compatibility_factor = 1.0 + (1.0 - compatibility) * 1.0; // Up to 100% increase for low compatibility

    return base_purge * compatibility_factor;
}

double EnhancedPurgeTowerOptimizer::calculate_total_material_volume(const MultiMaterialMesh& mesh) const {
    // Simplified calculation
    // In a real implementation, this would calculate actual mesh volume
    double mesh_volume = (mesh.bounds.max.x - mesh.bounds.min.x) *
                        (mesh.bounds.max.y - mesh.bounds.min.y) *
                        (mesh.bounds.max.z - mesh.bounds.min.z);

    return mesh_volume * 0.1; // Assume 10% fill density
}

double EnhancedPurgeTowerOptimizer::calculate_baseline_waste_percentage(
    const PurgeTowerConfig& config,
    const std::vector<ToolChange>& tool_changes) const {

    double total_purge = config.base_purge_volume * tool_changes.size();
    double total_material = 1000.0; // Simplified total material volume

    return (total_purge / total_material) * 100.0;
}

PurgeTowerGeometry EnhancedPurgeTowerOptimizer::optimize_compact_geometry(double required_volume) {
    PurgeTowerGeometry geometry;
    geometry.shape = PurgeTowerGeometry::TowerShape::RECTANGULAR;

    // Compact rectangular design
    double side_length = std::sqrt(required_volume / 10.0); // 10 layers
    geometry.size = geometry::Point3D{side_length, side_length, 10.0};
    geometry.base_area = side_length * side_length;
    geometry.volume = required_volume;

    // Enable hollow core for space efficiency
    geometry.has_hollow_core = true;
    geometry.core_diameter = side_length * 0.4;

    geometry.stability_score = calculate_tower_stability(geometry);
    geometry.is_structurally_sound = geometry.stability_score >= 0.7;

    return geometry;
}

PurgeTowerGeometry EnhancedPurgeTowerOptimizer::optimize_stable_geometry(double required_volume) {
    PurgeTowerGeometry geometry;
    geometry.shape = PurgeTowerGeometry::TowerShape::RECTANGULAR;

    // Larger base for stability
    double side_length = std::sqrt(required_volume / 5.0) * 1.2; // Larger base
    geometry.size = geometry::Point3D{side_length, side_length, 5.0}; // Fewer layers
    geometry.base_area = side_length * side_length;
    geometry.volume = required_volume;

    // Solid core for maximum stability
    geometry.has_hollow_core = false;

    // Add support ribs
    geometry.has_ribs = true;
    geometry.rib_count = 6;
    geometry.rib_thickness = 3.0;

    geometry.stability_score = calculate_tower_stability(geometry);
    geometry.is_structurally_sound = geometry.stability_score >= 0.9;

    return geometry;
}

PurgeTowerGeometry EnhancedPurgeTowerOptimizer::optimize_fast_printing_geometry(double required_volume) {
    PurgeTowerGeometry geometry;
    geometry.shape = PurgeTowerGeometry::TowerShape::RECTANGULAR;

    // Optimize for fast printing with minimal layers
    double side_length = std::sqrt(required_volume / 3.0); // Only 3 layers
    geometry.size = geometry::Point3D{side_length, side_length, 3.0};
    geometry.base_area = side_length * side_length;
    geometry.volume = required_volume;

    geometry.has_hollow_core = true;
    geometry.core_diameter = side_length * 0.3;

    geometry.stability_score = calculate_tower_stability(geometry);
    geometry.is_structurally_sound = geometry.stability_score >= 0.6;

    return geometry;
}

double EnhancedPurgeTowerOptimizer::calculate_tower_stability(const PurgeTowerGeometry& geometry) const {
    double stability_score = 1.0;

    // Base area factor (larger base = more stable)
    double base_area_factor = std::min(1.0, geometry.base_area / 100.0); // Normalize to 100mm²

    // Height factor (shorter = more stable)
    double height_factor = std::max(0.0, 1.0 - geometry.size.z / 50.0); // Normalize to 50mm

    // Hollow core penalty
    double hollow_core_penalty = geometry.has_hollow_core ? 0.1 : 0.0;

    // Rib bonus
    double rib_bonus = geometry.has_ribs ? 0.1 : 0.0;

    stability_score = (base_area_factor * 0.4 + height_factor * 0.4 + rib_bonus * 0.2) - hollow_core_penalty;

    return std::max(0.0, std::min(1.0, stability_score));
}

double EnhancedPurgeTowerOptimizer::calculate_clearance_score(
    const geometry::Point3D& position,
    const geometry::Point3D& model_bounds_min,
    const geometry::Point3D& model_bounds_max) const {

    // Calculate minimum distance to model bounds
    double min_distance = std::numeric_limits<double>::max();

    std::vector<geometry::Point3D> model_corners = {
        model_bounds_min,
        geometry::Point3D{model_bounds_max.x, model_bounds_min.y, model_bounds_min.z},
        geometry::Point3D{model_bounds_min.x, model_bounds_max.y, model_bounds_min.z},
        geometry::Point3D{model_bounds_min.x, model_bounds_min.y, model_bounds_max.z},
        model_bounds_max,
        geometry::Point3D{model_bounds_min.x, model_bounds_max.y, model_bounds_max.z},
        geometry::Point3D{model_bounds_max.x, model_bounds_min.y, model_bounds_max.z},
        geometry::Point3D{model_bounds_max.x, model_bounds_max.y, model_bounds_min.z}
    };

    for (const auto& corner : model_corners) {
        double distance = std::sqrt(
            std::pow(position.x - corner.x, 2) +
            std::pow(position.y - corner.y, 2) +
            std::pow(position.z - corner.z, 2)
        );
        min_distance = std::min(min_distance, distance);
    }

    return min_distance;
}

// Strategy-specific optimization methods
PurgeTowerOptimizationResult EnhancedPurgeTowerOptimizer::optimize_material_aware(
    const PurgeTowerConfig& base_config,
    const MultiMaterialMesh& mesh,
    const std::vector<config::MaterialProfile>& materials) {

    PurgeTowerOptimizationResult result = optimize_minimal_waste(base_config, mesh, materials);
    result.optimized_config.enhancement_strategy = PurgeEnhancementStrategy::MATERIAL_AWARE;

    // Apply material-specific optimizations
    for (auto& transition : result.material_transitions) {
        if (transition.compatibility_score > 0.8) {
            transition.optimized_purge_volume *= 0.6; // 40% reduction for highly compatible materials
            transition.optimization_reasons.push_back("High material compatibility optimization");
        }
    }

    return result;
}

PurgeTowerOptimizationResult EnhancedPurgeTowerOptimizer::optimize_adaptive_purging(
    const PurgeTowerConfig& base_config,
    const MultiMaterialMesh& mesh,
    const std::vector<config::MaterialProfile>& materials) {

    PurgeTowerOptimizationResult result = optimize_minimal_waste(base_config, mesh, materials);
    result.optimized_config.enhancement_strategy = PurgeEnhancementStrategy::ADAPTIVE_PURGING;

    // Apply adaptive layer-by-layer optimization
    for (auto& layer_opt : result.layer_optimizations) {
        // Adaptive infill based on purge volume
        if (layer_opt.purge_volume < 15.0) {
            layer_opt.optimized_infill_density = 0.15;
            layer_opt.infill_pattern = "lines";
        } else if (layer_opt.purge_volume < 30.0) {
            layer_opt.optimized_infill_density = 0.3;
            layer_opt.infill_pattern = "grid";
        } else {
            layer_opt.optimized_infill_density = 0.5;
            layer_opt.infill_pattern = "honeycomb";
        }
    }

    return result;
}

PurgeTowerOptimizationResult EnhancedPurgeTowerOptimizer::optimize_hybrid_strategy(
    const PurgeTowerConfig& base_config,
    const MultiMaterialMesh& mesh,
    const std::vector<config::MaterialProfile>& materials) {

    // Combine multiple strategies for optimal results
    auto minimal_result = optimize_minimal_waste(base_config, mesh, materials);
    auto quality_result = optimize_quality_priority(base_config, mesh, materials);

    PurgeTowerOptimizationResult result;
    result.optimized_config = static_cast<EnhancedPurgeTowerConfig>(base_config);
    result.optimized_config.enhancement_strategy = PurgeEnhancementStrategy::HYBRID_STRATEGY;

    // Balance between minimal waste and quality
    for (size_t i = 0; i < minimal_result.material_transitions.size(); ++i) {
        MaterialTransition hybrid_transition = minimal_result.material_transitions[i];
        const auto& quality_transition = quality_result.material_transitions[i];

        // Use weighted average (60% quality, 40% minimal waste)
        hybrid_transition.optimized_purge_volume =
            quality_transition.optimized_purge_volume * 0.6 +
            minimal_result.material_transitions[i].optimized_purge_volume * 0.4;

        result.material_transitions.push_back(hybrid_transition);
    }

    // Calculate totals
    double total_purge = 0.0;
    for (const auto& transition : result.material_transitions) {
        total_purge += transition.optimized_purge_volume;
    }

    result.total_purge_volume = total_purge;
    result.waste_percentage = (total_purge / calculate_total_material_volume(mesh)) * 100.0;
    result.overall_quality_score = 0.85; // Good balance

    return result;
}

// Configuration methods
void EnhancedPurgeTowerOptimizer::set_optimization_config(const EnhancedPurgeTowerConfig& config) {
    config_ = config;
}

const EnhancedPurgeTowerConfig& EnhancedPurgeTowerOptimizer::get_optimization_config() const {
    return config_;
}

void EnhancedPurgeTowerOptimizer::set_progress_callback(std::function<void(double)> callback) {
    progress_callback_ = callback;
}

void EnhancedPurgeTowerOptimizer::enable_debug_logging(bool enabled) {
    debug_logging_enabled_ = enabled;
}

void EnhancedPurgeTowerOptimizer::update_progress(double progress) {
    if (progress_callback_) {
        progress_callback_(progress);
    }
}

void EnhancedPurgeTowerOptimizer::log_debug_message(const std::string& message) const {
    if (debug_logging_enabled_) {
        // In a real implementation, this would use the logging system
        // std::cout << "[EnhancedPurgeTower] " << message << std::endl;
    }
}

} // namespace multimat
} // namespace turbo_snail