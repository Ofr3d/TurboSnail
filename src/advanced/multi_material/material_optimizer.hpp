#pragma once

#include "../../core/geometry/geometry_types.hpp"
#include "../../core/config/print_config.hpp"
#include "../../ai/learning/reinforcement_optimizer.hpp"
#include <vector>
#include <string>
#include <unordered_map>
#include <memory>

namespace mako {
namespace advanced {
namespace multi_material {

// Advanced material properties for multi-material optimization
struct AdvancedMaterialProperties {
    std::string material_name;
    std::string material_type; // PLA, ABS, PETG, TPU, PVA, HIPS, Carbon Fiber, etc.
    
    // Thermal properties
    double glass_transition_temp = 60.0;
    double melting_temperature = 210.0;
    double optimal_nozzle_temp = 210.0;
    double optimal_bed_temp = 60.0;
    double thermal_expansion_coefficient = 0.00007; // per °C
    
    // Mechanical properties
    double tensile_strength_mpa = 50.0;        // MPa
    double flexural_strength_mpa = 80.0;       // MPa
    double impact_strength = 25.0;             // kJ/m²
    double hardness_shore_d = 75.0;            // Shore D
    double elastic_modulus_gpa = 3.5;          // GPa
    
    // Chemical properties
    bool is_soluble = false;                   // For support materials
    bool is_food_safe = false;
    bool is_uv_resistant = false;
    double chemical_resistance_rating = 3.0;   // 1-5 scale
    
    // Processing properties
    double optimal_layer_height = 0.2;
    double min_layer_height = 0.1;
    double max_layer_height = 0.3;
    double optimal_line_width = 0.4;
    double min_print_speed = 20.0;             // mm/s
    double max_print_speed = 100.0;            // mm/s
    double retraction_distance = 4.0;          // mm
    double retraction_speed = 45.0;            // mm/s
    
    // Multi-material compatibility
    std::vector<std::string> compatible_materials;
    std::vector<std::string> incompatible_materials;
    bool requires_enclosure = false;
    bool requires_heated_chamber = false;
    double chamber_temperature = 0.0;          // °C
    
    // Interface properties
    double adhesion_strength = 0.8;            // 0-1 scale
    double interface_bonding_temp = 0.0;       // Temperature for optimal bonding
    double cooling_shrinkage = 0.5;            // % shrinkage during cooling
    
    // Special properties
    bool is_conductive = false;
    bool is_magnetic = false;
    bool is_transparent = false;
    bool is_flexible = false;
    double flexibility_rating = 0.0;           // 0-10 scale (10 = very flexible)
    
    // Cost and sustainability
    double cost_per_kg = 25.0;                // USD per kg
    bool is_recyclable = true;
    bool is_biodegradable = false;
    double carbon_footprint = 3.2;            // kg CO2 per kg material
};

// Multi-material printing strategy
enum class MultiMaterialStrategy {
    SEQUENTIAL_PRINTING,     // Print one material completely, then switch
    LAYER_SWITCHING,         // Switch materials between layers
    REGION_SWITCHING,        // Switch materials within layers by region
    GRADIENT_MIXING,         // Gradually transition between materials
    SUPPORT_INTEGRATION,     // Dedicated support material optimization
    COMPOSITE_REINFORCEMENT, // Carbon fiber or other reinforcement integration
    DISSOLVABLE_SUPPORTS,    // Water/chemical soluble support optimization
    MULTI_COLOR_AESTHETIC    // Optimized for visual/aesthetic multi-color prints
};

// Material transition zone optimization
struct MaterialTransition {
    std::string from_material;
    std::string to_material;
    
    // Transition parameters
    double transition_length = 10.0;          // mm of transition zone
    double purge_volume = 15.0;               // mm³ to purge
    double prime_volume = 5.0;                // mm³ to prime new material
    
    // Temperature management
    double transition_temperature = 0.0;      // Optimal temp during transition
    double cooling_time = 5.0;                // seconds to cool/stabilize
    
    // Quality optimization
    double interface_strength_multiplier = 0.8; // Strength at material boundary
    bool requires_interface_layer = false;    // Whether to add interface layer
    double interface_layer_thickness = 0.1;   // mm
    
    // Advanced transition techniques
    bool use_gradient_transition = false;     // Gradually mix materials
    bool use_mechanical_bonding = false;      // Create mechanical interlocks
    std::vector<geometry::Point2D> bonding_pattern; // Pattern for mechanical bonding
};

// Multi-extruder coordination system
struct ExtruderConfiguration {
    int extruder_id;
    std::string assigned_material;
    geometry::Point2D nozzle_offset = {0.0, 0.0}; // mm offset from primary nozzle
    
    // Nozzle properties
    double nozzle_diameter = 0.4;             // mm
    double max_temperature = 300.0;           // °C
    bool has_heated_chamber = false;
    
    // Calibration data
    geometry::Point2D calibration_offset = {0.0, 0.0};
    double flow_rate_multiplier = 1.0;
    double temperature_offset = 0.0;          // °C offset for this extruder
    
    // Performance characteristics
    double max_volumetric_flow = 15.0;        // mm³/s
    double linear_advance_factor = 0.0;       // Pressure advance compensation
    bool supports_retraction = true;
    
    // Maintenance tracking
    int filament_changes = 0;
    double total_extrusion_length = 0.0;      // meters
    std::string last_maintenance_date;
};

// Advanced multi-material optimization engine
class MultiMaterialOptimizer {
public:
    struct OptimizationConfig {
        MultiMaterialStrategy strategy = MultiMaterialStrategy::LAYER_SWITCHING;
        
        // Quality priorities
        double strength_priority = 0.3;
        double aesthetic_priority = 0.2;
        double cost_priority = 0.2;
        double speed_priority = 0.2;
        double sustainability_priority = 0.1;
        
        // Advanced features
        bool enable_material_mixing = false;
        bool enable_gradient_transitions = true;
        bool enable_support_optimization = true;
        bool enable_reinforcement_zones = false;
        
        // AI optimization
        bool use_ai_material_selection = true;
        bool use_predictive_failure_analysis = true;
        bool use_real_time_adaptation = true;
        
        // Constraints
        int max_material_changes_per_layer = 10;
        double min_segment_length_for_change = 5.0; // mm
        double max_waste_percentage = 5.0;     // % of total material
    };
    
    struct OptimizationResult {
        std::vector<geometry::ToolPath> optimized_toolpaths;
        std::vector<MaterialTransition> material_transitions;
        std::vector<ExtruderConfiguration> extruder_assignments;
        
        // Performance predictions
        double estimated_print_time = 0.0;
        double estimated_material_cost = 0.0;
        double estimated_material_waste = 0.0;
        double predicted_strength_improvement = 0.0;
        
        // Quality metrics
        double interface_quality_score = 0.0;    // 0-1
        double aesthetic_quality_score = 0.0;    // 0-1
        double dimensional_accuracy_score = 0.0; // 0-1
        
        // Environmental impact
        double carbon_footprint_kg = 0.0;
        bool is_recyclable = true;
        
        // Material usage breakdown
        std::unordered_map<std::string, double> material_volumes; // mm³
        std::unordered_map<std::string, double> material_costs;   // USD
        std::unordered_map<std::string, int> material_changes;    // count
    };
    
    explicit MultiMaterialOptimizer(const OptimizationConfig& config = OptimizationConfig{});
    ~MultiMaterialOptimizer();
    
    // Material management
    void register_material(const AdvancedMaterialProperties& material);
    void register_material_combination(
        const std::string& material1, 
        const std::string& material2,
        const MaterialTransition& transition_params);
    
    std::vector<std::string> get_available_materials() const;
    std::vector<std::string> get_compatible_materials(const std::string& base_material) const;
    AdvancedMaterialProperties get_material_properties(const std::string& material) const;
    
    // Extruder configuration
    void configure_extruder(const ExtruderConfiguration& config);
    void calibrate_extruder_offsets(const std::vector<geometry::Point2D>& calibration_points);
    
    // Multi-material optimization
    OptimizationResult optimize_multi_material_print(
        const geometry::TriangleMesh& mesh,
        const std::vector<std::string>& material_assignments,
        const std::vector<geometry::Region>& material_regions = {});
    
    OptimizationResult optimize_support_materials(
        const geometry::TriangleMesh& mesh,
        const std::string& primary_material,
        const std::string& support_material);
    
    OptimizationResult optimize_reinforced_printing(
        const geometry::TriangleMesh& mesh,
        const std::string& base_material,
        const std::string& reinforcement_material,
        const std::vector<geometry::Region>& reinforcement_zones);
    
    // AI-powered material selection
    std::vector<std::string> suggest_optimal_materials(
        const geometry::TriangleMesh& mesh,
        const std::string& application_type, // "mechanical", "aesthetic", "functional", etc.
        const OptimizationConfig& preferences = OptimizationConfig{});
    
    std::vector<MaterialTransition> optimize_material_transitions(
        const std::vector<geometry::ToolPath>& toolpaths,
        const std::vector<std::string>& materials);
    
    // Advanced features
    OptimizationResult create_gradient_material_transition(
        const geometry::Region& transition_zone,
        const std::string& material1,
        const std::string& material2,
        int gradient_steps = 10);
    
    std::vector<geometry::ToolPath> optimize_dissolvable_supports(
        const geometry::TriangleMesh& mesh,
        const std::string& primary_material,
        const std::string& support_material = "PVA");
    
    OptimizationResult optimize_composite_reinforcement(
        const geometry::TriangleMesh& mesh,
        const std::vector<geometry::Region>& stress_zones,
        const std::string& base_material = "PLA",
        const std::string& reinforcement = "Carbon Fiber");
    
    // Real-time monitoring and adaptation
    void start_multi_material_monitoring(const std::string& session_id);
    OptimizationResult adapt_material_parameters(
        const std::string& session_id,
        const std::vector<double>& sensor_data,
        const std::vector<double>& quality_metrics);
    void end_multi_material_monitoring(const std::string& session_id);
    
    // Analysis and prediction
    struct FailureAnalysis {
        std::vector<geometry::Region> high_risk_zones;
        std::vector<std::string> potential_failure_modes;
        std::vector<std::string> mitigation_strategies;
        double overall_failure_probability = 0.0;
        std::unordered_map<std::string, double> failure_mode_probabilities;
    };
    
    FailureAnalysis predict_multi_material_failures(
        const std::vector<geometry::ToolPath>& toolpaths,
        const std::vector<std::string>& materials);
    
    double calculate_interface_strength(
        const std::string& material1,
        const std::string& material2,
        double interface_temperature = 0.0);
    
    // Performance benchmarking
    struct MultiMaterialBenchmark {
        double processing_time_ms = 0.0;
        double optimization_time_ms = 0.0;
        double material_usage_efficiency = 0.0; // %
        double cost_per_print = 0.0;           // USD
        double environmental_impact_score = 0.0; // 0-100
        int successful_transitions = 0;
        int failed_transitions = 0;
    };
    
    MultiMaterialBenchmark benchmark_optimization(
        const std::vector<geometry::TriangleMesh>& test_meshes,
        const std::vector<std::vector<std::string>>& material_combinations);
    
    // Configuration and utilities
    void update_config(const OptimizationConfig& new_config);
    OptimizationConfig get_config() const { return config_; }
    
    void save_material_database(const std::string& filename) const;
    void load_material_database(const std::string& filename);
    
    // Advanced material modeling
    struct MaterialInteractionModel {
        std::string material1;
        std::string material2;
        double thermal_compatibility = 0.0;    // 0-1
        double chemical_compatibility = 0.0;   // 0-1
        double mechanical_compatibility = 0.0; // 0-1
        double processing_compatibility = 0.0; // 0-1
        double overall_compatibility = 0.0;    // 0-1
        std::vector<std::string> compatibility_notes;
    };
    
    MaterialInteractionModel analyze_material_compatibility(
        const std::string& material1, 
        const std::string& material2) const;
    
private:
    class Impl;
    std::unique_ptr<Impl> pimpl_;
    
    OptimizationConfig config_;
    std::unordered_map<std::string, AdvancedMaterialProperties> materials_;
    std::unordered_map<std::string, MaterialTransition> transitions_;
    std::vector<ExtruderConfiguration> extruders_;
    
    // AI integration
    std::unique_ptr<ai::learning::ReinforcementOptimizer> rl_optimizer_;
    
    // Internal optimization methods
    std::vector<geometry::ToolPath> apply_sequential_strategy(
        const std::vector<geometry::ToolPath>& toolpaths,
        const std::vector<std::string>& materials) const;
    
    std::vector<geometry::ToolPath> apply_layer_switching_strategy(
        const std::vector<geometry::ToolPath>& toolpaths,
        const std::vector<std::string>& materials) const;
    
    std::vector<geometry::ToolPath> apply_region_switching_strategy(
        const std::vector<geometry::ToolPath>& toolpaths,
        const std::vector<std::string>& materials,
        const std::vector<geometry::Region>& regions) const;
    
    MaterialTransition calculate_optimal_transition(
        const std::string& from_material,
        const std::string& to_material) const;
    
    double calculate_material_compatibility_score(
        const std::string& material1,
        const std::string& material2) const;
    
    void optimize_extruder_assignments(
        std::vector<geometry::ToolPath>& toolpaths,
        const std::vector<std::string>& materials) const;
};

// Predefined material library
namespace material_library {
    AdvancedMaterialProperties create_pla_properties();
    AdvancedMaterialProperties create_abs_properties();
    AdvancedMaterialProperties create_petg_properties();
    AdvancedMaterialProperties create_tpu_properties();
    AdvancedMaterialProperties create_pva_properties();
    AdvancedMaterialProperties create_carbon_fiber_properties();
    AdvancedMaterialProperties create_wood_fill_properties();
    AdvancedMaterialProperties create_metal_fill_properties();
    
    std::vector<AdvancedMaterialProperties> get_standard_materials();
    std::vector<MaterialTransition> get_standard_transitions();
}

// Multi-material utility functions
namespace mm_utils {
    double calculate_purge_volume(
        const AdvancedMaterialProperties& from_material,
        const AdvancedMaterialProperties& to_material,
        double nozzle_diameter = 0.4);
    
    double estimate_transition_time(
        const MaterialTransition& transition,
        double print_speed = 50.0);
    
    std::vector<geometry::Point2D> generate_purge_pattern(
        const geometry::Point2D& start_position,
        double purge_volume,
        double nozzle_diameter = 0.4);
    
    bool is_safe_material_combination(
        const std::string& material1,
        const std::string& material2);
    
    double calculate_material_cost(
        const std::unordered_map<std::string, double>& material_volumes,
        const std::unordered_map<std::string, AdvancedMaterialProperties>& materials);
}

} // namespace multi_material
} // namespace advanced
} // namespace mako