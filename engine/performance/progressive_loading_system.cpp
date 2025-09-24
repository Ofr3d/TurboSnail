/**
 * @file progressive_loading_system.cpp
 * @brief Implementation of Progressive Loading System for Huge Files
 */

#include "progressive_loading_system.hpp"
#include "../geometry/geometry_types.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"
#include <algorithm>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <numeric>
#include <limits>

namespace turbo_snail {
namespace performance {

// Constructor
ProgressiveLoadingSystem::ProgressiveLoadingSystem(const ProgressiveLoadingConfig& config)
    : initialized_(false)
    , loading_active_(false)
    , background_paused_(false)
    , config_(config)
    , memory_pool_(nullptr)
    , gpu_accelerator_(nullptr)
    , total_triangles_(0)
    , loading_queue_([](const LoadingRequest& a, const LoadingRequest& b) {
        return a.priority < b.priority;
    })
    , monitoring_enabled_(false) {

    // Initialize default view matrices
    std::fill(current_view_matrix_.begin(), current_view_matrix_.end(), 0.0);
    std::fill(current_projection_matrix_.begin(), current_projection_matrix_.end(), 0.0);
    current_view_matrix_[0] = current_view_matrix_[5] = current_view_matrix_[10] = current_view_matrix_[15] = 1.0;
    current_projection_matrix_[0] = current_projection_matrix_[5] = current_projection_matrix_[10] = current_projection_matrix_[15] = 1.0;
}

// Destructor
ProgressiveLoadingSystem::~ProgressiveLoadingSystem() {
    shutdown_requested_ = true;

    // Stop monitoring
    if (monitoring_enabled_) {
        stop_monitoring();
    }

    // Signal worker threads to shutdown
    queue_condition_.notify_all();

    // Wait for worker threads to finish
    for (auto& thread : worker_threads_) {
        if (thread.joinable()) {
            thread.join();
        }
    }

    // Clean up GPU resources
    for (auto& chunk : chunks_) {
        if (chunk->gpu_uploaded) {
            evict_chunk_from_gpu(chunk);
        }
    }

    LOG_INFO("ProgressiveLoadingSystem destroyed");
}

// Initialize the progressive loading system
bool ProgressiveLoadingSystem::initialize(LargeMeshMemoryPool* memory_pool,
                                        gpu::GPUAccelerationManager* gpu_accelerator) {
    try {
        memory_pool_ = memory_pool;
        gpu_accelerator_ = gpu_accelerator;

        // Initialize worker threads
        if (config_.enable_background_loading) {
            size_t num_workers = std::min(config_.worker_threads, config_.max_concurrent_loads);
            worker_threads_.reserve(num_workers);

            for (size_t i = 0; i < num_workers; ++i) {
                worker_threads_.emplace_back(&ProgressiveLoadingSystem::worker_thread_function, this);
            }
        }

        // Start monitoring thread
        start_monitoring();

        initialized_ = true;
        LOG_INFO("ProgressiveLoadingSystem initialized with {} worker threads", worker_threads_.size());
        return true;

    } catch (const std::exception& e) {
        LOG_ERROR("Failed to initialize ProgressiveLoadingSystem: {}", e.what());
        return false;
    }
}

// Start loading a huge file progressively
bool ProgressiveLoadingSystem::start_progressive_load(const std::filesystem::path& file_path,
                                                     const std::array<double, 16>& initial_view) {
    if (!initialized_) {
        LOG_ERROR("ProgressiveLoadingSystem not initialized");
        return false;
    }

    try {
        current_file_ = file_path;

        // Update initial view
        if (!initial_view.empty()) {
            current_view_matrix_ = initial_view;
        }

        // Open file and parse metadata
        file_stream_ = std::make_unique<std::ifstream>(file_path, std::ios::binary);
        if (!file_stream_->is_open()) {
            LOG_ERROR("Failed to open file: {}", file_path.string());
            return false;
        }

        // Parse file metadata
        if (!parse_file_metadata()) {
            LOG_ERROR("Failed to parse file metadata");
            return false;
        }

        // Create chunking strategy
        if (!create_chunking_strategy()) {
            LOG_ERROR("Failed to create chunking strategy");
            return false;
        }

        loading_active_ = true;
        LOG_INFO("Started progressive loading of {} ({} triangles, {} chunks)",
                 file_path.string(), total_triangles_, chunks_.size());

        // Start initial loading of critical chunks
        update_chunk_priorities();

        return true;

    } catch (const std::exception& e) {
        LOG_ERROR("Failed to start progressive loading: {}", e.what());
        return false;
    }
}

// Request immediate loading of a specific chunk
std::future<void> ProgressiveLoadingSystem::request_chunk_load(size_t chunk_id,
                                                              LoadingPriority priority,
                                                              QualityLevel quality) {
    LoadingRequest request;
    request.chunk_id = chunk_id;
    request.priority = priority;
    request.target_quality = quality;
    request.target_phase = LoadingPhase::FULL_DETAIL;
    request.request_time = std::chrono::steady_clock::now();

    // Set default callbacks
    request.success_callback = [](const MeshChunk& chunk) {
        LOG_DEBUG("Chunk {} loaded successfully", chunk.chunk_id);
    };

    request.error_callback = [chunk_id](const std::string& error) {
        LOG_ERROR("Failed to load chunk {}: {}", chunk_id, error);
    };

    // Add to loading queue
    {
        std::lock_guard<std::mutex> lock(queue_mutex_);
        loading_queue_.push(request);
    }

    queue_condition_.notify_one();
    return request.completion_promise.get_future();
}

// Update user view focus for priority recalculation
void ProgressiveLoadingSystem::update_view_focus(const std::array<double, 16>& view_matrix,
                                               const std::array<double, 16>& projection_matrix,
                                               const std::pair<size_t, size_t>& viewport_size) {
    std::lock_guard<std::mutex> lock(view_mutex_);

    // Update current view
    current_view_matrix_ = view_matrix;
    current_projection_matrix_ = projection_matrix;
    current_viewport_size_ = viewport_size;

    // Add to view history for prediction
    view_history_.push_back(view_matrix);
    if (view_history_.size() > config_.loading_history_size) {
        view_history_.erase(view_history_.begin());
    }

    // Recalculate chunk priorities based on new view
    update_chunk_priorities();
}

// Get currently loaded chunks at specified quality
std::vector<std::shared_ptr<MeshChunk>> ProgressiveLoadingSystem::get_loaded_chunks(QualityLevel quality) {
    std::lock_guard<std::mutex> lock(chunks_mutex_);

    std::vector<std::shared_ptr<MeshChunk>> loaded_chunks;
    loaded_chunks.reserve(chunks_.size());

    for (const auto& chunk : chunks_) {
        if (chunk->loaded && static_cast<int>(chunk->current_quality) >= static_cast<int>(quality)) {
            loaded_chunks.push_back(chunk);
        }
    }

    return loaded_chunks;
}

// Cancel all ongoing loading operations
void ProgressiveLoadingSystem::cancel_all_loading() {
    std::lock_guard<std::mutex> lock(chunks_mutex_);

    for (auto& chunk : chunks_) {
        if (chunk->loading_in_progress) {
            chunk->cancelled = true;
        }
    }

    LOG_INFO("Cancelled all ongoing loading operations");
}

// Pause/resume background loading
void ProgressiveLoadingSystem::set_background_paused(bool paused) {
    background_paused_ = paused;
    LOG_INFO("Background loading {}", paused ? "paused" : "resumed");
}

// Check if loading is complete
bool ProgressiveLoadingSystem::is_loading_complete() const {
    std::lock_guard<std::mutex> lock(chunks_mutex_);

    for (const auto& chunk : chunks_) {
        if (!chunk->loaded || chunk->current_quality < config_.max_quality) {
            return false;
        }
    }

    return true;
}

// Get loading progress percentage
double ProgressiveLoadingSystem::get_loading_progress() const {
    std::lock_guard<std::mutex> lock(chunks_mutex_);

    if (chunks_.empty()) {
        return 0.0;
    }

    size_t total_weight = 0;
    size_t loaded_weight = 0;

    for (const auto& chunk : chunks_) {
        size_t chunk_weight = chunk->triangle_count;
        total_weight += chunk_weight;

        if (chunk->loaded) {
            double quality_ratio = static_cast<double>(chunk->current_quality) /
                                 static_cast<double>(QualityLevel::HIGHEST);
            loaded_weight += static_cast<size_t>(chunk_weight * quality_ratio);
        }
    }

    return total_weight > 0 ? static_cast<double>(loaded_weight) / total_weight : 0.0;
}

// Get estimated time to completion
double ProgressiveLoadingSystem::get_estimated_time_to_completion() const {
    double progress = get_loading_progress();
    if (progress <= 0.0 || progress >= 1.0) {
        return 0.0;
    }

    auto now = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration<double>(now - chunks_.front()->load_start_time).count();

    return elapsed * (1.0 - progress) / progress;
}

// Set loading configuration
void ProgressiveLoadingSystem::set_configuration(const ProgressiveLoadingConfig& config) {
    config_ = config;
    LOG_INFO("Updated progressive loading configuration");
}

// Optimize loading strategy based on usage patterns
void ProgressiveLoadingSystem::optimize_loading_strategy() {
    // Analyze loading patterns and optimize
    if (stats_.prediction_accuracy < 0.5) {
        // Improve prediction algorithm
        config_.interaction_prediction_sensitivity *= 0.9;
        LOG_INFO("Reduced prediction sensitivity due to low accuracy");
    }

    if (stats_.cache_hit_rate < 0.3) {
        // Adjust chunking strategy
        config_.target_chunk_size = static_cast<size_t>(config_.target_chunk_size * 1.2);
        LOG_INFO("Increased chunk size due to low cache hit rate");
    }

    update_chunk_priorities();
}

// Preload chunks likely to be needed soon
void ProgressiveLoadingSystem::preload_predicted_chunks(const std::array<double, 16>& predicted_view,
                                                        double time_horizon_seconds) {
    std::lock_guard<std::mutex> lock(chunks_mutex_);

    // Calculate predicted view-dependent priorities
    std::vector<std::pair<size_t, double>> predicted_priorities;
    predicted_priorities.reserve(chunks_.size());

    for (size_t i = 0; i < chunks_.size(); ++i) {
        double importance = calculate_chunk_importance(chunks_[i]);

        // Adjust for predicted view
        if (!predicted_view.empty()) {
            // Simple distance-based prediction (could be enhanced)
            geometry::Point3D chunk_center = chunks_[i]->bounds.center();
            double distance = std::sqrt(chunk_center.x * chunk_center.x +
                                       chunk_center.y * chunk_center.y +
                                       chunk_center.z * chunk_center.z);
            importance *= std::exp(-distance / 100.0);  // Exponential falloff
        }

        predicted_priorities.emplace_back(i, importance);
    }

    // Sort by predicted priority and preload top chunks
    std::sort(predicted_priorities.begin(), predicted_priorities.end(),
              [](const auto& a, const auto& b) { return a.second > b.second; });

    size_t preload_count = std::min(config_.prefetch_distance, chunks_.size());
    for (size_t i = 0; i < preload_count; ++i) {
        size_t chunk_id = predicted_priorities[i].first;
        if (!chunks_[chunk_id]->loaded && !chunks_[chunk_id]->loading_in_progress) {
            request_chunk_load(chunk_id, LoadingPriority::MEDIUM, QualityLevel::MEDIUM);
        }
    }
}

// Evict least important chunks to free memory
double ProgressiveLoadingSystem::evict_chunks(size_t required_memory_mb) {
    std::lock_guard<std::mutex> lock(chunks_mutex_);

    std::vector<std::pair<size_t, double>> eviction_candidates;
    eviction_candidates.reserve(chunks_.size());

    // Calculate eviction priority for each chunk
    for (size_t i = 0; i < chunks_.size(); ++i) {
        auto& chunk = chunks_[i];
        if (chunk->loaded && !chunk->loading_in_progress) {
            double eviction_priority = -chunk->importance_score;  // Negative for ascending sort

            // Consider last access time
            auto time_since_access = std::chrono::steady_clock::now() - chunk->last_access_time;
            double age_hours = std::chrono::duration<double>(time_since_access).count() / 3600.0;
            eviction_priority += age_hours * 0.1;

            eviction_candidates.emplace_back(i, eviction_priority);
        }
    }

    // Sort by eviction priority (ascending)
    std::sort(eviction_candidates.begin(), eviction_candidates.end(),
              [](const auto& a, const auto& b) { return a.second < b.second; });

    double freed_memory = 0.0;
    for (const auto& candidate : eviction_candidates) {
        if (freed_memory >= required_memory_mb) {
            break;
        }

        auto& chunk = chunks_[candidate.first];
        size_t chunk_memory = estimate_chunk_memory_usage(chunk);

        // Evict from GPU first
        if (chunk->gpu_uploaded) {
            evict_chunk_from_gpu(chunk);
        }

        // Clear triangle data (keep metadata)
        chunk->low_res_triangles.clear();
        chunk->medium_res_triangles.clear();
        chunk->high_res_triangles.clear();
        chunk->full_triangles.clear();
        chunk->loaded = false;

        freed_memory += chunk_memory / (1024.0 * 1024.0);

        LOG_DEBUG("Evicted chunk {} (freed {} MB)", chunk->chunk_id,
                 chunk_memory / (1024.0 * 1024.0));
    }

    return freed_memory;
}

// Get chunk containing specific point
std::shared_ptr<MeshChunk> ProgressiveLoadingSystem::get_chunk_at_point(const geometry::Point3D& point) {
    std::lock_guard<std::mutex> lock(chunks_mutex_);

    for (const auto& chunk : chunks_) {
        if (chunk->bounds.contains(point)) {
            return chunk;
        }
    }

    return nullptr;
}

// Create chunking strategy
bool ProgressiveLoadingSystem::create_chunking_strategy() {
    try {
        chunks_.clear();
        chunk_map_.clear();

        switch (config_.strategy) {
            case ChunkingStrategy::UNIFORM:
                return create_uniform_chunks();

            case ChunkingStrategy::ADAPTIVE_COMPLEXITY:
                return create_adaptive_chunks();

            case ChunkingStrategy::SPATIAL_OCTREE:
                return create_spatial_chunks();

            case ChunkingStrategy::HYBRID:
                // Try spatial first, fallback to uniform
                if (!create_spatial_chunks()) {
                    LOG_WARN("Spatial chunking failed, falling back to uniform");
                    return create_uniform_chunks();
                }
                return true;

            default:
                LOG_WARN("Unknown chunking strategy, using uniform");
                return create_uniform_chunks();
        }

    } catch (const std::exception& e) {
        LOG_ERROR("Failed to create chunking strategy: {}", e.what());
        return false;
    }
}

// Create uniform chunks
bool ProgressiveLoadingSystem::create_uniform_chunks() {
    size_t triangles_per_chunk = config_.target_chunk_size;
    size_t num_chunks = (total_triangles_ + triangles_per_chunk - 1) / triangles_per_chunk;

    chunks_.reserve(num_chunks);

    for (size_t i = 0; i < num_chunks; ++i) {
        auto chunk = std::make_shared<MeshChunk>();
        chunk->chunk_id = i;
        chunk->triangle_count = std::min(triangles_per_chunk,
                                       total_triangles_ - i * triangles_per_chunk);
        chunk->priority = LoadingPriority::MEDIUM;
        chunk->current_quality = QualityLevel::LOWEST;
        chunk->current_phase = LoadingPhase::METADATA;
        chunk->importance_score = 1.0;

        // Calculate approximate bounds (will be refined during loading)
        double chunk_ratio = static_cast<double>(i) / num_chunks;
        chunk->bounds.min = geometry::Point3D{
            total_bounds_.min.x + (total_bounds_.max.x - total_bounds_.min.x) * chunk_ratio,
            total_bounds_.min.y,
            total_bounds_.min.z
        };
        chunk->bounds.max = geometry::Point3D{
            total_bounds_.min.x + (total_bounds_.max.x - total_bounds_.min.x) * (chunk_ratio + 1.0/num_chunks),
            total_bounds_.max.y,
            total_bounds_.max.z
        };

        chunks_.push_back(chunk);
        chunk_map_[i] = chunk;
    }

    LOG_INFO("Created {} uniform chunks ({} triangles each)", num_chunks, triangles_per_chunk);
    return true;
}

// Create adaptive chunks based on complexity
bool ProgressiveLoadingSystem::create_adaptive_chunks() {
    // This would require analyzing the mesh complexity distribution
    // For now, fall back to uniform chunking
    LOG_INFO("Adaptive chunking not fully implemented, using uniform");
    return create_uniform_chunks();
}

// Create spatial chunks
bool ProgressiveLoadingSystem::create_spatial_chunks() {
    // Simple octree-like spatial division
    geometry::Point3D center = total_bounds_.center();
    geometry::Point3D half_size = total_bounds_.size() * 0.5;

    // Create 8 octants
    std::vector<geometry::BoundingBox> octants;
    octants.reserve(8);

    for (int x = 0; x < 2; ++x) {
        for (int y = 0; y < 2; ++y) {
            for (int z = 0; z < 2; ++z) {
                geometry::BoundingBox octant;
                octant.min = geometry::Point3D{
                    center.x + (x == 0 ? -half_size.x : 0),
                    center.y + (y == 0 ? -half_size.y : 0),
                    center.z + (z == 0 ? -half_size.z : 0)
                };
                octant.max = geometry::Point3D{
                    center.x + (x == 0 ? 0 : half_size.x),
                    center.y + (y == 0 ? 0 : half_size.y),
                    center.z + (z == 0 ? 0 : half_size.z)
                };
                octants.push_back(octant);
            }
        }
    }

    // Create chunks for each octant
    chunks_.reserve(octants.size());

    for (size_t i = 0; i < octants.size(); ++i) {
        auto chunk = std::make_shared<MeshChunk>();
        chunk->chunk_id = i;
        chunk->triangle_count = total_triangles_ / octants.size();  // Approximate
        chunk->bounds = octants[i];
        chunk->priority = LoadingPriority::MEDIUM;
        chunk->current_quality = QualityLevel::LOWEST;
        chunk->current_phase = LoadingPhase::METADATA;
        chunk->importance_score = 1.0;

        chunks_.push_back(chunk);
        chunk_map_[i] = chunk;
    }

    LOG_INFO("Created {} spatial chunks", octants.size());
    return true;
}

// Worker thread function
void ProgressiveLoadingSystem::worker_thread_function() {
    while (!shutdown_requested_) {
        LoadingRequest request;

        // Get next request from queue
        {
            std::unique_lock<std::mutex> lock(queue_mutex_);
            queue_condition_.wait(lock, [this]() {
                return shutdown_requested_ || !loading_queue_.empty();
            });

            if (shutdown_requested_) {
                break;
            }

            if (loading_queue_.empty() || background_paused_) {
                continue;
            }

            request = loading_queue_.top();
            loading_queue_.pop();
        }

        // Process the request
        try {
            auto chunk_it = chunk_map_.find(request.chunk_id);
            if (chunk_it != chunk_map_.end()) {
                auto& chunk = chunk_it->second;

                if (!chunk->cancelled) {
                    chunk->loading_in_progress = true;
                    chunk->load_start_time = std::chrono::steady_clock::now();

                    bool success = load_chunk_from_file(chunk, request.target_quality);

                    chunk->loading_in_progress = false;
                    chunk->last_access_time = std::chrono::steady_clock::now();

                    if (success) {
                        chunk->access_count++;
                        request.success_callback(*chunk);
                    } else {
                        request.error_callback("Failed to load chunk");
                    }
                }
            }

            request.completion_promise.set_value();

        } catch (const std::exception& e) {
            LOG_ERROR("Error processing loading request: {}", e.what());
            request.error_callback(e.what());
            request.completion_promise.set_value();
        }
    }
}

// Load chunk from file
bool ProgressiveLoadingSystem::load_chunk_from_file(std::shared_ptr<MeshChunk> chunk, QualityLevel quality) {
    try {
        std::string extension = current_file_.extension().string();
        std::transform(extension.begin(), extension.end(), extension.begin(), ::tolower);

        // Load appropriate quality level
        if (quality >= QualityLevel::HIGHEST) {
            return load_chunk_phase(chunk, LoadingPhase::FULL_DETAIL);
        } else if (quality >= QualityLevel::HIGH) {
            return load_chunk_phase(chunk, LoadingPhase::HIGH_RES_MESH);
        } else if (quality >= QualityLevel::MEDIUM) {
            return load_chunk_phase(chunk, LoadingPhase::MEDIUM_RES_MESH);
        } else {
            return load_chunk_phase(chunk, LoadingPhase::LOW_RES_MESH);
        }

    } catch (const std::exception& e) {
        LOG_ERROR("Failed to load chunk {}: {}", chunk->chunk_id, e.what());
        return false;
    }
}

// Load chunk at specific phase
bool ProgressiveLoadingSystem::load_chunk_phase(std::shared_ptr<MeshChunk> chunk, LoadingPhase phase) {
    // This is a simplified implementation
    // In a real implementation, this would read the actual chunk data from file

    try {
        // Simulate loading delay for demonstration
        std::this_thread::sleep_for(std::chrono::milliseconds(10));

        // Create dummy triangle data for demonstration
        std::vector<geometry::Triangle> triangles;
        size_t triangle_count = chunk->triangle_count;

        if (phase == LoadingPhase::LOW_RES_MESH) {
            triangle_count = std::max(size_t(10), triangle_count / 10);
        } else if (phase == LoadingPhase::MEDIUM_RES_MESH) {
            triangle_count = std::max(size_t(50), triangle_count / 3);
        } else if (phase == LoadingPhase::HIGH_RES_MESH) {
            triangle_count = std::max(size_t(100), triangle_count / 2);
        }

        // Generate dummy triangles within chunk bounds
        triangles.reserve(triangle_count);
        for (size_t i = 0; i < triangle_count; ++i) {
            geometry::Triangle tri;
            double t = static_cast<double>(i) / triangle_count;

            tri.v0 = geometry::Point3D{
                chunk->bounds.min.x + (chunk->bounds.max.x - chunk->bounds.min.x) * t,
                chunk->bounds.min.y + (chunk->bounds.max.y - chunk->bounds.min.y) * (1 - t),
                chunk->bounds.min.z
            };

            tri.v1 = geometry::Point3D{
                chunk->bounds.min.x + (chunk->bounds.max.x - chunk->bounds.min.x) * t,
                chunk->bounds.min.y,
                chunk->bounds.min.z + (chunk->bounds.max.z - chunk->bounds.min.z) * t
            };

            tri.v2 = geometry::Point3D{
                chunk->bounds.min.x,
                chunk->bounds.min.y + (chunk->bounds.max.y - chunk->bounds.min.y) * t,
                chunk->bounds.min.z + (chunk->bounds.max.z - chunk->bounds.min.z) * (1 - t)
            };

            triangles.push_back(tri);
        }

        // Store triangles in appropriate quality level
        switch (phase) {
            case LoadingPhase::LOW_RES_MESH:
                chunk->low_res_triangles = std::move(triangles);
                chunk->current_quality = QualityLevel::LOW;
                break;
            case LoadingPhase::MEDIUM_RES_MESH:
                chunk->medium_res_triangles = std::move(triangles);
                chunk->current_quality = QualityLevel::MEDIUM;
                break;
            case LoadingPhase::HIGH_RES_MESH:
                chunk->high_res_triangles = std::move(triangles);
                chunk->current_quality = QualityLevel::HIGH;
                break;
            case LoadingPhase::FULL_DETAIL:
                chunk->full_triangles = std::move(triangles);
                chunk->current_quality = QualityLevel::HIGHEST;
                break;
            default:
                return false;
        }

        chunk->current_phase = phase;
        chunk->loaded = true;

        // Upload to GPU if available
        if (gpu_accelerator_ && config_.enable_gpu_acceleration) {
            upload_chunk_to_gpu(chunk);
        }

        LOG_DEBUG("Loaded chunk {} at phase {} ({} triangles)",
                  chunk->chunk_id, static_cast<int>(phase), triangles.size());

        return true;

    } catch (const std::exception& e) {
        LOG_ERROR("Failed to load chunk {} at phase {}: {}",
                  chunk->chunk_id, static_cast<int>(phase), e.what());
        return false;
    }
}

// Update chunk priorities based on current view
void ProgressiveLoadingSystem::update_chunk_priorities() {
    std::lock_guard<std::mutex> lock(chunks_mutex_);

    for (auto& chunk : chunks_) {
        double importance = calculate_chunk_importance(chunk);
        chunk->importance_score = importance;

        // Set priority based on importance
        if (importance > 0.8) {
            chunk->priority = LoadingPriority::CRITICAL;
        } else if (importance > 0.6) {
            chunk->priority = LoadingPriority::HIGH;
        } else if (importance > 0.3) {
            chunk->priority = LoadingPriority::MEDIUM;
        } else {
            chunk->priority = LoadingPriority::LOW;
        }

        // Request loading for important chunks
        if (importance > 0.5 && !chunk->loaded && !chunk->loading_in_progress) {
            request_chunk_load(chunk->chunk_id, chunk->priority);
        }
    }
}

// Calculate chunk importance score
double ProgressiveLoadingSystem::calculate_chunk_importance(const std::shared_ptr<MeshChunk>& chunk) const {
    double importance = 0.0;

    // View-based importance
    if (is_chunk_in_view(chunk)) {
        importance += 0.7;

        // Distance-based importance
        double distance = calculate_view_distance(chunk);
        importance += std::exp(-distance / 100.0) * 0.3;
    }

    // Size-based importance (larger chunks are more important)
    double size_ratio = static_cast<double>(chunk->triangle_count) /
                       static_cast<double>(total_triangles_);
    importance += size_ratio * 0.2;

    // Access pattern importance
    double access_bonus = std::log1p(chunk->access_count) * 0.1;
    importance += access_bonus;

    return std::clamp(importance, 0.0, 1.0);
}

// Determine optimal quality level for chunk
QualityLevel ProgressiveLoadingSystem::determine_optimal_quality(const std::shared_ptr<MeshChunk>& chunk) const {
    if (!config_.enable_adaptive_quality) {
        return config_.base_quality;
    }

    double importance = calculate_chunk_importance(chunk);

    if (importance > 0.8) {
        return QualityLevel::HIGHEST;
    } else if (importance > 0.6) {
        return QualityLevel::HIGH;
    } else if (importance > 0.3) {
        return QualityLevel::MEDIUM;
    } else {
        return QualityLevel::LOW;
    }
}

// Check if chunk is in current view
bool ProgressiveLoadingSystem::is_chunk_in_view(const std::shared_ptr<MeshChunk>& chunk) const {
    // Simplified view frustum test
    // In a real implementation, this would perform proper frustum culling
    geometry::Point3D center = chunk->bounds.center();
    double distance = std::sqrt(center.x * center.x + center.y * center.y + center.z * center.z);
    return distance < 500.0;  // Simple distance-based visibility
}

// Calculate view distance to chunk
double ProgressiveLoadingSystem::calculate_view_distance(const std::shared_ptr<MeshChunk>& chunk) const {
    geometry::Point3D center = chunk->bounds.center();
    return std::sqrt(center.x * center.x + center.y * center.y + center.z * center.z);
}

// Upload chunk to GPU
void ProgressiveLoadingSystem::upload_chunk_to_gpu(std::shared_ptr<MeshChunk> chunk) {
    if (!gpu_accelerator_ || chunk->gpu_uploaded) {
        return;
    }

    try {
        // Get triangle data to upload
        const std::vector<geometry::Triangle>* triangles = nullptr;
        if (!chunk->full_triangles.empty()) {
            triangles = &chunk->full_triangles;
        } else if (!chunk->high_res_triangles.empty()) {
            triangles = &chunk->high_res_triangles;
        } else if (!chunk->medium_res_triangles.empty()) {
            triangles = &chunk->medium_res_triangles;
        } else if (!chunk->low_res_triangles.empty()) {
            triangles = &chunk->low_res_triangles;
        }

        if (!triangles || triangles->empty()) {
            return;
        }

        // Upload to GPU (simplified interface)
        size_t buffer_size = triangles->size() * sizeof(geometry::Triangle);
        chunk->gpu_memory_ptr = gpu_accelerator_->allocate_gpu_memory(buffer_size);

        if (chunk->gpu_memory_ptr) {
            // Copy data to GPU
            gpu_accelerator_->copy_to_gpu(chunk->gpu_memory_ptr, triangles->data(), buffer_size);
            chunk->gpu_memory_size = buffer_size;
            chunk->gpu_uploaded = true;

            LOG_DEBUG("Uploaded chunk {} to GPU ({} triangles)",
                     chunk->chunk_id, triangles->size());
        }

    } catch (const std::exception& e) {
        LOG_ERROR("Failed to upload chunk {} to GPU: {}", chunk->chunk_id, e.what());
    }
}

// Evict chunk from GPU
void ProgressiveLoadingSystem::evict_chunk_from_gpu(std::shared_ptr<MeshChunk> chunk) {
    if (!gpu_accelerator_ || !chunk->gpu_uploaded) {
        return;
    }

    try {
        gpu_accelerator_->free_gpu_memory(chunk->gpu_memory_ptr);
        chunk->gpu_memory_ptr = nullptr;
        chunk->gpu_memory_size = 0;
        chunk->gpu_uploaded = false;

        LOG_DEBUG("Evicted chunk {} from GPU", chunk->chunk_id);

    } catch (const std::exception& e) {
        LOG_ERROR("Failed to evict chunk {} from GPU: {}", chunk->chunk_id, e.what());
    }
}

// Estimate chunk memory usage
size_t ProgressiveLoadingSystem::estimate_chunk_memory_usage(const std::shared_ptr<MeshChunk>& chunk) const {
    size_t memory = 0;

    // Triangle data at different quality levels
    memory += chunk->low_res_triangles.size() * sizeof(geometry::Triangle);
    memory += chunk->medium_res_triangles.size() * sizeof(geometry::Triangle);
    memory += chunk->high_res_triangles.size() * sizeof(geometry::Triangle);
    memory += chunk->full_triangles.size() * sizeof(geometry::Triangle);

    // GPU memory
    if (chunk->gpu_uploaded) {
        memory += chunk->gpu_memory_size;
    }

    return memory;
}

// Parse file metadata
bool ProgressiveLoadingSystem::parse_file_metadata() {
    std::string extension = current_file_.extension().string();
    std::transform(extension.begin(), extension.end(), extension.begin(), ::tolower);

    // Get file size
    file_stream_->seekg(0, std::ios::end);
    size_t file_size = file_stream_->tellg();
    file_stream_->seekg(0, std::ios::beg);

    // Parse based on file format
    if (extension == ".stl") {
        // Simple STL parsing
        char header[80];
        file_stream_->read(header, 80);

        uint32_t triangle_count;
        file_stream_->read(reinterpret_cast<char*>(&triangle_count), sizeof(triangle_count));

        total_triangles_ = triangle_count;
        total_bounds_ = geometry::BoundingBox{
            {-100, -100, -100},  // Default bounds
            {100, 100, 100}
        };

    } else {
        // Default values for unknown formats
        total_triangles_ = file_size / 50;  // Rough estimate
        total_bounds_ = geometry::BoundingBox{
            {-100, -100, -100},
            {100, 100, 100}
        };
    }

    LOG_INFO("Parsed file metadata: {} triangles", total_triangles_);
    return true;
}

// Start monitoring thread
void ProgressiveLoadingSystem::start_monitoring() {
    if (monitoring_enabled_) {
        return;
    }

    monitoring_enabled_ = true;
    monitoring_thread_ = std::thread(&ProgressiveLoadingSystem::monitoring_thread_function, this);
    LOG_INFO("Started progressive loading monitoring");
}

// Stop monitoring thread
void ProgressiveLoadingSystem::stop_monitoring() {
    if (!monitoring_enabled_) {
        return;
    }

    monitoring_enabled_ = false;
    if (monitoring_thread_.joinable()) {
        monitoring_thread_.join();
    }
    LOG_INFO("Stopped progressive loading monitoring");
}

// Monitoring thread function
void ProgressiveLoadingSystem::monitoring_thread_function() {
    while (monitoring_enabled_) {
        try {
            update_statistics();
            std::this_thread::sleep_for(std::chrono::seconds(1));
        } catch (const std::exception& e) {
            LOG_ERROR("Monitoring thread error: {}", e.what());
        }
    }
}

// Update statistics
void ProgressiveLoadingSystem::update_statistics() {
    std::lock_guard<std::mutex> lock(chunks_mutex_);

    // Update basic statistics
    size_t loaded_chunks = 0;
    size_t total_loaded_triangles = 0;
    double total_importance = 0.0;
    size_t gpu_chunks = 0;

    for (const auto& chunk : chunks_) {
        if (chunk->loaded) {
            loaded_chunks++;
            total_loaded_triangles += chunk->triangle_count;
            total_importance += chunk->importance_score;
        }

        if (chunk->gpu_uploaded) {
            gpu_chunks++;
        }
    }

    stats_.chunks_loaded = loaded_chunks;
    stats_.triangles_loaded = total_loaded_triangles;
    stats_.average_quality_level = loaded_chunks > 0 ?
        total_importance / loaded_chunks : 0.0;

    // Calculate memory usage
    size_t total_memory = 0;
    for (const auto& chunk : chunks_) {
        total_memory += estimate_chunk_memory_usage(chunk);
    }
    stats_.peak_memory_usage_mb = std::max(stats_.peak_memory_usage_mb,
                                         static_cast<double>(total_memory) / (1024.0 * 1024.0));
}

// ProgressiveLoadingManager implementation
ProgressiveLoadingManager& ProgressiveLoadingManager::get_instance() {
    static ProgressiveLoadingManager instance;
    return instance;
}

ProgressiveLoadingManager::ProgressiveLoadingManager()
    : loader_(nullptr), initialized_(false) {
}

ProgressiveLoadingManager::~ProgressiveLoadingManager() {
    loader_.reset();
}

bool ProgressiveLoadingManager::initialize(const ProgressiveLoadingConfig& config) {
    std::lock_guard<std::mutex> lock(init_mutex_);

    if (initialized_) {
        return true;
    }

    try {
        loader_ = std::make_unique<ProgressiveLoadingSystem>(config);
        initialized_ = loader_->initialize();

        if (initialized_) {
            LOG_INFO("ProgressiveLoadingManager initialized successfully");
        }

        return initialized_;

    } catch (const std::exception& e) {
        LOG_ERROR("Failed to initialize ProgressiveLoadingManager: {}", e.what());
        return false;
    }
}

bool ProgressiveLoadingManager::initialize_with_acceleration(const ProgressiveLoadingConfig& config,
                                                            LargeMeshMemoryPool& memory_pool,
                                                            gpu::GPUAccelerationManager& gpu_accelerator) {
    std::lock_guard<std::mutex> lock(init_mutex_);

    if (initialized_) {
        return true;
    }

    try {
        loader_ = std::make_unique<ProgressiveLoadingSystem>(config);
        initialized_ = loader_->initialize(&memory_pool, &gpu_accelerator);

        if (initialized_) {
            LOG_INFO("ProgressiveLoadingManager initialized with acceleration");
        }

        return initialized_;

    } catch (const std::exception& e) {
        LOG_ERROR("Failed to initialize ProgressiveLoadingManager with acceleration: {}", e.what());
        return false;
    }
}

} // namespace performance
} // namespace turbo_snail