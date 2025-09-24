/**
 * @file build_plate_visualizer.hpp
 * @brief 3D build plate visualization for TurboSnail
 *
 * Provides realistic build plate visualization with model placement,
 * boundaries, and print area visualization.
 */

#ifndef TURBOSNAIL_BUILD_PLATE_VISUALIZER_HPP
#define TURBOSNAIL_BUILD_PLATE_VISUALIZER_HPP

#include <imgui.h>
#include <imgui_impl_dx11.h>
#include <d3d11.h>
#include <DirectXMath.h>
#include <memory>
#include <string>
#include <vector>
#include "../d3d11_model_viewer.hpp"

namespace turbo_snail {
namespace gui {
namespace build_plate {

/**
 * @enum BuildPlateSize
 * @brief Standard build plate sizes
 */
enum class BuildPlateSize {
    CUSTOM,         ///< Custom dimensions
    Ender3,         ///< Ender 3: 220x220x250mm
    PrusaMK4,       ///< Prusa MK4: 250x210x220mm
    BambuA1,        ///< Bambu Lab A1: 220x220x250mm
    BambuX1C,       ///< Bambu Lab X1C: 256x256x256mm
    Voron2_4,       ///< Voron 2.4: 250x250x250mm
    UltimakerS5,    ///< Ultimaker S5: 330x240x300mm
    CR30,           ///< Creality CR-30: 255x255x340mm (belt)
};

/**
 * @struct BuildVolume
 * @brief Build volume dimensions
 */
struct BuildVolume {
    float width = 220.0f;      ///< Width in mm
    float depth = 220.0f;      ///< Depth in mm
    float height = 250.0f;     ///< Height in mm
    BuildPlateSize type = BuildPlateSize::Ender3;
    std::string name = "Ender 3";

    bool operator==(const BuildVolume& other) const {
        return width == other.width && depth == other.depth &&
               height == other.height && type == other.type;
    }
};

/**
 * @struct ModelPosition
 * @brief Model position and orientation on build plate
 */
struct ModelPosition {
    DirectX::XMFLOAT3 position = {0.0f, 0.0f, 0.0f};     ///< Position in mm
    DirectX::XMFLOAT3 rotation = {0.0f, 0.0f, 0.0f};     ///< Rotation in degrees
    DirectX::XMFLOAT3 scale = {1.0f, 1.0f, 1.0f};       ///< Scale factor
    bool is_on_plate = true;                             ///< Whether model is on build plate
    bool is_within_bounds = true;                        ///< Whether model is within build volume
    std::string warnings;                                 ///< Placement warnings
};

/**
 * @struct GridSettings
 * @brief Grid visualization settings
 */
struct GridSettings {
    bool show_grid = true;               ///< Show grid lines
    bool show_axes = true;               ///< Show coordinate axes
    float grid_spacing = 10.0f;          ///< Grid spacing in mm
    int grid_divisions = 22;             ///< Number of grid divisions
    ImVec4 grid_color = ImVec4(0.3f, 0.3f, 0.3f, 0.5f);  ///< Grid line color
    ImVec4 axes_color = ImVec4(0.8f, 0.2f, 0.2f, 1.0f);  ///< Axes color
    ImVec4 origin_color = ImVec4(1.0f, 1.0f, 1.0f, 1.0f); ///< Origin marker color
};

/**
 * @struct PlateAppearance
 * @brief Build plate visual appearance
 */
struct PlateAppearance {
    ImVec4 plate_color = ImVec4(0.2f, 0.2f, 0.2f, 1.0f);     ///< Plate surface color
    ImVec4 plate_border = ImVec4(0.4f, 0.4f, 0.4f, 1.0f);    ///< Plate border color
    ImVec4 safe_zone_color = ImVec4(0.2f, 0.6f, 0.2f, 0.2f); ///< Safe zone color
    ImVec4 warning_zone_color = ImVec4(0.8f, 0.6f, 0.2f, 0.3f); ///< Warning zone color
    ImVec4 danger_zone_color = ImVec4(0.8f, 0.2f, 0.2f, 0.3f); ///< Danger zone color
    float plate_thickness = 2.0f;                              ///< Visual thickness of plate
    float border_width = 2.0f;                                ///< Border line width
    bool show_safe_zones = true;                               ///< Show safe zone indicators
    bool show_height_markers = true;                           ///< Show height measurement markers
};

/**
 * @class BuildPlateVisualizer
 * @brief Main class for 3D build plate visualization
 */
class BuildPlateVisualizer {
public:
    BuildPlateVisualizer();
    ~BuildPlateVisualizer();

    // Initialization
    bool InitializeD3D11(ID3D11Device* device, ID3D11DeviceContext* context);
    bool Initialize();

    // Rendering
    void Render(ID3D11Device* device, ID3D11DeviceContext* context,
                const ImVec2& viewport_size, const ImVec2& viewport_pos);
    void RenderBuildPlate();
    void RenderGrid();
    void RenderAxes();
    void RenderModel(const geometry::Mesh& mesh, const ModelPosition& position);
    void RenderSafeZones();
    void RenderHeightMarkers();

    // Model management
    void SetModel(const geometry::Mesh& mesh);
    void CenterModel();
    void AutoOrientModel();
    bool ValidateModelPlacement(const geometry::Mesh& mesh, const ModelPosition& position);

    // Build volume management
    void SetBuildVolume(const BuildVolume& volume);
    void SetBuildPlateSize(BuildPlateSize size);
    const BuildVolume& GetBuildVolume() const { return build_volume_; }

    // Model positioning
    void SetModelPosition(const ModelPosition& position);
    const ModelPosition& GetModelPosition() const { return model_position_; }
    void ResetModelPosition();

    // Settings
    void SetGridSettings(const GridSettings& settings) { grid_settings_ = settings; }
    void SetPlateAppearance(const PlateAppearance& appearance) { plate_appearance_ = appearance; }
    const GridSettings& GetGridSettings() const { return grid_settings_; }
    const PlateAppearance& GetPlateAppearance() const { return plate_appearance_; }

    // View controls
    void SetViewDistance(float distance) { view_distance_ = distance; }
    void SetViewAngles(float azimuth, float elevation) { view_azimuth_ = azimuth; view_elevation_ = elevation; }
    void ResetView();

    // UI interaction
    void HandleMouseInput(const ImVec2& mouse_pos, bool is_dragging, float wheel_delta);
    bool IsPointOverBuildPlate(const ImVec2& screen_pos, const ImVec2& viewport_pos, const ImVec2& viewport_size) const;

    // State queries
    bool HasModel() const { return has_model_; }
    bool IsModelValid() const { return model_position_.is_on_plate && model_position_.is_within_bounds; }
    std::vector<std::string> GetModelWarnings() const;

private:
    // D3D11 resources
    ID3D11Device* device_ = nullptr;
    ID3D11DeviceContext* context_ = nullptr;

    // Model viewer for rendering
    std::unique_ptr<d3d11_viewer::D3D11ModelViewer> model_viewer_;

    // Build plate geometry
    ID3D11Buffer* plate_vertex_buffer_ = nullptr;
    ID3D11Buffer* plate_index_buffer_ = nullptr;
    ID3D11Buffer* grid_vertex_buffer_ = nullptr;
    ID3D11Buffer* axes_vertex_buffer_ = nullptr;

    // Shaders
    ID3D11VertexShader* plate_vertex_shader_ = nullptr;
    ID3D11PixelShader* plate_pixel_shader_ = nullptr;
    ID3D11InputLayout* plate_input_layout_ = nullptr;
    ID3D11Buffer* constant_buffer_ = nullptr;

    // State
    BuildVolume build_volume_;
    ModelPosition model_position_;
    GridSettings grid_settings_;
    PlateAppearance plate_appearance_;

    // View parameters
    float view_distance_ = 300.0f;
    float view_azimuth_ = 45.0f;
    float view_elevation_ = 30.0f;
    float view_target_[3] = {0.0f, 0.0f, 0.0f};

    // Model state
    geometry::Mesh current_mesh_;
    bool has_model_ = false;
    DirectX::XMMATRIX model_matrix_;
    DirectX::XMMATRIX view_matrix_;
    DirectX::XMMATRIX projection_matrix_;

    // Mouse interaction
    ImVec2 last_mouse_pos_;
    bool is_dragging_ = false;

    // Helper methods
    bool CreatePlateGeometry();
    bool CreateGridGeometry();
    bool CreateAxesGeometry();
    bool CreateShaders();
    bool CreateConstantBuffer();

    void UpdateMatrices(const ImVec2& viewport_size);
    DirectX::XMMATRIX CalculateModelMatrix(const ModelPosition& position) const;
    DirectX::XMMATRIX CalculateViewMatrix() const;
    DirectX::XMMATRIX CalculateProjectionMatrix(const ImVec2& viewport_size) const;

    void RenderSimpleGeometry(ID3D11Buffer* vertex_buffer, int vertex_count,
                             ID3D11Buffer* index_buffer, int index_count,
                             const ImVec4& color, D3D11_PRIMITIVE_TOPOLOGY topology);

    std::vector<std::string> ValidateModelGeometry(const geometry::Mesh& mesh);
    bool CheckModelBounds(const geometry::Mesh& mesh, const ModelPosition& position);
    std::string CheckPrintability(const geometry::Mesh& mesh, const ModelPosition& position);
};

/**
 * @struct BuildPlatePresets
 * @brief Predefined build plate configurations
 */
struct BuildPlatePresets {
    static std::vector<BuildVolume> GetStandardBuildVolumes();
    static BuildVolume GetBuildVolume(BuildPlateSize size);
    static std::string GetBuildVolumeName(BuildPlateSize size);
};

/**
 * @class PlatePositionEditor
 * @brief UI for editing model position on build plate
 */
class PlatePositionEditor {
public:
    PlatePositionEditor();

    void Render(BuildPlateVisualizer& visualizer);
    void SetModel(const geometry::Mesh& mesh) { has_mesh_ = true; }

    void SetPositionChangedCallback(std::function<void(const ModelPosition&)> callback) {
        on_position_changed_ = callback;
    }

private:
    bool has_mesh_ = false;
    ModelPosition editing_position_;
    bool show_advanced_ = false;
    std::function<void(const ModelPosition&)> on_position_changed_;

    void RenderBasicControls();
    void RenderAdvancedControls();
    void RenderPlacementWarnings(const std::vector<std::string>& warnings);
};

/**
 * @class BuildPlateSettingsPanel
 * @brief UI panel for build plate settings
 */
class BuildPlateSettingsPanel {
public:
    BuildPlateSettingsPanel();

    void Render(BuildPlateVisualizer& visualizer);

    void SetSettingsChangedCallback(std::function<void()> callback) {
        on_settings_changed_ = callback;
    }

private:
    GridSettings grid_settings_;
    PlateAppearance plate_appearance_;
    int selected_preset_ = 0;
    std::function<void()> on_settings_changed_;

    void RenderPlateSelection(BuildPlateVisualizer& visualizer);
    void RenderGridControls();
    void RenderAppearanceControls();
    void RenderViewControls(BuildPlateVisualizer& visualizer);
};

} // namespace build_plate
} // namespace gui
} // namespace turbo_snail

#endif // TURBOSNAIL_BUILD_PLATE_VISUALIZER_HPP