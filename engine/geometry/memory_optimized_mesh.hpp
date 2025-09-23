/**
 * @file memory_optimized_mesh.hpp
 * @brief Memory-optimized mesh structures and operations
 *
 * This file provides memory-optimized versions of mesh structures that use
 * the advanced memory management system for improved performance.
 */

#pragma once

#include "../geometry_types.hpp"
#include "../../utils/memory_integration.hpp"
#include "../../utils/simd_memory_alignment.hpp"
#include <memory>
#include <vector>

namespace turbo_snail {
namespace geometry {

/**
 * @brief Memory-optimized triangle using SIMD alignment
 */
struct alignas(32) OptimizedTriangle {
    simd::SIMDPoint3D vertices[3];
    simd::SIMDVector3D normal;
    float area;
    uint32_t flags; // For various optimization flags

    OptimizedTriangle() = default;

    OptimizedTriangle(const Point3D& v1, const Point3D& v2, const Point3D& v3) {
        vertices[0] = simd::SIMDPoint3D(static_cast<float>(v1.x),
                                       static_cast<float>(v1.y),
                                       static_cast<float>(v1.z));
        vertices[1] = simd::SIMDPoint3D(static_cast<float>(v2.x),
                                       static_cast<float>(v2.y),
                                       static_cast<float>(v2.z));
        vertices[2] = simd::SIMDPoint3D(static_cast<float>(v3.x),
                                       static_cast<float>(v3.y),
                                       static_cast<float>(v3.z));
        calculate_optimized_normal();
        area = static_cast<float>(calculate_area());
        flags = 0;
    }

    // Convert to regular triangle
    Triangle to_triangle() const {
        return Triangle(
            Point3D(vertices[0].x, vertices[0].y, vertices[0].z),
            Point3D(vertices[1].x, vertices[1].y, vertices[1].z),
            Point3D(vertices[2].x, vertices[2].y, vertices[2].z)
        );
    }

    // Convert from regular triangle
    static OptimizedTriangle from_triangle(const Triangle& tri) {
        return OptimizedTriangle(tri.vertices[0], tri.vertices[1], tri.vertices[2]);
    }

private:
    void calculate_optimized_normal() {
        simd::SIMDVector3D edge1 = vertices[1] - vertices[0];
        simd::SIMDVector3D edge2 = vertices[2] - vertices[0];
        normal = edge1.cross(edge2).normalized();
    }

    double calculate_area() const {
        simd::SIMDVector3D edge1 = vertices[1] - vertices[0];
        simd::SIMDVector3D edge2 = vertices[2] - vertices[0];
        simd::SIMDVector3D cross = edge1.cross(edge2);
        return cross.length() * 0.5;
    }
};

/**
 * @brief Memory-optimized mesh with advanced allocation strategies
 */
class OptimizedMesh {
public:
    using TriangleVector = memory::GeometricVector<OptimizedTriangle>;
    using VertexVector = memory::SIMDVector<simd::SIMDPoint3D>;

    OptimizedMesh();
    ~OptimizedMesh();

    /**
     * @brief Load mesh from regular mesh structure
     */
    static std::unique_ptr<OptimizedMesh> from_regular_mesh(const Mesh& mesh);

    /**
     * @brief Convert back to regular mesh
     */
    std::unique_ptr<Mesh> to_regular_mesh() const;

    /**
     * @brief Add triangle to mesh
     */
    void add_triangle(const Triangle& triangle);

    /**
     * @brief Add multiple triangles efficiently
     */
    void add_triangles(const std::vector<Triangle>& triangles);

    /**
     * @brief Get triangle count
     */
    size_t triangle_count() const { return triangles_->size(); }

    /**
     * @brief Check if mesh is empty
     */
    bool is_empty() const { return triangles_->empty(); }

    /**
     * @brief Calculate bounding box
     */
    BoundingBox calculate_bounding_box() const;

    /**
     * @brief Get bounding box (cached)
     */
    const BoundingBox& get_bounding_box() const { return bounding_box_; }

    /**
     * @brief Apply transformation using SIMD operations
     */
    void transform(const Matrix3x3& matrix);

    /**
     * @brief Optimize memory layout
     */
    void optimize_memory_layout();

    /**
     * @brief Get memory usage statistics
     */
    struct MemoryStats {
        size_t triangle_bytes;
        size_t vertex_bytes;
        size_t total_bytes;
        size_t allocated_blocks;
        size_t free_blocks;
        double fragmentation_ratio;
    };

    MemoryStats get_memory_stats() const;

    /**
     * @brief Access triangles (read-only)
     */
    const TriangleVector& get_triangles() const { return *triangles_; }

private:
    std::unique_ptr<TriangleVector> triangles_;
    std::unique_ptr<VertexVector> vertices_;
    BoundingBox bounding_box_;
    bool bounds_valid_;

    // Memory management
    void* operator new(size_t size) {
        return memory::integrated_allocate(size, 32, "optimized_mesh");
    }

    void operator delete(void* ptr) {
        memory::integrated_deallocate(ptr);
    }
};

/**
 * @brief Memory-optimized layer structure
 */
class OptimizedLayer {
public:
    using PointVector = memory::SIMDVector<simd::SIMDPoint3D>;
    using PolygonVector = memory::ArenaVector<Polygon>;

    OptimizedLayer(double z_height);
    ~OptimizedLayer();

    /**
     * @brief Add perimeter polygon
     */
    void add_perimeter(const Polygon& polygon);

    /**
     * @brief Add infill area
     */
    void add_infill_area(const Polygon& area);

    /**
     * @brief Add support area
     */
    void add_support_area(const Polygon& area);

    /**
     * @brief Get layer height
     */
    double get_z_height() const { return z_height_; }

    /**
     * @brief Get perimeters
     */
    const PolygonVector& get_perimeters() const { return *perimeters_; }

    /**
     * @brief Get infill areas
     */
    const PolygonVector& get_infill_areas() const { return *infill_areas_; }

    /**
     * @brief Get support areas
     */
    const PolygonVector& get_support_areas() const { return *support_areas_; }

    /**
     * @brief Optimize memory usage
     */
    void compact_memory();

private:
    double z_height_;
    std::unique_ptr<PolygonVector> perimeters_;
    std::unique_ptr<PolygonVector> infill_areas_;
    std::unique_ptr<PolygonVector> support_areas_;

    // Memory management
    void* operator new(size_t size) {
        return memory::integrated_allocate(size, 16, "optimized_layer");
    }

    void operator delete(void* ptr) {
        memory::integrated_deallocate(ptr);
    }
};

/**
 * @brief Factory for creating optimized mesh structures
 */
class OptimizedMeshFactory {
public:
    /**
     * @brief Create optimized mesh from file
     */
    static std::unique_ptr<OptimizedMesh> create_from_file(const std::string& filename);

    /**
     * @brief Create optimized mesh from triangle data
     */
    static std::unique_ptr<OptimizedMesh> create_from_triangles(const std::vector<Triangle>& triangles);

    /**
     * @brief Create optimized mesh with pre-allocated memory
     */
    static std::unique_ptr<OptimizedMesh> create_preallocated(size_t expected_triangle_count);

    /**
     * @brief Create temporary mesh for calculations
     */
    static std::unique_ptr<OptimizedMesh> create_temporary_mesh(size_t expected_triangle_count);

    /**
     * @brief Get factory statistics
     */
    struct FactoryStats {
        size_t meshes_created;
        size_t total_triangles_allocated;
        size_t total_memory_used;
        size_t cache_hits;
        size_t cache_misses;
    };

    static FactoryStats get_stats();

private:
    static FactoryStats stats_;
    static std::mutex stats_mutex_;
};

/**
 * @brief Memory-optimized mesh cache for frequently used meshes
 */
class OptimizedMeshCache {
public:
    /**
     * @brief Cache entry for mesh data
     */
    struct CacheEntry {
        std::string key;
        std::unique_ptr<OptimizedMesh> mesh;
        uint64_t last_access_time;
        size_t access_count;
        size_t memory_size;
    };

    /**
     * @brief Get mesh from cache
     */
    std::shared_ptr<OptimizedMesh> get(const std::string& key);

    /**
     * @brief Put mesh in cache
     */
    void put(const std::string& key, std::unique_ptr<OptimizedMesh> mesh);

    /**
     * @brief Remove mesh from cache
     */
    void remove(const std::string& key);

    /**
     * @brief Clear cache
     */
    void clear();

    /**
     * @brief Set maximum cache size
     */
    void set_max_size(size_t max_size_mb);

    /**
     * @brief Get cache statistics
     */
    struct CacheStats {
        size_t total_entries;
        size_t total_memory_mb;
        size_t hit_count;
        size_t miss_count;
        double hit_rate;
        size_t evictions;
    };

    CacheStats get_stats() const;

    /**
     * @brief Enable/disable automatic cleanup
     */
    void enable_auto_cleanup(bool enable, uint64_t cleanup_interval_ms = 300000);

private:
    std::unordered_map<std::string, std::shared_ptr<CacheEntry>> cache_;
    mutable std::mutex cache_mutex_;
    size_t max_size_mb_ = 1024; // 1GB default
    bool auto_cleanup_enabled_ = false;
    uint64_t last_cleanup_time_ = 0;

    void cleanup_expired_entries();
    size_t calculate_memory_usage() const;
};

/**
 * @brief Memory-optimized mesh operations using SIMD
 */
class OptimizedMeshOperations {
public:
    /**
     * @brief Batch transform triangles using SIMD
     */
    static void batch_transform_triangles(std::vector<OptimizedTriangle>& triangles,
                                         const Matrix3x3& transform);

    /**
     * @brief Calculate total surface area using SIMD
     */
    static double calculate_total_area(const std::vector<OptimizedTriangle>& triangles);

    /**
     * @brief Find closest triangle using spatial optimization
     */
    static size_t find_closest_triangle(const std::vector<OptimizedTriangle>& triangles,
                                       const Point3D& point);

    /**
     * @brief Optimize triangle order for cache efficiency
     */
    static void optimize_triangle_order(std::vector<OptimizedTriangle>& triangles);

    /**
     * @brief Remove degenerate triangles
     */
    static size_t remove_degenerate_triangles(std::vector<OptimizedTriangle>& triangles);

    /**
     * @brief Merge nearby vertices
     */
    static size_t merge_nearby_vertices(std::vector<OptimizedTriangle>& triangles,
                                       double distance_threshold = 1e-6);
};

/**
 * @brief Memory-efficient mesh loader
 */
class OptimizedMeshLoader {
public:
    /**
     * @brief Load mesh from file with optimized memory usage
     */
    static std::unique_ptr<OptimizedMesh> load(const std::string& filename);

    /**
     * @brief Load mesh from memory buffer
     */
    static std::unique_ptr<OptimizedMesh> load_from_buffer(const void* buffer, size_t size);

    /**
     * @brief Load mesh with progress callback
     */
    using ProgressCallback = std::function<void(size_t current, size_t total)>;
    static std::unique_ptr<OptimizedMesh> load_with_progress(const std::string& filename,
                                                            ProgressCallback callback);

private:
    static std::unique_ptr<OptimizedMesh> load_stl(const std::string& filename);
    static std::unique_ptr<OptimizedMesh> load_obj(const std::string& filename);
    static std::unique_ptr<OptimizedMesh> load_3mf(const std::string& filename);
};

} // namespace geometry
} // namespace turbo_snail