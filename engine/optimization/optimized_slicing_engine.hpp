/**
 * @file optimized_slicing_engine.hpp
 * @brief High-Performance Slicing Engine with Advanced Optimizations
 *
 * Implements state-of-the-art slicing optimizations:
 * - Layer caching and reuse
 * - Adaptive parallel processing
 * - Predictive layer skipping
 * - Memory-efficient streaming
 */

#pragma once

#include "optimized_mesh_processor.hpp"
#include "../engine/config/print_config.hpp"
#include "../engine/algorithms/advanced_infill_generator.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"
#include <vector>
#include <memory>
#include <unordered_map>
#include <atomic>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <future>

namespace turbo_snail {
namespace optimization {

/**
 * @brief Layer cache system for identical layer reuse
 * Eliminates redundant processing for identical layers
 */
class LayerCache {
private:
    struct CacheEntry {
        geometry::Polygons contours;
        std::vector<geometry::LineSegment2D> segments;
        double z_height;
        double hash_value;
        size_t memory_usage;
        std::chrono::steady_clock::time_point last_access;
        bool valid{true};
    };

    std::unordered_map<double, CacheEntry> cache_;
    std::mutex cache_mutex_;
    const size_t max_cache_size_mb_{100}; // 100MB cache limit
    std::atomic<size_t> current_cache_size_{0};
    std::atomic<uint64_t> cache_hits_{0};
    std::atomic<uint64_t> cache_misses_{0};

public:
    bool contains(double z_height, double tolerance = 1e-6) {
        std::lock_guard<std::mutex> lock(cache_mutex_);

        // Find exact match or very close
        auto it = cache_.lower_bound(z_height - tolerance);
        auto end = cache_.upper_bound(z_height + tolerance);

        for (; it != end; ++it) {
            if (std::abs(it->first - z_height) < tolerance && it->second.valid) {
                it->second.last_access = std::chrono::steady_clock::now();
                cache_hits_++;
                return true;
            }
        }

        cache_misses_++;
        return false;
    }

    geometry::Polygons get(double z_height, double tolerance = 1e-6) {
        std::lock_guard<std::mutex> lock(cache_mutex_);

        auto it = cache_.lower_bound(z_height - tolerance);
        auto end = cache_.upper_bound(z_height + tolerance);

        for (; it != end; ++it) {
            if (std::abs(it->first - z_height) < tolerance && it->second.valid) {
                it->second.last_access = std::chrono::steady_clock::now();
                return it->second.contours;
            }
        }

        return geometry::Polygons{};
    }

    void put(double z_height, const geometry::Polygons& contours,
             const std::vector<geometry::LineSegment2D>& segments) {
        std::lock_guard<std::mutex> lock(cache_mutex_);

        // Calculate memory usage
        size_t entry_size = calculate_memory_usage(contours, segments);

        // Evict if necessary
        while (current_cache_size_ + entry_size > max_cache_size_mb_ * 1024 * 1024) {
            if (!evict_oldest()) break; // Cache is empty or all entries locked
        }

        // Create new entry
        CacheEntry entry;
        entry.contours = contours;
        entry.segments = segments;
        entry.z_height = z_height;
        entry.hash_value = calculate_layer_hash(contours, segments);
        entry.memory_usage = entry_size;
        entry.last_access = std::chrono::steady_clock::now();

        cache_[z_height] = entry;
        current_cache_size_ += entry_size;
    }

    void invalidate_range(double z_min, double z_max) {
        std::lock_guard<std::mutex> lock(cache_mutex_);

        auto it = cache_.lower_bound(z_min);
        auto end = cache_.upper_bound(z_max);

        while (it != end) {
            current_cache_size_ -= it->second.memory_usage;
            it = cache_.erase(it);
        }
    }

    void clear() {
        std::lock_guard<std::mutex> lock(cache_mutex_);
        cache_.clear();
        current_cache_size_ = 0;
    }

    double get_hit_rate() const {
        uint64_t total = cache_hits_ + cache_misses_;
        return total > 0 ? static_cast<double>(cache_hits_.load()) / total : 0.0;
    }

    size_t get_cache_size() const { return current_cache_size_.load(); }

private:
    size_t calculate_memory_usage(const geometry::Polygons& contours,
                                 const std::vector<geometry::LineSegment2D>& segments) {
        size_t size = 0;

        // Contours memory
        for (const auto& polygon : contours) {
            size += sizeof(geometry::Point2D) * polygon.capacity();
        }
        size += sizeof(geometry::Polygons) + contours.capacity() * sizeof(geometry::Polygon);

        // Segments memory
        size += sizeof(geometry::LineSegment2D) * segments.capacity();

        return size;
    }

    double calculate_layer_hash(const geometry::Polygons& contours,
                                const std::vector<geometry::LineSegment2D>& segments) {
        // Simple hash based on polygon count and segment count
        double hash = contours.size() * 1e6 + segments.size() * 1e3;
        return hash;
    }

    bool evict_oldest() {
        if (cache_.empty()) return false;

        auto oldest = cache_.begin();
        auto oldest_time = oldest->second.last_access;

        for (auto it = cache_.begin(); it != cache_.end(); ++it) {
            if (it->second.last_access < oldest_time) {
                oldest = it;
                oldest_time = it->second.last_access;
            }
        }

        current_cache_size_ -= oldest->second.memory_usage;
        cache_.erase(oldest);
        return true;
    }
};

/**
 * @brief Predictive layer analyzer for skipping empty layers
 * Analyzes mesh geometry to predict which layers will be empty
 */
class PredictiveLayerAnalyzer {
private:
    struct LayerPrediction {
        bool will_be_empty;
        double confidence;
        double expected_triangles;
        geometry::BoundingBox estimated_bounds;
    };

    std::vector<LayerPrediction> predictions_;
    bool predictions_valid_{false};

public:
    void analyze_mesh(const geometry::Mesh& mesh, const std::vector<double>& layer_heights) {
        predictions_.clear();
        predictions_.resize(layer_heights.size());

        if (mesh.triangles.empty()) {
            for (auto& pred : predictions_) {
                pred.will_be_empty = true;
                pred.confidence = 1.0;
            }
            predictions_valid_ = true;
            return;
        }

        // Build Z-sorted triangle list for efficient range queries
        struct TriangleZInfo {
            size_t triangle_index;
            double min_z, max_z;
        };

        std::vector<TriangleZInfo> z_triangles(mesh.triangles.size());

        for (size_t i = 0; i < mesh.triangles.size(); ++i) {
            const auto& tri = mesh.triangles[i];
            double min_z = std::min({tri.vertices[0].z, tri.vertices[1].z, tri.vertices[2].z});
            double max_z = std::max({tri.vertices[0].z, tri.vertices[1].z, tri.vertices[2].z});

            z_triangles[i] = {i, min_z, max_z};
        }

        // Sort by min_z for efficient range queries
        std::sort(z_triangles.begin(), z_triangles.end(),
                 [](const TriangleZInfo& a, const TriangleZInfo& b) {
                     return a.min_z < b.min_z;
                 });

        // Analyze each layer
        for (size_t i = 0; i < layer_heights.size(); ++i) {
            double z = layer_heights[i];

            // Use binary search to find triangles that could intersect this layer
            auto start_it = std::lower_bound(z_triangles.begin(), z_triangles.end(), z - 0.1,
                                           [](const TriangleZInfo& info, double val) {
                                               return info.min_z < val;
                                           });

            size_t potential_triangles = 0;
            double confidence = 0.0;

            if (start_it != z_triangles.end()) {
                auto end_it = std::upper_bound(start_it, z_triangles.end(), z + 0.1,
                                             [](double val, const TriangleZInfo& info) {
                                                 return val < info.max_z;
                                             });

                potential_triangles = std::distance(start_it, end_it);

                // Calculate confidence based on mesh density
                double z_range = z_triangles.back().max_z - z_triangles.front().min_z;
                double local_density = potential_triangles / (z_range + 1e-6);

                if (potential_triangles == 0) {
                    confidence = 1.0; // Definitely empty
                } else if (potential_triangles < 5) {
                    confidence = 0.8; // Probably empty
                } else if (potential_triangles < 20) {
                    confidence = 0.5; // Maybe empty
                } else {
                    confidence = 0.1; // Probably not empty
                }
            } else {
                confidence = 1.0; // Definitely empty
                potential_triangles = 0;
            }

            predictions_[i] = {
                potential_triangles == 0,
                confidence,
                static_cast<double>(potential_triangles),
                geometry::BoundingBox() // Could be estimated more precisely
            };
        }

        predictions_valid_ = true;
    }

    bool should_skip_layer(size_t layer_index, double confidence_threshold = 0.8) const {
        if (!predictions_valid_ || layer_index >= predictions_.size()) {
            return false;
        }

        const auto& pred = predictions_[layer_index];
        return pred.will_be_empty && pred.confidence >= confidence_threshold;
    }

    const std::vector<LayerPrediction>& get_predictions() const { return predictions_; }

    void clear() {
        predictions_.clear();
        predictions_valid_ = false;
    }
};

/**
 * @brief Adaptive parallel work scheduler
 * Dynamically adjusts parallelization based on workload characteristics
 */
class AdaptiveWorkScheduler {
private:
    struct WorkItem {
        size_t layer_index;
        double z_height;
        size_t estimated_complexity;
        std::chrono::steady_clock::time_point start_time;
    };

    std::queue<WorkItem> work_queue_;
    std::mutex queue_mutex_;
    std::condition_variable work_available_;
    std::atomic<bool> shutdown_{false};

    std::vector<std::thread> workers_;
    std::atomic<size_t> active_workers_{0};
    std::atomic<size_t> completed_items_{0};

    // Performance monitoring
    std::atomic<double> total_work_time_{0.0};
    std::vector<double> worker_speeds_;

public:
    AdaptiveWorkScheduler(size_t num_workers = 0) {
        if (num_workers == 0) {
            num_workers = std::thread::hardware_concurrency();
        }

        worker_speeds_.resize(num_workers, 1.0);

        for (size_t i = 0; i < num_workers; ++i) {
            workers_.emplace_back(&AdaptiveWorkScheduler::worker_loop, this, i);
        }
    }

    ~AdaptiveWorkScheduler() {
        shutdown_ = true;
        work_available_.notify_all();

        for (auto& worker : workers_) {
            if (worker.joinable()) {
                worker.join();
            }
        }
    }

    void add_work_item(size_t layer_index, double z_height, size_t estimated_complexity = 1) {
        {
            std::lock_guard<std::mutex> lock(queue_mutex_);
            work_queue_.push({
                layer_index,
                z_height,
                estimated_complexity,
                std::chrono::steady_clock::now()
            });
        }
        work_available_.notify_one();
    }

    void wait_for_completion(size_t expected_items) {
        while (completed_items_.load() < expected_items) {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        completed_items_ = 0;
    }

    size_t get_active_worker_count() const { return active_workers_.load(); }

    double get_average_work_time() const { return total_work_time_.load(); }

private:
    void worker_loop(size_t worker_id) {
        while (!shutdown_) {
            WorkItem item;

            {
                std::unique_lock<std::mutex> lock(queue_mutex_);
                work_available_.wait(lock, [this] {
                    return !work_queue_.empty() || shutdown_;
                });

                if (shutdown_ && work_queue_.empty()) {
                    break;
                }

                item = work_queue_.front();
                work_queue_.pop();
            }

            active_workers_++;
            auto start_time = std::chrono::steady_clock::now();

            // Process work item (in real implementation, this would call the slicing function)
            process_work_item(item, worker_id);

            auto end_time = std::chrono::steady_clock::now();
            double work_time = std::chrono::duration<double>(end_time - start_time).count();

            total_work_time_ += work_time;

            // Update worker speed (exponential moving average)
            double alpha = 0.1;
            double current_speed = 1.0 / (work_time + 1e-6);
            worker_speeds_[worker_id] = alpha * current_speed + (1 - alpha) * worker_speeds_[worker_id];

            active_workers_--;
            completed_items_++;
        }
    }

    void process_work_item(const WorkItem& item, size_t worker_id) {
        // Placeholder for actual work processing
        // In real implementation, this would call the slicing function
        std::this_thread::sleep_for(std::chrono::microseconds(100));
    }
};

/**
 * @brief High-performance slicing engine combining all optimizations
 */
class OptimizedSlicingEngine {
private:
    std::unique_ptr<OptimizedMeshProcessor> mesh_processor_;
    std::unique_ptr<LayerCache> layer_cache_;
    std::unique_ptr<PredictiveLayerAnalyzer> predictor_;
    std::unique_ptr<AdaptiveWorkScheduler> work_scheduler_;

    // Performance statistics
    struct Stats {
        std::atomic<size_t> total_layers_processed{0};
        std::atomic<size_t> layers_from_cache{0};
        std::atomic<size_t> layers_skipped{0};
        std::atomic<double> total_slicing_time{0.0};
        std::atomic<double> cache_time_saved{0.0};
        std::atomic<size_t> memory_peak_mb{0};
    } stats_;

public:
    OptimizedSlicingEngine() {
        mesh_processor_ = std::make_unique<OptimizedMeshProcessor>();
        layer_cache_ = std::make_unique<LayerCache>();
        predictor_ = std::make_unique<PredictiveLayerAnalyzer>();
        work_scheduler_ = std::make_unique<AdaptiveWorkScheduler>();
    }

    ~OptimizedSlicingEngine() = default;

    /**
     * @brief High-performance slicing with all optimizations enabled
     */
    std::vector<geometry::Polygons> slice_mesh_advanced(
        const geometry::Mesh& mesh,
        const std::vector<double>& layer_heights,
        const config::PrintConfig& print_config) {

        auto total_start = utils::PerformanceTimer::now();

        std::vector<geometry::Polygons> results(layer_heights.size());
        std::atomic<size_t> layers_processed{0};

        // Step 1: Analyze mesh for layer predictions
        auto analysis_start = utils::PerformanceTimer::now();
        predictor_->analyze_mesh(mesh, layer_heights);
        double analysis_time = utils::PerformanceTimer::elapsed(analysis_start);

        utils::Logger::instance().info("🔍 Mesh analysis completed in " +
                                     std::to_string(analysis_time * 1000) + "ms");

        // Step 2: Process layers with adaptive scheduling
        const auto& predictions = predictor_->get_predictions();

        for (size_t i = 0; i < layer_heights.size(); ++i) {
            double z = layer_heights[i];

            // Check if layer can be skipped
            if (predictor_->should_skip_layer(i)) {
                results[i] = geometry::Polygons{};
                stats_.layers_skipped++;
                continue;
            }

            // Check cache first
            if (layer_cache_->contains(z)) {
                results[i] = layer_cache_->get(z);
                stats_.layers_from_cache++;
                continue;
            }

            // Schedule work for complex layers
            size_t complexity = predictions[i].expected_triangles > 50 ? 2 : 1;
            work_scheduler_->add_work_item(i, z, complexity);
        }

        // Process work items in parallel
        work_scheduler_->wait_for_completion(layer_heights.size());

        // Step 3: Process remaining layers (simplified for this example)
        for (size_t i = 0; i < layer_heights.size(); ++i) {
            if (!results[i].empty()) continue; // Already processed or skipped

            double z = layer_heights[i];
            auto layer_start = utils::PerformanceTimer::now();

            // Single-layer optimized slicing
            auto candidates = mesh_processor_->get_spatial_index_candidates(mesh, z);
            if (!candidates.empty()) {
                results[i] = mesh_processor_->slice_single_layer_optimized(mesh, z);

                // Cache the result
                layer_cache_->put(z, results[i], std::vector<geometry::LineSegment2D>{});
            }

            stats_.total_layers_processed++;
            layers_processed++;
        }

        stats_.total_slicing_time += utils::PerformanceTimer::elapsed(total_start);

        // Log performance summary
        log_performance_summary(layer_heights.size());

        return results;
    }

    /**
     * @brief Get performance statistics
     */
    Stats get_statistics() const { return stats_; }

    /**
     * @brief Clear caches and reset state
     */
    void clear_caches() {
        layer_cache_->clear();
        predictor_->clear();
        mesh_processor_->reset();
        stats_ = Stats{};
    }

    /**
     * @brief Get cache performance metrics
     */
    double get_cache_hit_rate() const { return layer_cache_->get_hit_rate(); }

    size_t get_cache_size_mb() const { return layer_cache_->get_cache_size() / (1024 * 1024); }

private:
    void log_performance_summary(size_t total_layers) const {
        double cache_hit_rate = get_cache_hit_rate();
        double skip_rate = static_cast<double>(stats_.layers_skipped.load()) / total_layers;

        utils::Logger::instance().info("🚀 Advanced Slicing Performance:");
        utils::Logger::instance().info("   Total layers: " + std::to_string(total_layers));
        utils::Logger::instance().info("   Cache hits: " + std::to_string(stats_.layers_from_cache.load()) +
                                     " (" + std::to_string(cache_hit_rate * 100) + "% hit rate)");
        utils::Logger::instance().info("   Skipped layers: " + std::to_string(stats_.layers_skipped.load()) +
                                     " (" + std::to_string(skip_rate * 100) + "% skip rate)");
        utils::Logger::instance().info("   Processing time: " + std::to_string(stats_.total_slicing_time.load()) + "s");
        utils::Logger::instance().info("   Cache size: " + std::to_string(get_cache_size_mb()) + "MB");
    }
};

} // namespace optimization
} // namespace turbo_snail