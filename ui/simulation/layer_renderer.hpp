/**
 * @file layer_renderer.hpp
 * @brief Layer-by-layer visualization renderer for print simulation
 * @author TurboSnail Production Team
 * @date September 2025
 */

#pragma once

#include <d3d11.h>
#include <DirectXMath.h>
#include <imgui.h>
#include <vector>
#include <memory>
#include <chrono>
#include <functional>

#include "../../engine/simulation/print_simulation_core.hpp"
#include "../../engine/geometry/geometry_types.hpp"
#include "../../ui/imgui/d3d11_model_viewer.hpp"

namespace turbo_snail {
namespace ui {
namespace simulation {

using namespace DirectX;

/**
 * @brief Rendering modes for layer visualization
 */
enum class RenderMode {
    SOLID,          // Solid color rendering
    WIREFRAME,      // Wireframe mode
    TRANSPARENT,    // Transparent with alpha blending
    HEATMAP,        // Temperature/quality heatmap
    SPEED_MAP,      // Speed visualization
    CROSS_SECTION   // Cross-sectional view
};

/**
 * @brief Visual effects and settings
 */
struct RenderSettings {
    RenderMode mode = RenderMode::SOLID;
    bool show_print_head = true;
    bool show_extrusion_path = true;
    bool show_build_plate = true;
    bool show_grid = true;
    bool show_axes = true;
    bool show_trajectory = true;
    bool show_quality_overlay = true;
    bool show_collision_warnings = true;

    // Visual settings
    float layer_opacity = 0.8f;
    float path_width = 2.0f;
    float head_size = 5.0f;
    float trajectory_length = 50.0f;

    // Color settings
    XMVECTORF32 layer_color = {0.3f, 0.6f, 0.9f, 1.0f};  // Blue
    XMVECTORF32 path_color = {0.9f, 0.3f, 0.3f, 1.0f};  // Red
    XMVECTORF32 head_color = {0.9f, 0.9f, 0.1f, 1.0f};  // Yellow
    XMVECTORF32 collision_color = {1.0f, 0.0f, 0.0f, 1.0f};  // Red
    XMVECTORF32 quality_good_color = {0.0f, 1.0f, 0.0f, 1.0f};  // Green
    XMVECTORF32 quality_bad_color = {1.0f, 0.0f, 0.0f, 1.0f};  // Red

    // Heatmap settings
    float heat_min_temp = 180.0f;
    float heat_max_temp = 250.0f;
    XMVECTORF32 heat_cold_color = {0.0f, 0.0f, 1.0f, 1.0f};  // Blue
    XMVECTORF32 heat_hot_color = {1.0f, 0.0f, 0.0f, 1.0f};  // Red

    // Animation settings
    bool animate_extrusion = true;
    float animation_speed = 1.0f;
    bool show_layer_buildup = true;
    float buildup_speed = 1.0f;
};

/**
 * @brief Camera settings for layer view
 */
struct LayerCamera {
    float rotation_x = 30.0f;
    float rotation_y = 45.0f;
    float zoom = 200.0f;
    float pan_x = 0.0f;
    float pan_y = 0.0f;
    float height_offset = 0.0f;

    // Interaction state
    bool is_rotating = false;
    bool is_panning = false;
    ImVec2 last_mouse_pos = {0.0f, 0.0f};

    // Layer view settings
    bool auto_follow_layer = true;
    bool show_all_layers = false;
    float layer_range_min = 0.0f;
    float layer_range_max = 1.0f;
};

/**
 * @brief D3D11 vertex structure for layer rendering
 */
struct LayerVertex {
    XMFLOAT3 position;
    XMFLOAT3 normal;
    XMFLOAT4 color;
    XMFLOAT2 uv;
    float temperature;
    float speed;
    float quality;
    float layer_height;
};

/**
 * @brief Print head visualization data
 */
struct PrintHeadVisualization {
    XMFLOAT3 position;
    XMFLOAT3 orientation;
    float temperature;
    float nozzle_diameter;
    bool is_extruding;
    float extrusion_amount;
    std::chrono::steady_clock::time_point timestamp;
};

/**
 * @brief Layer rendering batch
 */
struct LayerRenderBatch {
    size_t layer_index;
    ID3D11Buffer* vertex_buffer = nullptr;
    ID3D11Buffer* index_buffer = nullptr;
    uint32_t vertex_count = 0;
    uint32_t index_count = 0;
    XMFLOAT4 color;
    float opacity;
    bool is_visible;
    bool needs_update;

    // Layer statistics
    float min_temp = 0.0f;
    float max_temp = 0.0f;
    float avg_temp = 0.0f;
    float quality_score = 1.0f;
};

/**
 * @brief Professional layer-by-layer visualization renderer
 *
 * This class provides high-performance D3D11-based rendering for print simulation,
 * supporting multiple visualization modes, real-time animation, and quality overlays.
 */
class LayerRenderer {
public:
    LayerRenderer();
    ~LayerRenderer();

    // Initialization and setup
    bool Initialize(ID3D11Device* device, ID3D11DeviceContext* context);
    bool InitializeShaders();
    bool CreateRenderTargets(int width, int height);

    // Rendering interface
    void Render(ID3D11Device* device, ID3D11DeviceContext* context,
                const ::turbo_snail::simulation::PrintSimulationCore& simulation_core,
                const RenderSettings& settings,
                ImVec2 viewport_size);

    void RenderSingleLayer(ID3D11DeviceContext* context,
                          size_t layer_index,
                          const RenderSettings& settings);

    void RenderLayerRange(ID3D11DeviceContext* context,
                         size_t start_layer, size_t end_layer,
                         const RenderSettings& settings);

    // Camera controls
    void HandleInput(ImVec2 viewport_size, ImVec2 canvas_pos);
    void ResetCamera();
    void FocusOnLayer(size_t layer_index);
    void ZoomToExtents();

    // Layer management
    void UpdateLayerData(const ::turbo_snail::simulation::LayerSimulation& layer_data);
    void UpdateAllLayers(const std::vector<::turbo_snail::simulation::LayerSimulation>& layers);
    void ClearLayerData();
    void SetVisibleLayerRange(size_t start, size_t end);

    // Visualization modes
    void SetRenderMode(RenderMode mode);
    void SetHeatmapRange(float min_temp, float max_temp);
    void EnableQualityOverlay(bool enable);
    void SetLayerOpacity(float opacity);

    // Animation control
    void SetAnimationSpeed(float speed);
    void EnableAnimation(bool enable);
    void SetBuildupAnimation(bool enable, float speed);

    // Print head visualization
    void UpdatePrintHead(const ::turbo_snail::simulation::PrintHeadState& head_state);
    void ShowPrintHeadTrajectory(bool show, float length);
    void RenderPrintHead(ID3D11DeviceContext* context, const RenderSettings& settings);

    // Quality visualization
    void RenderQualityOverlay(ID3D11DeviceContext* context);
    void RenderCollisionWarnings(ID3D11DeviceContext* context);
    void RenderSpeedVisualization(ID3D11DeviceContext* context);

    // Performance optimization
    void EnableGPUAcceleration(bool enable);
    void SetMaxVisibleLayers(size_t max_layers);
    void EnableLayerStreaming(bool enable);

    // Utility functions
    ImVec2 WorldToScreen(const XMFLOAT3& world_pos) const;
    XMFLOAT3 ScreenToWorld(const ImVec2& screen_pos) const;
    bool IsPointVisible(const XMFLOAT3& point) const;

    // Configuration
    void SetPrinterProfile(const config::PrinterProfile& profile);
    void SetBuildVolume(float x, float y, float z);

    // Debug and analysis
    void EnableDebugMode(bool enable);
    void ShowRenderStatistics(bool show);
    void ExportCurrentView(const std::string& filename);

    // Callbacks
    void SetLayerSelectedCallback(std::function<void(size_t)> callback);
    void SetPointHoveredCallback(std::function<void(const XMFLOAT3&, size_t)> callback);

    // Getters
    const LayerCamera& GetCamera() const { return camera_; }
    const RenderSettings& GetSettings() const { return settings_; }
    size_t GetVisibleLayerCount() const;
    float GetAverageFPS() const;

private:
    // D3D11 resources
    ID3D11Device* device_ = nullptr;
    ID3D11DeviceContext* context_ = nullptr;

    // Shaders and pipeline state
    ID3D11VertexShader* vertex_shader_ = nullptr;
    ID3D11PixelShader* pixel_shader_ = nullptr;
    ID3D11InputLayout* input_layout_ = nullptr;
    ID3D11Buffer* constant_buffer_ = nullptr;
    ID3D11RasterizerState* rasterizer_state_ = nullptr;
    ID3D11DepthStencilState* depth_state_ = nullptr;
    ID3D11BlendState* blend_state_ = nullptr;

    // Render targets
    ID3D11Texture2D* render_texture_ = nullptr;
    ID3D11RenderTargetView* render_target_view_ = nullptr;
    ID3D11Texture2D* depth_texture_ = nullptr;
    ID3D11DepthStencilView* depth_stencil_view_ = nullptr;
    ID3D11ShaderResourceView* shader_resource_view_ = nullptr;

    // Build plate and grid
    ID3D11Buffer* build_plate_buffer_ = nullptr;
    ID3D11Buffer* grid_buffer_ = nullptr;
    ID3D11Buffer* axes_buffer_ = nullptr;

    // Layer data
    std::vector<LayerRenderBatch> layer_batches_;
    std::vector<PrintHeadVisualization> head_trajectory_;
    size_t total_layers_ = 0;
    size_t visible_start_layer_ = 0;
    size_t visible_end_layer_ = 0;

    // Print head
    PrintHeadVisualization current_head_;
    ID3D11Buffer* head_vertex_buffer_ = nullptr;
    ID3D11Buffer* trajectory_buffer_ = nullptr;

    // Camera and settings
    LayerCamera camera_;
    RenderSettings settings_;

    // Animation state
    float animation_time_ = 0.0f;
    bool animation_enabled_ = true;
    float buildup_height_ = 0.0f;

    // Performance tracking
    float frame_time_ = 0.0f;
    float fps_history_[60] = {0};
    size_t fps_index_ = 0;
    uint32_t frame_count_ = 0;

    // Configuration
    config::PrinterProfile printer_profile_;
    XMFLOAT3 build_volume_ = {220.0f, 220.0f, 250.0f};

    // Debug state
    bool debug_mode_ = false;
    bool show_stats_ = false;

    // Callbacks
    std::function<void(size_t)> layer_selected_callback_;
    std::function<void(const XMFLOAT3&, size_t)> point_hovered_callback_;

    // Matrix calculations
    XMMATRIX CalculateViewMatrix() const;
    XMMATRIX CalculateProjectionMatrix(float aspect_ratio) const;
    XMMATRIX CalculateWorldMatrix() const;

    // Rendering methods
    void RenderBuildPlate(ID3D11DeviceContext* context);
    void RenderGrid(ID3D11DeviceContext* context);
    void RenderAxes(ID3D11DeviceContext* context);
    void RenderLayers(ID3D11DeviceContext* context);
    void RenderTrajectory(ID3D11DeviceContext* context);
    void RenderQualityIndicators(ID3D11DeviceContext* context);

    // Layer data management
    bool CreateLayerVertexBuffer(LayerRenderBatch& batch,
                                const ::turbo_snail::simulation::LayerSimulation& layer);
    void UpdateLayerColors(LayerRenderBatch& batch, const RenderSettings& settings);
    void CalculateLayerQuality(LayerRenderBatch& batch,
                             const ::turbo_snail::simulation::LayerSimulation& layer);

    // Print head methods
    bool CreatePrintHeadGeometry();
    void UpdatePrintHeadTrajectory();
    XMFLOAT4 CalculateTemperatureColor(float temperature) const;
    XMFLOAT4 CalculateSpeedColor(float speed) const;
    XMFLOAT4 CalculateQualityColor(float quality) const;

    // Animation methods
    void UpdateAnimation(float dt);
    void UpdateLayerBuildup(float dt);
    void CalculateExtrusionAnimation(size_t layer_index, float progress);

    // Input handling
    void HandleMouseInput(ImVec2 viewport_size, ImVec2 canvas_pos);
    void HandleKeyboardInput();
    void HandleLayerSelection(ImVec2 mouse_pos);

    // Utility methods
    XMVECTORF32 InterpolateColor(const XMVECTORF32& color1, const XMVECTORF32& color2, float t) const;
    float CalculateLayerVisibility(size_t layer_index) const;
    bool IsLayerInRange(size_t layer_index) const;

    // Performance optimization
    void CullInvisibleLayers();
    void OptimizeVertexBuffers();
    void UpdatePerformanceStats(float frame_time);

    // Cleanup
    void ReleaseD3D11Resources();
    void CleanupLayerBuffers();
    void CleanupPrintHeadResources();
};

} // namespace simulation
} // namespace ui
} // namespace turbo_snail