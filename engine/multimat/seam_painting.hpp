#pragma once

#include <vector>
#include <string>
#include <map>
#include <memory>
#include <functional>
#include "../types.hpp"
#include "material_profile.hpp"
#include "multi_material_mesh.hpp"

namespace turbo_snail {
namespace multimat {

/**
 * @brief Seam painting strategies and algorithms for professional multi-material printing
 *
 * Provides intelligent seam placement to minimize visible seams on multi-material prints,
 * with strategies for different model geometries and material combinations.
 */

// Seam painting strategy types
enum class SeamStrategy {
    HIDE_IN_DETAILS,           // Place seams in detailed/high-frequency areas
    EXPOSE_ON_FLAT,           // Place seams on flat surfaces for easy cleanup
    SHARP_EDGES,              // Place seams on sharp edges/corners
    CUSTOM_PAINTING,          // User-defined seam placement
    SMART_RANDOM,             // Intelligent random placement
    GEOMETRY_AWARE,           // Geometry-aware placement
    MATERIAL_AWARE,           // Material transition-aware placement
    LAYER_OPTIMIZED           // Layer-by-layer optimization
};

// Seam placement constraint
struct SeamConstraint {
    geometry::Point3D position;           // 3D position of seam constraint
    double weight;                         // Importance weight (0.0-1.0)
    bool is_hard_constraint;               // Must be satisfied
    std::string description;               // Description of constraint

    // Constraint type
    enum class Type {
        PREFERRED,                        // Preferred location
        AVOID,                           // Area to avoid
        REQUIRED                         // Required location
    } type;

    // Validity check
    bool is_valid_at(const geometry::Point3D& point) const;
    double calculate_penalty(const geometry::Point3D& point) const;
};

// Seam painting brush configuration
struct SeamBrush {
    double radius;                         // Brush radius in model space
    double strength;                      // Paint strength (0.0-1.0)
    double falloff;                       // Falloff distance
    bool is_additive;                     // Add paint instead of removing

    // Brush shape
    enum class Shape {
        CIRCULAR,                        // Circular brush
        ELLIPTICAL,                      // Elliptical brush
        RECTANGULAR,                      // Rectangular brush
        CUSTOM                           // Custom shape brush
    } shape;

    // Custom shape data (for Shape::CUSTOM)
    std::vector<geometry::Point3D> custom_shape;

    // Brush effects
    void apply_constraint(SeamConstraint& constraint, const geometry::Point3D& center) const;
    double calculate_influence(const geometry::Point3D& point, const geometry::Point3D& center) const;
};

// Seam placement result
struct SeamPlacement {
    int face_index;                       // Face where seam is placed
    geometry::Point3D position;           // 3D position of seam
    double quality_score;                 // Quality score (0.0-1.0)
    std::vector<std::string> reasons;     // Reasons for placement
    std::vector<SeamConstraint> applied_constraints; // Applied constraints

    // Validation
    bool is_valid() const;
    double calculate_visibility_score() const;
    double calculate_accessibility_score() const;
};

// Layer-specific seam data
struct LayerSeamData {
    int layer_index;                      // Layer index
    std::vector<SeamPlacement> seams;    // Seam placements for this layer
    double layer_height;                  // Layer height
    geometry::Point3D layer_bounds_min;   // Layer bounds minimum
    geometry::Point3D layer_bounds_max;   // Layer bounds maximum

    // Layer-specific analysis
    double calculate_complexity_score() const;
    std::vector<geometry::Point3D> find_candidate_positions() const;
};

// Seam painting configuration
struct SeamPaintingConfig {
    SeamStrategy strategy;                // Primary seam strategy
    std::vector<SeamStrategy> fallback_strategies; // Fallback strategies

    // Painting settings
    SeamBrush default_brush;               // Default brush configuration
    double paint_resolution;               // Painting resolution (mm)
    bool enable_real_time_preview;        // Real-time preview
    bool show_candidate_positions;         // Show candidate positions

    // Constraint settings
    bool enable_edge_constraints;          // Enable edge-based constraints
    bool enable_curvature_constraints;     // Enable curvature-based constraints
    bool enable_material_constraints;      // Enable material-based constraints

    // Optimization settings
    bool enable_multi_layer_optimization;  // Optimize across multiple layers
    int optimization_lookahead_layers;    // Number of layers to lookahead
    double optimization_tolerance;         // Optimization tolerance

    // Quality settings
    double minimum_seam_quality;          // Minimum acceptable quality score
    bool enable_auto_refinement;           // Enable automatic refinement
    int maximum_refinement_iterations;     // Maximum refinement iterations
};

/**
 * @brief Seam painting engine for professional multi-material prints
 */
class SeamPaintingEngine {
public:
    SeamPaintingEngine();
    ~SeamPaintingEngine() = default;

    // Main seam painting interface
    std::vector<SeamPlacement> paint_seams(
        const MultiMaterialMesh& mesh,
        const SeamPaintingConfig& config);

    // Layer-by-layer seam placement
    std::vector<LayerSeamData> paint_layer_seams(
        const MultiMaterialMesh& mesh,
        const std::vector<double>& layer_heights,
        const SeamPaintingConfig& config);

    // Interactive seam painting
    bool paint_seam_interactive(
        const geometry::Point3D& position,
        const SeamBrush& brush,
        MultiMaterialMesh& mesh);

    bool erase_seam_interactive(
        const geometry::Point3D& position,
        const SeamBrush& brush,
        MultiMaterialMesh& mesh);

    // Constraint management
    void add_constraint(const SeamConstraint& constraint);
    void remove_constraint(const std::string& constraint_id);
    void clear_constraints();
    std::vector<SeamConstraint> get_constraints() const;

    // Strategy-specific painting
    std::vector<SeamPlacement> paint_with_strategy(
        SeamStrategy strategy,
        const MultiMaterialMesh& mesh,
        const SeamPaintingConfig& config);

    std::vector<SeamPlacement> paint_smart_random(
        const MultiMaterialMesh& mesh,
        const SeamPaintingConfig& config);

    std::vector<SeamPlacement> paint_geometry_aware(
        const MultiMaterialMesh& mesh,
        const SeamPaintingConfig& config);

    std::vector<SeamPlacement> paint_material_aware(
        const MultiMaterialMesh& mesh,
        const SeamPaintingConfig& config);

    // Optimization and refinement
    bool optimize_seam_placement(
        std::vector<SeamPlacement>& seams,
        const MultiMaterialMesh& mesh,
        const SeamPaintingConfig& config);

    bool refine_seam_placement(
        SeamPlacement& seam,
        const MultiMaterialMesh& mesh,
        const SeamPaintingConfig& config);

    // Quality assessment
    double calculate_seam_quality(
        const SeamPlacement& seam,
        const MultiMaterialMesh& mesh) const;

    std::vector<std::string> generate_quality_report(
        const std::vector<SeamPlacement>& seams,
        const MultiMaterialMesh& mesh) const;

    // Analysis and visualization
    std::vector<geometry::Point3D> find_candidate_positions(
        const MultiMaterialMesh& mesh,
        int layer_index) const;

    std::vector<double> calculate_seam_visibility_scores(
        const std::vector<SeamPlacement>& seams,
        const MultiMaterialMesh& mesh) const;

    std::map<int, double> calculate_layer_complexity_scores(
        const MultiMaterialMesh& mesh) const;

    // Configuration
    void set_painting_config(const SeamPaintingConfig& config);
    const SeamPaintingConfig& get_painting_config() const;

    void set_progress_callback(std::function<void(double)> callback);
    void enable_debug_logging(bool enabled);

    // Export/Import
    bool save_seam_data(const std::string& filepath, const std::vector<SeamPlacement>& seams) const;
    bool load_seam_data(const std::string& filepath, std::vector<SeamPlacement>& seams) const;

    // Validation
    bool validate_seam_placement(const SeamPlacement& seam, const MultiMaterialMesh& mesh) const;
    std::vector<std::string> get_validation_warnings(const std::vector<SeamPlacement>& seams) const;

private:
    SeamPaintingConfig config_;
    std::vector<SeamConstraint> constraints_;
    std::function<void(double)> progress_callback_;
    bool debug_logging_enabled_;

    // Analysis algorithms
    double calculate_edge_strength(const geometry::Point3D& point, const MultiMaterialMesh& mesh) const;
    double calculate_curvature_at_point(const geometry::Point3D& point, const MultiMaterialMesh& mesh) const;
    double calculate_material_transition_penalty(const geometry::Point3D& point, const MultiMaterialMesh& mesh) const;

    // Optimization algorithms
    std::vector<SeamPlacement> optimize_seam_sequence(
        const std::vector<SeamPlacement>& initial_seams,
        const MultiMaterialMesh& mesh) const;

    double calculate_seam_distance_penalty(
        const SeamPlacement& seam1,
        const SeamPlacement& seam2) const;

    // Utility methods
    geometry::Point3D find_best_position_on_face(
        int face_index,
        const MultiMaterialMesh& mesh,
        const SeamPaintingConfig& config) const;

    std::vector<int> find_nearby_faces(
        const geometry::Point3D& position,
        double radius,
        const MultiMaterialMesh& mesh) const;

    void update_progress(double progress);
    void log_debug_message(const std::string& message) const;
};

/**
 * @brief Smart seam placement predictor
 */
class SeamPredictor {
public:
    SeamPredictor();
    ~SeamPredictor() = default;

    // Predict optimal seam placements
    std::vector<SeamPlacement> predict_optimal_seams(
        const MultiMaterialMesh& mesh,
        const std::vector<double>& layer_heights,
        int lookahead_layers = 3);

    // Analyze seam patterns
    struct SeamPattern {
        std::vector<geometry::Point3D> seam_positions; // Seam positions in pattern
        double frequency;                              // Pattern frequency
        double quality_score;                         // Quality score
        std::string pattern_type;                      // Type of pattern
    };

    std::vector<SeamPattern> analyze_seam_patterns(
        const std::vector<SeamPlacement>& seams) const;

    SeamPattern find_optimal_pattern(
        const MultiMaterialMesh& mesh,
        const std::vector<double>& layer_heights) const;

    // Adaptive learning
    bool learn_from_user_feedback(
        const std::vector<SeamPlacement>& user_placed_seams,
        const std::vector<SeamPlacement>& predicted_seams);

    double get_prediction_accuracy() const;

private:
    std::vector<SeamPlacement> historical_seams_;
    double prediction_accuracy_;

    // Pattern recognition
    std::vector<SeamPattern> known_patterns_;
    void update_pattern_database(const std::vector<SeamPlacement>& new_seams);
    SeamPattern recognize_pattern(const std::vector<SeamPlacement>& seams) const;
};

/**
 * @brief Seam painting visualization and interaction tools
 */
class SeamPaintingTools {
public:
    SeamPaintingTools();
    ~SeamPaintingTools() = default;

    // Visualization
    void render_seam_preview(
        const std::vector<SeamPlacement>& seams,
        const MultiMaterialMesh& mesh);

    void render_candidate_positions(
        const std::vector<geometry::Point3D>& candidates,
        const MultiMaterialMesh& mesh);

    void render_constraint_visualization(
        const std::vector<SeamConstraint>& constraints,
        const MultiMaterialMesh& mesh);

    // Interaction tools
    geometry::Point3D screen_to_model_space(
        const ImVec2& screen_pos,
        const MultiMaterialMesh& mesh) const;

    std::vector<geometry::Point3D> get_brush_stroke(
        const geometry::Point3D& start,
        const geometry::Point3D& end,
        const SeamBrush& brush) const;

    // Selection and editing
    SeamPlacement* find_seam_at_position(
        const geometry::Point3D& position,
        std::vector<SeamPlacement>& seams,
        double tolerance = 1.0);

    bool move_seam(
        SeamPlacement& seam,
        const geometry::Point3D& new_position,
        const MultiMaterialMesh& mesh);

    // Quality visualization
    void render_quality_heatmap(
        const std::vector<SeamPlacement>& seams,
        const MultiMaterialMesh& mesh);

    void render_seam_analysis(
        const SeamPlacement& seam,
        const MultiMaterialMesh& mesh);

private:
    // Rendering resources
    std::map<int, ImVec4> quality_colors_;
    std::vector<geometry::Point3D> visualization_cache_;

    // Helper methods
    ImVec4 get_quality_color(double quality_score) const;
    void render_seam_indicator(const SeamPlacement& seam);
    void render_constraint_indicator(const SeamConstraint& constraint);
};

} // namespace multimat
} // namespace turbo_snail