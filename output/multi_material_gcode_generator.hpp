#pragma once

#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <map>
#include "gcode_generator.hpp"
#include "../engine/multimat/multi_material_mesh.hpp"
#include "../engine/multimat/tool_change_optimizer.hpp"
#include "../engine/config/material_profile.hpp"

namespace turbo_snail {
namespace output {

// Multi-material G-code generation settings
struct MultiMaterialGCodeSettings : public GCodeSettings {
    // Multi-material specific settings
    bool enable_multi_material = true;
    int max_tools = 4;                           // Maximum number of tools (T0, T1, T2, T3)
    std::string printer_type = "generic";       // "bambu_ams", "prusa_mmu", "generic"

    // Tool change settings
    bool enable_tool_change_commands = true;
    double tool_change_time = 3.0;              // seconds per tool change
    std::string tool_change_gcode = "T{tool}";   // Tool change command template

    // Temperature management
    bool enable_temperature_management = true;
    bool enable_preheat = true;
    double preheat_lead_time = 30.0;             // seconds
    std::map<int, double> tool_temperatures;     // Tool-specific temperatures
    std::map<int, double> standby_temperatures;  // Standby temperatures

    // Purge tower settings
    bool enable_purge_tower = true;
    multimat::PurgeTowerConfig purge_tower_config;

    // Wipe and prime settings
    multimat::WipePrimeConfig wipe_prime_config;

    // Material-specific settings
    std::map<int, config::MaterialProfile> material_profiles;
    std::map<int, double> material_flow_multipliers;

    // Advanced features
    bool enable_smart_tool_change_optimization = true;
    bool enable_adaptive_purging = true;
    bool enable_temperature_optimization = true;
    bool enable_waste_reduction = true;

    // AMS/MMU specific settings
    struct AMSSettings {
        bool enable_ams_commands = false;
        std::string ams_load_gcode = "M400 L{slot}";    // AMS load command
        std::string ams_unload_gcode = "M400 U{slot}";  // AMS unload command
        int ams_slots = 4;                             // Number of AMS slots
        bool enable_filament_runout_sensor = true;
        bool enable_automatic_filament_reloading = true;
    };

    AMSSettings ams_settings;

    // Prusa MMU specific settings
    struct MMUSettings {
        bool enable_mmu_commands = false;
        std::string mmu_select_gcode = "T{tool}";      // MMU select command
        std::string mmu_load_gcode = "M703";           // MMU load command
        std::string mmu_unload_gcode = "M702";         // MMU unload command
        int mmu_tools = 5;                             // Number of MMU tools
        bool enable_bowden_length_compensation = true;
        double bowden_length = 500.0;                  // mm
    };

    MMUSettings mmu_settings;

    // Optimization settings
    multimat::ToolChangeOptimizer::OptimizationStrategy optimization_strategy =
        multimat::ToolChangeOptimizer::OptimizationStrategy::BALANCED;

    // Validation
    bool validate() const;
    std::vector<std::string> get_validation_errors() const;
};

// Multi-material G-code result with enhanced statistics
struct MultiMaterialGCodeResult : public GCodeResult {
    // Multi-material specific statistics
    std::map<int, double> material_usage_mm;         // Filament usage per material (mm)
    std::map<int, double> material_usage_grams;       // Filament usage per material (grams)
    std::map<int, double> material_cost;              // Cost per material
    std::map<int, size_t> tool_usage_count;           // Usage count per tool
    double total_waste_volume = 0.0;                  // Total waste volume (mm³)
    double purge_tower_volume = 0.0;                 // Purge tower volume (mm³)

    // Tool change statistics
    std::vector<multimat::ToolChange> tool_changes;   // All tool changes performed
    double total_tool_change_time = 0.0;              // Total time spent on tool changes
    double average_tool_change_time = 0.0;            // Average time per tool change

    // Temperature statistics
    std::vector<multimat::TemperatureManager::TemperatureChange> temperature_changes;
    double total_temperature_time = 0.0;              // Total time spent on temperature changes

    // Material transition statistics
    std::map<std::pair<int, int>, int> transition_counts;  // Count of each material transition
    std::map<std::pair<int, int>, double> transition_costs;   // Cost of each transition

    // Print time analysis
    double estimated_print_time_excluding_changes = 0.0;  // Print time without tool changes
    double tool_change_percentage = 0.0;                   // Percentage of time spent on tool changes

    // Validation and warnings
    std::vector<std::string> multi_material_warnings;
    std::vector<std::string> optimization_notes;
};

/**
 * @brief Industrial-grade multi-material G-code generator
 *
 * This class extends the base GCodeGenerator with advanced multi-material capabilities
 * including tool change optimization, purge tower generation, temperature management,
 * and printer-specific multi-material system support.
 */
class MultiMaterialGCodeGenerator : public GCodeGenerator {
public:
    MultiMaterialGCodeGenerator();
    ~MultiMaterialGCodeGenerator() = default;

    /**
     * @brief Generate multi-material G-code from sliced contours
     * @param layer_contours Vector of polygon contours for each layer
     * @param layer_heights Z-heights for each layer
     * @param mesh Multi-material mesh with material assignments
     * @param settings Multi-material G-code generation settings
     * @return Multi-material G-code result with enhanced statistics
     */
    MultiMaterialGCodeResult generate_multi_material_gcode(
        const std::vector<geometry::Polygons>& layer_contours,
        const std::vector<double>& layer_heights,
        const multimat::MultiMaterialMesh& mesh,
        const MultiMaterialGCodeSettings& settings);

    /**
     * @brief Generate multi-material G-code with advanced optimization
     * @param layer_contours Vector of polygon contours for each layer
     * @param layer_heights Z-heights for each layer
     * @param mesh Multi-material mesh with material assignments
     * @param settings Multi-material G-code generation settings
     * @param enable_advanced_optimization Enable advanced industrial optimization
     * @return Multi-material G-code result with optimization data
     */
    MultiMaterialGCodeResult generate_advanced_multi_material_gcode(
        const std::vector<geometry::Polygons>& layer_contours,
        const std::vector<double>& layer_heights,
        const multimat::MultiMaterialMesh& mesh,
        const MultiMaterialGCodeSettings& settings,
        bool enable_advanced_optimization = true);

    /**
     * @brief Set multi-material optimization callbacks
     */
    void set_optimization_progress_callback(std::function<void(double, const std::string&)> callback);
    void set_material_usage_callback(std::function<void(const std::map<int, double>&)> callback);

    // Printer-specific G-code generation
    MultiMaterialGCodeResult generate_bambu_ams_gcode(
        const std::vector<geometry::Polygons>& layer_contours,
        const std::vector<double>& layer_heights,
        const multimat::MultiMaterialMesh& mesh,
        const MultiMaterialGCodeSettings& settings);

    MultiMaterialGCodeResult generate_prusa_mmu_gcode(
        const std::vector<geometry::Polygons>& layer_contours,
        const std::vector<double>& layer_heights,
        const multimat::MultiMaterialMesh& mesh,
        const MultiMaterialGCodeSettings& settings);

    MultiMaterialGCodeResult generate_generic_multi_tool_gcode(
        const std::vector<geometry::Polygons>& layer_contours,
        const std::vector<double>& layer_heights,
        const multimat::MultiMaterialMesh& mesh,
        const MultiMaterialGCodeSettings& settings);

    // Optimization and analysis
    multimat::MaterialSequence optimize_material_sequence(
        const std::vector<int>& material_order,
        const multimat::MultiMaterialMesh& mesh,
        const std::vector<double>& layer_heights);

    std::vector<multimat::ToolChange> optimize_tool_changes(
        const multimat::MaterialSequence& sequence,
        const MultiMaterialGCodeSettings& settings);

    // Configuration
    void set_optimization_strategy(multimat::ToolChangeOptimizer::OptimizationStrategy strategy);
    void enable_detailed_optimization_logging(bool enabled);
    void enable_waste_reduction(bool enabled);

    // Analysis and validation
    bool validate_multi_material_setup(const multimat::MultiMaterialMesh& mesh,
                                      const MultiMaterialGCodeSettings& settings,
                                      std::vector<std::string>& errors);

    std::map<std::string, double> analyze_material_efficiency(const MultiMaterialGCodeResult& result);
    std::vector<std::string> get_optimization_recommendations(const MultiMaterialGCodeResult& result);

private:
    // Multi-material state
    int current_tool_ = 0;
    std::map<int, double> current_temperatures_;
    std::map<int, bool> tool_is_ready_;
    std::map<int, double> material_usage_mm_;
    std::map<int, double> material_usage_grams_;

    // Optimization components
    std::unique_ptr<multimat::ToolChangeOptimizer> tool_change_optimizer_;
    std::unique_ptr<multimat::ToolChangePredictor> tool_change_predictor_;

    // Current settings
    MultiMaterialGCodeSettings current_settings_;
    multimat::MultiMaterialMesh current_mesh_;

    // Callbacks
    std::function<void(double, const std::string&)> optimization_progress_callback_;
    std::function<void(const std::map<int, double>&)> material_usage_callback_;

    // Statistics tracking
    MultiMaterialGCodeResult current_result_;

    // Multi-material G-code generation methods
    void generate_multi_material_header(const MultiMaterialGCodeSettings& settings);
    void generate_multi_material_footer(const MultiMaterialGCodeSettings& settings);
    void generate_purge_tower_gcode(const multimat::PurgeTowerConfig& config,
                                   const std::vector<double>& layer_heights);
    void generate_tool_change_gcode(const multimat::ToolChange& change,
                                   const MultiMaterialGCodeSettings& settings);

    // Tool change execution
    void execute_tool_change(int from_tool, int to_tool,
                            double layer_z,
                            const MultiMaterialGCodeSettings& settings);

    // Temperature management
    void manage_tool_temperature(int tool_index, double target_temperature,
                               const MultiMaterialGCodeSettings& settings);
    void generate_temperature_change_gcode(const multimat::TemperatureManager::TemperatureChange& change);

    // Purge and wipe operations
    void generate_purge_sequence(const multimat::ToolChange& change,
                                const MultiMaterialGCodeSettings& settings);
    void generate_wipe_sequence(const multimat::ToolChange& change,
                              const MultiMaterialGCodeSettings& settings);
    void generate_prime_sequence(int tool_index,
                               const MultiMaterialGCodeSettings& settings);

    // Printer-specific implementations
    void generate_bambu_ams_tool_change(int from_tool, int to_tool,
                                       const MultiMaterialGCodeSettings& settings);
    void generate_prusa_mmu_tool_change(int from_tool, int to_tool,
                                      const MultiMaterialGCodeSettings& settings);
    void generate_generic_tool_change(int from_tool, int to_tool,
                                    const MultiMaterialGCodeSettings& settings);

    // Material-specific layer generation
    void generate_multi_material_layer(const geometry::Polygons& contours,
                                      double layer_z,
                                      size_t layer_index,
                                      const std::vector<int>& material_order,
                                      const MultiMaterialGCodeSettings& settings);

    // Optimization integration
    void integrate_optimization_results(const multimat::MaterialSequence& sequence,
                                      const std::vector<multimat::ToolChange>& tool_changes);

    // Enhanced material usage calculation
    void calculate_enhanced_material_usage(const std::vector<geometry::Polygons>& layer_contours,
                                          const std::vector<double>& layer_heights,
                                          const multimat::MultiMaterialMesh& mesh);

    // Validation and analysis
    bool validate_tool_change_sequence(const std::vector<multimat::ToolChange>& tool_changes);
    std::vector<std::string> analyze_print_quality(const MultiMaterialGCodeResult& result);

    // Utility methods
    void update_optimization_progress(double progress, const std::string& step);
    void update_material_usage(int material_id, double length_mm);
    std::string format_tool_change_gcode(const std::string& template_str, int tool_index) const;
    double calculate_material_weight(int material_id, double length_mm) const;

    // AMS/MMU specific methods
    void generate_ams_load_sequence(int tool_index, const MultiMaterialGCodeSettings& settings);
    void generate_mmu_load_sequence(int tool_index, const MultiMaterialGCodeSettings& settings);
    void generate_filament_unload_sequence(int tool_index, const MultiMaterialGCodeSettings& settings);

    // Advanced optimization methods
    multimat::MaterialSequence predict_optimal_material_sequence(
        const multimat::MultiMaterialMesh& mesh,
        const std::vector<double>& layer_heights);

    std::vector<multimat::ToolChange> adapt_tool_changes_to_printing_conditions(
        const std::vector<multimat::ToolChange>& predicted_changes,
        const multimat::MultiMaterialMesh& mesh,
        const std::vector<double>& layer_heights);
};

// Multi-material G-code utilities
namespace multi_material_gcode_utils {
    /**
     * @brief Calculate material cost based on usage and material properties
     */
    double calculate_material_cost(const config::MaterialProfile& material,
                                  double length_mm,
                                  double cost_per_kg = 25.0);

    /**
     * @brief Estimate print time including tool changes
     */
    double estimate_multi_material_print_time(const std::string& gcode,
                                              const std::vector<multimat::ToolChange>& tool_changes);

    /**
     * @brief Calculate material waste for multi-material prints
     */
    double calculate_material_waste(const std::vector<multimat::ToolChange>& tool_changes,
                                   const multimat::PurgeTowerConfig& purge_config);

    /**
     * @brief Optimize purge tower placement on build plate
     */
    geometry::Point3D optimize_purge_tower_placement(
        const geometry::Point3D& model_bounds_min,
        const geometry::Point3D& model_bounds_max,
        const std::vector<geometry::Point3D>& tool_change_positions);

    /**
     * @brief Validate multi-material G-code syntax
     */
    bool validate_multi_material_gcode(const std::string& gcode,
                                       std::vector<std::string>& errors);

    /**
     * @brief Generate material usage report
     */
    std::string generate_material_usage_report(const MultiMaterialGCodeResult& result);

    /**
     * @brief Generate tool change analysis report
     */
    std::string generate_tool_change_report(const MultiMaterialGCodeResult& result);
}

} // namespace output
} // namespace turbo_snail