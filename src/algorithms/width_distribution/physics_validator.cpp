#include "physics_validator.hpp"
#include "../../utils/logging.hpp"

namespace mako::algorithms {

bool PhysicsValidator::validate_width_constraints(double width, double nozzle_diameter) {
    double min_width = nozzle_diameter * MIN_WIDTH_FACTOR;
    double max_width = nozzle_diameter * MAX_WIDTH_FACTOR;
    
    bool valid = (width >= min_width && width <= max_width);
    
    if (!valid) {
        utils::Logger::instance().debug("Width constraint violation: " + 
                                       std::to_string(width) + "mm outside range [" + 
                                       std::to_string(min_width) + ", " + 
                                       std::to_string(max_width) + "]");
    }
    
    return valid;
}

} // namespace mako::algorithms