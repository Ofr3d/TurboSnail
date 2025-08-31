/**
 * @file smart_width_distribution.cpp
 * @brief Implementation of Smart Width Distribution for Adaptive Line Width Control
 */

#include "smart_width_distribution.hpp"
#include <algorithm>
#include <cmath>
#include <chrono>
#include <numeric>

namespace mako {
namespace toolpath {

SmartWidthDistributor::SmartWidthDistributor() {
    grid_width_ = 0;
    grid_height_ = 0;
    cell_size_ = 1.0;
    last_analysis_time_ = 0.0;
    segments_processed_ = 0;
}

SmartWidthDistributor::~SmartWidthDistributor() {
    // Cleanup handled by containers
}

slicing::SliceLayer SmartWidthDistributor::optimize_layer_widths(const slicing::SliceLayer& layer,
                                                                const SmartWidthParameters& params) {
    auto start_time = std::chrono::high_resolution_clock::now();
    
    slicing::SliceLayer optimized_layer = layer;
    
    if (progress_callback_) {
        progress_callback_(0.0);
    }
    
    // Collect all segments from layer
    std::vector<geometry::LineSegment2D> all_segments;
    
    // Add perimeter segments
    for (const auto& perimeter : layer.perimeters) {
        for (size_t i = 0; i < perimeter.size(); ++i) {
            size_t next = (i + 1) % perimeter.size();
            all_segments.emplace_back(perimeter[i], perimeter[next]);
        }
    }
    
    // Add infill segments
    all_segments.insert(all_segments.end(), layer.infill.begin(), layer.infill.end());
    
    segments_processed_ = static_cast<int>(all_segments.size());
    
    if (progress_callback_) {
        progress_callback_(0.2);
    }
    
    // Analyze segment widths
    LayerWidthDistribution width_distribution = analyze_segment_widths(all_segments, params);
    
    if (progress_callback_) {
        progress_callback_(0.8);
    }
    
    // Apply width adjustments to layer (for now, just store results)
    // In full implementation, would modify the layer's segment data structure
    
    // Calculate performance metrics
    auto end_time = std::chrono::high_resolution_clock::now();
    last_analysis_time_ = std::chrono::duration<double>(end_time - start_time).count();
    
    if (progress_callback_) {
        progress_callback_(1.0);
    }
    
    return optimized_layer;
}

LayerWidthDistribution SmartWidthDistributor::analyze_segment_widths(
    const std::vector<geometry::LineSegment2D>& segments,
    const SmartWidthParameters& params) {
    
    LayerWidthDistribution result;
    result.total_segments = static_cast<int>(segments.size());
    
    if (segments.empty()) {
        return result;
    }
    
    // Build geometry analysis data
    build_geometry_analysis(segments, params);
    
    // Detect thin walls
    std::vector<int> thin_wall_indices = detect_thin_walls(segments, params);
    
    // Identify critical sections
    std::vector<int> critical_sections = identify_critical_sections(segments, params);
    
    // Analyze each segment
    std::vector<double> widths;
    widths.reserve(segments.size());
    
    for (size_t i = 0; i < segments.size(); ++i) {
        WidthAdjustment adjustment = calculate_segment_width(segments[i], params);
        
        // Check if this is a thin wall
        if (std::find(thin_wall_indices.begin(), thin_wall_indices.end(), i) != thin_wall_indices.end()) {
            adjustment.is_thin_wall = true;
            adjustment = optimize_thin_wall_width(segments[i], geometry_data_.wall_thicknesses[i], params);
            result.thin_walls_adjusted++;
        }
        
        // Check if this is a critical section
        if (std::find(critical_sections.begin(), critical_sections.end(), i) != critical_sections.end()) {
            adjustment.is_critical_section = true;
            result.critical_sections++;
        }
        
        // Validate and apply constraints
        if (!validate_width_adjustment(adjustment, params)) {
            apply_safety_constraints(adjustment, params);
        }
        
        // Calculate quality metrics
        adjustment.strength_improvement = calculate_strength_improvement(adjustment);
        adjustment.time_impact = estimate_time_impact(adjustment, params);
        
        result.segment_widths.push_back(adjustment);
        widths.push_back(adjustment.start_width);
        
        // Accumulate statistics
        result.total_strength_gain += adjustment.strength_improvement;
        result.total_time_change += adjustment.time_impact;
    }
    
    // Apply width smoothing
    apply_width_smoothing(result.segment_widths, params);
    
    // Calculate final statistics
    if (!widths.empty()) {
        result.average_width = std::accumulate(widths.begin(), widths.end(), 0.0) / widths.size();
        
        // Calculate variance
        double mean = result.average_width;
        double sum_sq_diff = 0.0;
        for (double width : widths) {
            double diff = width - mean;
            sum_sq_diff += diff * diff;
        }
        result.width_variance = sum_sq_diff / widths.size();
    }
    
    // Calculate quality scores
    result.geometric_accuracy = 0.9; // Placeholder calculation
    result.surface_quality = 0.85;   // Placeholder calculation  
    result.mechanical_strength = 1.0 + (result.total_strength_gain / 100.0);
    
    return result;
}

void SmartWidthDistributor::set_progress_callback(std::function<void(double)> callback) {
    progress_callback_ = callback;
}

void SmartWidthDistributor::build_geometry_analysis(const std::vector<geometry::LineSegment2D>& segments,
                                                   const SmartWidthParameters& params) {
    geometry_data_.wall_thicknesses.clear();
    geometry_data_.gap_positions.clear();
    geometry_data_.gap_widths.clear();
    geometry_data_.thin_wall_flags.clear();
    geometry_data_.critical_section_flags.clear();
    
    geometry_data_.wall_thicknesses.reserve(segments.size());
    geometry_data_.thin_wall_flags.reserve(segments.size());
    geometry_data_.critical_section_flags.reserve(segments.size());
    
    // Analyze wall thickness for each segment
    for (const auto& segment : segments) {
        geometry::Point2D direction = segment.end - segment.start;
        geometry::Point2D perpendicular(-direction.y, direction.x); // 90-degree rotation
        perpendicular = geometry::Point2D(
            perpendicular.x / std::sqrt(perpendicular.x * perpendicular.x + perpendicular.y * perpendicular.y),
            perpendicular.y / std::sqrt(perpendicular.x * perpendicular.x + perpendicular.y * perpendicular.y)
        ); // Normalize
        
        geometry::Point2D midpoint = segment.midpoint();
        double thickness = analyze_wall_thickness(midpoint, perpendicular, params);
        
        geometry_data_.wall_thicknesses.push_back(thickness);
        geometry_data_.thin_wall_flags.push_back(thickness < params.thin_wall_threshold * params.nozzle_diameter);
        geometry_data_.critical_section_flags.push_back(is_high_stress_area(midpoint, segments));
    }
    
    // Detect gaps
    geometry_data_.gap_positions = detect_gaps(segments, params);
    geometry_data_.gap_widths.resize(geometry_data_.gap_positions.size(), 0.5); // Placeholder values
}

double SmartWidthDistributor::analyze_wall_thickness(const geometry::Point2D& position, 
                                                    const geometry::Point2D& direction,
                                                    const SmartWidthParameters& params) {
    // Simplified wall thickness analysis
    // In full implementation, would cast rays in perpendicular directions
    // and measure distance to nearest parallel wall
    
    // For now, return a reasonable default based on nozzle diameter
    return params.nozzle_diameter * 2.0; // Assume 2-line wall thickness
}

std::vector<geometry::Point2D> SmartWidthDistributor::detect_gaps(
    const std::vector<geometry::LineSegment2D>& segments,
    const SmartWidthParameters& params) {
    
    std::vector<geometry::Point2D> gaps;
    
    // Simple gap detection - find areas between segments
    for (size_t i = 0; i < segments.size(); ++i) {
        for (size_t j = i + 1; j < segments.size(); ++j) {
            const auto& seg1 = segments[i];
            const auto& seg2 = segments[j];
            
            // Check if segments are close but not connected
            double min_distance = std::min({
                seg1.start.distance_to(seg2.start),
                seg1.start.distance_to(seg2.end),
                seg1.end.distance_to(seg2.start),
                seg1.end.distance_to(seg2.end)
            });
            
            if (min_distance < params.gap_fill_threshold && min_distance > 0.01) {
                // Found a potential gap
                geometry::Point2D gap_center = geometry::Point2D(
                    (seg1.midpoint().x + seg2.midpoint().x) * 0.5,
                    (seg1.midpoint().y + seg2.midpoint().y) * 0.5
                );
                gaps.push_back(gap_center);
            }
        }
    }
    
    return gaps;
}

WidthAdjustment SmartWidthDistributor::calculate_segment_width(const geometry::LineSegment2D& segment,
                                                              const SmartWidthParameters& params) {
    WidthAdjustment adjustment;
    adjustment.start_position = segment.start;
    adjustment.end_position = segment.end;
    adjustment.original_width = params.nozzle_diameter; // Default width
    
    // Start with default width
    double optimal_width = params.nozzle_diameter;
    
    // Apply physics constraints
    optimal_width = apply_physics_constraints(optimal_width, segment, params);
    
    // Set final width
    adjustment.start_width = optimal_width;
    adjustment.end_width = optimal_width;
    
    return adjustment;
}

double SmartWidthDistributor::calculate_optimal_width(double available_space, 
                                                     double nozzle_diameter,
                                                     const SmartWidthParameters& params) {
    // Calculate optimal width based on available space
    double min_width = nozzle_diameter * params.min_width_ratio;
    double max_width = nozzle_diameter * params.max_width_ratio;
    
    // Use available space but stay within constraints
    double optimal = std::min(available_space * 0.9, max_width); // Leave 10% margin
    optimal = std::max(optimal, min_width);
    
    return optimal;
}

double SmartWidthDistributor::apply_physics_constraints(double desired_width, 
                                                       const geometry::LineSegment2D& segment,
                                                       const SmartWidthParameters& params) {
    double constrained_width = desired_width;
    
    // Apply nozzle diameter ratio constraints
    double min_width = params.nozzle_diameter * params.min_width_ratio;
    double max_width = params.nozzle_diameter * params.max_width_ratio;
    
    constrained_width = std::max(min_width, std::min(max_width, constrained_width));
    
    // Apply flow rate constraints (simplified)
    double segment_length = segment.length();
    if (segment_length > 0) {
        double max_width_for_flow = params.max_flow_rate / (segment_length * 10.0); // Simplified calculation
        constrained_width = std::min(constrained_width, max_width_for_flow);
    }
    
    return constrained_width;
}

std::vector<int> SmartWidthDistributor::detect_thin_walls(const std::vector<geometry::LineSegment2D>& segments,
                                                         const SmartWidthParameters& params) {
    std::vector<int> thin_wall_indices;
    
    for (size_t i = 0; i < geometry_data_.thin_wall_flags.size(); ++i) {
        if (geometry_data_.thin_wall_flags[i]) {
            thin_wall_indices.push_back(static_cast<int>(i));
        }
    }
    
    return thin_wall_indices;
}

WidthAdjustment SmartWidthDistributor::optimize_thin_wall_width(const geometry::LineSegment2D& segment,
                                                               double wall_thickness,
                                                               const SmartWidthParameters& params) {
    WidthAdjustment adjustment = calculate_segment_width(segment, params);
    
    // For thin walls, use the full available thickness
    double optimal_width = calculate_optimal_width(wall_thickness, params.nozzle_diameter, params);
    
    adjustment.start_width = optimal_width;
    adjustment.end_width = optimal_width;
    adjustment.wall_thickness = wall_thickness;
    adjustment.is_thin_wall = true;
    
    return adjustment;
}

std::vector<int> SmartWidthDistributor::identify_critical_sections(
    const std::vector<geometry::LineSegment2D>& segments,
    const SmartWidthParameters& params) {
    
    std::vector<int> critical_indices;
    
    for (size_t i = 0; i < geometry_data_.critical_section_flags.size(); ++i) {
        if (geometry_data_.critical_section_flags[i]) {
            critical_indices.push_back(static_cast<int>(i));
        }
    }
    
    return critical_indices;
}

bool SmartWidthDistributor::is_high_stress_area(const geometry::Point2D& position,
                                               const std::vector<geometry::LineSegment2D>& segments) {
    // Simple heuristic: areas with many nearby segments are high-stress
    int nearby_segments = 0;
    const double stress_radius = 2.0; // mm
    
    for (const auto& segment : segments) {
        if (position.distance_to(segment.midpoint()) < stress_radius) {
            nearby_segments++;
        }
    }
    
    return nearby_segments > 5; // Threshold for high-stress area
}

void SmartWidthDistributor::apply_width_smoothing(std::vector<WidthAdjustment>& adjustments,
                                                  const SmartWidthParameters& params) {
    if (adjustments.size() < 3) {
        return; // Need at least 3 segments for smoothing
    }
    
    // Apply smoothing iterations
    for (int iter = 0; iter < params.smoothing_iterations; ++iter) {
        std::vector<WidthAdjustment> smoothed = adjustments;
        
        for (size_t i = 1; i < adjustments.size() - 1; ++i) {
            // Don't smooth critical sections or thin walls aggressively
            if (adjustments[i].is_critical_section || adjustments[i].is_thin_wall) {
                continue;
            }
            
            // Simple averaging with neighbors
            double avg_width = (adjustments[i-1].start_width + 
                              adjustments[i].start_width + 
                              adjustments[i+1].start_width) / 3.0;
            
            // Apply smoothing factor (don't change too drastically)
            double smoothing_factor = 0.3;
            smoothed[i].start_width = adjustments[i].start_width * (1.0 - smoothing_factor) + 
                                     avg_width * smoothing_factor;
            smoothed[i].end_width = smoothed[i].start_width;
        }
        
        adjustments = smoothed;
    }
}

double SmartWidthDistributor::calculate_strength_improvement(const WidthAdjustment& adjustment) {
    if (adjustment.is_thin_wall && adjustment.start_width > adjustment.original_width) {
        // Thin wall improvements can provide significant strength gains
        return ((adjustment.start_width - adjustment.original_width) / adjustment.original_width) * 50.0;
    }
    
    if (adjustment.is_gap_fill) {
        // Gap filling provides moderate strength improvement
        return 15.0;
    }
    
    return 0.0; // No improvement for standard segments
}

double SmartWidthDistributor::estimate_time_impact(const WidthAdjustment& adjustment,
                                                  const SmartWidthParameters& params) {
    // Wider lines generally print faster (less passes needed)
    // Narrower lines print slower but with higher quality
    
    double width_ratio = adjustment.start_width / adjustment.original_width;
    double segment_length = adjustment.start_position.distance_to(adjustment.end_position);
    
    // Time impact is roughly proportional to width change and segment length
    double time_factor = (1.0 / width_ratio - 1.0); // Positive for narrower, negative for wider
    return time_factor * segment_length * 0.1; // seconds per mm
}

bool SmartWidthDistributor::validate_width_adjustment(const WidthAdjustment& adjustment,
                                                     const SmartWidthParameters& params) {
    // Check basic constraints
    double min_width = params.nozzle_diameter * params.min_width_ratio;
    double max_width = params.nozzle_diameter * params.max_width_ratio;
    
    bool start_valid = (adjustment.start_width >= min_width && adjustment.start_width <= max_width);
    bool end_valid = (adjustment.end_width >= min_width && adjustment.end_width <= max_width);
    
    return start_valid && end_valid;
}

void SmartWidthDistributor::apply_safety_constraints(WidthAdjustment& adjustment,
                                                    const SmartWidthParameters& params) {
    double min_width = params.nozzle_diameter * params.min_width_ratio;
    double max_width = params.nozzle_diameter * params.max_width_ratio;
    
    // Clamp widths to safe ranges
    adjustment.start_width = std::max(min_width, std::min(max_width, adjustment.start_width));
    adjustment.end_width = std::max(min_width, std::min(max_width, adjustment.end_width));
}

// Helper function implementations
slicing::SliceLayer apply_smart_width_distribution(const slicing::SliceLayer& layer,
                                                  double nozzle_diameter) {
    SmartWidthDistributor distributor;
    SmartWidthParameters params;
    params.nozzle_diameter = nozzle_diameter;
    
    return distributor.optimize_layer_widths(layer, params);
}

bool validate_line_width(double width, double nozzle_diameter, double layer_height) {
    // Basic printability checks
    double min_width = nozzle_diameter * 0.3;
    double max_width = nozzle_diameter * 1.5;
    
    // Width should be reasonable relative to layer height
    double max_width_for_height = layer_height * 4.0; // Heuristic
    
    return (width >= min_width) && 
           (width <= max_width) && 
           (width <= max_width_for_height);
}

double calculate_thin_wall_width(double wall_thickness, double nozzle_diameter) {
    // For thin walls, use the full available thickness but respect nozzle constraints
    double min_width = nozzle_diameter * 0.3;
    double max_width = nozzle_diameter * 1.5;
    
    double optimal_width = wall_thickness * 0.9; // Leave small margin
    return std::max(min_width, std::min(max_width, optimal_width));
}

} // namespace toolpath
} // namespace mako