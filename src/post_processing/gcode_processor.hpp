#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include <functional>
#include <memory>
#include <chrono>
#include "../parameters/print_parameters.hpp"

namespace mako {
namespace post_processing {

/**
 * @brief G-code command representation
 */
struct GCodeCommand {
    std::string command;                // Full command (e.g., "G1 X10 Y20 E0.5")
    std::string type;                   // Command type (G, M, T, etc.)
    int code;                          // Command code (1, 28, 104, etc.)
    std::unordered_map<char, double> parameters; // Parameters (X:10, Y:20, E:0.5)
    std::string comment;               // Inline comment
    int line_number;                   // Original line number
    
    // Parsing helpers
    bool hasParameter(char param) const;
    double getParameter(char param, double default_value = 0.0) const;
    void setParameter(char param, double value);
};

/**
 * @brief Print time estimation data
 */
struct TimeEstimate {
    double total_time = 0.0;           // seconds - Total estimated print time
    double layer_time = 0.0;           // seconds - Current layer time
    double travel_time = 0.0;          // seconds - Non-printing moves
    double extrusion_time = 0.0;       // seconds - Actual printing time
    double heating_time = 0.0;         // seconds - Temperature changes
    double retraction_time = 0.0;      // seconds - Retraction/unretraction
    
    // Advanced timing
    std::vector<double> layer_times;   // Per-layer time estimates
    double acceleration_time = 0.0;    // Time spent accelerating/decelerating
    double jerk_limited_time = 0.0;    // Time limited by jerk settings
};

/**
 * @brief Material usage calculation
 */
struct MaterialUsage {
    double volume_mm3 = 0.0;           // mm³ - Total filament volume
    double length_mm = 0.0;            // mm - Total filament length
    double weight_g = 0.0;             // g - Total filament weight
    double cost = 0.0;                 // Cost based on material prices
    
    // Per-extruder breakdown
    std::unordered_map<int, double> extruder_volumes;
    std::unordered_map<int, double> extruder_lengths;
    std::unordered_map<int, double> extruder_weights;
    
    // Material breakdown
    std::unordered_map<std::string, double> material_volumes;
    std::unordered_map<std::string, double> material_costs;
    
    // Usage statistics
    double support_volume = 0.0;       // mm³ - Support material volume
    double infill_volume = 0.0;        // mm³ - Infill volume
    double perimeter_volume = 0.0;     // mm³ - Perimeter volume
    double purge_volume = 0.0;         // mm³ - Waste/purge volume
};

/**
 * @brief Print quality analysis
 */
struct QualityAnalysis {
    // Speed analysis
    double avg_print_speed = 0.0;      // mm/s - Average printing speed
    double max_print_speed = 0.0;      // mm/s - Maximum speed reached
    std::vector<double> speed_profile; // Speed over time
    
    // Layer analysis
    int total_layers = 0;
    double avg_layer_height = 0.0;     // mm
    std::vector<double> layer_heights; // Per-layer heights
    
    // Feature analysis
    int retraction_count = 0;          // Number of retractions
    double total_travel_distance = 0.0; // mm - Total travel moves
    int tool_changes = 0;              // Number of tool changes
    
    // Quality indicators
    bool has_bridging = false;
    bool has_overhangs = false;
    bool has_supports = false;
    double complexity_score = 0.0;     // 0.0-1.0 complexity rating
};

/**
 * @brief G-code modification operation
 */
struct ModificationOperation {
    std::string operation_name;
    std::string description;
    std::function<std::string(const std::string&)> modify_function;
    bool enabled = true;
    int priority = 0;                  // Lower values execute first
};

/**
 * @brief Advanced G-code processor and analyzer
 */
class GCodeProcessor {
private:
    mako::parameters::PostProcessingParameters params_;
    
    // Analysis results
    TimeEstimate time_estimate_;
    MaterialUsage material_usage_;
    QualityAnalysis quality_analysis_;
    
    // Modification operations
    std::vector<ModificationOperation> modifications_;
    
    // Parsing state
    struct PrinterState {
        double x = 0.0, y = 0.0, z = 0.0, e = 0.0;
        double speed = 1500.0;         // mm/min
        double acceleration = 1000.0;   // mm/s²
        double jerk = 8.0;             // mm/s
        std::vector<double> temperatures;
        bool absolute_positioning = true;
        bool absolute_extrusion = false;
        int current_extruder = 0;
    };
    
    PrinterState current_state_;
    
public:
    explicit GCodeProcessor(const mako::parameters::PostProcessingParameters& params);
    
    /**
     * @brief Process and analyze G-code file
     */
    bool processGCodeFile(const std::string& input_path, const std::string& output_path = "");
    
    /**
     * @brief Process G-code from string
     */
    std::string processGCode(const std::string& gcode_content);
    
    /**
     * @brief Parse G-code command from string
     */
    GCodeCommand parseCommand(const std::string& line, int line_number = 0);
    
    /**
     * @brief Estimate print time with advanced physics simulation
     */
    TimeEstimate estimatePrintTime(const std::string& gcode_content);
    
    /**
     * @brief Calculate material usage and costs
     */
    MaterialUsage calculateMaterialUsage(
        const std::string& gcode_content,
        const std::unordered_map<std::string, double>& material_densities,
        const std::unordered_map<std::string, double>& material_costs
    );
    
    /**
     * @brief Analyze print quality indicators
     */
    QualityAnalysis analyzePrintQuality(const std::string& gcode_content);
    
    /**
     * @brief Add G-code modification operation
     */
    void addModification(const ModificationOperation& operation);
    
    /**
     * @brief Built-in modification operations
     */
    void addFindReplaceModification(const std::string& find, const std::string& replace);
    void addTemperatureAdjustment(int extruder, double offset);
    void addSpeedMultiplier(double multiplier);
    void addFlowRateAdjustment(double multiplier);
    void addLayerChangeScript(const std::string& script);
    void addRetractOptimization();
    void addArcWelder();  // Convert line segments to arcs where possible
    
    /**
     * @brief Advanced time estimation with acceleration/jerk modeling
     */
    struct MotionProfile {
        double distance;               // mm
        double max_speed;             // mm/s
        double acceleration;          // mm/s²
        double jerk;                  // mm/s
        double time_accelerating;     // s
        double time_constant_speed;   // s
        double time_decelerating;     // s
        double total_time;            // s
    };
    
    MotionProfile calculateMotionProfile(
        double distance,
        double start_speed,
        double end_speed,
        double max_speed,
        double acceleration,
        double jerk
    );
    
    /**
     * @brief Generate print statistics report
     */
    struct PrintStatistics {
        TimeEstimate time_estimate;
        MaterialUsage material_usage;
        QualityAnalysis quality_analysis;
        std::string summary_text;
        std::vector<std::string> warnings;
        std::vector<std::string> recommendations;
    };
    
    PrintStatistics generateStatisticsReport(const std::string& gcode_content);
    
    /**
     * @brief Validate G-code for common issues
     */
    struct ValidationResult {
        bool is_valid = true;
        std::vector<std::string> errors;
        std::vector<std::string> warnings;
        std::vector<std::string> suggestions;
    };
    
    ValidationResult validateGCode(const std::string& gcode_content);
    
    /**
     * @brief Advanced G-code optimization
     */
    std::string optimizeGCode(const std::string& gcode_content);
    
    /**
     * @brief Environmental impact calculation
     */
    struct EnvironmentalImpact {
        double energy_consumption = 0.0;   // kWh - Total energy usage
        double carbon_footprint = 0.0;     // kg CO2 equivalent
        double material_waste = 0.0;       // % material waste
        bool recyclable_materials = true;
        std::vector<std::string> eco_recommendations;
    };
    
    EnvironmentalImpact calculateEnvironmentalImpact(
        const MaterialUsage& usage,
        double print_time_hours,
        const std::unordered_map<std::string, double>& material_carbon_factors
    );
    
    // Getters for analysis results
    const TimeEstimate& getTimeEstimate() const { return time_estimate_; }
    const MaterialUsage& getMaterialUsage() const { return material_usage_; }
    const QualityAnalysis& getQualityAnalysis() const { return quality_analysis_; }
    
private:
    // Parsing helpers
    void updatePrinterState(const GCodeCommand& command);
    double calculateMoveTime(double distance, double speed, double acceleration, double jerk);
    double calculateExtrusionVolume(double extrusion_length, double filament_diameter = 1.75);
    
    // Analysis helpers
    bool isExtrusionMove(const GCodeCommand& command);
    bool isTravelMove(const GCodeCommand& command);
    double calculateMoveDistance(const GCodeCommand& command);
    double calculateExtrusionLength(const GCodeCommand& command);
    
    // Optimization helpers
    std::vector<GCodeCommand> optimizeRetractions(const std::vector<GCodeCommand>& commands);
    std::vector<GCodeCommand> convertToArcs(const std::vector<GCodeCommand>& commands);
    std::vector<GCodeCommand> optimizeTemperatureChanges(const std::vector<GCodeCommand>& commands);
    
    // Validation helpers
    bool validateTemperatures(const std::vector<GCodeCommand>& commands);
    bool validateSpeeds(const std::vector<GCodeCommand>& commands);
    bool validateCoordinates(const std::vector<GCodeCommand>& commands);
};

/**
 * @brief OctoPrint integration for seamless printing
 */
class OctoPrintIntegration {
private:
    std::string api_key_;
    std::string host_url_;
    
public:
    OctoPrintIntegration(const std::string& api_key, const std::string& host_url);
    
    /**
     * @brief Upload G-code file to OctoPrint
     */
    bool uploadFile(const std::string& file_path, const std::string& filename = "");
    
    /**
     * @brief Start print job
     */
    bool startPrint(const std::string& filename);
    
    /**
     * @brief Get printer status
     */
    struct PrinterStatus {
        bool online = false;
        std::string state;
        double hotend_temp = 0.0;
        double bed_temp = 0.0;
        double progress = 0.0;
        int estimated_time_remaining = 0; // seconds
    };
    
    PrinterStatus getPrinterStatus();
    
    /**
     * @brief Send custom G-code command
     */
    bool sendCommand(const std::string& command);
    
    /**
     * @brief Get job history
     */
    struct JobInfo {
        std::string filename;
        std::chrono::system_clock::time_point start_time;
        std::chrono::system_clock::time_point end_time;
        bool success;
        double print_time; // seconds
    };
    
    std::vector<JobInfo> getJobHistory(int limit = 10);
    
private:
    std::string makeAPIRequest(const std::string& endpoint, const std::string& method = "GET", const std::string& data = "");
};

} // namespace post_processing
} // namespace mako