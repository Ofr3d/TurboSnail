/**
 * @file turbo_snail_app.hpp
 * @brief Main application coordinator for TurboSnail 3D slicer
 *
 * This class coordinates all modular components and manages the application lifecycle.
 */

#ifndef TURBOSNAIL_APP_HPP
#define TURBOSNAIL_APP_HPP

#include <windows.h>
#include <d3d11.h>
#include <memory>
#include <string>
#include <functional>

// Forward declarations
class MainWindow;
class ModelViewer;
class FileLoader;
class SlicingPipeline;

// Data structures
struct Triangle;
struct Model3D;
struct MeshValidationResult;
struct MeshQualityAssessment;
struct MeshRepairStats;

/**
 * @brief Main application coordinator
 *
 * This class orchestrates all components of the TurboSnail application,
 * managing initialization, the main loop, and cleanup.
 */
class TurboSnailApp {
public:
    TurboSnailApp();
    ~TurboSnailApp();

    // Application lifecycle
    bool Initialize(HINSTANCE hInstance, int nCmdShow);
    int Run();
    void Shutdown();

    // Component access
    MainWindow* GetMainWindow() const { return m_mainWindow.get(); }
    ModelViewer* GetModelViewer() const { return m_modelViewer.get(); }
    FileLoader* GetFileLoader() const { return m_fileLoader.get(); }
    SlicingPipeline* GetSlicingPipeline() const { return m_slicingPipeline.get(); }

    // Application state
    bool IsModelLoaded() const { return m_modelLoaded; }
    const std::string& GetLoadedModelName() const { return m_loadedModelName; }
    const Model3D* GetCurrentModel() const { return m_currentModel.get(); }

    // Model operations
    bool LoadModel(const std::string& filename);
    void UnloadModel();
    void UpdateModelTransform(float position[3], float rotation[3], float scale[3]);

    // Slicing operations
    bool SliceModel();
    bool ExportGCode(const std::string& filename, bool advanced = false);

    // Settings
    void GetBedSize(float bedSize[2]) const;
    void SetBedSize(float bedSize[2]);
    void GetPrintSettings(float& layerHeight, float& infillDensity, float& printSpeed) const;
    void SetPrintSettings(float layerHeight, float infillDensity, float printSpeed);

private:
    // Components
    std::unique_ptr<MainWindow> m_mainWindow;
    std::unique_ptr<ModelViewer> m_modelViewer;
    std::unique_ptr<FileLoader> m_fileLoader;
    std::unique_ptr<SlicingPipeline> m_slicingPipeline;

    // Application state
    HINSTANCE m_hInstance;
    HWND m_hwnd;
    bool m_initialized;
    bool m_modelLoaded;
    std::string m_loadedModelName;
    std::unique_ptr<Model3D> m_currentModel;

    // Direct3D resources
    ID3D11Device* m_pd3dDevice;
    ID3D11DeviceContext* m_pd3dDeviceContext;
    IDXGISwapChain* m_pSwapChain;
    ID3D11RenderTargetView* m_mainRenderTargetView;

    // Settings
    float m_bedSize[2];
    float m_layerHeight;
    float m_infillDensity;
    float m_printSpeed;

    // Window procedure
    static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
    LRESULT HandleWindowMessage(UINT msg, WPARAM wParam, LPARAM lParam);

    // Initialization helpers
    bool InitializeWindow(HINSTANCE hInstance, int nCmdShow);
    bool InitializeDirect3D();
    bool InitializeComponents();

    // Rendering helpers
    void CreateRenderTarget();
    void CleanupRenderTarget();
    void CreateDepthStencilBuffer(int width, int height);

    // Event handlers
    void OnResize(int width, int height);
    void OnPaint();
    void OnDestroy();
};

/**
 * @brief Global application instance
 */
extern TurboSnailApp* g_app;

#endif // TURBOSNAIL_APP_HPP