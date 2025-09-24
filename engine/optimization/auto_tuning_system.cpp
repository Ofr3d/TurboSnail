/**
 * @file auto_tuning_system.cpp
 * @brief Implementation of Auto-Tuning System for Critical Path Optimization
 */

#include "auto_tuning_system.hpp"
#include "../../utils/logging.hpp"
#include "../../utils/performance_timer.hpp"
#include "../performance/performance_profiler.hpp"
#include <algorithm>
#include <cmath>
#include <random>
#include <fstream>
#include <sstream>
#include <numeric>

#ifdef _WIN32
#include <windows.h>
#include <intrin.h>
#else
#include <unistd.h>
#include <sys/sysinfo.h>
#endif

namespace turbo_snail {
namespace optimization {

AutoTuningSystem::AutoTuningSystem(const AutoTuningConfig& config)
    : config_(config) {
}

AutoTuningSystem::~AutoTuningSystem() {
    shutdown();
}

void AutoTuningSystem::initialize() {
    if (initialized_.exchange(true)) {
        return;  // Already initialized
    }

    auto& logger = utils::Logger::instance();
    logger.info("🎛️ Initializing Auto-Tuning System");

    // Detect hardware capabilities
    hardware_profile_ = detect_hardware_capabilities();
    logger.info("🖥️ Hardware Profile: " + get_hardware_summary(hardware_profile_));

    // Initialize performance models
    performance_models_["intersection"] = PerformanceModel();
    performance_models_["layer_generation"] = PerformanceModel();
    performance_models_["contour_extraction"] = PerformanceModel();

    // Start background processes if enabled
    if (config_.enable_learning) {
        learning_thread_ = std::thread(&AutoTuningSystem::learning_loop, this);
    }

    logger.info("✅ Auto-Tuning System initialized successfully");
}

void AutoTuningSystem::shutdown() {
    if (!initialized_.exchange(false)) {
        return;  // Already shut down
    }

    stop_monitoring();
    stop_learning_ = true;

    if (learning_thread_.joinable()) {
        learning_thread_.join();
    }

    auto& logger = utils::Logger::instance();
    logger.info("🔌 Auto-Tuning System shut down");
}

HardwareProfile AutoTuningSystem::detect_hardware_capabilities() {
    HardwareProfile profile;

    detect_cpu_capabilities(profile);
    detect_gpu_capabilities(profile);
    detect_memory_capabilities(profile);

    calculate_performance_scores(profile);

    return profile;
}

void AutoTuningSystem::detect_cpu_capabilities(HardwareProfile& profile) {
#ifdef _WIN32
    SYSTEM_INFO sysInfo;
    GetSystemInfo(&sysInfo);
    profile.cpu_cores = sysInfo.dwNumberOfProcessors;
    profile.cpu_threads = std::thread::hardware_concurrency();

    // Detect CPU features
    int cpuInfo[4];
    __cpuid(cpuInfo, 1);
    profile.cpu_has_avx = (cpuInfo[2] & (1 << 28)) != 0;
    profile.cpu_has_avx2 = (cpuInfo[7] & (1 << 5)) != 0;
    profile.cpu_has_avx512 = (cpuInfo[7] & (1 << 16)) != 0;

    // Get CPU frequency (approximate)
    LARGE_INTEGER frequency;
    QueryPerformanceFrequency(&frequency);
    profile.cpu_frequency_ghz = frequency.QuadPart / 1000000000.0;

    // Get cache sizes (simplified)
    __cpuid(cpuInfo, 0x80000006);
    profile.cpu_cache_l2 = (cpuInfo[2] >> 16) & 0xFFFF;
    profile.cpu_cache_l3 = (cpuInfo[3] >> 18) & 0x3FFF;
#else
    profile.cpu_cores = sysconf(_SC_NPROCESSORS_ONLN);
    profile.cpu_threads = std::thread::hardware_concurrency();
    // Simplified fallback for non-Windows systems
    profile.cpu_frequency_ghz = 2.0;
    profile.cpu_cache_l2 = 256;
    profile.cpu_cache_l3 = 8192;
#endif
}

void AutoTuningSystem::detect_gpu_capabilities(HardwareProfile& profile) {
    // This is a simplified implementation
    // In a real implementation, you would use OpenCL, CUDA, or DirectX to detect GPU capabilities
    profile.gpu_available = false;  // Assume no GPU for safety
    profile.gpu_memory_mb = 0;
    profile.gpu_compute_units = 0;
    profile.gpu_clock_freq_mhz = 0;
    profile.gpu_vendor = "Unknown";
    profile.gpu_device_name = "Unknown GPU";
    profile.gpu_bandwidth_gbps = 0.0;
}

void AutoTuningSystem::detect_memory_capabilities(HardwareProfile& profile) {
#ifdef _WIN32
    MEMORYSTATUSEX memInfo;
    memInfo.dwLength = sizeof(MEMORYSTATUSEX);
    GlobalMemoryStatusEx(&memInfo);
    profile.system_memory_mb = memInfo.ullTotalPhys / (1024 * 1024);
#else
    struct sysinfo info;
    sysinfo(&info);
    profile.system_memory_mb = (info.totalram * info.mem_unit) / (1024 * 1024);
#endif

    // Estimate memory bandwidth based on memory type and channels
    profile.memory_channels = 2;  // Assume dual-channel
    profile.memory_bandwidth_gbps = 25.6 * profile.memory_channels;  // DDR4-3200
}

void AutoTuningSystem::calculate_performance_scores(HardwareProfile& profile) {
    // CPU performance score (0.0 to 1.0)
    double cpu_score = 0.0;
    cpu_score += std::min(profile.cpu_cores / 16.0, 1.0) * 0.3;  // Core count (max 16)
    cpu_score += std::min(profile.cpu_frequency_ghz / 4.0, 1.0) * 0.3;  // Frequency (max 4GHz)
    cpu_score += (profile.cpu_has_avx2 ? 0.2 : 0.0);
    cpu_score += (profile.cpu_has_avx512 ? 0.1 : 0.0);
    cpu_score += std::min(profile.cpu_cache_l3 / 16384.0, 1.0) * 0.1;  // L3 cache (max 16MB)
    profile.cpu_performance_score = cpu_score;

    // GPU performance score
    profile.gpu_performance_score = profile.gpu_available ?
        std::min(profile.gpu_memory_mb / 8192.0, 1.0) : 0.0;  // Max 8GB

    // Memory performance score
    profile.memory_performance_score = std::min(profile.system_memory_mb / 32768.0, 1.0);  // Max 32GB

    // Overall performance score
    profile.overall_performance_score = (cpu_score * 0.5 +
                                       profile.gpu_performance_score * 0.3 +
                                       profile.memory_performance_score * 0.2);
}

MeshCharacteristics AutoTuningSystem::analyze_mesh(const geometry::Mesh& mesh) {
    MeshCharacteristics chars;

    if (mesh.triangles.empty()) {
        return chars;
    }

    chars.triangle_count = mesh.triangles.size();

    // Calculate bounding box and basic properties
    double min_x = std::numeric_limits<double>::max();
    double max_x = std::numeric_limits<double>::lowest();
    double min_y = std::numeric_limits<double>::max();
    double max_y = std::numeric_limits<double>::lowest();
    double min_z = std::numeric_limits<double>::max();
    double max_z = std::numeric_limits<double>::lowest();

    double total_area = 0.0;
    std::vector<double> z_values;

    for (const auto& triangle : mesh.triangles) {
        for (int i = 0; i < 3; ++i) {
            const auto& vertex = triangle.vertices[i];
            min_x = std::min(min_x, vertex.x);
            max_x = std::max(max_x, vertex.x);
            min_y = std::min(min_y, vertex.y);
            max_y = std::max(max_y, vertex.y);
            min_z = std::min(min_z, vertex.z);
            max_z = std::max(max_z, vertex.z);
            z_values.push_back(vertex.z);
        }

        // Calculate triangle area
        double area = triangle.area();
        total_area += area;
    }

    chars.bounding_volume = (max_x - min_x) * (max_y - min_y) * (max_z - min_z);
    chars.surface_area = total_area;
    chars.average_triangle_area = total_area / chars.triangle_count;

    // Calculate aspect ratio
    double width = max_x - min_x;
    double height = max_y - min_y;
    double depth = max_z - min_z;
    chars.aspect_ratio = std::max({width, height, depth}) / std::min({width, height, depth});

    // Calculate spatial distribution
    double z_mean = std::accumulate(z_values.begin(), z_values.end(), 0.0) / z_values.size();
    double z_variance = 0.0;
    for (double z : z_values) {
        z_variance += (z - z_mean) * (z - z_mean);
    }
    z_variance /= z_values.size();
    chars.z_variance = z_variance;

    // Calculate complexity score
    chars.complexity_score = calculate_mesh_complexity(mesh);
    chars.uniformity_score = calculate_spatial_distribution(mesh);
    chars.sparsity_score = 1.0 - (chars.surface_area / chars.bounding_volume);

    // Estimate memory requirements
    chars.estimated_memory_mb = estimate_memory_requirements(mesh);

    return chars;
}

double AutoTuningSystem::calculate_mesh_complexity(const geometry::Mesh& mesh) {
    if (mesh.triangles.empty()) {
        return 0.0;
    }

    // Calculate complexity based on triangle count, aspect ratio, and variance
    double triangle_score = std::log10(mesh.triangles.size()) / 10.0;  // 0.0 to ~1.0
    double aspect_score = std::min(std::log10(10.0) / 10.0, 1.0);  // Normalize aspect ratio

    // Calculate triangle size variance (smaller triangles = more complex)
    std::vector<double> areas;
    for (const auto& triangle : mesh.triangles) {
        areas.push_back(triangle.area());
    }

    double mean_area = std::accumulate(areas.begin(), areas.end(), 0.0) / areas.size();
    double area_variance = 0.0;
    for (double area : areas) {
        area_variance += (area - mean_area) * (area - mean_area);
    }
    area_variance /= areas.size();

    double variance_score = std::min(std::log10(area_variance + 1.0) / 5.0, 1.0);

    // Combine scores
    return std::min((triangle_score * 0.5 + aspect_score * 0.3 + variance_score * 0.2), 1.0);
}

double AutoTuningSystem::calculate_spatial_distribution(const geometry::Mesh& mesh) {
    // Simplified spatial distribution calculation
    // In a full implementation, this would use spatial statistics
    return 0.8;  // Default moderate uniformity
}

size_t AutoTuningSystem::estimate_memory_requirements(const geometry::Mesh& mesh) {
    // Estimate memory requirements for mesh processing
    size_t triangle_memory = mesh.triangles.size() * sizeof(geometry::Triangle);
    size_t vertex_memory = mesh.triangles.size() * 3 * sizeof(geometry::Point3D);
    size_t processing_overhead = triangle_memory * 2;  // Additional processing space

    return (triangle_memory + vertex_memory + processing_overhead) / (1024 * 1024);  // MB
}

AlgorithmConfig AutoTuningSystem::optimize_for_intersection(const geometry::Mesh& mesh, double z_height) {
    MeshCharacteristics mesh_chars = analyze_mesh(mesh);
    return optimize_for_operation("intersection", mesh_chars);
}

AlgorithmConfig AutoTuningSystem::optimize_for_layer_generation(const geometry::Mesh& mesh,
                                                              const std::vector<double>& layer_heights) {
    MeshCharacteristics mesh_chars = analyze_mesh(mesh);
    mesh_chars.estimated_processing_time_sec = layer_heights.size() * 0.1;  // Rough estimate
    return optimize_for_operation("layer_generation", mesh_chars);
}

AlgorithmConfig AutoTuningSystem::optimize_for_contour_extraction(const std::vector<geometry::LineSegment2D>& segments) {
    // Create a synthetic mesh characteristics for contour extraction
    MeshCharacteristics mesh_chars;
    mesh_chars.triangle_count = segments.size() / 3;  // Rough estimate
    mesh_chars.complexity_score = 0.5;  // Medium complexity
    return optimize_for_operation("contour_extraction", mesh_chars);
}

AlgorithmConfig AutoTuningSystem::optimize_for_operation(const std::string& operation_type,
                                                        const MeshCharacteristics& mesh_chars) {
    // Generate candidate configurations
    std::vector<AlgorithmConfig> candidates = generate_candidate_configs(operation_type, mesh_chars);

    // Select best configuration based on predicted performance
    AlgorithmConfig best_config = candidates[0];
    double best_score = predict_performance(best_config, mesh_chars);

    for (const auto& config : candidates) {
        double score = predict_performance(config, mesh_chars);
        if (score > best_score) {
            best_score = score;
            best_config = config;
        }
    }

    // Apply hardware constraints
    apply_hardware_constraints(best_config);

    return best_config;
}

std::vector<AlgorithmConfig> AutoTuningSystem::generate_candidate_configs(const std::string& operation_type,
                                                                          const MeshCharacteristics& mesh_chars) {
    std::vector<AlgorithmConfig> candidates;

    // Baseline configuration
    candidates.push_back(create_baseline_config(operation_type));

    // GPU configuration if available
    if (hardware_profile_.gpu_available && hardware_profile_.gpu_memory_mb > 1024) {
        candidates.push_back(create_gpu_config(operation_type));
    }

    // Parallel CPU configuration
    candidates.push_back(create_parallel_config(operation_type));

    // Memory-optimized configuration for large meshes
    if (mesh_chars.estimated_memory_mb > hardware_profile_.system_memory_mb * 0.5) {
        candidates.push_back(create_memory_optimized_config(operation_type));
    }

    return candidates;
}

AlgorithmConfig AutoTuningSystem::create_baseline_config(const std::string& operation_type) {
    AlgorithmConfig config;
    config.algorithm_name = "baseline";
    config.operation_type = operation_type;
    config.use_gpu = false;
    config.use_parallel_cpu = false;
    config.thread_count = 1;
    config.use_spatial_indexing = true;
    config.spatial_grid_size = 1.0;
    config.use_early_rejection = false;
    config.geometric_tolerance = 1e-9;
    config.enable_validation = true;
    config.confidence_score = 0.9;

    return config;
}

AlgorithmConfig AutoTuningSystem::create_gpu_config(const std::string& operation_type) {
    AlgorithmConfig config;
    config.algorithm_name = "gpu_accelerated";
    config.operation_type = operation_type;
    config.use_gpu = true;
    config.use_parallel_cpu = true;
    config.thread_count = hardware_profile_.cpu_threads;
    config.gpu_workgroup_size = 64;
    config.use_spatial_indexing = true;
    config.spatial_grid_size = 0.5;  // Finer grid for GPU
    config.use_early_rejection = true;
    config.early_rejection_threshold = 0.9;
    config.geometric_tolerance = 1e-6;  // Slightly higher tolerance for GPU
    config.enable_validation = false;  // Skip validation for speed
    config.confidence_score = 0.7;
    config.predicted_speedup = 3.0;

    return config;
}

AlgorithmConfig AutoTuningSystem::create_parallel_config(const std::string& operation_type) {
    AlgorithmConfig config;
    config.algorithm_name = "parallel_cpu";
    config.operation_type = operation_type;
    config.use_gpu = false;
    config.use_parallel_cpu = true;
    config.thread_count = std::min(hardware_profile_.cpu_threads, 8);  // Cap at 8 threads
    config.use_spatial_indexing = true;
    config.spatial_grid_size = 0.75;
    config.use_early_rejection = true;
    config.early_rejection_threshold = 0.8;
    config.geometric_tolerance = 1e-9;
    config.enable_validation = true;
    config.confidence_score = 0.8;
    config.predicted_speedup = 2.0;

    return config;
}

AlgorithmConfig AutoTuningSystem::create_memory_optimized_config(const std::string& operation_type) {
    AlgorithmConfig config;
    config.algorithm_name = "memory_optimized";
    config.operation_type = operation_type;
    config.use_gpu = false;
    config.use_parallel_cpu = true;
    config.thread_count = std::min(hardware_profile_.cpu_threads, 4);  // Fewer threads to save memory
    config.use_spatial_indexing = true;
    config.spatial_grid_size = 2.0;  // Coarser grid to save memory
    config.use_early_rejection = true;
    config.early_rejection_threshold = 0.95;
    config.use_memory_pools = true;
    config.use_streaming = true;
    config.streaming_chunk_size = 5 * 1024 * 1024;  // 5MB chunks
    config.geometric_tolerance = 1e-8;
    config.enable_validation = false;
    config.confidence_score = 0.6;
    config.predicted_speedup = 1.5;

    return config;
}

double AutoTuningSystem::predict_performance(const AlgorithmConfig& config,
                                             const MeshCharacteristics& mesh_chars) {
    double execution_time = predict_execution_time(config, mesh_chars);
    double memory_usage = predict_memory_usage(config, mesh_chars);
    double quality_score = config.enable_validation ? 0.95 : 0.85;

    // Combine metrics into a single score (higher is better)
    double speed_score = 1.0 / (1.0 + execution_time);
    double memory_score = 1.0 / (1.0 + memory_usage / hardware_profile_.system_memory_mb);

    return (speed_score * 0.5 + memory_score * 0.3 + quality_score * 0.2) * config.confidence_score;
}

double AutoTuningSystem::predict_execution_time(const AlgorithmConfig& config,
                                               const MeshCharacteristics& mesh_chars) {
    // Simplified performance prediction
    double base_time = mesh_chars.triangle_count * 1e-6;  // Base time per triangle

    if (config.use_gpu) {
        base_time /= config.predicted_speedup;
    } else if (config.use_parallel_cpu) {
        base_time /= std::sqrt(config.thread_count);  // Diminishing returns with more threads
    }

    if (config.use_early_rejection) {
        base_time *= (1.0 - config.early_rejection_threshold * 0.8);
    }

    if (config.use_streaming) {
        base_time *= 1.1;  // Small overhead for streaming
    }

    return base_time;
}

double AutoTuningSystem::predict_memory_usage(const AlgorithmConfig& config,
                                             const MeshCharacteristics& mesh_chars) {
    double base_memory = mesh_chars.estimated_memory_mb;

    if (config.use_gpu) {
        base_memory *= 1.2;  // GPU memory overhead
    }

    if (config.use_parallel_cpu) {
        base_memory *= (1.0 + config.thread_count * 0.1);  // Per-thread overhead
    }

    if (config.use_spatial_indexing) {
        base_memory *= 1.3;  // Spatial index overhead
    }

    return base_memory;
}

void AutoTuningSystem::record_performance(const AlgorithmConfig& config,
                                        const PerformanceMetrics& metrics,
                                        const MeshCharacteristics& mesh_chars) {
    std::lock_guard<std::mutex> lock(history_mutex_);

    PerformanceRecord record(config, metrics, mesh_chars);
    performance_history_.push_back(record);
    operation_history_[config.operation_type].push_back(record);

    // Prune old history if needed
    if (performance_history_.size() > config_.max_history_size) {
        prune_old_history();
    }

    // Update performance models if we have enough samples
    if (performance_history_.size() >= config_.min_samples_for_learning) {
        update_performance_models();
    }
}

void AutoTuningSystem::update_performance_models() {
    // Simplified model update
    // In a full implementation, this would use machine learning algorithms
    for (auto& [operation_type, model] : performance_models_) {
        auto it = operation_history_.find(operation_type);
        if (it != operation_history_.end() && !it->second.empty()) {
            // Update model accuracy based on recent performance
            double total_error = 0.0;
            int valid_predictions = 0;

            for (const auto& record : it->second) {
                double predicted = predict_execution_time(record.config, record.mesh_chars);
                double actual = record.metrics.execution_time_sec;
                double error = std::abs(predicted - actual) / actual;
                total_error += error;
                valid_predictions++;
            }

            if (valid_predictions > 0) {
                model.accuracy_score = 1.0 - (total_error / valid_predictions);
                model.sample_count = valid_predictions;
                model.last_updated = std::chrono::steady_clock::now();
            }
        }
    }
}

void AutoTuningSystem::apply_hardware_constraints(AlgorithmConfig& config) {
    if (config.use_gpu && !hardware_profile_.gpu_available) {
        config.use_gpu = false;
        config.predicted_speedup *= 0.5;
    }

    if (config.use_gpu && hardware_profile_.gpu_memory_mb < 1024) {
        config.use_gpu = false;  // Not enough GPU memory
        config.predicted_speedup *= 0.3;
    }

    if (config.thread_count > hardware_profile_.cpu_threads) {
        config.thread_count = hardware_profile_.cpu_threads;
    }

    // Adjust memory usage based on available system memory
    size_t estimated_memory = static_cast<size_t>(predict_memory_usage(config, MeshCharacteristics()));
    if (estimated_memory > hardware_profile_.system_memory_mb * 0.8) {
        config.use_streaming = true;
        config.streaming_chunk_size = std::min(config.streaming_chunk_size,
                                               hardware_profile_.system_memory_mb / 4);
    }
}

bool AutoTuningSystem::should_reconfigure(const std::string& operation_type) {
    // Check if we have enough performance history to make a decision
    auto it = operation_history_.find(operation_type);
    if (it == operation_history_.end() || it->second.size() < 3) {
        return false;
    }

    // Check recent performance degradation
    const auto& records = it->second;
    if (records.size() >= 2) {
        const auto& recent = records.back();
        const auto& previous = records[records.size() - 2];

        double performance_change = std::abs(recent.metrics.execution_time_sec -
                                           previous.metrics.execution_time_sec) /
                                  previous.metrics.execution_time_sec;

        if (performance_change > config_.performance_change_threshold) {
            return true;
        }
    }

    return false;
}

void AutoTuningSystem::start_monitoring() {
    if (monitoring_.exchange(true)) {
        return;  // Already monitoring
    }

    monitoring_thread_ = std::thread(&AutoTuningSystem::monitoring_loop, this);
}

void AutoTuningSystem::stop_monitoring() {
    if (!monitoring_.exchange(false)) {
        return;  // Not monitoring
    }

    stop_monitoring_ = true;
    if (monitoring_thread_.joinable()) {
        monitoring_thread_.join();
    }
}

void AutoTuningSystem::monitoring_loop() {
    while (!stop_monitoring_) {
        // Monitor system performance and trigger reconfiguration if needed
        // This is a simplified implementation
        std::this_thread::sleep_for(std::chrono::seconds(5));
    }
}

void AutoTuningSystem::learning_loop() {
    while (!stop_learning_) {
        // Continuous learning and model improvement
        // This is a simplified implementation
        std::this_thread::sleep_for(std::chrono::seconds(10));
    }
}

void AutoTuningSystem::prune_old_history() {
    if (performance_history_.size() <= config_.max_history_size / 2) {
        return;  // Don't prune if we're not at capacity
    }

    // Remove oldest records
    size_t remove_count = performance_history_.size() - config_.max_history_size / 2;
    performance_history_.erase(performance_history_.begin(),
                              performance_history_.begin() + remove_count);

    // Prune operation-specific histories
    for (auto& [operation_type, records] : operation_history_) {
        if (records.size() > remove_count) {
            records.erase(records.begin(), records.begin() + remove_count);
        }
    }
}

void AutoTuningSystem::print_tuning_report() {
    auto& logger = utils::Logger::instance();

    logger.info("🎛️ Auto-Tuning System Report");
    logger.info("============================");

    logger.info("Hardware Profile:");
    logger.info("  CPU: " + std::to_string(hardware_profile_.cpu_cores) + " cores, " +
               std::to_string(hardware_profile_.cpu_threads) + " threads");
    logger.info("  GPU: " + std::string(hardware_profile_.gpu_available ? "Available" : "Not Available"));
    logger.info("  Memory: " + std::to_string(hardware_profile_.system_memory_mb) + "MB");
    logger.info("  Performance Score: " + std::to_string(hardware_profile_.overall_performance_score));

    logger.info("Performance History:");
    logger.info("  Total Records: " + std::to_string(performance_history_.size()));
    for (const auto& [operation_type, records] : operation_history_) {
        logger.info("  " + operation_type + ": " + std::to_string(records.size()) + " records");
    }

    logger.info("Model Accuracy:");
    for (const auto& [operation_type, model] : performance_models_) {
        logger.info("  " + operation_type + ": " + std::to_string(model.accuracy_score) +
                   " (" + std::to_string(model.sample_count) + " samples)");
    }
}

// Factory functions
AutoTuningConfig create_default_tuning_config() {
    AutoTuningConfig config;
    config.enable_learning = true;
    config.enable_prediction = true;
    config.enable_adaptation = true;
    config.exploration_rate = 0.2;
    config.min_samples_for_learning = 5;
    config.max_history_size = 1000;
    config.target_speedup = 2.0;
    config.max_memory_overhead = 0.5;
    config.min_quality_threshold = 0.9;
    config.performance_change_threshold = 0.1;
    config.confidence_threshold = 0.7;
    return config;
}

AutoTuningConfig create_aggressive_tuning_config() {
    AutoTuningConfig config = create_default_tuning_config();
    config.exploration_rate = 0.4;
    config.target_speedup = 5.0;
    config.max_memory_overhead = 1.0;
    config.min_quality_threshold = 0.8;
    return config;
}

AutoTuningConfig create_conservative_tuning_config() {
    AutoTuningConfig config = create_default_tuning_config();
    config.exploration_rate = 0.1;
    config.target_speedup = 1.5;
    config.max_memory_overhead = 0.3;
    config.min_quality_threshold = 0.95;
    return config;
}

AutoTuningConfig create_balanced_tuning_config() {
    return create_default_tuning_config();
}

std::string get_hardware_summary(const HardwareProfile& profile) {
    std::ostringstream oss;
    oss << "CPU:" << profile.cpu_cores << "c/" << profile.cpu_threads << "t, ";
    oss << "GPU:" << (profile.gpu_available ? "Yes" : "No") << ", ";
    oss << "RAM:" << profile.system_memory_mb << "MB, ";
    oss << "Score:" << std::fixed << std::setprecision(2) << profile.overall_performance_score;
    return oss.str();
}

std::string get_mesh_summary(const MeshCharacteristics& chars) {
    std::ostringstream oss;
    oss << "Triangles:" << chars.triangle_count << ", ";
    oss << "Complexity:" << std::fixed << std::setprecision(2) << chars.complexity_score << ", ";
    oss << "Memory:" << chars.estimated_memory_mb << "MB";
    return oss.str();
}

} // namespace optimization
} // namespace turbo_snail