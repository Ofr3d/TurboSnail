/**
 * @file smart_width_distributor.cpp
 * @brief Implementation of smart width distribution
 */

#include "smart_width_distributor.hpp"
#include "../../utils/logging.hpp"
#include <algorithm>
#include <cmath>
#include <numeric>

#define _USE_MATH_DEFINES
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace turbo_snail {
namespace algorithms {

WidthDistributionResult SmartWidthDistributor::distribute_widths(
    const std::vector<geometry::LineSegment2D>& segments,
    const WidthDistributionParams& params
) {
    WidthDistributionResult result;
    
    if (segments.empty()) {
        return result;
    }
    
    result.segments = segments;
    result.widths.resize(segments.size());
    result.is_gap_fill.resize(segments.size(), false);
    
    // Step 1: Calculate initial widths based on available space
    std::vector<double> raw_widths;
    raw_widths.reserve(segments.size());
    
    for (size_t i = 0; i < segments.size(); i++) {
        const auto& segment = segments[i];
        
        // Calculate available space around this segment
        double available_space = calculate_segment_spacing(segment, segments);
        
        // Optimize width for this segment
        double optimal_width = optimize_segment_width(segment, available_space, params);
        
        raw_widths.push_back(optimal_width);
        
        // Update statistics
        result.total_length += segment.length();
    }
    
    // Step 2: Phase 2 - Apply medial axis analysis if enabled
    if (params.enable_medial_axis) {
        auto medial_data = calculate_medial_axis(segments, params);
        
        // Blend medial axis widths with raw widths
        for (size_t i = 0; i < std::min(raw_widths.size(), medial_data.size()); i++) {
            double medial_width = medial_data[i].second;
            // 70% medial axis, 30% original calculation for stability
            raw_widths[i] = raw_widths[i] * 0.3 + medial_width * 0.7;
        }
    }
    
    // Step 3: Detect thin walls
    auto thin_wall_indices = detect_thin_walls(segments, params);
    for (size_t idx : thin_wall_indices) {
        if (idx < raw_widths.size()) {
            // Use minimum width for thin walls
            raw_widths[idx] = params.nozzle_diameter * params.min_width_factor;
        }
    }
    
    // Step 4: Apply visibility weighting if enabled
    if (params.enable_visibility_weighting) {
        raw_widths = apply_visibility_weighting(segments, raw_widths, params);
    }
    
    // Step 5: Validate physics constraints
    raw_widths = validate_physics_constraints(segments, raw_widths, params);
    
    // Step 6: Smooth width transitions
    result.widths = smooth_width_transitions(segments, raw_widths, params);
    
    // Step 7: Generate gap fill if enabled
    if (params.enable_gap_fill) {
        // Identify segments that need gap fill
        for (size_t i = 0; i < result.widths.size(); i++) {
            if (result.widths[i] < params.nozzle_diameter * 0.5) {
                result.is_gap_fill[i] = true;
            }
        }
    }
    
    // Step 8: Calculate final statistics
    if (!result.widths.empty()) {
        double total_width = 0.0;
        int transition_count = 0;
        
        for (size_t i = 0; i < result.widths.size(); i++) {
            total_width += result.widths[i];
            
            if (i > 0) {
                double width_change = std::abs(result.widths[i] - result.widths[i-1]);
                if (width_change > params.nozzle_diameter * 0.1) {
                    transition_count++;
                }
            }
        }
        
        result.avg_width = total_width / result.widths.size();
        result.transitions = transition_count;
    }
    
    utils::Logger::instance().info("Width distribution: " + std::to_string(segments.size()) + 
                                  " segments, avg width: " + std::to_string(result.avg_width) + 
                                  "mm, " + std::to_string(result.transitions) + " transitions");
    
    return result;
}

std::vector<geometry::Point2D> SmartWidthDistributor::create_variable_perimeter(
    const std::vector<geometry::LineSegment2D>& segments,
    const std::vector<double>& widths
) {
    std::vector<geometry::Point2D> perimeter;
    
    if (segments.size() != widths.size() || segments.empty()) {
        return perimeter;
    }
    
    // Create variable-width perimeter by offsetting segments
    std::vector<geometry::Point2D> left_side, right_side;
    
    for (size_t i = 0; i < segments.size(); i++) {
        const auto& segment = segments[i];
        double width = widths[i];
        
        // Calculate perpendicular direction
        geometry::Point2D dir = segment.end - segment.start;
        double length = dir.length();
        
        if (length > MIN_SEGMENT_LENGTH) {
            dir = dir / length;  // Normalize
            geometry::Point2D perp(-dir.y, dir.x);  // Perpendicular
            
            double half_width = width * 0.5;
            
            // Add offset points
            left_side.push_back(segment.start + perp * half_width);
            left_side.push_back(segment.end + perp * half_width);
            
            right_side.push_back(segment.start - perp * half_width);
            right_side.push_back(segment.end - perp * half_width);
        }
    }
    
    // Combine left and right sides
    perimeter.insert(perimeter.end(), left_side.begin(), left_side.end());
    
    // Add right side in reverse order
    perimeter.insert(perimeter.end(), right_side.rbegin(), right_side.rend());
    
    return perimeter;
}

std::vector<size_t> SmartWidthDistributor::detect_thin_walls(
    const std::vector<geometry::LineSegment2D>& segments,
    const WidthDistributionParams& params
) {
    std::vector<size_t> thin_walls;
    
    double min_spacing = params.nozzle_diameter * 1.2;  // Minimum spacing for normal extrusion
    
    for (size_t i = 0; i < segments.size(); i++) {
        const auto& segment = segments[i];
        
        double spacing = calculate_segment_spacing(segment, segments);
        
        if (spacing < min_spacing && spacing > params.nozzle_diameter * params.min_width_factor) {
            thin_walls.push_back(i);
        }
    }
    
    return thin_walls;
}

WidthDistributionResult SmartWidthDistributor::generate_gap_fill(
    const std::vector<geometry::LineSegment2D>& segments,
    const WidthDistributionParams& params
) {
    WidthDistributionResult result;
    
    // Find narrow gaps between segments
    for (size_t i = 0; i < segments.size(); i++) {
        const auto& segment = segments[i];
        double spacing = calculate_segment_spacing(segment, segments);
        
        // Check if this is a gap that needs filling
        double min_gap = params.nozzle_diameter * params.min_width_factor;
        double max_gap = params.nozzle_diameter * 0.8;
        
        if (spacing >= min_gap && spacing <= max_gap) {
            result.segments.push_back(segment);
            result.widths.push_back(spacing * 0.9); // Slightly smaller than gap
            result.is_gap_fill.push_back(true);
            result.total_length += segment.length();
        }
    }
    
    if (!result.segments.empty()) {
        result.avg_width = std::accumulate(result.widths.begin(), result.widths.end(), 0.0) / result.widths.size();
    }
    
    return result;
}

std::vector<double> SmartWidthDistributor::smooth_width_transitions(
    const std::vector<geometry::LineSegment2D>& segments,
    const std::vector<double>& widths,
    const WidthDistributionParams& params
) {
    if (segments.size() != widths.size() || segments.empty()) {
        return widths;
    }
    
    std::vector<double> smoothed = widths;
    
    // Apply smoothing filter to reduce abrupt width changes
    for (size_t i = 1; i < smoothed.size() - 1; i++) {
        double current_length = segments[i].length();
        
        if (current_length < params.transition_length) {
            // Use weighted average with neighbors
            double weight_prev = 0.3;
            double weight_curr = 0.4;
            double weight_next = 0.3;
            
            smoothed[i] = weight_prev * widths[i-1] + 
                         weight_curr * widths[i] + 
                         weight_next * widths[i+1];
            
            // Clamp to valid range
            smoothed[i] = std::max(smoothed[i], params.nozzle_diameter * params.min_width_factor);
            smoothed[i] = std::min(smoothed[i], params.nozzle_diameter * params.max_width_factor);
        }
    }
    
    // Apply rate limiting for width changes
    for (size_t i = 1; i < smoothed.size(); i++) {
        double segment_length = segments[i].length();
        double max_change = MAX_WIDTH_CHANGE_RATE * segment_length;
        
        double change = smoothed[i] - smoothed[i-1];
        if (std::abs(change) > max_change) {
            smoothed[i] = smoothed[i-1] + (change > 0 ? max_change : -max_change);
        }
    }
    
    return smoothed;
}

double SmartWidthDistributor::calculate_segment_spacing(
    const geometry::LineSegment2D& segment,
    const std::vector<geometry::LineSegment2D>& all_segments
) {
    double min_distance = std::numeric_limits<double>::max();
    
    // Find closest distance to any other segment
    for (const auto& other : all_segments) {
        if (&other == &segment) continue;  // Skip self
        
        // Simplified distance calculation - use midpoints
        geometry::Point2D mid1 = (segment.start + segment.end) * 0.5;
        geometry::Point2D mid2 = (other.start + other.end) * 0.5;
        
        double distance = (mid2 - mid1).length();
        min_distance = std::min(min_distance, distance);
    }
    
    return (min_distance == std::numeric_limits<double>::max()) ? 1.0 : min_distance;
}

double SmartWidthDistributor::optimize_segment_width(
    const geometry::LineSegment2D& segment,
    double available_space,
    const WidthDistributionParams& params
) {
    double min_width = params.nozzle_diameter * params.min_width_factor;
    double max_width = params.nozzle_diameter * params.max_width_factor;
    
    // Use a fraction of available space
    double desired_width = available_space * 0.8;
    
    // Clamp to valid range
    desired_width = std::max(desired_width, min_width);
    desired_width = std::min(desired_width, max_width);
    
    // Prefer standard nozzle diameter when possible
    if (std::abs(desired_width - params.nozzle_diameter) < 0.05) {
        desired_width = params.nozzle_diameter;
    }
    
    return desired_width;
}

double SmartWidthDistributor::calculate_transition_factor(
    double start_width,
    double end_width,
    double transition_length,
    double segment_length
) {
    if (segment_length >= transition_length) {
        return 1.0;  // Complete transition
    }
    
    if (transition_length <= 0.0 || segment_length <= 0.0) {
        return 0.0;
    }
    
    // Smooth transition using cosine interpolation
    double t = segment_length / transition_length;
    return (1.0 - std::cos(t * M_PI)) * 0.5;
}

// Phase 2: Advanced width distribution implementations

std::vector<std::pair<geometry::Point2D, double>> SmartWidthDistributor::calculate_medial_axis(
    const std::vector<geometry::LineSegment2D>& segments,
    const WidthDistributionParams& params
) {
    std::vector<std::pair<geometry::Point2D, double>> medial_axis;
    
    if (segments.empty()) {
        return medial_axis;
    }
    
    // Simplified medial axis calculation
    // In production, this would use CGAL straight_skeleton for robustness
    for (size_t i = 0; i < segments.size(); i++) {
        const auto& segment = segments[i];
        geometry::Point2D midpoint = segment.midpoint();
        
        // Calculate distance to nearest boundary
        double min_distance = std::numeric_limits<double>::max();
        for (const auto& other : segments) {
            if (&other == &segment) continue;
            
            // Distance from midpoint to other segment
            geometry::Point2D other_mid = other.midpoint();
            double dist = midpoint.distance_to(other_mid);
            min_distance = std::min(min_distance, dist);
        }
        
        // Medial axis width is twice the distance to boundary
        double medial_width = std::min(min_distance * 1.8, params.nozzle_diameter * params.max_width_factor);
        medial_width = std::max(medial_width, params.nozzle_diameter * params.min_width_factor);
        
        medial_axis.push_back(std::make_pair(midpoint, medial_width));
    }
    
    return medial_axis;
}

std::vector<double> SmartWidthDistributor::apply_visibility_weighting(
    const std::vector<geometry::LineSegment2D>& segments,
    const std::vector<double>& widths,
    const WidthDistributionParams& params
) {
    if (segments.size() != widths.size()) {
        return widths;
    }
    
    std::vector<double> weighted_widths = widths;
    
    // Apply visibility-based error weighting
    // Segments in more visible areas (outer perimeters) get more conservative widths
    for (size_t i = 0; i < segments.size(); i++) {
        const auto& segment = segments[i];
        
        // Calculate visibility factor (0 = hidden, 1 = fully visible)
        double visibility_factor = 0.5;  // Default mid-visibility
        
        // Check segment position relative to others
        geometry::Point2D segment_center = segment.midpoint();
        int neighbors = 0;
        double total_distance = 0.0;
        
        for (size_t j = 0; j < segments.size(); j++) {
            if (i == j) continue;
            
            geometry::Point2D other_center = segments[j].midpoint();
            double distance = segment_center.distance_to(other_center);
            
            if (distance < params.nozzle_diameter * 5.0) {  // Within influence range
                neighbors++;
                total_distance += distance;
            }
        }
        
        // Outer segments (fewer neighbors) are more visible
        if (neighbors > 0) {
            double avg_distance = total_distance / neighbors;
            visibility_factor = std::min(1.0, avg_distance / (params.nozzle_diameter * 3.0));
        }
        
        // Apply visibility weighting to width
        if (params.enable_visibility_weighting) {
            // More visible segments use slightly reduced width for better accuracy
            double visibility_adjustment = 1.0 - (visibility_factor * 0.1);  // Up to 10% reduction
            weighted_widths[i] *= visibility_adjustment;
            
            // Ensure we don't go below minimum
            weighted_widths[i] = std::max(weighted_widths[i], params.nozzle_diameter * params.min_width_factor);
        }
    }
    
    return weighted_widths;
}

std::vector<double> SmartWidthDistributor::validate_physics_constraints(
    const std::vector<geometry::LineSegment2D>& segments,
    const std::vector<double>& widths,
    const WidthDistributionParams& params
) {
    if (segments.size() != widths.size()) {
        return widths;
    }
    
    std::vector<double> validated_widths = widths;
    
    // Apply physics-based constraints for printability
    for (size_t i = 0; i < segments.size(); i++) {
        double proposed_width = validated_widths[i];
        double segment_length = segments[i].length();
        
        // Constraint 1: Minimum flow rate constraint
        // Very short segments need minimum width to maintain flow
        if (segment_length < params.nozzle_diameter) {
            double min_flow_width = params.nozzle_diameter * 0.8;
            validated_widths[i] = std::max(validated_widths[i], min_flow_width);
        }
        
        // Constraint 2: Maximum width for stability
        // Wide extrusions need length to be stable
        double max_stable_width = params.nozzle_diameter * params.physics_constraint_factor;
        if (segment_length < params.nozzle_diameter * 2.0) {
            max_stable_width *= 0.8;  // Reduce max width for short segments
        }
        validated_widths[i] = std::min(validated_widths[i], max_stable_width);
        
        // Constraint 3: Adjacent segment compatibility
        if (i > 0) {
            double prev_width = validated_widths[i-1];
            double max_change = params.nozzle_diameter * 0.3;  // 30% max change
            
            if (std::abs(proposed_width - prev_width) > max_change) {
                // Gradually transition to target width
                if (proposed_width > prev_width) {
                    validated_widths[i] = prev_width + max_change;
                } else {
                    validated_widths[i] = prev_width - max_change;
                }
            }
        }
        
        // Final bounds check
        validated_widths[i] = std::max(validated_widths[i], params.nozzle_diameter * params.min_width_factor);
        validated_widths[i] = std::min(validated_widths[i], params.nozzle_diameter * params.max_width_factor);
    }
    
    return validated_widths;
}

} // namespace algorithms
} // namespace turbo_snail