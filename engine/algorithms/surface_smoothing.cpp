#include "surface_smoothing.hpp"
#include <cmath>
#include <algorithm>
#include <numeric>
#include <unordered_map>
#include <queue>
#include <thread>
#include <mutex>
#include "../geometry/geometry.hpp"
#include "../config/print_config.hpp"
#include "../utils/logging.hpp"

namespace turbo_snail {
namespace engine {
namespace algorithms {

// ============================================================================
// SurfaceSmoother Implementation
// ============================================================================

SurfaceSmoother::SurfaceSmoother(const SurfaceSmoothingConfig& config)
    : config_(config), acceleration_initialized_(false) {

    initialize_acceleration_structures();
}

SurfaceSmoother::~SurfaceSmoother() {
    cleanup_acceleration_structures();
}

SmoothingAnalysis SurfaceSmoother::smooth_surface(
    const std::shared_ptr<geometry::Mesh>& mesh,
    const std::vector<std::string>& target_regions) {

    SmoothingAnalysis analysis;
    analysis.vertices_processed = mesh->vertices.size();
    analysis.faces_processed = mesh->faces.size();

    utils::PerformanceTimer timer;
    timer.start();

    std::shared_ptr<geometry::Mesh> original_mesh = std::make_shared<geometry::Mesh>(*mesh);
    std::shared_ptr<geometry::Mesh> smoothed_mesh = mesh;

    // Apply selected smoothing method
    switch (config_.method) {
        case SmoothingMethod::GAUSSIAN:
            smoothed_mesh = apply_gaussian_filter(mesh, analysis);
            break;
        case SmoothingMethod::LAPLACIAN:
            smoothed_mesh = apply_laplacian_filter(mesh, analysis);
            break;
        case SmoothingMethod::BILATERAL:
            smoothed_mesh = apply_bilateral_filter(mesh, analysis);
            break;
        case SmoothingMethod::ANISOTROPIC:
            smoothed_mesh = apply_anisotropic_diffusion(mesh, analysis);
            break;
        case SmoothingMethod::CURVATURE_ADAPTIVE:
            smoothed_mesh = apply_curvature_adaptive_filter(mesh, analysis);
            break;
        case SmoothingMethod::HYBRID:
            // Hybrid approach: apply multiple methods
            std::vector<SmoothingMethod> hybrid_methods = {
                SmoothingMethod::GAUSSIAN,
                SmoothingMethod::LAPLACIAN,
                SmoothingMethod::BILATERAL
            };
            smoothed_mesh = apply_hybrid_smoothing(mesh, hybrid_methods);
            break;
    }

    // Analyze smoothing quality
    if (smoothed_mesh && smoothed_mesh != mesh) {
        analysis = analyze_smoothing_quality(original_mesh, smoothed_mesh);
        *mesh = *smoothed_mesh; // Update original mesh
    }

    timer.stop();
    analysis.smoothing_time_ms = timer.elapsed_ms();
    analysis.smoothing_successful = (smoothed_mesh != nullptr);

    // Update statistics
    stats_.smoothing_operations++;
    stats_.meshes_processed++;
    stats_.total_smoothing_time += analysis.smoothing_time_ms;
    if (analysis.overall_quality_score > 0.0) {
        stats_.average_quality_improvement =
            (stats_.average_quality_improvement * (stats_.smoothing_operations - 1) + analysis.overall_quality_score) /
            stats_.smoothing_operations;
    }

    notify_quality_assessment(analysis);
    return analysis;
}

SmoothingAnalysis SurfaceSmoother::apply_gaussian_smoothing(
    const std::shared_ptr<geometry::Mesh>& mesh) {

    SmoothingAnalysis analysis;
    return apply_gaussian_filter(mesh, analysis);
}

SmoothingAnalysis SurfaceSmoother::apply_laplacian_smoothing(
    const std::shared_ptr<geometry::Mesh>& mesh) {

    SmoothingAnalysis analysis;
    return apply_laplacian_filter(mesh, analysis);
}

SmoothingAnalysis SurfaceSmoother::apply_bilateral_smoothing(
    const std::shared_ptr<geometry::Mesh>& mesh) {

    SmoothingAnalysis analysis;
    return apply_bilateral_filter(mesh, analysis);
}

SmoothingAnalysis SurfaceSmoother::apply_anisotropic_smoothing(
    const std::shared_ptr<geometry::Mesh>& mesh) {

    SmoothingAnalysis analysis;
    return apply_anisotropic_diffusion(mesh, analysis);
}

SmoothingAnalysis SurfaceSmoother::apply_curvature_adaptive_smoothing(
    const std::shared_ptr<geometry::Mesh>& mesh) {

    SmoothingAnalysis analysis;
    return apply_curvature_adaptive_filter(mesh, analysis);
}

// ============================================================================
// Core Smoothing Algorithm Implementations
// ============================================================================

std::shared_ptr<geometry::Mesh> SurfaceSmoother::apply_gaussian_filter(
    const std::shared_ptr<geometry::Mesh>& mesh,
    SmoothingAnalysis& analysis) {

    if (!mesh || mesh->vertices.empty()) {
        return nullptr;
    }

    std::shared_ptr<geometry::Mesh> smoothed_mesh = std::make_shared<geometry::Mesh>(*mesh);
    std::vector<geometry::Point3D> new_positions(mesh->vertices.size());

    // Calculate Gaussian weights
    auto gaussian_weight = [sigma = config_.spatial_sigma](double distance) {
        return std::exp(-(distance * distance) / (2.0 * sigma * sigma));
    };

    // Apply Gaussian smoothing
    for (size_t i = 0; i < mesh->vertices.size(); ++i) {
        const geometry::Point3D& vertex = mesh->vertices[i];

        // Get neighboring vertices
        std::vector<size_t> neighbors = get_vertex_neighbors(mesh, i);

        if (neighbors.empty()) {
            new_positions[i] = vertex;
            continue;
        }

        // Calculate weighted average
        geometry::Point3D weighted_sum(0.0, 0.0, 0.0);
        double total_weight = 0.0;

        // Include vertex itself
        weighted_sum = weighted_sum + vertex * gaussian_weight(0.0);
        total_weight += gaussian_weight(0.0);

        // Include neighbors
        for (size_t neighbor_idx : neighbors) {
            const geometry::Point3D& neighbor = mesh->vertices[neighbor_idx];
            double distance = vertex.distance_to(neighbor);
            double weight = gaussian_weight(distance);

            weighted_sum = weighted_sum + neighbor * weight;
            total_weight += weight;
        }

        // Apply smoothing with strength
        if (total_weight > 0.0) {
            geometry::Point3D smoothed_position = weighted_sum / total_weight;
            new_positions[i] = vertex + (smoothed_position - vertex) * config_.smoothing_strength;
        } else {
            new_positions[i] = vertex;
        }
    }

    // Update mesh vertices
    smoothed_mesh->vertices = new_positions;
    return smoothed_mesh;
}

std::shared_ptr<geometry::Mesh> SurfaceSmoother::apply_laplacian_filter(
    const std::shared_ptr<geometry::Mesh>& mesh,
    SmoothingAnalysis& analysis) {

    if (!mesh || mesh->vertices.empty()) {
        return nullptr;
    }

    std::shared_ptr<geometry::Mesh> smoothed_mesh = std::make_shared<geometry::Mesh>(*mesh);

    // Apply iterative Laplacian smoothing
    for (int iter = 0; iter < config_.iterations; ++iter) {
        std::vector<geometry::Point3D> new_positions(mesh->vertices.size());

        for (size_t i = 0; i < mesh->vertices.size(); ++i) {
            const geometry::Point3D& vertex = mesh->vertices[i];

            // Get neighboring vertices
            std::vector<size_t> neighbors = get_vertex_neighbors(mesh, i);

            if (neighbors.empty()) {
                new_positions[i] = vertex;
                continue;
            }

            // Calculate Laplacian (centroid of neighbors)
            geometry::Point3D centroid(0.0, 0.0, 0.0);
            for (size_t neighbor_idx : neighbors) {
                centroid = centroid + mesh->vertices[neighbor_idx];
            }
            centroid = centroid / static_cast<double>(neighbors.size());

            // Apply smoothing with strength
            new_positions[i] = vertex + (centroid - vertex) * config_.smoothing_strength;
        }

        // Update mesh for next iteration
        smoothed_mesh->vertices = new_positions;

        // Check convergence
        if (config_.enable_convergence_check && iter > 0) {
            if (check_convergence(smoothed_mesh, mesh, config_.convergence_threshold)) {
                break;
            }
        }
    }

    return smoothed_mesh;
}

std::shared_ptr<geometry::Mesh> SurfaceSmoother::apply_bilateral_filter(
    const std::shared_ptr<geometry::Mesh>& mesh,
    SmoothingAnalysis& analysis) {

    if (!mesh || mesh->vertices.empty()) {
        return nullptr;
    }

    std::shared_ptr<geometry::Mesh> smoothed_mesh = std::make_shared<geometry::Mesh>(*mesh);
    std::vector<geometry::Point3D> new_positions(mesh->vertices.size());

    // Pre-calculate vertex normals for range filtering
    std::vector<geometry::Point3D> vertex_normals(mesh->vertices.size());
    for (size_t i = 0; i < mesh->vertices.size(); ++i) {
        vertex_normals[i] = calculate_vertex_normal(mesh, i);
    }

    // Bilateral filter weights
    auto spatial_weight = [sigma_s = config_.spatial_sigma](double distance) {
        return std::exp(-(distance * distance) / (2.0 * sigma_s * sigma_s));
    };

    auto range_weight = [sigma_r = config_.range_sigma](double range_diff) {
        return std::exp(-(range_diff * range_diff) / (2.0 * sigma_r * sigma_r));
    };

    // Apply bilateral smoothing
    for (size_t i = 0; i < mesh->vertices.size(); ++i) {
        const geometry::Point3D& vertex = mesh->vertices[i];
        const geometry::Point3D& normal = vertex_normals[i];

        // Get neighboring vertices
        std::vector<size_t> neighbors = get_vertex_neighbors(mesh, i);

        if (neighbors.empty()) {
            new_positions[i] = vertex;
            continue;
        }

        geometry::Point3D weighted_sum(0.0, 0.0, 0.0);
        double total_weight = 0.0;

        // Include vertex itself
        double self_spatial_weight = spatial_weight(0.0);
        double self_range_weight = range_weight(0.0);
        double self_weight = self_spatial_weight * self_range_weight;

        weighted_sum = weighted_sum + vertex * self_weight;
        total_weight += self_weight;

        // Include neighbors
        for (size_t neighbor_idx : neighbors) {
            const geometry::Point3D& neighbor = mesh->vertices[neighbor_idx];

            // Spatial distance
            double spatial_distance = vertex.distance_to(neighbor);
            double spatial_w = spatial_weight(spatial_distance);

            // Range distance (difference in normal direction)
            geometry::Point3D to_neighbor = neighbor - vertex;
            double range_distance = std::abs(to_neighbor.dot(normal));
            double range_w = range_weight(range_distance);

            double total_weight_neighbor = spatial_w * range_w;

            weighted_sum = weighted_sum + neighbor * total_weight_neighbor;
            total_weight += total_weight_neighbor;
        }

        // Apply smoothing with strength
        if (total_weight > 0.0) {
            geometry::Point3D smoothed_position = weighted_sum / total_weight;
            new_positions[i] = vertex + (smoothed_position - vertex) * config_.smoothing_strength;
        } else {
            new_positions[i] = vertex;
        }
    }

    // Update mesh vertices
    smoothed_mesh->vertices = new_positions;
    return smoothed_mesh;
}

std::shared_ptr<geometry::Mesh> SurfaceSmoother::apply_anisotropic_diffusion(
    const std::shared_ptr<geometry::Mesh>& mesh,
    SmoothingAnalysis& analysis) {

    if (!mesh || mesh->vertices.empty()) {
        return nullptr;
    }

    std::shared_ptr<geometry::Mesh> smoothed_mesh = std::make_shared<geometry::Mesh>(*mesh);

    // Calculate initial vertex curvatures
    std::vector<double> curvatures = calculate_vertex_curvatures(mesh);

    // Anisotropic diffusion parameters
    double kappa = config_.diffusion_kappa;
    double dt = config_.diffusion_time_step;

    for (int iter = 0; iter < config_.diffusion_iterations; ++iter) {
        std::vector<geometry::Point3D> new_positions(mesh->vertices.size());

        for (size_t i = 0; i < mesh->vertices.size(); ++i) {
            const geometry::Point3D& vertex = mesh->vertices[i];

            // Get neighboring vertices
            std::vector<size_t> neighbors = get_vertex_neighbors(mesh, i);

            if (neighbors.empty()) {
                new_positions[i] = vertex;
                continue;
            }

            // Calculate diffusion flux
            geometry::Point3D flux(0.0, 0.0, 0.0);

            for (size_t neighbor_idx : neighbors) {
                const geometry::Point3D& neighbor = mesh->vertices[neighbor_idx];
                geometry::Point3D edge = neighbor - vertex;

                // Calculate edge weight based on curvature
                double edge_curvature = std::abs(curvatures[i] - curvatures[neighbor_idx]);
                double conductance = std::exp(-(edge_curvature * edge_curvature) / (kappa * kappa));

                flux = flux + edge * conductance;
            }

            // Apply diffusion equation
            geometry::Point3D new_position = vertex + flux * dt * config_.smoothing_strength;
            new_positions[i] = new_position;
        }

        // Update mesh for next iteration
        smoothed_mesh->vertices = new_positions;

        // Update curvatures for next iteration
        if (iter < config_.diffusion_iterations - 1) {
            curvatures = calculate_vertex_curvatures(smoothed_mesh);
        }
    }

    return smoothed_mesh;
}

std::shared_ptr<geometry::Mesh> SurfaceSmoother::apply_curvature_adaptive_filter(
    const std::shared_ptr<geometry::Mesh>& mesh,
    SmoothingAnalysis& analysis) {

    if (!mesh || mesh->vertices.empty()) {
        return nullptr;
    }

    std::shared_ptr<geometry::Mesh> smoothed_mesh = std::make_shared<geometry::Mesh>(*mesh);

    // Calculate vertex curvatures
    std::vector<double> curvatures = calculate_vertex_curvatures(mesh);

    // Calculate adaptive smoothing strength based on curvature
    std::vector<double> adaptive_strengths(mesh->vertices.size());
    double max_curvature = *std::max_element(curvatures.begin(), curvatures.end());
    double min_curvature = *std::min_element(curvatures.begin(), curvatures.end());

    for (size_t i = 0; i < curvatures.size(); ++i) {
        // Higher curvature = less smoothing to preserve features
        double normalized_curvature = (curvatures[i] - min_curvature) / (max_curvature - min_curvature + 1e-10);
        adaptive_strengths[i] = config_.smoothing_strength * (1.0 - normalized_curvature * config_.curvature_weight);
    }

    // Apply adaptive Laplacian smoothing
    for (int iter = 0; iter < config_.iterations; ++iter) {
        std::vector<geometry::Point3D> new_positions(mesh->vertices.size());

        for (size_t i = 0; i < mesh->vertices.size(); ++i) {
            const geometry::Point3D& vertex = mesh->vertices[i];

            // Get neighboring vertices
            std::vector<size_t> neighbors = get_vertex_neighbors(mesh, i);

            if (neighbors.empty()) {
                new_positions[i] = vertex;
                continue;
            }

            // Calculate adaptive Laplacian
            geometry::Point3D centroid(0.0, 0.0, 0.0);
            for (size_t neighbor_idx : neighbors) {
                centroid = centroid + mesh->vertices[neighbor_idx];
            }
            centroid = centroid / static_cast<double>(neighbors.size());

            // Apply adaptive smoothing strength
            new_positions[i] = vertex + (centroid - vertex) * adaptive_strengths[i];
        }

        // Update mesh for next iteration
        smoothed_mesh->vertices = new_positions;
    }

    return smoothed_mesh;
}

// ============================================================================
// Feature Detection and Quality Assessment
// ============================================================================

std::vector<size_t> SurfaceSmoother::detect_sharp_features(
    const std::shared_ptr<geometry::Mesh>& mesh,
    double threshold_angle) {

    return detect_edges_by_dihedral_angle(mesh, threshold_angle);
}

std::vector<size_t> SurfaceSmoother::detect_edges_by_dihedral_angle(
    const std::shared_ptr<geometry::Mesh>& mesh,
    double threshold_angle) {

    std::vector<size_t> feature_vertices;
    double threshold_rad = threshold_angle * M_PI / 180.0;

    // Build vertex-to-face adjacency
    std::vector<std::vector<size_t>> vertex_faces(mesh->vertices.size());
    for (size_t i = 0; i < mesh->faces.size(); ++i) {
        const auto& face = mesh->faces[i];
        for (size_t j = 0; j < face.size(); ++j) {
            vertex_faces[face[j]].push_back(i);
        }
    }

    // Check dihedral angles for each edge
    for (size_t i = 0; i < mesh->vertices.size(); ++i) {
        const std::vector<size_t>& adjacent_faces = vertex_faces[i];

        if (adjacent_faces.size() < 2) {
            continue;
        }

        // Calculate face normals
        std::vector<geometry::Point3D> face_normals;
        for (size_t face_idx : adjacent_faces) {
            const auto& face = mesh->faces[face_idx];
            if (face.size() >= 3) {
                geometry::Point3D v1 = mesh->vertices[face[1]] - mesh->vertices[face[0]];
                geometry::Point3D v2 = mesh->vertices[face[2]] - mesh->vertices[face[0]];
                geometry::Point3D normal = v1.cross(v2).normalize();
                face_normals.push_back(normal);
            }
        }

        // Check dihedral angles between adjacent faces
        bool is_sharp_edge = false;
        for (size_t j = 0; j < face_normals.size(); ++j) {
            for (size_t k = j + 1; k < face_normals.size(); ++k) {
                double dot_product = face_normals[j].dot(face_normals[k]);
                dot_product = std::clamp(dot_product, -1.0, 1.0);
                double angle = std::acos(std::abs(dot_product));

                if (angle > threshold_rad) {
                    is_sharp_edge = true;
                    break;
                }
            }
            if (is_sharp_edge) break;
        }

        if (is_sharp_edge) {
            feature_vertices.push_back(i);
        }
    }

    return feature_vertices;
}

std::vector<double> SurfaceSmoother::calculate_vertex_curvatures(
    const std::shared_ptr<geometry::Mesh>& mesh) {

    std::vector<double> curvatures(mesh->vertices.size(), 0.0);

    for (size_t i = 0; i < mesh->vertices.size(); ++i) {
        const geometry::Point3D& vertex = mesh->vertices[i];

        // Get neighboring vertices
        std::vector<size_t> neighbors = get_vertex_neighbors(mesh, i);

        if (neighbors.size() < 3) {
            continue;
        }

        // Calculate discrete mean curvature using cotangent weights
        double mean_curvature = 0.0;
        geometry::Point3D vertex_normal = calculate_vertex_normal(mesh, i);

        for (size_t j = 0; j < neighbors.size(); ++j) {
            size_t neighbor_idx = neighbors[j];
            size_t next_neighbor_idx = neighbors[(j + 1) % neighbors.size()];

            const geometry::Point3D& neighbor = mesh->vertices[neighbor_idx];
            const geometry::Point3D& next_neighbor = mesh->vertices[next_neighbor_idx];

            // Calculate cotangent weights (simplified)
            geometry::Point3D v1 = neighbor - vertex;
            geometry::Point3D v2 = next_neighbor - vertex;

            double cot_alpha = 0.0; // Simplified calculation
            double cot_beta = 0.0;

            // Mean curvature flow
            geometry::Point3D laplacian = (neighbor - vertex) * cot_alpha +
                                         (next_neighbor - vertex) * cot_beta;
            mean_curvature += laplacian.dot(vertex_normal);
        }

        curvatures[i] = mean_curvature / static_cast<double>(neighbors.size());
    }

    return curvatures;
}

SmoothingAnalysis SurfaceSmoother::analyze_smoothing_quality(
    const std::shared_ptr<geometry::Mesh>& original_mesh,
    const std::shared_ptr<geometry::Mesh>& smoothed_mesh) {

    SmoothingAnalysis analysis;

    if (!original_mesh || !smoothed_mesh ||
        original_mesh->vertices.size() != smoothed_mesh->vertices.size()) {
        return analysis;
    }

    // Calculate surface roughness
    double original_roughness = calculate_surface_roughness(original_mesh);
    double smoothed_roughness = calculate_surface_roughness(smoothed_mesh);
    analysis.roughness_reduction = (original_roughness - smoothed_roughness) / original_roughness;

    // Calculate feature preservation
    double feature_score = calculate_feature_preservation_score(original_mesh, smoothed_mesh);
    analysis.feature_preservation_score = feature_score;

    // Calculate volume conservation
    double volume_conservation = calculate_volume_conservation(original_mesh, smoothed_mesh);
    analysis.volume_change_percent = (1.0 - volume_conservation) * 100.0;

    // Calculate maximum displacement
    double max_disp = 0.0;
    double total_disp = 0.0;
    for (size_t i = 0; i < original_mesh->vertices.size(); ++i) {
        double displacement = original_mesh->vertices[i].distance_to(smoothed_mesh->vertices[i]);
        max_disp = std::max(max_disp, displacement);
        total_disp += displacement;
    }
    analysis.max_displacement = max_disp;
    analysis.total_displacement = total_disp;

    // Calculate overall quality score
    analysis.quality_metrics[SmoothingQualityMetric::SURFACE_ROUGHNESS] = analysis.roughness_reduction;
    analysis.quality_metrics[SmoothingQualityMetric::FEATURE_PRESERVATION] = feature_score;
    analysis.quality_metrics[SmoothingQualityMetric::VOLUME_CONSERVATION] = volume_conservation;

    analysis.overall_quality_score = (analysis.roughness_reduction * 0.4 +
                                    feature_score * 0.4 +
                                    volume_conservation * 0.2);

    return analysis;
}

double SurfaceSmoother::calculate_surface_roughness(
    const std::shared_ptr<geometry::Mesh>& mesh) {

    if (!mesh || mesh->vertices.empty()) {
        return 0.0;
    }

    // Calculate surface roughness as standard deviation of vertex positions
    // relative to a fitted plane (simplified approach)

    // Calculate centroid
    geometry::Point3D centroid(0.0, 0.0, 0.0);
    for (const auto& vertex : mesh->vertices) {
        centroid = centroid + vertex;
    }
    centroid = centroid / static_cast<double>(mesh->vertices.size());

    // Calculate variance in Z direction (simplified roughness metric)
    double sum_squared_deviation = 0.0;
    for (const auto& vertex : mesh->vertices) {
        double deviation = vertex.z - centroid.z;
        sum_squared_deviation += deviation * deviation;
    }

    double variance = sum_squared_deviation / static_cast<double>(mesh->vertices.size());
    return std::sqrt(variance); // Standard deviation as roughness measure
}

double SurfaceSmoother::calculate_feature_preservation_score(
    const std::shared_ptr<geometry::Mesh>& original_mesh,
    const std::shared_ptr<geometry::Mesh>& smoothed_mesh) {

    // Detect sharp features in both meshes
    auto original_features = detect_sharp_features(original_mesh, 30.0);
    auto smoothed_features = detect_sharp_features(smoothed_mesh, 30.0);

    if (original_features.empty()) {
        return 1.0; // No features to preserve
    }

    // Calculate overlap between original and smoothed features
    int preserved_features = 0;
    double tolerance = 2.0; // 2mm tolerance for feature preservation

    for (size_t original_idx : original_features) {
        const geometry::Point3D& original_vertex = original_mesh->vertices[original_idx];

        for (size_t smoothed_idx : smoothed_features) {
            const geometry::Point3D& smoothed_vertex = smoothed_mesh->vertices[smoothed_idx];

            if (original_vertex.distance_to(smoothed_vertex) < tolerance) {
                preserved_features++;
                break;
            }
        }
    }

    return static_cast<double>(preserved_features) / static_cast<double>(original_features.size());
}

// ============================================================================
// Utility Methods
// ============================================================================

std::vector<size_t> SurfaceSmoother::get_vertex_neighbors(
    const std::shared_ptr<geometry::Mesh>& mesh,
    size_t vertex_index) {

    std::vector<size_t> neighbors;

    // Build adjacency list (simplified approach)
    for (const auto& face : mesh->faces) {
        for (size_t i = 0; i < face.size(); ++i) {
            if (face[i] == vertex_index) {
                size_t prev_idx = face[(i + face.size() - 1) % face.size()];
                size_t next_idx = face[(i + 1) % face.size()];

                neighbors.push_back(prev_idx);
                neighbors.push_back(next_idx);
            }
        }
    }

    // Remove duplicates
    std::sort(neighbors.begin(), neighbors.end());
    neighbors.erase(std::unique(neighbors.begin(), neighbors.end()), neighbors.end());

    return neighbors;
}

geometry::Point3D SurfaceSmoother::calculate_vertex_normal(
    const std::shared_ptr<geometry::Mesh>& mesh,
    size_t vertex_index) {

    geometry::Point3D normal(0.0, 0.0, 0.0);
    int face_count = 0;

    for (const auto& face : mesh->faces) {
        bool vertex_in_face = false;
        for (size_t vertex_idx : face) {
            if (vertex_idx == vertex_index) {
                vertex_in_face = true;
                break;
            }
        }

        if (vertex_in_face && face.size() >= 3) {
            // Calculate face normal
            geometry::Point3D v1 = mesh->vertices[face[1]] - mesh->vertices[face[0]];
            geometry::Point3D v2 = mesh->vertices[face[2]] - mesh->vertices[face[0]];
            geometry::Point3D face_normal = v1.cross(v2).normalize();

            normal = normal + face_normal;
            face_count++;
        }
    }

    if (face_count > 0) {
        normal = normal / static_cast<double>(face_count);
        return normal.normalize();
    }

    return geometry::Point3D(0.0, 0.0, 1.0); // Default normal
}

bool SurfaceSmoother::check_convergence(
    const std::shared_ptr<geometry::Mesh>& mesh,
    const std::shared_ptr<geometry::Mesh>& previous_mesh,
    double threshold) {

    if (!mesh || !previous_mesh || mesh->vertices.size() != previous_mesh->vertices.size()) {
        return false;
    }

    double max_displacement = 0.0;
    for (size_t i = 0; i < mesh->vertices.size(); ++i) {
        double displacement = mesh->vertices[i].distance_to(previous_mesh->vertices[i]);
        max_displacement = std::max(max_displacement, displacement);
    }

    return max_displacement < threshold;
}

void SurfaceSmoother::initialize_acceleration_structures() {
    // Initialize spatial acceleration structures if needed
    acceleration_initialized_ = true;
}

void SurfaceSmoother::cleanup_acceleration_structures() {
    // Clean up acceleration structures
    acceleration_initialized_ = false;
}

void SurfaceSmoother::update_progress(double progress) {
    if (progress_callback_) {
        progress_callback_(progress);
    }
}

void SurfaceSmoother::notify_quality_assessment(const SmoothingAnalysis& analysis) {
    if (quality_callback_) {
        quality_callback_(analysis);
    }
}

// ============================================================================
// Configuration Management
// ============================================================================

void SurfaceSmoother::set_config(const SurfaceSmoothingConfig& config) {
    config_ = config;
}

const SurfaceSmoothingConfig& SurfaceSmoother::get_config() const {
    return config_;
}

void SurfaceSmoother::set_smoothing_method(SmoothingMethod method) {
    config_.method = method;
}

void SurfaceSmoother::set_progress_callback(std::function<void(double)> callback) {
    progress_callback_ = callback;
}

void SurfaceSmoother::set_quality_callback(std::function<void(const SmoothingAnalysis&)> callback) {
    quality_callback_ = callback;
}

// ============================================================================
// Factory Functions
// ============================================================================

SurfaceSmoothingConfig create_high_quality_smoothing_config() {
    SurfaceSmoothingConfig config;
    config.method = SmoothingMethod::HYBRID;
    config.smoothing_strength = 0.6;
    config.iterations = 5;
    config.spatial_sigma = 1.2;
    config.range_sigma = 0.08;
    config.preserve_features = true;
    config.preserve_volume = true;
    config.adaptive_smoothing = true;
    config.feature_threshold = 0.05;
    config.curvature_weight = 0.4;
    config.max_displacement = 0.05;
    config.convergence_threshold = 1e-6;
    return config;
}

SurfaceSmoothingConfig create_feature_preserving_config() {
    SurfaceSmoothingConfig config;
    config.method = SmoothingMethod::BILATERAL;
    config.smoothing_strength = 0.4;
    config.iterations = 3;
    config.spatial_sigma = 1.0;
    config.range_sigma = 0.05;
    config.preserve_features = true;
    config.feature_threshold = 0.02;
    config.curvature_weight = 0.6;
    return config;
}

SurfaceSmoothingConfig create_volume_preserving_config() {
    SurfaceSmoothingConfig config;
    config.method = SmoothingMethod::LAPLACIAN;
    config.smoothing_strength = 0.3;
    config.iterations = 2;
    config.preserve_volume = true;
    config.max_displacement = 0.02;
    return config;
}

SurfaceSmoothingConfig create_fast_smoothing_config() {
    SurfaceSmoothingConfig config;
    config.method = SmoothingMethod::GAUSSIAN;
    config.smoothing_strength = 0.5;
    config.iterations = 1;
    config.spatial_sigma = 1.5;
    config.enable_convergence_check = false;
    return config;
}

SurfaceSmoothingConfig create_adaptive_smoothing_config() {
    SurfaceSmoothingConfig config;
    config.method = SmoothingMethod::CURVATURE_ADAPTIVE;
    config.smoothing_strength = 0.5;
    config.iterations = 4;
    config.adaptive_smoothing = true;
    config.curvature_weight = 0.5;
    config.feature_threshold = 0.1;
    return config;
}

} // namespace algorithms
} // namespace engine
} // namespace turbo_snail