/**
 * @file imgui_context_manager.hpp
 * @brief RAII wrapper for ImGui context and resource management
 *
 * This provides automatic cleanup for ImGui contexts and prevents resource leaks.
 */

#pragma once

#include <memory>
#include <functional>
#include "memory_leak_detector.hpp"

namespace turbo_snail {
namespace gui {

/**
 * @brief RAII wrapper for ImGui context management
 */
class ImGuiContextManager {
public:
    ImGuiContextManager() = default;

    explicit ImGuiContextManager(HWND hwnd, const std::string& name = "imgui_context")
        : name_(name) {
        initialize(hwnd);
    }

    ~ImGuiContextManager() {
        shutdown();
    }

    // Delete copy operations
    ImGuiContextManager(const ImGuiContextManager&) = delete;
    ImGuiContextManager& operator=(const ImGuiContextManager&) = delete;

    // Allow move operations
    ImGuiContextManager(ImGuiContextManager&& other) noexcept
        : hwnd_(other.hwnd_), name_(std::move(other.name_)), initialized_(other.initialized_) {
        other.initialized_ = false;
        other.hwnd_ = nullptr;
    }

    ImGuiContextManager& operator=(ImGuiContextManager&& other) noexcept {
        if (this != &other) {
            shutdown();
            hwnd_ = other.hwnd_;
            name_ = std::move(other.name_);
            initialized_ = other.initialized_;
            other.initialized_ = false;
            other.hwnd_ = nullptr;
        }
        return *this;
    }

    bool initialize(HWND hwnd) {
        if (initialized_) {
            return true;
        }

        hwnd_ = hwnd;

        try {
            // Track ImGui context creation
            IMGUI_CHECKVERSION();
            ImGui::CreateContext();

            // Track this resource in our leak detector
            memory::MemoryLeakDetector::instance().track_resource(
                static_cast<void*>(ImGui::GetCurrentContext()),
                memory::ResourceType::IMGUI_CONTEXT,
                name_ + "_context",
                "ImGui main context",
                [](void*) { /* ImGui context will be destroyed in shutdown */ }
            );

            ImGuiIO& io = ImGui::GetIO();
            (void)io;
            io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

            ImGui::StyleColorsDark();
            ImGui_ImplWin32_Init(hwnd);

            initialized_ = true;
            return true;
        } catch (...) {
            shutdown();
            return false;
        }
    }

    bool initialize_d3d11(ID3D11Device* device, ID3D11DeviceContext* context) {
        if (!initialized_ || !device || !context) {
            return false;
        }

        try {
            ImGui_ImplDX11_Init(device, context);

            // Track D3D11 device and context
            memory::MemoryLeakDetector::instance().track_resource(
                static_cast<void*>(device),
                memory::ResourceType::D3D11_RESOURCE,
                name_ + "_d3d11_device",
                "D3D11 device for ImGui",
                [](void*) { /* Device managed externally */ }
            );

            memory::MemoryLeakDetector::instance().track_resource(
                static_cast<void*>(context),
                memory::ResourceType::D3D11_RESOURCE,
                name_ + "_d3d11_context",
                "D3D11 device context for ImGui",
                [](void*) { /* Context managed externally */ }
            );

            return true;
        } catch (...) {
            return false;
        }
    }

    void shutdown() {
        if (!initialized_) {
            return;
        }

        try {
            ImGui_ImplDX11_Shutdown();
            ImGui_ImplWin32_Shutdown();
            ImGui::DestroyContext();

            // Release resource tracking
            memory::MemoryLeakDetector::instance().release_resource(
                static_cast<void*>(ImGui::GetCurrentContext()),
                "imgui_context_shutdown"
            );
        } catch (...) {
            // Ignore exceptions in shutdown
        }

        initialized_ = false;
        hwnd_ = nullptr;
    }

    bool is_initialized() const { return initialized_; }
    HWND get_hwnd() const { return hwnd_; }

    // New frame management
    void new_frame() {
        if (initialized_) {
            ImGui_ImplDX11_NewFrame();
            ImGui_ImplWin32_NewFrame();
            ImGui::NewFrame();
        }
    }

    // Frame rendering
    void render() {
        if (initialized_) {
            ImGui::Render();
        }
    }

private:
    HWND hwnd_ = nullptr;
    std::string name_;
    bool initialized_ = false;
};

/**
 * @brief RAII wrapper for D3D11 render target management
 */
class D3D11RenderTarget {
public:
    D3D11RenderTarget() = default;

    D3D11RenderTarget(IDXGISwapChain* swap_chain, ID3D11Device* device,
                     const std::string& name = "render_target")
        : name_(name) {
        create(swap_chain, device);
    }

    ~D3D11RenderTarget() {
        release();
    }

    // Delete copy operations
    D3D11RenderTarget(const D3D11RenderTarget&) = delete;
    D3D11RenderTarget& operator=(const D3D11RenderTarget&) = delete;

    // Allow move operations
    D3D11RenderTarget(D3D11RenderTarget&& other) noexcept
        : render_target_view_(other.render_target_view_), name_(std::move(other.name_)) {
        other.render_target_view_ = nullptr;
    }

    D3D11RenderTarget& operator=(D3D11RenderTarget&& other) noexcept {
        if (this != &other) {
            release();
            render_target_view_ = other.render_target_view_;
            name_ = std::move(other.name_);
            other.render_target_view_ = nullptr;
        }
        return *this;
    }

    bool create(IDXGISwapChain* swap_chain, ID3D11Device* device) {
        if (!swap_chain || !device) {
            return false;
        }

        release();

        ID3D11Texture2D* pBackBuffer = nullptr;
        if (SUCCEEDED(swap_chain->GetBuffer(0, IID_PPV_ARGS(&pBackBuffer)))) {
            HRESULT hr = device->CreateRenderTargetView(pBackBuffer, nullptr, &render_target_view_);
            pBackBuffer->Release();

            if (SUCCEEDED(hr)) {
                // Track this resource
                memory::MemoryLeakDetector::instance().track_d3d11_resource(
                    static_cast<void*>(render_target_view_),
                    "ID3D11RenderTargetView",
                    name_ + "_rtv",
                    [this](void*) { if (render_target_view_) render_target_view_->Release(); }
                );
                return true;
            }
        }
        return false;
    }

    void release() {
        if (render_target_view_) {
            memory::MemoryLeakDetector::instance().release_d3d11_resource(
                static_cast<void*>(render_target_view_)
            );
            render_target_view_->Release();
            render_target_view_ = nullptr;
        }
    }

    ID3D11RenderTargetView* get() const { return render_target_view_; }
    ID3D11RenderTargetView* operator->() const { return render_target_view_; }
    explicit operator bool() const { return render_target_view_ != nullptr; }

private:
    ID3D11RenderTargetView* render_target_view_ = nullptr;
    std::string name_;
};

/**
 * @brief Complete GUI resource manager combining ImGui and D3D11 resources
 */
class GUIResourceManager {
public:
    GUIResourceManager() = default;

    explicit GUIResourceManager(const std::string& name = "gui_resources") : name_(name) {}

    bool initialize(HWND hwnd, ID3D11Device* device, ID3D11DeviceContext* context,
                   IDXGISwapChain* swap_chain) {
        try {
            // Initialize ImGui context
            if (!imgui_context_.initialize(hwnd)) {
                return false;
            }

            // Initialize D3D11 backend
            if (!imgui_context_.initialize_d3d11(device, context)) {
                return false;
            }

            // Create render target
            if (!render_target_.create(swap_chain, device)) {
                return false;
            }

            // Track the overall GUI resource manager
            memory::MemoryLeakDetector::instance().track_resource(
                static_cast<void*>(this),
                memory::ResourceType::OTHER,
                name_,
                "Complete GUI resource manager",
                [](void*) { /* Manager will be destroyed automatically */ }
            );

            initialized_ = true;
            return true;
        } catch (...) {
            shutdown();
            return false;
        }
    }

    void shutdown() {
        render_target_.release();
        imgui_context_.shutdown();
        initialized_ = false;
    }

    void new_frame() {
        if (initialized_) {
            imgui_context_.new_frame();
        }
    }

    void render() {
        if (initialized_) {
            imgui_context_.render();
        }
    }

    ID3D11RenderTargetView* get_render_target() const {
        return render_target_.get();
    }

    bool is_initialized() const { return initialized_; }

private:
    ImGuiContextManager imgui_context_;
    D3D11RenderTarget render_target_;
    std::string name_;
    bool initialized_ = false;
};

// Factory functions for convenience
inline ImGuiContextManager make_imgui_context(HWND hwnd, const std::string& name = "imgui_context") {
    return ImGuiContextManager(hwnd, name);
}

inline D3D11RenderTarget make_d3d11_render_target(IDXGISwapChain* swap_chain, ID3D11Device* device,
                                               const std::string& name = "render_target") {
    return D3D11RenderTarget(swap_chain, device, name);
}

inline GUIResourceManager make_gui_resource_manager(HWND hwnd, ID3D11Device* device,
                                                  ID3D11DeviceContext* context,
                                                  IDXGISwapChain* swap_chain,
                                                  const std::string& name = "gui_resources") {
    auto manager = GUIResourceManager(name);
    manager.initialize(hwnd, device, context, swap_chain);
    return manager;
}

} // namespace gui
} // namespace turbo_snail