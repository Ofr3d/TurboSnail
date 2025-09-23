/**
 * @file collision_detection.cpp
 * @brief Implementation of broad-phase collision detection system
 */

#include "collision_detection.hpp"
#include "../../utils/logging.hpp"
#include <chrono>
#include <algorithm>
#include <future>
#include <unordered_set>

namespace turbo_snail {
namespace performance {

// MeshCollisionObject implementation
MeshCollisionObject::MeshCollisionObject(size_t id, const geometry::Mesh& mesh)
    : id_(id), mesh_(mesh), velocity_(0, 0, 0) {
    last_bbox_ = mesh.get_bounding_box();
    has_moved_flag_ = true;
}

geometry::BoundingBox MeshCollisionObject::get_bounding_box() const {
    return mesh_.get_bounding_box();
}

size_t MeshCollisionObject::get_id() const {
    return id_;
}

bool MeshCollisionObject::has_moved() const {
    return has_moved_flag_;
}

geometry::Point3D MeshCollisionObject::get_velocity() const {
    return velocity_;
}

bool MeshCollisionObject::collides_with(const CollisionObject& other) const {
    // Simple AABB test first
    auto my_bbox = get_bounding_box();
    auto other_bbox = other.get_bounding_box();

    if (my_bbox.max_point.x < other_bbox.min_point.x ||
        my_bbox.min_point.x > other_bbox.max_point.x ||
        my_bbox.max_point.y < other_bbox.min_point.y ||
        my_bbox.min_point.y > other_bbox.max_point.y ||
        my_bbox.max_point.z < other_bbox.min_point.z ||
        my_bbox.min_point.z > other_bbox.max_point.z) {
        return false;
    }

    // For mesh-mesh collision, this would require more sophisticated narrow-phase
    // For now, return true based on AABB overlap
    return true;
}

MeshCollisionObject::CollisionInfo MeshCollisionObject::get_collision_info(const CollisionObject& other) const {
    CollisionInfo info;
    info.is_valid = collides_with(other);

    if (info.is_valid) {
        // Simple collision info calculation
        auto my_center = get_bounding_box().center();
        auto other_center = other.get_bounding_box().center();
        info.contact_point = (my_center + other_center) * 0.5;
        info.contact_normal = (other_center - my_center).normalized();
        info.penetration_depth = 0.1; // Simplified
    }

    return info;
}

void MeshCollisionObject::update_mesh(const geometry::Mesh& new_mesh) {
    auto old_bbox = last_bbox_;
    mesh_ = new_mesh;
    auto new_bbox = mesh_.get_bounding_box();

    // Check if mesh has moved significantly
    auto center_diff = (new_bbox.center() - old_bbox.center()).length();
    has_moved_flag_ = center_diff > 1e-6;

    last_bbox_ = new_bbox;

    // Rebuild BVH if mesh changed
    if (has_moved_flag_) {
        bvh_accelerator_ = std::make_unique<BVHAccelerator>(mesh_);
    }
}

void MeshCollisionObject::set_velocity(const geometry::Point3D& velocity) {
    velocity_ = velocity;
}

const geometry::Mesh& MeshCollisionObject::get_mesh() const {
    return mesh_;
}

// CollisionDetectionSystem implementation
CollisionDetectionSystem::CollisionDetectionSystem(const CollisionDetectionParams& params)
    : params_(params) {

    SpatialHashParams hash_params;
    hash_params.cell_size = 2.0;
    hash_params.hash_table_size = params.spatial_grid_size;
    spatial_hash_ = std::make_unique<SpatialHashGrid>(geometry::Mesh(), hash_params); // Dummy mesh initially

    utils::Logger::instance().info("Collision detection system initialized");
}

void CollisionDetectionSystem::add_object(std::shared_ptr<CollisionObject> object) {
    if (!object) return;

    objects_[object->get_id()] = object;
    stats_.total_objects++;

    // Mark for full rebuild of acceleration structures
    if (params_.incremental_update) {
        update_acceleration_structures();
    }
}

void CollisionDetectionSystem::remove_object(size_t object_id) {
    auto it = objects_.find(object_id);
    if (it != objects_.end()) {
        objects_.erase(it);
        stats_.total_objects--;
    }
}

void CollisionDetectionSystem::update() {
    auto start_time = std::chrono::high_resolution_clock::now();

    // Clear previous collision pairs
    collision_pairs_.clear();

    // Update object movement flags
    stats_.active_objects = 0;
    for (auto& [id, object] : objects_) {
        if (object->has_moved()) {
            stats_.active_objects++;
        }
    }

    // Multi-phase collision detection
    if (params_.enable_multi_phase) {
        // Phase 1: Spatial hashing
        spatial_hashing_broad_phase();

        // Phase 2: Sweep and prune for moving objects
        if (params_.use_sweep_and_prune && stats_.active_objects > 0) {
            update_sweep_and_prune();
        }

        // Phase 3: BVH for remaining pairs
        if (collision_pairs_.size() < params_.max_pairs_per_frame) {
            bvh_broad_phase();
        }
    } else {
        // Simple spatial hashing
        spatial_hashing_broad_phase();
    }

    // Narrow-phase detection
    narrow_phase_detection();

    // Update statistics
    auto end_time = std::chrono::high_resolution_clock::now();
    stats_.update_time = std::chrono::duration<double>(end_time - start_time).count();

    if (stats_.total_objects > 0) {
        stats_.avg_collision_pairs_per_object = static_cast<double>(collision_pairs_.size()) / stats_.total_objects;
    }
}

void CollisionDetectionSystem::spatial_hashing_broad_phase() {
    auto phase_start = std::chrono::high_resolution_clock::now();

    std::unordered_set<size_t> processed_pairs;

    // Simple spatial hashing approach
    for (auto& [id_a, object_a] : objects_) {
        auto bbox_a = object_a->get_bounding_box();
        auto expanded_a = expand_bbox(bbox_a);

        for (auto& [id_b, object_b] : objects_) {
            if (id_a >= id_b) continue; // Avoid duplicates

            size_t pair_key = id_a * 1000000 + id_b;
            if (processed_pairs.count(pair_key)) continue;

            auto bbox_b = object_b->get_bounding_box();
            auto expanded_b = expand_bbox(bbox_b);

            // Check for AABB overlap
            if (!(expanded_a.max_point.x < expanded_b.min_point.x ||
                  expanded_a.min_point.x > expanded_b.max_point.x ||
                  expanded_a.max_point.y < expanded_b.min_point.y ||
                  expanded_a.min_point.y > expanded_b.max_point.y ||
                  expanded_a.max_point.z < expanded_b.min_point.z ||
                  expanded_a.min_point.z > expanded_b.max_point.z)) {

                CollisionPair pair;
                pair.object_a_index = id_a;
                pair.object_b_index = id_b;
                pair.overlap_box = calculate_overlap_box(bbox_a, bbox_b);
                pair.overlap_volume = calculate_overlap_volume(bbox_a, bbox_b);

                if (pair.overlap_volume >= params_.min_overlap_volume) {
                    collision_pairs_.push_back(pair);
                    processed_pairs.insert(pair_key);
                }
            }

            stats_.broad_phase_tests++;
        }
    }

    auto phase_end = std::chrono::high_resolution_clock::now();
    stats_.broad_phase_time += std::chrono::duration<double>(phase_end - phase_start).count();
}

void CollisionDetectionSystem::update_sweep_and_prune() {
    // Update sorted lists for sweep and prune
    sorted_x_.clear();
    sorted_y_.clear();
    sorted_z_.clear();

    for (auto& [id, object] : objects_) {
        if (object->has_moved()) {
            auto bbox = object->get_bounding_box();
            sorted_x_.emplace_back(bbox.min_point.x, id);
            sorted_x_.emplace_back(bbox.max_point.x, id);
            sorted_y_.emplace_back(bbox.min_point.y, id);
            sorted_y_.emplace_back(bbox.max_point.y, id);
            sorted_z_.emplace_back(bbox.min_point.z, id);
            sorted_z_.emplace_back(bbox.max_point.z, id);
        }
    }

    // Sort the lists
    std::sort(sorted_x_.begin(), sorted_x_.end());
    std::sort(sorted_y_.begin(), sorted_y_.end());
    std::sort(sorted_z_.begin(), sorted_z_.end());

    // Sweep and prune algorithm would go here
    // This is a simplified version
}

void CollisionDetectionSystem::bvh_broad_phase() {
    auto phase_start = std::chrono::high_resolution_clock::now();

    // Build global BVH if needed
    if (!global_bvh_ && !objects_.empty()) {
        // Create combined mesh for global BVH
        geometry::Mesh combined_mesh;
        for (auto& [id, object] : objects_) {
            const auto& mesh_obj = static_cast<const MeshCollisionObject&>(*object);
            const auto& mesh = mesh_obj.get_mesh();
            combined_mesh.triangles.insert(combined_mesh.triangles.end(),
                                         mesh.triangles.begin(), mesh.triangles.end());
        }

        if (!combined_mesh.triangles.empty()) {
            global_bvh_ = std::make_unique<BVHAccelerator>(combined_mesh);
        }
    }

    // Use BVH for additional broad-phase checks
    if (global_bvh_) {
        // Additional BVH-based broad-phase would go here
        // This is simplified for now
    }

    auto phase_end = std::chrono::high_resolution_clock::now();
    stats_.broad_phase_time += std::chrono::duration<double>(phase_end - phase_start).count();
}

void CollisionDetectionSystem::octree_broad_phase() {
    auto phase_start = std::chrono::high_resolution_clock::now();

    // Build octree if needed
    if (!octree_accelerator_ && !objects_.empty()) {
        OctreeParams octree_params;
        octree_params.min_cell_size = 1.0;
        octree_params.max_triangles_per_cell = 16;

        // Create combined mesh for octree
        geometry::Mesh combined_mesh;
        for (auto& [id, object] : objects_) {
            const auto& mesh_obj = static_cast<const MeshCollisionObject&>(*object);
            const auto& mesh = mesh_obj.get_mesh();
            combined_mesh.triangles.insert(combined_mesh.triangles.end(),
                                         mesh.triangles.begin(), mesh.triangles.end());
        }

        if (!combined_mesh.triangles.empty()) {
            octree_accelerator_ = std::make_unique<OctreeAccelerator>(combined_mesh, octree_params);
        }
    }

    // Use octree for spatial queries
    if (octree_accelerator_) {
        // Octree-based broad-phase would go here
        // This is simplified for now
    }

    auto phase_end = std::chrono::high_resolution_clock::now();
    stats_.broad_phase_time += std::chrono::duration<double>(phase_end - phase_start).count();
}

void CollisionDetectionSystem::narrow_phase_detection() {
    auto phase_start = std::chrono::high_resolution_clock::now();

    std::vector<CollisionPair> verified_pairs;

    for (auto& pair : collision_pairs_) {
        auto obj_a_it = objects_.find(pair.object_a_index);
        auto obj_b_it = objects_.find(pair.object_b_index);

        if (obj_a_it != objects_.end() && obj_b_it != objects_.end()) {
            if (check_collision_pair(pair.object_a_index, pair.object_b_index, pair)) {
                verified_pairs.push_back(pair);
            }
        }

        stats_.narrow_phase_tests++;
    }

    collision_pairs_ = std::move(verified_pairs);
    stats_.collision_pairs = collision_pairs_.size();

    auto phase_end = std::chrono::high_resolution_clock::now();
    stats_.narrow_phase_time += std::chrono::duration<double>(phase_end - phase_start).count();
}

bool CollisionDetectionSystem::check_collision_pair(size_t object_a_id, size_t object_b_id, CollisionPair& pair) {
    auto obj_a_it = objects_.find(object_a_id);
    auto obj_b_it = objects_.find(object_b_id);

    if (obj_a_it == objects_.end() || obj_b_it == objects_.end()) {
        return false;
    }

    auto& obj_a = obj_a_it->second;
    auto& obj_b = obj_b_it->second;

    // Perform narrow-phase collision detection
    bool is_colliding = obj_a->collides_with(*obj_b);

    if (is_colliding) {
        // Get detailed collision information
        auto collision_info = obj_a->get_collision_info(*obj_b);
        if (collision_info.is_valid) {
            pair.is_potential_collision = true;
            return true;
        }
    }

    return false;
}

geometry::BoundingBox CollisionDetectionSystem::expand_bbox(const geometry::BoundingBox& bbox) const {
    if (!bbox.is_valid) return bbox;

    geometry::BoundingBox expanded = bbox;
    auto expansion = geometry::Point3D(params_.expansion_threshold);
    expanded.min_point = expanded.min_point - expansion;
    expanded.max_point = expanded.max_point + expansion;

    return expanded;
}

geometry::BoundingBox CollisionDetectionSystem::calculate_overlap_box(
    const geometry::BoundingBox& box_a, const geometry::BoundingBox& box_b) const {

    geometry::BoundingBox overlap;
    overlap.is_valid = true;

    overlap.min_point.x = std::max(box_a.min_point.x, box_b.min_point.x);
    overlap.min_point.y = std::max(box_a.min_point.y, box_b.min_point.y);
    overlap.min_point.z = std::max(box_a.min_point.z, box_b.min_point.z);

    overlap.max_point.x = std::min(box_a.max_point.x, box_b.max_point.x);
    overlap.max_point.y = std::min(box_a.max_point.y, box_b.max_point.y);
    overlap.max_point.z = std::min(box_a.max_point.z, box_b.max_point.z);

    // Check if overlap is valid
    if (overlap.min_point.x > overlap.max_point.x ||
        overlap.min_point.y > overlap.max_point.y ||
        overlap.min_point.z > overlap.max_point.z) {
        overlap.is_valid = false;
    }

    return overlap;
}

double CollisionDetectionSystem::calculate_overlap_volume(
    const geometry::BoundingBox& box_a, const geometry::BoundingBox& box_b) const {

    auto overlap_box = calculate_overlap_box(box_a, box_b);
    if (!overlap_box.is_valid) return 0.0;

    auto size = overlap_box.size();
    return size.x * size.y * size.z;
}

void CollisionDetectionSystem::update_acceleration_structures() {
    // Rebuild spatial hash with current objects
    if (spatial_hash_) {
        // Create combined mesh for spatial hash
        geometry::Mesh combined_mesh;
        for (auto& [id, object] : objects_) {
            const auto& mesh_obj = static_cast<const MeshCollisionObject&>(*object);
            const auto& mesh = mesh_obj.get_mesh();
            combined_mesh.triangles.insert(combined_mesh.triangles.end(),
                                         mesh.triangles.begin(), mesh.triangles.end());
        }

        if (!combined_mesh.triangles.empty()) {
            SpatialHashParams hash_params;
            hash_params.cell_size = 2.0;
            hash_params.hash_table_size = params_.spatial_grid_size;
            spatial_hash_ = std::make_unique<SpatialHashGrid>(combined_mesh, hash_params);
        }
    }

    // Mark global BVH and octree for rebuild
    global_bvh_.reset();
    octree_accelerator_.reset();
}

const std::vector<CollisionPair>& CollisionDetectionSystem::get_collision_pairs() const {
    return collision_pairs_;
}

std::vector<CollisionPair> CollisionDetectionSystem::get_object_collisions(size_t object_id) const {
    std::vector<CollisionPair> object_pairs;

    for (const auto& pair : collision_pairs_) {
        if (pair.object_a_index == object_id || pair.object_b_index == object_id) {
            object_pairs.push_back(pair);
        }
    }

    return object_pairs;
}

bool CollisionDetectionSystem::are_objects_colliding(size_t object_a_id, size_t object_b_id) const {
    for (const auto& pair : collision_pairs_) {
        if ((pair.object_a_index == object_a_id && pair.object_b_index == object_b_id) ||
            (pair.object_a_index == object_b_id && pair.object_b_index == object_a_id)) {
            return pair.is_potential_collision;
        }
    }
    return false;
}

RayIntersection CollisionDetectionSystem::cast_ray(const geometry::Point3D& origin,
                                                const geometry::Point3D& direction,
                                                double max_distance) const {
    RayIntersection best_result;
    best_result.distance = max_distance;

    // Cast ray against all objects
    for (auto& [id, object] : objects_) {
        // Simple ray-AABB test first
        auto bbox = object->get_bounding_box();

        double t_min, t_max;
        if (ray_aabb_intersection(origin, direction, bbox, t_min, t_max)) {
            if (t_min < best_result.distance) {
                // For mesh objects, use BVH if available
                const auto* mesh_obj = dynamic_cast<const MeshCollisionObject*>(object.get());
                if (mesh_obj && mesh_obj->bvh_accelerator_) {
                    auto result = mesh_obj->bvh_accelerator_->cast_ray(origin, direction, max_distance);
                    if (result.hit && result.distance < best_result.distance) {
                        best_result = result;
                        best_result.triangle_index = id; // Store object ID instead of triangle index
                    }
                } else {
                    // Fallback to simple intersection
                    RayIntersection result;
                    result.hit = true;
                    result.distance = t_min;
                    result.point = origin + direction * t_min;
                    result.triangle_index = id;

                    if (result.distance < best_result.distance) {
                        best_result = result;
                    }
                }
            }
        }
    }

    return best_result;
}

std::vector<size_t> CollisionDetectionSystem::find_objects_containing_point(const geometry::Point3D& point) const {
    std::vector<size_t> containing_objects;

    for (auto& [id, object] : objects_) {
        auto bbox = object->get_bounding_box();

        // Check if point is inside bounding box
        if (point.x >= bbox.min_point.x && point.x <= bbox.max_point.x &&
            point.y >= bbox.min_point.y && point.y <= bbox.max_point.y &&
            point.z >= bbox.min_point.z && point.z <= bbox.max_point.z) {

            containing_objects.push_back(id);
        }
    }

    return containing_objects;
}

CollisionDetectionSystem::Stats CollisionDetectionSystem::get_statistics() const {
    Stats result = stats_;

    // Calculate memory usage
    size_t memory_bytes = sizeof(CollisionObject) * objects_.size() +
                         sizeof(CollisionPair) * collision_pairs_.size();
    if (spatial_hash_) memory_bytes += spatial_hash_->get_statistics().memory_usage_mb * 1024 * 1024;
    if (global_bvh_) memory_bytes += global_bvh_->get_statistics().memory_usage_mb * 1024 * 1024;
    if (octree_accelerator_) memory_bytes += octree_accelerator_->get_statistics().memory_usage_mb * 1024 * 1024;

    result.memory_usage_mb = memory_bytes / (1024.0 * 1024.0);

    return result;
}

void CollisionDetectionSystem::clear() {
    objects_.clear();
    collision_pairs_.clear();
    spatial_hash_.reset();
    global_bvh_.reset();
    octree_accelerator_.reset();
    sorted_x_.clear();
    sorted_y_.clear();
    sorted_z_.clear();

    stats_ = Stats();
}

// ContinuousCollisionDetection implementation
ContinuousCollisionDetection::CCDResult ContinuousCollisionDetection::check_continuous_collision(
    const CollisionObject& object_a,
    const CollisionObject& object_b,
    double time_step) {

    CCDResult result;
    result.object_a_id = object_a.get_id();
    result.object_b_id = object_b.get_id();

    // Get initial positions and velocities
    auto bbox_a = object_a.get_bounding_box();
    auto bbox_b = object_b.get_bounding_box();
    auto vel_a = object_a.get_velocity();
    auto vel_b = object_b.get_velocity();

    // Simple continuous collision detection using swept AABBs
    // This is a simplified implementation

    // Calculate relative velocity
    auto rel_vel = vel_b - vel_a;

    // Expand bounding boxes based on velocity and time step
    auto expansion = rel_vel * time_step * 0.5;
    auto expanded_a = bbox_a;
    auto expanded_b = bbox_b;

    expanded_a.min_point = expanded_a.min_point - expansion.Abs();
    expanded_a.max_point = expanded_a.max_point + expansion.Abs();
    expanded_b.min_point = expanded_b.min_point + expansion.Abs();
    expanded_b.max_point = expanded_b.max_point - expansion.Abs();

    // Check for overlap
    if (!(expanded_a.max_point.x < expanded_b.min_point.x ||
          expanded_a.min_point.x > expanded_b.max_point.x ||
          expanded_a.max_point.y < expanded_b.min_point.y ||
          expanded_a.min_point.y > expanded_b.max_point.y ||
          expanded_a.max_point.z < expanded_b.min_point.z ||
          expanded_a.min_point.z > expanded_b.max_point.z)) {

        result.collision_detected = true;
        result.time_of_impact = time_step * 0.5; // Simplified
        result.contact_point = (bbox_a.center() + bbox_b.center()) * 0.5;
        result.contact_normal = (bbox_b.center() - bbox_a.center()).normalized();
    }

    return result;
}

RayIntersection ContinuousCollisionDetection::cast_ray_against_moving_objects(
    const geometry::Point3D& ray_origin,
    const geometry::Point3D& ray_direction,
    const std::vector<std::shared_ptr<CollisionObject>>& objects,
    double max_distance) {

    RayIntersection best_result;
    best_result.distance = max_distance;

    for (const auto& object : objects) {
        auto bbox = object->get_bounding_box();
        auto velocity = object->get_velocity();

        // For moving objects, we could do more sophisticated ray casting
        // For now, use static AABB test
        double t_min, t_max;
        if (ray_aabb_intersection(ray_origin, ray_direction, bbox, t_min, t_max)) {
            if (t_min < best_result.distance && t_min > 1e-10) {
                best_result.hit = true;
                best_result.distance = t_min;
                best_result.point = ray_origin + ray_direction * t_min;
                best_result.triangle_index = object->get_id();
            }
        }
    }

    return best_result;
}

// CollisionResponse implementation
CollisionResponse::Impulse CollisionResponse::calculate_impulse(
    const CollisionObject::CollisionInfo& collision_info,
    double restitution,
    double friction) {

    Impulse impulse;
    impulse.contact_point = collision_info.contact_point;
    impulse.contact_normal = collision_info.contact_normal;

    // Simplified impulse calculation
    impulse.magnitude = collision_info.penetration_depth * (1.0 + restitution);
    impulse.linear_impulse = collision_info.contact_normal * impulse.magnitude;

    return impulse;
}

void CollisionResponse::resolve_penetration(
    std::shared_ptr<CollisionObject> object_a,
    std::shared_ptr<CollisionObject> object_b,
    const CollisionObject::CollisionInfo& collision_info,
    double correction_factor) {

    // Simple position correction
    auto correction = collision_info.contact_normal * collision_info.penetration_depth * correction_factor * 0.5;

    // In a real implementation, we would modify object positions
    // For now, this is a placeholder
}

void CollisionResponse::apply_response(
    std::shared_ptr<CollisionObject> object_a,
    std::shared_ptr<CollisionObject> object_b,
    const Impulse& impulse) {

    // In a real implementation, we would apply impulses to modify velocities
    // For now, this is a placeholder
}

// CollisionFilter implementation
void CollisionFilter::set_collision_layer(CollisionObject& object, CollisionLayer layer) {
    // Implementation would store layer in object
    // This is a placeholder
}

void CollisionFilter::set_collision_mask(CollisionObject& object, uint32_t mask) {
    // Implementation would store mask in object
    // This is a placeholder
}

bool CollisionFilter::should_collide(const CollisionObject& object_a,
                                   const CollisionObject& object_b) {
    // Simple implementation - always collide
    // In production, would use layer/mask system
    return true;
}

CollisionFilter::CollisionGroup CollisionFilter::create_collision_group(uint32_t group_id) {
    CollisionGroup group;
    group.group_id = group_id;
    return group;
}

void CollisionFilter::add_to_collision_group(CollisionGroup& group, size_t object_id) {
    group.object_ids.push_back(object_id);
}

void CollisionFilter::set_group_collisions(CollisionGroup& group, bool enabled) {
    group.group_collisions_enabled = enabled;
}

// Helper functions
bool CollisionDetectionSystem::ray_aabb_intersection(const geometry::Point3D& origin,
                                                    const geometry::Point3D& direction,
                                                    const geometry::BoundingBox& bbox,
                                                    double& t_min, double& t_max) const {
    if (!bbox.is_valid) return false;

    double t_min_x = (bbox.min_point.x - origin.x) / direction.x;
    double t_max_x = (bbox.max_point.x - origin.x) / direction.x;
    if (t_min_x > t_max_x) std::swap(t_min_x, t_max_x);

    double t_min_y = (bbox.min_point.y - origin.y) / direction.y;
    double t_max_y = (bbox.max_point.y - origin.y) / direction.y;
    if (t_min_y > t_max_y) std::swap(t_min_y, t_max_y);

    double t_min_z = (bbox.min_point.z - origin.z) / direction.z;
    double t_max_z = (bbox.max_point.z - origin.z) / direction.z;
    if (t_min_z > t_max_z) std::swap(t_min_z, t_max_z);

    t_min = std::max({t_min_x, t_min_y, t_min_z});
    t_max = std::min({t_max_x, t_max_y, t_max_z});

    return t_min <= t_max && t_max >= 0;
}

// ParallelCollisionDetection implementation
std::vector<CollisionPair> ParallelCollisionDetection::parallel_broad_phase(
    const std::vector<std::shared_ptr<CollisionObject>>& objects,
    const CollisionDetectionParams& params) {

    std::vector<CollisionPair> all_pairs;

    const size_t num_threads = std::thread::hardware_concurrency();
    std::vector<std::future<std::vector<CollisionPair>>> futures;
    std::vector<std::vector<size_t>> thread_assignments(num_threads);

    // Distribute objects among threads
    for (size_t i = 0; i < objects.size(); i++) {
        thread_assignments[i % num_threads].push_back(i);
    }

    auto process_objects = [&](size_t thread_idx, const std::vector<size_t>& object_indices) {
        std::vector<CollisionPair> thread_pairs;

        for (size_t i : object_indices) {
            for (size_t j = i + 1; j < objects.size(); j++) {
                auto bbox_a = objects[i]->get_bounding_box();
                auto bbox_b = objects[j]->get_bounding_box();

                if (!(bbox_a.max_point.x < bbox_b.min_point.x ||
                      bbox_a.min_point.x > bbox_b.max_point.x ||
                      bbox_a.max_point.y < bbox_b.min_point.y ||
                      bbox_a.min_point.y > bbox_b.max_point.y ||
                      bbox_a.max_point.z < bbox_b.min_point.z ||
                      bbox_a.min_point.z > bbox_b.max_point.z)) {

                    CollisionPair pair;
                    pair.object_a_index = objects[i]->get_id();
                    pair.object_b_index = objects[j]->get_id();
                    thread_pairs.push_back(pair);
                }
            }
        }

        return thread_pairs;
    };

    for (size_t t = 0; t < num_threads; t++) {
        futures.push_back(std::async(std::launch::async, process_objects, t, thread_assignments[t]));
    }

    // Collect results
    for (auto& future : futures) {
        auto thread_pairs = future.get();
        all_pairs.insert(all_pairs.end(), thread_pairs.begin(), thread_pairs.end());
    }

    return all_pairs;
}

std::vector<CollisionPair> ParallelCollisionDetection::parallel_narrow_phase(
    const std::vector<CollisionPair>& broad_phase_pairs,
    const std::unordered_map<size_t, std::shared_ptr<CollisionObject>>& objects) {

    std::vector<CollisionPair> verified_pairs;

    const size_t num_threads = std::thread::hardware_concurrency();
    std::vector<std::future<std::vector<CollisionPair>>> futures;
    size_t pairs_per_thread = broad_phase_pairs.size() / num_threads;

    auto verify_pairs = [&](size_t start, size_t end) {
        std::vector<CollisionPair> thread_verified;

        for (size_t i = start; i < end && i < broad_phase_pairs.size(); i++) {
            const auto& pair = broad_phase_pairs[i];

            auto obj_a_it = objects.find(pair.object_a_index);
            auto obj_b_it = objects.find(pair.object_b_index);

            if (obj_a_it != objects.end() && obj_b_it != objects.end()) {
                if (obj_a_it->second->collides_with(*obj_b_it->second)) {
                    thread_verified.push_back(pair);
                }
            }
        }

        return thread_verified;
    };

    for (size_t t = 0; t < num_threads; t++) {
        size_t start = t * pairs_per_thread;
        size_t end = (t == num_threads - 1) ? broad_phase_pairs.size() : start + pairs_per_thread;

        futures.push_back(std::async(std::launch::async, verify_pairs, start, end));
    }

    // Collect results
    for (auto& future : futures) {
        auto thread_verified = future.get();
        verified_pairs.insert(verified_pairs.end(), thread_verified.begin(), thread_verified.end());
    }

    return verified_pairs;
}

void ParallelCollisionDetection::parallel_build_acceleration_structures(
    CollisionDetectionSystem& system,
    const std::vector<std::shared_ptr<CollisionObject>>& objects) {

    // This would parallelize the building of various acceleration structures
    // For now, it's a placeholder implementation
    utils::Logger::instance().info("Parallel acceleration structure build (simplified)");
}

} // namespace performance
} // namespace turbo_snail