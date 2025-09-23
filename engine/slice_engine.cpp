/**
 * @file slice_engine.cpp
 * @brief Implementation of Core Slicing Engine
 */

#include "slice_engine.hpp"
#include "layer_system.hpp"
#include "../slicing/mesh_plane_intersection.hpp"
#include "../algorithms/professional_perimeter_generator.hpp"
#include "../algorithms/advanced_infill_generator.hpp"
#include "../algorithms/adaptive_layer_generator.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"
#include <algorithm>
#include <chrono>
#include <thread>
#include <mutex>
#include <atomic>

namespace turbo_snail {
namespace engine {

SliceEngine::SliceEngine(const SliceEngineConfig& config) : config_(config) {
    // Initialize algorithm instances
    mesh_intersector_ = std::make_unique<geometry::MeshPlaneIntersector>();
    perimeter_generator_ = std::make_unique<algorithms::ProfessionalPerimeterGenerator>();
    infill_generator_ = std::make_unique<algorithms::AdvancedInfillGenerator>();
    adaptive_layer_generator_ = std::make_unique<algorithms::AdaptiveLayerGenerator>();

    // Setup optimizations
    if (config_.use_parallel_processing) {
        setup_parallel_processing();
    }

    if (config_.enable_gpu_acceleration) {
        setup_gpu_acceleration();
    }

    log_info("SliceEngine initialized successfully");
}

SliceEngine::~SliceEngine() {
    // Clean up worker threads
    stop_workers_ = true;
    for (auto& thread : worker_threads_) {
        if (thread.joinable()) {
            thread.join();
        }
    }
    worker_threads_.clear();

    // Clean up algorithm instances
    mesh_intersector_.reset();
    perimeter_generator_.reset();
    infill_generator_.reset();
    adaptive_layer_generator_.reset();

    log_info("SliceEngine destroyed successfully");
}

SliceResult SliceEngine::slice_mesh(const geometry::Mesh& mesh,
                                   const config::PrintConfig& print_config) {
    start_performance_timer();
    update_progress(0.0, "Starting slicing operation");

    SliceResult result;

    try {
        // Validate inputs
        if (!validate_mesh(mesh)) {
            result.error_message = "Invalid mesh provided";
            return result;
        }

        if (!validate_config(print_config)) {
            result.error_message = "Invalid print configuration";
            return result;
        }

        update_progress(0.05, "Generating layer heights");

        // Stage 1: Generate layer heights
        std::vector<double> layer_heights = generate_layer_heights(mesh, print_config);
        if (layer_heights.empty()) {
            result.error_message = "Failed to generate layer heights";
            return result;
        }

        update_progress(0.15, "Generating raw layer data");

        // Stage 2: Generate raw layers with intersections
        std::vector<SliceLayer> raw_layers = generate_raw_layers(mesh, layer_heights, print_config);
        if (raw_layers.empty()) {
            result.error_message = "Failed to generate raw layers";
            return result;
        }

        update_progress(0.35, "Processing layer contours");

        // Stage 3: Process layer contours
        std::vector<SliceLayer> processed_layers = process_layer_contours(raw_layers, print_config);

        update_progress(0.50, "Generating toolpaths");

        // Stage 4: Generate toolpaths
        std::vector<SliceLayer> toolpath_layers = generate_toolpaths(processed_layers, print_config);

        update_progress(0.70, "Generating support structures");

        // Stage 5: Generate support structures
        std::vector<SliceLayer> final_layers = generate_supports(toolpath_layers, print_config);

        update_progress(0.90, "Finalizing slice result");

        // Stage 6: Finalize result
        result.layers = final_layers;
        result.total_layers = final_layers.size();
        result.total_height = layer_heights.back();
        result.success = true;

        // Calculate final statistics
        calculate_result_statistics(result, print_config);

        update_progress(1.0, "Slicing completed successfully");

    } catch (const std::exception& e) {
        result.error_message = std::string("Exception during slicing: ") + e.what();
        log_error(result.error_message);
    }

    result.slicing_time = get_elapsed_time();
    return result;
}

std::vector<double> SliceEngine::generate_layer_heights(const geometry::Mesh& mesh,
                                                       const config::PrintConfig& config) {
    auto start_time = std::chrono::high_resolution_clock::now();

    std::vector<double> layer_heights;

    if (config.adaptive_layer_heights) {
        // Use adaptive layer generation
        LayerSystem layer_system;
        LayerGenResult layer_result = layer_system.generate_adaptive_layers(mesh, config);
        layer_heights = layer_system.extract_z_heights(layer_result.layer_heights);
    } else {
        // Use uniform layer generation
        double current_height = config.first_layer_height;
        const double layer_height = config.layer_height;

        layer_heights.push_back(0.0); // First layer at Z=0

        while (current_height < mesh.get_bounding_box().size().z) {
            layer_heights.push_back(current_height);
            current_height += layer_height;
        }
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
    performance_stats_.total_slicing_time += duration.count() / 1000.0;

    return layer_heights;
}

std::vector<SliceLayer> SliceEngine::generate_raw_layers(const geometry::Mesh& mesh,
                                                        const std::vector<double>& layer_heights,
                                                        const config::PrintConfig& config) {
    auto start_time = std::chrono::high_resolution_clock::now();

    std::vector<SliceLayer> layers;
    layers.reserve(layer_heights.size());

    // Configure mesh intersection parameters
    geometry::IntersectionParameters intersection_params;
    intersection_params.z_height = 0.0;
    intersection_params.use_spatial_acceleration = config_.use_parallel_processing;
    intersection_params.parallel_processing = config_.use_parallel_processing;
    intersection_params.max_threads = config_.max_threads;

    // Build spatial index for performance
    if (config_.use_parallel_processing) {
        mesh_intersector_->build_spatial_index(mesh, intersection_params);
    }

    // Generate layers in parallel if enabled
    if (config_.use_parallel_processing && layer_heights.size() > 10) {
        layers = generate_layers_parallel(mesh, layer_heights, config);
    } else {
        // Sequential generation
        for (size_t i = 0; i < layer_heights.size(); ++i) {
            SliceLayer layer = generate_single_layer(mesh, layer_heights[i],
                                                   (i == 0) ? config.first_layer_height : config.layer_height,
                                                   static_cast<int>(i), config);
            layers.push_back(layer);

            // Update progress
            if (i % 10 == 0) {
                double progress = 0.05 + (0.10 * (static_cast<double>(i) / layer_heights.size()));
                update_progress(progress, "Generating raw layers: " + std::to_string(i) + "/" + std::to_string(layer_heights.size()));
            }
        }
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
    performance_stats_.intersection_time += duration.count() / 1000.0;
    performance_stats_.total_layers_generated += layers.size();

    return layers;
}

std::vector<SliceLayer> SliceEngine::process_layer_contours(std::vector<SliceLayer>& raw_layers,
                                                           const config::PrintConfig& config) {
    auto start_time = std::chrono::high_resolution_clock::now();

    std::vector<SliceLayer> processed_layers;
    processed_layers.reserve(raw_layers.size());

    for (size_t i = 0; i < raw_layers.size(); ++i) {
        SliceLayer& layer = raw_layers[i];

        // Validate and clean up contours
        validate_layer_integrity(layer);

        // Calculate layer statistics
        calculate_layer_statistics(layer);

        processed_layers.push_back(layer);

        // Update progress periodically
        if (i % 10 == 0) {
            double progress = 0.15 + (0.20 * (static_cast<double>(i) / raw_layers.size()));
            update_progress(progress, "Processing layer contours: " + std::to_string(i) + "/" + std::to_string(raw_layers.size()));
        }
    }

    // Optimize layer order
    optimize_layer_order(processed_layers);

    auto end_time = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
    performance_stats_.perimeter_time += duration.count() / 1000.0;

    return processed_layers;
}

std::vector<SliceLayer> SliceEngine::generate_toolpaths(std::vector<SliceLayer>& processed_layers,
                                                         const config::PrintConfig& config) {
    auto start_time = std::chrono::high_resolution_clock::now();

    std::vector<SliceLayer> toolpath_layers;
    toolpath_layers.reserve(processed_layers.size());

    for (size_t i = 0; i < processed_layers.size(); ++i) {
        SliceLayer& layer = processed_layers[i];

        // Generate perimeters
        layer.perimeters = generate_layer_perimeters(layer.raw_contours, layer, config);

        // Generate infill areas
        layer.infill_areas = generate_layer_infill(layer.perimeters, layer, config);

        // Update progress periodically
        if (i % 10 == 0) {
            double progress = 0.35 + (0.35 * (static_cast<double>(i) / processed_layers.size()));
            update_progress(progress, "Generating toolpaths: " + std::to_string(i) + "/" + std::to_string(processed_layers.size()));
        }

        toolpath_layers.push_back(layer);
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
    performance_stats_.infill_time += duration.count() / 1000.0;

    return toolpath_layers;
}

std::vector<SliceLayer> SliceEngine::generate_supports(std::vector<SliceLayer>& toolpath_layers,
                                                      const config::PrintConfig& config) {
    auto start_time = std::chrono::high_resolution_clock::now();

    std::vector<SliceLayer> final_layers = toolpath_layers;

    if (config.enable_support || config.enable_support_generation) {
        for (size_t i = 0; i < final_layers.size(); ++i) {
            SliceLayer& layer = final_layers[i];

            // Generate support areas
            layer.support_areas = generate_layer_supports(layer, final_layers, config);

            // Check if layer has support
            layer.has_support = !layer.support_areas.empty();

            // Update progress periodically
            if (i % 10 == 0) {
                double progress = 0.70 + (0.20 * (static_cast<double>(i) / final_layers.size()));
                update_progress(progress, "Generating supports: " + std::to_string(i) + "/" + std::to_string(final_layers.size()));
            }
        }
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
    performance_stats_.support_time += duration.count() / 1000.0;

    return final_layers;
}

SliceLayer SliceEngine::generate_single_layer(const geometry::Mesh& mesh,
                                            double z_height,
                                            double layer_height,
                                            int layer_index,
                                            const config::PrintConfig& config) {
    SliceLayer layer(z_height, layer_height, layer_index);
    layer.is_first_layer = (layer_index == 0);

    // Perform mesh-plane intersection
    geometry::IntersectionParameters params;
    params.z_height = z_height;
    params.use_spatial_acceleration = config_.use_parallel_processing;
    params.parallel_processing = config_.use_parallel_processing;
    params.max_threads = config_.max_threads;

    geometry::SliceIntersectionResult intersection_result = mesh_intersector_->intersect_mesh(mesh, z_height, params);

    // Extract contours from intersection result
    layer.raw_contours = intersection_result.extracted_contours;

    // Adjust first layer settings
    if (layer.is_first_layer) {
        layer.adjusted_line_width = config.line_width * 1.2; // Slightly wider first layer
        layer.adjusted_speed_factor = config.first_layer_speed / config.print_speed;
    }

    return layer;
}

geometry::Polygons SliceEngine::generate_layer_perimeters(const geometry::Polygons& contours,
                                                         const SliceLayer& layer,
                                                         const config::PrintConfig& config) {
    if (contours.empty()) {
        return geometry::Polygons();
    }

    // Configure perimeter generator
    algorithms::PerimeterGenConfig perimeter_config;
    perimeter_config.external_perimeter_count = 1;
    perimeter_config.internal_perimeter_count = config.perimeter_count - 1;
    perimeter_config.external_perimeter_width = layer.adjusted_line_width;
    perimeter_config.internal_perimeter_width = layer.adjusted_line_width;
    perimeter_config.use_parallel_processing = config_.use_parallel_processing;
    perimeter_config.max_threads = config_.max_threads;

    perimeter_generator_->set_config(perimeter_config);

    // Generate perimeters
    algorithms::PerimeterResult perimeter_result = perimeter_generator_->generate_perimeters(contours);

    // Combine all perimeters
    geometry::Polygons all_perimeters;
    for (const auto& perimeter_set : perimeter_result.all_perimeters) {
        all_perimeters.insert(all_perimeters.end(), perimeter_set.begin(), perimeter_set.end());
    }

    return all_perimeters;
}

geometry::Polygons SliceEngine::generate_layer_infill(const geometry::Polygons& boundaries,
                                                     const SliceLayer& layer,
                                                     const config::PrintConfig& config) {
    if (boundaries.empty() || config.infill_density <= 0.01) {
        return geometry::Polygons();
    }

    // Configure infill generator
    algorithms::InfillGenConfig infill_config;
    infill_config.density = config.infill_density;
    infill_config.line_width = layer.adjusted_line_width;
    infill_config.layer_height = layer.layer_height;
    infill_config.use_parallel_processing = config_.use_parallel_processing;
    infill_config.max_threads = config_.max_threads;

    // Set infill pattern
    std::string pattern = config.infill_pattern;
    if (pattern == "grid") {
        infill_config.pattern = algorithms::InfillPattern::GRID;
    } else if (pattern == "honeycomb") {
        infill_config.pattern = algorithms::InfillPattern::HONEYCOMB;
    } else if (pattern == "gyroid") {
        infill_config.pattern = algorithms::InfillPattern::GYROID;
    } else {
        infill_config.pattern = algorithms::InfillPattern::LINES;
    }

    infill_generator_->set_config(infill_config);

    // Generate infill
    algorithms::InfillResult infill_result = infill_generator_->generate_infill(boundaries, layer.z_height);

    // Convert infill segments to polygons
    geometry::Polygons infill_polygons;
    for (const auto& segments : infill_result.infill_segments) {
        // Convert line segments to polygon representation
        for (const auto& segment : segments) {
            geometry::Polygon polygon;
            polygon.push_back(segment.start);
            polygon.push_back(segment.end);
            infill_polygons.push_back(polygon);
        }
    }

    return infill_polygons;
}

geometry::Polygons SliceEngine::generate_layer_supports(const SliceLayer& layer,
                                                       const std::vector<SliceLayer>& all_layers,
                                                       const config::PrintConfig& config) {
    // Simple support generation placeholder
    // In a full implementation, this would use the SupportGenerator class
    geometry::Polygons support_areas;

    // For now, return empty supports
    return support_areas;
}

void SliceEngine::calculate_result_statistics(SliceResult& result, const config::PrintConfig& config) {
    result.total_print_time = 0.0;
    result.total_material_usage = 0.0;

    for (const auto& layer : result.layers) {
        result.total_print_time += layer.estimated_print_time;
        result.total_material_usage += layer.estimated_material_usage;
    }

    // Calculate time distribution
    result.intersection_time = performance_stats_.intersection_time;
    result.perimeter_time = performance_stats_.perimeter_time;
    result.infill_time = performance_stats_.infill_time;
    result.support_time = performance_stats_.support_time;

    // Simple quality scoring
    result.geometric_accuracy = 0.95; // Placeholder
    result.path_quality_score = 0.90;  // Placeholder
    result.support_efficiency = 0.85; // Placeholder
}

bool SliceEngine::validate_mesh(const geometry::Mesh& mesh) const {
    if (mesh.triangles.empty()) {
        log_error("Mesh has no triangles");
        return false;
    }

    if (!mesh.get_bounding_box().is_valid) {
        log_error("Mesh has invalid bounding box");
        return false;
    }

    return true;
}

bool SliceEngine::validate_config(const config::PrintConfig& config) const {
    if (config.layer_height <= 0.0) {
        log_error("Layer height must be positive");
        return false;
    }

    if (config.nozzle_diameter <= 0.0) {
        log_error("Nozzle diameter must be positive");
        return false;
    }

    if (config.infill_density < 0.0 || config.infill_density > 1.0) {
        log_error("Infill density must be between 0.0 and 1.0");
        return false;
    }

    return true;
}

void SliceEngine::validate_layer_integrity(SliceLayer& layer) const {
    // Remove degenerate polygons
    auto it = layer.raw_contours.begin();
    while (it != layer.raw_contours.end()) {
        if (it->size() < 3) {
            it = layer.raw_contours.erase(it);
        } else {
            ++it;
        }
    }
}

void SliceEngine::calculate_layer_statistics(SliceLayer& layer) const {
    // Calculate contour area
    layer.contour_area = 0.0;
    for (const auto& contour : layer.raw_contours) {
        if (contour.size() >= 3) {
            // Simple area calculation for polygons
            double area = 0.0;
            for (size_t i = 0; i < contour.size(); ++i) {
                size_t j = (i + 1) % contour.size();
                area += contour[i].x * contour[j].y;
                area -= contour[j].x * contour[i].y;
            }
            layer.contour_area += std::abs(area) * 0.5;
        }
    }

    // Estimate print time (simplified)
    double perimeter_length = 0.0;
    for (const auto& contour : layer.raw_contours) {
        for (size_t i = 0; i < contour.size(); ++i) {
            size_t j = (i + 1) % contour.size();
            double dx = contour[j].x - contour[i].x;
            double dy = contour[j].y - contour[i].y;
            perimeter_length += std::sqrt(dx*dx + dy*dy);
        }
    }

    // Simple time estimation
    double avg_speed = layer.is_first_layer ? 25.0 : 50.0; // mm/s
    layer.estimated_print_time = perimeter_length / avg_speed;

    // Estimate material usage
    double extrusion_volume = layer.contour_area * layer.layer_height;
    layer.estimated_material_usage = extrusion_volume; // mm³
}

void SliceEngine::optimize_layer_order(std::vector<SliceLayer>& layers) {
    // Placeholder for layer order optimization
    // Could reorganize layers for better print quality or speed
}

void SliceEngine::update_progress(double progress, const std::string& stage) {
    if (progress_callback_ && config_.enable_progress_tracking) {
        progress_callback_(progress, stage);
    }
}

void SliceEngine::start_performance_timer() {
    start_time_ = std::chrono::high_resolution_clock::now();
}

double SliceEngine::get_elapsed_time() const {
    auto current_time = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(current_time - start_time_);
    return duration.count() / 1000.0;
}

void SliceEngine::setup_parallel_processing() {
    // Placeholder for parallel processing setup
    // Would initialize thread pool and worker threads
}

void SliceEngine::setup_gpu_acceleration() {
    // Placeholder for GPU acceleration setup
    // Would initialize OpenCL or CUDA contexts
}

void SliceEngine::optimize_memory_for_large_mesh(const geometry::Mesh& mesh) {
    // Placeholder for memory optimization
    // Would implement streaming and memory pooling
}

std::vector<SliceLayer> SliceEngine::generate_layers_parallel(const geometry::Mesh& mesh,
                                                             const std::vector<double>& layer_heights,
                                                             const config::PrintConfig& config) {
    // Placeholder for parallel layer generation
    // Would use thread pool to generate layers concurrently
    return generate_raw_layers(mesh, layer_heights, config); // Fallback to sequential
}

void SliceEngine::log_error(const std::string& message) const {
    if (config_.enable_detailed_logging) {
        // Would use logging system
        // log_error("SliceEngine: " + message);
    }
}

void SliceEngine::log_info(const std::string& message) const {
    if (config_.enable_detailed_logging) {
        // Would use logging system
        // log_info("SliceEngine: " + message);
    }
}

void SliceEngine::log_debug(const std::string& message) const {
    if (config_.enable_debug_output) {
        // Would use logging system
        // log_debug("SliceEngine: " + message);
    }
}

// Factory functions
SliceEngineConfig create_quality_slice_config() {
    SliceEngineConfig config;
    config.geometric_tolerance = 1e-7;
    config.min_feature_size = 0.05;
    config.enable_quality_validation = true;
    config.use_parallel_processing = true;
    config.max_threads = 8;
    return config;
}

SliceEngineConfig create_speed_slice_config() {
    SliceEngineConfig config;
    config.geometric_tolerance = 1e-5;
    config.min_feature_size = 0.2;
    config.enable_quality_validation = false;
    config.use_parallel_processing = true;
    config.max_threads = 4;
    return config;
}

SliceEngineConfig create_balanced_slice_config() {
    SliceEngineConfig config;
    config.geometric_tolerance = 1e-6;
    config.min_feature_size = 0.1;
    config.enable_quality_validation = true;
    config.use_parallel_processing = true;
    config.max_threads = 4;
    return config;
}

SliceEngineConfig create_memory_optimized_config() {
    SliceEngineConfig config;
    config.max_memory_usage_mb = 1024;
    config.enable_memory_optimization = true;
    config.use_parallel_processing = false;
    return config;
}

// Utility functions
double estimate_slice_time(const geometry::Mesh& mesh, const config::PrintConfig& config) {
    // Simplified estimation based on triangle count and layers
    size_t triangle_count = mesh.triangles.size();
    double height = mesh.get_bounding_box().size().z;
    int layer_count = static_cast<int>(height / config.layer_height) + 1;

    double base_time = triangle_count * 0.0001; // Base processing time
    double layer_time = layer_count * 0.01;    // Layer processing time
    double optimization_time = config.enable_ai_optimization ? 5.0 : 0.0;

    return base_time + layer_time + optimization_time;
}

size_t estimate_layer_count(const geometry::Mesh& mesh, const config::PrintConfig& config) {
    double height = mesh.get_bounding_box().size().z;
    return static_cast<size_t>(height / config.layer_height) + 1;
}

double estimate_memory_usage(const geometry::Mesh& mesh, const config::PrintConfig& config) {
    size_t triangle_count = mesh.triangles.size();
    size_t layer_count = estimate_layer_count(mesh, config);

    // Estimate memory usage in MB
    double triangle_memory = triangle_count * sizeof(geometry::Triangle) / (1024.0 * 1024.0);
    double layer_memory = layer_count * 1024 * sizeof(geometry::Point2D) / (1024.0 * 1024.0);

    return triangle_memory + layer_memory + 10.0; // Add 10MB overhead
}

bool validate_slice_config(const SliceEngineConfig& config) {
    if (config.max_threads <= 0 || config.max_threads > 32) {
        return false;
    }

    if (config.max_memory_usage_mb <= 0 || config.max_memory_usage_mb > 16384) {
        return false;
    }

    if (config.geometric_tolerance <= 0.0 || config.geometric_tolerance > 1.0) {
        return false;
    }

    return true;
}

} // namespace engine
} // namespace turbo_snail