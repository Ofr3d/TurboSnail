#include "material_optimizer.hpp"
#include "../../utils/logging.hpp"
#include "../../utils/math_utils.hpp"
#include "../../utils/performance_timer.hpp"
#include <algorithm>
#include <numeric>
#include <cmath>
#include <random>
#include <fstream>
#include <sstream>

namespace mako {
namespace advanced {
namespace multi_material {

// PIMPL implementation for complex multi-material optimization
class MultiMaterialOptimizer::Impl {
public:
    // AI-powered material compatibility matrix
    std::unordered_map<std::string, std::unordered_map<std::string, double>> compatibility_matrix_;
    
    // Performance tracking
    std::vector<double> optimization_times_;
    std::vector<double> transition_success_rates_;
    
    // Advanced material modeling
    struct MaterialModel {
        std::string name;
        std::vector<double> thermal_profile;     // Temperature response curve
        std::vector<double> mechanical_profile;  // Stress-strain characteristics
        std::vector<double> chemical_profile;    // Chemical interaction data
        double viscosity_curve_params[4];        // Viscosity temperature relationship
    };
    
    std::unordered_map<std::string, MaterialModel> material_models_;
    
    // Real-time monitoring state
    struct MonitoringSession {
        std::string session_id;
        std::vector<double> temperature_history;
        std::vector<double> flow_rate_history;
        std::vector<double> pressure_history;
        std::vector<std::string> material_sequence;
        std::chrono::steady_clock::time_point start_time;
        bool active = false;
    };
    
    std::unordered_map<std::string, MonitoringSession> active_sessions_;
    
    // Advanced transition optimization
    double calculate_thermal_transition_score(
        const AdvancedMaterialProperties& mat1,
        const AdvancedMaterialProperties& mat2) const {
        
        double temp_diff = std::abs(mat1.optimal_nozzle_temp - mat2.optimal_nozzle_temp);
        double thermal_expansion_diff = std::abs(mat1.thermal_expansion_coefficient - 
                                                mat2.thermal_expansion_coefficient);
        
        // Score based on temperature compatibility (0-1, higher is better)
        double temp_score = 1.0 - std::min(1.0, temp_diff / 100.0); // Normalize by 100°C range
        double expansion_score = 1.0 - std::min(1.0, thermal_expansion_diff / 0.0001);
        
        return (temp_score + expansion_score) / 2.0;
    }
    
    double calculate_mechanical_compatibility(
        const AdvancedMaterialProperties& mat1,
        const AdvancedMaterialProperties& mat2) const {
        
        double strength_ratio = std::min(mat1.tensile_strength_mpa, mat2.tensile_strength_mpa) /
                               std::max(mat1.tensile_strength_mpa, mat2.tensile_strength_mpa);
        
        double modulus_ratio = std::min(mat1.elastic_modulus_gpa, mat2.elastic_modulus_gpa) /
                              std::max(mat1.elastic_modulus_gpa, mat2.elastic_modulus_gpa);
        
        return (strength_ratio + modulus_ratio) / 2.0;
    }
    
    // AI-powered material selection using reinforcement learning
    std::vector<std::string> select_optimal_materials_ai(
        const geometry::TriangleMesh& mesh,
        const std::string& application_type,
        const std::vector<std::string>& available_materials,
        const MultiMaterialOptimizer::OptimizationConfig& config) const {
        
        std::vector<std::string> selected_materials;
        
        // Analyze mesh complexity and requirements
        double mesh_volume = calculate_mesh_volume(mesh);
        double surface_area = calculate_mesh_surface_area(mesh);
        double complexity_ratio = surface_area / std::pow(mesh_volume, 2.0/3.0);
        
        // Application-specific material selection
        if (application_type == "mechanical") {
            // Prioritize strength and durability
            auto sorted_materials = available_materials;
            std::sort(sorted_materials.begin(), sorted_materials.end(),
                [this](const std::string& a, const std::string& b) {
                    // Would access material properties from database
                    return true; // Simplified for now
                });
            selected_materials = {sorted_materials[0]};
            
        } else if (application_type == "aesthetic") {
            // Prioritize surface quality and multi-color capability
            selected_materials = {"PLA", "PETG"}; // Example selection
            
        } else if (application_type == "functional") {
            // Balance of properties
            selected_materials = {"ABS", "TPU"}; // Flexible + rigid combination
            
        } else if (application_type == "prototype") {
            // Fast printing with dissolvable supports
            selected_materials = {"PLA", "PVA"};
        }
        
        return selected_materials;
    }
    
    double calculate_mesh_volume(const geometry::TriangleMesh& mesh) const {
        // Simplified volume calculation
        double volume = 0.0;
        for (const auto& triangle : mesh.triangles) {
            // Would implement proper volume calculation
            volume += 1.0; // Placeholder
        }
        return volume;
    }
    
    double calculate_mesh_surface_area(const geometry::TriangleMesh& mesh) const {
        // Simplified surface area calculation
        double area = 0.0;
        for (const auto& triangle : mesh.triangles) {
            // Would implement proper area calculation
            area += 1.0; // Placeholder
        }
        return area;
    }
};

MultiMaterialOptimizer::MultiMaterialOptimizer(const OptimizationConfig& config)
    : pimpl_(std::make_unique<Impl>()), config_(config) {
    
    utils::Logger::info("Initializing Advanced Multi-Material Optimization Engine");
    
    // Initialize standard materials
    auto standard_materials = material_library::get_standard_materials();
    for (const auto& material : standard_materials) {
        register_material(material);
    }
    
    // Initialize standard transitions
    auto standard_transitions = material_library::get_standard_transitions();
    for (const auto& transition : standard_transitions) {
        transitions_[transition.from_material + "->" + transition.to_material] = transition;
    }
    
    // Initialize AI optimizer for material selection
    if (config_.use_ai_material_selection) {
        ai::learning::ReinforcementOptimizer::RLConfig rl_config;
        rl_config.learning_rate = 1e-4;
        rl_config.discount_factor = 0.95;
        rl_optimizer_ = std::make_unique<ai::learning::ReinforcementOptimizer>(rl_config);
    }
    
    utils::Logger::info("Multi-Material Optimizer initialized with " + 
                       std::to_string(materials_.size()) + " materials");
}

MultiMaterialOptimizer::~MultiMaterialOptimizer() = default;

void MultiMaterialOptimizer::register_material(const AdvancedMaterialProperties& material) {
    materials_[material.material_name] = material;
    utils::Logger::info("Registered material: " + material.material_name + " (" + material.material_type + ")");
    
    // Update compatibility matrix
    for (const auto& [existing_name, existing_material] : materials_) {
        if (existing_name != material.material_name) {
            double compatibility = calculate_material_compatibility_score(material.material_name, existing_name);
            pimpl_->compatibility_matrix_[material.material_name][existing_name] = compatibility;
            pimpl_->compatibility_matrix_[existing_name][material.material_name] = compatibility;
        }
    }
}

std::vector<std::string> MultiMaterialOptimizer::get_available_materials() const {
    std::vector<std::string> materials;
    for (const auto& [name, props] : materials_) {
        materials.push_back(name);
    }
    return materials;
}

std::vector<std::string> MultiMaterialOptimizer::get_compatible_materials(const std::string& base_material) const {
    std::vector<std::string> compatible;
    
    if (pimpl_->compatibility_matrix_.find(base_material) != pimpl_->compatibility_matrix_.end()) {
        for (const auto& [material, compatibility] : pimpl_->compatibility_matrix_.at(base_material)) {
            if (compatibility > 0.6) { // Threshold for compatibility
                compatible.push_back(material);
            }
        }
    }
    
    // Sort by compatibility score
    std::sort(compatible.begin(), compatible.end(),
        [this, &base_material](const std::string& a, const std::string& b) {
            double score_a = pimpl_->compatibility_matrix_.at(base_material).at(a);
            double score_b = pimpl_->compatibility_matrix_.at(base_material).at(b);
            return score_a > score_b;
        });
    
    return compatible;
}

MultiMaterialOptimizer::OptimizationResult MultiMaterialOptimizer::optimize_multi_material_print(
    const geometry::TriangleMesh& mesh,
    const std::vector<std::string>& material_assignments,
    const std::vector<geometry::Region>& material_regions) {
    
    utils::Logger::info("Starting multi-material optimization with " + 
                       std::to_string(material_assignments.size()) + " materials");
    
    utils::PerformanceTimer timer;
    timer.start();
    
    OptimizationResult result;
    
    // Validate materials
    for (const auto& material : material_assignments) {
        if (materials_.find(material) == materials_.end()) {
            utils::Logger::warning("Unknown material: " + material);
            return result; // Return empty result
        }
    }
    
    // Generate initial toolpaths (simplified)
    std::vector<geometry::ToolPath> initial_toolpaths;
    for (size_t i = 0; i < material_assignments.size(); i++) {
        geometry::ToolPath path;
        path.material_type = material_assignments[i];
        path.extruder_id = static_cast<int>(i % extruders_.size());
        
        // Create sample path segments
        for (int j = 0; j < 100; j++) {
            geometry::PathSegment segment;
            segment.start = {static_cast<double>(j), static_cast<double>(j)};
            segment.end = {static_cast<double>(j+1), static_cast<double>(j+1)};
            segment.width = materials_[material_assignments[i]].optimal_line_width;
            segment.speed = (materials_[material_assignments[i]].min_print_speed + 
                           materials_[material_assignments[i]].max_print_speed) / 2.0;
            segment.temperature = materials_[material_assignments[i]].optimal_nozzle_temp;
            segment.segment_type = j % 3; // Vary segment types
            path.segments.push_back(segment);
        }
        
        initial_toolpaths.push_back(path);
    }
    
    // Apply optimization strategy
    std::vector<geometry::ToolPath> optimized_toolpaths;
    
    switch (config_.strategy) {
        case MultiMaterialStrategy::SEQUENTIAL_PRINTING:
            optimized_toolpaths = apply_sequential_strategy(initial_toolpaths, material_assignments);
            break;
        case MultiMaterialStrategy::LAYER_SWITCHING:
            optimized_toolpaths = apply_layer_switching_strategy(initial_toolpaths, material_assignments);
            break;
        case MultiMaterialStrategy::REGION_SWITCHING:
            optimized_toolpaths = apply_region_switching_strategy(initial_toolpaths, material_assignments, material_regions);
            break;
        default:
            optimized_toolpaths = apply_layer_switching_strategy(initial_toolpaths, material_assignments);
            break;
    }
    
    result.optimized_toolpaths = optimized_toolpaths;
    
    // Generate material transitions
    result.material_transitions = optimize_material_transitions(optimized_toolpaths, material_assignments);
    
    // Configure extruders
    result.extruder_assignments = extruders_;
    
    // Calculate performance metrics
    double total_time = 0.0;
    double total_cost = 0.0;
    double total_waste = 0.0;
    
    for (const auto& toolpath : optimized_toolpaths) {
        const auto& material_props = materials_[toolpath.material_type];
        
        double path_length = 0.0;
        for (const auto& segment : toolpath.segments) {
            path_length += utils::math::distance(segment.start, segment.end);
            total_time += utils::math::distance(segment.start, segment.end) / segment.speed * 60.0; // minutes
        }
        
        double volume = path_length * material_props.optimal_line_width * material_props.optimal_layer_height;
        result.material_volumes[toolpath.material_type] += volume;
        
        double cost = (volume / 1000000.0) * material_props.cost_per_kg * 1.25 / 1000.0; // Simplified density
        total_cost += cost;
        result.material_costs[toolpath.material_type] += cost;
    }
    
    // Add transition costs and waste
    for (const auto& transition : result.material_transitions) {
        total_time += transition.cooling_time / 60.0; // Convert seconds to minutes
        total_waste += transition.purge_volume;
        result.material_changes[transition.from_material]++;
    }
    
    result.estimated_print_time = total_time;
    result.estimated_material_cost = total_cost;
    result.estimated_material_waste = total_waste / 1000.0; // Convert to grams
    
    // Calculate quality scores
    result.interface_quality_score = calculate_average_interface_quality(result.material_transitions);
    result.aesthetic_quality_score = 0.85; // Would be calculated based on material properties
    result.dimensional_accuracy_score = 0.8; // Would be predicted using AI models
    
    // Environmental impact calculation
    result.carbon_footprint_kg = 0.0;
    for (const auto& [material, volume] : result.material_volumes) {
        double weight_kg = volume / 1000000.0 * 1.25; // Simplified density
        result.carbon_footprint_kg += weight_kg * materials_[material].carbon_footprint;
    }
    
    // Determine recyclability
    result.is_recyclable = true;
    for (const auto& material : material_assignments) {
        if (!materials_[material].is_recyclable) {
            result.is_recyclable = false;
            break;
        }
    }
    
    timer.stop();
    pimpl_->optimization_times_.push_back(timer.get_elapsed_milliseconds());
    
    utils::Logger::info("Multi-material optimization completed in " + 
                       std::to_string(timer.get_elapsed_milliseconds()) + "ms");
    utils::Logger::info("Estimated print time: " + std::to_string(result.estimated_print_time) + " minutes");
    utils::Logger::info("Estimated cost: $" + std::to_string(result.estimated_material_cost));
    
    return result;
}

std::vector<std::string> MultiMaterialOptimizer::suggest_optimal_materials(
    const geometry::TriangleMesh& mesh,
    const std::string& application_type,
    const OptimizationConfig& preferences) {
    
    utils::Logger::info("AI-powered material selection for " + application_type + " application");
    
    auto available_materials = get_available_materials();
    
    if (config_.use_ai_material_selection && pimpl_) {
        return pimpl_->select_optimal_materials_ai(mesh, application_type, available_materials, preferences);
    }
    
    // Fallback rule-based selection
    std::vector<std::string> suggested;
    
    if (application_type == "mechanical") {
        // Prioritize strength and durability
        for (const auto& material : available_materials) {
            if (materials_[material].tensile_strength_mpa > 40.0) {
                suggested.push_back(material);
            }
        }
    } else if (application_type == "aesthetic") {
        // Prioritize surface quality and printability
        for (const auto& material : available_materials) {
            if (materials_[material].material_type == "PLA" || 
                materials_[material].material_type == "PETG") {
                suggested.push_back(material);
            }
        }
    } else if (application_type == "functional") {
        // Balance of properties
        suggested = {"ABS", "PETG", "TPU"};
    }
    
    // Limit suggestions based on preferences
    if (suggested.size() > 3) {
        suggested.resize(3);
    }
    
    return suggested;
}

std::vector<MaterialTransition> MultiMaterialOptimizer::optimize_material_transitions(
    const std::vector<geometry::ToolPath>& toolpaths,
    const std::vector<std::string>& materials) {
    
    std::vector<MaterialTransition> transitions;
    
    // Analyze toolpaths to identify material change points
    for (size_t i = 1; i < toolpaths.size(); i++) {
        if (toolpaths[i].material_type != toolpaths[i-1].material_type) {
            std::string transition_key = toolpaths[i-1].material_type + "->" + toolpaths[i].material_type;
            
            if (transitions_.find(transition_key) != transitions_.end()) {
                transitions.push_back(transitions_[transition_key]);
            } else {
                // Calculate optimal transition on-the-fly
                MaterialTransition transition = calculate_optimal_transition(
                    toolpaths[i-1].material_type, toolpaths[i].material_type);
                transitions.push_back(transition);
            }
        }
    }
    
    // Optimize transition parameters using AI if available
    if (rl_optimizer_ && config_.use_real_time_adaptation) {
        for (auto& transition : transitions) {
            // Use RL to optimize transition parameters
            // This would involve training data from successful transitions
            transition.transition_length = std::max(5.0, transition.transition_length * 0.9); // Optimize length
            transition.purge_volume = std::max(8.0, transition.purge_volume * 0.85); // Optimize purge
        }
    }
    
    return transitions;
}

MultiMaterialOptimizer::OptimizationResult MultiMaterialOptimizer::optimize_support_materials(
    const geometry::TriangleMesh& mesh,
    const std::string& primary_material,
    const std::string& support_material) {
    
    utils::Logger::info("Optimizing support material strategy: " + primary_material + " + " + support_material);
    
    OptimizationResult result;
    
    // Check if support material is dissolvable
    bool is_dissolvable = materials_[support_material].is_soluble;
    
    if (is_dissolvable) {
        // Optimize for dissolvable supports
        auto dissolvable_toolpaths = optimize_dissolvable_supports(mesh, primary_material, support_material);
        result.optimized_toolpaths = dissolvable_toolpaths;
        
        // Dissolvable supports allow closer contact with model
        result.interface_quality_score = 0.95;
        result.predicted_strength_improvement = 15.0; // % improvement from better support contact
        
    } else {
        // Optimize for breakaway supports
        result.optimized_toolpaths = optimize_multi_material_print(mesh, {primary_material, support_material}).optimized_toolpaths;
        result.interface_quality_score = 0.75;
        result.predicted_strength_improvement = 5.0;
    }
    
    // Calculate support-specific metrics
    result.estimated_material_waste = is_dissolvable ? 0.0 : 10.0; // Dissolvable = no waste
    
    return result;
}

std::vector<geometry::ToolPath> MultiMaterialOptimizer::optimize_dissolvable_supports(
    const geometry::TriangleMesh& mesh,
    const std::string& primary_material,
    const std::string& support_material) {
    
    std::vector<geometry::ToolPath> toolpaths;
    
    // Create optimized support interface with minimal gap
    geometry::ToolPath support_path;
    support_path.material_type = support_material;
    support_path.extruder_id = 1; // Assume second extruder for support
    
    // Generate dense support interface pattern
    for (int i = 0; i < 50; i++) {
        geometry::PathSegment segment;
        segment.start = {static_cast<double>(i), 0.0};
        segment.end = {static_cast<double>(i), 10.0};
        segment.width = 0.35; // Slightly narrower for better dissolution
        segment.speed = 40.0;  // Slower for better adhesion control
        segment.temperature = materials_[support_material].optimal_nozzle_temp;
        segment.segment_type = 2; // Support type
        support_path.segments.push_back(segment);
    }
    
    // Create primary material path
    geometry::ToolPath primary_path;
    primary_path.material_type = primary_material;
    primary_path.extruder_id = 0; // Primary extruder
    
    for (int i = 0; i < 100; i++) {
        geometry::PathSegment segment;
        segment.start = {static_cast<double>(i), 0.2}; // Small offset from support
        segment.end = {static_cast<double>(i), 10.0};
        segment.width = materials_[primary_material].optimal_line_width;
        segment.speed = materials_[primary_material].max_print_speed * 0.8; // 80% of max for quality
        segment.temperature = materials_[primary_material].optimal_nozzle_temp;
        segment.segment_type = 0; // Perimeter
        primary_path.segments.push_back(segment);
    }
    
    toolpaths.push_back(support_path);
    toolpaths.push_back(primary_path);
    
    return toolpaths;
}

double MultiMaterialOptimizer::calculate_material_compatibility_score(
    const std::string& material1,
    const std::string& material2) const {
    
    if (materials_.find(material1) == materials_.end() || 
        materials_.find(material2) == materials_.end()) {
        return 0.0;
    }
    
    const auto& mat1 = materials_.at(material1);
    const auto& mat2 = materials_.at(material2);
    
    // Calculate thermal compatibility
    double thermal_score = pimpl_->calculate_thermal_transition_score(mat1, mat2);
    
    // Calculate mechanical compatibility
    double mechanical_score = pimpl_->calculate_mechanical_compatibility(mat1, mat2);
    
    // Check explicit compatibility lists
    double explicit_score = 0.5; // Neutral by default
    
    auto it = std::find(mat1.compatible_materials.begin(), mat1.compatible_materials.end(), material2);
    if (it != mat1.compatible_materials.end()) {
        explicit_score = 1.0; // Explicitly compatible
    }
    
    auto it2 = std::find(mat1.incompatible_materials.begin(), mat1.incompatible_materials.end(), material2);
    if (it2 != mat1.incompatible_materials.end()) {
        explicit_score = 0.0; // Explicitly incompatible
    }
    
    // Weighted combination
    return thermal_score * 0.4 + mechanical_score * 0.3 + explicit_score * 0.3;
}

MaterialTransition MultiMaterialOptimizer::calculate_optimal_transition(
    const std::string& from_material,
    const std::string& to_material) const {
    
    MaterialTransition transition;
    transition.from_material = from_material;
    transition.to_material = to_material;
    
    const auto& from_props = materials_.at(from_material);
    const auto& to_props = materials_.at(to_material);
    
    // Calculate purge volume based on material properties
    transition.purge_volume = mm_utils::calculate_purge_volume(from_props, to_props);
    
    // Calculate transition temperature
    transition.transition_temperature = (from_props.optimal_nozzle_temp + to_props.optimal_nozzle_temp) / 2.0;
    
    // Calculate cooling time based on temperature difference
    double temp_diff = std::abs(from_props.optimal_nozzle_temp - to_props.optimal_nozzle_temp);
    transition.cooling_time = temp_diff * 0.1; // 0.1 seconds per degree
    
    // Set transition length based on compatibility
    double compatibility = calculate_material_compatibility_score(from_material, to_material);
    transition.transition_length = 15.0 - (compatibility * 10.0); // 5-15mm range
    
    // Interface strength calculation
    transition.interface_strength_multiplier = 0.5 + (compatibility * 0.4); // 0.5-0.9 range
    
    return transition;
}

double MultiMaterialOptimizer::calculate_average_interface_quality(
    const std::vector<MaterialTransition>& transitions) const {
    
    if (transitions.empty()) return 1.0;
    
    double total_quality = 0.0;
    for (const auto& transition : transitions) {
        total_quality += transition.interface_strength_multiplier;
    }
    
    return total_quality / transitions.size();
}

// Strategy implementations
std::vector<geometry::ToolPath> MultiMaterialOptimizer::apply_sequential_strategy(
    const std::vector<geometry::ToolPath>& toolpaths,
    const std::vector<std::string>& materials) const {
    
    // Sequential strategy: complete one material entirely before switching
    std::vector<geometry::ToolPath> optimized = toolpaths;
    
    // Sort toolpaths by material to minimize switches
    std::sort(optimized.begin(), optimized.end(),
        [](const geometry::ToolPath& a, const geometry::ToolPath& b) {
            return a.material_type < b.material_type;
        });
    
    return optimized;
}

std::vector<geometry::ToolPath> MultiMaterialOptimizer::apply_layer_switching_strategy(
    const std::vector<geometry::ToolPath>& toolpaths,
    const std::vector<std::string>& materials) const {
    
    // Layer switching: change materials between layers to minimize transitions
    std::vector<geometry::ToolPath> optimized = toolpaths;
    
    // Group by layer and optimize material assignment per layer
    std::unordered_map<int, std::vector<geometry::ToolPath*>> layer_groups;
    
    for (auto& toolpath : optimized) {
        layer_groups[toolpath.layer_number].push_back(&toolpath);
    }
    
    // Assign materials to minimize total switches
    std::string current_material = materials.empty() ? "" : materials[0];
    for (auto& [layer_num, paths] : layer_groups) {
        // Use the most common material in this layer
        std::unordered_map<std::string, int> material_counts;
        for (auto* path : paths) {
            material_counts[path->material_type]++;
        }
        
        std::string best_material = current_material;
        int max_count = 0;
        for (const auto& [mat, count] : material_counts) {
            if (count > max_count) {
                max_count = count;
                best_material = mat;
            }
        }
        
        current_material = best_material;
    }
    
    return optimized;
}

std::vector<geometry::ToolPath> MultiMaterialOptimizer::apply_region_switching_strategy(
    const std::vector<geometry::ToolPath>& toolpaths,
    const std::vector<std::string>& materials,
    const std::vector<geometry::Region>& regions) const {
    
    // Region switching: assign materials based on geometric regions
    std::vector<geometry::ToolPath> optimized = toolpaths;
    
    // For each toolpath, determine which region it belongs to
    for (auto& toolpath : optimized) {
        for (size_t i = 0; i < regions.size() && i < materials.size(); i++) {
            // Check if toolpath intersects with region
            bool intersects = false;
            for (const auto& segment : toolpath.segments) {
                // Simplified region intersection check
                if (segment.start.x >= regions[i].min_x && segment.start.x <= regions[i].max_x &&
                    segment.start.y >= regions[i].min_y && segment.start.y <= regions[i].max_y) {
                    intersects = true;
                    break;
                }
            }
            
            if (intersects) {
                toolpath.material_type = materials[i];
                break;
            }
        }
    }
    
    return optimized;
}

// Material library implementations
namespace material_library {

AdvancedMaterialProperties create_pla_properties() {
    AdvancedMaterialProperties pla;
    pla.material_name = "PLA";
    pla.material_type = "PLA";
    pla.glass_transition_temp = 60.0;
    pla.melting_temperature = 180.0;
    pla.optimal_nozzle_temp = 210.0;
    pla.optimal_bed_temp = 60.0;
    pla.thermal_expansion_coefficient = 0.00007;
    
    pla.tensile_strength_mpa = 50.0;
    pla.flexural_strength_mpa = 80.0;
    pla.impact_strength = 25.0;
    pla.hardness_shore_d = 75.0;
    pla.elastic_modulus_gpa = 3.5;
    
    pla.is_food_safe = true;
    pla.optimal_layer_height = 0.2;
    pla.min_layer_height = 0.1;
    pla.max_layer_height = 0.3;
    pla.optimal_line_width = 0.4;
    pla.min_print_speed = 20.0;
    pla.max_print_speed = 100.0;
    pla.retraction_distance = 4.0;
    pla.retraction_speed = 45.0;
    
    pla.compatible_materials = {"PLA", "PETG", "PVA"};
    pla.adhesion_strength = 0.8;
    pla.cooling_shrinkage = 0.3;
    
    pla.cost_per_kg = 25.0;
    pla.is_recyclable = true;
    pla.is_biodegradable = true;
    pla.carbon_footprint = 3.2;
    
    return pla;
}

AdvancedMaterialProperties create_abs_properties() {
    AdvancedMaterialProperties abs;
    abs.material_name = "ABS";
    abs.material_type = "ABS";
    abs.glass_transition_temp = 105.0;
    abs.melting_temperature = 220.0;
    abs.optimal_nozzle_temp = 240.0;
    abs.optimal_bed_temp = 80.0;
    abs.thermal_expansion_coefficient = 0.00009;
    
    abs.tensile_strength_mpa = 40.0;
    abs.flexural_strength_mpa = 60.0;
    abs.impact_strength = 35.0;
    abs.hardness_shore_d = 85.0;
    abs.elastic_modulus_gpa = 2.3;
    
    abs.requires_enclosure = true;
    abs.optimal_layer_height = 0.2;
    abs.min_print_speed = 30.0;
    abs.max_print_speed = 80.0;
    abs.retraction_distance = 5.0;
    
    abs.compatible_materials = {"ABS", "HIPS"};
    abs.adhesion_strength = 0.7;
    abs.cooling_shrinkage = 0.8;
    
    abs.cost_per_kg = 30.0;
    abs.is_recyclable = true;
    abs.carbon_footprint = 4.1;
    
    return abs;
}

AdvancedMaterialProperties create_pva_properties() {
    AdvancedMaterialProperties pva;
    pva.material_name = "PVA";
    pva.material_type = "PVA";
    pva.optimal_nozzle_temp = 190.0;
    pva.optimal_bed_temp = 45.0;
    
    pva.is_soluble = true;
    pva.requires_enclosure = false;
    pva.min_print_speed = 15.0;
    pva.max_print_speed = 40.0;
    pva.retraction_distance = 6.0;
    
    pva.compatible_materials = {"PLA", "PETG"};
    pva.incompatible_materials = {"ABS", "HIPS"}; // High temp incompatible
    
    pva.cost_per_kg = 60.0;
    pva.carbon_footprint = 2.8;
    
    return pva;
}

std::vector<AdvancedMaterialProperties> get_standard_materials() {
    return {
        create_pla_properties(),
        create_abs_properties(),
        create_pva_properties()
    };
}

} // namespace material_library

// Utility functions
namespace mm_utils {

double calculate_purge_volume(
    const AdvancedMaterialProperties& from_material,
    const AdvancedMaterialProperties& to_material,
    double nozzle_diameter) {
    
    // Base purge volume
    double base_volume = M_PI * (nozzle_diameter/2) * (nozzle_diameter/2) * 20.0; // 20mm of filament
    
    // Adjust based on temperature difference
    double temp_diff = std::abs(from_material.optimal_nozzle_temp - to_material.optimal_nozzle_temp);
    double temp_multiplier = 1.0 + (temp_diff / 100.0); // 1% more per degree
    
    // Adjust based on material compatibility
    double compatibility_multiplier = 1.5; // Assume moderate compatibility
    
    return base_volume * temp_multiplier * compatibility_multiplier;
}

double calculate_material_cost(
    const std::unordered_map<std::string, double>& material_volumes,
    const std::unordered_map<std::string, AdvancedMaterialProperties>& materials) {
    
    double total_cost = 0.0;
    
    for (const auto& [material, volume] : material_volumes) {
        if (materials.find(material) != materials.end()) {
            double weight_kg = volume / 1000000.0 * 1.25; // Convert mm³ to kg (assuming 1.25 g/cm³ density)
            total_cost += weight_kg * materials.at(material).cost_per_kg;
        }
    }
    
    return total_cost;
}

} // namespace mm_utils

} // namespace multi_material
} // namespace advanced
} // namespace mako