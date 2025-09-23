/**
 * @file gpu_capability_detector.hpp
 * @brief Comprehensive GPU Capability Detection System for TurboSnail
 *
 * This module detects and analyzes GPU capabilities across different platforms
 * (DirectX11, CUDA, OpenCL) and provides recommendations for optimal configuration.
 */

#pragma once

#include <d3d11.h>
#include <cuda_runtime.h>
#include <CL/cl.h>
#include <memory>
#include <vector>
#include <string>
#include <unordered_map>
#include <variant>
#include <mutex>

namespace turbo_snail {
namespace gpu {

/**
 * @brief GPU API types
 */
enum class GpuApiType {
    DIRECTX11,
    CUDA,
    OPENCL,
    VULKAN,
    METAL,
    NONE
};

/**
 * @brief GPU capability categories
 */
enum class CapabilityCategory {
    COMPUTE_SHADER,     // Compute shader support
    SHARED_MEMORY,      // Shared memory capabilities
    ASYNC_COMPUTE,      // Asynchronous compute support
    MULTI_GPU,          // Multi-GPU support
    UNIFIED_MEMORY,     // Unified memory support
    ZERO_COPY,          // Zero-copy memory support
    PEER_TO_PEER,       // Peer-to-peer memory access
    CONCURRENT_KERNELS,  // Concurrent kernel execution
    OPTIMIZATION_LEVEL,  // Optimization levels available
    DEBUGGING_SUPPORT,   // Debugging capabilities
    PERFORMANCE_METRICS  // Performance monitoring support
};

/**
 * @brief Capability levels
 */
enum class CapabilityLevel {
    NONE,           // Not supported
    LIMITED,        // Limited support
    BASIC,          // Basic support
    GOOD,           // Good support
    EXCELLENT,      // Excellent support
    MAXIMUM        // Maximum possible support
};

/**
 * @brief GPU feature support
 */
struct GpuFeature {
    std::string name;
    std::string description;
    CapabilityLevel level = CapabilityLevel::NONE;
    bool is_supported = false;
    bool is_recommended = false;
    uint32_t version_major = 0;
    uint32_t version_minor = 0;
    std::string limitations;
    std::string benefits;

    GpuFeature() = default;
    GpuFeature(const std::string& n, const std::string& desc, CapabilityLevel lvl)
        : name(n), description(desc), level(lvl), is_supported(lvl != CapabilityLevel::NONE),
          is_recommended(lvl >= CapabilityLevel::GOOD) {}
};

/**
 * @brief GPU memory information
 */
struct GpuMemoryInfo {
    size_t total_memory_mb = 0;
    size_t available_memory_mb = 0;
    size_t dedicated_memory_mb = 0;
    size_t shared_memory_mb = 0;
    uint32_t memory_bandwidth_gb_s = 0;
    uint32_t memory_bus_width_bits = 0;
    uint32_t memory_clock_rate_mhz = 0;
    bool is_unified_memory_architecture = false;
    bool supports_managed_memory = false;
    bool supports_zero_copy = false;
    bool supports_pinned_memory = false;

    GpuMemoryInfo() = default;
};

/**
 * @brief GPU compute capability information
 */
struct GpuComputeInfo {
    uint32_t compute_units = 0;
    uint32_t max_threads_per_unit = 0;
    uint32_t max_threads_total = 0;
    uint32_t max_group_size = 0;
    uint32_t max_shared_memory_per_block_kb = 0;
    uint32_t max_registers_per_block = 0;
    uint32_t clock_rate_mhz = 0;
    float peak_performance_gflops = 0.0f;
    uint32_t warp_size = 0;
    bool supports_concurrent_kernels = false;
    bool supports_async_operations = false;
    bool supports_double_precision = false;
    bool supports_half_precision = false;
    bool supports_tensor_cores = false;
    bool supports_ray_tracing = false;

    GpuComputeInfo() = default;
};

/**
 * @brief GPU device information
 */
struct GpuDeviceInfo {
    int device_id = -1;
    std::string name;
    std::string vendor;
    std::string driver_version;
    std::string api_version;
    GpuApiType api_type = GpuApiType::NONE;
    bool is_integrated = false;
    bool is_discrete = false;
    bool is_virtual = false;
    GpuMemoryInfo memory_info;
    GpuComputeInfo compute_info;
    std::unordered_map<CapabilityCategory, GpuFeature> capabilities;
    CapabilityLevel overall_capability = CapabilityLevel::NONE;
    bool is_available = false;
    bool is_primary = false;
    std::string limitations;

    GpuDeviceInfo() = default;
};

/**
 * @brief GPU capability detection result
 */
struct CapabilityDetectionResult {
    std::vector<GpuDeviceInfo> available_devices;
    GpuDeviceInfo recommended_device;
    GpuApiType recommended_api = GpuApiType::NONE;
    std::vector<std::string> warnings;
    std::vector<std::string> recommendations;
    bool has_dedicated_gpu = false;
    bool has_integrated_gpu = false;
    uint32_t total_gpu_memory_mb = 0;
    uint32_t max_performance_score = 0;
    std::unordered_map<GpuApiType, bool> api_support;

    CapabilityDetectionResult() = default;
};

/**
 * @brief GPU Capability Detector
 */
class GpuCapabilityDetector {
public:
    GpuCapabilityDetector();
    ~GpuCapabilityDetector();

    // Main detection methods
    CapabilityDetectionResult detect_capabilities();
    CapabilityDetectionResult detect_capabilities_async();  // Returns immediately, updates result asynchronously

    // API-specific detection
    std::vector<GpuDeviceInfo> detect_directx11_capabilities();
    std::vector<GpuDeviceInfo> detect_cuda_capabilities();
    std::vector<GpuDeviceInfo> detect_opencl_capabilities();

    // Device selection and recommendation
    GpuDeviceInfo get_recommended_device() const;
    GpuDeviceInfo get_device_by_id(int device_id) const;
    std::vector<GpuDeviceInfo> get_devices_by_capability(CapabilityCategory category,
                                                         CapabilityLevel min_level = CapabilityLevel::BASIC) const;
    GpuApiType get_recommended_api() const;

    // Capability queries
    bool has_capability(int device_id, CapabilityCategory category, CapabilityLevel min_level = CapabilityLevel::BASIC) const;
    CapabilityLevel get_capability_level(int device_id, CapabilityCategory category) const;
    std::vector<GpuFeature> get_all_capabilities(int device_id) const;

    // Performance estimation
    uint32_t estimate_performance_score(const GpuDeviceInfo& device) const;
    uint32_t estimate_slicing_performance(const GpuDeviceInfo& device, size_t triangle_count) const;
    uint32_t estimate_infill_performance(const GpuDeviceInfo& device, size_t area_mm2) const;
    double estimate_speedup_factor(const GpuDeviceInfo& gpu_device, const GpuDeviceInfo& cpu_device) const;

    // Memory estimation
    size_t estimate_memory_requirements(size_t triangle_count, size_t layer_count, bool include_acceleration_structures = true) const;
    bool has_sufficient_memory(const GpuDeviceInfo& device, size_t required_memory_mb) const;
    std::vector<size_t> get_memory_recommendations(size_t triangle_count, size_t layer_count) const;

    // Configuration recommendations
    std::string generate_configuration_report() const;
    std::vector<std::string> get_optimization_recommendations(const GpuDeviceInfo& device) const;
    std::vector<std::string> get_warning_messages() const;
    std::vector<std::string> get_setup_instructions() const;

    // Validation and testing
    bool validate_gpu_configuration(const GpuDeviceInfo& device) const;
    bool test_gpu_capability(const GpuDeviceInfo& device, CapabilityCategory category) const;
    std::vector<std::string> run_compatibility_tests() const;

    // Debug and monitoring
    void enable_detailed_logging(bool enable);
    void set_log_callback(std::function<void(const std::string&)> callback);
    std::string generate_debug_report() const;
    bool export_detection_report(const std::string& filename) const;

    // Cache management
    void enable_capability_cache(bool enable);
    void clear_cache();
    bool load_cached_capabilities();
    bool save_capabilities_to_cache() const;

    // Hot-reload and monitoring
    bool enable_device_monitoring(bool enable);
    void check_device_changes();
    bool has_device_configuration_changed() const;

private:
    // Detection state
    CapabilityDetectionResult last_result_;
    std::mutex detection_mutex_;
    bool detection_complete_ = false;
    bool cache_enabled_ = true;
    bool detailed_logging_enabled_ = false;
    bool monitoring_enabled_ = false;

    // Callbacks
    std::function<void(const std::string&)> log_callback_;

    // API detection methods
    bool initialize_directx11();
    bool initialize_cuda();
    bool initialize_opencl();

    // Capability analysis
    void analyze_device_capabilities(GpuDeviceInfo& device);
    CapabilityLevel calculate_overall_capability(const GpuDeviceInfo& device) const;
    void categorize_capabilities(GpuDeviceInfo& device);

    // DirectX11 specific methods
    std::vector<GpuDeviceInfo> enumerate_directx11_devices();
    GpuDeviceInfo analyze_directx11_device(IDXGIAdapter* adapter);
    void analyze_directx11_capabilities(GpuDeviceInfo& device, ID3D11Device* d3d_device);

    // CUDA specific methods
    std::vector<GpuDeviceInfo> enumerate_cuda_devices();
    GpuDeviceInfo analyze_cuda_device(int device_id);
    void analyze_cuda_capabilities(GpuDeviceInfo& device);

    // OpenCL specific methods
    std::vector<GpuDeviceInfo> enumerate_opencl_devices();
    GpuDeviceInfo analyze_opencl_device(cl_device_id device_id, cl_context context);
    void analyze_opencl_capabilities(GpuDeviceInfo& device, cl_device_id device_id);

    // Performance analysis
    uint32_t calculate_directx11_performance_score(const GpuDeviceInfo& device) const;
    uint32_t calculate_cuda_performance_score(const GpuDeviceInfo& device) const;
    uint32_t calculate_opencl_performance_score(const GpuDeviceInfo& device) const;

    // Recommendation system
    GpuDeviceInfo select_recommended_device(const std::vector<GpuDeviceInfo>& devices) const;
    GpuApiType select_recommended_api(const std::vector<GpuDeviceInfo>& devices) const;
    void generate_recommendations(const std::vector<GpuDeviceInfo>& devices,
                                 CapabilityDetectionResult& result) const;

    // Utility methods
    std::string capability_level_to_string(CapabilityLevel level) const;
    std::string api_type_to_string(GpuApiType type) const;
    std::string capability_category_to_string(CapabilityCategory category) const;
    CapabilityLevel string_to_capability_level(const std::string& str) const;

    // Cache file operations
    std::string get_cache_file_path() const;
    bool save_to_cache(const CapabilityDetectionResult& result) const;
    bool load_from_cache(CapabilityDetectionResult& result) const;
    std::string serialize_capabilities(const CapabilityDetectionResult& result) const;
    CapabilityDetectionResult deserialize_capabilities(const std::string& data) const;

    // Logging and debugging
    void log_info(const std::string& message) const;
    void log_warning(const std::string& message) const;
    void log_error(const std::string& message) const;
    void log_debug(const std::string& message) const;

    // Platform-specific initialization
    bool initialize_platform_apis();
    void cleanup_platform_apis();

    // Member variables for API contexts
    Microsoft::WRL::ComPtr<IDXGIFactory> dxgi_factory_;
    std::vector<Microsoft::WRL::ComPtr<IDXGIAdapter>> dxgi_adapters_;

    cl_context opencl_context_ = nullptr;
    std::vector<cl_device_id> opencl_devices_;
};

/**
 * @brief GPU capability utility functions
 */
namespace capability_utils {

/**
 * @brief Check if system meets minimum requirements for GPU acceleration
 */
bool meets_minimum_requirements(const CapabilityDetectionResult& result);

/**
 * @brief Estimate optimal configuration based on detected capabilities
 */
std::string generate_optimal_configuration(const CapabilityDetectionResult& result);

/**
 * @brief Get human-readable capability assessment
 */
std::string get_capability_assessment(const GpuDeviceInfo& device);

/**
 * @brief Compare two devices and determine which is better for specific tasks
 */
int compare_devices(const GpuDeviceInfo& device1, const GpuDeviceInfo& device2,
                   CapabilityCategory priority_category = CapabilityCategory::COMPUTE_SHADER);

/**
 * @brief Check for known issues or limitations with specific GPU models
 */
std::vector<std::string> check_known_issues(const GpuDeviceInfo& device);

/**
 * @brief Get driver update recommendations
 */
std::vector<std::string> get_driver_recommendations(const GpuDeviceInfo& device);

/**
 * @brief Estimate memory requirements for specific slicing tasks
 */
size_t estimate_slicing_memory_requirements(size_t triangle_count, size_t layer_count,
                                           bool use_acceleration_structures = true,
                                           bool enable_advanced_features = false);

/**
 * @brief Get recommended settings based on GPU capabilities
 */
std::unordered_map<std::string, std::string> get_recommended_settings(const GpuDeviceInfo& device);

} // namespace capability_utils

} // namespace gpu
} // namespace turbo_snail