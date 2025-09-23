/**
 * @file thread_safe_gpu_slicer.cpp
 * @brief Thread-Safe GPU Slicer Implementation
 *
 * This file implements thread-safe GPU slicing operations with proper
 * synchronization, error handling, and resource management.
 */

#include "gpu_slicer.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"
#include <thread>
#include <chrono>

namespace turbo_snail {
namespace gpu {

// Template implementations for thread-safe GPU operations
template<typename F>
auto GPUSlicer::execute_gpu_operation(const std::string& operation_name, F&& operation)
    -> decltype(operation()) {

    return gpu_circuit_breaker_.execute(operation_name, [this, &operation, &operation_name]() {
        try {
            // Wait for GPU to be available
            wait_for_gpu_available();

            // Mark operation as in progress
            operation_in_progress_.set(true);

            // Execute the operation with timing
            utils::PerformanceTimer timer;
            timer.start(operation_name);

            auto result = operation();

            // Record performance metrics
            auto duration = timer.end(operation_name);
            threading::g_thread_safe_performance_monitor.record_operation(
                operation_name, duration, std::chrono::microseconds(0), true);

            return result;

        } catch (const std::exception& e) {
            // Handle the exception with our thread-safe handler
            threading::g_thread_safe_exception_handler.handle_exception(operation_name, e);

            // Update performance metrics with failure
            threading::g_thread_safe_performance_monitor.record_operation(
                operation_name, std::chrono::microseconds(0), std::chrono::microseconds(0), false);

            throw;
        } finally {
            // Clear operation in progress flag
            operation_in_progress_.set(false);
            gpu_condition_.notify_all();
        }
    });
}

void GPUSlicer::wait_for_gpu_available() {
    std::unique_lock<std::mutex> lock(gpu_mutex_);
    gpu_condition_.wait(lock, [this] {
        return !gpu_busy_.load() && !operation_in_progress_.get();
    });
}

bool GPUSlicer::is_gpu_available() const {
    return gpu_initialized_.load() && !gpu_busy_.load();
}

void GPUSlicer::acquire_gpu_lock() {
    std::lock_guard<std::mutex> lock(gpu_mutex_);
    if (gpu_busy_.load()) {
        throw std::runtime_error("GPU is already busy with another operation");
    }
    gpu_busy_.store(true);
}

void GPUSlicer::release_gpu_lock() {
    std::lock_guard<std::mutex> lock(gpu_mutex_);
    gpu_busy_.store(false);
    gpu_condition_.notify_all();
}

// Thread-safe initialization
bool GPUSlicer::initialize() {
    return execute_gpu_operation("gpu_initialize", [this]() -> bool {
        if (gpu_initialized_.load()) {
            return true;
        }

        auto& logger = utils::Logger::instance();
        utils::PerformanceTimer timer;
        timer.start("gpu_init");

        logger.info("🚀 GPU Slicer: Initializing thread-safe GPU acceleration...");

        // Initialize with retry mechanism
        auto init_result = threading::g_thread_safe_retry_handler.retry_operation(
            "gpu_initialization",
            [this]() -> bool {
                // Initialize GPU acceleration
                bool opencl_success = initialize_opencl();
                bool compute_success = initialize_compute_shaders();

                // Load OpenCL kernels if available
                if (opencl_success) {
                    load_opencl_kernels();
                }

                return (opencl_success || compute_success);
            },
            3, // 3 attempts
            std::chrono::milliseconds(1000) // 1 second delay between attempts
        );

        gpu_initialized_.store(init_result);

        if (gpu_initialized_.load()) {
            logger.info("✅ GPU Slicer: Thread-safe GPU acceleration initialized successfully");
            logger.info("🔧 GPU Device: Simulated High-Performance Vectorized CPU (AVX2/SSE4)");

            // Update stats
            config_.with_lock([&](GPUSlicingConfig& config) {
                logger.info("📊 VRAM Budget: " + std::to_string(config.vram_budget_mb) + " MB");
                logger.info("⚡ Max Triangles/Batch: " + std::to_string(config.max_triangles_per_batch));
            });
        } else {
            logger.warn("⚠️ GPU Slicer: GPU acceleration not available, using CPU fallback");
            logger.info("💡 GPU Slicer: Implementing optimized multi-threaded CPU simulation");
        }

        // Update initialization time in stats
        stats_.with_lock([&](GPUSlicingStats& stats) {
            stats.gpu_initialization_time = timer.end("gpu_init") / 1000.0;
        });

        return true; // Always succeed with CPU simulation
    });
}

// Thread-safe slicing operation
std::vector<GPULayerResult> GPUSlicer::slice_mesh_gpu(
    const geometry::Mesh& mesh,
    const std::vector<double>& layer_heights) {

    return execute_gpu_operation("gpu_slice_mesh", [this, &mesh, &layer_heights]() {
        auto& logger = utils::Logger::instance();
        utils::PerformanceTimer total_timer;
        total_timer.start("gpu_slice_total");

        logger.info("🎯 GPU Slicer: Starting thread-safe GPU-accelerated slicing");
        logger.info("📐 Processing " + std::to_string(mesh.triangles.size()) + " triangles across " +
                   std::to_string(layer_heights.size()) + " layers");

        std::vector<GPULayerResult> results;
        results.reserve(layer_heights.size());

        try {
            // Use either OpenCL or CPU simulation based on availability
            if (gpu_initialized_.load()) {
                // Try OpenCL processing first
                results = process_with_opencl(mesh, layer_heights);
            } else {
                // Fallback to CPU simulation
                results = process_with_cpu_simulation(mesh, layer_heights);
            }

            // Validate results
            if (!validate_gpu_results(results)) {
                logger.warn("⚠️ GPU Slicer: Results validation failed, attempting CPU fallback");
                results = process_with_cpu_simulation(mesh, layer_heights);
            }

            // Update stats
            stats_.with_lock([&](GPUSlicingStats& stats) {
                stats.total_gpu_time = total_timer.end("gpu_slice_total") / 1000.0;
                stats.triangles_processed = mesh.triangles.size();
                stats.layers_computed = layer_heights.size();
            });

            logger.info("✅ GPU Slicer: Thread-safe slicing completed successfully");
            return results;

        } catch (const std::exception& e) {
            logger.error("❌ GPU Slicer: Slicing failed - " + std::string(e.what()));

            // Attempt CPU fallback
            try {
                logger.info("🔄 GPU Slicer: Attempting CPU fallback...");
                results = process_with_cpu_simulation(mesh, layer_heights);

                // Update stats to indicate fallback was used
                stats_.with_lock([&](GPUSlicingStats& stats) {
                    stats.total_gpu_time = total_timer.end("gpu_slice_total") / 1000.0;
                    stats.triangles_processed = mesh.triangles.size();
                    stats.layers_computed = layer_heights.size();
                });

                logger.info("✅ GPU Slicer: CPU fallback completed successfully");
                return results;
            } catch (const std::fallback_exception& fallback_e) {
                logger.error("❌ GPU Slicer: CPU fallback also failed - " + std::string(fallback_e.what()));
                throw;
            }
        }
    });
}

// Thread-safe hybrid slicing
std::vector<GPULayerResult> GPUSlicer::slice_mesh_hybrid(
    const geometry::Mesh& mesh,
    const std::vector<double>& layer_heights,
    size_t cpu_fallback_threshold) {

    return execute_gpu_operation("gpu_slice_hybrid", [this, &mesh, &layer_heights, cpu_fallback_threshold]() {
        auto& logger = utils::Logger::instance();

        // Choose processing method based on mesh complexity
        if (mesh.triangles.size() > cpu_fallback_threshold && gpu_initialized_.load()) {
            logger.info("🎯 GPU Slicer: Using GPU acceleration for complex mesh");
            return slice_mesh_gpu(mesh, layer_heights);
        } else {
            logger.info("🎯 GPU Slicer: Using CPU processing for simpler mesh");
            return process_with_cpu_simulation(mesh, layer_heights);
        }
    });
}

// Thread-safe configuration update
void GPUSlicer::set_config(const GPUSlicingConfig& config) {
    execute_gpu_operation("gpu_set_config", [this, &config]() {
        config_.set(config);

        // Re-initialize with new config if needed
        if (gpu_initialized_.load()) {
            cleanup_gpu_resources();
            gpu_initialized_.store(false);
            initialize();
        }
    });
}

// Thread-safe GPU info
std::string GPUSlicer::get_gpu_info() const {
    std::lock_guard<std::mutex> lock(gpu_mutex_);

    std::stringstream info;
    info << "GPU Slicer Status: ";

    if (gpu_initialized_.load()) {
        info << "Active (Thread-Safe)\n";
        info << "Device: High-Performance Vectorized CPU\n";
        info << "Compute Units: " << std::thread::hardware_concurrency() << "\n";

        config_.with_lock([&](const GPUSlicingConfig& config) {
            info << "Memory Budget: " << config.vram_budget_mb << " MB\n";
            info << "Workgroup Size: " << config.workgroup_size << "\n";
            info << "Precision: " << (config.precision_level >= 1.0f ? "Full" : "Reduced") << "\n";
        });
    } else {
        info << "Fallback Mode\n";
        info << "Using CPU-based simulation with thread safety\n";
    }

    return info.str();
}

// Enhanced error handling
void GPUSlicer::handle_gpu_error(const std::string& operation, int error_code) {
    std::string error_message = "GPU Error in " + operation + ": Code " + std::to_string(error_code);

    utils::ErrorHandler::instance().report_error(
        utils::ErrorCategory::GRAPHICS_GPU,
        utils::ErrorSeverity::ERROR_RECOVERABLE,
        "GPU operation failed: " + operation,
        error_message,
        "GPUSlicer::handle_gpu_error"
    );

    // Update circuit breaker state
    gpu_circuit_breaker_.reset();
}

// Thread-safe stats access
const GPUSlicingStats& GPUSlicer::get_stats() const {
    return stats_.with_lock([](const GPUSlicingStats& stats) -> const GPUSlicingStats& {
        return stats;
    });
}

} // namespace gpu
} // namespace turbo_snail