/**
 * @file layer_system.cpp
 * @brief Implementation of Layer Generation and Management System
 */

#include "layer_system.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"

#define _USE_MATH_DEFINES
#include <algorithm>
#include <chrono>
#include <cmath>
#include <limits>
#include <queue>

namespace turbo_snail {
namespace engine {

LayerSystem::LayerSystem(const LayerGenParams& params) : params_(params) {
    generation_start_time_ = std::chrono::high_resolution_clock::now();
    setup_optimizations();
    log_info("LayerSystem initialized");
}

LayerSystem::~LayerSystem() {
    log_info("LayerSystem destroyed");
}

LayerGenResult LayerSystem::generate_layers(const geometry::Mesh& mesh,
                                           const config::PrintConfig& config) {
    start_generation_timer();
    update_progress(0.0);

    LayerGenResult result;

    try {
        if (!validate_mesh(mesh)) {
            log_error("Invalid mesh provided for layer generation");
            return result;
        }

        if (!validate_config(config)) {
            log_error("Invalid print configuration for layer generation");
            return result;
        }

        update_progress(0.1);

        std::vector<LayerHeight> layer_heights;

        if (params_.strategy == LayerHeightStrategy::ADAPTIVE || config.adaptive_layer_heights) {
            layer_heights = generate_adaptive_heights(mesh, config);
        } else if (params_.strategy == LayerHeightStrategy::GRADIENT || params_.enable_gradient_heights) {
            layer_heights = generate_gradient_heights(mesh, params_.gradient_start_height,
                                                     params_.gradient_end_height,
                                                     params_.gradient_transition_layers);
        } else if (params_.strategy == LayerHeightStrategy::QUALITY_BASED || params_.quality_based_heights) {
            layer_heights = generate_quality_based_heights(mesh, config);
        } else {
            // Default uniform layer generation
            double base_height = config.layer_height;
            double first_height = config.first_layer_height;
            layer_heights = generate_uniform_layers(mesh, base_height, first_height);
        }

        update_progress(0.8);

        // Post-process and optimize layers
        layer_heights = post_process_layers(layer_heights);
        layer_heights = optimize_layer_sequence(layer_heights);

        update_progress(0.9);

        // Calculate result statistics
        result.layer_heights = layer_heights;
        result.total_height = calculate_total_height(layer_heights);
        result.layer_count = layer_heights.size();
        result.average_height = result.total_height / result.layer_count;

        calculate_quality_metrics(result);
        validate_layer_sequence(result.layer_heights);

        update_progress(1.0);
        result.success = true;

    } catch (const std::exception& e) {
        log_error(std::string("Exception in layer generation: ") + e.what());
    }

    auto generation_time = get_generation_time();
    performance_stats_.total_generation_time += generation_time;
    performance_stats_.layers_generated += result.layer_count;

    return result;
}

LayerGenResult LayerSystem::generate_adaptive_layers(const geometry::Mesh& mesh,
                                                    const config::PrintConfig& config) {
    start_generation_timer();
    update_progress(0.0);

    LayerGenResult result;

    try {
        // Analyze mesh for complexity
        LayerAnalysis analysis = analyze_mesh_for_layering(mesh, config);
        performance_stats_.mesh_analyses_performed++;

        update_progress(0.2);

        // Generate adaptive layer heights based on analysis
        std::vector<LayerHeight> layer_heights;

        double current_z = 0.0;
        int layer_index = 0;
        const double mesh_height = mesh.get_bounding_box().size().z;

        while (current_z < mesh_height) {
            // Calculate optimal layer height for this Z position
            double optimal_height = calculate_adaptive_height(current_z, mesh, config);

            // Apply constraints
            optimal_height = std::clamp(optimal_height, params_.min_layer_height, params_.max_layer_height);

            // Handle first layer specially
            bool is_first_layer = (layer_index == 0);
            if (is_first_layer) {
                optimal_height = config.first_layer_height;
            }

            LayerHeight layer_info(current_z, optimal_height, layer_index, true, is_first_layer);

            // Calculate quality factor for this layer
            layer_info.quality_factor = calculate_detail_score(current_z, mesh);

            layer_heights.push_back(layer_info);

            current_z += optimal_height;
            layer_index++;

            if (layer_index % 10 == 0) {
                double progress = 0.2 + (0.6 * (current_z / mesh_height));
                update_progress(progress);
            }
        }

        update_progress(0.8);

        // Post-process and validate
        layer_heights = post_process_layers(layer_heights);
        layer_heights = optimize_layer_sequence(layer_heights);

        update_progress(0.9);

        // Calculate statistics
        result.layer_heights = layer_heights;
        result.total_height = calculate_total_height(layer_heights);
        result.layer_count = layer_heights.size();
        result.average_height = result.total_height / result.layer_count;

        // Calculate adaptive-specific statistics
        result.adaptive_layer_count = std::count_if(layer_heights.begin(), layer_heights.end(),
                                                    [](const LayerHeight& lh) { return lh.is_adaptive; });
        result.uniform_layer_count = result.layer_count - result.adaptive_layer_count;
        result.adaptive_layers_ratio = static_cast<double>(result.adaptive_layer_count) / result.layer_count;

        calculate_quality_metrics(result);
        validate_layer_sequence(result.layer_heights);

        update_progress(1.0);
        result.success = true;

    } catch (const std::exception& e) {
        log_error(std::string("Exception in adaptive layer generation: ") + e.what());
    }

    auto generation_time = get_generation_time();
    performance_stats_.total_generation_time += generation_time;
    performance_stats_.layers_generated += result.layer_count;

    return result;
}

LayerAnalysis LayerSystem::analyze_mesh_for_layering(const geometry::Mesh& mesh,
                                                    const config::PrintConfig& config) const {
    LayerAnalysis analysis;

    if (mesh.triangles.empty()) {
        return analysis;
    }

    // Calculate mesh complexity
    analysis.detail_complexity = calculate_mesh_complexity(mesh);

    // Calculate optimal layer height based on complexity
    analysis.optimal_height = calculate_optimal_layer_height(analysis.detail_complexity, config);

    // Analyze bounds for safe layer heights
    auto bounds = mesh.get_bounding_box();
    double mesh_height = bounds.size().z;

    // Calculate surface area ratio
    double surface_area = calculate_surface_area_at_z(mesh, mesh_height / 2.0);
    double base_area = (bounds.size().x * bounds.size().y);
    analysis.surface_area_ratio = surface_area / base_area;

    // Analyze overhang severity
    analysis.overhang_severity = calculate_overhang_severity(mesh, mesh_height / 2.0);

    // Determine if adaptive layering is beneficial
    analysis.requires_adaptive_height = analysis.detail_complexity > 0.5;
    analysis.requires_fine_detail = analysis.detail_complexity > 0.7;

    // Set safe height limits
    analysis.min_safe_height = std::max(config.nozzle_diameter * 0.125, params_.min_layer_height);
    analysis.max_safe_height = std::min(config.nozzle_diameter * 0.8, params_.max_layer_height);

    return analysis;
}

std::vector<LayerHeight> LayerSystem::generate_uniform_layers(const geometry::Mesh& mesh,
                                                             double layer_height,
                                                             double first_layer_height) {
    std::vector<LayerHeight> layer_heights;

    if (mesh.triangles.empty()) {
        return layer_heights;
    }

    auto bounds = mesh.get_bounding_box();
    double current_z = 0.0;
    int layer_index = 0;

    while (current_z < bounds.size().z) {
        bool is_first_layer = (layer_index == 0);
        double actual_height = is_first_layer ? first_layer_height : layer_height;

        LayerHeight layer_info(current_z, actual_height, layer_index, false, is_first_layer);
        layer_heights.push_back(layer_info);

        current_z += actual_height;
        layer_index++;
    }

    return layer_heights;
}

std::vector<LayerHeight> LayerSystem::generate_adaptive_heights(const geometry::Mesh& mesh,
                                                               const config::PrintConfig& config) {
    std::vector<LayerHeight> layer_heights;

    if (mesh.triangles.empty()) {
        return layer_heights;
    }

    auto bounds = mesh.get_bounding_box();
    double current_z = 0.0;
    int layer_index = 0;

    while (current_z < bounds.size().z) {
        double optimal_height = calculate_adaptive_height(current_z, mesh, config);
        optimal_height = std::clamp(optimal_height, params_.min_layer_height, params_.max_layer_height);

        bool is_first_layer = (layer_index == 0);
        if (is_first_layer) {
            optimal_height = config.first_layer_height;
        }

        LayerHeight layer_info(current_z, optimal_height, layer_index, true, is_first_layer);
        layer_info.quality_factor = calculate_detail_score(current_z, mesh);

        layer_heights.push_back(layer_info);

        current_z += optimal_height;
        layer_index++;
    }

    return layer_heights;
}

std::vector<LayerHeight> LayerSystem::generate_gradient_heights(const geometry::Mesh& mesh,
                                                               double start_height,
                                                               double end_height,
                                                               int transition_layers) {
    std::vector<LayerHeight> layer_heights;

    if (mesh.triangles.empty()) {
        return layer_heights;
    }

    auto bounds = mesh.get_bounding_box();
    double current_z = 0.0;
    int layer_index = 0;

    while (current_z < bounds.size().z) {
        double layer_height;

        if (layer_index < transition_layers) {
            // Linear interpolation between start and end height
            double t = static_cast<double>(layer_index) / transition_layers;
            layer_height = start_height + t * (end_height - start_height);
        } else {
            layer_height = end_height;
        }

        bool is_first_layer = (layer_index == 0);
        if (is_first_layer) {
            layer_height = start_height;
        }

        layer_height = std::clamp(layer_height, params_.min_layer_height, params_.max_layer_height);

        LayerHeight layer_info(current_z, layer_height, layer_index, true, is_first_layer);
        layer_heights.push_back(layer_info);

        current_z += layer_height;
        layer_index++;
    }

    return layer_heights;
}

std::vector<LayerHeight> LayerSystem::generate_quality_based_heights(const geometry::Mesh& mesh,
                                                                    const config::PrintConfig& config) {
    std::vector<LayerHeight> layer_heights;

    if (mesh.triangles.empty()) {
        return layer_heights;
    }

    // Detect detail regions in the mesh
    std::vector<double> detail_regions = detect_detail_regions(mesh, params_.detail_detection_threshold);

    auto bounds = mesh.get_bounding_box();
    double current_z = 0.0;
    int layer_index = 0;

    while (current_z < bounds.size().z) {
        double layer_height;

        // Check if current position is in a detail region
        if (is_detail_region(mesh, current_z, params_.detail_detection_threshold)) {
            layer_height = config.layer_height * params_.quality_height_factor;
        } else {
            layer_height = config.layer_height;
        }

        // Apply constraints
        layer_height = std::clamp(layer_height, params_.min_layer_height, params_.max_layer_height);

        bool is_first_layer = (layer_index == 0);
        if (is_first_layer) {
            layer_height = config.first_layer_height;
        }

        LayerHeight layer_info(current_z, layer_height, layer_index, true, is_first_layer);
        layer_heights.push_back(layer_info);

        current_z += layer_height;
        layer_index++;
    }

    return layer_heights;
}

double LayerSystem::calculate_mesh_complexity(const geometry::Mesh& mesh) const {
    if (mesh.triangles.empty()) {
        return 0.0;
    }

    // Calculate complexity based on triangle count and surface variation
    size_t triangle_count = mesh.triangles.size();

    // Normalize triangle count (logarithmic scale)
    double triangle_factor = std::log10(static_cast<double>(triangle_count) + 1.0) / 10.0;

    // Calculate surface area variation
    auto bounds = mesh.get_bounding_box();
    double mesh_height = bounds.size().z;

    // Sample surface area at different heights
    std::vector<double> surface_areas;
    const int sample_count = 10;
    for (int i = 0; i < sample_count; ++i) {
        double z = (mesh_height * i) / sample_count;
        double area = calculate_surface_area_at_z(mesh, z);
        surface_areas.push_back(area);
    }

    // Calculate variation in surface areas
    double mean_area = 0.0;
    for (double area : surface_areas) {
        mean_area += area;
    }
    mean_area /= surface_areas.size();

    double variance = 0.0;
    for (double area : surface_areas) {
        variance += (area - mean_area) * (area - mean_area);
    }
    variance /= surface_areas.size();

    double variation_factor = std::sqrt(variance) / (mean_area + 1e-10);

    // Combine factors
    double complexity = (triangle_factor * 0.6 + variation_factor * 0.4);
    return std::clamp(complexity, 0.0, 1.0);
}

double LayerSystem::calculate_optimal_layer_height(double complexity, const config::PrintConfig& config) const {
    // Map complexity to layer height
    double min_height = config.nozzle_diameter * 0.125; // 1/8 nozzle diameter
    double max_height = config.nozzle_diameter * 0.8;   // 4/5 nozzle diameter

    // Higher complexity = smaller layer height
    double height_factor = 1.0 - complexity;
    double optimal_height = min_height + height_factor * (max_height - min_height);

    return std::clamp(optimal_height, params_.min_layer_height, params_.max_layer_height);
}

double LayerSystem::calculate_adaptive_height(double z_position, const geometry::Mesh& mesh,
                                             const config::PrintConfig& config) const {
    // Calculate detail score at this height
    double detail_score = calculate_detail_score(z_position, mesh);

    // Map detail score to layer height
    double min_height = config.nozzle_diameter * 0.125;
    double max_height = config.nozzle_diameter * 0.8;

    // Higher detail score = smaller layer height
    double height_factor = 1.0 - detail_score;
    double adaptive_height = min_height + height_factor * (max_height - min_height);

    return std::clamp(adaptive_height, params_.min_layer_height, params_.max_layer_height);
}

double LayerSystem::calculate_detail_score(double z_position, const geometry::Mesh& mesh) const {
    // Analyze surface variation around this height
    std::vector<double> surface_variation = analyze_surface_variation(mesh, z_position);

    if (surface_variation.empty()) {
        return 0.0;
    }

    // Calculate variation metrics
    double mean_variation = 0.0;
    for (double variation : surface_variation) {
        mean_variation += variation;
    }
    mean_variation /= surface_variation.size();

    // Normalize to 0.0-1.0 scale
    double detail_score = std::tanh(mean_variation * 10.0); // Use tanh for smooth scaling
    return std::clamp(detail_score, 0.0, 1.0);
}

std::vector<double> LayerSystem::analyze_surface_variation(const geometry::Mesh& mesh, double z_position) const {
    std::vector<double> variations;

    // Sample points around the z_position
    const double sample_range = 2.0; // mm
    const int sample_count = 5;

    for (int i = 0; i < sample_count; ++i) {
        double sample_z = z_position + (i - sample_count/2) * (sample_range / sample_count);
        double surface_area = calculate_surface_area_at_z(mesh, sample_z);
        variations.push_back(surface_area);
    }

    return variations;
}

std::vector<double> LayerSystem::detect_detail_regions(const geometry::Mesh& mesh, double threshold) const {
    std::vector<double> detail_regions;

    if (mesh.triangles.empty()) {
        return detail_regions;
    }

    auto bounds = mesh.get_bounding_box();
    double mesh_height = bounds.size().z;

    // Scan through mesh height to find detail regions
    const int scan_resolution = 50;
    for (int i = 0; i < scan_resolution; ++i) {
        double z = (mesh_height * i) / scan_resolution;
        double detail_score = calculate_detail_score(z, mesh);

        if (detail_score > threshold) {
            detail_regions.push_back(z);
        }
    }

    return detail_regions;
}

bool LayerSystem::is_detail_region(const geometry::Mesh& mesh, double z_position, double threshold) const {
    double detail_score = calculate_detail_score(z_position, mesh);
    return detail_score > threshold;
}

double LayerSystem::calculate_surface_area_at_z(const geometry::Mesh& mesh, double z_position) const {
    // Simplified surface area calculation at given Z height
    // In a full implementation, this would use proper geometric intersection

    double total_area = 0.0;
    int intersecting_triangles = 0;

    for (const auto& triangle : mesh.triangles) {
        // Check if triangle intersects with Z plane
        double min_z = std::min(std::min(triangle.vertices[0].z, triangle.vertices[1].z), triangle.vertices[2].z);
        double max_z = std::max(std::max(triangle.vertices[0].z, triangle.vertices[1].z), triangle.vertices[2].z);

        if (z_position >= min_z && z_position <= max_z) {
            intersecting_triangles++;
            total_area += triangle.area();
        }
    }

    return intersecting_triangles > 0 ? total_area / intersecting_triangles : 0.0;
}

double LayerSystem::calculate_overhang_severity(const geometry::Mesh& mesh, double z_position) const {
    // Simplified overhang analysis
    // In a full implementation, this would analyze triangle angles relative to horizontal

    double total_overhang = 0.0;
    int analyzed_triangles = 0;

    for (const auto& triangle : mesh.triangles) {
        double min_z = std::min(std::min(triangle.vertices[0].z, triangle.vertices[1].z), triangle.vertices[2].z);
        double max_z = std::max(std::max(triangle.vertices[0].z, triangle.vertices[1].z), triangle.vertices[2].z);

        if (z_position >= min_z && z_position <= max_z) {
            // Calculate triangle normal
            geometry::Point3D edge1 = triangle.vertices[1] - triangle.vertices[0];
            geometry::Point3D edge2 = triangle.vertices[2] - triangle.vertices[0];
            geometry::Point3D normal = edge1.cross(edge2);

            // Calculate angle from vertical
            double vertical_dot = normal.dot(geometry::Point3D(0, 0, 1));
            double angle = std::acos(std::abs(vertical_dot) / normal.length());

            // Convert to overhang severity (0-1)
            double overhang_angle = (M_PI / 2.0) - angle;
            double severity = std::max({0.0, overhang_angle / (M_PI / 4.0)}); // Normalize to 45°

            total_overhang += severity;
            analyzed_triangles++;
        }
    }

    return analyzed_triangles > 0 ? total_overhang / analyzed_triangles : 0.0;
}

std::vector<LayerHeight> LayerSystem::optimize_layer_sequence(const std::vector<LayerHeight>& layer_heights) const {
    if (layer_heights.empty()) {
        return layer_heights;
    }

    std::vector<LayerHeight> optimized = layer_heights;

    // Apply smoothing to reduce abrupt changes
    if (params_.enable_smooth_transitions && optimized.size() > 2) {
        for (size_t i = 1; i < optimized.size() - 1; ++i) {
            double prev_height = optimized[i-1].height;
            double current_height = optimized[i].height;
            double next_height = optimized[i+1].height;

            // Apply simple smoothing
            double smoothed_height = (prev_height + current_height * 2.0 + next_height) / 4.0;
            optimized[i].height = smoothed_height;
        }
    }

    // Merge very small layers if enabled
    if (params_.reduce_small_layers) {
        optimized = merge_small_layers(optimized, params_.small_layer_threshold);
    }

    return optimized;
}

std::vector<LayerHeight> LayerSystem::merge_small_layers(const std::vector<LayerHeight>& layer_heights,
                                                        double threshold) const {
    if (layer_heights.size() <= 1) {
        return layer_heights;
    }

    std::vector<LayerHeight> merged;
    merged.reserve(layer_heights.size());

    LayerHeight current = layer_heights[0];

    for (size_t i = 1; i < layer_heights.size(); ++i) {
        const LayerHeight& next = layer_heights[i];

        if (current.height < threshold && i < layer_heights.size() - 1) {
            // Merge with next layer
            current.height += next.height;
            current.quality_factor = (current.quality_factor + next.quality_factor) * 0.5;
        } else {
            merged.push_back(current);
            current = next;
        }
    }

    merged.push_back(current);
    return merged;
}

void LayerSystem::calculate_quality_metrics(LayerGenResult& result) const {
    if (result.layer_heights.empty()) {
        return;
    }

    // Calculate height statistics
    double sum_heights = 0.0;
    double sum_heights_squared = 0.0;
    result.min_height_used = result.layer_heights[0].height;
    result.max_height_used = result.layer_heights[0].height;

    for (const auto& layer : result.layer_heights) {
        sum_heights += layer.height;
        sum_heights_squared += layer.height * layer.height;
        result.min_height_used = std::min(result.min_height_used, layer.height);
        result.max_height_used = std::max(result.max_height_used, layer.height);
    }

    double mean_height = sum_heights / result.layer_count;
    double variance = (sum_heights_squared / result.layer_count) - (mean_height * mean_height);
    double standard_deviation = std::sqrt(std::max(0.0, variance));

    // Calculate uniformity (lower std dev = more uniform)
    result.height_uniformity = 1.0 - (standard_deviation / mean_height);

    // Calculate detail preservation (based on quality factors)
    double total_quality = 0.0;
    for (const auto& layer : result.layer_heights) {
        total_quality += layer.quality_factor;
    }
    result.detail_preservation = total_quality / result.layer_count;

    // Calculate print time efficiency (simplified)
    double uniform_time = result.total_height / 0.2; // Assume 0.2mm reference
    double actual_time = result.total_height / result.average_height;
    result.print_time_efficiency = uniform_time / actual_time;

    // Clamp all metrics to 0.0-1.0 range
    result.height_uniformity = std::clamp(result.height_uniformity, 0.0, 1.0);
    result.detail_preservation = std::clamp(result.detail_preservation, 0.0, 1.0);
    result.print_time_efficiency = std::clamp(result.print_time_efficiency, 0.0, 1.0);
}

void LayerSystem::validate_layer_sequence(std::vector<LayerHeight>& layer_heights) const {
    if (layer_heights.empty()) {
        return;
    }

    // Ensure Z positions are strictly increasing
    for (size_t i = 1; i < layer_heights.size(); ++i) {
        if (layer_heights[i].z_position <= layer_heights[i-1].z_position) {
            layer_heights[i].z_position = layer_heights[i-1].z_position + layer_heights[i-1].height;
        }
    }

    // Ensure layer heights are within bounds
    for (auto& layer : layer_heights) {
        layer.height = std::clamp(layer.height, params_.min_layer_height, params_.max_layer_height);
    }

    // Re-index layers
    for (size_t i = 0; i < layer_heights.size(); ++i) {
        layer_heights[i].layer_index = static_cast<int>(i);
    }
}

std::vector<LayerHeight> LayerSystem::post_process_layers(std::vector<LayerHeight> layer_heights) const {
    if (layer_heights.empty()) {
        return layer_heights;
    }

    // Ensure first layer is properly set
    if (!layer_heights.empty()) {
        layer_heights[0].is_first_layer = true;
        layer_heights[0].z_position = 0.0;
    }

    // Recalculate Z positions based on layer heights
    double current_z = 0.0;
    for (auto& layer : layer_heights) {
        layer.z_position = current_z;
        current_z += layer.height;
    }

    return layer_heights;
}

void LayerSystem::setup_optimizations() {
    // Placeholder for optimization setup
}

// Utility methods implementation
void LayerSystem::set_params(const LayerGenParams& params) {
    params_ = params;
}

const LayerGenParams& LayerSystem::get_params() const {
    return params_;
}

void LayerSystem::set_progress_callback(std::function<void(double)> callback) {
    progress_callback_ = callback;
}

void LayerSystem::update_progress(double progress) {
    if (progress_callback_) {
        progress_callback_(progress);
    }
}

void LayerSystem::start_generation_timer() {
    generation_start_time_ = std::chrono::high_resolution_clock::now();
}

double LayerSystem::get_generation_time() const {
    auto current_time = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(current_time - generation_start_time_);
    return duration.count() / 1000.0;
}

std::vector<double> LayerSystem::extract_z_heights(const std::vector<LayerHeight>& layer_heights) const {
    std::vector<double> z_heights;
    z_heights.reserve(layer_heights.size());
    for (const auto& layer : layer_heights) {
        z_heights.push_back(layer.z_position);
    }
    return z_heights;
}

std::vector<double> LayerSystem::extract_layer_heights(const std::vector<LayerHeight>& layer_heights) const {
    std::vector<double> heights;
    heights.reserve(layer_heights.size());
    for (const auto& layer : layer_heights) {
        heights.push_back(layer.height);
    }
    return heights;
}

double LayerSystem::calculate_total_height(const std::vector<LayerHeight>& layer_heights) const {
    if (layer_heights.empty()) {
        return 0.0;
    }
    const auto& last_layer = layer_heights.back();
    return last_layer.z_position + last_layer.height;
}

bool LayerSystem::validate_mesh(const geometry::Mesh& mesh) const {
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

bool LayerSystem::validate_config(const config::PrintConfig& config) const {
    if (config.layer_height <= 0.0) {
        log_error("Layer height must be positive");
        return false;
    }

    if (config.nozzle_diameter <= 0.0) {
        log_error("Nozzle diameter must be positive");
        return false;
    }

    return true;
}

double LayerSystem::calculate_mesh_bounds(const geometry::Mesh& mesh) const {
    auto bounds = mesh.get_bounding_box();
    return bounds.size().z;
}

void LayerSystem::enable_memory_optimization(bool enable) {
    // Placeholder for memory optimization
}

size_t LayerSystem::get_memory_usage() const {
    // Placeholder for memory usage calculation
    return 0;
}

void LayerSystem::clear_cache() {
    analysis_cache_.is_valid = false;
    analysis_cache_.cached_detail_regions.clear();
}

bool LayerSystem::validate_layer_heights(const std::vector<LayerHeight>& layer_heights) const {
    if (layer_heights.empty()) {
        return false;
    }

    // Check for valid heights
    for (const auto& layer : layer_heights) {
        if (layer.height <= 0.0 || layer.height > params_.max_layer_height) {
            return false;
        }
    }

    // Check for increasing Z positions
    for (size_t i = 1; i < layer_heights.size(); ++i) {
        if (layer_heights[i].z_position <= layer_heights[i-1].z_position) {
            return false;
        }
    }

    return true;
}

std::vector<std::string> LayerSystem::get_layer_warnings(const LayerGenResult& result) const {
    std::vector<std::string> warnings;

    if (result.layer_count == 0) {
        warnings.push_back("No layers generated");
    }

    if (result.height_uniformity < 0.5) {
        warnings.push_back("High layer height variation detected");
    }

    if (result.detail_preservation < 0.3) {
        warnings.push_back("Low detail preservation - consider smaller layer heights");
    }

    if (result.min_height_used < params_.min_layer_height) {
        warnings.push_back("Layer heights below minimum threshold detected");
    }

    if (result.max_height_used > params_.max_layer_height) {
        warnings.push_back("Layer heights above maximum threshold detected");
    }

    return warnings;
}

// Factory functions
LayerGenParams create_quality_layer_params() {
    LayerGenParams params;
    params.strategy = LayerHeightStrategy::QUALITY_BASED;
    params.enable_adaptive_layers = true;
    params.quality_based_heights = true;
    params.base_layer_height = 0.1;
    params.min_layer_height = 0.05;
    params.max_layer_height = 0.2;
    params.detail_detection_threshold = 0.3;
    params.quality_height_factor = 0.8;
    return params;
}

LayerGenParams create_speed_layer_params() {
    LayerGenParams params;
    params.strategy = LayerHeightStrategy::UNIFORM;
    params.optimize_for_speed = true;
    params.base_layer_height = 0.3;
    params.min_layer_height = 0.15;
    params.max_layer_height = 0.4;
    params.reduce_small_layers = true;
    params.small_layer_threshold = 0.1;
    return params;
}

LayerGenParams create_balanced_layer_params() {
    LayerGenParams params;
    params.strategy = LayerHeightStrategy::ADAPTIVE;
    params.enable_adaptive_layers = true;
    params.base_layer_height = 0.2;
    params.min_layer_height = 0.08;
    params.max_layer_height = 0.3;
    params.adaptive_threshold = 0.15;
    params.detail_sensitivity = 5;
    return params;
}

LayerGenParams create_adaptive_layer_params() {
    LayerGenParams params;
    params.strategy = LayerHeightStrategy::ADAPTIVE;
    params.enable_adaptive_layers = true;
    params.base_layer_height = 0.2;
    params.min_layer_height = 0.05;
    params.max_layer_height = 0.4;
    params.adaptive_threshold = 0.1;
    params.enable_smooth_transitions = true;
    return params;
}

LayerGenParams create_fine_detail_params() {
    LayerGenParams params;
    params.strategy = LayerHeightStrategy::QUALITY_BASED;
    params.quality_based_heights = true;
    params.base_layer_height = 0.06;
    params.min_layer_height = 0.02;
    params.max_layer_height = 0.1;
    params.detail_detection_threshold = 0.2;
    params.quality_height_factor = 0.6;
    return params;
}

} // namespace engine
} // namespace turbo_snail