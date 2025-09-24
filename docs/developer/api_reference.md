# TurboSnail API Reference

## Table of Contents
1. [Core API](#core-api)
2. [Input/Output API](#inputoutput-api)
3. [Configuration API](#configuration-api)
4. [GUI API](#gui-api)
5. [Utility API](#utility-api)
6. [Plugin API](#plugin-api)
7. [Extension Points](#extension-points)
8. [Example Code](#example-code)

## Core API

### Engine Types (`engine/types.hpp`)

#### Point3D
```cpp
struct Point3D {
    double x, y, z;

    // Constructors
    Point3D(double x = 0, double y = 0, double z = 0);
    Point3D(const Point3D& other);

    // Operations
    Point3D operator+(const Point3D& other) const;
    Point3D operator-(const Point3D& other) const;
    Point3D operator*(double scalar) const;
    double distanceTo(const Point3D& other) const;
    double length() const;
    Point3D normalized() const;

    // Static methods
    static Point3D origin();
    static double dot(const Point3D& a, const Point3D& b);
    static Point3D cross(const Point3D& a, const Point3D& b);
};
```

#### Triangle
```cpp
struct Triangle {
    Point3D v1, v2, v3;

    // Constructors
    Triangle(const Point3D& a, const Point3D& b, const Point3D& c);
    Triangle(const Triangle& other);

    // Properties
    Point3D normal() const;
    double area() const;
    Point3D centroid() const;
    BoundingBox boundingBox() const;
    bool contains(const Point3D& point) const;

    // Operations
    Triangle flipped() const;
    Triangle transformed(const Matrix4x4& matrix) const;
    std::vector<Point3D> intersectRay(const Point3D& origin, const Point3D& direction) const;
};
```

#### BoundingBox
```cpp
struct BoundingBox {
    Point3D min_point, max_point;
    bool is_valid = false;

    // Constructors
    BoundingBox();
    BoundingBox(const Point3D& min, const Point3D& max);

    // Properties
    Point3D center() const;
    Point3D size() const;
    double volume() const;
    double surfaceArea() const;

    // Operations
    void expand(const Point3D& point);
    void expand(const BoundingBox& other);
    bool contains(const Point3D& point) const;
    bool intersects(const BoundingBox& other) const;
    bool isValid() const;
    void invalidate();

    // Static methods
    static BoundingBox fromPoints(const std::vector<Point3D>& points);
    static BoundingBox fromTriangles(const std::vector<Triangle>& triangles);
};
```

#### Color
```cpp
struct Color {
    float r, g, b, a;

    // Constructors
    Color(float r = 1, float g = 1, float b = 1, float a = 1);
    Color(uint32_t rgba);
    Color(const std::string& hex);

    // Operations
    Color operator+(const Color& other) const;
    Color operator*(float scalar) const;
    uint32_t toRGBA() const;
    std::string toHex() const;
    Color withAlpha(float alpha) const;

    // Predefined colors
    static Color red();
    static Color green();
    static Color blue();
    static Color white();
    static Color black();
    static Color transparent();
};
```

#### ViewConfig
```cpp
struct ViewConfig {
    enum Mode { SOLID, WIREFRAME, XRAY };

    Mode view_mode = SOLID;
    int filament_preset = 0;
    Color filament_color = Color(1, 1, 1, 1);
    bool show_build_plate = true;
    bool show_axes = true;
    bool show_grid = true;
    float transparency = 1.0f;

    // Serialization
    std::string toJson() const;
    static ViewConfig fromJson(const std::string& json);
};
```

### Slicing Engine API

#### SlicerApp (Base Interface)
```cpp
class SlicerApp {
public:
    virtual ~SlicerApp() = default;

    // Core operations
    virtual bool initialize() = 0;
    virtual int run(const CommandLineArgs& args) = 0;
    virtual void shutdown() = 0;

    // Status
    virtual bool isInitialized() const = 0;
    virtual std::string getStatus() const = 0;

    // Configuration
    virtual void setConfiguration(const Configuration& config) = 0;
    virtual Configuration getConfiguration() const = 0;

    // Progress reporting
    virtual void setProgressCallback(std::function<void(float)> callback) = 0;
    virtual float getProgress() const = 0;

    // Error handling
    virtual void setErrorCallback(std::function<void(const std::string&)> callback) = 0;
    virtual std::string getLastError() const = 0;
};
```

#### SliceEngine
```cpp
class SliceEngine {
public:
    // Configuration
    void setPrinterProfile(const PrinterProfile& profile);
    void setMaterialProfile(const MaterialProfile& profile);
    void setQualityPreset(const QualityPreset& preset);
    void setViewConfig(const ViewConfig& config);

    // Core slicing operations
    bool loadModel(const std::string& filename);
    bool sliceModel(SliceData& result);
    bool generateGCode(const SliceData& slice_data, std::string& gcode);

    // Model manipulation
    bool transformModel(const Matrix4x4& transform);
    bool centerModel();
    bool scaleToFit(const BoundingBox& bounds);
    bool layFlat();

    // Analysis
    ModelAnalysis analyzeModel() const;
    PrintEstimation estimatePrintTime() const;
    MaterialUsage calculateMaterialUsage() const;

    // Status
    bool isModelLoaded() const;
    std::string getModelInfo() const;
    bool isSlicingComplete() const;

    // Performance
    PerformanceMetrics getPerformanceMetrics() const;
    void resetPerformanceMetrics();
};
```

## Input/Output API

### MultiFormatLoader
```cpp
class MultiFormatLoader {
public:
    // Format support
    std::vector<std::string> getSupportedFormats() const;
    bool supportsFormat(const std::string& extension) const;

    // File operations
    bool loadFile(const std::string& filename, MeshData& result);
    bool saveFile(const std::string& filename, const MeshData& data);

    // Validation
    bool validateFile(const std::string& filename, std::string& error);
    ValidationResult validateMesh(const MeshData& mesh) const;

    // Model analysis
    ModelInfo getModelInfo(const std::string& filename) const;

    // Progress
    void setProgressCallback(std::function<void(float)> callback);
    float getProgress() const;

    // Error handling
    std::string getLastError() const;
    void clearError();
};
```

### GCodeGenerator
```cpp
class GCodeGenerator {
public:
    // Configuration
    void setPrinterProfile(const PrinterProfile& profile);
    void setMaterialProfile(const MaterialProfile& profile);
    void setQualityPreset(const QualityPreset& preset);

    // Generation options
    void setIncludeComments(bool include);
    void setIncludeEstimatedTime(bool include);
    void setIncludeLayerInfo(bool include);
    void setLineNumbers(bool enable);

    // Core generation
    bool generate(const SliceData& slice_data, std::string& gcode);
    bool generateHeader(std::string& header);
    bool generateFooter(std::string& footer);

    // Advanced options
    void setCustomGCode(const std::string& start_gcode, const std::string& end_gcode);
    void setMacroSystem(const MacroSystem& macros);
    void setOptimizationLevel(OptimizationLevel level);

    // Validation
    bool validateGCode(const std::string& gcode, std::string& error);
    GCodeValidationResult detailedValidation(const std::string& gcode) const;

    // Statistics
    GCodeStatistics getStatistics(const std::string& gcode) const;
    PrintEstimation estimatePrintTime(const std::string& gcode) const;
};
```

### PrinterConnectivity
```cpp
class PrinterConnectivity {
public:
    // Connection management
    std::vector<PrinterInfo> discoverPrinters();
    bool connect(const PrinterInfo& printer);
    bool disconnect();
    bool isConnected() const;

    // Status monitoring
    PrinterStatus getStatus() const;
    TemperatureInfo getTemperatures() const;
    PositionInfo getPosition() const;
    ProgressInfo getProgress() const;

    // Control operations
    bool startPrint(const std::string& gcode);
    bool pausePrint();
    bool resumePrint();
    bool stopPrint();
    bool homeAxes();

    // Configuration
    bool setTemperature(const TemperatureSettings& settings);
    bool setSpeedMultiplier(float multiplier);
    bool setFlowMultiplier(float multiplier);

    // File operations
    std::vector<std::string> listFiles() const;
    bool uploadFile(const std::string& filename, const std::string& content);
    bool downloadFile(const std::string& filename, std::string& content);
    bool deleteFile(const std::string& filename);

    // Events
    void setStatusCallback(std::function<void(const PrinterStatus&)> callback);
    void setTemperatureCallback(std::function<void(const TemperatureInfo&)> callback);
    void setProgressCallback(std::function<void(const ProgressInfo&)> callback);
    void setErrorCallback(std::function<void(const std::string&)> callback);
};
```

## Configuration API

### SettingsManager
```cpp
class SettingsManager {
public:
    // Settings access
    template<typename T>
    T getValue(const std::string& key, const T& default_value) const;

    template<typename T>
    void setValue(const std::string& key, const T& value);

    bool hasKey(const std::string& key) const;
    void removeKey(const std::string& key);
    std::vector<std::string> getAllKeys() const;

    // Categories
    std::vector<std::string> getCategories() const;
    std::vector<std::string> getKeysInCategory(const std::string& category) const;

    // Validation
    ValidationResult validateSettings() const;
    ValidationResult validateKey(const std::string& key) const;

    // Persistence
    bool loadFromFile(const std::string& filename);
    bool saveToFile(const std::string& filename) const;
    std::string toJson() const;
    bool fromJson(const std::string& json);

    // Profiles
    void createProfile(const std::string& name);
    void loadProfile(const std::string& name);
    void saveProfile(const std::string& name);
    void deleteProfile(const std::string& name);
    std::vector<std::string> getProfiles() const;

    // Defaults
    void resetToDefaults();
    void resetCategoryToDefaults(const std::string& category);
    void exportDefaults(const std::string& filename) const;
    void importDefaults(const std::string& filename);
};
```

### MaterialProfile
```cpp
class MaterialProfile {
public:
    // Basic information
    std::string name;
    std::string type;
    std::string manufacturer;
    std::string description;
    std::string color;

    // Temperature settings
    struct TemperatureSettings {
        double nozzle_min = 180.0;
        double nozzle_max = 280.0;
        double bed_min = 0.0;
        double bed_max = 120.0;
        double nozzle_default = 200.0;
        double bed_default = 60.0;
    } temperature;

    // Flow settings
    struct FlowSettings {
        double extrusion_multiplier = 1.0;
        double filament_diameter = 1.75;
        double nozzle_diameter = 0.4;
        double packing_density = 0.85;
    } flow;

    // Retraction settings
    struct RetractionSettings {
        double distance = 0.8;
        double speed = 25.0;
        double extra_prime_amount = 0.0;
        double minimum_travel = 1.5;
        double retract_on_layer_change = true;
    } retraction;

    // Cooling settings
    struct CoolingSettings {
        bool fan_enabled = true;
        double min_fan_speed = 0.0;
        double max_fan_speed = 100.0;
        double bridge_fan_speed = 100.0;
        double disable_fan_first_layers = 1;
    } cooling;

    // Speed settings
    struct SpeedSettings {
        double print_speed = 60.0;
        double first_layer_speed = 30.0;
        double travel_speed = 120.0;
        double small_perimeter_speed = 30.0;
        double external_perimeter_speed = 50.0;
    } speed;

    // Validation and conversion
    bool isValid() const;
    std::vector<std::string> getValidationErrors() const;
    std::string toJson() const;
    static MaterialProfile fromJson(const std::string& json);
};
```

### PrinterProfile
```cpp
class PrinterProfile {
public:
    // Basic information
    std::string name;
    std::string manufacturer;
    std::string model;
    std::string firmware;
    std::string description;

    // Build volume
    struct BuildVolume {
        double width = 220.0;
        double depth = 220.0;
        double height = 250.0;
        bool circular = false;
        double origin_center_x = 0.0;
        double origin_center_y = 0.0;
    } build_volume;

    // Nozzle configuration
    struct NozzleConfig {
        double diameter = 0.4;
        std::string material = "brass";
        double max_temperature = 280.0;
        double min_layer_height = 0.05;
        double max_layer_height = 0.4;
    } nozzle;

    // Bed configuration
    struct BedConfig {
        bool heated = true;
        std::string surface = "glass";
        double max_temperature = 120.0;
        double shape_width = 220.0;
        double shape_depth = 220.0;
        bool custom_bed_shape = false;
        std::string bed_shape_custom = "";
    } bed;

    // Motion parameters
    struct MotionParams {
        double max_speed_x = 150.0;
        double max_speed_y = 150.0;
        double max_speed_z = 10.0;
        double max_speed_e = 25.0;
        double max_accel_x = 1000.0;
        double max_accel_y = 1000.0;
        double max_accel_z = 100.0;
        double max_accel_e = 5000.0;
        double jerk_x = 8.0;
        double jerk_y = 8.0;
        double jerk_z = 0.4;
        double jerk_e = 5.0;
    } motion;

    // Communication settings
    struct CommunicationSettings {
        std::string connection_type = "usb";
        std::string serial_port = "";
        int baud_rate = 115200;
        std::string network_host = "";
        int network_port = 80;
        std::string api_key = "";
        bool cloud_enabled = false;
    } communication;

    // Validation and conversion
    bool isValid() const;
    std::vector<std::string> getValidationErrors() const;
    std::string toJson() const;
    static PrinterProfile fromJson(const std::string& json);
};
```

## GUI API

### GUIApplication
```cpp
class GUIApplication : public SlicerApp {
public:
    // Window management
    bool createWindow(int width, int height, const std::string& title);
    void destroyWindow();
    bool isWindowOpen() const;
    void setWindowSize(int width, int height);
    void setWindowTitle(const std::string& title);

    // Rendering
    void render();
    void clear();
    void present();

    // Events
    void setKeyCallback(std::function<void(int, int, int, int)> callback);
    void setMouseCallback(std::function<void(int, int, int)> callback);
    void setScrollCallback(std::function<void(double, double)> callback);
    void setResizeCallback(std::function<void(int, int)> callback);

    // UI components
    void addMenuBar(const MenuBar& menu_bar);
    void addPanel(const Panel& panel);
    void addToolbar(const Toolbar& toolbar);
    void removePanel(const std::string& name);

    // Theme
    void setTheme(const Theme& theme);
    Theme getTheme() const;
    std::vector<std::string> getAvailableThemes() const;

    // Docking
    void dockPanel(const std::string& panel_name, DockPosition position);
    void undockPanel(const std::string& panel_name);
    bool isPanelDocked(const std::string& panel_name) const;

    // Layout
    void saveLayout(const std::string& filename);
    void loadLayout(const std::string& filename);
    void resetLayout();
};
```

### 3D Viewer API
```cpp
class ModelViewer {
public:
    // Camera controls
    void setCameraPosition(const Point3D& position);
    void setCameraTarget(const Point3D& target);
    void setCameraUp(const Point3D& up);
    void setCameraMode(CameraMode mode);

    // View operations
    void resetView();
    void fitToScreen();
    void setViewMode(ViewMode mode);
    void setProjection(Projection projection);

    // Model rendering
    void setModel(const MeshData& model);
    void clearModel();
    void updateModel(const MeshData& model);

    // Visual settings
    void setRenderMode(RenderMode mode);
    void setLighting(const LightingSettings& settings);
    void setBackgroundColor(const Color& color);
    void setShowGrid(bool show);
    void setShowAxes(bool show);

    // Selection
    void enableSelection(bool enable);
    std::vector<int> getSelectedTriangles() const;
    void setSelection(const std::vector<int>& triangles);
    void clearSelection();

    // Layer preview
    void setLayerPreview(bool enable);
    void setCurrentLayer(int layer);
    int getLayerCount() const;
    void setLayerRange(int min_layer, int max_layer);

    // Measurement tools
    void enableMeasurement(bool enable);
    MeasurementResult measureDistance(const Point3D& start, const Point3D& end);
    MeasurementResult measureArea(const std::vector<Point3D>& points);

    // Screenshot
    bool captureScreenshot(const std::string& filename);
    ImageData getScreenshot() const;
    void setScreenshotResolution(int width, int height);
};
```

### Settings Panel API
```cpp
class SettingsPanel {
public:
    // Panel management
    void setName(const std::string& name);
    std::string getName() const;
    void setVisible(bool visible);
    bool isVisible() const;
    void setEnabled(bool enabled);
    bool isEnabled() const;

    // Settings categories
    void addCategory(const std::string& name, const std::string& icon = "");
    void removeCategory(const std::string& name);
    void setCurrentCategory(const std::string& name);
    std::string getCurrentCategory() const;

    // Settings controls
    void addBoolSetting(const std::string& key, const std::string& label, bool default_value);
    void addIntSetting(const std::string& key, const std::string& label, int min, int max, int default_value);
    void addFloatSetting(const std::string& key, const std::string& label, double min, double max, double default_value);
    void addStringSetting(const std::string& key, const std::string& label, const std::string& default_value);
    void addChoiceSetting(const std::string& key, const std::string& label, const std::vector<std::string>& choices, const std::string& default_value);

    // Settings access
    template<typename T>
    T getSetting(const std::string& key) const;

    template<typename T>
    void setSetting(const std::string& key, const T& value);

    // Validation
    void setValidator(const std::string& key, std::function<bool(const T&)> validator);
    bool isSettingValid(const std::string& key) const;
    std::string getValidationError(const std::string& key) const;

    // Events
    void setSettingChangedCallback(std::function<void(const std::string&)> callback);
    void setValidationCallback(std::function<void(const std::string&, bool)> callback);

    // Layout
    void setGroup(const std::string& group_name);
    void endGroup();
    void addSeparator();
    void addSpacer();
};
```

## Utility API

### Logger
```cpp
class Logger {
public:
    // Log levels
    enum class Level {
        TRACE,
        DEBUG,
        INFO,
        WARNING,
        ERROR,
        CRITICAL
    };

    // Logging functions
    template<typename... Args>
    static void log(Level level, const std::string& format, Args&&... args);

    template<typename... Args>
    static void trace(const std::string& format, Args&&... args);

    template<typename... Args>
    static void debug(const std::string& format, Args&&... args);

    template<typename... Args>
    static void info(const std::string& format, Args&&... args);

    template<typename... Args>
    static void warning(const std::string& format, Args&&... args);

    template<typename... Args>
    static void error(const std::string& format, Args&&... args);

    template<typename... Args>
    static void critical(const std::string& format, Args&&... args);

    // Configuration
    static void setLevel(Level level);
    static Level getLevel();
    static void enableConsoleOutput(bool enable);
    static void enableFileOutput(bool enable, const std::string& filename = "");
    static void enableDebugOutput(bool enable);

    // Categories
    static void setCategory(const std::string& category);
    static std::string getCategory();
    static void enableCategoryFiltering(bool enable);
    static void addCategory(const std::string& category);
    static void removeCategory(const std::string& category);

    // Performance
    static void enablePerformanceLogging(bool enable);
    static void setPerformanceThreshold(double milliseconds);
};
```

### PerformanceTimer
```cpp
class PerformanceTimer {
public:
    // Timer control
    void start();
    void stop();
    void reset();
    bool isRunning() const;

    // Time access
    double elapsedSeconds() const;
    double elapsedMilliseconds() const;
    double elapsedMicroseconds() const;
    double elapsedNanoseconds() const;

    // Lap times
    void lap();
    double getLapTime(size_t lap_index) const;
    size_t getLapCount() const;
    void clearLaps();
    std::vector<double> getAllLapTimes() const;

    // Statistics
    double getAverageTime() const;
    double getMinTime() const;
    double getMaxTime() const;
    double getStandardDeviation() const;

    // Reporting
    std::string generateReport() const;
    void saveToFile(const std::string& filename) const;

    // Scoped timing
    class ScopedTimer {
    public:
        ScopedTimer(PerformanceTimer& timer, const std::string& name);
        ~ScopedTimer();
    private:
        PerformanceTimer& m_timer;
        std::string m_name;
    };

    ScopedTimer scoped(const std::string& name);
};
```

### ThreadPool
```cpp
class ThreadPool {
public:
    // Constructor/Destructor
    explicit ThreadPool(size_t thread_count = std::thread::hardware_concurrency());
    ~ThreadPool();

    // Task submission
    template<typename F, typename... Args>
    auto enqueue(F&& f, Args&&... args) -> std::future<decltype(f(args...))>;

    // Thread management
    void resize(size_t new_size);
    size_t size() const;
    size_t activeThreads() const;

    // Task management
    void waitForAll();
    void cancelPending();
    size_t pendingTasks() const;

    // Performance
    void setPriority(TaskPriority priority);
    TaskPriority getPriority() const;

    // Statistics
    ThreadPoolStats getStatistics() const;
    void resetStatistics();

    // Utility
    void setName(const std::string& name);
    std::string getName() const;

private:
    std::vector<std::thread> m_workers;
    std::queue<std::function<void()>> m_tasks;
    std::mutex m_queue_mutex;
    std::condition_variable m_condition;
    std::atomic<bool> m_stop;
    std::string m_name;
    ThreadPoolStats m_stats;
};
```

## Plugin API

### IPlugin (Base Interface)
```cpp
class IPlugin {
public:
    virtual ~IPlugin() = default;

    // Plugin lifecycle
    virtual bool initialize(const PluginContext& context) = 0;
    virtual void shutdown() = 0;
    virtual bool isInitialized() const = 0;

    // Plugin information
    virtual PluginInfo getInfo() const = 0;
    virtual PluginVersion getVersion() const = 0;
    virtual std::string getName() const = 0;
    virtual std::string getDescription() const = 0;
    virtual std::string getAuthor() const = 0;
    virtual std::string getWebsite() const = 0;

    // Dependencies
    virtual std::vector<std::string> getDependencies() const = 0;
    virtual bool satisfiesDependencies(const std::vector<IPlugin*>& available_plugins) const = 0;

    // Configuration
    virtual bool loadConfig(const std::string& config) = 0;
    virtual std::string saveConfig() const = 0;
    virtual void setDefaultConfig() = 0;

    // Error handling
    virtual std::string getLastError() const = 0;
    virtual void clearError() = 0;
};
```

### IFileFormatPlugin
```cpp
class IFileFormatPlugin : public IPlugin {
public:
    // Format support
    virtual std::vector<std::string> getSupportedExtensions() const = 0;
    virtual bool canLoad(const std::string& extension) const = 0;
    virtual bool canSave(const std::string& extension) const = 0;

    // File operations
    virtual bool loadFile(const std::string& filename, std::any& result) = 0;
    virtual bool saveFile(const std::string& filename, const std::any& data) = 0;

    // Validation
    virtual bool validateFile(const std::string& filename, std::string& error) const = 0;
    virtual bool validateData(const std::any& data, std::string& error) const = 0;

    // Metadata
    virtual FileMetadata getMetadata(const std::string& filename) const = 0;
    virtual FileMetadata getMetadata(const std::any& data) const = 0;

    // Options
    virtual void setLoadOptions(const LoadOptions& options) = 0;
    virtual void setSaveOptions(const SaveOptions& options) = 0;
    virtual LoadOptions getLoadOptions() const = 0;
    virtual SaveOptions getSaveOptions() const = 0;
};
```

### IToolPlugin
```cpp
class IToolPlugin : public IPlugin {
public:
    // Tool information
    virtual std::string getToolName() const = 0;
    virtual std::string getToolCategory() const = 0;
    virtual std::string getToolDescription() const = 0;
    virtual std::string getToolIcon() const = 0;

    // Tool execution
    virtual bool execute(const std::unordered_map<std::string, std::any>& parameters, std::any& result) = 0;
    virtual bool canExecute(const std::unordered_map<std::string, std::any>& parameters) const = 0;
    virtual void cancelExecution() = 0;
    virtual bool isExecuting() const = 0;

    // Progress reporting
    virtual void setProgressCallback(std::function<void(float)> callback) = 0;
    virtual float getProgress() const = 0;
    virtual std::string getStatusMessage() const = 0;

    // Parameters
    virtual std::vector<ParameterInfo> getParameters() const = 0;
    virtual bool validateParameters(const std::unordered_map<std::string, std::any>& parameters, std::string& error) const = 0;
    virtual std::unordered_map<std::string, std::any> getDefaultParameters() const = 0;

    // UI integration
    virtual bool hasGUI() const = 0;
    virtual void createGUI() = 0;
    virtual void destroyGUI() = 0;
    virtual void updateGUI(const std::unordered_map<std::string, std::any>& parameters) = 0;
    virtual void showGUI() = 0;
    virtual void hideGUI() = 0;
};
```

## Extension Points

### Event System
```cpp
// Event types
enum class EventType {
    MODEL_LOADED,
    MODEL_SAVED,
    SLICING_STARTED,
    SLICING_COMPLETED,
    SLICING_FAILED,
    PRINT_STARTED,
    PRINT_COMPLETED,
    PRINT_FAILED,
    SETTINGS_CHANGED,
    PLUGIN_LOADED,
    PLUGIN_UNLOADED
};

// Event data
struct Event {
    EventType type;
    std::chrono::system_clock::time_point timestamp;
    std::any data;
    std::string source;
    int priority = 0;
};

// Event handler interface
class IEventHandler {
public:
    virtual ~IEventHandler() = default;
    virtual bool handleEvent(const Event& event) = 0;
    virtual bool canHandle(EventType type) const = 0;
    virtual int getPriority() const = 0;
};

// Event manager
class EventManager {
public:
    void subscribe(IEventHandler* handler);
    void unsubscribe(IEventHandler* handler);
    void publishEvent(const Event& event);
    void publishEvent(EventType type, const std::any& data = {});
    std::vector<IEventHandler*> getHandlers(EventType type) const;
};
```

### Configuration System Extension
```cpp
// Configuration provider interface
class IConfigurationProvider {
public:
    virtual ~IConfigurationProvider() = default;
    virtual std::string getName() const = 0;
    virtual std::vector<std::string> getSupportedKeys() const = 0;
    virtual bool hasKey(const std::string& key) const = 0;
    virtual std::any getValue(const std::string& key) const = 0;
    virtual bool setValue(const std::string& key, const std::any& value) = 0;
    virtual std::vector<std::string> getValidationErrors(const std::string& key, const std::any& value) const = 0;
};

// Configuration validator interface
class IConfigurationValidator {
public:
    virtual ~IConfigurationValidator() = default;
    virtual std::string getName() const = 0;
    virtual bool validate(const std::string& key, const std::any& value, std::string& error) const = 0;
    virtual std::vector<std::string> getSupportedKeys() const = 0;
};
```

## Example Code

### Basic File Loading and Slicing
```cpp
#include "turbo_snail/slice_engine.hpp"
#include "turbo_snail/gcode_generator.hpp"

int main() {
    // Create engine instance
    turbo_snail::SliceEngine engine;

    // Configure printer profile
    turbo_snail::PrinterProfile profile;
    profile.name = "Ender 3";
    profile.build_volume.width = 220.0;
    profile.build_volume.depth = 220.0;
    profile.build_volume.height = 250.0;
    profile.nozzle.diameter = 0.4;
    engine.setPrinterProfile(profile);

    // Configure material
    turbo_snail::MaterialProfile material;
    material.name = "PLA";
    material.type = "PLA";
    material.temperature.nozzle_default = 200.0;
    material.temperature.bed_default = 60.0;
    engine.setMaterialProfile(material);

    // Load model
    if (!engine.loadModel("model.stl")) {
        std::cerr << "Failed to load model: " << engine.getLastError() << std::endl;
        return 1;
    }

    // Slice model
    turbo_snail::SliceData slice_data;
    if (!engine.sliceModel(slice_data)) {
        std::cerr << "Slicing failed: " << engine.getLastError() << std::endl;
        return 1;
    }

    // Generate G-code
    std::string gcode;
    turbo_snail::GCodeGenerator generator;
    generator.setPrinterProfile(profile);
    generator.setMaterialProfile(material);

    if (!generator.generate(slice_data, gcode)) {
        std::cerr << "G-code generation failed: " << generator.getLastError() << std::endl;
        return 1;
    }

    // Save G-code
    std::ofstream out("output.gcode");
    out << gcode;
    out.close();

    std::cout << "Successfully sliced model to output.gcode" << std::endl;
    return 0;
}
```

### Plugin Development Example
```cpp
#include "turbo_snail/plugin_interface.hpp"

class SimpleRepairTool : public turbo_snail::IToolPlugin {
public:
    // Plugin information
    std::string getName() const override { return "Simple Repair Tool"; }
    std::string getDescription() const override { return "Basic mesh repair tool"; }
    std::string getAuthor() const override { return "TurboSnail Team"; }

    // Tool information
    std::string getToolName() const override { return "Repair Mesh"; }
    std::string getToolCategory() const override { return "Repair"; }
    std::string getToolDescription() const override { return "Fix common mesh problems"; }

    // Parameters
    std::vector<ParameterInfo> getParameters() const override {
        return {
            {"remove_duplicates", "Remove duplicate vertices", ParameterType::BOOL, true},
            {"fix_holes", "Fix holes in mesh", ParameterType::BOOL, true},
            {"fix_normals", "Fix face normals", ParameterType::BOOL, true},
            {"tolerance", "Repair tolerance", ParameterType::FLOAT, 0.001}
        };
    }

    // Execution
    bool execute(const std::unordered_map<std::string, std::any>& parameters, std::any& result) override {
        try {
            // Get parameters
            bool remove_duplicates = std::any_cast<bool>(parameters.at("remove_duplicates"));
            bool fix_holes = std::any_cast<bool>(parameters.at("fix_holes"));
            bool fix_normals = std::any_cast<bool>(parameters.at("fix_normals"));
            double tolerance = std::any_cast<double>(parameters.at("tolerance"));

            // Get mesh data
            auto mesh = std::any_cast<std::shared_ptr<turbo_snail::MeshData>>(parameters.at("mesh"));

            // Perform repairs
            if (remove_duplicates) {
                removeDuplicateVertices(*mesh);
            }

            if (fix_holes) {
                fixMeshHoles(*mesh, tolerance);
            }

            if (fix_normals) {
                fixFaceNormals(*mesh);
            }

            // Return repaired mesh
            result = mesh;
            return true;

        } catch (const std::exception& e) {
            m_last_error = e.what();
            return false;
        }
    }

    // Error handling
    std::string getLastError() const override { return m_last_error; }
    void clearError() override { m_last_error.clear(); }

private:
    std::string m_last_error;

    // Helper functions for mesh repair
    void removeDuplicateVertices(turbo_snail::MeshData& mesh);
    void fixMeshHoles(turbo_snail::MeshData& mesh, double tolerance);
    void fixFaceNormals(turbo_snail::MeshData& mesh);
};

// Plugin factory
extern "C" __declspec(dllexport) turbo_snail::IPlugin* createPlugin() {
    return new SimpleRepairTool();
}

extern "C" __declspec(dllexport) void destroyPlugin(turbo_snail::IPlugin* plugin) {
    delete plugin;
}
```

### Event Handling Example
```cpp
#include "turbo_snail/event_manager.hpp"

class PrintMonitor : public turbo_snail::IEventHandler {
public:
    bool handleEvent(const turbo_snail::Event& event) override {
        switch (event.type) {
            case turbo_snail::EventType::PRINT_STARTED:
                onPrintStarted(event);
                break;
            case turbo_snail::EventType::PRINT_COMPLETED:
                onPrintCompleted(event);
                break;
            case turbo_snail::EventType::PRINT_FAILED:
                onPrintFailed(event);
                break;
            default:
                break;
        }
        return true;
    }

    bool canHandle(turbo_snail::EventType type) const override {
        return type == turbo_snail::EventType::PRINT_STARTED ||
               type == turbo_snail::EventType::PRINT_COMPLETED ||
               type == turbo_snail::EventType::PRINT_FAILED;
    }

    int getPriority() const override { return 100; }

private:
    void onPrintStarted(const turbo_snail::Event& event) {
        std::cout << "Print started: " << event.source << std::endl;
        // Send notification, log to database, etc.
    }

    void onPrintCompleted(const turbo_snail::Event& event) {
        std::cout << "Print completed: " << event.source << std::endl;
        // Update statistics, send completion notification
    }

    void onPrintFailed(const turbo_snail::Event& event) {
        std::cout << "Print failed: " << event.source << std::endl;
        // Log error, send alert notification
    }
};

// Usage
int main() {
    turbo_snail::EventManager event_manager;
    PrintMonitor monitor;

    // Subscribe to events
    event_manager.subscribe(&monitor);

    // Events will be automatically handled when published
    // by other parts of the system

    return 0;
}
```

---

**API Reference Version**: 1.0.0
**TurboSnail Version**: 1.2.0+
**Last Updated**: September 2024