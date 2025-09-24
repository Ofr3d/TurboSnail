/**
 * @file layer_generator.cpp
 * @brief Implementation of Layer Generation System
 */

#include "layer_generator.hpp"
#include "../utils/logging.hpp"
#include "../utils/memory_monitor.hpp"
#include "../utils/performance_timer.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <limits>
#include <thread>
#include <atomic>
#include <unordered_set>
#include <queue>
#include <numeric>

namespace turbo_snail {
namespace geometry {

LayerGenerator::LayerGenerator() {
    // Initialize with default settings
    contour_cache_.max_cache_size = 100;
}

LayerGenerator::~LayerGenerator() {
    clear_cache();
}

LayerGenerationResult LayerGenerator::generate_layers(const Mesh& mesh,
                                                     const LayerGenerationParameters& params) {
    auto start_time = std::chrono::high_resolution_clock::now();
    LayerGenerationResult result;

    if (mesh.triangles.empty()) {
        return result;
    }

    update_progress(0.0);

    // Calculate layer heights
    std::vector<double> z_heights;
    if (params.variable_layer_height) {
        z_heights = calculate_adaptive_layer_heights(mesh, params);
    } else {
        z_heights = calculate_layer_heights(mesh, params);
    }

    if (z_heights.empty()) {
        utils::Logger::instance().error("🚫 No valid layer heights calculated");
        return result;
    }

    update_progress(0.1);

    // Generate intersections using mesh-plane intersector
    utils::PerformanceTimer intersection_timer("Layer Generation - Mesh Intersections");

    MeshPlaneIntersector intersector;
    IntersectionParameters intersection_params;
    intersection_params.use_spatial_acceleration = true;
    intersection_params.parallel_processing = params.parallel_processing;
    intersection_params.max_threads = params.max_threads;
    intersection_params.tolerance = params.tolerance;

    std::vector<SliceIntersectionResult> intersections =
        slice_mesh_at_heights(mesh, z_heights);

    intersection_timer.stop();
    result.intersection_time = intersection_timer.elapsed_seconds();

    update_progress(0.4);

    // Process intersections into layers
    utils::PerformanceTimer processing_timer("Layer Generation - Contour Processing");

    result = generate_layers_from_intersections(intersections, z_heights, params);

    processing_timer.stop();
    result.contour_processing_time = processing_timer.elapsed_seconds();

    // Calculate final statistics
    auto end_time = std::chrono::high_resolution_clock::now();
    result.total_processing_time = std::chrono::duration<double>(end_time - start_time).count();
    result.layer_assembly_time = result.total_processing_time - result.intersection_time - result.contour_processing_time;

    if (!result.layers.empty()) {
        result.total_layers = static_cast<double>(result.layers.size());
        result.total_height = result.layers.back().z_height + params.layer_height;
        result.average_layer_time = result.total_processing_time / result.total_layers;
    }

    update_progress(1.0);

    return result;
}

LayerGenerationResult LayerGenerator::generate_layers_at_heights(const Mesh& mesh,
                                                               const std::vector<double>& z_heights,
                                                               const LayerGenerationParameters& params) {
    // Generate intersections at specified heights
    MeshPlaneIntersector intersector;
    IntersectionParameters intersection_params;
    intersection_params.use_spatial_acceleration = true;
    intersection_params.parallel_processing = params.parallel_processing;
    intersection_params.max_threads = params.max_threads;
    intersection_params.tolerance = params.tolerance;

    std::vector<SliceIntersectionResult> intersections;
    intersections.reserve(z_heights.size());

    for (double z_height : z_heights) {
        auto intersection = intersector.intersect_mesh(mesh, z_height, intersection_params);
        intersections.push_back(intersection);
    }

    return generate_layers_from_intersections(intersections, z_heights, params);
}

LayerGenerationResult LayerGenerator::generate_layers_from_intersections(
    const std::vector<SliceIntersectionResult>& intersections,
    const std::vector<double>& z_heights,
    const LayerGenerationParameters& params) {

    auto start_time = std::chrono::high_resolution_clock::now();
    LayerGenerationResult result;

    if (intersections.empty() || intersections.size() != z_heights.size()) {
        utils::Logger::instance().error("🚫 Invalid intersection data provided");
        return result;
    }

    // Initialize result structures
    result.z_heights = z_heights;
    result.layers.reserve(intersections.size());
    result.layer_info.reserve(intersections.size());

    // Check memory requirements
    auto& memory_monitor = utils::MemoryMonitor::instance();
    size_t estimated_mb = memory_monitor.estimate_vector_memory_mb<Layer>(intersections.size()) +
                         memory_monitor.estimate_vector_memory_mb<LayerInfo>(intersections.size());

    if (!memory_monitor.can_allocate(estimated_mb)) {
        utils::Logger::instance().error("🚫 Insufficient memory for layer generation (" +
                                       std::to_string(estimated_mb) + "MB required)");
        return result;
    }

    update_progress(0.1);

    // Process each intersection into a layer
    double total_contour_complexity = 0.0;
    int total_contour_count = 0;

    if (params.parallel_processing && intersections.size() > 10) {
        // Parallel processing for large numbers of layers
        process_layers_parallel(intersections, z_heights, params, result);
    } else {
        // Sequential processing
        for (size_t i = 0; i < intersections.size(); ++i) {
            auto layer_start = std::chrono::high_resolution_clock::now();

            // Process contours at this height
            Polygons processed_contours = process_contours_at_height(
                intersections[i].extracted_contours,
                z_heights[i],
                params
            );

            // Calculate actual layer height
            double actual_height = params.layer_height;
            if (i == 0 && params.first_layer_height > 0) {
                actual_height = params.first_layer_height;
            }

            // Assemble layer
            Layer layer = assemble_layer(
                processed_contours,
                z_heights[i],
                actual_height,
                static_cast<int>(i),
                i == 0,
                i == intersections.size() - 1,
                params
            );

            // Calculate layer info
            auto layer_end = std::chrono::high_resolution_clock::now();
            double layer_time = std::chrono::duration<double>(layer_end - layer_start).count();

            LayerInfo info = calculate_layer_info(
                layer,
                actual_height,
                static_cast<int>(i),
                i == 0,
                i == intersections.size() - 1,
                layer_time
            );

            result.layers.push_back(layer);
            result.layer_info.push_back(info);

            // Update statistics
            total_contour_complexity += info.contour_complexity;
            total_contour_count += info.contour_count;

            // Cache processed contours if requested
            if (params.cache_intermediate_results) {
                cache_contours(processed_contours, z_heights[i]);
            }

            if (i % 10 == 0) {
                update_progress(0.1 + 0.8 * (i / static_cast<double>(intersections.size())));
            }
        }
    }

    update_progress(0.9);

    // Calculate aggregate statistics
    if (!result.layer_info.empty()) {
        result.average_contour_complexity = total_contour_complexity / result.layer_info.size();
        result.max_feature_density = 0.0;
        result.layers_with_thin_features = 0;

        for (const auto& info : result.layer_info) {
            result.max_feature_density = std::max(result.max_feature_density, info.feature_density);
            if (info.has_thin_features) {
                result.layers_with_thin_features++;
            }
        }
    }

    // Ensure layer consistency
    ensure_layer_consistency(result.layers);

    // Update memory usage
    result.memory_used_mb = memory_monitor.get_current_usage_mb();

    update_progress(1.0);

    return result;
}

std::vector<double> LayerGenerator::calculate_layer_heights(const Mesh& mesh, const LayerGenerationParameters& params) {
    std::vector<double> z_heights;

    if (mesh.triangles.empty()) {
        return z_heights;
    }

    auto bbox = mesh.get_bounding_box();
    if (!bbox.is_valid) {
        return z_heights;
    }

    double min_z = bbox.min_point.z;
    double max_z = bbox.max_point.z;

    if (max_z <= min_z) {
        return z_heights;
    }

    // Start with first layer height if specified
    double current_z = min_z;
    if (params.first_layer_height > 0) {
        z_heights.push_back(current_z);
        current_z += params.first_layer_height;
    }

    // Add regular layers
    while (current_z < max_z - params.tolerance) {
        z_heights.push_back(current_z);
        current_z += params.layer_height;
    }

    // Ensure we don't exceed the mesh bounds
    if (!z_heights.empty() && z_heights.back() > max_z) {
        z_heights.back() = max_z;
    }

    return z_heights;
}

std::vector<double> LayerGenerator::calculate_adaptive_layer_heights(const Mesh& mesh, const LayerGenerationParameters& params) {
    // Analyze mesh features for adaptive layering
    FeatureAnalysis analysis = analyze_mesh_features(mesh, params);

    // Get optimal slice heights based on features
    std::vector<double> optimal_heights = detect_optimal_slice_heights(analysis, params);

    // Optimize the sequence of heights
    return optimize_layer_heights(optimal_heights, mesh, params);
}

Polygons LayerGenerator::process_contours_at_height(const Polygons& raw_contours,
                                                    double z_height,
                                                    const LayerGenerationParameters& params) {
    Polygons processed = raw_contours;

    // Remove degenerate contours
    remove_degenerate_contours(processed, 1e-6);

    if (params.remove_small_features) {
        remove_small_features(processed, params.min_feature_size);
    }

    if (params.simplify_contours) {
        Polygons simplified;
        simplified.reserve(processed.size());
        for (const auto& contour : processed) {
            if (contour.size() > 10) { // Only simplify complex contours
                Polygon simple = simplify_contour(contour, params.simplification_tolerance);
                simplified.push_back(simple);
            } else {
                simplified.push_back(contour);
            }
        }
        processed = simplified;
    }

    if (params.merge_overlapping_contours) {
        processed = merge_overlapping_polygons(processed, params.tolerance);
    }

    if (params.fix_contour_orientation) {
        fix_contour_orientations(processed);
    }

    return processed;
}

Polygon LayerGenerator::simplify_contour(const Polygon& contour, double tolerance) {
    if (contour.size() <= 3) {
        return contour;
    }

    // Douglas-Peucker line simplification algorithm
    std::vector<bool> keep_points(contour.size(), true);
    std::queue<std::pair<size_t, size_t>> segments;

    // Start with the entire contour
    segments.push({0, contour.size() - 1});

    while (!segments.empty()) {
        auto [start, end] = segments.front();
        segments.pop();

        if (end - start <= 1) {
            continue;
        }

        // Find point with maximum distance from line segment
        double max_distance = 0.0;
        size_t max_index = start;

        const Point2D& start_point = contour[start];
        const Point2D& end_point = contour[end];

        for (size_t i = start + 1; i < end; ++i) {
            double distance = point_to_line_distance(contour[i], start_point, end_point);
            if (distance > max_distance) {
                max_distance = distance;
                max_index = i;
            }
        }

        // If distance exceeds tolerance, split the segment
        if (max_distance > tolerance) {
            segments.push({start, max_index});
            segments.push({max_index, end});
        } else {
            // Mark intermediate points for removal
            for (size_t i = start + 1; i < end; ++i) {
                keep_points[i] = false;
            }
        }
    }

    // Build simplified contour
    Polygon simplified;
    for (size_t i = 0; i < contour.size(); ++i) {
        if (keep_points[i]) {
            simplified.push_back(contour[i]);
        }
    }

    return simplified;
}

Polygons LayerGenerator::merge_overlapping_polygons(const Polygons& polygons, double tolerance) {
    // Simple merging algorithm - in production would use Clipper2 or similar
    Polygons merged = polygons;

    // Remove duplicate or very close polygons
    auto it = std::unique(merged.begin(), merged.end(),
        [tolerance](const Polygon& a, const Polygon& b) {
            if (a.size() != b.size()) return false;
            for (size_t i = 0; i < a.size(); ++i) {
                if (a[i].distance_to(b[i]) > tolerance) return false;
            }
            return true;
        });

    merged.erase(it, merged.end());
    return merged;
}

void LayerGenerator::fix_contour_orientations(Polygons& contours) {
    // Ensure consistent counter-clockwise winding for outer contours
    for (auto& contour : contours) {
        if (contour.size() >= 3) {
            double area = 0.0;
            for (size_t i = 0; i < contour.size(); ++i) {
                size_t next = (i + 1) % contour.size();
                area += contour[i].x * contour[next].y - contour[next].x * contour[i].y;
            }

            // If area is negative, contour is clockwise - reverse it
            if (area < 0) {
                std::reverse(contour.begin(), contour.end());
            }
        }
    }
}

void LayerGenerator::remove_small_features(Polygons& contours, double min_size) {
    auto it = std::remove_if(contours.begin(), contours.end(),
        [min_size](const Polygon& contour) {
            if (contour.size() < 3) return true;

            // Calculate bounding box area as approximation
            double min_x = contour[0].x, max_x = contour[0].x;
            double min_y = contour[0].y, max_y = contour[0].y;

            for (const auto& point : contour) {
                min_x = std::min(min_x, point.x);
                max_x = std::max(max_x, point.x);
                min_y = std::min(min_y, point.y);
                max_y = std::max(max_y, point.y);
            }

            double area = (max_x - min_x) * (max_y - min_y);
            return area < min_size * min_size;
        });

    contours.erase(it, contours.end());
}

Layer LayerGenerator::assemble_layer(const Polygons& processed_contours,
                                   double z_height,
                                   double actual_layer_height,
                                   int layer_index,
                                   bool is_first,
                                   bool is_last,
                                   const LayerGenerationParameters& params) {
    Layer layer(z_height);
    layer.z_height = z_height;
    layer.perimeters = processed_contours;

    // Placeholder for infill areas - would be calculated based on perimeters
    // For now, leave empty as this is handled by toolpath planner
    layer.infill_areas = Polygons{};
    layer.support_areas = Polygons{};

    return layer;
}

LayerInfo LayerGenerator::calculate_layer_info(const Layer& layer,
                                             double actual_layer_height,
                                             int layer_index,
                                             bool is_first,
                                             bool is_last,
                                             double processing_time) {
    LayerInfo info;
    info.z_height = layer.z_height;
    info.layer_height = actual_layer_height;
    info.layer_index = layer_index;
    info.is_first_layer = is_first;
    info.is_last_layer = is_last;
    info.processing_time = processing_time;

    // Calculate statistics
    info.contour_count = static_cast<int>(layer.perimeters.size());
    info.total_perimeter_length = 0.0;

    size_t total_points = 0;
    for (const auto& contour : layer.perimeters) {
        for (size_t i = 0; i < contour.size(); ++i) {
            size_t next = (i + 1) % contour.size();
            info.total_perimeter_length += contour[i].distance_to(contour[next]);
        }
        total_points += contour.size();
    }

    info.contour_complexity = info.contour_count > 0 ?
        static_cast<double>(total_points) / info.contour_count : 0.0;

    // Calculate infill area (simplified)
    info.total_infill_area = 0.0;
    for (const auto& contour : layer.perimeters) {
        if (contour.size() >= 3) {
            double area = 0.0;
            for (size_t i = 0; i < contour.size(); ++i) {
                size_t next = (i + 1) % contour.size();
                area += contour[i].x * contour[next].y - contour[next].x * contour[i].y;
            }
            info.total_infill_area += std::abs(area) * 0.5;
        }
    }

    // Quality metrics
    info.feature_density = info.contour_count > 0 ?
        info.contour_count / std::max(1.0, info.total_infill_area) : 0.0;
    info.has_thin_features = detect_thin_features(layer.perimeters, 0.5); // 0.5mm threshold

    return info;
}

double LayerGenerator::point_to_line_distance(const Point2D& point, const Point2D& line_start, const Point2D& line_end) {
    double line_length_sq = line_start.distance_squared(line_end);
    if (line_length_sq < 1e-10) {
        return point.distance_to(line_start);
    }

    double t = std::max(0.0, std::min(1.0,
        ((point.x - line_start.x) * (line_end.x - line_start.x) +
         (point.y - line_start.y) * (line_end.y - line_start.y)) / line_length_sq));

    Point2D projection(
        line_start.x + t * (line_end.x - line_start.x),
        line_start.y + t * (line_end.y - line_start.y)
    );

    return point.distance_to(projection);
}

void LayerGenerator::set_progress_callback(std::function<void(double)> callback) {
    progress_callback_ = callback;
}

void LayerGenerator::update_progress(double progress) {
    if (progress_callback_) {
        progress_callback_(progress);
    }
}

void LayerGenerator::cache_contours(const Polygons& contours, double z_height) {
    contour_cache_.add_contours(z_height, contours, 1e-6);
}

Polygons LayerGenerator::get_cached_contours(double z_height, double tolerance) {
    Polygons contours;
    if (contour_cache_.get_contours(z_height, tolerance, contours)) {
        return contours;
    }
    return Polygons{};
}

void LayerGenerator::clear_cache() {
    contour_cache_.clear();
}

bool LayerGenerator::validate_layer(const Layer& layer, const LayerGenerationParameters& params) {
    // Basic validation - could be enhanced
    return layer.z_height >= 0 && !layer.perimeters.empty();
}

void LayerGenerator::fix_layer_topology(Layer& layer, const LayerGenerationParameters& params) {
    // Remove degenerate contours
    auto it = std::remove_if(layer.perimeters.begin(), layer.perimeters.end(),
        [](const Polygon& contour) { return contour.size() < 3; });
    layer.perimeters.erase(it, layer.perimeters.end());
}

void LayerGenerator::ensure_layer_consistency(std::vector<Layer>& layers) {
    // Basic consistency checks
    for (size_t i = 1; i < layers.size(); ++i) {
        if (layers[i].z_height <= layers[i-1].z_height) {
            layers[i].z_height = layers[i-1].z_height + 0.001; // Small increment
        }
    }
}

double LayerGenerator::calculate_contour_complexity(const Polygons& contours) {
    if (contours.empty()) return 0.0;

    size_t total_points = 0;
    for (const auto& contour : contours) {
        total_points += contour.size();
    }

    return static_cast<double>(total_points) / contours.size();
}

double LayerGenerator::calculate_feature_density(const Polygons& contours, double layer_area) {
    if (layer_area < 1e-6) return 0.0;
    return static_cast<double>(contours.size()) / layer_area;
}

bool LayerGenerator::detect_thin_features(const Polygons& contours, double threshold) {
    for (const auto& contour : contours) {
        for (size_t i = 0; i < contour.size(); ++i) {
            size_t next = (i + 1) % contour.size();
            if (contour[i].distance_to(contour[next]) < threshold) {
                return true;
            }
        }
    }
    return false;
}

void LayerGenerator::process_layers_parallel(const std::vector<SliceIntersectionResult>& intersections,
                                            const std::vector<double>& z_heights,
                                            const LayerGenerationParameters& params,
                                            LayerGenerationResult& result) {
    // Parallel layer processing implementation
    std::vector<Layer> processed_layers(intersections.size());
    std::vector<LayerInfo> processed_info(intersections.size());
    std::atomic<size_t> current_index{0};

    auto worker = [&]() {
        size_t index;
        while ((index = current_index.fetch_add(1)) < intersections.size()) {
            auto layer_start = std::chrono::high_resolution_clock::now();

            Polygons processed_contours = process_contours_at_height(
                intersections[index].extracted_contours,
                z_heights[index],
                params
            );

            double actual_height = params.layer_height;
            if (index == 0 && params.first_layer_height > 0) {
                actual_height = params.first_layer_height;
            }

            Layer layer = assemble_layer(
                processed_contours,
                z_heights[index],
                actual_height,
                static_cast<int>(index),
                index == 0,
                index == intersections.size() - 1,
                params
            );

            auto layer_end = std::chrono::high_resolution_clock::now();
            double layer_time = std::chrono::duration<double>(layer_end - layer_start).count();

            LayerInfo info = calculate_layer_info(
                layer,
                actual_height,
                static_cast<int>(index),
                index == 0,
                index == intersections.size() - 1,
                layer_time
            );

            processed_layers[index] = std::move(layer);
            processed_info[index] = std::move(info);
        }
    };

    // Launch worker threads
    std::vector<std::thread> threads;
    int num_threads = std::min(params.max_threads, static_cast<int>(std::thread::hardware_concurrency()));

    for (int i = 0; i < num_threads; ++i) {
        threads.emplace_back(worker);
    }

    // Wait for completion
    for (auto& thread : threads) {
        thread.join();
    }

    // Collect results
    result.layers = std::move(processed_layers);
    result.layer_info = std::move(processed_info);
}

LayerGenerator::FeatureAnalysis LayerGenerator::analyze_mesh_features(const Mesh& mesh, const LayerGenerationParameters& params) {
    FeatureAnalysis analysis;
    // Placeholder for mesh feature analysis
    // In a full implementation, this would analyze surface angles, curvature, etc.
    return analysis;
}

std::vector<double> LayerGenerator::detect_optimal_slice_heights(const FeatureAnalysis& analysis,
                                                                const LayerGenerationParameters& params) {
    // Placeholder for adaptive height detection
    // Would return optimized Z heights based on mesh features
    return std::vector<double>();
}

std::vector<double> LayerGenerator::optimize_layer_heights(const std::vector<double>& initial_heights,
                                                           const Mesh& mesh,
                                                           const LayerGenerationParameters& params) {
    // Placeholder for height optimization
    // Would optimize the sequence of layer heights for print quality
    return initial_heights;
}

// Cache implementation
void LayerGenerator::ContourCache::add_contours(double z_height, const Polygons& contours, double tolerance) {
    if (contour_cache.size() >= max_cache_size) {
        clear(); // Simple cache eviction
    }

    contour_cache[z_height] = contours;
    z_height_tolerance[z_height] = tolerance;
}

bool LayerGenerator::ContourCache::get_contours(double z_height, double tolerance, Polygons& out_contours) {
    // Find cached contours within tolerance
    for (const auto& [cached_z, cached_tolerance] : z_height_tolerance) {
        if (std::abs(cached_z - z_height) < std::max(tolerance, cached_tolerance)) {
            auto it = contour_cache.find(cached_z);
            if (it != contour_cache.end()) {
                out_contours = it->second;
                return true;
            }
        }
    }
    return false;
}

void LayerGenerator::ContourCache::clear() {
    contour_cache.clear();
    z_height_tolerance.clear();
}

// Convenience function implementations
std::vector<Layer> generate_simple_layers(const Mesh& mesh, double layer_height) {
    LayerGenerator generator;
    LayerGenerationParameters params;
    params.layer_height = layer_height;
    params.first_layer_height = layer_height;

    auto result = generator.generate_layers(mesh, params);
    return result.layers;
}

std::vector<Layer> generate_quality_layers(const Mesh& mesh, double base_layer_height) {
    LayerGenerator generator;
    LayerGenerationParameters params;
    params.layer_height = base_layer_height * 0.8; // Thinner layers for quality
    params.first_layer_height = base_layer_height;
    params.variable_layer_height = true;
    params.simplify_contours = false; // Keep all detail
    params.merge_overlapping_contours = true;

    auto result = generator.generate_layers(mesh, params);
    return result.layers;
}

std::vector<Layer> generate_speed_layers(const Mesh& mesh, double layer_height) {
    LayerGenerator generator;
    LayerGenerationParameters params;
    params.layer_height = layer_height;
    params.first_layer_height = layer_height;
    params.simplify_contours = true;
    params.simplification_tolerance = 0.1;
    params.remove_small_features = true;
    params.min_feature_size = 0.5;

    auto result = generator.generate_layers(mesh, params);
    return result.layers;
}

double get_recommended_layer_height(const Mesh& mesh) {
    if (mesh.triangles.empty()) return 0.2;

    auto bbox = mesh.get_bounding_box();
    if (!bbox.is_valid) return 0.2;

    double height = bbox.size().z;

    // Recommend layer height based on model size
    if (height < 10.0) return 0.1;      // Small model - fine detail
    if (height < 50.0) return 0.2;      // Medium model - standard
    if (height < 150.0) return 0.3;     // Large model - faster
    return 0.4;                          // Very large model - fastest
}

double estimate_print_time(const std::vector<Layer>& layers, double print_speed) {
    double total_length = 0.0;

    for (const auto& layer : layers) {
        for (const auto& contour : layer.perimeters) {
            for (size_t i = 0; i < contour.size(); ++i) {
                size_t next = (i + 1) % contour.size();
                total_length += contour[i].distance_to(contour[next]);
            }
        }
    }

    // Simple time estimate (would be more sophisticated in practice)
    return total_length / print_speed;
}

} // namespace geometry
} // namespace turbo_snail