#ifndef MAKO_ADVANCED_MULTI_MATERIAL_SYSTEM_HPP
#define MAKO_ADVANCED_MULTI_MATERIAL_SYSTEM_HPP

#include <string>
#include <vector>
#include <memory>
#include <unordered_map>
#include <functional>
#include <chrono>

namespace mako::multi_material {

/**
 * @brief Professional multi-material printing mastery system
 * 
 * Features:
 * - Advanced soluble support integration
 * - Color blending algorithms
 * - Material transition optimization
 * - Purge tower minimization
 * - Interface material handling
 * - Multi-material adhesion optimization
 * - Cross-contamination prevention
 * - Advanced tool change choreography
 */
class AdvancedMultiMaterialSystem {
public:
    enum class MaterialTransitionType {
        DIRECT,           // Direct material change without transition
        GRADUAL,          // Gradual mixing transition
        INTERFACE_LAYER,  // Dedicated interface layer
        PURGE_TOWER,      // Traditional purge tower
        OOZE_SHIELD,      // Ooze shield protection
        SMART_PURGE       // Intelligent purge optimization
    };

    enum class MaterialCompatibility {
        EXCELLENT,        // Perfect adhesion and mixing
        GOOD,            // Good adhesion, minimal issues
        FAIR,            // Adequate with proper preparation
        POOR,            // Requires special handling
        INCOMPATIBLE     // Cannot be used together
    };

    struct MaterialProperties {
        std::string material_id;
        std::string display_name;
        std::string material_type; // "PLA", "PETG", "ABS", "PVA", etc.
        
        // Physical properties
        double printing_temperature_c = 210;
        double bed_adhesion_temp_c = 60;
        double viscosity_pa_s = 1000;
        double surface_tension_n_m = 0.034;
        double thermal_expansion_coeff = 8e-5;
        
        // Flow characteristics
        double flow_consistency_index = 15000;
        double power_law_index = 0.3;
        double pressure_advance_coefficient = 0.05;
        double linear_advance_factor = 0.0;
        
        // Adhesion properties
        double self_adhesion_strength = 1.0;      // Relative adhesion to itself
        double bed_adhesion_strength = 0.8;       // Adhesion to build platform
        double interlayer_adhesion_temp_c = 180;  // Temperature for good layer bonding
        
        // Solubility and post-processing
        bool is_soluble = false;
        std::vector<std::string> solvents; // "water", "limonene", etc.
        double dissolution_rate_mm_h = 0;  // How fast it dissolves
        bool is_support_material = false;
        
        // Color and appearance
        std::string color_name;
        std::array<double, 3> rgb_color = {1.0, 1.0, 1.0}; // RGB values 0-1
        double opacity = 1.0;              // 0-1, transparency
        double color_bleeding_tendency = 0.1; // How much color bleeds into other materials
        
        // Special properties
        bool is_flexible = false;
        bool is_conductive = false;
        bool is_magnetic = false;
        bool requires_enclosure = false;
        bool is_food_safe = false;
        double shore_hardness = 0;         // For flexible materials
        double electrical_resistivity = 0; // For conductive materials
        
        // Processing parameters
        double optimal_layer_height_mm = 0.2;
        double optimal_line_width_mm = 0.4;
        std::vector<double> compatible_speeds; // Recommended speeds for different operations
        double retraction_distance_mm = 6;
        double retraction_speed_mm_s = 25;
        
        // Multi-material specific
        std::chrono::milliseconds tool_change_preparation_time{5000}; // Time to prepare for this material
        double purge_volume_mm3 = 150;     // Volume needed to purge previous material
        double oozing_rate_mm3_s = 0.01;   // How much material oozes when idle
        std::vector<std::string> incompatible_materials; // Materials that shouldn't be used together
    };

    struct MaterialInterface {
        std::string material_a_id;
        std::string material_b_id;
        MaterialCompatibility compatibility;
        
        // Interface properties
        double interface_adhesion_strength = 0.8; // Relative bond strength
        double interface_temperature_c = 200;     // Optimal temperature for bonding
        double interface_thickness_mm = 0.1;      // Recommended interface thickness
        bool requires_interface_layer = false;    // Need dedicated interface layer
        
        // Transition parameters
        MaterialTransitionType optimal_transition_type;
        double transition_length_mm = 10;         // Distance over which to transition
        std::vector<double> mixing_ratios;        // Ratios for gradual transitions
        double purge_volume_mm3 = 200;           // Volume to purge during transition
        
        // Quality indicators
        double color_bleeding_severity = 0.1;     // 0-1, how much colors mix
        double mechanical_interface_quality = 0.9; // 0-1, structural integrity
        double thermal_interface_resistance = 0.05; // Thermal barrier effect
        
        // Special handling requirements
        bool requires_cooling_pause = false;      // Pause to let material cool
        std::chrono::milliseconds cooling_time{0}; // How long to wait
        bool requires_temperature_ramp = false;   // Gradual temperature change
        double temperature_ramp_rate_c_s = 2;     // Rate of temperature change
        
        // Interface optimization
        std::vector<std::string> interface_enhancement_techniques; // Special techniques to improve bonding
        std::string optimal_interface_pattern; // "solid", "sparse", "gradient", etc.
        double interface_print_speed_mm_s = 30; // Optimal speed for interface printing
    };

    struct MultiMaterialPrint {
        std::string print_id;
        std::vector<std::string> materials_used;
        std::unordered_map<std::string, MaterialProperties> material_properties;
        std::vector<MaterialInterface> material_interfaces;
        
        // Print configuration
        std::string primary_material_id;          // Main structural material
        std::vector<std::string> support_material_ids; // Materials used for supports
        std::vector<std::string> interface_material_ids; // Interface/transition materials
        
        // Tool configuration
        std::unordered_map<std::string, int> material_to_tool_mapping; // Which tool prints which material
        std::vector<double> tool_offsets_x;       // X offset per tool
        std::vector<double> tool_offsets_y;       // Y offset per tool
        std::vector<double> tool_offsets_z;       // Z offset per tool
        
        // Purge and waste management
        double total_purge_volume_mm3 = 0;        // Total material wasted in purging
        double purge_tower_volume_mm3 = 0;        // Volume of purge tower
        std::vector<double> per_change_purge_volumes; // Purge volume per tool change
        bool use_intelligent_purging = true;      // Optimize purge amounts
        bool use_sacrificial_objects = false;     // Print useful objects during purge
        
        // Quality targets
        double target_interface_strength = 0.9;   // Target bond strength
        double acceptable_color_bleeding = 0.05;  // Maximum acceptable color bleeding
        double target_dimensional_accuracy = 0.02; // ±2% dimensional accuracy
        
        // Optimization settings
        bool minimize_tool_changes = true;        // Reduce number of changes
        bool optimize_material_usage = true;     // Minimize waste
        bool prioritize_print_speed = false;     // Speed vs quality trade-off
        bool enable_advanced_adhesion = true;    // Use advanced adhesion techniques
    };

    struct ToolChangeChoreography {
        std::string choreography_id;
        std::string from_material_id;
        std::string to_material_id;
        
        // Pre-change preparation
        std::vector<std::string> pre_change_steps;
        double pre_change_retraction_mm = 15;     // Extra retraction before change
        double pre_change_temperature_c = 0;      // Temperature adjustment before change
        std::chrono::milliseconds pre_change_delay{0}; // Wait time before change
        
        // Tool change sequence
        std::vector<std::string> tool_change_steps;
        std::chrono::milliseconds tool_change_duration{8000}; // Time for physical tool change
        bool requires_nozzle_cleaning = false;   // Clean nozzle during change
        bool requires_bed_probing = false;       // Re-probe bed after change
        
        // Post-change preparation
        std::vector<std::string> post_change_steps;
        double post_change_prime_mm = 10;        // Material to prime after change
        double post_change_temperature_c = 0;    // Temperature for new material
        std::chrono::milliseconds post_change_delay{2000}; // Stabilization time
        
        // Purging strategy
        std::string purge_strategy; // "tower", "shield", "object", "smart"
        double purge_volume_mm3 = 150;
        std::vector<double> purge_speeds_mm_s;    // Different speeds during purge
        bool use_purge_pattern_analysis = true;  // Analyze purge quality
        
        // Quality assurance
        bool enable_flow_validation = true;      // Test flow after change
        bool enable_color_validation = true;     // Check color purity
        double acceptable_contamination_level = 0.02; // Maximum acceptable contamination
        
        // Optimization parameters
        double choreography_efficiency_score = 0; // 0-1, how efficient this choreography is
        std::vector<std::string> optimization_opportunities; // Ways to improve
        bool is_user_validated = false;          // User has confirmed this works well
    };

    struct SolubleSupport {
        std::string support_material_id;
        std::string structural_material_id;
        std::string interface_material_id;       // Optional interface material
        
        // Support generation parameters
        double support_density = 0.15;           // Support infill density
        std::string support_pattern = "tree";    // Support structure pattern
        double support_overhang_threshold_degrees = 45; // When to add supports
        double support_xy_distance_mm = 0.6;     // Horizontal clearance
        double support_z_distance_mm = 0.2;      // Vertical clearance
        
        // Interface parameters
        bool use_interface_layers = true;        // Use interface between support and part
        int interface_layer_count = 3;           // Number of interface layers
        double interface_density = 0.5;          // Interface layer density
        std::string interface_pattern = "concentric"; // Interface pattern
        
        // Dissolution planning
        std::string dissolution_method = "water_bath"; // How to dissolve supports
        std::chrono::minutes estimated_dissolution_time{120}; // Time to fully dissolve
        double dissolution_temperature_c = 60;   // Optimal dissolution temperature
        bool requires_agitation = true;          // Need stirring/agitation
        std::vector<std::string> dissolution_steps; // Step-by-step dissolution process
        
        // Quality factors
        double support_strength = 0.8;           // How well support holds part
        double dissolvability_rating = 0.95;     // How completely it dissolves
        double surface_finish_quality = 0.9;     // Quality of supported surfaces
        bool leaves_residue = false;             // Whether dissolution leaves residue
        
        // Environmental considerations
        bool dissolution_solution_reusable = true; // Can reuse dissolution solution
        bool environmentally_friendly = true;    // Eco-friendly dissolution
        std::vector<std::string> disposal_requirements; // How to dispose of waste
    };

    struct ColorBlending {
        std::vector<std::string> input_material_ids;
        std::vector<double> color_ratios;        // Ratio of each color
        std::string blending_method; // "gradual", "discrete", "dithered", "layered"
        
        // Gradient parameters (for gradual blending)
        std::string gradient_direction; // "x", "y", "z", "radial", "custom"
        double gradient_start_position = 0;      // Where gradient starts
        double gradient_end_position = 100;      // Where gradient ends
        std::string gradient_curve = "linear";   // "linear", "exponential", "sigmoid"
        
        // Dithering parameters (for dithered blending)
        double dither_resolution_mm = 0.4;       // Size of dither elements
        std::string dither_pattern = "ordered";  // "ordered", "random", "error_diffusion"
        double dither_randomness = 0.1;          // Amount of randomness in pattern
        
        // Layer-based blending
        std::vector<double> layer_material_ratios; // Material ratio per layer
        int blending_layer_count = 10;           // Number of layers for transition
        bool smooth_layer_transitions = true;    // Smooth transitions between layers
        
        // Quality parameters
        double color_accuracy_target = 0.95;     // Target color reproduction accuracy
        double blend_smoothness_target = 0.9;    // Target smoothness of blending
        bool minimize_color_banding = true;      // Reduce visible color steps
        
        // Advanced features
        bool use_color_calibration = true;       // Use printer color calibration
        bool predict_color_outcome = true;       // Predict final blended color
        std::array<double, 3> predicted_rgb = {0.5, 0.5, 0.5}; // Predicted result color
        double color_prediction_confidence = 0.8; // Confidence in prediction
    };

    static AdvancedMultiMaterialSystem& instance();

    // Material management
    void register_material(const MaterialProperties& material);
    void register_material_interface(const MaterialInterface& interface);
    MaterialProperties get_material_properties(const std::string& material_id) const;
    MaterialInterface get_material_interface(const std::string& material_a_id, const std::string& material_b_id) const;
    MaterialCompatibility assess_material_compatibility(const std::string& material_a_id, const std::string& material_b_id) const;

    // Print planning and optimization
    MultiMaterialPrint optimize_multi_material_print(
        const std::vector<std::string>& required_materials,
        const std::unordered_map<std::string, std::string>& material_assignments, // Object -> Material mapping
        const std::string& optimization_goal = "balanced" // "speed", "quality", "material_efficiency"
    );

    // Tool change choreography
    ToolChangeChoreography optimize_tool_change_choreography(
        const std::string& from_material_id,
        const std::string& to_material_id,
        const std::string& printer_configuration = "standard"
    );

    void execute_tool_change_choreography(const ToolChangeChoreography& choreography);
    std::vector<ToolChangeChoreography> get_all_choreographies() const;
    void validate_choreography_effectiveness(const std::string& choreography_id, double measured_quality);

    // Purge optimization
    struct PurgeOptimization {
        std::string optimization_id;
        std::unordered_map<std::pair<std::string, std::string>, double> optimized_purge_volumes; // Material pair -> volume
        double total_material_savings_mm3 = 0;
        double purge_tower_volume_reduction = 0;
        std::vector<std::string> purge_alternatives; // Alternative purge strategies
        double optimization_confidence = 0.9;
        std::string optimization_method;
    };

    PurgeOptimization optimize_purge_strategy(const MultiMaterialPrint& print_config);
    double calculate_optimal_purge_volume(const std::string& from_material, const std::string& to_material);
    bool validate_purge_quality(const std::string& material_id, double purge_volume_used);

    // Soluble support system
    SolubleSupport design_soluble_support_system(
        const std::string& structural_material_id,
        const std::vector<std::string>& available_support_materials,
        const std::string& optimization_goal = "dissolution_speed" // "dissolution_speed", "support_strength", "cost"
    );

    void simulate_support_dissolution(const SolubleSupport& support_config);
    std::chrono::minutes estimate_dissolution_time(const SolubleSupport& support_config, double part_volume_mm3);
    std::vector<std::string> generate_dissolution_instructions(const SolubleSupport& support_config);

    // Color blending and aesthetics
    ColorBlending design_color_blend(
        const std::vector<std::string>& material_ids,
        const std::vector<double>& desired_color_ratios,
        const std::string& blending_method = "gradual"
    );

    std::array<double, 3> predict_blended_color(const ColorBlending& blend_config);
    ColorBlending optimize_color_transition(
        const std::string& start_material_id,
        const std::string& end_material_id,
        double transition_distance_mm = 10
    );

    // Interface optimization
    struct InterfaceOptimization {
        std::string interface_id;
        std::string interface_material_id;     // Material to use for interface
        double optimal_thickness_mm = 0.2;     // Optimal interface thickness
        std::string optimal_pattern = "concentric"; // Best pattern for adhesion
        double predicted_bond_strength = 0.9;  // Expected bond strength
        std::vector<std::string> enhancement_techniques; // Ways to improve interface
        double interface_print_temperature_c = 200; // Optimal printing temperature
    };

    InterfaceOptimization optimize_material_interface(
        const std::string& material_a_id,
        const std::string& material_b_id,
        const std::vector<std::string>& available_interface_materials = {}
    );

    // Advanced multi-material techniques
    struct MultiMaterialTechnique {
        std::string technique_name;
        std::string description;
        std::vector<std::string> required_materials;
        std::vector<std::string> required_equipment;
        std::function<bool(const MultiMaterialPrint&)> applicability_check;
        double complexity_level = 0.5; // 0-1, how difficult to implement
        double quality_improvement = 0.2; // Expected quality improvement
        std::vector<std::string> implementation_steps;
    };

    void register_advanced_technique(const MultiMaterialTechnique& technique);
    std::vector<MultiMaterialTechnique> get_applicable_techniques(const MultiMaterialPrint& print_config) const;
    std::vector<MultiMaterialTechnique> recommend_techniques_for_improvement(const MultiMaterialPrint& print_config, const std::string& improvement_goal) const;

    // Material transition analysis
    struct TransitionAnalysis {
        std::string from_material_id;
        std::string to_material_id;
        MaterialTransitionType recommended_type;
        double transition_quality_score = 0.8; // Predicted quality
        double material_waste_mm3 = 150;       // Expected waste
        std::chrono::milliseconds transition_time{10000}; // Expected time
        std::vector<std::string> potential_issues; // Things that could go wrong
        std::vector<std::string> mitigation_strategies; // How to prevent issues
    };

    TransitionAnalysis analyze_material_transition(const std::string& from_material, const std::string& to_material);
    std::vector<TransitionAnalysis> analyze_all_transitions(const MultiMaterialPrint& print_config);
    void optimize_transition_sequence(std::vector<TransitionAnalysis>& transitions);

    // Quality assurance and validation
    struct QualityAssessment {
        double overall_quality_score = 0.8;    // Overall multi-material quality
        double interface_quality = 0.9;        // Quality of material interfaces
        double color_accuracy = 0.85;          // Color reproduction accuracy
        double dimensional_accuracy = 0.95;    // Dimensional precision
        double material_efficiency = 0.75;     // Material usage efficiency
        double time_efficiency = 0.8;          // Print time efficiency
        
        std::vector<std::string> quality_issues; // Identified problems
        std::vector<std::string> improvement_recommendations; // How to improve
        std::unordered_map<std::string, double> per_material_quality; // Quality per material
    };

    QualityAssessment assess_multi_material_quality(const MultiMaterialPrint& print_config);
    void validate_multi_material_compatibility(const std::vector<std::string>& material_ids);
    std::vector<std::string> identify_potential_issues(const MultiMaterialPrint& print_config);

    // Configuration and calibration
    void calibrate_material_properties(const std::string& material_id, const std::unordered_map<std::string, double>& measured_properties);
    void calibrate_tool_offsets(const std::vector<double>& measured_offsets_x, const std::vector<double>& measured_offsets_y);
    void update_purge_volume_database(const std::string& from_material, const std::string& to_material, double validated_volume);

    // Data export and reporting
    void export_multi_material_report(const MultiMaterialPrint& print_config, const std::string& file_path) const;
    void export_compatibility_matrix(const std::string& file_path) const;
    void export_purge_optimization_data(const std::string& file_path) const;
    void export_color_blending_guide(const std::string& file_path) const;

private:
    AdvancedMultiMaterialSystem() = default;
    ~AdvancedMultiMaterialSystem() = default;
    AdvancedMultiMaterialSystem(const AdvancedMultiMaterialSystem&) = delete;
    AdvancedMultiMaterialSystem& operator=(const AdvancedMultiMaterialSystem&) = delete;

    // Internal optimization algorithms
    std::vector<std::string> optimize_tool_change_sequence(const std::vector<std::string>& materials);
    double calculate_interface_adhesion_strength(const MaterialInterface& interface);
    double predict_color_bleeding(const std::string& material_a, const std::string& material_b);
    
    // Quality prediction models
    double predict_interface_quality(const MaterialInterface& interface);
    double predict_dissolution_completeness(const SolubleSupport& support_config);
    std::array<double, 3> simulate_color_mixing(const std::vector<std::string>& materials, const std::vector<double>& ratios);
    
    // Internal state
    std::unordered_map<std::string, MaterialProperties> materials_;
    std::unordered_map<std::string, MaterialInterface> material_interfaces_;
    std::unordered_map<std::string, ToolChangeChoreography> choreographies_;
    std::vector<MultiMaterialTechnique> advanced_techniques_;
    
    // Optimization data
    std::unordered_map<std::pair<std::string, std::string>, double> purge_volume_database_;
    std::unordered_map<std::string, std::vector<double>> tool_offset_calibrations_;
    std::unordered_map<std::string, QualityAssessment> quality_history_;
};

} // namespace mako::multi_material

#endif // MAKO_ADVANCED_MULTI_MATERIAL_SYSTEM_HPP