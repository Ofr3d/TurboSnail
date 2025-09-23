/**
 * @file d3d11_resource_manager.hpp
 * @brief Enhanced D3D11 resource management with automatic cleanup and leak detection
 *
 * This manager provides RAII wrappers and automatic cleanup for all D3D11 resources,
 * preventing memory leaks and ensuring proper resource lifecycle management.
 */

#pragma once

#include <d3d11.h>
#include <memory>
#include <unordered_map>
#include <string>
#include <functional>
#include "memory_leak_detector.hpp"

namespace turbo_snail {
namespace d3d11 {

/**
 * @brief RAII wrapper for D3D11 resources with automatic cleanup
 */
template<typename T>
class D3D11Resource {
public:
    D3D11Resource() : resource_(nullptr), name_("unnamed") {}

    explicit D3D11Resource(T* resource, const std::string& name = "unnamed")
        : resource_(resource), name_(name) {
        if (resource_) {
            TRACK_D3D11_RESOURCE(resource_, typeid(T).name(), name);
        }
    }

    ~D3D11Resource() {
        release();
    }

    // Delete copy operations
    D3D11Resource(const D3D11Resource&) = delete;
    D3D11Resource& operator=(const D3D11Resource&) = delete;

    // Allow move operations
    D3D11Resource(D3D11Resource&& other) noexcept
        : resource_(other.resource_), name_(std::move(other.name_)) {
        other.resource_ = nullptr;
    }

    D3D11Resource& operator=(D3D11Resource&& other) noexcept {
        if (this != &other) {
            release();
            resource_ = other.resource_;
            name_ = std::move(other.name_);
            other.resource_ = nullptr;
        }
        return *this;
    }

    // Pointer interface
    T* get() const { return resource_; }
    T* operator->() const { return resource_; }
    T& operator*() const { return *resource_; }

    // Bool conversion
    explicit operator bool() const { return resource_ != nullptr; }

    // Release and reset
    void release() {
        if (resource_) {
            RELEASE_D3D11_RESOURCE(resource_);
        }
    }

    void reset(T* resource = nullptr, const std::string& name = "unnamed") {
        release();
        resource_ = resource;
        name_ = name;
        if (resource_) {
            TRACK_D3D11_RESOURCE(resource_, typeid(T).name(), name);
        }
    }

    // Swap resources
    void swap(D3D11Resource& other) noexcept {
        std::swap(resource_, other.resource_);
        std::swap(name_, other.name_);
    }

    const std::string& get_name() const { return name_; }

private:
    T* resource_;
    std::string name_;
};

/**
 * @brief Specialized D3D11 shader resource with blob management
 */
class D3D11Shader {
public:
    D3D11Shader() = default;

    D3D11Shader(ID3D11VertexShader* shader, ID3DBlob* blob, const std::string& name)
        : shader_(shader, name + "_shader"), blob_(blob, name + "_blob"), name_(name) {}

    D3D11Shader(ID3D11PixelShader* shader, ID3DBlob* blob, const std::string& name)
        : pixel_shader_(shader, name + "_pixel_shader"), blob_(blob, name + "_blob"), name_(name) {}

    // Vertex shader access
    ID3D11VertexShader* as_vertex_shader() const { return shader_.get(); }

    // Pixel shader access
    ID3D11PixelShader* as_pixel_shader() const { return pixel_shader_.get(); }

    // Blob access
    ID3DBlob* get_blob() const { return blob_.get(); }

    bool is_vertex_shader() const { return shader_.get() != nullptr; }
    bool is_pixel_shader() const { return pixel_shader_.get() != nullptr; }

    void release() {
        shader_.release();
        pixel_shader_.release();
        blob_.release();
    }

private:
    D3D11Resource<ID3D11VertexShader> shader_;
    D3D11Resource<ID3D11PixelShader> pixel_shader_;
    D3D11Resource<ID3DBlob> blob_;
    std::string name_;
};

/**
 * @brief D3D11 Swap Chain wrapper with proper resource management
 */
class D3D11SwapChain {
public:
    D3D11SwapChain() = default;

    D3D11SwapChain(IDXGISwapChain* swap_chain, const std::string& name = "swap_chain")
        : swap_chain_(swap_chain, name) {}

    IDXGISwapChain* get() const { return swap_chain_.get(); }
    IDXGISwapChain* operator->() const { return swap_chain_.get(); }

    HRESULT ResizeBuffers(UINT buffer_count, UINT width, UINT height, DXGI_FORMAT format, UINT flags) {
        if (!swap_chain_) return E_POINTER;
        return swap_chain_->ResizeBuffers(buffer_count, width, height, format, flags);
    }

    HRESULT Present(UINT sync_interval, UINT flags) {
        if (!swap_chain_) return E_POINTER;
        return swap_chain_->Present(sync_interval, flags);
    }

    HRESULT GetBuffer(UINT buffer, const IID& riid, void** ppSurface) {
        if (!swap_chain_) return E_POINTER;
        return swap_chain_->GetBuffer(buffer, riid, ppSurface);
    }

    void release() { swap_chain_.release(); }

private:
    D3D11Resource<IDXGISwapChain> swap_chain_;
};

/**
 * @brief D3D11 Device and Context manager
 */
class D3D11DeviceManager {
public:
    D3D11DeviceManager() = default;

    D3D11DeviceManager(ID3D11Device* device, ID3D11DeviceContext* context,
                       const std::string& name = "d3d11_device")
        : device_(device, name + "_device"), context_(context, name + "_context") {}

    ID3D11Device* get_device() const { return device_.get(); }
    ID3D11DeviceContext* get_context() const { return context_.get(); }

    template<typename T>
    HRESULT CreateBuffer(const D3D11_BUFFER_DESC* desc, const D3D11_SUBRESOURCE_DATA* initial_data,
                        D3D11Resource<T>& buffer, const std::string& name) {
        if (!device_) return E_POINTER;

        T* temp_buffer = nullptr;
        HRESULT hr = device_->CreateBuffer(desc, initial_data, &temp_buffer);

        if (SUCCEEDED(hr)) {
            buffer.reset(temp_buffer, name);
        }

        return hr;
    }

    template<typename T>
    HRESULT CreateTexture2D(const D3D11_TEXTURE2D_DESC* desc, const D3D11_SUBRESOURCE_DATA* initial_data,
                           D3D11Resource<T>& texture, const std::string& name) {
        if (!device_) return E_POINTER;

        T* temp_texture = nullptr;
        HRESULT hr = device_->CreateTexture2D(desc, initial_data, &temp_texture);

        if (SUCCEEDED(hr)) {
            texture.reset(temp_texture, name);
        }

        return hr;
    }

    HRESULT CreateVertexShader(const void* shader_bytecode, SIZE_T bytecode_length,
                               D3D11Shader& shader, const std::string& name) {
        if (!device_) return E_POINTER;

        ID3D11VertexShader* vertex_shader = nullptr;
        ID3DBlob* error_blob = nullptr;

        HRESULT hr = device_->CreateVertexShader(shader_bytecode, bytecode_length, nullptr, &vertex_shader);

        if (SUCCEEDED(hr)) {
            shader.reset(vertex_shader, nullptr, name);
        } else {
            if (error_blob) {
                error_blob->Release();
            }
        }

        return hr;
    }

    HRESULT CreatePixelShader(const void* shader_bytecode, SIZE_T bytecode_length,
                              D3D11Shader& shader, const std::string& name) {
        if (!device_) return E_POINTER;

        ID3D11PixelShader* pixel_shader = nullptr;
        ID3DBlob* error_blob = nullptr;

        HRESULT hr = device_->CreatePixelShader(shader_bytecode, bytecode_length, nullptr, &pixel_shader);

        if (SUCCEEDED(hr)) {
            shader.reset(pixel_shader, nullptr, name);
        } else {
            if (error_blob) {
                error_blob->Release();
            }
        }

        return hr;
    }

    HRESULT CreateInputLayout(const D3D11_INPUT_ELEMENT_DESC* input_element_descs,
                              UINT num_elements, const void* shader_bytecode_with_input_signature,
                              SIZE_T bytecode_length, D3D11Resource<ID3D11InputLayout>& input_layout,
                              const std::string& name) {
        if (!device_) return E_POINTER;

        ID3D11InputLayout* layout = nullptr;
        HRESULT hr = device_->CreateInputLayout(input_element_descs, num_elements,
                                                 shader_bytecode_with_input_signature, bytecode_length, &layout);

        if (SUCCEEDED(hr)) {
            input_layout.reset(layout, name);
        }

        return hr;
    }

    HRESULT CreateRasterizerState(const D3D11_RASTERIZER_DESC* rasterizer_desc,
                                  D3D11Resource<ID3D11RasterizerState>& rasterizer_state,
                                  const std::string& name) {
        if (!device_) return E_POINTER;

        ID3D11RasterizerState* state = nullptr;
        HRESULT hr = device_->CreateRasterizerState(rasterizer_desc, &state);

        if (SUCCEEDED(hr)) {
            rasterizer_state.reset(state, name);
        }

        return hr;
    }

    HRESULT CreateDepthStencilState(const D3D11_DEPTH_STENCIL_DESC* depth_stencil_desc,
                                    D3D11Resource<ID3D11DepthStencilState>& depth_stencil_state,
                                    const std::string& name) {
        if (!device_) return E_POINTER;

        ID3D11DepthStencilState* state = nullptr;
        HRESULT hr = device_->CreateDepthStencilState(depth_stencil_desc, &state);

        if (SUCCEEDED(hr)) {
            depth_stencil_state.reset(state, name);
        }

        return hr;
    }

    HRESULT CreateBlendState(const D3D11_BLEND_DESC* blend_desc,
                             D3D11Resource<ID3D11BlendState>& blend_state,
                             const std::string& name) {
        if (!device_) return E_POINTER;

        ID3D11BlendState* state = nullptr;
        HRESULT hr = device_->CreateBlendState(blend_desc, &state);

        if (SUCCEEDED(hr)) {
            blend_state.reset(state, name);
        }

        return hr;
    }

    HRESULT CreateRenderTargetView(ID3D11Resource* resource, const D3D11_RENDER_TARGET_VIEW_DESC* desc,
                                  D3D11Resource<ID3D11RenderTargetView>& rtv,
                                  const std::string& name) {
        if (!device_) return E_POINTER;

        ID3D11RenderTargetView* view = nullptr;
        HRESULT hr = device_->CreateRenderTargetView(resource, desc, &view);

        if (SUCCEEDED(hr)) {
            rtv.reset(view, name);
        }

        return hr;
    }

    HRESULT CreateDepthStencilView(ID3D11Resource* resource, const D3D11_DEPTH_STENCIL_VIEW_DESC* desc,
                                  D3D11Resource<ID3D11DepthStencilView>& dsv,
                                  const std::string& name) {
        if (!device_) return E_POINTER;

        ID3D11DepthStencilView* view = nullptr;
        HRESULT hr = device_->CreateDepthStencilView(resource, desc, &view);

        if (SUCCEEDED(hr)) {
            dsv.reset(view, name);
        }

        return hr;
    }

    HRESULT CreateShaderResourceView(ID3D11Resource* resource, const D3D11_SHADER_RESOURCE_VIEW_DESC* desc,
                                     D3D11Resource<ID3D11ShaderResourceView>& srv,
                                     const std::string& name) {
        if (!device_) return E_POINTER;

        ID3D11ShaderResourceView* view = nullptr;
        HRESULT hr = device_->CreateShaderResourceView(resource, desc, &view);

        if (SUCCEEDED(hr)) {
            srv.reset(view, name);
        }

        return hr;
    }

    void release() {
        context_.release();
        device_.release();
    }

private:
    D3D11Resource<ID3D11Device> device_;
    D3D11Resource<ID3D11DeviceContext> context_;
};

/**
 * @brief D3D11 Render Target with automatic resource management
 */
class D3D11RenderTarget {
public:
    D3D11RenderTarget() = default;

    D3D11RenderTarget(ID3D11Device* device, ID3D11DeviceContext* context,
                     UINT width, UINT height, DXGI_FORMAT format = DXGI_FORMAT_R8G8B8A8_UNORM,
                     const std::string& name = "render_target")
        : device_manager_(device, context, name), name_(name) {
        create_render_target(width, height, format);
    }

    bool create_render_target(UINT width, UINT height, DXGI_FORMAT format = DXGI_FORMAT_R8G8B8A8_UNORM) {
        // Create render texture
        D3D11_TEXTURE2D_DESC texture_desc = {};
        texture_desc.Width = width;
        texture_desc.Height = height;
        texture_desc.MipLevels = 1;
        texture_desc.ArraySize = 1;
        texture_desc.Format = format;
        texture_desc.SampleDesc.Count = 1;
        texture_desc.Usage = D3D11_USAGE_DEFAULT;
        texture_desc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
        texture_desc.CPUAccessFlags = 0;

        HRESULT hr = device_manager_.CreateTexture2D(&texture_desc, nullptr, render_texture_, name_ + "_texture");
        if (FAILED(hr)) return false;

        // Create render target view
        hr = device_manager_.CreateRenderTargetView(render_texture_.get(), nullptr, render_target_view_, name_ + "_rtv");
        if (FAILED(hr)) return false;

        // Create shader resource view
        hr = device_manager_.CreateShaderResourceView(render_texture_.get(), nullptr, shader_resource_view_, name_ + "_srv");
        if (FAILED(hr)) return false;

        // Create depth stencil
        D3D11_TEXTURE2D_DESC depth_desc = {};
        depth_desc.Width = width;
        depth_desc.Height = height;
        depth_desc.MipLevels = 1;
        depth_desc.ArraySize = 1;
        depth_desc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
        depth_desc.SampleDesc.Count = 1;
        depth_desc.Usage = D3D11_USAGE_DEFAULT;
        depth_desc.BindFlags = D3D11_BIND_DEPTH_STENCIL;

        hr = device_manager_.CreateTexture2D(&depth_desc, nullptr, depth_texture_, name_ + "_depth");
        if (FAILED(hr)) return false;

        hr = device_manager_.CreateDepthStencilView(depth_texture_.get(), nullptr, depth_stencil_view_, name_ + "_dsv");
        if (FAILED(hr)) return false;

        width_ = width;
        height_ = height;
        return true;
    }

    void bind(ID3D11DeviceContext* context) {
        if (!context) return;

        ID3D11RenderTargetView* rtv[] = { render_target_view_.get() };
        context->OMSetRenderTargets(1, rtv, depth_stencil_view_.get());

        // Set viewport
        D3D11_VIEWPORT viewport = {};
        viewport.Width = static_cast<float>(width_);
        viewport.Height = static_cast<float>(height_);
        viewport.MinDepth = 0.0f;
        viewport.MaxDepth = 1.0f;
        viewport.TopLeftX = 0;
        viewport.TopLeftY = 0;
        context->RSSetViewports(1, &viewport);
    }

    void unbind(ID3D11DeviceContext* context) {
        if (!context) return;

        ID3D11RenderTargetView* null_rtv[] = { nullptr };
        context->OMSetRenderTargets(1, null_rtv, nullptr);
    }

    void clear(ID3D11DeviceContext* context, const float clear_color[4]) {
        if (!context) return;

        context->ClearRenderTargetView(render_target_view_.get(), clear_color);
        context->ClearDepthStencilView(depth_stencil_view_.get(), D3D11_CLEAR_DEPTH, 1.0f, 0);
    }

    ID3D11RenderTargetView* get_rtv() const { return render_target_view_.get(); }
    ID3D11ShaderResourceView* get_srv() const { return shader_resource_view_.get(); }
    ID3D11DepthStencilView* get_dsv() const { return depth_stencil_view_.get(); }

    UINT get_width() const { return width_; }
    UINT get_height() const { return height_; }

    bool resize(UINT width, UINT height) {
        release();
        return create_render_target(width, height);
    }

    void release() {
        depth_stencil_view_.release();
        depth_texture_.release();
        shader_resource_view_.release();
        render_target_view_.release();
        render_texture_.release();
        device_manager_.release();
    }

private:
    D3D11DeviceManager device_manager_;
    std::string name_;
    UINT width_ = 0;
    UINT height_ = 0;

    D3D11Resource<ID3D11Texture2D> render_texture_;
    D3D11Resource<ID3D11RenderTargetView> render_target_view_;
    D3D11Resource<ID3D11Texture2D> depth_texture_;
    D3D11Resource<ID3D11DepthStencilView> depth_stencil_view_;
    D3D11Resource<ID3D11ShaderResourceView> shader_resource_view_;
};

// Factory functions for convenience
template<typename T>
inline D3D11Resource<T> make_d3d11_resource(T* resource, const std::string& name = "resource") {
    return D3D11Resource<T>(resource, name);
}

inline D3D11Shader make_vertex_shader(ID3D11VertexShader* shader, ID3DBlob* blob, const std::string& name) {
    return D3D11Shader(shader, blob, name);
}

inline D3D11Shader make_pixel_shader(ID3D11PixelShader* shader, ID3DBlob* blob, const std::string& name) {
    return D3D11Shader(shader, blob, name);
}

inline D3D11DeviceManager make_device_manager(ID3D11Device* device, ID3D11DeviceContext* context,
                                               const std::string& name = "device_manager") {
    return D3D11DeviceManager(device, context, name);
}

inline D3D11SwapChain make_swap_chain(IDXGISwapChain* swap_chain, const std::string& name = "swap_chain") {
    return D3D11SwapChain(swap_chain, name);
}

inline D3D11RenderTarget make_render_target(ID3D11Device* device, ID3D11DeviceContext* context,
                                             UINT width, UINT height, DXGI_FORMAT format = DXGI_FORMAT_R8G8B8A8_UNORM,
                                             const std::string& name = "render_target") {
    return D3D11RenderTarget(device, context, width, height, format, name);
}

} // namespace d3d11
} // namespace turbo_snail