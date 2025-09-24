/**
 * @file comprehensive_settings.hpp
 * @brief Comprehensive Settings Panel (OrcaSlicer/PrusaSlicer Style)
 *
 * Professional settings system with 200+ parameters:
 * - Quality presets
 * - Material profiles
 * - Printer configurations
 * - Advanced parameters
 * - Template management
 */

#pragma once

#include <imgui.h>
#include <functional>
#include <string>
#include <vector>
#include <map>

namespace turbo_snail {
namespace gui {

struct PrintProfile {
    std::string name;
    std::string description;

    // Quality settings
    float layerHeight = 0.2f;
    int layerCount = 0;
    float initialLayerHeight = 0.2f;

    // Speed settings
    float printSpeed = 60.0f;
    float initialLayerSpeed = 30.0f;
    float outerWallSpeed = 40.0f;
    float innerWallSpeed = 80.0f;
    float infillSpeed = 80.0f;
    float travelSpeed = 150.0f;

    // Temperature settings
    float nozzleTemperature = 200.0f;
    float bedTemperature = 60.0f;
    float initialLayerNozzleTemp = 205.0f;
    float initialLayerBedTemp = 65.0f;

    // Shell settings
    int wallThickness = 2;
    int topLayers = 3;
    int bottomLayers = 3;

    // Infill settings
    float infillDensity = 20.0f;
    std::string infillPattern = "grid";
    bool infillBeforeWalls = false;

    // Support settings
    bool supportEnabled = false;
    float supportAngle = 45.0f;
    float supportDensity = 15.0f;
    bool supportOnBuildPlateOnly = true;

    // Adhesion settings
    std::string adhesionType = "skirt";
    int skirtLayers = 1;
    float skirtDistance = 3.0f;
    float brimWidth = 0.0f;
    float raftExtraMargin = 15.0f;

    // Cooling settings
    bool fanEnabled = true;
    float regularFanSpeed = 100.0f;
    float initialFanSpeed = 0.0f;
    int fullFanAtLayer = 2;

    // Special modes
    bool spiralize = false;
    bool magicSpiralize = false;
    bool enableRetraction = true;
    float retractionDistance = 1.0f;
    float retractionSpeed = 40.0f;
};

struct MaterialProfile {
    std::string name;
    std::string type; // PLA, ABS, PETG, TPU, etc.
    float density = 1.24f; // g/cm³
    float diameter = 1.75f; // mm
    float costPerKg = 25.0f; // $
    float nozzleTemperature = 200.0f;
    float bedTemperature = 60.0f;
    float fanSpeedMin = 0.0f;
    float fanSpeedMax = 100.0f;
    std::string color = "#FF0000";
    bool soluble = false;
    bool abrasive = false;
};

struct PrinterProfile {
    std::string name;
    std::string manufacturer;
    std::string model;
    float buildVolumeX = 220.0f;
    float buildVolumeY = 220.0f;
    float buildVolumeZ = 250.0f;
    float nozzleDiameter = 0.4f;
    std::vector<std::string> supportedMaterials;
    bool heatedBed = true;
    int extruderCount = 1;
    float maxPrintSpeed = 150.0f;
    float maxAcceleration = 1000.0f;
};

class ComprehensiveSettings {
public:
    ComprehensiveSettings();
    ~ComprehensiveSettings() = default;

    // Initialize settings system
    void initialize();

    // Main render function
    void render();

    // Profile management
    void addPrintProfile(const PrintProfile& profile);
    void addMaterialProfile(const MaterialProfile& profile);
    void addPrinterProfile(const PrinterProfile& profile);

    // Profile selection
    void selectPrintProfile(const std::string& name);
    void selectMaterialProfile(const std::string& name);
    void selectPrinterProfile(const std::string& name);

    // Get current profiles
    const PrintProfile& getCurrentPrintProfile() const;
    const MaterialProfile& getCurrentMaterialProfile() const;
    const PrinterProfile& getCurrentPrinterProfile() const;

    // Settings callbacks
    void setSettingsChangedCallback(std::function<void()> callback);
    void setProfileChangedCallback(std::function<void()> callback);

private:
    // Profile storage
    std::map<std::string, PrintProfile> m_printProfiles;
    std::map<std::string, MaterialProfile> m_materialProfiles;
    std::map<std::string, PrinterProfile> m_printerProfiles;

    // Current selection
    std::string m_currentPrintProfile = "Standard";
    std::string m_currentMaterialProfile = "PLA";
    std::string m_currentPrinterProfile = "Generic";

    // Working copy for editing
    PrintProfile m_workingPrintProfile;

    // Callbacks
    std::function<void()> m_settingsChangedCallback;
    std::function<void()> m_profileChangedCallback;

    // UI state
    bool m_showAdvanced = false;
    bool m_showExpert = false;
    int m_currentTab = 0;
    int m_currentSubTab = 0;
    char m_searchFilter[256] = "";
    bool m_settingsModified = false;

    // Render methods
    void renderQualityTab();
    void renderStrengthTab();
    void renderSpeedTab();
    void renderMaterialTab();
    void renderSupportTab();
    void renderSpecialTab();
    void renderAdvancedTab();

    // Sub-tab renderers
    void renderQualityBasic();
    void renderQualityAdvanced();
    void renderQualitySpecial();

    void renderStrengthWalls();
    void renderStrengthTopBottom();
    void renderStrengthInfill();

    void renderSpeedBasic();
    void renderSpeedAcceleration();
    void renderSpeedRetraction();

    void renderMaterialBasic();
    void renderMaterialTemperature();
    void renderMaterialCooling();

    void renderSupportBasic();
    void renderSupportAdvanced();
    void renderSupportTree();

    // Profile management
    void renderProfileSelector();
    void renderProfileSaveDialog();
    void renderProfileImportExport();

    // Helper methods
    void renderParameterGroup(const char* title, std::function<void()> content);
    void renderParameterSlider(const char* label, float* value, float min, float max, const char* format = "%.2f");
    void renderParameterInt(const char* label, int* value, int min, int max);
    void renderParameterCombo(const char* label, int* current, const char* const* items, int items_count);
    void renderParameterToggle(const char* label, bool* value);
    void renderParameterColor(const char* label, float color[3]);

    // Profile operations
    void loadDefaultProfiles();
    void syncWorkingProfile();
    void applyWorkingProfile();
    void saveCurrentProfile();
    bool validateProfile(const PrintProfile& profile);

    // Search and filtering
    bool matchesSearchFilter(const std::string& text);
    void renderSearchBar();
};

} // namespace gui
} // namespace turbo_snail