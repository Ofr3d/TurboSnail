/**
 * @file model_viewer.hpp
 * @brief Unified 3D Model Viewer
 *
 * Consolidates 6+ viewer variants:
 * - d3d11_model_viewer.hpp/cpp
 * - model_viewer_3d.hpp/cpp
 * - opengl_model_viewer.hpp/cpp
 * - minimal_renderer3d.hpp/cpp
 */

#pragma once

#include <d3d11.h>
#include <imgui.h>
#include <DirectXMath.h>
#include "engine/geometry/geometry_types.hpp"

namespace turbo_snail {
namespace gui {

class ModelViewer {
public:
    ModelViewer();
    ~ModelViewer();

    // Core functions
    void uploadMesh(ID3D11Device* device, const geometry::Mesh& mesh);
    void render(ID3D11Device* device, ID3D11DeviceContext* context,
                const geometry::Mesh& mesh, const geometry::Mesh::BoundingBox& bounds,
                size_t triangleCount, const ImVec4& filamentColor,
                const ImVec2& viewportSize, const ImVec2& canvasPos);
    void handleInput(const ImVec2& viewportSize, const ImVec2& canvasPos);

    // View controls
    void resetView();
    void zoomToFit(const geometry::Mesh::BoundingBox& bounds);
    void toggleWireframe();

private:
    // D3D11 resources
    ID3D11Buffer* m_vertexBuffer = nullptr;
    ID3D11Buffer* m_indexBuffer = nullptr;
    ID3D11VertexShader* m_vertexShader = nullptr;
    ID3D11PixelShader* m_pixelShader = nullptr;
    ID3D11InputLayout* m_inputLayout = nullptr;
    ID3D11Buffer* m_constantBuffer = nullptr;

    // Camera state
    struct Camera {
        float distance = 5.0f;
        float rotationX = 30.0f;
        float rotationY = 45.0f;
        float offsetX = 0.0f;
        float offsetY = 0.0f;
    } m_camera;

    // Interaction state
    bool m_isDragging = false;
    ImVec2 m_lastMousePos;
    bool m_wireframe = false;

    // Shader matrices
    struct MatrixBuffer {
        DirectX::XMMATRIX world;
        DirectX::XMMATRIX view;
        DirectX::XMMATRIX projection;
    } m_matrices;

    // Internal methods
    bool createShaders(ID3D11Device* device);
    void createBuffers(ID3D11Device* device, const geometry::Mesh& mesh);
    void updateMatrices(const geometry::Mesh::BoundingBox& bounds, const ImVec2& viewportSize);
    void cleanup();
};

} // namespace gui
} // namespace turbo_snail