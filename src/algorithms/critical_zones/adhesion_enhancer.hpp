#pragma once

#include "zone_detector.hpp"
#include "../../core/geometry/geometry_types.hpp"
#include "../../core/io/gcode_writer.hpp"
#include <vector>

namespace mako::algorithms {

// Enhancement application result
struct EnhancementResult {
    geometry::ToolPath enhanced_toolpath;
    int zones_enhanced = 0;
    int segments_modified = 0;
    
    // Performance improvements
    double estimated_strength_gain = 0.0;    // % improvement
    double adhesion_improvement = 0.0;       // % better layer adhesion
    double failure_risk_reduction = 0.0;     // % risk reduction
    
    // Enhancement statistics
    double average_width_increase = 0.0;     // mm
    double average_speed_reduction = 0.0;    // %
    double total_enhancement_length = 0.0;   // mm of enhanced path
    bool enhancement_success = true;
};

// Advanced adhesion enhancer with material-aware optimization
class AdhesionEnhancer {
public:
    // Enhancement configuration
    struct EnhancementConfig {
        // Width enhancement settings
        bool enable_width_enhancement = true;
        double max_width_multiplier = 2.0;        // Maximum 2x width
        double min_width_multiplier = 1.2;        // Minimum 20% increase
        
        // Speed enhancement settings  
        bool enable_speed_reduction = true;
        double max_speed_reduction = 30.0;        // Maximum 30% slower
        double min_speed_reduction = 5.0;         // Minimum 5% slower
        
        // Temperature enhancement settings
        bool enable_temperature_boost = true;
        double max_temperature_boost = 10.0;     // Maximum +10°C
        double min_temperature_boost = 1.0;      // Minimum +1°C
        
        // Material-specific parameters
        std::string material_type = "PLA";       // PLA, ABS, PETG, etc.
        double material_flow_rate = 1.0;         // Material flow multiplier
        bool enable_pressure_advance = true;     // Enable pressure advance
        
        // Enhancement zones
        bool enhance_infill_transitions = true;  // Primary enhancement
        bool enhance_overhangs = true;
        bool enhance_corners = true;
        bool enhance_layer_transitions = true;
    };
    
    // Main enhancement application
    static EnhancementResult enhance_critical_zones(
        const geometry::ToolPath& original_toolpath,
        const std::vector<CriticalZone>& critical_zones,
        const EnhancementConfig& config = EnhancementConfig{});
    
    // Specialized enhancement methods
    static geometry::ToolPath enhance_infill_transitions(
        const geometry::ToolPath& toolpath,
        const std::vector<CriticalZone>& zones,
        const EnhancementConfig& config);
    
    static geometry::ToolPath enhance_overhang_zones(
        const geometry::ToolPath& toolpath,
        const std::vector<CriticalZone>& zones,
        const EnhancementConfig& config);
    
    static geometry::ToolPath enhance_corner_junctions(
        const geometry::ToolPath& toolpath,
        const std::vector<CriticalZone>& zones,
        const EnhancementConfig& config);
    
    // G-code enhancement for real-time adjustments
    static void apply_gcode_enhancements(
        io::GCodeWriter& gcode_writer,
        const std::vector<CriticalZone>& zones,
        const EnhancementConfig& config);
    
    // Material-specific optimizations
    static EnhancementConfig get_material_config(const std::string& material_type);
    
    // Performance prediction
    static double predict_strength_improvement(
        const std::vector<CriticalZone>& zones,
        const EnhancementConfig& config);
    
    static double predict_adhesion_improvement(
        const std::vector<CriticalZone>& zones,
        const EnhancementConfig& config);
    
private:
    // Core enhancement algorithms
    static geometry::PathSegment enhance_segment_width(
        const geometry::PathSegment& segment,
        double width_multiplier);
    
    static geometry::PathSegment enhance_segment_speed(
        const geometry::PathSegment& segment,
        double speed_reduction_percent);
    
    static std::vector<geometry::PathSegment> create_transition_segments(
        const geometry::Point2D& start_point,
        const geometry::Point2D& end_point,
        double start_width,
        double end_width,
        double enhancement_length);
    
    // Zone application helpers
    static void apply_zone_to_segments(
        geometry::ToolPath& toolpath,
        const CriticalZone& zone,
        const EnhancementConfig& config);
    
    static bool segment_in_zone_range(
        const geometry::PathSegment& segment,
        const CriticalZone& zone);
    
    // Material property calculations
    static double calculate_material_flow_adjustment(
        const std::string& material_type,
        double temperature_boost);
    
    static double calculate_optimal_extrusion_multiplier(
        const CriticalZone& zone,
        const EnhancementConfig& config);
    
    // Performance estimation
    static double estimate_zone_strength_gain(
        const CriticalZone& zone,
        const EnhancementConfig& config);
    
    static double estimate_adhesion_gain(
        const CriticalZone& zone,
        const EnhancementConfig& config);
    
    // Quality validation
    static bool validate_enhancement_feasibility(
        const geometry::PathSegment& segment,
        double proposed_width_multiplier,
        const EnhancementConfig& config);
    
    static void optimize_enhancement_transitions(
        geometry::ToolPath& toolpath,
        const std::vector<CriticalZone>& zones);
};