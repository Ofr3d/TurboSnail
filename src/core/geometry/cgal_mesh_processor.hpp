#pragma once

/**
 * @file cgal_mesh_processor.hpp
 * @brief Industrial-strength mesh processing using CGAL
 * 
 * This is where the real magic happens - using the same computational geometry
 * library that powers AutoCAD, SolidWorks, and professional CAD systems.
 * 
 * Features:
 * - Manifold validation and repair
 * - Self-intersection detection and removal
 * - Mesh simplification and optimization
 * - Wall thickness analysis
 * - Sharp feature detection
 * - Volumetric analysis
 * - Numerical stability guarantees
 */

#include "geometry_types.hpp"
#include "../../utils/logging.hpp"
#include <memory>
#include <vector>
#include <string>

#ifdef MAKO_HAS_CGAL
#include <CGAL/Exact_predicates_inexact_constructions_kernel.h>
#include <CGAL/Polyhedron_3.h>
#include <CGAL/Surface_mesh.h>
#include <CGAL/Polygon_mesh_processing/triangulate_faces.h>
#include <CGAL/Polygon_mesh_processing/self_intersections.h>
#include <CGAL/Polygon_mesh_processing/repair.h>
#include <CGAL/Polygon_mesh_processing/compute_normal.h>
#include <CGAL/Polygon_mesh_processing/orientation.h>
#include <CGAL/Polygon_mesh_processing/bbox.h>
#include <CGAL/Polygon_mesh_processing/measure.h>
#include <CGAL/AABB_tree.h>
#include <CGAL/AABB_traits.h>
#include <CGAL/AABB_face_graph_triangle_primitive.h>
#endif

namespace turbo_snail {
namespace geometry {

/**
 * @brief Advanced mesh processing results with detailed diagnostics
 */
struct CGALProcessingResult {
    bool success = false;
    std::string error_message;
    
    // Original mesh statistics
    size_t original_triangles = 0;
    size_t original_vertices = 0;
    bool original_manifold = false;
    bool original_watertight = false;
    
    // Processed mesh statistics
    size_t final_triangles = 0;
    size_t final_vertices = 0;
    bool final_manifold = false;
    bool final_watertight = false;
    
    // Processing actions taken
    int self_intersections_removed = 0;
    int degenerate_faces_removed = 0;
    int duplicate_vertices_merged = 0;
    int holes_filled = 0;
    int connected_components = 1;
    
    // Geometric properties
    double volume = 0.0;
    double surface_area = 0.0;
    BoundingBox bounding_box;
    
    // Quality metrics
    double min_edge_length = 0.0;
    double max_edge_length = 0.0;
    double min_face_area = 0.0;
    double max_face_area = 0.0;
    
    // Thickness analysis
    double min_thickness = 0.0;
    double max_thickness = 0.0;
    std::vector<Point3D> thin_regions;
    
    // Processing time
    double processing_time_seconds = 0.0;
};

/**
 * @brief Processing options for fine-grained control
 */
struct CGALProcessingOptions {
    // Repair options
    bool fix_self_intersections = true;
    bool remove_degenerate_faces = true;
    bool merge_duplicate_vertices = true;
    bool fill_holes = true;
    bool orient_faces_consistently = true;
    
    // Quality thresholds
    double min_edge_length = 1e-6;      // mm
    double min_face_area = 1e-12;       // mm²
    double vertex_merge_tolerance = 1e-6; // mm
    
    // Analysis options
    bool compute_thickness = false;
    double thickness_ray_count = 1000;
    double min_thickness_threshold = 0.4; // mm
    
    // Performance options
    bool use_parallel_processing = true;
    bool verbose_output = false;
    
    // Mesh optimization
    bool simplify_mesh = false;
    double simplification_ratio = 0.1; // Keep 10% of faces
    bool preserve_sharp_features = true;
    double sharp_angle_threshold = 30.0; // degrees
};

/**
 * @brief Production-grade mesh processor using CGAL
 * 
 * This class encapsulates all the complex CGAL operations behind a simple,
 * maintainable interface. It handles numerical precision, memory management,
 * and error recovery automatically.
 */
class CGALMeshProcessor {
public:
    /**
     * @brief Constructor - initializes CGAL subsystems
     */
    CGALMeshProcessor();
    
    /**
     * @brief Destructor - cleanup
     */
    ~CGALMeshProcessor();
    
    // ========================================================================
    // MAIN PROCESSING API
    // ========================================================================
    
    /**
     * @brief Process mesh with full validation, repair, and optimization
     * 
     * This is the main function that does everything:
     * 1. Validates mesh topology
     * 2. Repairs all detected issues
     * 3. Optimizes for numerical stability
     * 4. Computes geometric properties
     * 5. Performs quality analysis
     * 
     * @param mesh Input/output mesh to process
     * @param options Processing configuration
     * @return Detailed processing results
     */
    CGALProcessingResult process_mesh(Mesh& mesh, const CGALProcessingOptions& options = {});
    
    /**
     * @brief Quick validation without modification
     * 
     * Fast check for basic mesh properties without making changes.
     * 
     * @param mesh Mesh to validate
     * @return Validation results
     */
    CGALProcessingResult validate_mesh(const Mesh& mesh);
    
    /**
     * @brief Repair mesh issues while preserving geometry
     * 
     * Conservative repair that fixes topology without changing shape.
     * 
     * @param mesh Mesh to repair
     * @param options Repair options
     * @return Repair results
     */
    CGALProcessingResult repair_mesh(Mesh& mesh, const CGALProcessingOptions& options = {});
    
    // ========================================================================
    // SPECIALIZED ANALYSIS FUNCTIONS
    // ========================================================================
    
    /**
     * @brief Analyze wall thickness throughout the model
     * 
     * Uses ray casting to determine thickness at critical points.
     * Essential for detecting thin walls that may not print properly.
     * 
     * @param mesh Mesh to analyze
     * @param min_thickness Minimum thickness threshold (mm)
     * @param sample_count Number of sample points to test
     * @return Thickness analysis results
     */
    std::vector<Point3D> analyze_thickness(const Mesh& mesh, double min_thickness = 0.4, int sample_count = 1000);
    
    /**
     * @brief Detect sharp features and edges
     * 
     * Identifies edges that need special handling during slicing.
     * 
     * @param mesh Mesh to analyze
     * @param angle_threshold Angle threshold in degrees
     * @return Sharp edge information
     */
    std::vector<std::pair<Point3D, Point3D>> detect_sharp_features(const Mesh& mesh, double angle_threshold = 30.0);
    
    /**
     * @brief Compute accurate volume and surface area
     * 
     * Uses CGAL's robust algorithms for precise calculations.
     * 
     * @param mesh Mesh to measure
     * @return Volume (mm³) and surface area (mm²)
     */
    std::pair<double, double> compute_volume_and_area(const Mesh& mesh);
    
    // ========================================================================
    // MESH OPTIMIZATION
    // ========================================================================
    
    /**
     * @brief Simplify mesh while preserving important features
     * 
     * Reduces triangle count for faster processing while maintaining quality.
     * 
     * @param mesh Mesh to simplify
     * @param target_ratio Target triangle ratio (0.1 = 10% of original)
     * @param preserve_boundary Preserve mesh boundaries
     * @return Simplification results
     */
    CGALProcessingResult simplify_mesh(Mesh& mesh, double target_ratio = 0.5, bool preserve_boundary = true);
    
    /**
     * @brief Remesh for uniform triangle quality
     * 
     * Creates more uniform triangulation for better slicing results.
     * 
     * @param mesh Mesh to remesh
     * @param target_edge_length Target edge length (mm)
     * @return Remeshing results
     */
    CGALProcessingResult remesh_uniform(Mesh& mesh, double target_edge_length = 1.0);
    
    // ========================================================================
    // CONFIGURATION
    // ========================================================================
    
    /**
     * @brief Enable/disable parallel processing
     */
    void set_parallel_processing(bool enable);
    
    /**
     * @brief Set numerical precision tolerance
     */
    void set_precision_tolerance(double tolerance);
    
    /**
     * @brief Get CGAL version and capabilities
     */
    std::string get_cgal_info() const;
    
private:
    // ========================================================================
    // INTERNAL IMPLEMENTATION
    // ========================================================================
    
    class Impl; // PIMPL pattern for CGAL complexity
    std::unique_ptr<Impl> impl_;
    
    utils::Logger& logger_;
    
    // Internal conversion functions
    #ifdef MAKO_HAS_CGAL
    using CGALKernel = CGAL::Exact_predicates_inexact_constructions_kernel;
    using CGALMesh = CGAL::Surface_mesh<CGALKernel::Point_3>;
    using CGALPoint = CGALKernel::Point_3;
    
    CGALMesh mako_to_cgal(const Mesh& mako_mesh);
    Mesh cgal_to_mako(const CGALMesh& cgal_mesh);
    
    // Internal processing functions
    bool repair_self_intersections(CGALMesh& mesh);
    bool remove_degenerate_faces(CGALMesh& mesh);
    bool merge_duplicate_vertices(CGALMesh& mesh, double tolerance);
    bool fill_holes(CGALMesh& mesh);
    bool orient_faces(CGALMesh& mesh);
    
    // Analysis functions
    std::pair<double, double> compute_mesh_properties(const CGALMesh& mesh);
    BoundingBox compute_bounding_box(const CGALMesh& mesh);
    std::vector<Point3D> analyze_mesh_thickness(const CGALMesh& mesh, double min_thickness, int sample_count);
    #endif
    
    // Fallback implementations when CGAL not available
    CGALProcessingResult fallback_process_mesh(Mesh& mesh, const CGALProcessingOptions& options);
    CGALProcessingResult fallback_validate_mesh(const Mesh& mesh);
};

// ============================================================================
// UTILITY FUNCTIONS
// ============================================================================

/**
 * @brief Create default processing options for different use cases
 */
CGALProcessingOptions create_processing_options(const std::string& preset = "balanced");

/**
 * @brief Check if CGAL is available and functional
 */
bool is_cgal_available();

/**
 * @brief Get recommended processing options based on mesh size
 */
CGALProcessingOptions get_recommended_options(size_t triangle_count);

} // namespace geometry
} // namespace turbo_snail