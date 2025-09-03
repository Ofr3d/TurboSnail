/**
 * @file orientation_optimizer.hpp
 * @brief AI-enhanced orientation optimization for 3D printing
 */

#pragma once

#include "../geometry/geometry_types.hpp"
#include <vector>
#include <array>

namespace turbo_snail {
namespace ai {

/**
 * @brief Orientation analysis parameters
 */
struct OrientationParams {
    // Multi-objective optimization weights
    double speed_priority = 0.4;      // Minimize Z-height for speed
    double quality_priority = 0.4;    // Minimize overhangs on visible surfaces  
    double material_priority = 0.2;   // Minimize support volume
    
    // Geometric feature thresholds
    double overhang_angle_threshold = 45.0;  // Degrees
    double support_angle_threshold = 60.0;   // Degrees
    double min_feature_size = 0.1;           // mm
    
    // Printer-specific settings
    bool is_bed_slinger = false;             // Y-axis limitations
    bool has_enclosure = true;               // Warping considerations
    double build_volume_x = 200.0;           // mm
    double build_volume_y = 200.0;           // mm
    double build_volume_z = 200.0;           // mm
};

/**
 * @brief Geometric feature extraction result
 */
struct GeometricFeatures {
    double surface_area = 0.0;
    double volume = 0.0;
    double overhang_surface_area = 0.0;
    double support_volume_estimate = 0.0;
    geometry::Point3D center_of_gravity;
    geometry::BoundingBox bounding_box;
    
    // Wall thickness analysis
    std::vector<double> thickness_histogram;
    double min_thickness = 0.0;
    double avg_thickness = 0.0;
    double max_thickness = 0.0;
    
    // Feature complexity
    int sharp_edges = 0;
    int internal_cavities = 0;
    double detail_density = 0.0;
};

/**
 * @brief Orientation candidate evaluation
 */
struct OrientationCandidate {
    geometry::Matrix3x3 rotation_matrix;
    double total_score = 0.0;
    
    // Individual scores (0-1, higher is better)
    double speed_score = 0.0;        // Based on Z-height
    double quality_score = 0.0;      // Based on overhang minimization
    double material_score = 0.0;     // Based on support requirements
    double printability_score = 0.0; // Physics-based constraints
    
    // Detailed metrics
    double z_height = 0.0;
    double overhang_area = 0.0;
    double support_volume = 0.0;
    double estimated_print_time = 0.0;  // hours
    bool fits_build_volume = true;
};

/**
 * @brief AI-enhanced orientation optimizer
 */
class OrientationOptimizer {
public:
    /**
     * @brief Find optimal orientation for 3D printing
     * @param mesh Input mesh to optimize
     * @param params Optimization parameters
     * @return Best orientation candidate
     */
    static OrientationCandidate find_optimal_orientation(
        const geometry::Mesh& mesh,
        const OrientationParams& params = OrientationParams{}
    );
    
    /**
     * @brief Extract geometric features from mesh
     * @param mesh Input mesh
     * @return Extracted features for ML analysis
     */
    static GeometricFeatures extract_geometric_features(const geometry::Mesh& mesh);
    
    /**
     * @brief Generate orientation candidates using systematic sampling
     * @param mesh Input mesh
     * @param params Optimization parameters
     * @return Vector of orientation candidates to evaluate
     */
    static std::vector<OrientationCandidate> generate_candidates(
        const geometry::Mesh& mesh,
        const OrientationParams& params
    );
    
    /**
     * @brief Evaluate single orientation candidate
     * @param mesh Input mesh
     * @param candidate Candidate to evaluate
     * @param params Optimization parameters
     * @return Updated candidate with scores
     */
    static OrientationCandidate evaluate_candidate(
        const geometry::Mesh& mesh,
        OrientationCandidate candidate,
        const OrientationParams& params
    );

private:
    /**
     * @brief Calculate support volume for given orientation
     * @param mesh Input mesh (transformed)
     * @param params Optimization parameters
     * @return Estimated support volume in mm³
     */
    static double calculate_support_volume(
        const geometry::Mesh& mesh,
        const OrientationParams& params
    );
    
    /**
     * @brief Calculate overhang surface area
     * @param mesh Input mesh (transformed)
     * @param params Optimization parameters
     * @return Overhang surface area in mm²
     */
    static double calculate_overhang_area(
        const geometry::Mesh& mesh,
        const OrientationParams& params
    );
    
    /**
     * @brief Estimate print time for orientation
     * @param features Geometric features
     * @param candidate Orientation candidate
     * @return Estimated print time in hours
     */
    static double estimate_print_time(
        const GeometricFeatures& features,
        const OrientationCandidate& candidate
    );
    
    static constexpr double DEGREES_TO_RADIANS = 0.017453292519943295;
    static constexpr int NUM_ORIENTATION_CANDIDATES = 18;  // Systematic sampling
};

} // namespace ai
} // namespace turbo_snail