#pragma once

#include <vector>
#include <memory>
#include <unordered_map>
#include <unordered_set>
#include <CGAL/AABB_tree.h>
#include <CGAL/AABB_traits.h>
#include <embree3/rtcore.h>

namespace mako {
namespace support {

/**
 * @brief Point in 3D space with normal vector
 */
struct ContactPoint {
    double x, y, z;           // Position
    double nx, ny, nz;        // Surface normal at contact
    double support_angle;     // Angle from vertical for support
    double accessibility;     // 0.0-1.0, how accessible for removal
    int layer_index;          // Which layer this contact serves
    bool is_critical;         // Critical structural point
    double contact_area;      // Minimal contact area needed
};

/**
 * @brief Support path from contact point to build plate
 */
struct SupportPath {
    std::vector<ContactPoint> waypoints;  // Path segments
    double total_length;                  // Path length
    double stability_score;               // Structural stability
    bool collision_free;                  // No geometry collisions
    std::vector<int> supported_layers;    // Layers this path supports
};

/**
 * @brief Overhang region requiring support
 */
struct OverhangRegion {
    std::vector<std::pair<double, double>> boundary_points; // XY boundary
    int layer_index;                      // Which layer
    double overhang_angle;                // Degrees from vertical
    double area;                          // Region area
    double criticality;                   // How critical to support (0-1)
    bool needs_support;                   // Final decision
};

/**
 * @brief Enclosed volume that could trap supports
 */
struct EnclosedVolume {
    std::vector<std::pair<double, double>> openings; // Exit points (XY)
    double volume;                        // Internal volume
    double min_opening_size;              // Smallest opening diameter
    bool supports_removable;              // Can supports be extracted
    std::vector<ContactPoint> internal_contacts; // Contacts inside volume
};

/**
 * @brief Revolutionary support generation with geometry intelligence
 * 
 * Features:
 * - Layer-by-layer overhang analysis
 * - Perpendicular contact optimization using ray-casting
 * - Topology-aware accessibility checking
 * - Minimal contact area calculation
 * - "Encagement" prevention system
 * - Tree support evolution with collision avoidance
 */
class IntelligentSupportGenerator {
private:
    // Embree ray-tracing context
    RTCDevice embree_device_;
    RTCScene embree_scene_;
    
    // CGAL geometry processing
    using AABB_Tree = CGAL::AABB_tree<CGAL::AABB_traits<CGAL::Simple_cartesian<double>::Kernel,
                                                       CGAL::Simple_cartesian<double>::Triangle_3>>;
    std::unique_ptr<AABB_Tree> geometry_tree_;
    
    // Layer data
    struct LayerData {
        std::vector<std::vector<std::pair<double, double>>> polygons;
        double z_height;
        std::vector<OverhangRegion> overhangs;
        std::vector<EnclosedVolume> enclosed_volumes;
    };
    std::vector<LayerData> layers_;
    
    // Configuration
    struct Config {
        double overhang_threshold = 45.0;        // Degrees
        double max_contact_area = 0.5;           // mm²
        double min_perpendicular_angle = 75.0;   // Degrees from parallel
        double accessibility_threshold = 0.3;    // Minimum accessibility score
        double support_density = 0.15;           // Support fill density
        bool enable_tree_supports = true;        // Use tree vs classic
        double tree_branch_angle = 40.0;         // Tree growth angle limit
        double min_opening_size = 2.0;           // mm for support removal
    } config_;
    
public:
    IntelligentSupportGenerator();
    ~IntelligentSupportGenerator();
    
    /**
     * @brief Initialize with layer geometry data
     * @param layer_polygons Polygon data for each layer
     * @param layer_heights Z heights for each layer
     */
    bool initialize(const std::vector<std::vector<std::vector<std::pair<double, double>>>>& layer_polygons,
                   const std::vector<double>& layer_heights);
    
    /**
     * @brief Generate intelligent support structures
     * @return Vector of support paths from contacts to build plate
     */
    std::vector<SupportPath> generate_supports();
    
    /**
     * @brief Configure support generation parameters
     */
    void set_config(const Config& config) { config_ = config; }
    Config& get_config() { return config_; }
    
    /**
     * @brief Get debug information about overhang analysis
     */
    std::vector<OverhangRegion> get_overhang_regions() const;
    
    /**
     * @brief Get enclosed volumes that could trap supports
     */
    std::vector<EnclosedVolume> get_enclosed_volumes() const;

private:
    // === CORE ANALYSIS FUNCTIONS ===
    
    /**
     * @brief Analyze layer N+1 to determine support needs for layer N
     * @param layer_index Layer to analyze
     * @return Overhang regions requiring support
     */
    std::vector<OverhangRegion> analyze_overhangs(int layer_index);
    
    /**
     * @brief Find optimal perpendicular contact points for overhang region
     * @param region Overhang region needing support
     * @return Optimal contact points with minimal area
     */
    std::vector<ContactPoint> calculate_perpendicular_contacts(const OverhangRegion& region);
    
    /**
     * @brief Check if support contact is accessible for removal
     * @param contact Contact point to check
     * @return Accessibility score 0.0-1.0
     */
    double calculate_accessibility(const ContactPoint& contact);
    
    /**
     * @brief Detect enclosed volumes that could trap supports
     * @param layer_index Layer to analyze
     * @return List of problematic enclosed volumes
     */
    std::vector<EnclosedVolume> detect_enclosed_volumes(int layer_index);
    
    // === RAY-CASTING FUNCTIONS ===
    
    /**
     * @brief Cast ray downward to find support contact point
     * @param start_x Start X coordinate
     * @param start_y Start Y coordinate  
     * @param start_z Start Z coordinate
     * @param direction_x Ray direction X
     * @param direction_y Ray direction Y
     * @param direction_z Ray direction Z
     * @return Contact point if hit, null if no intersection
     */
    std::optional<ContactPoint> cast_support_ray(double start_x, double start_y, double start_z,
                                                double direction_x, double direction_y, double direction_z);
    
    /**
     * @brief Find surface normal at intersection point
     * @param x X coordinate
     * @param y Y coordinate
     * @param z Z coordinate
     * @return Surface normal vector
     */
    std::tuple<double, double, double> get_surface_normal(double x, double y, double z);
    
    /**
     * @brief Check if line segment collides with geometry
     * @param start_x Start point X
     * @param start_y Start point Y
     * @param start_z Start point Z
     * @param end_x End point X
     * @param end_y End point Y
     * @param end_z End point Z
     * @return True if collision detected
     */
    bool check_collision(double start_x, double start_y, double start_z,
                        double end_x, double end_y, double end_z);
    
    // === SUPPORT PATH GENERATION ===
    
    /**
     * @brief Generate support path from contact point to build plate
     * @param contact Starting contact point
     * @return Complete support path with collision avoidance
     */
    SupportPath generate_support_path(const ContactPoint& contact);
    
    /**
     * @brief Optimize support path for minimal material usage
     * @param path Support path to optimize
     * @return Optimized path with better efficiency
     */
    SupportPath optimize_path(const SupportPath& path);
    
    /**
     * @brief Generate tree support structure
     * @param contacts Multiple contact points to support
     * @return Tree support with branching structure
     */
    std::vector<SupportPath> generate_tree_support(const std::vector<ContactPoint>& contacts);
    
    // === GEOMETRIC UTILITIES ===
    
    /**
     * @brief Calculate angle between two vectors
     * @param v1_x First vector X
     * @param v1_y First vector Y
     * @param v1_z First vector Z
     * @param v2_x Second vector X
     * @param v2_y Second vector Y
     * @param v2_z Second vector Z
     * @return Angle in degrees
     */
    double calculate_angle(double v1_x, double v1_y, double v1_z,
                          double v2_x, double v2_y, double v2_z);
    
    /**
     * @brief Check if point is inside polygon (2D)
     * @param x Point X coordinate
     * @param y Point Y coordinate
     * @param polygon Polygon vertices
     * @return True if point is inside
     */
    bool point_in_polygon(double x, double y, 
                         const std::vector<std::pair<double, double>>& polygon);
    
    /**
     * @brief Calculate distance between two points
     * @param x1 Point 1 X
     * @param y1 Point 1 Y
     * @param z1 Point 1 Z
     * @param x2 Point 2 X
     * @param y2 Point 2 Y
     * @param z2 Point 2 Z
     * @return Distance
     */
    double calculate_distance(double x1, double y1, double z1,
                             double x2, double y2, double z2);
    
    // === TOPOLOGY ANALYSIS ===
    
    /**
     * @brief Find all openings in a layer that could be exit paths
     * @param layer_index Layer to analyze
     * @return Opening positions and sizes
     */
    std::vector<std::pair<std::pair<double, double>, double>> find_openings(int layer_index);
    
    /**
     * @brief Check if support can be extracted through opening
     * @param support_pos Support position
     * @param opening_pos Opening position
     * @param opening_size Opening diameter
     * @return True if extractable
     */
    bool can_extract_through_opening(const std::pair<double, double>& support_pos,
                                   const std::pair<double, double>& opening_pos,
                                   double opening_size);
    
    /**
     * @brief Calculate minimum contact area for stability
     * @param contact Contact point
     * @param supported_area Area being supported
     * @return Minimum contact area needed
     */
    double calculate_min_contact_area(const ContactPoint& contact, double supported_area);
    
    // === EMBREE SETUP ===
    
    /**
     * @brief Initialize Embree ray-tracing scene
     */
    bool setup_embree_scene();
    
    /**
     * @brief Add layer geometry to Embree scene
     * @param layer_index Layer to add
     */
    void add_layer_to_scene(int layer_index);
    
    /**
     * @brief Cleanup Embree resources
     */
    void cleanup_embree();
};

/**
 * @brief Support generation configuration presets
 */
namespace presets {
    
    /**
     * @brief Quality-focused support configuration
     * Minimizes contact area, maximizes accessibility
     */
    IntelligentSupportGenerator::Config quality_preset();
    
    /**
     * @brief Speed-focused support configuration  
     * Faster generation with acceptable quality
     */
    IntelligentSupportGenerator::Config speed_preset();
    
    /**
     * @brief Minimal support configuration
     * Absolute minimum supports for basic functionality
     */
    IntelligentSupportGenerator::Config minimal_preset();
    
    /**
     * @brief Complex geometry preset
     * Enhanced settings for intricate models with enclosed volumes
     */
    IntelligentSupportGenerator::Config complex_geometry_preset();
}

} // namespace support
} // namespace mako