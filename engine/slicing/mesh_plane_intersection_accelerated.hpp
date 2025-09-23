/**
 * @file mesh_plane_intersection_accelerated.hpp
 * @brief Accelerated mesh-plane intersection using spatial acceleration structures
 */

#pragma once

#include "mesh_plane_intersection.hpp"
#include "../performance/acceleration_integration.hpp"
#include <memory>
#include <vector>

namespace turbo_snail {
namespace geometry {

/**
 * @brief Accelerated mesh-plane intersection with spatial acceleration
 */
class AcceleratedMeshIntersector {
public:
    /**
     * @brief Constructor
     */
    AcceleratedMeshIntersector();

    /**
     * @brief Destructor
     */
    ~AcceleratedMeshIntersector();

    /**
     * @brief Initialize with mesh and acceleration strategy
     */
    void initialize(const Mesh& mesh,
                   performance::AccelerationStrategy strategy = performance::AccelerationStrategy::AUTO);

    /**
     * @brief Intersect mesh with horizontal plane (Z = height)
     */
    SliceIntersectionResult intersect_z_plane(const Mesh& mesh, double z_height,
                                              const IntersectionParameters& params = IntersectionParameters{});

    /**
     * @brief Intersect mesh with arbitrary plane
     */
    SliceIntersectionResult intersect_plane(const Mesh& mesh,
                                          const Point3D& plane_point,
                                          const Point3D& plane_normal,
                                          const IntersectionParameters& params = IntersectionParameters{});

    /**
     * @brief Batch intersect multiple planes (for layer generation)
     */
    std::vector<SliceIntersectionResult> batch_intersect_z_planes(const Mesh& mesh,
                                                                 const std::vector<double>& z_heights,
                                                                 const IntersectionParameters& params = IntersectionParameters{});

    /**
     * @brief Get acceleration performance metrics
     */
    const performance::AccelerationMetrics& get_performance_metrics() const;

    /**
     * @brief Update acceleration configuration
     */
    void update_acceleration_config(const performance::IntegrationConfig& config);

    /**
     * @brief Check if acceleration is available
     */
    bool is_acceleration_available() const;

    /**
     * @brief Get acceleration strategy in use
     */
    performance::AccelerationStrategy get_current_strategy() const;

private:
    std::unique_ptr<performance::AccelerationIntegration> acceleration_integration_;
    std::unique_ptr<performance::AccelerationIntegration::OptimizedMeshIntersector> mesh_intersector_;
    performance::IntegrationConfig config_;
    performance::AccelerationStrategy current_strategy_;
    bool is_initialized_;

    // Original intersection algorithm (fallback)
    std::unique_ptr<MeshPlaneIntersector> fallback_intersector_;

    /**
     * @brief Fallback to original algorithm
     */
    SliceIntersectionResult fallback_intersect(const Mesh& mesh, double z_height,
                                              const IntersectionParameters& params);

    /**
     * @brief Performance comparison between accelerated and fallback methods
     */
    void compare_performance(const Mesh& mesh, double z_height,
                           const SliceIntersectionResult& accelerated_result,
                           const SliceIntersectionResult& fallback_result);

    /**
     * @brief Select optimal acceleration strategy based on mesh characteristics
     */
    performance::AccelerationStrategy select_strategy_for_mesh(const Mesh& mesh) const;

    /**
     * @brief Convert acceleration result to SliceIntersectionResult format
     */
    SliceIntersectionResult convert_to_slice_result(const std::vector<Point2D>& intersections,
                                                   const Mesh& mesh) const;
};

/**
 * @brief Factory function to create accelerated intersector
 */
std::unique_ptr<AcceleratedMeshIntersector> create_accelerated_intersector();

/**
 * @brief Global accelerated intersector manager
 */
class GlobalAcceleratedIntersectorManager {
public:
    /**
     * @brief Get singleton instance
     */
    static GlobalAcceleratedIntersectorManager& instance();

    /**
     * @brief Get accelerated intersector for mesh (with caching)
     */
    AcceleratedMeshIntersector& get_intersector(const Mesh& mesh);

    /**
     * @brief Clear cached intersectors
     */
    void clear_cache();

    /**
     * @brief Get global performance statistics
     */
    std::string get_global_statistics() const;

private:
    GlobalAcceleratedIntersectorManager() = default;
    ~GlobalAcceleratedIntersectorManager() = default;

    // Non-copyable
    GlobalAcceleratedIntersectorManager(const GlobalAcceleratedIntersectorManager&) = delete;
    GlobalAcceleratedIntersectorManager& operator=(const GlobalAcceleratedIntersectorManager&) = delete;

    std::unordered_map<size_t, std::unique_ptr<AcceleratedMeshIntersector>> intersectors_;
    performance::IntegrationConfig global_config_;
};

} // namespace geometry
} // namespace turbo_snail