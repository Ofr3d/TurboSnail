/**
 * @file seam_painting.cpp
 * @brief Implementation of seam painting engine for professional multi-material printing
 */

#include "seam_painting.hpp"
#include <algorithm>
#include <cmath>
#include <random>
#include <chrono>
#include <sstream>
#include <iomanip>

namespace turbo_snail {
namespace multimat {

// SeamConstraint implementation
bool SeamConstraint::is_valid_at(const geometry::Point3D& point) const {
    double distance = std::sqrt(
        std::pow(point.x - position.x, 2) +
        std::pow(point.y - position.y, 2) +
        std::pow(point.z - position.z, 2)
    );

    switch (type) {
        case Type::PREFERRED:
            return distance <= weight * 10.0; // 10mm influence radius
        case Type::AVOID:
            return distance > weight * 5.0;   // 5mm avoidance radius
        case Type::REQUIRED:
            return distance <= weight * 2.0;  // 2mm requirement radius
        default:
            return true;
    }
}

double SeamConstraint::calculate_penalty(const geometry::Point3D& point) const {
    double distance = std::sqrt(
        std::pow(point.x - position.x, 2) +
        std::pow(point.y - position.y, 2) +
        std::pow(point.z - position.z, 2)
    );

    switch (type) {
        case Type::PREFERRED:
            return std::max(0.0, 1.0 - distance / (weight * 10.0));
        case Type::AVOID:
            return distance < weight * 5.0 ? weight * (1.0 - distance / (weight * 5.0)) : 0.0;
        case Type::REQUIRED:
            return distance > weight * 2.0 ? 1000.0 : 0.0;
        default:
            return 0.0;
    }
}

// SeamBrush implementation
void SeamBrush::apply_constraint(SeamConstraint& constraint, const geometry::Point3D& center) const {
    double influence = calculate_influence(constraint.position, center);
    if (is_additive) {
        constraint.weight = std::min(1.0, constraint.weight + influence * strength);
    } else {
        constraint.weight = std::max(0.0, constraint.weight - influence * strength);
    }
}

double SeamBrush::calculate_influence(const geometry::Point3D& point, const geometry::Point3D& center) const {
    double distance = std::sqrt(
        std::pow(point.x - center.x, 2) +
        std::pow(point.y - center.y, 2) +
        std::pow(point.z - center.z, 2)
    );

    if (distance > radius + falloff) {
        return 0.0;
    }

    if (distance <= radius) {
        return strength;
    }

    // Linear falloff
    double falloff_distance = distance - radius;
    return strength * (1.0 - falloff_distance / falloff);
}

// SeamPlacement implementation
bool SeamPlacement::is_valid() const {
    return face_index >= 0 && quality_score > 0.0;
}

double SeamPlacement::calculate_visibility_score() const {
    // Simple visibility score based on quality
    return quality_score * 0.8; // 80% of quality score affects visibility
}

double SeamPlacement::calculate_accessibility_score() const {
    // Accessibility score based on position and constraints
    double score = 1.0;

    // Penalty for each hard constraint not satisfied
    for (const auto& constraint : applied_constraints) {
        if (constraint.is_hard_constraint && !constraint.is_valid_at(position)) {
            score -= 0.3;
        }
    }

    return std::max(0.0, score);
}

// LayerSeamData implementation
double LayerSeamData::calculate_complexity_score() const {
    // Calculate complexity based on number of seams and layer bounds
    double base_complexity = seams.size() * 0.1;

    // Add complexity based on layer area
    double layer_area = (layer_bounds_max.x - layer_bounds_min.x) *
                       (layer_bounds_max.y - layer_bounds_min.y);
    double area_complexity = std::log10(layer_area + 1.0) * 0.2;

    return std::min(1.0, base_complexity + area_complexity);
}

std::vector<geometry::Point3D> LayerSeamData::find_candidate_positions() const {
    std::vector<geometry::Point3D> candidates;

    // Generate candidate positions in a grid pattern
    double grid_spacing = 5.0; // 5mm grid
    for (double x = layer_bounds_min.x; x <= layer_bounds_max.x; x += grid_spacing) {
        for (double y = layer_bounds_min.y; y <= layer_bounds_max.y; y += grid_spacing) {
            candidates.push_back(geometry::Point3D{x, y, layer_height});
        }
    }

    return candidates;
}

// SeamPaintingEngine implementation
SeamPaintingEngine::SeamPaintingEngine() {
    // Initialize default configuration
    config_.strategy = SeamStrategy::GEOMETRY_AWARE;
    config_.default_brush = SeamBrush{
        5.0,    // radius
        0.8,    // strength
        2.0,    // falloff
        true,   // is_additive
        SeamBrush::Shape::CIRCULAR
    };
    config_.paint_resolution = 1.0;
    config_.enable_real_time_preview = true;
    config_.show_candidate_positions = true;
    config_.enable_edge_constraints = true;
    config_.enable_curvature_constraints = true;
    config_.enable_material_constraints = true;
    config_.enable_multi_layer_optimization = true;
    config_.optimization_lookahead_layers = 3;
    config_.optimization_tolerance = 0.1;
    config_.minimum_seam_quality = 0.3;
    config_.enable_auto_refinement = true;
    config_.maximum_refinement_iterations = 5;
}

std::vector<SeamPlacement> SeamPaintingEngine::paint_seams(
    const MultiMaterialMesh& mesh,
    const SeamPaintingConfig& config) {

    config_ = config;
    update_progress(0.0);

    std::vector<SeamPlacement> seams;

    try {
        // Use primary strategy
        seams = paint_with_strategy(config.strategy, mesh, config);

        // If primary strategy fails, try fallback strategies
        if (seams.empty() && !config.fallback_strategies.empty()) {
            for (const auto& fallback_strategy : config.fallback_strategies) {
                seams = paint_with_strategy(fallback_strategy, mesh, config);
                if (!seams.empty()) {
                    break;
                }
            }
        }

        // Optimize seam placements
        if (config.enable_multi_layer_optimization) {
            optimize_seam_placement(seams, mesh, config);
        }

        // Auto-refinement
        if (config.enable_auto_refinement) {
            for (auto& seam : seams) {
                refine_seam_placement(seam, mesh, config);
            }
        }

        update_progress(1.0);

    } catch (const std::exception& e) {
        log_debug_message("Error in seam painting: " + std::string(e.what()));
    }

    return seams;
}

std::vector<LayerSeamData> SeamPaintingEngine::paint_layer_seams(
    const MultiMaterialMesh& mesh,
    const std::vector<double>& layer_heights,
    const SeamPaintingConfig& config) {

    config_ = config;
    std::vector<LayerSeamData> layer_data;

    update_progress(0.0);

    for (size_t i = 0; i < layer_heights.size(); ++i) {
        LayerSeamData data;
        data.layer_index = static_cast<int>(i);
        data.layer_height = layer_heights[i];

        // Find bounds for this layer
        // In a real implementation, this would involve actual mesh slicing
        data.layer_bounds_min = geometry::Point3D{-100, -100, layer_heights[i]};
        data.layer_bounds_max = geometry::Point3D{100, 100, layer_heights[i]};

        // Paint seams for this layer
        std::vector<SeamPlacement> layer_seams = paint_layer_specific_seams(mesh, i, config);
        data.seams = layer_seams;

        layer_data.push_back(data);

        // Update progress
        double progress = (i + 1.0) / layer_heights.size();
        update_progress(progress);
    }

    return layer_data;
}

bool SeamPaintingEngine::paint_seam_interactive(
    const geometry::Point3D& position,
    const SeamBrush& brush,
    MultiMaterialMesh& mesh) {

    // Find nearby faces
    std::vector<int> nearby_faces = find_nearby_faces(position, brush.radius, mesh);

    if (nearby_faces.empty()) {
        return false;
    }

    // Apply brush effects to constraints
    for (const auto& constraint : constraints_) {
        brush.apply_constraint(constraint, position);
    }

    // Create new seam placement if brushing on valid face
    for (int face_index : nearby_faces) {
        if (face_index >= 0 && face_index < static_cast<int>(mesh.triangles.size())) {
            SeamPlacement seam;
            seam.face_index = face_index;
            seam.position = position;
            seam.quality_score = brush.strength;
            seam.reasons.push_back("Interactive placement");

            // Apply constraints
            for (const auto& constraint : constraints_) {
                if (constraint.is_valid_at(position)) {
                    seam.applied_constraints.push_back(constraint);
                }
            }

            // Store seam in mesh (implementation depends on mesh structure)
            // This is a simplified version - actual implementation would store seams in mesh
            log_debug_message("Interactive seam placement at position (" +
                            std::to_string(position.x) + ", " +
                            std::to_string(position.y) + ", " +
                            std::to_string(position.z) + ")");

            return true;
        }
    }

    return false;
}

bool SeamPaintingEngine::erase_seam_interactive(
    const geometry::Point3D& position,
    const SeamBrush& brush,
    MultiMaterialMesh& mesh) {

    // Find nearby faces
    std::vector<int> nearby_faces = find_nearby_faces(position, brush.radius, mesh);

    if (nearby_faces.empty()) {
        return false;
    }

    // Remove constraints in the area
    constraints_.erase(
        std::remove_if(constraints_.begin(), constraints_.end(),
            [&position, &brush](const SeamConstraint& constraint) {
                double distance = std::sqrt(
                    std::pow(constraint.position.x - position.x, 2) +
                    std::pow(constraint.position.y - position.y, 2) +
                    std::pow(constraint.position.z - position.z, 2)
                );
                return distance <= brush.radius;
            }),
        constraints_.end()
    );

    log_debug_message("Erased seams and constraints at position (" +
                    std::to_string(position.x) + ", " +
                    std::to_string(position.y) + ", " +
                    std::to_string(position.z) + ")");

    return true;
}

void SeamPaintingEngine::add_constraint(const SeamConstraint& constraint) {
    constraints_.push_back(constraint);
}

void SeamPaintingEngine::remove_constraint(const std::string& constraint_id) {
    constraints_.erase(
        std::remove_if(constraints_.begin(), constraints_.end(),
            [&constraint_id](const SeamConstraint& constraint) {
                return constraint.description == constraint_id;
            }),
        constraints_.end()
    );
}

void SeamPaintingEngine::clear_constraints() {
    constraints_.clear();
}

std::vector<SeamConstraint> SeamPaintingEngine::get_constraints() const {
    return constraints_;
}

std::vector<SeamPlacement> SeamPaintingEngine::paint_with_strategy(
    SeamStrategy strategy,
    const MultiMaterialMesh& mesh,
    const SeamPaintingConfig& config) {

    switch (strategy) {
        case SeamStrategy::SMART_RANDOM:
            return paint_smart_random(mesh, config);
        case SeamStrategy::GEOMETRY_AWARE:
            return paint_geometry_aware(mesh, config);
        case SeamStrategy::MATERIAL_AWARE:
            return paint_material_aware(mesh, config);
        default:
            log_debug_message("Unsupported seam strategy: " + std::to_string(static_cast<int>(strategy)));
            return {};
    }
}

std::vector<SeamPlacement> SeamPaintingEngine::paint_smart_random(
    const MultiMaterialMesh& mesh,
    const SeamPaintingConfig& config) {

    std::vector<SeamPlacement> seams;
    std::random_device rd;
    std::mt19937 gen(rd());

    // Generate random candidate positions
    std::vector<geometry::Point3D> candidates;
    for (const auto& triangle : mesh.triangles) {
        // Generate random point on triangle
        double u = std::uniform_real_distribution<double>(0.0, 1.0)(gen);
        double v = std::uniform_real_distribution<double>(0.0, 1.0 - u)(gen);

        geometry::Point3D point = triangle.v0 + u * (triangle.v1 - triangle.v0) + v * (triangle.v2 - triangle.v0);
        candidates.push_back(point);
    }

    // Evaluate and select best positions
    for (const auto& candidate : candidates) {
        SeamPlacement seam;
        seam.position = candidate;
        seam.face_index = 0; // Simplified - would need actual face index
        seam.quality_score = evaluate_candidate_position(candidate, mesh);

        if (seam.quality_score >= config.minimum_seam_quality) {
            seams.push_back(seam);
        }
    }

    // Sort by quality and select top placements
    std::sort(seams.begin(), seams.end(),
        [](const SeamPlacement& a, const SeamPlacement& b) {
            return a.quality_score > b.quality_score;
        });

    // Limit number of seams based on mesh complexity
    size_t max_seams = std::max(static_cast<size_t>(1), mesh.triangles.size() / 100);
    if (seams.size() > max_seams) {
        seams.resize(max_seams);
    }

    return seams;
}

std::vector<SeamPlacement> SeamPaintingEngine::paint_geometry_aware(
    const MultiMaterialMesh& mesh,
    const SeamPaintingConfig& config) {

    std::vector<SeamPlacement> seams;

    // Analyze mesh geometry to find optimal seam positions
    for (size_t i = 0; i < mesh.triangles.size(); ++i) {
        const auto& triangle = mesh.triangles[i];

        // Calculate triangle properties
        geometry::Point3D center = triangle.get_center();
        double edge_strength = calculate_edge_strength(center, mesh);
        double curvature = calculate_curvature_at_point(center, mesh);

        // Create seam placement
        SeamPlacement seam;
        seam.face_index = static_cast<int>(i);
        seam.position = center;

        // Quality score based on geometry
        seam.quality_score = 0.5; // Base score
        seam.quality_score += edge_strength * 0.3; // Bonus for edge placement
        seam.quality_score += curvature * 0.2;    // Bonus for curved areas

        // Apply constraints
        for (const auto& constraint : constraints_) {
            if (constraint.is_valid_at(center)) {
                seam.applied_constraints.push_back(constraint);
                seam.quality_score += constraint.weight * 0.1;
            }
        }

        seam.quality_score = std::min(1.0, seam.quality_score);

        if (seam.quality_score >= config.minimum_seam_quality) {
            // Generate reasons
            if (edge_strength > 0.5) {
                seam.reasons.push_back("Strong edge placement");
            }
            if (curvature > 0.3) {
                seam.reasons.push_back("Curved area placement");
            }
            if (!seam.applied_constraints.empty()) {
                seam.reasons.push_back("Constraint satisfaction");
            }

            seams.push_back(seam);
        }
    }

    return seams;
}

std::vector<SeamPlacement> SeamPaintingEngine::paint_material_aware(
    const MultiMaterialMesh& mesh,
    const SeamPaintingConfig& config) {

    std::vector<SeamPlacement> seams;

    // Focus on material transition areas
    for (size_t i = 0; i < mesh.triangles.size(); ++i) {
        const auto& triangle = mesh.triangles[i];

        geometry::Point3D center = triangle.get_center();

        // Calculate material transition penalty
        double transition_penalty = calculate_material_transition_penalty(center, mesh);

        // Quality score inversely related to transition penalty
        double base_score = 1.0 - transition_penalty;

        if (base_score >= config.minimum_seam_quality) {
            SeamPlacement seam;
            seam.face_index = static_cast<int>(i);
            seam.position = center;
            seam.quality_score = base_score;

            // Generate reasons
            if (transition_penalty < 0.3) {
                seam.reasons.push_back("Low material transition area");
            } else {
                seam.reasons.push_back("Material transition area");
            }

            seams.push_back(seam);
        }
    }

    return seams;
}

bool SeamPaintingEngine::optimize_seam_placement(
    std::vector<SeamPlacement>& seams,
    const MultiMaterialMesh& mesh,
    const SeamPaintingConfig& config) {

    if (seams.empty()) {
        return false;
    }

    // Optimize seam sequence to minimize distance and maximize quality
    std::vector<SeamPlacement> optimized_seams = optimize_seam_sequence(seams, mesh);

    if (optimized_seams.size() == seams.size()) {
        seams = optimized_seams;
        return true;
    }

    return false;
}

bool SeamPaintingEngine::refine_seam_placement(
    SeamPlacement& seam,
    const MultiMaterialMesh& mesh,
    const SeamPaintingConfig& config) {

    // Try to improve seam placement within the face
    geometry::Point3D best_position = seam.position;
    double best_score = seam.quality_score;

    // Sample positions around the current seam
    std::vector<geometry::Point3D> sample_positions;
    for (double dx = -2.0; dx <= 2.0; dx += 1.0) {
        for (double dy = -2.0; dy <= 2.0; dy += 1.0) {
            geometry::Point3D sample_pos = seam.position;
            sample_pos.x += dx;
            sample_pos.y += dy;
            sample_positions.push_back(sample_pos);
        }
    }

    // Evaluate each sample position
    for (const auto& pos : sample_positions) {
        double score = evaluate_candidate_position(pos, mesh);
        if (score > best_score) {
            best_score = score;
            best_position = pos;
        }
    }

    // Update seam if improvement found
    if (best_score > seam.quality_score + config.optimization_tolerance) {
        seam.position = best_position;
        seam.quality_score = best_score;
        seam.reasons.push_back("Refined placement");
        return true;
    }

    return false;
}

double SeamPaintingEngine::calculate_seam_quality(
    const SeamPlacement& seam,
    const MultiMaterialMesh& mesh) const {

    double quality = seam.quality_score;

    // Penalty for violated constraints
    for (const auto& constraint : constraints_) {
        if (!constraint.is_valid_at(seam.position)) {
            quality -= constraint.calculate_penalty(seam.position);
        }
    }

    return std::max(0.0, std::min(1.0, quality));
}

std::vector<std::string> SeamPaintingEngine::generate_quality_report(
    const std::vector<SeamPlacement>& seams,
    const MultiMaterialMesh& mesh) const {

    std::vector<std::string> report;

    if (seams.empty()) {
        report.push_back("No seams placed");
        return report;
    }

    // Calculate average quality
    double avg_quality = 0.0;
    for (const auto& seam : seams) {
        avg_quality += seam.quality_score;
    }
    avg_quality /= seams.size();

    report.push_back("Average seam quality: " + std::to_string(avg_quality));
    report.push_back("Total seams placed: " + std::to_string(seams.size()));

    // Count high-quality seams
    int high_quality_count = std::count_if(seams.begin(), seams.end(),
        [](const SeamPlacement& seam) { return seam.quality_score >= 0.8; });
    report.push_back("High-quality seams: " + std::to_string(high_quality_count));

    // Constraint satisfaction
    int satisfied_constraints = 0;
    int total_constraints = 0;
    for (const auto& seam : seams) {
        for (const auto& constraint : seam.applied_constraints) {
            total_constraints++;
            if (constraint.is_valid_at(seam.position)) {
                satisfied_constraints++;
            }
        }
    }

    if (total_constraints > 0) {
        double satisfaction_rate = static_cast<double>(satisfied_constraints) / total_constraints;
        report.push_back("Constraint satisfaction: " + std::to_string(satisfaction_rate * 100) + "%");
    }

    return report;
}

// Private implementation methods
double SeamPaintingEngine::calculate_edge_strength(const geometry::Point3D& point, const MultiMaterialMesh& mesh) const {
    // Simplified edge strength calculation
    // In a real implementation, this would analyze mesh topology

    // Find nearest edges and calculate strength
    double min_distance = std::numeric_limits<double>::max();

    for (const auto& triangle : mesh.triangles) {
        // Check distance to triangle edges
        double d1 = point_to_line_distance(point, triangle.v0, triangle.v1);
        double d2 = point_to_line_distance(point, triangle.v1, triangle.v2);
        double d3 = point_to_line_distance(point, triangle.v2, triangle.v0);

        min_distance = std::min(min_distance, std::min(d1, std::min(d2, d3)));
    }

    // Convert distance to strength (closer = stronger)
    return std::exp(-min_distance / 5.0); // 5mm falloff
}

double SeamPaintingEngine::calculate_curvature_at_point(const geometry::Point3D& point, const MultiMaterialMesh& mesh) const {
    // Simplified curvature calculation
    // In a real implementation, this would analyze mesh curvature

    // Find nearby triangles and estimate curvature
    std::vector<const Triangle*> nearby_triangles;
    for (const auto& triangle : mesh.triangles) {
        geometry::Point3D center = triangle.get_center();
        double distance = std::sqrt(
            std::pow(point.x - center.x, 2) +
            std::pow(point.y - center.y, 2) +
            std::pow(point.z - center.z, 2)
        );

        if (distance < 10.0) { // 10mm radius
            nearby_triangles.push_back(&triangle);
        }
    }

    if (nearby_triangles.empty()) {
        return 0.0;
    }

    // Estimate curvature from normal variation
    double normal_variation = 0.0;
    geometry::Vector3D avg_normal(0, 0, 1); // Simplified

    for (const auto* triangle : nearby_triangles) {
        geometry::Vector3D normal = triangle->get_normal();
        normal_variation += (normal - avg_normal).length();
    }

    normal_variation /= nearby_triangles.size();

    return std::min(1.0, normal_variation / 2.0); // Normalize to 0-1
}

double SeamPaintingEngine::calculate_material_transition_penalty(const geometry::Point3D& point, const MultiMaterialMesh& mesh) const {
    // Simplified material transition penalty
    // In a real implementation, this would analyze material assignments

    if (!mesh.is_multi_material) {
        return 0.0;
    }

    // Find material transitions near the point
    double transition_count = 0.0;

    // This is a simplified version - actual implementation would check material assignments
    // of nearby faces and calculate transition frequency

    return std::min(1.0, transition_count / 10.0); // Normalize to 0-1
}

std::vector<SeamPlacement> SeamPaintingEngine::optimize_seam_sequence(
    const std::vector<SeamPlacement>& initial_seams,
    const MultiMaterialMesh& mesh) const {

    if (initial_seams.size() <= 1) {
        return initial_seams;
    }

    // Simple nearest-neighbor optimization
    std::vector<SeamPlacement> optimized;
    std::vector<bool> used(initial_seams.size(), false);

    // Start with highest quality seam
    size_t current_index = 0;
    double max_quality = 0.0;
    for (size_t i = 0; i < initial_seams.size(); ++i) {
        if (initial_seams[i].quality_score > max_quality) {
            max_quality = initial_seams[i].quality_score;
            current_index = i;
        }
    }

    optimized.push_back(initial_seams[current_index]);
    used[current_index] = true;

    // Greedily add nearest unused seam
    while (optimized.size() < initial_seams.size()) {
        double min_distance = std::numeric_limits<double>::max();
        size_t next_index = 0;

        for (size_t i = 0; i < initial_seams.size(); ++i) {
            if (!used[i]) {
                double distance = calculate_seam_distance_penalty(
                    optimized.back(), initial_seams[i]);

                if (distance < min_distance) {
                    min_distance = distance;
                    next_index = i;
                }
            }
        }

        optimized.push_back(initial_seams[next_index]);
        used[next_index] = true;
    }

    return optimized;
}

double SeamPaintingEngine::calculate_seam_distance_penalty(
    const SeamPlacement& seam1,
    const SeamPlacement& seam2) const {

    double distance = std::sqrt(
        std::pow(seam1.position.x - seam2.position.x, 2) +
        std::pow(seam1.position.y - seam2.position.y, 2) +
        std::pow(seam1.position.z - seam2.position.z, 2)
    );

    return distance;
}

geometry::Point3D SeamPaintingEngine::find_best_position_on_face(
    int face_index,
    const MultiMaterialMesh& mesh,
    const SeamPaintingConfig& config) const {

    if (face_index < 0 || face_index >= static_cast<int>(mesh.triangles.size())) {
        return geometry::Point3D{0, 0, 0};
    }

    const auto& triangle = mesh.triangles[face_index];

    // Sample multiple positions on the face and select the best
    std::vector<geometry::Point3D> sample_positions;

    // Sample face center
    sample_positions.push_back(triangle.get_center());

    // Sample edge midpoints
    sample_positions.push_back((triangle.v0 + triangle.v1) * 0.5);
    sample_positions.push_back((triangle.v1 + triangle.v2) * 0.5);
    sample_positions.push_back((triangle.v2 + triangle.v0) * 0.5);

    // Find best position
    geometry::Point3D best_position = sample_positions[0];
    double best_score = evaluate_candidate_position(best_position, mesh);

    for (size_t i = 1; i < sample_positions.size(); ++i) {
        double score = evaluate_candidate_position(sample_positions[i], mesh);
        if (score > best_score) {
            best_score = score;
            best_position = sample_positions[i];
        }
    }

    return best_position;
}

std::vector<int> SeamPaintingEngine::find_nearby_faces(
    const geometry::Point3D& position,
    double radius,
    const MultiMaterialMesh& mesh) const {

    std::vector<int> nearby_faces;

    for (size_t i = 0; i < mesh.triangles.size(); ++i) {
        const auto& triangle = mesh.triangles[i];

        // Check distance to triangle
        double distance = point_to_triangle_distance(position, triangle);

        if (distance <= radius) {
            nearby_faces.push_back(static_cast<int>(i));
        }
    }

    return nearby_faces;
}

void SeamPaintingEngine::update_progress(double progress) {
    if (progress_callback_) {
        progress_callback_(progress);
    }
}

void SeamPaintingEngine::log_debug_message(const std::string& message) const {
    if (debug_logging_enabled_) {
        // In a real implementation, this would use the logging system
        // std::cout << "[SeamPainting] " << message << std::endl;
    }
}

// Utility methods
double SeamPaintingEngine::point_to_line_distance(
    const geometry::Point3D& point,
    const geometry::Point3D& line_start,
    const geometry::Point3D& line_end) const {

    geometry::Vector3D line_vec = line_end - line_start;
    geometry::Vector3D point_vec = point - line_start;

    double line_length = line_vec.length();
    if (line_length == 0) {
        return point_vec.length();
    }

    double projection = point_vec.dot(line_vec) / line_length;
    projection = std::max(0.0, std::min(line_length, projection));

    geometry::Point3D closest_point = line_start + line_vec.normalize() * projection;
    return (point - closest_point).length();
}

double SeamPaintingEngine::point_to_triangle_distance(
    const geometry::Point3D& point,
    const Triangle& triangle) const {

    // Simplified distance calculation
    // Calculate distance to triangle plane and check if point is inside triangle

    geometry::Vector3D normal = triangle.get_normal();
    geometry::Vector3D point_vec = point - triangle.v0;

    double distance_to_plane = std::abs(point_vec.dot(normal));

    // Check if point projection is inside triangle (simplified)
    // In a real implementation, this would use proper barycentric coordinates

    return distance_to_plane;
}

double SeamPaintingEngine::evaluate_candidate_position(
    const geometry::Point3D& position,
    const MultiMaterialMesh& mesh) const {

    double score = 0.5; // Base score

    // Edge strength bonus
    double edge_strength = calculate_edge_strength(position, mesh);
    score += edge_strength * 0.3;

    // Curvature bonus
    double curvature = calculate_curvature_at_point(position, mesh);
    score += curvature * 0.2;

    // Material transition penalty
    double transition_penalty = calculate_material_transition_penalty(position, mesh);
    score -= transition_penalty * 0.3;

    // Constraint penalties
    for (const auto& constraint : constraints_) {
        if (!constraint.is_valid_at(position)) {
            score -= constraint.calculate_penalty(position);
        }
    }

    return std::max(0.0, std::min(1.0, score));
}

std::vector<SeamPlacement> SeamPaintingEngine::paint_layer_specific_seams(
    const MultiMaterialMesh& mesh,
    int layer_index,
    const SeamPaintingConfig& config) {

    // Simplified layer-specific seam painting
    // In a real implementation, this would work with actual sliced layers

    std::vector<SeamPlacement> layer_seams;

    // Use geometry-aware strategy for layer seams
    auto all_seams = paint_geometry_aware(mesh, config);

    // Filter seams for this layer (simplified)
    for (const auto& seam : all_seams) {
        if (static_cast<int>(seam.position.z / config.paint_resolution) == layer_index) {
            layer_seams.push_back(seam);
        }
    }

    return layer_seams;
}

// Configuration methods
void SeamPaintingEngine::set_painting_config(const SeamPaintingConfig& config) {
    config_ = config;
}

const SeamPaintingConfig& SeamPaintingEngine::get_painting_config() const {
    return config_;
}

void SeamPaintingEngine::set_progress_callback(std::function<void(double)> callback) {
    progress_callback_ = callback;
}

void SeamPaintingEngine::enable_debug_logging(bool enabled) {
    debug_logging_enabled_ = enabled;
}

// Validation methods
bool SeamPaintingEngine::validate_seam_placement(const SeamPlacement& seam, const MultiMaterialMesh& mesh) const {
    return seam.is_valid() && seam.face_index < static_cast<int>(mesh.triangles.size());
}

std::vector<std::string> SeamPaintingEngine::get_validation_warnings(const std::vector<SeamPlacement>& seams) const {
    std::vector<std::string> warnings;

    if (seams.empty()) {
        warnings.push_back("No seams placed - print may have visible defects");
    }

    // Check for low-quality seams
    int low_quality_count = std::count_if(seams.begin(), seams.end(),
        [](const SeamPlacement& seam) { return seam.quality_score < config_.minimum_seam_quality; });

    if (low_quality_count > 0) {
        warnings.push_back(std::to_string(low_quality_count) + " low-quality seams detected");
    }

    // Check constraint violations
    int constraint_violations = 0;
    for (const auto& seam : seams) {
        for (const auto& constraint : constraints_) {
            if (!constraint.is_valid_at(seam.position)) {
                constraint_violations++;
            }
        }
    }

    if (constraint_violations > 0) {
        warnings.push_back(std::to_string(constraint_violations) + " constraint violations detected");
    }

    return warnings;
}

} // namespace multimat
} // namespace turbo_snail