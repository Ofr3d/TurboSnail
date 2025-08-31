#pragma once

#include "../../core/geometry/geometry_types.hpp"
#include "../../core/geometry/ray_caster.hpp"
#include <vector>
#include <unordered_map>

namespace mako::algorithms {

// Critical zone types for different enhancement strategies
enum class CriticalZoneType {
    INFILL_TO_WALL_TRANSITION,    // Primary weak point - infill starts
    LAYER_TRANSITION,             // Between layer changes
    OVERHANG_START_POINT,         // Where overhangs begin
    BRIDGE_ANCHOR_POINT,          // Bridge attachment zones
    CORNER_JUNCTION,              // Sharp corner intersections
    THIN_WALL_CONNECTION,         // Thin wall to thick wall transitions
    SUPPORT_INTERFACE             // Support to model interface
};

// Critical zone identification and properties
struct CriticalZone {
    CriticalZoneType type;
    geometry::Point2D location;
    double severity_score;              // 0-1, higher = more critical
    double recommended_width_multiplier; // 1.0-2.0x normal width
    double enhancement_length;          // mm of path to enhance
    std::vector<size_t> affected_segments; // Indices in toolpath
    
    // Failure risk assessment
    double adhesion_risk = 0.0;         // Risk of poor layer adhesion
    double strength_risk = 0.0;         // Risk of structural weakness
    double warping_risk = 0.0;          // Risk of warping/curling
    
    // Enhancement parameters
    double optimal_temperature_boost = 0.0;  // °C above normal
    double optimal_speed_reduction = 0.0;    // % speed reduction
    bool requires_cooling_delay = false;
};

// Advanced critical zone detector with ray-casting analysis
class ZoneDetector {
public:
    // Detection result with comprehensive analysis
    struct DetectionResult {
        std::vector<CriticalZone> critical_zones;
        double overall_risk_score = 0.0;       // 0-1 overall print risk
        int zones_detected = 0;
        int high_priority_zones = 0;            // Severity > 0.7
        
        // Performance metrics
        double detection_time_ms = 0.0;
        int ray_casts_performed = 0;
        bool detection_success = true;
        
        // Strength improvement estimates
        double estimated_strength_gain = 0.0;   // % improvement expected
        double adhesion_improvement = 0.0;      // % adhesion improvement
    };
    
    // Main detection with comprehensive analysis
    static DetectionResult detect_critical_zones(const geometry::ToolPath& toolpath,
                                               const geometry::Layers& layers,
                                               const geometry::Mesh& original_mesh,
                                               double layer_height = 0.2);
    
    // Specialized detection methods
    static std::vector<CriticalZone> detect_infill_transitions(const geometry::ToolPath& toolpath,
                                                             const geometry::Layers& layers);
    
    static std::vector<CriticalZone> detect_overhang_start_points(const geometry::ToolPath& toolpath,
                                                                const geometry::Mesh& mesh,
                                                                double overhang_threshold = 45.0);
    
    static std::vector<CriticalZone> detect_layer_transitions(const geometry::Layers& layers,
                                                            double layer_height);
    
    static std::vector<CriticalZone> detect_corner_junctions(const geometry::ToolPath& toolpath,
                                                           double angle_threshold = 30.0);
    
    // Risk assessment and scoring
    static double calculate_zone_severity(const CriticalZone& zone,
                                        const geometry::ToolPath& toolpath,
                                        const geometry::Layers& layers);
    
    static double assess_adhesion_risk(const geometry::Point2D& location,
                                     const geometry::Layers& current_layer,
                                     const geometry::Layers* previous_layer = nullptr);
    
    static double assess_structural_risk(const geometry::Point2D& location,
                                       const geometry::ToolPath& toolpath,
                                       double search_radius = 5.0);
    
private:
    // Advanced analysis helpers
    static bool is_infill_to_wall_transition(const geometry::PathSegment& segment,
                                           const geometry::PathSegment& next_segment);
    
    static double calculate_material_flow_continuity(const geometry::Point2D& location,
                                                   const geometry::ToolPath& toolpath,
                                                   double search_radius = 2.0);
    
    static std::vector<geometry::Point2D> cast_stability_rays(const geometry::Point2D& center,
                                                            const geometry::Mesh& mesh,
                                                            int ray_count = 8);
    
    static double analyze_local_geometry_complexity(const geometry::Point2D& location,
                                                  const geometry::ToolPath& toolpath,
                                                  double analysis_radius = 3.0);
    
    // Zone enhancement calculation
    static double calculate_optimal_width_multiplier(const CriticalZone& zone,
                                                   double base_width = 0.4);
    
    static double calculate_enhancement_length(CriticalZoneType type,
                                             double severity_score);
    
    // Performance optimization
    static std::vector<CriticalZone> merge_nearby_zones(const std::vector<CriticalZone>& zones,
                                                       double merge_distance = 1.0);
    
    static void prioritize_zones_by_impact(std::vector<CriticalZone>& zones);
};