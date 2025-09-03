/**
 * @file pro_support_optimizer.hpp  
 * @brief Pro-Tier Support Optimization for Easy Removal and Quality
 * 
 * Implements enhanced support algorithms for the MakoSlicer Pro tier:
 * - Smart contact point minimization for easy removal
 * - Surface quality prediction and preservation
 * - Optimal breakaway point generation
 * - Performance optimization for complex models
 * 
 * Uses available libraries: Assimp for mesh operations, Eigen for math
 */

#pragma once

#include "support_generator.hpp"
#include "../geometry/geometry_types.hpp"
#include <Eigen/Dense>
#include <vector>
#include <unordered_map>

namespace turbo_snail {
namespace supports {

/**
 * @brief Contact point optimization for easy support removal
 */
struct OptimalContactPoint {
    geometry::Point3D position;
    geometry::Point3D surface_normal;
    double contact_area = 1.0;              // mm² - minimized for easy removal
    double removal_force_estimate = 5.0;    // N - estimated force needed
    double surface_quality_impact = 0.3;    // 0.0-1.0 (lower = better surface)
    bool is_breakaway_point = false;        // Designed for clean breakage
    
    // Contact geometry optimization
    double contact_radius = 0.5;            // mm - optimized contact size
    double taper_angle = 60.0;              // degrees - taper for easy removal
    geometry::Point3D breakaway_direction;  // Optimal removal direction
};

/**
 * @brief Surface quality analysis for support placement
 */
struct SurfaceQualityAnalysis {
    std::vector<double> curvature_map;      // Surface curvature at each point
    std::vector<double> visibility_scores;  // How visible surface areas are
    std::vector<geometry::Point3D> critical_detail_areas; // High-detail regions to preserve
    
    // Quality metrics
    double average_surface_roughness = 0.1; // mm - estimated post-removal
    double detail_preservation_score = 0.9; // 0.0-1.0 (higher = better)
    int high_visibility_contacts = 0;       // Count of visible contact points
};

/**
 * @brief Pro-tier support structure with enhanced removal properties
 */
struct ProSupportStructure : public SupportStructure {
    std::vector<OptimalContactPoint> optimized_contacts;
    SurfaceQualityAnalysis quality_analysis;
    
    // Pro-tier metrics
    double easy_removal_score = 0.8;        // 0.0-1.0 (higher = easier removal)
    double post_processing_time_estimate = 5.0; // minutes
    double surface_finish_quality = 0.9;    // 0.0-1.0 (higher = better finish)
    
    // Performance optimization
    bool uses_sparse_sampling = true;       // Optimized for speed
    bool has_smart_breakaways = true;       // Breakaway points generated
    int optimization_iterations = 10;       // Algorithm iterations used
};

/**
 * @brief Pro-Tier Support Optimizer
 * 
 * Enhances basic support generation with Pro-tier algorithms:
 * - Minimal contact point optimization (without CGAL dependency)
 * - Smart surface quality preservation
 * - Performance optimization for large models
 * - Easy-removal breakaway point generation
 */
class ProSupportOptimizer {
public:
    /**
     * @brief Constructor
     */
    ProSupportOptimizer();
    
    /**
     * @brief Destructor  
     */
    ~ProSupportOptimizer();
    
    /**
     * @brief Optimize support structure for easy removal
     * @param basic_structure Original support structure from generator
     * @param mesh Original mesh for analysis
     * @param params Support generation parameters
     * @return Enhanced Pro-tier support structure
     */
    ProSupportStructure optimize_for_easy_removal(
        const SupportStructure& basic_structure,
        const geometry::Mesh& mesh,
        const SupportParameters& params
    );
    
    /**
     * @brief Analyze surface quality impact of support placement
     * @param mesh Original mesh
     * @param contact_points Proposed support contact points
     * @return Surface quality analysis with recommendations
     */
    SurfaceQualityAnalysis analyze_surface_quality_impact(
        const geometry::Mesh& mesh,
        const std::vector<geometry::Point3D>& contact_points
    );
    
    /**
     * @brief Generate optimal contact points with minimal surface impact
     * @param overhangs Detected overhang regions requiring support
     * @param mesh Original mesh for surface analysis
     * @param params Optimization parameters
     * @return Optimized contact points for easy removal
     */
    std::vector<OptimalContactPoint> generate_optimal_contact_points(
        const std::vector<geometry::Point3D>& overhangs,
        const geometry::Mesh& mesh,
        const SupportParameters& params
    );
    
    /**
     * @brief Create smart breakaway points for clean support removal
     * @param support_path Support structure path  
     * @param target_force Maximum desired removal force (Newtons)
     * @return Optimized breakaway points with directions
     */
    std::vector<OptimalContactPoint> generate_smart_breakaway_points(
        const std::vector<geometry::Point3D>& support_path,
        double target_force = 3.0  // N
    );
    
private:
    // Surface analysis using available libraries
    Eigen::VectorXd calculate_surface_curvature(const geometry::Mesh& mesh);
    std::vector<double> calculate_visibility_scores(const geometry::Mesh& mesh);
    std::vector<geometry::Point3D> identify_critical_details(const geometry::Mesh& mesh);
    
    // Contact point optimization  
    OptimalContactPoint optimize_contact_geometry(
        const geometry::Point3D& contact_point,
        const geometry::Point3D& surface_normal,
        const SurfaceQualityAnalysis& quality_analysis
    );
    
    // Mathematical optimization using Eigen
    Eigen::Vector3d calculate_optimal_removal_direction(
        const Eigen::Vector3d& contact_position,
        const Eigen::Vector3d& surface_normal
    );
    
    double estimate_removal_force(
        const OptimalContactPoint& contact,
        const geometry::Point3D& removal_direction
    );
    
    // Performance optimization for large models
    struct SpatialHashGrid {
        std::unordered_map<int64_t, std::vector<int>> grid;
        double cell_size = 5.0; // mm
        geometry::Point3D origin;
        
        int64_t hash_position(const geometry::Point3D& pos) const;
        std::vector<int> get_nearby_indices(const geometry::Point3D& pos, double radius) const;
    };
    
    SpatialHashGrid build_spatial_hash(const geometry::Mesh& mesh);
    
    // Quality assessment
    double calculate_easy_removal_score(const ProSupportStructure& structure);
    double estimate_post_processing_time(const ProSupportStructure& structure);
    double predict_surface_finish_quality(
        const ProSupportStructure& structure,
        const SurfaceQualityAnalysis& analysis
    );
    
    // Progress tracking
    std::function<void(double)> progress_callback_;
    void update_progress(double progress);
};

/**
 * @brief High-level Pro-tier convenience functions
 */

/**
 * @brief Generate Pro-tier easy-removal supports
 * @param mesh Mesh requiring supports
 * @param overhang_angle Overhang threshold in degrees
 * @return Pro-tier support structure optimized for easy removal
 */
ProSupportStructure generate_pro_easy_removal_supports(
    const geometry::Mesh& mesh,
    double overhang_angle = 45.0
);

/**
 * @brief Calculate support removal difficulty score
 * @param structure Support structure to analyze
 * @return Removal difficulty (0.0 = very easy, 1.0 = very difficult)
 */
double calculate_removal_difficulty(const ProSupportStructure& structure);

/**
 * @brief Estimate post-processing time savings vs standard supports
 * @param pro_structure Pro-tier optimized structure
 * @param standard_volume Standard support volume for comparison
 * @return Time savings in minutes
 */
double estimate_post_processing_time_savings(
    const ProSupportStructure& pro_structure,
    double standard_volume
);

} // namespace supports  
} // namespace turbo_snail