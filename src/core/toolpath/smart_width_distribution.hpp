/**
 * @file smart_width_distribution.hpp
 * @brief Smart Width Distribution for Adaptive Line Width Control
 * 
 * Implementation of intelligent line width adjustment for 3D printing.
 * Analyzes thin walls, gaps, and geometric constraints to optimize
 * extrusion width for better print quality and strength.
 * 
 * Key Features:
 * - Adaptive width distribution based on geometry analysis
 * - Thin wall detection and width optimization
 * - Gap filling with variable width extrusion
 * - Physics constraints validation (30-150% nozzle diameter)
 * - Integration with Arachne-style algorithms
 */

#pragma once

#include "../geometry/geometry_types.hpp"
#include "../slicing/real_slicer.hpp"
#include <vector>
#include <memory>
#include <functional>

namespace mako {
namespace toolpath {

/**
 * @brief Width adjustment result for a line segment
 */
struct WidthAdjustment {
    geometry::Point2D start_position;
    geometry::Point2D end_position;
    double start_width = 0.4;           // mm - width at segment start
    double end_width = 0.4;             // mm - width at segment end
    double original_width = 0.4;        // mm - original width before adjustment
    
    // Analysis data
    double wall_thickness = 0.0;        // mm - detected wall thickness
    double gap_width = 0.0;              // mm - gap being filled
    double geometry_constraint = 1.0;    // Factor limiting width (0.0 to 1.0)
    
    // Adjustment reasons
    bool is_thin_wall = false;          // Adjusted for thin wall printing
    bool is_gap_fill = false;           // Adjusted for gap filling
    bool is_perimeter = false;          // Perimeter vs infill segment
    bool is_critical_section = false;   // High-stress area requiring precision
    
    // Quality metrics
    double strength_improvement = 0.0;   // Estimated strength gain (%)
    double time_impact = 0.0;           // Print time change (seconds)
    double material_change = 0.0;       // Material usage change (mm³)
};

/**
 * @brief Parameters for smart width distribution
 */
struct SmartWidthParameters {
    double nozzle_diameter = 0.4;       // mm - nozzle diameter
    double min_width_ratio = 0.3;       // Minimum width as ratio of nozzle diameter
    double max_width_ratio = 1.5;       // Maximum width as ratio of nozzle diameter
    
    // Thin wall detection
    double thin_wall_threshold = 1.5;   // Threshold for thin wall detection (nozzle diameters)
    double min_wall_thickness = 0.1;    // mm - minimum printable wall thickness
    
    // Gap filling parameters
    double gap_fill_threshold = 0.8;    // mm - maximum gap to fill
    double gap_fill_width_factor = 1.2; // Width multiplier for gap filling
    
    // Analysis parameters
    double analysis_resolution = 0.1;   // mm - resolution for geometry analysis
    int smoothing_iterations = 3;       // Smoothing passes for width transitions
    double transition_length = 2.0;     // mm - length over which to transition widths
    
    // Physics constraints
    double max_flow_rate = 15.0;        // mm³/s - maximum volumetric flow rate
    double min_layer_adhesion = 0.2;    // Minimum overlap for layer adhesion
    
    // Quality priorities
    bool prioritize_strength = true;    // Optimize for mechanical strength
    bool prioritize_speed = false;      // Optimize for print speed
    bool prioritize_quality = true;     // Optimize for surface quality
};

/**
 * @brief Complete width distribution result for a layer
 */
struct LayerWidthDistribution {
    std::vector<WidthAdjustment> segment_widths;
    
    // Statistics
    int total_segments = 0;
    int thin_walls_adjusted = 0;
    int gaps_filled = 0;
    int critical_sections = 0;
    
    // Performance metrics
    double average_width = 0.4;         // mm - average line width
    double width_variance = 0.0;        // Variance in line widths
    double total_strength_gain = 0.0;   // Overall strength improvement (%)
    double total_time_change = 0.0;     // Total print time change (seconds)
    double total_material_change = 0.0; // Total material change (mm³)
    
    // Quality assessment
    double geometric_accuracy = 1.0;    // Geometric accuracy score (0.0 to 1.0)
    double surface_quality = 1.0;       // Surface quality score (0.0 to 1.0)
    double mechanical_strength = 1.0;   // Mechanical strength score (0.0 to 1.0)
};

/**
 * @brief Smart Width Distribution Engine
 * 
 * Analyzes layer geometry to determine optimal line widths for each segment.
 * Uses advanced algorithms to detect thin walls, gaps, and geometric constraints,
 * then applies physics-based width adjustments while maintaining printability.
 */
class SmartWidthDistributor {
public:
    /**
     * @brief Constructor
     */
    SmartWidthDistributor();
    
    /**
     * @brief Destructor
     */
    ~SmartWidthDistributor();
    
    /**
     * @brief Analyze and optimize line widths for a complete layer
     * @param layer Input layer with line segments
     * @param params Width distribution parameters
     * @return Optimized layer with adjusted line widths
     */
    slicing::SliceLayer optimize_layer_widths(const slicing::SliceLayer& layer,
                                             const SmartWidthParameters& params);
    
    /**
     * @brief Analyze width requirements for individual segments
     * @param segments Input line segments to analyze
     * @param params Width distribution parameters
     * @return Width distribution results
     */
    LayerWidthDistribution analyze_segment_widths(const std::vector<geometry::LineSegment2D>& segments,
                                                 const SmartWidthParameters& params);
    
    /**
     * @brief Set progress callback for long optimizations
     * @param callback Function called with progress (0.0 to 1.0)
     */
    void set_progress_callback(std::function<void(double)> callback);

private:
    // Geometry Analysis
    void build_geometry_analysis(const std::vector<geometry::LineSegment2D>& segments,
                                const SmartWidthParameters& params);
    double analyze_wall_thickness(const geometry::Point2D& position, 
                                 const geometry::Point2D& direction,
                                 const SmartWidthParameters& params);
    std::vector<geometry::Point2D> detect_gaps(const std::vector<geometry::LineSegment2D>& segments,
                                              const SmartWidthParameters& params);
    
    // Width Calculation
    WidthAdjustment calculate_segment_width(const geometry::LineSegment2D& segment,
                                           const SmartWidthParameters& params);
    double calculate_optimal_width(double available_space, double nozzle_diameter,
                                  const SmartWidthParameters& params);
    double apply_physics_constraints(double desired_width, 
                                    const geometry::LineSegment2D& segment,
                                    const SmartWidthParameters& params);
    
    // Thin Wall Processing
    std::vector<int> detect_thin_walls(const std::vector<geometry::LineSegment2D>& segments,
                                      const SmartWidthParameters& params);
    WidthAdjustment optimize_thin_wall_width(const geometry::LineSegment2D& segment,
                                            double wall_thickness,
                                            const SmartWidthParameters& params);
    
    // Gap Filling
    std::vector<geometry::LineSegment2D> generate_gap_fill_segments(
        const std::vector<geometry::Point2D>& gaps,
        const SmartWidthParameters& params);
    WidthAdjustment calculate_gap_fill_width(const geometry::LineSegment2D& gap_segment,
                                            double gap_width,
                                            const SmartWidthParameters& params);
    
    // Width Smoothing and Transitions
    void apply_width_smoothing(std::vector<WidthAdjustment>& adjustments,
                              const SmartWidthParameters& params);
    void create_smooth_transitions(WidthAdjustment& adjustment,
                                  const WidthAdjustment& previous,
                                  const WidthAdjustment& next,
                                  const SmartWidthParameters& params);
    
    // Critical Section Analysis
    std::vector<int> identify_critical_sections(const std::vector<geometry::LineSegment2D>& segments,
                                               const SmartWidthParameters& params);
    bool is_high_stress_area(const geometry::Point2D& position,
                            const std::vector<geometry::LineSegment2D>& segments);
    
    // Quality Assessment
    double calculate_strength_improvement(const WidthAdjustment& adjustment);
    double calculate_surface_quality_impact(const WidthAdjustment& adjustment);
    double estimate_time_impact(const WidthAdjustment& adjustment,
                               const SmartWidthParameters& params);
    
    // Validation
    bool validate_width_adjustment(const WidthAdjustment& adjustment,
                                  const SmartWidthParameters& params);
    void apply_safety_constraints(WidthAdjustment& adjustment,
                                 const SmartWidthParameters& params);
    
    // Internal State
    struct GeometryAnalysisData {
        std::vector<double> wall_thicknesses;
        std::vector<geometry::Point2D> gap_positions;
        std::vector<double> gap_widths;
        std::vector<bool> thin_wall_flags;
        std::vector<bool> critical_section_flags;
    };
    
    GeometryAnalysisData geometry_data_;
    std::function<void(double)> progress_callback_;
    
    // Spatial acceleration for geometry queries
    struct SpatialCell {
        std::vector<int> segment_indices;
        geometry::Point2D center;
        double size;
    };
    
    std::vector<std::vector<SpatialCell>> spatial_grid_;
    int grid_width_ = 0;
    int grid_height_ = 0;
    double cell_size_ = 1.0;
    geometry::Point2D grid_origin_;
    
    // Performance tracking
    double last_analysis_time_ = 0.0;
    int segments_processed_ = 0;
};

/**
 * @brief Helper function to apply smart width distribution to layer
 * @param layer Input layer
 * @param nozzle_diameter Nozzle diameter in mm
 * @return Layer with optimized line widths
 */
slicing::SliceLayer apply_smart_width_distribution(const slicing::SliceLayer& layer,
                                                  double nozzle_diameter = 0.4);

/**
 * @brief Helper function to validate line width for printability
 * @param width Proposed line width
 * @param nozzle_diameter Nozzle diameter
 * @param layer_height Layer height
 * @return True if width is printable, false otherwise
 */
bool validate_line_width(double width, double nozzle_diameter, double layer_height);

/**
 * @brief Calculate optimal line width for thin wall
 * @param wall_thickness Measured wall thickness
 * @param nozzle_diameter Nozzle diameter
 * @return Optimal line width for the thin wall
 */
double calculate_thin_wall_width(double wall_thickness, double nozzle_diameter);

} // namespace toolpath
} // namespace mako