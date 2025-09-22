#pragma once

#include <vector>
#include <string>
#include <map>
#include <set>
#include <memory>
#include <functional>
#include "../types.hpp"
#include "material_profile.hpp"
#include "multi_material_mesh.hpp"

namespace turbo_snail {
namespace multimat {

// Tool change operation
struct ToolChange {
    int from_tool;                         // Current tool index
    int to_tool;                           // Target tool index
    double layer_z;                        // Z height where change occurs
    geometry::Point3D position;            // Position where change occurs
    double purge_volume;                    // Volume to purge (mm³)
    double wipe_distance;                  // Distance to wipe (mm)
    double temperature_change;             // Temperature difference (°C)
    double estimated_time;                 // Time for change (seconds)

    // Validation and metadata
    bool is_required;                      // Change is mandatory
    bool is_optimized;                     // Change has been optimized
    std::string optimization_notes;        // Notes about optimization
};

// Material transition sequence
struct MaterialSequence {
    int sequence_id;                       // Unique sequence identifier
    std::vector<int> material_order;       // Order of materials in sequence
    std::vector<ToolChange> tool_changes; // Tool changes in this sequence
    double total_time;                     // Total time for sequence
    double total_purge_volume;             // Total purge volume
    int tool_change_count;                 // Number of tool changes

    // Performance metrics
    double efficiency_score;               // 0.0-1.0 (higher is better)
    double material_waste_percentage;      // Percentage of material wasted
};

// Purge tower configuration
struct PurgeTowerConfig {
    bool enabled;                          // Enable purge tower generation
    geometry::Point3D position;            // Tower position on bed
    double width;                          // Tower width (mm)
    double length;                         // Tower length (mm)
    double layer_height;                   // Tower layer height (mm)
    double brim_width;                     // Brim width for adhesion (mm)

    // Advanced purge strategies
    enum class PurgeStrategy {
        FIXED_VOLUME,                      // Fixed purge volume per change
        ADAPTIVE_VOLUME,                   // Adaptive volume based on material difference
        MINIMAL_WASTE,                     // Minimal waste strategy
        QUALITY_PRIORITY                   // Quality over waste reduction
    };

    PurgeStrategy strategy;                // Purge strategy to use
    double base_purge_volume;              // Base purge volume (mm³)
    double volume_multiplier;              // Volume multiplier for material changes

    // Material-specific purge settings
    std::map<std::string, double> material_purge_volumes; // Material-specific base volumes
    std::map<std::pair<std::string, std::string>, double> transition_purge_multipliers; // Material transition multipliers

    // Tower design
    bool enable_infill_optimization;       // Optimize infill for purge tower
    double infill_density;                 // Tower infill density (0.0-1.0)
    std::string infill_pattern;            // Infill pattern for tower
    bool enable_hollow_core;               // Create hollow core for material savings
    double core_diameter_ratio;            // Core diameter ratio (0.0-1.0)

    // Placement optimization
    bool auto_position;                    // Automatically position tower
    double min_distance_from_model;        // Minimum distance from model (mm)
    bool consider_bed_adhesion;            // Consider bed adhesion requirements
};

// Wipe and prime configuration
struct WipePrimeConfig {
    // Wipe settings
    bool enable_wipe;                       // Enable wiping after tool changes
    double wipe_distance;                   // Distance to wipe (mm)
    double wipe_speed;                      // Wipe speed (mm/s)
    std::string wipe_pattern;              // Wipe pattern ("line", "circle", "spiral")

    // Prime settings
    bool enable_prime;                      // Enable priming before tool use
    double prime_volume;                    // Prime volume (mm³)
    double prime_speed;                     // Prime speed (mm/s)
    int prime_lines;                        // Number of prime lines

    // Wipe location options
    enum class WipeLocation {
        PURGE_TOWER,                       // Wipe at purge tower
        DEDICATED_AREA,                    // Dedicated wipe area
        MODEL_PERIMETER,                    // Wipe on model perimeter
        SMART_LOCATION                     // Intelligent location selection
    };

    WipeLocation wipe_location;            // Where to perform wiping
    geometry::Point3D custom_wipe_point;   // Custom wipe location

    // Prime pillar configuration
    bool enable_prime_pillar;               // Enable prime pillar generation
    geometry::Point3D pillar_position;     // Pillar position
    double pillar_diameter;                // Pillar diameter (mm)
    double pillar_height;                   // Pillar height (mm)
};

// Temperature management for multi-material
struct TemperatureManager {
    // Tool temperature settings
    std::map<int, double> tool_temperatures;          // Active temperature per tool
    std::map<int, double> tool_standby_temperatures;  // Standby temperature per tool
    std::map<int, double> tool_max_temperatures;      // Maximum temperature per tool

    // Temperature change scheduling
    struct TemperatureChange {
        int tool_index;                       // Tool to change
        double target_temperature;            // Target temperature
        double current_temperature;            // Current temperature
        double estimated_time;                // Time to reach target (seconds)
        bool wait_for_completion;             // Wait for temperature to reach target
        geometry::Point3D position;            // Position during change
    };

    // Temperature optimization
    bool enable_preheat;                     // Preheat tools before use
    double preheat_lead_time;               // Lead time for preheating (seconds)
    double cooldown_threshold;             // Threshold for cooling (°C)
    bool enable_smart_cooling;             // Smart cooling optimization

    // Temperature monitoring
    double max_temperature_gradient;        // Maximum temp change rate (°C/s)
    std::vector<TemperatureChange> temperature_schedule; // Schedule of temperature changes

    // Validation
    bool validate_temperatures() const;
    std::vector<std::string> get_temperature_warnings() const;
};

// Tool change optimization engine
class ToolChangeOptimizer {
public:
    ToolChangeOptimizer();
    ~ToolChangeOptimizer() = default;

    // Optimization strategies
    enum class OptimizationStrategy {
        MINIMAL_CHANGES,                    // Minimize number of tool changes
        MINIMAL_PURGE,                      // Minimize purge volume
        BALANCED,                           // Balance between changes and purge
        QUALITY_PRIORITY,                   // Prioritize print quality
        SPEED_PRIORITY                      // Prioritize print speed
    };

    // Main optimization interface
    MaterialSequence optimize_material_sequence(
        const std::vector<int>& material_order,
        const MultiMaterialMesh& mesh,
        const std::vector<double>& layer_heights,
        OptimizationStrategy strategy = OptimizationStrategy::BALANCED);

    // Tool change planning
    std::vector<ToolChange> plan_tool_changes(
        const MaterialSequence& sequence,
        const PurgeTowerConfig& purge_config,
        const WipePrimeConfig& wipe_config,
        const TemperatureManager& temp_manager);

    // Purge tower optimization
    PurgeTowerConfig optimize_purge_tower(
        const std::vector<ToolChange>& tool_changes,
        const geometry::Point3D& model_bounds_min,
        const geometry::Point3D& model_bounds_max);

    // Wipe and prime optimization
    WipePrimeConfig optimize_wipe_prime(
        const std::vector<ToolChange>& tool_changes,
        const PurgeTowerConfig& purge_config);

    // Temperature scheduling
    TemperatureManager optimize_temperature_schedule(
        const std::vector<ToolChange>& tool_changes,
        const std::map<int, double>& material_temperatures);

    // Performance analysis
    double calculate_total_time(const std::vector<ToolChange>& tool_changes) const;
    double calculate_total_purge_volume(const std::vector<ToolChange>& tool_changes) const;
    double calculate_efficiency_score(const MaterialSequence& sequence) const;

    // Configuration
    void set_optimization_strategy(OptimizationStrategy strategy);
    void set_progress_callback(std::function<void(double)> callback);
    void enable_detailed_logging(bool enabled);

    // Advanced optimization features
    bool enable_layer_aware_optimization;   // Consider layer-by-layer requirements
    bool enable_geometry_aware_optimization; // Consider model geometry
    bool enable_material_property_optimization; // Consider material properties

    // Validation and analysis
    bool validate_optimization(const MaterialSequence& sequence) const;
    std::vector<std::string> get_optimization_report(const MaterialSequence& sequence) const;
    std::map<std::string, double> get_performance_metrics(const MaterialSequence& sequence) const;

private:
    OptimizationStrategy current_strategy_;
    std::function<void(double)> progress_callback_;
    bool detailed_logging_;

    // Material compatibility data
    std::map<std::pair<std::string, std::string>, double> material_transition_costs_;
    std::map<std::pair<std::string, std::string>, double> material_compatibility_scores_;

    // Internal optimization algorithms
    std::vector<int> optimize_material_order_tsp(const std::vector<int>& materials);
    double calculate_transition_cost(const std::string& from, const std::string& to) const;
    double calculate_purge_volume(const std::string& from, const std::string& to, const PurgeTowerConfig& config) const;

    // Layer-aware optimization
    std::vector<std::vector<int>> group_by_layer_requirements(
        const std::vector<int>& material_order,
        const MultiMaterialMesh& mesh,
        const std::vector<double>& layer_heights);

    // Geometry-aware optimization
    geometry::Point3D find_optimal_purge_location(
        const geometry::Point3D& model_bounds_min,
        const geometry::Point3D& model_bounds_max,
        const std::vector<geometry::Point3D>& tool_change_positions);

    // Temperature optimization
    std::vector<TemperatureManager::TemperatureChange> schedule_temperature_changes(
        const std::vector<ToolChange>& tool_changes,
        const std::map<int, double>& material_temperatures);

    // Utility methods
    void build_material_transition_database();
    void update_progress(double progress);
    void log_optimization_step(const std::string& step, double progress);
};

// Smart tool change predictor
class ToolChangePredictor {
public:
    ToolChangePredictor();
    ~ToolChangePredictor() = default;

    // Predict optimal tool changes
    std::vector<ToolChange> predict_tool_changes(
        const MultiMaterialMesh& mesh,
        const std::vector<double>& layer_heights,
        int lookahead_layers = 5);

    // Analyze tool change patterns
    struct ToolChangePattern {
        std::vector<int> tool_sequence;    // Sequence of tool changes
        double frequency;                   // How often this pattern occurs
        double efficiency_score;            // Efficiency of this pattern
        std::string pattern_type;           // Type of pattern
    };

    std::vector<ToolChangePattern> analyze_patterns(const std::vector<ToolChange>& tool_changes);
    ToolChangePattern find_optimal_pattern(const std::vector<ToolChange>& tool_changes);

    // Adaptive optimization
    bool adapt_to_printing_conditions(
        const std::vector<ToolChange>& actual_changes,
        std::vector<ToolChange>& predicted_changes);

    // Performance metrics
    double get_prediction_accuracy() const;
    double get_optimization_improvement() const;

private:
    std::vector<ToolChange> historical_changes_;
    double prediction_accuracy_;
    double optimization_improvement_;

    // Pattern recognition
    std::vector<ToolChangePattern> known_patterns_;
    void update_patterns(const std::vector<ToolChange>& new_changes);
    ToolChangePattern recognize_pattern(const std::vector<ToolChange>& changes);
};

} // namespace multimat
} // namespace turbo_snail