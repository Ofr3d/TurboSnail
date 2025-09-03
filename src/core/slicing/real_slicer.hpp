/**
 * @file real_slicer.hpp
 * @brief MakoSlicer - REAL Slicing Engine Implementation
 * 
 * CORE MISSION: Build world-class slicing algorithms that compete with industry leaders
 * 
 * Implementation roadmap:
 * 1. Mesh-to-layer intersection (real slicing)
 * 2. Perimeter generation with smart width distribution  
 * 3. Infill pattern generation
 * 4. Support structure algorithms
 * 5. Tsinghua O(m·log^(2/3) n) pathfinding optimization
 * 6. Shadow casting for overhang detection
 */

#pragma once

#include "../geometry/geometry_types.hpp"
#include <vector>
#include <memory>
#include <functional>
#include <string>
#include <optional>

namespace turbo_snail {
namespace slicing {

/**
 * @brief 2D contour representing a slice at specific Z height
 */
struct SliceContour {
    std::vector<geometry::Point2D> points;
    bool is_outer = true;  // true for outer perimeter, false for holes
    double z_height = 0.0;
    
    double area() const;
    geometry::Point2D centroid() const;
    bool contains_point(const geometry::Point2D& point) const;
};

/**
 * @brief Single layer containing all contours at specific height
 */
struct SliceLayer {
    double z_height = 0.0;
    std::vector<SliceContour> contours;
    
    // Slicing results
    std::vector<geometry::LineSegment2D> perimeters;
    std::vector<geometry::LineSegment2D> infill_lines;
    std::vector<geometry::Point2D> support_points;
    
    double get_total_perimeter_length() const;
    double get_infill_area() const;
    bool has_overhangs() const;
};

/**
 * @brief Complete slicing result with all layers
 */
struct SlicingResult {
    std::vector<SliceLayer> layers;
    double total_print_time = 0.0;      // minutes
    double total_filament_length = 0.0; // mm  
    double total_filament_weight = 0.0; // grams
    std::string gcode;                  // Generated G-code
    
    bool success = false;
    std::string error_message;
    
    int get_layer_count() const { return static_cast<int>(layers.size()); }
    double get_total_height() const;
};

/**
 * @brief Advanced slicing parameters 
 */
struct SlicingParameters {
    // Basic parameters
    double layer_height = 0.2;          // mm
    double nozzle_diameter = 0.4;       // mm
    double extrusion_width = 0.45;      // mm
    
    // Perimeter settings
    int perimeter_count = 3;
    double perimeter_speed = 50.0;      // mm/s
    
    // Infill settings
    double infill_density = 0.15;       // 15%
    double infill_speed = 80.0;         // mm/s
    std::string infill_pattern = "grid"; // grid, lines, triangular, gyroid
    
    // Support settings
    bool supports_enabled = true;
    double support_angle = 45.0;        // degrees
    double support_density = 0.15;
    std::string support_pattern = "tree"; // tree, grid, organic
    
    // Temperature settings
    double nozzle_temperature = 210;    // °C
    double bed_temperature = 60;        // °C
    
    // Speed settings  
    double first_layer_speed = 20.0;    // mm/s
    double travel_speed = 150.0;        // mm/s
    
    // Advanced algorithms
    bool use_tsinghua_pathfinding = true;
    bool use_shadow_casting = true;
    bool use_smart_width_distribution = true;
};

/**
 * @brief Production-Grade Slicing Engine
 * 
 * Implements advanced algorithms:
 * - Real mesh-to-contour slicing
 * - Smart perimeter generation 
 * - Multiple infill patterns
 * - Intelligent support placement
 * - Tsinghua pathfinding optimization
 * - Shadow casting overhang detection
 */
class RealSlicer {
public:
    /**
     * @brief Constructor
     */
    RealSlicer();
    
    /**
     * @brief Destructor
     */
    ~RealSlicer();
    
    /**
     * @brief Slice 3D mesh into 2D layers with real toolpaths
     * @param mesh Input 3D mesh
     * @param params Slicing parameters
     * @return Complete slicing result with toolpaths
     */
    SlicingResult slice_mesh(const geometry::Mesh& mesh, const SlicingParameters& params);
    
    /**
     * @brief Set progress callback for UI integration
     * @param callback Function called with progress (0.0 to 1.0)
     */
    void set_progress_callback(std::function<void(double)> callback);
    
    /**
     * @brief Cancel current slicing operation
     */
    void cancel_slicing();

private:
    // Phase 1: Mesh Analysis and Preparation
    void analyze_mesh(const geometry::Mesh& mesh);
    void detect_overhangs(const geometry::Mesh& mesh, double overhang_angle);
    void calculate_support_regions(const geometry::Mesh& mesh);
    
    // Phase 2: Layer-by-Layer Slicing  
    std::vector<SliceLayer> slice_into_layers(const geometry::Mesh& mesh, double layer_height);
    SliceContour intersect_mesh_at_z(const geometry::Mesh& mesh, double z_height);
    
    // Phase 3: Perimeter Generation
    void generate_perimeters(SliceLayer& layer, const SlicingParameters& params);
    std::vector<geometry::LineSegment2D> offset_contour(const SliceContour& contour, double offset);
    
    // Phase 4: Infill Generation
    void generate_infill(SliceLayer& layer, const SlicingParameters& params);
    std::vector<geometry::LineSegment2D> generate_grid_infill(const SliceContour& contour, double spacing);
    std::vector<geometry::LineSegment2D> generate_gyroid_infill(const SliceContour& contour, double density);
    
    // Infill helper functions
    std::vector<geometry::LineSegment2D> clip_line_to_contour(
        const geometry::Point2D& line_start, 
        const geometry::Point2D& line_end, 
        const SliceContour& contour);
    std::optional<geometry::Point2D> calculate_line_intersection(
        const geometry::Point2D& p1, const geometry::Point2D& p2,
        const geometry::Point2D& p3, const geometry::Point2D& p4);
    bool is_point_inside_contour(const geometry::Point2D& point, const SliceContour& contour);
    
    // Phase 5: Support Generation
    void generate_supports(std::vector<SliceLayer>& layers, const SlicingParameters& params);
    std::vector<geometry::Point2D> detect_support_points(const SliceLayer& layer, double overhang_angle);
    
    // Phase 6: Path Optimization
    void optimize_toolpaths(std::vector<SliceLayer>& layers, const SlicingParameters& params);
    void apply_tsinghua_pathfinding(SliceLayer& layer);
    void apply_smart_width_distribution(SliceLayer& layer);
    
    // Phase 7: G-code Generation
    std::string generate_gcode(const std::vector<SliceLayer>& layers, const SlicingParameters& params);
    
    // Helper functions
    double calculate_print_time(const std::vector<SliceLayer>& layers, const SlicingParameters& params);
    double calculate_filament_usage(const std::vector<SliceLayer>& layers, const SlicingParameters& params);
    bool is_point_in_triangle_2d(const geometry::Point3D& point, const geometry::Triangle& triangle);
    
    // Internal state
    std::function<void(double)> progress_callback_;
    bool cancel_requested_ = false;
    
    // Analysis results
    std::vector<geometry::Triangle> overhang_triangles_;
    std::vector<geometry::Point2D> support_regions_;
    
    // Statistics
    double total_slicing_time_ = 0.0;
    int processed_triangles_ = 0;
};

} // namespace slicing
} // namespace turbo_snail