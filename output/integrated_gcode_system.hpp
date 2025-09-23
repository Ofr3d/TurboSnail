/**
 * @file integrated_gcode_system.hpp
 * @brief Integrated G-code generation system for TurboSnail
 *
 * Main integration point that coordinates all G-code generation components
 * including validation, optimization, multi-material support, and recovery.
 */

#pragma once

#include "gcode_generator.hpp"
#include "validation/gcode_validator.hpp"
#include "printer_specific/marlin_gcode_generator.hpp"
#include "printer_specific/klipper_gcode_generator.hpp"
#include "recovery/gcode_recovery_system.hpp"
#include "temperature/temperature_manager.hpp"
#include "support/support_generator.hpp"
#include "multi_material_gcode_generator.hpp"
#include "../core/geometry/geometry_types.hpp"
#include "../config/printers/printer_profile.hpp"
#include "../config/gcode/print_config.hpp"
#include <memory>
#include <functional>
#include <chrono>

namespace turbo_snail {
namespace output {

/**
 * @brief Integrated G-code generation result
 */
struct IntegratedGCodeResult {
    // Basic results
    bool success = false;
    std::string gcode;
    std::string error_message;
    std::vector<std::string> warnings;

    // Production statistics
    size_t total_lines = 0;
    double estimated_print_time = 0.0;       // seconds
    double estimated_print_time_min = 0.0;   // minutes
    double filament_used_mm = 0.0;           // mm
    double filament_used_grams = 0.0;        // grams
    double estimated_cost = 0.0;              // currency
    size_t layer_count = 0;

    // Advanced statistics
    size_t total_moves = 0;
    size_t extrusion_moves = 0;
    size_t travel_moves = 0;
    size_t retraction_count = 0;
    size_t tool_changes = 0;
    double total_support_volume = 0.0;

    // Quality metrics
    double quality_score = 0.0;              // 0-100 quality score
    double reliability_score = 0.0;           // 0-100 reliability score
    double efficiency_score = 0.0;            // 0-100 efficiency score

    // Validation results
    validation::GCodeValidationResult validation_result;
    bool is_valid_gcode = false;

    // Performance metrics
    double generation_time = 0.0;             // seconds
    double optimization_time = 0.0;           // seconds
    double validation_time = 0.0;             // seconds
    std::map<std::string, double> performance_metrics;

    // Multi-material information
    std::map<int, double> material_usage_mm;
    std::map<int, double> material_usage_grams;
    std::map<int, std::string> material_names;

    // Support structure information
    support::SupportStructure support_structure;
    double support_removal_time = 0.0;        // minutes
    double support_material_usage = 0.0;       // mm

    // Recovery information
    recovery::PrintState final_print_state;
    bool recovery_enabled = false;

    // Generation timestamp
    std::chrono::system_clock::time_point generation_timestamp;
    std::string generator_version = "TurboSnail v1.0.0";

    IntegratedGCodeResult() = default;
};

/**
 * @brief Integrated G-code system configuration
 */
struct IntegratedGCodeSystemConfig {
    // Core settings
    bool enable_validation = true;              // Enable G-code validation
    bool enable_optimization = true;            // Enable industrial optimization
    bool enable_multi_material = false;          // Enable multi-material support
    bool enable_recovery = true;                 // Enable recovery system
    bool enable_support_generation = true;      // Enable support generation

    // Validation settings
    validation::GCodeValidationParams validation_params;

    // Optimization settings
    bool enable_motion_optimization = true;     // Enable motion optimization
    bool enable_speed_optimization = true;      // Enable speed optimization
    bool enable_quality_optimization = true;     // Enable quality optimization

    // Multi-material settings
    std::string multi_material_system = "generic"; // "bambu_ams", "prusa_mmu", "generic"

    // Recovery settings
    recovery::RecoveryConfig recovery_config;

    // Temperature settings
    temperature::TemperatureManagerConfig temperature_config;

    // Support settings
    support::SupportGenerationConfig support_config;

    // Progress tracking
    bool enable_progress_tracking = true;
    bool enable_detailed_logging = true;

    // Validation
    bool validate() const;
    std::vector<std::string> get_validation_errors() const;
};

/**
 * @brief Main integrated G-code generation system
 *
 * This is the primary entry point for G-code generation in TurboSnail.
 * It coordinates all subsystems including:
 * - Core G-code generation
 * - Validation and error checking
 * - Industrial optimization
 * - Multi-material support
 * - Recovery system
 * - Temperature management
 * - Support generation
 */
class IntegratedGCodeSystem {
public:
    explicit IntegratedGCodeSystem(const IntegratedGCodeSystemConfig& config = IntegratedGCodeSystemConfig());
    ~IntegratedGCodeSystem();

    /**
     * @brief Initialize the integrated system
     */
    bool initialize();

    /**
     * @brief Generate complete G-code with all features
     * @param model_mesh Input model mesh
     * @param print_config Print configuration
     * @param printer_profile Printer profile
     * @return Complete integrated G-code result
     */
    IntegratedGCodeResult generate_complete_gcode(
        const geometry::Mesh& model_mesh,
        const config::PrintConfig& print_config,
        const config::PrinterProfile& printer_profile);

    /**
     * @brief Generate G-code with specific features enabled
     * @param model_mesh Input model mesh
     * @param print_config Print configuration
     * @param printer_profile Printer profile
     * @param features Specific features to enable
     * @return Integrated G-code result
     */
    IntegratedGCodeResult generate_feature_specific_gcode(
        const geometry::Mesh& model_mesh,
        const config::PrintConfig& print_config,
        const config::PrinterProfile& printer_profile,
        const std::vector<std::string>& features);

    /**
     * @brief Generate printer-optimized G-code
     * @param model_mesh Input model mesh
     * @param print_config Print configuration
     * @param printer_profile Printer profile
     * @return Printer-optimized G-code result
     */
    IntegratedGCodeResult generate_printer_optimized_gcode(
        const geometry::Mesh& model_mesh,
        const config::PrintConfig& print_config,
        const config::PrinterProfile& printer_profile);

    /**
     * @brief Validate and optimize existing G-code
     * @param gcode_input Input G-code string
     * @param printer_profile Printer profile for validation
     * @return Optimized and validated G-code result
     */
    IntegratedGCodeResult optimize_existing_gcode(
        const std::string& gcode_input,
        const config::PrinterProfile& printer_profile);

    /**
     * @brief Generate production report
     */
    std::string generate_production_report(const IntegratedGCodeResult& result);

    /**
     * @brief Generate G-code analysis report
     */
    std::string generate_analysis_report(const IntegratedGCodeResult& result);

    /**
     * @brief Get system capabilities
     */
    std::vector<std::string> get_system_capabilities() const;

    /**
     * @brief Set progress callback
     */
    void set_progress_callback(std::function<void(double, const std::string&)> callback);

    /**
     * @brief Enable/disable system features
     */
    void enable_validation(bool enable);
    void enable_optimization(bool enable);
    void enable_multi_material(bool enable);
    void enable_recovery(bool enable);
    void enable_support_generation(bool enable);

    /**
     * @brief Get system status
     */
    std::map<std::string, std::string> get_system_status() const;

    /**
     * @brief Get performance statistics
     */
    std::map<std::string, double> get_performance_statistics() const;

private:
    IntegratedGCodeSystemConfig config_;
    std::function<void(double, const std::string&)> progress_callback_;

    // Subsystem components
    std::unique_ptr<GCodeGenerator> base_generator_;
    std::unique_ptr<validation::GCodeValidator> validator_;
    std::unique_ptr<optimization::IndustrialOptimizationManager> optimizer_;
    std::unique_ptr<MultiMaterialGCodeGenerator> multi_material_generator_;
    std::unique_ptr<recovery::GCodeRecoverySystem> recovery_system_;
    std::unique_ptr<temperature::TemperatureManager> temperature_manager_;
    std::unique_ptr<support::SupportGenerator> support_generator_;

    // Printer-specific generators
    std::unique_ptr<MarlinGCodeGenerator> marlin_generator_;
    std::unique_ptr<KlipperGCodeGenerator> klipper_generator_;

    // System state
    bool initialized_ = false;
    std::map<std::string, bool> feature_status_;
    std::chrono::system_clock::time_point system_start_time_;

    // Core generation pipeline
    IntegratedGCodeResult execute_generation_pipeline(
        const geometry::Mesh& model_mesh,
        const config::PrintConfig& print_config,
        const config::PrinterProfile& printer_profile);

    // Pipeline stages
    IntegratedGCodeResult stage_preprocessing(
        const geometry::Mesh& model_mesh,
        const config::PrintConfig& print_config,
        const config::PrinterProfile& printer_profile);

    IntegratedGCodeResult stage_slicing(
        const geometry::Mesh& model_mesh,
        const config::PrintConfig& print_config,
        const config::PrinterProfile& printer_profile);

    IntegratedGCodeResult stage_support_generation(
        const IntegratedGCodeResult& previous_result,
        const config::PrintConfig& print_config);

    IntegratedGCodeResult stage_temperature_planning(
        const IntegratedGCodeResult& previous_result,
        const config::PrintConfig& print_config,
        const config::PrinterProfile& printer_profile);

    IntegratedGCodeResult stage_gcode_generation(
        const IntegratedGCodeResult& previous_result,
        const config::PrintConfig& print_config,
        const config::PrinterProfile& printer_profile);

    IntegratedGCodeResult stage_optimization(
        const IntegratedGCodeResult& previous_result,
        const config::PrintConfig& print_config);

    IntegratedGCodeResult stage_validation(
        const IntegratedGCodeResult& previous_result,
        const config::PrinterProfile& printer_profile);

    IntegratedGCodeResult stage_recovery_setup(
        const IntegratedGCodeResult& previous_result);

    // Printer-specific selection
    std::unique_ptr<GCodeGenerator> select_printer_generator(
        const config::PrinterProfile& printer_profile);

    // Result aggregation and analysis
    void aggregate_statistics(IntegratedGCodeResult& result);
    void calculate_quality_scores(IntegratedGCodeResult& result);
    void generate_system_metrics(IntegratedGCodeResult& result);

    // Utility methods
    void update_progress(double progress, const std::string& stage);
    void log_system_event(const std::string& event, const std::string& details) const;
    std::string generate_system_header(const config::PrinterProfile& printer_profile) const;
    std::string generate_system_footer(const IntegratedGCodeResult& result) const;

    // Error handling and validation
    bool validate_system_configuration() const;
    bool validate_input_parameters(
        const geometry::Mesh& model_mesh,
        const config::PrintConfig& print_config,
        const config::PrinterProfile& printer_profile,
        std::string& error_message) const;
};

/**
 * @brief Factory functions for common configurations
 */
namespace integrated_system_factory {
    /**
     * @brief Create production configuration
     */
    IntegratedGCodeSystemConfig create_production_config();

    /**
     * @brief Create development configuration
     */
    IntegratedGCodeSystemConfig create_development_config();

    /**
     * @brief Create quality-focused configuration
     */
    IntegratedGCodeSystemConfig create_quality_config();

    /**
     * @brief Create speed-focused configuration
     */
    IntegratedGCodeSystemConfig create_speed_config();

    /**
     * @brief Create balanced configuration
     */
    IntegratedGCodeSystemConfig create_balanced_config();
}

/**
 * @brief System utilities and diagnostics
 */
namespace integrated_system_utils {
    /**
     * @brief Get system information
     */
    std::map<std::string, std::string> get_system_information();

    /**
     * @brief Run system diagnostics
     */
    std::map<std::string, bool> run_system_diagnostics();

    /**
     * @brief Get system performance baseline
     */
    std::map<std::string, double> get_performance_baseline();

    /**
     * @brief Generate system health report
     */
    std::string generate_health_report(const IntegratedGCodeSystem& system);

    /**
     * @brief Optimize system configuration
     */
    IntegratedGCodeSystemConfig optimize_system_configuration(
        const IntegratedGCodeSystemConfig& current_config,
        const std::map<std::string, double>& performance_goals);
}

} // namespace output
} // namespace turbo_snail