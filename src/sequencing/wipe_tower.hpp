#pragma once

#include <vector>
#include <string>
#include <unordered_map>
#include <memory>
#include "../geometry/polygon.hpp"
#include "../materials/filament_database.hpp"

namespace mako {
namespace sequencing {

/**
 * @brief Material transition information
 */
struct MaterialTransition {
    std::string from_material;          // Source material ID
    std::string to_material;            // Target material ID
    int from_extruder;                  // Source extruder index
    int to_extruder;                    // Target extruder index
    
    double purge_volume;                // mm³ - Required purge volume
    double transition_temperature;      // °C - Optimal transition temperature
    int purge_layers;                   // Layers needed for complete transition
    
    // Transition quality factors
    bool compatible_materials;          // Materials are compatible
    bool temperature_compatible;        // Temperature ranges overlap
    double color_contamination_risk;    // 0.0-1.0 - Risk of color bleeding
    std::string transition_method;      // "purge", "waste_object", "prime_tower"
};

/**
 * @brief Wipe tower configuration
 */
struct WipeTowerConfig {
    // Dimensions
    double width = 20.0;                // mm - Tower width
    double depth = 20.0;                // mm - Tower depth
    double wall_thickness = 1.2;        // mm - Tower wall thickness
    
    // Position
    mako::geometry::Point position = {10.0, 10.0}; // Tower position on bed
    bool auto_position = true;          // Automatically position tower
    
    // Infill and structure
    double infill_density = 15.0;       // % - Tower infill density
    std::string infill_pattern = "grid"; // Tower infill pattern
    bool sparse_layers = true;          // Use sparse infill where possible
    
    // Purging behavior
    double purge_speed = 30.0;          // mm/s - Purge printing speed
    bool optimize_purge_volume = true;  // Optimize purge amounts
    double purge_multiplier = 1.0;      // Global purge volume multiplier
    
    // Advanced options
    bool ramming_enabled = true;        // Enable filament ramming
    double ramming_volume = 15.0;       // mm³ - Volume for ramming
    bool enable_ooze_prevention = true; // Prevent oozing during transitions
    double transition_layer_height = 0.2; // mm - Layer height for transitions
};

/**
 * @brief Purge pattern for wipe tower
 */
struct PurgePattern {
    std::string pattern_name;           // "spiral", "zigzag", "cross", "solid"
    std::vector<mako::geometry::Point> toolpath; // Purge toolpath
    double volume_per_mm = 0.1;         // mm³/mm - Extrusion volume per distance
    double pattern_efficiency = 0.95;   // Pattern volume efficiency
    
    // Pattern-specific parameters
    std::unordered_map<std::string, double> parameters;
};

/**
 * @brief Wipe tower layer information
 */
struct WipeTowerLayer {
    int layer_index;
    double z_height;
    
    std::vector<MaterialTransition> transitions; // Transitions in this layer
    double total_purge_volume;          // mm³ - Total purge volume for layer
    std::vector<PurgePattern> purge_patterns; // Purge patterns used
    
    // Layer geometry
    std::vector<mako::geometry::Polygon> perimeters;
    std::vector<mako::geometry::Polygon> infill_regions;
    
    bool is_sparse_layer = false;       // Layer uses minimal material
    double layer_print_time;            // seconds - Time to print this layer
};

/**
 * @brief Advanced wipe tower optimizer
 */
class WipeTowerOptimizer {
private:
    WipeTowerConfig config_;
    
    // Material database for transition calculations
    mako::materials::FilamentDatabase* material_db_;
    
    // Transition matrix cache
    std::unordered_map<std::string, MaterialTransition> transition_cache_;
    
    // Generated tower data
    std::vector<WipeTowerLayer> tower_layers_;
    double total_waste_volume_ = 0.0;
    
public:
    explicit WipeTowerOptimizer(const WipeTowerConfig& config);
    
    /**
     * @brief Set material database for intelligent purging
     */
    void setMaterialDatabase(mako::materials::FilamentDatabase* db);
    
    /**
     * @brief Calculate optimal purge volumes between materials
     */
    MaterialTransition calculateTransition(
        const std::string& from_material,
        const std::string& to_material,
        int from_extruder,
        int to_extruder
    );
    
    /**
     * @brief Generate optimized wipe tower for print job
     */
    std::vector<WipeTowerLayer> generateWipeTower(
        const std::vector<std::vector<std::string>>& layer_materials, // Layer -> extruder materials
        int total_layers,
        double layer_height
    );
    
    /**
     * @brief Optimize tower positioning on bed
     */
    mako::geometry::Point optimizeTowerPosition(
        const std::vector<mako::geometry::Polygon>& print_objects,
        double bed_width,
        double bed_height
    );
    
    /**
     * @brief Generate G-code for wipe tower layer
     */
    std::string generateLayerGCode(
        const WipeTowerLayer& layer,
        const std::vector<std::string>& active_materials
    );
    
    /**
     * @brief Calculate total waste material volume
     */
    double calculateWasteVolume() const { return total_waste_volume_; }
    
    /**
     * @brief Optimize purge patterns for efficiency
     */
    PurgePattern optimizePurgePattern(
        double required_volume,
        double available_area,
        const std::string& pattern_type = "auto"
    );
    
    /**
     * @brief Advanced multi-material transition strategies
     */
    enum class TransitionStrategy {
        MINIMAL_WASTE,      // Minimize total waste volume
        QUALITY_FOCUSED,    // Prioritize transition quality
        SPEED_OPTIMIZED,    // Minimize transition time  
        BALANCED           // Balance waste, quality, and speed
    };
    
    void setTransitionStrategy(TransitionStrategy strategy);
    
    /**
     * @brief Smart purge volume calculation based on materials
     */
    double calculateSmartPurgeVolume(
        const mako::materials::FilamentSpec& from_material,
        const mako::materials::FilamentSpec& to_material,
        double nozzle_diameter,
        double layer_height
    );
    
    /**
     * @brief Generate ramming sequence for filament changes
     */
    struct RammingSequence {
        std::vector<double> speeds;      // mm/s - Ramming speeds
        std::vector<double> volumes;     // mm³ - Volume per ramming step
        double total_ramming_time;       // seconds
        std::string gcode_sequence;      // G-code for ramming
    };
    
    RammingSequence generateRammingSequence(
        const std::string& material_type,
        double temperature
    );
    
    /**
     * @brief Analyze and optimize multi-material print sequence
     */
    struct SequenceOptimization {
        std::vector<int> optimal_extruder_sequence;
        double total_waste_volume;
        int total_transitions;
        double estimated_waste_cost;     // Cost of wasted material
        std::vector<std::string> optimization_notes;
    };
    
    SequenceOptimization optimizeMaterialSequence(
        const std::vector<std::vector<std::string>>& layer_materials
    );
    
    /**
     * @brief Generate transition matrix for all material combinations
     */
    std::unordered_map<std::string, std::unordered_map<std::string, MaterialTransition>>
    generateTransitionMatrix(const std::vector<std::string>& materials);
    
    /**
     * @brief Advanced ooze prevention during tool changes
     */
    struct OozePrevention {
        double retraction_distance = 5.0; // mm - Extra retraction
        double z_hop_height = 2.0;        // mm - Z-hop during transition
        int cooling_time = 3;             // seconds - Cooling time
        double temperature_reduction = 10.0; // °C - Temp reduction during wait
    };
    
    OozePrevention calculateOozePrevention(
        const std::string& material_type,
        double print_temperature
    );
    
private:
    // Helper methods for tower generation
    std::vector<mako::geometry::Polygon> generateTowerPerimeters(
        double layer_height,
        bool is_sparse_layer = false
    );
    
    std::vector<mako::geometry::Polygon> generateTowerInfill(
        double layer_height,
        double infill_density,
        const std::string& pattern
    );
    
    // Purge pattern generators
    PurgePattern generateSpiralPattern(double volume, double area);
    PurgePattern generateZigzagPattern(double volume, double area);
    PurgePattern generateCrossPattern(double volume, double area);
    PurgePattern generateSolidPattern(double volume, double area);
    
    // Optimization helpers
    double calculateTransitionQuality(const MaterialTransition& transition);
    double estimateTransitionTime(const MaterialTransition& transition);
    
    // Material compatibility analysis
    bool areMaterialsCompatible(
        const mako::materials::FilamentSpec& mat1,
        const mako::materials::FilamentSpec& mat2
    );
    
    double calculateColorContaminationRisk(
        const mako::materials::FilamentColor& from_color,
        const mako::materials::FilamentColor& to_color
    );
    
    // Tower placement optimization
    std::vector<mako::geometry::Point> findValidTowerPositions(
        const std::vector<mako::geometry::Polygon>& obstacles,
        double bed_width,
        double bed_height
    );
    
    double scoreTowerPosition(
        const mako::geometry::Point& position,
        const std::vector<mako::geometry::Polygon>& print_objects
    );
    
    // G-code generation helpers
    std::string generatePurgeGCode(const PurgePattern& pattern, int extruder);
    std::string generateToolChange(int from_extruder, int to_extruder);
    std::string generateTemperatureControl(double temperature, int extruder);
};

/**
 * @brief Multi-material print optimizer
 */
class MultiMaterialOptimizer {
private:
    WipeTowerOptimizer* tower_optimizer_;
    
public:
    explicit MultiMaterialOptimizer(WipeTowerOptimizer* tower_optimizer);
    
    /**
     * @brief Optimize entire multi-material print job
     */
    struct OptimizationResult {
        std::vector<WipeTowerLayer> optimized_tower;
        double total_material_savings;    // mm³ saved through optimization
        double print_time_impact;         // seconds added/saved
        std::vector<std::string> recommendations;
    };
    
    OptimizationResult optimizePrintJob(
        const std::vector<std::vector<std::string>>& layer_materials,
        const std::vector<mako::geometry::Polygon>& print_geometry
    );
    
    /**
     * @brief Analyze material usage and suggest optimizations
     */
    struct UsageAnalysis {
        std::unordered_map<std::string, double> material_volumes; // Material -> volume used
        std::unordered_map<std::string, double> waste_volumes;    // Material -> volume wasted
        double total_efficiency;          // % material efficiency
        std::vector<std::string> suggestions;
    };
    
    UsageAnalysis analyzeMaterialUsage(
        const std::vector<WipeTowerLayer>& tower_layers
    );
    
    /**
     * @brief Smart material assignment for multi-color prints
     */
    std::unordered_map<std::string, int> optimizeExtruderAssignment(
        const std::vector<std::string>& required_materials,
        int available_extruders
    );
};

} // namespace sequencing
} // namespace mako