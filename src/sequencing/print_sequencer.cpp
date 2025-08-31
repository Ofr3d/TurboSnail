#include "print_sequencer.hpp"
#include <algorithm>
#include <cmath>
#include <numeric>
#include <queue>

namespace mako {
namespace sequencing {

PrintSequencer::PrintSequencer(const mako::parameters::SequencingParameters& params)
    : params_(params) {
    // Set default clearance values
    clearance_config_.radius = params.extruder_clearance_radius;
    clearance_config_.height = params.extruder_clearance_height;
}

void PrintSequencer::addObject(const PrintObject& object) {
    objects_.push_back(object);
}

void PrintSequencer::setExtruderClearance(const ExtruderClearance& clearance) {
    clearance_config_ = clearance;
}

PrintSequence PrintSequencer::optimizePrintSequence() {
    PrintSequence sequence;
    sequence.is_feasible = true;
    sequence.optimization_method = params_.print_sequence;
    
    if (params_.print_sequence == "one_at_a_time") {
        sequence = generateOneAtATimeSequence();
    } else if (params_.print_sequence == "by_region") {
        sequence = generateRegionBasedSequence();
    } else {
        sequence = generateAllAtOnceSequence();
    }
    
    // Validate the generated sequence
    if (!validateSequence(sequence.print_order)) {
        sequence.is_feasible = false;
        sequence.warnings.push_back("Generated sequence contains collisions");
    }
    
    sequence.total_print_time = calculateSequencePrintTime(sequence.print_order);
    
    return sequence;
}

CollisionInfo PrintSequencer::checkCollision(
    int current_object_id,
    int target_layer,
    const std::vector<int>& completed_objects
) const {
    CollisionInfo collision;
    collision.has_collision = false;
    collision.clearance_needed = 0.0;
    collision.collision_type = "none";
    
    if (current_object_id >= static_cast<int>(objects_.size())) {
        return collision;
    }
    
    const auto& current_object = objects_[current_object_id];
    
    // Check collision with completed objects
    for (int completed_id : completed_objects) {
        if (completed_id >= static_cast<int>(objects_.size())) continue;
        
        const auto& completed_object = objects_[completed_id];
        
        // Check if extruder clearance would collide with completed object
        double distance = calculateClearanceDistance(current_object, completed_object, target_layer);
        
        if (distance < clearance_config_.radius) {
            collision.has_collision = true;
            collision.colliding_objects.push_back(completed_id);
            collision.clearance_needed = std::max(collision.clearance_needed, 
                                                clearance_config_.radius - distance);
            collision.collision_type = "printed_part";
        }
    }
    
    return collision;
}

std::vector<int> PrintSequencer::calculateCollisionFreePrintOrder() {
    std::vector<int> sequence;
    std::vector<bool> completed(objects_.size(), false);
    
    // Sort objects by height (shortest first for one-at-a-time)
    std::vector<std::pair<double, int>> height_sorted;
    for (int i = 0; i < static_cast<int>(objects_.size()); ++i) {
        height_sorted.emplace_back(objects_[i].height, i);
    }
    
    if (params_.sort_objects_by_height) {
        std::sort(height_sorted.begin(), height_sorted.end());
    }
    
    // Build collision-free sequence
    for (const auto& [height, obj_id] : height_sorted) {
        std::vector<int> completed_objects;
        for (int i = 0; i < static_cast<int>(completed.size()); ++i) {
            if (completed[i]) {
                completed_objects.push_back(i);
            }
        }
        
        // Check if object can be printed without collisions
        CollisionInfo collision = checkCollision(obj_id, 0, completed_objects);
        
        if (!collision.has_collision) {
            sequence.push_back(obj_id);
            completed[obj_id] = true;
        }
    }
    
    return sequence;
}

PrintSequence PrintSequencer::generateOneAtATimeSequence() {
    PrintSequence sequence;
    sequence.optimization_method = "One at a Time";
    
    if (params_.optimize_print_order) {
        sequence.print_order = optimizeForSpeed();
    } else {
        sequence.print_order = calculateCollisionFreePrintOrder();
    }
    
    // Calculate total time and validate
    sequence.total_print_time = 0.0;
    for (int obj_id : sequence.print_order) {
        if (obj_id < static_cast<int>(objects_.size())) {
            sequence.total_print_time += objects_[obj_id].estimated_print_time;
        }
    }
    
    sequence.is_feasible = validateSequence(sequence.print_order);
    
    return sequence;
}

PrintSequence PrintSequencer::generateAllAtOnceSequence() {
    PrintSequence sequence;
    sequence.optimization_method = "All at Once";
    
    // All objects print simultaneously layer by layer
    for (int i = 0; i < static_cast<int>(objects_.size()); ++i) {
        sequence.print_order.push_back(i);
    }
    
    // Calculate total time (maximum of all object times since they print together)
    double max_time = 0.0;
    for (const auto& obj : objects_) {
        max_time = std::max(max_time, obj.estimated_print_time);
    }
    sequence.total_print_time = max_time;
    
    // Check for multi-material changes
    std::unordered_map<int, int> material_changes;
    for (int layer = 0; layer < 1000; ++layer) { // Arbitrary max layer check
        std::set<std::string> layer_materials;
        for (const auto& obj : objects_) {
            if (layer < static_cast<int>(obj.layers.size())) {
                layer_materials.insert(obj.material_type);
            }
        }
        if (layer_materials.size() > 1) {
            material_changes[layer] = static_cast<int>(layer_materials.size()) - 1;
        }
    }
    
    sequence.material_changes = material_changes;
    sequence.is_feasible = true;
    
    return sequence;
}

PrintSequence PrintSequencer::generateRegionBasedSequence() {
    PrintSequence sequence;
    sequence.optimization_method = "Region Based";
    
    // Group objects by regions
    auto groups = groupObjectsForEfficiency();
    
    // Sequence groups, then objects within groups
    for (const auto& group : groups) {
        for (int obj_id : group.object_ids) {
            sequence.print_order.push_back(obj_id);
        }
    }
    
    sequence.total_print_time = calculateSequencePrintTime(sequence.print_order);
    sequence.is_feasible = validateSequence(sequence.print_order);
    
    return sequence;
}

std::vector<int> PrintSequencer::optimizeForSpeed() {
    // Use greedy nearest-neighbor approach
    std::vector<int> sequence;
    std::vector<bool> visited(objects_.size(), false);
    
    if (objects_.empty()) return sequence;
    
    // Start with object closest to origin
    int current = 0;
    double min_dist = std::numeric_limits<double>::max();
    
    for (int i = 0; i < static_cast<int>(objects_.size()); ++i) {
        auto center = calculateObjectCenter(objects_[i]);
        double dist = std::sqrt(center.x * center.x + center.y * center.y);
        if (dist < min_dist) {
            min_dist = dist;
            current = i;
        }
    }
    
    sequence.push_back(current);
    visited[current] = true;
    
    // Greedy nearest-neighbor selection
    while (sequence.size() < objects_.size()) {
        int next = -1;
        double min_travel = std::numeric_limits<double>::max();
        
        for (int i = 0; i < static_cast<int>(objects_.size()); ++i) {
            if (visited[i]) continue;
            
            double travel_dist = calculateTravelDistance(objects_[current], objects_[i]);
            if (travel_dist < min_travel) {
                min_travel = travel_dist;
                next = i;
            }
        }
        
        if (next != -1) {
            sequence.push_back(next);
            visited[next] = true;
            current = next;
        } else {
            break;
        }
    }
    
    return sequence;
}

bool PrintSequencer::validateSequence(const std::vector<int>& sequence) const {
    if (sequence.size() != objects_.size()) {
        return false;
    }
    
    // Check for collisions in one-at-a-time mode
    if (params_.print_sequence == "one_at_a_time") {
        std::vector<int> completed;
        
        for (int obj_id : sequence) {
            CollisionInfo collision = checkCollision(obj_id, 0, completed);
            if (collision.has_collision) {
                return false;
            }
            completed.push_back(obj_id);
        }
    }
    
    return true;
}

double PrintSequencer::calculateSequencePrintTime(const std::vector<int>& sequence) const {
    if (params_.print_sequence == "all_at_once") {
        // Objects print simultaneously, so use maximum time
        double max_time = 0.0;
        for (int obj_id : sequence) {
            if (obj_id < static_cast<int>(objects_.size())) {
                max_time = std::max(max_time, objects_[obj_id].estimated_print_time);
            }
        }
        return max_time;
    } else {
        // Objects print sequentially, so sum the times
        double total_time = 0.0;
        for (int obj_id : sequence) {
            if (obj_id < static_cast<int>(objects_.size())) {
                total_time += objects_[obj_id].estimated_print_time;
            }
        }
        return total_time;
    }
}

std::vector<PrintSequencer::ObjectGroup> PrintSequencer::groupObjectsForEfficiency() {
    std::vector<ObjectGroup> groups;
    std::vector<bool> assigned(objects_.size(), false);
    
    for (int i = 0; i < static_cast<int>(objects_.size()); ++i) {
        if (assigned[i]) continue;
        
        ObjectGroup group;
        group.object_ids.push_back(i);
        group.material_type = objects_[i].material_type;
        group.group_center = calculateObjectCenter(objects_[i]);
        group.group_print_time = objects_[i].estimated_print_time;
        
        assigned[i] = true;
        
        // Find nearby objects with same material
        for (int j = i + 1; j < static_cast<int>(objects_.size()); ++j) {
            if (assigned[j] || objects_[j].material_type != group.material_type) continue;
            
            double distance = calculateTravelDistance(objects_[i], objects_[j]);
            if (distance < params_.sequential_print_clearance * 3) { // Group nearby objects
                group.object_ids.push_back(j);
                group.group_print_time += objects_[j].estimated_print_time;
                assigned[j] = true;
            }
        }
        
        groups.push_back(group);
    }
    
    return groups;
}

// Helper method implementations
double PrintSequencer::calculateClearanceDistance(
    const PrintObject& obj1,
    const PrintObject& obj2,
    int layer
) const {
    auto center1 = calculateObjectCenter(obj1);
    auto center2 = calculateObjectCenter(obj2);
    
    double dx = center2.x - center1.x;
    double dy = center2.y - center1.y;
    
    return std::sqrt(dx * dx + dy * dy);
}

mako::geometry::Point PrintSequencer::calculateObjectCenter(const PrintObject& object) const {
    return {
        (object.min_bounds.x + object.max_bounds.x) / 2.0,
        (object.min_bounds.y + object.max_bounds.y) / 2.0
    };
}

double PrintSequencer::calculateTravelDistance(
    const PrintObject& from,
    const PrintObject& to
) const {
    auto center_from = calculateObjectCenter(from);
    auto center_to = calculateObjectCenter(to);
    
    double dx = center_to.x - center_from.x;
    double dy = center_to.y - center_from.y;
    
    return std::sqrt(dx * dx + dy * dy);
}

bool PrintSequencer::objectsOverlap(const PrintObject& obj1, const PrintObject& obj2) const {
    // Check bounding box overlap
    return !(obj1.max_bounds.x < obj2.min_bounds.x ||
             obj2.max_bounds.x < obj1.min_bounds.x ||
             obj1.max_bounds.y < obj2.min_bounds.y ||
             obj2.max_bounds.y < obj1.min_bounds.y);
}

// BedLayoutOptimizer implementation
BedLayoutOptimizer::BedLayoutOptimizer(double bed_width, double bed_height, double margin)
    : bed_width_(bed_width), bed_height_(bed_height), safety_margin_(margin) {
}

BedLayoutOptimizer::LayoutResult BedLayoutOptimizer::optimizeLayout(
    const std::vector<PrintObject>& objects
) {
    LayoutResult result;
    result.all_objects_fit = false;
    result.bed_utilization = 0.0;
    
    // Try bottom-left fill algorithm first
    auto positions = bottomLeftFillLayout(objects, 5.0);
    
    if (checkBedFit(objects, positions)) {
        result.object_positions = positions;
        result.all_objects_fit = true;
        result.bed_utilization = calculatePackingEfficiency(objects, positions);
    } else {
        // Try circular packing if bottom-left fails
        positions = circularPackingLayout(objects, 3.0);
        if (checkBedFit(objects, positions)) {
            result.object_positions = positions;
            result.all_objects_fit = true;
            result.bed_utilization = calculatePackingEfficiency(objects, positions);
        } else {
            // Some objects don't fit
            for (int i = 0; i < static_cast<int>(objects.size()); ++i) {
                if (i < static_cast<int>(positions.size())) {
                    if (!isPositionValid(objects[i], positions[i])) {
                        result.objects_that_dont_fit.push_back(i);
                    }
                }
            }
        }
    }
    
    return result;
}

std::vector<mako::geometry::Point> BedLayoutOptimizer::bottomLeftFillLayout(
    const std::vector<PrintObject>& objects,
    double spacing
) {
    std::vector<mako::geometry::Point> positions;
    std::vector<std::pair<double, int>> sorted_objects;
    
    // Sort by area (largest first)
    for (int i = 0; i < static_cast<int>(objects.size()); ++i) {
        double area = (objects[i].max_bounds.x - objects[i].min_bounds.x) *
                      (objects[i].max_bounds.y - objects[i].min_bounds.y);
        sorted_objects.emplace_back(area, i);
    }
    std::sort(sorted_objects.rbegin(), sorted_objects.rend());
    
    // Place objects using bottom-left fill
    positions.resize(objects.size());
    
    for (const auto& [area, obj_idx] : sorted_objects) {
        const auto& obj = objects[obj_idx];
        double obj_width = obj.max_bounds.x - obj.min_bounds.x;
        double obj_height = obj.max_bounds.y - obj.min_bounds.y;
        
        bool placed = false;
        
        // Try positions from bottom-left
        for (double y = safety_margin_; y <= bed_height_ - obj_height - safety_margin_; y += 1.0) {
            for (double x = safety_margin_; x <= bed_width_ - obj_width - safety_margin_; x += 1.0) {
                mako::geometry::Point test_pos = {x, y};
                
                if (isPositionValid(obj, test_pos)) {
                    // Check collision with already placed objects
                    bool collision = false;
                    for (int i = 0; i < obj_idx && i < static_cast<int>(positions.size()); ++i) {
                        // Simplified collision check
                        double dx = std::abs(positions[i].x - test_pos.x);
                        double dy = std::abs(positions[i].y - test_pos.y);
                        
                        if (dx < obj_width + spacing && dy < obj_height + spacing) {
                            collision = true;
                            break;
                        }
                    }
                    
                    if (!collision) {
                        positions[obj_idx] = test_pos;
                        placed = true;
                        break;
                    }
                }
            }
            if (placed) break;
        }
        
        if (!placed) {
            // Place at origin if no valid position found
            positions[obj_idx] = {safety_margin_, safety_margin_};
        }
    }
    
    return positions;
}

bool BedLayoutOptimizer::isPositionValid(
    const PrintObject& object,
    const mako::geometry::Point& position
) const {
    double obj_width = object.max_bounds.x - object.min_bounds.x;
    double obj_height = object.max_bounds.y - object.min_bounds.y;
    
    return (position.x >= safety_margin_ &&
            position.y >= safety_margin_ &&
            position.x + obj_width <= bed_width_ - safety_margin_ &&
            position.y + obj_height <= bed_height_ - safety_margin_);
}

std::vector<mako::geometry::Point> BedLayoutOptimizer::circularPackingLayout(
    const std::vector<PrintObject>& objects,
    double spacing
) {
    std::vector<mako::geometry::Point> positions(objects.size());
    
    if (objects.empty()) return positions;
    
    // Place first object at center
    positions[0] = {bed_width_ / 2.0, bed_height_ / 2.0};
    
    // Place remaining objects in spiral pattern
    double angle = 0.0;
    double radius = 10.0;
    
    for (int i = 1; i < static_cast<int>(objects.size()); ++i) {
        bool placed = false;
        
        while (radius < std::min(bed_width_, bed_height_) / 2.0) {
            double x = bed_width_ / 2.0 + radius * std::cos(angle);
            double y = bed_height_ / 2.0 + radius * std::sin(angle);
            
            mako::geometry::Point test_pos = {x, y};
            
            if (isPositionValid(objects[i], test_pos)) {
                positions[i] = test_pos;
                placed = true;
                break;
            }
            
            angle += 0.5; // Increment angle
            if (angle > 2.0 * M_PI) {
                angle = 0.0;
                radius += spacing;
            }
        }
        
        if (!placed) {
            positions[i] = {safety_margin_, safety_margin_};
        }
    }
    
    return positions;
}

} // namespace sequencing
} // namespace mako