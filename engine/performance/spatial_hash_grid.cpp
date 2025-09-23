/**
 * @file spatial_hash_grid.cpp
 * @brief Implementation of spatial hash grid for fast geometric queries
 */

#include "spatial_hash_grid.hpp"
#include "../../utils/logging.hpp"
#include <chrono>
#include <algorithm>
#include <future>
#include <queue>
#include <cmath>

namespace turbo_snail {
namespace performance {

SpatialHashGrid::SpatialHashGrid(const geometry::Mesh& mesh, const SpatialHashParams& params)
    : mesh_(&mesh), params_(params) {

    auto start_time = std::chrono::high_resolution_clock::now();

    // Initialize mesh bounds
    mesh_bounds_ = mesh_->get_bounding_box();

    // Calculate adaptive cell size if enabled
    if (params_.adaptive_sizing) {
        params_.cell_size = calculate_adaptive_cell_size();
    }

    // Clamp cell size to bounds
    params_.cell_size = std::clamp(params_.cell_size, params_.min_cell_size, params_.max_cell_size);

    // Initialize hash table
    hash_table_.resize(params_.hash_table_size);
    occupancy_bitmap_.resize((params_.hash_table_size + 31) / 32, 0);

    // Build hash grid
    build_hash_grid();

    // Initialize cache
    if (params_.enable_caching) {
        cache_size_ = params_.hash_table_size / 4; // 25% of table size for cache
    }

    // Update statistics
    stats_.hash_table_size = params_.hash_table_size;
    stats_.total_triangles = mesh_->triangles.size();

    // Calculate load factor
    size_t occupied_cells = 0;
    for (const auto& cell : hash_table_) {
        if (!cell.is_empty()) occupied_cells++;
    }
    stats_.load_factor = static_cast<double>(occupied_cells) / params_.hash_table_size;

    auto end_time = std::chrono::high_resolution_clock::now();
    stats_.build_time_seconds = std::chrono::duration<double>(end_time - start_time).count();

    utils::Logger::instance().info("Spatial hash grid built: " +
                                  std::to_string(occupied_cells) + "/" + std::to_string(params_.hash_table_size) +
                                  " cells occupied, load factor " + std::to_string(stats_.load_factor));
}

SpatialHashGrid::~SpatialHashGrid() {
    // Cleanup handled automatically
}

void SpatialHashGrid::build_hash_grid() {
    if (!mesh_ || mesh_->triangles.empty()) return;

    // Clear existing data
    for (auto& cell : hash_table_) {
        cell.clear();
    }
    std::fill(occupancy_bitmap_.begin(), occupancy_bitmap_.end(), 0);

    // Insert all triangles
    for (size_t i = 0; i < mesh_->triangles.size(); i++) {
        insert_triangle(i, mesh_->triangles[i]);
    }

    // Update statistics
    stats_.total_cells = hash_table_.size();
    stats_.active_cells = 0;
    stats_.avg_triangles_per_cell = 0.0;
    stats_.collision_count = 0;

    size_t total_triangle_refs = 0;
    for (const auto& cell : hash_table_) {
        if (!cell.is_empty()) {
            stats_.active_cells++;
            total_triangle_refs += cell.triangle_indices.size();
            if (cell.triangle_indices.size() > 10) { // Arbitrary threshold for "collision"
                stats_.collision_count++;
            }
        }
    }

    if (stats_.active_cells > 0) {
        stats_.avg_triangles_per_cell = static_cast<double>(total_triangle_refs) / stats_.active_cells;
    }

    // Estimate memory usage
    stats_.memory_usage_mb = (sizeof(HashCell) * hash_table_.size() +
                             sizeof(size_t) * total_triangle_refs) / (1024.0 * 1024.0);
}

double SpatialHashGrid::calculate_adaptive_cell_size() const {
    if (!mesh_ || mesh_->triangles.empty()) return params_.cell_size;

    // Calculate mesh volume
    auto size = mesh_bounds_.size();
    double volume = size.x * size.y * size.z;

    // Estimate average triangle volume
    double avg_triangle_volume = volume / mesh_->triangles.size();

    // Calculate cell size based on desired density
    double cell_volume = avg_triangle_volume * params_.expected_density;
    double cell_size = std::pow(cell_volume, 1.0/3.0);

    return cell_size;
}

uint32_t SpatialHashGrid::hash_point(const geometry::Point3D& point) const {
    // Get grid coordinates
    auto [x, y, z] = get_grid_coordinates(point);

    return hash_cell(x, y, z);
}

uint32_t SpatialHashGrid::hash_cell(int x, int y, int z) const {
    // Improved hash function with better distribution
    uint32_t hash = static_cast<uint32_t>(x * 73856093) ^
                   static_cast<uint32_t>(y * 19349663) ^
                   static_cast<uint32_t>(z * 83492791);

    return hash % params_.hash_table_size;
}

std::tuple<int, int, int> SpatialHashGrid::get_grid_coordinates(const geometry::Point3D& point) const {
    if (!mesh_bounds_.is_valid) return {0, 0, 0};

    geometry::Point3D relative = point - mesh_bounds_.min_point;

    int x = static_cast<int>(std::floor(relative.x / params_.cell_size));
    int y = static_cast<int>(std::floor(relative.y / params_.cell_size));
    int z = static_cast<int>(std::floor(relative.z / params_.cell_size));

    return {x, y, z};
}

HashCell* SpatialHashGrid::get_or_create_cell(const geometry::Point3D& point) {
    uint32_t hash = hash_point(point);

    // Check if cell exists and is active
    HashCell& cell = hash_table_[hash];
    if (!cell.is_active) {
        // Initialize new cell
        cell.clear();
        cell.cell_hash = hash;
        cell.is_active = true;

        // Calculate cell bounds
        auto [x, y, z] = get_grid_coordinates(point);
        cell.bounds.min_point = mesh_bounds_.min_point + geometry::Point3D(
            x * params_.cell_size,
            y * params_.cell_size,
            z * params_.cell_size
        );
        cell.bounds.max_point = cell.bounds.min_point + geometry::Point3D(
            params_.cell_size,
            params_.cell_size,
            params_.cell_size
        );
        cell.bounds.is_valid = true;

        // Update occupancy bitmap
        size_t bitmap_index = hash / 32;
        size_t bit_index = hash % 32;
        if (bitmap_index < occupancy_bitmap_.size()) {
            occupancy_bitmap_[bitmap_index] |= (1 << bit_index);
        }
    }

    return &cell;
}

void SpatialHashGrid::insert_triangle(size_t triangle_index, const geometry::Triangle& triangle) {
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

    // Find all grid cells that triangle overlaps
    auto [min_x, min_y, min_z] = get_grid_coordinates(tri_bbox.min_point);
    auto [max_x, max_y, max_z] = get_grid_coordinates(tri_bbox.max_point);

    // Insert triangle into all overlapping cells
    for (int x = min_x; x <= max_x; x++) {
        for (int y = min_y; y <= max_y; y++) {
            for (int z = min_z; z <= max_z; z++) {
                geometry::Point3D cell_center = mesh_bounds_.min_point + geometry::Point3D(
                    (x + 0.5) * params_.cell_size,
                    (y + 0.5) * params_.cell_size,
                    (z + 0.5) * params_.cell_size
                );

                HashCell* cell = get_or_create_cell(cell_center);
                cell->triangle_indices.push_back(triangle_index);
            }
        }
    }
}

std::pair<double, size_t> SpatialHashGrid::find_closest_triangle(
    const geometry::Point3D& point, double max_distance) const {

    double min_distance = max_distance;
    size_t closest_triangle = SIZE_MAX;

    // Get neighboring cells
    auto neighboring_cells = get_neighboring_cells(point, max_distance);

    // Search through neighboring cells
    for (const HashCell* cell : neighboring_cells) {
        if (!cell || cell->is_empty()) continue;

        for (size_t tri_idx : cell->triangle_indices) {
            if (tri_idx >= mesh_->triangles.size()) continue;

            const auto& triangle = mesh_->triangles[tri_idx];
            double distance = point_triangle_distance(point, triangle);

            if (distance < min_distance) {
                min_distance = distance;
                closest_triangle = tri_idx;
            }
        }
    }

    return {min_distance, closest_triangle};
}

std::vector<size_t> SpatialHashGrid::find_triangles_in_radius(
    const geometry::Point3D& point, double radius, bool use_cache) const {

    // Check cache first
    if (use_cache && params_.enable_caching) {
        size_t cache_key = hash_point(point);
        auto cache_it = query_cache_.find(cache_key);

        if (cache_it != query_cache_.end()) {
            auto& entry = cache_it->second;
            double current_time = std::chrono::duration<double>(
                std::chrono::high_resolution_clock::now().time_since_epoch()).count();

            // Check if cache entry is valid
            if (current_time - entry.timestamp < params_.cache_expiration &&
                (point - entry.query_point).length() < 1e-6 &&
                std::abs(radius - entry.query_radius) < 1e-6) {

                update_cache_stats(true);
                return entry.results;
            }
        }
    }

    update_cache_stats(false);

    // Perform actual search
    std::vector<size_t> triangles;
    std::unordered_set<size_t> seen_triangles; // Prevent duplicates

    auto neighboring_cells = get_neighboring_cells(point, radius);

    for (const HashCell* cell : neighboring_cells) {
        if (!cell || cell->is_empty()) continue;

        for (size_t tri_idx : cell->triangle_indices) {
            if (tri_idx >= mesh_->triangles.size()) continue;

            if (seen_triangles.insert(tri_idx).second) { // Not seen before
                const auto& triangle = mesh_->triangles[tri_idx];
                double distance = point_triangle_distance(point, triangle);

                if (distance <= radius) {
                    triangles.push_back(tri_idx);
                }
            }
        }
    }

    // Update cache
    if (use_cache && params_.enable_caching) {
        size_t cache_key = hash_point(point);
        QueryCacheEntry entry;
        entry.results = triangles;
        entry.timestamp = std::chrono::duration<double>(
            std::chrono::high_resolution_clock::now().time_since_epoch()).count();
        entry.query_point = point;
        entry.query_radius = radius;

        // Manage cache size (simple LRU)
        if (query_cache_.size() >= cache_size_) {
            // Remove oldest entry
            if (!lru_keys_.empty()) {
                query_cache_.erase(lru_keys_.front());
                lru_keys_.erase(lru_keys_.begin());
            }
        }

        query_cache_[cache_key] = entry;
        lru_keys_.push_back(cache_key);
    }

    return triangles;
}

RayIntersection SpatialHashGrid::cast_ray(const geometry::Point3D& origin,
                                         const geometry::Point3D& direction,
                                         double max_distance) const {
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
    geometry::Point3D cell_origin = mesh_bounds_.min_point + geometry::Point3D(
        current_i * params_.cell_size,
        current_j * params_.cell_size,
        current_k * params_.cell_size
    );

    double next_x = (direction.x > 0) ? cell_origin.x + params_.cell_size : cell_origin.x;
    double next_y = (direction.y > 0) ? cell_origin.y + params_.cell_size : cell_origin.y;
    double next_z = (direction.z > 0) ? cell_origin.z + params_.cell_size : cell_origin.z;

    double t_max_x = delta_x * std::abs(next_x - origin.x);
    double t_max_y = delta_y * std::abs(next_y - origin.y);
    double t_max_z = delta_z * std::abs(next_z - origin.z);

    double distance_traveled = 0.0;

    // Traverse grid cells along ray
    while (distance_traveled < max_distance) {
        // Get current cell
        geometry::Point3D cell_center = mesh_bounds_.min_point + geometry::Point3D(
            (current_i + 0.5) * params_.cell_size,
            (current_j + 0.5) * params_.cell_size,
            (current_k + 0.5) * params_.cell_size
        );

        uint32_t cell_hash = hash_cell(current_i, current_j, current_k);
        if (cell_hash < hash_table_.size()) {
            const HashCell& cell = hash_table_[cell_hash];

            if (!cell.is_empty()) {
                // Check triangles in current cell
                for (size_t tri_idx : cell.triangle_indices) {
                    if (tri_idx >= mesh_->triangles.size()) continue;

                    const auto& triangle = mesh_->triangles[tri_idx];
                    double intersection_distance;

                    if (ray_triangle_intersection(origin, direction, triangle, intersection_distance)) {
                        if (intersection_distance < result.distance && intersection_distance > 1e-10) {
                            result.hit = true;
                            result.distance = intersection_distance;
                            result.triangle_index = tri_idx;
                            result.point = origin + direction * intersection_distance;

                            // Calculate normal
                            geometry::Point3D edge1 = triangle.vertices[1] - triangle.vertices[0];
                            geometry::Point3D edge2 = triangle.vertices[2] - triangle.vertices[0];
                            result.normal = geometry::Point3D(
                                edge1.y * edge2.z - edge1.z * edge2.y,
                                edge1.z * edge2.x - edge1.x * edge2.z,
                                edge1.x * edge2.y - edge1.y * edge2.x
                            ).normalized();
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

        // Check if we're still in reasonable bounds
        if (distance_traveled > max_distance * 2) break;
    }

    return result;
}

std::vector<HashCell*> SpatialHashGrid::get_neighboring_cells(
    const geometry::Point3D& point, double radius) const {

    std::vector<HashCell*> neighboring_cells;

    // Calculate search radius in grid cells
    int cell_radius = static_cast<int>(std::ceil(radius / params_.cell_size)) + 1;

    auto [center_x, center_y, center_z] = get_grid_coordinates(point);

    // Iterate through neighboring cells
    for (int dx = -cell_radius; dx <= cell_radius; dx++) {
        for (int dy = -cell_radius; dy <= cell_radius; dy++) {
            for (int dz = -cell_radius; dz <= cell_radius; dz++) {
                // Skip cells that are too far
                double distance = std::sqrt(dx*dx + dy*dy + dz*dz) * params_.cell_size;
                if (distance > radius * 1.5) continue; // Allow some tolerance

                int x = center_x + dx;
                int y = center_y + dy;
                int z = center_z + dz;

                uint32_t hash = hash_cell(x, y, z);
                if (hash < hash_table_.size() && hash_table_[hash].is_active) {
                    neighboring_cells.push_back(const_cast<HashCell*>(&hash_table_[hash]));
                }
            }
        }
    }

    return neighboring_cells;
}

std::vector<size_t> SpatialHashGrid::find_triangles_in_box(const geometry::BoundingBox& bbox) const {
    std::vector<size_t> triangles;
    std::unordered_set<size_t> seen_triangles;

    auto [min_x, min_y, min_z] = get_grid_coordinates(bbox.min_point);
    auto [max_x, max_y, max_z] = get_grid_coordinates(bbox.max_point);

    for (int x = min_x; x <= max_x; x++) {
        for (int y = min_y; y <= max_y; y++) {
            for (int z = min_z; z <= max_z; z++) {
                uint32_t hash = hash_cell(x, y, z);
                if (hash < hash_table_.size() && hash_table_[hash].is_active) {
                    const HashCell& cell = hash_table_[hash];

                    for (size_t tri_idx : cell.triangle_indices) {
                        if (seen_triangles.insert(tri_idx).second) {
                            triangles.push_back(tri_idx);
                        }
                    }
                }
            }
        }
    }

    return triangles;
}

bool SpatialHashGrid::is_point_inside(const geometry::Point3D& point) const {
    // Cast ray in random direction and count intersections
    geometry::Point3D direction(1.0, 0.37, 0.73);
    direction = direction / direction.length();

    RayIntersection intersection = cast_ray(point, direction);
    return intersection.hit;
}

std::vector<std::pair<double, size_t>> SpatialHashGrid::find_k_nearest_neighbors(
    const geometry::Point3D& point, size_t k) const {

    std::vector<std::pair<double, size_t>> neighbors;

    // Start with radius search
    double search_radius = params_.cell_size;
    while (neighbors.size() < k && search_radius < params_.cell_size * 10) {
        auto triangles = find_triangles_in_radius(point, search_radius, false);

        for (size_t tri_idx : triangles) {
            if (tri_idx >= mesh_->triangles.size()) continue;

            const auto& triangle = mesh_->triangles[tri_idx];
            double distance = point_triangle_distance(point, triangle);
            neighbors.emplace_back(distance, tri_idx);
        }

        search_radius *= 2;
    }

    // Sort by distance and take k nearest
    std::sort(neighbors.begin(), neighbors.end());
    if (neighbors.size() > k) {
        neighbors.resize(k);
    }

    return neighbors;
}

void SpatialHashGrid::update_triangles(const std::vector<size_t>& updated_triangles) {
    // For dynamic mesh updates - remove old triangles and insert new ones
    // This is a simplified implementation

    for (size_t tri_idx : updated_triangles) {
        if (tri_idx >= mesh_->triangles.size()) continue;

        // Remove triangle from all cells (simplified - would need cell tracking)
        // For production, maintain triangle-to-cell mapping

        // Insert updated triangle
        insert_triangle(tri_idx, mesh_->triangles[tri_idx]);
    }

    // Clear cache since mesh has changed
    clear_cache();
}

void SpatialHashGrid::optimize_hash_table() {
    if (!params_.enable_compaction) return;

    // Compact hash table
    compact_hash_table();

    // Rehash if load factor is too high
    if (stats_.load_factor > 0.75) {
        size_t new_size = calculate_optimal_table_size();
        if (new_size > hash_table_.size()) {
            rehash_table(new_size);
        }
    }

    // Clear expired cache entries
    if (params_.enable_caching) {
        double current_time = std::chrono::duration<double>(
            std::chrono::high_resolution_clock::now().time_since_epoch()).count();

        auto it = query_cache_.begin();
        while (it != query_cache_.end()) {
            if (current_time - it->second.timestamp > params_.cache_expiration) {
                it = query_cache_.erase(it);
            } else {
                ++it;
            }
        }
    }
}

void SpatialHashGrid::clear_cache() {
    query_cache_.clear();
    lru_keys_.clear();
    stats_.cache_hits = 0;
    stats_.cache_misses = 0;
}

void SpatialHashGrid::compact_hash_table() {
    // Remove inactive cells and reorganize table
    size_t write_index = 0;
    size_t active_count = 0;

    for (size_t i = 0; i < hash_table_.size(); i++) {
        if (hash_table_[i].is_active) {
            if (write_index != i) {
                hash_table_[write_index] = std::move(hash_table_[i]);
            }
            write_index++;
            active_count++;
        }
    }

    // Resize to fit active cells
    hash_table_.resize(active_count);
}

void SpatialHashGrid::rehash_table(size_t new_size) {
    std::vector<HashCell> old_table = std::move(hash_table_);
    hash_table_.resize(new_size);

    // Rehash all active cells
    for (auto& old_cell : old_table) {
        if (old_cell.is_active) {
            // Recalculate hash for cell center
            uint32_t new_hash = hash_point(old_cell.bounds.center());
            if (new_hash < hash_table_.size()) {
                hash_table_[new_hash] = std::move(old_cell);
            }
        }
    }

    params_.hash_table_size = new_size;
    occupancy_bitmap_.resize((new_size + 31) / 32, 0);
}

size_t SpatialHashGrid::calculate_optimal_table_size() const {
    // Aim for load factor of 0.5-0.7
    double target_load_factor = 0.6;
    size_t active_cells = stats_.active_cells;

    return static_cast<size_t>(active_cells / target_load_factor);
}

void SpatialHashGrid::update_cache_stats(bool cache_hit) const {
    if (cache_hit) {
        stats_.cache_hits++;
    } else {
        stats_.cache_misses++;
    }
}

SpatialHashGrid::Stats SpatialHashGrid::get_statistics() const {
    Stats result = stats_;

    // Update dynamic statistics
    size_t occupied_cells = 0;
    size_t total_triangle_refs = 0;

    for (const auto& cell : hash_table_) {
        if (!cell.is_empty()) {
            occupied_cells++;
            total_triangle_refs += cell.triangle_indices.size();
        }
    }

    result.load_factor = static_cast<double>(occupied_cells) / hash_table_.size();
    if (occupied_cells > 0) {
        result.avg_triangles_per_cell = static_cast<double>(total_triangle_refs) / occupied_cells;
    }

    return result;
}

bool SpatialHashGrid::validate() const {
    // Check hash table integrity
    for (const auto& cell : hash_table_) {
        if (cell.is_active) {
            // Verify all triangle indices are valid
            for (size_t tri_idx : cell.triangle_indices) {
                if (tri_idx >= mesh_->triangles.size()) {
                    return false;
                }
            }

            // Verify cell bounds
            if (!cell.bounds.is_valid) {
                return false;
            }
        }
    }

    return true;
}

// Ray-triangle intersection implementation (same as other accelerators)
bool SpatialHashGrid::ray_triangle_intersection(const geometry::Point3D& ray_origin,
                                               const geometry::Point3D& ray_direction,
                                               const geometry::Triangle& triangle,
                                               double& distance) const {
    // Möller–Trumbore intersection algorithm
    geometry::Point3D edge1 = triangle.vertices[1] - triangle.vertices[0];
    geometry::Point3D edge2 = triangle.vertices[2] - triangle.vertices[0];

    geometry::Point3D h = geometry::Point3D(
        ray_direction.y * edge2.z - ray_direction.z * edge2.y,
        ray_direction.z * edge2.x - ray_direction.x * edge2.z,
        ray_direction.x * edge2.y - ray_direction.y * edge2.x
    );

    double a = edge1.x * h.x + edge1.y * h.y + edge1.z * h.z;

    if (a > -1e-10 && a < 1e-10) {
        return false; // Ray is parallel to triangle
    }

    double f = 1.0 / a;
    geometry::Point3D s = ray_origin - triangle.vertices[0];
    double u = f * (s.x * h.x + s.y * h.y + s.z * h.z);

    if (u < 0.0 || u > 1.0) {
        return false;
    }

    geometry::Point3D q = geometry::Point3D(
        s.y * edge1.z - s.z * edge1.y,
        s.z * edge1.x - s.x * edge1.z,
        s.x * edge1.y - s.y * edge1.x
    );

    double v = f * (ray_direction.x * q.x + ray_direction.y * q.y + ray_direction.z * q.z);

    if (v < 0.0 || u + v > 1.0) {
        return false;
    }

    double t = f * (edge2.x * q.x + edge2.y * q.y + edge2.z * q.z);

    if (t > 1e-10) {
        distance = t;
        return true;
    }

    return false;
}

double SpatialHashGrid::point_triangle_distance(const geometry::Point3D& point,
                                               const geometry::Triangle& triangle) const {
    // Proper point-to-triangle distance calculation
    const geometry::Point3D& a = triangle.vertices[0];
    const geometry::Point3D& b = triangle.vertices[1];
    const geometry::Point3D& c = triangle.vertices[2];

    geometry::Point3D ab = b - a;
    geometry::Point3D ac = c - a;
    geometry::Point3D ap = point - a;

    double d1 = ab.x * ap.x + ab.y * ap.y + ab.z * ap.z;
    double d2 = ac.x * ap.x + ac.y * ap.y + ac.z * ap.z;
    if (d1 <= 0.0 && d2 <= 0.0) {
        return (point - a).length();
    }

    geometry::Point3D bp = point - b;
    double d3 = ab.x * bp.x + ab.y * bp.y + ab.z * bp.z;
    double d4 = ac.x * bp.x + ac.y * bp.y + ac.z * bp.z;
    if (d3 >= 0.0 && d4 <= d3) {
        return (point - b).length();
    }

    double vc = d1 * d4 - d3 * d2;
    if (vc <= 0.0 && d1 >= 0.0 && d3 <= 0.0) {
        double v = d1 / (d1 - d3);
        geometry::Point3D closest = a + ab * v;
        return (point - closest).length();
    }

    geometry::Point3D cp = point - c;
    double d5 = ab.x * cp.x + ab.y * cp.y + ab.z * cp.z;
    double d6 = ac.x * cp.x + ac.y * cp.y + ac.z * cp.z;
    if (d6 >= 0.0 && d5 <= d6) {
        return (point - c).length();
    }

    double vb = d5 * d2 - d1 * d6;
    if (vb <= 0.0 && d2 >= 0.0 && d6 <= 0.0) {
        double w = d2 / (d2 - d6);
        geometry::Point3D closest = a + ac * w;
        return (point - closest).length();
    }

    double va = d3 * d6 - d5 * d4;
    if (va <= 0.0 && (d4 - d3) >= 0.0 && (d5 - d6) >= 0.0) {
        double w = (d4 - d3) / ((d4 - d3) + (d5 - d6));
        geometry::Point3D closest = b + (c - b) * w;
        return (point - closest).length();
    }

    double denom = 1.0 / (va + vb + vc);
    double v = vb * denom;
    double w = vc * denom;

    geometry::Point3D closest = a + ab * v + ac * w;
    return (point - closest).length();
}

// MultiResolutionSpatialHash implementation
MultiResolutionSpatialHash::MultiResolutionSpatialHash(
    const geometry::Mesh& mesh,
    const std::vector<double>& resolutions) : cell_sizes_(resolutions) {

    // Create hash grids for each resolution
    for (double cell_size : resolutions) {
        SpatialHashParams params;
        params.cell_size = cell_size;
        params.adaptive_sizing = false; // Use specified cell size

        resolutions_.emplace_back(std::make_unique<SpatialHashGrid>(mesh, params));
    }
}

std::vector<size_t> MultiResolutionSpatialHash::find_triangles_multi_resolution(
    const geometry::Point3D& point, double radius) const {

    // Select optimal resolution
    size_t resolution_idx = select_optimal_resolution(point, radius);

    // Use selected resolution
    return resolutions_[resolution_idx]->find_triangles_in_radius(point, radius, false);
}

size_t MultiResolutionSpatialHash::select_optimal_resolution(
    const geometry::Point3D& point, double radius) const {

    // Simple heuristic: select resolution where cell size is closest to query radius
    size_t best_resolution = 0;
    double best_diff = std::abs(cell_sizes_[0] - radius);

    for (size_t i = 1; i < cell_sizes_.size(); i++) {
        double diff = std::abs(cell_sizes_[i] - radius);
        if (diff < best_diff) {
            best_diff = diff;
            best_resolution = i;
        }
    }

    return best_resolution;
}

} // namespace performance
} // namespace turbo_snail