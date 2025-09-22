/**
 * @file spatial_accelerator.cpp
 * @brief Implementation of spatial acceleration structures
 */

#include "spatial_accelerator.hpp"
#include "../../utils/logging.hpp"
#include <chrono>
#include <algorithm>
#include <thread>
#include <future>
#include <cmath>
#include <unordered_set>

// Helper functions for vector operations
namespace {
    turbo_snail::geometry::Point3D cross_product(const turbo_snail::geometry::Point3D& a, 
                                                  const turbo_snail::geometry::Point3D& b) {
        return turbo_snail::geometry::Point3D(
            a.y * b.z - a.z * b.y,
            a.z * b.x - a.x * b.z,
            a.x * b.y - a.y * b.x
        );
    }
    
    double dot_product(const turbo_snail::geometry::Point3D& a, 
                      const turbo_snail::geometry::Point3D& b) {
        return a.x * b.x + a.y * b.y + a.z * b.z;
    }
}

namespace turbo_snail {
namespace performance {

SpatialAccelerator::SpatialAccelerator(const geometry::Mesh& mesh, const SpatialGridParams& params)
    : mesh_(&mesh), params_(params) {
    
    auto start_time = std::chrono::high_resolution_clock::now();
    
    build_grid();
    
    auto end_time = std::chrono::high_resolution_clock::now();
    stats_.build_time_seconds = std::chrono::duration<double>(end_time - start_time).count();
    
    utils::Logger::instance().info("Spatial accelerator built: " + 
                                  std::to_string(stats_.occupied_cells) + "/" + 
                                  std::to_string(stats_.total_cells) + " cells occupied");
}

std::pair<double, size_t> SpatialAccelerator::find_closest_triangle(
    const geometry::Point3D& point,
    double max_distance
) const {
    double min_distance = max_distance;
    size_t closest_triangle = SIZE_MAX;
    
    // Get grid coordinates for query point
    auto [gi, gj, gk] = get_grid_coordinates(point);
    
    // Search expanding radius of cells
    int search_radius = static_cast<int>(std::ceil(max_distance / params_.cell_size)) + 1;
    
    for (int radius = 0; radius <= search_radius; radius++) {
        bool found_in_radius = false;
        
        // Check all cells in current radius
        for (int di = -radius; di <= radius; di++) {
            for (int dj = -radius; dj <= radius; dj++) {
                for (int dk = -radius; dk <= radius; dk++) {
                    // Only check cells on the boundary of current radius
                    if (std::abs(di) != radius && std::abs(dj) != radius && std::abs(dk) != radius) {
                        continue;
                    }
                    
                    const GridCell* cell = get_cell(gi + di, gj + dj, gk + dk);
                    if (!cell || cell->is_empty()) continue;
                    
                    // Check all triangles in this cell
                    for (size_t tri_idx : cell->triangle_indices) {
                        if (tri_idx >= mesh_->triangles.size()) continue;
                        
                        const auto& triangle = mesh_->triangles[tri_idx];
                        double distance = point_triangle_distance(point, triangle);
                        
                        if (distance < min_distance) {
                            min_distance = distance;
                            closest_triangle = tri_idx;
                            found_in_radius = true;
                        }
                    }
                }
            }
        }
        
        // Early termination if we found something and current radius > min_distance
        if (found_in_radius && radius * params_.cell_size > min_distance) {
            break;
        }
    }
    
    return {min_distance, closest_triangle};
}

RayIntersection SpatialAccelerator::cast_ray(
    const geometry::Point3D& origin,
    const geometry::Point3D& direction,
    double max_distance
) const {
    RayIntersection result;
    result.distance = max_distance;
    
    // DDA traversal through grid cells
    auto [start_i, start_j, start_k] = get_grid_coordinates(origin);
    
    // Calculate step direction and delta distances
    int step_i = direction.x > 0 ? 1 : -1;
    int step_j = direction.y > 0 ? 1 : -1;
    int step_k = direction.z > 0 ? 1 : -1;
    
    double delta_x = std::abs(1.0 / direction.x);
    double delta_y = std::abs(1.0 / direction.y);
    double delta_z = std::abs(1.0 / direction.z);
    
    // Current grid position
    int current_i = start_i, current_j = start_j, current_k = start_k;
    
    // Calculate initial distances to next grid boundaries
    double next_x = (direction.x > 0) ? 
        (current_i + 1) * cell_dimensions_.x - origin.x :
        origin.x - current_i * cell_dimensions_.x;
    double next_y = (direction.y > 0) ? 
        (current_j + 1) * cell_dimensions_.y - origin.y :
        origin.y - current_j * cell_dimensions_.y;
    double next_z = (direction.z > 0) ? 
        (current_k + 1) * cell_dimensions_.z - origin.z :
        origin.z - current_k * cell_dimensions_.z;
    
    double t_max_x = delta_x * next_x;
    double t_max_y = delta_y * next_y;
    double t_max_z = delta_z * next_z;
    
    double distance_traveled = 0.0;
    
    // Traverse grid cells along ray
    while (distance_traveled < max_distance) {
        const GridCell* cell = get_cell(current_i, current_j, current_k);
        
        if (cell && !cell->is_empty()) {
            // Check triangles in current cell
            for (size_t tri_idx : cell->triangle_indices) {
                if (tri_idx >= mesh_->triangles.size()) continue;
                
                const auto& triangle = mesh_->triangles[tri_idx];
                double intersection_distance;
                
                if (ray_triangle_intersection(origin, direction, triangle, intersection_distance)) {
                    if (intersection_distance < result.distance && intersection_distance > EPSILON) {
                        result.hit = true;
                        result.distance = intersection_distance;
                        result.triangle_index = tri_idx;
                        result.point = origin + direction * intersection_distance;
                        
                        // Calculate triangle normal
                        geometry::Point3D edge1 = triangle.vertices[1] - triangle.vertices[0];
                        geometry::Point3D edge2 = triangle.vertices[2] - triangle.vertices[0];
                        result.normal = cross_product(edge1, edge2);
                        double normal_length = result.normal.length();
                        if (normal_length > 0) {
                            result.normal = result.normal / normal_length; // Normalize
                        }
                    }
                }
            }
        }
        
        // Move to next cell
        if (t_max_x < t_max_y && t_max_x < t_max_z) {
            current_i += step_i;
            distance_traveled = t_max_x;
            t_max_x += delta_x;
        } else if (t_max_y < t_max_z) {
            current_j += step_j;
            distance_traveled = t_max_y;
            t_max_y += delta_y;
        } else {
            current_k += step_k;
            distance_traveled = t_max_z;
            t_max_z += delta_z;
        }
        
        // Check if we're still in bounds
        if (current_i < 0 || current_j < 0 || current_k < 0 ||
            current_i >= static_cast<int>(grid_.size()) ||
            current_j >= static_cast<int>(grid_[0].size()) ||
            current_k >= static_cast<int>(grid_[0][0].size())) {
            break;
        }
    }
    
    return result;
}

std::vector<size_t> SpatialAccelerator::find_triangles_in_radius(
    const geometry::Point3D& point,
    double radius
) const {
    std::vector<size_t> triangles;
    std::unordered_set<size_t> seen_triangles; // O(1) duplicate prevention
    
    auto [gi, gj, gk] = get_grid_coordinates(point);
    int cell_radius = static_cast<int>(std::ceil(radius / params_.cell_size)) + 1;
    
    for (int di = -cell_radius; di <= cell_radius; di++) {
        for (int dj = -cell_radius; dj <= cell_radius; dj++) {
            for (int dk = -cell_radius; dk <= cell_radius; dk++) {
                const GridCell* cell = get_cell(gi + di, gj + dj, gk + dk);
                if (!cell || cell->is_empty()) continue;
                
                for (size_t tri_idx : cell->triangle_indices) {
                    if (tri_idx >= mesh_->triangles.size()) continue;
                    if (seen_triangles.count(tri_idx)) continue; // Skip duplicates immediately
                    
                    const auto& triangle = mesh_->triangles[tri_idx];
                    double distance = point_triangle_distance(point, triangle);
                    
                    if (distance <= radius) {
                        triangles.push_back(tri_idx);
                        seen_triangles.insert(tri_idx);
                    }
                }
            }
        }
    }
    
    // No need to sort/unique - duplicates already prevented
    return triangles;
}

std::vector<size_t> SpatialAccelerator::find_triangles_in_box(
    const geometry::BoundingBox& bbox
) const {
    std::vector<size_t> triangles;
    std::unordered_set<size_t> seen_triangles; // O(1) duplicate prevention
    
    auto [min_i, min_j, min_k] = get_grid_coordinates(bbox.min_point);
    auto [max_i, max_j, max_k] = get_grid_coordinates(bbox.max_point);
    
    for (int i = min_i; i <= max_i; i++) {
        for (int j = min_j; j <= max_j; j++) {
            for (int k = min_k; k <= max_k; k++) {
                const GridCell* cell = get_cell(i, j, k);
                if (!cell || cell->is_empty()) continue;
                
                for (size_t tri_idx : cell->triangle_indices) {
                    if (seen_triangles.insert(tri_idx).second) { // Insert and check if unique
                        triangles.push_back(tri_idx);
                    }
                }
            }
        }
    }
    
    // No need to sort/unique - duplicates already prevented
    return triangles;
}

bool SpatialAccelerator::is_point_inside(const geometry::Point3D& point) const {
    // Cast ray in random direction and count intersections
    geometry::Point3D direction(1.0, 0.37, 0.73); // Semi-random direction
    direction = direction / direction.length();
    
    RayIntersection intersection = cast_ray(point, direction);
    
    // Simple inside test: if ray hits triangle, point is likely inside
    // More sophisticated test would count all intersections
    return intersection.hit;
}

SpatialAccelerator::Stats SpatialAccelerator::get_statistics() const {
    return stats_;
}

void SpatialAccelerator::build_grid() {
    if (!mesh_ || mesh_->triangles.empty()) {
        return;
    }
    
    auto mesh_bounds = mesh_->get_bounding_box();
    bounds_.min_point = mesh_bounds.min_point;
    bounds_.max_point = mesh_bounds.max_point;
    bounds_.is_valid = mesh_bounds.is_valid;
    geometry::Point3D size = bounds_.size();
    
    // Determine grid dimensions
    if (params_.adaptive_sizing) {
        // Adaptive cell size based on mesh complexity
        double volume = size.x * size.y * size.z;
        double avg_triangle_volume = volume / mesh_->triangles.size();
        params_.cell_size = std::pow(avg_triangle_volume, 1.0/3.0) * 2.0;
        params_.cell_size = std::max(params_.cell_size, 0.5); // Minimum 0.5mm
        params_.cell_size = std::min(params_.cell_size, 10.0); // Maximum 10mm
    }
    
    cell_dimensions_ = geometry::Point3D(params_.cell_size, params_.cell_size, params_.cell_size);
    
    int grid_x = static_cast<int>(std::ceil(size.x / params_.cell_size)) + 1;
    int grid_y = static_cast<int>(std::ceil(size.y / params_.cell_size)) + 1;
    int grid_z = static_cast<int>(std::ceil(size.z / params_.cell_size)) + 1;
    
    grid_size_ = geometry::Point3D(grid_x, grid_y, grid_z);
    
    // Initialize grid
    grid_.resize(grid_x);
    for (int i = 0; i < grid_x; i++) {
        grid_[i].resize(grid_y);
        for (int j = 0; j < grid_y; j++) {
            grid_[i][j].resize(grid_z);
        }
    }
    
    // Insert triangles into grid cells
    for (size_t tri_idx = 0; tri_idx < mesh_->triangles.size(); tri_idx++) {
        const auto& triangle = mesh_->triangles[tri_idx];
        
        // Find bounding box of triangle
        geometry::BoundingBox tri_bbox;
        tri_bbox.min_point = geometry::Point3D(
            std::min({triangle.vertices[0].x, triangle.vertices[1].x, triangle.vertices[2].x}),
            std::min({triangle.vertices[0].y, triangle.vertices[1].y, triangle.vertices[2].y}),
            std::min({triangle.vertices[0].z, triangle.vertices[1].z, triangle.vertices[2].z})
        );
        tri_bbox.max_point = geometry::Point3D(
            std::max({triangle.vertices[0].x, triangle.vertices[1].x, triangle.vertices[2].x}),
            std::max({triangle.vertices[0].y, triangle.vertices[1].y, triangle.vertices[2].y}),
            std::max({triangle.vertices[0].z, triangle.vertices[1].z, triangle.vertices[2].z})
        );
        
        // Find grid cells that triangle overlaps
        auto [min_i, min_j, min_k] = get_grid_coordinates(tri_bbox.min_point);
        auto [max_i, max_j, max_k] = get_grid_coordinates(tri_bbox.max_point);
        
        for (int i = min_i; i <= max_i; i++) {
            for (int j = min_j; j <= max_j; j++) {
                for (int k = min_k; k <= max_k; k++) {
                    if (i >= 0 && j >= 0 && k >= 0 &&
                        i < grid_x && j < grid_y && k < grid_z) {
                        
                        GridCell& cell = grid_[i][j][k];
                        
                        // Set cell bounds if first triangle
                        if (cell.is_empty()) {
                            cell.bounds.min_point = bounds_.min_point + 
                                geometry::Point3D(i * params_.cell_size, j * params_.cell_size, k * params_.cell_size);
                            cell.bounds.max_point = cell.bounds.min_point + cell_dimensions_;
                        }
                        
                        // Check if triangle actually intersects cell
                        if (triangle_intersects_cell(triangle, cell.bounds)) {
                            cell.triangle_indices.push_back(tri_idx);
                        }
                    }
                }
            }
        }
    }
    
    // Calculate statistics
    stats_.total_cells = grid_x * grid_y * grid_z;
    stats_.occupied_cells = 0;
    stats_.total_triangles = mesh_->triangles.size();
    
    size_t total_triangle_refs = 0;
    for (const auto& plane : grid_) {
        for (const auto& row : plane) {
            for (const auto& cell : row) {
                if (!cell.is_empty()) {
                    stats_.occupied_cells++;
                    total_triangle_refs += cell.triangle_indices.size();
                }
            }
        }
    }
    
    stats_.avg_triangles_per_cell = stats_.occupied_cells > 0 ? 
        double(total_triangle_refs) / stats_.occupied_cells : 0.0;
    
    // Estimate memory usage
    size_t memory_bytes = sizeof(GridCell) * stats_.total_cells + 
                         sizeof(size_t) * total_triangle_refs;
    stats_.memory_usage_mb = memory_bytes / (1024.0 * 1024.0);
}

std::tuple<int, int, int> SpatialAccelerator::get_grid_coordinates(const geometry::Point3D& point) const {
    geometry::Point3D relative = point - bounds_.min_point;
    
    int i = static_cast<int>(std::floor(relative.x / params_.cell_size));
    int j = static_cast<int>(std::floor(relative.y / params_.cell_size));
    int k = static_cast<int>(std::floor(relative.z / params_.cell_size));
    
    return {i, j, k};
}

const GridCell* SpatialAccelerator::get_cell(int i, int j, int k) const {
    if (i < 0 || j < 0 || k < 0 ||
        i >= static_cast<int>(grid_.size()) ||
        j >= static_cast<int>(grid_[0].size()) ||
        k >= static_cast<int>(grid_[0][0].size())) {
        return nullptr;
    }
    
    return &grid_[i][j][k];
}

bool SpatialAccelerator::triangle_intersects_cell(const geometry::Triangle& triangle,
                                                  const geometry::BoundingBox& cell_bounds) const {
    // Simplified test - check if any vertex is in cell or triangle bbox overlaps cell
    auto tri_bbox = geometry::BoundingBox();
    tri_bbox.min_point = geometry::Point3D(
        std::min({triangle.vertices[0].x, triangle.vertices[1].x, triangle.vertices[2].x}),
        std::min({triangle.vertices[0].y, triangle.vertices[1].y, triangle.vertices[2].y}),
        std::min({triangle.vertices[0].z, triangle.vertices[1].z, triangle.vertices[2].z})
    );
    tri_bbox.max_point = geometry::Point3D(
        std::max({triangle.vertices[0].x, triangle.vertices[1].x, triangle.vertices[2].x}),
        std::max({triangle.vertices[0].y, triangle.vertices[1].y, triangle.vertices[2].y}),
        std::max({triangle.vertices[0].z, triangle.vertices[1].z, triangle.vertices[2].z})
    );
    
    // Check bounding box overlap
    return !(tri_bbox.max_point.x < cell_bounds.min_point.x ||
             tri_bbox.min_point.x > cell_bounds.max_point.x ||
             tri_bbox.max_point.y < cell_bounds.min_point.y ||
             tri_bbox.min_point.y > cell_bounds.max_point.y ||
             tri_bbox.max_point.z < cell_bounds.min_point.z ||
             tri_bbox.min_point.z > cell_bounds.max_point.z);
}

bool SpatialAccelerator::ray_triangle_intersection(const geometry::Point3D& ray_origin,
                                                   const geometry::Point3D& ray_direction,
                                                   const geometry::Triangle& triangle,
                                                   double& distance) const {
    // Möller–Trumbore intersection algorithm
    geometry::Point3D edge1 = triangle.vertices[1] - triangle.vertices[0];
    geometry::Point3D edge2 = triangle.vertices[2] - triangle.vertices[0];
    
    geometry::Point3D h = cross_product(ray_direction, edge2);
    double a = dot_product(edge1, h);
    
    if (a > -EPSILON && a < EPSILON) {
        return false; // Ray is parallel to triangle
    }
    
    double f = 1.0 / a;
    geometry::Point3D s = ray_origin - triangle.vertices[0];
    double u = f * dot_product(s, h);
    
    if (u < 0.0 || u > 1.0) {
        return false;
    }
    
    geometry::Point3D q = cross_product(s, edge1);
    double v = f * dot_product(ray_direction, q);
    
    if (v < 0.0 || u + v > 1.0) {
        return false;
    }
    
    double t = f * dot_product(edge2, q);
    
    if (t > EPSILON) {
        distance = t;
        return true;
    }
    
    return false;
}

double SpatialAccelerator::point_triangle_distance(const geometry::Point3D& point,
                                                   const geometry::Triangle& triangle) const {
    // Proper point-to-triangle distance calculation
    const geometry::Point3D& a = triangle.vertices[0];
    const geometry::Point3D& b = triangle.vertices[1];
    const geometry::Point3D& c = triangle.vertices[2];
    
    // Compute triangle edges
    geometry::Point3D ab = b - a;
    geometry::Point3D ac = c - a;
    geometry::Point3D ap = point - a;
    
    // Barycentric coordinates
    double d1 = ab.dot(ap);
    double d2 = ac.dot(ap);
    if (d1 <= 0.0 && d2 <= 0.0) {
        // Closest to vertex A
        return (point - a).length();
    }
    
    geometry::Point3D bp = point - b;
    double d3 = ab.dot(bp);
    double d4 = ac.dot(bp);
    if (d3 >= 0.0 && d4 <= d3) {
        // Closest to vertex B
        return (point - b).length();
    }
    
    double vc = d1 * d4 - d3 * d2;
    if (vc <= 0.0 && d1 >= 0.0 && d3 <= 0.0) {
        // Closest to edge AB
        double v = d1 / (d1 - d3);
        geometry::Point3D closest = a + ab * v;
        return (point - closest).length();
    }
    
    geometry::Point3D cp = point - c;
    double d5 = ab.dot(cp);
    double d6 = ac.dot(cp);
    if (d6 >= 0.0 && d5 <= d6) {
        // Closest to vertex C
        return (point - c).length();
    }
    
    double vb = d5 * d2 - d1 * d6;
    if (vb <= 0.0 && d2 >= 0.0 && d6 <= 0.0) {
        // Closest to edge AC
        double w = d2 / (d2 - d6);
        geometry::Point3D closest = a + ac * w;
        return (point - closest).length();
    }
    
    double va = d3 * d6 - d5 * d4;
    if (va <= 0.0 && (d4 - d3) >= 0.0 && (d5 - d6) >= 0.0) {
        // Closest to edge BC
        double w = (d4 - d3) / ((d4 - d3) + (d5 - d6));
        geometry::Point3D closest = b + (c - b) * w;
        return (point - closest).length();
    }
    
    // Point is inside triangle - distance to plane
    double denom = 1.0 / (va + vb + vc);
    double v = vb * denom;
    double w = vc * denom;
    
    geometry::Point3D closest = a + ab * v + ac * w;
    return (point - closest).length();
}

// Parallel operations implementation
std::vector<RayIntersection> ParallelSpatialOps::parallel_ray_cast(
    const SpatialAccelerator& accelerator,
    const std::vector<std::pair<geometry::Point3D, geometry::Point3D>>& rays
) {
    std::vector<RayIntersection> results(rays.size());
    
    // Simple parallel processing
    const size_t num_threads = std::thread::hardware_concurrency();
    std::vector<std::future<void>> futures;
    
    auto process_rays = [&](size_t start, size_t end) {
        for (size_t i = start; i < end; i++) {
            results[i] = accelerator.cast_ray(rays[i].first, rays[i].second);
        }
    };
    
    size_t rays_per_thread = rays.size() / num_threads;
    
    for (size_t t = 0; t < num_threads; t++) {
        size_t start = t * rays_per_thread;
        size_t end = (t == num_threads - 1) ? rays.size() : start + rays_per_thread;
        
        futures.push_back(std::async(std::launch::async, process_rays, start, end));
    }
    
    // Wait for all threads to complete
    for (auto& future : futures) {
        future.wait();
    }
    
    return results;
}

std::vector<std::pair<double, size_t>> ParallelSpatialOps::parallel_closest_triangles(
    const SpatialAccelerator& accelerator,
    const std::vector<geometry::Point3D>& points,
    double max_distance
) {
    std::vector<std::pair<double, size_t>> results(points.size());
    
    const size_t num_threads = std::thread::hardware_concurrency();
    std::vector<std::future<void>> futures;
    
    auto process_points = [&](size_t start, size_t end) {
        for (size_t i = start; i < end; i++) {
            results[i] = accelerator.find_closest_triangle(points[i], max_distance);
        }
    };
    
    size_t points_per_thread = points.size() / num_threads;
    
    for (size_t t = 0; t < num_threads; t++) {
        size_t start = t * points_per_thread;
        size_t end = (t == num_threads - 1) ? points.size() : start + points_per_thread;
        
        futures.push_back(std::async(std::launch::async, process_points, start, end));
    }
    
    for (auto& future : futures) {
        future.wait();
    }
    
    return results;
}

std::vector<bool> ParallelSpatialOps::parallel_inside_test(
    const SpatialAccelerator& accelerator,
    const std::vector<geometry::Point3D>& points
) {
    std::vector<bool> results(points.size());
    
    const size_t num_threads = std::thread::hardware_concurrency();
    std::vector<std::future<void>> futures;
    
    auto process_points = [&](size_t start, size_t end) {
        for (size_t i = start; i < end; i++) {
            results[i] = accelerator.is_point_inside(points[i]);
        }
    };
    
    size_t points_per_thread = points.size() / num_threads;
    
    for (size_t t = 0; t < num_threads; t++) {
        size_t start = t * points_per_thread;
        size_t end = (t == num_threads - 1) ? points.size() : start + points_per_thread;
        
        futures.push_back(std::async(std::launch::async, process_points, start, end));
    }
    
    for (auto& future : futures) {
        future.wait();
    }
    
    return results;
}

} // namespace performance
} // namespace turbo_snail