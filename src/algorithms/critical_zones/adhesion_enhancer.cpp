#include "adhesion_enhancer.hpp"
#include "../../core/utils/performance_timer.hpp"
#include "../../core/utils/math_utils.hpp"
#include <algorithm>
#include <cmath>

namespace mako::algorithms {

EnhancementResult AdhesionEnhancer::enhance_critical_zones(
    const geometry::ToolPath& original_toolpath,
    const std::vector<CriticalZone>& critical_zones,
    const EnhancementConfig& config) {
    
    utils::PerformanceTimer timer;
    EnhancementResult result;
    result.enhanced_toolpath = original_toolpath;
    
    if (critical_zones.empty()) {
        result.enhancement_success = true;
        return result;
    }
    
    // Apply enhancements by zone type
    for (const auto& zone : critical_zones) {
        if (!validate_enhancement_feasibility(
            result.enhanced_toolpath.segments[zone.affected_segments[0]],
            zone.recommended_width_multiplier, config)) {
            continue;
        }
        
        apply_zone_to_segments(result.enhanced_toolpath, zone, config);
        result.zones_enhanced++;
        result.segments_modified += zone.affected_segments.size();
        
        // Update statistics
        result.estimated_strength_gain += estimate_zone_strength_gain(zone, config);
        result.adhesion_improvement += estimate_adhesion_gain(zone, config);
        result.total_enhancement_length += zone.enhancement_length;
        result.average_width_increase += (zone.recommended_width_multiplier - 1.0);
        result.average_speed_reduction += zone.optimal_speed_reduction;
    }
    
    // Calculate averages
    if (result.zones_enhanced > 0) {
        result.average_width_increase /= result.zones_enhanced;
        result.average_speed_reduction /= result.zones_enhanced;
        result.failure_risk_reduction = std::min(95.0, 
            result.estimated_strength_gain + result.adhesion_improvement);
    }
    
    // Optimize transitions between enhanced zones
    optimize_enhancement_transitions(result.enhanced_toolpath, critical_zones);
    
    result.enhancement_success = true;
    return result;
}

geometry::ToolPath AdhesionEnhancer::enhance_infill_transitions(
    const geometry::ToolPath& toolpath,
    const std::vector<CriticalZone>& zones,
    const EnhancementConfig& config) {
    
    geometry::ToolPath enhanced = toolpath;
    
    for (const auto& zone : zones) {
        if (zone.type != CriticalZoneType::INFILL_TO_WALL_TRANSITION || 
            !config.enhance_infill_transitions) continue;
        
        // Apply 1.5x width multiplier for first 2-3mm of infill transitions
        double enhancement_distance = std::min(3.0, zone.enhancement_length);
        double current_distance = 0.0;
        
        for (size_t seg_idx : zone.affected_segments) {
            if (seg_idx >= enhanced.segments.size()) continue;
            
            auto& segment = enhanced.segments[seg_idx];
            double seg_length = utils::distance(segment.start_point, segment.end_point);
            
            if (current_distance + seg_length <= enhancement_distance) {
                // Full enhancement
                segment = enhance_segment_width(segment, zone.recommended_width_multiplier);
                segment = enhance_segment_speed(segment, zone.optimal_speed_reduction);
                current_distance += seg_length;
            } else if (current_distance < enhancement_distance) {
                // Partial enhancement with transition
                double remaining_distance = enhancement_distance - current_distance;
                double transition_ratio = remaining_distance / seg_length;
                
                // Create transition segments
                auto transition_segs = create_transition_segments(
                    segment.start_point, segment.end_point,
                    segment.width * zone.recommended_width_multiplier,
                    segment.width,
                    remaining_distance);
                
                // Replace segment with transition
                enhanced.segments.erase(enhanced.segments.begin() + seg_idx);
                enhanced.segments.insert(enhanced.segments.begin() + seg_idx,
                    transition_segs.begin(), transition_segs.end());
                break;
            }
        }
    }
    
    return enhanced;
}

geometry::ToolPath AdhesionEnhancer::enhance_overhang_zones(
    const geometry::ToolPath& toolpath,
    const std::vector<CriticalZone>& zones,
    const EnhancementConfig& config) {
    
    geometry::ToolPath enhanced = toolpath;
    
    for (const auto& zone : zones) {
        if (zone.type != CriticalZoneType::OVERHANG_START_POINT || 
            !config.enhance_overhangs) continue;
        
        // Apply moderate enhancement for overhangs
        double width_multiplier = 1.0 + (zone.severity_score * 0.3); // Max 1.3x
        double speed_reduction = zone.severity_score * 20.0; // Max 20% slower
        
        for (size_t seg_idx : zone.affected_segments) {
            if (seg_idx >= enhanced.segments.size()) continue;
            
            enhanced.segments[seg_idx] = enhance_segment_width(
                enhanced.segments[seg_idx], width_multiplier);
            enhanced.segments[seg_idx] = enhance_segment_speed(
                enhanced.segments[seg_idx], speed_reduction);
        }
    }
    
    return enhanced;
}

geometry::ToolPath AdhesionEnhancer::enhance_corner_junctions(
    const geometry::ToolPath& toolpath,
    const std::vector<CriticalZone>& zones,
    const EnhancementConfig& config) {
    
    geometry::ToolPath enhanced = toolpath;
    
    for (const auto& zone : zones) {
        if (zone.type != CriticalZoneType::CORNER_JUNCTION || 
            !config.enhance_corners) continue;
        
        // Apply conservative enhancement for corners
        double width_multiplier = 1.0 + (zone.severity_score * 0.2); // Max 1.2x
        double speed_reduction = zone.severity_score * 15.0; // Max 15% slower
        
        for (size_t seg_idx : zone.affected_segments) {
            if (seg_idx >= enhanced.segments.size()) continue;
            
            enhanced.segments[seg_idx] = enhance_segment_width(
                enhanced.segments[seg_idx], width_multiplier);
            enhanced.segments[seg_idx] = enhance_segment_speed(
                enhanced.segments[seg_idx], speed_reduction);
        }
    }
    
    return enhanced;
}

void AdhesionEnhancer::apply_gcode_enhancements(
    io::GCodeWriter& gcode_writer,
    const std::vector<CriticalZone>& zones,
    const EnhancementConfig& config) {
    
    for (const auto& zone : zones) {
        if (zone.optimal_temperature_boost > 0.0 && config.enable_temperature_boost) {
            // Apply temperature boost
            std::string temp_command = "M104 S" + 
                std::to_string(static_cast<int>(210 + zone.optimal_temperature_boost));
            gcode_writer.write_command(temp_command);
        }
        
        if (config.enable_pressure_advance && zone.severity_score > 0.5) {
            // Increase pressure advance for critical zones
            double pa_value = 0.05 + (zone.severity_score * 0.03); // 0.05-0.08 range
            std::string pa_command = "SET_PRESSURE_ADVANCE ADVANCE=" + 
                std::to_string(pa_value);
            gcode_writer.write_command(pa_command);
        }
        
        if (zone.requires_cooling_delay) {
            gcode_writer.write_command("G4 P200"); // 200ms pause for cooling
        }
    }
}

AdhesionEnhancer::EnhancementConfig AdhesionEnhancer::get_material_config(
    const std::string& material_type) {
    
    EnhancementConfig config;
    
    if (material_type == "PLA") {
        config.max_temperature_boost = 5.0;
        config.material_flow_rate = 1.0;
        config.max_width_multiplier = 1.8;
        config.max_speed_reduction = 25.0;
    } else if (material_type == "ABS") {
        config.max_temperature_boost = 8.0;
        config.material_flow_rate = 1.05;
        config.max_width_multiplier = 2.0;
        config.max_speed_reduction = 30.0;
    } else if (material_type == "PETG") {
        config.max_temperature_boost = 6.0;
        config.material_flow_rate = 0.95;
        config.max_width_multiplier = 1.9;
        config.max_speed_reduction = 20.0;
    }
    
    config.material_type = material_type;
    return config;
}

double AdhesionEnhancer::predict_strength_improvement(
    const std::vector<CriticalZone>& zones,
    const EnhancementConfig& config) {
    
    double total_improvement = 0.0;
    double total_weight = 0.0;
    
    for (const auto& zone : zones) {
        double zone_improvement = estimate_zone_strength_gain(zone, config);
        double zone_weight = zone.severity_score * zone.enhancement_length;
        
        total_improvement += zone_improvement * zone_weight;
        total_weight += zone_weight;
    }
    
    return total_weight > 0.0 ? total_improvement / total_weight : 0.0;
}

double AdhesionEnhancer::predict_adhesion_improvement(
    const std::vector<CriticalZone>& zones,
    const EnhancementConfig& config) {
    
    double total_improvement = 0.0;
    double total_weight = 0.0;
    
    for (const auto& zone : zones) {
        double zone_improvement = estimate_adhesion_gain(zone, config);
        double zone_weight = zone.severity_score;
        
        total_improvement += zone_improvement * zone_weight;
        total_weight += zone_weight;
    }
    
    return total_weight > 0.0 ? total_improvement / total_weight : 0.0;
}

// Private implementation methods

geometry::PathSegment AdhesionEnhancer::enhance_segment_width(
    const geometry::PathSegment& segment,
    double width_multiplier) {
    
    geometry::PathSegment enhanced = segment;
    enhanced.width *= width_multiplier;
    
    // Update extrusion rate proportionally
    enhanced.extrusion_rate *= width_multiplier;
    
    return enhanced;
}

geometry::PathSegment AdhesionEnhancer::enhance_segment_speed(
    const geometry::PathSegment& segment,
    double speed_reduction_percent) {
    
    geometry::PathSegment enhanced = segment;
    double speed_factor = 1.0 - (speed_reduction_percent / 100.0);
    enhanced.speed *= std::max(0.3, speed_factor); // Never slower than 30% of original
    
    return enhanced;
}

std::vector<geometry::PathSegment> AdhesionEnhancer::create_transition_segments(
    const geometry::Point2D& start_point,
    const geometry::Point2D& end_point,
    double start_width,
    double end_width,
    double enhancement_length) {
    
    std::vector<geometry::PathSegment> segments;
    
    double total_distance = utils::distance(start_point, end_point);
    if (total_distance < 0.1) return segments; // Too short for transition
    
    // Create 3 transition segments for smooth width change
    int num_segments = 3;
    double segment_length = enhancement_length / num_segments;
    
    for (int i = 0; i < num_segments; ++i) {
        geometry::PathSegment seg;
        
        double t_start = (i * segment_length) / total_distance;
        double t_end = ((i + 1) * segment_length) / total_distance;
        
        seg.start_point = utils::lerp(start_point, end_point, t_start);
        seg.end_point = utils::lerp(start_point, end_point, t_end);
        
        // Linear interpolation of width
        double width_t = static_cast<double>(i) / (num_segments - 1);
        seg.width = start_width + (end_width - start_width) * width_t;
        seg.extrusion_rate = seg.width * 0.8; // Typical extrusion calculation
        seg.speed = 30.0; // Conservative speed for transitions
        
        segments.push_back(seg);
    }
    
    return segments;
}

void AdhesionEnhancer::apply_zone_to_segments(
    geometry::ToolPath& toolpath,
    const CriticalZone& zone,
    const EnhancementConfig& config) {
    
    for (size_t seg_idx : zone.affected_segments) {
        if (seg_idx >= toolpath.segments.size()) continue;
        
        auto& segment = toolpath.segments[seg_idx];
        
        // Apply width enhancement
        if (config.enable_width_enhancement) {
            double width_mult = std::clamp(zone.recommended_width_multiplier,
                config.min_width_multiplier, config.max_width_multiplier);
            segment = enhance_segment_width(segment, width_mult);
        }
        
        // Apply speed reduction
        if (config.enable_speed_reduction) {
            double speed_red = std::clamp(zone.optimal_speed_reduction,
                config.min_speed_reduction, config.max_speed_reduction);
            segment = enhance_segment_speed(segment, speed_red);
        }
    }
}

bool AdhesionEnhancer::segment_in_zone_range(
    const geometry::PathSegment& segment,
    const CriticalZone& zone) {
    
    double distance_to_zone = std::min(
        utils::distance(segment.start_point, zone.location),
        utils::distance(segment.end_point, zone.location)
    );
    
    return distance_to_zone <= zone.enhancement_length;
}

double AdhesionEnhancer::calculate_material_flow_adjustment(
    const std::string& material_type,
    double temperature_boost) {
    
    if (material_type == "PLA") {
        return 1.0 + (temperature_boost * 0.01); // 1% per degree
    } else if (material_type == "ABS") {
        return 1.0 + (temperature_boost * 0.015); // 1.5% per degree
    } else if (material_type == "PETG") {
        return 1.0 + (temperature_boost * 0.008); // 0.8% per degree
    }
    
    return 1.0; // Default no adjustment
}

double AdhesionEnhancer::calculate_optimal_extrusion_multiplier(
    const CriticalZone& zone,
    const EnhancementConfig& config) {
    
    double base_multiplier = zone.recommended_width_multiplier;
    double material_adjustment = calculate_material_flow_adjustment(
        config.material_type, zone.optimal_temperature_boost);
    
    return base_multiplier * material_adjustment * config.material_flow_rate;
}

double AdhesionEnhancer::estimate_zone_strength_gain(
    const CriticalZone& zone,
    const EnhancementConfig& config) {
    
    double base_gain = 0.0;
    
    switch (zone.type) {
        case CriticalZoneType::INFILL_TO_WALL_TRANSITION:
            base_gain = 25.0; // 25% base improvement
            break;
        case CriticalZoneType::OVERHANG_START_POINT:
            base_gain = 15.0;
            break;
        case CriticalZoneType::CORNER_JUNCTION:
            base_gain = 12.0;
            break;
        case CriticalZoneType::LAYER_TRANSITION:
            base_gain = 18.0;
            break;
        default:
            base_gain = 10.0;
            break;
    }
    
    // Scale by severity and configuration effectiveness
    double severity_factor = zone.severity_score;
    double config_factor = (config.enable_width_enhancement ? 0.6 : 0.0) +
                          (config.enable_speed_reduction ? 0.3 : 0.0) +
                          (config.enable_temperature_boost ? 0.1 : 0.0);
    
    return base_gain * severity_factor * config_factor;
}

double AdhesionEnhancer::estimate_adhesion_gain(
    const CriticalZone& zone,
    const EnhancementConfig& config) {
    
    double base_adhesion = zone.adhesion_risk * 30.0; // Convert risk to potential gain
    
    // Width enhancement provides most adhesion benefit
    double width_benefit = config.enable_width_enhancement ? 
        (zone.recommended_width_multiplier - 1.0) * 20.0 : 0.0;
    
    // Temperature boost helps with layer bonding
    double temp_benefit = config.enable_temperature_boost ? 
        zone.optimal_temperature_boost * 2.0 : 0.0;
    
    return base_adhesion + width_benefit + temp_benefit;
}

bool AdhesionEnhancer::validate_enhancement_feasibility(
    const geometry::PathSegment& segment,
    double proposed_width_multiplier,
    const EnhancementConfig& config) {
    
    // Check width limits
    double new_width = segment.width * proposed_width_multiplier;
    if (new_width > 1.0) return false; // Maximum 1.0mm width
    if (new_width < 0.2) return false; // Minimum 0.2mm width
    
    // Check if multiplier is within config bounds
    if (proposed_width_multiplier > config.max_width_multiplier) return false;
    if (proposed_width_multiplier < config.min_width_multiplier) return false;
    
    return true;
}

void AdhesionEnhancer::optimize_enhancement_transitions(
    geometry::ToolPath& toolpath,
    const std::vector<CriticalZone>& zones) {
    
    // Smooth transitions between enhanced and normal segments
    for (size_t i = 1; i < toolpath.segments.size() - 1; ++i) {
        auto& prev_seg = toolpath.segments[i - 1];
        auto& curr_seg = toolpath.segments[i];
        auto& next_seg = toolpath.segments[i + 1];
        
        // Check for abrupt width changes
        double width_diff_prev = std::abs(curr_seg.width - prev_seg.width);
        double width_diff_next = std::abs(next_seg.width - curr_seg.width);
        
        if (width_diff_prev > 0.1 || width_diff_next > 0.1) {
            // Apply smoothing
            double smooth_width = (prev_seg.width + curr_seg.width + next_seg.width) / 3.0;
            curr_seg.width = utils::lerp(curr_seg.width, smooth_width, 0.3);
            curr_seg.extrusion_rate = curr_seg.width * 0.8;
        }
    }
}

} // namespace mako::algorithms