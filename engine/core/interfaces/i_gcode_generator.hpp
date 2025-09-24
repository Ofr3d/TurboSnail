/**
 * @file i_gcode_generator.hpp
 * @brief Interface for G-code generation functionality
 */

#pragma once

#include <string>
#include <vector>
#include <memory>

namespace turbo_snail {

// Forward declarations
struct Layer;
struct GCodeSettings;
struct GCodeGenerationResult;

/**
 * @brief Interface for G-code generation functionality
 *
 * This interface defines the contract for converting sliced layers into
 * printer-specific G-code commands.
 */
class IGCodeGenerator {
public:
    virtual ~IGCodeGenerator() = default;

    /**
     * @brief Generate G-code from sliced layers
     * @param layers Vector of sliced layers
     * @param layer_heights Corresponding Z coordinates for each layer
     * @param settings G-code generation parameters
     * @return GCodeGenerationResult containing the generated G-code
     */
    virtual GCodeGenerationResult generate_gcode(
        const std::vector<Layer>& layers,
        const std::vector<double>& layer_heights,
        const GCodeSettings& settings) = 0;

    /**
     * @brief Validate G-code settings
     * @param settings Settings to validate
     * @return true if valid, false otherwise
     */
    virtual bool validate_settings(const GCodeSettings& settings) const = 0;

    /**
     * @brief Get estimated print time for generated G-code
     * @param gcode_content The G-code content
     * @return Estimated print time in seconds
     */
    virtual double estimate_print_time(const std::string& gcode_content) const = 0;

    /**
     * @brief Get estimated filament usage for generated G-code
     * @param gcode_content The G-code content
     * @return Estimated filament usage in millimeters
     */
    virtual double estimate_filament_usage(const std::string& gcode_content) const = 0;

    /**
     * @brief Optimize G-code for better print quality and speed
     * @param gcode_content Original G-code content
     * @param settings Optimization parameters
     * @return Optimized G-code content
     */
    virtual std::string optimize_gcode(const std::string& gcode_content,
                                       const GCodeSettings& settings) = 0;

    /**
     * @brief Add support structures to G-code
     * @param gcode_content Original G-code content
     * @param settings Settings including support parameters
     * @return G-code content with support structures
     */
    virtual std::string add_support_structures(const std::string& gcode_content,
                                               const GCodeSettings& settings) = 0;
};

/**
 * @brief Interface for printer-specific G-code generation
 */
class IPrinterGCodeGenerator : public IGCodeGenerator {
public:
    ~IPrinterGCodeGenerator() override = default;

    /**
     * @brief Set printer profile
     * @param printer_profile_name Name of the printer profile
     * @return true if successful, false otherwise
     */
    virtual bool set_printer_profile(const std::string& printer_profile_name) = 0;

    /**
     * @brief Get list of supported printer profiles
     * @return Vector of supported printer profile names
     */
    virtual std::vector<std::string> get_supported_printers() const = 0;

    /**
     * @brief Validate G-code for specific printer
     * @param gcode_content G-code content to validate
     * @return Validation result with error messages if any
     */
    virtual struct ValidationResult {
        bool is_valid;
        std::vector<std::string> error_messages;
        std::vector<std::string> warning_messages;
    } validate_for_printer(const std::string& gcode_content) = 0;
};

/**
 * @brief Factory interface for creating G-code generators
 */
class IGCodeGeneratorFactory {
public:
    virtual ~IGCodeGeneratorFactory() = default;

    /**
     * @brief Create a generic G-code generator
     * @return Unique pointer to generic G-code generator
     */
    virtual std::unique_ptr<IGCodeGenerator> create_generic_generator() = 0;

    /**
     * @brief Create a printer-specific G-code generator
     * @param printer_profile_name Name of the printer profile
     * @return Unique pointer to printer-specific G-code generator
     */
    virtual std::unique_ptr<IPrinterGCodeGenerator> create_printer_generator(
        const std::string& printer_profile_name) = 0;

    /**
     * @brief Create the best available G-code generator for given settings
     * @param settings G-code generation settings
     * @return Unique pointer to the best available generator
     */
    virtual std::unique_ptr<IGCodeGenerator> create_best_generator(
        const GCodeSettings& settings) = 0;
};

} // namespace turbo_snail