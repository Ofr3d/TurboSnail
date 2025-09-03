/**
 * @file adaptive_infill.hpp
 * @brief Adaptive infill system for part strengthening and optimization
 * 
 * Implements intelligent infill density variation based on:
 * - Geometric stress analysis (thick vs thin sections)
 * - Load path detection (where forces flow through part)
 * - Critical zone identification (areas prone to failure)
 * - Material optimization (strength where needed, speed where safe)
 */

#pragma once

#include "../geometry/geometry_types.hpp"
#include "../config/print_config.hpp"
#include <vector>
#include <unordered_map>

namespace turbo_snail {
namespace slicing {

/**
 * @brief Stress analysis levels for adaptive infill
 */
enum class StressLevel {
    MINIMAL,        // 5-10% infill - non-critical areas
    LOW,           // 15-25% infill - standard areas  
    MEDIUM,        // 30-50% infill - load-bearing areas
    HIGH,          // 60-80% infill - critical stress zones
    MAXIMUM        // 90-100% infill - extreme stress points
};

/**
 * @brief Infill pattern optimization for different stress levels
 */
enum class StrengthPattern {
    SPARSE_GRID,    // Fast printing for low-stress areas
    HONEYCOMB,      // Good strength/weight ratio
    GYROID,         // Maximum strength per material  
    CROSS_HATCH,    // Directional strength
    SOLID           // Maximum strength (100% infill)
};

/**
 * @brief Critical zone definition
 */
struct CriticalZone {
    geometry::Polygon area;
    StressLevel stress_level = StressLevel::MEDIUM;
    StrengthPattern optimal_pattern = StrengthPattern::GYROID;
    double infill_density = 0.4;           // 40% density
    double load_direction_angle = 0.0;     // radians - primary load direction
    
    // Zone properties
    double wall_thickness = 1.0;           // mm - estimated thickness
    bool is_thin_section = false;          // Requires special handling
    bool is_load_bearing = false;          // Critical structural element
    bool is_connection_point = false;      // Joins multiple sections
    
    // Quality metrics
    double failure_risk_score = 0.5;      // 0.0-1.0 (higher = more risk)
    double strength_requirement = 0.5;    // 0.0-1.0 (higher = more strength)
};

/**
 * @brief Adaptive infill layer result
 */
struct AdaptiveInfillLayer {
    std::vector<CriticalZone> stress_zones;
    geometry::Polygons high_density_regions;   // 60%+ infill
    geometry::Polygons medium_density_regions; // 30-60% infill  
    geometry::Polygons low_density_regions;    // 15-30% infill
    geometry::Polygons minimal_regions;        // 5-15% infill
    
    // Layer analysis results
    double average_wall_thickness = 2.0;       // mm
    double max_stress_concentration = 1.0;     // Stress multiplier
    int critical_zones_count = 0;
    
    // Material optimization
    double material_saved = 0.0;              // mm³ saved vs uniform infill
    double strength_improvement = 0.0;        // Estimated strength increase
    double print_time_reduction = 0.0;        // Minutes saved
};

/**
 * @brief Adaptive infill parameters
 */
struct AdaptiveInfillParams {
    // Stress analysis settings
    bool enable_geometric_analysis = true;
    bool enable_thickness_analysis = true;
    bool enable_load_path_detection = true;
    
    // Density range settings
    double min_infill_density = 0.05;         // 5% minimum
    double max_infill_density = 0.90;         // 90% maximum
    double standard_infill_density = 0.20;    // 20% baseline
    
    // Critical zone detection
    double thin_wall_threshold = 1.5;         // mm - below this is "thin"
    double thick_section_threshold = 10.0;    // mm - above this is "thick"
    double stress_concentration_factor = 2.0; // Multiplier for stress zones
    
    // Load path analysis
    bool detect_load_paths = true;
    double load_path_reinforcement = 0.3;     // 30% density increase
    double connection_point_boost = 0.5;      // 50% density increase
    
    // Pattern selection
    bool optimize_pattern_per_zone = true;
    bool use_directional_infill = true;       // Align with load direction
    double pattern_transition_zone = 3.0;     // mm gradual pattern change
    
    // Performance settings
    bool enable_parallel_analysis = true;
    double analysis_resolution = 0.5;         // mm grid resolution
    int max_critical_zones = 20;              // Limit complexity
    
    // Quality vs speed balance
    double quality_priority = 0.7;            // 0.0=speed, 1.0=quality
    bool enable_stress_visualization = false;  // Debug output
};

/**
 * @brief Adaptive infill generator for intelligent part strengthening
 */
class AdaptiveInfillGenerator {
public:
    /**
     * @brief Constructor
     */
    AdaptiveInfillGenerator();
    
    /**
     * @brief Destructor
     */
    ~AdaptiveInfillGenerator();
    
    /**
     * @brief Generate adaptive infill for a layer
     * @param layer_contours Layer boundary polygons
     * @param perimeter_paths Perimeter boundaries
     * @param z_height Current layer height
     * @param layer_index Layer number for analysis
     * @param params Adaptive infill parameters
     * @return Complete adaptive infill analysis and zones
     */
    AdaptiveInfillLayer generate_adaptive_infill(
        const geometry::Polygons& layer_contours,
        const std::vector<geometry::Polygon>& perimeter_paths,
        double z_height,
        int layer_index,
        const AdaptiveInfillParams& params
    );
    
    /**
     * @brief Analyze geometric stress patterns in layer
     * @param contours Layer boundary polygons
     * @param params Analysis parameters
     * @return Vector of identified critical zones
     */
    std::vector<CriticalZone> analyze_geometric_stress(
        const geometry::Polygons& contours,
        const AdaptiveInfillParams& params
    );
    
    /**
     * @brief Calculate wall thickness map for stress analysis
     * @param contours Layer boundaries
     * @param resolution Analysis grid resolution (mm)
     * @return Thickness map with coordinates and thickness values
     */
    std::unordered_map<std::pair<int, int>, double> calculate_thickness_map(
        const geometry::Polygons& contours,
        double resolution
    );
    
    /**
     * @brief Detect load paths through geometry
     * @param contours Layer boundaries  
     * @param thickness_map Wall thickness data
     * @param params Analysis parameters
     * @return Critical zones with load path information
     */
    std::vector<CriticalZone> detect_load_paths(
        const geometry::Polygons& contours,
        const std::unordered_map<std::pair<int, int>, double>& thickness_map,
        const AdaptiveInfillParams& params
    );
    
    /**
     * @brief Optimize infill patterns for each stress zone
     * @param zones Critical zones to optimize
     * @param params Pattern selection parameters
     */
    void optimize_infill_patterns(
        std::vector<CriticalZone>& zones,
        const AdaptiveInfillParams& params
    );

private:
    // Geometric analysis algorithms
    double calculate_local_thickness(
        const geometry::Point2D& point,
        const geometry::Polygons& contours,
        double max_search_radius = 10.0
    );
    
    StressLevel classify_stress_level(
        double thickness,
        double curvature,
        double proximity_to_edge,
        const AdaptiveInfillParams& params
    );
    
    StrengthPattern select_optimal_pattern(
        StressLevel stress_level,
        double thickness,
        double load_angle,
        const AdaptiveInfillParams& params
    );
    
    // Load path detection
    std::vector<geometry::Point2D> trace_load_path(
        const geometry::Point2D& start,
        const geometry::Point2D& end,
        const std::unordered_map<std::pair<int, int>, double>& thickness_map,
        double resolution
    );
    
    bool is_load_bearing_section(
        const geometry::Polygon& section,
        const std::unordered_map<std::pair<int, int>, double>& thickness_map
    );
    
    // Critical zone merging and optimization
    void merge_overlapping_zones(std::vector<CriticalZone>& zones);
    void smooth_zone_transitions(std::vector<CriticalZone>& zones, double transition_distance);
    
    // Material and time calculations
    double calculate_material_usage(
        const std::vector<CriticalZone>& zones,
        const AdaptiveInfillParams& params
    );
    
    double estimate_print_time_impact(
        const std::vector<CriticalZone>& zones,
        const AdaptiveInfillParams& params
    );
    
    // Utility functions
    double calculate_curvature(const geometry::Polygon& contour, size_t point_index);
    double distance_to_edge(const geometry::Point2D& point, const geometry::Polygons& contours);
    
    // Hash function for coordinate pairs (for thickness map)
    struct PairHash {
        size_t operator()(const std::pair<int, int>& p) const {
            return std::hash<int>()(p.first) ^ (std::hash<int>()(p.second) << 1);
        }
    };
    
    // Statistics and debugging
    struct AnalysisStats {
        int zones_analyzed = 0;
        int critical_zones_found = 0;
        double total_analysis_time = 0.0;
        double average_thickness = 0.0;
        double material_optimization_ratio = 1.0;
    };
    
    AnalysisStats stats_;
    
    // Progress callback
    std::function<void(double)> progress_callback_;
    void update_progress(double progress);
};

/**
 * @brief High-level convenience functions
 */

/**
 * @brief Simple adaptive infill with automatic parameters
 * @param contours Layer boundary polygons
 * @param base_density Base infill density (will be varied)
 * @return Vector of critical zones with adaptive densities
 */
std::vector<CriticalZone> generate_simple_adaptive_infill(
    const geometry::Polygons& contours,
    double base_density = 0.20
);

/**
 * @brief Calculate strength improvement from adaptive infill
 * @param uniform_density Original uniform density
 * @param adaptive_zones Adaptive zone configuration
 * @return Estimated strength improvement factor (1.0 = no change)
 */
double calculate_strength_improvement(
    double uniform_density,
    const std::vector<CriticalZone>& adaptive_zones
);

/**
 * @brief Calculate material savings from adaptive infill
 * @param uniform_density Original uniform density
 * @param adaptive_zones Adaptive zone configuration
 * @param layer_area Total layer area (mm²)
 * @return Material volume saved (mm³)
 */
double calculate_material_savings(
    double uniform_density,
    const std::vector<CriticalZone>& adaptive_zones,
    double layer_area
);

} // namespace slicing
} // namespace turbo_snail