/**
 * @file settings_validator.hpp
 * @brief Comprehensive settings validation system with physics checks
 *
 * This module implements industrial-grade parameter validation including:
 * - Physics-based constraints (thermal, mechanical, fluid dynamics)
 * - Geometric compatibility checks
 * - Performance and safety limits
 * - Printer capability validation
 * - Material property verification
 */

#ifndef SETTINGS_VALIDATOR_HPP
#define SETTINGS_VALIDATOR_HPP

#include "../gcode/print_config.hpp"
#include "../materials/material_profile.hpp"
#include "../printers/printer_profile.hpp"
#include "../../utils/logging.hpp"
#include "../../utils/error_handling.hpp"
#include <vector>
#include <string>
#include <memory>
#include <unordered_map>
#include <functional>

namespace turbo_snail {
namespace config {
namespace validation {

/**
 * @brief Validation severity levels
 */
enum class ValidationSeverity {
    INFO,           // Informational message
    WARNING,        // Warning but can proceed
    ERROR,          // Error that prevents operation
    CRITICAL        // Critical error that requires immediate attention
};

/**
 * @brief Validation result for a single parameter
 */
struct ValidationResult {
    std::string parameter_name;
    std::string message;
    ValidationSeverity severity;
    double actual_value;
    double expected_value;
    std::string suggestion;
    bool is_fixable;

    ValidationResult() : actual_value(0.0), expected_value(0.0), is_fixable(false) {}
};

/**
 * @brief Physics constraint categories
 */
enum class PhysicsCategory {
    THERMAL,        // Temperature-related constraints
    MECHANICAL,     // Mechanical stress and motion
    FLUID,          // Flow dynamics (extrusion)
    GEOMETRIC,      // Spatial and dimensional constraints
    MATERIAL,       // Material property limits
    ELECTRICAL      // Power and electrical constraints
};

/**
 * @brief Comprehensive validation report
 */
struct ValidationReport {
    std::vector<ValidationResult> results;
    bool is_valid;
    int error_count;
    int warning_count;
    int info_count;
    double overall_score;  // 0.0-1.0 quality score

    ValidationReport() : is_valid(true), error_count(0), warning_count(0),
                        info_count(0), overall_score(1.0) {}
};

/**
 * @brief Material property constraints
 */
struct MaterialConstraints {
    // Thermal properties
    double min_temperature;
    double max_temperature;
    double glass_transition_temp;
    double thermal_expansion_coeff;

    // Mechanical properties
    double tensile_strength;
    double elastic_modulus;
    double max_stress;

    // Flow properties
    double min_flow_rate;
    double max_flow_rate;
    double viscosity_at_temp;

    // Extrusion properties
    double min_extrusion_temp;
    double max_extrusion_temp;
    double optimal_temp_range;

    MaterialConstraints() : min_temperature(0.0), max_temperature(0.0),
                          glass_transition_temp(0.0), thermal_expansion_coeff(0.0),
                          tensile_strength(0.0), elastic_modulus(0.0), max_stress(0.0),
                          min_flow_rate(0.0), max_flow_rate(0.0), viscosity_at_temp(0.0),
                          min_extrusion_temp(0.0), max_extrusion_temp(0.0), optimal_temp_range(0.0) {}
};

/**
 * @brief Printer capability constraints
 */
struct PrinterConstraints {
    // Mechanical limits
    double max_print_speed;
    double max_travel_speed;
    double max_acceleration;
    double max_jerk;

    // Thermal limits
    double max_hotend_temp;
    double max_bed_temp;
    double max_heater_power;

    // Geometric limits
    double max_extrusion_rate;
    double min_layer_height;
    double max_layer_height;
    double max_retract_distance;

    // Precision limits
    double positional_accuracy;
    double volumetric_accuracy;
    double temp_control_accuracy;

    PrinterConstraints() : max_print_speed(0.0), max_travel_speed(0.0),
                           max_acceleration(0.0), max_jerk(0.0),
                           max_hotend_temp(0.0), max_bed_temp(0.0), max_heater_power(0.0),
                           max_extrusion_rate(0.0), min_layer_height(0.0), max_layer_height(0.0),
                           max_retract_distance(0.0), positional_accuracy(0.0),
                           volumetric_accuracy(0.0), temp_control_accuracy(0.0) {}
};

/**
 * @brief Physics-based settings validator
 *
 * This class implements comprehensive validation of 3D printing parameters
 * based on real-world physics constraints and material properties.
 */
class SettingsValidator {
public:
    explicit SettingsValidator();
    ~SettingsValidator();

    // Main validation methods
    ValidationReport validate_print_config(const PrintConfig& config);
    ValidationReport validate_with_printer(const PrintConfig& config,
                                         const PrinterProfile& printer);
    ValidationReport validate_with_material(const PrintConfig& config,
                                           const MaterialProfile& material);
    ValidationReport validate_comprehensive(const PrintConfig& config,
                                           const PrinterProfile& printer,
                                           const MaterialProfile& material);

    // Physics-specific validation
    ValidationReport validate_thermal_constraints(const PrintConfig& config,
                                                const MaterialProfile& material);
    ValidationReport validate_mechanical_constraints(const PrintConfig& config,
                                                     const PrinterProfile& printer);
    ValidationReport validate_flow_constraints(const PrintConfig& config,
                                              const MaterialProfile& material);
    ValidationReport validate_geometric_constraints(const PrintConfig& config,
                                                    const PrinterProfile& printer);

    // Parameter-specific validation
    ValidationResult validate_layer_height(double layer_height,
                                         const PrinterProfile& printer);
    ValidationResult validate_print_speed(double speed,
                                         const PrinterProfile& printer);
    ValidationResult validate_temperature(double temp,
                                         const MaterialProfile& material,
                                         const PrinterProfile& printer);
    ValidationResult validate_extrusion_rate(double rate,
                                           const PrinterProfile& printer);
    ValidationResult validate_infill_density(double density,
                                           const MaterialProfile& material);

    // Auto-correction methods
    bool auto_correct_config(PrintConfig& config,
                            const PrinterProfile& printer,
                            const MaterialProfile& material);
    bool suggest_improvements(const PrintConfig& config,
                              const PrinterProfile& printer,
                              const MaterialProfile& material,
                              std::vector<std::string>& suggestions);

    // Configuration methods
    void set_validation_level(ValidationSeverity min_severity);
    void enable_auto_correction(bool enable);
    void set_material_database(const std::string& database_path);
    void set_printer_database(const std::string& database_path);

    // Reporting methods
    void print_validation_report(const ValidationReport& report) const;
    std::string generate_validation_summary(const ValidationReport& report) const;
    bool export_validation_report(const ValidationReport& report,
                                const std::string& filename) const;

    // Statistics and diagnostics
    std::string get_validation_stats() const;
    void reset_statistics();

private:
    // Physics calculation methods
    double calculate_thermal_stress(const PrintConfig& config,
                                  const MaterialProfile& material) const;
    double calculate_flow_stress(const PrintConfig& config,
                                const MaterialProfile& material) const;
    double calculate_vibration_risk(const PrintConfig& config,
                                  const PrinterProfile& printer) const;
    double calculate_layer_adhesion_force(const PrintConfig& config,
                                        const MaterialProfile& material) const;
    double calculate_extrusion_pressure(const PrintConfig& config,
                                      const MaterialProfile& material) const;

    // Constraint validation helpers
    bool validate_thermal_expansion(const PrintConfig& config,
                                   const MaterialProfile& material,
                                   ValidationResult& result) const;
    bool validate_cooling_rate(const PrintConfig& config,
                              const MaterialProfile& material,
                              ValidationResult& result) const;
    bool validate_shear_rate(const PrintConfig& config,
                            const MaterialProfile& material,
                            ValidationResult& result) const;
    bool validate_resonance_frequency(const PrintConfig& config,
                                     const PrinterProfile& printer,
                                     ValidationResult& result) const;

    // Material and printer constraint loaders
    MaterialConstraints load_material_constraints(const MaterialProfile& material) const;
    PrinterConstraints load_printer_constraints(const PrinterProfile& printer) const;

    // Database management
    std::unordered_map<std::string, MaterialConstraints> material_database_;
    std::unordered_map<std::string, PrinterConstraints> printer_database_;

    // Validation settings
    ValidationSeverity min_severity_;
    bool auto_correction_enabled_;
    std::string material_db_path_;
    std::string printer_db_path_;

    // Performance tracking
    mutable struct {
        size_t total_validations = 0;
        size_t validation_failures = 0;
        double total_validation_time = 0.0;
        size_t auto_corrections_applied = 0;
    } stats_;

    // Helper methods
    void add_validation_result(ValidationReport& report,
                              const std::string& parameter,
                              const std::string& message,
                              ValidationSeverity severity,
                              double actual = 0.0,
                              double expected = 0.0,
                              const std::string& suggestion = "",
                              bool fixable = false);

    bool is_within_tolerance(double value, double target, double tolerance) const;
    double calculate_quality_score(const ValidationReport& report) const;
    std::string get_severity_string(ValidationSeverity severity) const;
};

// Factory functions for common validation scenarios
std::unique_ptr<SettingsValidator> create_quality_validator();
std::unique_ptr<SettingsValidator> create_safety_validator();
std::unique_ptr<SettingsValidator> create_performance_validator();

// Utility functions
bool is_config_safe(const PrintConfig& config);
bool is_config_optimal(const PrintConfig& config,
                      const PrinterProfile& printer,
                      const MaterialProfile& material);
std::vector<std::string> get_optimization_suggestions(const PrintConfig& config);

} // namespace validation
} // namespace config
} // namespace turbo_snail

#endif // SETTINGS_VALIDATOR_HPP