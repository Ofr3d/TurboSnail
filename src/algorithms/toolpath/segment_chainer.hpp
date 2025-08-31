#pragma once

#include "../../core/geometry/geometry_types.hpp"

namespace mako::algorithms {

// Segment chaining for continuous paths
class SegmentChainer {
public:
    // Chain segments into continuous paths
    static geometry::ToolPath chain_segments(const geometry::ToolPath& segments);
    
    // TODO: Implement segment chaining logic
    
private:
    // TODO: Add chaining algorithms
};

} // namespace mako::algorithms