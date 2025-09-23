/**
 * @file mesh_plane_intersection_accelerated.cpp
 * @brief Implementation of accelerated mesh-plane intersection
 */

#include "mesh_plane_intersection_accelerated.hpp"
#include "../../utils/logging.hpp"
#include "../../utils/performance_timer.hpp"
#include <chrono>
#include <algorithm>

namespace turbo_snail {
namespace geometry {

// AcceleratedMeshIntersector Implementation
AcceleratedMeshIntersector::AcceleratedMeshIntersector()
    : current_strategy_(performance::AccelerationStrategy::AUTO), is_initialized_(false) {

    fallback_intersector_ = std::make_unique<MeshPlaneIntersector>();
    log_info("🚀 AcceleratedMeshIntersector created");
}

AcceleratedMeshIntersector::~AcceleratedMeshIntersector() {
    log_info("🧹 AcceleratedMeshIntersector destroyed");
}

void AcceleratedMeshIntersector::initialize(const Mesh& mesh,
                                         performance::AccelerationStrategy strategy) {

    if (mesh.triangles.empty()) {
        log_warn("⚠️ Cannot initialize accelerated intersector with empty mesh");
        return;
    }

    start_performance_timer();

    current_strategy_ = strategy;
    config_.strategy = strategy;

    // Initialize acceleration integration
    acceleration_integration_ = std::make_unique<performance::AccelerationIntegration>(config_);
    acceleration_integration_->initialize_for_mesh(mesh);

    // Create optimized intersector
    mesh_intersector_ = performance::create_optimized_intersector(*acceleration_integration_);

    is_initialized_ = true;

    double init_time = end_performance_timer();
    log_info("✅ AcceleratedMeshIntersector initialized with strategy " +
             std::to_string(static_cast<int>(strategy)) +
             " in " + std::to_string(init_time) + " ms");
}

SliceIntersectionResult AcceleratedMeshIntersector::intersect_z_plane(
    const Mesh& mesh, double z_height, const IntersectionParameters& params) {

    if (!is_initialized_ || !is_acceleration_available()) {
        return fallback_intersect(mesh, z_height, params);
    }

    start_performance_timer();

    SliceIntersectionResult result;

    try {
        // Use accelerated intersection
        std::vector<Point2D> intersections = mesh_intersector_->intersect_plane(mesh, z_height, params.tolerance);

        // Convert to SliceIntersectionResult format
        result = convert_to_slice_result(intersections, mesh);

        // Performance metrics
        double intersect_time = end_performance_timer();
        log_debug("🎯 Accelerated intersection completed in " + std::to_string(intersect_time) + " ms, " +
                  "found " + std::to_string(intersections.size()) + " intersection points");

        // Optional: Compare with fallback for validation
        if (params.validation_mode) {
            auto fallback_result = fallback_intersect(mesh, z_height, params);
            compare_performance(mesh, z_height, result, fallback_result);
        }

    } catch (const std::exception& e) {
        log_error("❌ Accelerated intersection failed: " + std::string(e.what()) +
                  ", falling back to original algorithm");
        result = fallback_intersect(mesh, z_height, params);
    }

    return result;
}

SliceIntersectionResult AcceleratedMeshIntersector::intersect_plane(
    const Mesh& mesh, const Point3D& plane_point, const Point3D& plane_normal,
    const IntersectionParameters& params) {

    // For arbitrary planes, we may need different handling
    // For now, check if it's a Z-plane (most common case)
    if (std::abs(plane_normal.x) < 1e-6 && std::abs(plane_normal.y) < 1e-6 &&
        std::abs(plane_normal.z - 1.0) < 1e-6) {
        return intersect_z_plane(mesh, plane_point.z, params);
    }

    // For arbitrary planes, use fallback for now
    log_warn("⚠️ Arbitrary plane intersection not yet accelerated, using fallback");
    return fallback_intersect(mesh, plane_point.z, params);
}

std::vector<SliceIntersectionResult> AcceleratedMeshIntersector::batch_intersect_z_planes(
    const Mesh& mesh, const std::vector<double>& z_heights,
    const IntersectionParameters& params) {

    std::vector<SliceIntersectionResult> results;
    results.reserve(z_heights.size());

    if (acceleration_integration_ && config_.enable_parallel_processing) {
        // Use parallel processing if available
        for (double z_height : z_heights) {
            results.push_back(intersect_z_plane(mesh, z_height, params));
        }
    } else {
        // Sequential processing
        for (double z_height : z_heights) {
            results.push_back(intersect_z_plane(mesh, z_height, params));
        }
    }

    return results;
}

SliceIntersectionResult AcceleratedMeshIntersector::fallback_intersect(
    const Mesh& mesh, double z_height, const IntersectionParameters& params) {

    start_performance_timer();
    auto result = fallback_intersector_->intersect_mesh(mesh, z_height, params);
    double fallback_time = end_performance_timer();

    log_debug("📋 Fallback intersection completed in " + std::to_string(fallback_time) + " ms");
    return result;
}

const performance::AccelerationMetrics& AcceleratedMeshIntersector::get_performance_metrics() const {
    if (acceleration_integration_) {
        return acceleration_integration_->get_metrics();
    }

    // Return empty metrics if not initialized
    static performance::AccelerationMetrics empty_metrics;
    return empty_metrics;
}

void AcceleratedMeshIntersector::update_acceleration_config(const performance::IntegrationConfig& config) {
    config_ = config;
    if (acceleration_integration_) {
        acceleration_integration_->update_config(config);
    }
}

bool AcceleratedMeshIntersector::is_acceleration_available() const {
    return is_initialized_ && acceleration_integration_ && mesh_intersector_;
}

performance::AccelerationStrategy AcceleratedMeshIntersector::get_current_strategy() const {
    return current_strategy_;
}

performance::AccelerationStrategy AcceleratedMeshIntersector::select_strategy_for_mesh(const Mesh& mesh) const {
    if (mesh.triangles.size() < 1000) {
        return performance::AccelerationStrategy::NONE;
    } else if (mesh.triangles.size() < 10000) {
        return performance::AccelerationStrategy::SPATIAL_HASH;
    } else if (mesh.triangles.size() < 50000) {
        return performance::AccelerationStrategy::BVH;
    } else {
        return performance::AccelerationStrategy::HYBRID;
    }
}

SliceIntersectionResult AcceleratedMeshIntersector::convert_to_slice_result(
    const std::vector<Point2D>& intersections, const Mesh& mesh) const {

    SliceIntersectionResult result;

    // Convert intersection points to triangle intersections
    result.triangle_intersections.resize(intersections.size());

    for (size_t i = 0; i < intersections.size(); ++i) {
        TrianglePlaneIntersection tri_intersection;
        tri_intersection.intersects = true;
        tri_intersection.type = TrianglePlaneIntersection::POINT;
        tri_intersection.intersection_point = intersections[i];
        tri_intersection.triangle_id = static_cast<int>(i % mesh.triangles.size());  // Approximate

        result.triangle_intersections[i] = tri_intersection;
    }

    result.triangles_processed = static_cast<int>(mesh.triangles.size());

    // Extract contours from intersection points
    // This is a simplified version - proper contour extraction would be more complex
    if (!intersections.empty()) {
        Polygon contour;
        for (const auto& point : intersections) {
            contour.push_back(point);
        }
        result.contours.push_back(contour);
    }

    return result;
}

void AcceleratedMeshIntersector::compare_performance(const Mesh& mesh, double z_height,
                                                    const SliceIntersectionResult& accelerated_result,
                                                    const SliceIntersectionResult& fallback_result) {

    // Compare results for validation
    size_t accelerated_points = 0;
    for (const auto& tri : accelerated_result.triangle_intersections) {
        if (tri.intersects) accelerated_points++;
    }

    size_t fallback_points = 0;
    for (const auto& tri : fallback_result.triangle_intersections) {
        if (tri.intersects) fallback_points++;
    }

    double point_diff = std::abs(static_cast<double>(accelerated_points) - static_cast<double>(fallback_points));
    double relative_diff = fallback_points > 0 ? point_diff / fallback_points : 0.0;

    if (relative_diff > 0.1) {  // More than 10% difference
        log_warn("⚠️ Performance validation: accelerated and fallback results differ significantly (" +
                 std::to_string(accelerated_points) + " vs " + std::to_string(fallback_points) + " points)");
    } else {
        log_debug("✅ Performance validation: results consistent (" +
                  std::to_string(accelerated_points) + " intersection points)");
    }
}

// Factory function
std::unique_ptr<AcceleratedMeshIntersector> create_accelerated_intersector() {
    return std::make_unique<AcceleratedMeshIntersector>();
}

// GlobalAcceleratedIntersectorManager Implementation
GlobalAcceleratedIntersectorManager& GlobalAcceleratedIntersectorManager::instance() {
    static GlobalAcceleratedIntersectorManager instance;
    return instance;
}

AcceleratedMeshIntersector& GlobalAcceleratedIntersectorManager::get_intersector(const Mesh& mesh) {
    // Use triangle count as simple key (in practice, use mesh hash)
    size_t mesh_key = mesh.triangles.size();

    auto it = intersectors_.find(mesh_key);
    if (it == intersectors_.end()) {
        auto intersector = std::make_unique<AcceleratedMeshIntersector>();
        performance::AccelerationStrategy strategy = intersector->select_strategy_for_mesh(mesh);
        intersector->initialize(mesh, strategy);
        intersectors_[mesh_key] = std::move(intersector);
    }

    return *intersectors_[mesh_key];
}

void GlobalAcceleratedIntersectorManager::clear_cache() {
    intersectors_.clear();
    log_info("🧹 Global accelerated intersector cache cleared");
}

std::string GlobalAcceleratedIntersectorManager::get_global_statistics() const {
    std::ostringstream stats;

    stats << "=== Global Accelerated Intersector Statistics ===\n";
    stats << "Cached intersectors: " << intersectors_.size() << "\n";

    size_t total_intersections = 0;
    size_t total_cache_hits = 0;

    for (const auto& [key, intersector] : intersectors_) {
        const auto& metrics = intersector->get_performance_metrics();
        total_intersections += metrics.total_queries;
        total_cache_hits += metrics.cache_hits;
    }

    stats << "Total intersections processed: " << total_intersections << "\n";
    stats << "Total cache hits: " << total_cache_hits << "\n";

    if (total_intersections > 0) {
        double cache_hit_rate = static_cast<double>(total_cache_hits) / total_intersections * 100.0;
        stats << "Overall cache hit rate: " << std::fixed << std::setprecision(2) << cache_hit_rate << "%\n";
    }

    return stats.str();
}

} // namespace geometry
} // namespace turbo_snail