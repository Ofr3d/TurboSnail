/**
 * @file progress_display.hpp
 * @brief Progress display and status component
 *
 * This component provides visual feedback for long-running operations
 * like slicing, file loading, and G-code generation.
 */

#pragma once

#include <string>
#include <functional>
#include <chrono>
#include <vector>

namespace turbo_snail {

/**
 * @enum ProgressStage
 * @brief Different stages of operation
 */
enum class ProgressStage {
    IDLE,
    FILE_LOADING,
    MESH_PROCESSING,
    SLICE_PREPARATION,
    LAYER_GENERATION,
    INFILL_GENERATION,
    SUPPORT_GENERATION,
    GCODE_GENERATION,
    EXPORTING,
    COMPLETED,
    ERROR
};

/**
 * @struct ProgressInfo
 * @brief Information about current progress
 */
struct ProgressInfo {
    ProgressStage stage = ProgressStage::IDLE;
    double progress = 0.0;          // 0.0 to 1.0
    std::string current_task;       // Current task description
    std::string status_message;    // Detailed status message
    std::string error_message;      // Error message if any
    size_t items_processed = 0;    // Number of items processed
    size_t total_items = 0;        // Total number of items
    double elapsed_time = 0.0;      // Elapsed time in seconds
    double estimated_remaining = 0.0; // Estimated remaining time
};

/**
 * @struct ProgressStageInfo
 * @brief Information about a specific progress stage
 */
struct ProgressStageInfo {
    ProgressStage stage;
    std::string name;
    std::string description;
    double weight;  // Relative weight for overall progress calculation
};

/**
 * @class ProgressDisplay
 * @brief Progress display and status component
 */
class ProgressDisplay {
public:
    ProgressDisplay();
    ~ProgressDisplay();

    /**
     * @brief Initialize progress display
     * @param enable_detailed_logging Enable detailed logging
     */
    void initialize(bool enable_detailed_logging = false);

    /**
     * @brief Render progress display
     * @param width Display width
     * @param height Display height
     * @param force_show Force show even if not active
     */
    void render(float width, float height, bool force_show = false);

    /**
     * @brief Start a new operation
     * @param operation_name Name of the operation
     * @param total_items Total number of items to process
     */
    void start_operation(const std::string& operation_name, size_t total_items = 0);

    /**
     * @brief Update progress
     * @param stage Current progress stage
     * @param progress Progress value (0.0 to 1.0)
     * @param message Optional status message
     */
    void update_progress(ProgressStage stage, double progress, const std::string& message = "");

    /**
     * @brief Update item count
     * @param items_processed Number of items processed
     */
    void update_item_count(size_t items_processed);

    /**
     * @brief Set status message
     * @param message Status message
     */
    void set_status_message(const std::string& message);

    /**
     * @brief Set error message
     * @param message Error message
     */
    void set_error(const std::string& message);

    /**
     * @brief Complete current operation
     * @param success Whether operation completed successfully
     */
    void complete_operation(bool success = true);

    /**
     * @brief Cancel current operation
     */
    void cancel_operation();

    /**
     * @brief Check if operation is in progress
     * @return true if operation is active
     */
    bool is_active() const { return is_active_; }

    /**
     * @brief Check if operation was completed
     * @return true if operation completed
     */
    bool is_completed() const { return is_completed_; }

    /**
     * @brief Check if operation was cancelled
     * @return true if operation was cancelled
     */
    bool is_cancelled() const { return is_cancelled_; }

    /**
     * @brief Get current progress info
     * @return Reference to current progress info
     */
    const ProgressInfo& get_progress_info() const { return progress_info_; }

    /**
     * @brief Set progress callback
     * @param callback Function to call when progress updates
     */
    void set_progress_callback(std::function<void(const ProgressInfo&)> callback) {
        progress_callback_ = callback;
    }

    /**
     * @brief Set cancel callback
     * @param callback Function to call when cancel is requested
     */
    void set_cancel_callback(std::function<void()> callback) {
        cancel_callback_ = callback;
    }

    /**
     * @brief Enable/disable detailed logging
     * @param enabled Whether to enable detailed logging
     */
    void set_detailed_logging(bool enabled) { detailed_logging_ = enabled; }

    /**
     * @brief Add custom progress stage
     * @param stage_info Stage information to add
     */
    void add_custom_stage(const ProgressStageInfo& stage_info);

    /**
     * @brief Get estimated time remaining string
     * @return Formatted time remaining string
     */
    std::string get_time_remaining_string() const;

    /**
     * @brief Get formatted elapsed time string
     * @return Formatted elapsed time string
     */
    std::string get_elapsed_time_string() const;

private:
    /**
     * @brief Initialize default progress stages
     */
    void initialize_default_stages();

    /**
     * @brief Calculate overall progress
     * @return Overall progress value (0.0 to 1.0)
     */
    double calculate_overall_progress() const;

    /**
     * @brief Format time duration as string
     * @param seconds Time in seconds
     * @return Formatted time string
     */
    std::string format_time(double seconds) const;

    /**
     * @brief Get stage name
     * @param stage Progress stage
     * @return Stage name
     */
    std::string get_stage_name(ProgressStage stage) const;

    /**
     * @brief Get stage description
     * @param stage Progress stage
     * @return Stage description
     */
    std::string get_stage_description(ProgressStage stage) const;

    /**
     * @brief Log progress update
     * @param progress Current progress info
     */
    void log_progress(const ProgressInfo& progress);

    // Member variables
    ProgressInfo progress_info_;
    std::vector<ProgressStageInfo> stage_info_;

    std::function<void(const ProgressInfo&)> progress_callback_;
    std::function<void()> cancel_callback_;

    // Timing
    std::chrono::steady_clock::time_point start_time_;
    std::chrono::steady_clock::time_point last_progress_update_;

    // State
    bool is_active_;
    bool is_completed_;
    bool is_cancelled_;
    bool detailed_logging_;
    bool show_cancellation_button_;

    // Configuration
    double progress_update_interval_;  // Minimum time between progress updates
    std::string current_operation_name_;
};

/**
 * @brief Helper function to create default progress display
 * @return Unique pointer to ProgressDisplay instance
 */
std::unique_ptr<ProgressDisplay> create_progress_display();

} // namespace turbo_snail