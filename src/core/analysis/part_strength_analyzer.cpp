#include "part_strength_analyzer.hpp"
#include "../../utils/logging.hpp"
#include <cmath>
#include <algorithm>

namespace turbo_snail::analysis {

std::map<std::string, MaterialProperties> PartStrengthAnalyzer::material_database_;
std::map<std::string, InfillPatternProperties> PartStrengthAnalyzer::infill_database_;

PartStrengthMetrics PartStrengthAnalyzer::calculate_infill_strength_impact(
    double infill_percentage,
    int wall_lines,
    const std::string& infill_pattern,
    const std::string& material_type) {
    
    utils::Logger::instance().info("Calculating strength impact: " + std::to_string(infill_percentage) + 
                                 "% " + infill_pattern + " infill, " + std::to_string(wall_lines) + " walls");
    
    if (material_database_.empty()) {
        initialize_material_database();
    }
    if (infill_database_.empty()) {
        initialize_infill_database();
    }
    
    auto material = get_material_properties(material_type);
    auto pattern = get_infill_pattern_properties(infill_pattern);
    
    PartStrengthMetrics metrics;
    
    // Calculate wall contribution to strength
    double wall_contribution = calculate_wall_contribution(wall_lines, material);
    
    // Calculate infill contribution based on pattern and percentage
    double infill_contribution = calculate_infill_contribution(infill_percentage, infill_pattern, material);
    
    // Combined strength calculation
    metrics.wall_strength = wall_contribution;
    metrics.infill_contribution = (infill_contribution / (wall_contribution + infill_contribution)) * 100.0;
    
    // Overall strength is weighted combination
    double wall_weight = 0.7; // Walls contribute more to strength
    double infill_weight = 0.3;
    metrics.overall_strength_rating = (wall_contribution * wall_weight + infill_contribution * infill_weight);
    
    // Convert to 0-10 scale
    metrics.overall_strength_rating = std::min(10.0, metrics.overall_strength_rating / 10.0);
    
    // Calculate directional strengths
    metrics.strength_x = metrics.overall_strength_rating * material.tensile_strength * pattern.isotropy;
    metrics.strength_y = metrics.overall_strength_rating * material.tensile_strength * pattern.isotropy;
    metrics.strength_z = metrics.overall_strength_rating * material.tensile_strength * material.layer_adhesion_factor * 0.6; // Z is weaker
    
    // Specific failure modes
    metrics.tensile_strength = metrics.strength_x; // Assume X is primary direction
    metrics.compression_strength = metrics.overall_strength_rating * material.tensile_strength * pattern.compression_resistance;
    metrics.shear_strength = metrics.overall_strength_rating * material.tensile_strength * 0.5; // Shear typically 50% of tensile
    
    // Interlayer strength (critical for FDM)
    metrics.interlayer_strength = material.tensile_strength * material.layer_adhesion_factor * (infill_percentage / 100.0);
    
    // Material efficiency calculations
    double material_usage = (infill_percentage / 100.0) * pattern.material_usage_factor + (wall_lines * 0.1);
    metrics.material_efficiency = metrics.overall_strength_rating / material_usage;
    
    utils::Logger::instance().info("Strength analysis complete:");
    utils::Logger::instance().info("  Overall rating: " + std::to_string(metrics.overall_strength_rating) + "/10");
    utils::Logger::instance().info("  Wall contribution: " + std::to_string(wall_contribution) + " MPa");
    utils::Logger::instance().info("  Infill contribution: " + std::to_string(metrics.infill_contribution) + "%");
    utils::Logger::instance().info("  Material efficiency: " + std::to_string(metrics.material_efficiency));
    
    return metrics;
}

PartStrengthMetrics PartStrengthAnalyzer::calculate_wall_strength_contribution(
    int wall_count,
    double wall_thickness,
    const std::string& material_type,
    double part_geometry_factor) {
    
    auto material = get_material_properties(material_type);
    
    PartStrengthMetrics metrics;
    
    // Wall strength scales with number of walls, but with diminishing returns
    double wall_strength_base = material.tensile_strength * material.layer_adhesion_factor;
    
    // Each additional wall adds strength, but less than the previous
    double wall_multiplier = 1.0;
    for (int i = 1; i < wall_count; ++i) {
        wall_multiplier += (1.0 / (i + 1)); // Diminishing returns: 1, 0.5, 0.33, 0.25, ...
    }
    
    metrics.wall_strength = wall_strength_base * wall_multiplier * part_geometry_factor;
    
    // Overall strength rating based on wall count
    metrics.overall_strength_rating = std::min(10.0, wall_multiplier * 2.0); // Scale to 0-10
    
    // Fill in other metrics
    metrics.tensile_strength = metrics.wall_strength;
    metrics.compression_strength = metrics.wall_strength * 1.2; // Walls good in compression
    metrics.strength_x = metrics.wall_strength;
    metrics.strength_y = metrics.wall_strength;
    metrics.strength_z = metrics.wall_strength * material.layer_adhesion_factor;
    
    utils::Logger::instance().info("Wall strength analysis: " + std::to_string(wall_count) + 
                                 " walls = " + std::to_string(metrics.wall_strength) + " MPa");
    
    return metrics;
}

MaterialProperties PartStrengthAnalyzer::get_material_properties(const std::string& material_type) {
    if (material_database_.empty()) {
        initialize_material_database();
    }
    
    auto it = material_database_.find(material_type);
    if (it != material_database_.end()) {
        return it->second;
    }
    
    // Return PLA as default
    utils::Logger::instance().warn("Material '" + material_type + "' not found, using PLA defaults");
    return material_database_["PLA"];
}

InfillPatternProperties PartStrengthAnalyzer::get_infill_pattern_properties(const std::string& pattern) {
    if (infill_database_.empty()) {
        initialize_infill_database();
    }
    
    auto it = infill_database_.find(pattern);
    if (it != infill_database_.end()) {
        return it->second;
    }
    
    // Return grid as default
    utils::Logger::instance().warn("Infill pattern '" + pattern + "' not found, using grid defaults");
    return infill_database_["grid"];
}

double PartStrengthAnalyzer::calculate_optimal_infill_percentage(
    double target_strength_mpa,
    int wall_count,
    const std::string& material_type,
    const std::string& load_type) {
    
    auto material = get_material_properties(material_type);
    double wall_strength = calculate_wall_contribution(wall_count, material);
    
    // If walls alone provide enough strength, minimal infill needed
    if (wall_strength >= target_strength_mpa) {
        return 5.0; // Minimal infill for layer bridging
    }
    
    // Calculate required infill contribution
    double required_infill_strength = target_strength_mpa - wall_strength;
    
    // Estimate infill percentage needed (simplified model)
    double base_infill_strength = material.tensile_strength * 0.3; // 30% efficiency
    double required_percentage = (required_infill_strength / base_infill_strength) * 100.0;
    
    // Apply load type modifiers
    if (load_type == "structural") {
        required_percentage *= 1.5; // Higher safety factor
    } else if (load_type == "prototype") {
        required_percentage *= 0.7; // Lower requirements
    }
    
    // Clamp to reasonable range
    required_percentage = std::max(5.0, std::min(100.0, required_percentage));
    
    utils::Logger::instance().info("Optimal infill for " + std::to_string(target_strength_mpa) + 
                                 " MPa target: " + std::to_string(required_percentage) + "%");
    
    return required_percentage;
}

// Private helper methods
double PartStrengthAnalyzer::calculate_wall_contribution(int wall_count, const MaterialProperties& material) {
    double base_strength = material.tensile_strength * material.layer_adhesion_factor;
    
    // Each wall adds strength with diminishing returns
    double total_strength = 0.0;
    for (int i = 0; i < wall_count; ++i) {
        total_strength += base_strength * (1.0 / (1.0 + i * 0.3)); // Diminishing returns
    }
    
    return total_strength;
}

double PartStrengthAnalyzer::calculate_infill_contribution(double percentage, const std::string& pattern, const MaterialProperties& material) {
    auto pattern_props = get_infill_pattern_properties(pattern);
    
    // Base infill strength calculation
    double infill_strength = (percentage / 100.0) * material.tensile_strength * 
                            material.infill_adhesion_factor * pattern_props.structural_efficiency;
    
    return infill_strength;
}

void PartStrengthAnalyzer::initialize_material_database() {
    utils::Logger::instance().info("Initializing material properties database");
    
    // PLA properties
    MaterialProperties pla;
    pla.name = "PLA";
    pla.tensile_strength = 50.0;
    pla.yield_strength = 40.0;
    pla.elastic_modulus = 3500.0;
    pla.elongation_at_break = 6.0;
    pla.layer_adhesion_factor = 0.85;
    pla.infill_adhesion_factor = 0.90;
    
    // ABS properties
    MaterialProperties abs;
    abs.name = "ABS";
    abs.tensile_strength = 40.0;
    abs.yield_strength = 35.0;
    abs.elastic_modulus = 2300.0;
    abs.elongation_at_break = 25.0;
    abs.layer_adhesion_factor = 0.80;
    abs.infill_adhesion_factor = 0.85;
    
    // PETG properties
    MaterialProperties petg;
    petg.name = "PETG";
    petg.tensile_strength = 50.0;
    petg.yield_strength = 45.0;
    petg.elastic_modulus = 2100.0;
    petg.elongation_at_break = 110.0;
    petg.layer_adhesion_factor = 0.90;
    petg.infill_adhesion_factor = 0.95;
    
    material_database_["PLA"] = pla;
    material_database_["ABS"] = abs;
    material_database_["PETG"] = petg;
    
    utils::Logger::instance().info("Loaded " + std::to_string(material_database_.size()) + " material profiles");
}

void PartStrengthAnalyzer::initialize_infill_database() {
    utils::Logger::instance().info("Initializing infill pattern properties database");
    
    // Grid infill
    InfillPatternProperties grid;
    grid.name = "grid";
    grid.structural_efficiency = 1.0;
    grid.compression_resistance = 1.0;
    grid.torsion_resistance = 0.8;
    grid.isotropy = 0.9;
    grid.print_speed_factor = 1.0;
    grid.material_usage_factor = 1.0;
    
    // Honeycomb infill
    InfillPatternProperties honeycomb;
    honeycomb.name = "honeycomb";
    honeycomb.structural_efficiency = 1.3;
    honeycomb.compression_resistance = 1.4;
    honeycomb.torsion_resistance = 1.1;
    honeycomb.isotropy = 0.95;
    honeycomb.print_speed_factor = 0.8;
    honeycomb.material_usage_factor = 0.9;
    
    // Gyroid infill
    InfillPatternProperties gyroid;
    gyroid.name = "gyroid";
    gyroid.structural_efficiency = 1.2;
    gyroid.compression_resistance = 1.2;
    gyroid.torsion_resistance = 1.3;
    gyroid.isotropy = 1.0;
    gyroid.print_speed_factor = 0.7;
    gyroid.material_usage_factor = 0.95;
    
    infill_database_["grid"] = grid;
    infill_database_["honeycomb"] = honeycomb;
    infill_database_["gyroid"] = gyroid;
    
    utils::Logger::instance().info("Loaded " + std::to_string(infill_database_.size()) + " infill patterns");
}

// Namespace utility functions
namespace strength_ui_utils {

double convert_to_star_rating(const PartStrengthMetrics& metrics) {
    // Convert 0-10 strength rating to 1-5 stars
    return std::max(1.0, std::min(5.0, metrics.overall_strength_rating * 0.5));
}

std::string get_strength_color(double strength_value, double max_value) {
    double ratio = strength_value / max_value;
    
    if (ratio < 0.3) return "#FF4444"; // Red - weak
    if (ratio < 0.6) return "#FFA500"; // Orange - moderate  
    if (ratio < 0.8) return "#FFFF00"; // Yellow - good
    return "#00FF00"; // Green - strong
}

InfillRecommendation get_infill_recommendation(
    const std::string& use_case,
    const std::string& material_type,
    const std::string& part_geometry) {
    
    InfillRecommendation rec;
    
    if (use_case == "prototype") {
        rec.recommended_percentage = 10.0;
        rec.reasoning = "Minimal infill for prototyping - focuses on speed and material savings";
        rec.strength_rating = "Basic";
        rec.weight_impact = 0.15;
    } else if (use_case == "functional") {
        rec.recommended_percentage = 20.0;
        rec.reasoning = "Moderate infill for functional parts - balances strength and efficiency";
        rec.strength_rating = "Good";
        rec.weight_impact = 0.35;
    } else if (use_case == "structural") {
        rec.recommended_percentage = 40.0;
        rec.reasoning = "High infill for structural integrity - prioritizes strength over material usage";
        rec.strength_rating = "Excellent";
        rec.weight_impact = 0.65;
    } else {
        rec.recommended_percentage = 15.0;
        rec.reasoning = "Standard infill for general purpose printing";
        rec.strength_rating = "Adequate";
        rec.weight_impact = 0.25;
    }
    
    return rec;
}

} // namespace strength_ui_utils

// Placeholder implementations for remaining methods
PartStrengthMetrics PartStrengthAnalyzer::analyze_part_strength(const geometry::Mesh& mesh, const StrengthParameters& params) {
    return calculate_infill_strength_impact(params.infill_percentage, params.wall_lines, params.infill_pattern, params.material_type);
}

StrengthVisualization PartStrengthAnalyzer::generate_strength_visualization(const geometry::Mesh& mesh, const PartStrengthMetrics& metrics, const StrengthParameters& params) {
    return StrengthVisualization();
}

std::vector<std::string> PartStrengthAnalyzer::suggest_strength_optimizations(const PartStrengthMetrics& current_metrics, double target_strength, bool prioritize_weight) {
    return std::vector<std::string>();
}

std::map<std::string, PartStrengthMetrics> PartStrengthAnalyzer::compare_settings_variants(const geometry::Mesh& mesh, const std::vector<StrengthParameters>& parameter_sets) {
    return std::map<std::string, PartStrengthMetrics>();
}

double PartStrengthAnalyzer::estimate_part_weight(const geometry::Mesh& mesh, const StrengthParameters& params, double material_density_g_cm3) {
    return 0.0;
}

double PartStrengthAnalyzer::calculate_layer_adhesion_factor(const StrengthParameters& params, const MaterialProperties& material) {
    return material.layer_adhesion_factor;
}

double PartStrengthAnalyzer::calculate_grid_infill_strength(double percentage, const MaterialProperties& material) {
    return (percentage / 100.0) * material.tensile_strength * 0.8;
}

double PartStrengthAnalyzer::calculate_honeycomb_infill_strength(double percentage, const MaterialProperties& material) {
    return (percentage / 100.0) * material.tensile_strength * 1.0;
}

double PartStrengthAnalyzer::calculate_gyroid_infill_strength(double percentage, const MaterialProperties& material) {
    return (percentage / 100.0) * material.tensile_strength * 0.95;
}

std::vector<std::string> PartStrengthAnalyzer::analyze_potential_failure_modes(const PartStrengthMetrics& metrics) {
    return std::vector<std::string>();
}

double PartStrengthAnalyzer::calculate_buckling_resistance(const geometry::Mesh& mesh, const StrengthParameters& params) {
    return 0.0;
}

} // namespace turbo_snail::analysis