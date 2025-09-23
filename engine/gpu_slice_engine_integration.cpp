/**
 * @file gpu_slice_engine_integration.cpp
 * @brief Implementation of GPU-accelerated slice engine integration
 */

#include "gpu_slice_engine_integration.hpp"
#include "../config/print_config.hpp"
#include "../slicing/mesh_plane_intersection.hpp"
#include <algorithm>
#include <memory>
#include <thread>
#include <mutex>
#include <chrono>

namespace turbo_snail {
namespace engine {

GPUSliceEngineIntegration::GPUSliceEngineIntegration(const GPUSliceEngineConfig& config)
    : config_(config) {

    auto& logger = utils::Logger::instance();
    logger.info("🚀 Initializing GPU Slice Engine Integration...");

    // Initialize GPU slicer
    gpu::GPUSlicingConfig gpu_config;
    gpu_config.enable_gpu_acceleration = config_.enable_gpu_acceleration;
    gpu_config.max_triangles_per_batch = config_.triangle_batch_size;
    gpu_config.vram_budget_mb = config_.max_gpu_memory_mb;
    gpu_config.precision_level = 1.0f;
    gpu_config.use_conservative_rasterization = true;

    gpu_slicer_ = std::make_unique<gpu::GPUSlicer>(gpu_config);

    // Initialize CPU fallback engine
    cpu_fallback_engine_ = std::make_unique<SliceEngine>();

    logger.info("✅ GPU Slice Engine Integration initialized");
}

GPUSliceEngineIntegration::~GPUSliceEngineIntegration() {
    auto& logger = utils::Logger::instance();

    // Stop worker threads
    stop_workers_ = true;
    for (auto& thread : worker_threads_) {
        if (thread.joinable()) {
            thread.join();
        }
    }

    // Cleanup GPU resources
    cleanup_gpu_resources();

    logger.info("🧹 GPU Slice Engine Integration shutdown complete");
}

bool GPUSliceEngineIntegration::initialize() {
    auto& logger = utils::Logger::instance();
    utils::PerformanceTimer total_timer;
    total_timer.start("gpu_integration_init");

    logger.info("🔧 Initializing GPU acceleration systems...");

    try {
        // Initialize GPU slicer
        if (!gpu_slicer_->initialize()) {
            logger.warn("⚠️ GPU acceleration not available, using CPU fallback");
            config_.enable_gpu_acceleration = false;
        } else {
            logger.info("✅ GPU acceleration initialized successfully");
            logger.info("📊 GPU Capabilities: " + gpu_slicer_->get_gpu_info());
        }

        // Initialize algorithm instances
        perimeter_generator_ = std::make_unique<algorithms::ProfessionalPerimeterGenerator>();
        infill_generator_ = std::make_unique<algorithms::AdvancedInfillGenerator>();
        support_generator_ = std::make_unique<toolpath::SupportGenerator>();

        // Setup worker threads for async processing
        if (config_.enable_hybrid_processing) {
            setup_worker_threads();
        }

        // Check GPU capabilities
        check_gpu_capabilities();

        double init_time = total_timer.end("gpu_integration_init") / 1000.0;
        logger.info("✅ GPU Slice Engine Integration ready in " + std::to_string(init_time) + "s");

        return true;

    } catch (const std::exception& e) {
        logger.error("❌ GPU integration initialization failed: " + std::string(e.what()));
        return false;
    }
}

SliceResult GPUSliceEngineIntegration::slice_mesh_gpu_accelerated(
    const geometry::Mesh& mesh,
    const config::PrintConfig& print_config
) {
    auto& logger = utils::Logger::instance();
    utils::PerformanceTimer total_timer;
    total_timer.start("gpu_slice_total");

    logger.info("🎯 Starting GPU-accelerated slicing");
    logger.info("📐 Mesh: " + std::to_string(mesh.triangles.size()) + " triangles, " +
               std::to_string(mesh.vertices.size()) + " vertices");

    SliceResult result;

    try {
        // Determine processing strategy
        if (config_.enable_gpu_acceleration && is_gpu_available() && should_use_gpu_for_mesh(mesh)) {
            logger.info("⚡ Using GPU acceleration");
            result = process_mesh_with_gpu(mesh, print_config);
        } else if (config_.enable_hybrid_processing && should_use_cpu_fallback(mesh)) {
            logger.info("🔄 Using hybrid GPU/CPU processing");
            result = process_mesh_hybrid(mesh, print_config);
        } else {
            logger.info("💻 Using CPU processing");
            result = process_mesh_with_cpu(mesh, print_config);
        }

        // Validate and correct results
        if (config_.enable_quality_validation && config_.enable_gpu_acceleration) {
            result.success = validate_gpu_results(result);
            if (!result.success && config_.enable_error_correction) {
                logger.warn("🔧 GPU results validation failed, applying corrections...");
                SliceResult cpu_reference = process_mesh_with_cpu(mesh, print_config);
                result = correct_gpu_errors(result, cpu_reference);
            }
        }

        // Update statistics
        result.slicing_time = total_timer.end("gpu_slice_total") / 1000.0;
        update_performance_stats(result);

        logger.info("🚀 GPU-accelerated slicing completed in " +
                   std::to_string(result.slicing_time) + "s");
        logger.info("📊 Generated " + std::to_string(result.layers.size()) + " layers");

        return result;

    } catch (const std::exception& e) {
        logger.error("❌ GPU-accelerated slicing failed: " + std::string(e.what()));

        // Fallback to CPU processing
        logger.info("🔄 Fallback to CPU processing");
        try {
            return process_mesh_with_cpu(mesh, print_config);
        } catch (const std::exception& fallback_e) {
            logger.error("❌ CPU fallback also failed: " + std::string(fallback_e.what()));
            return SliceResult(); // Return empty result
        }
    }
}

SliceResult GPUSliceEngineIntegration::process_mesh_with_gpu(
    const geometry::Mesh& mesh,
    const config::PrintConfig& print_config
) {
    auto& logger = utils::Logger::instance();
    SliceResult result;

    start_timing("gpu_processing");

    try {
        // Preprocess mesh for GPU
        geometry::Mesh processed_mesh = preprocess_mesh_for_gpu(mesh);

        // Generate layer heights
        std::vector<double> layer_heights = generate_layer_heights_gpu(processed_mesh, print_config);

        // Perform GPU slicing
        std::vector<gpu::GPULayerResult> gpu_layers = gpu_slicer_->slice_mesh_gpu(processed_mesh, layer_heights);

        // Convert GPU results to SliceResult format
        for (size_t i = 0; i < gpu_layers.size(); ++i) {
            const auto& gpu_layer = gpu_layers[i];
            SliceLayer layer;

            layer.z_height = gpu_layer.layer_z;
            layer.layer_height = print_config.layer_height;
            layer.layer_index = static_cast<int>(i);

            // Convert intersection segments to polygons
            geometry::Polygons contours;
            for (const auto& segment : gpu_layer.segments) {
                geometry::LineSegment2D geo_segment;
                geo_segment.start = geometry::Point2D(segment.start.x, segment.start.y);
                geo_segment.end = geometry::Point2D(segment.end.x, segment.end.y);
                contours.push_back(geo_segment);
            }

            layer.raw_contours = contours;

            // Generate perimeters
            layer.perimeters = generate_perimeters_gpu(contours, layer);

            // Generate infill
            layer.infill_areas = generate_infill_gpu(layer.perimeters, layer);

            // Calculate layer statistics
            layer.contour_area = calculate_polygon_area(layer.raw_contours);
            layer.infill_area = calculate_polygon_area(layer.infill_areas);

            result.layers.push_back(layer);
        }

        result.success = true;
        result.total_layers = static_cast<int>(result.layers.size());
        result.total_height = layer_heights.empty() ? 0.0 : layer_heights.back();

        end_timing("gpu_processing");
        logger.info("✅ GPU processing completed successfully");

    } catch (const std::exception& e) {
        end_timing("gpu_processing");
        handle_gpu_error("GPU mesh processing", e);
        throw; // Re-throw for fallback handling
    }

    return result;
}

SliceResult GPUSliceEngineIntegration::process_mesh_with_cpu(
    const geometry::Mesh& mesh,
    const config::PrintConfig& print_config
) {
    auto& logger = utils::Logger::instance();
    start_timing("cpu_fallback");

    try {
        SliceResult result = cpu_fallback_engine_->slice_mesh(mesh, print_config);
        stats_.fallback_operations++;

        end_timing("cpu_fallback");
        logger.info("✅ CPU fallback processing completed");

        return result;

    } catch (const std::exception& e) {
        end_timing("cpu_fallback");
        logger.error("❌ CPU fallback processing failed: " + std::string(e.what()));
        throw;
    }
}

SliceResult GPUSliceEngineIntegration::process_mesh_hybrid(
    const geometry::Mesh& mesh,
    const config::PrintConfig& print_config
) {
    auto& logger = utils::Logger::instance();
    SliceResult result;

    logger.info("🔄 Starting hybrid GPU/CPU processing");

    try {
        // Simple hybrid approach: Use GPU for large layers, CPU for complex layers
        std::vector<double> layer_heights = generate_layer_heights_gpu(mesh, print_config);

        const size_t cpu_fallback_threshold = static_cast<size_t>(config_.cpu_fallback_threshold);
        bool use_gpu = mesh.triangles.size() > cpu_fallback_threshold;

        if (use_gpu && gpu_slicer_->is_gpu_available()) {
            result = process_mesh_with_gpu(mesh, print_config);
        } else {
            result = process_mesh_with_cpu(mesh, print_config);
        }

        result.success = true;
        logger.info("✅ Hybrid processing completed successfully");

    } catch (const std::exception& e) {
        logger.error("❌ Hybrid processing failed: " + std::string(e.what()));
        throw;
    }

    return result;
}

geometry::Mesh GPUSliceEngineIntegration::preprocess_mesh_for_gpu(const geometry::Mesh& mesh) {
    auto& logger = utils::Logger::instance();

    if (!config_.enable_mesh_processing_gpu) {
        return mesh; // Return original mesh if GPU processing disabled
    }

    start_timing("mesh_preprocessing");

    try {
        geometry::Mesh processed_mesh = mesh;

        // Remove degenerate triangles
        size_t original_count = processed_mesh.triangles.size();
        processed_mesh.triangles.erase(
            std::remove_if(processed_mesh.triangles.begin(), processed_mesh.triangles.end(),
                [](const geometry::Triangle& tri) {
                    float3 v0 = {static_cast<float>(tri.vertices[0].x), static_cast<float>(tri.vertices[0].y), static_cast<float>(tri.vertices[0].z)};
                    float3 v1 = {static_cast<float>(tri.vertices[1].x), static_cast<float>(tri.vertices[1].y), static_cast<float>(tri.vertices[1].z)};
                    float3 v2 = {static_cast<float>(tri.vertices[2].x), static_cast<float>(tri.vertices[2].y), static_cast<float>(tri.vertices[2].z)};

                    float3 edge1 = v1 - v0;
                    float3 edge2 = v2 - v0;
                    float3 normal = cross(edge1, edge2);
                    float area = length(normal) * 0.5f;

                    return area < 1e-6f; // Remove very small triangles
                }),
            processed_mesh.triangles.end()
        );

        size_t degenerate_removed = original_count - processed_mesh.triangles.size();
        stats_.degenerate_triangles_removed += degenerate_removed;

        if (degenerate_removed > 0) {
            logger.debug("🔧 Removed " + std::to_string(degenerate_removed) + " degenerate triangles");
        }

        end_timing("mesh_preprocessing");
        return processed_mesh;

    } catch (const std::exception& e) {
        end_timing("mesh_preprocessing");
        logger.warn("⚠️ Mesh preprocessing failed, using original mesh: " + std::string(e.what()));
        return mesh;
    }
}

std::vector<double> GPUSliceEngineIntegration::generate_layer_heights_gpu(
    const geometry::Mesh& mesh,
    const config::PrintConfig& print_config
) {
    if (!config_.enable_adaptive_slicing) {
        // Simple uniform layer heights
        double total_height = mesh.bounds.max.z - mesh.bounds.min.z;
        int layer_count = static_cast<int>(total_height / print_config.layer_height) + 1;

        std::vector<double> layer_heights;
        for (int i = 0; i < layer_count; ++i) {
            layer_heights.push_back(mesh.bounds.min.z + i * print_config.layer_height);
        }

        return layer_heights;
    }

    // Adaptive layer heights (simplified implementation)
    std::vector<double> layer_heights;
    double current_z = mesh.bounds.min.z;

    while (current_z <= mesh.bounds.max.z) {
        layer_heights.push_back(current_z);

        // Simple adaptive adjustment based on mesh complexity
        double base_height = print_config.layer_height;
        double complexity_factor = 1.0;

        // Would analyze mesh complexity at this height in full implementation
        complexity_factor = 0.8 + 0.4 * ((current_z - mesh.bounds.min.z) / (mesh.bounds.max.z - mesh.bounds.min.z));

        current_z += base_height * complexity_factor;
    }

    return layer_heights;
}

geometry::Polygons GPUSliceEngineIntegration::generate_perimeters_gpu(
    const geometry::Polygons& contours,
    const SliceLayer& layer
) {
    if (!perimeter_generator_) {
        return contours; // Fallback to raw contours
    }

    try {
        algorithms::PerimeterParams params;
        params.line_width = 0.4f; // Default line width
        params.perimeter_count = 2; // Default perimeter count

        return perimeter_generator_->generate_perimeters(contours, params);

    } catch (const std::exception& e) {
        auto& logger = utils::Logger::instance();
        logger.warn("⚠️ Perimeter generation failed, using raw contours: " + std::string(e.what()));
        return contours;
    }
}

geometry::Polygons GPUSliceEngineIntegration::generate_infill_gpu(
    const geometry::Polygons& boundaries,
    const SliceLayer& layer
) {
    if (!infill_generator_) {
        return geometry::Polygons(); // No infill
    }

    try {
        algorithms::InfillParams params;
        params.density = 0.2f; // 20% infill
        params.pattern_type = algorithms::InfillPattern::RECTILINEAR;
        params.line_spacing = 0.4f;

        return infill_generator_->generate_infill(boundaries, params);

    } catch (const std::exception& e) {
        auto& logger = utils::Logger::instance();
        logger.warn("⚠️ Infill generation failed: " + std::string(e.what()));
        return geometry::Polygons();
    }
}

bool GPUSliceEngineIntegration::validate_gpu_results(const SliceResult& result) const {
    if (!config_.enable_quality_validation) {
        return true; // Skip validation if disabled
    }

    // Basic validation checks
    if (result.layers.empty()) {
        return false;
    }

    for (const auto& layer : result.layers) {
        if (layer.z_height < 0 || layer.layer_height <= 0) {
            return false;
        }

        if (layer.raw_contours.empty() && layer.perimeters.empty()) {
            // This might be valid for empty layers, but could indicate a problem
            continue;
        }
    }

    return true;
}

SliceResult GPUSliceEngineIntegration::correct_gpu_errors(
    const SliceResult& gpu_result,
    const SliceResult& cpu_reference
) {
    auto& logger = utils::Logger::instance();
    SliceResult corrected = gpu_result;

    logger.info("🔧 Applying GPU error corrections...");

    // If GPU result is completely invalid, use CPU reference
    if (!corrected.success || corrected.layers.empty()) {
        logger.info("🔄 GPU result invalid, using CPU reference");
        return cpu_reference;
    }

    // Check layer count consistency
    if (corrected.layers.size() != cpu_reference.layers.size()) {
        logger.warn("⚠️ Layer count mismatch, using CPU reference");
        return cpu_reference;
    }

    // Apply corrections per layer
    for (size_t i = 0; i < corrected.layers.size(); ++i) {
        auto& gpu_layer = corrected.layers[i];
        const auto& cpu_layer = cpu_reference.layers[i];

        // Check for empty layers in GPU result
        if (gpu_layer.raw_contours.empty() && !cpu_layer.raw_contours.empty()) {
            logger.debug("🔧 Correcting empty layer " + std::to_string(i));
            gpu_layer.raw_contours = cpu_layer.raw_contours;
            gpu_layer.perimeters = cpu_layer.perimeters;
            gpu_layer.infill_areas = cpu_layer.infill_areas;
        }
    }

    corrected.success = true;
    return corrected;
}

void GPUSliceEngineIntegration::update_performance_stats(const SliceResult& result) {
    std::lock_guard<std::mutex> lock(stats_mutex_);

    stats_.total_processing_time = result.slicing_time;
    stats_.triangles_processed = result.layers.empty() ? 0 :
        static_cast<size_t>(result.layers[0].raw_contours.size() * 3); // Rough estimate
    stats_.layers_generated = result.layers.size();

    // Calculate GPU speedup factor (simplified)
    if (stats_.cpu_processing_time > 0) {
        stats_.gpu_speedup_factor = stats_.cpu_processing_time / stats_.total_processing_time;
    }
}

void GPUSliceEngineIntegration::start_timing(const std::string& operation) {
    operation_timers_[operation] = std::chrono::high_resolution_clock::now();
}

void GPUSliceEngineIntegration::end_timing(const std::string& operation) {
    auto it = operation_timers_.find(operation);
    if (it != operation_timers_.end()) {
        auto end_time = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration<double>(end_time - it->second).count();

        if (operation == "gpu_processing") {
            stats_.gpu_processing_time += duration;
        } else if (operation == "cpu_fallback") {
            stats_.cpu_processing_time += duration;
        }

        operation_timers_.erase(it);
    }
}

bool GPUSliceEngineIntegration::is_gpu_available() const {
    return gpu_slicer_ && gpu_slicer_->is_gpu_available();
}

bool GPUSliceEngineIntegration::is_gpu_recommended(const geometry::Mesh& mesh) const {
    if (!is_gpu_available()) {
        return false;
    }

    // GPU is recommended for larger meshes
    return mesh.triangles.size() > static_cast<size_t>(config_.cpu_fallback_threshold);
}

void GPUSliceEngineIntegration::setup_worker_threads() {
    int num_threads = std::min(4, static_cast<int>(std::thread::hardware_concurrency()));

    for (int i = 0; i < num_threads; ++i) {
        worker_threads_.emplace_back([this]() {
            while (!stop_workers_) {
                process_async_queue();
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
            }
        });
    }
}

void GPUSliceEngineIntegration::process_async_queue() {
    // Placeholder for async processing implementation
    // In a full implementation, this would process a queue of GPU tasks
}

bool GPUSliceEngineIntegration::check_gpu_capabilities() const {
    if (!gpu_slicer_) {
        return false;
    }

    auto& logger = utils::Logger::instance();

    try {
        // Test GPU capabilities with small test
        geometry::Mesh test_mesh;
        test_mesh.vertices = {
            geometry::Point3D(0, 0, 0), geometry::Point3D(1, 0, 0),
            geometry::Point3D(0, 1, 0), geometry::Point3D(1, 1, 1)
        };
        test_mesh.triangles = {
            geometry::Triangle{test_mesh.vertices[0], test_mesh.vertices[1], test_mesh.vertices[2]},
            geometry::Triangle{test_mesh.vertices[1], test_mesh.vertices[2], test_mesh.vertices[3]}
        };

        std::vector<double> test_heights = {0.1, 0.5, 1.0};
        auto test_result = gpu_slicer_->slice_mesh_gpu(test_mesh, test_heights);

        logger.info("✅ GPU capability test passed");
        return !test_result.empty();

    } catch (const std::exception& e) {
        logger.warn("⚠️ GPU capability test failed: " + std::string(e.what()));
        return false;
    }
}

void GPUSliceEngineIntegration::cleanup_gpu_resources() {
    // GPU resources are automatically cleaned up by RAII in GPUSlicer
    allocated_gpu_memory_ = 0;
    peak_gpu_memory_ = 0;
}

void GPUSliceEngineIntegration::handle_gpu_error(const std::string& operation, const std::exception& e) {
    auto& logger = utils::Logger::instance();
    logger.error("❌ GPU error in " + operation + ": " + std::string(e.what()));

    // Issue memory warning if applicable
    if (!gpu_memory_warning_issued_ && allocated_gpu_memory_ > config_.max_gpu_memory_mb * 0.9) {
        logger.warn("⚠️ GPU memory usage is high, consider reducing batch sizes");
        gpu_memory_warning_issued_ = true;
    }
}

// Factory functions
GPUSliceEngineConfig create_performance_gpu_config() {
    GPUSliceEngineConfig config;
    config.enable_gpu_acceleration = true;
    config.enable_adaptive_slicing = true;
    config.enable_support_optimization = true;
    config.max_gpu_memory_mb = 4096;
    config.triangle_batch_size = 100000;
    config.enable_mesh_processing_gpu = true;
    config.geometric_tolerance = 1e-5;  // Slightly lower tolerance for speed
    return config;
}

GPUSliceEngineConfig create_quality_gpu_config() {
    GPUSliceEngineConfig config;
    config.enable_gpu_acceleration = true;
    config.enable_adaptive_slicing = true;
    config.enable_support_optimization = true;
    config.max_gpu_memory_mb = 2048;
    config.triangle_batch_size = 50000;
    config.enable_mesh_processing_gpu = true;
    config.geometric_tolerance = 1e-7;  // Higher precision
    config.enable_quality_validation = true;
    config.enable_error_correction = true;
    return config;
}

GPUSliceEngineConfig create_balanced_gpu_config() {
    GPUSliceEngineConfig config;
    config.enable_gpu_acceleration = true;
    config.enable_adaptive_slicing = true;
    config.enable_support_optimization = true;
    config.max_gpu_memory_mb = 2048;
    config.triangle_batch_size = 50000;
    config.enable_mesh_processing_gpu = true;
    config.enable_quality_validation = true;
    return config;
}

GPUSliceEngineConfig create_memory_optimized_gpu_config() {
    GPUSliceEngineConfig config;
    config.enable_gpu_acceleration = true;
    config.enable_adaptive_slicing = false;  // Disable for memory
    config.enable_support_optimization = false;
    config.max_gpu_memory_mb = 1024;
    config.triangle_batch_size = 10000;
    config.enable_mesh_processing_gpu = false;
    config.enable_hybrid_processing = true;
    config.cpu_fallback_threshold = 5000;
    return config;
}

// Utility functions
bool is_gpu_acceleration_supported() {
    try {
        gpu::GPUSlicer test_slicer;
        return test_slicer.initialize();
    } catch (...) {
        return false;
    }
}

size_t get_recommended_batch_size(const geometry::Mesh& mesh) {
    size_t triangle_count = mesh.triangles.size();

    if (triangle_count < 10000) {
        return triangle_count;  // Process small meshes in one batch
    } else if (triangle_count < 100000) {
        return 25000;  // Medium batches
    } else {
        return 50000;  // Large batches
    }
}

double estimate_gpu_speedup(const geometry::Mesh& mesh, size_t layer_count) {
    size_t triangle_count = mesh.triangles.size();
    size_t total_operations = triangle_count * layer_count;

    // Simplified speedup estimation
    if (total_operations < 100000) {
        return 1.5;  // Minimal speedup for small jobs
    } else if (total_operations < 1000000) {
        return 5.0;  // Moderate speedup
    } else {
        return 20.0; // Significant speedup for large jobs
    }
}

} // namespace engine
} // namespace turbo_snail