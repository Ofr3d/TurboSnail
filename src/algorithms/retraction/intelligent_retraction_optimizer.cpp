#include "intelligent_retraction_optimizer.hpp"
#include "../../core/config/material_profile.hpp"
#include "../../utils/logging.hpp"
#include "../../utils/math_utils.hpp"
#include <cmath>
#include <algorithm>
#include <chrono>

// Mathematical constants for Windows
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace mako::retraction {

IntelligentRetractionOptimizer::IntelligentRetractionOptimizer(const config::MaterialProfile& material_profile) 
    : material_profile_(material_profile) {
    
    performance_timer_ = std::make_unique<utils::PerformanceTimer>();
    reset_metrics();
    
    // Initialize material-specific base parameters
    base_retraction_length_ = material_profile_.flow.retraction_length;
    base_retraction_speed_ = material_profile_.flow.retraction_speed;
    
    // Calculate material-specific factors
    if (material_profile_.material_type == "PLA") {
        material_ooze_factor_ = 0.8;  // PLA has moderate oozing
        temperature_retraction_factor_ = 0.02; // 2% per degree
    } else if (material_profile_.material_type == "ABS") {
        material_ooze_factor_ = 1.2;  // ABS oozes more
        temperature_retraction_factor_ = 0.03; // 3% per degree
    } else if (material_profile_.material_type == "PETG") {
        material_ooze_factor_ = 1.5;  // PETG oozes significantly
        temperature_retraction_factor_ = 0.025; // 2.5% per degree
    } else {
        material_ooze_factor_ = 1.0;  // Default
        temperature_retraction_factor_ = 0.02;
    }
    
    utils::Logger::instance().info("PRO-TIER: Intelligent Retraction Optimizer initialized for " + 
                                  material_profile_.name + " (" + material_profile_.material_type + ")");
    utils::Logger::instance().debug("Base retraction: " + std::to_string(base_retraction_length_) + 
                                   "mm @ " + std::to_string(base_retraction_speed_) + "mm/s");
}

std::vector<RetractionOptimization> IntelligentRetractionOptimizer::optimize_toolpath_retractions(
    const std::vector<geometry::PathSegment>& toolpath_segments) {
    
    performance_timer_->start("retraction_optimization");
    
    std::vector<RetractionOptimization> optimizations;
    std::vector<TravelMoveContext> travel_contexts;
    
    utils::Logger::instance().info("PRO-TIER: Analyzing " + std::to_string(toolpath_segments.size()) + 
                                  " segments for intelligent retraction optimization");
    
    // Analyze all potential travel moves
    for (size_t i = 0; i < toolpath_segments.size() - 1; ++i) {
        const auto& current_segment = toolpath_segments[i];
        const auto& next_segment = toolpath_segments[i + 1];
        
        // Check for gap between segments (potential travel move)
        double gap_distance = current_segment.end.distance_to(next_segment.start);
        
        if (gap_distance > 0.1) { // 0.1mm threshold for travel moves
            TravelMoveContext travel_context;
            travel_context.start_point = geometry::Point3D(current_segment.end.x, current_segment.end.y, 0.0);
            travel_context.end_point = geometry::Point3D(next_segment.start.x, next_segment.start.y, 0.0);
            travel_context.travel_distance = gap_distance;
            travel_context.travel_time_estimate = gap_distance / 120.0; // Assume 120mm/s travel speed
            travel_context.material_temperature = material_profile_.thermal.nozzle_temperature;
            travel_context.moves_since_last_retraction = 0; // Simplified for demo
            
            // Analyze if this travel crosses printed material
            travel_context.crosses_printed_material = travel_crosses_geometry(
                travel_context.start_point, travel_context.end_point, toolpath_segments);
            
            travel_contexts.push_back(travel_context);
            
            // Optimize this travel move
            auto optimization = optimize_travel_move(travel_context);
            optimizations.push_back(optimization);
            
            metrics_.total_travel_moves++;
            if (optimization.retraction_type != RetractionType::NONE) {
                metrics_.retractions_required++;
            }
        }
    }
    
    // Apply global optimizations
    optimize_retraction_frequency(optimizations);
    optimize_consecutive_retractions(optimizations, travel_contexts);
    
    double processing_time = performance_timer_->end("retraction_optimization");
    metrics_.optimization_processing_time = processing_time;
    
    // Calculate final metrics
    if (metrics_.retractions_required > 0) {
        double total_length = 0.0;
        for (const auto& opt : optimizations) {
            if (opt.retraction_type != RetractionType::NONE) {
                total_length += opt.retraction_length;
            }
        }
        metrics_.average_retraction_length = total_length / metrics_.retractions_required;
        
        // Estimate time savings (simplified)
        metrics_.estimated_time_saved = metrics_.retractions_eliminated * 0.5; // 0.5s per eliminated retraction
    }
    
    utils::Logger::instance().info("PRO-TIER: Retraction optimization complete - " + 
                                  std::to_string(metrics_.retractions_required) + " retractions optimized, " +
                                  std::to_string(metrics_.retractions_eliminated) + " eliminated in " +
                                  std::to_string(processing_time) + "ms");
    
    return optimizations;
}

RetractionOptimization IntelligentRetractionOptimizer::optimize_travel_move(
    const TravelMoveContext& travel_context) {
    
    // Update metrics counter
    metrics_.total_travel_moves++;
    
    RetractionOptimization optimization;
    
    // Step 1: Analyze retraction necessity
    optimization.retraction_type = analyze_retraction_necessity(travel_context);
    
    if (optimization.retraction_type == RetractionType::NONE) {
        optimization.optimization_reason = "No retraction needed - short distance or safe path";
        metrics_.retractions_eliminated++;
        return optimization;
    }
    
    // Count this as a required retraction
    metrics_.retractions_required++;
    
    // Step 2: Calculate optimal retraction parameters
    optimization.retraction_length = calculate_optimal_retraction_length(
        travel_context, optimization.retraction_type);
    
    optimization.retraction_speed = calculate_optimal_retraction_speed(
        travel_context, optimization.retraction_length);
    
    // Step 3: Calculate unretraction speed (typically slower than retraction)
    optimization.unretraction_speed = optimization.retraction_speed * 0.8;
    
    // Step 4: Determine additional features
    optimization.coast_before_retract = (travel_context.travel_distance > 5.0);
    optimization.coast_distance = calculate_coast_distance(travel_context);
    
    optimization.wipe_after_retract = requires_wiping(travel_context);
    optimization.wipe_distance = optimization.wipe_after_retract ? 
        std::min(2.0, travel_context.travel_distance * 0.1) : 0.0;
    
    // Step 5: Z-hop for critical moves
    if (requires_z_hop(travel_context)) {
        optimization.z_hop_height = 0.2; // 0.2mm standard z-hop
    }
    
    // Step 6: Apply material-specific adjustments
    apply_material_specific_adjustments(optimization, travel_context);
    
    // Step 7: Calculate ooze prevention score
    optimization.ooze_prevention_score = 100.0 - calculate_ooze_risk_score(travel_context);
    
    // Step 8: Build optimization reason
    optimization.optimization_reason = "Retraction: " + 
        retraction_utils::retraction_type_to_string(optimization.retraction_type);
    
    if (optimization.coast_before_retract) {
        optimization.optimization_reason += ", Coast: " + std::to_string(optimization.coast_distance) + "mm";
    }
    if (optimization.wipe_after_retract) {
        optimization.optimization_reason += ", Wipe: " + std::to_string(optimization.wipe_distance) + "mm";
    }
    if (optimization.z_hop_height > 0) {
        optimization.optimization_reason += ", Z-hop: " + std::to_string(optimization.z_hop_height) + "mm";
    }
    
    // Update strategy usage metrics
    metrics_.retraction_strategies_used[optimization.optimization_reason]++;
    
    return optimization;
}

RetractionType IntelligentRetractionOptimizer::analyze_retraction_necessity(
    const TravelMoveContext& travel_context) {
    
    // Distance-based analysis
    if (travel_context.travel_distance < 0.5) {
        return RetractionType::NONE; // Very short moves don't need retraction
    }
    
    if (travel_context.travel_distance < 2.0) {
        // Check ooze risk for short moves
        double ooze_risk = calculate_ooze_risk_score(travel_context);
        if (ooze_risk < 30.0) {
            return RetractionType::NONE;
        } else {
            return RetractionType::MINIMAL;
        }
    }
    
    // Layer change always needs retraction
    if (travel_context.is_layer_change) {
        return RetractionType::LAYER_CHANGE;
    }
    
    // Bridging moves need special handling
    if (retraction_utils::is_bridging_move(travel_context.start_point, travel_context.end_point)) {
        return RetractionType::BRIDGING;
    }
    
    // Long moves or moves crossing material
    if (travel_context.travel_distance > 10.0 || travel_context.crosses_printed_material) {
        return RetractionType::ENHANCED;
    }
    
    // External surface moves need careful handling
    if (travel_context.is_external_surface_move) {
        return RetractionType::STANDARD;
    }
    
    // Default to standard retraction for medium distances
    return RetractionType::STANDARD;
}

double IntelligentRetractionOptimizer::calculate_optimal_retraction_length(
    const TravelMoveContext& travel_context, RetractionType retraction_type) {
    
    double base_length = base_retraction_length_;
    
    // Type-specific adjustments
    switch (retraction_type) {
        case RetractionType::MINIMAL:
            base_length *= 0.5;
            break;
        case RetractionType::STANDARD:
            base_length *= 1.0;
            break;
        case RetractionType::ENHANCED:
            base_length *= 1.3;
            break;
        case RetractionType::BRIDGING:
            base_length *= 0.8; // Less retraction for bridges
            break;
        case RetractionType::LAYER_CHANGE:
            base_length *= 1.2;
            break;
        default:
            break;
    }
    
    // Distance-based adjustment
    if (travel_context.travel_distance > 20.0) {
        base_length *= 1.2; // More retraction for very long moves
    }
    
    // Temperature-based adjustment
    if (travel_context.material_temperature > 0) {
        double temp_factor = 1.0 + (travel_context.material_temperature - material_profile_.thermal.nozzle_temperature) 
                           * temperature_retraction_factor_;
        base_length *= std::clamp(temp_factor, 0.7, 1.5);
    }
    
    // Material-specific limits
    double min_length = 0.2; // 0.2mm minimum
    double max_length = std::min(8.0, base_retraction_length_ * 3.0); // Material-dependent maximum
    
    return std::clamp(base_length, min_length, max_length);
}

double IntelligentRetractionOptimizer::calculate_optimal_retraction_speed(
    const TravelMoveContext& travel_context, double retraction_length) {
    
    double base_speed = base_retraction_speed_;
    
    // Length-based adjustment (longer retractions can be faster)
    if (retraction_length > 2.0) {
        base_speed *= 1.2;
    } else if (retraction_length < 0.5) {
        base_speed *= 0.8;
    }
    
    // Material-specific speed limits
    double max_speed = base_retraction_speed_ * 2.0;
    if (material_profile_.material_type == "PETG") {
        max_speed *= 0.8; // PETG needs slower retractions
    }
    
    return std::clamp(base_speed, 10.0, max_speed);
}

double IntelligentRetractionOptimizer::calculate_ooze_risk_score(const TravelMoveContext& travel_context) {
    double base_risk = 50.0; // 50% base risk
    
    // Distance factor
    base_risk += travel_context.travel_distance * 2.0; // 2% per mm
    
    // Time factor
    base_risk += travel_context.travel_time_estimate * 20.0; // 20% per second
    
    // Material factor
    base_risk *= material_ooze_factor_;
    
    // Temperature factor
    if (travel_context.material_temperature > material_profile_.thermal.nozzle_temperature) {
        double temp_excess = travel_context.material_temperature - material_profile_.thermal.nozzle_temperature;
        base_risk += temp_excess * 2.0; // 2% per degree over nominal
    }
    
    // Crossing material increases risk
    if (travel_context.crosses_printed_material) {
        base_risk += 20.0;
    }
    
    return std::clamp(base_risk, 0.0, 100.0);
}

bool IntelligentRetractionOptimizer::requires_z_hop(const TravelMoveContext& travel_context) {
    // Z-hop for moves crossing printed material
    if (travel_context.crosses_printed_material && travel_context.travel_distance > 3.0) {
        return true;
    }
    
    // Z-hop for external surface moves
    if (travel_context.is_external_surface_move && travel_context.travel_distance > 5.0) {
        return true;
    }
    
    // Z-hop for very long moves
    if (travel_context.travel_distance > 15.0) {
        return true;
    }
    
    return false;
}

bool IntelligentRetractionOptimizer::requires_wiping(const TravelMoveContext& travel_context) {
    // Wiping for high ooze risk materials
    if (material_ooze_factor_ > 1.2 && travel_context.travel_distance > 2.0) {
        return true;
    }
    
    // Wiping for external surface moves
    if (travel_context.is_external_surface_move) {
        return true;
    }
    
    return false;
}

double IntelligentRetractionOptimizer::calculate_coast_distance(const TravelMoveContext& travel_context) {
    if (travel_context.travel_distance < 3.0) {
        return 0.0; // No coasting for short moves
    }
    
    // Coast distance based on travel distance and previous extrusion rate
    double coast_distance = std::min(1.0, travel_context.travel_distance * 0.05);
    
    // Adjust for material properties
    if (material_profile_.material_type == "PETG") {
        coast_distance *= 1.5; // PETG benefits from more coasting
    }
    
    return coast_distance;
}

void IntelligentRetractionOptimizer::optimize_retraction_frequency(
    std::vector<RetractionOptimization>& retractions) {
    
    // Look for consecutive retractions that can be eliminated
    for (size_t i = 1; i < retractions.size(); ++i) {
        if (retractions[i].retraction_type != RetractionType::NONE && 
            retractions[i-1].retraction_type != RetractionType::NONE) {
            
            // If retractions are very close, eliminate the second one
            // This would need travel distance information in practice
            if (retractions[i].retraction_type == RetractionType::MINIMAL ||
                retractions[i].retraction_type == RetractionType::STANDARD) {
                
                retractions[i].retraction_type = RetractionType::NONE;
                retractions[i].retraction_length = 0.0;
                retractions[i].optimization_reason += " (Eliminated - consecutive)";
                metrics_.retractions_eliminated++;
            }
        }
    }
}

void IntelligentRetractionOptimizer::optimize_consecutive_retractions(
    std::vector<RetractionOptimization>& retractions,
    const std::vector<TravelMoveContext>& travel_contexts) {
    
    // Advanced consecutive retraction optimization
    // This is a simplified implementation - full version would analyze actual toolpath
    
    size_t consecutive_count = 0;
    for (size_t i = 0; i < retractions.size(); ++i) {
        if (retractions[i].retraction_type != RetractionType::NONE) {
            consecutive_count++;
            
            // If we have many consecutive retractions, reduce some
            if (consecutive_count > 3 && i < travel_contexts.size()) {
                const auto& context = travel_contexts[i];
                if (context.travel_distance < 5.0 && !context.crosses_printed_material) {
                    retractions[i].retraction_type = RetractionType::NONE;
                    retractions[i].retraction_length = 0.0;
                    retractions[i].optimization_reason += " (Eliminated - excessive frequency)";
                    metrics_.retractions_eliminated++;
                    consecutive_count = 0;
                }
            }
        } else {
            consecutive_count = 0;
        }
    }
}

bool IntelligentRetractionOptimizer::travel_crosses_geometry(
    const geometry::Point3D& start,
    const geometry::Point3D& end,
    const std::vector<geometry::PathSegment>& printed_segments) {
    
    // Simplified collision detection
    // In practice, this would use more sophisticated geometric analysis
    
    for (const auto& segment : printed_segments) {
        // Check if travel path intersects with any printed segment
        // This is a very simplified 2D check
        double seg_start_dist = start.distance_to(geometry::Point3D(segment.start.x, segment.start.y, 0.0));
        double seg_end_dist = end.distance_to(geometry::Point3D(segment.end.x, segment.end.y, 0.0));
        
        if (seg_start_dist < 1.0 || seg_end_dist < 1.0) {
            return true; // Likely crosses printed material
        }
    }
    
    return false;
}

void IntelligentRetractionOptimizer::apply_material_specific_adjustments(
    RetractionOptimization& optimization, const TravelMoveContext& travel_context) {
    
    if (material_profile_.material_type == "PLA") {
        // PLA is well-behaved - minimal adjustments
        optimization.extra_restart_length = 0.0;
        
    } else if (material_profile_.material_type == "ABS") {
        // ABS needs more careful handling
        optimization.extra_restart_length = optimization.retraction_length * 0.1;
        optimization.retraction_speed *= 0.9; // Slightly slower
        
    } else if (material_profile_.material_type == "PETG") {
        // PETG is stringy - needs aggressive retraction
        optimization.retraction_length *= 1.1;
        optimization.extra_restart_length = optimization.retraction_length * 0.05;
        optimization.wipe_after_retract = true; // Force wiping for PETG
    }
}

IntelligentRetractionOptimizer::RetractionOptimizationMetrics 
IntelligentRetractionOptimizer::get_optimization_metrics() const {
    RetractionOptimizationMetrics metrics = metrics_;
    
    // Calculate additional derived metrics
    if (metrics_.total_travel_moves > 0) {
        metrics.ooze_prevention_score = 
            100.0 * (metrics_.total_travel_moves - metrics_.retractions_required) / metrics_.total_travel_moves;
    }
    
    return metrics;
}

void IntelligentRetractionOptimizer::reset_metrics() {
    metrics_ = RetractionOptimizationMetrics{};
}

// Factory implementation
std::unique_ptr<IntelligentRetractionOptimizer> 
IntelligentRetractionOptimizerFactory::create_optimizer(
    const std::string& material_type, const std::string& material_name) {
    
    auto materials = config::MaterialProfileManager::load_material_database();
    
    config::MaterialProfile selected_profile;
    bool found = false;
    
    for (const auto& material : materials) {
        if (material.material_type == material_type && 
            (material_name == "Standard" || material.name == material_name)) {
            selected_profile = material;
            found = true;
            break;
        }
    }
    
    if (!found) {
        // Use first matching material type as fallback
        for (const auto& material : materials) {
            if (material.material_type == material_type) {
                selected_profile = material;
                found = true;
                break;
            }
        }
    }
    
    if (!found) {
        throw std::runtime_error("No suitable material profile found for retraction optimization");
    }
    
    return std::make_unique<IntelligentRetractionOptimizer>(selected_profile);
}

std::vector<std::string> IntelligentRetractionOptimizerFactory::get_supported_materials() {
    return {"PLA", "ABS", "PETG"};
}

// Utility functions implementation
namespace retraction_utils {
    double calculate_travel_time(double distance, double speed) {
        return speed > 0 ? distance / speed : 0.0;
    }
    
    double estimate_ooze_volume_per_second(double temperature, double material_flow_rate) {
        // Simplified ooze estimation
        double base_ooze = 0.001; // mm³/s base ooze
        double temp_factor = (temperature - 200.0) / 50.0; // Normalized temperature
        return base_ooze * (1.0 + temp_factor) * material_flow_rate;
    }
    
    bool is_bridging_move(const geometry::Point3D& start, const geometry::Point3D& end) {
        // Simplified bridging detection - would need more sophisticated analysis
        return std::abs(start.z - end.z) < 0.01 && start.distance_to(end) > 5.0;
    }
    
    std::string retraction_type_to_string(RetractionType type) {
        switch (type) {
            case RetractionType::NONE: return "NONE";
            case RetractionType::MINIMAL: return "MINIMAL";
            case RetractionType::STANDARD: return "STANDARD";
            case RetractionType::ENHANCED: return "ENHANCED";
            case RetractionType::BRIDGING: return "BRIDGING";
            case RetractionType::LAYER_CHANGE: return "LAYER_CHANGE";
            default: return "UNKNOWN";
        }
    }
}

} // namespace mako::retraction