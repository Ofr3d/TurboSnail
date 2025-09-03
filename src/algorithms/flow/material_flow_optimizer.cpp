#include "material_flow_optimizer.hpp"
#include "../../core/config/material_profile.hpp"
#include "../../utils/logging.hpp"
#include "../../utils/math_utils.hpp"
#include <cmath>
#include <algorithm>
#include <chrono>

// Mathematical constants for Windows
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace mako::flow {

MaterialFlowOptimizer::MaterialFlowOptimizer(const config::MaterialProfile& material_profile) 
    : material_profile_(material_profile) {
    
    performance_timer_ = std::make_unique<utils::PerformanceTimer>();
    reset_metrics();
    
    utils::Logger::instance().info("PRO-TIER: Material Flow Optimizer initialized for " + 
                                  material_profile_.name + " (" + material_profile_.material_type + ")");
    
    // Log material-specific capabilities
    utils::Logger::instance().debug("Flow capabilities: Max " + 
                                   std::to_string(material_profile_.flow.max_volumetric_flow) + " mm³/s, " +
                                   "Viscosity factor: " + std::to_string(material_profile_.flow.viscosity_factor));
}

std::vector<SegmentFlowOptimization> MaterialFlowOptimizer::optimize_layer_flow(
    const LayerFlowContext& layer_context) {
    
    performance_timer_->start("layer_flow_optimization");
    
    std::vector<SegmentFlowOptimization> optimizations;
    optimizations.reserve(layer_context.segments.size());
    
    utils::Logger::instance().debug("PRO-TIER: Optimizing flow for layer " + 
                                   std::to_string(layer_context.layer_number) + 
                                   " with " + std::to_string(layer_context.segments.size()) + " segments");
    
    // Calculate layer-specific parameters
    double layer_complexity_factor = std::min(1.5, layer_context.segments.size() / 100.0);
    double cooling_requirement = calculate_cooling_requirements(layer_context);
    
    for (size_t i = 0; i < layer_context.segments.size(); ++i) {
        const auto& segment = layer_context.segments[i];
        
        // Set up flow adjustment parameters for this segment
        FlowAdjustmentParams segment_params = current_conditions_;
        segment_params.is_external_perimeter = (segment.type == geometry::PathSegment::Type::ExternalPerimeter);
        segment_params.is_bridging = (segment.is_bridge);
        segment_params.cooling_fan_speed = cooling_requirement;
        
        // Calculate volumetric flow rate for this segment
        segment_params.volumetric_flow_rate = calculate_optimal_volumetric_flow(segment, layer_context);
        
        // Optimize individual segment
        auto optimization = optimize_segment_flow(segment, segment_params, layer_context);
        
        // Apply layer-specific adjustments
        optimization.optimized_speed *= (2.0 - layer_complexity_factor); // Slow down complex layers
        if (layer_context.layer_number < 3) {
            optimization.optimized_speed *= 0.8; // Slower first few layers
            optimization.optimized_temperature += 5.0; // Slightly hotter first layers
        }
        
        optimizations.push_back(optimization);
        metrics_.segments_optimized++;
    }
    
    double processing_time = performance_timer_->end("layer_flow_optimization");
    metrics_.optimization_time_ms += processing_time;
    
    utils::Logger::instance().debug("PRO-TIER: Layer flow optimization complete in " + 
                                   std::to_string(processing_time) + "ms");
    
    return optimizations;
}

SegmentFlowOptimization MaterialFlowOptimizer::optimize_segment_flow(
    const geometry::PathSegment& segment,
    const FlowAdjustmentParams& adjustment_params,
    const LayerFlowContext& layer_context) {
    
    SegmentFlowOptimization optimization;
    
    // Base optimization from material profile
    optimization.optimized_speed = calculate_material_optimal_speed(segment, adjustment_params);
    optimization.optimized_temperature = calculate_dynamic_temperature(
        segment, material_profile_.thermal.nozzle_temperature, layer_context);
    optimization.pressure_advance_k = material_profile_.flow.pressure_advance;
    optimization.retraction_length = material_profile_.flow.retraction_length;
    
    // Calculate extrusion rate based on material flow characteristics
    double base_extrusion_rate = 1.0;
    double flow_compensation = get_material_flow_characteristics(optimization.optimized_temperature);
    optimization.optimized_extrusion_rate = base_extrusion_rate * flow_compensation;
    
    // Apply material-specific corrections
    apply_material_specific_corrections(optimization, segment);
    
    // Special handling for different segment types
    if (adjustment_params.is_external_perimeter) {
        optimize_for_surface_finish(optimization, segment);
        optimization.optimization_reason += "External perimeter quality optimization. ";
    }
    
    if (adjustment_params.is_bridging) {
        optimization.optimized_speed *= 0.6; // Slower for bridges
        optimization.optimized_extrusion_rate *= 0.95; // Slightly less material
        optimization.requires_cooling = true;
        optimization.optimization_reason += "Bridging optimization. ";
    }
    
    // Linear advance optimization for this material
    if (material_profile_.flow.pressure_advance > 0.01) {
        optimization.requires_linear_advance = true;
        optimization.pressure_advance_k = calculate_pressure_advance_adjustment(segment);
        optimization.optimization_reason += "Pressure advance enabled. ";
    }
    
    // Cooling requirements
    if (adjustment_params.cooling_fan_speed > 50.0) {
        optimization.requires_cooling = true;
        optimization.optimization_reason += "Active cooling required. ";
    }
    
    // Update metrics
    metrics_.optimization_strategies_used[optimization.optimization_reason]++;
    
    return optimization;
}

void MaterialFlowOptimizer::update_real_time_conditions(const FlowAdjustmentParams& params) {
    current_conditions_ = params;
    
    // Log significant changes
    if (std::abs(current_conditions_.material_temperature - params.material_temperature) > 10.0) {
        utils::Logger::instance().debug("Temperature change detected: " + 
                                       std::to_string(params.material_temperature) + "°C");
    }
}

double MaterialFlowOptimizer::calculate_optimal_volumetric_flow(
    const geometry::PathSegment& segment, const LayerFlowContext& context) {
    
    // Calculate cross-sectional area
    double cross_section = calculate_cross_sectional_area(segment);
    
    // Base volumetric flow from segment speed and area
    double segment_length = segment.start.distance_to(segment.end);
    double segment_time = segment_length / segment.speed;
    double base_volumetric_flow = cross_section * segment.speed;
    
    // Apply material-specific flow limits
    double max_flow = material_profile_.flow.max_volumetric_flow;
    double optimal_flow = std::min(base_volumetric_flow, max_flow);
    
    // Temperature-dependent viscosity adjustment
    double current_temp = current_conditions_.material_temperature > 0 ? 
                         current_conditions_.material_temperature : 
                         material_profile_.thermal.nozzle_temperature;
    
    double viscosity = get_material_viscosity_at_temperature(current_temp);
    double viscosity_adjustment = 1.0 / (1.0 + viscosity * material_profile_.flow.viscosity_factor);
    
    optimal_flow *= viscosity_adjustment;
    
    return optimal_flow;
}

double MaterialFlowOptimizer::calculate_dynamic_temperature(
    const geometry::PathSegment& segment, double base_temperature, const LayerFlowContext& context) {
    
    double optimal_temperature = base_temperature;
    
    // Adjust based on segment type and requirements
    if (segment.type == geometry::PathSegment::Type::ExternalPerimeter) {
        optimal_temperature += 2.0; // Slightly hotter for better surface finish
    }
    
    if (segment.type == geometry::PathSegment::Type::InternalInfill) {
        optimal_temperature -= 3.0; // Cooler for faster infill
    }
    
    // Layer height adjustments
    if (context.layer_height < 0.15) {
        optimal_temperature += 5.0; // Hotter for thin layers
    } else if (context.layer_height > 0.3) {
        optimal_temperature -= 5.0; // Cooler for thick layers
    }
    
    // Material-specific temperature ranges
    double min_temp = material_profile_.thermal.nozzle_temperature - 15.0;
    double max_temp = material_profile_.thermal.nozzle_temperature + 20.0;
    
    return std::clamp(optimal_temperature, min_temp, max_temp);
}

double MaterialFlowOptimizer::calculate_material_optimal_speed(
    const geometry::PathSegment& segment, const FlowAdjustmentParams& params) {
    
    // Base speed from material profile
    std::string speed_preset = "normal";
    auto speed_it = material_profile_.speed_presets.find(speed_preset);
    double base_speed = (speed_it != material_profile_.speed_presets.end()) ? 
                       speed_it->second : 50.0;
    
    // Material-specific adjustments
    if (material_profile_.material_type == "ABS") {
        base_speed *= 0.9; // ABS prints slightly slower
    } else if (material_profile_.material_type == "PETG") {
        base_speed *= 1.1; // PETG can print faster
    }
    
    // Viscosity-based speed adjustment
    if (params.material_temperature > 0) {
        double viscosity_speed_factor = calculate_viscosity_adjusted_speed(base_speed, params.material_temperature);
        base_speed *= viscosity_speed_factor;
    }
    
    // Segment type adjustments
    switch (segment.type) {
        case geometry::PathSegment::Type::ExternalPerimeter:
            base_speed *= 0.8; // Slower for quality
            break;
        case geometry::PathSegment::Type::InternalInfill:
            base_speed *= 1.3; // Faster infill
            break;
        case geometry::PathSegment::Type::Support:
            base_speed *= 1.5; // Fast support printing
            break;
        default:
            break;
    }
    
    return base_speed;
}

bool MaterialFlowOptimizer::requires_special_handling(const geometry::PathSegment& segment) const {
    // Check for thin walls, overhangs, bridges, or other special features
    double segment_length = segment.start.distance_to(segment.end);
    
    if (segment_length < 1.0) return true; // Very short segments
    if (segment.is_bridge) return true;    // Bridging segments
    if (segment.type == geometry::PathSegment::Type::ExternalPerimeter) return true; // Quality-critical
    
    return false;
}

void MaterialFlowOptimizer::apply_material_specific_corrections(
    SegmentFlowOptimization& optimization, const geometry::PathSegment& segment) {
    
    // Material-specific flow corrections
    if (material_profile_.material_type == "ABS") {
        // ABS shrinkage compensation
        optimization.optimized_extrusion_rate *= (1.0 + material_profile_.dimensional.shrinkage_xy);
        optimization.optimization_reason += "ABS shrinkage compensation applied. ";
        
    } else if (material_profile_.material_type == "PETG") {
        // PETG flows very well - reduce slightly
        optimization.optimized_extrusion_rate *= 0.98;
        optimization.optimization_reason += "PETG flow adjustment applied. ";
        
    } else if (material_profile_.material_type == "PLA") {
        // PLA is well-behaved, minimal adjustments
        if (optimization.optimized_temperature > 220.0) {
            optimization.optimized_temperature = 220.0; // Prevent PLA degradation
            optimization.optimization_reason += "PLA temperature limit applied. ";
        }
    }
    
    // Humidity-sensitive materials
    if (material_profile_.humidity_sensitivity > 0.5) {
        optimization.optimized_temperature += 3.0; // Slightly higher temp for moisture
        optimization.optimization_reason += "Humidity compensation applied. ";
    }
}

MaterialFlowOptimizer::FlowOptimizationMetrics MaterialFlowOptimizer::get_optimization_metrics() const {
    FlowOptimizationMetrics metrics = metrics_;
    
    // Calculate derived metrics
    if (metrics_.segments_optimized > 0) {
        metrics.average_flow_efficiency = 85.0; // Placeholder - would calculate from actual data
        metrics.temperature_stability_score = 92.0;
        metrics.estimated_quality_improvement = 15.0; // Estimated improvement percentage
    }
    
    return metrics;
}

void MaterialFlowOptimizer::reset_metrics() {
    metrics_ = FlowOptimizationMetrics{};
}

// Private helper method implementations
double MaterialFlowOptimizer::calculate_viscosity_adjusted_speed(double base_speed, double temperature) const {
    double reference_temp = material_profile_.thermal.nozzle_temperature;
    double temp_difference = temperature - reference_temp;
    
    // Higher temperature = lower viscosity = can print faster
    double viscosity_factor = 1.0 + (temp_difference * 0.01); // 1% per degree
    return base_speed * std::clamp(viscosity_factor, 0.7, 1.3);
}

double MaterialFlowOptimizer::calculate_pressure_advance_adjustment(const geometry::PathSegment& segment) const {
    double base_k = material_profile_.flow.pressure_advance;
    
    // Adjust based on segment characteristics
    double segment_length = segment.start.distance_to(segment.end);
    if (segment_length < 2.0) {
        return base_k * 0.8; // Less pressure advance for short segments
    }
    
    return base_k;
}

double MaterialFlowOptimizer::calculate_cooling_requirements(const LayerFlowContext& context) const {
    double base_cooling = 50.0; // 50% base fan speed
    
    // Material-specific cooling preferences
    if (material_profile_.material_type == "PLA") {
        base_cooling = 80.0; // PLA likes cooling
    } else if (material_profile_.material_type == "ABS") {
        base_cooling = 0.0; // ABS dislikes cooling
    } else if (material_profile_.material_type == "PETG") {
        base_cooling = 30.0; // PETG needs minimal cooling
    }
    
    // Layer-specific adjustments
    if (context.layer_number < 3) {
        base_cooling *= 0.5; // Less cooling for first layers
    }
    
    if (context.print_area_ratio < 0.3) {
        base_cooling += 20.0; // More cooling for sparse layers
    }
    
    return std::clamp(base_cooling, 0.0, 100.0);
}

bool MaterialFlowOptimizer::needs_retraction_optimization(const geometry::PathSegment& segment) const {
    // Check if this segment would benefit from retraction tuning
    double segment_length = segment.start.distance_to(segment.end);
    return segment_length > 5.0; // Longer moves might need retraction
}

double MaterialFlowOptimizer::calculate_cross_sectional_area(const geometry::PathSegment& segment) const {
    // Simplified calculation - assumes rectangular cross-section
    double nozzle_diameter = 0.4; // Default - should be configurable
    double layer_height = 0.2;    // Default - should come from context
    
    return nozzle_diameter * layer_height;
}

double MaterialFlowOptimizer::get_material_flow_characteristics(double temperature) const {
    double reference_temp = material_profile_.thermal.nozzle_temperature;
    double temp_ratio = temperature / reference_temp;
    
    // Flow improves with temperature, but material-dependent
    double flow_factor = std::pow(temp_ratio, 0.3); // Mild temperature dependency
    
    return std::clamp(flow_factor, 0.8, 1.3);
}

void MaterialFlowOptimizer::optimize_for_surface_finish(
    SegmentFlowOptimization& optimization, const geometry::PathSegment& segment) {
    
    // Reduce speed for better surface finish
    optimization.optimized_speed *= 0.85;
    
    // Increase temperature slightly for better layer bonding
    optimization.optimized_temperature += 2.0;
    
    // Fine-tune extrusion rate for consistent bead width
    optimization.optimized_extrusion_rate *= 1.02;
    
    optimization.optimization_reason += "Surface finish optimization. ";
}

double MaterialFlowOptimizer::get_material_viscosity_at_temperature(double temperature) const {
    // Simplified viscosity model - real implementation would use material-specific curves
    double reference_temp = material_profile_.thermal.nozzle_temperature;
    double temp_factor = (reference_temp / temperature);
    
    return material_profile_.flow.viscosity_factor * temp_factor;
}

// Factory implementation
std::unique_ptr<MaterialFlowOptimizer> MaterialFlowOptimizerFactory::create_optimizer(
    const std::string& material_type, const std::string& material_name) {
    
    // Get material profile from database
    auto materials = config::MaterialProfileManager::load_material_database();
    
    config::MaterialProfile selected_profile;
    bool found = false;
    
    for (const auto& material : materials) {
        if (material.material_type == material_type && 
            (material_name == "Standard" || material.name == material_name)) {
            selected_profile = material;
            found = true;
            break;
        }
    }
    
    if (!found) {
        utils::Logger::instance().warn("Material not found: " + material_type + 
                                      " " + material_name + ", using default PLA");
        // Use first PLA as default
        for (const auto& material : materials) {
            if (material.material_type == "PLA") {
                selected_profile = material;
                found = true;
                break;
            }
        }
    }
    
    if (!found) {
        throw std::runtime_error("No suitable material profile found");
    }
    
    return std::make_unique<MaterialFlowOptimizer>(selected_profile);
}

std::vector<std::string> MaterialFlowOptimizerFactory::get_supported_materials() {
    return {"PLA", "ABS", "PETG"};
}

bool MaterialFlowOptimizerFactory::is_material_supported(const std::string& material_type) {
    auto supported = get_supported_materials();
    return std::find(supported.begin(), supported.end(), material_type) != supported.end();
}

} // namespace mako::flow