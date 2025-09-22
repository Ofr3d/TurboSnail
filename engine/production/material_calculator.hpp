/**
 * @file material_calculator.hpp
 * @brief Industrial-grade material usage calculator with precise filament prediction and cost estimation
 * @author TurboSnail Production Team
 * @date September 2025
 */

#pragma once

#include <vector>
#include <string>
#include <memory>
#include <map>
#include <unordered_map>
#include <variant>

#include "core/geometry/geometry_types.hpp"
#include "engine/config/material_profile.hpp"
#include "engine/config/print_config.hpp"
#include "engine/production/time_estimator.hpp"

namespace turbo_snail {
namespace production {

/**
 * @brief Material properties for usage calculation
 */
struct MaterialProperties {
    std::string name;
    std::string manufacturer;
    std::string material_type;  // PLA, ABS, PETG, etc.

    // Physical properties
    double density;           // g/cm³
    double filament_diameter; // mm
    double filament_weight;   // g/m (calculated from diameter and density)

    // Cost properties
    double cost_per_kg;      // $/kg
    double cost_per_spool;   // $/spool
    double spool_weight;     // g (typical 1000g)

    // Usage properties
    double flow_rate_multiplier;
    double extrusion_multiplier;
    double packing_efficiency;  // Usually 0.95 for filament

    // Thermal properties for material optimization
    double glass_transition_temp;
    double melting_temp;
    double thermal_expansion_coeff;
};

/**
 * @brief Detailed material usage breakdown
 */
struct MaterialUsageBreakdown {
    // Main model usage
    double total_filament_used_mm;    // mm
    double total_filament_used_cm3;   // cm³
    double total_filament_used_g;     // grams
    double total_filament_used_m;     // meters

    // Component breakdown
    double perimeter_filament_mm;
    double infill_filament_mm;
    double support_filament_mm;
    double skirt_brim_filament_mm;
    double raft_filament_mm;

    // Volume calculations
    double model_volume_cm3;
    double infill_volume_cm3;
    double support_volume_cm3;
    double wasted_volume_cm3;

    // Cost analysis
    double material_cost_usd;
    double support_material_cost_usd;
    double wasted_material_cost_usd;
    double electricity_cost_usd;
    double total_cost_usd;

    // Spool information
    double spool_usage_percent;
    int spools_required;
    double remaining_filament_mm;

    // Efficiency metrics
    double material_efficiency_percent;  // Actual used vs theoretical minimum
    double support_ratio_percent;        // Support material vs total material
    double waste_ratio_percent;          // Wasted material vs total material

    // Layer-by-layer usage
    std::vector<double> layer_filament_mm;
    std::vector<double> layer_filament_g;

    // Multi-material information
    std::map<std::string, MaterialUsageBreakdown> material_breakdowns;
    std::vector<std::string> tool_order;
};

/**
 * @brief Waste factors for realistic estimation
 */
struct WasteFactors {
    // Purge waste
    double purge_length_mm = 50.0;        // Tool change purge
    double startup_purge_mm = 100.0;      // Initial nozzle purge
    double color_change_purge_mm = 150.0; // Color change purge

    // Retraction waste
    double retraction_diameter_mm = 0.4;
    double retraction_multiplier = 1.1;

    // Oozing and stringing
    double oozing_factor = 1.02;          // 2% extra for oozing
    double stringing_factor = 1.01;       // 1% extra for stringing

    // Skirt/brim waste
    double skirt_utilization = 0.5;       // 50% of skirt is usable

    // Failed print buffer
    double failure_buffer_percent = 5.0;  // 5% extra for potential failures

    // Test prints and calibration
    double calibration_waste_percent = 2.0; // 2% for calibration

    // Spool change waste
    double spool_change_waste_mm = 500.0; // Waste per spool change
};

/**
 * @brief Cost calculation parameters
 */
struct CostParameters {
    // Electricity
    double electricity_rate_usd_per_kwh = 0.12;  // $/kWh
    double printer_power_watts = 250;             // Average power consumption
    double heated_bed_power_watts = 150;          // Additional heated bed power

    // Labor
    double labor_rate_usd_per_hour = 15.0;        // Operator labor rate
    double setup_time_minutes = 10.0;             // Setup time per print
    double post_processing_time_minutes = 5.0;   // Post-processing time

    // Maintenance
    double maintenance_cost_per_hour = 2.0;      // Maintenance allocation
    double nozzle_cost_usd = 5.0;                 // Nozzle replacement cost
    double nozzle_lifespan_hours = 500.0;         // Nozzle lifespan

    // Overhead
    double overhead_percent = 20.0;               // Overhead costs
};

/**
 * @brief Industrial-grade material usage calculator
 *
 * Features:
 * - Precise filament usage prediction with physics-based calculations
 * - Multi-material support with tool change optimization
 * - Comprehensive cost analysis including hidden costs
 * - Waste factor optimization and reduction suggestions
 * - Real-time usage tracking and adjustment
 * - Batch material planning and inventory management
 */
class MaterialCalculator {
public:
    MaterialCalculator();
    ~MaterialCalculator() = default;

    /**
     * @brief Calculate material usage from G-code
     * @param gcode G-code to analyze
     * @param material Material properties
     * @param waste_factors Waste calculation factors
     * @param cost_params Cost calculation parameters
     * @return Detailed material usage breakdown
     */
    MaterialUsageBreakdown calculate_usage(const std::string& gcode,
                                          const MaterialProperties& material,
                                          const WasteFactors& waste_factors = WasteFactors(),
                                          const CostParameters& cost_params = CostParameters());

    /**
     * @brief Calculate usage from sliced contours (bypassing G-code generation)
     * @param layer_contours Sliced layer contours
     * @param layer_heights Layer Z-heights
     * @param print_settings Print configuration
     * @param material Material properties
     * @param waste_factors Waste calculation factors
     * @return Material usage breakdown
     */
    MaterialUsageBreakdown calculate_from_contours(const std::vector<geometry::Polygons>& layer_contours,
                                                 const std::vector<double>& layer_heights,
                                                 const config::PrintConfig& print_settings,
                                                 const MaterialProperties& material,
                                                 const WasteFactors& waste_factors = WasteFactors());

    /**
     * @brief Calculate multi-material usage
     * @param material_assignments Map of layer/material assignments
     * @param materials Material properties for each material
     * @param print_time Total print time for cost calculation
     * @return Multi-material usage breakdown
     */
    MaterialUsageBreakdown calculate_multi_material_usage(
        const std::map<size_t, std::string>& material_assignments,
        const std::map<std::string, MaterialProperties>& materials,
        double print_time_hours = 0.0);

    /**
     * @brief Optimize material usage with waste reduction strategies
     * @param original_breakdown Original usage breakdown
     * @param optimization_level Optimization level (0-10)
     * @return Optimized usage breakdown with recommendations
     */
    MaterialUsageBreakdown optimize_usage(const MaterialUsageBreakdown& original_breakdown,
                                         int optimization_level = 5);

    /**
     * @brief Generate cost optimization suggestions
     * @param breakdown Current usage breakdown
     * @param target_cost Target cost constraint
     * @return Optimization suggestions with potential savings
     */
    std::vector<std::string> generate_cost_optimization_suggestions(
        const MaterialUsageBreakdown& breakdown,
        double target_cost_usd = 0.0);

    /**
     * @brief Calculate spool requirements for batch printing
     * @param models List of models to print
     * @param quantities Quantity of each model
     * @param material Material properties
     * @return Spool planning information
     */
    struct SpoolPlan {
        std::vector<int> spools_needed;
        double total_filament_mm;
        double total_cost_usd;
        std::map<int, double> spool_utilization;
        std::vector<std::string> recommendations;
    };

    SpoolPlan plan_spool_requirements(
        const std::vector<std::string>& models,
        const std::vector<int>& quantities,
        const MaterialProperties& material);

    /**
     * @brief Track real-time material usage during printing
     * @param current_layer Current layer being printed
     * @param estimated_usage Estimated total usage
     * @param actual_extrusion Actual extrusion amount so far
     * @return Updated usage prediction
     */
    MaterialUsageBreakdown update_real_time_usage(size_t current_layer,
                                                  const MaterialUsageBreakdown& estimated_usage,
                                                  double actual_extrusion_mm);

    /**
     * @brief Add custom material to database
     */
    void add_material(const MaterialProperties& material);

    /**
     * @brief Get material from database
     */
    MaterialProperties get_material(const std::string& name) const;

    /**
     * @brief Calculate material compatibility score
     * @param model_properties Model characteristics
     * @param material_candidate Material to evaluate
     * @return Compatibility score (0-100)
     */
    double calculate_material_compatibility(
        const std::map<std::string, double>& model_properties,
        const MaterialProperties& material_candidate) const;

    /**
     * @brief Generate material usage report
     * @param breakdown Material usage breakdown
     * @return Formatted report string
     */
    std::string generate_usage_report(const MaterialUsageBreakdown& breakdown) const;

    /**
     * @brief Set progress callback for long operations
     */
    void set_progress_callback(std::function<void(double)> callback);

private:
    std::map<std::string, MaterialProperties> material_database_;
    std::function<void(double)> progress_callback_;

    // Core calculation methods
    void analyze_gcode_extrusion(const std::string& gcode,
                                const MaterialProperties& material,
                                MaterialUsageBreakdown& breakdown);

    void analyze_contour_extrusion(const std::vector<geometry::Polygons>& layer_contours,
                                  const std::vector<double>& layer_heights,
                                  const config::PrintConfig& settings,
                                  const MaterialProperties& material,
                                  MaterialUsageBreakdown& breakdown);

    // Volume and length calculations
    double calculate_extrusion_length(double volume_cm3,
                                     const MaterialProperties& material,
                                     double extrusion_multiplier = 1.0) const;

    double calculate_extrusion_volume(const geometry::Polygons& contours,
                                      double layer_height,
                                      double line_width,
                                      int perimeter_count,
                                      double infill_density) const;

    // Cost calculations
    void calculate_costs(const MaterialUsageBreakdown& usage,
                        const CostParameters& params,
                        MaterialUsageBreakdown& breakdown);

    // Waste calculations
    void apply_waste_factors(const MaterialUsageBreakdown& base_usage,
                           const WasteFactors& factors,
                           MaterialUsageBreakdown& breakdown);

    // Optimization methods
    std::vector<std::string> generate_waste_reduction_suggestions(
        const MaterialUsageBreakdown& breakdown);

    // Multi-material handling
    void calculate_tool_change_waste(const std::map<size_t, std::string>& assignments,
                                    const WasteFactors& factors,
                                    MaterialUsageBreakdown& breakdown);

    // Real-time tracking
    double calculate_usage_adjustment_factor(double estimated, double actual) const;

    // Utility methods
    double calculate_filament_weight_per_meter(const MaterialProperties& material) const;
    double calculate_filament_cross_section_area(const MaterialProperties& material) const;
    void update_progress(double progress);

    // Validation
    bool validate_material_properties(const MaterialProperties& material, std::string& error) const;
    bool validate_cost_parameters(const CostParameters& params, std::string& error) const;
};

/**
 * @brief Predefined material database
 */
namespace materials {
    MaterialProperties create_pla_standard();
    MaterialProperties create_pla_plus();
    MaterialProperties create_abs_standard();
    MaterialProperties create_petg_standard();
    MaterialProperties create_tpu_flexible();
    MaterialProperties create_carbon_fiber();
    MaterialProperties create_wood_fill();
    MaterialProperties create_metal_fill();
}

} // namespace production
} // namespace turbo_snail