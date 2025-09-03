#pragma once

#include "../geometry/geometry_types.hpp"
#include <string>
#include <vector>
#include <map>

namespace turbo_snail::analysis {

// Strength calculation parameters
struct StrengthParameters {
    double infill_percentage = 15.0;      // 0-100% infill density
    int wall_lines = 2;                   // Number of perimeter walls
    double layer_height = 0.2;            // mm - layer thickness
    double line_width = 0.4;              // mm - extrusion width
    std::string infill_pattern = "grid";   // grid, honeycomb, gyroid, etc.
    std::string material_type = "PLA";     // Material properties
    double nozzle_temperature = 210.0;    // °C - affects layer adhesion
};

// Mechanical properties for different materials
struct MaterialProperties {
    std::string name;
    double tensile_strength = 50.0;       // MPa - ultimate tensile strength
    double yield_strength = 40.0;         // MPa - yield strength
    double elastic_modulus = 3500.0;      // MPa - Young's modulus
    double elongation_at_break = 6.0;     // % - ductility
    double layer_adhesion_factor = 0.8;   // 0.0-1.0 - interlayer bonding
    double infill_adhesion_factor = 0.9;  // 0.0-1.0 - infill-to-wall bonding
    double temperature_factor = 1.0;      // Temperature dependency
};

// Infill pattern characteristics
struct InfillPatternProperties {
    std::string name;
    double structural_efficiency = 1.0;   // Relative strength per unit material
    double compression_resistance = 1.0;  // Resistance to crushing loads
    double torsion_resistance = 1.0;      // Resistance to twisting
    double isotropy = 0.5;                // 0.0-1.0 directional uniformity
    double print_speed_factor = 1.0;      // Relative printing speed
    double material_usage_factor = 1.0;   // Relative material consumption
};

// Calculated strength metrics
struct PartStrengthMetrics {
    // Overall strength indicators
    double overall_strength_rating = 0.0; // 0.0-10.0 composite strength score
    double safety_factor = 1.0;           // Factor of safety for typical loads
    
    // Directional strength (X, Y, Z axes)
    double strength_x = 0.0;              // MPa - strength along X axis
    double strength_y = 0.0;              // MPa - strength along Y axis  
    double strength_z = 0.0;              // MPa - strength along Z axis (layer direction)
    
    // Specific failure modes
    double tensile_strength = 0.0;        // MPa - tension failure
    double compression_strength = 0.0;    // MPa - compression failure
    double shear_strength = 0.0;          // MPa - shear failure
    double buckling_resistance = 0.0;     // N - buckling critical load
    
    // Layer-specific metrics
    double interlayer_strength = 0.0;     // MPa - strength between layers
    double wall_strength = 0.0;           // MPa - perimeter wall strength
    double infill_contribution = 0.0;     // % - infill contribution to strength
    
    // Weight and efficiency
    double part_mass_estimate = 0.0;      // grams - estimated part weight
    double strength_to_weight = 0.0;      // MPa/(g/cm³) - specific strength
    double material_efficiency = 0.0;     // strength per gram of material
    
    // Quality indicators
    double surface_quality_impact = 0.0;  // 0.0-1.0 - strength vs surface quality tradeoff
    double print_reliability = 0.0;       // 0.0-1.0 - likelihood of successful print
    std::vector<std::string> failure_warnings; // Potential failure modes
    std::vector<std::string> optimization_suggestions; // Strength improvement tips
};

// Visual representation data for UI
struct StrengthVisualization {
    std::vector<geometry::Point2D> stress_concentration_points; // High stress areas
    std::map<std::string, double> color_map_values;           // Values for color coding
    std::vector<std::string> legend_labels;                   // UI legend text
    std::string visualization_type = "heatmap";               // heatmap, arrows, contours
    
    // Infill visualization
    std::vector<geometry::Point2D> infill_lines;             // Infill pattern preview
    double infill_density_visual = 15.0;                     // Visual infill percentage
    std::string infill_pattern_visual = "grid";              // Pattern for display
    
    // Wall visualization
    int wall_count_visual = 2;                               // Number of walls shown
    double wall_thickness_visual = 0.8;                      // Total wall thickness
};

// Main strength analysis class
class PartStrengthAnalyzer {
public:
    // Primary analysis methods
    static PartStrengthMetrics analyze_part_strength(
        const geometry::Mesh& mesh,
        const StrengthParameters& params
    );
    
    // Visual infill percentage calculation with strength impact
    static PartStrengthMetrics calculate_infill_strength_impact(
        double infill_percentage,
        int wall_lines,
        const std::string& infill_pattern,
        const std::string& material_type
    );
    
    // Wall count strength analysis
    static PartStrengthMetrics calculate_wall_strength_contribution(
        int wall_count,
        double wall_thickness,
        const std::string& material_type,
        double part_geometry_factor = 1.0
    );
    
    // Generate strength visualization data for UI
    static StrengthVisualization generate_strength_visualization(
        const geometry::Mesh& mesh,
        const PartStrengthMetrics& metrics,
        const StrengthParameters& params
    );
    
    // Material property database
    static MaterialProperties get_material_properties(const std::string& material_type);
    static InfillPatternProperties get_infill_pattern_properties(const std::string& pattern);
    
    // Optimization suggestions
    static std::vector<std::string> suggest_strength_optimizations(
        const PartStrengthMetrics& current_metrics,
        double target_strength = 0.0,
        bool prioritize_weight = false
    );
    
    // Comparative analysis
    static std::map<std::string, PartStrengthMetrics> compare_settings_variants(
        const geometry::Mesh& mesh,
        const std::vector<StrengthParameters>& parameter_sets
    );
    
    // Real-time infill percentage calculator for UI
    static double calculate_optimal_infill_percentage(
        double target_strength_mpa,
        int wall_count,
        const std::string& material_type,
        const std::string& load_type = "general"
    );
    
    // Weight estimation
    static double estimate_part_weight(
        const geometry::Mesh& mesh,
        const StrengthParameters& params,
        double material_density_g_cm3 = 1.24 // PLA default
    );
    
private:
    // Internal calculation methods
    static double calculate_wall_contribution(int wall_count, const MaterialProperties& material);
    static double calculate_infill_contribution(double percentage, const std::string& pattern, const MaterialProperties& material);
    static double calculate_layer_adhesion_factor(const StrengthParameters& params, const MaterialProperties& material);
    
    // Pattern-specific calculations
    static double calculate_grid_infill_strength(double percentage, const MaterialProperties& material);
    static double calculate_honeycomb_infill_strength(double percentage, const MaterialProperties& material);
    static double calculate_gyroid_infill_strength(double percentage, const MaterialProperties& material);
    
    // Failure mode analysis
    static std::vector<std::string> analyze_potential_failure_modes(const PartStrengthMetrics& metrics);
    static double calculate_buckling_resistance(const geometry::Mesh& mesh, const StrengthParameters& params);
    
    // Material database
    static std::map<std::string, MaterialProperties> material_database_;
    static std::map<std::string, InfillPatternProperties> infill_database_;
    static void initialize_material_database();
    static void initialize_infill_database();
};

// Utility functions for UI integration
namespace strength_ui_utils {
    
    // Generate user-friendly strength rating (1-10 stars)
    double convert_to_star_rating(const PartStrengthMetrics& metrics);
    
    // Generate color codes for strength visualization
    std::string get_strength_color(double strength_value, double max_value);
    
    // Format strength values for display
    std::string format_strength_display(double strength_mpa, const std::string& unit = "MPa");
    
    // Generate infill percentage recommendations
    struct InfillRecommendation {
        double recommended_percentage;
        std::string reasoning;
        std::string strength_rating;
        double weight_impact;
    };
    
    InfillRecommendation get_infill_recommendation(
        const std::string& use_case, // "prototype", "functional", "structural", "artistic"
        const std::string& material_type,
        const std::string& part_geometry // "thin_wall", "solid", "hollow", "complex"
    );
}

} // namespace turbo_snail::analysis