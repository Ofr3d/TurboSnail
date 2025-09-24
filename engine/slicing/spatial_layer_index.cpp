/**
 * @file spatial_layer_index.cpp
 * @brief Implementation of Spatial Layer Indexing
 */

#include "spatial_layer_index.hpp"
#include "../../utils/logging.hpp"
#include <algorithm>
#include <numeric>
#include <sstream>

namespace turbo_snail {
namespace geometry {

SpatialLayerIndex::SpatialLayerIndex(double bucket_size_mm)
    : bucket_size_mm_(bucket_size_mm), min_z_(0.0), max_z_(0.0),
      total_triangles_(0), index_built_(false) {

    // Validate bucket size
    if (bucket_size_mm <= 0.0) {
        bucket_size_mm_ = 1.0; // Default to 1mm
        utils::Logger::instance().warn("⚠️ Invalid bucket size, using default 1.0mm");
    }
}

bool SpatialLayerIndex::build_index(const Mesh& mesh) {
    if (mesh.triangles.empty()) {
        utils::Logger::instance().warn("⚠️ Cannot build spatial index: empty mesh");
        return false;
    }

    clear();

    auto start_time = std::chrono::high_resolution_clock::now();

    // Calculate mesh Z bounds
    min_z_ = std::numeric_limits<double>::max();
    max_z_ = -std::numeric_limits<double>::max();

    for (const auto& triangle : mesh.triangles) {
        for (const auto& vertex : triangle.vertices) {
            min_z_ = std::min(min_z_, vertex.z);
            max_z_ = std::max(max_z_, vertex.z);
        }
    }

    // Handle degenerate case
    if (max_z_ - min_z_ < 1e-10) {
        utils::Logger::instance().warn("⚠️ Mesh has negligible Z extent, indexing disabled");
        return false;
    }

    // Calculate number of buckets needed
    double z_range = max_z_ - min_z_;
    int num_buckets = static_cast<int>(std::ceil(z_range / bucket_size_mm_)) + 1;

    // Limit bucket count for memory efficiency
    const int MAX_BUCKETS = 10000;
    if (num_buckets > MAX_BUCKETS) {
        double adjusted_bucket_size = z_range / MAX_BUCKETS;
        num_buckets = MAX_BUCKETS;
        bucket_size_mm_ = adjusted_bucket_size;
        utils::Logger::instance().info("📏 Adjusted bucket size to " +
                                      std::to_string(bucket_size_mm_) + "mm for memory efficiency");
    }

    // Initialize buckets
    buckets_.resize(num_buckets);
    for (auto& bucket : buckets_) {
        bucket = ZBucket();
    }

    // Add triangles to buckets
    total_triangles_ = 0;
    for (size_t i = 0; i < mesh.triangles.size(); ++i) {
        const auto& triangle = mesh.triangles[i];
        IndexedTriangle indexed_tri(triangle, static_cast<int>(i));

        // Calculate Z bounds for this triangle
        double tri_min_z = std::min({triangle.vertices[0].z, triangle.vertices[1].z, triangle.vertices[2].z});
        double tri_max_z = std::max({triangle.vertices[0].z, triangle.vertices[1].z, triangle.vertices[2].z});

        // Find bucket range for this triangle
        int min_bucket = get_bucket_index(tri_min_z);
        int max_bucket = get_bucket_index(tri_max_z);

        // Add triangle to all relevant buckets
        for (int bucket_idx = min_bucket; bucket_idx <= max_bucket && bucket_idx < num_buckets; ++bucket_idx) {
            buckets_[bucket_idx].add_triangle(indexed_tri);
        }

        total_triangles_++;
    }

    // Optimize the index
    optimize_bucket_sizes();
    sort_buckets_for_cache_efficiency();

    index_built_ = true;

    auto end_time = std::chrono::high_resolution_clock::now();
    auto build_time = std::chrono::duration<double>(end_time - start_time).count();

    utils::Logger::instance().info("✅ Spatial layer index built: " +
                                  std::to_string(total_triangles_) + " triangles, " +
                                  std::to_string(num_buckets) + " buckets, " +
                                  std::to_string(build_time) + "s");

    return true;
}

std::vector<IndexedTriangle> SpatialLayerIndex::get_triangles_in_z_range(double z_min, double z_max) const {
    std::vector<IndexedTriangle> result;

    if (!index_built_ || buckets_.empty()) {
        return result;
    }

    // Get bucket range
    auto bucket_range = get_bucket_range(z_min, z_max);
    if (bucket_range.first >= bucket_range.second) {
        return result;
    }

    // Collect triangles from relevant buckets
    size_t estimated_size = (bucket_range.second - bucket_range.first + 1) * 10;
    result.reserve(estimated_size);

    for (int bucket_idx = bucket_range.first; bucket_idx <= bucket_range.second && bucket_idx < static_cast<int>(buckets_.size()); ++bucket_idx) {
        const auto& bucket = buckets_[bucket_idx];

        // Early rejection at bucket level
        if (bucket.intersects_z_range(z_min, z_max)) {
            for (const auto& tri : bucket.triangles) {
                // Final intersection test at triangle level
                if (tri.max_z >= z_min && tri.min_z <= z_max) {
                    result.push_back(tri);
                }
            }
        }
    }

    // Remove duplicates (triangles can span multiple buckets)
    std::sort(result.begin(), result.end(), [](const IndexedTriangle& a, const IndexedTriangle& b) {
        return a.triangle_id < b.triangle_id;
    });

    result.erase(std::unique(result.begin(), result.end(), [](const IndexedTriangle& a, const IndexedTriangle& b) {
        return a.triangle_id == b.triangle_id;
    }), result.end());

    return result;
}

std::vector<IndexedTriangle> SpatialLayerIndex::get_triangles_for_layer(double z_height, double tolerance) const {
    return get_triangles_in_z_range(z_height - tolerance, z_height + tolerance);
}

bool SpatialLayerIndex::has_triangles_in_z_range(double z_min, double z_max) const {
    if (!index_built_ || buckets_.empty()) {
        return false;
    }

    auto bucket_range = get_bucket_range(z_min, z_max);
    if (bucket_range.first >= bucket_range.second) {
        return false;
    }

    for (int bucket_idx = bucket_range.first; bucket_idx <= bucket_range.second && bucket_idx < static_cast<int>(buckets_.size()); ++bucket_idx) {
        const auto& bucket = buckets_[bucket_idx];
        if (bucket.intersects_z_range(z_min, z_max) && !bucket.triangles.empty()) {
            return true;
        }
    }

    return false;
}

std::string SpatialLayerIndex::get_statistics() const {
    std::ostringstream oss;

    oss << "Spatial Layer Index Statistics:\n";
    oss << "  Total triangles: " << total_triangles_ << "\n";
    oss << "  Bucket count: " << buckets_.size() << "\n";
    oss << "  Bucket size: " << bucket_size_mm_ << "mm\n";
    oss << "  Z range: " << min_z_ << " to " << max_z_ << "mm\n";
    oss << "  Memory usage: " << get_memory_usage_mb() << "MB\n";
    oss << "  Index built: " << (index_built_ ? "Yes" : "No") << "\n";

    if (index_built_ && !buckets_.empty()) {
        // Calculate average triangles per bucket
        size_t total_tris_in_buckets = 0;
        size_t non_empty_buckets = 0;
        size_t max_bucket_size = 0;

        for (const auto& bucket : buckets_) {
            total_tris_in_buckets += bucket.triangles.size();
            if (!bucket.triangles.empty()) {
                non_empty_buckets++;
                max_bucket_size = std::max(max_bucket_size, bucket.triangles.size());
            }
        }

        double avg_tris_per_bucket = non_empty_buckets > 0 ?
            static_cast<double>(total_tris_in_buckets) / non_empty_buckets : 0.0;

        oss << "  Non-empty buckets: " << non_empty_buckets << "\n";
        oss << "  Average triangles per bucket: " << avg_tris_per_bucket << "\n";
        oss << "  Max bucket size: " << max_bucket_size << "\n";
        oss << "  Storage efficiency: " << (total_tris_in_buckets > 0 ?
            (100.0 * total_triangles_ / total_tris_in_buckets) : 0.0) << "%\n";
    }

    return oss.str();
}

void SpatialLayerIndex::clear() {
    buckets_.clear();
    total_triangles_ = 0;
    index_built_ = false;
    min_z_ = 0.0;
    max_z_ = 0.0;
}

double SpatialLayerIndex::get_memory_usage_mb() const {
    size_t memory_bytes = 0;

    // Bucket vector overhead
    memory_bytes += sizeof(ZBucket) * buckets_.capacity();

    // Triangle data in buckets
    for (const auto& bucket : buckets_) {
        memory_bytes += sizeof(IndexedTriangle) * bucket.triangles.capacity();
    }

    return memory_bytes / (1024.0 * 1024.0);
}

int SpatialLayerIndex::get_bucket_index(double z) const {
    if (z < min_z_) return 0;
    if (z > max_z_) return static_cast<int>(buckets_.size()) - 1;

    double relative_z = z - min_z_;
    int index = static_cast<int>(relative_z / bucket_size_mm_);
    return std::max(0, std::min(static_cast<int>(buckets_.size()) - 1, index));
}

std::pair<int, int> SpatialLayerIndex::get_bucket_range(double z_min, double z_max) const {
    int min_bucket = get_bucket_index(z_min);
    int max_bucket = get_bucket_index(z_max);
    return {min_bucket, max_bucket};
}

void SpatialLayerIndex::optimize_bucket_sizes() {
    // This is a placeholder for more advanced optimization
    // In a full implementation, we could:
    // - Merge nearly empty buckets
    // - Split overly dense buckets
    // - Use adaptive bucket sizes based on triangle density

    // For now, just ensure reasonable bucket counts
    if (buckets_.size() > 1000) {
        utils::Logger::instance().info("📊 Large bucket count detected: " +
                                      std::to_string(buckets_.size()) + " buckets");
    }
}

void SpatialLayerIndex::sort_buckets_for_cache_efficiency() {
    // Sort triangles within each bucket by Z position for better cache locality
    for (auto& bucket : buckets_) {
        std::sort(bucket.triangles.begin(), bucket.triangles.end(),
                  [](const IndexedTriangle& a, const IndexedTriangle& b) {
                      return a.min_z < b.min_z;
                  });
    }
}

// EarlyRejectionFilter implementation

EarlyRejectionFilter::EarlyRejectionFilter()
    : precomputed_(false), total_tests_(0), rejected_tests_(0) {}

bool EarlyRejectionFilter::precompute_z_bounds(const Mesh& mesh) {
    if (mesh.triangles.empty()) {
        return false;
    }

    clear();

    auto start_time = std::chrono::high_resolution_clock::now();

    // Precompute Z bounds for all triangles
    triangle_z_bounds_.reserve(mesh.triangles.size());

    for (size_t i = 0; i < mesh.triangles.size(); ++i) {
        const auto& triangle = mesh.triangles[i];

        TriangleZBounds bounds;
        bounds.triangle_id = static_cast<int>(i);
        bounds.min_z = std::min({triangle.vertices[0].z, triangle.vertices[1].z, triangle.vertices[2].z});
        bounds.max_z = std::max({triangle.vertices[0].z, triangle.vertices[1].z, triangle.vertices[2].z});

        triangle_z_bounds_.push_back(bounds);
    }

    optimize_storage_layout();
    precomputed_ = true;

    auto end_time = std::chrono::high_resolution_clock::now();
    auto precompute_time = std::chrono::duration<double>(end_time - start_time).count();

    utils::Logger::instance().info("✅ Early rejection filter precomputed: " +
                                  std::to_string(mesh.triangles.size()) + " triangles, " +
                                  std::to_string(precompute_time) + "s");

    return true;
}

bool EarlyRejectionFilter::can_reject_triangle(int triangle_id, double z_height, double tolerance) const {
    if (!precomputed_ || triangle_id < 0 || triangle_id >= static_cast<int>(triangle_z_bounds_.size())) {
        return false;
    }

    total_tests_++;

    const auto& bounds = triangle_z_bounds_[triangle_id];

    // Check if triangle is completely above or below the plane
    if (bounds.max_z < z_height - tolerance || bounds.min_z > z_height + tolerance) {
        rejected_tests_++;
        return true; // Can reject
    }

    return false; // Cannot reject - intersection possible
}

std::string EarlyRejectionFilter::get_statistics() const {
    std::ostringstream oss;

    oss << "Early Rejection Filter Statistics:\n";
    oss << "  Precomputed: " << (precomputed_ ? "Yes" : "No") << "\n";
    oss << "  Total tests: " << total_tests_ << "\n";
    oss << "  Rejected tests: " << rejected_tests_ << "\n";

    if (total_tests_ > 0) {
        double rejection_rate = 100.0 * rejected_tests_ / total_tests_;
        oss << "  Rejection rate: " << rejection_rate << "%\n";
    }

    if (precomputed_) {
        oss << "  Memory usage: " << (sizeof(TriangleZBounds) * triangle_z_bounds_.capacity() / (1024.0 * 1024.0)) << "MB\n";
    }

    return oss.str();
}

void EarlyRejectionFilter::clear() {
    triangle_z_bounds_.clear();
    precomputed_ = false;
    total_tests_ = 0;
    rejected_tests_ = 0;
}

void EarlyRejectionFilter::optimize_storage_layout() {
    // Sort by min_z for better cache performance during range queries
    std::sort(triangle_z_bounds_.begin(), triangle_z_bounds_.end(),
              [](const TriangleZBounds& a, const TriangleZBounds& b) {
                  return a.min_z < b.min_z;
              });
}

} // namespace geometry
} // namespace turbo_snail