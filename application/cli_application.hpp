/**
 * @file cli_application.hpp
 * @brief Command-line interface application class for TurboSnail
 *
 * This class provides a clean interface for command-line operations
 * using the excellent SlicerApp core functionality.
 */

#pragma once

#include "slicer_app.hpp"
#include "../utils/logging.hpp"

namespace turbo_snail {

/**
 * @class CLIApplication
 * @brief Command-line interface for TurboSnail slicing operations
 *
 * This class wraps the SlicerApp functionality specifically for CLI usage,
 * providing clean error handling, progress reporting, and batch processing.
 */
class CLIApplication {
public:
    CLIApplication();
    ~CLIApplication();

    /**
     * @brief Initialize the CLI application
     * @return true if initialization successful
     */
    bool initialize();

    /**
     * @brief Run the CLI application with given settings
     * @param settings Slicer settings from command line
     * @return Exit code (0 = success, 1 = failure)
     */
    int run(const SlicerSettings& settings);

    /**
     * @brief List available quality presets
     */
    void list_presets() const;

    /**
     * @brief List available materials
     */
    void list_materials() const;

    /**
     * @brief List available printers
     */
    void list_printers() const;

    /**
     * @brief Get application version information
     */
    static std::string get_version();

private:
    /**
     * @brief Validate CLI-specific settings
     * @param settings Settings to validate
     * @return true if settings are valid
     */
    bool validate_settings(const SlicerSettings& settings) const;

    /**
     * @brief Prepare settings for CLI execution
     * @param settings Original settings
     * @return Prepared settings with CLI-specific adjustments
     */
    SlicerSettings prepare_settings(const SlicerSettings& settings) const;

    /**
     * @brief Handle batch processing mode
     * @param settings Batch processing settings
     * @return Exit code
     */
    int handle_batch_mode(const SlicerSettings& settings);

    /**
     * @brief Handle single file processing
     * @param settings Single file settings
     * @return Exit code
     */
    int handle_single_file(const SlicerSettings& settings);

    /**
     * @brief Print slicing results in CLI format
     * @param result Slicing result
     */
    void print_results(const SlicingResult& result) const;

    /**
     * @brief Print error message with consistent formatting
     * @param message Error message
     */
    void print_error(const std::string& message) const;

    /**
     * @brief Print progress information
     * @param message Progress message
     */
    void print_progress(const std::string& message) const;

    // Member variables
    std::unique_ptr<SlicerApp> slicer_app_;
    utils::Logger& logger_;
    bool initialized_;

    // Progress tracking
    struct ProgressInfo {
        double current_progress;
        std::string current_stage;
        std::chrono::steady_clock::time_point start_time;
    };
    ProgressInfo progress_;
};

} // namespace turbo_snail