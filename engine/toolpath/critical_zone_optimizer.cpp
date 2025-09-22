/**
 * @file critical_zone_optimizer.cpp
 * @brief Implementation of critical zone enhancement
 */

#include "critical_zone_optimizer.hpp"
#include "../../utils/logging.hpp"
#include <algorithm>
#include <cmath>
#include <limits>

#define _USE_MATH_DEFINES
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace turbo_snail {
namespace algorithms {

CriticalZoneResult CriticalZoneOptimizer::enhance_critical_zones(
    const std::vector<geometry::LineSegment2D>& segments,
    const std::vector<double>& widths,
    const CriticalZoneParams& params
) {
    CriticalZoneResult result;
    
    if (segments.empty() || segments.size() != widths.size()) {
        return result;
    }
    
    result.enhanced_segments = segments;
    result.enhanced_widths = widths;
    result.is_critical_zone.resize(segments.size(), false);
    
    std::vector<size_t> all_critical_indices;
    
    // Step 1: Detect different types of critical zones
    if (params.enable_infill_transitions) {
        auto infill_indices = detect_infill_transitions(segments, params);
        all_critical_indices.insert(all_critical_indices.end(), infill_indices.begin(), infill_indices.end());
    }
    
    if (params.enable_perimeter_corners) {
        auto corner_indices = detect_sharp_corners(segments, params);
        all_critical_indices.insert(all_critical_indices.end(), corner_indices.begin(), corner_indices.end());
    }
    
    if (params.enable_layer_start) {
        auto start_indices = detect_layer_starts(segments, params);
        all_critical_indices.insert(all_critical_indices.end(), start_indices.begin(), start_indices.end());
    }
    
    // Remove duplicates and sort
    std::sort(all_critical_indices.begin(), all_critical_indices.end());
    all_critical_indices.erase(std::unique(all_critical_indices.begin(), all_critical_indices.end()), 
                              all_critical_indices.end());
    
    // Step 2: Apply width enhancements
    if (!all_critical_indices.empty()) {
        result.enhanced_widths = apply_width_enhancement(segments, widths, all_critical_indices, params);
        
        // Mark critical zones
        for (size_t idx : all_critical_indices) {
            if (idx < result.is_critical_zone.size()) {
                result.is_critical_zone[idx] = true;
                result.total_enhanced_length += segments[idx].length();
            }
        }
        
        result.critical_zones_detected = static_cast<int>(all_critical_indices.size());
    }
    
    utils::Logger::instance().info("Critical zone analysis: " + std::to_string(result.critical_zones_detected) + 
                                  " zones enhanced, " + std::to_string(result.total_enhanced_length) + "mm total");
    
    return result;
}

std::vector<size_t> CriticalZoneOptimizer::detect_infill_transitions(
    const std::vector<geometry::LineSegment2D>& segments,
    const CriticalZoneParams& params
) {
    std::vector<size_t> transition_indices;
    
    for (size_t i = 1; i < segments.size(); i++) {
        const auto& prev_seg = segments[i-1];
        const auto& curr_seg = segments[i];
        
        // Check for significant direction change (indicates perimeter to infill transition)
        double angle = calculate_angle_between_segments(prev_seg, curr_seg);
        
        // Check for gap between segments (indicates travel move to infill start)
        double gap_distance = prev_seg.end.distance_to(curr_seg.start);
        
        if (gap_distance > params.nozzle_diameter * 0.5 || angle > 90.0) {
            // This looks like an infill start point
            transition_indices.push_back(i);
            
            // Also check if previous segment ends near a perimeter
            if (is_near_boundary(curr_seg.start, segments, params.nozzle_diameter * 2.0)) {
                transition_indices.push_back(i);
            }
        }
    }
    
    return transition_indices;
}

std::vector<size_t> CriticalZoneOptimizer::detect_sharp_corners(
    const std::vector<geometry::LineSegment2D>& segments,
    const CriticalZoneParams& params
) {
    std::vector<size_t> corner_indices;
    
    for (size_t i = 1; i < segments.size(); i++) {
        const auto& prev_seg = segments[i-1];
        const auto& curr_seg = segments[i];
        
        // Check if segments are connected
        double connection_distance = prev_seg.end.distance_to(curr_seg.start);
        
        if (connection_distance < params.nozzle_diameter * 0.1) {  // Connected segments
            double angle = calculate_angle_between_segments(prev_seg, curr_seg);
            
            if (angle < params.corner_angle_threshold) {  // Sharp corner
                corner_indices.push_back(i);
            }
        }
    }
    
    return corner_indices;
}

std::vector<size_t> CriticalZoneOptimizer::detect_layer_starts(
    const std::vector<geometry::LineSegment2D>& segments,
    const CriticalZoneParams& params
) {
    std::vector<size_t> start_indices;
    
    if (!segments.empty()) {
        // First segment is always a layer start
        start_indices.push_back(0);
        
        // Look for other layer starts (after long travel moves)
        for (size_t i = 1; i < segments.size(); i++) {
            const auto& prev_seg = segments[i-1];
            const auto& curr_seg = segments[i];
            
            double travel_distance = prev_seg.end.distance_to(curr_seg.start);
            
            if (travel_distance > params.nozzle_diameter * 5.0) {  // Long travel move
                start_indices.push_back(i);
            }
        }
    }
    
    return start_indices;
}

std::vector<double> CriticalZoneOptimizer::apply_width_enhancement(
    const std::vector<geometry::LineSegment2D>& segments,
    const std::vector<double>& widths,
    const std::vector<size_t>& critical_indices,
    const CriticalZoneParams& params
) {
    std::vector<double> enhanced_widths = widths;
    
    for (size_t critical_idx : critical_indices) {
        if (critical_idx >= segments.size()) continue;
        
        // Calculate enhanced width
        double original_width = enhanced_widths[critical_idx];
        double enhanced_width = std::min(original_width * params.width_multiplier, 
                                       params.max_critical_width);
        
        // Apply gradual transition over critical length
        enhanced_widths = apply_gradual_transition(segments, enhanced_widths, 
                                                 critical_idx, enhanced_width, params);
    }
    
    return enhanced_widths;
}

double CriticalZoneOptimizer::calculate_angle_between_segments(
    const geometry::LineSegment2D& seg1,
    const geometry::LineSegment2D& seg2
) {
    // Calculate direction vectors
    geometry::Point2D dir1 = seg1.end - seg1.start;
    geometry::Point2D dir2 = seg2.end - seg2.start;
    
    double len1 = dir1.length();
    double len2 = dir2.length();
    
    if (len1 < 1e-6 || len2 < 1e-6) {
        return 180.0;  // Invalid segments
    }
    
    // Normalize
    dir1 = dir1 / len1;
    dir2 = dir2 / len2;
    
    // Calculate dot product for angle
    double dot_product = dir1.x * dir2.x + dir1.y * dir2.y;
    dot_product = std::max(-1.0, std::min(1.0, dot_product));  // Clamp to valid range
    
    double angle_radians = std::acos(dot_product);
    return angle_radians * RADIANS_TO_DEGREES;
}

bool CriticalZoneOptimizer::is_near_boundary(
    const geometry::Point2D& point,
    const std::vector<geometry::LineSegment2D>& segments,
    double threshold
) {
    for (const auto& segment : segments) {
        // Simple distance check to segment midpoint
        geometry::Point2D seg_midpoint = segment.midpoint();
        double distance = point.distance_to(seg_midpoint);
        
        if (distance < threshold) {
            return true;
        }
    }
    
    return false;
}

std::vector<double> CriticalZoneOptimizer::apply_gradual_transition(
    const std::vector<geometry::LineSegment2D>& segments,
    const std::vector<double>& widths,
    size_t start_index,
    double enhanced_width,
    const CriticalZoneParams& params
) {
    std::vector<double> transitioned_widths = widths;
    
    if (start_index >= segments.size()) {
        return transitioned_widths;
    }
    
    double accumulated_length = 0.0;
    double original_width = widths[start_index];
    
    // Apply enhancement over critical length
    for (size_t i = start_index; i < segments.size() && accumulated_length < params.critical_length; i++) {
        double segment_length = segments[i].length();
        
        // Calculate transition factor (1.0 = fully enhanced, 0.0 = original)
        double transition_factor = 1.0 - (accumulated_length / params.critical_length);
        transition_factor = std::max(0.0, std::min(1.0, transition_factor));
        
        // Apply smooth transition using cosine interpolation
        double smooth_factor = (1.0 - std::cos(transition_factor * M_PI)) * 0.5;
        
        // Blend original and enhanced widths
        transitioned_widths[i] = original_width + (enhanced_width - original_width) * smooth_factor;
        
        accumulated_length += segment_length;
    }
    
    return transitioned_widths;
}

} // namespace algorithms
} // namespace turbo_snail