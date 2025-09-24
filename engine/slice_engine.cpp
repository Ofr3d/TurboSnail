/**
 * @file slice_engine.cpp
 * @brief Implementation of Core Slicing Engine
 */

#include "slice_engine.hpp"
#include "layer_system.hpp"
#include "slicing/mesh_plane_intersection.hpp"
#include "algorithms/professional_perimeter_generator.hpp"
#include "algorithms/advanced_infill_generator.hpp"
#include "algorithms/adaptive_layer_generator.hpp"
#include "algorithms/vase_mode_generator.hpp"
#include "toolpath/support_generator.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"
#include <algorithm>
#include <chrono>
#include <thread>
#include <mutex>
#include <atomic>
#include <iostream>
#include <sstream>
#include <stdexcept>

namespace turbo_snail {
namespace engine {

SliceEngine::SliceEngine(const SliceEngineConfig& config) : config_(config) {
    // Initialize algorithm instances
    mesh_intersector_ = std::make_unique<geometry::MeshPlaneIntersector>();
    perimeter_generator_ = std::make_unique<algorithms::ProfessionalPerimeterGenerator>();
    infill_generator_ = std::make_unique<algorithms::AdvancedInfillGenerator>();
    adaptive_layer_generator_ = std::make_unique<algorithms::AdaptiveLayerGenerator>();
    vase_mode_generator_ = std::make_unique<algorithms::VaseModeGenerator>();
    ironing_generator_ = std::make_unique<algorithms::IroningGenerator>();
    // Note: support_generator_ requires spatial accelerator, initialized later when mesh is available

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
    vase_mode_generator_.reset();
    ironing_generator_.reset();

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

        // Check if Vase Mode is enabled
        if (print_config.enable_vase_mode) {
            // For now, skip vase mode and continue with normal slicing
            // return slice_mesh_vase_mode(mesh, print_config);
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

        update_progress(0.80, "Applying ironing surface finishing");

        // Stage 6: Apply ironing surface finishing if enabled
        if (print_config.enable_ironing) {
            final_layers = apply_ironing_to_slice_layers(final_layers, print_config);
        }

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

    // For now, always use uniform layer generation
  // TODO: Implement proper adaptive layer generation
  layer_heights = generate_uniform_layer_heights(mesh, config);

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
    // Note: Using simplified intersection for now
    bool use_spatial_acceleration = config_.use_parallel_processing;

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

    // Perform simplified mesh-plane intersection
    // Note: Using basic intersection for now, will enhance later
    layer.raw_contours = intersect_mesh_at_height_simple(mesh, z_height);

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
    geometry::Polygons support_areas;

    // Basic support generation - only generate if supports are enabled
    if (!config.enable_support && !config.enable_support_generation) {
        return support_areas;
    }

    // Simple overhang detection: compare current layer with layer below
    if (layer.layer_index == 0) {
        return support_areas; // No supports needed for first layer
    }

    // Get the layer below for comparison
    const SliceLayer& layer_below = all_layers[layer.layer_index - 1];

    // Generate support areas where current layer extends beyond layer below
    for (const auto& current_contour : layer.raw_contours) {
        if (current_contour.size() < 3) continue;

        // Check if this contour has overhangs
        bool needs_support = false;
        double max_overhang_distance = 0.0;

        // Simple overhang detection: check if current contour extends significantly
        // beyond the layer below contours
        for (const auto& point : current_contour) {
            bool supported = false;

            // Check if point is within any contour of the layer below
            for (const auto& below_contour : layer_below.raw_contours) {
                if (below_contour.size() < 3) continue;

                // Simple point-in-polygon test (ray casting)
                bool inside = false;
                for (size_t i = 0, j = below_contour.size() - 1; i < below_contour.size(); j = i++) {
                    if (((below_contour[i].y > point.y) != (below_contour[j].y > point.y)) &&
                        (point.x < (below_contour[j].x - below_contour[i].x) * (point.y - below_contour[i].y) /
                         (below_contour[j].y - below_contour[i].y) + below_contour[i].x)) {
                        inside = !inside;
                    }
                }

                if (inside) {
                    supported = true;
                    break;
                }
            }

            if (!supported) {
                needs_support = true;
                // Calculate distance to nearest supported point
                double min_distance = std::numeric_limits<double>::max();
                for (const auto& below_contour : layer_below.raw_contours) {
                    for (const auto& below_point : below_contour) {
                        double distance = point.distance_to(below_point);
                        min_distance = std::min(min_distance, distance);
                    }
                }
                max_overhang_distance = std::max(max_overhang_distance, min_distance);
            }
        }

        // Generate support if significant overhang detected
        if (needs_support && max_overhang_distance > config.support_distance) {
            // Create support area by expanding the overhanging region slightly
            geometry::Polygon support_polygon;
            double support_expansion = config.nozzle_diameter * 2.0; // 2 nozzle diameters expansion

            // Calculate centroid of overhanging contour
            geometry::Point2D centroid(0, 0);
            for (const auto& point : current_contour) {
                centroid.x += point.x;
                centroid.y += point.y;
            }
            centroid.x /= current_contour.size();
            centroid.y /= current_contour.size();

            // Create expanded support polygon
            for (const auto& point : current_contour) {
                geometry::Point2D direction = point - centroid;
                double length = direction.length();
                if (length > 1e-6) {
                    direction = direction.normalized();
                    geometry::Point2D support_point = point + direction * support_expansion;
                    support_polygon.push_back(support_point);
                } else {
                    support_polygon.push_back(point);
                }
            }

            if (support_polygon.size() >= 3) {
                support_areas.push_back(support_polygon);
            }
        }
    }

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

// Uniform layer height generation
std::vector<double> SliceEngine::generate_uniform_layer_heights(const geometry::Mesh& mesh, const config::PrintConfig& config) {
    std::vector<double> layer_heights;

    double current_height = config.first_layer_height;
    const double layer_height = config.layer_height;

    layer_heights.push_back(0.0); // First layer at Z=0

    while (current_height < mesh.get_bounding_box().size().z) {
        layer_heights.push_back(current_height);
        current_height += layer_height;
    }

    return layer_heights;
}

// Simple mesh-plane intersection implementation
geometry::Polygons SliceEngine::intersect_mesh_at_height_simple(const geometry::Mesh& mesh, double z_height) {
    geometry::Polygons contours;

    // Simple triangle-plane intersection
    for (const auto& triangle : mesh.triangles) {
        // Check if triangle intersects with z_height plane
        double min_z = std::min(std::min(triangle.vertices[0].z, triangle.vertices[1].z), triangle.vertices[2].z);
        double max_z = std::max(std::max(triangle.vertices[0].z, triangle.vertices[1].z), triangle.vertices[2].z);

        if (z_height >= min_z && z_height <= max_z) {
            // Triangle intersects the plane - calculate intersection
            geometry::Polygon intersection = intersect_triangle_with_plane(triangle, z_height);
            if (intersection.size() >= 2) {
                contours.push_back(intersection);
            }
        }
    }

    return contours;
}

// Triangle-plane intersection
geometry::Polygon SliceEngine::intersect_triangle_with_plane(const geometry::Triangle& triangle, double z_height) {
    geometry::Polygon intersection;

    // Check each edge of the triangle for intersection with the plane
    std::vector<geometry::Point2D> intersection_points;

    for (int i = 0; i < 3; ++i) {
        int j = (i + 1) % 3;
        const geometry::Point3D& v1 = triangle.vertices[i];
        const geometry::Point3D& v2 = triangle.vertices[j];

        // Check if edge crosses the plane
        if ((v1.z <= z_height && v2.z >= z_height) || (v1.z >= z_height && v2.z <= z_height)) {
            if (std::abs(v1.z - v2.z) > 1e-10) { // Avoid division by zero
                // Calculate intersection point
                double t = (z_height - v1.z) / (v2.z - v1.z);
                geometry::Point3D intersection_3d = v1 + (v2 - v1) * t;
                intersection_points.push_back(geometry::Point2D(intersection_3d.x, intersection_3d.y));
            }
        }
    }

    return intersection_points;
}

// Vase Mode Implementation
SliceResult SliceEngine::slice_mesh_vase_mode(const geometry::Mesh& mesh,
                                              const config::PrintConfig& print_config) {
    start_performance_timer();
    update_progress(0.0, "Starting Vase Mode slicing");

    SliceResult result;

    try {
        // Validate mesh compatibility for Vase Mode
        if (!validate_vase_mode_compatibility(mesh, print_config)) {
            result.error_message = "Mesh is not suitable for Vase Mode printing";
            return result;
        }

        // Configure Vase Mode generator
        algorithms::VaseModeGenerator::VaseModeConfig vase_config;
        vase_config.base_height = print_config.vase_mode_base_height;
        vase_config.layer_height = print_config.vase_mode_layer_height;
        vase_config.thickness = print_config.vase_mode_thickness;
        vase_config.smooth_spiral = print_config.vase_mode_smooth_spiral;
        vase_config.acceleration_factor = print_config.vase_mode_acceleration_factor;
        vase_config.nozzle_diameter = print_config.nozzle_diameter;

        update_progress(0.2, "Generating Vase Mode toolpaths");

        // Generate Vase Mode toolpaths
        auto mesh_shared = std::make_shared<geometry::Mesh>(mesh);
        std::vector<LayerToolpath> vase_toolpaths = vase_mode_generator_->generate_vase_toolpaths(mesh_shared, vase_config);

        if (vase_toolpaths.empty()) {
            result.error_message = "Failed to generate Vase Mode toolpaths";
            return result;
        }

        update_progress(0.8, "Converting Vase Mode toolpaths to SliceLayers");

        // Convert LayerToolpaths to SliceLayers
        for (size_t i = 0; i < vase_toolpaths.size(); ++i) {
            const auto& toolpath = vase_toolpaths[i];

            SliceLayer layer(toolpath.z_height, toolpath.layer_height, static_cast<int>(i));

            // Convert toolpath segments to SliceLayer format
            for (const auto& segment : toolpath.segments) {
                if (segment.type == geometry::ToolpathType::SPIRAL ||
                    segment.type == geometry::ToolpathType::PERIMETER) {

                    // Add to perimeter toolpaths
                    geometry::ToolPath path;
                    path.points.push_back(segment.start);
                    path.points.push_back(segment.end);
                    path.type = (segment.type == geometry::ToolpathType::SPIRAL) ?
                                geometry::ToolPathType::SPIRAL : geometry::ToolPathType::PERIMETER;
                    path.speed = segment.speed;

                    layer.perimeter_toolpaths.push_back(path);
                }
            }

            // Calculate layer statistics
            calculate_layer_statistics(layer);

            result.layers.push_back(layer);
        }

        update_progress(0.9, "Finalizing Vase Mode result");

        // Set result properties
        result.total_layers = result.layers.size();
        result.total_height = mesh.get_bounding_box().size().z;
        result.success = true;

        // Calculate final statistics
        calculate_result_statistics(result, print_config);

        update_progress(1.0, "Vase Mode slicing completed successfully");

    } catch (const std::exception& e) {
        result.error_message = std::string("Exception during Vase Mode slicing: ") + e.what();
        log_error(result.error_message);
    }

    result.slicing_time = get_elapsed_time();
    return result;
}

bool SliceEngine::validate_vase_mode_compatibility(const geometry::Mesh& mesh,
                                                  const config::PrintConfig& config) const {
    // Basic mesh validation
    if (!validate_mesh(mesh)) {
        return false;
    }

    // Check if mesh is roughly vase-shaped
    auto bbox = mesh.get_bounding_box();
    double height = bbox.size().z;
    double base_width = std::max(bbox.size().x, bbox.size().y);

    // Should have reasonable height-to-width ratio for vase mode
    if (height < base_width * 0.2) {
        log_error("Mesh is too flat for Vase Mode");
        return false;
    }

    // Check if mesh is manifold (watertight)
    // This is a simplified check - in practice, you'd want more thorough manifold validation
    if (mesh.triangles.empty()) {
        log_error("Mesh has no triangles for Vase Mode");
        return false;
    }

    return true;
}

std::vector<SliceLayer> SliceEngine::apply_ironing_to_slice_layers(
    const std::vector<SliceLayer>& layers,
    const config::PrintConfig& print_config) {

    if (!print_config.enable_ironing) {
        return layers;
    }

    // Configure ironing generator
    algorithms::IroningGenerator::IroningConfig ironing_config;
    ironing_config.spacing = print_config.ironing_spacing;
    ironing_config.speed = print_config.ironing_speed;
    ironing_config.flow = print_config.ironing_flow;
    ironing_config.top_layers = print_config.ironing_top_layers;
    ironing_config.inset = print_config.ironing_inset;
    ironing_config.overhangs_only = print_config.ironing_overhangs_only;
    ironing_config.all_top_surfaces = print_config.ironing_all_top_surfaces;
    ironing_config.nozzle_diameter = print_config.nozzle_diameter;
    ironing_config.layer_height = print_config.layer_height;

    // Generate ironing toolpaths
    std::vector<geometry::LayerToolpath> ironing_toolpaths =
        ironing_generator_->generate_ironing_toolpaths(layers, ironing_config);

    if (ironing_toolpaths.empty()) {
        return layers;
    }

    // Convert SliceLayers to geometry::LayerToolpath format for processing
    std::vector<geometry::LayerToolpath> geometry_layers;
    for (const auto& layer : layers) {
        geometry::LayerToolpath geom_layer(layer.z_height, layer.layer_height, layer.layer_index);

        // Convert SliceLayer segments to geometry::ToolpathSegment format
        for (const auto& perimeter_path : layer.perimeter_toolpaths) {
            for (size_t i = 0; i < perimeter_path.points.size() - 1; ++i) {
                geometry::ToolpathSegment segment(
                    perimeter_path.points[i],
                    perimeter_path.points[i + 1],
                    geometry::ToolpathType::PERIMETER,
                    print_config.line_width,
                    layer.layer_height,
                    print_config.perimeter_speed
                );
                segment.layer_index = layer.layer_index;
                geom_layer.segments.push_back(segment);
            }
        }

        geometry_layers.push_back(geom_layer);
    }

    // Apply ironing
    std::vector<geometry::LayerToolpath> ironed_geometry_layers =
        ironing_generator_->generate_ironing_toolpaths(geometry_layers, ironing_config);

    // Convert back to SliceLayer format
    std::vector<SliceLayer> final_layers = layers;

    for (const auto& ironed_layer : ironed_geometry_layers) {
        if (ironed_layer.layer_index >= 0 && ironed_layer.layer_index < final_layers.size()) {
            SliceLayer& target_layer = final_layers[ironed_layer.layer_index];

            // Convert ironing segments to ToolPath format
            geometry::ToolPath ironing_path;
            ironing_path.type = geometry::ToolPathType::CUSTOM;
            ironing_path.speed = print_config.ironing_speed;

            for (const auto& segment : ironed_layer.segments) {
                ironing_path.points.push_back(segment.start);
                // Add the end point of the segment
                if (!ironing_path.points.empty() && ironing_path.points.back() != segment.end) {
                    ironing_path.points.push_back(segment.end);
                }
            }

            if (!ironing_path.points.empty()) {
                target_layer.perimeter_toolpaths.push_back(ironing_path);
            }
        }
    }

    return final_layers;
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