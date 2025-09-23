/**
 * @file acceleration_integration.cpp
 * @brief Implementation of spatial acceleration integration layer
 */

#include "acceleration_integration.hpp"
#include "../../utils/logging.hpp"
#include "../../utils/performance_timer.hpp"
#include <algorithm>
#include <chrono>
#include <unordered_set>
#include <cmath>
#include <sstream>
#include <iomanip>

namespace turbo_snail {
namespace performance {

// AccelerationIntegration Implementation
AccelerationIntegration::AccelerationIntegration(const IntegrationConfig& config)
    : config_(config), current_strategy_(AccelerationStrategy::NONE) {

    // Initialize collision system if enabled
    if (config_.enable_collision_detection) {
        collision_system_ = std::make_unique<CollisionDetectionSystem>();
    }

    log_info("🚀 AccelerationIntegration initialized with strategy: " +
             std::to_string(static_cast<int>(config_.strategy)));
}

AccelerationIntegration::~AccelerationIntegration() {
    clear();
}

void AccelerationIntegration::initialize_for_mesh(const geometry::Mesh& mesh) {
    if (mesh.triangles.empty()) {
        log_warn("⚠️ Empty mesh provided to acceleration integration");
        return;
    }

    start_timing();

    current_mesh_ = mesh;
    analyze_mesh_characteristics(mesh);
    select_optimal_strategy(mesh);
    build_acceleration_structures(mesh);

    end_timing("initialization");
    log_info("✅ Acceleration structures initialized for mesh with " +
             std::to_string(mesh.triangles.size()) + " triangles");
}

void AccelerationIntegration::analyze_mesh_characteristics(const geometry::Mesh& mesh) {
    // Analyze mesh characteristics for strategy selection
    metrics_.total_queries = mesh.triangles.size();

    // Calculate bounding box
    if (!mesh.get_bounding_box().is_valid) {
        const_cast<geometry::Mesh&>(mesh).calculate_bounding_box();
    }

    auto bbox = mesh.get_bounding_box();
    auto bbox_size = bbox.size();

    // Calculate mesh complexity metrics
    double avg_triangle_area = 0.0;
    for (const auto& triangle : mesh.triangles) {
        avg_triangle_area += triangle.area();
    }
    avg_triangle_area /= mesh.triangles.size();

    // Log mesh characteristics
    log_debug("📊 Mesh analysis: " + std::to_string(mesh.triangles.size()) + " triangles, " +
              "bbox: " + std::to_string(bbox_size.x) + "x" + std::to_string(bbox_size.y) + "x" + std::to_string(bbox_size.z) +
              ", avg area: " + std::to_string(avg_triangle_area));
}

void AccelerationIntegration::select_optimal_strategy(const geometry::Mesh& mesh) {
    if (config_.strategy != AccelerationStrategy::AUTO) {
        current_strategy_ = config_.strategy;
        return;
    }

    // Auto-select based on mesh characteristics
    current_strategy_ = AccelerationStrategy::HYBRID;

    if (mesh.triangles.size() < 1000) {
        current_strategy_ = AccelerationStrategy::NONE;  // Small meshes don't need acceleration
    } else if (mesh.triangles.size() < 10000) {
        current_strategy_ = AccelerationStrategy::SPATIAL_HASH;
    } else if (mesh.triangles.size() < 100000) {
        current_strategy_ = AccelerationStrategy::BVH;
    } else {
        current_strategy_ = AccelerationStrategy::HYBRID;
    }

    log_info("🎯 Auto-selected acceleration strategy: " +
             std::to_string(static_cast<int>(current_strategy_)));
}

void AccelerationIntegration::build_acceleration_structures(const geometry::Mesh& mesh) {
    start_timing();

    // Clear existing structures
    clear();

    // Build based on selected strategy
    switch (current_strategy_) {
        case AccelerationStrategy::BVH:
            bvh_ = std::make_unique<BVHAccelerator>(mesh);
            break;

        case AccelerationStrategy::OCTREE:
            octree_ = std::make_unique<OctreeAccelerator>(mesh);
            break;

        case AccelerationStrategy::SPATIAL_HASH:
            spatial_hash_ = std::make_unique<SpatialHashGrid>(mesh);
            break;

        case AccelerationStrategy::KDTREE:
            kdtree_ = std::make_unique<KDTreeAccelerator>(mesh);
            break;

        case AccelerationStrategy::HYBRID:
            // Build multiple structures for different use cases
            bvh_ = std::make_unique<BVHAccelerator>(mesh);
            spatial_hash_ = std::make_unique<SpatialHashGrid>(mesh);
            kdtree_ = std::make_unique<KDTreeAccelerator>(mesh);

            // Initialize parallel processing if enabled
            if (config_.enable_parallel_processing) {
                ParallelParams parallel_params;
                parallel_params.num_threads = config_.num_threads;
                parallel_accel_ = std::make_unique<ParallelSpatialAccelerator>(mesh, parallel_params);
                parallel_accel_->build_all_structures();
            }
            break;

        case AccelerationStrategy::NONE:
        default:
            // No acceleration structures
            break;
    }

    end_timing("construction");
    metrics_.construction_time_ms = metrics_.query_time_ms;  // Last timing was construction
}

void AccelerationIntegration::clear() {
    bvh_.reset();
    octree_.reset();
    spatial_hash_.reset();
    kdtree_.reset();
    parallel_accel_.reset();
    spatial_cache_.clear();
}

// OptimizedMeshIntersector Implementation
AccelerationIntegration::OptimizedMeshIntersector::OptimizedMeshIntersector(
    AccelerationIntegration& integration) : integration_(integration) {}

std::vector<geometry::Point2D> AccelerationIntegration::OptimizedMeshIntersector::intersect_plane(
    const geometry::Mesh& mesh, double z_height, double tolerance) {

    integration_.start_timing();

    std::vector<geometry::Point2D> intersections;

    // Get candidate triangles using spatial acceleration
    std::vector<size_t> candidate_indices = get_candidate_triangles(mesh, z_height, tolerance);

    // Process only candidate triangles
    for (size_t tri_idx : candidate_indices) {
        const auto& triangle = mesh.triangles[tri_idx];

        // Check if triangle intersects with z-plane
        double min_z = std::min({triangle.vertices[0].z, triangle.vertices[1].z, triangle.vertices[2].z});
        double max_z = std::max({triangle.vertices[0].z, triangle.vertices[1].z, triangle.vertices[2].z});

        if (min_z <= z_height + tolerance && max_z >= z_height - tolerance) {
            // Calculate intersection with z-plane
            for (int i = 0; i < 3; ++i) {
                int j = (i + 1) % 3;
                const auto& v1 = triangle.vertices[i];
                const auto& v2 = triangle.vertices[j];

                if ((v1.z <= z_height && v2.z >= z_height) ||
                    (v2.z <= z_height && v1.z >= z_height)) {

                    if (std::abs(v1.z - v2.z) > 1e-10) {
                        double t = (z_height - v1.z) / (v2.z - v1.z);
                        if (t >= 0.0 && t <= 1.0) {
                            geometry::Point2D intersection_point(
                                v1.x + t * (v2.x - v1.x),
                                v1.y + t * (v2.y - v1.y)
                            );
                            intersections.push_back(intersection_point);
                        }
                    }
                }
            }
        }
    }

    integration_.end_timing("mesh_plane_intersection");
    integration_.metrics_.hit_rate = candidate_indices.size() > 0 ?
        1.0 : 0.0;  // Simplified hit rate calculation

    return intersections;
}

std::vector<size_t> AccelerationIntegration::OptimizedMeshIntersector::get_candidate_triangles(
    const geometry::Mesh& mesh, double z_height, double tolerance) {

    std::vector<size_t> candidates;

    // Check cache first
    std::string cache_key = integration_.generate_cache_key(z_height, tolerance);
    auto cache_it = integration_.spatial_cache_.find(cache_key);
    if (cache_it != integration_.spatial_cache_.end()) {
        integration_.metrics_.cache_hits++;
        return cache_it->second.candidate_triangles;
    }

    // Use appropriate acceleration structure
    if (integration_.bvh_) {
        // For BVH, we need a more sophisticated approach
        // For now, fall back to checking all triangles
        candidates.resize(mesh.triangles.size());
        for (size_t i = 0; i < mesh.triangles.size(); ++i) {
            candidates[i] = i;
        }
    } else if (integration_.spatial_hash_) {
        // Spatial hash would have z-bucketing
        candidates.resize(mesh.triangles.size());
        for (size_t i = 0; i < mesh.triangles.size(); ++i) {
            candidates[i] = i;
        }
    } else {
        // Fallback to all triangles
        candidates.resize(mesh.triangles.size());
        for (size_t i = 0; i < mesh.triangles.size(); ++i) {
            candidates[i] = i;
        }
    }

    // Add to cache if enabled
    if (integration_.config_.enable_spatial_caching) {
        integration_.add_to_cache(z_height, tolerance, candidates);
    }

    return candidates;
}

// OptimizedRayCaster Implementation
AccelerationIntegration::OptimizedRayCaster::OptimizedRayCaster(
    AccelerationIntegration& integration) : integration_(integration) {}

RayIntersection AccelerationIntegration::OptimizedRayCaster::cast_ray(
    const geometry::Point3D& origin, const geometry::Point3D& direction, double max_distance) {

    integration_.start_timing();

    RayIntersection result;

    // Use best available acceleration structure
    if (integration_.bvh_) {
        result = integration_.bvh_->cast_ray(origin, direction, max_distance);
    } else if (integration_.spatial_hash_) {
        // Fallback to spatial hash or other methods
        // For now, return empty result
        result.distance = std::numeric_limits<double>::max();
    } else {
        // No acceleration available
        result.distance = std::numeric_limits<double>::max();
    }

    integration_.end_timing("ray_cast");
    integration_.metrics_.total_queries++;

    return result;
}

std::vector<RayIntersection> AccelerationIntegration::OptimizedRayCaster::cast_rays(
    const std::vector<std::pair<geometry::Point3D, geometry::Point3D>>& rays) {

    integration_.start_timing();

    std::vector<RayIntersection> results;

    // Use parallel processing if available
    if (integration_.parallel_accel_) {
        results = integration_.parallel_accel_->parallel_ray_cast(rays);
    } else if (integration_.bvh_) {
        // Sequential ray casting with BVH
        results.reserve(rays.size());
        for (const auto& ray : rays) {
            results.push_back(integration_.bvh_->cast_ray(ray.first, ray.second));
        }
    } else {
        // No acceleration available
        results.resize(rays.size());
        for (auto& result : results) {
            result.distance = std::numeric_limits<double>::max();
        }
    }

    integration_.end_timing("batch_ray_cast");
    integration_.metrics_.total_queries += rays.size();

    return results;
}

// OptimizedNearestNeighbor Implementation
AccelerationIntegration::OptimizedNearestNeighbor::OptimizedNearestNeighbor(
    AccelerationIntegration& integration) : integration_(integration) {}

std::pair<double, size_t> AccelerationIntegration::OptimizedNearestNeighbor::find_nearest(
    const geometry::Point3D& point, double max_distance) {

    integration_.start_timing();

    std::pair<double, size_t> result(max_distance, SIZE_MAX);

    // Use best available acceleration structure
    if (integration_.kdtree_) {
        result = integration_.kdtree_->find_nearest_neighbor(point, max_distance);
    } else if (integration_.bvh_) {
        result = integration_.bvh_->find_closest_triangle(point, max_distance);
    } else {
        // Fallback to brute force search
        for (size_t i = 0; i < integration_.current_mesh_.triangles.size(); ++i) {
            const auto& triangle = integration_.current_mesh_.triangles[i];
            auto centroid = triangle.centroid();
            double distance = point.distance_to(centroid);
            if (distance < result.first) {
                result = std::make_pair(distance, i);
            }
        }
    }

    integration_.end_timing("nearest_neighbor");
    integration_.metrics_.total_queries++;

    return result;
}

std::vector<std::pair<double, size_t>> AccelerationIntegration::OptimizedNearestNeighbor::find_k_nearest(
    const geometry::Point3D& point, size_t k) {

    integration_.start_timing();

    std::vector<std::pair<double, size_t>> result;

    // Use KD-tree if available
    if (integration_.kdtree_) {
        result = integration_.kdtree_->find_k_nearest_neighbors(point, k);
    } else {
        // Fallback to brute force
        std::vector<std::pair<double, size_t>> distances;
        for (size_t i = 0; i < integration_.current_mesh_.triangles.size(); ++i) {
            const auto& triangle = integration_.current_mesh_.triangles[i];
            auto centroid = triangle.centroid();
            double distance = point.distance_to(centroid);
            distances.emplace_back(distance, i);
        }

        // Sort and take top k
        std::sort(distances.begin(), distances.end());
        k = std::min(k, distances.size());
        result.assign(distances.begin(), distances.begin() + k);
    }

    integration_.end_timing("k_nearest_neighbors");
    integration_.metrics_.total_queries++;

    return result;
}

// OptimizedCollisionDetector Implementation
AccelerationIntegration::OptimizedCollisionDetector::OptimizedCollisionDetector(
    AccelerationIntegration& integration) : integration_(integration) {}

void AccelerationIntegration::OptimizedCollisionDetector::add_mesh(const geometry::Mesh& mesh, size_t mesh_id) {
    if (integration_.collision_system_) {
        auto mesh_obj = std::make_shared<MeshCollisionObject>(mesh_id, mesh);
        collision_objects_[mesh_id] = mesh_obj;
        integration_.collision_system_->add_object(mesh_obj);
    }
}

void AccelerationIntegration::OptimizedCollisionDetector::update_mesh(const geometry::Mesh& mesh, size_t mesh_id) {
    auto it = collision_objects_.find(mesh_id);
    if (it != collision_objects_.end()) {
        auto mesh_obj = std::static_pointer_cast<MeshCollisionObject>(it->second);
        mesh_obj->update_mesh(mesh);
    }
}

void AccelerationIntegration::OptimizedCollisionDetector::remove_mesh(size_t mesh_id) {
    if (integration_.collision_system_) {
        integration_.collision_system_->remove_object(mesh_id);
        collision_objects_.erase(mesh_id);
    }
}

std::vector<size_t> AccelerationIntegration::OptimizedCollisionDetector::find_collisions(size_t mesh_id) {
    std::vector<size_t> collisions;

    if (integration_.collision_system_) {
        auto pairs = integration_.collision_system_->get_collision_pairs();
        for (const auto& pair : pairs) {
            if (pair.object_a_index == mesh_id) {
                collisions.push_back(pair.object_b_index);
            } else if (pair.object_b_index == mesh_id) {
                collisions.push_back(pair.object_a_index);
            }
        }
    }

    return collisions;
}

std::vector<CollisionPair> AccelerationIntegration::OptimizedCollisionDetector::get_all_collision_pairs() {
    if (integration_.collision_system_) {
        return integration_.collision_system_->get_collision_pairs();
    }
    return {};
}

// Helper methods
std::string AccelerationIntegration::generate_cache_key(double z_height, double tolerance) const {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(6) << z_height << "_" << tolerance;
    return oss.str();
}

void AccelerationIntegration::cleanup_expired_cache_entries() {
    if (!config_.enable_spatial_caching) return;

    double current_time = std::chrono::duration<double>(
        std::chrono::high_resolution_clock::now().time_since_epoch()).count();

    auto it = spatial_cache_.begin();
    while (it != spatial_cache_.end()) {
        if (current_time - it->second.timestamp > config_.cache_timeout_seconds) {
            it = spatial_cache_.erase(it);
        } else {
            ++it;
        }
    }
}

void AccelerationIntegration::add_to_cache(double z_height, double tolerance,
                                          const std::vector<size_t>& triangles) {
    cleanup_expired_cache_entries();

    std::string key = generate_cache_key(z_height, tolerance);
    double current_time = std::chrono::duration<double>(
        std::chrono::high_resolution_clock::now().time_since_epoch()).count();

    spatial_cache_[key] = CacheEntry{triangles, current_time, z_height, tolerance};
}

void AccelerationIntegration::start_timing() {
    if (config_.enable_profiling) {
        timing_start_ = std::chrono::high_resolution_clock::now();
    }
}

void AccelerationIntegration::end_timing(const std::string& operation) {
    if (config_.enable_profiling) {
        auto end_time = std::chrono::high_resolution_clock::now();
        double duration_ms = std::chrono::duration<double, std::milli>(end_time - timing_start_).count();
        metrics_.query_time_ms = duration_ms;
        update_metrics(operation, duration_ms);
    }
}

void AccelerationIntegration::update_metrics(const std::string& operation, double time_ms) {
    // Update appropriate metrics based on operation
    if (operation == "mesh_plane_intersection") {
        // Update intersection-specific metrics
    } else if (operation == "ray_cast") {
        // Update ray casting metrics
    }
}

const AccelerationMetrics& AccelerationIntegration::get_metrics() const {
    return metrics_;
}

std::unordered_map<std::string, size_t> AccelerationIntegration::get_memory_usage() const {
    std::unordered_map<std::string, size_t> usage;

    // Estimate memory usage for each structure
    size_t base_triangle_size = sizeof(geometry::Triangle);
    size_t mesh_memory = current_mesh_.triangles.size() * base_triangle_size;

    usage["mesh"] = mesh_memory;
    usage["bvh"] = bvh_ ? mesh_memory * 2 : 0;  // BVH typically 2x mesh size
    usage["octree"] = octree_ ? mesh_memory * 3 : 0;  // Octree typically 3x mesh size
    usage["spatial_hash"] = spatial_hash_ ? mesh_memory * 1.5 : 0;  // Spatial hash typically 1.5x
    usage["kdtree"] = kdtree_ ? mesh_memory * 2 : 0;  // KD-tree typically 2x mesh size
    usage["cache"] = spatial_cache_.size() * 1000;  // Estimate 1KB per cache entry

    return usage;
}

std::string AccelerationIntegration::get_performance_report() const {
    std::ostringstream report;

    report << "=== Acceleration Integration Performance Report ===\n";
    report << "Strategy: " << static_cast<int>(current_strategy_) << "\n";
    report << "Mesh triangles: " << current_mesh_.triangles.size() << "\n";
    report << "Construction time: " << metrics_.construction_time_ms << " ms\n";
    report << "Query time: " << metrics_.query_time_ms << " ms\n";
    report << "Total queries: " << metrics_.total_queries << "\n";
    report << "Cache hits: " << metrics_.cache_hits << "\n";
    report << "Hit rate: " << (metrics_.hit_rate * 100) << "%\n";

    auto memory_usage = get_memory_usage();
    size_t total_memory = 0;
    for (const auto& [key, size] : memory_usage) {
        report << key << " memory: " << size << " bytes\n";
        total_memory += size;
    }
    report << "Total memory: " << total_memory << " bytes (" << (total_memory / 1024 / 1024) << " MB)\n";

    return report.str();
}

// Factory functions
std::unique_ptr<AccelerationIntegration::OptimizedMeshIntersector> create_optimized_intersector(
    AccelerationIntegration& integration) {
    return std::make_unique<AccelerationIntegration::OptimizedMeshIntersector>(integration);
}

std::unique_ptr<AccelerationIntegration::OptimizedRayCaster> create_optimized_ray_caster(
    AccelerationIntegration& integration) {
    return std::make_unique<AccelerationIntegration::OptimizedRayCaster>(integration);
}

std::unique_ptr<AccelerationIntegration::OptimizedNearestNeighbor> create_optimized_nearest_neighbor(
    AccelerationIntegration& integration) {
    return std::make_unique<AccelerationIntegration::OptimizedNearestNeighbor>(integration);
}

std::unique_ptr<AccelerationIntegration::OptimizedCollisionDetector> create_optimized_collision_detector(
    AccelerationIntegration& integration) {
    return std::make_unique<AccelerationIntegration::OptimizedCollisionDetector>(integration);
}

// GlobalAccelerationManager Implementation
GlobalAccelerationManager& GlobalAccelerationManager::instance() {
    static GlobalAccelerationManager instance;
    return instance;
}

void GlobalAccelerationManager::initialize(const IntegrationConfig& config) {
    global_config_ = config;
    log_info("🌍 Global acceleration manager initialized");
}

AccelerationIntegration& GlobalAccelerationManager::get_integration(const geometry::Mesh& mesh) {
    // Simple hash based on triangle count for demo
    // In practice, use mesh hash or signature
    size_t mesh_key = mesh.triangles.size();

    auto it = integrations_.find(mesh_key);
    if (it == integrations_.end()) {
        auto integration = std::make_unique<AccelerationIntegration>(global_config_);
        integration->initialize_for_mesh(mesh);
        integrations_[mesh_key] = std::move(integration);
    }

    return *integrations_[mesh_key];
}

void GlobalAccelerationManager::clear_all() {
    integrations_.clear();
    log_info("🧹 Global acceleration manager cleared all integrations");
}

std::string GlobalAccelerationManager::get_global_performance_summary() const {
    std::ostringstream summary;

    summary << "=== Global Acceleration Performance Summary ===\n";
    report << "Active integrations: " << integrations_.size() << "\n";

    size_t total_queries = 0;
    size_t total_memory = 0;

    for (const auto& [key, integration] : integrations_) {
        const auto& metrics = integration->get_metrics();
        total_queries += metrics.total_queries;

        auto memory_usage = integration->get_memory_usage();
        for (const auto& [component, size] : memory_usage) {
            total_memory += size;
        }
    }

    summary << "Total queries processed: " << total_queries << "\n";
    summary << "Total memory usage: " << total_memory << " bytes (" << (total_memory / 1024 / 1024) << " MB)\n";

    return summary.str();
}

} // namespace performance
} // namespace turbo_snail