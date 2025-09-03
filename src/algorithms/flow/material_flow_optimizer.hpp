#pragma once

#include "../../core/config/material_profile.hpp"
#include "../../core/geometry/geometry_types.hpp"
#include "../../utils/performance_timer.hpp"
#include <vector>
#include <unordered_map>
#include <memory>

namespace mako::flow {

// Flow optimization result for a single segment
struct SegmentFlowOptimization {
    double optimized_speed = 0.0;           // Optimized print speed (mm/s)
    double optimized_extrusion_rate = 0.0; // Optimized extrusion multiplier
    double optimized_temperature = 0.0;     // Dynamic temperature adjustment
    double pressure_advance_k = 0.0;        // Material-specific pressure advance
    double retraction_length = 0.0;         // Optimized retraction distance
    bool requires_cooling = false;          // Active cooling requirement
    bool requires_linear_advance = false;   // Linear advance enablement
    std::string optimization_reason;        // Debug information
};

// Layer-specific flow optimization parameters
struct LayerFlowContext {
    size_t layer_number = 0;
    double layer_height = 0.2;
    double layer_area = 0.0;                // Total layer area (mm²)
    double print_area_ratio = 0.0;          // Percentage of layer that's printed
    std::vector<geometry::PathSegment> segments;
    double ambient_temperature = 20.0;      // Chamber/ambient temperature
    double previous_layer_cooling_time = 0.0;
};

// Real-time flow adjustment parameters
struct FlowAdjustmentParams {
    double volumetric_flow_rate = 0.0;      // Current mm³/s
    double nozzle_pressure_estimate = 0.0;  // Estimated back-pressure
    double material_temperature = 0.0;      // Current material temperature
    double cooling_fan_speed = 0.0;         // 0-100% fan speed
    bool is_bridging = false;               // Special bridging mode
    bool is_external_perimeter = false;     // External surface quality mode
    bool is_support_interface = false;      // Support interface mode
};

// Material-specific flow optimization engine
class MaterialFlowOptimizer {
public:
    explicit MaterialFlowOptimizer(const config::MaterialProfile& material_profile);
    ~MaterialFlowOptimizer() = default;

    // Primary optimization methods
    std::vector<SegmentFlowOptimization> optimize_layer_flow(
        const LayerFlowContext& layer_context);
    
    SegmentFlowOptimization optimize_segment_flow(
        const geometry::PathSegment& segment,
        const FlowAdjustmentParams& adjustment_params,
        const LayerFlowContext& layer_context);

    // Real-time flow adjustments
    void update_real_time_conditions(const FlowAdjustmentParams& params);
    double calculate_optimal_volumetric_flow(
        const geometry::PathSegment& segment, 
        const LayerFlowContext& context);
    
    // Temperature optimization
    double calculate_dynamic_temperature(
        const geometry::PathSegment& segment,
        double base_temperature,
        const LayerFlowContext& context);
    
    // Speed optimization based on material properties
    double calculate_material_optimal_speed(
        const geometry::PathSegment& segment,
        const FlowAdjustmentParams& params);

    // Material-specific feature detection and handling
    bool requires_special_handling(const geometry::PathSegment& segment) const;
    void apply_material_specific_corrections(SegmentFlowOptimization& optimization,
                                           const geometry::PathSegment& segment);

    // Performance and quality metrics
    struct FlowOptimizationMetrics {
        double average_flow_efficiency = 0.0;    // 0-100%
        double temperature_stability_score = 0.0; // 0-100%
        double estimated_quality_improvement = 0.0; // 0-100%
        size_t segments_optimized = 0;
        double optimization_time_ms = 0.0;
        std::unordered_map<std::string, int> optimization_strategies_used;
    };
    
    FlowOptimizationMetrics get_optimization_metrics() const;
    void reset_metrics();

private:
    // Core material profile and optimization state
    config::MaterialProfile material_profile_;
    FlowAdjustmentParams current_conditions_;
    FlowOptimizationMetrics metrics_;
    std::unique_ptr<utils::PerformanceTimer> performance_timer_;

    // Material-specific optimization strategies
    double calculate_viscosity_adjusted_speed(double base_speed, double temperature) const;
    double calculate_pressure_advance_adjustment(const geometry::PathSegment& segment) const;
    double calculate_cooling_requirements(const LayerFlowContext& context) const;
    bool needs_retraction_optimization(const geometry::PathSegment& segment) const;
    
    // Advanced flow calculation methods
    double calculate_cross_sectional_area(const geometry::PathSegment& segment) const;
    double calculate_shear_rate(double volumetric_flow, double nozzle_diameter) const;
    double apply_non_newtonian_correction(double base_viscosity, double shear_rate) const;
    
    // Temperature-dependent material property calculations
    double get_material_viscosity_at_temperature(double temperature) const;
    double get_material_thermal_expansion(double temperature) const;
    double get_material_flow_characteristics(double temperature) const;
    
    // Quality and surface finish optimization
    void optimize_for_surface_finish(SegmentFlowOptimization& optimization,
                                   const geometry::PathSegment& segment);
    void optimize_for_dimensional_accuracy(SegmentFlowOptimization& optimization,
                                         const geometry::PathSegment& segment);
    void optimize_for_layer_adhesion(SegmentFlowOptimization& optimization,
                                   const LayerFlowContext& context);
    
    // Logging and debugging
    void log_optimization_decision(const std::string& decision, 
                                 const geometry::PathSegment& segment,
                                 const SegmentFlowOptimization& result);
};

// Factory class for creating material-specific optimizers
class MaterialFlowOptimizerFactory {
public:
    static std::unique_ptr<MaterialFlowOptimizer> create_optimizer(
        const std::string& material_type,
        const std::string& material_name = "Standard");
    
    static std::vector<std::string> get_supported_materials();
    static bool is_material_supported(const std::string& material_type);
    
    // Advanced material detection and recommendation
    static std::string detect_optimal_material_for_geometry(
        const std::vector<geometry::PathSegment>& segments);
    static config::MaterialProfile get_recommended_profile_for_application(
        const std::string& application_type); // "prototype", "production", "artistic", etc.
};

} // namespace mako::flow