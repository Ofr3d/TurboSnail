#pragma once

/**
 * @file precision_slicer.hpp  
 * @brief Production-grade slicing engine with numerical stability
 * 
 * This is where we slice meshes into layers with mathematical precision.
 * Uses robust plane-mesh intersection algorithms that work correctly
 * even with degenerate cases, floating-point edge cases, and complex geometry.
 * 
 * Key Features:
 * - Numerically stable plane-mesh intersection
 * - Robust polygon generation from line segments  
 * - Adaptive layer height calculation
 * - Multi-threaded processing for large models
 * - Memory-efficient streaming for huge meshes
 * - Quality validation at every step
 */

#include "../geometry/geometry_types.hpp"
// #include "../geometry/cgal_mesh_processor.hpp"  // Temporarily disabled - causing namespace conflicts
#include "../../utils/logging.hpp"
#include <vector>
#include <memory>
#include <functional>

#ifdef MAKO_HAS_TBB
#include <tbb/parallel_for.h>
#include <tbb/blocked_range.h>
#endif

namespace turbo_snail {
namespace slicing {

/**
 * @brief Single layer slice data
 */
struct LayerSlice {
    int layer_number = 0;
    double z_height = 0.0;
    double layer_thickness = 0.2;
    
    // Raw intersection data
    std::vector<geometry::LineSegment2D> raw_segments;
    
    // Processed polygons
    std::vector<geometry::Polygon> outer_contours;    // External boundaries
    std::vector<geometry::Polygon> holes;             // Internal holes
    std::vector<geometry::Polygon> islands;           // Separate components
    
    // Slicing metadata
    bool is_first_layer = false;
    bool is_last_layer = false;
    bool has_overhangs = false;
    bool needs_support = false;
    
    // Quality metrics
    int self_intersecting_segments = 0;
    int degenerate_segments = 0;
    int open_contours = 0;
    
    // Performance data
    double slicing_time_ms = 0.0;
    size_t memory_usage_bytes = 0;
};

/**
 * @brief Complete slicing result for entire model
 */
struct SlicingResult {
    bool success = false;
    std::string error_message;
    
    // Input mesh information
    size_t input_triangles = 0;
    geometry::BoundingBox mesh_bounds;
    
    // Layer information
    std::vector<LayerSlice> layers;
    double total_height = 0.0;
    double average_layer_time = 0.0;
    
    // Quality summary
    int total_contours = 0;
    int total_holes = 0;
    int total_islands = 0;
    bool all_layers_manifold = true;
    
    // Performance metrics
    double total_slicing_time_seconds = 0.0;
    size_t peak_memory_usage_mb = 0;
    size_t threads_used = 1;
};

/**
 * @brief Slicing configuration parameters
 */
struct SlicingParameters {
    // Layer configuration
    double layer_height = 0.2;           // mm
    double first_layer_height = 0.3;     // mm
    bool adaptive_layers = false;
    double adaptive_threshold = 0.1;     // Maximum deviation for adaptive layers
    
    // Quality settings
    double segment_merge_tolerance = 1e-6; // mm - merge nearly identical segments
    double polygon_area_threshold = 0.01;  // mm² - ignore tiny polygons  
    double self_intersection_tolerance = 1e-8; // mm - numerical precision
    
    // Performance options
    bool use_parallel_processing = true;
    int max_threads = 0;                  // 0 = auto-detect
    bool enable_memory_streaming = false; // For huge models
    size_t streaming_chunk_size = 100000; // Triangles per chunk
    
    // Output options  
    bool generate_support_data = true;
    bool compute_overhang_analysis = true;
    bool validate_slice_quality = true;
    bool verbose_output = false;
    
    // Advanced numerical settings
    double z_epsilon = 1e-12;             // Z-axis precision tolerance
    bool use_exact_arithmetic = false;    // CGAL exact arithmetic (slower)
    bool robust_intersection = true;      // Handle edge cases gracefully
};

/**
 * @brief Progress callback for slicing operations
 */
using SlicingProgressCallback = std::function<void(int current_layer, int total_layers, double elapsed_seconds)>;

/**
 * @brief Production-grade precision slicer
 * 
 * This class implements mathematically robust mesh slicing using proven algorithms
 * from computational geometry. It handles all the edge cases that cause other
 * slicers to fail or produce invalid output.
 * 
 * Usage:
 * ```cpp
 * PrecisionSlicer slicer;
 * SlicingParameters params;
 * params.layer_height = 0.15;
 * params.use_parallel_processing = true;
 * 
 * auto result = slicer.slice_mesh(mesh, params, progress_callback);
 * if (result.success) {
 *     process_layers(result.layers);
 * }
 * ```
 */
class PrecisionSlicer {
public:
    /**
     * @brief Constructor - initializes slicing subsystems
     */
    PrecisionSlicer();
    
    /**
     * @brief Destructor - cleanup
     */
    ~PrecisionSlicer();
    
    // ========================================================================
    // MAIN SLICING API
    // ========================================================================
    
    /**
     * @brief Slice mesh into layers with mathematical precision
     * 
     * This is the main entry point. It:
     * 1. Validates mesh and parameters
     * 2. Computes optimal layer heights (adaptive if enabled)
     * 3. Performs robust plane-mesh intersections
     * 4. Chains segments into closed polygons
     * 5. Validates and repairs slice quality
     * 
     * @param mesh Input triangular mesh
     * @param params Slicing configuration
     * @param progress_callback Optional progress updates
     * @return Complete slicing result
     */
    SlicingResult slice_mesh(const geometry::Mesh& mesh,
                           const SlicingParameters& params,
                           SlicingProgressCallback progress_callback = nullptr);
    
    /**
     * @brief Slice mesh at specific Z heights
     * 
     * For advanced use cases where you want precise control over layer positions.
     * 
     * @param mesh Input mesh
     * @param z_heights Vector of exact Z positions to slice
     * @param params Processing parameters
     * @return Slicing result
     */
    SlicingResult slice_at_heights(const geometry::Mesh& mesh,
                                 const std::vector<double>& z_heights,
                                 const SlicingParameters& params);
    
    /**
     * @brief Slice single layer at specific height
     * 
     * For incremental processing or memory-constrained environments.
     * 
     * @param mesh Input mesh
     * @param z_height Z position to slice
     * @param layer_thickness Thickness of this layer
     * @param params Processing parameters
     * @return Single layer slice
     */
    LayerSlice slice_single_layer(const geometry::Mesh& mesh,
                                double z_height,
                                double layer_thickness,
                                const SlicingParameters& params);
    
    // ========================================================================
    // ADAPTIVE LAYER HEIGHT COMPUTATION
    // ========================================================================
    
    /**
     * @brief Compute adaptive layer heights based on geometry curvature
     * 
     * Analyzes mesh geometry to determine optimal layer heights that
     * balance print quality with print time.
     * 
     * @param mesh Input mesh to analyze
     * @param base_height Base layer height (mm)
     * @param deviation_threshold Maximum allowed deviation
     * @return Vector of optimized Z heights
     */
    std::vector<double> compute_adaptive_heights(const geometry::Mesh& mesh,
                                               double base_height = 0.2,
                                               double deviation_threshold = 0.1);
    
    /**
     * @brief Analyze geometry complexity at different Z levels
     * 
     * @param mesh Input mesh
     * @param z_min Minimum Z to analyze
     * @param z_max Maximum Z to analyze  
     * @param sample_count Number of Z levels to sample
     * @return Complexity scores (higher = more detail needed)
     */
    std::vector<double> analyze_layer_complexity(const geometry::Mesh& mesh,
                                                double z_min, double z_max,
                                                int sample_count = 100);
    
    // ========================================================================
    // CONFIGURATION & DIAGNOSTICS
    // ========================================================================
    
    /**
     * @brief Set number of threads for parallel processing
     */
    void set_thread_count(int threads);
    
    /**
     * @brief Enable/disable exact arithmetic (slower but more robust)
     */
    void set_exact_arithmetic(bool enable);
    
    /**
     * @brief Get detailed performance statistics
     */
    std::string get_performance_stats() const;
    
    /**
     * @brief Validate slicing parameters
     */
    bool validate_parameters(const SlicingParameters& params, std::string& error_message);
    
private:
    // ========================================================================
    // INTERNAL IMPLEMENTATION
    // ========================================================================
    
    class Impl; // PIMPL pattern for complex internals
    std::unique_ptr<Impl> impl_;
    
    utils::Logger& logger_;
    
    // Core slicing algorithms
    std::vector<geometry::LineSegment2D> intersect_mesh_with_plane(const geometry::Mesh& mesh, 
                                                                  double z_height,
                                                                  const SlicingParameters& params);
    
    std::vector<geometry::Polygon> chain_segments_to_polygons(const std::vector<geometry::LineSegment2D>& segments,
                                                            const SlicingParameters& params);
    
    void classify_polygons(std::vector<geometry::Polygon>& polygons,
                          std::vector<geometry::Polygon>& outer_contours,
                          std::vector<geometry::Polygon>& holes,
                          std::vector<geometry::Polygon>& islands);
    
    // Quality validation and repair
    bool validate_slice_quality(LayerSlice& slice, const SlicingParameters& params);
    void repair_slice_issues(LayerSlice& slice, const SlicingParameters& params);
    
    // Numerical precision handling
    bool points_equal(const geometry::Point2D& a, const geometry::Point2D& b, double tolerance);
    bool segments_overlap(const geometry::LineSegment2D& a, const geometry::LineSegment2D& b, double tolerance);
    
    // Performance optimization
    void optimize_memory_usage(SlicingResult& result);
    void update_progress(SlicingProgressCallback callback, int current, int total, double elapsed);
    
#ifdef MAKO_HAS_CGAL
    // CGAL-based robust intersection
    std::vector<geometry::LineSegment2D> cgal_intersect_triangle_plane(const geometry::Triangle& triangle,
                                                                     double z_height,
                                                                     double epsilon);
    
    std::vector<geometry::Polygon> cgal_chain_segments(const std::vector<geometry::LineSegment2D>& segments,
                                                     double tolerance);
#endif
    
    // Fallback implementations
    std::vector<geometry::LineSegment2D> fallback_intersect_triangle_plane(const geometry::Triangle& triangle,
                                                                          double z_height,
                                                                          double epsilon);
    
    std::vector<geometry::Polygon> fallback_chain_segments(const std::vector<geometry::LineSegment2D>& segments,
                                                          double tolerance);
};

// ============================================================================
// UTILITY FUNCTIONS
// ============================================================================

/**
 * @brief Create default slicing parameters for different quality levels
 */
SlicingParameters create_slicing_parameters(const std::string& quality = "balanced");

/**
 * @brief Estimate slicing time based on mesh complexity
 */
double estimate_slicing_time(const geometry::Mesh& mesh, const SlicingParameters& params);

/**
 * @brief Check if parallel slicing is beneficial for given mesh size
 */
bool should_use_parallel_slicing(size_t triangle_count, int available_threads);

/**
 * @brief Optimize slicing parameters for specific hardware
 */
SlicingParameters optimize_for_hardware(const SlicingParameters& base_params,
                                      size_t available_memory_mb,
                                      int cpu_threads);

} // namespace slicing
} // namespace turbo_snail