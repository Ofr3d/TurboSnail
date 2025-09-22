/**
 * @file bvh_accessors.hpp
 * @brief Specialized BVH object accessors for geometry types
 */

#pragma once

#include "core/spatial/bvh.hpp"
#include "core/geometry/geometry_types.hpp"

namespace turbo_snail {

/**
 * @brief BVH accessor for Triangle objects
 */
class TriangleBVHAccessor : public BVH<geometry::Triangle>::ObjectAccessor {
public:
    AABB get_bounds(const geometry::Triangle& triangle) const override {
        geometry::Point3D min = triangle.vertices[0];
        geometry::Point3D max = triangle.vertices[0];

        for (size_t i = 1; i < 3; ++i) {
            min.x = std::min(min.x, triangle.vertices[i].x);
            min.y = std::min(min.y, triangle.vertices[i].y);
            min.z = std::min(min.z, triangle.vertices[i].z);
            max.x = std::max(max.x, triangle.vertices[i].x);
            max.y = std::max(max.y, triangle.vertices[i].y);
            max.z = std::max(max.z, triangle.vertices[i].z);
        }

        return AABB{min, max};
    }

    geometry::Vector3D get_center(const geometry::Triangle& triangle) const override {
        geometry::Point3D centroid = triangle.centroid();
        return geometry::Vector3D{centroid.x, centroid.y, centroid.z};
    }
};

/**
 * @brief BVH accessor for Point3D objects
 */
class Point3DBVHAccessor : public BVH<geometry::Point3D>::ObjectAccessor {
public:
    AABB get_bounds(const geometry::Point3D& point) const override {
        return AABB{point, point};
    }

    geometry::Vector3D get_center(const geometry::Point3D& point) const override {
        return geometry::Vector3D{point.x, point.y, point.z};
    }
};

/**
 * @brief BVH accessor for LineSegment2D objects (treated as 3D at z=0)
 */
class LineSegment2DBVHAccessor : public BVH<geometry::LineSegment2D>::ObjectAccessor {
public:
    AABB get_bounds(const geometry::LineSegment2D& segment) const override {
        geometry::Point3D min{
            std::min(segment.start.x, segment.end.x),
            std::min(segment.start.y, segment.end.y),
            0.0
        };
        geometry::Point3D max{
            std::max(segment.start.x, segment.end.x),
            std::max(segment.start.y, segment.end.y),
            0.0
        };
        return AABB{min, max};
    }

    geometry::Vector3D get_center(const geometry::LineSegment2D& segment) const override {
        geometry::Point2D mid = segment.midpoint();
        return geometry::Vector3D{mid.x, mid.y, 0.0};
    }
};

/**
 * @brief BVH accessor for Polygon objects
 */
class PolygonBVHAccessor : public BVH<geometry::Polygon>::ObjectAccessor {
public:
    AABB get_bounds(const geometry::Polygon& polygon) const override {
        if (polygon.empty()) {
            return AABB{};
        }

        geometry::Point3D min{polygon[0].x, polygon[0].y, 0.0};
        geometry::Point3D max{polygon[0].x, polygon[0].y, 0.0};

        for (const auto& point : polygon) {
            min.x = std::min(min.x, point.x);
            min.y = std::min(min.y, point.y);
            max.x = std::max(max.x, point.x);
            max.y = std::max(max.y, point.y);
        }

        return AABB{min, max};
    }

    geometry::Vector3D get_center(const geometry::Polygon& polygon) const override {
        if (polygon.empty()) {
            return geometry::Vector3D{0, 0, 0};
        }

        double sum_x = 0, sum_y = 0;
        for (const auto& point : polygon) {
            sum_x += point.x;
            sum_y += point.y;
        }

        return geometry::Vector3D{
            sum_x / polygon.size(),
            sum_y / polygon.size(),
            0.0
        };
    }
};

/**
 * @brief Mesh spatial index using BVH for triangle queries
 */
class MeshSpatialIndex {
public:
    /**
     * @brief Build spatial index for a mesh
     * @param mesh The mesh to index
     */
    void build(const geometry::Mesh& mesh) {
        // Fix memory management: create accessors separately
        triangle_accessor_ = std::make_unique<TriangleBVHAccessor>();
        vertex_accessor_ = std::make_unique<Point3DBVHAccessor>();

        triangle_bvh_ = std::make_unique<BVH<geometry::Triangle>>(triangle_accessor_.get());
        vertex_bvh_ = std::make_unique<BVH<geometry::Point3D>>(vertex_accessor_.get());

        triangle_bvh_->build(mesh.triangles);

        // Also build vertex index for point queries
        std::vector<geometry::Point3D> vertices;
        for (const auto& triangle : mesh.triangles) {
            vertices.insert(vertices.end(), triangle.vertices.begin(), triangle.vertices.end());
        }

        vertex_bvh_->build(vertices);

        mesh_bounds_ = calculate_mesh_bounds(mesh);
    }

    /**
     * @brief Find triangles intersecting with a bounding box
     * @param bounds Query bounding box
     * @return Vector of intersecting triangles
     */
    std::vector<geometry::Triangle> query_triangles(const AABB& bounds) const {
        if (!triangle_bvh_) return {};
        return triangle_bvh_->query(bounds);
    }

    /**
     * @brief Find nearest triangle to a point
     * @param point Query point
     * @return Optional containing nearest triangle or empty if none found
     */
    std::optional<geometry::Triangle> find_nearest_triangle(const geometry::Point3D& point) const {
        if (!triangle_bvh_) return std::nullopt;

        geometry::Vector3D query_point{point.x, point.y, point.z};
        return triangle_bvh_->find_nearest(query_point);
    }

    /**
     * @brief Find vertices within a bounding box
     * @param bounds Query bounding box
     * @return Vector of vertices within bounds
     */
    std::vector<geometry::Point3D> query_vertices(const AABB& bounds) const {
        if (!vertex_bvh_) return {};
        return vertex_bvh_->query(bounds);
    }

    /**
     * @brief Find nearest vertex to a point
     * @param point Query point
     * @return Optional containing nearest vertex or empty if none found
     */
    std::optional<geometry::Point3D> find_nearest_vertex(const geometry::Point3D& point) const {
        if (!vertex_bvh_) return std::nullopt;

        geometry::Vector3D query_point{point.x, point.y, point.z};
        return vertex_bvh_->find_nearest(query_point);
    }

    /**
     * @brief Get mesh bounding box
     * @return Mesh bounding box
     */
    AABB get_mesh_bounds() const {
        return mesh_bounds_;
    }

    /**
     * @brief Check if spatial index is built
     * @return true if built, false otherwise
     */
    bool is_built() const {
        return triangle_bvh_ && triangle_bvh_->is_built();
    }

    /**
     * @brief Clear spatial index
     */
    void clear() {
        if (triangle_bvh_) triangle_bvh_->clear();
        if (vertex_bvh_) vertex_bvh_->clear();
    }

private:
    std::unique_ptr<BVH<geometry::Triangle>> triangle_bvh_;
    std::unique_ptr<BVH<geometry::Point3D>> vertex_bvh_;
    std::unique_ptr<TriangleBVHAccessor> triangle_accessor_;
    std::unique_ptr<Point3DBVHAccessor> vertex_accessor_;
    AABB mesh_bounds_;

    /**
     * @brief Calculate mesh bounding box
     * @param mesh The mesh
     * @return Mesh bounding box
     */
    AABB calculate_mesh_bounds(const geometry::Mesh& mesh) const {
        if (mesh.triangles.empty()) {
            return AABB{};
        }

        AABB bounds = TriangleBVHAccessor().get_bounds(mesh.triangles[0]);

        for (size_t i = 1; i < mesh.triangles.size(); ++i) {
            AABB triangle_bounds = TriangleBVHAccessor().get_bounds(mesh.triangles[i]);
            bounds.min.x = std::min(bounds.min.x, triangle_bounds.min.x);
            bounds.min.y = std::min(bounds.min.y, triangle_bounds.min.y);
            bounds.min.z = std::min(bounds.min.z, triangle_bounds.min.z);
            bounds.max.x = std::max(bounds.max.x, triangle_bounds.max.x);
            bounds.max.y = std::max(bounds.max.y, triangle_bounds.max.y);
            bounds.max.z = std::max(bounds.max.z, triangle_bounds.max.z);
        }

        return bounds;
    }
};

/**
 * @brief Layer spatial index for 2D operations
 */
class LayerSpatialIndex {
public:
    /**
     * @brief Build spatial index for layer polygons
     * @param perimeters Layer perimeters
     * @param infill_areas Layer infill areas
     * @param support_areas Layer support areas
     */
    void build(const geometry::Polygons& perimeters,
               const geometry::Polygons& infill_areas,
               const geometry::Polygons& support_areas) {
        // Build perimeter index
        perimeter_bvh_ = std::make_unique<BVH<geometry::Polygon>>(
            std::make_unique<PolygonBVHAccessor>()
        );
        perimeter_bvh_->build(perimeters);

        // Build infill index
        infill_bvh_ = std::make_unique<BVH<geometry::Polygon>>(
            std::make_unique<PolygonBVHAccessor>()
        );
        infill_bvh_->build(infill_areas);

        // Build support index
        support_bvh_ = std::make_unique<BVH<geometry::Polygon>>(
            std::make_unique<PolygonBVHAccessor>()
        );
        support_bvh_->build(support_areas);
    }

    /**
     * @brief Find perimeters intersecting with bounds
     * @param bounds Query bounds (treated as 2D)
     * @return Vector of intersecting perimeter polygons
     */
    std::vector<geometry::Polygon> query_perimeters(const AABB& bounds) const {
        if (!perimeter_bvh_) return {};
        return perimeter_bvh_->query(bounds);
    }

    /**
     * @brief Find infill areas intersecting with bounds
     * @param bounds Query bounds (treated as 2D)
     * @return Vector of intersecting infill polygons
     */
    std::vector<geometry::Polygon> query_infill(const AABB& bounds) const {
        if (!infill_bvh_) return {};
        return infill_bvh_->query(bounds);
    }

    /**
     * @brief Find support areas intersecting with bounds
     * @param bounds Query bounds (treated as 2D)
     * @return Vector of intersecting support polygons
     */
    std::vector<geometry::Polygon> query_supports(const AABB& bounds) const {
        if (!support_bvh_) return {};
        return support_bvh_->query(bounds);
    }

    /**
     * @brief Check if spatial index is built
     * @return true if built, false otherwise
     */
    bool is_built() const {
        return perimeter_bvh_ && perimeter_bvh_->is_built();
    }

    /**
     * @brief Clear spatial index
     */
    void clear() {
        if (perimeter_bvh_) perimeter_bvh_->clear();
        if (infill_bvh_) infill_bvh_->clear();
        if (support_bvh_) support_bvh_->clear();
    }

private:
    std::unique_ptr<BVH<geometry::Polygon>> perimeter_bvh_;
    std::unique_ptr<BVH<geometry::Polygon>> infill_bvh_;
    std::unique_ptr<BVH<geometry::Polygon>> support_bvh_;
};

} // namespace turbo_snail