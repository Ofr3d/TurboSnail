/**
 * @file professional_metrics_panel.cpp
 * @brief Professional Metrics Panel Implementation
 */

#include "professional_metrics_panel.hpp"
#include <iomanip>
#include <sstream>

namespace turbo_snail {
namespace gui {

ProfessionalMetricsPanel::ProfessionalMetricsPanel() {
    initialize();
}

void ProfessionalMetricsPanel::initialize() {
    m_currentMetrics = PrintMetrics();
    m_showDetailedBreakdown = false;
    m_showQualityAnalysis = true;
    m_showCostEstimate = true;
    m_currentTab = 0;
}

void ProfessionalMetricsPanel::render() {
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.0f, 10.0f));

    if (ImGui::Begin("📊 Print Metrics", nullptr,
                     ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar)) {

        ImGui::SetWindowSize(ImVec2(320, 600), ImGuiCond_FirstUseEver);

        // Tab bar for different metric categories
        const char* tab_names[] = {"Summary", "Time", "Material", "Quality", "Layers"};
        if (ImGui::BeginTabBar("MetricsTabs", ImGuiTabBarFlags_None)) {
            for (int i = 0; i < 5; i++) {
                if (ImGui::BeginTabItem(tab_names[i])) {
                    m_currentTab = i;
                    switch (i) {
                        case 0: renderSummaryTab(); break;
                        case 1: renderTimeAnalysisTab(); break;
                        case 2: renderMaterialTab(); break;
                        case 3: renderQualityTab(); break;
                        case 4: renderLayersTab(); break;
                    }
                    ImGui::EndTabItem();
                }
            }
            ImGui::EndTabBar();
        }
    }

    ImGui::End();
    ImGui::PopStyleVar();
}

void ProfessionalMetricsPanel::renderSummaryTab() {
    ImGui::Text("📋 Print Summary");
    ImGui::Separator();

    // Key metrics in cards
    renderMetricCard("Total Time", formatTime(m_currentMetrics.estimatedPrintTimeMinutes).c_str(),
                    "", ImVec4(0.2f, 0.8f, 0.2f, 1.0f));

    renderMetricCard("Filament", formatWeight(m_currentMetrics.filamentWeightGrams).c_str(),
                    "", ImVec4(0.8f, 0.2f, 0.2f, 1.0f));

    renderMetricCard("Layers", std::to_string(m_currentMetrics.totalLayers).c_str(),
                    "layers", ImVec4(0.2f, 0.2f, 0.8f, 1.0f));

    renderMetricCard("Cost", formatCost(m_currentMetrics.materialCost).c_str(),
                    "", ImVec4(0.8f, 0.8f, 0.2f, 1.0f));

    ImGui::Separator();
    ImGui::Text("📐 Model Information");
    ImGui::Separator();

    ImGui::Text("Triangles: %zu", m_currentMetrics.totalTriangles);
    ImGui::Text("Volume: %.2f cm³", m_currentMetrics.modelVolume);
    ImGui::Text("Size: %.1f × %.1f × %.1f mm",
               m_currentMetrics.boundingBox[0],
               m_currentMetrics.boundingBox[1],
               m_currentMetrics.boundingBox[2]);

    ImGui::Separator();
    ImGui::Text("⚙️ Current Settings");
    ImGui::Separator();

    // These would come from the current print profile
    ImGui::Text("Layer Height: %.2f mm", 0.2f); // TODO: Get from config
    ImGui::Text("Infill: %.0f%%", 20.0f); // TODO: Get from config
    ImGui::Text("Quality: Standard"); // TODO: Get from config
}

void ProfessionalMetricsPanel::renderTimeAnalysisTab() {
    ImGui::Text("⏱️ Time Analysis");
    ImGui::Separator();

    double totalHours = m_currentMetrics.estimatedPrintTimeHours;
    double totalMinutes = m_currentMetrics.estimatedPrintTimeMinutes;
    double layerTime = m_currentMetrics.estimatedLayerTime;

    ImGui::Text("Total Print Time: %s", formatTime(totalMinutes).c_str());
    ImGui::Text("Hours: %.1f h", totalHours);
    ImGui::Text("Minutes: %.0f m", fmod(totalMinutes, 60.0));

    ImGui::Separator();
    ImGui::Text("📊 Time Breakdown");

    // Estimated time by component (simplified)
    double outerWallTime = totalMinutes * 0.3; // 30% outer walls
    double innerWallTime = totalMinutes * 0.2; // 20% inner walls
    double infillTime = totalMinutes * 0.4;   // 40% infill
    double travelTime = totalMinutes * 0.1;  // 10% travel

    ImGui::Text("Outer Walls: %.0f min (%.0f%%)", outerWallTime, 30.0);
    renderProgressIndicator(0.3f, "Outer Walls");

    ImGui::Text("Inner Walls: %.0f min (%.0f%%)", innerWallTime, 20.0);
    renderProgressIndicator(0.2f, "Inner Walls");

    ImGui::Text("Infill: %.0f min (%.0f%%)", infillTime, 40.0);
    renderProgressIndicator(0.4f, "Infill");

    ImGui::Text("Travel: %.0f min (%.0f%%)", travelTime, 10.0);
    renderProgressIndicator(0.1f, "Travel");

    ImGui::Separator();
    ImGui::Text("🎯 Layer Information");
    ImGui::Text("Layers: %zu", m_currentMetrics.totalLayers);
    ImGui::Text("Avg. Layer Time: %.1f s", layerTime);
}

void ProfessionalMetricsPanel::renderMaterialTab() {
    ImGui::Text("🧵 Material Analysis");
    ImGui::Separator();

    renderMetricCard("Volume", formatWeight(m_currentMetrics.filamentVolumeCm3).c_str(),
                    "cm³", ImVec4(0.8f, 0.2f, 0.2f, 1.0f));

    renderMetricCard("Weight", formatWeight(m_currentMetrics.filamentWeightGrams).c_str(),
                    "g", ImVec4(0.2f, 0.8f, 0.2f, 1.0f));

    renderMetricCard("Length", formatLength(m_currentMetrics.filamentLengthMeters).c_str(),
                    "m", ImVec4(0.2f, 0.2f, 0.8f, 1.0f));

    renderMetricCard("Cost", formatCost(m_currentMetrics.materialCost).c_str(),
                    "", ImVec4(0.8f, 0.8f, 0.2f, 1.0f));

    ImGui::Separator();
    renderCostBreakdown();

    ImGui::Separator();
    ImGui::Text("📊 Material Efficiency");
    float efficiency = 85.0f; // TODO: Calculate actual efficiency
    ImGui::Text("Efficiency: %.1f%%", efficiency);
    renderProgressIndicator(efficiency / 100.0f, "Material Usage");
}

void ProfessionalMetricsPanel::renderQualityTab() {
    ImGui::Text("🎯 Quality Analysis");
    ImGui::Separator();

    double surfaceQuality = m_currentMetrics.surfaceQualityScore * 100.0;
    double structuralQuality = m_currentMetrics.structuralIntegrityScore * 100.0;
    double printability = m_currentMetrics.printabilityScore * 100.0;

    ImGui::Text("Surface Quality: %.1f%%", surfaceQuality);
    renderProgressIndicator(surfaceQuality / 100.0f, "Surface Quality");

    ImGui::Text("Structural Integrity: %.1f%%", structuralQuality);
    renderProgressIndicator(structuralQuality / 100.0f, "Structural Integrity");

    ImGui::Text("Printability Score: %.1f%%", printability);
    renderProgressIndicator(printability / 100.0f, "Printability");

    ImGui::Separator();
    ImGui::Text("⚠️ Quality Warnings");

    if (m_currentMetrics.qualityWarnings.empty()) {
        ImGui::TextColored(ImVec4(0.2f, 0.8f, 0.2f, 1.0f), "✓ No quality issues detected");
    } else {
        for (const auto& warning : m_currentMetrics.qualityWarnings) {
            renderQualityWarning(warning);
        }
    }

    ImGui::Separator();
    ImGui::Text("💡 Recommendations");

    if (m_currentMetrics.recommendations.empty()) {
        ImGui::TextColored(ImVec4(0.2f, 0.8f, 0.2f, 1.0f), "✓ Optimal settings detected");
    } else {
        for (const auto& recommendation : m_currentMetrics.recommendations) {
            ImGui::BulletText("%s", recommendation.c_str());
        }
    }
}

void ProfessionalMetricsPanel::renderLayersTab() {
    ImGui::Text("📚 Layer-by-Layer Analysis");
    ImGui::Separator();

    ImGui::Text("Total Layers: %zu", m_currentMetrics.totalLayers);

    if (m_currentMetrics.totalLayers > 0) {
        ImGui::Text("Layer Height: %.2f mm",
                   m_currentMetrics.boundingBox[2] / m_currentMetrics.totalLayers);

        // Layer selector
        static int selected_layer = 0;
        if (ImGui::SliderInt("Select Layer", &selected_layer, 0, (int)m_currentMetrics.totalLayers - 1)) {
            m_selectedLayer = selected_layer;
        }

        ImGui::Separator();
        ImGui::Text("📊 Layer %zu Details", m_selectedLayer);

        // Show detailed layer info if available
        if (m_selectedLayer < m_layerAnalysis.size()) {
            const auto& layer = m_layerAnalysis[m_selectedLayer];
            ImGui::Text("Height: %.2f mm", layer.layerHeight);
            ImGui::Text("Print Time: %.1f s", layer.printTime);
            ImGui::Text("Filament: %.2f mm", layer.filamentUsed);
            ImGui::Text("Quality: %s", layer.qualityAssessment.c_str());
        } else {
            ImGui::Text("Select a layer to see details");
        }
    }
}

void ProfessionalMetricsPanel::renderMetricCard(const char* title, const char* value, const char* unit, const ImVec4& color) {
    ImVec2 cardSize = ImVec2(280, 60);

    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.1f, 0.1f, 0.1f, 0.8f));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 5.0f);

    if (ImGui::BeginChild(title, cardSize, true)) {
        ImGui::TextColored(color, "%s", title);
        ImGui::SameLine();
        ImGui::SetCursorPosX(cardSize.x - 100);
        ImGui::Text("%s %s", value, unit);
    }
    ImGui::EndChild();
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();
}

void ProfessionalMetricsPanel::renderProgressIndicator(float progress, const char* label) {
    ImGui::ProgressBar(progress, ImVec2(-1, 20), "");
    ImGui::SameLine();
    ImGui::Text("%.0f%%", progress * 100.0f);
}

void ProfessionalMetricsPanel::renderQualityWarning(const std::string& warning) {
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.7f, 0.2f, 1.0f));
    ImGui::BulletText("%s", warning.c_str());
    ImGui::PopStyleColor();
}

void ProfessionalMetricsPanel::renderCostBreakdown() {
    ImGui::Text("💰 Cost Breakdown");

    double materialCost = m_currentMetrics.materialCost;
    double electricityCost = materialCost * 0.1; // 10% of material cost
    double machineCost = materialCost * 0.05;   // 5% of material cost
    double totalCost = materialCost + electricityCost + machineCost;

    ImGui::Text("Material: %s", formatCost(materialCost).c_str());
    ImGui::Text("Electricity: %s", formatCost(electricityCost).c_str());
    ImGui::Text("Machine Wear: %s", formatCost(machineCost).c_str());
    ImGui::Separator();
    ImGui::Text("Total Cost: %s", formatCost(totalCost).c_str());
}

void ProfessionalMetricsPanel::updateMetrics(const PrintMetrics& metrics) {
    m_currentMetrics = metrics;
}

void ProfessionalMetricsPanel::updateModelInfo(size_t triangles, double volume, const double* bounds) {
    m_currentMetrics.totalTriangles = triangles;
    m_currentMetrics.modelVolume = volume;
    for (int i = 0; i < 3; i++) {
        m_currentMetrics.boundingBox[i] = bounds[i];
    }
}

void ProfessionalMetricsPanel::updatePrintEstimates(double printTime, double filamentUsed, size_t layers) {
    m_currentMetrics.estimatedPrintTimeMinutes = printTime;
    m_currentMetrics.estimatedPrintTimeHours = printTime / 60.0;
    m_currentMetrics.totalLayers = layers;
    m_currentMetrics.filamentVolumeCm3 = filamentUsed;
    m_currentMetrics.filamentWeightGrams = filamentUsed * m_filamentDensity;
    m_currentMetrics.filamentLengthMeters = (filamentUsed * 1000) / (3.14159 * 0.87 * 0.87); // 1.75mm diameter
    m_currentMetrics.materialCost = m_currentMetrics.filamentWeightGrams * m_filamentCostPerKg / 1000.0;
    m_currentMetrics.estimatedLayerTime = printTime * 60.0 / layers; // seconds per layer
}

void ProfessionalMetricsPanel::updateQualityAnalysis(double qualityScore, const std::vector<std::string>& warnings) {
    m_currentMetrics.printabilityScore = qualityScore;
    m_currentMetrics.qualityWarnings = warnings;
}

void ProfessionalMetricsPanel::addLayerAnalysis(const LayerAnalysis& analysis) {
    m_layerAnalysis.push_back(analysis);
}

void ProfessionalMetricsPanel::clearLayerAnalysis() {
    m_layerAnalysis.clear();
}

std::string ProfessionalMetricsPanel::formatTime(double minutes) {
    if (minutes < 60) {
        return std::to_string((int)minutes) + " min";
    } else {
        int hours = (int)(minutes / 60);
        int mins = (int)fmod(minutes, 60);
        return std::to_string(hours) + "h " + std::to_string(mins) + "m";
    }
}

std::string ProfessionalMetricsPanel::formatWeight(double grams) {
    if (grams < 1000) {
        std::stringstream ss;
        ss << std::fixed << std::setprecision(1) << grams;
        return ss.str() + " g";
    } else {
        std::stringstream ss;
        ss << std::fixed << std::setprecision(2) << (grams / 1000.0);
        return ss.str() + " kg";
    }
}

std::string ProfessionalMetricsPanel::formatLength(double meters) {
    if (meters < 1) {
        std::stringstream ss;
        ss << std::fixed << std::setprecision(1) << (meters * 100);
        return ss.str() + " cm";
    } else {
        std::stringstream ss;
        ss << std::fixed << std::setprecision(2) << meters;
        return ss.str() + " m";
    }
}

std::string ProfessionalMetricsPanel::formatCost(double dollars) {
    std::stringstream ss;
    ss << "$" << std::fixed << std::setprecision(2) << dollars;
    return ss.str();
}

} // namespace gui
} // namespace turbo_snail