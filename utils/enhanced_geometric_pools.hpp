/**
 * @file enhanced_geometric_pools.hpp
 * @brief Enhanced geometric memory pools with proper leak detection and RAII management
 *
 * This implementation fixes memory leaks in the original geometric pools by providing
 * proper individual deallocation, leak tracking, and thread-safe operations.
 */

#pragma once

#include "memory_leak_detector.hpp"
#include "../engine/geometry/geometry_types.hpp"
#include "../utils/memory_pool.hpp"
#include "../engine/performance/performance_profiler.hpp"
#include <vector>
#include <memory>
#include <unordered_map>
#include <mutex>
#include <stack>

namespace turbo_snail {
namespace enhanced_pools {

/**
 * @brief Enhanced memory pool with individual deallocation support
 */
template<typename T, size_t InitialSize = 8192, size_t GrowthFactor = 2>
class EnhancedMemoryPool {
public:
    EnhancedMemoryPool(const std::string& pool_name = "unnamed_pool")
        : pool_name_(pool_name), total_allocated_(0), total_deallocated_(0) {
        enable_leak_tracking();
    }

    ~EnhancedMemoryPool() {
        cleanup_all_allocations();
    }

    // Delete copy operations
    EnhancedMemoryPool(const EnhancedMemoryPool&) = delete;
    EnhancedMemoryPool& operator=(const EnhancedMemoryPool&) = delete;

    /**
     * @brief Allocate an object with constructor arguments
     */
    template<typename... Args>
    T* allocate(Args&&... args) {
        std::lock_guard<std::mutex> lock(mutex_);

        // Try to get from free list first
        if (!free_list_.empty()) {
            T* obj = free_list_.top();
            free_list_.pop();
            new(obj) T(std::forward<Args>(args)...); // Reconstruct in place
            active_allocations_[obj] = AllocationInfo(obj);
            total_allocated_++;
            return obj;
        }

        // Otherwise allocate from underlying pool
        T* obj = pool_.allocate(std::forward<Args>(args)...);
        active_allocations_[obj] = AllocationInfo(obj);
        total_allocated_++;

        if (leak_tracking_enabled_) {
            memory::MemoryLeakDetector::instance().track_allocation(
                static_cast<void*>(obj), sizeof(T), __FILE__, __LINE__, __FUNCTION__,
                pool_name_ + "::" + typeid(T).name());
        }

        return obj;
    }

    /**
     * @brief Allocate an uninitialized object
     */
    T* allocate_uninitialized() {
        std::lock_guard<std::mutex> lock(mutex_);

        // Try to get from free list first
        if (!free_list_.empty()) {
            T* obj = free_list_.top();
            free_list_.pop();
            new(obj) T(); // Default construct in place
            active_allocations_[obj] = AllocationInfo(obj);
            total_allocated_++;
            return obj;
        }

        // Otherwise allocate from underlying pool
        T* obj = pool_.allocate_uninitialized();
        active_allocations_[obj] = AllocationInfo(obj);
        total_allocated_++;

        if (leak_tracking_enabled_) {
            memory::MemoryLeakDetector::instance().track_allocation(
                static_cast<void*>(obj), sizeof(T), __FILE__, __LINE__, __FUNCTION__,
                pool_name_ + "::" + typeid(T).name());
        }

        return obj;
    }

    /**
     * @brief Deallocate an individual object (returns to free list)
     */
    void deallocate(T* ptr) {
        if (!ptr) return;

        std::lock_guard<std::mutex> lock(mutex_);

        auto it = active_allocations_.find(ptr);
        if (it == active_allocations_.end()) {
            // Unknown pointer - this might be a double free or invalid pointer
            return;
        }

        // Call destructor
        ptr->~T();

        // Add to free list
        free_list_.push(ptr);
        active_allocations_.erase(it);
        total_deallocated_++;

        if (leak_tracking_enabled_) {
            memory::MemoryLeakDetector::instance().track_deallocation(
                static_cast<void*>(ptr), __FILE__, __LINE__, __FUNCTION__);
        }
    }

    /**
     * @brief Clear all allocations and reset pool
     */
    void clear() {
        std::lock_guard<std::mutex> lock(mutex_);
        cleanup_all_allocations();
        pool_.reset();
    }

    /**
     * @brief Get detailed pool statistics
     */
    struct EnhancedPoolStats {
        size_t total_objects;
        size_t active_objects;
        size_t free_objects;
        size_t total_allocated;
        size_t total_deallocated;
        size_t memory_used_bytes;
        size_t memory_capacity_bytes;
        double efficiency_ratio;
        std::string pool_name;
    };

    EnhancedPoolStats get_stats() const {
        std::lock_guard<std::mutex> lock(mutex_);

        auto basic_stats = pool_.get_stats();
        EnhancedPoolStats stats;
        stats.total_objects = basic_stats.total_objects;
        stats.active_objects = active_allocations_.size();
        stats.free_objects = free_list_.size();
        stats.total_allocated = total_allocated_;
        stats.total_deallocated = total_deallocated_;
        stats.memory_used_bytes = basic_stats.memory_used_bytes;
        stats.memory_capacity_bytes = basic_stats.memory_capacity_bytes;
        stats.pool_name = pool_name_;

        // Calculate efficiency ratio (how well we're reusing memory)
        if (total_allocated_ > 0) {
            stats.efficiency_ratio = static_cast<double>(total_deallocated_) / total_allocated_;
        } else {
            stats.efficiency_ratio = 1.0;
        }

        return stats;
    }

    /**
     * @brief Check for memory leaks in this pool
     */
    bool has_leaks() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return !active_allocations_.empty();
    }

    /**
     * @brief Get information about leaked allocations
     */
    std::vector<void*> get_leaked_allocations() const {
        std::lock_guard<std::mutex> lock(mutex_);
        std::vector<void*> leaks;
        for (const auto& pair : active_allocations_) {
            leaks.push_back(static_cast<void*>(pair.first));
        }
        return leaks;
    }

    /**
     * @brief Enable or disable leak tracking
     */
    void enable_leak_tracking(bool enable = true) {
        leak_tracking_enabled_ = enable;
    }

private:
    struct AllocationInfo {
        T* pointer;
        std::chrono::steady_clock::time_point allocation_time;

        explicit AllocationInfo(T* ptr) : pointer(ptr),
            allocation_time(std::chrono::steady_clock::now()) {}
    };

    void cleanup_all_allocations() {
        // Destruct all active allocations
        for (auto& pair : active_allocations_) {
            pair.first->~T();
            if (leak_tracking_enabled_) {
                memory::MemoryLeakDetector::instance().track_deallocation(
                    static_cast<void*>(pair.first), __FILE__, __LINE__, __FUNCTION__);
            }
        }

        // Clear all tracking
        active_allocations_.clear();

        // Clear free list (memory will be freed when underlying pool is destroyed)
        while (!free_list_.empty()) {
            free_list_.pop();
        }
    }

    std::string pool_name_;
    utils::MemoryPool<T, InitialSize, GrowthFactor> pool_;
    std::unordered_map<T*, AllocationInfo> active_allocations_;
    std::stack<T*> free_list_;
    mutable std::mutex mutex_;
    size_t total_allocated_;
    size_t total_deallocated_;
    bool leak_tracking_enabled_;
};

/**
 * @brief Enhanced Point3D pool with proper leak detection
 */
class EnhancedPoint3DPool {
public:
    static constexpr size_t INITIAL_SIZE = 16384;  // 16K points initial
    static constexpr size_t GROWTH_FACTOR = 2;

    EnhancedPoint3DPool() : pool_("Point3DPool") {}

    geometry::Point3D* allocate(double x, double y, double z) {
        SCOPED_TIMER("EnhancedPoint3DPool::allocate");
        return pool_.allocate(x, y, z);
    }

    geometry::Point3D* allocate_uninitialized() {
        SCOPED_TIMER("EnhancedPoint3DPool::allocate_uninitialized");
        return pool_.allocate_uninitialized();
    }

    void deallocate(geometry::Point3D* point) {
        if (!point) return;
        SCOPED_TIMER("EnhancedPoint3DPool::deallocate");
        pool_.deallocate(point);
    }

    void clear() {
        pool_.clear();
    }

    auto get_stats() const { return pool_.get_stats(); }
    bool has_leaks() const { return pool_.has_leaks(); }

private:
    EnhancedMemoryPool<geometry::Point3D, INITIAL_SIZE, GROWTH_FACTOR> pool_;
};

/**
 * @brief Enhanced Triangle pool with proper leak detection
 */
class EnhancedTrianglePool {
public:
    static constexpr size_t INITIAL_SIZE = 8192;  // 8K triangles initial
    static constexpr size_t GROWTH_FACTOR = 2;

    EnhancedTrianglePool() : pool_("TrianglePool") {}

    geometry::Triangle* allocate(const geometry::Point3D& v0, const geometry::Point3D& v1, const geometry::Point3D& v2) {
        SCOPED_TIMER("EnhancedTrianglePool::allocate");
        return pool_.allocate(v0, v1, v2);
    }

    geometry::Triangle* allocate_uninitialized() {
        SCOPED_TIMER("EnhancedTrianglePool::allocate_uninitialized");
        return pool_.allocate_uninitialized();
    }

    void deallocate(geometry::Triangle* triangle) {
        if (!triangle) return;
        SCOPED_TIMER("EnhancedTrianglePool::deallocate");
        pool_.deallocate(triangle);
    }

    void clear() {
        pool_.clear();
    }

    auto get_stats() const { return pool_.get_stats(); }
    bool has_leaks() const { return pool_.has_leaks(); }

private:
    EnhancedMemoryPool<geometry::Triangle, INITIAL_SIZE, GROWTH_FACTOR> pool_;
};

/**
 * @brief Enhanced Polygon pool with proper memory management
 */
class EnhancedPolygonPool {
public:
    static constexpr size_t INITIAL_SIZE = 1024;  // 1K polygons initial

    EnhancedPolygonPool() : pool_("PolygonPool") {}

    std::vector<geometry::Point2D>* allocate_polygon(size_t estimated_points = 0) {
        SCOPED_TIMER("EnhancedPolygonPool::allocate_polygon");
        auto polygon = pool_.allocate();
        if (estimated_points > 0) {
            polygon->reserve(estimated_points);
        }
        return polygon;
    }

    void deallocate_polygon(std::vector<geometry::Point2D>* polygon) {
        if (!polygon) return;
        SCOPED_TIMER("EnhancedPolygonPool::deallocate_polygon");
        polygon->clear();
        pool_.deallocate(polygon);
    }

    void clear() {
        pool_.clear();
    }

    auto get_stats() const { return pool_.get_stats(); }
    bool has_leaks() const { return pool_.has_leaks(); }

private:
    EnhancedMemoryPool<std::vector<geometry::Point2D>, INITIAL_SIZE, 2> pool_;
};

/**
 * @brief Enhanced LayerData pool with proper cleanup
 */
class EnhancedLayerDataPool {
public:
    static constexpr size_t INITIAL_SIZE = 512;  // 512 layer data objects initial

    EnhancedLayerDataPool() : pool_("LayerDataPool") {}

    LayerDataPool::LayerData* allocate_layer() {
        SCOPED_TIMER("EnhancedLayerDataPool::allocate_layer");
        return pool_.allocate();
    }

    void deallocate_layer(LayerDataPool::LayerData* layer) {
        if (!layer) return;
        SCOPED_TIMER("EnhancedLayerDataPool::deallocate_layer");
        pool_.deallocate(layer);
    }

    void clear() {
        pool_.clear();
    }

    auto get_stats() const { return pool_.get_stats(); }
    bool has_leaks() const { return pool_.has_leaks(); }

private:
    EnhancedMemoryPool<LayerDataPool::LayerData, INITIAL_SIZE, 2> pool_;
};

/**
 * @brief Enhanced BVHNode pool with recursive cleanup
 */
class EnhancedBVHNodePool {
public:
    static constexpr size_t INITIAL_SIZE = 2048;  // 2K BVH nodes initial

    EnhancedBVHNodePool() : pool_("BVHNodePool") {}

    BVHNodePool::BVHNode* allocate_node() {
        SCOPED_TIMER("EnhancedBVHNodePool::allocate_node");
        return pool_.allocate();
    }

    void deallocate_node(BVHNodePool::BVHNode* node) {
        if (!node) return;
        SCOPED_TIMER("EnhancedBVHNodePool::deallocate_node");

        // Recursively deallocate children first
        if (node->left) {
            deallocate_node(node->left.get());
        }
        if (node->right) {
            deallocate_node(node->right.get());
        }

        pool_.deallocate(node);
    }

    void clear() {
        pool_.clear();
    }

    auto get_stats() const { return pool_.get_stats(); }
    bool has_leaks() const { return pool_.has_leaks(); }

private:
    EnhancedMemoryPool<BVHNodePool::BVHNode, INITIAL_SIZE, 2> pool_;
};

/**
 * @brief Enhanced geometric memory manager that coordinates all pools
 */
class EnhancedGeometricMemoryManager {
public:
    static EnhancedGeometricMemoryManager& instance() {
        static EnhancedGeometricMemoryManager instance;
        return instance;
    }

    EnhancedPoint3DPool& get_point_pool() { return point_pool_; }
    EnhancedTrianglePool& get_triangle_pool() { return triangle_pool_; }
    EnhancedPolygonPool& get_polygon_pool() { return polygon_pool_; }
    EnhancedLayerDataPool& get_layer_pool() { return layer_pool_; }
    EnhancedBVHNodePool& get_bvh_pool() { return bvh_pool_; }

    /**
     * @brief Clear all pools and check for leaks
     */
    void clear_all_pools() {
        std::cout << "Clearing all geometric memory pools..." << std::endl;

        if (point_pool_.has_leaks()) {
            std::cout << "WARNING: Point3D pool has " << point_pool_.get_stats().active_objects << " leaked objects" << std::endl;
        }
        if (triangle_pool_.has_leaks()) {
            std::cout << "WARNING: Triangle pool has " << triangle_pool_.get_stats().active_objects << " leaked objects" << std::endl;
        }
        if (polygon_pool_.has_leaks()) {
            std::cout << "WARNING: Polygon pool has " << polygon_pool_.get_stats().active_objects << " leaked objects" << std::endl;
        }
        if (layer_pool_.has_leaks()) {
            std::cout << "WARNING: LayerData pool has " << layer_pool_.get_stats().active_objects << " leaked objects" << std::endl;
        }
        if (bvh_pool_.has_leaks()) {
            std::cout << "WARNING: BVHNode pool has " << bvh_pool_.get_stats().active_objects << " leaked objects" << std::endl;
        }

        point_pool_.clear();
        triangle_pool_.clear();
        polygon_pool_.clear();
        layer_pool_.clear();
        bvh_pool_.clear();
    }

    /**
     * @brief Generate comprehensive memory report
     */
    std::string generate_memory_report() const {
        std::ostringstream report;
        report << "=== Enhanced Geometric Memory Manager Report ===\n\n";

        auto point_stats = point_pool_.get_stats();
        auto triangle_stats = triangle_pool_.get_stats();
        auto polygon_stats = polygon_pool_.get_stats();
        auto layer_stats = layer_pool_.get_stats();
        auto bvh_stats = bvh_pool_.get_stats();

        report << "Point3D Pool:\n";
        report << "  Active objects: " << point_stats.active_objects << "\n";
        report << "  Free objects: " << point_stats.free_objects << "\n";
        report << "  Total allocated: " << point_stats.total_allocated << "\n";
        report << "  Total deallocated: " << point_stats.total_deallocated << "\n";
        report << "  Memory used: " << point_stats.memory_used_bytes / 1024 << " KB\n";
        report << "  Efficiency: " << (point_stats.efficiency_ratio * 100) << "%\n";
        report << "  Has leaks: " << (point_pool_.has_leaks() ? "YES" : "NO") << "\n\n";

        report << "Triangle Pool:\n";
        report << "  Active objects: " << triangle_stats.active_objects << "\n";
        report << "  Free objects: " << triangle_stats.free_objects << "\n";
        report << "  Total allocated: " << triangle_stats.total_allocated << "\n";
        report << "  Total deallocated: " << triangle_stats.total_deallocated << "\n";
        report << "  Memory used: " << triangle_stats.memory_used_bytes / 1024 << " KB\n";
        report << "  Efficiency: " << (triangle_stats.efficiency_ratio * 100) << "%\n";
        report << "  Has leaks: " << (triangle_pool_.has_leaks() ? "YES" : "NO") << "\n\n";

        report << "Polygon Pool:\n";
        report << "  Active objects: " << polygon_stats.active_objects << "\n";
        report << "  Free objects: " << polygon_stats.free_objects << "\n";
        report << "  Total allocated: " << polygon_stats.total_allocated << "\n";
        report << "  Total deallocated: " << polygon_stats.total_deallocated << "\n";
        report << "  Memory used: " << polygon_stats.memory_used_bytes / 1024 << " KB\n";
        report << "  Efficiency: " << (polygon_stats.efficiency_ratio * 100) << "%\n";
        report << "  Has leaks: " << (polygon_pool_.has_leaks() ? "YES" : "NO") << "\n\n";

        report << "LayerData Pool:\n";
        report << "  Active objects: " << layer_stats.active_objects << "\n";
        report << "  Free objects: " << layer_stats.free_objects << "\n";
        report << "  Total allocated: " << layer_stats.total_allocated << "\n";
        report << "  Total deallocated: " << layer_stats.total_deallocated << "\n";
        report << "  Memory used: " << layer_stats.memory_used_bytes / 1024 << " KB\n";
        report << "  Efficiency: " << (layer_stats.efficiency_ratio * 100) << "%\n";
        report << "  Has leaks: " << (layer_pool_.has_leaks() ? "YES" : "NO") << "\n\n";

        report << "BVHNode Pool:\n";
        report << "  Active objects: " << bvh_stats.active_objects << "\n";
        report << "  Free objects: " << bvh_stats.free_objects << "\n";
        report << "  Total allocated: " << bvh_stats.total_allocated << "\n";
        report << "  Total deallocated: " << bvh_stats.total_deallocated << "\n";
        report << "  Memory used: " << bvh_stats.memory_used_bytes / 1024 << " KB\n";
        report << "  Efficiency: " << (bvh_stats.efficiency_ratio * 100) << "%\n";
        report << "  Has leaks: " << (bvh_pool_.has_leaks() ? "YES" : "NO") << "\n";

        return report.str();
    }

    /**
     * @brief Force cleanup of all pools
     */
    void force_cleanup() {
        clear_all_pools();
    }

    /**
     * @brief Check if any pool has memory leaks
     */
    bool has_memory_leaks() const {
        return point_pool_.has_leaks() || triangle_pool_.has_leaks() ||
               polygon_pool_.has_leaks() || layer_pool_.has_leaks() ||
               bvh_pool_.has_leaks();
    }

private:
    EnhancedPoint3DPool point_pool_;
    EnhancedTrianglePool triangle_pool_;
    EnhancedPolygonPool polygon_pool_;
    EnhancedLayerDataPool layer_pool_;
    EnhancedBVHNodePool bvh_pool_;
};

/**
 * @brief RAII wrappers for geometric objects with automatic pool management
 */
template<typename PoolType, typename ObjectType>
class ScopedGeometricObject {
public:
    template<typename... Args>
    ScopedGeometricObject(PoolType& pool, Args&&... args)
        : pool_(pool), object_(pool.allocate(std::forward<Args>(args)...)) {}

    ~ScopedGeometricObject() {
        if (object_) {
            pool_.deallocate(object_);
        }
    }

    ObjectType* get() const { return object_; }
    ObjectType* operator->() const { return object_; }
    ObjectType& operator*() const { return *object_; }

    // Delete copy operations
    ScopedGeometricObject(const ScopedGeometricObject&) = delete;
    ScopedGeometricObject& operator=(const ScopedGeometricObject&) = delete;

    // Allow move operations
    ScopedGeometricObject(ScopedGeometricObject&& other) noexcept
        : pool_(other.pool_), object_(other.object_) {
        other.object_ = nullptr;
    }

    ScopedGeometricObject& operator=(ScopedGeometricObject&& other) noexcept {
        if (this != &other) {
            if (object_) {
                pool_.deallocate(object_);
            }
            pool_ = other.pool_;
            object_ = other.object_;
            other.object_ = nullptr;
        }
        return *this;
    }

    ObjectType* release() {
        ObjectType* temp = object_;
        object_ = nullptr;
        return temp;
    }

private:
    PoolType& pool_;
    ObjectType* object_;
};

// Convenience type aliases
using ScopedPoint3D = ScopedGeometricObject<EnhancedPoint3DPool, geometry::Point3D>;
using ScopedTriangle = ScopedGeometricObject<EnhancedTrianglePool, geometry::Triangle>;
using ScopedPolygon = ScopedGeometricObject<EnhancedPolygonPool, std::vector<geometry::Point2D>>;
using ScopedLayerData = ScopedGeometricObject<EnhancedLayerDataPool, LayerDataPool::LayerData>;
using ScopedBVHNode = ScopedGeometricObject<EnhancedBVHNodePool, BVHNodePool::BVHNode>;

} // namespace enhanced_pools
} // namespace turbo_snail