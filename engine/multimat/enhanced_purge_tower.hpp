#pragma once

#include <vector>
#include <string>
#include <map>
#include <memory>
#include <functional>
#include "../types.hpp"
#include "material_profile.hpp"
#include "multi_material_mesh.hpp"
#include "tool_change_optimizer.hpp"

namespace turbo_snail {
namespace multimat {

/**
 * @brief Enhanced purge tower optimization for professional multi-material printing
 *
 * Provides intelligent purge tower generation with advanced optimization strategies,
 * waste reduction, and material efficiency improvements.
 */

// Purge tower enhancement strategies
enum class PurgeEnhancementStrategy {
    MINIMAL_WASTE,           // Minimize material waste
    QUALITY_PRIORITY,        // Prioritize print quality
    SPEED_OPTIMIZED,         // Optimize for printing speed
    SPACE_EFFICIENT,         // Minimize bed space usage
    MATERIAL_AWARE,          // Material-specific optimization
    ADAPTIVE_PURGING,        // Adaptive purge volume calculation
    PREDICTIVE_OPTIMIZATION, // ML-based optimization
    HYBRID_STRATEGY          // Combination of strategies
};

// Advanced purge tower configuration
struct EnhancedPurgeTowerConfig : public PurgeTowerConfig {
    // Enhancement settings
    PurgeEnhancementStrategy enhancement_strategy = PurgeEnhancementStrategy::HYBRID_STRATEGY;

    // Advanced waste reduction
    bool enable_waste_recycling = false;        // Enable purge material reuse
    double recycling_efficiency = 0.8;          // Recycling efficiency (0.0-1.0)
    bool enable_hybrid_tower = false;           // Combine with model features

    // Smart optimization
    bool enable_ml_optimization = false;        // Use machine learning for optimization
    bool enable_adaptive_layer_height = false;   // Variable layer heights
    bool enable_dynamic_infill = false;          // Dynamic infill patterns

    // Performance settings
    double target_waste_percentage = 5.0;        // Target waste percentage
    double maximum_tower_height = 50.0;          // Maximum tower height (mm)
    double minimum_tower_stability = 0.8;        // Minimum stability factor

    // Material-specific settings
    std::map<std::string, double> material_purge_multipliers; // Material-specific multipliers
    std::map<std::string, double> material_compatibility_scores; // Material compatibility

    // Geometry optimization
    bool enable_shape_optimization = true;      // Optimize tower shape
    bool enable_placement_optimization = true;   // Optimize bed placement
    double minimum_clearance = 5.0;             // Minimum clearance from model (mm)

    // Quality control
    bool enable_quality_validation = true;       // Validate purge quality
    double minimum_purge_confidence = 0.9;      // Minimum confidence in purge effectiveness
    bool enable_real_time_monitoring = false;    // Real-time purge monitoring
};

// Purge tower geometry optimization
struct PurgeTowerGeometry {
    geometry::Point3D position;                  // Tower position
    geometry::Point3D size;                      // Tower dimensions (width, length, height)
    double base_area;                            // Base area (mm²)
    double volume;                               // Total volume (mm³)

    // Shape optimization
    enum class TowerShape {
        RECTANGULAR,                            // Standard rectangular tower
        CIRCULAR,                               // Circular tower
        HEXAGONAL,                               // Hexagonal tower
        CUSTOM                                   // Custom shape
    } shape = TowerShape::RECTANGULAR;

    // Structural features
    bool has_hollow_core = false;                // Hollow core for material savings
    double core_diameter = 0.0;                  // Core diameter (mm)
    bool has_ribs = false;                      // Support ribs for stability
    int rib_count = 0;                          // Number of support ribs
    double rib_thickness = 0.0;                  // Rib thickness (mm)

    // Validation
    bool is_structurally_sound = true;          // Structural integrity check
    double stability_score = 1.0;               // Stability score (0.0-1.0)
    std::vector<std::string> optimization_notes; // Optimization notes
};

// Material transition analysis
struct MaterialTransition {
    std::string from_material;                  // Source material
    std::string to_material;                    // Target material
    double required_purge_volume;               // Required purge volume (mm³)
    double compatibility_score;                 // Material compatibility (0.0-1.0)
    double contamination_risk;                   // Risk of contamination (0.0-1.0)
    double optimal_temperature_change;          // Optimal temperature change (°C)

    // Transition characteristics
    double viscosity_difference;                 // Viscosity difference ratio
    double color_difference;                     // Color difference (for visibility)
    double thermal_expansion_difference;        // Thermal expansion difference

    // Optimization data
    bool can_use_reduced_purge = false;         // Can use reduced purge volume
    double optimized_purge_volume;              // Optimized purge volume
    std::vector<std::string> optimization_reasons; // Reasons for optimization
};

// Purge tower layer optimization
struct PurgeLayerOptimization {
    int layer_index;                            // Layer index
    double layer_height;                        // Layer height (mm)
    double purge_volume;                        // Purge volume for this layer (mm³)
    std::string purge_material;                 // Material for this layer

    // Layer-specific optimization
    double optimized_infill_density;            // Optimized infill density (0.0-1.0)
    std::string infill_pattern;                // Infill pattern for this layer
    double print_speed;                          // Print speed for this layer (mm/s)

    // Quality metrics
    double purge_effectiveness;                 // Purge effectiveness (0.0-1.0)
    double waste_efficiency;                    // Waste efficiency (0.0-1.0)
    std::vector<std::string> layer_notes;       // Layer-specific notes
};

// Purge tower optimization result
struct PurgeTowerOptimizationResult {
    EnhancedPurgeTowerConfig optimized_config;  // Optimized configuration
    PurgeTowerGeometry optimal_geometry;       // Optimal tower geometry
    std::vector<PurgeLayerOptimization> layer_optimizations; // Layer optimizations
    std::vector<MaterialTransition> material_transitions; // Material transitions

    // Performance metrics
    double total_purge_volume;                  // Total purge volume (mm³)
    double total_waste_volume;                  // Total waste volume (mm³)
    double waste_percentage;                     // Waste percentage
    double estimated_print_time;                // Estimated print time (minutes)
    double material_cost_savings;               // Cost savings percentage

    // Quality metrics
    double average_purge_effectiveness;         // Average purge effectiveness
    double overall_quality_score;               // Overall quality score (0.0-1.0)
    int optimization_iterations;                // Number of optimization iterations

    // Validation
    bool is_optimization_successful = true;      // Optimization success flag
    std::vector<std::string> validation_warnings; // Validation warnings
    std::vector<std::string> optimization_notes; // Optimization notes

    // Comparison with baseline
    double baseline_waste_percentage;           // Baseline waste percentage
    double waste_reduction_percentage;          // Waste reduction percentage
    double time_savings_percentage;             // Time savings percentage
};

/**
 * @brief Enhanced purge tower optimization engine
 */
class EnhancedPurgeTowerOptimizer {
public:
    EnhancedPurgeTowerOptimizer();
    ~EnhancedPurgeTowerOptimizer() = default;

    // Main optimization interface
    PurgeTowerOptimizationResult optimize_purge_tower(
        const PurgeTowerConfig& base_config,
        const MultiMaterialMesh& mesh,
        const std::vector<config::MaterialProfile>& materials,
        const std::vector<ToolChange>& tool_changes);

    // Strategy-specific optimization
    PurgeTowerOptimizationResult optimize_with_strategy(
        PurgeEnhancementStrategy strategy,
        const PurgeTowerConfig& base_config,
        const MultiMaterialMesh& mesh,
        const std::vector<config::MaterialProfile>& materials);

    PurgeTowerOptimizationResult optimize_minimal_waste(
        const PurgeTowerConfig& base_config,
        const MultiMaterialMesh& mesh,
        const std::vector<config::MaterialProfile>& materials);

    PurgeTowerOptimizationResult optimize_quality_priority(
        const PurgeTowerConfig& base_config,
        const MultiMaterialMesh& mesh,
        const std::vector<config::MaterialProfile>& materials);

    PurgeTowerOptimizationResult optimize_speed_efficient(
        const PurgeTowerConfig& base_config,
        const MultiMaterialMesh& mesh,
        const std::vector<config::MaterialProfile>& materials);

    // Material transition analysis
    std::vector<MaterialTransition> analyze_material_transitions(
        const std::vector<config::MaterialProfile>& materials,
        const std::vector<ToolChange>& tool_changes);

    MaterialTransition analyze_single_transition(
        const config::MaterialProfile& from_material,
        const config::MaterialProfile& to_material);

    // Geometry optimization
    PurgeTowerGeometry optimize_tower_geometry(
        const PurgeTowerConfig& config,
        const geometry::Point3D& model_bounds_min,
        const geometry::Point3D& model_bounds_max);

    PurgeTowerGeometry optimize_placement(
        const PurgeTowerGeometry& base_geometry,
        const geometry::Point3D& model_bounds_min,
        const geometry::Point3D& model_bounds_max);

    // Layer optimization
    std::vector<PurgeLayerOptimization> optimize_layers(
        const PurgeTowerConfig& config,
        const std::vector<MaterialTransition>& transitions,
        const std::vector<double>& layer_heights);

    PurgeLayerOptimization optimize_single_layer(
        int layer_index,
        double layer_height,
        const std::vector<MaterialTransition>& transitions,
        const PurgeTowerConfig& config);

    // Waste reduction optimization
    double calculate_optimal_purge_volume(
        const MaterialTransition& transition,
        const PurgeTowerConfig& config);

    double calculate_waste_reduction_potential(
        const PurgeTowerConfig& base_config,
        const std::vector<MaterialTransition>& transitions);

    // Quality validation
    bool validate_purge_effectiveness(
        const PurgeTowerOptimizationResult& result,
        const std::vector<config::MaterialProfile>& materials);

    std::vector<std::string> generate_quality_report(
        const PurgeTowerOptimizationResult& result);

    // ML-based optimization (simplified)
    PurgeTowerOptimizationResult ml_optimize(
        const PurgeTowerConfig& base_config,
        const MultiMaterialMesh& mesh,
        const std::vector<config::MaterialProfile>& materials);

    // Configuration
    void set_optimization_config(const EnhancedPurgeTowerConfig& config);
    const EnhancedPurgeTowerConfig& get_optimization_config() const;

    void set_progress_callback(std::function<void(double)> callback);
    void enable_debug_logging(bool enabled);

    // Export/Import
    bool save_optimization_result(const std::string& filepath, const PurgeTowerOptimizationResult& result) const;
    bool load_optimization_result(const std::string& filepath, PurgeTowerOptimizationResult& result) const;

    // Statistics and analytics
    std::map<std::string, double> get_optimization_statistics() const;
    double calculate_efficiency_score(const PurgeTowerOptimizationResult& result) const;

private:
    EnhancedPurgeTowerConfig config_;
    std::function<void(double)> progress_callback_;
    bool debug_logging_enabled_;

    // Material compatibility database
    std::map<std::pair<std::string, std::string>, double> material_compatibility_cache_;

    // Optimization algorithms
    std::vector<MaterialTransition> optimize_transition_sequence(
        const std::vector<MaterialTransition>& transitions);

    double calculate_transition_cost(
        const MaterialTransition& transition1,
        const MaterialTransition& transition2);

    PurgeTowerGeometry find_optimal_tower_shape(
        const PurgeTowerConfig& config,
        double required_volume);

    double calculate_tower_stability(const PurgeTowerGeometry& geometry);

    // Material property calculations
    double calculate_viscosity_compatibility(
        const config::MaterialProfile& mat1,
        const config::MaterialProfile& mat2) const;

    double calculate_thermal_compatibility(
        const config::MaterialProfile& mat1,
        const config::MaterialProfile& mat2) const;

    double calculate_color_contamination_risk(
        const config::MaterialProfile& mat1,
        const config::MaterialProfile& mat2) const;

    // Utility methods
    void build_material_compatibility_database();
    void update_progress(double progress);
    void log_debug_message(const std::string& message) const;

    // Validation helpers
    bool validate_geometry_constraints(const PurgeTowerGeometry& geometry) const;
    bool validate_material_constraints(const std::vector<MaterialTransition>& transitions) const;
    bool validate_quality_constraints(const PurgeTowerOptimizationResult& result) const;
};

/**
 * @brief Purge tower monitoring and adaptive control
 */
class PurgeTowerMonitor {
public:
    PurgeTowerMonitor();
    ~PurgeTowerMonitor() = default;

    // Real-time monitoring
    void start_monitoring(const PurgeTowerOptimizationResult& optimization_result);
    void stop_monitoring();
    void update_monitoring_data(const std::map<std::string, double>& sensor_data);

    // Quality assessment
    double assess_purge_quality(const std::map<std::string, double>& sensor_data);
    bool detect_purge_issues(const std::map<std::string, double>& sensor_data);
    std::vector<std::string> generate_monitoring_report() const;

    // Adaptive control
    bool adjust_purge_parameters(double purge_volume_adjustment);
    bool trigger_quality_alert(const std::string& alert_message);
    bool suggest_optimization_improvements();

    // Performance tracking
    std::map<std::string, double> get_performance_metrics() const;
    double get_average_purge_effectiveness() const;
    double get_waste_reduction_efficiency() const;

    // Configuration
    void set_monitoring_config(const EnhancedPurgeTowerConfig& config);
    void set_alert_thresholds(double quality_threshold, double waste_threshold);

private:
    bool is_monitoring_ = false;
    PurgeTowerOptimizationResult current_optimization_;
    std::map<std::string, double> sensor_data_cache_;
    std::vector<double> quality_history_;
    std::vector<double> waste_history_;

    double quality_threshold_ = 0.8;
    double waste_threshold_ = 10.0;

    // Analysis methods
    double calculate_real_time_quality_score() const;
    bool detect_anomalies(const std::map<std::string, double>& sensor_data) const;
    void update_performance_history();
};

/**
 * @brief Purge tower visualization and analysis tools
 */
class PurgeTowerVisualization {
public:
    PurgeTowerVisualization();
    ~PurgeTowerVisualization() = default;

    // 3D visualization
    void render_tower_3d(const PurgeTowerGeometry& geometry);
    void render_optimization_comparison(
        const PurgeTowerOptimizationResult& baseline,
        const PurgeTowerOptimizationResult& optimized);

    void render_material_flow_visualization(
        const std::vector<MaterialTransition>& transitions);

    // Analysis visualization
    void render_waste_analysis_chart(const PurgeTowerOptimizationResult& result);
    void render_quality_metrics_dashboard(const PurgeTowerOptimizationResult& result);
    void render_optimization_progress_chart(const std::vector<double>& progress_data);

    // Interactive tools
    void render_tower_editor(PurgeTowerGeometry& geometry);
    void render_transition_analyzer(const std::vector<MaterialTransition>& transitions);
    void render_material_compatibility_matrix(
        const std::vector<config::MaterialProfile>& materials);

    // Real-time monitoring visualization
    void render_monitoring_dashboard(const PurgeTowerMonitor& monitor);
    void render_quality_trend_chart(const std::vector<double>& quality_history);
    void render_waste_trend_chart(const std::vector<double>& waste_history);

private:
    // Visualization settings
    struct VisualizationSettings {
        bool show_wireframe = false;
        bool show_transparency = true;
        bool show_annotations = true;
        bool show_color_gradients = true;
        float animation_speed = 1.0f;
    } viz_settings_;

    void render_tower_base(const PurgeTowerGeometry& geometry);
    void render_tower_layers(const PurgeTowerGeometry& geometry);
    void render_tower_core(const PurgeTowerGeometry& geometry);
    void render_tower_ribs(const PurgeTowerGeometry& geometry);

    void render_material_transition_arc(const MaterialTransition& transition);
    void render_quality_indicator(double quality, const geometry::Point3D& position);
    void render_optimization_annotation(const std::string& text, const geometry::Point3D& position);

    // Chart rendering
    void render_bar_chart(const std::vector<double>& values, const std::vector<std::string>& labels);
    void render_line_chart(const std::vector<double>& values, const std::string& title);
    void render_pie_chart(const std::map<std::string, double>& data);
};

} // namespace multimat
} // namespace turbo_snail