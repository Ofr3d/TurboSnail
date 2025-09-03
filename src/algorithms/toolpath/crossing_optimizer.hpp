#pragma once

#include "../../core/geometry/geometry_types.hpp"
#include <vector>

namespace mako::algorithms {

enum class CrossingType {
    STRAIGHT_THROUGH,  // Direct line through infill
    CURVED_PATH,       // Follow infill pattern
    AVOID_CROSSING     // Go around infill
};

struct CrossingAnalysis {
    geometry::Point3D start_point;
    geometry::Point3D end_point;
    double direct_distance = 0.0;
    double alternative_distance = 0.0;
    double distance_saved = 0.0;
    bool should_cross = false;
    CrossingType crossing_type = CrossingType::AVOID_CROSSING;
    double recommended_speed = 50.0;
    bool retraction_needed = true;
};

// Grid crossing optimization for reduced retractions
class CrossingOptimizer {
public:
    // Optimize crossings for grid/lattice structures
    static geometry::ToolPath optimize_crossings(const geometry::ToolPath& toolpath);
    
private:
    // Analyze if crossing through infill is beneficial
    static CrossingAnalysis analyze_crossing_opportunity(
        const geometry::ToolPathSegment& start_segment,
        const geometry::ToolPathSegment& end_segment,
        const geometry::ToolPath& context);
    
    // Create optimized crossing path
    static std::vector<geometry::ToolPathSegment> create_crossing_path(
        const geometry::Point3D& start,
        const geometry::Point3D& end,
        const CrossingAnalysis& analysis);
};

} // namespace mako::algorithms