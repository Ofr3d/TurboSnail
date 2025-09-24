/**
 * @file printer_validation_test_suite.hpp
 * @brief Header for printer-specific validation test suite
 *
 * This test suite provides comprehensive validation for different printer types,
 * ensuring that generated G-code is compatible and optimized for specific
 * printer hardware and capabilities.
 */

#ifndef TURBOSNAIL_PRINTER_VALIDATION_TEST_SUITE_HPP
#define TURBOSNAIL_PRINTER_VALIDATION_TEST_SUITE_HPP

#include <gtest/gtest.h>
#include <string>
#include <vector>
#include <map>
#include <memory>
#include <chrono>

// Core includes
#include "utils/logging.hpp"
#include "utils/performance_timer.hpp"

// Testing utilities
#include "../test_helpers/test_helpers.hpp"
#include "../validation/print_simulation_system.hpp"

namespace turbo_snail {
namespace testing {

// Printer validation configuration
struct PrinterValidationConfig {
    bool enable_compatibility_checks = true;
    bool enable_performance_validation = true;
    bool enable_quality_validation = true;
    bool enable_feature_validation = true;
    bool enable_material_validation = true;
    double geometric_tolerance_mm = 0.1;  // ±0.1mm tolerance
    double timing_tolerance_percent = 5.0;  // ±5% timing tolerance
    double quality_threshold = 0.90;  // 90% quality minimum
    int max_validation_time_seconds = 300;
    bool enable_detailed_logging = true;
};

// Printer capability flags
struct PrinterCapabilities {
    bool supports_multi_material = false;
    bool supports_multi_color = false;
    bool has_heated_chamber = false;
    bool supports_pressure_advance = false;
    bool supports_input_shaping = false;
    bool has_fan_control = true;
    bool has_bed_leveling = false;
    bool supports_flow_calibration = false;
    bool supports_linear_advance = false;
    int max_extruders = 1;
    double max_nozzle_temp = 260.0;
    double max_bed_temp = 110.0;
    double max_chamber_temp = 60.0;
    double max_print_speed = 200.0;
    double max_acceleration = 10000.0;
    double build_volume_x = 220.0;
    double build_volume_y = 220.0;
    double build_volume_z = 250.0;
};

// Printer feature test result
struct FeatureTestResult {
    std::string feature_name;
    std::string description;
    bool supported;
    bool tested;
    bool passed;
    std::string test_details;
    std::string failure_reason;
    std::chrono::system_clock::time_point test_time;
};

// Material compatibility result
struct MaterialCompatibilityResult {
    std::string material_name;
    std::string material_type;
    bool compatible;
    bool tested;
    bool requires_modification;
    std::vector<std::string> recommendations;
    std::string optimal_settings;
    double success_probability;
};

// Printer validation test result
struct PrinterValidationResult {
    // Basic information
    std::string printer_name;
    std::string printer_model;
    std::string firmware_version;
    std::chrono::system_clock::time_point validation_time;

    // Overall results
    bool validation_passed;
    double overall_score;  // 0.0 to 1.0
    int total_tests;
    int passed_tests;
    int failed_tests;
    int skipped_tests;

    // Compatibility results
    bool gcode_compatible;
    bool firmware_compatible;
    bool hardware_compatible;
    bool feature_compatible;

    // Performance metrics
    double print_time_accuracy;
    double material_efficiency;
    double quality_score;
    double reliability_score;

    // Feature tests
    std::vector<FeatureTestResult> feature_tests;

    // Material compatibility
    std::vector<MaterialCompatibilityResult> material_tests;

    // Validation details
    std::vector<std::string> critical_issues;
    std::vector<std::string> warnings;
    std::vector<std::string> recommendations;
    std::string summary_assessment;

    // Print simulation results
    PrintSimulationResult simulation_result;
};

// Validation test category
enum class ValidationTestCategory {
    COMPATIBILITY,
    PERFORMANCE,
    QUALITY,
    FEATURE,
    MATERIAL,
    SAFETY
};

// Printer validation test interface
class IPrinterValidator {
public:
    virtual ~IPrinterValidator() = default;
    virtual PrinterCapabilities get_capabilities() const = 0;
    virtual std::string get_printer_name() const = 0;
    virtual PrinterValidationResult validate_print_job(
        const std::string& gcode_file,
        const PrinterValidationConfig& config) = 0;
    virtual std::vector<FeatureTestResult> validate_features() = 0;
    virtual std::vector<MaterialCompatibilityResult> validate_materials() = 0;
    virtual bool is_compatible_with_gcode(const std::string& gcode_content) const = 0;
};

// Main printer validation test suite
class PrinterValidationTestSuite {
public:
    explicit PrinterValidationTestSuite(const PrinterValidationConfig& config = PrinterValidationConfig());
    ~PrinterValidationTestSuite();

    // Test suite management
    bool initialize();
    void shutdown();

    // Printer validation
    PrinterValidationResult validate_printer(const std::string& printer_name);
    PrinterValidationResult validate_all_printers();

    // Specific validation types
    std::vector<FeatureTestResult> validate_printer_features(const std::string& printer_name);
    std::vector<MaterialCompatibilityResult> validate_printer_materials(const std::string& printer_name);
    bool validate_gcode_compatibility(const std::string& printer_name, const std::string& gcode_file);

    // Printer management
    void register_printer_validator(const std::string& name, std::unique_ptr<IPrinterValidator> validator);
    std::vector<std::string> get_registered_printers() const;

    // Test configuration
    void set_validation_config(const PrinterValidationConfig& config);
    PrinterValidationConfig get_validation_config() const;

    // Reporting
    bool save_validation_report(const PrinterValidationResult& result);
    std::string generate_validation_report(const PrinterValidationResult& result) const;

    // Statistics
    std::map<std::string, double> get_validation_statistics() const;
    void reset_statistics();

private:
    // Core functionality
    bool setup_test_environment();
    bool load_printer_validators();
    bool validate_test_files();

    // Test execution
    PrinterValidationResult execute_printer_validation(const std::string& printer_name);
    FeatureTestResult execute_feature_test(
        const std::string& printer_name,
        const std::string& feature_name);
    MaterialCompatibilityResult execute_material_test(
        const std::string& printer_name,
        const std::string& material_name);

    // Compatibility checks
    bool check_gcode_syntax_compatibility(const std::string& gcode_content, const PrinterCapabilities& caps);
    bool check_firmware_compatibility(const std::string& gcode_content, const PrinterCapabilities& caps);
    bool check_hardware_limits(const std::string& gcode_content, const PrinterCapabilities& caps);
    bool check_feature_support(const std::string& gcode_content, const PrinterCapabilities& caps);

    // Performance validation
    double validate_print_timing(const std::string& gcode_content, const PrinterCapabilities& caps);
    double validate_material_usage(const std::string& gcode_content, const PrinterCapabilities& caps);
    double validate_print_quality(const std::string& gcode_content, const PrinterCapabilities& caps);

    // Test data generation
    std::string generate_test_gcode(const std::string& printer_name, ValidationTestCategory category);
    std::string generate_test_model_path(const std::string& printer_name, ValidationTestCategory category);

    // Scoring and assessment
    void calculate_validation_score(PrinterValidationResult& result);
    void generate_recommendations(PrinterValidationResult& result);
    void assess_validation_result(PrinterValidationResult& result);

    // Utility methods
    std::string format_test_duration(std::chrono::system_clock::time_point start, std::chrono::system_clock::time_point end) const;
    std::string format_score(double score) const;
    std::string get_severity_description(int severity_level) const;

    // Member variables
    PrinterValidationConfig config_;
    std::map<std::string, std::unique_ptr<IPrinterValidator>> printer_validators_;

    // Test environment
    std::unique_ptr<PrintSimulationSystem> simulation_system_;

    // Statistics
    std::map<std::string, int> validation_stats_;
    int total_validations_;
    int passed_validations_;
    int failed_validations_;

    // Logging
    utils::Logger& logger_;
};

// Specific printer validators

// Bambu Lab X1C Validator
class BambuX1CValidator : public IPrinterValidator {
public:
    PrinterCapabilities get_capabilities() const override;
    std::string get_printer_name() const override;
    PrinterValidationResult validate_print_job(
        const std::string& gcode_file,
        const PrinterValidationConfig& config) override;
    std::vector<FeatureTestResult> validate_features() override;
    std::vector<MaterialCompatibilityResult> validate_materials() override;
    bool is_compatible_with_gcode(const std::string& gcode_content) const override;

private:
    // Bambu-specific validation
    bool validate_bambu_protocol(const std::string& gcode_content) const;
    bool validate_ams_compatibility(const std::string& gcode_content) const;
    bool validate_bambu_extensions(const std::string& gcode_content) const;
    bool validate_flow_calibration(const std::string& gcode_content) const;
    bool validate_pressure_advance(const std::string& gcode_content) const;
};

// Prusa MK4 Validator
class PrusaMK4Validator : public IPrinterValidator {
public:
    PrinterCapabilities get_capabilities() const override;
    std::string get_printer_name() const override;
    PrinterValidationResult validate_print_job(
        const std::string& gcode_file,
        const PrinterValidationConfig& config) override;
    std::vector<FeatureTestResult> validate_features() override;
    std::vector<MaterialCompatibilityResult> validate_materials() override;
    bool is_compatible_with_gcode(const std::string& gcode_content) const override;

private:
    // Prusa-specific validation
    bool validate_prusa_protocol(const std::string& gcode_content) const;
    bool validate_input_shaping(const std::string& gcode_content) const;
    bool validate_linear_advance(const std::string& gcode_content) const;
    bool validate_prusa_extensions(const std::string& gcode_content) const;
};

// Ender 3 Validator
class Ender3Validator : public IPrinterValidator {
public:
    PrinterCapabilities get_capabilities() const override;
    std::string get_printer_name() const override;
    PrinterValidationResult validate_print_job(
        const std::string& gcode_file,
        const PrinterValidationConfig& config) override;
    std::vector<FeatureTestResult> validate_features() override;
    std::vector<MaterialCompatibilityResult> validate_materials() override;
    bool is_compatible_with_gcode(const std::string& gcode_content) const override;

private:
    // Ender 3-specific validation
    bool validate_marlin_compatibility(const std::string& gcode_content) const;
    bool validate_basic_features(const std::string& gcode_content) const;
    bool validate_simplified_gcode(const std::string& gcode_content) const;
};

// Generic Printer Validator
class GenericPrinterValidator : public IPrinterValidator {
public:
    PrinterCapabilities get_capabilities() const override;
    std::string get_printer_name() const override;
    PrinterValidationResult validate_print_job(
        const std::string& gcode_file,
        const PrinterValidationConfig& config) override;
    std::vector<FeatureTestResult> validate_features() override;
    std::vector<MaterialCompatibilityResult> validate_materials() override;
    bool is_compatible_with_gcode(const std::string& gcode_content) const override;

private:
    // Generic validation
    bool validate_standard_gcode(const std::string& gcode_content) const;
    bool validate_basic_compatibility(const std::string& gcode_content) const;
    bool validate_common_features(const std::string& gcode_content) const;
};

// Factory functions
std::unique_ptr<PrinterValidationTestSuite> create_printer_validation_test_suite(
    const PrinterValidationConfig& config = PrinterValidationConfig());

std::unique_ptr<IPrinterValidator> create_printer_validator(const std::string& printer_name);

// Convenience functions
PrinterValidationResult validate_printer_compatibility(
    const std::string& printer_name,
    const std::string& gcode_file,
    const PrinterValidationConfig& config = PrinterValidationConfig());

bool is_printer_compatible_with_gcode(
    const std::string& printer_name,
    const std::string& gcode_file);

} // namespace testing
} // namespace turbo_snail

#endif // TURBOSNAIL_PRINTER_VALIDATION_TEST_SUITE_HPP