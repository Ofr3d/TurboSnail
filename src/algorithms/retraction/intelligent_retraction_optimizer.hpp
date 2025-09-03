#pragma once

#include "../../core/config/material_profile.hpp"
#include "../../core/geometry/geometry_types.hpp"
#include "../../utils/performance_timer.hpp"
#include <vector>
#include <unordered_map>
#include <memory>

namespace mako::retraction {

// Types of retraction scenarios
enum class RetractionType {
    NONE = 0,           // No retraction needed
    MINIMAL = 1,        // Short distance, minimal retraction
    STANDARD = 2,       // Standard retraction
    ENHANCED = 3,       // Long distance or critical areas
    BRIDGING = 4,       // Special bridging retraction
    LAYER_CHANGE = 5    // Between layer retraction
};

// Retraction optimization result for a single move
struct RetractionOptimization {
    RetractionType retraction_type = RetractionType::NONE;
    double retraction_length = 0.0;        // mm
    double retraction_speed = 0.0;          // mm/s
    double unretraction_speed = 0.0;        // mm/s
    double extra_restart_length = 0.0;     // mm
    bool coast_before_retract = false;      // Coast to reduce pressure
    double coast_distance = 0.0;           // mm
    bool wipe_after_retract = false;       // Wipe nozzle
    double wipe_distance = 0.0;            // mm
    double z_hop_height = 0.0;             // mm (vertical lift)
    std::string optimization_reason;       // Debug info
    double ooze_prevention_score = 0.0;    // 0-100%
};

// Travel move analysis context
struct TravelMoveContext {
    geometry::Point3D start_point;
    geometry::Point3D end_point;
    double travel_distance = 0.0;
    double travel_time_estimate = 0.0;
    bool crosses_printed_material = false;
    bool crosses_support_material = false;
    bool is_external_surface_move = false;
    bool is_layer_change = false;
    double ambient_temperature = 20.0;
    double material_temperature = 0.0;
    double previous_extrusion_rate = 1.0;
    size_t moves_since_last_retraction = 0;
    double time_since_last_retraction = 0.0;
};

// Intelligent retraction optimization engine
class IntelligentRetractionOptimizer {
public:
    explicit IntelligentRetractionOptimizer(const config::MaterialProfile& material_profile);
    ~IntelligentRetractionOptimizer() = default;

    // Primary optimization methods
    std::vector<RetractionOptimization> optimize_toolpath_retractions(
        const std::vector<geometry::PathSegment>& toolpath_segments);
    
    RetractionOptimization optimize_travel_move(
        const TravelMoveContext& travel_context);

    // Advanced retraction analysis
    RetractionType analyze_retraction_necessity(
        const TravelMoveContext& travel_context);
    
    double calculate_optimal_retraction_length(
        const TravelMoveContext& travel_context,
        RetractionType retraction_type);
    
    double calculate_optimal_retraction_speed(
        const TravelMoveContext& travel_context,
        double retraction_length);

    // Ooze and stringing prevention
    double calculate_ooze_risk_score(const TravelMoveContext& travel_context);
    bool requires_z_hop(const TravelMoveContext& travel_context);
    bool requires_wiping(const TravelMoveContext& travel_context);
    double calculate_coast_distance(const TravelMoveContext& travel_context);

    // Performance optimization
    void optimize_retraction_frequency(
        std::vector<RetractionOptimization>& retractions);
    
    void apply_retraction_grouping(
        std::vector<RetractionOptimization>& retractions,
        const std::vector<geometry::PathSegment>& segments);

    // Statistics and metrics
    struct RetractionOptimizationMetrics {
        size_t total_travel_moves = 0;
        size_t retractions_required = 0;
        size_t retractions_eliminated = 0;
        double average_retraction_length = 0.0;
        double estimated_time_saved = 0.0;      // seconds
        double ooze_prevention_score = 0.0;     // 0-100%
        double optimization_processing_time = 0.0; // ms
        std::unordered_map<std::string, int> retraction_strategies_used;
    };
    
    RetractionOptimizationMetrics get_optimization_metrics() const;
    void reset_metrics();

private:
    config::MaterialProfile material_profile_;
    RetractionOptimizationMetrics metrics_;
    std::unique_ptr<utils::PerformanceTimer> performance_timer_;
    
    // Material-specific retraction parameters
    double base_retraction_length_;
    double base_retraction_speed_;
    double material_ooze_factor_;
    double temperature_retraction_factor_;

    // Advanced analysis methods
    bool travel_crosses_geometry(
        const geometry::Point3D& start,
        const geometry::Point3D& end,
        const std::vector<geometry::PathSegment>& printed_segments);
    
    double estimate_material_ooze_volume(
        const TravelMoveContext& travel_context);
    
    double calculate_stringing_probability(
        const TravelMoveContext& travel_context);
    
    bool is_critical_surface_area(const geometry::Point3D& point);
    
    // Optimization strategies
    void apply_material_specific_adjustments(
        RetractionOptimization& optimization,
        const TravelMoveContext& travel_context);
    
    void apply_temperature_compensations(
        RetractionOptimization& optimization,
        double material_temperature);
    
    void apply_distance_based_optimization(
        RetractionOptimization& optimization,
        double travel_distance);
    
    // Smart retraction elimination
    bool can_eliminate_retraction(
        const RetractionOptimization& retraction,
        const TravelMoveContext& travel_context);
    
    void optimize_consecutive_retractions(
        std::vector<RetractionOptimization>& retractions,
        const std::vector<TravelMoveContext>& travel_contexts);
};

// Factory for creating material-specific retraction optimizers
class IntelligentRetractionOptimizerFactory {
public:
    static std::unique_ptr<IntelligentRetractionOptimizer> create_optimizer(
        const std::string& material_type,
        const std::string& material_name = "Standard");
    
    static std::vector<std::string> get_supported_materials();
    
    // Retraction preset recommendations
    static RetractionOptimization get_conservative_preset(const std::string& material_type);
    static RetractionOptimization get_balanced_preset(const std::string& material_type);
    static RetractionOptimization get_aggressive_preset(const std::string& material_type);
};

// Utility functions for retraction analysis
namespace retraction_utils {
    double calculate_travel_time(double distance, double speed);
    double estimate_ooze_volume_per_second(double temperature, double material_flow_rate);
    bool is_bridging_move(const geometry::Point3D& start, const geometry::Point3D& end);
    std::string retraction_type_to_string(RetractionType type);
}

} // namespace mako::retraction