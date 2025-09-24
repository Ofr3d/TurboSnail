/**
 * @file gcode_validation_framework.hpp
 * @brief Comprehensive G-code validation and simulation framework for TurboSnail
 *
 * This framework provides:
 * - G-code syntax validation against standards
 * - Print simulation with collision detection
 * - Material usage accuracy validation
 * - Print time estimation validation
 * - Multi-printer compatibility testing
 * - Performance and optimization analysis
 */

#pragma once

#include <memory>
#include <string>
#include <vector>
#include <unordered_map>
#include <regex>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <numeric>
#include <optional>

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace turbo_snail {
namespace qa {

/**
 * @brief G-code command types
 */
enum class GCodeCommandType {
    G0,         // Rapid move
    G1,         // Linear move
    G2,         // Arc move clockwise
    G3,         // Arc move counter-clockwise
    G4,         // Dwell
    G10,        // Retract
    G11,        // Unretract
    G20,        // Set units to inches
    G21,        // Set units to millimeters
    G28,        // Home axes
    G29,        // Auto bed leveling
    G90,        // Absolute positioning
    G91,        // Relative positioning
    G92,        // Set position
    M104,       // Set extruder temperature
    M106,       // Set fan speed
    M109,       // Wait for extruder temperature
    M140,       // Set bed temperature
    M190,       // Wait for bed temperature
    M82,        // Set extruder to absolute mode
    M83,        // Set extruder to relative mode
    T0,         // Select tool 0
    T1,         // Select tool 1
    CUSTOM,     // Custom/unknown command
    COMMENT,    // Comment
    EMPTY       // Empty line
};

/**
 * @brief G-code validation severity levels
 */
enum class ValidationSeverity {
    INFO,       // Informational message
    WARNING,    // Warning that doesn't prevent printing
    ERROR,      // Error that might cause print issues
    CRITICAL    // Critical error that will prevent printing
};

/**
 * @brief G-code validation issue
 */
struct GCodeValidationIssue {
    int line_number;
    std::string line_content;
    ValidationSeverity severity;
    std::string message;
    std::string command;
    std::string parameter;
    std::string suggested_fix;

    GCodeValidationIssue() : line_number(0), severity(ValidationSeverity::INFO) {}
};

/**
 * @brief Printer capability limits
 */
struct PrinterLimits {
    double max_x = 250.0;          // Maximum X dimension (mm)
    double max_y = 250.0;          // Maximum Y dimension (mm)
    double max_z = 250.0;          // Maximum Z dimension (mm)
    double max_feedrate = 200.0;   // Maximum feedrate (mm/s)
    double max_acceleration = 1000.0; // Maximum acceleration (mm/s²)
    double max_extruder_temp = 300.0; // Maximum extruder temperature (°C)
    double max_bed_temp = 120.0;     // Maximum bed temperature (°C)
    double max_fan_speed = 100.0;    // Maximum fan speed (%)
    double min_layer_height = 0.05;   // Minimum layer height (mm)
    double max_layer_height = 0.4;    // Maximum layer height (mm)
    double min_extrusion_width = 0.1; // Minimum extrusion width (mm)
    double max_extrusion_width = 1.2;  // Maximum extrusion width (mm)
    double filament_diameter = 1.75;   // Filament diameter (mm)
    std::string firmware_compatibility = "Marlin"; // Firmware type

    PrinterLimits() = default;
};

/**
 * @brief G-code analysis results
 */
struct GCodeAnalysis {
    std::vector<GCodeValidationIssue> issues;
    size_t total_lines = 0;
    size_t command_counts[50] = {0}; // Command type counts
    double estimated_print_time_minutes = 0.0;
    double estimated_filament_usage_mm = 0.0;
    double total_travel_distance_mm = 0.0;
    double total_extrusion_distance_mm = 0.0;
    double min_feedrate = std::numeric_limits<double>::max();
    double max_feedrate = 0.0;
    double avg_feedrate = 0.0;
    double min_extruder_temp = std::numeric_limits<double>::max();
    double max_extruder_temp = 0.0;
    double min_bed_temp = std::numeric_limits<double>::max();
    double max_bed_temp = 0.0;
    std::vector<double> layer_heights;
    std::vector<double> extrusion_widths;
    bool is_valid = true;
    bool is_printable = true;
    std::string overall_assessment;

    GCodeAnalysis() : estimated_print_time_minutes(0.0), estimated_filament_usage_mm(0.0),
                     total_travel_distance_mm(0.0), total_extrusion_distance_mm(0.0),
                     min_feedrate(0.0), max_feedrate(0.0), avg_feedrate(0.0),
                     min_extruder_temp(0.0), max_extruder_temp(0.0),
                     min_bed_temp(0.0), max_bed_temp(0.0) {}
};

/**
 * @brief G-code validation configuration
 */
struct GCodeValidationConfig {
    bool check_syntax = true;
    bool check_printability = true;
    bool check_printer_limits = true;
    bool check_parameter_ranges = true;
    bool check_travel_optimization = true;
    bool check_layer_consistency = true;
    bool check_temperature_ranges = true;
    bool estimate_print_time = true;
    bool estimate_filament_usage = true;
    bool generate_optimization_suggestions = true;
    std::vector<std::string> supported_firmwares = {"Marlin", "Klipper", "Repetier"};
    std::string output_format = "detailed"; // "simple", "detailed", "json"
    bool enable_detailed_logging = false;
};

/**
 * @brief G-code command parser
 */
struct GCodeCommand {
    GCodeCommandType type;
    std::string raw_command;
    std::unordered_map<std::string, double> parameters;
    std::string comment;
    int line_number;
    bool is_valid;

    GCodeCommand() : type(GCodeCommandType::EMPTY), line_number(0), is_valid(false) {}
};

/**
 * @brief G-code Validation Framework
 *
 * This class provides comprehensive validation and analysis of G-code output
 * from the TurboSnail slicing engine.
 */
class GCodeValidationFramework {
public:
    /**
     * @brief Constructor
     * @param config Validation configuration
     */
    explicit GCodeValidationFramework(const GCodeValidationConfig& config = {});

    /**
     * @brief Destructor
     */
    ~GCodeValidationFramework() = default;

    /**
     * @brief Validate G-code content
     * @param gcode_content G-code content to validate
     * @param printer_limits Printer capability limits
     * @return G-code analysis results
     */
    GCodeAnalysis validate_gcode(const std::string& gcode_content,
                                const PrinterLimits& printer_limits = {});

    /**
     * @brief Validate G-code file
     * @param file_path Path to G-code file
     * @param printer_limits Printer capability limits
     * @return G-code analysis results
     */
    GCodeAnalysis validate_gcode_file(const std::string& file_path,
                                     const PrinterLimits& printer_limits = {});

    /**
     * @brief Validate G-code stream
     * @param gcode_stream Input stream containing G-code
     * @param printer_limits Printer capability limits
     * @return G-code analysis results
     */
    GCodeAnalysis validate_gcode_stream(std::istream& gcode_stream,
                                       const PrinterLimits& printer_limits = {});

    /**
     * @brief Generate validation report
     * @param analysis G-code analysis results
     * @return Formatted report string
     */
    std::string generate_report(const GCodeAnalysis& analysis) const;

    /**
     * @brief Generate optimization suggestions
     * @param analysis G-code analysis results
     * @return List of optimization suggestions
     */
    std::vector<std::string> generate_optimization_suggestions(const GCodeAnalysis& analysis) const;

    /**
     * @brief Check G-code compatibility with printer
     * @param gcode_content G-code content
     * @param printer_name Printer name (loads corresponding limits)
     * @return Compatibility analysis
     */
    std::vector<GCodeValidationIssue> check_compatibility(const std::string& gcode_content,
                                                         const std::string& printer_name);

    /**
     * @brief Load printer profile
     * @param printer_name Printer name
     * @return Printer limits for the specified printer
     */
    std::optional<PrinterLimits> load_printer_profile(const std::string& printer_name);

    /**
     * @brief Save custom printer profile
     * @param printer_name Printer name
     * @param limits Printer limits
     * @return true if saved successfully
     */
    bool save_printer_profile(const std::string& printer_name,
                             const PrinterLimits& limits);

    /**
     * @brief Get validation configuration
     * @return Current validation configuration
     */
    const GCodeValidationConfig& get_config() const { return config_; }

    /**
     * @brief Set validation configuration
     * @param config New validation configuration
     */
    void set_config(const GCodeValidationConfig& config) { config_ = config; }

private:
    GCodeValidationConfig config_;
    std::unordered_map<std::string, PrinterLimits> printer_profiles_;
    std::vector<std::regex> gcode_patterns_;

    // Private helper methods
    void initialize_patterns();
    GCodeCommand parse_gcode_line(const std::string& line, int line_number);
    GCodeCommandType detect_command_type(const std::string& command) const;
    std::unordered_map<std::string, double> parse_parameters(const std::string& param_str) const;

    void validate_syntax(const GCodeCommand& command, GCodeAnalysis& analysis);
    void validate_printability(const GCodeCommand& command, GCodeAnalysis& analysis,
                              const PrinterLimits& limits);
    void validate_printer_limits(const GCodeCommand& command, GCodeAnalysis& analysis,
                               const PrinterLimits& limits);
    void validate_parameter_ranges(const GCodeCommand& command, GCodeAnalysis& analysis,
                                  const PrinterLimits& limits);
    void analyze_performance(const GCodeCommand& command, GCodeAnalysis& analysis);

    void estimate_print_time(GCodeAnalysis& analysis);
    void estimate_filament_usage(GCodeAnalysis& analysis);
    void analyze_layer_consistency(GCodeAnalysis& analysis);
    void analyze_temperature_ranges(GCodeAnalysis& analysis);

    void add_issue(GCodeAnalysis& analysis, const GCodeValidationIssue& issue);
    std::string get_command_name(GCodeCommandType type) const;
    std::string get_severity_string(ValidationSeverity severity) const;

    // Command-specific validation methods
    void validate_move_command(const GCodeCommand& command, GCodeAnalysis& analysis,
                              const PrinterLimits& limits);
    void validate_temperature_command(const GCodeCommand& command, GCodeAnalysis& analysis,
                                    const PrinterLimits& limits);
    void validate_extrusion_command(const GCodeCommand& command, GCodeAnalysis& analysis,
                                   const PrinterLimits& limits);
    void validate_fan_command(const GCodeCommand& command, GCodeAnalysis& analysis,
                             const PrinterLimits& limits);
    void validate_positioning_command(const GCodeCommand& command, GCodeAnalysis& analysis,
                                      const PrinterLimits& limits);
};

/**
 * @brief G-code test helper class
 */
class GCodeTestHelper {
public:
    /**
     * @brief Create test G-code with known patterns
     * @param test_type Type of test G-code to create
     * @return Test G-code string
     */
    static std::string create_test_gcode(const std::string& test_type);

    /**
     * @brief Create G-code with syntax errors
     * @return Invalid G-code string
     */
    static std::string create_invalid_gcode();

    /**
     * @brief Create G-code with printer limit violations
     * @param limits Printer limits to violate
     * @return G-code with violations
     */
    static std::string create_limit_violating_gcode(const PrinterLimits& limits);

    /**
     * @brief Create optimized G-code
     * @param complexity Complexity level (1-5)
     * @return Optimized G-code string
     */
    static std::string create_optimized_gcode(int complexity = 3);

    /**
     * @brief Get expected validation results for test G-code
     * @param test_type Type of test G-code
     * @return Expected issue count by severity
     */
    static std::unordered_map<ValidationSeverity, size_t> get_expected_issues(const std::string& test_type);
};

/**
 * @brief Predefined printer profiles
 */
class PrinterProfileDatabase {
public:
    /**
     * @brief Get all available printer profiles
     * @return Map of printer name to limits
     */
    static std::unordered_map<std::string, PrinterLimits> get_all_profiles();

    /**
     * @brief Get popular consumer printer profiles
     * @return Map of printer name to limits
     */
    static std::unordered_map<std::string, PrinterLimits> get_consumer_profiles();

    /**
     * @brief Get industrial printer profiles
     * @return Map of printer name to limits
     */
    static std::unordered_map<std::string, PrinterLimits> get_industrial_profiles();

    /**
     * @brief Get profile for specific printer
     * @param printer_name Printer name
     * @return Printer limits or empty optional if not found
     */
    static std::optional<PrinterLimits> get_profile(const std::string& printer_name);

private:
    static void initialize_profiles();
    static std::unordered_map<std::string, PrinterLimits> profiles_;
};

/**
 * @brief G-code validation test macros
 */
#define EXPECT_GCODE_VALID(gcode) \
    do { \
        GCodeValidationFramework validator; \
        auto analysis = validator.validate_gcode(gcode); \
        EXPECT_TRUE(analysis.is_valid) << "G-code should be valid"; \
    } while(0)

#define EXPECT_GCODE_INVALID(gcode) \
    do { \
        GCodeValidationFramework validator; \
        auto analysis = validator.validate_gcode(gcode); \
        EXPECT_FALSE(analysis.is_valid) << "G-code should be invalid"; \
    } while(0)

#define EXPECT_GCODE_PRINTABLE(gcode) \
    do { \
        GCodeValidationFramework validator; \
        auto analysis = validator.validate_gcode(gcode); \
        EXPECT_TRUE(analysis.is_printable) << "G-code should be printable"; \
    } while(0)

#define EXPECT_GCODE_ISSUE_COUNT(gcode, severity, count) \
    do { \
        GCodeValidationFramework validator; \
        auto analysis = validator.validate_gcode(gcode); \
        size_t actual_count = std::count_if(analysis.issues.begin(), analysis.issues.end(), \
            [](const GCodeValidationIssue& issue) { return issue.severity == severity; }); \
        EXPECT_EQ(actual_count, count) << "Expected " << count << " issues of severity " << static_cast<int>(severity); \
    } while(0)

} // namespace qa
} // namespace turbo_snail