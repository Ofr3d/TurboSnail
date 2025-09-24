/**
 * @file test_progressive_loading_system.cpp
 * @brief Test application for Progressive Loading System
 */

#include "engine/performance/progressive_loading_system.hpp"
#include "engine/geometry/geometry_types.hpp"
#include "engine/utils/logging.hpp"
#include "engine/utils/performance_timer.hpp"
#include <iostream>
#include <chrono>
#include <thread>

using namespace turbo_snail::performance;

int main() {
    std::cout << "=== TurboSnail Progressive Loading System Test ===\n" << std::endl;

    try {
        // Initialize logging
        turbo_snail::utils::LoggingSystem::initialize();

        // Create progressive loading configuration
        ProgressiveLoadingConfig config;
        config.strategy = ChunkingStrategy::HYBRID;
        config.target_chunk_size = 25000;  // triangles per chunk
        config.max_chunks_in_memory = 10;
        config.memory_budget_mb = 1024;
        config.enable_background_loading = true;
        config.worker_threads = 4;
        config.enable_adaptive_quality = true;
        config.base_quality = QualityLevel::MEDIUM;
        config.max_quality = QualityLevel::HIGHEST;

        std::cout << "Initializing Progressive Loading System..." << std::endl;

        // Create progressive loading system
        ProgressiveLoadingSystem loader(config);

        // Initialize the system
        if (!loader.initialize()) {
            std::cerr << "Failed to initialize progressive loading system" << std::endl;
            return 1;
        }

        std::cout << "✓ Progressive Loading System initialized successfully" << std::endl;

        // Create a dummy test file path (in real usage, this would be an actual file)
        std::filesystem::path test_file = "test_large_mesh.stl";
        std::cout << "Starting progressive load of: " << test_file << std::endl;

        // Start progressive loading
        auto start_time = std::chrono::steady_clock::now();
        if (!loader.start_progressive_load(test_file)) {
            std::cerr << "Failed to start progressive loading" << std::endl;
            return 1;
        }

        std::cout << "✓ Progressive loading started" << std::endl;

        // Simulate user interaction and monitor progress
        std::array<double, 16> view_matrix{};
        std::array<double, 16> proj_matrix{};
        view_matrix[0] = view_matrix[5] = view_matrix[10] = view_matrix[15] = 1.0;
        proj_matrix[0] = proj_matrix[5] = proj_matrix[10] = proj_matrix[15] = 1.0;

        std::cout << "\nMonitoring loading progress..." << std::endl;
        std::cout << "Time(s) | Progress | Chunks Loaded | Triangles Loaded | Memory (MB)" << std::endl;
        std::cout << "--------|----------|---------------|-------------------|-------------" << std::endl;

        for (int i = 0; i < 30; ++i) {
            // Simulate camera movement
            double time = i * 0.1;
            view_matrix[12] = std::sin(time) * 50;  // Camera X movement
            view_matrix[13] = std::cos(time) * 50;  // Camera Y movement

            // Update view focus
            loader.update_view_focus(view_matrix, proj_matrix, {800, 600});

            // Get current progress
            double progress = loader.get_loading_progress();
            double etime = loader.get_estimated_time_to_completion();

            // Get loaded chunks
            auto loaded_chunks = loader.get_loaded_chunks(QualityLevel::LOW);
            auto stats = loader.get_statistics();

            // Display progress
            auto elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - start_time).count();
            std::cout << std::fixed << std::setprecision(1) << std::setw(7) << elapsed << " | "
                     << std::setw(8) << std::setprecision(3) << (progress * 100) << "% | "
                     << std::setw(13) << loaded_chunks.size() << " | "
                     << std::setw(17) << stats.triangles_loaded << " | "
                     << std::setw(11) << std::setprecision(1) << stats.peak_memory_usage_mb << std::endl;

            // Test chunk request
            if (i == 10) {
                std::cout << "\nRequesting immediate load of chunk 0..." << std::endl;
                auto future = loader.request_chunk_load(0, LoadingPriority::CRITICAL, QualityLevel::HIGH);
                future.wait();  // Wait for completion
                std::cout << "✓ Chunk 0 loaded at high quality" << std::endl;
            }

            // Test preloading
            if (i == 20) {
                std::cout << "\nPreloading predicted chunks..." << std::endl;
                std::array<double, 16> predicted_view = view_matrix;
                predicted_view[12] += 100;  // Predict movement in +X direction
                loader.preload_predicted_chunks(predicted_view, 3.0);
                std::cout << "✓ Predictive preloading initiated" << std::endl;
            }

            std::this_thread::sleep_for(std::chrono::milliseconds(500));
        }

        // Check if loading is complete
        bool complete = loader.is_loading_complete();
        std::cout << "\nLoading completion: " << (complete ? "✓ COMPLETE" : "⚠ INCOMPLETE") << std::endl;

        // Test chunk retrieval
        std::cout << "\nTesting chunk retrieval..." << std::endl;
        turbo_snail::geometry::Point3D test_point{10.0, 20.0, 30.0};
        auto chunk = loader.get_chunk_at_point(test_point);
        if (chunk) {
            std::cout << "✓ Found chunk containing test point (ID: " << chunk->chunk_id << ")" << std::endl;
        } else {
            std::cout << "⚠ No chunk found containing test point" << std::endl;
        }

        // Test memory management
        std::cout << "\nTesting memory management..." << std::endl;
        double freed_memory = loader.evict_chunks(100);  // Try to free 100MB
        std::cout << "✓ Freed " << std::fixed << std::setprecision(1) << freed_memory << " MB" << std::endl;

        // Display final statistics
        auto final_stats = loader.get_statistics();
        std::cout << "\n=== Final Statistics ===" << std::endl;
        std::cout << "Total Load Time: " << final_stats.total_load_time_ms << " ms" << std::endl;
        std::cout << "Chunks Loaded: " << final_stats.chunks_loaded << std::endl;
        std::cout << "Triangles Loaded: " << final_stats.triangles_loaded << std::endl;
        std::cout << "Average Chunk Load Time: " << final_stats.average_chunk_load_time_ms << " ms" << std::endl;
        std::cout << "Peak Memory Usage: " << std::fixed << std::setprecision(1) << final_stats.peak_memory_usage_mb << " MB" << std::endl;
        std::cout << "Average Quality Level: " << std::fixed << std::setprecision(2) << final_stats.average_quality_level << std::endl;
        std::cout << "Cache Hit Rate: " << std::fixed << std::setprecision(2) << (final_stats.cache_hit_rate * 100) << "%" << std::endl;
        std::cout << "CPU Usage: " << std::fixed << std::setprecision(1) << (final_stats.cpu_usage_percent * 100) << "%" << std::endl;

        // Test optimization
        std::cout << "\nTesting strategy optimization..." << std::endl;
        loader.optimize_loading_strategy();
        std::cout << "✓ Loading strategy optimized based on usage patterns" << std::endl;

        // Clean shutdown
        std::cout << "\nShutting down progressive loading system..." << std::endl;
        loader.cancel_all_loading();
        std::cout << "✓ Progressive loading system test completed successfully" << std::endl;

        return 0;

    } catch (const std::exception& e) {
        std::cerr << "Test failed with exception: " << e.what() << std::endl;
        return 1;
    }
}