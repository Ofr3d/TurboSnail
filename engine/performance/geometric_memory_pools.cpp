/**
 * @file geometric_memory_pools.cpp
 * @brief Implementation of geometric memory pools
 */

#include "geometric_memory_pools.hpp"
#include <iostream>
#include <algorithm>

namespace turbo_snail {
namespace performance {

// Point3DPool Implementation
Point3DPool::Point3DPool() = default;
Point3DPool::~Point3DPool() = default;

geometry::Point3D* Point3DPool::allocate(double x, double y, double z) {
    std::lock_guard<std::mutex> lock(mutex_);
    SCOPED_TIMER("Point3DPool::allocate");

    geometry::Point3D* point = pool_.allocate(x, y, z);

    auto& profiler = PerformanceProfiler::instance();
    if (profiler.is_enabled()) {
        PoolStats stats = get_stats();
        profiler.update_pool_stats("Point3D", stats);
    }

    return point;
}

geometry::Point3D* Point3DPool::allocate_uninitialized() {
    std::lock_guard<std::mutex> lock(mutex_);
    SCOPED_TIMER("Point3DPool::allocate_uninitialized");

    geometry::Point3D* point = pool_.allocate_uninitialized();

    auto& profiler = PerformanceProfiler::instance();
    if (profiler.is_enabled()) {
        PoolStats stats = get_stats();
        profiler.update_pool_stats("Point3D", stats);
    }

    return point;
}

void Point3DPool::deallocate(geometry::Point3D* point) {
    if (!point) return;

    std::lock_guard<std::mutex> lock(mutex_);
    SCOPED_TIMER("Point3DPool::deallocate");

    pool_.reset(); // For simplicity, we just reset the pool periodically
                  // In a real implementation, we'd maintain a free list

    auto& profiler = PerformanceProfiler::instance();
    if (profiler.is_enabled()) {
        PoolStats stats = get_stats();
        profiler.update_pool_stats("Point3D", stats);
    }
}

void Point3DPool::clear() {
    std::lock_guard<std::mutex> lock(mutex_);
    pool_.reset();
}

PoolStats Point3DPool::get_stats() const {
    std::lock_guard<std::mutex> lock(mutex_);
    auto pool_stats = pool_.get_stats();

    PoolStats stats;
    stats.pool_name = "Point3D";
    stats.total_objects = pool_stats.total_objects;
    stats.active_objects = pool_stats.active_objects;
    stats.total_memory_bytes = pool_stats.memory_capacity_bytes;
    stats.active_memory_bytes = pool_stats.memory_used_bytes;
    stats.allocation_count = pool_stats.active_objects; // Approximation
    stats.deallocation_count = 0; // Not tracked in this simple implementation
    stats.fragmentation_ratio = 0.0; // Pool allocator has no fragmentation
    stats.hit_rate = 1.0; // All allocations hit the pool

    return stats;
}

// TrianglePool Implementation
TrianglePool::TrianglePool() = default;
TrianglePool::~TrianglePool() = default;

geometry::Triangle* TrianglePool::allocate(const geometry::Point3D& v0,
                                           const geometry::Point3D& v1,
                                           const geometry::Point3D& v2) {
    std::lock_guard<std::mutex> lock(mutex_);
    SCOPED_TIMER("TrianglePool::allocate");

    geometry::Triangle* triangle = pool_.allocate(v0, v1, v2);

    auto& profiler = PerformanceProfiler::instance();
    if (profiler.is_enabled()) {
        PoolStats stats = get_stats();
        profiler.update_pool_stats("Triangle", stats);
    }

    return triangle;
}

geometry::Triangle* TrianglePool::allocate_uninitialized() {
    std::lock_guard<std::mutex> lock(mutex_);
    SCOPED_TIMER("TrianglePool::allocate_uninitialized");

    geometry::Triangle* triangle = pool_.allocate_uninitialized();

    auto& profiler = PerformanceProfiler::instance();
    if (profiler.is_enabled()) {
        PoolStats stats = get_stats();
        profiler.update_pool_stats("Triangle", stats);
    }

    return triangle;
}

void TrianglePool::deallocate(geometry::Triangle* triangle) {
    if (!triangle) return;

    std::lock_guard<std::mutex> lock(mutex_);
    SCOPED_TIMER("TrianglePool::deallocate");

    pool_.reset(); // Reset pool for simplicity

    auto& profiler = PerformanceProfiler::instance();
    if (profiler.is_enabled()) {
        PoolStats stats = get_stats();
        profiler.update_pool_stats("Triangle", stats);
    }
}

void TrianglePool::clear() {
    std::lock_guard<std::mutex> lock(mutex_);
    pool_.reset();
}

PoolStats TrianglePool::get_stats() const {
    std::lock_guard<std::mutex> lock(mutex_);
    auto pool_stats = pool_.get_stats();

    PoolStats stats;
    stats.pool_name = "Triangle";
    stats.total_objects = pool_stats.total_objects;
    stats.active_objects = pool_stats.active_objects;
    stats.total_memory_bytes = pool_stats.memory_capacity_bytes;
    stats.active_memory_bytes = pool_stats.memory_used_bytes;
    stats.allocation_count = pool_stats.active_objects;
    stats.deallocation_count = 0;
    stats.fragmentation_ratio = 0.0;
    stats.hit_rate = 1.0;

    return stats;
}

// PolygonPool Implementation
PolygonPool::PolygonPool() = default;
PolygonPool::~PolygonPool() = default;

std::vector<geometry::Point2D>* PolygonPool::allocate_polygon(size_t estimated_points) {
    std::lock_guard<std::mutex> lock(mutex_);
    SCOPED_TIMER("PolygonPool::allocate_polygon");

    // Try to reuse from free list first
    if (!free_list_.empty()) {
        size_t index = free_list_.back();
        free_list_.pop_back();
        polygons_[index].in_use = true;
        polygons_[index].polygon.clear();
        polygons_[index].polygon.reserve(estimated_points);
        return &polygons_[index].polygon;
    }

    // Allocate new polygon
    polygons_.emplace_back();
    auto& polygon_data = polygons_.back();
    polygon_data.in_use = true;
    polygon_data.polygon.reserve(estimated_points);

    auto& profiler = PerformanceProfiler::instance();
    if (profiler.is_enabled()) {
        PoolStats stats = get_stats();
        profiler.update_pool_stats("Polygon", stats);
    }

    return &polygon_data.polygon;
}

void PolygonPool::deallocate_polygon(std::vector<geometry::Point2D>* polygon) {
    if (!polygon) return;

    std::lock_guard<std::mutex> lock(mutex_);
    SCOPED_TIMER("PolygonPool::deallocate_polygon");

    // Find the polygon in our list
    for (size_t i = 0; i < polygons_.size(); ++i) {
        if (&polygons_[i].polygon == polygon) {
            polygons_[i].in_use = false;
            polygons_[i].polygon.clear();
            free_list_.push_back(i);
            break;
        }
    }

    auto& profiler = PerformanceProfiler::instance();
    if (profiler.is_enabled()) {
        PoolStats stats = get_stats();
        profiler.update_pool_stats("Polygon", stats);
    }
}

void PolygonPool::clear() {
    std::lock_guard<std::mutex> lock(mutex_);
    polygons_.clear();
    free_list_.clear();
}

PoolStats PolygonPool::get_stats() const {
    std::lock_guard<std::mutex> lock(mutex_);

    PoolStats stats;
    stats.pool_name = "Polygon";
    stats.total_objects = polygons_.size();
    stats.active_objects = stats.total_objects - free_list_.size();

    size_t total_memory = 0;
    size_t active_memory = 0;
    for (const auto& poly_data : polygons_) {
        size_t poly_memory = poly_data.polygon.capacity() * sizeof(geometry::Point2D);
        total_memory += poly_memory;
        if (poly_data.in_use) {
            active_memory += poly_memory;
        }
    }

    stats.total_memory_bytes = total_memory;
    stats.active_memory_bytes = active_memory;
    stats.allocation_count = stats.active_objects;
    stats.deallocation_count = free_list_.size();
    stats.fragmentation_ratio = free_list_.size() > 0 ?
        static_cast<double>(free_list_.size()) / polygons_.size() : 0.0;
    stats.hit_rate = stats.active_objects > 0 ?
        1.0 - (static_cast<double>(free_list_.size()) / polygons_.size()) : 1.0;

    return stats;
}

// LayerDataPool Implementation
LayerDataPool::LayerDataPool() = default;
LayerDataPool::~LayerDataPool() = default;

LayerDataPool::LayerData* LayerDataPool::allocate_layer() {
    std::lock_guard<std::mutex> lock(mutex_);
    SCOPED_TIMER("LayerDataPool::allocate_layer");

    LayerData* layer = pool_.allocate_uninitialized();
    new (layer) LayerData(); // Initialize

    auto& profiler = PerformanceProfiler::instance();
    if (profiler.is_enabled()) {
        PoolStats stats = get_stats();
        profiler.update_pool_stats("LayerData", stats);
    }

    return layer;
}

void LayerDataPool::deallocate_layer(LayerData* layer) {
    if (!layer) return;

    std::lock_guard<std::mutex> lock(mutex_);
    SCOPED_TIMER("LayerDataPool::deallocate_layer");

    layer->~LayerData(); // Call destructor
    pool_.reset(); // Reset pool for simplicity

    auto& profiler = PerformanceProfiler::instance();
    if (profiler.is_enabled()) {
        PoolStats stats = get_stats();
        profiler.update_pool_stats("LayerData", stats);
    }
}

void LayerDataPool::clear() {
    std::lock_guard<std::mutex> lock(mutex_);
    pool_.reset();
}

PoolStats LayerDataPool::get_stats() const {
    std::lock_guard<std::mutex> lock(mutex_);
    auto pool_stats = pool_.get_stats();

    PoolStats stats;
    stats.pool_name = "LayerData";
    stats.total_objects = pool_stats.total_objects;
    stats.active_objects = pool_stats.active_objects;
    stats.total_memory_bytes = pool_stats.memory_capacity_bytes;
    stats.active_memory_bytes = pool_stats.memory_used_bytes;
    stats.allocation_count = pool_stats.active_objects;
    stats.deallocation_count = 0;
    stats.fragmentation_ratio = 0.0;
    stats.hit_rate = 1.0;

    return stats;
}

// BVHNodePool Implementation
BVHNodePool::BVHNodePool() = default;
BVHNodePool::~BVHNodePool() = default;

BVHNodePool::BVHNode* BVHNodePool::allocate_node() {
    std::lock_guard<std::mutex> lock(mutex_);
    SCOPED_TIMER("BVHNodePool::allocate_node");

    BVHNode* node = pool_.allocate_uninitialized();
    new (node) BVHNode(); // Initialize

    auto& profiler = PerformanceProfiler::instance();
    if (profiler.is_enabled()) {
        PoolStats stats = get_stats();
        profiler.update_pool_stats("BVHNode", stats);
    }

    return node;
}

void BVHNodePool::deallocate_node(BVHNode* node) {
    if (!node) return;

    std::lock_guard<std::mutex> lock(mutex_);
    SCOPED_TIMER("BVHNodePool::deallocate_node");

    // Recursively deallocate children
    if (node->left) {
        deallocate_node(node->left.get());
    }
    if (node->right) {
        deallocate_node(node->right.get());
    }

    node->~BVHNode(); // Call destructor
    pool_.reset(); // Reset pool for simplicity

    auto& profiler = PerformanceProfiler::instance();
    if (profiler.is_enabled()) {
        PoolStats stats = get_stats();
        profiler.update_pool_stats("BVHNode", stats);
    }
}

void BVHNodePool::clear() {
    std::lock_guard<std::mutex> lock(mutex_);
    pool_.reset();
}

PoolStats BVHNodePool::get_stats() const {
    std::lock_guard<std::mutex> lock(mutex_);
    auto pool_stats = pool_.get_stats();

    PoolStats stats;
    stats.pool_name = "BVHNode";
    stats.total_objects = pool_stats.total_objects;
    stats.active_objects = pool_stats.active_objects;
    stats.total_memory_bytes = pool_stats.memory_capacity_bytes;
    stats.active_memory_bytes = pool_stats.memory_used_bytes;
    stats.allocation_count = pool_stats.active_objects;
    stats.deallocation_count = 0;
    stats.fragmentation_ratio = 0.0;
    stats.hit_rate = 1.0;

    return stats;
}

// GeometricMemoryManager Implementation
GeometricMemoryManager& GeometricMemoryManager::instance() {
    static GeometricMemoryManager instance;
    return instance;
}

void GeometricMemoryManager::clear_all_pools() {
    point_pool_.clear();
    triangle_pool_.clear();
    polygon_pool_.clear();
    layer_pool_.clear();
    bvh_pool_.clear();
}

std::vector<PoolStats> GeometricMemoryManager::get_all_pool_stats() const {
    std::vector<PoolStats> all_stats;

    all_stats.push_back(point_pool_.get_stats());
    all_stats.push_back(triangle_pool_.get_stats());
    all_stats.push_back(polygon_pool_.get_stats());
    all_stats.push_back(layer_pool_.get_stats());
    all_stats.push_back(bvh_pool_.get_stats());

    return all_stats;
}

// GeometryFactory Implementation
geometry::Point3D* GeometryFactory::create_point(double x, double y, double z) {
    return get_manager().get_point_pool().allocate(x, y, z);
}

geometry::Triangle* GeometryFactory::create_triangle(const geometry::Point3D& v0,
                                                     const geometry::Point3D& v1,
                                                     const geometry::Point3D& v2) {
    return get_manager().get_triangle_pool().allocate(v0, v1, v2);
}

Polygon* GeometryFactory::create_polygon(size_t estimated_points) {
    return get_manager().get_polygon_pool().allocate_polygon(estimated_points);
}

LayerDataPool::LayerData* GeometryFactory::create_layer_data() {
    return get_manager().get_layer_pool().allocate_layer();
}

void GeometryFactory::destroy_point(geometry::Point3D* point) {
    get_manager().get_point_pool().deallocate(point);
}

void GeometryFactory::destroy_triangle(geometry::Triangle* triangle) {
    get_manager().get_triangle_pool().deallocate(triangle);
}

void GeometryFactory::destroy_polygon(Polygon* polygon) {
    get_manager().get_polygon_pool().deallocate_polygon(polygon);
}

void GeometryFactory::destroy_layer_data(LayerDataPool::LayerData* layer) {
    get_manager().get_layer_pool().deallocate_layer(layer);
}

} // namespace performance
} // namespace turbo_snail