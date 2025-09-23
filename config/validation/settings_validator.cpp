/**
 * @file settings_validator.cpp
 * @brief Implementation of comprehensive settings validation system
 */

#include "settings_validator.hpp"
#include "../../utils/logging.hpp"
#include <chrono>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>
#include <iomanip>

namespace turbo_snail {
namespace config {
namespace validation {

SettingsValidator::SettingsValidator()
    : min_severity_(ValidationSeverity::WARNING),
      auto_correction_enabled_(true) {

    // Initialize with common material constraints
    material_database_["PLA"] = []() {
        MaterialConstraints constraints;
        constraints.min_temperature = 180.0;
        constraints.max_temperature = 230.0;
        constraints.glass_transition_temp = 60.0;
        constraints.thermal_expansion_coeff = 68e-6;
        constraints.tensile_strength = 50.0;
        constraints.elastic_modulus = 3500.0;
        constraints.max_stress = 35.0;
        constraints.min_flow_rate = 5.0;
        constraints.max_flow_rate = 25.0;
        constraints.min_extrusion_temp = 180.0;
        constraints.max_extrusion_temp = 230.0;
        constraints.optimal_temp_range = 25.0;
        return constraints;
    }();

    material_database_["ABS"] = []() {
        MaterialConstraints constraints;
        constraints.min_temperature = 220.0;
        constraints.max_temperature = 250.0;
        constraints.glass_transition_temp = 105.0;
        constraints.thermal_expansion_coeff = 95e-6;
        constraints.tensile_strength = 40.0;
        constraints.elastic_modulus = 2000.0;
        constraints.max_stress = 30.0;
        constraints.min_flow_rate = 8.0;
        constraints.max_flow_rate = 30.0;
        constraints.min_extrusion_temp = 220.0;
        constraints.max_extrusion_temp = 250.0;
        constraints.optimal_temp_range = 20.0;
        return constraints;
    }();

    material_database_["PETG"] = []() {
        MaterialConstraints constraints;
        constraints.min_temperature = 230.0;
        constraints.max_temperature = 250.0;
        constraints.glass_transition_temp = 85.0;
        constraints.thermal_expansion_coeff = 65e-6;
        constraints.tensile_strength = 55.0;
        constraints.elastic_modulus = 2200.0;
        constraints.max_stress = 40.0;
        constraints.min_flow_rate = 7.0;
        constraints.max_flow_rate = 28.0;
        constraints.min_extrusion_temp = 230.0;
        constraints.max_extrusion_temp = 250.0;
        constraints.optimal_temp_range = 15.0;
        return constraints;
    }();

    // Initialize with common printer constraints
    printer_database_["Ender 3"] = []() {
        PrinterConstraints constraints;
        constraints.max_print_speed = 80.0;
        constraints.max_travel_speed = 150.0;
        constraints.max_acceleration = 500.0;
        constraints.max_jerk = 8.0;
        constraints.max_hotend_temp = 260.0;
        constraints.max_bed_temp = 110.0;
        constraints.max_heater_power = 40.0;
        constraints.max_extrusion_rate = 15.0;
        constraints.min_layer_height = 0.1;
        constraints.max_layer_height = 0.4;
        constraints.max_retract_distance = 5.0;
        constraints.positional_accuracy = 0.0125;
        constraints.volumetric_accuracy = 0.05;
        constraints.temp_control_accuracy = 1.0;
        return constraints;
    }();

    printer_database_["Prusa i3 MK4"] = []() {
        PrinterConstraints constraints;
        constraints.max_print_speed = 200.0;
        constraints.max_travel_speed = 200.0;
        constraints.max_acceleration = 1000.0;
        constraints.max_jerk = 12.0;
        constraints.max_hotend_temp = 300.0;
        constraints.max_bed_temp = 120.0;
        constraints.max_heater_power = 50.0;
        constraints.max_extrusion_rate = 25.0;
        constraints.min_layer_height = 0.05;
        constraints.max_layer_height = 0.6;
        constraints.max_retract_distance = 8.0;
        constraints.positional_accuracy = 0.005;
        constraints.volumetric_accuracy = 0.02;
        constraints.temp_control_accuracy = 0.5;
        return constraints;
    }();
}

SettingsValidator::~SettingsValidator() = default;

// Main validation methods
ValidationReport SettingsValidator::validate_print_config(const PrintConfig& config) {
    auto start_time = std::chrono::high_resolution_clock::now();

    ValidationReport report;
    stats_.total_validations++;

    try {
        // Basic sanity checks
        if (config.layer_height <= 0.0) {
            add_validation_result(report, "layer_height", "Layer height must be positive",
                                ValidationSeverity::ERROR, config.layer_height, 0.2,
                                "Set layer height between 0.1mm and 0.4mm", true);
        }

        if (config.nozzle_diameter <= 0.0) {
            add_validation_result(report, "nozzle_diameter", "Nozzle diameter must be positive",
                                ValidationSeverity::ERROR, config.nozzle_diameter, 0.4,
                                "Set nozzle diameter to 0.4mm for standard printing", true);
        }

        // Speed validation
        if (config.print_speed <= 0.0 || config.print_speed > 300.0) {
            add_validation_result(report, "print_speed", "Print speed outside reasonable range",
                                ValidationSeverity::WARNING, config.print_speed, 50.0,
                                "Set print speed between 10mm/s and 150mm/s", true);
        }

        // Temperature validation
        if (config.nozzle_temperature < 150.0 || config.nozzle_temperature > 350.0) {
            add_validation_result(report, "nozzle_temperature", "Extruder temperature outside safe range",
                                ValidationSeverity::ERROR, config.nozzle_temperature, 200.0,
                                "Set temperature between 180°C and 250°C for common materials", true);
        }

        // Infill density validation
        if (config.infill_density < 0.0 || config.infill_density > 1.0) {
            add_validation_result(report, "infill_density", "Infill density must be between 0% and 100%",
                                ValidationSeverity::ERROR, config.infill_density, 0.2,
                                "Set infill density between 0.1 (10%) and 0.4 (40%)", true);
        }

        // Layer height vs nozzle diameter ratio
        double layer_ratio = config.layer_height / config.nozzle_diameter;
        if (layer_ratio > 0.75) {
            add_validation_result(report, "layer_height", "Layer height too large for nozzle diameter",
                                ValidationSeverity::WARNING, config.layer_height, config.nozzle_diameter * 0.5,
                                "Reduce layer height or use larger nozzle", true);
        }

        report.overall_score = calculate_quality_score(report);

    } catch (const std::exception& e) {
        add_validation_result(report, "system", "Validation failed with exception: " + std::string(e.what()),
                            ValidationSeverity::ERROR, 0.0, 0.0, "Check system configuration", false);
        stats_.validation_failures++;
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    stats_.total_validation_time += std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count();
    return report;
}

ValidationReport SettingsValidator::validate_with_printer(const PrintConfig& config,
                                                       const PrinterProfile& printer) {
    ValidationReport report = validate_print_config(config);

    try {
        auto printer_constraints = load_printer_constraints(printer);

        // Validate layer height against printer capabilities
        auto layer_result = validate_layer_height(config.layer_height, printer);
        if (layer_result.severity != ValidationSeverity::INFO) {
            report.results.push_back(layer_result);
        }

        // Validate print speed against printer capabilities
        auto speed_result = validate_print_speed(config.print_speed, printer);
        if (speed_result.severity != ValidationSeverity::INFO) {
            report.results.push_back(speed_result);
        }

        // Validate extrusion rate (using volumetric_flow_limit as extrusion multiplier equivalent)
        auto extrusion_result = validate_extrusion_rate(config.volumetric_flow_limit, printer);
        if (extrusion_result.severity != ValidationSeverity::INFO) {
            report.results.push_back(extrusion_result);
        }

        report.overall_score = calculate_quality_score(report);

    } catch (const std::exception& e) {
        add_validation_result(report, "printer_validation", "Printer validation failed: " + std::string(e.what()),
                            ValidationSeverity::ERROR, 0.0, 0.0, "Check printer profile configuration", false);
    }

    return report;
}

ValidationReport SettingsValidator::validate_with_material(const PrintConfig& config,
                                                         const MaterialProfile& material) {
    ValidationReport report = validate_print_config(config);

    try {
        auto material_constraints = load_material_constraints(material);

        // Validate temperature against material requirements
        auto temp_result = validate_temperature(config.nozzle_temperature, material, PrinterProfile());
        if (temp_result.severity != ValidationSeverity::INFO) {
            report.results.push_back(temp_result);
        }

        // Validate infill density against material properties
        auto infill_result = validate_infill_density(config.infill_density, material);
        if (infill_result.severity != ValidationSeverity::INFO) {
            report.results.push_back(infill_result);
        }

        // Material-specific thermal validation
        validate_thermal_constraints(config, material);

        report.overall_score = calculate_quality_score(report);

    } catch (const std::exception& e) {
        add_validation_result(report, "material_validation", "Material validation failed: " + std::string(e.what()),
                            ValidationSeverity::ERROR, 0.0, 0.0, "Check material profile configuration", false);
    }

    return report;
}

ValidationReport SettingsValidator::validate_comprehensive(const PrintConfig& config,
                                                           const PrinterProfile& printer,
                                                           const MaterialProfile& material) {
    auto start_time = std::chrono::high_resolution_clock::now();

    ValidationReport report;

    try {
        // Basic validation
        auto basic_report = validate_print_config(config);
        report.results.insert(report.results.end(), basic_report.results.begin(), basic_report.results.end());

        // Printer validation
        auto printer_report = validate_with_printer(config, printer);
        report.results.insert(report.results.end(), printer_report.results.begin(), printer_report.results.end());

        // Material validation
        auto material_report = validate_with_material(config, material);
        report.results.insert(report.results.end(), material_report.results.begin(), material_report.results.end());

        // Comprehensive physics validation
        auto thermal_report = validate_thermal_constraints(config, material);
        report.results.insert(report.results.end(), thermal_report.results.begin(), thermal_report.results.end());

        auto mechanical_report = validate_mechanical_constraints(config, printer);
        report.results.insert(report.results.end(), mechanical_report.results.begin(), mechanical_report.results.end());

        auto flow_report = validate_flow_constraints(config, material);
        report.results.insert(report.results.end(), flow_report.results.begin(), flow_report.results.end());

        auto geometric_report = validate_geometric_constraints(config, printer);
        report.results.insert(report.results.end(), geometric_report.results.begin(), geometric_report.results.end());

        // Calculate final validation status
        report.error_count = std::count_if(report.results.begin(), report.results.end(),
                                          [](const ValidationResult& r) { return r.severity == ValidationSeverity::ERROR || r.severity == ValidationSeverity::CRITICAL; });
        report.warning_count = std::count_if(report.results.begin(), report.results.end(),
                                           [](const ValidationResult& r) { return r.severity == ValidationSeverity::WARNING; });
        report.info_count = std::count_if(report.results.begin(), report.results.end(),
                                        [](const ValidationResult& r) { return r.severity == ValidationSeverity::INFO; });

        report.is_valid = (report.error_count == 0);
        report.overall_score = calculate_quality_score(report);

        auto end_time = std::chrono::high_resolution_clock::now();
        auto validation_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count();
        utils::Logger::instance().info("Comprehensive validation completed in " + std::to_string(validation_time) + "ms - Score: " + std::to_string(report.overall_score * 100.0) + "%");

    } catch (const std::exception& e) {
        add_validation_result(report, "comprehensive_validation", "Comprehensive validation failed: " + std::string(e.what()),
                            ValidationSeverity::CRITICAL, 0.0, 0.0, "System error - restart recommended", false);
        report.is_valid = false;
    }

    return report;
}

// Physics-specific validation
ValidationReport SettingsValidator::validate_thermal_constraints(const PrintConfig& config,
                                                               const MaterialProfile& material) {
    ValidationReport report;
    auto material_constraints = load_material_constraints(material);

    // Temperature validation
    if (config.nozzle_temperature < material_constraints.min_extrusion_temp) {
        add_validation_result(report, "nozzle_temperature", "Temperature below material minimum",
                            ValidationSeverity::ERROR, config.nozzle_temperature, material_constraints.min_extrusion_temp,
                            "Increase temperature to at least " + std::to_string(material_constraints.min_extrusion_temp) + "°C", true);
    }

    if (config.nozzle_temperature > material_constraints.max_extrusion_temp) {
        add_validation_result(report, "nozzle_temperature", "Temperature above material maximum",
                            ValidationSeverity::ERROR, config.nozzle_temperature, material_constraints.max_extrusion_temp,
                            "Decrease temperature to at most " + std::to_string(material_constraints.max_extrusion_temp) + "°C", true);
    }

    // Optimal temperature range check
    double optimal_temp = (material_constraints.min_extrusion_temp + material_constraints.max_extrusion_temp) / 2.0;
    double temp_deviation = std::abs(config.nozzle_temperature - optimal_temp);
    if (temp_deviation > material_constraints.optimal_temp_range / 2.0) {
        add_validation_result(report, "nozzle_temperature", "Temperature outside optimal range",
                            ValidationSeverity::WARNING, config.nozzle_temperature, optimal_temp,
                            "Consider adjusting temperature to " + std::to_string(optimal_temp) + "°C for better results", true);
    }

    // Thermal stress calculation
    double thermal_stress = calculate_thermal_stress(config, material);
    if (thermal_stress > material_constraints.max_stress * 0.8) {
        add_validation_result(report, "thermal_stress", "High thermal stress detected",
                            ValidationSeverity::WARNING, thermal_stress, material_constraints.max_stress * 0.5,
                            "Reduce print speed or temperature gradient", true);
    }

    return report;
}

ValidationReport SettingsValidator::validate_mechanical_constraints(const PrintConfig& config,
                                                                  const PrinterProfile& printer) {
    ValidationReport report;
    auto printer_constraints = load_printer_constraints(printer);

    // Vibration analysis
    double vibration_risk = calculate_vibration_risk(config, printer);
    if (vibration_risk > 0.7) {
        add_validation_result(report, "vibration", "High vibration risk detected",
                            ValidationSeverity::WARNING, vibration_risk, 0.5,
                            "Reduce acceleration or print speed", true);
    }

    // Acceleration validation
    if (config.max_acceleration > printer_constraints.max_acceleration) {
        add_validation_result(report, "max_acceleration", "Acceleration exceeds printer capability",
                            ValidationSeverity::ERROR, config.max_acceleration, printer_constraints.max_acceleration,
                            "Reduce acceleration to printer maximum", true);
    }

    // Jerk validation
    if (config.max_jerk > printer_constraints.max_jerk) {
        add_validation_result(report, "max_jerk", "Jerk exceeds printer capability",
                            ValidationSeverity::ERROR, config.max_jerk, printer_constraints.max_jerk,
                            "Reduce jerk to printer maximum", true);
    }

    return report;
}

ValidationReport SettingsValidator::validate_flow_constraints(const PrintConfig& config,
                                                           const MaterialProfile& material) {
    ValidationReport report;
    auto material_constraints = load_material_constraints(material);

    // Flow rate calculation
    double flow_rate = config.print_speed * config.layer_height * config.line_width;
    if (flow_rate > material_constraints.max_flow_rate) {
        add_validation_result(report, "flow_rate", "Flow rate exceeds material capability",
                            ValidationSeverity::ERROR, flow_rate, material_constraints.max_flow_rate,
                            "Reduce print speed or increase temperature", true);
    }

    // Shear rate validation
    ValidationResult shear_result;
    if (validate_shear_rate(config, material, shear_result)) {
        report.results.push_back(shear_result);
    }

    // Extrusion pressure calculation
    double extrusion_pressure = calculate_extrusion_pressure(config, material);
    if (extrusion_pressure > 5.0) { // 5 MPa threshold
        add_validation_result(report, "extrusion_pressure", "High extrusion pressure",
                            ValidationSeverity::WARNING, extrusion_pressure, 3.0,
                            "Reduce print speed or increase temperature", true);
    }

    return report;
}

ValidationReport SettingsValidator::validate_geometric_constraints(const PrintConfig& config,
                                                                 const PrinterProfile& printer) {
    ValidationReport report;
    auto printer_constraints = load_printer_constraints(printer);

    // Layer height validation
    if (config.layer_height < printer_constraints.min_layer_height) {
        add_validation_result(report, "layer_height", "Layer height below printer minimum",
                            ValidationSeverity::ERROR, config.layer_height, printer_constraints.min_layer_height,
                            "Increase layer height or use different nozzle", false);
    }

    if (config.layer_height > printer_constraints.max_layer_height) {
        add_validation_result(report, "layer_height", "Layer height above printer maximum",
                            ValidationSeverity::ERROR, config.layer_height, printer_constraints.max_layer_height,
                            "Decrease layer height", true);
    }

    // Feature size validation
    double min_feature_size = config.nozzle_diameter * 0.4;
    if (config.line_width < min_feature_size) {
        add_validation_result(report, "line_width", "Line width below minimum feature size",
                            ValidationSeverity::WARNING, config.line_width, min_feature_size,
                            "Increase line width or use smaller nozzle", true);
    }

    return report;
}

// Parameter-specific validation
ValidationResult SettingsValidator::validate_layer_height(double layer_height,
                                                        const PrinterProfile& printer) {
    ValidationResult result;
    result.parameter_name = "layer_height";
    result.actual_value = layer_height;

    auto printer_constraints = load_printer_constraints(printer);

    if (layer_height < printer_constraints.min_layer_height) {
        result.severity = ValidationSeverity::ERROR;
        result.message = "Layer height below printer minimum";
        result.expected_value = printer_constraints.min_layer_height;
        result.suggestion = "Increase layer height to at least " + std::to_string(printer_constraints.min_layer_height) + "mm";
        result.is_fixable = false;
    } else if (layer_height > printer_constraints.max_layer_height) {
        result.severity = ValidationSeverity::ERROR;
        result.message = "Layer height above printer maximum";
        result.expected_value = printer_constraints.max_layer_height;
        result.suggestion = "Decrease layer height to at most " + std::to_string(printer_constraints.max_layer_height) + "mm";
        result.is_fixable = true;
    } else {
        result.severity = ValidationSeverity::INFO;
        result.message = "Layer height within printer capabilities";
    }

    return result;
}

ValidationResult SettingsValidator::validate_print_speed(double speed,
                                                       const PrinterProfile& printer) {
    ValidationResult result;
    result.parameter_name = "print_speed";
    result.actual_value = speed;

    auto printer_constraints = load_printer_constraints(printer);

    if (speed > printer_constraints.max_print_speed) {
        result.severity = ValidationSeverity::WARNING;
        result.message = "Print speed exceeds printer maximum";
        result.expected_value = printer_constraints.max_print_speed;
        result.suggestion = "Reduce print speed to " + std::to_string(printer_constraints.max_print_speed) + "mm/s for better quality";
        result.is_fixable = true;
    } else if (speed < 10.0) {
        result.severity = ValidationSeverity::INFO;
        result.message = "Very low print speed - consider increasing for efficiency";
        result.expected_value = 30.0;
        result.suggestion = "Increase speed to 30-50mm/s for better efficiency";
        result.is_fixable = true;
    } else {
        result.severity = ValidationSeverity::INFO;
        result.message = "Print speed within reasonable range";
    }

    return result;
}

ValidationResult SettingsValidator::validate_temperature(double temp,
                                                        const MaterialProfile& material,
                                                        const PrinterProfile& printer) {
    ValidationResult result;
    result.parameter_name = "nozzle_temperature";
    result.actual_value = temp;

    auto material_constraints = load_material_constraints(material);
    auto printer_constraints = load_printer_constraints(printer);

    // Material constraints
    if (temp < material_constraints.min_extrusion_temp) {
        result.severity = ValidationSeverity::ERROR;
        result.message = "Temperature below material minimum";
        result.expected_value = material_constraints.min_extrusion_temp;
        result.suggestion = "Increase temperature to " + std::to_string(material_constraints.min_extrusion_temp) + "°C";
        result.is_fixable = true;
    } else if (temp > material_constraints.max_extrusion_temp) {
        result.severity = ValidationSeverity::ERROR;
        result.message = "Temperature above material maximum";
        result.expected_value = material_constraints.max_extrusion_temp;
        result.suggestion = "Decrease temperature to " + std::to_string(material_constraints.max_extrusion_temp) + "°C";
        result.is_fixable = true;
    }
    // Printer constraints
    else if (temp > printer_constraints.max_hotend_temp) {
        result.severity = ValidationSeverity::ERROR;
        result.message = "Temperature exceeds printer capability";
        result.expected_value = printer_constraints.max_hotend_temp;
        result.suggestion = "Use different printer or material";
        result.is_fixable = false;
    } else {
        result.severity = ValidationSeverity::INFO;
        result.message = "Temperature within safe range";
    }

    return result;
}

ValidationResult SettingsValidator::validate_extrusion_rate(double rate,
                                                           const PrinterProfile& printer) {
    ValidationResult result;
    result.parameter_name = "extrusion_multiplier";
    result.actual_value = rate;

    auto printer_constraints = load_printer_constraints(printer);

    if (rate < 0.8 || rate > 1.2) {
        result.severity = ValidationSeverity::WARNING;
        result.message = "Extrusion multiplier outside recommended range";
        result.expected_value = 1.0;
        result.suggestion = "Adjust extrusion multiplier to 0.9-1.1 for best results";
        result.is_fixable = true;
    } else {
        result.severity = ValidationSeverity::INFO;
        result.message = "Extrusion multiplier within recommended range";
    }

    return result;
}

ValidationResult SettingsValidator::validate_infill_density(double density,
                                                           const MaterialProfile& material) {
    ValidationResult result;
    result.parameter_name = "infill_density";
    result.actual_value = density;

    auto material_constraints = load_material_constraints(material);

    if (density < 0.05) {
        result.severity = ValidationSeverity::WARNING;
        result.message = "Very low infill density may compromise structural integrity";
        result.expected_value = 0.2;
        result.suggestion = "Consider at least 10% infill for structural parts";
        result.is_fixable = true;
    } else if (density > 0.8) {
        result.severity = ValidationSeverity::WARNING;
        result.message = "High infill density - long print time and material usage";
        result.expected_value = 0.4;
        result.suggestion = "Consider 40% infill for most applications";
        result.is_fixable = true;
    } else {
        result.severity = ValidationSeverity::INFO;
        result.message = "Infill density reasonable for application";
    }

    return result;
}

// Configuration methods
void SettingsValidator::set_validation_level(ValidationSeverity min_severity) {
    min_severity_ = min_severity;
}

void SettingsValidator::enable_auto_correction(bool enable) {
    auto_correction_enabled_ = enable;
}

void SettingsValidator::set_material_database(const std::string& database_path) {
    material_db_path_ = database_path;
}

void SettingsValidator::set_printer_database(const std::string& database_path) {
    printer_db_path_ = database_path;
}

// Reporting methods
void SettingsValidator::print_validation_report(const ValidationReport& report) const {
    utils::Logger::instance().info("=== Settings Validation Report ===");
    utils::Logger::instance().info("Overall Score: " + std::to_string(report.overall_score * 100.0) + "%");
    utils::Logger::instance().info("Status: " + std::string(report.is_valid ? "VALID" : "INVALID"));
    utils::Logger::instance().info("Errors: " + std::to_string(report.error_count) + ", Warnings: " + std::to_string(report.warning_count) + ", Info: " + std::to_string(report.info_count));

    for (const auto& result : report.results) {
        std::string severity_str = get_severity_string(result.severity);
        utils::Logger::instance().info("[" + severity_str + "] " + result.parameter_name + ": " + result.message);
        if (!result.suggestion.empty()) {
            utils::Logger::instance().info("    Suggestion: " + result.suggestion);
        }
    }
}

std::string SettingsValidator::generate_validation_summary(const ValidationReport& report) const {
    std::stringstream ss;
    ss << "Validation Summary:\n";
    ss << "  Status: " << (report.is_valid ? "VALID" : "INVALID") << "\n";
    ss << "  Quality Score: " << static_cast<int>(report.overall_score * 100.0) << "%\n";
    ss << "  Issues: " << report.error_count << " errors, " << report.warning_count << " warnings\n";
    ss << "  Recommendations: " << std::count_if(report.results.begin(), report.results.end(),
                                                [](const ValidationResult& r) { return !r.suggestion.empty(); });
    return ss.str();
}

bool SettingsValidator::export_validation_report(const ValidationReport& report,
                                               const std::string& filename) const {
    try {
        std::ofstream file(filename);
        if (!file.is_open()) {
            return false;
        }

        file << "TurboSnail Settings Validation Report\n";
        file << "=====================================\n\n";
        file << "Overall Score: " << static_cast<int>(report.overall_score * 100.0) << "%\n";
        file << "Status: " << (report.is_valid ? "VALID" : "INVALID") << "\n";
        file << "Errors: " << report.error_count << "\n";
        file << "Warnings: " << report.warning_count << "\n";
        file << "Info: " << report.info_count << "\n\n";

        file << "Detailed Results:\n";
        file << "-----------------\n";
        for (const auto& result : report.results) {
            file << "[" << get_severity_string(result.severity) << "] " << result.parameter_name << "\n";
            file << "  Message: " << result.message << "\n";
            if (result.actual_value != 0.0 || result.expected_value != 0.0) {
                file << "  Actual: " << result.actual_value << ", Expected: " << result.expected_value << "\n";
            }
            if (!result.suggestion.empty()) {
                file << "  Suggestion: " << result.suggestion << "\n";
            }
            file << "\n";
        }

        file.close();
        return true;

    } catch (const std::exception& e) {
        utils::Logger::instance().error("Failed to export validation report: " + std::string(e.what()));
        return false;
    }
}

// Statistics and diagnostics
std::string SettingsValidator::get_validation_stats() const {
    std::stringstream ss;
    ss << "Validation Statistics:\n";
    ss << "  Total validations: " << stats_.total_validations << "\n";
    ss << "  Validation failures: " << stats_.validation_failures << "\n";
    ss << "  Total validation time: " << stats_.total_validation_time << "ms\n";
    ss << "  Auto-corrections applied: " << stats_.auto_corrections_applied << "\n";
    if (stats_.total_validations > 0) {
        double success_rate = 100.0 * (stats_.total_validations - stats_.validation_failures) / stats_.total_validations;
        ss << "  Success rate: " << static_cast<int>(success_rate) << "%\n";
    }
    return ss.str();
}

void SettingsValidator::reset_statistics() {
    stats_ = decltype(stats_)();
}

// Private physics calculation methods
double SettingsValidator::calculate_thermal_stress(const PrintConfig& config,
                                                  const MaterialProfile& material) const {
    auto material_constraints = load_material_constraints(material);

    // Simplified thermal stress calculation
    double temp_diff = config.nozzle_temperature - config.bed_temperature;
    double thermal_expansion = material_constraints.thermal_expansion_coeff;
    double cooling_rate = (config.nozzle_temperature - 25.0) / config.layer_height; // Simplified

    return thermal_expansion * temp_diff * cooling_rate * 1e6; // Simplified stress in Pa
}

double SettingsValidator::calculate_flow_stress(const PrintConfig& config,
                                                const MaterialProfile& material) const {
    auto material_constraints = load_material_constraints(material);

    // Flow stress based on shear rate and temperature
    double shear_rate = config.print_speed / config.nozzle_diameter;
    double temp_factor = std::exp((config.nozzle_temperature - material_constraints.glass_transition_temp) / 50.0);

    return material_constraints.viscosity_at_temp * shear_rate / temp_factor;
}

double SettingsValidator::calculate_vibration_risk(const PrintConfig& config,
                                                   const PrinterProfile& printer) const {
    auto printer_constraints = load_printer_constraints(printer);

    // Simplified vibration risk assessment
    double speed_ratio = config.print_speed / printer_constraints.max_print_speed;
    double accel_ratio = config.max_acceleration / printer_constraints.max_acceleration;
    double jerk_ratio = config.max_jerk / printer_constraints.max_jerk;

    return (speed_ratio + accel_ratio + jerk_ratio) / 3.0;
}

double SettingsValidator::calculate_layer_adhesion_force(const PrintConfig& config,
                                                        const MaterialProfile& material) const {
    auto material_constraints = load_material_constraints(material);

    // Simplified layer adhesion calculation
    double contact_area = config.line_width * config.line_width; // Simplified
    double temp_factor = (config.nozzle_temperature - material_constraints.glass_transition_temp) / 100.0;

    return material_constraints.tensile_strength * contact_area * temp_factor * 0.1; // Simplified
}

double SettingsValidator::calculate_extrusion_pressure(const PrintConfig& config,
                                                      const MaterialProfile& material) const {
    auto material_constraints = load_material_constraints(material);

    // Simplified extrusion pressure calculation
    double flow_rate = config.print_speed * config.layer_height * config.line_width;
    double nozzle_area = 3.14159 * (config.nozzle_diameter / 2.0) * (config.nozzle_diameter / 2.0);
    double velocity = flow_rate / nozzle_area;

    return material_constraints.viscosity_at_temp * velocity / config.nozzle_diameter * 1e-6; // MPa
}

// Constraint validation helpers
bool SettingsValidator::validate_thermal_expansion(const PrintConfig& config,
                                                   const MaterialProfile& material,
                                                   ValidationResult& result) const {
    auto material_constraints = load_material_constraints(material);

    double thermal_expansion = calculate_thermal_stress(config, material);
    if (thermal_expansion > material_constraints.max_stress) {
        result.severity = ValidationSeverity::WARNING;
        result.message = "Thermal expansion may cause warping";
        result.suggestion = "Use heated bed or enclosure";
        return true;
    }
    return false;
}

bool SettingsValidator::validate_cooling_rate(const PrintConfig& config,
                                             const MaterialProfile& material,
                                             ValidationResult& result) const {
    auto material_constraints = load_material_constraints(material);

    double cooling_time = 60.0 / config.print_speed; // Simplified
    if (cooling_time < 2.0 && config.nozzle_temperature > material_constraints.glass_transition_temp + 50) {
        result.severity = ValidationSeverity::WARNING;
        result.message = "Insufficient cooling time";
        result.suggestion = "Enable part cooling fan or reduce print speed";
        return true;
    }
    return false;
}

bool SettingsValidator::validate_shear_rate(const PrintConfig& config,
                                           const MaterialProfile& material,
                                           ValidationResult& result) const {
    auto material_constraints = load_material_constraints(material);

    double shear_rate = config.print_speed / config.nozzle_diameter;
    double max_shear_rate = material_constraints.max_flow_rate / (3.14159 * config.nozzle_diameter * config.nozzle_diameter / 4.0);

    if (shear_rate > max_shear_rate) {
        result.severity = ValidationSeverity::ERROR;
        result.message = "Shear rate exceeds material capability";
        result.suggestion = "Reduce print speed or increase temperature";
        return true;
    }
    return false;
}

bool SettingsValidator::validate_resonance_frequency(const PrintConfig& config,
                                                     const PrinterProfile& printer,
                                                     ValidationResult& result) const {
    auto printer_constraints = load_printer_constraints(printer);

    // Simplified resonance frequency check
    double frequency = config.print_speed / (2.0 * config.layer_height);
    if (frequency > 50.0) { // 50 Hz threshold
        result.severity = ValidationSeverity::WARNING;
        result.message = "High frequency vibration risk";
        result.suggestion = "Reduce print speed or acceleration";
        return true;
    }
    return false;
}

// Material and printer constraint loaders
MaterialConstraints SettingsValidator::load_material_constraints(const MaterialProfile& material) const {
    std::string material_key = material.name;
    std::transform(material_key.begin(), material_key.end(), material_key.begin(), ::toupper);

    auto it = material_database_.find(material_key);
    if (it != material_database_.end()) {
        return it->second;
    }

    // Return default PLA constraints if material not found
    auto default_it = material_database_.find("PLA");
    if (default_it != material_database_.end()) {
        return default_it->second;
    }

    return MaterialConstraints();
}

PrinterConstraints SettingsValidator::load_printer_constraints(const PrinterProfile& printer) const {
    std::string printer_key = printer.model;

    auto it = printer_database_.find(printer_key);
    if (it != printer_database_.end()) {
        return it->second;
    }

    // Return default Ender 3 constraints if printer not found
    auto default_it = printer_database_.find("Ender 3");
    if (default_it != printer_database_.end()) {
        return default_it->second;
    }

    return PrinterConstraints();
}

// Helper methods
void SettingsValidator::add_validation_result(ValidationReport& report,
                                            const std::string& parameter,
                                            const std::string& message,
                                            ValidationSeverity severity,
                                            double actual,
                                            double expected,
                                            const std::string& suggestion,
                                            bool fixable) {
    ValidationResult result;
    result.parameter_name = parameter;
    result.message = message;
    result.severity = severity;
    result.actual_value = actual;
    result.expected_value = expected;
    result.suggestion = suggestion;
    result.is_fixable = fixable;

    report.results.push_back(result);
}

bool SettingsValidator::is_within_tolerance(double value, double target, double tolerance) const {
    return std::abs(value - target) <= tolerance;
}

double SettingsValidator::calculate_quality_score(const ValidationReport& report) const {
    if (report.results.empty()) {
        return 1.0;
    }

    double total_weight = 0.0;
    double weighted_score = 0.0;

    for (const auto& result : report.results) {
        double weight = 1.0;
        double score = 1.0;

        switch (result.severity) {
            case ValidationSeverity::CRITICAL:
                weight = 3.0;
                score = 0.0;
                break;
            case ValidationSeverity::ERROR:
                weight = 2.0;
                score = 0.2;
                break;
            case ValidationSeverity::WARNING:
                weight = 1.0;
                score = 0.5;
                break;
            case ValidationSeverity::INFO:
                weight = 0.5;
                score = 0.8;
                break;
        }

        total_weight += weight;
        weighted_score += weight * score;
    }

    return total_weight > 0.0 ? weighted_score / total_weight : 1.0;
}

std::string SettingsValidator::get_severity_string(ValidationSeverity severity) const {
    switch (severity) {
        case ValidationSeverity::CRITICAL: return "CRITICAL";
        case ValidationSeverity::ERROR:    return "ERROR";
        case ValidationSeverity::WARNING:  return "WARNING";
        case ValidationSeverity::INFO:     return "INFO";
        default: return "UNKNOWN";
    }
}

// Factory functions
std::unique_ptr<SettingsValidator> create_quality_validator() {
    auto validator = std::make_unique<SettingsValidator>();
    validator->set_validation_level(ValidationSeverity::WARNING);
    validator->enable_auto_correction(true);
    return validator;
}

std::unique_ptr<SettingsValidator> create_safety_validator() {
    auto validator = std::make_unique<SettingsValidator>();
    validator->set_validation_level(ValidationSeverity::ERROR);
    validator->enable_auto_correction(false);
    return validator;
}

std::unique_ptr<SettingsValidator> create_performance_validator() {
    auto validator = std::make_unique<SettingsValidator>();
    validator->set_validation_level(ValidationSeverity::INFO);
    validator->enable_auto_correction(true);
    return validator;
}

// Utility functions
bool is_config_safe(const PrintConfig& config) {
    auto validator = create_safety_validator();
    auto report = validator->validate_print_config(config);
    return report.is_valid;
}

bool is_config_optimal(const PrintConfig& config,
                      const PrinterProfile& printer,
                      const MaterialProfile& material) {
    auto validator = create_quality_validator();
    auto report = validator->validate_comprehensive(config, printer, material);
    return report.is_valid && report.overall_score > 0.8;
}

std::vector<std::string> get_optimization_suggestions(const PrintConfig& config) {
    std::vector<std::string> suggestions;
    auto validator = create_quality_validator();
    auto report = validator->validate_print_config(config);

    for (const auto& result : report.results) {
        if (!result.suggestion.empty()) {
            suggestions.push_back(result.suggestion);
        }
    }

    return suggestions;
}

} // namespace validation
} // namespace config
} // namespace turbo_snail