/**
 * @file responsive_ui_manager.hpp
 * @brief High-Performance UI Responsiveness Optimization
 *
 * Implements critical UI optimizations:
 * - Background task processing
 * - Progressive rendering
 * - Frame rate limiting
 * - Memory-efficient caching
 */

#pragma once

#include <imgui.h>
#include <d3d11.h>
#include <functional>
#include <future>
#include <queue>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <chrono>
#include <unordered_map>
#include <memory>

namespace turbo_snail {
namespace ui {

/**
 * @brief Background task processor for non-blocking UI operations
 */
class BackgroundTaskProcessor {
private:
    struct Task {
        std::function<void()> function;
        std::string name;
        std::chrono::steady_clock::time_point submit_time;
        std::promise<void> promise;
        std::atomic<bool> completed{false};
        std::atomic<bool> cancelled{false};
    };

    std::queue<std::shared_ptr<Task>> task_queue_;
    std::mutex queue_mutex_;
    std::condition_variable work_available_;
    std::atomic<bool> shutdown_{false};

    std::vector<std::thread> worker_threads_;
    std::atomic<size_t> active_tasks_{0};
    std::atomic<size_t> completed_tasks_{0};

    // Performance tracking
    std::atomic<double> total_task_time_{0.0};
    std::unordered_map<std::string, double> task_type_times_;

public:
    BackgroundTaskProcessor(size_t num_workers = 0) {
        if (num_workers == 0) {
            num_workers = std::max(2u, std::thread::hardware_concurrency() - 1);
        }

        for (size_t i = 0; i < num_workers; ++i) {
            worker_threads_.emplace_back(&BackgroundTaskProcessor::worker_loop, this);
        }
    }

    ~BackgroundTaskProcessor() {
        shutdown_ = true;
        work_available_.notify_all();

        for (auto& worker : worker_threads_) {
            if (worker.joinable()) {
                worker.join();
            }
        }
    }

    std::future<void> submit_task(std::function<void()> task, const std::string& name = "unnamed") {
        auto task_ptr = std::make_shared<Task>();
        task_ptr->function = std::move(task);
        task_ptr->name = name;
        task_ptr->submit_time = std::chrono::steady_clock::now();

        {
            std::lock_guard<std::mutex> lock(queue_mutex_);
            task_queue_.push(task_ptr);
        }

        work_available_.notify_one();
        return task_ptr->promise.get_future();
    }

    void update() {
        // Process completed tasks and update statistics
        // This could be called from the main UI thread
    }

    size_t get_active_task_count() const { return active_tasks_.load(); }

    size_t get_completed_task_count() const { return completed_tasks_.load(); }

    double get_average_task_time() const { return total_task_time_.load(); }

private:
    void worker_loop() {
        while (!shutdown_) {
            std::shared_ptr<Task> task;

            {
                std::unique_lock<std::mutex> lock(queue_mutex_);
                work_available_.wait(lock, [this] {
                    return !task_queue_.empty() || shutdown_;
                });

                if (shutdown_ && task_queue_.empty()) {
                    break;
                }

                task = task_queue_.front();
                task_queue_.pop();
            }

            if (!task->cancelled) {
                active_tasks_++;
                auto start_time = std::chrono::steady_clock::now();

                try {
                    task->function();
                    task->promise.set_value();
                } catch (...) {
                    task->promise.set_exception(std::current_exception());
                }

                auto end_time = std::chrono::steady_clock::now();
                double task_time = std::chrono::duration<double>(end_time - start_time).count();

                total_task_time_ += task_time;
                task_type_times_[task->name] += task_time;

                active_tasks_--;
                completed_tasks_++;
            }

            task->completed = true;
        }
    }
};

/**
 * @brief Progressive mesh renderer for large models
 * Renders models at different LOD levels based on available time
 */
class ProgressiveMeshRenderer {
private:
    struct MeshLevel {
        std::vector<DirectX::XMFLOAT3> vertices;
        std::vector<uint32_t> indices;
        ID3D11Buffer* vertex_buffer{nullptr};
        ID3D11Buffer* index_buffer{nullptr};
        size_t triangle_count{0};
        float quality{1.0f}; // 0.0 to 1.0
    };

    struct RenderCache {
        std::vector<MeshLevel> lod_levels;
        geometry::BoundingBox bounds;
        bool dirty{true};
        std::chrono::steady_clock::time_point last_update;
    };

    std::unordered_map<std::string, RenderCache> mesh_cache_;
    ID3D11Device* device_{nullptr};
    ID3D11DeviceContext* context_{nullptr};

    // Progressive rendering state
    float target_quality_{1.0f};
    float current_quality_{0.0f};
    bool progressive_enabled_{true};
    std::chrono::steady_clock::time_point last_quality_update;

public:
    ProgressiveMeshRenderer(ID3D11Device* device, ID3D11DeviceContext* context)
        : device_(device), context_(context) {
        last_quality_update = std::chrono::steady_clock::now();
    }

    ~ProgressiveMeshRenderer() {
        clear_cache();
    }

    void add_mesh(const std::string& id, const geometry::Mesh& mesh) {
        auto& cache = mesh_cache_[id];
        cache.bounds = mesh.get_bounding_box();
        cache.dirty = true;

        // Generate LOD levels in background
        auto background_task = [this, id, mesh]() {
            generate_lod_levels(id, mesh);
        };

        // Submit to background processor
        // BackgroundTaskProcessor::instance().submit_task(background_task, "generate_lod");
    }

    void render_mesh(const std::string& id, const DirectX::XMFLOAT4X4& transform,
                     const DirectX::XMFLOAT4& color, float available_time_ms) {
        auto it = mesh_cache_.find(id);
        if (it == mesh_cache_.end()) return;

        auto& cache = it->second;

        // Update progressive quality based on available time
        if (progressive_enabled_) {
            update_progressive_quality(available_time_ms);
        }

        // Select appropriate LOD level
        MeshLevel* selected_level = select_lod_level(cache, current_quality_);
        if (!selected_level || !selected_level->vertex_buffer) {
            return;
        }

        // Set up rendering pipeline
        context_->IASetVertexBuffers(0, 1, &selected_level->vertex_buffer, &stride, &offset);
        context_->IASetIndexBuffer(selected_level->index_buffer, DXGI_FORMAT_R32_UINT, 0);
        context_->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

        // Set constants (transform, color, etc.)
        // ... shader setup ...

        // Draw
        context_->DrawIndexed(static_cast<UINT>(selected_level->indices.size()), 0, 0);
    }

    void set_target_quality(float quality) {
        target_quality_ = std::clamp(quality, 0.1f, 1.0f);
    }

    void enable_progressive(bool enabled) {
        progressive_enabled_ = enabled;
    }

    float get_current_quality() const { return current_quality_; }

    void clear_cache() {
        for (auto& pair : mesh_cache_) {
            auto& cache = pair.second;
            for (auto& level : cache.lod_levels) {
                if (level.vertex_buffer) level.vertex_buffer->Release();
                if (level.index_buffer) level.index_buffer->Release();
            }
        }
        mesh_cache_.clear();
    }

private:
    UINT stride{sizeof(DirectX::XMFLOAT3)};
    UINT offset{0};

    void generate_lod_levels(const std::string& id, const geometry::Mesh& mesh) {
        auto it = mesh_cache_.find(id);
        if (it == mesh_cache_.end()) return;

        auto& cache = it->second;
        cache.lod_levels.clear();

        // Generate different LOD levels
        std::vector<float> quality_levels = {1.0f, 0.5f, 0.25f, 0.1f};

        for (float quality : quality_levels) {
            MeshLevel level;
            level.quality = quality;

            // Simplify mesh based on quality
            if (quality >= 1.0f) {
                // Original mesh
                level.triangle_count = mesh.triangles.size();
                generate_buffers_from_mesh(mesh, level);
            } else {
                // Simplified mesh (placeholder implementation)
                size_t target_triangles = static_cast<size_t>(mesh.triangles.size() * quality);
                simplify_mesh(mesh, level, target_triangles);
            }

            cache.lod_levels.push_back(std::move(level));
        }

        cache.dirty = false;
        cache.last_update = std::chrono::steady_clock::now();
    }

    void simplify_mesh(const geometry::Mesh& source, MeshLevel& target, size_t target_triangles) {
        // Placeholder mesh simplification
        // In a real implementation, this would use proper mesh simplification algorithms

        size_t step = std::max(size_t(1), source.triangles.size() / target_triangles);

        target.vertices.reserve(target_triangles * 3);
        target.indices.reserve(target_triangles * 3);

        for (size_t i = 0; i < source.triangles.size(); i += step) {
            const auto& tri = source.triangles[i];

            uint32_t base_idx = static_cast<uint32_t>(target.vertices.size());

            target.vertices.emplace_back(tri.vertices[0].x, tri.vertices[0].y, tri.vertices[0].z);
            target.vertices.emplace_back(tri.vertices[1].x, tri.vertices[1].y, tri.vertices[1].z);
            target.vertices.emplace_back(tri.vertices[2].x, tri.vertices[2].y, tri.vertices[2].z);

            target.indices.push_back(base_idx);
            target.indices.push_back(base_idx + 1);
            target.indices.push_back(base_idx + 2);
        }

        target.triangle_count = target.indices.size() / 3;
        create_d3d_buffers(target);
    }

    void generate_buffers_from_mesh(const geometry::Mesh& mesh, MeshLevel& level) {
        level.vertices.reserve(mesh.triangles.size() * 3);
        level.indices.reserve(mesh.triangles.size() * 3);

        for (size_t i = 0; i < mesh.triangles.size(); ++i) {
            const auto& tri = mesh.triangles[i];

            uint32_t base_idx = static_cast<uint32_t>(level.vertices.size());

            level.vertices.emplace_back(tri.vertices[0].x, tri.vertices[0].y, tri.vertices[0].z);
            level.vertices.emplace_back(tri.vertices[1].x, tri.vertices[1].y, tri.vertices[1].z);
            level.vertices.emplace_back(tri.vertices[2].x, tri.vertices[2].y, tri.vertices[2].z);

            level.indices.push_back(base_idx);
            level.indices.push_back(base_idx + 1);
            level.indices.push_back(base_idx + 2);
        }

        level.triangle_count = mesh.triangles.size();
        create_d3d_buffers(level);
    }

    void create_d3d_buffers(MeshLevel& level) {
        if (!device_) return;

        // Vertex buffer
        D3D11_BUFFER_DESC vb_desc = {};
        vb_desc.Usage = D3D11_USAGE_DEFAULT;
        vb_desc.ByteWidth = static_cast<UINT>(level.vertices.size() * sizeof(DirectX::XMFLOAT3));
        vb_desc.BindFlags = D3D11_BIND_VERTEX_BUFFER;

        D3D11_SUBRESOURCE_DATA vb_data = {};
        vb_data.pSysMem = level.vertices.data();

        HRESULT hr = device_->CreateBuffer(&vb_desc, &vb_data, &level.vertex_buffer);
        if (FAILED(hr)) return;

        // Index buffer
        D3D11_BUFFER_DESC ib_desc = {};
        ib_desc.Usage = D3D11_USAGE_DEFAULT;
        ib_desc.ByteWidth = static_cast<UINT>(level.indices.size() * sizeof(uint32_t));
        ib_desc.BindFlags = D3D11_BIND_INDEX_BUFFER;

        D3D11_SUBRESOURCE_DATA ib_data = {};
        ib_data.pSysMem = level.indices.data();

        hr = device_->CreateBuffer(&ib_desc, &ib_data, &level.index_buffer);
        if (FAILED(hr)) {
            level.vertex_buffer->Release();
            level.vertex_buffer = nullptr;
            return;
        }
    }

    MeshLevel* select_lod_level(RenderCache& cache, float target_quality) {
        if (cache.lod_levels.empty()) return nullptr;

        // Select LOD level based on target quality
        for (auto& level : cache.lod_levels) {
            if (level.quality <= target_quality) {
                return &level;
            }
        }

        return &cache.lod_levels.back(); // Lowest quality
    }

    void update_progressive_quality(float available_time_ms) {
        auto now = std::chrono::steady_clock::now();
        auto time_since_update = std::chrono::duration<double>(now - last_quality_update).count();

        if (time_since_update > 0.1) { // Update every 100ms
            // Adjust quality based on available time
            if (available_time_ms > 8.0f) {
                // Plenty of time, increase quality
                current_quality_ = std::min(current_quality_ + 0.1f, target_quality_);
            } else if (available_time_ms < 4.0f) {
                // Running behind, decrease quality
                current_quality_ = std::max(current_quality_ - 0.1f, 0.1f);
            }

            last_quality_update = now;
        }
    }
};

/**
 * @brief Frame rate limiter for consistent UI responsiveness
 */
class FrameRateLimiter {
private:
    std::chrono::steady_clock::time_point last_frame_time_;
    double target_frame_time_ms_{16.67}; // 60 FPS by default
    std::atomic<bool> enabled_{true};

    // Performance tracking
    std::vector<double> frame_times_;
    size_t max_frame_history_{60};
    double average_frame_time_ms_{0.0};

public:
    FrameRateLimiter(double target_fps = 60.0) {
        set_target_fps(target_fps);
        last_frame_time_ = std::chrono::steady_clock::now();
    }

    void start_frame() {
        if (!enabled_) return;

        auto now = std::chrono::steady_clock::now();
        auto elapsed = std::chrono::duration<double>(now - last_frame_time_).count();

        // Sleep if we're ahead of schedule
        if (elapsed * 1000.0 < target_frame_time_ms_) {
            double sleep_time_ms = target_frame_time_ms_ - elapsed * 1000.0;
            if (sleep_time_ms > 1.0) {
                std::this_thread::sleep_for(std::chrono::microseconds(
                    static_cast<int>(sleep_time_ms * 1000)
                ));
            }
        }

        last_frame_time_ = std::chrono::steady_clock::now();
    }

    void end_frame() {
        auto now = std::chrono::steady_clock::now();
        double frame_time_ms = std::chrono::duration<double>(now - last_frame_time_).count() * 1000.0;

        // Update frame time history
        frame_times_.push_back(frame_time_ms);
        if (frame_times_.size() > max_frame_history_) {
            frame_times_.erase(frame_times_.begin());
        }

        // Calculate average
        if (!frame_times_.empty()) {
            average_frame_time_ms_ = std::accumulate(frame_times_.begin(), frame_times_.end(), 0.0) / frame_times_.size();
        }
    }

    void set_target_fps(double fps) {
        target_frame_time_ms_ = 1000.0 / fps;
    }

    void set_enabled(bool enabled) {
        enabled_ = enabled;
    }

    double get_current_fps() const {
        return average_frame_time_ms_ > 0.0 ? 1000.0 / average_frame_time_ms_ : 0.0;
    }

    double get_average_frame_time_ms() const { return average_frame_time_ms_; }
};

/**
 * @brief Responsive UI manager combining all optimizations
 */
class ResponsiveUIManager {
private:
    std::unique_ptr<BackgroundTaskProcessor> task_processor_;
    std::unique_ptr<ProgressiveMeshRenderer> mesh_renderer_;
    std::unique_ptr<FrameRateLimiter> frame_limiter_;

    // UI state
    bool vsync_enabled_{true};
    bool progressive_rendering_enabled_{true};
    bool background_processing_enabled_{true};

    // Performance metrics
    struct Metrics {
        std::atomic<double> average_fps{0.0};
        std::atomic<size_t> background_tasks_completed{0};
        std::atomic<double> mesh_quality{1.0};
        std::atomic<size_t> frame_count{0};
    } metrics_;

public:
    ResponsiveUIManager(ID3D11Device* device, ID3D11DeviceContext* context)
        : mesh_renderer_(std::make_unique<ProgressiveMeshRenderer>(device, context)),
          frame_limiter_(std::make_unique<FrameRateLimiter>(60.0)) {

        task_processor_ = std::make_unique<BackgroundTaskProcessor>();
    }

    ~ResponsiveUIManager() = default;

    void begin_frame() {
        frame_limiter_->start_frame();
    }

    void end_frame() {
        frame_limiter_->end_frame();
        metrics_.frame_count++;

        // Update metrics periodically
        if (metrics_.frame_count.load() % 60 == 0) {
            update_metrics();
        }
    }

    std::future<void> submit_background_task(std::function<void()> task, const std::string& name = "task") {
        if (!background_processing_enabled_) {
            // Execute immediately if background processing is disabled
            task();
            std::promise<void> promise;
            promise.set_value();
            return promise.get_future();
        }

        return task_processor_->submit_task(std::move(task), name);
    }

    void add_mesh_for_rendering(const std::string& id, const geometry::Mesh& mesh) {
        mesh_renderer_->add_mesh(id, mesh);
    }

    void render_mesh(const std::string& id, const DirectX::XMFLOAT4X4& transform,
                     const DirectX::XMFLOAT4& color, float available_time_ms = 16.0f) {
        if (progressive_rendering_enabled_) {
            mesh_renderer_->render_mesh(id, transform, color, available_time_ms);
        }
    }

    void set_target_fps(double fps) {
        frame_limiter_->set_target_fps(fps);
    }

    void set_vsync_enabled(bool enabled) {
        vsync_enabled_ = enabled;
    }

    void set_progressive_rendering_enabled(bool enabled) {
        progressive_rendering_enabled_ = enabled;
        mesh_renderer_->enable_progressive(enabled);
    }

    void set_background_processing_enabled(bool enabled) {
        background_processing_enabled_ = enabled;
    }

    void set_mesh_quality_target(float quality) {
        mesh_renderer_->set_target_quality(quality);
    }

    // Performance monitoring
    double get_current_fps() const {
        return frame_limiter_->get_current_fps();
    }

    double get_average_frame_time_ms() const {
        return frame_limiter_->get_average_frame_time_ms();
    }

    size_t get_active_background_tasks() const {
        return task_processor_->get_active_task_count();
    }

    float get_current_mesh_quality() const {
        return mesh_renderer_->get_current_quality();
    }

    Metrics get_metrics() const { return metrics_; }

    void render_performance_overlay(bool show_overlay = true) {
        if (!show_overlay) return;

        ImGui::SetNextWindowPos(ImVec2(10, 10));
        ImGui::SetNextWindowSize(ImVec2(300, 150));

        if (ImGui::Begin("Performance", nullptr,
                        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBackground)) {

            ImGui::Text("FPS: %.1f", get_current_fps());
            ImGui::Text("Frame Time: %.2f ms", get_average_frame_time_ms());
            ImGui::Text("Background Tasks: %zu", get_active_background_tasks());
            ImGui::Text("Mesh Quality: %.2f", get_current_mesh_quality());
            ImGui::Text("VSync: %s", vsync_enabled_ ? "On" : "Off");
            ImGui::Text("Progressive: %s", progressive_rendering_enabled_ ? "On" : "Off");

            // Performance controls
            if (ImGui::Button("Reset Metrics")) {
                reset_metrics();
            }
        }

        ImGui::End();
    }

private:
    void update_metrics() {
        metrics_.average_fps = get_current_fps();
        metrics_.background_tasks_completed = task_processor_->get_completed_task_count();
        metrics_.mesh_quality = get_current_mesh_quality();
    }

    void reset_metrics() {
        metrics_ = Metrics{};
    }
};

} // namespace ui
} // namespace turbo_snail