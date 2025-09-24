/**
 * @file professional_metrics_panel.hpp
 * @brief Professional Metrics and Analysis Panel
 *
 * Advanced metrics panel matching OrcaSlicer/PrusaSlicer standards:
 * - Print time estimation
 * - Material usage analysis
 * - Quality assessment
 * - Cost calculation
 * - Layer-by-layer breakdown
 */

#pragma once

#include <imgui.h>
#include <string>
#include <vector>
#include <memory>

namespace turbo_snail {
namespace gui {

struct PrintMetrics {
    // Time estimates
    double estimatedPrintTimeHours = 0.0;
    double estimatedPrintTimeMinutes = 0.0;
    double estimatedLayerTime = 0.0;

    // Material usage
    double filamentLengthMeters = 0.0;
    double filamentWeightGrams = 0.0;
    double filamentVolumeCm3 = 0.0;
    double materialCost = 0.0;

    // Print statistics
    size_t totalLayers = 0;
    size_t totalTriangles = 0;
    double modelVolume = 0.0;
    double boundingBox[3] = {0.0, 0.0, 0.0};

    // Quality metrics
    double surfaceQualityScore = 0.0;
    double structuralIntegrityScore = 0.0;
    double printabilityScore = 0.0;
    std::vector<std::string> qualityWarnings;
    std::vector<std::string> recommendations;
};

struct LayerAnalysis {
    size_t layerNumber = 0;
    double layerHeight = 0.0;
    double printTime = 0.0;
    double filamentUsed = 0.0;
    std::string qualityAssessment;
};

class ProfessionalMetricsPanel {
public:
    ProfessionalMetricsPanel();
    ~ProfessionalMetricsPanel() = default;

    // Initialize panel
    void initialize();

    // Main render function
    void render();

    // Data update methods
    void updateMetrics(const PrintMetrics& metrics);
    void updateModelInfo(size_t triangles, double volume, const double* bounds);
    void updatePrintEstimates(double printTime, double filamentUsed, size_t layers);
    void updateQualityAnalysis(double qualityScore, const std::vector<std::string>& warnings);

    // Layer analysis
    void addLayerAnalysis(const LayerAnalysis& analysis);
    void clearLayerAnalysis();

private:
    PrintMetrics m_currentMetrics;
    std::vector<LayerAnalysis> m_layerAnalysis;

    // UI state
    bool m_showDetailedBreakdown = false;
    bool m_showQualityAnalysis = true;
    bool m_showCostEstimate = true;
    int m_currentTab = 0;
    size_t m_selectedLayer = 0;

    // Configuration
    double m_filamentCostPerKg = 25.0; // $25 per kg
    double m_filamentDensity = 1.24; // PLA density g/cm³

    // Render methods
    void renderSummaryTab();
    void renderTimeAnalysisTab();
    void renderMaterialTab();
    void renderQualityTab();
    void renderLayersTab();

    // Helper methods
    void renderMetricCard(const char* title, const char* value, const char* unit, const ImVec4& color);
    void renderProgressIndicator(float progress, const char* label);
    void renderQualityWarning(const std::string& warning);
    void renderCostBreakdown();

    // Formatting helpers
    std::string formatTime(double minutes);
    std::string formatWeight(double grams);
    std::string formatLength(double meters);
    std::string formatCost(double dollars);
};

} // namespace gui
} // namespace turbo_snail