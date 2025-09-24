/**
 * @file advanced_viewport.hpp
 * @brief Advanced 3D Viewport with Professional Features
 *
 * Enhanced viewport matching OrcaSlicer/PrusaSlicer standards:
 * - Realistic build plate
 * - Grid system
 * - Measurement tools
 * - Model manipulation
 * - Multiple view modes
 */

#pragma once

#include <d3d11.h>
#include <imgui.h>
#include <DirectXMath.h>
#include "engine/geometry/geometry_types.hpp"

namespace turbo_snail {
namespace gui {

struct ViewportSettings {
    // Build plate settings
    float buildPlateSizeX = 220.0f;
    float buildPlateSizeY = 220.0f;
    float buildPlateSizeZ = 250.0f;
    bool showBuildPlate = true;
    bool showGrid = true;
    bool showAxes = true;

    // Visualization settings
    bool showWireframe = false;
    bool showBoundingBox = false;
    bool showPrintArea = true;
    int viewMode = 0; // 0: Solid, 1: Wireframe, 2: X-Ray

    // Grid settings
    float gridSize = 10.0f;
    int gridDivisions = 22;
    ImVec4 gridColor = ImVec4(0.3f, 0.3f, 0.3f, 0.5f);
    ImVec4 buildPlateColor = ImVec4(0.2f, 0.2f, 0.2f, 1.0f);

    // Camera settings
    float cameraDistance = 300.0f;
    float fov = 45.0f;
    bool orthographic = false;
};

struct ModelTransform {
    DirectX::XMFLOAT3 position = {0.0f, 0.0f, 0.0f};
    DirectX::XMFLOAT3 rotation = {0.0f, 0.0f, 0.0f};
    DirectX::XMFLOAT3 scale = {1.0f, 1.0f, 1.0f};
};

class AdvancedViewport {
public:
    AdvancedViewport();
    ~AdvancedViewport();

    // Core initialization
    bool initialize(ID3D11Device* device);
    void cleanup();

    // Main render function
    void render(ID3D11Device* device, ID3D11DeviceContext* context,
               const geometry::Mesh& mesh, const ImVec2& viewportSize);

    // Input handling
    void handleInput(const ImVec2& viewportSize, const ImVec2& mousePos);
    void handleMouseWheel(float delta);
    void handleKeyboard(int key, int action);

    // Model manipulation
    void resetView();
    void fitToScreen(const geometry::Mesh::BoundingBox& bounds);
    void centerModel();
    void placeOnBuildPlate();

    // View controls
    void setViewMode(int mode);
    void toggleWireframe();
    void toggleGrid();
    void toggleBuildPlate();
    void setCameraProjection(bool orthographic);

    // Model transform
    const ModelTransform& getModelTransform() const;
    void setModelTransform(const ModelTransform& transform);
    void moveModel(float x, float y, float z);
    void rotateModel(float rx, float ry, float rz);
    void scaleModel(float sx, float sy, float sz);

    // Settings
    ViewportSettings& getSettings();
    void updateSettings(const ViewportSettings& settings);

private:
    // D3D11 resources
    ID3D11Device* m_device = nullptr;
    ID3D11Buffer* m_vertexBuffer = nullptr;
    ID3D11Buffer* m_indexBuffer = nullptr;
    ID3D11VertexShader* m_vertexShader = nullptr;
    ID3D11PixelShader* m_pixelShader = nullptr;
    ID3D11InputLayout* m_inputLayout = nullptr;
    ID3D11Buffer* m_constantBuffer = nullptr;
    ID3D11RasterizerState* m_rasterizerState = nullptr;
    ID3D11DepthStencilState* m_depthState = nullptr;

    // Camera system
    struct Camera {
        DirectX::XMFLOAT3 position = {0.0f, 0.0f, 300.0f};
        DirectX::XMFLOAT3 target = {0.0f, 0.0f, 0.0f};
        DirectX::XMFLOAT3 up = {0.0f, 1.0f, 0.0f};
        float fov = 45.0f;
        float nearPlane = 1.0f;
        float farPlane = 1000.0f;
        float distance = 300.0f;
        float yaw = 45.0f;
        float pitch = 30.0f;
    } m_camera;

    // Model and mesh data
    ModelTransform m_modelTransform;
    geometry::Mesh m_currentMesh;
    bool m_meshUploaded = false;

    // Interaction state
    bool m_isDragging = false;
    bool m_isRightDragging = false;
    ImVec2 m_lastMousePos;
    int m_interactionMode = 0; // 0: Rotate, 1: Pan, 2: Zoom

    // Settings
    ViewportSettings m_settings;

    // Internal methods
    bool createShadersAndBuffers();
    void createMeshBuffers(const geometry::Mesh& mesh);
    void updateCamera(const ImVec2& viewportSize);
    void updateConstantBuffer();
    void renderBuildPlate(ID3D11DeviceContext* context);
    void renderGrid(ID3D11DeviceContext* context);
    void renderAxes(ID3D11DeviceContext* context);
    void renderBoundingBox(ID3D11DeviceContext* context, const geometry::Mesh::BoundingBox& bounds);
    void renderModel(ID3D11DeviceContext* context);

    // Math helpers
    DirectX::XMMATRIX calculateViewMatrix();
    DirectX::XMMATRIX calculateProjectionMatrix(const ImVec2& viewportSize);
    DirectX::XMMATRIX calculateModelMatrix();
};

} // namespace gui
} // namespace turbo_snail