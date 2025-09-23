/**
 * @file model_3d_manager.hpp
 * @brief 3D model loading, management, and rendering
 *
 * Handles 3D model file loading, mesh processing, quality validation,
 * and integration with the professional D3D11 viewer.
 */

#pragma once

#include <string>
#include <vector>
#include <memory>
#include <functional>

#include <d3d11.h>
#include <DirectXMath.h>
#include "../engine/geometry/geometry_types.hpp"

namespace turbo_snail {
namespace gui {

/**
 * @brief Mesh quality assessment results
 */
struct MeshQualityInfo {
    bool is_valid = false;
    bool is_watertight = false;
    bool is_printable = false;
    float quality_score = 0.0f;
    float surface_quality = 0.0f;
    float structural_integrity = 0.0f;
    float printability_score = 0.0f;
    float overhang_risk = 0.0f;
    float wall_thickness_score = 0.0f;
    bool has_thin_walls = false;
    bool has_overhangs = false;
    bool needs_supports = false;
    std::vector<std::string> recommendations;
    std::vector<std::string> critical_issues;
};

/**
 * @brief Model information structure
 */
struct ModelInfo {
    std::string filename;
    size_t triangle_count = 0;
    double volume = 0.0;
    struct {
        double x = 0, y = 0, z = 0;
    } bounds_min, bounds_max;
};

/**
 * @brief 3D model management class
 *
 * Handles model loading, mesh processing, quality validation,
 * and coordinates with the D3D11 viewer for rendering.
 */
class Model3DManager {
public:
    Model3DManager();
    ~Model3DManager();

    // Prevent copying
    Model3DManager(const Model3DManager&) = delete;
    Model3DManager& operator=(const Model3DManager&) = delete;

    // D3D device setup
    void set_d3d_device(ID3D11Device* device, ID3D11DeviceContext* device_context);

    // Model loading
    bool load_stl_file(const std::string& filename);
    bool load_obj_file(const std::string& filename);
    bool unload_model();
    bool is_model_loaded() const { return model_loaded_; }

    // Model information
    const std::string& get_model_name() const { return model_name_; }
    const ModelInfo& get_model_info() const { return model_info_; }
    const MeshQualityInfo& get_mesh_quality() const { return mesh_quality_; }

    // Mesh data access for D3D11 viewer
    const geometry::Mesh& get_geometry_mesh() const { return geometry_mesh_; }
    const geometry::Mesh::BoundingBox& get_bounding_box() const { return bounding_box_; }

    // Rendering
    void render_model(const MainWindow::ViewportSize& viewport_size);
    void upload_mesh_to_viewer(ID3D11Device* device);

    // Error handling
    void set_error_callback(std::function<void(const std::string&)> callback) {
        error_callback_ = callback;
    }

private:
    // Model data structures
    struct Triangle {
        float v1[3], v2[3], v3[3];
        float n1[3], n2[3], n3[3];
    };

    struct Model3D {
        std::vector<Triangle> triangles;
        float bounds_min[3];
        float bounds_max[3];
        double volume;
        int triangle_count;

        Model3D() : volume(0.0), triangle_count(0) {
            bounds_min[0] = bounds_min[1] = bounds_min[2] = FLT_MAX;
            bounds_max[0] = bounds_max[1] = bounds_max[2] = -FLT_MAX;
        }
    };

    // Core functionality
    bool load_model_from_file(const std::string& filename, bool is_stl);
    bool process_loaded_model();
    void calculate_model_metrics();
    void perform_mesh_validation();
    void perform_quality_assessment();
    void convert_to_geometry_mesh();

    // Mesh repair and optimization
    void repair_mesh_if_needed();
    void optimize_mesh_orientation();
    void ensure_consistent_winding();

    // File loading helpers
    bool validate_file_format(const std::string& filename, bool expected_stl);
    std::string get_file_extension(const std::string& filename);
    bool read_stl_binary(std::ifstream& file, Model3D& model);
    bool read_stl_ascii(std::ifstream& file, Model3D& model);
    bool read_obj_file(std::ifstream& file, Model3D& model);

    // Error reporting
    void report_error(const std::string& error);

    // Member variables
    bool model_loaded_;
    std::string model_name_;
    ModelInfo model_info_;
    MeshQualityInfo mesh_quality_;

    // Internal model data
    std::unique_ptr<Model3D> current_model_;
    geometry::Mesh geometry_mesh_;
    geometry::Mesh::BoundingBox bounding_box_;

    // D3D11 resources
    ID3D11Device* d3d_device_;
    ID3D11DeviceContext* d3d_device_context_;
    bool mesh_uploaded_to_viewer_;

    // Callbacks
    std::function<void(const std::string&)> error_callback_;

    // Constants
    static constexpr float MIN_QUALITY_THRESHOLD = 0.5f;
    static constexpr float GOOD_QUALITY_THRESHOLD = 0.8f;
    static constexpr float MAX_TRIANGLE_COUNT = 1000000;
};

} // namespace gui
} // namespace turbo_snail