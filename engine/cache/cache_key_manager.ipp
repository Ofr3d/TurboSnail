/**
 * @file cache_key_manager.ipp
 * @brief Implementation of cache key generation and management system
 */

#include <sstream>
#include <iomanip>
#include <regex>
#include <algorithm>
#include <chrono>
#include <random>
#include <fstream>
#include <iostream>

// Simple hash implementations (in real implementation, would use proper libraries)
namespace {
    // Simple FNV-1a implementation
    uint64_t fnv1a_64(const std::string& data) {
        const uint64_t FNV_prime = 1099511628211ULL;
        const uint64_t FNV_offset_basis = 14695981039346656037ULL;

        uint64_t hash = FNV_offset_basis;
        for (char c : data) {
            hash ^= static_cast<uint64_t>(c);
            hash *= FNV_prime;
        }
        return hash;
    }

    // Simple xxHash-like implementation
    uint64_t xxhash_64_simple(const std::string& data) {
        uint64_t hash = data.size();
        for (size_t i = 0; i < data.size(); ++i) {
            hash = (hash * 0x9e3779b9) ^ static_cast<uint64_t>(data[i]);
        }
        return hash;
    }

    // Simple CityHash-like implementation
    uint64_t city_64_simple(const std::string& data) {
        uint64_t hash = 0x9e3779b9;
        for (char c : data) {
            hash ^= static_cast<uint64_t>(c);
            hash *= 0x5bd1e995;
            hash ^= hash >> 16;
        }
        return hash;
    }

    // Simple SHA-256-like hash (for demonstration - real implementation would use crypto library)
    std::string sha256_simple(const std::string& input) {
        std::hash<std::string> hasher;
        uint64_t hash = hasher(input);
        std::ostringstream oss;
        oss << std::hex << std::setw(16) << std::setfill('0') << hash;
        return oss.str();
    }
}

namespace turbo_snail {
namespace cache {

// CollisionDetector implementation
template<typename T>
CacheKeyManager<T>::CollisionDetector::CollisionDetector() = default;

template<typename T>
CacheKeyManager<T>::CollisionDetector::~CollisionDetector() = default;

template<typename T>
void CacheKeyManager<T>::CollisionDetector::register_key_generation(const CacheKey& key,
                                                                   const CacheKeyParams& params) {
    std::unique_lock<std::shared_mutex> lock(collision_mutex_);

    key_registry_[key].push_back(params);

    // Check for collisions
    if (key_registry_[key].size() > 1) {
        double probability = calculate_collision_probability(key);
        if (probability > collision_threshold_) {
            KeyCollisionInfo& info = collision_info_[key];
            info.key = key;
            info.colliding_params = key_registry_[key];
            info.collision_probability = probability;
            info.first_detected = std::chrono::system_clock::now();
            info.detection_count++;

            utils::Logger::instance().warn("Cache key collision detected: " + key +
                                         ", probability: " + std::to_string(probability));
        }
    }
}

template<typename T>
bool CacheKeyManager<T>::CollisionDetector::detect_collision(const CacheKey& key,
                                                            const CacheKeyParams& params) const {
    std::shared_lock<std::shared_mutex> lock(collision_mutex_);

    auto it = key_registry_.find(key);
    if (it == key_registry_.end()) {
        return false;
    }

    // Check if the same key would be generated with different parameters
    for (const auto& existing_params : it->second) {
        if (existing_params.operation_name != params.operation_name ||
            existing_params.input_parameters != params.input_parameters ||
            existing_params.numeric_parameters != params.numeric_parameters) {
            return true;
        }
    }

    return false;
}

template<typename T>
std::vector<typename CacheKeyManager<T>::KeyCollisionInfo> CacheKeyManager<T>::CollisionDetector::get_active_collisions() const {
    std::shared_lock<std::shared_mutex> lock(collision_mutex_);

    std::vector<KeyCollisionInfo> collisions;
    for (const auto& [key, info] : collision_info_) {
        collisions.push_back(info);
    }

    return collisions;
}

template<typename T>
double CacheKeyManager<T>::CollisionDetector::calculate_collision_probability(const std::string& key) const {
    // Simplified collision probability calculation
    // In practice, this would use cryptographic analysis
    return 1e-12; // Very low probability for well-designed hash functions
}

// PerformanceOptimizer implementation
template<typename T>
CacheKeyManager<T>::PerformanceOptimizer::PerformanceOptimizer() = default;

template<typename T>
CacheKeyManager<T>::PerformanceOptimizer::~PerformanceOptimizer() = default;

template<typename T>
void CacheKeyManager<T>::PerformanceOptimizer::record_generation_time(KeyHashAlgorithm algorithm,
                                                                      double time_ms) {
    std::lock_guard<std::mutex> lock(performance_mutex_);
    performance_data_[algorithm].push_back(time_ms);
}

template<typename T>
KeyHashAlgorithm CacheKeyManager<T>::PerformanceOptimizer::get_fastest_algorithm() const {
    std::lock_guard<std::mutex> lock(performance_mutex_);

    KeyHashAlgorithm fastest = KeyHashAlgorithm::FNV1A_64;
    double best_time = std::numeric_limits<double>::max();

    for (const auto& [algorithm, times] : performance_data_) {
        if (!times.empty()) {
            double avg_time = std::accumulate(times.begin(), times.end(), 0.0) / times.size();
            if (avg_time < best_time) {
                best_time = avg_time;
                fastest = algorithm;
            }
        }
    }

    return fastest;
}

template<typename T>
void CacheKeyManager<T>::PerformanceOptimizer::enable_adaptive_algorithm_selection(bool enable) {
    adaptive_selection_enabled_ = enable;
}

template<typename T>
KeyHashAlgorithm CacheKeyManager<T>::PerformanceOptimizer::select_optimal_algorithm() const {
    if (!adaptive_selection_enabled_) {
        return KeyHashAlgorithm::SHA256; // Default
    }

    KeyHashAlgorithm fastest = get_fastest_algorithm();
    double avg_time = [&]() {
        std::lock_guard<std::mutex> lock(performance_mutex_);
        auto it = performance_data_.find(fastest);
        if (it == performance_data_.end() || it->second.empty()) {
            return std::numeric_limits<double>::max();
        }
        return std::accumulate(it->second.begin(), it->second.end(), 0.0) / it->second.size();
    }();

    return (avg_time < performance_threshold_ms_) ? fastest : KeyHashAlgorithm::SHA256;
}

// KeyNormalizer static methods
template<typename T>
std::string CacheKeyManager<T>::KeyNormalizer::normalize_key(const std::string& key) {
    std::string normalized = key;
    normalized = convert_to_case(normalized, true);
    normalized = escape_special_characters(normalized);
    return normalized;
}

template<typename T>
std::string CacheKeyManager<T>::KeyNormalizer::normalize_file_path(const std::filesystem::path& path) {
    return normalize_key(path.lexically_normal().string());
}

template<typename T>
std::string CacheKeyManager<T>::KeyNormalizer::normalize_parameters(const std::vector<std::string>& params) {
    std::ostringstream oss;
    for (size_t i = 0; i < params.size(); ++i) {
        if (i > 0) oss << "|";
        oss << normalize_key(params[i]);
    }
    return oss.str();
}

template<typename T>
std::string CacheKeyManager<T>::KeyNormalizer::normalize_numeric_parameters(
    const std::vector<std::pair<std::string, double>>& params) {

    std::ostringstream oss;
    for (size_t i = 0; i < params.size(); ++i) {
        if (i > 0) oss << "|";
        oss << normalize_key(params[i].first) << "="
            << std::fixed << std::setprecision(12) << params[i].second;
    }
    return oss.str();
}

template<typename T>
std::string CacheKeyManager<T>::KeyNormalizer::escape_special_characters(const std::string& input) {
    std::string result;
    result.reserve(input.size());

    for (char c : input) {
        switch (c) {
            case '\\': result += "\\\\"; break;
            case '|': result += "\\|"; break;
            case '=': result += "\\="; break;
            case ':': result += "\\:"; break;
            default:
                if (isprint(c) && c != '\n' && c != '\r' && c != '\t') {
                    result += c;
                } else {
                    // Escape non-printable characters
                    std::ostringstream hex_oss;
                    hex_oss << "\\x" << std::hex << std::setw(2) << std::setfill('0')
                            << static_cast<int>(static_cast<unsigned char>(c));
                    result += hex_oss.str();
                }
                break;
        }
    }

    return result;
}

template<typename T>
std::string CacheKeyManager<T>::KeyNormalizer::convert_to_case(const std::string& input, bool lower_case) {
    std::string result = input;
    if (lower_case) {
        std::transform(result.begin(), result.end(), result.begin(), ::tolower);
    } else {
        std::transform(result.begin(), result.end(), result.begin(), ::toupper);
    }
    return result;
}

// CacheKeyManager implementation
template<typename T>
CacheKeyManager<T>::CacheKeyManager(KeyHashAlgorithm default_algorithm,
                                   KeyGenerationStrategy default_strategy)
    : default_algorithm_(default_algorithm),
      default_strategy_(default_strategy),
      key_salt_("turbo_snail_cache_v1"),
      version_string_("1.0.0"),
      debug_mode_enabled_(false),
      collision_detection_enabled_(true) {

    // Initialize sub-components
    collision_detector_ = std::make_unique<CollisionDetector>();
    performance_optimizer_ = std::make_unique<PerformanceOptimizer>();

    // Initialize algorithm usage tracking
    for (int i = 0; i < static_cast<int>(KeyHashAlgorithm::CUSTOM); ++i) {
        algorithm_usage_[static_cast<KeyHashAlgorithm>(i)] = 0;
    }

    utils::Logger::instance().info("Cache key manager initialized with algorithm: " +
                                   std::to_string(static_cast<int>(default_algorithm)));
}

template<typename T>
CacheKeyManager<T>::~CacheKeyManager() = default;

// Core key generation
template<typename T>
typename CacheKeyManager<T>::CacheKey CacheKeyManager<T>::generate_key(const CacheKeyParams& params,
                                                                     const GenerationContext& context) {

    auto start_time = std::chrono::high_resolution_clock::now();

    // Build key string from parameters
    std::string key_string = build_key_string(params, context);

    // Apply generation strategy
    std::string strategy_key = apply_generation_strategy(key_string, params, default_strategy_);

    // Compute hash
    CacheKey hash_key = compute_hash(strategy_key, default_algorithm_);

    // Add salt if configured
    if (!key_salt_.empty()) {
        hash_key = compute_hash(hash_key + key_salt_, default_algorithm_);
    }

    // Add version prefix
    if (!version_string_.empty()) {
        hash_key = "v" + version_string_ + "_" + hash_key;
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    double generation_time = std::chrono::duration<double, std::milli>(end_time - start_time).count();

    // Record generation statistics
    record_key_generation(hash_key, params, context, generation_time);

    if (debug_mode_enabled_) {
        utils::Logger::instance().debug("Generated cache key: " + hash_key +
                                      " in " + std::to_string(generation_time) + "ms");
    }

    // Invoke callback if set
    if (key_generation_callback_) {
        KeyMetadata metadata;
        metadata.generated_key = hash_key;
        metadata.generation_strategy = std::to_string(static_cast<int>(default_strategy_));
        metadata.generated_at = std::chrono::system_clock::now();
        metadata.key_length = hash_key.size();
        metadata.hash_algorithm = default_algorithm_;
        metadata.generation_time_ms = generation_time;
        metadata.generation_count = 1;

        key_generation_callback_(hash_key, metadata);
    }

    return hash_key;
}

template<typename T>
typename CacheKeyManager<T>::CacheKey CacheKeyManager<T>::generate_key_simple(
    const std::string& operation_name,
    const std::vector<std::string>& parameters) {

    CacheKeyParams params;
    params.operation_name = operation_name;
    params.input_parameters = parameters;
    params.content_type = CacheContentType::GENERIC;

    return generate_key(params);
}

template<typename T>
typename CacheKeyManager<T>::CacheKey CacheKeyManager<T>::generate_file_based_key(
    const std::filesystem::path& file_path,
    const std::string& operation_name,
    bool include_timestamps) {

    CacheKeyParams params;
    params.operation_name = operation_name;
    params.file_path = file_path;

    if (include_timestamps && std::filesystem::exists(file_path)) {
        params.file_timestamp = std::filesystem::last_write_time(file_path);
    }

    params.content_type = CacheContentType::FILE_I_O;

    return generate_key(params);
}

template<typename T>
typename CacheKeyManager<T>::CacheKey CacheKeyManager<T>::generate_composite_key(
    const std::vector<CacheKey>& component_keys,
    const std::string& separator) {

    std::ostringstream oss;
    for (size_t i = 0; i < component_keys.size(); ++i) {
        if (i > 0) oss << separator;
        oss << component_keys[i];
    }

    return compute_hash(oss.str(), default_algorithm_);
}

// Key validation
template<typename T>
typename CacheKeyManager<T>::KeyValidationResult CacheKeyManager<T>::validate_key(const CacheKey& key) const {
    KeyValidationResult result;
    result.is_valid = true;

    // Check length
    if (!is_key_length_valid(key)) {
        result.is_valid = false;
        result.errors.push_back("Key length is invalid");
    }

    // Check character set
    if (!is_key_character_set_valid(key)) {
        result.is_valid = false;
        result.errors.push_back("Key contains invalid characters");
    }

    // Check structure
    if (!is_key_structure_valid(key)) {
        result.is_valid = false;
        result.errors.push_back("Key structure is invalid");
    }

    // Normalize key if valid
    if (result.is_valid) {
        result.normalized_key = KeyNormalizer::normalize_key(key);
    }

    return result;
}

template<typename T>
typename CacheKeyManager<T>::KeyValidationResult CacheKeyManager<T>::validate_key_params(
    const CacheKeyParams& params) const {

    KeyValidationResult result;
    result.is_valid = true;

    // Check operation name
    if (params.operation_name.empty()) {
        result.is_valid = false;
        result.errors.push_back("Operation name cannot be empty");
    }

    // Check file path if provided
    if (!params.file_path.empty() && !std::filesystem::exists(params.file_path)) {
        result.warnings.push_back("File path does not exist: " + params.file_path.string());
    }

    // Check numeric parameters for reasonable values
    for (const auto& [name, value] : params.numeric_parameters) {
        if (std::isnan(value) || std::isinf(value)) {
            result.is_valid = false;
            result.errors.push_back("Invalid numeric parameter: " + name);
        }
    }

    return result;
}

template<typename T>
bool CacheKeyManager<T>::is_key_format_valid(const CacheKey& key) const {
    KeyValidationResult result = validate_key(key);
    return result.is_valid;
}

template<typename T>
bool CacheKeyManager<T>::are_key_params_valid(const CacheKeyParams& params) const {
    KeyValidationResult result = validate_key_params(params);
    return result.is_valid;
}

// Key analysis
template<typename T>
typename CacheKeyManager<T>::KeyMetadata CacheKeyManager<T>::get_key_metadata(const CacheKey& key) const {
    std::shared_lock<std::shared_mutex> lock(registry_mutex_);

    auto it = key_metadata_registry_.find(key);
    if (it != key_metadata_registry_.end()) {
        return it->second;
    }

    // Return empty metadata if key not found
    KeyMetadata empty_metadata;
    empty_metadata.generated_key = key;
    empty_metadata.generated_at = std::chrono::system_clock::now();
    empty_metadata.key_length = key.size();
    empty_metadata.hash_algorithm = default_algorithm_;
    return empty_metadata;
}

template<typename T>
std::string CacheKeyManager<T>::analyze_key_structure(const CacheKey& key) const {
    std::ostringstream oss;

    oss << "Key Analysis:\n";
    oss << "  Length: " << key.size() << " characters\n";
    oss << "  Algorithm: " << static_cast<int>(default_algorithm_) << "\n";

    // Analyze character distribution
    std::unordered_map<char, int> char_counts;
    for (char c : key) {
        char_counts[c]++;
    }

    oss << "  Character distribution: ";
    for (const auto& [c, count] : char_counts) {
        oss << c << "(" << count << ") ";
    }
    oss << "\n";

    return oss.str();
}

template<typename T>
std::vector<std::string> CacheKeyManager<T>::extract_key_components(const CacheKey& key) const {
    std::vector<std::string> components;

    // Simple component extraction based on common separators
    std::regex component_regex("([^_]+)");
    std::sregex_iterator it(key.begin(), key.end(), component_regex);
    std::sregex_iterator end;

    for (; it != end; ++it) {
        components.push_back(it->str());
    }

    return components;
}

template<typename T>
std::string CacheKeyManager<T>::get_key_source_info(const CacheKey& key) const {
    std::shared_lock<std::shared_mutex> lock(registry_mutex_);

    auto it = key_metadata_registry_.find(key);
    if (it != key_metadata_registry_.end()) {
        return it->second.source_context;
    }

    return "Unknown";
}

// Configuration
template<typename T>
void CacheKeyManager<T>::set_default_hash_algorithm(KeyHashAlgorithm algorithm) {
    default_algorithm_ = algorithm;
    utils::Logger::instance().info("Default hash algorithm changed to: " +
                                   std::to_string(static_cast<int>(algorithm)));
}

template<typename T>
void CacheKeyManager<T>::set_default_generation_strategy(KeyGenerationStrategy strategy) {
    default_strategy_ = strategy;
    utils::Logger::instance().info("Default generation strategy changed to: " +
                                   std::to_string(static_cast<int>(strategy)));
}

template<typename T>
void CacheKeyManager<T>::set_key_salt(const std::string& salt) {
    key_salt_ = salt;
}

template<typename T>
void CacheKeyManager<T>::set_version_string(const std::string& version) {
    version_string_ = version;
}

template<typename T>
void CacheKeyManager<T>::enable_debug_mode(bool enable) {
    debug_mode_enabled_ = enable;
    utils::Logger::instance().info("Debug mode " + std::string(enable ? "enabled" : "disabled"));
}

// Getters
template<typename T>
KeyHashAlgorithm CacheKeyManager<T>::get_default_hash_algorithm() const {
    return default_algorithm_;
}

template<typename T>
KeyGenerationStrategy CacheKeyManager<T>::get_default_generation_strategy() const {
    return default_strategy_;
}

template<typename T>
std::string CacheKeyManager<T>::get_key_salt() const {
    return key_salt_;
}

template<typename T>
std::string CacheKeyManager<T>::get_version_string() const {
    return version_string_;
}

template<typename T>
bool CacheKeyManager<T>::is_debug_mode_enabled() const {
    return debug_mode_enabled_;
}

// Performance optimization
template<typename T>
void CacheKeyManager<T>::enable_adaptive_algorithm_selection(bool enable) {
    performance_optimizer_->enable_adaptive_algorithm_selection(enable);
}

template<typename T>
KeyHashAlgorithm CacheKeyManager<T>::get_recommended_algorithm() const {
    return performance_optimizer_->get_fastest_algorithm();
}

template<typename T>
void CacheKeyManager<T>::benchmark_algorithms() {
    utils::Logger::instance().info("Starting cache key algorithm benchmark...");

    // Test string
    std::string test_data = "test_mesh_processing_stl_file_0.2mm_tolerance_1e-6";

    // Benchmark each algorithm
    std::vector<KeyHashAlgorithm> algorithms = {
        KeyHashAlgorithm::SHA256,
        KeyHashAlgorithm::XXH3_64,
        KeyHashAlgorithm::XXH3_128,
        KeyHashAlgorithm::CITY_64,
        KeyHashAlgorithm::FNV1A_64
    };

    for (auto algorithm : algorithms) {
        auto start_time = std::chrono::high_resolution_clock::now();

        // Run multiple iterations for accurate measurement
        const int iterations = 1000;
        for (int i = 0; i < iterations; ++i) {
            compute_hash(test_data, algorithm);
        }

        auto end_time = std::chrono::high_resolution_clock::now();
        double avg_time = std::chrono::duration<double, std::milli>(end_time - start_time).count() / iterations;

        performance_optimizer_->record_generation_time(algorithm, avg_time);

        utils::Logger::instance().info("Algorithm " + std::to_string(static_cast<int>(algorithm)) +
                                       " average time: " + std::to_string(avg_time) + "ms");
    }

    utils::Logger::instance().info("Algorithm benchmark completed");
}

// Statistics
template<typename T>
size_t CacheKeyManager<T>::get_keys_generated_count() const {
    return keys_generated_count_.load();
}

template<typename T>
double CacheKeyManager<T>::get_average_generation_time() const {
    size_t count = keys_generated_count_.load();
    return count > 0 ? total_generation_time_ms_.load() / count : 0.0;
}

template<typename T>
std::unordered_map<KeyHashAlgorithm, size_t> CacheKeyManager<T>::get_algorithm_usage() const {
    std::unordered_map<KeyHashAlgorithm, size_t> usage;
    for (const auto& [algorithm, count] : algorithm_usage_) {
        usage[algorithm] = count.load();
    }
    return usage;
}

template<typename T>
void CacheKeyManager<T>::reset_statistics() {
    keys_generated_count_.store(0);
    total_generation_time_ms_.store(0.0);

    for (auto& [algorithm, count] : algorithm_usage_) {
        count.store(0);
    }

    utils::Logger::instance().info("Cache key manager statistics reset");
}

// Private helper methods
template<typename T>
std::string CacheKeyManager<T>::compute_hash(const std::string& input, KeyHashAlgorithm algorithm) const {
    switch (algorithm) {
        case KeyHashAlgorithm::SHA256:
            return compute_sha256(input);
        case KeyHashAlgorithm::XXH3_64:
            return compute_xxh3_64(input);
        case KeyHashAlgorithm::XXH3_128:
            return compute_xxh3_128(input);
        case KeyHashAlgorithm::CITY_64:
            return compute_city_64(input);
        case KeyHashAlgorithm::FNV1A_64:
            return compute_fnv1a_64(input);
        default:
            return compute_sha256(input);
    }
}

template<typename T>
std::string CacheKeyManager<T>::build_key_string(const CacheKeyParams& params,
                                                 const GenerationContext& context) const {

    std::ostringstream oss;

    // Add operation name
    oss << "op:" << KeyNormalizer::normalize_key(params.operation_name);

    // Add file path if provided
    if (!params.file_path.empty()) {
        oss << "|file:" << KeyNormalizer::normalize_file_path(params.file_path);

        // Add file timestamp if available
        if (params.file_timestamp != std::chrono::system_clock::time_point{}) {
            auto timestamp = std::chrono::system_clock::to_time_t(params.file_timestamp);
            oss << "|ftime:" << timestamp;
        }
    }

    // Add input parameters
    if (!params.input_parameters.empty()) {
        oss << "|params:" << KeyNormalizer::normalize_parameters(params.input_parameters);
    }

    // Add numeric parameters
    if (!params.numeric_parameters.empty()) {
        oss << "|numeric:" << KeyNormalizer::normalize_numeric_parameters(params.numeric_parameters);
    }

    // Add content type
    oss << "|type:" << static_cast<int>(params.content_type);

    // Add version hash if provided
    if (!params.version_hash.empty()) {
        oss << "|version:" << KeyNormalizer::normalize_key(params.version_hash);
    }

    // Add context information
    if (!context.operation_name.empty()) {
        oss << "|context:" << KeyNormalizer::normalize_key(context.operation_name);
    }

    return oss.str();
}

template<typename T>
std::string CacheKeyManager<T>::apply_generation_strategy(const std::string& base_key,
                                                           const CacheKeyParams& params,
                                                           KeyGenerationStrategy strategy) const {

    switch (strategy) {
        case KeyGenerationStrategy::STANDARD:
            return base_key;
        case KeyGenerationStrategy::DETERMINISTIC:
            return "deterministic_" + base_key;
        case KeyGenerationStrategy::CONTENT_BASED:
            // Add content-based components
            return "content_" + base_key;
        case KeyGenerationStrategy::HIERARCHICAL:
            // Create hierarchical structure
            return "hierarchy|" + params.operation_name + "|" + base_key;
        case KeyGenerationStrategy::CUSTOM:
            // Custom strategy - could be extended
            return "custom_" + base_key;
        default:
            return base_key;
    }
}

template<typename T>
void CacheKeyManager<T>::record_key_generation(const CacheKey& key, const CacheKeyParams& params,
                                               const GenerationContext& context, double generation_time_ms) {

    // Update statistics
    keys_generated_count_++;
    total_generation_time_ms_.fetch_add(generation_time_ms);
    algorithm_usage_[default_algorithm_]++;

    // Create metadata
    KeyMetadata metadata;
    metadata.generated_key = key;
    metadata.generation_strategy = std::to_string(static_cast<int>(default_strategy_));
    metadata.generated_at = std::chrono::system_clock::now();
    metadata.key_length = key.size();
    metadata.hash_algorithm = default_algorithm_;
    metadata.generation_time_ms = generation_time_ms;
    metadata.source_context = context.caller_function;
    metadata.generation_count = 1;

    // Add input components
    metadata.input_components = {params.operation_name};
    if (!params.file_path.empty()) {
        metadata.input_components.push_back(params.file_path.string());
    }

    // Store metadata
    {
        std::unique_lock<std::shared_mutex> lock(registry_mutex_);

        // Update or create metadata
        auto it = key_metadata_registry_.find(key);
        if (it != key_metadata_registry_.end()) {
            it->second.generation_count++;
            it->second.last_accessed = std::chrono::system_clock::now();
        } else {
            key_metadata_registry_[key] = metadata;
        }

        // Update operation mapping
        operation_key_map_[params.operation_name].push_back(key);

        // Update content type mapping
        content_type_key_map_[params.content_type].push_back(key);
    }

    // Check for collisions
    if (collision_detection_enabled_) {
        collision_detector_->register_key_generation(key, params);
    }

    // Record performance
    performance_optimizer_->record_generation_time(default_algorithm_, generation_time_ms);
}

// Hash algorithm implementations
template<typename T>
std::string CacheKeyManager<T>::compute_sha256(const std::string& input) const {
    return sha256_simple(input);
}

template<typename T>
std::string CacheKeyManager<T>::compute_xxh3_64(const std::string& input) const {
    uint64_t hash = xxhash_64_simple(input);
    std::ostringstream oss;
    oss << std::hex << std::setw(16) << std::setfill('0') << hash;
    return oss.str();
}

template<typename T>
std::string CacheKeyManager<T>::compute_xxh3_128(const std::string& input) const {
    uint64_t hash1 = xxhash_64_simple(input);
    uint64_t hash2 = fnv1a_64(input);
    std::ostringstream oss;
    oss << std::hex << std::setw(16) << std::setfill('0') << hash1
        << std::setw(16) << std::setfill('0') << hash2;
    return oss.str();
}

template<typename T>
std::string CacheKeyManager<T>::compute_city_64(const std::string& input) const {
    uint64_t hash = city_64_simple(input);
    std::ostringstream oss;
    oss << std::hex << std::setw(16) << std::setfill('0') << hash;
    return oss.str();
}

template<typename T>
std::string CacheKeyManager<T>::compute_fnv1a_64(const std::string& input) const {
    uint64_t hash = fnv1a_64(input);
    std::ostringstream oss;
    oss << std::hex << std::setw(16) << std::setfill('0') << hash;
    return oss.str();
}

// Key validation helpers
template<typename T>
bool CacheKeyManager<T>::is_key_length_valid(const std::string& key) const {
    return key.size() >= 8 && key.size() <= 256;
}

template<typename T>
bool CacheKeyManager<T>::is_key_character_set_valid(const std::string& key) const {
    // Check for valid characters (hexadecimal digits and common separators)
    return std::all_of(key.begin(), key.end(), [](char c) {
        return std::isalnum(c) || c == '_' || c == '-' || c == '.' || c == '|' || c == ':';
    });
}

template<typename T>
bool CacheKeyManager<T>::is_key_structure_valid(const std::string& key) const {
    // Basic structure validation - starts with version, has hash-like format
    if (key.empty()) return false;

    // Check if it starts with version (e.g., "v1_")
    if (key.size() >= 3 && key[0] == 'v' && std::isdigit(key[1]) && key[2] == '_') {
        return true;
    }

    // Check if it looks like a hash (hexadecimal string)
    return std::all_of(key.begin(), key.end(), [](char c) {
        return std::isxdigit(c);
    });
}

// Performance measurement helper
template<typename T>
template<typename Func>
auto CacheKeyManager<T>::measure_execution_time(const std::string& operation_name, Func&& func) const {
    auto start_time = std::chrono::high_resolution_clock::now();
    auto result = func();
    auto end_time = std::chrono::high_resolution_clock::now();

    double elapsed_ms = std::chrono::duration<double, std::milli>(end_time - start_time).count();

    if (debug_mode_enabled_) {
        utils::Logger::instance().debug(operation_name + " took " + std::to_string(elapsed_ms) + "ms");
    }

    return result;
}

} // namespace cache
} // namespace turbo_snail