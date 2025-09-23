/**
 * @file memory_optimized_mesh.cpp
 * @brief Implementation of memory-optimized mesh operations
 */

#include "memory_optimized_mesh.hpp"
#include "../../utils/logging.hpp"
#include <algorithm>
#include <numeric>

namespace turbo_snail {
namespace geometry {

// OptimizedMesh implementation

OptimizedMesh::OptimizedMesh()
    : bounds_valid_(false) {
    // Use geometric allocation for triangle storage
    triangles_ = std::make_unique<TriangleVector>();
    vertices_ = std::make_unique<VertexVector>();
}

OptimizedMesh::~OptimizedMesh() = default;

std::unique_ptr<OptimizedMesh> OptimizedMesh::from_regular_mesh(const Mesh& mesh) {
    auto optimized = std::make_unique<OptimizedMesh>();
    optimized->add_triangles(mesh.triangles);
    return optimized;
}

std::unique_ptr<Mesh> OptimizedMesh::to_regular_mesh() const {
    auto regular = std::make_unique<Mesh>();
    regular->triangles.reserve(triangles_->size());

    for (const auto& opt_tri : *triangles_) {
        regular->triangles.push_back(opt_tri.to_triangle());
    }

    regular->calculate_bounding_box();
    return regular;
}

void OptimizedMesh::add_triangle(const Triangle& triangle) {
    triangles_->push_back(OptimizedTriangle::from_triangle(triangle));
    bounds_valid_ = false;
}

void OptimizedMesh::add_triangles(const std::vector<Triangle>& triangles) {
    triangles_->reserve(triangles_->size() + triangles.size());
    for (const auto& tri : triangles) {
        triangles_->push_back(OptimizedTriangle::from_triangle(tri));
    }
    bounds_valid_ = false;
}

BoundingBox OptimizedMesh::calculate_bounding_box() const {
    if (triangles_->empty()) {
        BoundingBox box;
        box.is_valid = false;
        return box;
    }

    BoundingBox box;
    box.is_valid = true;
    box.min_point = Point3D(triangles_->at(0).vertices[0].x,
                           triangles_->at(0).vertices[0].y,
                           triangles_->at(0).vertices[0].z);
    box.max_point = box.min_point;

    for (const auto& tri : *triangles_) {
        for (int i = 0; i < 3; ++i) {
            box.min_point.x = std::min(box.min_point.x, static_cast<double>(tri.vertices[i].x));
            box.min_point.y = std::min(box.min_point.y, static_cast<double>(tri.vertices[i].y));
            box.min_point.z = std::min(box.min_point.z, static_cast<double>(tri.vertices[i].z));
            box.max_point.x = std::max(box.max_point.x, static_cast<double>(tri.vertices[i].x));
            box.max_point.y = std::max(box.max_point.y, static_cast<double>(tri.vertices[i].y));
            box.max_point.z = std::max(box.max_point.z, static_cast<double>(tri.vertices[i].z));
        }
    }

    return box;
}

void OptimizedMesh::transform(const Matrix3x3& matrix) {
    // Use SIMD operations for batch transformation
    simd::SIMDMatrixOps::transform_points(
        reinterpret_cast<const float*>(matrix.m.data()),
        reinterpret_cast<const float*>(triangles_->data()),
        reinterpret_cast<float*>(triangles_->data()),
        triangles_->size() * 3 * 4 // 3 vertices * 4 floats per vertex
    );

    bounds_valid_ = false;
}

void OptimizedMesh::optimize_memory_layout() {
    // Optimize triangle order for cache efficiency
    OptimizedMeshOperations::optimize_triangle_order(*triangles_);

    // Compact memory
    triangles_->shrink_to_fit();
    vertices_->shrink_to_fit();

    bounds_valid_ = false;
}

OptimizedMesh::MemoryStats OptimizedMesh::get_memory_stats() const {
    MemoryStats stats{};
    stats.triangle_bytes = triangles_->size() * sizeof(OptimizedTriangle);
    stats.vertex_bytes = vertices_->size() * sizeof(simd::SIMDPoint3D);
    stats.total_bytes = stats.triangle_bytes + stats.vertex_bytes;

    // Get memory tracking information
    auto& tracker = memory::MemoryTracker::instance();
    auto allocations = tracker.get_allocations_by_type("optimized_mesh");

    stats.allocated_blocks = allocations.size();
    stats.free_blocks = std::count_if(allocations.begin(), allocations.end(),
                                     [](const auto& alloc) { return !alloc.is_active; });

    // Calculate fragmentation ratio
    if (stats.allocated_blocks > 0) {
        stats.fragmentation_ratio = static_cast<double>(stats.free_blocks) / stats.allocated_blocks;
    }

    return stats;
}

// OptimizedLayer implementation

OptimizedLayer::OptimizedLayer(double z_height)
    : z_height_(z_height) {
    // Use arena allocation for temporary layer data
    perimeters_ = std::make_unique<PolygonVector>();
    infill_areas_ = std::make_unique<PolygonVector>();
    support_areas_ = std::make_unique<PolygonVector>();
}

OptimizedLayer::~OptimizedLayer() = default;

void OptimizedLayer::add_perimeter(const Polygon& polygon) {
    perimeters_->push_back(polygon);
}

void OptimizedLayer::add_infill_area(const Polygon& area) {
    infill_areas_->push_back(area);
}

void OptimizedLayer::add_support_area(const Polygon& area) {
    support_areas_->push_back(area);
}

void OptimizedLayer::compact_memory() {
    perimeters_->shrink_to_fit();
    infill_areas_->shrink_to_fit();
    support_areas_->shrink_to_fit();
}

// OptimizedMeshFactory implementation

OptimizedMeshFactory::FactoryStats OptimizedMeshFactory::stats_;
std::mutex OptimizedMeshFactory::stats_mutex_;

std::unique_ptr<OptimizedMesh> OptimizedMeshFactory::create_from_file(const std::string& filename) {
    auto mesh = OptimizedMeshLoader::load(filename);

    {
        std::lock_guard<std::mutex> lock(stats_mutex_);
        stats_.meshes_created++;
        stats_.total_triangles_allocated += mesh->triangle_count();
    }

    return mesh;
}

std::unique_ptr<OptimizedMesh> OptimizedMeshFactory::create_from_triangles(const std::vector<Triangle>& triangles) {
    auto mesh = std::make_unique<OptimizedMesh>();
    mesh->add_triangles(triangles);

    {
        std::lock_guard<std::mutex> lock(stats_mutex_);
        stats_.meshes_created++;
        stats_.total_triangles_allocated += triangles.size();
    }

    return mesh;
}

std::unique_ptr<OptimizedMesh> OptimizedMeshFactory::create_preallocated(size_t expected_triangle_count) {
    auto mesh = std::make_unique<OptimizedMesh>();
    mesh->triangles_->reserve(expected_triangle_count);

    {
        std::lock_guard<std::mutex> lock(stats_mutex_);
        stats_.meshes_created++;
    }

    return mesh;
}

std::unique_ptr<OptimizedMesh> OptimizedMeshFactory::create_temporary_mesh(size_t expected_triangle_count) {
    // Use arena allocation for temporary meshes
    MEMORY_GUARD(arena_guard, expected_triangle_count * sizeof(OptimizedTriangle),
                memory::AllocationStrategy::ARENA);

    auto mesh = create_preallocated(expected_triangle_count);
    return mesh;
}

OptimizedMeshFactory::FactoryStats OptimizedMeshFactory::get_stats() {
    std::lock_guard<std::mutex> lock(stats_mutex_);

    // Calculate total memory usage
    auto& tracker = memory::MemoryTracker::instance();
    auto mesh_allocations = tracker.get_allocations_by_type("optimized_mesh");
    stats_.total_memory_used = std::accumulate(mesh_allocations.begin(), mesh_allocations.end(),
                                               0ULL, [](uint64_t sum, const auto& alloc) {
                                                   return sum + alloc.size;
                                               });

    return stats_;
}

// OptimizedMeshCache implementation

std::shared_ptr<OptimizedMesh> OptimizedMeshCache::get(const std::string& key) {
    std::lock_guard<std::mutex> lock(cache_mutex_);

    auto it = cache_.find(key);
    if (it != cache_.end()) {
        // Update access statistics
        it->second->last_access_time = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::high_resolution_clock::now().time_since_epoch()).count();
        it->second->access_count++;

        return it->second->mesh;
    }

    return nullptr;
}

void OptimizedMeshCache::put(const std::string& key, std::unique_ptr<OptimizedMesh> mesh) {
    std::lock_guard<std::mutex> lock(cache_mutex_);

    // Calculate memory size (approximate)
    size_t memory_size = mesh->triangle_count() * sizeof(OptimizedTriangle);

    // Check if we need to cleanup
    if (calculate_memory_usage() + memory_size > max_size_mb_ * 1024 * 1024) {
        cleanup_expired_entries();
    }

    auto entry = std::make_shared<CacheEntry>();
    entry->key = key;
    entry->mesh = std::move(mesh);
    entry->last_access_time = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::high_resolution_clock::now().time_since_epoch()).count();
    entry->access_count = 1;
    entry->memory_size = memory_size;

    cache_[key] = entry;
}

void OptimizedMeshCache::remove(const std::string& key) {
    std::lock_guard<std::mutex> lock(cache_mutex_);
    cache_.erase(key);
}

void OptimizedMeshCache::clear() {
    std::lock_guard<std::mutex> lock(cache_mutex_);
    cache_.clear();
}

void OptimizedMeshCache::set_max_size(size_t max_size_mb) {
    std::lock_guard<std::mutex> lock(cache_mutex_);
    max_size_mb_ = max_size_mb;
    cleanup_expired_entries();
}

OptimizedMeshCache::CacheStats OptimizedMeshCache::get_stats() const {
    std::lock_guard<std::mutex> lock(cache_mutex_);

    CacheStats stats{};
    stats.total_entries = cache_.size();
    stats.total_memory_mb = calculate_memory_usage() / (1024 * 1024);

    // Calculate hit rate (would need tracking in practice)
    stats.hit_count = 0;
    stats.miss_count = 0;
    stats.hit_rate = 0.0;
    stats.evictions = 0;

    return stats;
}

void OptimizedMeshCache::enable_auto_cleanup(bool enable, uint64_t cleanup_interval_ms) {
    auto_cleanup_enabled_ = enable;
    // In practice, you'd start a background thread for auto-cleanup
}

void OptimizedMeshCache::cleanup_expired_entries() {
    if (cache_.empty()) {
        return;
    }

    uint64_t current_time = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::high_resolution_clock::now().time_since_epoch()).count();
    uint64_t expiry_time = current_time - (24 * 60 * 60 * 1000); // 24 hours

    // Remove expired entries
    auto it = cache_.begin();
    while (it != cache_.end()) {
        if (it->second->last_access_time < expiry_time) {
            it = cache_.erase(it);
        } else {
            ++it;
        }
    }
}

size_t OptimizedMeshCache::calculate_memory_usage() const {
    size_t total_memory = 0;
    for (const auto& [key, entry] : cache_) {
        total_memory += entry->memory_size;
    }
    return total_memory;
}

// OptimizedMeshOperations implementation

void OptimizedMeshOperations::batch_transform_triangles(std::vector<OptimizedTriangle>& triangles,
                                                        const Matrix3x3& transform) {
    if (triangles.empty()) {
        return;
    }

    // Use SIMD operations for batch transformation
    simd::SIMDMatrixOps::transform_points(
        reinterpret_cast<const float*>(transform.m.data()),
        reinterpret_cast<const float*>(triangles.data()),
        reinterpret_cast<float*>(triangles.data()),
        triangles.size() * 3 * 4 // 3 vertices * 4 floats per vertex
    );

    // Recalculate normals
    for (auto& tri : triangles) {
        simd::SIMDVector3D edge1 = tri.vertices[1] - tri.vertices[0];
        simd::SIMDVector3D edge2 = tri.vertices[2] - tri.vertices[0];
        tri.normal = edge1.cross(edge2).normalized();
    }
}

double OptimizedMeshOperations::calculate_total_area(const std::vector<OptimizedTriangle>& triangles) {
    if (triangles.empty()) {
        return 0.0;
    }

    // Use SIMD operations for parallel area calculation
    simd::SIMDMemoryBuffer<float> areas_buffer(triangles.size());

    for (size_t i = 0; i < triangles.size(); ++i) {
        const auto& tri = triangles[i];
        simd::SIMDVector3D edge1 = tri.vertices[1] - tri.vertices[0];
        simd::SIMDVector3D edge2 = tri.vertices[2] - tri.vertices[0];
        simd::SIMDVector3D cross = edge1.cross(edge2);
        areas_buffer[i] = cross.length() * 0.5f;
    }

    return areas_buffer.sum();
}

size_t OptimizedMeshOperations::find_closest_triangle(const std::vector<OptimizedTriangle>& triangles,
                                                      const Point3D& point) {
    if (triangles.empty()) {
        return static_cast<size_t>(-1);
    }

    simd::SIMDPoint3D simd_point(static_cast<float>(point.x),
                                  static_cast<float>(point.y),
                                  static_cast<float>(point.z));

    size_t closest_index = 0;
    float min_distance = std::numeric_limits<float>::max();

    for (size_t i = 0; i < triangles.size(); ++i) {
        const auto& tri = triangles[i];
        simd::SIMDPoint3D centroid = tri.centroid();
        float distance = simd_point.distance_squared(centroid);

        if (distance < min_distance) {
            min_distance = distance;
            closest_index = i;
        }
    }

    return closest_index;
}

void OptimizedMeshOperations::optimize_triangle_order(std::vector<OptimizedTriangle>& triangles) {
    if (triangles.size() < 2) {
        return;
    }

    // Simple spatial sorting for better cache locality
    std::sort(triangles.begin(), triangles.end(),
              [](const OptimizedTriangle& a, const OptimizedTriangle& b) {
                  simd::SIMDPoint3D centroid_a = a.centroid();
                  simd::SIMDPoint3D centroid_b = b.centroid();

                  // Morton code ordering would be better, but this is simpler
                  if (centroid_a.z != centroid_b.z) return centroid_a.z < centroid_b.z;
                  if (centroid_a.y != centroid_b.y) return centroid_a.y < centroid_b.y;
                  return centroid_a.x < centroid_b.x;
              });
}

size_t OptimizedMeshOperations::remove_degenerate_triangles(std::vector<OptimizedTriangle>& triangles) {
    size_t original_size = triangles.size();
    const float min_area = 1e-10f;

    // Use erase-remove idiom
    auto new_end = std::remove_if(triangles.begin(), triangles.end(),
                                 [min_area](const OptimizedTriangle& tri) {
                                     return tri.area < min_area;
                                 });

    triangles.erase(new_end, triangles.end());

    return original_size - triangles.size();
}

size_t OptimizedMeshOperations::merge_nearby_vertices(std::vector<OptimizedTriangle>& triangles,
                                                      double distance_threshold) {
    if (triangles.empty()) {
        return 0;
    }

    size_t merges_performed = 0;
    float threshold_sq = static_cast<float>(distance_threshold * distance_threshold);

    // Simple implementation - in practice, you'd use a spatial hash grid
    for (size_t i = 0; i < triangles.size(); ++i) {
        for (int j = 0; j < 3; ++j) {
            for (size_t k = i + 1; k < triangles.size(); ++k) {
                for (int l = 0; l < 3; ++l) {
                    float distance_sq = triangles[i].vertices[j].distance_squared(triangles[k].vertices[l]);
                    if (distance_sq < threshold_sq) {
                        // Merge vertices
                        triangles[k].vertices[l] = triangles[i].vertices[j];
                        merges_performed++;
                    }
                }
            }
        }
    }

    return merges_performed;
}

// OptimizedMeshLoader implementation

std::unique_ptr<OptimizedMesh> OptimizedMeshLoader::load(const std::string& filename) {
    // Determine file type by extension
    std::string ext = filename.substr(filename.find_last_of('.') + 1);
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

    if (ext == "stl") {
        return load_stl(filename);
    } else if (ext == "obj") {
        return load_obj(filename);
    } else if (ext == "3mf") {
        return load_3mf(filename);
    } else {
        Logger::instance().error("Unsupported file format: {}", ext);
        return nullptr;
    }
}

std::unique_ptr<OptimizedMesh> OptimizedMeshLoader::load_from_buffer(const void* buffer, size_t size) {
    // This would implement loading from memory buffer
    // For now, return nullptr
    Logger::instance().warn("Buffer loading not yet implemented");
    return nullptr;
}

std::unique_ptr<OptimizedMesh> OptimizedMeshLoader::load_with_progress(const std::string& filename,
                                                                      ProgressCallback callback) {
    // This would implement loading with progress reporting
    // For now, just use regular loading
    auto mesh = load(filename);
    if (callback && mesh) {
        callback(mesh->triangle_count(), mesh->triangle_count());
    }
    return mesh;
}

std::unique_ptr<OptimizedMesh> OptimizedMeshLoader::load_stl(const std::string& filename) {
    // This would implement STL loading with optimized memory usage
    // For now, create a simple mesh
    auto mesh = std::make_unique<OptimizedMesh>();

    // Placeholder implementation
    Logger::instance().info("Loading STL file: {}", filename);

    return mesh;
}

std::unique_ptr<OptimizedMesh> OptimizedMeshLoader::load_obj(const std::string& filename) {
    // This would implement OBJ loading with optimized memory usage
    // For now, create a simple mesh
    auto mesh = std::make_unique<OptimizedMesh>();

    // Placeholder implementation
    Logger::instance().info("Loading OBJ file: {}", filename);

    return mesh;
}

std::unique_ptr<OptimizedMesh> OptimizedMeshLoader::load_3mf(const std::string& filename) {
    // This would implement 3MF loading with optimized memory usage
    // For now, create a simple mesh
    auto mesh = std::make_unique<OptimizedMesh>();

    // Placeholder implementation
    Logger::instance().info("Loading 3MF file: {}", filename);

    return mesh;
}

} // namespace geometry
} // namespace turbo_snail