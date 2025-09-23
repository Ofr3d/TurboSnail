/**
 * @file gcode_validator.hpp
 * @brief Comprehensive G-code validation and error checking system
 *
 * Provides production-grade G-code validation with syntax checking,
 * semantic analysis, and printer-specific validation.
 */

#pragma once

#include <string>
#include <vector>
#include <map>
#include "../core/geometry/geometry_types.hpp"
#include "../config/printers/printer_profile.hpp"

namespace turbo_snail {
namespace validation {

/**
 * @brief G-code validation parameters
 */
struct GCodeValidationParams {
    bool enable_syntax_validation = true;          // Validate G-code syntax
    bool enable_semantic_validation = true;         // Validate logical consistency
    bool enable_geometry_validation = true;         // Validate coordinate bounds
    bool enable_printer_specific_validation = true; // Validate printer compatibility

    // Physical limits
    double max_coordinate = 300.0;                 // Maximum coordinate value (mm)
    double max_temperature = 300.0;               // Maximum temperature (°C)
    double max_feed_rate = 200.0;                 // Maximum feed rate (mm/s)

    GCodeValidationParams() = default;
};

/**
 * @brief Detailed G-code validation result
 */
struct GCodeValidationResult {
    // Basic information
    std::string printer_name;
    std::string validation_timestamp;
    bool is_valid = false;
    size_t total_lines = 0;

    // Error categorization
    std::vector<std::string> errors;
    std::vector<std::string> warnings;
    std::vector<std::string> recommendations;

    // Error counts by type
    size_t syntax_errors = 0;
    size_t semantic_errors = 0;
    size_t geometry_errors = 0;
    size_t temperature_errors = 0;
    size_t printer_specific_errors = 0;

    // Command presence validation
    bool has_required_commands = false;
    bool has_movement = false;
    bool has_extrusion = false;
    bool has_temperature_control = false;
    bool has_proper_header = false;
    bool has_proper_footer = false;

    // Statistics
    size_t movement_commands = 0;
    size_t extrusion_commands = 0;
    size_t temperature_commands = 0;
    size_t retraction_commands = 0;
    size_t fan_commands = 0;
    size_t layer_change_commands = 0;

    // Performance metrics
    double quality_score = 0.0;                    // 0-100 quality score
    double estimated_print_time = 0.0;            // seconds
    double estimated_filament_usage = 0.0;        // mm

    // File information
    size_t file_size_bytes = 0;
    std::string gcode_generator_info;
    std::vector<std::string> print_settings;

    GCodeValidationResult() = default;
};

/**
 * @brief Production-grade G-code validator
 *
 * Provides comprehensive validation of G-code files including:
 * - Syntax validation
 * - Semantic analysis
 * - Geometry validation
 * - Printer-specific validation
 * - Performance analysis
 */
class GCodeValidator {
public:
    GCodeValidator() = default;
    ~GCodeValidator() = default;

    /**
     * @brief Validate G-code content against printer profile
     * @param gcode G-code content to validate
     * @param printer_profile Printer profile for validation
     * @param params Validation parameters
     * @return Detailed validation result
     */
    GCodeValidationResult validate_gcode(
        const std::string& gcode,
        const config::PrinterProfile& printer_profile,
        const GCodeValidationParams& params = GCodeValidationParams());

    /**
     * @brief Validate G-code file from disk
     * @param file_path Path to G-code file
     * @param printer_profile Printer profile for validation
     * @param params Validation parameters
     * @return Detailed validation result
     */
    GCodeValidationResult validate_gcode_file(
        const std::string& file_path,
        const config::PrinterProfile& printer_profile,
        const GCodeValidationParams& params = GCodeValidationParams());

    /**
     * @brief Quick validation (syntax only)
     * @param gcode G-code content to validate
     * @return True if syntax is valid, false otherwise
     */
    bool quick_validate(const std::string& gcode);

    /**
     * @brief Get validation report as formatted string
     * @param result Validation result
     * @return Formatted report string
     */
    std::string generate_validation_report(const GCodeValidationResult& result);

    /**
     * @brief Get validation statistics
     * @param result Validation result
     * @return Statistics summary
     */
    std::map<std::string, double> get_validation_statistics(const GCodeValidationResult& result);

    // Factory functions for common validation profiles
    static GCodeValidationParams create_strict_params();    // Production use
    static GCodeValidationParams create_relaxed_params();  // Development use
    static GCodeValidationParams create_production_params(); // Balanced

private:
    // Validation phases
    void validate_syntax(const std::vector<std::string>& lines, GCodeValidationResult& result);
    void validate_semantics(const std::vector<std::string>& lines, GCodeValidationResult& result);
    void validate_geometry(const std::vector<std::string>& lines,
                          const config::PrinterProfile& printer_profile,
                          GCodeValidationResult& result);
    void validate_printer_specific(const std::vector<std::string>& lines,
                                   const config::PrinterProfile& printer_profile,
                                   GCodeValidationResult& result);

    // Analysis functions
    void generate_validation_summary(GCodeValidationResult& result);

    // Utility functions
    std::string trim_line(const std::string& line);
    std::string extract_command_code(const std::string& line);
    bool is_valid_command_code(const std::string& command);
    bool is_movement_command(const std::string& line);
    bool is_extrusion_command(const std::string& line);
    geometry::Point3D parse_position(const std::string& line, const geometry::Point3D& current_pos);
    double parse_extrusion_amount(const std::string& line);
    double parse_temperature(const std::string& line);
};

/**
 * @brief G-code validation utilities
 */
namespace gcode_validation_utils {
    /**
     * @brief Extract print settings from G-code comments
     */
    std::map<std::string, std::string> extract_print_settings(const std::string& gcode);

    /**
     * @brief Estimate print time from G-code
     */
    double estimate_print_time(const std::string& gcode);

    /**
     * @brief Calculate filament usage from G-code
     */
    double calculate_filament_usage(const std::string& gcode, double filament_diameter = 1.75);

    /**
     * @brief Detect potential issues in G-code
     */
    std::vector<std::string> detect_potential_issues(const std::string& gcode);

    /**
     * @brief Optimize G-code for quality
     */
    std::string optimize_gcode_quality(const std::string& gcode);

    /**
     * @brief Check G-code compatibility with different firmwares
     */
    bool check_firmware_compatibility(const std::string& gcode, const std::string& firmware_type);

    /**
     * @brief Generate printer-specific recommendations
     */
    std::vector<std::string> generate_printer_recommendations(
        const GCodeValidationResult& result,
        const config::PrinterProfile& printer_profile);
}

} // namespace validation
} // namespace turbo_snail