/**
 * @file geometric_memory_pools_optimized.hpp
 * @brief High-performance typed memory pools for geometric objects
 *
 * This file provides optimized memory pools specifically designed for geometric
 * objects used in 3D slicing operations, with SIMD alignment and cache optimization.
 */

#pragma once

#include "../utils/advanced_memory_allocator.hpp"
#include "../geometry/geometry_types.hpp"
#include <array>
#include <atomic>
#include <memory>
#include <mutex>
#include <vector>

namespace turbo_snail {
namespace performance {

// Constants for geometric memory pools
constexpr size_t POINT3D_POOL_SIZE = 65536;        // 64K points
constexpr size_t TRIANGLE_POOL_SIZE = 32768;       // 32K triangles
constexpr size_t VECTOR2D_POOL_SIZE = 65536;       // 64K 2D vectors
constexpr size_t LINE_SEGMENT_POOL_SIZE = 16384;   // 16K line segments
constexpr size_t POLYGON_POOL_SIZE = 4096;         // 4K polygons
constexpr size_t BVH_NODE_POOL_SIZE = 8192;         // 8K BVH nodes
constexpr size_t LAYER_POOL_SIZE = 1024;           // 1K layers

// SIMD alignment for geometric operations
constexpr size_t GEOMETRY_ALIGNMENT = 64;          // Cache line alignment

/**
 * @brief High-performance Point3D pool with SIMD optimization
 */
class OptimizedPoint3DPool {
public:
    OptimizedPoint3DPool();
    ~OptimizedPoint3DPool();

    /**
     * @brief Allocate a Point3D with coordinates
     */
    geometry::Point3D* allocate(double x, double y, double z);

    /**
     * @brief Allocate an uninitialized Point3D
     */
    geometry::Point3D* allocate_uninitialized();

    /**
     * @brief Allocate a SIMD-aligned array of Point3D objects
     */
    geometry::Point3D* allocate_array(size_t count);

    /**
     * @brief Deallocate a Point3D (returns to pool)
     */
    void deallocate(geometry::Point3D* point);

    /**
     * @brief Deallocate an array of Point3D objects
     */
    void deallocate_array(geometry::Point3D* array, size_t count);

    /**
     * @brief Get pool statistics
     */
    struct PoolStats {
        size_t total_allocated;
        size_t currently_used;
        size_t free_objects;
        size_t memory_bytes;
        size_t peak_usage;
        double fragmentation_ratio;
    };

    PoolStats get_stats() const;

    /**
     * @brief Prefetch objects into cache for better performance
     */
    void prefetch_cache(const geometry::Point3D* objects, size_t count);

    /**
     * @brief Clear all allocations and reset pool
     */
    void clear();

private:
    struct Point3DBlock {
        geometry::Point3D* data;
        size_t capacity;
        size_t used;
        Point3DBlock* next;
    };

    Point3DBlock* allocate_block(size_t size);
    void free_block(Point3DBlock* block);
    void update_statistics();

    Point3DBlock* current_block_;
    std::vector<Point3DBlock*> all_blocks_;
    std::vector<geometry::Point3D*> free_list_;

    mutable std::mutex mutex_;

    // Statistics
    std::atomic<size_t> total_allocated_{0};
    std::atomic<size_t> currently_used_{0};
    std::atomic<size_t> peak_usage_{0};
    std::atomic<size_t> allocation_count_{0};
    std::atomic<size_t> deallocation_count_{0};
};

/**
 * @brief High-performance Triangle pool with normal cache optimization
 */
class OptimizedTrianglePool {
public:
    OptimizedTrianglePool();
    ~OptimizedTrianglePool();

    /**
     * @brief Allocate a Triangle with three vertices
     */
    geometry::Triangle* allocate(const geometry::Point3D& v0,
                                const geometry::Point3D& v1,
                                const geometry::Point3D& v2);

    /**
     * @brief Allocate an uninitialized Triangle
     */
    geometry::Triangle* allocate_uninitialized();

    /**
     * @brief Allocate a SIMD-aligned array of Triangle objects
     */
    geometry::Triangle* allocate_array(size_t count);

    /**
     * @brief Deallocate a Triangle (returns to pool)
     */
    void deallocate(geometry::Triangle* triangle);

    /**
     * @brief Deallocate an array of Triangle objects
     */
    void deallocate_array(geometry::Triangle* array, size_t count);

    /**
     * @brief Get pool statistics
     */
    using PoolStats = OptimizedPoint3DPool::PoolStats;
    PoolStats get_stats() const;

    /**
     * @brief Prefetch triangles and their normals into cache
     */
    void prefetch_cache_with_normals(const geometry::Triangle* triangles, size_t count);

    /**
     * @brief Clear all allocations and reset pool
     */
    void clear();

private:
    struct TriangleBlock {
        geometry::Triangle* data;
        size_t capacity;
        size_t used;
        TriangleBlock* next;
    };

    TriangleBlock* allocate_block(size_t size);
    void free_block(TriangleBlock* block);
    void update_statistics();

    TriangleBlock* current_block_;
    std::vector<TriangleBlock*> all_blocks_;
    std::vector<geometry::Triangle*> free_list_;

    mutable std::mutex mutex_;

    // Statistics
    std::atomic<size_t> total_allocated_{0};
    std::atomic<size_t> currently_used_{0};
    std::atomic<size_t> peak_usage_{0};
    std::atomic<size_t> allocation_count_{0};
    std::atomic<size_t> deallocation_count_{0};
};

/**
 * @brief High-performance 2D vector pool for slicing operations
 */
class OptimizedVector2DPool {
public:
    OptimizedVector2DPool();
    ~OptimizedVector2DPool();

    /**
     * @brief Allocate a Vector2D with coordinates
     */
    geometry::Vector2D* allocate(double x, double y);

    /**
     * @brief Allocate an uninitialized Vector2D
     */
    geometry::Vector2D* allocate_uninitialized();

    /**
     * @brief Allocate a SIMD-aligned array of Vector2D objects
     */
    geometry::Vector2D* allocate_array(size_t count);

    /**
     * @brief Deallocate a Vector2D (returns to pool)
     */
    void deallocate(geometry::Vector2D* vector);

    /**
     * @brief Deallocate an array of Vector2D objects
     */
    void deallocate_array(geometry::Vector2D* array, size_t count);

    /**
     * @brief Get pool statistics
     */
    using PoolStats = OptimizedPoint3DPool::PoolStats;
    PoolStats get_stats() const;

    /**
     * @brief Clear all allocations and reset pool
     */
    void clear();

private:
    struct Vector2DBlock {
        geometry::Vector2D* data;
        size_t capacity;
        size_t used;
        Vector2DBlock* next;
    };

    Vector2DBlock* allocate_block(size_t size);
    void free_block(Vector2DBlock* block);
    void update_statistics();

    Vector2DBlock* current_block_;
    std::vector<Vector2DBlock*> all_blocks_;
    std::vector<geometry::Vector2D*> free_list_;

    mutable std::mutex mutex_;

    // Statistics
    std::atomic<size_t> total_allocated_{0};
    std::atomic<size_t> currently_used_{0};
    std::atomic<size_t> peak_usage_{0};
    std::atomic<size_t> allocation_count_{0};
    std::atomic<size_t> deallocation_count_{0};
};

/**
 * @brief High-performance polygon pool for layer processing
 */
class OptimizedPolygonPool {
public:
    OptimizedPolygonPool();
    ~OptimizedPolygonPool();

    /**
     * @brief Allocate a polygon with estimated capacity
     */
    geometry::Polygon* allocate_polygon(size_t estimated_capacity = 10);

    /**
     * @brief Resize a polygon to new capacity
     */
    bool resize_polygon(geometry::Polygon* polygon, size_t new_capacity);

    /**
     * @brief Deallocate a polygon
     */
    void deallocate_polygon(geometry::Polygon* polygon);

    /**
     * @brief Get pool statistics
     */
    struct PolygonPoolStats {
        size_t total_polygons;
        size_t active_polygons;
        size_t total_points;
        size_t memory_bytes;
        double average_points_per_polygon;
    };

    PolygonPoolStats get_stats() const;

    /**
     * @brief Clear all allocations and reset pool
     */
    void clear();

private:
    struct PolygonData {
        geometry::Polygon* polygon;
        size_t capacity;
        bool in_use;
    };

    void expand_pool();
    PolygonData* find_free_polygon(size_t required_capacity);

    std::vector<PolygonData> polygons_;
    std::vector<size_t> free_list_;

    mutable std::mutex mutex_;

    // Statistics
    std::atomic<size_t> total_polygons_{0};
    std::atomic<size_t> active_polygons_{0};
    std::atomic<size_t> total_points_{0};
};

/**
 * @brief High-performance BVH node pool for spatial acceleration
 */
class OptimizedBVHNodePool {
public:
    /**
     * @brief BVH node structure with SIMD optimization
     */
    struct BVHNode {
        geometry::BoundingBox bounds;
        std::vector<size_t> triangle_indices;
        std::unique_ptr<BVHNode> left;
        std::unique_ptr<BVHNode> right;
        bool is_leaf;
        size_t depth;

        // SIMD-aligned data for faster processing
        alignas(GEOMETRY_ALIGNMENT) struct {
            float min_x, min_y, min_z;
            float max_x, max_y, max_z;
        } simd_bounds;

        BVHNode() : is_leaf(false), depth(0) {
            std::memset(&simd_bounds, 0, sizeof(simd_bounds));
        }
    };

    OptimizedBVHNodePool();
    ~OptimizedBVHNodePool();

    /**
     * @brief Allocate a BVH node
     */
    BVHNode* allocate_node();

    /**
     * @brief Deallocate a BVH node and its children
     */
    void deallocate_node(BVHNode* node);

    /**
     * @brief Get pool statistics
     */
    using PoolStats = OptimizedPoint3DPool::PoolStats;
    PoolStats get_stats() const;

    /**
     * @brief Clear all allocations and reset pool
     */
    void clear();

private:
    struct BVHNodeBlock {
        BVHNode* data;
        size_t capacity;
        size_t used;
        BVHNodeBlock* next;
    };

    BVHNodeBlock* allocate_block(size_t size);
    void free_block(BVHNodeBlock* block);

    BVHNodeBlock* current_block_;
    std::vector<BVHNodeBlock*> all_blocks_;
    std::vector<BVHNode*> free_list_;

    mutable std::mutex mutex_;

    // Statistics
    std::atomic<size_t> total_allocated_{0};
    std::atomic<size_t> currently_used_{0};
    std::atomic<size_t> peak_usage_{0};
};

/**
 * @brief Centralized geometric memory manager
 */
class OptimizedGeometricMemoryManager {
public:
    /**
     * @brief Get singleton instance
     */
    static OptimizedGeometricMemoryManager& instance();

    /**
     * @brief Get point pool
     */
    OptimizedPoint3DPool& get_point_pool() { return point_pool_; }

    /**
     * @brief Get triangle pool
     */
    OptimizedTrianglePool& get_triangle_pool() { return triangle_pool_; }

    /**
     * @brief Get vector2D pool
     */
    OptimizedVector2DPool& get_vector2d_pool() { return vector2d_pool_; }

    /**
     * @brief Get polygon pool
     */
    OptimizedPolygonPool& get_polygon_pool() { return polygon_pool_; }

    /**
     * @brief Get BVH node pool
     */
    OptimizedBVHNodePool& get_bvh_pool() { return bvh_pool_; }

    /**
     * @brief Clear all pools
     */
    void clear_all_pools();

    /**
     * @brief Get combined statistics for all pools
     */
    struct CombinedStats {
        OptimizedPoint3DPool::PoolStats point_stats;
        OptimizedTrianglePool::PoolStats triangle_stats;
        OptimizedVector2DPool::PoolStats vector2d_stats;
        OptimizedPolygonPool::PolygonPoolStats polygon_stats;
        OptimizedBVHNodePool::PoolStats bvh_stats;
        size_t total_memory_bytes;
        size_t total_allocated_objects;
        double overall_fragmentation_ratio;
    };

    CombinedStats get_combined_stats() const;

    /**
     * @brief Optimize memory layout for current workload
     */
    void optimize_for_workload();

    /**
     * @brief Prefetch commonly used objects into cache
     */
    void prefetch_workload_data();

private:
    OptimizedGeometricMemoryManager() = default;
    ~OptimizedGeometricMemoryManager() = default;

    OptimizedPoint3DPool point_pool_;
    OptimizedTrianglePool triangle_pool_;
    OptimizedVector2DPool vector2d_pool_;
    OptimizedPolygonPool polygon_pool_;
    OptimizedBVHNodePool bvh_pool_;
};

/**
 * @brief High-performance STL allocator for geometric types
 */
template<typename T>
class GeometricAllocatorOptimized {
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
        using other = GeometricAllocatorOptimized<U>;
    };

    GeometricAllocatorOptimized() noexcept = default;

    template<typename U>
    GeometricAllocatorOptimized(const GeometricAllocatorOptimized<U>&) noexcept {}

    pointer allocate(size_type n) {
        if (n == 0) return nullptr;

        size_t bytes_needed = n * sizeof(T);
        void* ptr = memory::ThreadSafeAllocator::instance().allocate(bytes_needed, GEOMETRY_ALIGNMENT);

        if (!ptr) {
            throw std::bad_alloc();
        }

        return static_cast<pointer>(ptr);
    }

    void deallocate(pointer p, size_type n) {
        if (p) {
            size_t bytes_freed = n * sizeof(T);
            memory::ThreadSafeAllocator::instance().deallocate(p);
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
bool operator==(const GeometricAllocatorOptimized<T>&, const GeometricAllocatorOptimized<U>&) {
    return true;
}

template<typename T, typename U>
bool operator!=(const GeometricAllocatorOptimized<T>&, const GeometricAllocatorOptimized<U>&) {
    return false;
}

/**
 * @brief Type aliases for optimized geometric containers
 */
using OptimizedPointVector = std::vector<geometry::Point3D, GeometricAllocatorOptimized<geometry::Point3D>>;
using OptimizedTriangleVector = std::vector<geometry::Triangle, GeometricAllocatorOptimized<geometry::Triangle>>;
using OptimizedVector2DVector = std::vector<geometry::Vector2D, GeometricAllocatorOptimized<geometry::Vector2D>>;
using OptimizedPolygon = std::vector<geometry::Point2D, GeometricAllocatorOptimized<geometry::Point2D>>;
using OptimizedPolygonList = std::vector<OptimizedPolygon, GeometricAllocatorOptimized<OptimizedPolygon>>;

/**
 * @brief High-performance geometry factory with memory pooling
 */
class OptimizedGeometryFactory {
public:
    /**
     * @brief Create a Point3D using optimized pool
     */
    static geometry::Point3D* create_point(double x, double y, double z);

    /**
     * @brief Create a Triangle using optimized pool
     */
    static geometry::Triangle* create_triangle(const geometry::Point3D& v0,
                                               const geometry::Point3D& v1,
                                               const geometry::Point3D& v2);

    /**
     * @brief Create a Vector2D using optimized pool
     */
    static geometry::Vector2D* create_vector(double x, double y);

    /**
     * @brief Create a polygon using optimized pool
     */
    static geometry::Polygon* create_polygon(size_t estimated_capacity = 10);

    /**
     * @brief Create a BVH node using optimized pool
     */
    static OptimizedBVHNodePool::BVHNode* create_bvh_node();

    /**
     * @brief Destroy geometric objects and return to pools
     */
    static void destroy_point(geometry::Point3D* point);
    static void destroy_triangle(geometry::Triangle* triangle);
    static void destroy_vector(geometry::Vector2D* vector);
    static void destroy_polygon(geometry::Polygon* polygon);
    static void destroy_bvh_node(OptimizedBVHNodePool::BVHNode* node);

    /**
     * @brief Batch create multiple objects for better cache efficiency
     */
    static void batch_create_points(size_t count, geometry::Point3D** out_points);
    static void batch_create_triangles(size_t count, geometry::Triangle** out_triangles);

private:
    static OptimizedGeometricMemoryManager& get_manager() {
        return OptimizedGeometricMemoryManager::instance();
    }
};

/**
 * @brief Smart pointers for optimized geometric objects
 */
template<typename T>
class OptimizedGeometricPtr {
public:
    explicit OptimizedGeometricPtr(T* ptr = nullptr) : ptr_(ptr) {}

    ~OptimizedGeometricPtr() {
        if (ptr_) {
            OptimizedGeometryFactory::destroy_point(ptr_); // This will be specialized
        }
    }

    // Delete copy operations
    OptimizedGeometricPtr(const OptimizedGeometricPtr&) = delete;
    OptimizedGeometricPtr& operator=(const OptimizedGeometricPtr&) = delete;

    // Move operations
    OptimizedGeometricPtr(OptimizedGeometricPtr&& other) noexcept : ptr_(other.ptr_) {
        other.ptr_ = nullptr;
    }

    OptimizedGeometricPtr& operator=(OptimizedGeometricPtr&& other) noexcept {
        if (this != &other) {
            if (ptr_) {
                this->~OptimizedGeometricPtr();
            }
            ptr_ = other.ptr_;
            other.ptr_ = nullptr;
        }
        return *this;
    }

    T& operator*() const { return *ptr_; }
    T* operator->() const { return ptr_; }
    explicit operator bool() const { return ptr_ != nullptr; }

    T* get() const { return ptr_; }
    T* release() {
        T* temp = ptr_;
        ptr_ = nullptr;
        return temp;
    }

private:
    T* ptr_;
};

// Specializations for different types
template<>
inline OptimizedGeometricPtr<geometry::Point3D>::~OptimizedGeometricPtr() {
    if (ptr_) {
        OptimizedGeometryFactory::destroy_point(ptr_);
    }
}

template<>
inline OptimizedGeometricPtr<geometry::Triangle>::~OptimizedGeometricPtr() {
    if (ptr_) {
        OptimizedGeometryFactory::destroy_triangle(ptr_);
    }
}

template<>
inline OptimizedGeometricPtr<geometry::Vector2D>::~OptimizedGeometricPtr() {
    if (ptr_) {
        OptimizedGeometryFactory::destroy_vector(ptr_);
    }
}

template<>
inline OptimizedGeometricPtr<geometry::Polygon>::~OptimizedGeometricPtr() {
    if (ptr_) {
        OptimizedGeometryFactory::destroy_polygon(ptr_);
    }
}

template<>
inline OptimizedGeometricPtr<OptimizedBVHNodePool::BVHNode>::~OptimizedGeometricPtr() {
    if (ptr_) {
        OptimizedGeometryFactory::destroy_bvh_node(ptr_);
    }
}

// Type aliases for common optimized geometric smart pointers
using OptimizedPointPtr = OptimizedGeometricPtr<geometry::Point3D>;
using OptimizedTrianglePtr = OptimizedGeometricPtr<geometry::Triangle>;
using OptimizedVector2DPtr = OptimizedGeometricPtr<geometry::Vector2D>;
using OptimizedPolygonPtr = OptimizedGeometricPtr<geometry::Polygon>;
using OptimizedBVHNodePtr = OptimizedGeometricPtr<OptimizedBVHNodePool::BVHNode>;

} // namespace performance
} // namespace turbo_snail