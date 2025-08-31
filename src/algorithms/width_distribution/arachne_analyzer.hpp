#pragma once

#include "../../core/geometry/geometry_types.hpp"

namespace mako::algorithms {

// Arachne-style width distribution analysis with visibility enhancement
class ArachneAnalyzer {
public:
    // Enhanced width analysis with visibility prioritization
    struct WidthAnalysis {
        std::vector<double> line_widths;
        std::vector<geometry::Point2D> line_centers;
        std::vector<double> visibility_scores;    // NEW: Visibility-based prioritization
        std::vector<bool> critical_segments;      // NEW: Critical accuracy zones
        double error_metric = 0.0;
        double visibility_weighted_error = 0.0;  // NEW: Weighted by visibility
        bool is_printable = true;
        
        // Performance metrics
        double dimensional_accuracy_gain = 0.0;  // Expected % improvement
        int optimization_iterations = 0;
    };
    
    // Main analysis with visibility enhancement
    static WidthAnalysis analyze_polygon(const geometry::Polygon& polygon, 
                                       double nozzle_diameter = 0.4,
                                       double min_width_factor = 0.3,
                                       double max_width_factor = 1.5);
    
    // Visibility-enhanced error distribution
    static WidthAnalysis optimize_with_visibility(const geometry::Polygon& polygon,
                                                const WidthAnalysis& initial_analysis);
    
    // Medial axis calculation for line placement
    static std::vector<geometry::Point2D> calculate_medial_axis(const geometry::Polygon& polygon);
    
    // Width optimization with physics constraints
    static std::vector<double> optimize_line_widths(const std::vector<geometry::Point2D>& medial_axis,
                                                   const geometry::Polygon& polygon,
                                                   double nozzle_diameter);
    
private:
    // Core algorithms
    static double calculate_visibility_score(const geometry::Point2D& point, 
                                            const geometry::Polygon& polygon);
    static double calculate_local_error(const geometry::Point2D& center, 
                                       double line_width,
                                       const geometry::Polygon& polygon);
    static bool validate_physics_constraints(double width, double nozzle_diameter);
    
    // Medial axis helpers
    static std::vector<geometry::Point2D> compute_skeleton_points(const geometry::Polygon& polygon);
    static void refine_skeleton(std::vector<geometry::Point2D>& skeleton_points,
                               const geometry::Polygon& polygon);
};

} // namespace mako::algorithms