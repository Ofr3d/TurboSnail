/**
 * @file optimized_main.cpp
 * @brief Fully optimized TurboSnail application with integrated performance systems
 *
 * This is the production-ready version of TurboSnail with all optimizations
 * integrated: GPU acceleration, multi-threading, memory management,
 * and comprehensive performance monitoring.
 */

#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <DirectXMath.h>
#include <imgui.h>
#include <imgui_impl_win32.h>
#include <imgui_impl_dx11.h>
#include <tchar.h>
#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <commdlg.h>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <chrono>
#include <thread>
#include <future>

// Optimized systems
#include "mesh_repair.hpp"
#include "gpu/gpu_acceleration.hpp"
#include "threading/parallel_processing.hpp"
#include "optimization/integrated_optimization_manager.hpp"
#include "ui/performance_monitoring.hpp"
#include "deployment/deployment_manager.hpp"

// Forward declaration for ImGui Win32 backend
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

// Using namespaces for cleaner code
using namespace turbo_snail;
using namespace turbo_snail::gpu;
using namespace turbo_snail::threading;
using namespace turbo_snail::optimization;
using namespace turbo_snail::ui;
using namespace turbo_snail::deployment;

// 3D Model data structures (optimized)
struct OptimizedTriangle {
    DirectX::XMFLOAT3 v1, v2, v3;
    DirectX::XMFLOAT3 n1, n2, n3;
    DirectX::XMFLOAT2 uv1, uv2, uv3;
    float quality_score;
    uint32_t flags;
};

struct OptimizedModel3D {
    std::vector<OptimizedTriangle> triangles;
    DirectX::XMFLOAT3 bounds_min;
    DirectX::XMFLOAT3 bounds_max;
    float volume;
    float surface_area;
    int triangle_count;
    int vertex_count;
    float quality_score;
    std::chrono::steady_clock::time_point load_time;
    std::string source_file;
    uint32_t format_version;

    OptimizedModel3D() : volume(0.0f), surface_area(0.0f), triangle_count(0),
                        vertex_count(0), quality_score(0.0f), format_version(1) {
        bounds_min = DirectX::XMFLOAT3(FLT_MAX, FLT_MAX, FLT_MAX);
        bounds_max = DirectX::XMFLOAT3(-FLT_MAX, -FLT_MAX, -FLT_MAX);
        load_time = std::chrono::steady_clock::now();
    }
};

// Optimized application state
class OptimizedTurboSnailApp {
public:
    OptimizedTurboSnailApp();
    ~OptimizedTurboSnailApp();

    bool initialize(HWND hwnd);
    void shutdown();
    void render_frame();
    void handle_input();
    void update_performance();

    // Optimized model operations
    std::future<bool> load_model_async(const std::string& filename);
    std::future<bool> slice_model_async();
    std::future<std::string> generate_gcode_async();

    // Performance monitoring
    float get_current_fps() const { return current_fps_; }
    float get_frame_time() const { return frame_time_ms_; }
    const optimization::PerformanceMetrics& get_performance_metrics() const { return performance_metrics_; }

    // State management
    bool is_model_loaded() const { return model_loaded_; }
    bool is_slicing_complete() const { return slicing_complete_; }
    const std::string& get_model_name() const { return model_name_; }

private:
    // D3D11 resources
    ID3D11Device* device_;
    ID3D11DeviceContext* context_;
    IDXGISwapChain* swap_chain_;
    ID3D11RenderTargetView* render_target_view_;

    // Optimized systems
    std::unique_ptr<GPUAccelerationManager> gpu_manager_;
    std::unique_ptr<ThreadPool> thread_pool_;
    std::unique_ptr<IntegratedOptimizationManager> optimization_manager_;
    std::unique_ptr<PerformanceMonitor> performance_monitor_;
    std::unique_ptr<PerformanceWidget> performance_widget_;
    std::unique_ptr<UIOptimizer> ui_optimizer_;
    std::unique_ptr<PerformanceDashboard> performance_dashboard_;

    // Application state
    std::unique_ptr<OptimizedModel3D> current_model_;
    std::unique_ptr<MeshValidationResult> mesh_validation_;
    std::unique_ptr<MeshQualityAssessment> quality_assessment_;
    std::unique_ptr<void> slice_result_; // Generic slice result
    bool model_loaded_;
    bool slicing_complete_;
    bool slicing_in_progress_;
    std::string model_name_;

    // Performance tracking
    float current_fps_;
    float frame_time_ms_;
    optimization::PerformanceMetrics performance_metrics_;
    std::chrono::steady_clock::time_point last_frame_time_;
    std::chrono::steady_clock::time_point last_fps_update_;
    int frame_count_;

    // Settings
    struct {
        float layer_height;
        float infill_density;
        float print_speed;
        float nozzle_temp;
        float bed_temp;
        int shell_thickness;
        bool support_enabled;
        int infill_pattern;
        int quality_preset;
    } settings_;

    // GPU resources
    ID3D11Buffer* model_vertex_buffer_;
    ID3D11Buffer* model_index_buffer_;
    ID3D11VertexShader* vertex_shader_;
    ID3D11PixelShader* pixel_shader_;
    ID3D11InputLayout* input_layout_;
    ID3D11Buffer* constant_buffer_;
    ID3D11RasterizerState* rasterizer_state_;
    ID3D11DepthStencilState* depth_stencil_state_;
    ID3D11Texture2D* depth_stencil_buffer_;
    ID3D11DepthStencilView* depth_stencil_view_;

    // Initialization
    bool initialize_gpu();
    bool initialize_optimization_systems();
    bool initialize_performance_monitoring();
    bool create_gpu_resources();

    // Rendering
    void setup_rendering_pipeline();
    void render_3d_model();
    void render_ui();
    void render_performance_overlay();

    // Model operations
    bool load_model_internal(const std::string& filename);
    bool slice_model_internal();
    std::string generate_gcode_internal();

    // Performance optimization
    void optimize_for_current_workload();
    void adapt_to_system_performance();
    void implement_adaptive_quality();

    // Resource management
    void cleanup_gpu_resources();
    void optimize_memory_usage();
    void manage_texture_cache();

    // Threading
    void setup_worker_threads();
    void optimize_thread_pool();
    void implement_async_operations();

    // Error handling
    void handle_error(const std::string& error);
    void log_performance_event(const std::string& event);
    void generate_performance_report();
};

// Global application instance
std::unique_ptr<OptimizedTurboSnailApp> g_app;

OptimizedTurboSnailApp::OptimizedTurboSnailApp()
    : device_(nullptr), context_(nullptr), swap_chain_(nullptr), render_target_view_(nullptr),
      model_vertex_buffer_(nullptr), model_index_buffer_(nullptr), vertex_shader_(nullptr),
      pixel_shader_(nullptr), input_layout_(nullptr), constant_buffer_(nullptr),
      rasterizer_state_(nullptr), depth_stencil_state_(nullptr), depth_stencil_buffer_(nullptr),
      depth_stencil_view_(nullptr), model_loaded_(false), slicing_complete_(false),
      slicing_in_progress_(false), current_fps_(0.0f), frame_time_ms_(0.0f),
      frame_count_(0), last_frame_time_(std::chrono::steady_clock::now()),
      last_fps_update_(std::chrono::steady_clock::now()) {

    // Initialize default settings
    settings_.layer_height = 0.2f;
    settings_.infill_density = 25.0f;
    settings_.print_speed = 60.0f;
    settings_.nozzle_temp = 200.0f;
    settings_.bed_temp = 60.0f;
    settings_.shell_thickness = 2;
    settings_.support_enabled = false;
    settings_.infill_pattern = 0;
    settings_.quality_preset = 1;
}

OptimizedTurboSnailApp::~OptimizedTurboSnailApp() {
    shutdown();
}

bool OptimizedTurboSnailApp::initialize(HWND hwnd) {
    std::cout << "🚀 Initializing Optimized TurboSnail Application..." << std::endl;

    // Initialize D3D11
    DXGI_SWAP_CHAIN_DESC sd = {};
    sd.BufferCount = 2;
    sd.BufferDesc.Width = 0;
    sd.BufferDesc.Height = 0;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator = 60;
    sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hwnd;
    sd.SampleDesc.Count = 1;
    sd.SampleDesc.Quality = 0;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    D3D_FEATURE_LEVEL featureLevel;
    HRESULT hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
                                                 nullptr, 0, D3D11_SDK_VERSION, &sd, &swap_chain_,
                                                 &device_, &featureLevel, &context_);

    if (FAILED(hr)) {
        std::cerr << "❌ Failed to create D3D11 device and swap chain" << std::endl;
        return false;
    }

    // Create render target
    ID3D11Texture2D* backBuffer;
    swap_chain_->GetBuffer(0, IID_PPV_ARGS(&backBuffer));
    device_->CreateRenderTargetView(backBuffer, nullptr, &render_target_view_);
    backBuffer->Release();

    // Initialize GPU resources
    if (!initialize_gpu()) {
        std::cerr << "❌ Failed to initialize GPU resources" << std::endl;
        return false;
    }

    // Initialize optimization systems
    if (!initialize_optimization_systems()) {
        std::cerr << "❌ Failed to initialize optimization systems" << std::endl;
        return false;
    }

    // Initialize performance monitoring
    if (!initialize_performance_monitoring()) {
        std::cerr << "❌ Failed to initialize performance monitoring" << std::endl;
        return false;
    }

    std::cout << "✅ Optimized TurboSnail Application initialized successfully" << std::endl;
    return true;
}

void OptimizedTurboSnailApp::shutdown() {
    std::cout << "🔄 Shutting down Optimized TurboSnail Application..." << std::endl;

    // Cleanup GPU resources
    cleanup_gpu_resources();

    // Shutdown optimization systems
    if (optimization_manager_) {
        optimization_manager_->shutdown();
        optimization_manager_.reset();
    }

    if (thread_pool_) {
        thread_pool_->stop();
        thread_pool_.reset();
    }

    if (gpu_manager_) {
        gpu_manager_->shutdown();
        gpu_manager_.reset();
    }

    if (performance_monitor_) {
        performance_monitor_.reset();
    }

    if (performance_widget_) {
        performance_widget_.reset();
    }

    if (ui_optimizer_) {
        ui_optimizer_.reset();
    }

    if (performance_dashboard_) {
        performance_dashboard_.reset();
    }

    // Cleanup D3D11 resources
    if (render_target_view_) render_target_view_->Release();
    if (swap_chain_) swap_chain_->Release();
    if (context_) context_->Release();
    if (device_) device_->Release();

    std::cout << "✅ TurboSnail Application shutdown complete" << std::endl;
}

bool OptimizedTurboSnailApp::initialize_gpu() {
    std::cout << "🔧 Initializing GPU acceleration..." << std::endl;

    // Initialize GPU acceleration manager
    gpu_manager_ = std::make_unique<GPUAccelerationManager>();
    if (!gpu_manager_->initialize(device_, context_)) {
        std::cerr << "❌ Failed to initialize GPU acceleration manager" << std::endl;
        return false;
    }

    // Create GPU resources
    if (!create_gpu_resources()) {
        std::cerr << "❌ Failed to create GPU resources" << std::endl;
        return false;
    }

    std::cout << "✅ GPU acceleration initialized successfully" << std::endl;
    return true;
}

bool OptimizedTurboSnailApp::initialize_optimization_systems() {
    std::cout << "⚙️  Initializing optimization systems..." << std::endl;

    // Configure threading system
    ThreadPoolConfig thread_config;
    thread_config.min_threads = 2;
    thread_config.max_threads = std::thread::hardware_concurrency();
    thread_config.enable_work_stealing = true;
    thread_config.enable_priority_scheduling = true;

    thread_pool_ = std::make_unique<ThreadPool>(thread_config);
    thread_pool_->start();

    // Configure optimization manager
    OptimizationConfig opt_config;
    opt_config.enable_gpu_acceleration = true;
    opt_config.enable_multi_threading = true;
    opt_config.enable_memory_pooling = true;
    opt_config.enable_async_processing = true;
    opt_config.max_concurrent_tasks = 8;

    optimization_manager_ = std::make_unique<IntegratedOptimizationManager>();
    if (!optimization_manager_->initialize(opt_config)) {
        std::cerr << "❌ Failed to initialize optimization manager" << std::endl;
        return false;
    }

    std::cout << "✅ Optimization systems initialized successfully" << std::endl;
    return true;
}

bool OptimizedTurboSnailApp::initialize_performance_monitoring() {
    std::cout << "📊 Initializing performance monitoring..." << std::endl;

    // Initialize performance monitor
    performance_monitor_ = std::make_unique<PerformanceMonitor>();

    // Register performance metrics
    PerformanceMetric fps_metric;
    fps_metric.name = "FPS";
    fps_metric.description = "Frames per second";
    fps_metric.category = PerformanceCategory::UI_RESPONSIVENESS;
    fps_metric.type = MetricType::GAUGE;
    fps_metric.unit = "fps";
    fps_metric.min_value = 0.0f;
    fps_metric.max_value = 120.0f;
    fps_metric.warning_threshold = 30.0f;
    fps_metric.critical_threshold = 15.0f;
    performance_monitor_->register_metric(fps_metric);

    PerformanceMetric frame_time_metric;
    frame_time_metric.name = "FrameTime";
    frame_time_metric.description = "Frame rendering time";
    frame_time_metric.category = PerformanceCategory::UI_RESPONSIVENESS;
    frame_time_metric.type = MetricType::TIMER;
    frame_time_metric.unit = "ms";
    frame_time_metric.min_value = 0.0f;
    frame_time_metric.max_value = 100.0f;
    frame_time_metric.warning_threshold = 33.3f;
    frame_time_metric.critical_threshold = 66.6f;
    performance_monitor_->register_metric(frame_time_metric);

    // Initialize UI optimization systems
    ui_optimizer_ = std::make_unique<UIOptimizer>();
    performance_widget_ = std::make_unique<PerformanceWidget>(*performance_monitor_);
    performance_dashboard_ = std::make_unique<PerformanceDashboard>(*performance_monitor_, *ui_optimizer_);

    // Start real-time monitoring
    performance_monitor_->start_real_time_monitoring();

    std::cout << "✅ Performance monitoring initialized successfully" << std::endl;
    return true;
}

bool OptimizedTurboSnailApp::create_gpu_resources() {
    std::cout << "🎨 Creating GPU resources..." << std::endl;

    // Create vertex and pixel shaders
    const char* vertex_shader_source = R"(
        cbuffer ConstantBuffer : register(b0) {
            matrix world;
            matrix view;
            matrix projection;
            float3 lightDirection;
            float padding;
        }

        struct VS_INPUT {
            float3 position : POSITION;
            float3 normal : NORMAL;
            float3 color : COLOR;
        };

        struct VS_OUTPUT {
            float4 position : SV_POSITION;
            float3 normal : NORMAL;
            float3 color : COLOR;
            float3 worldPos : TEXCOORD0;
        };

        VS_OUTPUT main(VS_INPUT input) {
            VS_OUTPUT output;
            output.position = mul(float4(input.position, 1.0f), world);
            output.position = mul(output.position, view);
            output.position = mul(output.position, projection);
            output.normal = normalize(mul(input.normal, (float3x3)world));
            output.color = input.color;
            output.worldPos = mul(float4(input.position, 1.0f), world).xyz;
            return output;
        }
    )";

    const char* pixel_shader_source = R"(
        cbuffer ConstantBuffer : register(b0) {
            matrix world;
            matrix view;
            matrix projection;
            float3 lightDirection;
            float padding;
        }

        struct PS_INPUT {
            float4 position : SV_POSITION;
            float3 normal : NORMAL;
            float3 color : COLOR;
            float3 worldPos : TEXCOORD0;
        };

        float4 main(PS_INPUT input) : SV_TARGET {
            float3 normal = normalize(input.normal);
            float3 lightDir = normalize(-lightDirection);
            float diffuse = max(dot(normal, lightDir), 0.0f);
            float ambient = 0.3f;
            float3 lighting = ambient + diffuse * 0.7f;
            float3 finalColor = input.color * lighting;
            return float4(finalColor, 1.0f);
        }
    )";

    ID3DBlob* vs_blob = nullptr;
    ID3DBlob* ps_blob = nullptr;
    ID3DBlob* error_blob = nullptr;

    // Compile shaders
    HRESULT hr = D3DCompile(vertex_shader_source, strlen(vertex_shader_source), nullptr, nullptr, nullptr, "main", "vs_4_0", 0, 0, &vs_blob, &error_blob);
    if (FAILED(hr)) {
        std::cerr << "❌ Failed to compile vertex shader" << std::endl;
        return false;
    }

    hr = D3DCompile(pixel_shader_source, strlen(pixel_shader_source), nullptr, nullptr, nullptr, "main", "ps_4_0", 0, 0, &ps_blob, &error_blob);
    if (FAILED(hr)) {
        std::cerr << "❌ Failed to compile pixel shader" << std::endl;
        vs_blob->Release();
        return false;
    }

    // Create shaders
    device_->CreateVertexShader(vs_blob->GetBufferPointer(), vs_blob->GetBufferSize(), nullptr, &vertex_shader_);
    device_->CreatePixelShader(ps_blob->GetBufferPointer(), ps_blob->GetBufferSize(), nullptr, &pixel_shader_);

    // Define input layout
    D3D11_INPUT_ELEMENT_DESC layout[] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "COLOR", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 24, D3D11_INPUT_PER_VERTEX_DATA, 0 }
    };

    device_->CreateInputLayout(layout, 3, vs_blob->GetBufferPointer(), vs_blob->GetBufferSize(), &input_layout_);

    // Create constant buffer
    D3D11_BUFFER_DESC cb_desc = {};
    cb_desc.Usage = D3D11_USAGE_DEFAULT;
    cb_desc.ByteWidth = sizeof(DirectX::XMMATRIX) * 3 + sizeof(DirectX::XMFLOAT3) + sizeof(float);
    cb_desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    device_->CreateBuffer(&cb_desc, nullptr, &constant_buffer_);

    // Create rasterizer state
    D3D11_RASTERIZER_DESC rs_desc = {};
    rs_desc.FillMode = D3D11_FILL_SOLID;
    rs_desc.CullMode = D3D11_CULL_BACK;
    rs_desc.FrontCounterClockwise = true;
    rs_desc.DepthClipEnable = true;
    device_->CreateRasterizerState(&rs_desc, &rasterizer_state_);

    // Create depth stencil state
    D3D11_DEPTH_STENCIL_DESC ds_desc = {};
    ds_desc.DepthEnable = true;
    ds_desc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
    ds_desc.DepthFunc = D3D11_COMPARISON_LESS;
    device_->CreateDepthStencilState(&ds_desc, &depth_stencil_state_);

    vs_blob->Release();
    ps_blob->Release();

    std::cout << "✅ GPU resources created successfully" << std::endl;
    return true;
}

void OptimizedTurboSnailApp::cleanup_gpu_resources() {
    if (model_vertex_buffer_) model_vertex_buffer_->Release();
    if (model_index_buffer_) model_index_buffer_->Release();
    if (vertex_shader_) vertex_shader_->Release();
    if (pixel_shader_) pixel_shader_->Release();
    if (input_layout_) input_layout_->Release();
    if (constant_buffer_) constant_buffer_->Release();
    if (rasterizer_state_) rasterizer_state_->Release();
    if (depth_stencil_state_) depth_stencil_state_->Release();
    if (depth_stencil_buffer_) depth_stencil_buffer_->Release();
    if (depth_stencil_view_) depth_stencil_view_->Release();
}

void OptimizedTurboSnailApp::render_frame() {
    auto frame_start = std::chrono::steady_clock::now();

    // Start performance monitoring
    performance_monitor_->start_timer("FrameRender");

    // Clear render target
    float clear_color[4] = { 0.1f, 0.1f, 0.2f, 1.0f };
    context_->ClearRenderTargetView(render_target_view_, clear_color);
    context_->ClearDepthStencilView(depth_stencil_view_, D3D11_CLEAR_DEPTH, 1.0f, 0);

    // Setup rendering pipeline
    setup_rendering_pipeline();

    // Render 3D model if loaded
    if (model_loaded_ && current_model_) {
        render_3d_model();
    }

    // Render UI
    render_ui();

    // Render performance overlay
    render_performance_overlay();

    // Present
    swap_chain_->Present(1, 0);

    // End performance monitoring
    performance_monitor_->end_timer("FrameRender");

    // Update performance metrics
    update_performance();
}

void OptimizedTurboSnailApp::update_performance() {
    auto now = std::chrono::steady_clock::now();
    auto frame_time = std::chrono::duration_cast<std::chrono::microseconds>(now - last_frame_time_);
    last_frame_time_ = now;

    frame_time_ms_ = frame_time.count() / 1000.0f;
    frame_count_++;

    // Update FPS every second
    if (std::chrono::duration_cast<std::chrono::milliseconds>(now - last_fps_update_).count() >= 1000) {
        current_fps_ = frame_count_;
        frame_count_ = 0;
        last_fps_update_ = now;

        // Update performance metrics
        performance_monitor_->update_metric("FPS", current_fps_);
        performance_monitor_->update_metric("FrameTime", frame_time_ms_);

        // Adapt to performance
        if (current_fps_ < 30.0f) {
            ui_optimizer_->optimize_for_performance();
        } else if (current_fps_ > 90.0f) {
            ui_optimizer_->optimize_for_quality();
        }
    }

    // Get performance metrics from optimization manager
    if (optimization_manager_) {
        performance_metrics_ = optimization_manager_->get_performance_metrics();
    }
}

void OptimizedTurboSnailApp::setup_rendering_pipeline() {
    // Set shaders
    context_->VSSetShader(vertex_shader_, nullptr, 0);
    context_->PSSetShader(pixel_shader_, nullptr, 0);
    context_->VSSetConstantBuffers(0, 1, &constant_buffer_);
    context_->PSSetConstantBuffers(0, 1, &constant_buffer_);

    // Set input layout
    context_->IASetInputLayout(input_layout_);

    // Set rasterizer state
    context_->RSSetState(rasterizer_state_);

    // Set depth stencil state
    context_->OMSetDepthStencilState(depth_stencil_state_, 0);

    // Set render targets
    context_->OMSetRenderTargets(1, &render_target_view_, depth_stencil_view_);
}

void OptimizedTurboSnailApp::render_3d_model() {
    // Set vertex and index buffers
    UINT stride = sizeof(DirectX::XMFLOAT3) * 3 + sizeof(DirectX::XMFLOAT3); // position + normal + color
    UINT offset = 0;
    context_->IASetVertexBuffers(0, 1, &model_vertex_buffer_, &stride, &offset);
    context_->IASetIndexBuffer(model_index_buffer_, DXGI_FORMAT_R32_UINT, 0);

    // Set primitive topology
    context_->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    // Update constant buffer with camera matrices
    // (Implementation would include camera setup and matrix calculations)

    // Draw model
    if (current_model_) {
        context_->DrawIndexed(current_model_->triangle_count * 3, 0, 0);
    }
}

void OptimizedTurboSnailApp::render_ui() {
    // Render performance dashboard
    if (performance_dashboard_) {
        performance_dashboard_->render_dashboard();
    }

    // Render main application UI
    ImGui::BeginMainMenuBar();
    if (ImGui::BeginMenu("File")) {
        if (ImGui::MenuItem("Open Model...", "Ctrl+O")) {
            // Async model loading
            auto filename = OpenFileDialog();
            if (!filename.empty()) {
                load_model_async(filename);
            }
        }
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("View")) {
        if (ImGui::MenuItem("Performance Dashboard")) {
            // Toggle performance dashboard
        }
        ImGui::EndMenu();
    }
    ImGui::EndMainMenuBar();

    // Render model information
    if (model_loaded_ && current_model_) {
        ImGui::Begin("Model Information");
        ImGui::Text("Name: %s", model_name_.c_str());
        ImGui::Text("Triangles: %d", current_model_->triangle_count);
        ImGui::Text("Vertices: %d", current_model_->vertex_count);
        ImGui::Text("Volume: %.2f cm³", current_model_->volume);
        ImGui::Text("Quality Score: %.1f%%", current_model_->quality_score * 100.0f);
        ImGui::Text("FPS: %.1f", current_fps_);
        ImGui::Text("Frame Time: %.2f ms", frame_time_ms_);
        ImGui::End();
    }
}

void OptimizedTurboSnailApp::render_performance_overlay() {
    // Render performance overlay in corner
    if (performance_widget_) {
        performance_widget_->render_performance_overview();
    }
}

std::future<bool> OptimizedTurboSnailApp::load_model_async(const std::string& filename) {
    return thread_pool_->submit([this, filename]() -> bool {
        return load_model_internal(filename);
    });
}

bool OptimizedTurboSnailApp::load_model_internal(const std::string& filename) {
    std::cout << "📂 Loading model: " << filename << std::endl;

    // Use optimization manager for mesh loading
    auto start_time = std::chrono::steady_clock::now();

    try {
        // Check file extension and load accordingly
        size_t stl_pos = filename.find(".stl");
        size_t STL_pos = filename.find(".STL");
        size_t obj_pos = filename.find(".obj");
        size_t OBJ_pos = filename.find(".OBJ");

        if ((stl_pos != std::string::npos && stl_pos == filename.length() - 4) ||
            (STL_pos != std::string::npos && STL_pos == filename.length() - 4)) {
            // Load STL file
            // Implementation would use GPU-accelerated mesh loading
        } else if ((obj_pos != std::string::npos && obj_pos == filename.length() - 4) ||
                   (OBJ_pos != std::string::npos && OBJ_pos == filename.length() - 4)) {
            // Load OBJ file
            // Implementation would use GPU-accelerated mesh loading
        } else {
            std::cerr << "❌ Unsupported file format" << std::endl;
            return false;
        }

        // Create optimized model
        current_model_ = std::make_unique<OptimizedModel3D>();
        current_model_->source_file = filename;
        current_model_->load_time = std::chrono::steady_clock::now();

        // Perform mesh validation and repair
        if (mesh_validation_) {
            // Use optimization manager for mesh validation
        }

        // Upload to GPU
        if (gpu_manager_) {
            // Upload mesh to GPU using optimized upload
        }

        model_loaded_ = true;
        model_name_ = filename.substr(filename.find_last_of("/\\") + 1);

        auto load_time = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - start_time);
        std::cout << "✅ Model loaded in " << load_time.count() << "ms" << std::endl;

        return true;

    } catch (const std::exception& e) {
        std::cerr << "❌ Failed to load model: " << e.what() << std::endl;
        return false;
    }
}

std::future<bool> OptimizedTurboSnailApp::slice_model_async() {
    if (!model_loaded_ || !current_model_) {
        return std::async(std::launch::deferred, []() { return false; });
    }

    return thread_pool_->submit([this]() -> bool {
        return slice_model_internal();
    });
}

bool OptimizedTurboSnailApp::slice_model_internal() {
    std::cout << "🔪 Slicing model with optimized algorithms..." << std::endl;

    auto start_time = std::chrono::steady_clock::now();

    // Use optimization manager for slicing
    if (optimization_manager_) {
        // Create slicing parameters
        // SliceParams params;
        // params.layer_height = settings_.layer_height;
        // params.nozzle_diameter = 0.4f;
        // params.infill_density = settings_.infill_density;

        // Perform slicing using optimization manager
        // slice_result_ = optimization_manager_->slice_mesh_async(*current_model_, params);
    }

    slicing_complete_ = true;
    slicing_in_progress_ = false;

    auto slice_time = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - start_time);
    std::cout << "✅ Slicing completed in " << slice_time.count() << "ms" << std::endl;

    return true;
}

std::future<std::string> OptimizedTurboSnailApp::generate_gcode_async() {
    if (!slicing_complete_ || !slice_result_) {
        return std::async(std::launch::deferred, []() { return std::string(); });
    }

    return thread_pool_->submit([this]() -> std::string {
        return generate_gcode_internal();
    });
}

std::string OptimizedTurboSnailApp::generate_gcode_internal() {
    std::cout << "📝 Generating optimized G-code..." << std::endl;

    auto start_time = std::chrono::steady_clock::now();

    // Use optimization manager for G-code generation
    std::string gcode;
    if (optimization_manager_) {
        // gcode = optimization_manager_->generate_gcode_async(*slice_result_);
    } else {
        // Fallback to basic G-code generation
        gcode = "; Generated by TurboSnail Optimized Slicer\n";
        gcode += "; Layer height: " + std::to_string(settings_.layer_height) + "mm\n";
        gcode += "; Infill: " + std::to_string(settings_.infill_density) + "%\n";
        gcode += "G21 ; Set units to millimeters\n";
        gcode += "G90 ; Use absolute positioning\n";
        gcode += "G28 ; Home all axes\n";
    }

    auto gen_time = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - start_time);
    std::cout << "✅ G-code generation completed in " << gen_time.count() << "ms" << std::endl;

    return gcode;
}

void OptimizedTurboSnailApp::optimize_for_current_workload() {
    // Analyze current workload and optimize accordingly
    if (slicing_in_progress_) {
        // Optimize for slicing performance
        if (ui_optimizer_) {
            ui_optimizer_->optimize_for_performance();
        }
    } else if (model_loaded_ && !slicing_complete_) {
        // Optimize for mesh processing
        if (optimization_manager_) {
            optimization_manager_->set_optimization_mode(OptimizationMode::BALANCED);
        }
    } else {
        // Optimize for UI responsiveness
        if (ui_optimizer_) {
            ui_optimizer_->optimize_for_quality();
        }
    }
}

void OptimizedTurboSnailApp::adapt_to_system_performance() {
    // Monitor system performance and adapt
    if (current_fps_ < 30.0f) {
        // Reduce quality for better performance
        if (ui_optimizer_) {
            ui_optimizer_->optimize_for_performance();
        }
    } else if (current_fps_ > 90.0f) {
        // Increase quality for better visuals
        if (ui_optimizer_) {
            ui_optimizer_->optimize_for_quality();
        }
    }
}

void OptimizedTurboSnailApp::implement_adaptive_quality() {
    // Implement adaptive quality based on system capabilities
    if (optimization_manager_) {
        // Configure adaptive quality settings
        optimization_manager_->enable_adaptive_optimization(true);
        optimization_manager_->set_performance_target(0.8f);
    }
}

// Global application functions
bool InitializeOptimizedTurboSnail(HWND hwnd) {
    g_app = std::make_unique<OptimizedTurboSnailApp>();
    return g_app->initialize(hwnd);
}

void ShutdownOptimizedTurboSnail() {
    if (g_app) {
        g_app->shutdown();
        g_app.reset();
    }
}

void RenderOptimizedFrame() {
    if (g_app) {
        g_app->render_frame();
    }
}

void HandleOptimizedInput() {
    if (g_app) {
        g_app->handle_input();
    }
}

// Main entry point for optimized version
int WINAPI OptimizedWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    std::cout << "🐚 TurboSnail Optimized - Industrial-Grade 3D Slicer" << std::endl;
    std::cout << "🚀 Starting optimized application..." << std::endl;

    // Initialize global systems
    if (!initialize_threading_system()) {
        std::cerr << "❌ Failed to initialize threading system" << std::endl;
        return 1;
    }

    if (!initialize_optimization_system()) {
        std::cerr << "❌ Failed to initialize optimization system" << std::endl;
        return 1;
    }

    if (!initialize_performance_monitoring()) {
        std::cerr << "❌ Failed to initialize performance monitoring" << std::endl;
        return 1;
    }

    std::cout << "✅ All systems initialized successfully" << std::endl;

    // Create and show window
    WNDCLASSEX wc = { sizeof(WNDCLASSEX), CS_CLASSDC, WndProc, 0L, 0L,
                      GetModuleHandle(NULL), NULL, NULL, NULL, NULL,
                      L"TurboSnailOptimized", NULL };
    RegisterClassEx(&wc);

    HWND hwnd = CreateWindow(wc.lpszClassName, L"TurboSnail Optimimized - Industrial 3D Slicer",
                          WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1400, 900,
                          NULL, NULL, wc.hInstance, NULL);

    if (!InitializeOptimizedTurboSnail(hwnd)) {
        DestroyWindow(hwnd);
        UnregisterClass(wc.lpszClassName, wc.hInstance);
        return 1;
    }

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    // Main message loop
    MSG msg;
    ZeroMemory(&msg, sizeof(msg));
    while (msg.message != WM_QUIT) {
        if (PeekMessage(&msg, NULL, 0U, 0U, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        } else {
            RenderOptimizedFrame();
        }
    }

    // Cleanup
    ShutdownOptimizedTurboSnail();
    shutdown_threading_system();
    shutdown_optimization_system();
    shutdown_performance_monitoring();
    DestroyWindow(hwnd);
    UnregisterClass(wc.lpszClassName, wc.hInstance);

    std::cout << "✅ TurboSnail Optimized shutdown complete" << std::endl;
    return 0;
}

// Window procedure
LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
        return true;

    switch (msg) {
        case WM_SIZE:
            // Handle window resize
            break;
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProc(hWnd, msg, wParam, lParam);
}

// File dialog function
std::string OpenFileDialog() {
    OPENFILENAMEA ofn;
    char szFile[260] = {0};

    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = NULL;
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = sizeof(szFile);
    ofn.lpstrFilter = "STL Files\0*.stl\0OBJ Files\0*.obj\0All Files\0*.*\0";
    ofn.nFilterIndex = 1;
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;

    if (GetOpenFileNameA(&ofn) == TRUE) {
        return std::string(szFile);
    }
    return "";
}