/**
 * @file model_viewer.hpp
 * @brief 3D model viewer component for the simple GUI
 *
 * This component provides 3D model viewing capabilities with camera controls,
 * using the existing D3D11 model viewer infrastructure.
 */

#pragma once

#include <memory>
#include <string>

// Forward declarations
struct ID3D11Device;
struct ID3D11DeviceContext;
struct ImVec2;

namespace turbo_snail {

namespace geometry {
    struct Mesh;
    struct Point3D;
}

namespace gui {
namespace d3d11_viewer {
    class D3D11ModelViewer;
}

/**
 * @struct CameraState
 * @brief Current camera position and orientation
 */
struct CameraState {
    float rotation_x = 30.0f;      // Vertical rotation (degrees)
    float rotation_y = 45.0f;      // Horizontal rotation (degrees)
    float zoom = 0.3f;             // Zoom level
    float pan_x = 0.0f;            // Horizontal pan
    float pan_y = 0.0f;            // Vertical pan
    float model_offset_x = 0.0f;    // Model X position on build plate
    float model_offset_z = 0.0f;    // Model Z position on build plate
};

/**
 * @class ModelViewer
 * @brief 3D model viewer component with camera controls
 */
class ModelViewer {
public:
    ModelViewer();
    ~ModelViewer();

    /**
     * @brief Initialize the model viewer
     * @param d3d_device D3D11 device
     * @param d3d_context D3D11 device context
     * @return true if initialization successful
     */
    bool initialize(ID3D11Device* d3d_device, ID3D11DeviceContext* d3d_context);

    /**
     * @brief Render the 3D model
     * @param mesh 3D mesh to render
     * @param viewer_size Size of the viewer area
     * @param canvas_pos Position of the canvas in screen coordinates
     * @param filament_color Color for the model
     */
    void render(const geometry::Mesh& mesh, ImVec2 viewer_size, ImVec2 canvas_pos,
                ImVec4 filament_color = ImVec4(0.8f, 0.2f, 0.2f, 1.0f));

    /**
     * @brief Handle mouse input for camera controls
     * @param viewer_size Size of the viewer area
     * @param canvas_pos Position of the canvas
     */
    void handle_input(ImVec2 viewer_size, ImVec2 canvas_pos);

    /**
     * @brief Reset camera to default position
     */
    void reset_view();

    /**
     * @brief Zoom to fit the model
     * @param min_bounds Minimum bounds of the model
     * @param max_bounds Maximum bounds of the model
     */
    void zoom_to_fit(const geometry::Point3D& min_bounds, const geometry::Point3D& max_bounds);

    /**
     * @brief Get current camera state
     * @return Reference to camera state
     */
    const CameraState& get_camera_state() const { return camera_state_; }

    /**
     * @brief Set camera state
     * @param state New camera state
     */
    void set_camera_state(const CameraState& state) { camera_state_ = state; }

    /**
     * @brief Check if viewer is initialized
     * @return true if initialized
     */
    bool is_initialized() const { return initialized_; }

    /**
     * @brief Toggle wireframe mode
     */
    void toggle_wireframe();

    /**
     * @brief Toggle build plate visibility
     */
    void toggle_build_plate();

    /**
     * @brief Toggle grid visibility
     */
    void toggle_grid();

private:
    // Internal D3D11 model viewer
    std::unique_ptr<gui::d3d11_viewer::D3D11ModelViewer> d3d_viewer_;

    // Camera state
    CameraState camera_state_;

    // Viewer state
    bool initialized_;
    bool wireframe_mode_;
    bool show_build_plate_;
    bool show_grid_;

    // Input state
    bool is_dragging_;
    bool is_panning_;
    bool is_model_dragging_;
    ImVec2 last_mouse_pos_;

    // Model bounds for zoom fitting
    geometry::Point3D model_min_bounds_;
    geometry::Point3D model_max_bounds_;
    bool has_model_bounds_;

    // D3D11 devices
    ID3D11Device* device_;
    ID3D11DeviceContext* context_;
};

/**
 * @brief Helper function to create default model viewer
 * @return Unique pointer to ModelViewer instance
 */
std::unique_ptr<ModelViewer> create_model_viewer();

} // namespace turbo_snail