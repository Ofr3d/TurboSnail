/**
 * @file cache_integration_example.ipp
 * @brief Implementation of cache integration examples
 */

namespace turbo_snail {
namespace cache_integration {

// CachedMeshLoader implementation
CachedMeshLoader::CachedMeshLoader(const cache::CacheConfig& cache_config) {
    // Initialize cache manager with file-specific configuration
    cache::CacheConfig file_cache_config = cache_config;
    file_cache_config.l1_max_size_mb = 256; // 256MB for file cache
    file_cache_config.l2_max_size_gb = 5;   // 5GB for disk cache

    cache_manager_ = std::make_unique<cache::FileCacheManager>(file_cache_config);
    key_manager_ = std::make_unique<cache::CacheKeyManager>();

    utils::Logger::instance().info("CachedMeshLoader initialized");
}

std::pair<io::LoadedModel, bool> CachedMeshLoader::load_mesh_cached(
    const std::string& filename,
    const io::LoadingParameters& params) {

    auto start_time = std::chrono::high_resolution_clock::now();

    // Generate cache key
    cache::CacheKey key = generate_mesh_key(filename, params);

    // Try to get from cache
    auto [result, cached_data] = cache_manager_->get_with_fallback(key, [&]() -> std::vector<char> {
        // Cache miss - load the mesh
        io::MultiFormatLoader loader;
        auto model = loader.load_model(filename, params);
        return serialize_model(model);
    });

    auto end_time = std::chrono::high_resolution_clock::now();
    double access_time = std::chrono::duration<double, std::milli>(end_time - start_time).count();

    io::LoadedModel model = deserialize_model(cached_data);

    if (result == cache::CacheResult::HIT) {
        hit_count_++;
        utils::Logger::instance().debug("Mesh cache hit for: " + filename +
                                      " (saved " + std::to_string(access_time) + "ms)");
    } else {
        miss_count_++;
        utils::Logger::instance().debug("Mesh cache miss for: " + filename +
                                      " (took " + std::to_string(access_time) + "ms)");
    }

    return {model, result == cache::CacheResult::HIT};
}

void CachedMeshLoader::preload_meshes(const std::vector<std::string>& mesh_files) {
    utils::Logger::instance().info("Preloading " + std::to_string(mesh_files.size()) + " meshes into cache");

    for (const auto& filename : mesh_files) {
        if (std::filesystem::exists(filename)) {
            // Load in background
            std::async(std::launch::async, [this, filename]() {
                load_mesh_cached(filename);
            });
        }
    }
}

cache::CacheKey CachedMeshLoader::generate_mesh_key(const std::string& filename,
                                                     const io::LoadingParameters& params) const {

    cache::CacheKeyParams key_params;
    key_params.operation_name = "load_mesh";
    key_params.file_path = filename;

    // Add file timestamp for cache invalidation
    if (std::filesystem::exists(filename)) {
        key_params.file_timestamp = std::filesystem::last_write_time(filename);
    }

    key_params.content_type = cache::CacheContentType::MESH_DATA;

    // Add relevant parameters
    key_params.numeric_parameters = {
        {"verbose_logging", params.verbose_logging ? 1.0 : 0.0},
        {"load_materials", params.load_materials ? 1.0 : 0.0}
    };

    return key_manager_->generate_key(key_params);
}

std::vector<char> CachedMeshLoader::serialize_model(const io::LoadedModel& model) const {
    // Simplified serialization - in practice would use proper serialization
    std::ostringstream oss;
    oss << model.filename << "|";
    oss << model.detected_format << "|";
    oss << model.stats.triangles_loaded << "|";
    oss << model.mesh.triangles.size() << "|";

    // Serialize mesh data (simplified)
    for (const auto& triangle : model.mesh.triangles) {
        oss << triangle.vertices[0].x << "," << triangle.vertices[0].y << "," << triangle.vertices[0].z << "|";
        oss << triangle.vertices[1].x << "," << triangle.vertices[1].y << "," << triangle.vertices[1].z << "|";
        oss << triangle.vertices[2].x << "," << triangle.vertices[2].y << "," << triangle.vertices[2].z << "|";
    }

    std::string result = oss.str();
    return std::vector<char>(result.begin(), result.end());
}

io::LoadedModel CachedMeshLoader::deserialize_model(const std::vector<char>& data) const {
    io::LoadedModel model;
    std::string data_str(data.begin(), data.end());

    std::istringstream iss(data_str);
    std::string token;

    // Parse header
    std::getline(iss, token, '|'); model.filename = token;
    std::getline(iss, token, '|'); model.detected_format = static_cast<io::FileFormat>(std::stoi(token));
    std::getline(iss, token, '|'); model.stats.triangles_loaded = std::stoi(token);
    std::getline(iss, token, '|'); size_t triangle_count = std::stoi(token);

    // Parse mesh data (simplified)
    model.mesh.triangles.reserve(triangle_count);
    for (size_t i = 0; i < triangle_count; ++i) {
        geometry::Triangle triangle;

        // Vertex 1
        std::getline(iss, token, '|'); std::istringstream v1(token);
        std::getline(v1, token, ','); triangle.vertices[0].x = std::stod(token);
        std::getline(v1, token, ','); triangle.vertices[0].y = std::stod(token);
        std::getline(v1, token, ','); triangle.vertices[0].z = std::stod(token);

        // Vertex 2
        std::getline(iss, token, '|'); std::istringstream v2(token);
        std::getline(v2, token, ','); triangle.vertices[1].x = std::stod(token);
        std::getline(v2, token, ','); triangle.vertices[1].y = std::stod(token);
        std::getline(v2, token, ','); triangle.vertices[1].z = std::stod(token);

        // Vertex 3
        std::getline(iss, token, '|'); std::istringstream v3(token);
        std::getline(v3, token, ','); triangle.vertices[2].x = std::stod(token);
        std::getline(v3, token, ','); triangle.vertices[2].y = std::stod(token);
        std::getline(v3, token, ','); triangle.vertices[2].z = std::stod(token);

        model.mesh.triangles.push_back(triangle);
    }

    return model;
}

size_t CachedMeshLoader::get_cache_hit_count() const {
    return hit_count_.load();
}

size_t CachedMeshLoader::get_cache_miss_count() const {
    return miss_count_.load();
}

double CachedMeshLoader::get_cache_hit_rate() const {
    size_t hits = hit_count_.load();
    size_t misses = miss_count_.load();
    size_t total = hits + misses;
    return total > 0 ? static_cast<double>(hits) / total : 0.0;
}

// CachedMeshIntersector implementation
CachedMeshIntersector::CachedMeshIntersector(const cache::CacheConfig& cache_config) {
    cache::CacheConfig intersection_config = cache_config;
    intersection_config.l1_max_size_mb = 512; // 512MB for intersection cache
    intersection_config.l2_max_size_gb = 8;   // 8GB for disk cache

    cache_manager_ = std::make_unique<cache::SliceCacheManager>(intersection_config);
    key_manager_ = std::make_unique<cache::CacheKeyManager>();
    intersector_ = std::make_unique<geometry::MeshPlaneIntersector>();

    utils::Logger::instance().info("CachedMeshIntersector initialized");
}

geometry::SliceIntersectionResult CachedMeshIntersector::intersect_mesh_cached(
    const geometry::Mesh& mesh,
    double z_height,
    const geometry::IntersectionParameters& params) {

    auto start_time = std::chrono::high_resolution_clock::now();

    // Generate mesh ID
    std::string mesh_id = std::to_string(std::hash<geometry::Mesh>{}(mesh));

    // Generate cache key
    cache::CacheKey key = generate_intersection_key(mesh_id, z_height, params);

    // Try to get from cache
    auto [result, cached_data] = cache_manager_->get_with_fallback(key, [&]() -> std::vector<geometry::Polygon> {
        // Cache miss - perform intersection
        auto intersection_result = intersector_->intersect_mesh(mesh, z_height, params);
        return intersection_result.extracted_contours;
    });

    auto end_time = std::chrono::high_resolution_clock::now();
    double access_time = std::chrono::duration<double, std::milli>(end_time - start_time).count();

    record_access_time(access_time);

    // Create result from cached data
    geometry::SliceIntersectionResult intersection_result;
    intersection_result.extracted_contours = cached_data;
    intersection_result.contours_extracted = cached_data.size();

    if (result == cache::CacheResult::HIT) {
        utils::Logger::instance().debug("Intersection cache hit for z=" + std::to_string(z_height) +
                                      " (saved " + std::to_string(access_time) + "ms)");
    } else {
        utils::Logger::instance().debug("Intersection cache miss for z=" + std::to_string(z_height) +
                                      " (took " + std::to_string(access_time) + "ms)");
    }

    return intersection_result;
}

std::vector<geometry::SliceIntersectionResult> CachedMeshIntersector::intersect_mesh_bulk_cached(
    const geometry::Mesh& mesh,
    const std::vector<double>& z_heights,
    const geometry::IntersectionParameters& params) {

    std::vector<geometry::SliceIntersectionResult> results;
    results.reserve(z_heights.size());

    // Use bulk cache operations for efficiency
    std::string mesh_id = std::to_string(std::hash<geometry::Mesh>{}(mesh));
    std::vector<cache::CacheKey> keys;
    keys.reserve(z_heights.size());

    // Generate all keys
    for (double z_height : z_heights) {
        keys.push_back(generate_intersection_key(mesh_id, z_height, params));
    }

    // Bulk get from cache
    std::vector<std::pair<cache::CacheResult, std::vector<geometry::Polygon>>> cached_results =
        cache_manager_->get_bulk(keys);

    // Process results
    for (size_t i = 0; i < z_heights.size(); ++i) {
        auto [result, cached_data] = cached_results[i];

        geometry::SliceIntersectionResult intersection_result;
        intersection_result.extracted_contours = cached_data;
        intersection_result.contours_extracted = cached_data.size();

        results.push_back(std::move(intersection_result));
    }

    return results;
}

cache::CacheKey CachedMeshIntersector::generate_intersection_key(
    const std::string& mesh_id,
    double z_height,
    const geometry::IntersectionParameters& params) const {

    cache::CacheKeyParams key_params;
    key_params.operation_name = "mesh_plane_intersection";
    key_params.input_parameters = {mesh_id};

    key_params.numeric_parameters = {
        {"z_height", z_height},
        {"tolerance", params.tolerance},
        {"spatial_grid_size", static_cast<double>(params.spatial_grid_size)},
        {"max_threads", static_cast<double>(params.max_threads)}
    };

    key_params.content_type = cache::CacheContentType::GEOMETRIC_COMPUTE;

    return key_manager_->generate_key(key_params);
}

void CachedMeshIntersector::record_access_time(double time_ms) {
    std::lock_guard<std::mutex> lock(stats_mutex_);
    access_times_ms_.push_back(time_ms);

    // Keep only recent access times
    if (access_times_ms_.size() > 1000) {
        access_times_ms_.erase(access_times_ms_.begin(), access_times_ms_.begin() + 100);
    }
}

double CachedMeshIntersector::get_average_access_time_ms() const {
    std::lock_guard<std::mutex> lock(stats_mutex_);

    if (access_times_ms_.empty()) {
        return 0.0;
    }

    return std::accumulate(access_times_ms_.begin(), access_times_ms_.end(), 0.0) / access_times_ms_.size();
}

// CachedGeometricOperations implementation
CachedGeometricOperations::CachedGeometricOperations(const cache::CacheConfig& cache_config) {
    cache::CacheConfig geo_config = cache_config;
    geo_config.l1_max_size_mb = 256; // 256MB for geometric cache
    geo_config.l2_max_size_gb = 4;    // 4GB for disk cache

    cache_manager_ = std::make_unique<cache::GeometricCacheManager>(geo_config);
    key_manager_ = std::make_unique<cache::CacheKeyManager>();

    utils::Logger::instance().info("CachedGeometricOperations initialized");
}

geometry::BoundingBox CachedGeometricOperations::get_bounding_box_cached(const geometry::Mesh& mesh) {
    std::string mesh_id = generate_mesh_id(mesh);

    cache::CacheKeyParams key_params;
    key_params.operation_name = "bounding_box";
    key_params.input_parameters = {mesh_id};
    key_params.content_type = cache::CacheContentType::GEOMETRIC_COMPUTE;

    cache::CacheKey key = key_manager_->generate_key(key_params);

    auto [result, bbox_map] = cache_manager_->get_with_fallback(key, [&]() -> std::unordered_map<std::string, std::variant<double, std::string, bool>> {
        total_uncached_operations_++;
        auto bbox = mesh.get_bounding_box();

        std::unordered_map<std::string, std::variant<double, std::string, bool>> result;
        result["min_x"] = bbox.min_point.x;
        result["min_y"] = bbox.min_point.y;
        result["min_z"] = bbox.min_point.z;
        result["max_x"] = bbox.max_point.x;
        result["max_y"] = bbox.max_point.y;
        result["max_z"] = bbox.max_point.z;
        result["is_valid"] = bbox.is_valid;

        return result;
    });

    if (result == cache::CacheResult::HIT) {
        total_cached_operations_++;
    }

    geometry::BoundingBox bbox;
    bbox.min_point.x = std::get<double>(bbox_map.at("min_x"));
    bbox.min_point.y = std::get<double>(bbox_map.at("min_y"));
    bbox.min_point.z = std::get<double>(bbox_map.at("min_z"));
    bbox.max_point.x = std::get<double>(bbox_map.at("max_x"));
    bbox.max_point.y = std::get<double>(bbox_map.at("max_y"));
    bbox.max_point.z = std::get<double>(bbox_map.at("max_z"));
    bbox.is_valid = std::get<bool>(bbox_map.at("is_valid"));

    return bbox;
}

double CachedGeometricOperations::calculate_volume_cached(const geometry::Mesh& mesh) {
    std::string mesh_id = generate_mesh_id(mesh);

    cache::CacheKeyParams key_params;
    key_params.operation_name = "volume_calculation";
    key_params.input_parameters = {mesh_id};
    key_params.content_type = cache::CacheContentType::GEOMETRIC_COMPUTE;

    cache::CacheKey key = key_manager_->generate_key(key_params);

    auto [result, volume_data] = cache_manager_->get_with_fallback(key, [&]() -> std::unordered_map<std::string, std::variant<double, std::string, bool>> {
        total_uncached_operations_++;
        double volume = 0.0;

        // Simple volume calculation (sum of tetrahedra from origin)
        for (const auto& triangle : mesh.triangles) {
            // Volume of tetrahedron formed by triangle and origin
            double v = triangle.vertices[0].dot(triangle.vertices[1].cross(triangle.vertices[2])) / 6.0;
            volume += std::abs(v);
        }

        std::unordered_map<std::string, std::variant<double, std::string, bool>> result;
        result["volume"] = volume;

        return result;
    });

    if (result == cache::CacheResult::HIT) {
        total_cached_operations_++;
    }

    return std::get<double>(volume_data.at("volume"));
}

std::string CachedGeometricOperations::generate_mesh_id(const geometry::Mesh& mesh) const {
    std::hash<std::vector<geometry::Triangle>> hasher;
    return "mesh_" + std::to_string(hasher(mesh.triangles));
}

// CachedInfillGenerator implementation
CachedInfillGenerator::CachedInfillGenerator(const cache::CacheConfig& cache_config)
    : adaptive_caching_enabled_(true),
      complexity_threshold_(0.5) {

    cache::CacheConfig infill_config = cache_config;
    infill_config.l1_max_size_mb = 128; // 128MB for infill cache
    infill_config.l2_max_size_gb = 2;    // 2GB for disk cache

    cache_manager_ = std::make_unique<cache::GeometricCacheManager>(infill_config);
    key_manager_ = std::make_unique<cache::CacheKeyManager>();

    utils::Logger::instance().info("CachedInfillGenerator initialized");
}

std::vector<geometry::Polygon> CachedInfillGenerator::generate_infill_cached(
    const geometry::Polygon& boundary,
    const std::string& pattern_type,
    double density,
    double line_width,
    const std::unordered_map<std::string, double>& additional_params) {

    auto start_time = std::chrono::high_resolution_clock::now();

    cache::CacheKey key = generate_infill_key(boundary, pattern_type, density, line_width, additional_params);

    auto [result, cached_pattern] = cache_manager_->get_with_fallback(key, [&]() -> std::vector<geometry::Polygon> {
        patterns_generated_++;
        return generate_infill_pattern(boundary, pattern_type, density, line_width, additional_params);
    });

    auto end_time = std::chrono::high_resolution_clock::now();
    double generation_time = std::chrono::duration<double, std::milli>(end_time - start_time).count();

    double complexity_score = calculate_pattern_complexity(cached_pattern);

    if (result == cache::CacheResult::HIT) {
        patterns_cached_++;
        utils::Logger::instance().debug("Infill cache hit for " + pattern_type +
                                      " (saved " + std::to_string(generation_time) + "ms)");
    } else {
        utils::Logger::instance().debug("Infill cache miss for " + pattern_type +
                                      " (took " + std::to_string(generation_time) + "ms, complexity: " +
                                      std::to_string(complexity_score) + ")");

        // Add to pattern library if complex enough
        if (adaptive_caching_enabled_ && should_cache_pattern(complexity_score)) {
            add_pattern_to_library(pattern_type + "_" + std::to_string(density), cached_pattern);
        }
    }

    return cached_pattern;
}

cache::CacheKey CachedInfillGenerator::generate_infill_key(
    const geometry::Polygon& boundary,
    const std::string& pattern_type,
    double density,
    double line_width,
    const std::unordered_map<std::string, double>& additional_params) const {

    cache::CacheKeyParams key_params;
    key_params.operation_name = "infill_generation";
    key_params.input_parameters = {pattern_type};

    // Create boundary signature
    std::ostringstream boundary_sig;
    boundary_sig << std::fixed << std::setprecision(6);
    for (const auto& point : boundary) {
        boundary_sig << point.x << "," << point.y << ";";
    }
    key_params.input_parameters.push_back(boundary_sig.str());

    key_params.numeric_parameters = {
        {"density", density},
        {"line_width", line_width},
        {"complexity", calculate_pattern_complexity({boundary})}
    };

    // Add additional parameters
    for (const auto& [name, value] : additional_params) {
        key_params.numeric_parameters.emplace(name, value);
    }

    key_params.content_type = cache::CacheContentType::INFILL_PATTERNS;

    return key_manager_->generate_key(key_params);
}

std::vector<geometry::Polygon> CachedInfillGenerator::generate_infill_pattern(
    const geometry::Polygon& boundary,
    const std::string& pattern_type,
    double density,
    double line_width,
    const std::unordered_map<std::string, double>& additional_params) {

    // Simplified infill generation - would use proper algorithms in practice
    std::vector<geometry::Polygon> result;

    if (pattern_type == "grid" || pattern_type == "rectilinear") {
        // Generate simple grid pattern
        double spacing = line_width / density;

        // Find bounding box
        double min_x = boundary[0].x, max_x = boundary[0].x;
        double min_y = boundary[0].y, max_y = boundary[0].y;
        for (const auto& point : boundary) {
            min_x = std::min(min_x, point.x);
            max_x = std::max(max_x, point.x);
            min_y = std::min(min_y, point.y);
            max_y = std::max(max_y, point.y);
        }

        // Generate horizontal lines
        for (double y = min_y + spacing; y < max_y; y += spacing) {
            geometry::Polygon line = {
                geometry::Point2D(min_x, y),
                geometry::Point2D(max_x, y)
            };
            result.push_back(line);
        }

        // Generate vertical lines
        for (double x = min_x + spacing; x < max_x; x += spacing) {
            geometry::Polygon line = {
                geometry::Point2D(x, min_y),
                geometry::Point2D(x, max_y)
            };
            result.push_back(line);
        }
    } else if (pattern_type == "honeycomb") {
        // Generate honeycomb pattern (simplified)
        double spacing = line_width / density;
        for (size_t i = 0; i < 10; ++i) {
            geometry::Polygon hexagon;
            for (int j = 0; j < 6; ++j) {
                double angle = j * M_PI / 3.0;
                geometry::Point2D point(i * spacing * 1.5 + spacing * std::cos(angle),
                                      spacing * std::sin(angle));
                hexagon.push_back(point);
            }
            result.push_back(hexagon);
        }
    }

    return result;
}

double CachedInfillGenerator::calculate_pattern_complexity(const std::vector<geometry::Polygon>& pattern) const {
    // Simple complexity calculation based on number of polygons and points
    size_t total_points = 0;
    for (const auto& polygon : pattern) {
        total_points += polygon.size();
    }

    return std::log10(static_cast<double>(total_points + 1));
}

bool CachedInfillGenerator::should_cache_pattern(double complexity_score) const {
    return adaptive_caching_enabled_ && complexity_score > complexity_threshold_;
}

// CacheIntegrationManager implementation
CacheIntegrationManager::CacheIntegrationManager(const cache::CacheConfig& config)
    : config_(config),
      performance_monitoring_enabled_(false) {

    // Initialize all cache components
    mesh_loader_ = std::make_shared<CachedMeshLoader>(config);
    mesh_intersector_ = std::make_shared<CachedMeshIntersector>(config);
    geometric_ops_ = std::make_shared<CachedGeometricOperations>(config);
    infill_generator_ = std::make_shared<CachedInfillGenerator>(config);

    global_key_manager_ = std::make_unique<cache::CacheKeyManager>();

    utils::Logger::instance().info("CacheIntegrationManager initialized with all caching components");
}

void CacheIntegrationManager::enable_all_caching(bool enable) {
    if (enable) {
        utils::Logger::instance().info("Enabling all caching systems");
        // All caching is enabled by default in constructors
    } else {
        utils::Logger::instance().info("Disabling all caching systems");
        clear_all_caches();
    }
}

void CacheIntegrationManager::clear_all_caches() {
    utils::Logger::instance().info("Clearing all caches");

    mesh_loader_->clear_mesh_cache();
    mesh_intersector_->clear_intersection_cache();
    geometric_ops_->clear_all_caches();
    infill_generator_->clear_all_caches();
}

void CacheIntegrationManager::optimize_all_caches() {
    utils::Logger::instance().info("Optimizing all caches");

    // Optimize each cache component
    // This would call internal optimization methods on each cache manager
}

std::string CacheIntegrationManager::get_performance_summary() const {
    std::ostringstream oss;

    oss << "Cache Performance Summary:\n";
    oss << "  Mesh Loader Hit Rate: " << (mesh_loader_->get_cache_hit_rate() * 100.0) << "%\n";
    oss << "  Mesh Intersector Avg Access Time: " << mesh_intersector_->get_average_access_time_ms() << "ms\n";
    oss << "  Geometric Operations Cached: " << geometric_ops_->get_total_operations_cached() << "\n";
    oss << "  Infill Patterns Generated: " << infill_generator_->get_patterns_generated() << "\n";
    oss << "  Infill Patterns Cached: " << infill_generator_->get_patterns_cached() << "\n";

    return oss.str();
}

void CacheIntegrationManager::warm_up_caches() {
    utils::Logger::instance().info("Warming up all caches");

    // This would preload common patterns and data
    // Implementation depends on specific application patterns
}

// Factory function
std::shared_ptr<CacheIntegrationManager> create_cache_integration_manager(const cache::CacheConfig& config) {
    return std::make_shared<CacheIntegrationManager>(config);
}

// Utility functions
void setup_default_cache_config(cache::CacheConfig& config) {
    config.l1_max_size_mb = 512;
    config.l2_max_size_gb = 10;
    config.l3_max_size_gb = 100;
    config.enable_predictive_caching = true;
    config.enable_background_cleanup = true;
    config.default_ttl_hours = 24;
    config.enable_deduplication = true;
}

void optimize_cache_config_for_memory(cache::CacheConfig& config, size_t available_memory_mb) {
    size_t l1_size = std::min(available_memory_mb / 4, size_t(1024)); // Max 1GB L1
    size_t l2_size = std::min(available_memory_mb / 2, size_t(10240)); // Max 10GB L2

    config.l1_max_size_mb = l1_size;
    config.l2_max_size_gb = l2_size / 1024;
    config.l3_max_size_gb = l2_size; // L3 same as L2 for memory-constrained systems

    utils::Logger::instance().info("Cache config optimized for " + std::to_string(available_memory_mb) +
                                   "MB available memory");
}

void optimize_cache_config_for_performance(cache::CacheConfig& config) {
    config.l1_max_size_mb = 1024;      // 1GB L1 cache
    config.l2_max_size_gb = 20;         // 20GB L2 cache
    config.l3_max_size_gb = 200;        // 200GB L3 cache
    config.enable_predictive_caching = true;
    config.enable_parallel_access = true;
    config.max_concurrent_operations = 16;

    utils::Logger::instance().info("Cache config optimized for maximum performance");
}

void enable_debug_logging_for_caching() {
    utils::Logger::instance().set_level(utils::LogLevel::DEBUG);
    utils::Logger::instance().info("Debug logging enabled for caching system");
}

} // namespace cache_integration
} // namespace turbo_snail