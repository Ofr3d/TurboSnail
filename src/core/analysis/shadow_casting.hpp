/**
 * @file shadow_casting.hpp
 * @brief Shadow Casting Algorithm for Overhang Detection
 * 
 * Implementation of ray-casting based overhang detection for 3D printing.
 * Uses hemisphere visibility analysis to determine support requirements.
 * 
 * Key Features:
 * - Ray-casting in 360-degree hemisphere for surface visibility
 * - Overhang angle threshold detection (typically 45-60 degrees)
 * - Support structure requirement analysis
 * - Optimized spatial queries for large meshes
 */

#pragma once

#include "../geometry/geometry_types.hpp"
#include <vector>
#include <memory>
#include <functional>

namespace turbo_snail {
namespace analysis {

/**
 * @brief Ray casting result for a single ray
 */
struct RaycastResult {
    bool hit = false;
    geometry::Point3D hit_point;
    geometry::Point3D hit_normal;
    double distance = 0.0;
    int triangle_id = -1;
};

/**
 * @brief Overhang analysis result for a surface point
 */
struct OverhangResult {
    geometry::Point3D position;
    geometry::Point3D normal;
    double overhang_angle = 0.0;        // Angle from vertical (0 = vertical, 90 = horizontal)
    double support_necessity = 0.0;     // 0.0 = no support, 1.0 = critical support needed
    bool needs_support = false;
    
    // Visibility analysis
    int visible_directions = 0;          // How many rays didn't hit geometry
    double visibility_ratio = 0.0;       // Ratio of visible rays (0.0 to 1.0)
    
    // Support recommendations
    geometry::Point3D support_direction; // Best direction to place support
    double support_distance = 0.0;       // Distance to place support structure
};

/**
 * @brief Parameters for shadow casting analysis
 */
struct ShadowCastingParameters {
    double overhang_threshold = 45.0;    // Degrees - surfaces steeper than this need support
    double critical_threshold = 30.0;    // Degrees - surfaces steeper than this are critical
    int hemisphere_rays = 64;            // Number of rays to cast in hemisphere
    double ray_length = 100.0;           // mm - maximum ray casting distance
    double surface_sampling = 0.5;       // mm - distance between sample points
    
    // Support generation parameters
    double min_support_distance = 2.0;   // mm - minimum distance for support placement
    double max_support_distance = 50.0;  // mm - maximum support reach
    bool analyze_islands = true;         // Detect floating geometry islands
    
    // Performance parameters
    int max_triangles_per_query = 1000;  // Limit for spatial queries
    bool use_approximate_normals = false; // Use triangle normals vs interpolated
};

/**
 * @brief Complete overhang analysis result for entire mesh
 */
struct MeshOverhangAnalysis {
    std::vector<OverhangResult> overhang_points;
    std::vector<geometry::Point3D> support_positions;
    
    // Statistics
    int total_sample_points = 0;
    int overhangs_detected = 0;
    int critical_overhangs = 0;
    int floating_islands = 0;
    double total_support_volume = 0.0;
    
    // Performance metrics
    double analysis_time = 0.0;
    int rays_cast = 0;
    int triangle_intersections = 0;
};

/**
 * @brief Shadow Casting Algorithm for Overhang Detection
 * 
 * Uses ray-casting in hemisphere patterns to detect surfaces that are not
 * adequately supported by geometry below them. Identifies overhang angles
 * and recommends support structure placement.
 */
class ShadowCaster {
public:
    /**
     * @brief Constructor
     */
    ShadowCaster();
    
    /**
     * @brief Destructor
     */
    ~ShadowCaster();
    
    /**
     * @brief Analyze mesh for overhangs and support requirements
     * @param mesh Input mesh to analyze
     * @param params Analysis parameters
     * @return Complete overhang analysis results
     */
    MeshOverhangAnalysis analyze_overhangs(const geometry::Mesh& mesh,
                                          const ShadowCastingParameters& params);
    
    /**
     * @brief Cast rays from a point to detect visibility
     * @param origin Point to cast rays from
     * @param normal Surface normal at the point
     * @param params Analysis parameters
     * @return Visibility analysis result
     */
    OverhangResult analyze_point(const geometry::Point3D& origin,
                                const geometry::Point3D& normal,
                                const ShadowCastingParameters& params);
    
    /**
     * @brief Set progress callback for long analyses
     * @param callback Function called with progress (0.0 to 1.0)
     */
    void set_progress_callback(std::function<void(double)> callback);
    
    /**
     * @brief Get recommended support positions
     * @param analysis_result Previous analysis result
     * @param params Analysis parameters
     * @return Optimized support placement positions
     */
    std::vector<geometry::Point3D> generate_support_positions(
        const MeshOverhangAnalysis& analysis_result,
        const ShadowCastingParameters& params);

private:
    // Ray casting engine
    void build_acceleration_structure(const geometry::Mesh& mesh);
    RaycastResult cast_ray(const geometry::Point3D& origin, 
                          const geometry::Point3D& direction);
    
    // Hemisphere ray generation
    std::vector<geometry::Point3D> generate_hemisphere_rays(int ray_count);
    geometry::Point3D transform_ray_to_surface(const geometry::Point3D& ray,
                                              const geometry::Point3D& normal);
    
    // Surface sampling
    std::vector<geometry::Point3D> sample_mesh_surface(const geometry::Mesh& mesh,
                                                      double sampling_distance);
    std::vector<geometry::Point3D> sample_triangle_surface(const geometry::Triangle& triangle,
                                                          double sampling_distance);
    
    // Overhang analysis
    double calculate_overhang_angle(const geometry::Point3D& surface_normal);
    double calculate_support_necessity(double overhang_angle, 
                                      double visibility_ratio,
                                      const ShadowCastingParameters& params);
    geometry::Point3D find_best_support_direction(const OverhangResult& overhang);
    
    // Island detection
    std::vector<std::vector<int>> detect_floating_islands(const geometry::Mesh& mesh);
    bool is_triangle_connected_to_bed(const geometry::Triangle& triangle,
                                     const geometry::Mesh& mesh,
                                     double bed_z);
    
    // Spatial acceleration
    struct AccelerationNode {
        geometry::Point3D min_bound, max_bound;
        std::vector<int> triangle_indices;
        std::unique_ptr<AccelerationNode> left, right;
    };
    
    std::unique_ptr<AccelerationNode> acceleration_tree_;
    const geometry::Mesh* current_mesh_;
    
    // Ray generation cache
    std::vector<geometry::Point3D> cached_hemisphere_rays_;
    int cached_ray_count_ = 0;
    
    // Progress tracking
    std::function<void(double)> progress_callback_;
    
    // Performance counters
    mutable int total_rays_cast_ = 0;
    mutable int total_intersections_tested_ = 0;
    mutable double total_analysis_time_ = 0.0;
};

/**
 * @brief Helper function to perform quick overhang analysis
 * @param mesh Input mesh
 * @param overhang_threshold Angle threshold in degrees
 * @return List of points that need support
 */
std::vector<geometry::Point3D> detect_overhangs(const geometry::Mesh& mesh,
                                               double overhang_threshold = 45.0);

/**
 * @brief Helper function to calculate overhang angle from surface normal
 * @param surface_normal Normal vector of the surface
 * @return Angle in degrees from vertical (0 = pointing up, 90 = horizontal)
 */
double calculate_overhang_angle(const geometry::Point3D& surface_normal);

} // namespace analysis
} // namespace turbo_snail