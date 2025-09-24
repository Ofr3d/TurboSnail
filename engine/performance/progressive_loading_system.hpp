/**
 * @file progressive_loading_system.hpp
 * @brief Progressive Loading System for Huge 3D Files (1M+ triangles)
 *
 * Advanced progressive loading system that enables efficient loading of very large 3D models
 * by loading data in chunks and prioritizing visible or important regions first. Features
 * include adaptive chunking, priority-based loading, and intelligent background loading.
 *
 * Key Features:
 * - Adaptive chunking based on mesh complexity and importance
 * - Priority-based loading with user interaction prediction
 * - Background loading with worker threads
 * - Memory-efficient streaming with predictive caching
 * - Quality of service (QoS) for responsive user experience
 * - Support for multiple file formats and progressive refinement
 * - GPU-aware memory management for loaded chunks
 * - Real-time progress monitoring and cancellation support
 */

#pragma once

#include "../geometry/geometry_types.hpp"
#include "large_mesh_memory_pool.hpp"
#include "../gpu/gpu_acceleration.hpp"
#include <vector>
#include <memory>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <queue>
#include <future>
#include <chrono>
#include <unordered_map>
#include <filesystem>
#include <functional>

namespace turbo_snail {
namespace performance {

/**
 * @brief Loading priorities for progressive system
 */
enum class LoadingPriority {
    CRITICAL,           // Must load immediately (user focus area)
    HIGH,               // Load soon (visible region)
    MEDIUM,             // Load when resources available (likely to be viewed)
    LOW,                // Load during idle time (background loading)
    BACKGROUND          // Load only when system is idle
};

/**
 * @brief Chunk loading strategies
 */
enum class ChunkingStrategy {
    UNIFORM,            // Equal-sized chunks
    ADAPTIVE_COMPLEXITY, // Size based on triangle density
    SPATIAL_OCTREE,     // Octree-based spatial division
    VIEW_DEPENDENT,     // Chunks based on view frustum
    MEMORY_AWARE,       // Size based on available memory
    HYBRID              // Combination of strategies
};

/**
 * @brief Quality levels for progressive loading
 */
enum class QualityLevel {
    LOWEST,             // Minimum detail for placeholder
    LOW,                // Basic detail for navigation
    MEDIUM,             // Good detail for general use
    HIGH,               // High detail for focused work
    HIGHEST,            // Maximum detail quality
    ADAPTIVE            // Automatically selected based on importance
};

/**
 * @brief Loading phase for progressive refinement
 */
enum class LoadingPhase {
    METADATA,           // File metadata and basic structure
    BOUNDING_BOX,       // Overall bounds and rough outline
    LOW_RES_MESH,       // Low resolution placeholder
    MEDIUM_RES_MESH,    // Medium resolution for navigation
    HIGH_RES_MESH,      // High resolution for detailed work
    FULL_DETAIL,        // Complete mesh with all details
    ATTRIBUTES,         // Materials, textures, colors
    OPTIMIZED           // Fully optimized and ready
};

/**
 * @brief Progressive loading configuration
 */
struct ProgressiveLoadingConfig {
    // Chunking parameters
    ChunkingStrategy strategy = ChunkingStrategy::HYBRID;
    size_t target_chunk_size = 50000;  // triangles per chunk
    size_t max_chunks_in_memory = 20;
    size_t prefetch_distance = 3;      // chunks to preload ahead

    // Memory management
    size_t memory_budget_mb = 4096;   // total memory budget
    double gpu_memory_ratio = 0.6;      // portion for GPU
    bool enable_compression = true;
    size_t compression_level = 6;

    // Quality and performance
    QualityLevel base_quality = QualityLevel::MEDIUM;
    QualityLevel max_quality = QualityLevel::HIGHEST;
    double quality_progression_rate = 0.3;  // quality increase per second
    bool enable_adaptive_quality = true;

    // Threading and performance
    size_t worker_threads = std::thread::hardware_concurrency();
    bool enable_background_loading = true;
    size_t max_concurrent_loads = 3;
    double cpu_usage_limit = 0.8;  // max CPU usage for loading

    // User experience
    bool enable_progressive_refinement = true;
    double interaction_prediction_sensitivity = 0.7;
    size_t loading_history_size = 100;
    bool enable_cancellation = true;

    // File format specific
    bool enable_format_optimization = true;
    std::unordered_map<std::string, double> format_priority_multipliers = {
        {"stl", 1.0}, {"obj", 1.2}, {"3mf", 1.5}, {"ply", 0.8}, {"step", 2.0}
    };
};

/**
 * @brief Mesh chunk with progressive loading data
 */
struct MeshChunk {
    size_t chunk_id;
    size_t triangle_count;
    geometry::BoundingBox bounds;
    LoadingPriority priority;
    QualityLevel current_quality;
    LoadingPhase current_phase;

    // Triangle data at different quality levels
    std::vector<geometry::Triangle> low_res_triangles;
    std::vector<geometry::Triangle> medium_res_triangles;
    std::vector<geometry::Triangle> high_res_triangles;
    std::vector<geometry::Triangle> full_triangles;

    // Memory management
    void* gpu_memory_ptr = nullptr;
    size_t gpu_memory_size = 0;
    bool gpu_uploaded = false;

    // Loading state
    std::atomic<bool> loading_in_progress{false};
    std::atomic<bool> loaded{false};
    std::atomic<bool> cancelled{false};
    std::chrono::steady_clock::time_point load_start_time;
    double estimated_load_time_ms = 0.0;

    // Importance scoring
    double importance_score = 0.0;
    size_t access_count = 0;
    std::chrono::steady_clock::time_point last_access_time;

    // File position information
    size_t file_offset = 0;
    size_t file_size = 0;
    std::vector<size_t> triangle_indices;  // indices in original file
};

/**
 * @brief Loading request with priority and callbacks
 */
struct LoadingRequest {
    size_t chunk_id;
    LoadingPriority priority;
    QualityLevel target_quality;
    LoadingPhase target_phase;

    std::function<void(const MeshChunk&)> success_callback;
    std::function<void(const std::string&)> error_callback;
    std::function<void(double)> progress_callback;

    std::promise<void> completion_promise;
    std::chrono::steady_clock::time_point request_time;
    bool urgent = false;
};

/**
 * @brief Progressive loading statistics
 */
struct ProgressiveLoadingStats {
    // Loading performance
    double total_load_time_ms = 0.0;
    size_t chunks_loaded = 0;
    size_t triangles_loaded = 0;
    double average_chunk_load_time_ms = 0.0;
    double peak_memory_usage_mb = 0.0;

    // Quality progression
    size_t quality_upgrades = 0;
    double average_quality_level = 0.0;
    double quality_improvement_rate = 0.0;

    // Memory efficiency
    size_t memory_hits = 0;
    size_t memory_misses = 0;
    double cache_hit_rate = 0.0;
    size_t compression_ratio = 1;

    // User experience
    double user_interaction_response_time_ms = 0.0;
    size_t prediction_accuracy_hits = 0;
    size_t prediction_accuracy_misses = 0;
    double prediction_accuracy = 0.0;

    // System performance
    double cpu_usage_percent = 0.0;
    double gpu_usage_percent = 0.0;
    size_t worker_thread_utilization = 0;
};

/**
 * @brief Progressive Loading System for Huge Files
 */
class ProgressiveLoadingSystem {
public:
    /**
     * @brief Constructor
     * @param config Progressive loading configuration
     */
    explicit ProgressiveLoadingSystem(const ProgressiveLoadingConfig& config = ProgressiveLoadingConfig{});

    /**
     * @brief Destructor
     */
    ~ProgressiveLoadingSystem();

    /**
     * @brief Initialize the progressive loading system
     * @param memory_pool Memory pool for large allocations
     * @param gpu_accelerator GPU acceleration system
     * @return true if initialization successful
     */
    bool initialize(LargeMeshMemoryPool* memory_pool = nullptr,
                   gpu::GPUAccelerationManager* gpu_accelerator = nullptr);

    /**
     * @brief Start loading a huge file progressively
     * @param file_path Path to the file to load
     * @param initial_view Initial view parameters for priority calculation
     * @return true if loading started successfully
     */
    bool start_progressive_load(const std::filesystem::path& file_path,
                               const std::array<double, 16>& initial_view = {});

    /**
     * @brief Request immediate loading of a specific chunk
     * @param chunk_id ID of the chunk to load
     * @param priority Loading priority
     * @param quality Target quality level
     * @return Future that completes when chunk is loaded
     */
    std::future<void> request_chunk_load(size_t chunk_id,
                                       LoadingPriority priority = LoadingPriority::HIGH,
                                       QualityLevel quality = QualityLevel::ADAPTIVE);

    /**
     * @brief Update user view focus for priority recalculation
     * @param view_matrix Current view matrix
     * @param projection_matrix Current projection matrix
     * @param viewport_size Current viewport dimensions
     */
    void update_view_focus(const std::array<double, 16>& view_matrix,
                          const std::array<double, 16>& projection_matrix,
                          const std::pair<size_t, size_t>& viewport_size);

    /**
     * @brief Get currently loaded chunks at specified quality
     * @param quality Minimum quality level required
     * @return Vector of loaded mesh chunks
     */
    std::vector<std::shared_ptr<MeshChunk>> get_loaded_chunks(QualityLevel quality = QualityLevel::LOW);

    /**
     * @brief Cancel all ongoing loading operations
     */
    void cancel_all_loading();

    /**
     * @brief Pause/resume background loading
     * @param paused Whether to pause background loading
     */
    void set_background_paused(bool paused);

    /**
     * @brief Check if loading is complete
     * @return true if all chunks are loaded at maximum quality
     */
    bool is_loading_complete() const;

    /**
     * @brief Get loading progress percentage
     * @return Loading progress (0.0 to 1.0)
     */
    double get_loading_progress() const;

    /**
     * @brief Get estimated time to completion
     * @return Estimated time in seconds
     */
    double get_estimated_time_to_completion() const;

    /**
     * @brief Get progressive loading statistics
     * @return Reference to statistics
     */
    const ProgressiveLoadingStats& get_statistics() const { return stats_; }

    /**
     * @brief Set loading configuration
     * @param config New configuration
     */
    void set_configuration(const ProgressiveLoadingConfig& config);

    /**
     * @brief Optimize loading strategy based on usage patterns
     */
    void optimize_loading_strategy();

    /**
     * @brief Preload chunks likely to be needed soon
     * @param predicted_view Predicted future view parameters
     * @param time_horizon_seconds How far ahead to predict
     */
    void preload_predicted_chunks(const std::array<double, 16>& predicted_view,
                                 double time_horizon_seconds = 5.0);

    /**
     * @brief Evict least important chunks to free memory
     * @param required_memory_mb Memory to free in MB
     * @return Actual memory freed in MB
     */
    double evict_chunks(size_t required_memory_mb);

    /**
     * @brief Get chunk containing specific point
     * @param point 3D point to locate
     * @return Chunk containing the point, or nullptr
     */
    std::shared_ptr<MeshChunk> get_chunk_at_point(const geometry::Point3D& point);

private:
    // System state
    bool initialized_;
    bool loading_active_;
    bool background_paused_;

    // Configuration
    ProgressiveLoadingConfig config_;

    // External dependencies
    LargeMeshMemoryPool* memory_pool_;
    gpu::GPUAccelerationManager* gpu_accelerator_;

    // File being loaded
    std::filesystem::path current_file_;
    std::unique_ptr<std::ifstream> file_stream_;
    geometry::BoundingBox total_bounds_;
    size_t total_triangles_ = 0;

    // Chunk management
    std::vector<std::shared_ptr<MeshChunk>> chunks_;
    std::unordered_map<size_t, std::shared_ptr<MeshChunk>> chunk_map_;
    std::mutex chunks_mutex_;

    // Loading queue and worker threads
    std::priority_queue<LoadingRequest, std::vector<LoadingRequest>,
                       std::function<bool(const LoadingRequest&, const LoadingRequest&)>> loading_queue_;
    std::vector<std::thread> worker_threads_;
    std::mutex queue_mutex_;
    std::condition_variable queue_condition_;
    std::atomic<bool> shutdown_requested_{false};

    // View and interaction tracking
    std::array<double, 16> current_view_matrix_{};
    std::array<double, 16> current_projection_matrix_{};
    std::pair<size_t, size_t> current_viewport_size_{800, 600};
    std::vector<std::array<double, 16>> view_history_;
    std::mutex view_mutex_;

    // Performance monitoring
    ProgressiveLoadingStats stats_;
    std::thread monitoring_thread_;
    bool monitoring_enabled_;

    // Chunk creation and management
    bool create_chunking_strategy();
    bool create_uniform_chunks();
    bool create_adaptive_chunks();
    bool create_spatial_chunks();

    // Loading operations
    void worker_thread_function();
    void process_loading_queue();
    bool load_chunk_from_file(std::shared_ptr<MeshChunk> chunk, QualityLevel quality);
    bool load_chunk_phase(std::shared_ptr<MeshChunk> chunk, LoadingPhase phase);

    // Quality and priority management
    void update_chunk_priorities();
    double calculate_chunk_importance(const std::shared_ptr<MeshChunk>& chunk) const;
    QualityLevel determine_optimal_quality(const std::shared_ptr<MeshChunk>& chunk) const;

    // Memory management
    void manage_memory_budget();
    void upload_chunk_to_gpu(std::shared_ptr<MeshChunk> chunk);
    void evict_chunk_from_gpu(std::shared_ptr<MeshChunk> chunk);

    // View-dependent optimization
    bool is_chunk_in_view(const std::shared_ptr<MeshChunk>& chunk) const;
    double calculate_view_distance(const std::shared_ptr<MeshChunk>& chunk) const;
    void predict_user_movement(std::array<double, 16>& predicted_view, double time_ahead) const;

    // Performance optimization
    void start_monitoring();
    void stop_monitoring();
    void monitoring_thread_function();
    void update_statistics();

    // File format handlers
    bool parse_file_metadata();
    bool read_stl_chunk(std::shared_ptr<MeshChunk> chunk, std::ifstream& file);
    bool read_obj_chunk(std::shared_ptr<MeshChunk> chunk, std::ifstream& file);
    bool read_3mf_chunk(std::shared_ptr<MeshChunk> chunk, std::ifstream& file);

    // Utility functions
    size_t estimate_chunk_memory_usage(const std::shared_ptr<MeshChunk>& chunk) const;
    void compress_chunk_data(std::shared_ptr<MeshChunk>& chunk);
    void decompress_chunk_data(std::shared_ptr<MeshChunk>& chunk);
    std::vector<size_t> get_triangles_in_region(const geometry::BoundingBox& bounds) const;

    // Error handling and recovery
    void handle_loading_error(size_t chunk_id, const std::string& error);
    bool recover_from_error();
};

/**
 * @brief Progressive loading manager for coordinated access
 */
class ProgressiveLoadingManager {
public:
    /**
     * @brief Get singleton instance
     * @return Reference to progressive loading manager
     */
    static ProgressiveLoadingManager& get_instance();

    /**
     * @brief Initialize progressive loading system
     * @param config Loading configuration
     * @return true if initialization successful
     */
    bool initialize(const ProgressiveLoadingConfig& config = ProgressiveLoadingConfig{});

    /**
     * @brief Initialize with memory pool and GPU support
     * @param config Loading configuration
     * @param memory_pool Memory pool for large allocations
     * @param gpu_accelerator GPU acceleration system
     * @return true if initialization successful
     */
    bool initialize_with_acceleration(const ProgressiveLoadingConfig& config,
                                    LargeMeshMemoryPool& memory_pool,
                                    gpu::GPUAccelerationManager& gpu_accelerator);

    /**
     * @brief Get progressive loading instance
     * @return Reference to progressive loading system
     */
    ProgressiveLoadingSystem& get_loader() { return *loader_; }

    /**
     * @brief Check if manager is initialized
     * @return true if initialized
     */
    bool is_initialized() const { return initialized_; }

private:
    ProgressiveLoadingManager();
    ~ProgressiveLoadingManager();

    std::unique_ptr<ProgressiveLoadingSystem> loader_;
    bool initialized_;
    mutable std::mutex init_mutex_;

    // Delete copy constructor and assignment operator
    ProgressiveLoadingManager(const ProgressiveLoadingManager&) = delete;
    ProgressiveLoadingManager& operator=(const ProgressiveLoadingManager&) = delete;
};

} // namespace performance
} // namespace turbo_snail