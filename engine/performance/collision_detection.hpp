/**
 * @file collision_detection.hpp
 * @brief Broad-phase collision detection system for geometric operations
 */

#pragma once

#include "../geometry/geometry_types.hpp"
#include "spatial_accelerator.hpp"
#include "bvh_accelerator.hpp"
#include "octree_accelerator.hpp"
#include "kdtree_accelerator.hpp"
#include "spatial_hash_grid.hpp"
#include <vector>
#include <memory>
#include <unordered_map>
#include <functional>

namespace turbo_snail {
namespace performance {

/**
 * @brief Collision pair for broad-phase detection
 */
struct CollisionPair {
    size_t object_a_index = SIZE_MAX;
    size_t object_b_index = SIZE_MAX;
    geometry::BoundingBox overlap_box;
    double overlap_volume = 0.0;
    bool is_potential_collision = true;
};

/**
 * @brief Broad-phase collision detection parameters
 */
struct CollisionDetectionParams {
    double expansion_threshold = 0.1;    // AABB expansion for robust detection
    bool use_sweep_and_prune = true;     // Enable sweep and prune optimization
    bool use_spatial_hashing = true;     // Use spatial hashing for broad phase
    size_t spatial_grid_size = 1024;     // Spatial hash grid size
    double min_overlap_volume = 1e-6;    // Minimum overlap volume to consider
    bool incremental_update = true;      // Enable incremental updates
    size_t max_pairs_per_frame = 10000;  // Maximum collision pairs per frame
    bool enable_multi_phase = true;      // Multi-phase collision detection
};

/**
 * @brief Collision object interface
 */
class CollisionObject {
public:
    virtual ~CollisionObject() = default;

    /**
     * @brief Get object bounding box
     */
    virtual geometry::BoundingBox get_bounding_box() const = 0;

    /**
     * @brief Get object unique identifier
     */
    virtual size_t get_id() const = 0;

    /**
     * @brief Check if object has moved since last frame
     */
    virtual bool has_moved() const = 0;

    /**
     * @brief Get object velocity (for sweep detection)
     */
    virtual geometry::Point3D get_velocity() const = 0;

    /**
     * @brief Narrow-phase collision detection with another object
     */
    virtual bool collides_with(const CollisionObject& other) const = 0;

    /**
     * @brief Get detailed collision information
     */
    virtual struct CollisionInfo {
        geometry::Point3D contact_point;
        geometry::Point3D contact_normal;
        double penetration_depth = 0.0;
        bool is_valid = false;
    } get_collision_info(const CollisionObject& other) const = 0;
};

/**
 * @brief Mesh collision object implementation
 */
class MeshCollisionObject : public CollisionObject {
public:
    MeshCollisionObject(size_t id, const geometry::Mesh& mesh);

    geometry::BoundingBox get_bounding_box() const override;
    size_t get_id() const override;
    bool has_moved() const override;
    geometry::Point3D get_velocity() const override;
    bool collides_with(const CollisionObject& other) const override;
    CollisionInfo get_collision_info(const CollisionObject& other) const override;

    /**
     * @brief Update mesh (for dynamic objects)
     */
    void update_mesh(const geometry::Mesh& new_mesh);

    /**
     * @brief Set object velocity
     */
    void set_velocity(const geometry::Point3D& velocity);

    /**
     * @brief Get underlying mesh
     */
    const geometry::Mesh& get_mesh() const;

private:
    size_t id_;
    geometry::Mesh mesh_;
    geometry::Point3D velocity_;
    geometry::BoundingBox last_bbox_;
    bool has_moved_flag_ = false;
    mutable std::unique_ptr<BVHAccelerator> bvh_accelerator_;
};

/**
 * @brief Broad-phase collision detection system
 */
class CollisionDetectionSystem {
public:
    /**
     * @brief Constructor
     * @param params Collision detection parameters
     */
    explicit CollisionDetectionSystem(const CollisionDetectionParams& params = CollisionDetectionParams{});

    /**
     * @brief Add collision object to system
     */
    void add_object(std::shared_ptr<CollisionObject> object);

    /**
     * @brief Remove collision object from system
     */
    void remove_object(size_t object_id);

    /**
     * @brief Update collision detection for one frame
     */
    void update();

    /**
     * @brief Get all potential collision pairs
     */
    const std::vector<CollisionPair>& get_collision_pairs() const;

    /**
     * @brief Get collision pairs for specific object
     */
    std::vector<CollisionPair> get_object_collisions(size_t object_id) const;

    /**
     * @brief Check if two objects are potentially colliding
     */
    bool are_objects_colliding(size_t object_a_id, size_t object_b_id) const;

    /**
     * @brief Ray casting against all collision objects
     */
    RayIntersection cast_ray(const geometry::Point3D& origin,
                           const geometry::Point3D& direction,
                           double max_distance = std::numeric_limits<double>::max()) const;

    /**
     * @brief Point-in-object testing
     */
    std::vector<size_t> find_objects_containing_point(const geometry::Point3D& point) const;

    /**
     * @brief Get system statistics
     */
    struct Stats {
        size_t total_objects = 0;
        size_t active_objects = 0;
        size_t collision_pairs = 0;
        double broad_phase_time = 0.0;
        double narrow_phase_time = 0.0;
        double update_time = 0.0;
        size_t broad_phase_tests = 0;
        size_t narrow_phase_tests = 0;
        double avg_collision_pairs_per_object = 0.0;
        double memory_usage_mb = 0.0;
    };

    Stats get_statistics() const;

    /**
     * @brief Clear all objects
     */
    void clear();

private:
    CollisionDetectionParams params_;
    std::unordered_map<size_t, std::shared_ptr<CollisionObject>> objects_;
    std::vector<CollisionPair> collision_pairs_;
    mutable Stats stats_;

    // Broad-phase acceleration structures
    std::unique_ptr<SpatialHashGrid> spatial_hash_;
    std::unique_ptr<BVHAccelerator> global_bvh_;
    std::unique_ptr<OctreeAccelerator> octree_accelerator_;

    // Sweep and prune data structures
    std::vector<std::pair<double, size_t>> sorted_x_;
    std::vector<std::pair<double, size_t>> sorted_y_;
    std::vector<std::pair<double, size_t>> sorted_z_;

    /**
     * @brief Update sweep and prune lists
     */
    void update_sweep_and_prune();

    /**
     * @brief Perform spatial hashing broad phase
     */
    void spatial_hashing_broad_phase();

    /**
     * @brief Perform BVH broad phase
     */
    void bvh_broad_phase();

    /**
     * @brief Perform octree broad phase
     */
    void octree_broad_phase();

    /**
     * @brief Narrow-phase collision detection
     */
    void narrow_phase_detection();

    /**
     * @brief Update global acceleration structures
     */
    void update_acceleration_structures();

    /**
     * @brief Check and resolve collision pair
     */
    bool check_collision_pair(size_t object_a_id, size_t object_b_id, CollisionPair& pair);

    /**
     * @brief Calculate overlap volume between AABBs
     */
    double calculate_overlap_volume(const geometry::BoundingBox& box_a,
                                  const geometry::BoundingBox& box_b) const;

    /**
     * @brief Expand bounding box for robust detection
     */
    geometry::BoundingBox expand_bbox(const geometry::BoundingBox& bbox) const;
};

/**
 * @brief Continuous collision detection (CCD) for fast-moving objects
 */
class ContinuousCollisionDetection {
public:
    /**
     * @brief Check for collision between moving objects
     */
    struct CCDResult {
        bool collision_detected = false;
        double time_of_impact = 0.0;
        geometry::Point3D contact_point;
        geometry::Point3D contact_normal;
        size_t object_a_id = SIZE_MAX;
        size_t object_b_id = SIZE_MAX;
    };

    /**
     * @brief Perform continuous collision detection
     */
    static CCDResult check_continuous_collision(
        const CollisionObject& object_a,
        const CollisionObject& object_b,
        double time_step
    );

    /**
     * @brief Ray-cast against moving objects
     */
    static RayIntersection cast_ray_against_moving_objects(
        const geometry::Point3D& ray_origin,
        const geometry::Point3D& ray_direction,
        const std::vector<std::shared_ptr<CollisionObject>>& objects,
        double max_distance = std::numeric_limits<double>::max()
    );
};

/**
 * @brief Collision response and resolution system
 */
class CollisionResponse {
public:
    /**
     * @brief Collision response impulse
     */
    struct Impulse {
        geometry::Point3D linear_impulse;
        geometry::Point3D angular_impulse;
        double magnitude = 0.0;
        geometry::Point3D contact_point;
    };

    /**
     * @brief Calculate collision response impulse
     */
    static Impulse calculate_impulse(
        const CollisionObject::CollisionInfo& collision_info,
        double restitution = 0.8,
        double friction = 0.3
    );

    /**
     * @brief Resolve collision penetration
     */
    static void resolve_penetration(
        std::shared_ptr<CollisionObject> object_a,
        std::shared_ptr<CollisionObject> object_b,
        const CollisionObject::CollisionInfo& collision_info,
        double correction_factor = 0.8
    );

    /**
     * @brief Apply collision response to objects
     */
    static void apply_response(
        std::shared_ptr<CollisionObject> object_a,
        std::shared_ptr<CollisionObject> object_b,
        const Impulse& impulse
    );
};

/**
 * @brief Multi-threaded collision detection
 */
class ParallelCollisionDetection {
public:
    /**
     * @brief Parallel broad-phase collision detection
     */
    static std::vector<CollisionPair> parallel_broad_phase(
        const std::vector<std::shared_ptr<CollisionObject>>& objects,
        const CollisionDetectionParams& params = CollisionDetectionParams{}
    );

    /**
     * @brief Parallel narrow-phase collision detection
     */
    static std::vector<CollisionPair> parallel_narrow_phase(
        const std::vector<CollisionPair>& broad_phase_pairs,
        const std::unordered_map<size_t, std::shared_ptr<CollisionObject>>& objects
    );

    /**
     * @brief Build acceleration structures in parallel
     */
    static void parallel_build_acceleration_structures(
        CollisionDetectionSystem& system,
        const std::vector<std::shared_ptr<CollisionObject>>& objects
    );
};

/**
 * @brief Collision filtering and layering system
 */
class CollisionFilter {
public:
    /**
     * @brief Collision layer/mask system
     */
    enum class CollisionLayer : uint32_t {
        DEFAULT = 1 << 0,
        STATIC = 1 << 1,
        DYNAMIC = 1 << 2,
        KINEMATIC = 1 << 3,
        TRIGGER = 1 << 4,
        PLAYER = 1 << 5,
        ENEMY = 1 << 6,
        PROJECTILE = 1 << 7,
        ENVIRONMENT = 1 << 8,
        CUSTOM_1 = 1 << 16,
        CUSTOM_2 = 1 << 17
    };

    /**
     * @brief Set collision layer for object
     */
    static void set_collision_layer(CollisionObject& object, CollisionLayer layer);

    /**
     * @brief Set collision mask for object
     */
    static void set_collision_mask(CollisionObject& object, uint32_t mask);

    /**
     * @brief Check if two objects should collide based on layers
     */
    static bool should_collide(const CollisionObject& object_a,
                              const CollisionObject& object_b);

    /**
     * @brief Collision group system for optimized grouping
     */
    struct CollisionGroup {
        uint32_t group_id;
        std::vector<size_t> object_ids;
        bool group_collisions_enabled = true;
    };

    /**
     * @brief Create collision group
     */
    static CollisionGroup create_collision_group(uint32_t group_id);

    /**
     * @brief Add object to collision group
     */
    static void add_to_collision_group(CollisionGroup& group, size_t object_id);

    /**
     * @brief Enable/disable collision within group
     */
    static void set_group_collisions(CollisionGroup& group, bool enabled);
};

} // namespace performance
} // namespace turbo_snail