#pragma once

#include "../geometry/geometry_types.hpp"
#include <vector>
#include <memory>

namespace turbo_snail::slicing {

// Layer generation parameters
struct LayerParams {
    double layer_height = 0.2;           // mm
    double first_layer_height = 0.3;     // mm
    double adaptive_layer_threshold = 0.1; // Angle threshold for adaptive layers
    bool enable_adaptive_layers = false;
    
    // Z-range limits
    double min_z = 0.0;
    double max_z = std::numeric_limits<double>::max();
};

// Single layer slice data
struct LayerSlice {
    double z_height;
    int layer_number;
    
    // Raw slice data (intersection with Z-plane)
    std::vector<geometry::Polygon> raw_polygons;
    
    // Processed regions
    geometry::Polygons outer_perimeters;
    geometry::Polygons inner_perimeters;
    geometry::Polygons infill_areas;
    geometry::Polygons solid_areas;
    geometry::Polygons support_areas;
    
    // Layer metadata
    bool is_first_layer = false;
    bool needs_support = false;
    double estimated_print_time = 0.0;
};

// Layer generation result
struct LayerGenerationResult {
    bool success = false;
    std::string error_message;
    std::vector<LayerSlice> layers;
    
    // Generation statistics
    double total_height = 0.0;
    size_t total_layers = 0;
    double estimated_total_time = 0.0;
};

// Main layer generator class
class LayerGenerator {
public:
    explicit LayerGenerator(const LayerParams& params = LayerParams{});
    
    // Generate layers from mesh
    LayerGenerationResult generate_layers(const geometry::Mesh& mesh);
    
    // Generate specific layer at given Z height
    LayerSlice generate_single_layer(const geometry::Mesh& mesh, double z_height, int layer_number);
    
    // Adaptive layer height calculation
    std::vector<double> calculate_adaptive_layer_heights(const geometry::Mesh& mesh);
    
    // Layer analysis
    static bool layer_needs_support(const LayerSlice& layer, const LayerSlice* previous_layer = nullptr);
    static double estimate_layer_print_time(const LayerSlice& layer);
    
    // Configuration
    void set_params(const LayerParams& params) { params_ = params; }
    const LayerParams& get_params() const { return params_; }
    
private:
    LayerParams params_;
    
    // Core slicing algorithms
    std::vector<geometry::Polygon> slice_mesh_at_z(const geometry::Mesh& mesh, double z_height);
    geometry::Polygon triangle_z_intersection(const geometry::Triangle& triangle, double z_height);
    
    // Polygon processing
    geometry::Polygons merge_overlapping_polygons(const std::vector<geometry::Polygon>& polygons);
    geometry::Polygons remove_small_polygons(const geometry::Polygons& polygons, double min_area = 0.1);
    
    // Layer height determination
    std::vector<double> calculate_uniform_layer_heights(double total_height);
    double calculate_optimal_layer_height_at_z(const geometry::Mesh& mesh, double z);
    
    // Geometry analysis helpers
    bool point_in_polygon(const geometry::Point2D& point, const geometry::Polygon& polygon);
    double polygon_area(const geometry::Polygon& polygon);
    geometry::Polygon simplify_polygon(const geometry::Polygon& polygon, double tolerance = 0.01);
};

// Layer processing utilities
namespace layer_utils {
    // Convert 3D triangle intersection to 2D polygon segments
    std::vector<std::pair<geometry::Point2D, geometry::Point2D>> 
    triangle_to_segments(const geometry::Triangle& triangle, double z_height);
    
    // Build polygons from line segments
    geometry::Polygons segments_to_polygons(
        const std::vector<std::pair<geometry::Point2D, geometry::Point2D>>& segments);
    
    // Polygon boolean operations (simplified - would use Clipper library)
    geometry::Polygons polygon_union(const geometry::Polygons& polygons);
    geometry::Polygons polygon_difference(const geometry::Polygons& a, const geometry::Polygons& b);
    geometry::Polygons polygon_intersection(const geometry::Polygons& a, const geometry::Polygons& b);
    
    // Polygon offsetting (inward/outward)
    geometry::Polygons offset_polygons(const geometry::Polygons& polygons, double offset_distance);
    
    // Layer comparison for support detection
    double calculate_overhang_area(const LayerSlice& current_layer, const LayerSlice& previous_layer);
    geometry::Polygons find_unsupported_regions(const LayerSlice& current_layer, const LayerSlice& previous_layer);
}

} // namespace turbo_snail::slicing