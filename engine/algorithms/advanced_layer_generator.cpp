/**
 * @file advanced_layer_generator.cpp
 * @brief Implementation of industrial-grade adaptive layer generation
 */

#include "advanced_layer_generator.hpp"
#include <algorithm>
#include <cmath>
#include <chrono>
#include <thread>
#include <atomic>
#include <queue>
#include <unordered_map>

#define _USE_MATH_DEFINES
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace turbo_snail {
namespace algorithms {

// =============================================================================
// AdvancedLayerGenerator Implementation
// =============================================================================

AdvancedLayerGenerator::AdvancedLayerGenerator(const AdvancedLayerConfig& config)
    : config_(config), gpu_initialized_(false) {

    auto& logger = utils::Logger::instance();
    logger.info("🔧 Initializing Advanced Layer Generator");

    // Initialize GPU acceleration if enabled
    if (config_.use_gpu_acceleration) {
        initialize_gpu_acceleration();
    }

    // Initialize thread pool for parallel processing
    if (config_.max_threads > 1) {
        initialize_thread_pool(config_.max_threads);
    }

    logger.info("✅ Advanced Layer Generator ready");
    logger.info("   - Adaptive heights: " + std::string(config_.enable_adaptive_heights ? "Enabled" : "Disabled"));
    logger.info("   - Surface detection: " + std::string(config_.enable_surface_detection ? "Enabled" : "Disabled"));
    logger.info("   - GPU acceleration: " + std::string(gpu_initialized_ ? "Available" : "Unavailable"));
    logger.info("   - Thread pool: " + std::string(config_.max_threads > 1 ? ("Enabled (" + std::to_string(config_.max_threads) + " threads)") : "Disabled"));
}

AdvancedLayerGenerator::~AdvancedLayerGenerator() {
    if (gpu_initialized_) {
        shutdown_gpu_acceleration();
    }
    shutdown_thread_pool();
}

AdaptiveLayerResult AdvancedLayerGenerator::generate_adaptive_layers(
    const geometry::Mesh& mesh,
    double total_height
) {
    auto& logger = utils::Logger::instance();
    utils::PerformanceTimer timer;
    timer.start("adaptive_layer_generation");

    logger.info("📐 Generating adaptive layers for mesh with " +
               std::to_string(mesh.triangles.size()) + " triangles");

    AdaptiveLayerResult result;

    if (mesh.triangles.empty()) {
        logger.warn("⚠️ Empty mesh provided for layer generation");
        return result;
    }

    // Calculate mesh bounds if total_height not specified
    if (total_height <= 0.0) {
        auto bbox = mesh.get_bounding_box();
        if (bbox.is_valid) {
            total_height = bbox.size().z;
        } else {
            total_height = 100.0; // Default height
            logger.warn("⚠️ Could not determine mesh height, using default: " + std::to_string(total_height));
        }
    }

    update_progress(0.1);

    // Step 1: Generate initial layer heights
    std::vector<double> initial_heights = calculate_initial_layer_heights(mesh, total_height);
    std::vector<double> layer_positions;

    // Convert heights to Z positions
    double current_z = 0.0;
    for (double height : initial_heights) {
        layer_positions.push_back(current_z);
        current_z += height;
    }

    update_progress(0.3);

    // Step 2: Analyze each layer's requirements
    std::vector<LayerHeightAnalysis> analyses = analyze_all_layers(mesh, layer_positions);
    stats_.layers_analyzed += analyses.size();

    update_progress(0.6);

    // Step 3: Optimize layer heights based on analysis
    if (config_.enable_adaptive_heights) {
        result.layer_heights = optimize_height_transitions(initial_heights, analyses);
    } else {
        result.layer_heights = initial_heights;
    }

    // Recalculate layer positions with optimized heights
    current_z = 0.0;
    result.layer_z_positions.clear();
    for (double height : result.layer_heights) {
        result.layer_z_positions.push_back(current_z);
        current_z += height;
    }

    update_progress(0.8);

    // Step 4: Final analysis and result compilation
    result.layer_analyses = analyses;
    result.total_height = current_z;
    result.layer_count = static_cast<int>(result.layer_heights.size());

    // Calculate adaptation score
    result.adaptation_score = calculate_adaptation_efficiency(result);

    // Update statistics
    result.generation_time_ms = timer.end("adaptive_layer_generation");
    stats_.total_analysis_time += result.generation_time_ms;

    update_progress(1.0);

    logger.info("✅ Adaptive layer generation completed");
    logger.info("   - Generated " + std::to_string(result.layer_count) + " layers");
    logger.info("   - Total height: " + std::to_string(result.total_height) + "mm");
    logger.info("   - Adaptation score: " + std::to_string(result.adaptation_score));
    logger.info("   - Generation time: " + std::to_string(result.generation_time_ms) + "ms");

    return result;
}

std::vector<double> AdvancedLayerGenerator::optimize_layer_heights(
    const geometry::Mesh& mesh,
    const std::vector<double>& initial_heights
) {
    // This is a simplified optimization - in practice, you'd want more sophisticated
    // optimization algorithms like dynamic programming or genetic algorithms

    AdaptiveLayerResult adaptive_result = generate_adaptive_layers(mesh);
    return adaptive_result.layer_heights;
}

LayerHeightAnalysis AdvancedLayerGenerator::analyze_layer_requirements(
    const geometry::Mesh& mesh,
    double z_position,
    double layer_height
) {
    LayerHeightAnalysis analysis;

    if (mesh.triangles.empty()) {
        return analysis;
    }

    // Calculate surface complexity
    if (config_.enable_surface_detection) {
        analysis.surface_complexity = calculate_surface_complexity(mesh, z_position, layer_height * 2.0);
    }

    // Calculate overhang risk
    if (config_.enable_overhang_detection) {
        analysis.overhang_risk = calculate_overhang_risk(mesh, z_position, layer_height);
    }

    // Calculate bridge requirements
    analysis.bridge_requirement = calculate_bridge_requirement(mesh, z_position, layer_height);

    // Determine special layer types
    analysis.is_surface_layer = is_flat_surface_region(mesh, z_position, config_.flat_surface_tolerance);
    analysis.is_bridge_layer = analysis.bridge_requirement > 0.3;
    analysis.requires_fine_detail = analysis.surface_complexity > 0.7;

    // Calculate optimal height based on analysis
    analysis.optimal_height = calculate_optimal_height(analysis, config_);

    return analysis;
}

std::vector<double> AdvancedLayerGenerator::detect_surface_layers(
    const geometry::Mesh& mesh,
    const std::vector<double>& layer_positions
) {
    std::vector<double> surface_layers;

    for (double z_pos : layer_positions) {
        if (is_flat_surface_region(mesh, z_pos, config_.flat_surface_tolerance)) {
            surface_layers.push_back(z_pos);
            stats_.surface_detections++;
        }
    }

    return surface_layers;
}

std::vector<double> AdvancedLayerGenerator::detect_bridge_layers(
    const geometry::Mesh& mesh,
    const std::vector<double>& layer_positions
) {
    std::vector<double> bridge_layers;

    for (double z_pos : layer_positions) {
        double bridge_req = calculate_bridge_requirement(mesh, z_pos, config_.base_layer_height);
        if (bridge_req > 0.3) {  // Threshold for bridge detection
            bridge_layers.push_back(z_pos);
            stats_.bridge_detections++;
        }
    }

    return bridge_layers;
}

// =============================================================================
// Private Implementation Methods
// =============================================================================

std::vector<double> AdvancedLayerGenerator::calculate_initial_layer_heights(
    const geometry::Mesh& mesh,
    double total_height
) {
    std::vector<double> heights;

    if (!config_.enable_adaptive_heights) {
        // Simple uniform layer heights
        int num_layers = static_cast<int>(std::round(total_height / config_.base_layer_height));
        num_layers = std::max(1, num_layers);

        double uniform_height = total_height / num_layers;
        for (int i = 0; i < num_layers; ++i) {
            heights.push_back(uniform_height);
        }
    } else {
        // Start with base layer height and divide total height
        int num_layers = static_cast<int>(std::round(total_height / config_.base_layer_height));
        num_layers = std::max(1, num_layers);

        double average_height = total_height / num_layers;
        for (int i = 0; i < num_layers; ++i) {
            heights.push_back(average_height);
        }
    }

    return heights;
}

std::vector<LayerHeightAnalysis> AdvancedLayerGenerator::analyze_all_layers(
    const geometry::Mesh& mesh,
    const std::vector<double>& layer_positions
) {
    std::vector<LayerHeightAnalysis> analyses;
    analyses.reserve(layer_positions.size());

    if (config_.max_threads > 1 && layer_positions.size() > 10) {
        analyze_layers_parallel(mesh, layer_positions, analyses);
    } else {
        // Sequential analysis
        for (size_t i = 0; i < layer_positions.size(); ++i) {
            double layer_height = (i < layer_positions.size() - 1) ?
                layer_positions[i + 1] - layer_positions[i] : config_.base_layer_height;

            LayerHeightAnalysis analysis = analyze_layer_requirements(
                mesh, layer_positions[i], layer_height
            );
            analyses.push_back(analysis);

            // Update progress periodically
            if (i % (layer_positions.size() / 10 + 1) == 0) {
                update_progress(0.3 + 0.3 * (i / double(layer_positions.size())));
            }
        }
    }

    return analyses;
}

std::vector<double> AdvancedLayerGenerator::optimize_height_transitions(
    const std::vector<double>& initial_heights,
    const std::vector<LayerHeightAnalysis>& analyses
) {
    std::vector<double> optimized_heights = initial_heights;

    if (!config_.smooth_height_transitions) {
        return optimized_heights;
    }

    // Apply smooth height transitions
    for (size_t i = 1; i < optimized_heights.size() - 1; ++i) {
        double prev_height = optimized_heights[i - 1];
        double current_height = optimized_heights[i];
        double next_height = optimized_heights[i + 1];

        // Calculate desired height based on analysis
        double desired_height = analyses[i].optimal_height;

        // Apply constraints
        desired_height = std::max(config_.min_layer_height,
                                std::min(config_.max_layer_height, desired_height));

        // Apply smooth transition constraints
        double max_change = config_.max_height_change_rate * config_.base_layer_height;
        double max_from_prev = prev_height + max_change;
        double max_from_next = next_height + max_change;

        desired_height = std::min(desired_height, std::min(max_from_prev, max_from_next));

        optimized_heights[i] = desired_height;
    }

    // Apply final smoothing
    if (config_.smooth_height_transitions) {
        optimized_heights = smooth_height_progression(optimized_heights, config_);
    }

    return optimized_heights;
}

double AdvancedLayerGenerator::calculate_surface_complexity(
    const geometry::Mesh& mesh,
    double z_position,
    double analysis_range
) {
    // Surface complexity calculation based on triangle normal variations
    // and detail density at the given Z position

    std::vector<geometry::Point3D> normals;
    double analysis_min_z = z_position - analysis_range / 2.0;
    double analysis_max_z = z_position + analysis_range / 2.0;

    // Collect normals of triangles in the analysis range
    for (const auto& triangle : mesh.triangles) {
        double tri_min_z = std::min({triangle.vertices[0].z, triangle.vertices[1].z, triangle.vertices[2].z});
        double tri_max_z = std::max({triangle.vertices[0].z, triangle.vertices[1].z, triangle.vertices[2].z});

        if (tri_max_z >= analysis_min_z && tri_min_z <= analysis_max_z) {
            geometry::Point3D normal = triangle.get_normal();
            if (normal.length() > 0.0) {
                normals.push_back(normal.normalized());
            }
        }
    }

    if (normals.empty()) {
        return 0.0;
    }

    // Calculate normal variation (simplified complexity metric)
    double total_variation = 0.0;
    int comparison_count = 0;

    for (size_t i = 0; i < normals.size(); ++i) {
        for (size_t j = i + 1; j < normals.size(); ++j) {
            double dot_product = normals[i].dot(normals[j]);
            double angle_diff = std::acos(std::clamp(dot_product, -1.0, 1.0));
            total_variation += angle_diff;
            comparison_count++;
        }
    }

    double avg_variation = (comparison_count > 0) ? total_variation / comparison_count : 0.0;

    // Normalize to 0-1 range
    return std::min(1.0, avg_variation / M_PI);
}

double AdvancedLayerGenerator::calculate_overhang_risk(
    const geometry::Mesh& mesh,
    double z_position,
    double layer_height
) {
    // Overhang risk calculation based on triangle angles
    double total_risk = 0.0;
    int risk_triangles = 0;
    double analysis_range = layer_height * 1.5;

    double analysis_min_z = z_position - analysis_range / 2.0;
    double analysis_max_z = z_position + analysis_range / 2.0;

    for (const auto& triangle : mesh.triangles) {
        double tri_min_z = std::min({triangle.vertices[0].z, triangle.vertices[1].z, triangle.vertices[2].z});
        double tri_max_z = std::max({triangle.vertices[0].z, triangle.vertices[1].z, triangle.vertices[2].z});

        if (tri_max_z >= analysis_min_z && tri_min_z <= analysis_max_z) {
            geometry::Point3D normal = triangle.get_normal();

            // Calculate angle from vertical
            double dot_product = std::abs(normal.z);
            double angle_rad = std::acos(std::clamp(dot_product, 0.0, 1.0));
            double angle_deg = angle_rad * 180.0 / M_PI;

            // Calculate risk based on angle
            if (angle_deg > config_.overhang_angle_threshold) {
                double risk = (angle_deg - config_.overhang_angle_threshold) / (90.0 - config_.overhang_angle_threshold);
                total_risk += std::clamp(risk, 0.0, 1.0);
                risk_triangles++;
            }
        }
    }

    return (risk_triangles > 0) ? total_risk / risk_triangles : 0.0;
}

double AdvancedLayerGenerator::calculate_bridge_requirement(
    const geometry::Mesh& mesh,
    double z_position,
    double layer_height
) {
    // Bridge detection by finding unsupported horizontal spans
    double bridge_score = 0.0;
    int span_count = 0;

    // Look for triangles that could form bridges
    for (const auto& triangle : mesh.triangles) {
        double tri_min_z = std::min({triangle.vertices[0].z, triangle.vertices[1].z, triangle.vertices[2].z});
        double tri_max_z = std::max({triangle.vertices[0].z, triangle.vertices[1].z, triangle.vertices[2].z});

        // Check if triangle is near the current layer
        if (std::abs(tri_min_z - z_position) < layer_height * 2.0) {
            geometry::Point3D normal = triangle.get_normal();

            // Check if triangle is relatively horizontal
            if (std::abs(normal.z) > 0.7) {  // Within ~45 degrees of horizontal
                // Calculate triangle span (simplified)
                double max_span = 0.0;
                for (int i = 0; i < 3; ++i) {
                    for (int j = i + 1; j < 3; ++j) {
                        double span = triangle.vertices[i].distance_to(triangle.vertices[j]);
                        max_span = std::max(max_span, span);
                    }
                }

                // Larger spans have higher bridge requirements
                if (max_span > 5.0) {  // Threshold for bridge consideration
                    bridge_score += std::min(1.0, max_span / 20.0);
                    span_count++;
                }
            }
        }
    }

    return (span_count > 0) ? bridge_score / span_count : 0.0;
}

bool AdvancedLayerGenerator::is_flat_surface_region(
    const geometry::Mesh& mesh,
    double z_position,
    double tolerance
) {
    // Flat surface detection by checking triangle alignment
    std::vector<geometry::Point3D> surface_normals;
    double analysis_range = tolerance * 2.0;

    double analysis_min_z = z_position - analysis_range / 2.0;
    double analysis_max_z = z_position + analysis_range / 2.0;

    for (const auto& triangle : mesh.triangles) {
        double tri_min_z = std::min({triangle.vertices[0].z, triangle.vertices[1].z, triangle.vertices[2].z});
        double tri_max_z = std::max({triangle.vertices[0].z, triangle.vertices[1].z, triangle.vertices[2].z});

        if (tri_max_z >= analysis_min_z && tri_min_z <= analysis_max_z) {
            geometry::Point3D normal = triangle.get_normal();
            if (normal.length() > 0.0) {
                surface_normals.push_back(normal.normalized());
            }
        }
    }

    if (surface_normals.empty()) {
        return false;
    }

    // Check if normals are aligned (indicating flat surface)
    geometry::Point3D avg_normal(0, 0, 0);
    for (const auto& normal : surface_normals) {
        avg_normal = avg_normal + normal;
    }
    avg_normal = avg_normal.normalized();

    // Calculate deviation from average normal
    double total_deviation = 0.0;
    for (const auto& normal : surface_normals) {
        double dot_product = normal.dot(avg_normal);
        double deviation = std::acos(std::clamp(dot_product, -1.0, 1.0));
        total_deviation += deviation;
    }

    double avg_deviation = total_deviation / surface_normals.size();
    double max_allowed_deviation = 10.0 * M_PI / 180.0; // 10 degrees

    return avg_deviation < max_allowed_deviation;
}

double AdvancedLayerGenerator::calculate_optimal_height(
    const LayerHeightAnalysis& analysis,
    const AdvancedLayerConfig& config
) {
    double optimal_height = config.base_layer_height;

    // Adjust for surface complexity
    if (analysis.surface_complexity > 0.5) {
        optimal_height = std::min(optimal_height, config.detail_height_threshold);
    }

    // Adjust for overhang risk
    if (analysis.overhang_risk > 0.5) {
        optimal_height = std::min(optimal_height, config.base_layer_height * 0.7);
    }

    // Adjust for bridge requirements
    if (analysis.bridge_requirement > 0.3 && config.enable_adaptive_bridges) {
        optimal_height = std::min(optimal_height, config.bridge_layer_height);
    }

    // Special handling for surface layers
    if (analysis.is_surface_layer) {
        optimal_height = std::min(optimal_height, config.detail_height_threshold);
    }

    // Ensure within bounds
    optimal_height = std::max(config.min_layer_height,
                             std::min(config.max_layer_height, optimal_height));

    return optimal_height;
}

std::vector<double> AdvancedLayerGenerator::smooth_height_progression(
    const std::vector<double>& heights,
    const AdvancedLayerConfig& config
) {
    if (heights.size() <= 2) {
        return heights;
    }

    std::vector<double> smoothed = heights;
    const double smoothing_factor = 0.3; // 30% smoothing

    // Apply multiple passes of smoothing
    for (int pass = 0; pass < 2; ++pass) {
        std::vector<double> temp = smoothed;

        for (size_t i = 1; i < smoothed.size() - 1; ++i) {
            double prev = temp[i - 1];
            double current = temp[i];
            double next = temp[i + 1];

            // Weighted average with neighbors
            double neighbor_avg = (prev + next) / 2.0;
            smoothed[i] = current * (1.0 - smoothing_factor) + neighbor_avg * smoothing_factor;

            // Ensure bounds are maintained
            smoothed[i] = std::max(config.min_layer_height,
                                 std::min(config.max_layer_height, smoothed[i]));
        }
    }

    return smoothed;
}

void AdvancedLayerGenerator::initialize_gpu_acceleration() {
    // Initialize GPU acceleration with OpenCL
    try {
        opencl_system_ = std::make_unique<OpenCLAccelerationSystem>();
        if (opencl_system_ && opencl_system_->is_initialized()) {
            gpu_initialized_ = true;
            LOG_INFO("GPU acceleration initialized successfully");
        } else {
            gpu_initialized_ = false;
            LOG_WARN("GPU acceleration initialization failed, falling back to CPU");
        }
    } catch (const std::exception& e) {
        gpu_initialized_ = false;
        LOG_ERROR("GPU acceleration initialization error: " + std::string(e.what()));
    }
}

void AdvancedLayerGenerator::shutdown_gpu_acceleration() {
    // Placeholder for GPU cleanup
    gpu_initialized_ = false;
}

bool AdvancedLayerGenerator::gpu_analysis_available() const {
    return gpu_initialized_;
}

void AdvancedLayerGenerator::analyze_layers_parallel(
    const geometry::Mesh& mesh,
    const std::vector<double>& layer_positions,
    std::vector<LayerHeightAnalysis>& analyses
) {
    auto& logger = utils::Logger::instance();
    utils::PerformanceTimer timer;
    timer.start("parallel_layer_analysis");

    analyses.resize(layer_positions.size());

    if (gpu_initialized_ && layer_positions.size() > 50) {
        // Use GPU batch processing for large datasets
        logger.info("🚀 Using GPU-accelerated parallel layer analysis");
        analyze_layers_gpu_batch(mesh, layer_positions, analyses);
    } else if (config_.max_threads > 1 && layer_positions.size() > 10) {
        // Use thread pool for CPU parallel processing
        logger.info("⚡ Using thread pool parallel layer analysis");

        std::vector<std::future<void>> futures;
        futures.reserve(layer_positions.size());

        for (size_t i = 0; i < layer_positions.size(); ++i) {
            futures.push_back(submit_task([this, &mesh, &layer_positions, &analyses, i]() {
                double layer_height = (i < layer_positions.size() - 1) ?
                    layer_positions[i + 1] - layer_positions[i] : config_.base_layer_height;

                analyses[i] = analyze_layer_requirements(
                    mesh, layer_positions[i], layer_height
                );
            }));
        }

        // Wait for all tasks to complete
        for (auto& future : futures) {
            future.wait();
        }
    } else {
        // Sequential processing for small datasets
        logger.info("📝 Using sequential layer analysis");
        for (size_t i = 0; i < layer_positions.size(); ++i) {
            double layer_height = (i < layer_positions.size() - 1) ?
                layer_positions[i + 1] - layer_positions[i] : config_.base_layer_height;

            analyses[i] = analyze_layer_requirements(
                mesh, layer_positions[i], layer_height
            );
        }
    }

    double elapsed_time = timer.end("parallel_layer_analysis");
    parallel_stats_.total_parallel_time += elapsed_time;
    parallel_stats_.parallel_layers_generated += layer_positions.size();

    logger.info("✅ Parallel layer analysis completed in " + std::to_string(elapsed_time) + "ms");
    logger.info("   - Processed " + std::to_string(layer_positions.size()) + " layers");
    logger.info("   - Processing rate: " + std::to_string(layer_positions.size() / elapsed_time * 1000.0) + " layers/sec");
}

void AdvancedLayerGenerator::generate_layers_parallel(
    const geometry::Mesh& mesh,
    const std::vector<double>& layer_heights,
    std::vector<engine::SliceLayer>& layers
) {
    auto& logger = utils::Logger::instance();
    utils::PerformanceTimer timer;
    timer.start("parallel_layer_generation");

    layers.reserve(layer_heights.size());

    if (gpu_initialized_ && layer_heights.size() > 30) {
        // Use GPU batch processing for layer generation
        logger.info("🚀 Using GPU-accelerated parallel layer generation");
        generate_layers_gpu_batch(mesh, layer_heights, layers);
    } else if (config_.max_threads > 1 && layer_heights.size() > 5) {
        // Use thread pool for CPU parallel processing
        logger.info("⚡ Using thread pool parallel layer generation");

        std::vector<std::future<engine::SliceLayer>> futures;
        futures.reserve(layer_heights.size());

        double current_z = 0.0;
        for (size_t i = 0; i < layer_heights.size(); ++i) {
            double z_pos = current_z;
            double height = layer_heights[i];
            current_z += height;

            futures.push_back(submit_task([this, &mesh, z_pos, height, i]() {
                engine::SliceLayer layer(z_pos, height, static_cast<int>(i));

                // Generate raw contours using mesh intersection
                geometry::Polygons contours = intersect_mesh_at_height_simple(mesh, z_pos);
                layer.raw_contours = contours;

                // Set layer-specific properties
                layer.is_first_layer = (i == 0);
                layer.adjusted_line_width = config_.base_layer_height * 2.0; // Simplified

                return layer;
            }));
        }

        // Collect results
        for (auto& future : futures) {
            layers.push_back(future.get());
        }
    } else {
        // Sequential processing for small datasets
        logger.info("📝 Using sequential layer generation");
        double current_z = 0.0;
        for (size_t i = 0; i < layer_heights.size(); ++i) {
            engine::SliceLayer layer(current_z, layer_heights[i], static_cast<int>(i));

            // Generate raw contours using mesh intersection
            geometry::Polygons contours = intersect_mesh_at_height_simple(mesh, current_z);
            layer.raw_contours = contours;

            layer.is_first_layer = (i == 0);
            layer.adjusted_line_width = config_.base_layer_height * 2.0;

            layers.push_back(layer);
            current_z += layer_heights[i];
        }
    }

    double elapsed_time = timer.end("parallel_layer_generation");
    parallel_stats_.total_parallel_time += elapsed_time;
    parallel_stats_.parallel_layers_generated += layer_heights.size();

    logger.info("✅ Parallel layer generation completed in " + std::to_string(elapsed_time) + "ms");
    logger.info("   - Generated " + std::to_string(layers.size()) + " layers");
    logger.info("   - Generation rate: " + std::to_string(layers.size() / elapsed_time * 1000.0) + " layers/sec");
}

void AdvancedLayerGenerator::process_layers_parallel(
    std::vector<engine::SliceLayer>& layers,
    const config::PrintConfig& config
) {
    auto& logger = utils::Logger::instance();
    utils::PerformanceTimer timer;
    timer.start("parallel_layer_processing");

    if (config_.max_threads > 1 && layers.size() > 10) {
        logger.info("⚡ Using parallel layer processing");

        std::vector<std::future<void>> futures;
        futures.reserve(layers.size());

        for (size_t i = 0; i < layers.size(); ++i) {
            futures.push_back(submit_task([this, &layers, &config, i]() {
                engine::SliceLayer& layer = layers[i];

                // Process contours to generate perimeters
                layer.perimeters = generate_layer_perimeters(layer.raw_contours, layer, config);

                // Generate infill areas
                layer.infill_areas = generate_layer_infill(layer.perimeters, layer, config);

                // Calculate layer statistics
                calculate_layer_statistics(layer);

                // Validate layer integrity
                validate_layer_integrity(layer);
            }));
        }

        // Wait for all tasks to complete
        for (auto& future : futures) {
            future.wait();
        }
    } else {
        // Sequential processing
        logger.info("📝 Using sequential layer processing");
        for (auto& layer : layers) {
            // Process contours to generate perimeters
            layer.perimeters = generate_layer_perimeters(layer.raw_contours, layer, config);

            // Generate infill areas
            layer.infill_areas = generate_layer_infill(layer.perimeters, layer, config);

            // Calculate layer statistics
            calculate_layer_statistics(layer);

            // Validate layer integrity
            validate_layer_integrity(layer);
        }
    }

    double elapsed_time = timer.end("parallel_layer_processing");
    parallel_stats_.total_parallel_time += elapsed_time;

    logger.info("✅ Parallel layer processing completed in " + std::to_string(elapsed_time) + "ms");
    logger.info("   - Processed " + std::to_string(layers.size()) + " layers");
    logger.info("   - Processing rate: " + std::to_string(layers.size() / elapsed_time * 1000.0) + " layers/sec");
}

void AdvancedLayerGenerator::analyze_layers_gpu_batch(
    const geometry::Mesh& mesh,
    const std::vector<double>& layer_positions,
    std::vector<LayerHeightAnalysis>& analyses
) {
    auto& logger = utils::Logger::instance();
    utils::PerformanceTimer timer;
    timer.start("gpu_batch_analysis");

    if (!gpu_initialized_ || !opencl_system_) {
        logger.warn("⚠️ GPU not available, falling back to CPU processing");
        analyze_layers_parallel(mesh, layer_positions, analyses);
        return;
    }

    try {
        // Prepare batch data for GPU processing
        size_t batch_size = layer_positions.size();
        std::vector<float> gpu_layer_positions(layer_positions.begin(), layer_positions.end());

        // GPU-accelerated surface complexity analysis
        std::vector<float> gpu_surface_complexity = opencl_system_->batch_surface_complexity_analysis(
            mesh, gpu_layer_positions, config_.base_layer_height
        );

        // GPU-accelerated overhang risk analysis
        std::vector<float> gpu_overhang_risk = opencl_system_->batch_overhang_analysis(
            mesh, gpu_layer_positions, config_.base_layer_height
        );

        // GPU-accelerated bridge detection
        std::vector<float> gpu_bridge_requirement = opencl_system_->batch_bridge_analysis(
            mesh, gpu_layer_positions, config_.base_layer_height
        );

        // Process GPU results and create analyses
        analyses.resize(batch_size);
        for (size_t i = 0; i < batch_size; ++i) {
            LayerHeightAnalysis& analysis = analyses[i];

            // Set GPU-computed values
            analysis.surface_complexity = gpu_surface_complexity[i];
            analysis.overhang_risk = gpu_overhang_risk[i];
            analysis.bridge_requirement = gpu_bridge_requirement[i];

            // Determine special layer types
            analysis.is_surface_layer = is_flat_surface_region(mesh, layer_positions[i], config_.flat_surface_tolerance);
            analysis.is_bridge_layer = analysis.bridge_requirement > 0.3;
            analysis.requires_fine_detail = analysis.surface_complexity > 0.7;

            // Calculate optimal height
            analysis.optimal_height = calculate_optimal_height(analysis, config_);
        }

        double elapsed_time = timer.end("gpu_batch_analysis");
        parallel_stats_.gpu_processing_time += elapsed_time;
        parallel_stats_.gpu_batches_processed++;

        logger.info("✅ GPU batch analysis completed in " + std::to_string(elapsed_time) + "ms");
        logger.info("   - Processed " + std::to_string(batch_size) + " layers on GPU");
        logger.info("   - GPU processing rate: " + std::to_string(batch_size / elapsed_time * 1000.0) + " layers/sec");

    } catch (const std::exception& e) {
        logger.error("❌ GPU batch analysis failed: " + std::string(e.what()));
        logger.info("🔄 Falling back to CPU processing");
        analyze_layers_parallel(mesh, layer_positions, analyses);
    }
}

void AdvancedLayerGenerator::generate_layers_gpu_batch(
    const geometry::Mesh& mesh,
    const std::vector<double>& layer_heights,
    std::vector<engine::SliceLayer>& layers
) {
    auto& logger = utils::Logger::instance();
    utils::PerformanceTimer timer;
    timer.start("gpu_batch_generation");

    if (!gpu_initialized_ || !opencl_system_) {
        logger.warn("⚠️ GPU not available, falling back to CPU processing");
        generate_layers_parallel(mesh, layer_heights, layers);
        return;
    }

    try {
        // Prepare batch data for GPU processing
        std::vector<double> layer_positions;
        double current_z = 0.0;
        for (double height : layer_heights) {
            layer_positions.push_back(current_z);
            current_z += height;
        }

        // GPU-accelerated mesh intersection for all layers
        auto gpu_results = opencl_system_->batch_mesh_intersection(
            mesh, layer_positions, config_.base_layer_height
        );

        // Process GPU results and create layers
        layers.reserve(layer_heights.size());
        for (size_t i = 0; i < layer_heights.size(); ++i) {
            engine::SliceLayer layer(layer_positions[i], layer_heights[i], static_cast<int>(i));

            // Set GPU-computed contours
            layer.raw_contours = gpu_results[i];

            // Set layer properties
            layer.is_first_layer = (i == 0);
            layer.adjusted_line_width = config_.base_layer_height * 2.0;

            layers.push_back(layer);
        }

        double elapsed_time = timer.end("gpu_batch_generation");
        parallel_stats_.gpu_processing_time += elapsed_time;
        parallel_stats_.gpu_batches_processed++;

        logger.info("✅ GPU batch generation completed in " + std::to_string(elapsed_time) + "ms");
        logger.info("   - Generated " + std::to_string(layers.size()) + " layers on GPU");
        logger.info("   - GPU generation rate: " + std::to_string(layers.size() / elapsed_time * 1000.0) + " layers/sec");

    } catch (const std::exception& e) {
        logger.error("❌ GPU batch generation failed: " + std::string(e.what()));
        logger.info("🔄 Falling back to CPU processing");
        generate_layers_parallel(mesh, layer_heights, layers);
    }
}

// =============================================================================
// Public Interface Methods
// =============================================================================

void AdvancedLayerGenerator::set_progress_callback(std::function<void(double)> callback) {
    progress_callback_ = callback;
}

void AdvancedLayerGenerator::set_config(const AdvancedLayerConfig& config) {
    config_ = config;
}

const AdvancedLayerConfig& AdvancedLayerGenerator::get_config() const {
    return config_;
}

void AdvancedLayerGenerator::print_generation_report(const AdaptiveLayerResult& result) const {
    auto& logger = utils::Logger::instance();

    logger.info("📊 ADAPTIVE LAYER GENERATION REPORT");
    logger.info("═══════════════════════════════════════════════════════");
    logger.info("Total Layers: " + std::to_string(result.layer_count));
    logger.info("Total Height: " + std::to_string(result.total_height) + " mm");
    logger.info("Adaptation Score: " + std::to_string(result.adaptation_score));
    logger.info("Generation Time: " + std::to_string(result.generation_time_ms) + " ms");

    // Count special layer types
    int surface_layers = 0;
    int bridge_layers = 0;
    int detail_layers = 0;

    for (const auto& analysis : result.layer_analyses) {
        if (analysis.is_surface_layer) surface_layers++;
        if (analysis.is_bridge_layer) bridge_layers++;
        if (analysis.requires_fine_detail) detail_layers++;
    }

    logger.info("Surface Layers: " + std::to_string(surface_layers));
    logger.info("Bridge Layers: " + std::to_string(bridge_layers));
    logger.info("Detail Layers: " + std::to_string(detail_layers));

    // Height distribution
    double min_height = *std::min_element(result.layer_heights.begin(), result.layer_heights.end());
    double max_height = *std::max_element(result.layer_heights.begin(), result.layer_heights.end());
    double avg_height = std::accumulate(result.layer_heights.begin(), result.layer_heights.end(), 0.0) / result.layer_heights.size();

    logger.info("Height Range: " + std::to_string(min_height) + " - " + std::to_string(max_height) + " mm");
    logger.info("Average Height: " + std::to_string(avg_height) + " mm");
}

std::string AdvancedLayerGenerator::get_algorithm_stats() const {
    std::stringstream ss;
    ss << "AdvancedLayerGenerator Statistics:\n";
    ss << "  Layers Analyzed: " << stats_.layers_analyzed << "\n";
    ss << "  Surface Detections: " << stats_.surface_detections << "\n";
    ss << "  Bridge Detections: " << stats_.bridge_detections << "\n";
    ss << "  Total Analysis Time: " << stats_.total_analysis_time << " ms\n";
    ss << "  Optimization Time: " << stats_.optimization_time << " ms\n";
    ss << "  GPU Available: " << (gpu_initialized_ ? "Yes" : "No") << "\n";
    return ss.str();
}

void AdvancedLayerGenerator::update_progress(double progress) {
    if (progress_callback_) {
        progress_callback_(progress);
    }
}

// =============================================================================
// Factory Functions
// =============================================================================

AdvancedLayerConfig create_quality_config() {
    AdvancedLayerConfig config;
    config.min_layer_height = 0.05;
    config.max_layer_height = 0.20;
    config.base_layer_height = 0.12;
    config.surface_angle_threshold = 30.0;
    config.detail_height_threshold = 0.08;
    config.flat_surface_tolerance = 0.01;
    config.overhang_angle_threshold = 50.0;
    config.bridge_layer_height = 0.06;
    config.enable_adaptive_heights = true;
    config.enable_surface_detection = true;
    config.enable_overhang_detection = true;
    config.minimize_layer_transitions = true;
    config.smooth_height_transitions = true;
    config.max_height_change_rate = 0.3;
    return config;
}

AdvancedLayerConfig create_speed_config() {
    AdvancedLayerConfig config;
    config.min_layer_height = 0.15;
    config.max_layer_height = 0.32;
    config.base_layer_height = 0.28;
    config.surface_angle_threshold = 60.0;
    config.detail_height_threshold = 0.20;
    config.flat_surface_tolerance = 0.05;
    config.overhang_angle_threshold = 70.0;
    config.bridge_layer_height = 0.20;
    config.enable_adaptive_heights = false;  // Disable for speed
    config.enable_surface_detection = false;
    config.enable_overhang_detection = true;
    config.minimize_layer_transitions = true;
    config.smooth_height_transitions = false;
    config.max_height_change_rate = 1.0;
    return config;
}

AdvancedLayerConfig create_balanced_config() {
    AdvancedLayerConfig config;
    config.min_layer_height = 0.08;
    config.max_layer_height = 0.28;
    config.base_layer_height = 0.20;
    config.surface_angle_threshold = 45.0;
    config.detail_height_threshold = 0.12;
    config.flat_surface_tolerance = 0.02;
    config.overhang_angle_threshold = 60.0;
    config.bridge_layer_height = 0.10;
    config.enable_adaptive_heights = true;
    config.enable_surface_detection = true;
    config.enable_overhang_detection = true;
    config.minimize_layer_transitions = true;
    config.smooth_height_transitions = true;
    config.max_height_change_rate = 0.5;
    return config;
}

AdvancedLayerConfig create_detail_config() {
    AdvancedLayerConfig config;
    config.min_layer_height = 0.04;
    config.max_layer_height = 0.16;
    config.base_layer_height = 0.08;
    config.surface_angle_threshold = 25.0;
    config.detail_height_threshold = 0.06;
    config.flat_surface_tolerance = 0.008;
    config.overhang_angle_threshold = 45.0;
    config.bridge_layer_height = 0.05;
    config.enable_adaptive_heights = true;
    config.enable_surface_detection = true;
    config.enable_overhang_detection = true;
    config.minimize_layer_transitions = true;
    config.smooth_height_transitions = true;
    config.max_height_change_rate = 0.2;
    return config;
}

// =============================================================================
// Utility Functions
// =============================================================================

double calculate_adaptation_efficiency(const AdaptiveLayerResult& result) {
    if (result.layer_heights.empty()) {
        return 0.0;
    }

    // Calculate adaptation efficiency based on several factors
    double height_variation = 0.0;
    double avg_height = std::accumulate(result.layer_heights.begin(), result.layer_heights.end(), 0.0) / result.layer_heights.size();

    for (double height : result.layer_heights) {
        height_variation += std::abs(height - avg_height);
    }

    double variation_ratio = height_variation / (result.layer_heights.size() * avg_height);

    // Count special layer adaptations
    int special_layers = 0;
    for (const auto& analysis : result.layer_analyses) {
        if (analysis.is_surface_layer || analysis.is_bridge_layer || analysis.requires_fine_detail) {
            special_layers++;
        }
    }

    double special_ratio = static_cast<double>(special_layers) / result.layer_analyses.size();

    // Combine factors for efficiency score
    double efficiency_score = (variation_ratio * 0.4) + (special_ratio * 0.6);

    return std::min(1.0, efficiency_score);
}

std::vector<double> merge_adjacent_layers(const std::vector<double>& heights, double tolerance) {
    if (heights.size() <= 1) {
        return heights;
    }

    std::vector<double> merged;
    merged.push_back(heights[0]);

    for (size_t i = 1; i < heights.size(); ++i) {
        double last_height = merged.back();
        double current_height = heights[i];

        if (std::abs(current_height - last_height) <= tolerance) {
            // Merge by averaging
            merged.back() = (last_height + current_height) / 2.0;
        } else {
            merged.push_back(current_height);
        }
    }

    return merged;
}

bool validate_layer_heights(const std::vector<double>& heights, const AdvancedLayerConfig& config) {
    if (heights.empty()) {
        return false;
    }

    for (double height : heights) {
        if (height < config.min_layer_height || height > config.max_layer_height) {
            return false;
        }
        if (height <= 0.0) {
            return false;
        }
    }

    return true;
}

// =============================================================================
// Thread Pool Implementation
// =============================================================================

void AdvancedLayerGenerator::initialize_thread_pool(int num_threads) {
    auto& logger = utils::Logger::instance();

    stop_processing_ = false;
    worker_threads_.reserve(num_threads);

    logger.info("🧵 Initializing thread pool with " + std::to_string(num_threads) + " threads");

    for (int i = 0; i < num_threads; ++i) {
        worker_threads_.emplace_back(&AdvancedLayerGenerator::worker_loop, this);
    }
}

void AdvancedLayerGenerator::shutdown_thread_pool() {
    auto& logger = utils::Logger::instance();

    if (!worker_threads_.empty()) {
        logger.info("🛑 Shutting down thread pool");

        // Signal all threads to stop
        stop_processing_ = true;
        processing_cv_.notify_all();

        // Wait for all threads to finish
        for (auto& thread : worker_threads_) {
            if (thread.joinable()) {
                thread.join();
            }
        }

        worker_threads_.clear();
        logger.info("✅ Thread pool shutdown complete");
    }
}

void AdvancedLayerGenerator::worker_loop() {
    auto& logger = utils::Logger::instance();

    logger.debug("🧵 Worker thread started");

    while (!stop_processing_) {
        std::function<void()> task;

        {
            std::unique_lock<std::mutex> lock(queue_mutex_);

            // Wait for a task or stop signal
            processing_cv_.wait(lock, [this]() {
                return !task_queue_.empty() || stop_processing_;
            });

            if (stop_processing_) {
                break;
            }

            if (!task_queue_.empty()) {
                task = std::move(task_queue_.front());
                task_queue_.pop();
            }
        }

        if (task) {
            try {
                task();
            } catch (const std::exception& e) {
                logger.error("❌ Task execution failed: " + std::string(e.what()));
            }
        }
    }

    logger.debug("🧵 Worker thread stopped");
}

template<typename F>
auto AdvancedLayerGenerator::submit_task(F&& task) -> std::future<decltype(task())> {
    using ReturnType = decltype(task());

    auto packaged_task = std::make_shared<std::packaged_task<ReturnType()>>(std::forward<F>(task));
    auto future = packaged_task->get_future();

    {
        std::lock_guard<std::mutex> lock(queue_mutex_);
        task_queue_.emplace([packaged_task]() {
            (*packaged_task)();
        });
    }

    processing_cv_.notify_one();
    return future;
}

// =============================================================================
// Enhanced Public Interface Methods
// =============================================================================

void AdvancedLayerGenerator::print_generation_report(const AdaptiveLayerResult& result) const {
    auto& logger = utils::Logger::instance();

    logger.info("📊 ADAPTIVE LAYER GENERATION REPORT");
    logger.info("═══════════════════════════════════════════════════════");
    logger.info("Total Layers: " + std::to_string(result.layer_count));
    logger.info("Total Height: " + std::to_string(result.total_height) + " mm");
    logger.info("Adaptation Score: " + std::to_string(result.adaptation_score));
    logger.info("Generation Time: " + std::to_string(result.generation_time_ms) + " ms");

    // Count special layer types
    int surface_layers = 0;
    int bridge_layers = 0;
    int detail_layers = 0;

    for (const auto& analysis : result.layer_analyses) {
        if (analysis.is_surface_layer) surface_layers++;
        if (analysis.is_bridge_layer) bridge_layers++;
        if (analysis.requires_fine_detail) detail_layers++;
    }

    logger.info("Surface Layers: " + std::to_string(surface_layers));
    logger.info("Bridge Layers: " + std::to_string(bridge_layers));
    logger.info("Detail Layers: " + std::to_string(detail_layers));

    // Height distribution
    double min_height = *std::min_element(result.layer_heights.begin(), result.layer_heights.end());
    double max_height = *std::max_element(result.layer_heights.begin(), result.layer_heights.end());
    double avg_height = std::accumulate(result.layer_heights.begin(), result.layer_heights.end(), 0.0) / result.layer_heights.size();

    logger.info("Height Range: " + std::to_string(min_height) + " - " + std::to_string(max_height) + " mm");
    logger.info("Average Height: " + std::to_string(avg_height) + " mm");

    // Parallel processing statistics
    if (parallel_stats_.parallel_layers_generated > 0) {
        logger.info("🚀 PARALLEL PROCESSING STATISTICS");
        logger.info("   - Parallel layers generated: " + std::to_string(parallel_stats_.parallel_layers_generated));
        logger.info("   - Total parallel time: " + std::to_string(parallel_stats_.total_parallel_time) + " ms");
        logger.info("   - GPU batches processed: " + std::to_string(parallel_stats_.gpu_batches_processed));
        logger.info("   - GPU processing time: " + std::to_string(parallel_stats_.gpu_processing_time) + " ms");
        logger.info("   - Cache hits: " + std::to_string(parallel_stats_.cache_hits));
        logger.info("   - Cache misses: " + std::to_string(parallel_stats_.cache_misses));

        if (parallel_stats_.total_parallel_time > 0) {
            double efficiency = (parallel_stats_.gpu_processing_time / parallel_stats_.total_parallel_time) * 100.0;
            logger.info("   - GPU acceleration efficiency: " + std::to_string(efficiency) + "%");
        }
    }
}

std::string AdvancedLayerGenerator::get_algorithm_stats() const {
    std::stringstream ss;
    ss << "AdvancedLayerGenerator Statistics:\n";
    ss << "  Layers Analyzed: " << stats_.layers_analyzed << "\n";
    ss << "  Surface Detections: " << stats_.surface_detections << "\n";
    ss << "  Bridge Detections: " << stats_.bridge_detections << "\n";
    ss << "  Total Analysis Time: " << stats_.total_analysis_time << " ms\n";
    ss << "  Optimization Time: " << stats_.optimization_time << " ms\n";
    ss << "  GPU Available: " << (gpu_initialized_ ? "Yes" : "No") << "\n";

    // Add parallel processing statistics
    ss << "Parallel Processing Statistics:\n";
    ss << "  Parallel Layers Generated: " << parallel_stats_.parallel_layers_generated << "\n";
    ss << "  Total Parallel Time: " << parallel_stats_.total_parallel_time << " ms\n";
    ss << "  GPU Batches Processed: " << parallel_stats_.gpu_batches_processed << "\n";
    ss << "  GPU Processing Time: " << parallel_stats_.gpu_processing_time << " ms\n";
    ss << "  Cache Hits: " << parallel_stats_.cache_hits << "\n";
    ss << "  Cache Misses: " << parallel_stats_.cache_misses << "\n";

    return ss.str();
}

// =============================================================================
// Helper Methods for GPU Integration
// =============================================================================

geometry::Polygons AdvancedLayerGenerator::intersect_mesh_at_height_simple(
    const geometry::Mesh& mesh,
    double z_height
) {
    // Simple mesh-plane intersection implementation
    // This would normally use the sophisticated GPU-accelerated system
    geometry::Polygons result;

    for (const auto& triangle : mesh.triangles) {
        double min_z = std::min({triangle.vertices[0].z, triangle.vertices[1].z, triangle.vertices[2].z});
        double max_z = std::max({triangle.vertices[0].z, triangle.vertices[1].z, triangle.vertices[2].z});

        if (z_height >= min_z && z_height <= max_z) {
            // Simple intersection logic - in reality this would be more sophisticated
            geometry::Polygon intersection;
            // Add intersection points (simplified)
            for (int i = 0; i < 3; ++i) {
                const auto& v1 = triangle.vertices[i];
                const auto& v2 = triangle.vertices[(i + 1) % 3];

                if ((v1.z <= z_height && v2.z >= z_height) || (v1.z >= z_height && v2.z <= z_height)) {
                    double t = (z_height - v1.z) / (v2.z - v1.z);
                    geometry::Point3D intersection_point(
                        v1.x + t * (v2.x - v1.x),
                        v1.y + t * (v2.y - v1.y),
                        z_height
                    );
                    intersection.points.push_back(intersection_point);
                }
            }

            if (intersection.points.size() >= 2) {
                result.push_back(intersection);
            }
        }
    }

    return result;
}

geometry::Polygons AdvancedLayerGenerator::generate_layer_perimeters(
    const geometry::Polygons& contours,
    const engine::SliceLayer& layer,
    const config::PrintConfig& config
) {
    // Simplified perimeter generation - would normally use sophisticated algorithms
    geometry::Polygons perimeters;

    for (const auto& contour : contours) {
        if (!contour.points.empty()) {
            // Create perimeter by offsetting contour (simplified)
            geometry::Polygon perimeter = contour;
            // In reality, this would use Clipper2 for proper offsetting
            perimeters.push_back(perimeter);
        }
    }

    return perimeters;
}

geometry::Polygons AdvancedLayerGenerator::generate_layer_infill(
    const geometry::Polygons& boundaries,
    const engine::SliceLayer& layer,
    const config::PrintConfig& config
) {
    // Simplified infill generation - would normally use sophisticated algorithms
    geometry::Polygons infill_areas;

    for (const auto& boundary : boundaries) {
        if (!boundary.points.empty()) {
            // Create infill area (simplified)
            geometry::Polygon infill = boundary;
            // In reality, this would create actual infill patterns
            infill_areas.push_back(infill);
        }
    }

    return infill_areas;
}

void AdvancedLayerGenerator::calculate_layer_statistics(engine::SliceLayer& layer) const {
    // Calculate layer statistics
    layer.contour_area = 0.0;
    for (const auto& contour : layer.raw_contours) {
        // Simplified area calculation
        layer.contour_area += contour.points.size() * 0.1; // Placeholder
    }

    layer.infill_area = layer.contour_area * 0.7; // Simplified
    layer.support_area = 0.0; // Simplified

    // Estimate print time and material usage (simplified)
    layer.estimated_print_time = layer.contour_area * 0.01; // Placeholder
    layer.estimated_material_usage = layer.contour_area * layer.layer_height * 0.001; // Placeholder
}

void AdvancedLayerGenerator::validate_layer_integrity(engine::SliceLayer& layer) const {
    // Validate layer integrity
    if (layer.raw_contours.empty()) {
        log_warn("Layer " + std::to_string(layer.layer_index) + " has no contours");
    }

    if (layer.layer_height <= 0.0) {
        log_error("Layer " + std::to_string(layer.layer_index) + " has invalid height: " + std::to_string(layer.layer_height));
    }
}

void AdvancedLayerGenerator::log_error(const std::string& message) const {
    auto& logger = utils::Logger::instance();
    logger.error(message);
}

void AdvancedLayerGenerator::log_info(const std::string& message) const {
    auto& logger = utils::Logger::instance();
    logger.info(message);
}

void AdvancedLayerGenerator::log_debug(const std::string& message) const {
    auto& logger = utils::Logger::instance();
    logger.debug(message);
}

} // namespace algorithms
} // namespace turbo_snail