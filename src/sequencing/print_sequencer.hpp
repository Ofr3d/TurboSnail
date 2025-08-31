#pragma once

#include <vector>
#include <memory>
#include <unordered_map>
#include "../geometry/polygon.hpp"
#include "../parameters/print_parameters.hpp"

namespace mako {
namespace sequencing {

/**
 * @brief Print object information for sequencing
 */
struct PrintObject {
    int object_id;
    std::string object_name;
    std::vector<std::vector<mako::geometry::Polygon>> layers; // Layer -> contours
    
    // Bounding information
    mako::geometry::Point min_bounds;
    mako::geometry::Point max_bounds;
    double height;                      // mm - Object height
    double volume;                      // mm³ - Object volume
    
    // Print requirements
    std::string material_type;          // Required material
    int extruder_index;                 // Required extruder
    double estimated_print_time;        // minutes
    
    // Sequencing data
    int print_order = 0;                // Assigned print order
    bool is_printable = true;           // Can be printed with current setup
    std::vector<int> blocks;            // Objects this blocks from printing
    std::vector<int> blocked_by;        // Objects that block this from printing
};

/**
 * @brief Collision detection result
 */
struct CollisionInfo {
    bool has_collision;
    std::vector<int> colliding_objects; // IDs of colliding objects
    double clearance_needed;            // mm - Additional clearance needed
    std::string collision_type;         // "extruder", "printed_part", "bed_edge"
    mako::geometry::Point collision_point;
};

/**
 * @brief Print sequence optimization result
 */
struct PrintSequence {
    std::vector<int> print_order;       // Object IDs in print order
    double total_print_time;            // minutes
    bool is_feasible;                   // Whether sequence is printable
    std::string optimization_method;    // Method used for optimization
    std::vector<std::string> warnings; // Potential issues
    
    // Multi-material considerations
    std::unordered_map<int, int> material_changes; // Layer -> material change count
    double total_purge_volume;          // mm³ - Total material used for purging
};

/**
 * @brief Extruder clearance configuration
 */
struct ExtruderClearance {
    double radius = 20.0;               // mm - Clearance radius around extruder
    double height = 20.0;               // mm - Clearance height above current layer
    double front_offset = 10.0;         // mm - Clearance in front of nozzle
    double rear_offset = 15.0;          // mm - Clearance behind nozzle
    
    // Tool-specific clearances for multi-tool systems
    std::unordered_map<int, double> tool_radius;
    std::unordered_map<int, double> tool_height;
};

/**
 * @brief Advanced print sequencing and optimization system
 */
class PrintSequencer {
private:
    mako::parameters::SequencingParameters params_;
    ExtruderClearance clearance_config_;
    
    std::vector<PrintObject> objects_;
    std::unordered_map<int, std::vector<CollisionInfo>> collision_cache_;
    
public:
    explicit PrintSequencer(const mako::parameters::SequencingParameters& params);
    
    /**
     * @brief Add object to print sequence planning
     */
    void addObject(const PrintObject& object);
    
    /**
     * @brief Set extruder clearance configuration
     */
    void setExtruderClearance(const ExtruderClearance& clearance);
    
    /**
     * @brief Generate optimal print sequence
     */
    PrintSequence optimizePrintSequence();
    
    /**
     * @brief Check for collisions between extruder and objects
     */
    CollisionInfo checkCollision(
        int current_object_id,
        int target_layer,
        const std::vector<int>& completed_objects
    ) const;
    
    /**
     * @brief Calculate collision-free print order
     */
    std::vector<int> calculateCollisionFreePrintOrder();
    
    /**
     * @brief Optimize for print time reduction
     */
    std::vector<int> optimizeForSpeed();
    
    /**
     * @brief Optimize for material usage (multi-material prints)
     */
    std::vector<int> optimizeForMaterialUsage();
    
    /**
     * @brief One-at-a-time sequencing with collision avoidance
     */
    PrintSequence generateOneAtATimeSequence();
    
    /**
     * @brief All-at-once sequencing (traditional layer-by-layer)
     */
    PrintSequence generateAllAtOnceSequence();
    
    /**
     * @brief Region-based sequencing (complete regions before moving on)
     */
    PrintSequence generateRegionBasedSequence();
    
    /**
     * @brief Validate print sequence feasibility
     */
    bool validateSequence(const std::vector<int>& sequence) const;
    
    /**
     * @brief Calculate estimated print time for sequence
     */
    double calculateSequencePrintTime(const std::vector<int>& sequence) const;
    
    /**
     * @brief Generate collision avoidance moves
     */
    struct AvoidanceMove {
        mako::geometry::Point position;
        double z_height;
        double speed;
        bool retract_before;
    };
    
    std::vector<AvoidanceMove> generateAvoidancePath(
        const mako::geometry::Point& start,
        const mako::geometry::Point& end,
        const std::vector<int>& obstacles
    ) const;
    
    /**
     * @brief Smart object grouping for efficient printing
     */
    struct ObjectGroup {
        std::vector<int> object_ids;
        std::string material_type;
        double group_print_time;
        mako::geometry::Point group_center;
    };
    
    std::vector<ObjectGroup> groupObjectsForEfficiency();
    
private:
    // Collision detection helpers
    bool isPointInCollisionZone(
        const mako::geometry::Point& point,
        const PrintObject& obstacle,
        int layer,
        double clearance_radius
    ) const;
    
    double calculateClearanceDistance(
        const PrintObject& obj1,
        const PrintObject& obj2,
        int layer
    ) const;
    
    std::vector<mako::geometry::Point> generateCollisionBoundary(
        const PrintObject& object,
        int layer,
        double clearance_margin
    ) const;
    
    // Optimization algorithms
    std::vector<int> greedySequenceOptimization();
    std::vector<int> travelingSalesmanOptimization();
    std::vector<int> heightBasedSequencing();
    
    // Multi-material optimization
    double calculateMaterialChangesCost(const std::vector<int>& sequence) const;
    int countMaterialChanges(const std::vector<int>& sequence) const;
    
    // Utility methods
    bool objectsOverlap(const PrintObject& obj1, const PrintObject& obj2) const;
    double calculateTravelDistance(
        const PrintObject& from,
        const PrintObject& to
    ) const;
    
    mako::geometry::Point calculateObjectCenter(const PrintObject& object) const;
    
    // Validation helpers
    std::vector<std::string> detectSequenceIssues(const std::vector<int>& sequence) const;
    bool canReachObject(int object_id, const std::vector<int>& completed_objects) const;
};

/**
 * @brief Print bed layout optimizer
 */
class BedLayoutOptimizer {
private:
    double bed_width_;
    double bed_height_;
    double safety_margin_ = 10.0; // mm
    
public:
    BedLayoutOptimizer(double bed_width, double bed_height, double margin = 10.0);
    
    /**
     * @brief Optimize object placement on print bed
     */
    struct LayoutResult {
        std::vector<mako::geometry::Point> object_positions;
        double bed_utilization;         // % of bed used
        bool all_objects_fit;
        std::vector<int> objects_that_dont_fit;
    };
    
    LayoutResult optimizeLayout(const std::vector<PrintObject>& objects);
    
    /**
     * @brief Auto-arrange objects for optimal printing
     */
    std::vector<mako::geometry::Point> autoArrangeObjects(
        const std::vector<PrintObject>& objects,
        double spacing = 5.0 // mm between objects
    );
    
    /**
     * @brief Check if objects fit on bed with given positions
     */
    bool checkBedFit(
        const std::vector<PrintObject>& objects,
        const std::vector<mako::geometry::Point>& positions
    ) const;
    
private:
    // Layout algorithms
    std::vector<mako::geometry::Point> bottomLeftFillLayout(
        const std::vector<PrintObject>& objects,
        double spacing
    );
    
    std::vector<mako::geometry::Point> circularPackingLayout(
        const std::vector<PrintObject>& objects,
        double spacing
    );
    
    // Utility methods
    bool isPositionValid(
        const PrintObject& object,
        const mako::geometry::Point& position
    ) const;
    
    double calculatePackingEfficiency(
        const std::vector<PrintObject>& objects,
        const std::vector<mako::geometry::Point>& positions
    ) const;
};

} // namespace sequencing
} // namespace mako