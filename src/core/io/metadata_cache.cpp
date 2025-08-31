#include "metadata_cache.hpp"
#include "../../utils/logging.hpp"
#include <fstream>
#include <filesystem>
#include <sstream>
#include <iomanip>
#include <openssl/md5.h> // Would need OpenSSL or similar for hashing

namespace mako::io {

// MeshAnalysisMetadata implementation
std::string MeshAnalysisMetadata::serialize() const {
    std::ostringstream oss;
    oss << "is_manifold=" << is_manifold << "\n";
    oss << "is_watertight=" << is_watertight << "\n";
    oss << "volume=" << std::fixed << std::setprecision(6) << volume << "\n";
    oss << "surface_area=" << surface_area << "\n";
    oss << "triangle_count=" << triangle_count << "\n";
    oss << "bounding_box=" << metadata_utils::bbox_to_string(bounding_box) << "\n";
    return oss.str();
}

bool MeshAnalysisMetadata::deserialize(const std::string& data) {
    std::istringstream iss(data);
    std::string line;
    
    while (std::getline(iss, line)) {
        size_t eq_pos = line.find('=');
        if (eq_pos == std::string::npos) continue;
        
        std::string key = line.substr(0, eq_pos);
        std::string value = line.substr(eq_pos + 1);
        
        if (key == "is_manifold") {
            is_manifold = (value == "1");
        } else if (key == "is_watertight") {
            is_watertight = (value == "1");
        } else if (key == "volume") {
            volume = std::stod(value);
        } else if (key == "surface_area") {
            surface_area = std::stod(value);
        } else if (key == "triangle_count") {
            triangle_count = std::stoull(value);
        } else if (key == "bounding_box") {
            bounding_box = metadata_utils::string_to_bbox(value);
        }
    }
    
    return true;
}

// ThicknessMetadata implementation
std::string ThicknessMetadata::serialize() const {
    std::ostringstream oss;
    oss << "min_thickness=" << std::fixed << std::setprecision(6) << min_thickness << "\n";
    oss << "max_thickness=" << max_thickness << "\n";
    oss << "average_thickness=" << average_thickness << "\n";
    oss << "thin_areas_count=" << thin_areas.size() << "\n";
    
    for (const auto& point : thin_areas) {
        oss << "thin_area=" << metadata_utils::point3d_to_string(point) << "\n";
    }
    
    return oss.str();
}

bool ThicknessMetadata::deserialize(const std::string& data) {
    std::istringstream iss(data);
    std::string line;
    thin_areas.clear();
    
    while (std::getline(iss, line)) {
        size_t eq_pos = line.find('=');
        if (eq_pos == std::string::npos) continue;
        
        std::string key = line.substr(0, eq_pos);
        std::string value = line.substr(eq_pos + 1);
        
        if (key == "min_thickness") {
            min_thickness = std::stod(value);
        } else if (key == "max_thickness") {
            max_thickness = std::stod(value);
        } else if (key == "average_thickness") {
            average_thickness = std::stod(value);
        } else if (key == "thin_area") {
            thin_areas.push_back(metadata_utils::string_to_point3d(value));
        }
    }
    
    return true;
}

// OverhangMetadata implementation
std::string OverhangMetadata::serialize() const {
    std::ostringstream oss;
    oss << "max_overhang_angle=" << std::fixed << std::setprecision(6) << max_overhang_angle << "\n";
    oss << "total_overhang_area=" << total_overhang_area << "\n";
    oss << "overhang_triangles_count=" << overhang_triangles.size() << "\n";
    
    for (size_t triangle_idx : overhang_triangles) {
        oss << "overhang_triangle=" << triangle_idx << "\n";
    }
    
    return oss.str();
}

bool OverhangMetadata::deserialize(const std::string& data) {
    std::istringstream iss(data);
    std::string line;
    overhang_triangles.clear();
    
    while (std::getline(iss, line)) {
        size_t eq_pos = line.find('=');
        if (eq_pos == std::string::npos) continue;
        
        std::string key = line.substr(0, eq_pos);
        std::string value = line.substr(eq_pos + 1);
        
        if (key == "max_overhang_angle") {
            max_overhang_angle = std::stod(value);
        } else if (key == "total_overhang_area") {
            total_overhang_area = std::stod(value);
        } else if (key == "overhang_triangle") {
            overhang_triangles.push_back(std::stoull(value));
        }
    }
    
    return true;
}

// OrientationMetadata implementation
std::string OrientationMetadata::serialize() const {
    std::ostringstream oss;
    oss << "orientation_count=" << orientation_scores.size() << "\n";
    
    for (const auto& score : orientation_scores) {
        oss << "orientation=" << std::fixed << std::setprecision(6)
            << score.rotation_x << "," << score.rotation_y << "," << score.rotation_z << ","
            << score.quality_score << "," << score.print_time_score << ","
            << score.material_score << "," << score.combined_score << "\n";
    }
    
    oss << "best_orientation=" 
        << best_orientation.rotation_x << "," << best_orientation.rotation_y << "," 
        << best_orientation.rotation_z << "," << best_orientation.quality_score << ","
        << best_orientation.print_time_score << "," << best_orientation.material_score << ","
        << best_orientation.combined_score << "\n";
    
    return oss.str();
}

bool OrientationMetadata::deserialize(const std::string& data) {
    std::istringstream iss(data);
    std::string line;
    orientation_scores.clear();
    
    while (std::getline(iss, line)) {
        size_t eq_pos = line.find('=');
        if (eq_pos == std::string::npos) continue;
        
        std::string key = line.substr(0, eq_pos);
        std::string value = line.substr(eq_pos + 1);
        
        if (key == "orientation" || key == "best_orientation") {
            std::istringstream value_stream(value);
            std::string item;
            std::vector<double> values;
            
            while (std::getline(value_stream, item, ',')) {
                values.push_back(std::stod(item));
            }
            
            if (values.size() >= 7) {
                OrientationScore score;
                score.rotation_x = values[0];
                score.rotation_y = values[1];
                score.rotation_z = values[2];
                score.quality_score = values[3];
                score.print_time_score = values[4];
                score.material_score = values[5];
                score.combined_score = values[6];
                
                if (key == "orientation") {
                    orientation_scores.push_back(score);
                } else {
                    best_orientation = score;
                }
            }
        }
    }
    
    return true;
}

// MetadataCache implementation
void MetadataCache::store_metadata(const std::string& file_path, 
                                  std::unique_ptr<CachedMetadata> metadata) {
    ensure_cache_directory_exists();
    
    std::string cache_key = get_cache_key(file_path, metadata->get_type());
    std::string cache_file = get_cache_file_path(cache_key);
    
    // Set file hash
    metadata->source_file_hash = calculate_file_hash(file_path);
    
    // Write to file
    std::ofstream file(cache_file);
    if (file.is_open()) {
        file << "hash=" << metadata->source_file_hash << "\n";
        file << "timestamp=" << std::chrono::duration_cast<std::chrono::seconds>(
            metadata->creation_time.time_since_epoch()).count() << "\n";
        file << "data_begin\n";
        file << metadata->serialize();
        file << "data_end\n";
        file.close();
        
        utils::Logger::instance().debug("Stored metadata for " + file_path);
    }
    
    // Store in memory cache if there's room
    if (memory_cache_.size() < max_memory_entries_) {
        memory_cache_[cache_key] = std::move(metadata);
    }
    
    cleanup_cache_if_needed();
}

std::unique_ptr<CachedMetadata> MetadataCache::retrieve_metadata(const std::string& file_path, 
                                                               MetadataType type) {
    std::string cache_key = get_cache_key(file_path, type);
    
    // Check memory cache first
    auto it = memory_cache_.find(cache_key);
    if (it != memory_cache_.end()) {
        if (is_cache_valid(file_path, it->second->source_file_hash)) {
            // Return a copy (would need proper clone method in real implementation)
            utils::Logger::instance().debug("Retrieved metadata from memory cache for " + file_path);
            return create_metadata(type);
        } else {
            memory_cache_.erase(it);
        }
    }
    
    // Check file cache
    std::string cache_file = get_cache_file_path(cache_key);
    std::ifstream file(cache_file);
    if (!file.is_open()) {
        return nullptr;
    }
    
    std::string line;
    std::string cached_hash;
    std::string data_section;
    bool in_data_section = false;
    
    while (std::getline(file, line)) {
        if (line.find("hash=") == 0) {
            cached_hash = line.substr(5);
        } else if (line == "data_begin") {
            in_data_section = true;
        } else if (line == "data_end") {
            break;
        } else if (in_data_section) {
            data_section += line + "\n";
        }
    }
    
    if (!is_cache_valid(file_path, cached_hash)) {
        std::filesystem::remove(cache_file);
        return nullptr;
    }
    
    auto metadata = create_metadata(type);
    if (metadata && metadata->deserialize(data_section)) {
        metadata->source_file_hash = cached_hash;
        utils::Logger::instance().debug("Retrieved metadata from file cache for " + file_path);
        return metadata;
    }
    
    return nullptr;
}

bool MetadataCache::has_metadata(const std::string& file_path, MetadataType type) {
    std::string cache_key = get_cache_key(file_path, type);
    
    // Check memory cache
    if (memory_cache_.find(cache_key) != memory_cache_.end()) {
        return true;
    }
    
    // Check file cache
    std::string cache_file = get_cache_file_path(cache_key);
    return std::filesystem::exists(cache_file);
}

void MetadataCache::set_cache_directory(const std::string& directory) {
    cache_directory_ = directory;
    ensure_cache_directory_exists();
}

void MetadataCache::ensure_cache_directory_exists() {
    std::filesystem::create_directories(cache_directory_);
}

std::string MetadataCache::get_cache_key(const std::string& file_path, MetadataType type) {
    std::ostringstream oss;
    oss << std::filesystem::path(file_path).filename().string() << "_" 
        << static_cast<int>(type);
    return oss.str();
}

std::string MetadataCache::get_cache_file_path(const std::string& cache_key) {
    return cache_directory_ + "/" + cache_key + ".cache";
}

std::string MetadataCache::calculate_file_hash(const std::string& file_path) {
    // Simplified hash - in practice would use proper hashing
    std::filesystem::path path(file_path);
    if (!std::filesystem::exists(path)) {
        return "";
    }
    
    auto ftime = std::filesystem::last_write_time(path);
    auto fsize = std::filesystem::file_size(path);
    
    std::ostringstream oss;
    oss << fsize << "_" << ftime.time_since_epoch().count();
    return oss.str();
}

bool MetadataCache::is_cache_valid(const std::string& file_path, const std::string& cached_hash) {
    return calculate_file_hash(file_path) == cached_hash;
}

std::unique_ptr<CachedMetadata> MetadataCache::create_metadata(MetadataType type) {
    switch (type) {
        case MetadataType::MESH_ANALYSIS:
            return std::make_unique<MeshAnalysisMetadata>();
        case MetadataType::THICKNESS_MAP:
            return std::make_unique<ThicknessMetadata>();
        case MetadataType::OVERHANG_ANALYSIS:
            return std::make_unique<OverhangMetadata>();
        case MetadataType::ORIENTATION_SCORES:
            return std::make_unique<OrientationMetadata>();
        default:
            return nullptr;
    }
}

void MetadataCache::cleanup_cache_if_needed() {
    // Simple cleanup - remove oldest entries if cache is too large
    // In practice would implement more sophisticated LRU or size-based cleanup
}

// Utility functions
namespace metadata_utils {
    std::string point3d_to_string(const geometry::Point3D& point) {
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(6) 
            << point.x << "," << point.y << "," << point.z;
        return oss.str();
    }
    
    geometry::Point3D string_to_point3d(const std::string& str) {
        std::istringstream iss(str);
        std::string item;
        std::vector<double> coords;
        
        while (std::getline(iss, item, ',')) {
            coords.push_back(std::stod(item));
        }
        
        if (coords.size() >= 3) {
            return geometry::Point3D(coords[0], coords[1], coords[2]);
        }
        return geometry::Point3D(0, 0, 0);
    }
    
    std::string bbox_to_string(const geometry::Mesh::BoundingBox& bbox) {
        if (!bbox.is_valid) {
            return "invalid";
        }
        
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(6)
            << bbox.min_point.x << "," << bbox.min_point.y << "," << bbox.min_point.z << ","
            << bbox.max_point.x << "," << bbox.max_point.y << "," << bbox.max_point.z;
        return oss.str();
    }
    
    geometry::Mesh::BoundingBox string_to_bbox(const std::string& str) {
        geometry::Mesh::BoundingBox bbox;
        
        if (str == "invalid") {
            bbox.is_valid = false;
            return bbox;
        }
        
        std::istringstream iss(str);
        std::string item;
        std::vector<double> coords;
        
        while (std::getline(iss, item, ',')) {
            coords.push_back(std::stod(item));
        }
        
        if (coords.size() >= 6) {
            bbox.min_point = geometry::Point3D(coords[0], coords[1], coords[2]);
            bbox.max_point = geometry::Point3D(coords[3], coords[4], coords[5]);
            bbox.is_valid = true;
        }
        
        return bbox;
    }
}

} // namespace mako::io