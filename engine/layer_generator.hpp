/**
 * @file layer_generator.hpp
 * @brief Layer Generation System for 3D Slicing
 *
 * Converts mesh intersection contours into structured layers with proper ordering,
 * nesting, and topology handling for 3D printing.
 */

#pragma once

#include "geometry_types.hpp"
#include "slicing/mesh_plane_intersection.hpp"
#include <vector>
#include <memory>
#include <functional>
#include <unordered_map>

namespace turbo_snail {
namespace geometry {

/**
 * @brief Parameters for layer generation
 */
struct LayerGenerationParameters {
    double layer_height = 0.2;           // Height of each layer (mm)
    double first_layer_height = 0.3;    // Height of first layer (mm)
    double tolerance = 1e-6;             // Geometric tolerance
    double min_feature_size = 0.1;      // Minimum feature size to preserve (mm)
    bool remove_small_features = true;   // Remove features below minimum size

    // Quality options
    bool simplify_contours = true;       // Simplify polygon contours
    double simplification_tolerance = 0.05; // Contour simplification tolerance (mm)
    bool merge_overlapping_contours = true;  // Merge overlapping contour regions
    bool fix_contour_orientation = true;    // Ensure consistent winding order

    // Performance options
    bool parallel_processing = true;      // Multi-threaded processing
    int max_threads = 8;                 // Maximum threads to use
    bool cache_intermediate_results = true; // Cache intermediate computations

    // Advanced options
    bool variable_layer_height = false;   // Enable adaptive layer heights
    double detail_threshold = 0.5;        // Threshold for detail detection
    double surface_angle_threshold = 45.0; // Angle threshold for surface detection (degrees)
};

/**
 * @brief Information about a generated layer
 */
struct LayerInfo {
    double z_height;                      // Z coordinate of layer
    double layer_height;                 // Actual height of this layer
    int layer_index;                     // Index in layer sequence
    bool is_first_layer = false;         // Is this the first layer
    bool is_last_layer = false;           // Is this the last layer

    // Layer statistics
    double total_perimeter_length = 0.0;  // Total length of all perimeters
    double total_infill_area = 0.0;       // Total area requiring infill
    int contour_count = 0;                // Number of separate contours
    double processing_time = 0.0;         // Time taken to generate layer

    // Quality metrics
    double contour_complexity = 0.0;     // Average points per contour
    double feature_density = 0.0;        // Features per unit area
    bool has_thin_features = false;       // Contains thin features
};

/**
 * @brief Complete layer generation result
 */
struct LayerGenerationResult {
    std::vector<Layer> layers;           // Generated layers
    std::vector<LayerInfo> layer_info;   // Information about each layer
    std::vector<double> z_heights;       // Z heights for all layers

    // Overall statistics
    double total_layers = 0;
    double total_height = 0.0;
    double total_processing_time = 0.0;
    double average_layer_time = 0.0;

    // Quality metrics
    double average_contour_complexity = 0.0;
    double max_feature_density = 0.0;
    int layers_with_thin_features = 0;

    // Performance metrics
    size_t memory_used_mb = 0;
    double intersection_time = 0.0;
    double contour_processing_time = 0.0;
    double layer_assembly_time = 0.0;
};

/**
 * @brief Layer Generation System
 *
 * Processes mesh intersection contours and generates structured layers
 * suitable for 3D printing toolpath generation.
 */
class LayerGenerator {
public:
    /**
     * @brief Constructor
     */
    LayerGenerator();

    /**
     * @brief Destructor
     */
    ~LayerGenerator();

    /**
     * @brief Generate layers from mesh with uniform layer height
     * @param mesh Input mesh to slice
     * @param params Layer generation parameters
     * @return Complete layer generation result
     */
    LayerGenerationResult generate_layers(const Mesh& mesh,
                                         const LayerGenerationParameters& params = LayerGenerationParameters{});

    /**
     * @brief Generate layers from mesh with variable layer heights
     * @param mesh Input mesh to slice
     * @param z_heights Custom Z heights for layers
     * @param params Layer generation parameters
     * @return Complete layer generation result
     */
    LayerGenerationResult generate_layers_at_heights(const Mesh& mesh,
                                                   const std::vector<double>& z_heights,
                                                   const LayerGenerationParameters& params = LayerGenerationParameters{});

    /**
     * @brief Generate layers from pre-computed intersections
     * @param intersections Vector of intersection results at different Z heights
     * @param z_heights Z heights corresponding to intersections
     * @param params Layer generation parameters
     * @return Complete layer generation result
     */
    LayerGenerationResult generate_layers_from_intersections(
        const std::vector<SliceIntersectionResult>& intersections,
        const std::vector<double>& z_heights,
        const LayerGenerationParameters& params = LayerGenerationParameters{});

    /**
     * @brief Set progress callback for long operations
     * @param callback Function called with progress (0.0 to 1.0)
     */
    void set_progress_callback(std::function<void(double)> callback);

private:
    // Layer height calculation
    std::vector<double> calculate_layer_heights(const Mesh& mesh, const LayerGenerationParameters& params);
    std::vector<double> calculate_adaptive_layer_heights(const Mesh& mesh, const LayerGenerationParameters& params);
    std::vector<double> optimize_layer_heights(const std::vector<double>& initial_heights,
                                             const Mesh& mesh,
                                             const LayerGenerationParameters& params);

    // Contour processing
    Polygons process_contours_at_height(const Polygons& raw_contours,
                                       double z_height,
                                       const LayerGenerationParameters& params);

    Polygon simplify_contour(const Polygon& contour, double tolerance);
    Polygons merge_overlapping_polygons(const Polygons& polygons, double tolerance);
    void fix_contour_orientations(Polygons& contours);
    void remove_small_features(Polygons& contours, double min_size);

    // Layer assembly
    Layer assemble_layer(const Polygons& processed_contours,
                        double z_height,
                        double actual_layer_height,
                        int layer_index,
                        bool is_first,
                        bool is_last,
                        const LayerGenerationParameters& params);

    LayerInfo calculate_layer_info(const Layer& layer,
                                  double actual_layer_height,
                                  int layer_index,
                                  bool is_first,
                                  bool is_last,
                                  double processing_time);

    // Quality analysis
    double calculate_contour_complexity(const Polygons& contours);
    double calculate_feature_density(const Polygons& contours, double layer_area);
    bool detect_thin_features(const Polygons& contours, double threshold);

    // Performance optimization
    void cache_contours(const Polygons& contours, double z_height);
    Polygons get_cached_contours(double z_height, double tolerance);
    void clear_cache();

    // Validation and error handling
    bool validate_layer(const Layer& layer, const LayerGenerationParameters& params);
    void fix_layer_topology(Layer& layer, const LayerGenerationParameters& params);
    void ensure_layer_consistency(std::vector<Layer>& layers);

    // Progress tracking
    std::function<void(double)> progress_callback_;
    void update_progress(double progress);

    // Cache for performance optimization
    struct ContourCache {
        std::unordered_map<double, Polygons> contour_cache;
        std::unordered_map<double, double> z_height_tolerance;
        size_t max_cache_size = 100;

        void add_contours(double z_height, const Polygons& contours, double tolerance);
        bool get_contours(double z_height, double tolerance, Polygons& out_contours);
        void clear();
    };

    ContourCache contour_cache_;

    // Thread management for parallel processing
    void process_layers_parallel(const std::vector<SliceIntersectionResult>& intersections,
                                const std::vector<double>& z_heights,
                                const LayerGenerationParameters& params,
                                LayerGenerationResult& result);

    // Advanced feature detection
    struct FeatureAnalysis {
        std::vector<bool> has_sharp_features;
        std::vector<bool> has_curved_surfaces;
        std::vector<bool> has_overhangs;
        std::vector<double> surface_angles;
        std::vector<double> detail_levels;
    };

    FeatureAnalysis analyze_mesh_features(const Mesh& mesh, const LayerGenerationParameters& params);
    std::vector<double> detect_optimal_slice_heights(const FeatureAnalysis& analysis,
                                                    const LayerGenerationParameters& params);
};

/**
 * @brief High-level convenience functions
 */

/**
 * @brief Simple layer generation with uniform height
 * @param mesh Mesh to slice
 * @param layer_height Height of each layer
 * @return Vector of layers
 */
std::vector<Layer> generate_simple_layers(const Mesh& mesh, double layer_height = 0.2);

/**
 * @brief Generate layers optimized for quality
 * @param mesh Mesh to slice
 * @param base_layer_height Base layer height
 * @return Vector of optimized layers
 */
std::vector<Layer> generate_quality_layers(const Mesh& mesh, double base_layer_height = 0.2);

/**
 * @brief Generate layers optimized for speed
 * @param mesh Mesh to slice
 * @param layer_height Layer height
 * @return Vector of speed-optimized layers
 */
std::vector<Layer> generate_speed_layers(const Mesh& mesh, double layer_height = 0.3);

/**
 * @brief Get recommended layer height for mesh
 * @param mesh Mesh to analyze
 * @return Recommended layer height
 */
double get_recommended_layer_height(const Mesh& mesh);

/**
 * @brief Calculate total print time estimate from layers
 * @param layers Generated layers
 * @param print_speed Print speed (mm/s)
 * @return Estimated print time (seconds)
 */
double estimate_print_time(const std::vector<Layer>& layers, double print_speed = 60.0);

} // namespace geometry
} // namespace turbo_snail