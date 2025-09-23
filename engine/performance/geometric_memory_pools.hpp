/**
 * @file geometric_memory_pools.hpp
 * @brief Specialized memory pools for geometric data structures
 *
 * Provides optimized memory allocation for frequently used geometric objects
 * like triangles, points, polygons, and mesh data structures.
 */

#pragma once

#include "../performance/performance_profiler.hpp"
#include "../geometry/geometry_types.hpp"
#include <vector>
#include <memory>
#include <array>
#include <unordered_map>
#include <mutex>

namespace turbo_snail {
namespace performance {

/**
 * @brief Specialized memory pool for Point3D objects
 */
class Point3DPool {
public:
    static constexpr size_t INITIAL_SIZE = 16384;  // 16K points initial
    static constexpr size_t GROWTH_FACTOR = 2;

    Point3DPool();
    ~Point3DPool();

    /**
     * @brief Allocate a Point3D with coordinates
     */
    geometry::Point3D* allocate(double x, double y, double z);

    /**
     * @brief Allocate an uninitialized Point3D
     */
    geometry::Point3D* allocate_uninitialized();

    /**
     * @brief Deallocate a Point3D (returns to pool)
     */
    void deallocate(geometry::Point3D* point);

    /**
     * @brief Clear all allocations and reset pool
     */
    void clear();

    /**
     * @brief Get pool statistics
     */
    PoolStats get_stats() const;

private:
    utils::MemoryPool<geometry::Point3D, INITIAL_SIZE, GROWTH_FACTOR> pool_;
    mutable std::mutex mutex_;
};

/**
 * @brief Specialized memory pool for Triangle objects
 */
class TrianglePool {
public:
    static constexpr size_t INITIAL_SIZE = 8192;  // 8K triangles initial
    static constexpr size_t GROWTH_FACTOR = 2;

    TrianglePool();
    ~TrianglePool();

    /**
     * @brief Allocate a Triangle with three vertices
     */
    geometry::Triangle* allocate(const geometry::Point3D& v0, const geometry::Point3D& v1, const geometry::Point3D& v2);

    /**
     * @brief Allocate an uninitialized Triangle
     */
    geometry::Triangle* allocate_uninitialized();

    /**
     * @brief Deallocate a Triangle (returns to pool)
     */
    void deallocate(geometry::Triangle* triangle);

    /**
     * @brief Clear all allocations and reset pool
     */
    void clear();

    /**
     * @brief Get pool statistics
     */
    PoolStats get_stats() const;

private:
    utils::MemoryPool<geometry::Triangle, INITIAL_SIZE, GROWTH_FACTOR> pool_;
    mutable std::mutex mutex_;
};

/**
 * @brief Memory pool for 2D polygons (vectors of Point2D)
 */
class PolygonPool {
public:
    static constexpr size_t INITIAL_SIZE = 1024;  // 1K polygons initial
    static constexpr size_t GROWTH_FACTOR = 2;

    PolygonPool();
    ~PolygonPool();

    /**
     * @brief Allocate a polygon with estimated point count
     */
    std::vector<geometry::Point2D>* allocate_polygon(size_t estimated_points = 10);

    /**
     * @brief Deallocate a polygon
     */
    void deallocate_polygon(std::vector<geometry::Point2D>* polygon);

    /**
     * @brief Clear all allocations and reset pool
     */
    void clear();

    /**
     * @brief Get pool statistics
     */
    PoolStats get_stats() const;

private:
    struct PolygonWithCapacity {
        std::vector<geometry::Point2D> polygon;
        bool in_use = false;
    };

    std::vector<PolygonWithCapacity> polygons_;
    std::vector<size_t> free_list_;
    mutable std::mutex mutex_;
};

/**
 * @brief Memory pool for mesh layer data
 */
class LayerDataPool {
public:
    static constexpr size_t INITIAL_SIZE = 256;  // 256 layers initial
    static constexpr size_t GROWTH_FACTOR = 2;

    LayerDataPool();
    ~LayerDataPool();

    /**
     * @brief Layer data structure
     */
    struct LayerData {
        double z_height;
        std::vector<geometry::Point2D> contour_points;
        std::vector<geometry::LineSegment2D> segments;
        std::vector<std::vector<geometry::Point2D>> polygons;
        size_t triangle_count = 0;
        double processing_time_ms = 0.0;
        bool is_cached = false;
    };

    /**
     * @brief Allocate layer data
     */
    LayerData* allocate_layer();

    /**
     * @brief Deallocate layer data
     */
    void deallocate_layer(LayerData* layer);

    /**
     * @brief Clear all allocations and reset pool
     */
    void clear();

    /**
     * @brief Get pool statistics
     */
    PoolStats get_stats() const;

private:
    utils::MemoryPool<LayerData, INITIAL_SIZE, GROWTH_FACTOR> pool_;
    mutable std::mutex mutex_;
};

/**
 * @brief BVH node memory pool for spatial acceleration structures
 */
class BVHNodePool {
public:
    static constexpr size_t INITIAL_SIZE = 4096;  // 4K nodes initial
    static constexpr size_t GROWTH_FACTOR = 2;

    /**
     * @brief BVH node structure
     */
    struct BVHNode {
        geometry::BoundingBox bounds;
        std::vector<size_t> triangle_indices;
        std::unique_ptr<BVHNode> left;
        std::unique_ptr<BVHNode> right;
        bool is_leaf = false;
        size_t depth = 0;
    };

    BVHNodePool();
    ~BVHNodePool();

    /**
     * @brief Allocate a BVH node
     */
    BVHNode* allocate_node();

    /**
     * @brief Deallocate a BVH node and its children
     */
    void deallocate_node(BVHNode* node);

    /**
     * @brief Clear all allocations and reset pool
     */
    void clear();

    /**
     * @brief Get pool statistics
     */
    PoolStats get_stats() const;

private:
    utils::MemoryPool<BVHNode, INITIAL_SIZE, GROWTH_FACTOR> pool_;
    mutable std::mutex mutex_;
};

/**
 * @brief Centralized geometric memory manager
 */
class GeometricMemoryManager {
public:
    /**
     * @brief Get singleton instance
     */
    static GeometricMemoryManager& instance();

    /**
     * @brief Get point pool
     */
    Point3DPool& get_point_pool() { return point_pool_; }

    /**
     * @brief Get triangle pool
     */
    TrianglePool& get_triangle_pool() { return triangle_pool_; }

    /**
     * @brief Get polygon pool
     */
    PolygonPool& get_polygon_pool() { return polygon_pool_; }

    /**
     * @brief Get layer data pool
     */
    LayerDataPool& get_layer_pool() { return layer_pool_; }

    /**
     * @brief Get BVH node pool
     */
    BVHNodePool& get_bvh_pool() { return bvh_pool_; }

    /**
     * @brief Clear all pools
     */
    void clear_all_pools();

    /**
     * @brief Get combined statistics for all pools
     */
    std::vector<PoolStats> get_all_pool_stats() const;

    /**
     * @brief Enable/disable memory tracking
     */
    void enable_memory_tracking(bool enable) { tracking_enabled_ = enable; }

private:
    GeometricMemoryManager() = default;
    ~GeometricMemoryManager() = default;

    Point3DPool point_pool_;
    TrianglePool triangle_pool_;
    PolygonPool polygon_pool_;
    LayerDataPool layer_pool_;
    BVHNodePool bvh_pool_;

    bool tracking_enabled_ = false;
};

/**
 * @brief Custom STL allocator for geometric types
 */
template<typename T>
class GeometricAllocator {
public:
    using value_type = T;
    using pointer = T*;
    using const_pointer = const T*;
    using reference = T&;
    using const_reference = const T&;
    using size_type = std::size_t;
    using difference_type = std::ptrdiff_t;

    template<typename U>
    struct rebind {
        using other = GeometricAllocator<U>;
    };

    GeometricAllocator() noexcept = default;

    template<typename U>
    GeometricAllocator(const GeometricAllocator<U>&) noexcept {}

    pointer allocate(size_type n) {
        if (n == 0) return nullptr;

        size_t bytes_needed = n * sizeof(T);
        void* ptr = TRACK_ALLOCATION(bytes_needed, "geometric_allocator");

        if (!ptr) {
            throw std::bad_alloc();
        }

        return static_cast<pointer>(ptr);
    }

    void deallocate(pointer p, size_type n) {
        if (p) {
            size_t bytes_freed = n * sizeof(T);
            TRACK_DEALLOCATION(p, "geometric_allocator");
        }
    }

    template<typename U, typename... Args>
    void construct(U* p, Args&&... args) {
        new (p) U(std::forward<Args>(args)...);
    }

    template<typename U>
    void destroy(U* p) {
        p->~U();
    }
};

template<typename T, typename U>
bool operator==(const GeometricAllocator<T>&, const GeometricAllocator<U>&) {
    return true;
}

template<typename T, typename U>
bool operator!=(const GeometricAllocator<T>&, const GeometricAllocator<U>&) {
    return false;
}

/**
 * @brief Type aliases for geometric containers with custom allocators
 */
using PointVector = std::vector<geometry::Point3D, GeometricAllocator<geometry::Point3D>>;
using TriangleVector = std::vector<geometry::Triangle, GeometricAllocator<geometry::Triangle>>;
using Point2DVector = std::vector<geometry::Point2D, GeometricAllocator<geometry::Point2D>>;
using Polygon = std::vector<geometry::Point2D, GeometricAllocator<geometry::Point2D>>;
using PolygonList = std::vector<Polygon, GeometricAllocator<Polygon>>;

/**
 * @brief Geometry factory with memory pooling
 */
class GeometryFactory {
public:
    /**
     * @brief Create a Point3D using pooled memory
     */
    static geometry::Point3D* create_point(double x, double y, double z);

    /**
     * @brief Create a Triangle using pooled memory
     */
    static geometry::Triangle* create_triangle(const geometry::Point3D& v0,
                                               const geometry::Point3D& v1,
                                               const geometry::Point3D& v2);

    /**
     * @brief Create a polygon using pooled memory
     */
    static Polygon* create_polygon(size_t estimated_points = 10);

    /**
     * @brief Create layer data using pooled memory
     */
    static LayerDataPool::LayerData* create_layer_data();

    /**
     * @brief Destroy geometric objects and return to pools
     */
    static void destroy_point(geometry::Point3D* point);
    static void destroy_triangle(geometry::Triangle* triangle);
    static void destroy_polygon(Polygon* polygon);
    static void destroy_layer_data(LayerDataPool::LayerData* layer);

private:
    static GeometricMemoryManager& get_manager() {
        return GeometricMemoryManager::instance();
    }
};

/**
 * @brief Smart pointers for geometric objects with automatic pool management
 */
template<typename T>
class GeometricPtr {
public:
    explicit GeometricPtr(T* ptr = nullptr) : ptr_(ptr) {}

    ~GeometricPtr() {
        if (ptr_) {
            if constexpr (std::is_same_v<T, geometry::Point3D>) {
                GeometryFactory::destroy_point(ptr_);
            } else if constexpr (std::is_same_v<T, geometry::Triangle>) {
                GeometryFactory::destroy_triangle(ptr_);
            } else if constexpr (std::is_same_v<T, Polygon>) {
                GeometryFactory::destroy_polygon(ptr_);
            } else if constexpr (std::is_same_v<T, LayerDataPool::LayerData>) {
                GeometryFactory::destroy_layer_data(ptr_);
            }
        }
    }

    // Delete copy operations
    GeometricPtr(const GeometricPtr&) = delete;
    GeometricPtr& operator=(const GeometricPtr&) = delete;

    // Move operations
    GeometricPtr(GeometricPtr&& other) noexcept : ptr_(other.ptr_) {
        other.ptr_ = nullptr;
    }

    GeometricPtr& operator=(GeometricPtr&& other) noexcept {
        if (this != &other) {
            if (ptr_) {
                this->~GeometricPtr();
            }
            ptr_ = other.ptr_;
            other.ptr_ = nullptr;
        }
        return *this;
    }

    T& operator*() const { return *ptr_; }
    T* operator->() const { return ptr_; }
    explicit operator bool() const { return ptr_ != nullptr; }

private:
    T* ptr_;
};

// Type aliases for common geometric smart pointers
using PointPtr = GeometricPtr<geometry::Point3D>;
using TrianglePtr = GeometricPtr<geometry::Triangle>;
using PolygonPtr = GeometricPtr<Polygon>;
using LayerDataPtr = GeometricPtr<LayerDataPool::LayerData>;

} // namespace performance
} // namespace turbo_snail