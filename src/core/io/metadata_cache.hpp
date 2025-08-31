#pragma once

#include "../geometry/geometry_types.hpp"
#include <string>
#include <unordered_map>
#include <vector>
#include <memory>
#include <chrono>

namespace mako::io {

// Metadata types that can be cached
enum class MetadataType {
    MESH_ANALYSIS,
    THICKNESS_MAP,
    OVERHANG_ANALYSIS,
    SUPPORT_REGIONS,
    FEATURE_DETECTION,
    ORIENTATION_SCORES
};

// Base metadata class
class CachedMetadata {
public:
    virtual ~CachedMetadata() = default;
    virtual MetadataType get_type() const = 0;
    virtual std::string serialize() const = 0;
    virtual bool deserialize(const std::string& data) = 0;
    
    std::chrono::system_clock::time_point creation_time = std::chrono::system_clock::now();
    std::string source_file_hash;
};

// Mesh analysis metadata
class MeshAnalysisMetadata : public CachedMetadata {
public:
    MetadataType get_type() const override { return MetadataType::MESH_ANALYSIS; }
    std::string serialize() const override;
    bool deserialize(const std::string& data) override;
    
    bool is_manifold = false;
    bool is_watertight = false;
    double volume = 0.0;
    double surface_area = 0.0;
    size_t triangle_count = 0;
    geometry::Mesh::BoundingBox bounding_box;
};

// Thickness analysis metadata
class ThicknessMetadata : public CachedMetadata {
public:
    MetadataType get_type() const override { return MetadataType::THICKNESS_MAP; }
    std::string serialize() const override;
    bool deserialize(const std::string& data) override;
    
    double min_thickness = 0.0;
    double max_thickness = 0.0;
    double average_thickness = 0.0;
    std::vector<geometry::Point3D> thin_areas;
};

// Overhang analysis metadata
class OverhangMetadata : public CachedMetadata {
public:
    MetadataType get_type() const override { return MetadataType::OVERHANG_ANALYSIS; }
    std::string serialize() const override;
    bool deserialize(const std::string& data) override;
    
    std::vector<size_t> overhang_triangles;
    double max_overhang_angle = 0.0;
    double total_overhang_area = 0.0;
};

// Orientation scoring metadata
class OrientationMetadata : public CachedMetadata {
public:
    MetadataType get_type() const override { return MetadataType::ORIENTATION_SCORES; }
    std::string serialize() const override;
    bool deserialize(const std::string& data) override;
    
    struct OrientationScore {
        double rotation_x, rotation_y, rotation_z;
        double quality_score;
        double print_time_score;
        double material_score;
        double combined_score;
    };
    
    std::vector<OrientationScore> orientation_scores;
    OrientationScore best_orientation;
};

// Metadata cache manager
class MetadataCache {
public:
    // Singleton access
    static MetadataCache& instance() {
        static MetadataCache instance;
        return instance;
    }
    
    // Cache operations
    void store_metadata(const std::string& file_path, 
                       std::unique_ptr<CachedMetadata> metadata);
    
    std::unique_ptr<CachedMetadata> retrieve_metadata(const std::string& file_path, 
                                                     MetadataType type);
    
    bool has_metadata(const std::string& file_path, MetadataType type);
    
    void clear_metadata(const std::string& file_path);
    void clear_all_metadata();
    
    // Cache management
    void set_cache_directory(const std::string& directory);
    void set_max_cache_size(size_t max_size_mb);
    void cleanup_old_entries(std::chrono::hours max_age = std::chrono::hours(24 * 7)); // Default 1 week
    
    // Statistics
    size_t get_cache_size() const;
    size_t get_entry_count() const;
    std::vector<std::string> get_cached_files() const;
    
private:
    MetadataCache() = default;
    ~MetadataCache() = default;
    
    // Disable copy constructor and assignment
    MetadataCache(const MetadataCache&) = delete;
    MetadataCache& operator=(const MetadataCache&) = delete;
    
    // Cache storage
    std::string cache_directory_ = "cache/metadata";
    size_t max_cache_size_mb_ = 100;
    
    // Helper functions
    std::string get_cache_key(const std::string& file_path, MetadataType type);
    std::string get_cache_file_path(const std::string& cache_key);
    std::string calculate_file_hash(const std::string& file_path);
    bool is_cache_valid(const std::string& file_path, const std::string& cached_hash);
    void ensure_cache_directory_exists();
    void cleanup_cache_if_needed();
    
    // Metadata factory
    std::unique_ptr<CachedMetadata> create_metadata(MetadataType type);
    
    // In-memory cache for frequently accessed metadata
    std::unordered_map<std::string, std::unique_ptr<CachedMetadata>> memory_cache_;
    size_t max_memory_entries_ = 100;
};

// Helper functions for metadata serialization
namespace metadata_utils {
    std::string point3d_to_string(const geometry::Point3D& point);
    geometry::Point3D string_to_point3d(const std::string& str);
    
    std::string bbox_to_string(const geometry::Mesh::BoundingBox& bbox);
    geometry::Mesh::BoundingBox string_to_bbox(const std::string& str);
}

} // namespace mako::io