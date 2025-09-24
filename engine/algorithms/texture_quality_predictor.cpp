#include "texture_quality_predictor.hpp"
#include <cmath>
#include <algorithm>
#include <numeric>
#include <random>
#include <fstream>
#include <sstream>
#include "../geometry/geometry.hpp"
#include "../config/print_config.hpp"
#include "../utils/logging.hpp"

namespace turbo_snail {
namespace engine {
namespace algorithms {

// ============================================================================
// TextureQualityPredictor Implementation
// ============================================================================

TextureQualityPredictor::TextureQualityPredictor(const TextureQualityConfig& config)
    : config_(config), prediction_accuracy_(0.75), analysis_context_initialized_(false) {

    initialize_prediction_cache();
}

TextureQualityPredictor::~TextureQualityPredictor() {
    cleanup_prediction_cache();
}

SurfaceTextureAnalysis TextureQualityPredictor::predict_texture_quality(
    const std::shared_ptr<geometry::Mesh>& mesh,
    const config::PrintConfig& print_config) {

    SurfaceTextureAnalysis analysis;
    analysis.surface_points_analyzed = mesh->vertices.size();

    utils::PerformanceTimer timer;
    timer.start();

    // Check cache first
    std::string cache_key = "texture_" + std::to_string(mesh->vertices.size()) + "_" +
                           std::to_string(static_cast<int>(print_config.layer_height * 100));

    if (get_cached_prediction(cache_key, analysis)) {
        stats_.cache_hits++;
        analysis.analysis_time_ms = timer.elapsed_ms();
        return analysis;
    }
    stats_.cache_misses++;

    try {
        // Perform prediction based on configuration
        if (config_.enable_ml_prediction && overall_quality_model_.trained) {
            analysis = perform_ml_prediction(mesh, print_config);
        } else {
            analysis = perform_physics_based_prediction(mesh, print_config);
        }

        // Analyze texture distribution
        analysis.texture_distribution = analyze_texture_distribution(mesh);

        // Analyze visual characteristics
        analysis.quality_metrics = analyze_visual_characteristics(mesh, print_config);

        // Predict specific quality metrics
        analysis.surface_roughness_predicted = predict_surface_roughness(mesh, print_config);
        analysis.gloss_level_predicted = predict_gloss_level(mesh, print_config);
        analysis.reflectivity_predicted = calculate_surface_reflectivity(mesh, {geometry::Point3D(1, 1, 1)});

        // Calculate overall scores
        analysis.overall_visual_quality = calculate_overall_quality_score(analysis);
        analysis.confidence_score = calculate_confidence_score(analysis);
        analysis.prediction_confidence = determine_confidence_level(analysis.confidence_score);

        // Generate recommendations
        analysis.quality_recommendations = generate_quality_improvement_suggestions(analysis);

        analysis.analysis_successful = true;

    } catch (const std::exception& e) {
        analysis.analysis_successful = false;
        analysis.analysis_warnings.push_back("Prediction failed: " + std::string(e.what()));
    }

    timer.stop();
    analysis.analysis_time_ms = timer.elapsed_ms();

    // Cache result
    cache_prediction_result(cache_key, analysis);

    // Update statistics
    stats_.predictions_made++;
    stats_.meshes_analyzed++;
    stats_.total_prediction_time += analysis.analysis_time_ms;
    stats_.average_confidence_score =
        (stats_.average_confidence_score * (stats_.predictions_made - 1) + analysis.confidence_score) /
        stats_.predictions_made;

    notify_analysis_complete(analysis);
    return analysis;
}

// ============================================================================
// Core Prediction Algorithms
// ============================================================================

SurfaceTextureAnalysis TextureQualityPredictor::perform_ml_prediction(
    const std::shared_ptr<geometry::Mesh>& mesh,
    const config::PrintConfig& print_config) {

    SurfaceTextureAnalysis analysis;

    if (!overall_quality_model_.trained) {
        return perform_physics_based_prediction(mesh, print_config);
    }

    // Extract features for ML prediction
    std::vector<double> surface_features = extract_surface_features(mesh);
    std::vector<double> print_features = extract_print_features(print_config);

    // Combine features
    std::vector<double> combined_features;
    combined_features.insert(combined_features.end(), surface_features.begin(), surface_features.end());
    combined_features.insert(combined_features.end(), print_features.begin(), print_features.end());

    // Make predictions using ML models
    double predicted_roughness = ml_predict_quality(mesh, print_config, roughness_model_);
    double predicted_gloss = ml_predict_quality(mesh, print_config, gloss_model_);
    double predicted_overall = ml_predict_quality(mesh, print_config, overall_quality_model_);

    analysis.surface_roughness_predicted = predicted_roughness;
    analysis.gloss_level_predicted = predicted_gloss * 100.0; // Scale to 0-100
    analysis.overall_visual_quality = predicted_overall;

    return analysis;
}

SurfaceTextureAnalysis TextureQualityPredictor::perform_physics_based_prediction(
    const std::shared_ptr<geometry::Mesh>& mesh,
    const config::PrintConfig& print_config) {

    SurfaceTextureAnalysis analysis;

    // Calculate mesh properties
    auto bbox = mesh->get_bounding_box();
    double surface_area = calculate_surface_area(mesh);
    double volume = calculate_mesh_volume(mesh);

    // Predict surface roughness based on layer height and material
    double base_roughness = print_config.layer_height * 1000.0; // Convert to micrometers

    // Adjust for material properties
    double material_factor = 1.0;
    if (print_config.material_name.find("PLA") != std::string::npos) {
        material_factor = 0.9; // PLA typically smoother
    } else if (print_config.material_name.find("ABS") != std::string::npos) {
        material_factor = 1.1; // ABS typically rougher
    } else if (print_config.material_name.find("PETG") != std::string::npos) {
        material_factor = 1.0; // PETG neutral
    }

    // Adjust for print speed
    double speed_factor = print_config.print_speed / 60.0; // Normalize to 60mm/s
    speed_factor = std::clamp(speed_factor, 0.5, 2.0);

    analysis.surface_roughness_predicted = base_roughness * material_factor * speed_factor;

    // Predict gloss level based on temperature and material
    double temp_factor = print_config.nozzle_temperature / 220.0; // Normalize to 220°C
    temp_factor = std::clamp(temp_factor, 0.8, 1.2);

    double base_gloss = 60.0; // Base gloss level
    analysis.gloss_level_predicted = base_gloss * material_factor * temp_factor;

    // Predict reflectivity based on surface smoothness
    double smoothness_factor = 1.0 / (1.0 + analysis.surface_roughness_predicted / 10.0);
    analysis.reflectivity_predicted = smoothness_factor * 0.8; // Max 80% reflectivity

    // Calculate overall quality score
    double roughness_score = std::exp(-analysis.surface_roughness_predicted / 20.0);
    double gloss_score = analysis.gloss_level_predicted / 100.0;
    analysis.overall_visual_quality = (roughness_score * 0.6 + gloss_score * 0.4);

    return analysis;
}

// ============================================================================
// Surface Analysis Methods
// ============================================================================

std::map<SurfaceTextureType, double> TextureQualityPredictor::analyze_texture_distribution(
    const std::shared_ptr<geometry::Mesh>& mesh) {

    std::map<SurfaceTextureType, double> distribution;

    // Calculate surface curvature and complexity
    std::vector<double> curvatures = calculate_surface_curvatures(mesh);
    double mean_curvature = std::accumulate(curvatures.begin(), curvatures.end(), 0.0) / curvatures.size();
    double curvature_variance = 0.0;
    for (double curvature : curvatures) {
        curvature_variance += std::pow(curvature - mean_curvature, 2);
    }
    curvature_variance /= curvatures.size();

    // Analyze surface normals for texture classification
    std::vector<geometry::Point3D> normals = calculate_vertex_normals(mesh);
    double normal_uniformity = calculate_normal_uniformity(normals);

    // Classify texture based on analysis
    if (curvature_variance < 0.01 && normal_uniformity > 0.9) {
        distribution[SurfaceTextureType::SMOOTH] = 0.8;
        distribution[SurfaceTextureType::SATIN] = 0.2;
    } else if (curvature_variance < 0.05) {
        distribution[SurfaceTextureType::SATIN] = 0.6;
        distribution[SurfaceTextureType::SMOOTH] = 0.4;
    } else if (curvature_variance < 0.1) {
        distribution[SurfaceTextureType::TEXTURED] = 0.7;
        distribution[SurfaceTextureType::SATIN] = 0.3;
    } else {
        distribution[SurfaceTextureType::GRAINED] = 0.6;
        distribution[SurfaceTextureType::TEXTURED] = 0.4;
    }

    return distribution;
}

std::map<VisualQualityCharacteristic, double> TextureQualityPredictor::analyze_visual_characteristics(
    const std::shared_ptr<geometry::Mesh>& mesh,
    const config::PrintConfig& print_config) {

    std::map<VisualQualityCharacteristic, double> characteristics;

    // Gloss level prediction
    characteristics[VisualQualityCharacteristic::GLOSS_LEVEL] = predict_gloss_level(mesh, print_config) / 100.0;

    // Reflectivity prediction
    characteristics[VisualQualityCharacteristic::REFLECTIVITY] = calculate_surface_reflectivity(mesh, {geometry::Point3D(1, 1, 1)});

    // Surface clarity (inverse of roughness)
    double roughness = predict_surface_roughness(mesh, print_config);
    characteristics[VisualQualityCharacteristic::SURFACE_CLARITY] = std::exp(-roughness / 50.0);

    // Pattern regularity (based on mesh symmetry)
    double symmetry_score = calculate_mesh_symmetry(mesh);
    characteristics[VisualQualityCharacteristic::PATTERN_REGULARITY] = symmetry_score;

    // Visual continuity (based on surface smoothness)
    characteristics[VisualQualityCharacteristic::VISUAL_CONTINUITY] = characteristics[VisualQualityCharacteristic::SURFACE_CLARITY];

    return characteristics;
}

double TextureQualityPredictor::predict_surface_roughness(
    const std::shared_ptr<geometry::Mesh>& mesh,
    const config::PrintConfig& print_config) {

    // Base roughness from layer height
    double base_roughness = print_config.layer_height * 1000.0; // Convert to micrometers

    // Material factor
    double material_factor = 1.0;
    if (print_config.material_name.find("PLA") != std::string::npos) material_factor = 0.85;
    else if (print_config.material_name.find("ABS") != std::string::npos) material_factor = 1.15;
    else if (print_config.material_name.find("PETG") != std::string::npos) material_factor = 0.95;

    // Speed factor
    double speed_factor = print_config.print_speed / 50.0; // Normalize to 50mm/s
    speed_factor = std::clamp(speed_factor, 0.5, 2.0);

    // Temperature factor
    double temp_factor = print_config.nozzle_temperature / 200.0; // Normalize to 200°C
    temp_factor = std::clamp(temp_factor, 0.8, 1.3);

    // Surface complexity factor
    double complexity = calculate_surface_complexity(mesh);
    double complexity_factor = 1.0 + complexity * 0.5;

    double predicted_roughness = base_roughness * material_factor * speed_factor / temp_factor * complexity_factor;
    return std::max(1.0, predicted_roughness); // Minimum 1μm roughness
}

double TextureQualityPredictor::predict_gloss_level(
    const std::shared_ptr<geometry::Mesh>& mesh,
    const config::PrintConfig& print_config) {

    // Base gloss from material
    double base_gloss = 70.0; // Base gloss level (0-100)
    if (print_config.material_name.find("PLA") != std::string::npos) base_gloss = 75.0;
    else if (print_config.material_name.find("ABS") != std::string::npos) base_gloss = 60.0;
    else if (print_config.material_name.find("PETG") != std::string::npos) base_gloss = 65.0;

    // Temperature effect on gloss
    double temp_factor = print_config.nozzle_temperature / 210.0; // Normalize to 210°C
    temp_factor = std::clamp(temp_factor, 0.8, 1.2);

    // Speed effect on gloss
    double speed_factor = 60.0 / print_config.print_speed; // Inverse relationship
    speed_factor = std::clamp(speed_factor, 0.6, 1.4);

    // Layer height effect
    double height_factor = 0.2 / print_config.layer_height; // Thinner layers = higher gloss
    height_factor = std::clamp(height_factor, 0.7, 1.3);

    double predicted_gloss = base_gloss * temp_factor * speed_factor * height_factor;
    return std::clamp(predicted_gloss, 0.0, 100.0);
}

// ============================================================================
// Light Interaction Simulation
// ============================================================================

std::vector<double> TextureQualityPredictor::simulate_light_reflection(
    const std::shared_ptr<geometry::Mesh>& mesh,
    const geometry::Point3D& light_source,
    const geometry::Point3D& viewer_position) {

    std::vector<double> reflection_intensities;

    // Calculate vertex normals
    std::vector<geometry::Point3D> normals = calculate_vertex_normals(mesh);

    for (size_t i = 0; i < mesh->vertices.size(); ++i) {
        const geometry::Point3D& vertex = mesh->vertices[i];
        const geometry::Point3D& normal = normals[i];

        // Calculate light direction
        geometry::Point3D light_dir = (light_source - vertex).normalize();

        // Calculate view direction
        geometry::Point3D view_dir = (viewer_position - vertex).normalize();

        // Calculate reflection direction using Phong reflection model
        geometry::Point3D reflect_dir = light_dir - normal * (2.0 * light_dir.dot(normal));

        // Calculate reflection intensity
        double diffuse = std::max(0.0, normal.dot(light_dir));
        double specular = std::pow(std::max(0.0, view_dir.dot(reflect_dir)), 32.0); // Phong exponent

        double total_intensity = 0.3 * diffuse + 0.7 * specular; // Weighted combination
        reflection_intensities.push_back(total_intensity);
    }

    return reflection_intensities;
}

double TextureQualityPredictor::calculate_surface_reflectivity(
    const std::shared_ptr<geometry::Mesh>& mesh,
    const std::vector<geometry::Point3D>& light_sources) {

    if (light_sources.empty()) {
        return 0.5; // Default reflectivity
    }

    // Use first light source for calculation
    geometry::Point3D light_source = light_sources[0];
    geometry::Point3D viewer_position(0, 0, 100); // Assume viewer above the mesh

    std::vector<double> reflections = simulate_light_reflection(mesh, light_source, viewer_position);

    // Calculate average reflectivity
    double total_reflection = std::accumulate(reflections.begin(), reflections.end(), 0.0);
    double average_reflection = total_reflection / reflections.size();

    return std::clamp(average_reflection, 0.0, 1.0);
}

// ============================================================================
// Machine Learning Methods (Simplified)
// ============================================================================

double TextureQualityPredictor::ml_predict_quality(
    const std::shared_ptr<geometry::Mesh>& mesh,
    const config::PrintConfig& print_config,
    const MLModel& model) {

    if (!model.trained) {
        return 0.5; // Default prediction if model not trained
    }

    // Extract features
    std::vector<double> features = extract_surface_features(mesh);
    std::vector<double> print_features = extract_print_features(print_config);

    // Combine features
    std::vector<double> combined_features = features;
    combined_features.insert(combined_features.end(), print_features.begin(), print_features.end());

    // Simple linear prediction (in practice would use more sophisticated ML)
    double prediction = model.bias;
    for (size_t i = 0; i < std::min(combined_features.size(), model.weights.size()); ++i) {
        prediction += model.weights[i] * combined_features[i];
    }

    return std::clamp(prediction, 0.0, 1.0);
}

std::vector<double> TextureQualityPredictor::extract_surface_features(
    const std::shared_ptr<geometry::Mesh>& mesh) {

    std::vector<double> features;

    // Basic mesh properties
    auto bbox = mesh->get_bounding_box();
    double volume = calculate_mesh_volume(mesh);
    double surface_area = calculate_surface_area(mesh);
    double aspect_ratio = (bbox.max.x - bbox.min.x) / (bbox.max.y - bbox.min.y);

    features.push_back(volume);
    features.push_back(surface_area);
    features.push_back(aspect_ratio);

    // Surface complexity
    double complexity = calculate_surface_complexity(mesh);
    features.push_back(complexity);

    // Curvature statistics
    std::vector<double> curvatures = calculate_surface_curvatures(mesh);
    double mean_curvature = std::accumulate(curvatures.begin(), curvatures.end(), 0.0) / curvatures.size();
    double curvature_std = 0.0;
    for (double curvature : curvatures) {
        curvature_std += std::pow(curvature - mean_curvature, 2);
    }
    curvature_std = std::sqrt(curvature_std / curvatures.size());

    features.push_back(mean_curvature);
    features.push_back(curvature_std);

    return features;
}

std::vector<double> TextureQualityPredictor::extract_print_features(
    const config::PrintConfig& print_config) {

    std::vector<double> features;

    // Basic print parameters
    features.push_back(print_config.layer_height);
    features.push_back(print_config.print_speed);
    features.push_back(print_config.nozzle_temperature);
    features.push_back(print_config.bed_temperature);
    features.push_back(print_config.extrusion_multiplier);

    // Derived parameters
    double volumetric_flow_rate = print_config.print_speed * print_config.layer_height * print_config.nozzle_diameter;
    features.push_back(volumetric_flow_rate);

    double temp_ratio = print_config.nozzle_temperature / print_config.bed_temperature;
    features.push_back(temp_ratio);

    return features;
}

// ============================================================================
// Utility Methods
// ============================================================================

double TextureQualityPredictor::calculate_overall_quality_score(
    const SurfaceTextureAnalysis& analysis) {

    // Weighted combination of quality metrics
    double roughness_score = std::exp(-analysis.surface_roughness_predicted / 25.0);
    double gloss_score = analysis.gloss_level_predicted / 100.0;
    double reflectivity_score = analysis.reflectivity_predicted;

    double overall_score = (roughness_score * 0.4 +
                           gloss_score * 0.3 +
                           reflectivity_score * 0.3);

    return std::clamp(overall_score, 0.0, 1.0);
}

double TextureQualityPredictor::calculate_confidence_score(
    const SurfaceTextureAnalysis& analysis) {

    // Base confidence from prediction consistency
    double consistency_score = 1.0;

    // Check if metrics are consistent with each other
    if (analysis.surface_roughness_predicted > 50.0 && analysis.gloss_level_predicted > 80.0) {
        consistency_score *= 0.7; // Inconsistent: high roughness with high gloss
    }

    // Adjust based on analysis completeness
    double completeness_score = analysis.quality_metrics.size() / 6.0; // 6 main characteristics

    // Calculate final confidence
    double confidence = consistency_score * completeness_score * 0.9 + 0.1; // Minimum 10% confidence
    return std::clamp(confidence, 0.0, 1.0);
}

PredictionConfidence TextureQualityPredictor::determine_confidence_level(double confidence_score) {
    if (confidence_score >= 0.9) return PredictionConfidence::VERY_HIGH;
    if (confidence_score >= 0.8) return PredictionConfidence::HIGH;
    if (confidence_score >= 0.65) return PredictionConfidence::MEDIUM;
    if (confidence_score >= 0.5) return PredictionConfidence::LOW;
    return PredictionConfidence::VERY_LOW;
}

std::vector<std::string> TextureQualityPredictor::generate_quality_improvement_suggestions(
    const SurfaceTextureAnalysis& analysis) {

    std::vector<std::string> suggestions;

    // Roughness-based suggestions
    if (analysis.surface_roughness_predicted > 20.0) {
        suggestions.push_back("Reduce layer height for smoother surface finish");
        suggestions.push_back("Consider using ironing for top surfaces");
        suggestions.push_back("Lower print speed for better layer adhesion");
    }

    // Gloss-based suggestions
    if (analysis.gloss_level_predicted < 50.0) {
        suggestions.push_back("Increase nozzle temperature for better material flow");
        suggestions.push_back("Try printing with slower outer wall speed");
        suggestions.push_back("Consider using glossy filament variant");
    }

    // Overall quality suggestions
    if (analysis.overall_visual_quality < 0.6) {
        suggestions.push_back("Enable quality-oriented print settings");
        suggestions.push_back("Consider post-processing techniques");
        suggestions.push_back("Optimize cooling settings for better layer bonding");
    }

    return suggestions;
}

// ============================================================================
// Mesh Analysis Utilities
// ============================================================================

std::vector<double> TextureQualityPredictor::calculate_surface_curvatures(
    const std::shared_ptr<geometry::Mesh>& mesh) {

    std::vector<double> curvatures(mesh->vertices.size(), 0.0);

    // Simplified curvature calculation
    for (size_t i = 0; i < mesh->vertices.size(); ++i) {
        // Get neighboring vertices (simplified)
        std::vector<size_t> neighbors;
        for (const auto& face : mesh->faces) {
            for (size_t j = 0; j < face.size(); ++j) {
                if (face[j] == i) {
                    neighbors.push_back(face[(j + 1) % face.size()]);
                    neighbors.push_back(face[(j + face.size() - 1) % face.size()]);
                }
            }
        }

        // Remove duplicates
        std::sort(neighbors.begin(), neighbors.end());
        neighbors.erase(std::unique(neighbors.begin(), neighbors.end()), neighbors.end());

        if (neighbors.size() >= 3) {
            // Calculate discrete curvature
            geometry::Point3D center = mesh->vertices[i];
            geometry::Point3D centroid(0, 0, 0);

            for (size_t neighbor_idx : neighbors) {
                centroid = centroid + mesh->vertices[neighbor_idx];
            }
            centroid = centroid / static_cast<double>(neighbors.size());

            double displacement = center.distance_to(centroid);
            curvatures[i] = displacement; // Simplified curvature measure
        }
    }

    return curvatures;
}

std::vector<geometry::Point3D> TextureQualityPredictor::calculate_vertex_normals(
    const std::shared_ptr<geometry::Mesh>& mesh) {

    std::vector<geometry::Point3D> normals(mesh->vertices.size(), geometry::Point3D(0, 0, 0));

    // Calculate face normals and accumulate to vertices
    for (const auto& face : mesh->faces) {
        if (face.size() >= 3) {
            geometry::Point3D v1 = mesh->vertices[face[1]] - mesh->vertices[face[0]];
            geometry::Point3D v2 = mesh->vertices[face[2]] - mesh->vertices[face[0]];
            geometry::Point3D face_normal = v1.cross(v2).normalize();

            for (size_t vertex_idx : face) {
                normals[vertex_idx] = normals[vertex_idx] + face_normal;
            }
        }
    }

    // Normalize accumulated normals
    for (auto& normal : normals) {
        normal = normal.normalize();
    }

    return normals;
}

double TextureQualityPredictor::calculate_surface_area(
    const std::shared_ptr<geometry::Mesh>& mesh) {

    double total_area = 0.0;

    for (const auto& face : mesh->faces) {
        if (face.size() >= 3) {
            geometry::Point3D v1 = mesh->vertices[face[1]] - mesh->vertices[face[0]];
            geometry::Point3D v2 = mesh->vertices[face[2]] - mesh->vertices[face[0]];
            geometry::Point3D normal = v1.cross(v2);
            double area = normal.length() * 0.5;
            total_area += area;
        }
    }

    return total_area;
}

double TextureQualityPredictor::calculate_mesh_volume(
    const std::shared_ptr<geometry::Mesh>& mesh) {

    double volume = 0.0;

    for (const auto& face : mesh->faces) {
        if (face.size() >= 3) {
            const geometry::Point3D& v0 = mesh->vertices[face[0]];
            const geometry::Point3D& v1 = mesh->vertices[face[1]];
            const geometry::Point3D& v2 = mesh->vertices[face[2]];

            // Tetrahedron volume calculation
            double tetra_volume = v0.dot(v1.cross(v2)) / 6.0;
            volume += tetra_volume;
        }
    }

    return std::abs(volume);
}

double TextureQualityPredictor::calculate_surface_complexity(
    const std::shared_ptr<geometry::Mesh>& mesh) {

    // Calculate complexity as ratio of surface area to volume
    double surface_area = calculate_surface_area(mesh);
    double volume = calculate_mesh_volume(mesh);

    if (volume > 0.0) {
        return surface_area / volume;
    }
    return 1.0;
}

double TextureQualityPredictor::calculate_mesh_symmetry(
    const std::shared_ptr<geometry::Mesh>& mesh) {

    // Simplified symmetry calculation
    auto bbox = mesh->get_bounding_box();
    geometry::Point3D center(
        (bbox.min.x + bbox.max.x) / 2.0,
        (bbox.min.y + bbox.max.y) / 2.0,
        (bbox.min.z + bbox.max.z) / 2.0
    );

    // Count symmetric vertex pairs (simplified)
    int symmetric_pairs = 0;
    int total_pairs = 0;

    for (size_t i = 0; i < mesh->vertices.size(); ++i) {
        geometry::Point3D reflected(
            2.0 * center.x - mesh->vertices[i].x,
            2.0 * center.y - mesh->vertices[i].y,
            2.0 * center.z - mesh->vertices[i].z
        );

        // Find matching vertex (simplified - just check if any vertex is close)
        for (size_t j = 0; j < mesh->vertices.size(); ++j) {
            if (i != j && reflected.distance_to(mesh->vertices[j]) < 1.0) {
                symmetric_pairs++;
                break;
            }
        }
        total_pairs++;
    }

    return total_pairs > 0 ? static_cast<double>(symmetric_pairs) / total_pairs : 0.0;
}

double TextureQualityPredictor::calculate_normal_uniformity(
    const std::vector<geometry::Point3D>& normals) {

    if (normals.empty()) {
        return 0.0;
    }

    // Calculate average normal
    geometry::Point3D average_normal(0, 0, 0);
    for (const auto& normal : normals) {
        average_normal = average_normal + normal;
    }
    average_normal = average_normal.normalize();

    // Calculate uniformity as average dot product with average normal
    double uniformity = 0.0;
    for (const auto& normal : normals) {
        uniformity += std::abs(normal.dot(average_normal));
    }

    return uniformity / normals.size();
}

// ============================================================================
// Cache Management
// ============================================================================

void TextureQualityPredictor::initialize_prediction_cache() {
    prediction_cache_.clear();
}

void TextureQualityPredictor::cleanup_prediction_cache() {
    prediction_cache_.clear();
}

void TextureQualityPredictor::cache_prediction_result(
    const std::string& cache_key,
    const SurfaceTextureAnalysis& result) {

    if (config_.enable_prediction_caching) {
        prediction_cache_[cache_key] = result;
    }
}

bool TextureQualityPredictor::get_cached_prediction(
    const std::string& cache_key,
    SurfaceTextureAnalysis& result) const {

    if (!config_.enable_prediction_caching) {
        return false;
    }

    auto it = prediction_cache_.find(cache_key);
    if (it != prediction_cache_.end()) {
        result = it->second;
        return true;
    }

    return false;
}

// ============================================================================
// Configuration Management
// ============================================================================

void TextureQualityPredictor::set_config(const TextureQualityConfig& config) {
    config_ = config;
}

const TextureQualityConfig& TextureQualityPredictor::get_config() const {
    return config_;
}

void TextureQualityPredictor::set_progress_callback(std::function<void(double)> callback) {
    progress_callback_ = callback;
}

void TextureQualityPredictor::set_analysis_callback(std::function<void(const SurfaceTextureAnalysis&)> callback) {
    analysis_callback_ = callback;
}

void TextureQualityPredictor::update_progress(double progress) {
    if (progress_callback_) {
        progress_callback_(progress);
    }
}

void TextureQualityPredictor::notify_analysis_complete(const SurfaceTextureAnalysis& analysis) {
    if (analysis_callback_) {
        analysis_callback_(analysis);
    }
}

// ============================================================================
// Factory Functions
// ============================================================================

TextureQualityConfig create_high_accuracy_prediction_config() {
    TextureQualityConfig config;
    config.enable_ml_prediction = true;
    config.use_historical_data = true;
    config.confidence_threshold = 0.8;
    config.prediction_samples = 200;
    config.analyze_light_interaction = true;
    config.analyze_texture_formation = true;
    config.enable_defect_prediction = true;
    config.enable_quality_optimization = true;
    config.defect_sensitivity = 0.9;
    return config;
}

TextureQualityConfig create_fast_prediction_config() {
    TextureQualityConfig config;
    config.enable_ml_prediction = false;
    config.use_historical_data = false;
    config.confidence_threshold = 0.6;
    config.prediction_samples = 50;
    config.analyze_light_interaction = false;
    config.analyze_texture_formation = false;
    config.enable_defect_prediction = false;
    config.enable_quality_optimization = false;
    config.defect_sensitivity = 0.7;
    return config;
}

TextureQualityConfig create_detailed_analysis_config() {
    TextureQualityConfig config;
    config.enable_ml_prediction = true;
    config.analyze_surface_chemistry = true;
    config.analyze_light_interaction = true;
    config.analyze_texture_formation = true;
    config.analyze_print_dynamics = true;
    config.enable_defect_prediction = true;
    config.prediction_samples = 150;
    config.confidence_threshold = 0.75;
    return config;
}

TextureQualityConfig create_material_focused_config() {
    TextureQualityConfig config;
    config.enable_material_analysis = true;
    config.analyze_surface_chemistry = true;
    config.enable_ml_prediction = true;
    config.minimum_acceptable_quality = 0.7;
    return config;
}

TextureQualityConfig create_aesthetic_focused_config() {
    TextureQualityConfig config;
    config.analyze_light_interaction = true;
    config.enable_quality_optimization = true;
    config.quality_targets[VisualQualityCharacteristic::GLOSS_LEVEL] = 0.8;
    config.quality_targets[VisualQualityCharacteristic::REFLECTIVITY] = 0.7;
    config.prioritize_aesthetics = true;
    return config;
}

// ============================================================================
// Utility Functions
// ============================================================================

std::string texture_type_to_string(SurfaceTextureType type) {
    switch (type) {
        case SurfaceTextureType::SMOOTH: return "Smooth";
        case SurfaceTextureType::MATTE: return "Matte";
        case SurfaceTextureType::SATIN: return "Satin";
        case SurfaceTextureType::TEXTURED: return "Textured";
        case SurfaceTextureType::GRAINED: return "Grained";
        case SurfaceTextureType::WOVEN: return "Woven";
        case SurfaceTextureType::ORGANIC: return "Organic";
        case SurfaceTextureType::INDUSTRIAL: return "Industrial";
        case SurfaceTextureType::CUSTOM: return "Custom";
        default: return "Unknown";
    }
}

SurfaceTextureType string_to_texture_type(const std::string& str) {
    if (str == "Smooth") return SurfaceTextureType::SMOOTH;
    if (str == "Matte") return SurfaceTextureType::MATTE;
    if (str == "Satin") return SurfaceTextureType::SATIN;
    if (str == "Textured") return SurfaceTextureType::TEXTURED;
    if (str == "Grained") return SurfaceTextureType::GRAINED;
    if (str == "Woven") return SurfaceTextureType::WOVEN;
    if (str == "Organic") return SurfaceTextureType::ORGANIC;
    if (str == "Industrial") return SurfaceTextureType::INDUSTRIAL;
    if (str == "Custom") return SurfaceTextureType::CUSTOM;
    return SurfaceTextureType::SMOOTH;
}

std::string confidence_level_to_string(PredictionConfidence level) {
    switch (level) {
        case PredictionConfidence::VERY_LOW: return "Very Low";
        case PredictionConfidence::LOW: return "Low";
        case PredictionConfidence::MEDIUM: return "Medium";
        case PredictionConfidence::HIGH: return "High";
        case PredictionConfidence::VERY_HIGH: return "Very High";
        default: return "Unknown";
    }
}

PredictionConfidence string_to_confidence_level(const std::string& str) {
    if (str == "Very Low") return PredictionConfidence::VERY_LOW;
    if (str == "Low") return PredictionConfidence::LOW;
    if (str == "Medium") return PredictionConfidence::MEDIUM;
    if (str == "High") return PredictionConfidence::HIGH;
    if (str == "Very High") return PredictionConfidence::VERY_HIGH;
    return PredictionConfidence::MEDIUM;
}

} // namespace algorithms
} // namespace engine
} // namespace turbo_snail