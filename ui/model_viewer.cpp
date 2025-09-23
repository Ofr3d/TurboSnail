/**
 * @file model_viewer.cpp
 * @brief Unified 3D Model Viewer Implementation
 */

#include "model_viewer.hpp"
#include <DirectXMath.h>
#include <iostream>

using namespace DirectX;

namespace turbo_snail {
namespace gui {

ModelViewer::ModelViewer() = default;
ModelViewer::~ModelViewer() {
    cleanup();
}

void ModelViewer::uploadMesh(ID3D11Device* device, const geometry::Mesh& mesh) {
    cleanup();
    createBuffers(device, mesh);
}

void ModelViewer::render(ID3D11Device* device, ID3D11DeviceContext* context,
                        const geometry::Mesh& mesh, const geometry::Mesh::BoundingBox& bounds,
                        size_t triangleCount, const ImVec4& filamentColor,
                        const ImVec2& viewportSize, const ImVec2& canvasPos) {
    if (!m_vertexBuffer || !m_indexBuffer || triangleCount == 0) {
        return;
    }

    // Create shaders if not exists
    if (!m_vertexShader) {
        if (!createShaders(device)) {
            return;
        }
    }

    // Update matrices
    updateMatrices(bounds, viewportSize);

    // Set viewport
    D3D11_VIEWPORT vp = { 0 };
    vp.Width = viewportSize.x;
    vp.Height = viewportSize.y;
    vp.MinDepth = 0.0f;
    vp.MaxDepth = 1.0f;
    context->RSSetViewports(1, &vp);

    // Set input layout
    context->IASetInputLayout(m_inputLayout);

    // Set vertex buffer
    UINT stride = sizeof(geometry::Mesh::Vertex);
    UINT offset = 0;
    context->IASetVertexBuffers(0, 1, &m_vertexBuffer, &stride, &offset);
    context->IASetIndexBuffer(m_indexBuffer, DXGI_FORMAT_R32_UINT, 0);

    // Set primitive topology
    context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    // Set shaders
    context->VSSetShader(m_vertexShader, nullptr, 0);
    context->PSSetShader(m_pixelShader, nullptr, 0);

    // Update constant buffer
    context->UpdateSubresource(m_constantBuffer, 0, nullptr, &m_matrices, 0, 0);
    context->VSSetConstantBuffers(0, 1, &m_constantBuffer);

    // Set rasterizer state
    D3D11_RASTERIZER_DESC rsDesc = { 0 };
    rsDesc.FillMode = m_wireframe ? D3D11_FILL_WIREFRAME : D3D11_FILL_SOLID;
    rsDesc.CullMode = D3D11_CULL_BACK;
    rsDesc.FrontCounterClockwise = true;

    ID3D11RasterizerState* rsState = nullptr;
    device->CreateRasterizerState(&rsDesc, &rsState);
    context->RSSetState(rsState);
    rsState->Release();

    // Draw
    context->DrawIndexed(static_cast<UINT>(triangleCount * 3), 0, 0);
}

void ModelViewer::handleInput(const ImVec2& viewportSize, const ImVec2& canvasPos) {
    ImGuiIO& io = ImGui::GetIO();

    ImVec2 mousePos = io.MousePos;
    bool isMouseOver = mousePos.x >= canvasPos.x && mousePos.x < canvasPos.x + viewportSize.x &&
                      mousePos.y >= canvasPos.y && mousePos.y < canvasPos.y + viewportSize.y;

    if (isMouseOver) {
        // Mouse wheel for zoom
        if (io.MouseWheel != 0.0f) {
            m_camera.distance -= io.MouseWheel * 0.5f;
            m_camera.distance = std::max(1.0f, std::min(m_camera.distance, 50.0f));
        }

        // Mouse drag for rotation
        if (io.MouseDown[0]) {
            if (m_isDragging) {
                ImVec2 delta = ImVec2(mousePos.x - m_lastMousePos.x, mousePos.y - m_lastMousePos.y);
                m_camera.rotationY += delta.x * 0.5f;
                m_camera.rotationX += delta.y * 0.5f;
                m_camera.rotationX = std::max(-89.0f, std::min(89.0f, m_camera.rotationX));
            }
            m_isDragging = true;
            m_lastMousePos = mousePos;
        } else {
            m_isDragging = false;
        }

        // Mouse drag for pan (right button)
        if (io.MouseDown[1]) {
            if (m_isDragging) {
                ImVec2 delta = ImVec2(mousePos.x - m_lastMousePos.x, mousePos.y - m_lastMousePos.y);
                m_camera.offsetX += delta.x * 0.01f;
                m_camera.offsetY -= delta.y * 0.01f;
            }
            m_isDragging = true;
            m_lastMousePos = mousePos;
        } else {
            m_isDragging = false;
        }
    }
}

void ModelViewer::resetView() {
    m_camera.distance = 5.0f;
    m_camera.rotationX = 30.0f;
    m_camera.rotationY = 45.0f;
    m_camera.offsetX = 0.0f;
    m_camera.offsetY = 0.0f;
}

void ModelViewer::zoomToFit(const geometry::Mesh::BoundingBox& bounds) {
    if (!bounds.is_valid) return;

    auto size = bounds.size();
    float maxDim = std::max(std::max(size.x, size.y), size.z);
    m_camera.distance = maxDim * 2.0f;

    // Center the view
    m_camera.offsetX = 0.0f;
    m_camera.offsetY = 0.0f;
}

void ModelViewer::toggleWireframe() {
    m_wireframe = !m_wireframe;
}

bool ModelViewer::createShaders(ID3D11Device* device) {
    // Simple vertex shader
    const char* vertexShaderSource = R"(
        cbuffer MatrixBuffer : register(b0) {
            matrix world;
            matrix view;
            matrix projection;
        };

        struct VS_INPUT {
            float3 position : POSITION;
            float3 normal : NORMAL;
        };

        struct VS_OUTPUT {
            float4 position : SV_POSITION;
            float3 normal : NORMAL;
        };

        VS_OUTPUT main(VS_INPUT input) {
            VS_OUTPUT output;
            output.position = mul(float4(input.position, 1.0f), world);
            output.position = mul(output.position, view);
            output.position = mul(output.position, projection);
            output.normal = input.normal;
            return output;
        }
    )";

    // Simple pixel shader
    const char* pixelShaderSource = R"(
        struct PS_INPUT {
            float4 position : SV_POSITION;
            float3 normal : NORMAL;
        };

        float4 main(PS_INPUT input) : SV_TARGET {
            float3 lightDir = normalize(float3(1, 1, 1));
            float3 normal = normalize(input.normal);
            float diffuse = max(dot(normal, lightDir), 0.1);
            return float4(0.8 * diffuse, 0.2 * diffuse, 0.2 * diffuse, 1.0);
        }
    )";

    // Compile and create vertex shader
    ID3D10Blob* vsBlob = nullptr;
    ID3D10Blob* errorBlob = nullptr;
    HRESULT hr = D3DCompile(vertexShaderSource, strlen(vertexShaderSource), nullptr, nullptr, nullptr, "main", "vs_4_0", 0, 0, &vsBlob, &errorBlob);

    if (FAILED(hr)) {
        if (errorBlob) {
            std::cout << "Vertex shader error: " << (char*)errorBlob->GetBufferPointer() << std::endl;
            errorBlob->Release();
        }
        return false;
    }

    hr = device->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr, &m_vertexShader);
    if (FAILED(hr)) {
        vsBlob->Release();
        return false;
    }

    // Compile and create pixel shader
    ID3D10Blob* psBlob = nullptr;
    hr = D3DCompile(pixelShaderSource, strlen(pixelShaderSource), nullptr, nullptr, nullptr, "main", "ps_4_0", 0, 0, &psBlob, &errorBlob);

    if (FAILED(hr)) {
        if (errorBlob) {
            std::cout << "Pixel shader error: " << (char*)errorBlob->GetBufferPointer() << std::endl;
            errorBlob->Release();
        }
        vsBlob->Release();
        return false;
    }

    hr = device->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr, &m_pixelShader);
    if (FAILED(hr)) {
        vsBlob->Release();
        psBlob->Release();
        return false;
    }

    // Create input layout
    D3D11_INPUT_ELEMENT_DESC layout[] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 }
    };

    hr = device->CreateInputLayout(layout, 2, vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), &m_inputLayout);
    vsBlob->Release();
    psBlob->Release();

    if (FAILED(hr)) {
        return false;
    }

    // Create constant buffer
    D3D11_BUFFER_DESC cbDesc = { 0 };
    cbDesc.ByteWidth = sizeof(MatrixBuffer);
    cbDesc.Usage = D3D11_USAGE_DYNAMIC;
    cbDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    cbDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    hr = device->CreateBuffer(&cbDesc, nullptr, &m_constantBuffer);
    if (FAILED(hr)) {
        return false;
    }

    return true;
}

void ModelViewer::createBuffers(ID3D11Device* device, const geometry::Mesh& mesh) {
    if (mesh.triangles.empty()) return;

    // Create vertex buffer
    std::vector<geometry::Mesh::Vertex> vertices;
    for (const auto& triangle : mesh.triangles) {
        vertices.push_back(triangle.v0);
        vertices.push_back(triangle.v1);
        vertices.push_back(triangle.v2);
    }

    D3D11_BUFFER_DESC vbDesc = { 0 };
    vbDesc.ByteWidth = static_cast<UINT>(vertices.size() * sizeof(geometry::Mesh::Vertex));
    vbDesc.Usage = D3D11_USAGE_DEFAULT;
    vbDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;

    D3D11_SUBRESOURCE_DATA vbData = { 0 };
    vbData.pSysMem = vertices.data();

    device->CreateBuffer(&vbDesc, &vbData, &m_vertexBuffer);

    // Create index buffer
    std::vector<uint32_t> indices(vertices.size());
    for (size_t i = 0; i < indices.size(); ++i) {
        indices[i] = static_cast<uint32_t>(i);
    }

    D3D11_BUFFER_DESC ibDesc = { 0 };
    ibDesc.ByteWidth = static_cast<UINT>(indices.size() * sizeof(uint32_t));
    ibDesc.Usage = D3D11_USAGE_DEFAULT;
    ibDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;

    D3D11_SUBRESOURCE_DATA ibData = { 0 };
    ibData.pSysMem = indices.data();

    device->CreateBuffer(&ibDesc, &ibData, &m_indexBuffer);
}

void ModelViewer::updateMatrices(const geometry::Mesh::BoundingBox& bounds, const ImVec2& viewportSize) {
    // World matrix (identity for now)
    m_matrices.world = XMMatrixIdentity();

    // View matrix (camera)
    XMVECTOR eyePos = XMVectorSet(
        m_camera.distance * sin(XMConvertToRadians(m_camera.rotationY)) * cos(XMConvertToRadians(m_camera.rotationX)),
        m_camera.distance * sin(XMConvertToRadians(m_camera.rotationX)),
        m_camera.distance * cos(XMConvertToRadians(m_camera.rotationY)) * cos(XMConvertToRadians(m_camera.rotationX)),
        1.0f
    );

    XMVECTOR focusPos = XMVectorSet(m_camera.offsetX, m_camera.offsetY, 0.0f, 1.0f);
    XMVECTOR upDir = XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f);

    m_matrices.view = XMMatrixLookAtLH(eyePos, focusPos, upDir);

    // Projection matrix
    float aspectRatio = viewportSize.x / viewportSize.y;
    m_matrices.projection = XMMatrixPerspectiveFovLH(XMConvertToRadians(45.0f), aspectRatio, 0.1f, 1000.0f);
}

void ModelViewer::cleanup() {
    if (m_vertexBuffer) m_vertexBuffer->Release();
    if (m_indexBuffer) m_indexBuffer->Release();
    if (m_vertexShader) m_vertexShader->Release();
    if (m_pixelShader) m_pixelShader->Release();
    if (m_inputLayout) m_inputLayout->Release();
    if (m_constantBuffer) m_constantBuffer->Release();

    m_vertexBuffer = nullptr;
    m_indexBuffer = nullptr;
    m_vertexShader = nullptr;
    m_pixelShader = nullptr;
    m_inputLayout = nullptr;
    m_constantBuffer = nullptr;
}

} // namespace gui
} // namespace turbo_snail