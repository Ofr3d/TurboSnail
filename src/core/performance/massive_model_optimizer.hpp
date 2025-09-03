#pragma once
#include "../geometry/mesh_plane_intersection.hpp"
#include "parallel_physics_engine.hpp"
#include <memory>
#include <vector>
#include <unordered_map>
#include <atomic>
#include <future>
#include <functional>

namespace mako::core::performance {

// Advanced memory optimization system for handling massive 3D models (>1GB)
class MassiveModelOptimizer {
public:
    // Model size categories and optimization strategies
    enum class ModelSizeCategory {
        SMALL_MODEL,        // <10MB, full in-memory processing
        MEDIUM_MODEL,       // 10-100MB, selective caching
        LARGE_MODEL,        // 100MB-1GB, streaming processing
        MASSIVE_MODEL,      // 1-10GB, advanced chunking
        ULTRA_MASSIVE_MODEL // >10GB, distributed processing
    };
    
    // Memory management configuration
    struct MemoryConfig {
        size_t max_system_memory_mb = 0;          // 0 = auto-detect
        size_t max_gpu_memory_mb = 0;             // 0 = auto-detect
        size_t working_set_limit_mb = 2048;       // Maximum working memory
        size_t cache_size_mb = 512;               // Result caching
        
        // Streaming parameters
        size_t chunk_size_mb = 64;                // Processing chunk size
        int max_concurrent_chunks = 4;            // Parallel chunk processing
        
        // Compression settings
        bool enable_geometry_compression = true;
        bool enable_lz4_compression = true;       // Fast compression for caching
        bool enable_mesh_simplification = true;   // LOD for preview/validation
        float simplification_ratio = 0.1f;       // 10% triangles for preview
        
        // Storage optimization
        std::string temp_directory = "./temp/";   // Temporary file storage
        bool use_memory_mapped_files = true;      // For very large models
        bool enable_ssd_acceleration = true;      // SSD-optimized access patterns
        
        std::string cache_directory = "./cache/"; // Persistent result cache
        bool enable_persistent_cache = true;
        int cache_retention_days = 30;
    };
    
    // Level-of-detail system for massive models
    struct LevelOfDetail {
        float detail_level = 1.0f;                // 1.0 = full detail, 0.1 = 10% detail
        int triangle_count = 0;
        int vertex_count = 0;
        size_t memory_usage_bytes = 0;
        
        // Quality metrics for this LOD
        float geometric_accuracy = 1.0f;          // Deviation from original
        float surface_quality_retention = 1.0f;   // Surface detail preservation
        bool suitable_for_physics_validation = true;
        bool suitable_for_final_slicing = true;
        
        std::vector<uint8_t> compressed_geometry; // Compressed mesh data
        std::unordered_map<std::string, std::vector<uint8_t>> cached_results; // Pre-computed analyses
    };
    
    // Streaming processing state
    struct StreamingState {
        std::atomic<size_t> bytes_processed{0};
        std::atomic<size_t> total_bytes{0};
        std::atomic<double> progress_percentage{0.0};
        std::atomic<bool> is_active{false};
        std::atomic<bool> cancellation_requested{false};
        
        // Performance metrics
        std::atomic<uint64_t> processing_time_ms{0};
        std::atomic<double> throughput_mb_per_second{0.0};
        std::atomic<size_t> peak_memory_usage_mb{0};
        std::atomic<int> active_chunks{0};
        
        std::string current_operation;
        std::vector<std::string> completed_operations;
        std::vector<std::string> error_messages;
    };

public:
    explicit MassiveModelOptimizer(const MemoryConfig& config = {});
    ~MassiveModelOptimizer();
    
    // Model loading and preprocessing
    std::future<std::shared_ptr<LevelOfDetail>> load_model_optimized(
        const std::string& file_path,
        float target_detail_level = 1.0f
    );
    
    std::vector<std::shared_ptr<LevelOfDetail>> generate_lod_hierarchy(
        const std::string& file_path,
        const std::vector<float>& detail_levels = {1.0f, 0.5f, 0.25f, 0.1f}
    );
    
    // Memory-efficient slicing for massive models
    struct MassiveSlicingConfig {
        float layer_height = 0.2f;
        int layers_per_chunk = 100;              // Process N layers at once
        bool enable_preview_mode = true;         // Use LOD for initial preview
        bool enable_progressive_refinement = true; // Refine quality as needed
        
        // Memory constraints
        size_t max_memory_per_layer_mb = 50;     // Memory limit per layer
        bool use_disk_based_layers = true;       // Store layers on disk vs RAM
        bool enable_layer_compression = true;    // Compress layer data
        
        // Quality vs performance trade-offs
        float geometry_precision = 0.01f;        // mm precision for geometry
        bool enable_adaptive_precision = true;   // Higher precision for complex areas
        int max_polygons_per_layer = 1000000;   // Polygon limit per layer
    };
    
    std::future<std::shared_ptr<StreamingState>> slice_massive_model(
        const std::string& model_path,
        const MassiveSlicingConfig& config,
        std::function<void(int, const std::vector<geometry::Polygon>&)> layer_callback = nullptr
    );
    
    // Chunked physics validation for massive models
    std::future<std::shared_ptr<StreamingState>> validate_physics_massive_model(
        const std::string& model_path,
        const algorithms::PrintingConditions& conditions,
        std::function<void(int, const algorithms::PhysicsValidationResult&)> chunk_callback = nullptr
    );
    
    // Advanced memory management
    class AdaptiveMemoryManager {
    public:
        AdaptiveMemoryManager(size_t initial_limit_mb = 2048);
        ~AdaptiveMemoryManager();
        
        // Memory allocation with automatic management
        void* allocate_managed(size_t size, const std::string& purpose = "");
        void deallocate_managed(void* ptr);
        
        // Automatic memory pressure handling
        void enable_automatic_cleanup(bool enable = true);
        void set_memory_pressure_thresholds(float warning = 0.8f, float critical = 0.9f);
        
        // Memory usage monitoring
        size_t get_current_usage_mb() const;
        size_t get_peak_usage_mb() const;
        float get_memory_pressure() const;      // 0.0 = no pressure, 1.0 = critical
        
        // Intelligent caching
        void cache_data(const std::string& key, const std::vector<uint8_t>& data, int priority = 0);
        std::optional<std::vector<uint8_t>> get_cached_data(const std::string& key);
        void clear_low_priority_cache(int max_priority_to_clear = 2);
        
        // Memory defragmentation
        void defragment_memory();
        void compact_cache();
        
        // Statistics
        struct MemoryStats {
            size_t total_allocated_mb = 0;
            size_t total_cached_mb = 0;
            size_t fragmentation_ratio_percent = 0;
            int active_allocations = 0;
            int cache_entries = 0;
            float cache_hit_rate = 0.0f;
            std::vector<std::pair<std::string, size_t>> allocation_breakdown; // purpose -> size
        };
        
        MemoryStats get_memory_statistics() const;
        
    private:
        struct ManagedAllocation {
            void* ptr;
            size_t size;
            std::string purpose;
            std::chrono::time_point<std::chrono::steady_clock> allocation_time;
            size_t access_count = 0;
            std::chrono::time_point<std::chrono::steady_clock> last_access;
        };
        
        std::unordered_map<void*, ManagedAllocation> m_allocations;
        mutable std::shared_mutex m_allocations_mutex;
        
        struct CacheEntry {
            std::vector<uint8_t> data;
            int priority;
            size_t access_count = 0;
            std::chrono::time_point<std::chrono::steady_clock> last_access;
        };
        
        std::unordered_map<std::string, CacheEntry> m_cache;
        mutable std::shared_mutex m_cache_mutex;
        
        std::atomic<size_t> m_current_usage{0};
        std::atomic<size_t> m_peak_usage{0};
        size_t m_limit_mb;
        
        bool m_auto_cleanup_enabled = false;
        float m_warning_threshold = 0.8f;
        float m_critical_threshold = 0.9f;
        
        void check_memory_pressure();
        void emergency_cleanup();
        void update_usage_stats();
    };
    
    // Intelligent model chunking strategies
    class ModelChunkingEngine {
    public:
        enum ChunkingStrategy {
            SPATIAL_OCTREE,          // Divide by 3D spatial regions
            LAYER_BASED,            // Chunk by Z-layers (best for slicing)
            COMPLEXITY_ADAPTIVE,    // Variable chunk size based on geometry complexity
            MEMORY_CONSTRAINED,     // Chunk size determined by memory limits
            HYBRID_OPTIMIZED        // Combination of strategies
        };
        
        struct ChunkInfo {
            int chunk_id;
            std::array<float, 6> bounding_box;    // min_x, min_y, min_z, max_x, max_y, max_z
            int triangle_count;
            size_t estimated_memory_mb;
            float complexity_score;
            std::vector<int> dependent_chunks;     // Chunks that must be loaded together
            bool is_critical;                      // Critical for structural integrity
        };
        
        std::vector<ChunkInfo> generate_chunking_strategy(
            const std::string& model_path,
            ChunkingStrategy strategy = HYBRID_OPTIMIZED,
            size_t target_chunk_size_mb = 64
        );
        
        std::future<std::vector<uint8_t>> load_chunk_async(
            const std::string& model_path,
            const ChunkInfo& chunk,
            bool enable_compression = true
        );
        
        void preload_adjacent_chunks(
            const std::string& model_path,
            int current_chunk_id,
            const std::vector<ChunkInfo>& chunk_info
        );
        
        // Intelligent chunk scheduling
        std::vector<int> optimize_chunk_processing_order(
            const std::vector<ChunkInfo>& chunks,
            const std::string& operation_type = "slicing"
        );
        
    private:
        std::unique_ptr<AdaptiveMemoryManager> m_memory_manager;
        std::unordered_map<std::string, std::vector<ChunkInfo>> m_chunking_cache;
        std::unordered_map<int, std::vector<uint8_t>> m_preloaded_chunks;
        mutable std::shared_mutex m_cache_mutex;
    };
    
    // Progressive quality refinement
    class ProgressiveRefinement {
    public:
        enum RefinementStage {
            INITIAL_PREVIEW,        // Very low quality, fast preview
            BASIC_VALIDATION,       // Medium quality, basic physics check
            DETAILED_ANALYSIS,      // High quality, full analysis
            PRODUCTION_QUALITY      // Maximum quality, final output
        };
        
        struct RefinementConfig {
            RefinementStage target_stage = PRODUCTION_QUALITY;
            bool auto_progress_stages = true;
            float quality_threshold_for_progression = 0.8f;
            
            // User interaction settings
            bool allow_user_cancellation = true;
            bool show_intermediate_results = true;
            int update_frequency_ms = 500;
        };
        
        std::future<std::shared_ptr<StreamingState>> refine_progressively(
            const std::string& model_path,
            const RefinementConfig& config,
            std::function<void(RefinementStage, float)> progress_callback = nullptr
        );
        
        // Quality assessment
        float assess_current_quality(
            const LevelOfDetail& current_lod,
            const std::string& quality_metric = "geometric_accuracy"
        );
        
        bool is_quality_sufficient_for_stage(
            const LevelOfDetail& lod,
            RefinementStage stage,
            float quality_threshold = 0.8f
        );
        
    private:
        std::unique_ptr<ModelChunkingEngine> m_chunking_engine;
        std::vector<RefinementStage> m_completed_stages;
        std::atomic<RefinementStage> m_current_stage{INITIAL_PREVIEW};
    };
    
    // Performance monitoring and optimization
    struct PerformanceProfile {
        // System resource utilization
        float cpu_utilization_percent = 0.0f;
        float memory_utilization_percent = 0.0f;
        float gpu_utilization_percent = 0.0f;
        float disk_io_utilization_percent = 0.0f;
        
        // Processing metrics
        double throughput_triangles_per_second = 0.0;
        double throughput_mb_per_second = 0.0;
        uint64_t total_processing_time_ms = 0;
        
        // Bottleneck analysis
        std::string primary_bottleneck = "none";   // cpu, memory, disk, gpu
        std::vector<std::string> optimization_recommendations;
        
        // Cache effectiveness
        float geometry_cache_hit_rate = 0.0f;
        float result_cache_hit_rate = 0.0f;
        size_t cache_memory_usage_mb = 0;
        
        // Quality vs performance trade-offs
        float current_quality_score = 1.0f;
        float performance_quality_ratio = 1.0f;   // Higher = better performance per quality unit
    };
    
    PerformanceProfile profile_performance() const;
    void auto_optimize_for_system();
    void optimize_for_speed();
    void optimize_for_quality();
    void optimize_for_memory_efficiency();

public:
    // High-level convenience functions
    std::future<bool> can_process_model(
        const std::string& file_path,
        size_t available_memory_mb = 0
    );
    
    ModelSizeCategory categorize_model_size(const std::string& file_path);
    
    std::vector<std::string> get_optimization_recommendations(
        const std::string& file_path
    );
    
    // Batch processing for multiple massive models
    std::future<std::shared_ptr<StreamingState>> process_model_batch(
        const std::vector<std::string>& file_paths,
        std::function<void(const std::string&, float)> progress_callback = nullptr
    );
    
    // Model format conversion with optimization
    std::future<bool> convert_and_optimize_model(
        const std::string& input_path,
        const std::string& output_path,
        const std::string& target_format = "optimized_binary",
        float compression_ratio = 0.8f
    );

private:
    MemoryConfig m_config;
    std::unique_ptr<AdaptiveMemoryManager> m_memory_manager;
    std::unique_ptr<ModelChunkingEngine> m_chunking_engine;
    std::unique_ptr<ProgressiveRefinement> m_refinement_engine;
    
    // Model analysis cache
    std::unordered_map<std::string, ModelSizeCategory> m_size_category_cache;
    std::unordered_map<std::string, std::vector<LevelOfDetail>> m_lod_cache;
    mutable std::shared_mutex m_cache_mutex;
    
    // Performance monitoring
    mutable PerformanceProfile m_current_profile;
    std::chrono::high_resolution_clock::time_point m_profile_start_time;
    
    // Background optimization thread
    std::atomic<bool> m_optimization_active{false};
    std::thread m_optimization_thread;
    void background_optimization_loop();
    
    // Utility methods
    ModelSizeCategory determine_size_category(size_t file_size_bytes, int estimated_triangles);
    float estimate_processing_time(const std::string& file_path, const std::string& operation);
    size_t estimate_memory_requirements(const std::string& file_path, float detail_level = 1.0f);
    
    // File format detection and optimization
    std::string detect_file_format(const std::string& file_path);
    bool is_format_optimized_for_streaming(const std::string& format);
    
    // Compression and decompression
    std::vector<uint8_t> compress_geometry_data(
        const std::vector<uint8_t>& raw_data,
        const std::string& compression_method = "lz4"
    );
    
    std::vector<uint8_t> decompress_geometry_data(
        const std::vector<uint8_t>& compressed_data,
        const std::string& compression_method = "lz4"
    );
    
    // System resource detection
    struct SystemCapabilities {
        size_t total_ram_mb;
        size_t available_ram_mb;
        int cpu_cores;
        bool has_ssd_storage;
        bool has_gpu_memory;
        size_t gpu_memory_mb;
        float disk_bandwidth_mb_per_second;
    };
    
    SystemCapabilities detect_system_capabilities();
    void optimize_for_detected_hardware(const SystemCapabilities& caps);
};

// Utility functions for massive model optimization
namespace massive_model_utils {
    
    // File size and complexity estimation
    size_t estimate_file_size_from_path(const std::string& file_path);
    int estimate_triangle_count_from_file_size(size_t file_size_bytes, const std::string& format);
    float calculate_model_complexity_score(const std::string& file_path);
    
    // Memory requirement estimation
    size_t estimate_slicing_memory_requirements(
        int triangle_count,
        float layer_height,
        int estimated_layers
    );
    
    size_t estimate_physics_validation_memory_requirements(
        int triangle_count,
        bool full_thermal_analysis = true
    );
    
    // Performance prediction
    double predict_processing_time(
        const MassiveModelOptimizer::ModelSizeCategory& category,
        const std::string& operation_type,
        const MassiveModelOptimizer::SystemCapabilities& system
    );
    
    // Model format optimization
    bool should_convert_for_optimization(
        const std::string& current_format,
        const MassiveModelOptimizer::ModelSizeCategory& size_category
    );
    
    std::string recommend_optimal_format(
        const MassiveModelOptimizer::ModelSizeCategory& size_category,
        const std::string& primary_use_case = "slicing"
    );
    
    // Cache management utilities
    void cleanup_expired_cache_files(
        const std::string& cache_directory,
        int retention_days = 30
    );
    
    size_t calculate_cache_directory_size(const std::string& cache_directory);
    
    void compact_cache_directory(
        const std::string& cache_directory,
        size_t target_size_mb = 1024
    );
}

} // namespace mako::core::performance