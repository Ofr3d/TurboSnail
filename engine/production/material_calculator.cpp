/**
 * @file material_calculator.cpp
 * @brief Implementation of industrial-grade material usage calculator
 */

#include "material_calculator.hpp"
#include <algorithm>
#include <cmath>
#include <sstream>
#include <regex>
#include <numeric>
#include <iomanip>

#include "utils/logging.hpp"
#include "utils/error_handling.hpp"

namespace turbo_snail {
namespace production {

MaterialCalculator::MaterialCalculator() {
    // Initialize with common materials
    material_database_["PLA Standard"] = materials::create_pla_standard();
    material_database_["PLA+"] = materials::create_pla_plus();
    material_database_["ABS Standard"] = materials::create_abs_standard();
    material_database_["PETG Standard"] = materials::create_petg_standard();
    material_database_["TPU Flexible"] = materials::create_tpu_flexible();
}

MaterialUsageBreakdown MaterialCalculator::calculate_usage(const std::string& gcode,
                                                          const MaterialProperties& material,
                                                          const WasteFactors& waste_factors,
                                                          const CostParameters& cost_params) {
    MaterialUsageBreakdown breakdown;

    // Validate inputs
    std::string validation_error;
    if (!validate_material_properties(material, validation_error)) {
        auto error_info = utils::error_builders::slicing_error(
            "Material Calculation", "Invalid material properties: " + validation_error);
        utils::ErrorHandler::instance().report_error(error_info);
        return breakdown;
    }

    // Analyze G-code extrusion commands
    analyze_gcode_extrusion(gcode, material, breakdown);

    // Apply waste factors
    apply_waste_factors(breakdown, waste_factors, breakdown);

    // Calculate costs
    calculate_costs(breakdown, cost_params, breakdown);

    // Calculate efficiency metrics
    breakdown.material_efficiency_percent = (breakdown.model_volume_cm3 / breakdown.total_filament_used_cm3) * 100.0;
    breakdown.support_ratio_percent = (breakdown.support_volume_cm3 / breakdown.total_filament_used_cm3) * 100.0;
    breakdown.waste_ratio_percent = (breakdown.wasted_volume_cm3 / breakdown.total_filament_used_cm3) * 100.0;

    return breakdown;
}

MaterialUsageBreakdown MaterialCalculator::calculate_from_contours(const std::vector<geometry::Polygons>& layer_contours,
                                                                  const std::vector<double>& layer_heights,
                                                                  const config::PrintConfig& print_settings,
                                                                  const MaterialProperties& material,
                                                                  const WasteFactors& waste_factors) {
    MaterialUsageBreakdown breakdown;

    // Initialize layer usage vectors
    breakdown.layer_filament_mm.resize(layer_contours.size());
    breakdown.layer_filament_g.resize(layer_contours.size());

    // Analyze each layer
    for (size_t i = 0; i < layer_contours.size(); ++i) {
        update_progress(static_cast<double>(i) / layer_contours.size());

        const auto& contours = layer_contours[i];
        double layer_volume = calculate_extrusion_volume(
            contours, layer_heights[i], print_settings.line_width,
            print_settings.perimeter_count, print_settings.infill_density);

        // Calculate filament length for this layer
        double layer_filament_mm = calculate_extrusion_length(
            layer_volume, material, material.extrusion_multiplier);

        breakdown.layer_filament_mm[i] = layer_filament_mm;
        breakdown.layer_filament_g[i] = layer_filament_mm * calculate_filament_weight_per_meter(material) / 1000.0;

        // Add to totals
        breakdown.total_filament_used_mm += layer_filament_mm;
        breakdown.total_filament_used_cm3 += layer_volume;

        // Categorize usage (simplified)
        if (i == 0) {
            breakdown.first_layer_filament_mm += layer_filament_mm;
        } else if (i < 3) {
            breakdown.perimeter_filament_mm += layer_filament_mm * 0.7;  // Assume 70% perimeter
            breakdown.infill_filament_mm += layer_filament_mm * 0.3;   // Assume 30% infill
        } else {
            breakdown.perimeter_filament_mm += layer_filament_mm * 0.4;  // Assume 40% perimeter
            breakdown.infill_filament_mm += layer_filament_mm * 0.6;   // Assume 60% infill
        }
    }

    // Apply waste factors
    apply_waste_factors(breakdown, waste_factors, breakdown);

    // Convert to other units
    breakdown.total_filament_used_g = breakdown.total_filament_used_mm * calculate_filament_weight_per_meter(material) / 1000.0;
    breakdown.total_filament_used_m = breakdown.total_filament_used_mm / 1000.0;
    breakdown.total_filament_used_cm3 = breakdown.total_filament_used_mm * calculate_filament_cross_section_area(material) / 100.0;

    // Calculate spool requirements
    double spool_capacity_mm = material.spool_weight / calculate_filament_weight_per_meter(material) * 1000.0;
    breakdown.spool_usage_percent = (breakdown.total_filament_used_mm / spool_capacity_mm) * 100.0;
    breakdown.spools_required = static_cast<int>(std::ceil(breakdown.spool_usage_percent / 100.0));
    breakdown.remaining_filament_mm = std::max(0.0, spool_capacity_mm - (breakdown.total_filament_used_mm % spool_capacity_mm));

    return breakdown;
}

void MaterialCalculator::analyze_gcode_extrusion(const std::string& gcode,
                                               const MaterialProperties& material,
                                               MaterialUsageBreakdown& breakdown) {
    std::istringstream stream(gcode);
    std::string line;

    double current_e = 0.0;
    double total_extrusion = 0.0;
    std::vector<double> extrusion_moves;

    while (std::getline(stream, line)) {
        if (line.empty() || line[0] == ';') continue;

        // Parse G-code extrusion commands
        if (line.substr(0, 2) == "G1" || line.substr(0, 2) == "G0") {
            std::regex extrude_regex("E([+-]?\\d*\\.?\\d+)");
            std::smatch match;

            if (std::regex_search(line, match, extrude_regex)) {
                double extrusion_amount = std::stod(match[1].str());
                if (extrusion_amount > current_e) {
                    double extrusion_delta = extrusion_amount - current_e;
                    total_extrusion += extrusion_delta;
                    extrusion_moves.push_back(extrusion_delta);
                    current_e = extrusion_amount;
                }
            }
        }
    }

    // Convert extrusion amounts to filament length
    breakdown.total_filament_used_mm = total_extrusion;
    breakdown.total_filament_used_m = total_extrusion / 1000.0;

    // Calculate weight and volume
    breakdown.total_filament_used_g = breakdown.total_filament_used_mm * calculate_filament_weight_per_meter(material) / 1000.0;
    breakdown.total_filament_used_cm3 = breakdown.total_filament_used_mm * calculate_filament_cross_section_area(material) / 100.0;

    // Calculate model volume (approximate from extrusion)
    breakdown.model_volume_cm3 = breakdown.total_filament_used_cm3 * material.packing_efficiency;

    // Estimate usage categories (simplified analysis)
    double perimeter_ratio = 0.4;  // 40% perimeter (typical)
    double infill_ratio = 0.5;     // 50% infill
    double support_ratio = 0.1;    // 10% support

    breakdown.perimeter_filament_mm = breakdown.total_filament_used_mm * perimeter_ratio;
    breakdown.infill_filament_mm = breakdown.total_filament_used_mm * infill_ratio;
    breakdown.support_filament_mm = breakdown.total_filament_used_mm * support_ratio;
}

double MaterialCalculator::calculate_extrusion_length(double volume_cm3,
                                                     const MaterialProperties& material,
                                                     double extrusion_multiplier) const {
    // Calculate required filament length for given volume
    double cross_section_area_cm2 = calculate_filament_cross_section_area(material) / 100.0;  // mm² to cm²
    double length_cm = volume_cm3 / (cross_section_area_cm2 * extrusion_multiplier);
    return length_cm * 10.0;  // cm to mm
}

double MaterialCalculator::calculate_extrusion_volume(const geometry::Polygons& contours,
                                                   double layer_height,
                                                   double line_width,
                                                   int perimeter_count,
                                                   double infill_density) const {
    if (contours.empty()) return 0.0;

    // Calculate bounding box area
    double min_x = std::numeric_limits<double>::max();
    double max_x = std::numeric_limits<double>::lowest();
    double min_y = std::numeric_limits<double>::max();
    double max_y = std::numeric_limits<double>::lowest();

    for (const auto& polygon : contours) {
        for (const auto& point : polygon.points) {
            min_x = std::min(min_x, point.x);
            max_x = std::max(max_x, point.x);
            min_y = std::min(min_y, point.y);
            max_y = std::max(max_y, point.y);
        }
    }

    double bbox_area = (max_x - min_x) * (max_y - min_y);

    // Calculate perimeter volume
    double perimeter_length = 0.0;
    for (const auto& polygon : contours) {
        perimeter_length += polygon.perimeter();
    }
    double perimeter_volume = perimeter_length * line_width * layer_height * perimeter_count;

    // Calculate infill volume
    double infill_volume = bbox_area * infill_density * layer_height;

    return perimeter_volume + infill_volume;
}

void MaterialCalculator::apply_waste_factors(const MaterialUsageBreakdown& base_usage,
                                            const WasteFactors& factors,
                                            MaterialUsageBreakdown& breakdown) {
    double waste_multiplier = 1.0;

    // Apply individual waste factors
    waste_multiplier *= factors.oozing_factor;
    waste_multiplier *= factors.stringing_factor;
    waste_multiplier *= (1.0 + factors.failure_buffer_percent / 100.0);
    waste_multiplier *= (1.0 + factors.calibration_waste_percent / 100.0);

    // Add fixed waste amounts
    double fixed_waste_mm = factors.startup_purge_mm;
    fixed_waste_mm += factors.purge_length_mm * breakdown.tool_order.size();  // Tool change purges

    // Apply waste multiplier
    breakdown.total_filament_used_mm = base_usage.total_filament_used_mm * waste_multiplier + fixed_waste_mm;

    // Calculate wasted volume
    breakdown.wasted_volume_cm3 = breakdown.total_filament_used_mm - base_usage.total_filament_used_mm;
    breakdown.wasted_volume_cm3 *= calculate_filament_cross_section_area(material_database_["PLA Standard"]) / 100.0;  // Approximate

    // Update other quantities
    breakdown.total_filament_used_g = breakdown.total_filament_used_mm * calculate_filament_weight_per_meter(material_database_["PLA Standard"]) / 1000.0;
    breakdown.total_filament_used_m = breakdown.total_filament_used_mm / 1000.0;
    breakdown.total_filament_used_cm3 = breakdown.total_filament_used_mm * calculate_filament_cross_section_area(material_database_["PLA Standard"]) / 100.0;
}

void MaterialCalculator::calculate_costs(const MaterialUsageBreakdown& usage,
                                        const CostParameters& params,
                                        MaterialUsageBreakdown& breakdown) {
    // Material cost
    double material_kg = usage.total_filament_used_g / 1000.0;
    breakdown.material_cost_usd = material_kg * params.maintenance_cost_per_hour;  // Placeholder

    // Support material cost (assuming same material cost)
    breakdown.support_material_cost_usd = (usage.support_filament_mm / usage.total_filament_used_mm) * breakdown.material_cost_usd;

    // Wasted material cost
    breakdown.wasted_material_cost_usd = (usage.wasted_volume_cm3 / usage.total_filament_used_cm3) * breakdown.material_cost_usd;

    // Electricity cost (based on print time)
    double print_time_hours = usage.total_filament_used_mm / (50.0 * 60.0);  // Rough estimate: 50mm/s for 1 hour
    double electricity_kwh = (params.printer_power_watts + params.heated_bed_power_watts) * print_time_hours / 1000.0;
    breakdown.electricity_cost_usd = electricity_kwh * params.electricity_rate_usd_per_kwh;

    // Labor cost
    double labor_hours = (params.setup_time_minutes + params.post_processing_time_minutes) / 60.0;
    double labor_cost = labor_hours * params.labor_rate_usd_per_hour;

    // Maintenance cost
    double maintenance_cost = (print_time_hours / params.nozzle_lifespan_hours) * params.nozzle_cost_usd;

    // Total cost
    breakdown.total_cost_usd = breakdown.material_cost_usd +
                               breakdown.support_material_cost_usd +
                               breakdown.wasted_material_cost_usd +
                               breakdown.electricity_cost_usd +
                               labor_cost +
                               maintenance_cost;

    // Apply overhead
    breakdown.total_cost_usd *= (1.0 + params.overhead_percent / 100.0);
}

double MaterialCalculator::calculate_filament_weight_per_meter(const MaterialProperties& material) const {
    // Weight per meter = cross-sectional area × length × density
    double radius_mm = material.filament_diameter / 2.0;
    double cross_section_area_mm2 = M_PI * radius_mm * radius_mm;  // mm²
    double volume_per_m_cm3 = cross_section_area_mm2 * 1000.0 / 1000.0;  // cm³ per meter
    return volume_per_m_cm3 * material.density;  // grams per meter
}

double MaterialCalculator::calculate_filament_cross_section_area(const MaterialProperties& material) const {
    double radius_mm = material.filament_diameter / 2.0;
    return M_PI * radius_mm * radius_mm;  // mm²
}

MaterialUsageBreakdown MaterialCalculator::optimize_usage(const MaterialUsageBreakdown& original_breakdown,
                                                         int optimization_level) {
    MaterialUsageBreakdown optimized = original_breakdown;

    if (optimization_level <= 0) return optimized;

    // Apply optimization strategies based on level
    double waste_reduction_factor = std::min(0.3, optimization_level * 0.05);  // Max 30% reduction

    // Reduce waste factors
    optimized.wasted_volume_cm3 *= (1.0 - waste_reduction_factor);
    optimized.total_filament_used_mm -= (original_breakdown.wasted_volume_cm3 * waste_reduction_factor);

    // Recalculate costs
    optimized.material_cost_usd = (optimized.total_filament_used_mm / original_breakdown.total_filament_used_mm) * original_breakdown.material_cost_usd;
    optimized.total_cost_usd = (optimized.total_filament_used_mm / original_breakdown.total_filament_used_mm) * original_breakdown.total_cost_usd;

    return optimized;
}

std::vector<std::string> MaterialCalculator::generate_cost_optimization_suggestions(
    const MaterialUsageBreakdown& breakdown,
    double target_cost_usd) {
    std::vector<std::string> suggestions;

    if (breakdown.total_cost_usd <= 0.0) return suggestions;

    double current_cost = breakdown.total_cost_usd;
    double material_ratio = breakdown.material_cost_usd / current_cost;
    double waste_ratio = breakdown.wasted_material_cost_usd / current_cost;

    // Material cost optimization
    if (material_ratio > 0.7) {
        suggestions.push_back("Consider switching to a less expensive material - could save up to 30%");
        suggestions.push_back("Optimize infill density - reducing from 20% to 15% could save 5-10%");
    }

    // Waste reduction suggestions
    if (waste_ratio > 0.1) {
        suggestions.push_back("High waste detected - optimize support structures to reduce waste");
        suggestions.push_back("Enable print recovery features to minimize failed print waste");
    }

    // Print optimization
    if (breakdown.support_ratio_percent > 15) {
        suggestions.push_back("Consider model orientation to reduce support requirements");
    }

    // Target-based suggestions
    if (target_cost_usd > 0.0 && current_cost > target_cost_usd) {
        double needed_reduction = (current_cost - target_cost_usd) / current_cost * 100.0;
        suggestions.push_back("Need " + std::to_string(static_cast<int>(needed_reduction)) + "% cost reduction to meet target");
        suggestions.push_back("Consider draft quality settings to reduce print time and material usage");
    }

    return suggestions;
}

void MaterialCalculator::update_progress(double progress) {
    if (progress_callback_) {
        progress_callback_(progress);
    }
}

bool MaterialCalculator::validate_material_properties(const MaterialProperties& material, std::string& error) const {
    if (material.density <= 0.0) {
        error = "Material density must be positive";
        return false;
    }
    if (material.filament_diameter <= 0.0 || material.filament_diameter > 4.0) {
        error = "Filament diameter must be between 0 and 4mm";
        return false;
    }
    if (material.cost_per_kg <= 0.0) {
        error = "Material cost per kg must be positive";
        return false;
    }
    return true;
}

// Predefined material implementations
namespace materials {

MaterialProperties create_pla_standard() {
    MaterialProperties material;
    material.name = "PLA Standard";
    material.manufacturer = "Generic";
    material.material_type = "PLA";
    material.density = 1.24;  // g/cm³
    material.filament_diameter = 1.75;  // mm
    material.cost_per_kg = 25.0;  // $/kg
    material.cost_per_spool = 25.0;  // $/spool (1kg)
    material.spool_weight = 1000.0;  // g
    material.flow_rate_multiplier = 1.0;
    material.extrusion_multiplier = 1.0;
    material.packing_efficiency = 0.95;
    material.glass_transition_temp = 60.0;  // °C
    material.melting_temp = 180.0;  // °C
    material.thermal_expansion_coeff = 68e-6;  // /°C
    return material;
}

MaterialProperties create_pla_plus() {
    MaterialProperties material = create_pla_standard();
    material.name = "PLA+";
    material.density = 1.27;
    material.cost_per_kg = 35.0;
    material.cost_per_spool = 35.0;
    material.glass_transition_temp = 65.0;
    return material;
}

MaterialProperties create_abs_standard() {
    MaterialProperties material;
    material.name = "ABS Standard";
    material.manufacturer = "Generic";
    material.material_type = "ABS";
    material.density = 1.04;
    material.filament_diameter = 1.75;
    material.cost_per_kg = 30.0;
    material.cost_per_spool = 30.0;
    material.spool_weight = 1000.0;
    material.flow_rate_multiplier = 1.05;
    material.extrusion_multiplier = 1.02;
    material.packing_efficiency = 0.93;
    material.glass_transition_temp = 105.0;
    material.melting_temp = 220.0;
    material.thermal_expansion_coeff = 90e-6;
    return material;
}

MaterialProperties create_petg_standard() {
    MaterialProperties material;
    material.name = "PETG Standard";
    material.manufacturer = "Generic";
    material.material_type = "PETG";
    material.density = 1.27;
    material.filament_diameter = 1.75;
    material.cost_per_kg = 32.0;
    material.cost_per_spool = 32.0;
    material.spool_weight = 1000.0;
    material.flow_rate_multiplier = 1.02;
    material.extrusion_multiplier = 1.0;
    material.packing_efficiency = 0.94;
    material.glass_transition_temp = 80.0;
    material.melting_temp = 230.0;
    material.thermal_expansion_coeff = 65e-6;
    return material;
}

MaterialProperties create_tpu_flexible() {
    MaterialProperties material;
    material.name = "TPU Flexible";
    material.manufacturer = "Generic";
    material.material_type = "TPU";
    material.density = 1.20;
    material.filament_diameter = 1.75;
    material.cost_per_kg = 45.0;
    material.cost_per_spool = 45.0;
    material.spool_weight = 1000.0;
    material.flow_rate_multiplier = 1.15;
    material.extrusion_multiplier = 1.1;
    material.packing_efficiency = 0.90;
    material.glass_transition_temp = -50.0;
    material.melting_temp = 210.0;
    material.thermal_expansion_coeff = 150e-6;
    return material;
}

} // namespace materials

} // namespace production
} // namespace turbo_snail