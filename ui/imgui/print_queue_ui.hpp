/**
 * @file print_queue_ui.hpp
 * @brief PrintQueueUI components for GUI integration
 * @author TurboSnail Production Team
 * @date September 2025
 */

#pragma once

#include "engine/print_queue/print_queue_types.hpp"
#include "engine/print_queue/queue_manager.hpp"
#include <memory>
#include <vector>
#include <functional>

namespace turbo_snail {
namespace ui {

// =============================================================================
// UI Configuration
// =============================================================================

/**
 * @brief Print queue UI configuration
 */
struct PrintQueueUIConfig {
    // Display settings
    bool show_details_panel = true;
    bool show_statistics_panel = true;
    bool show_filter_panel = true;
    bool show_search_bar = true;
    bool show_toolbar = true;

    // Column configuration
    struct ColumnConfig {
        std::string id;
        std::string label;
        float width = 100.0f;
        bool visible = true;
        bool sortable = true;
        bool filterable = true;
    };

    std::vector<ColumnConfig> columns = {
        {"name", "Name", 150.0f, true, true, true},
        {"status", "Status", 100.0f, true, true, true},
        {"priority", "Priority", 80.0f, true, true, true},
        {"progress", "Progress", 120.0f, false, false, false},
        {"estimated_time", "ETA", 100.0f, true, false, true},
        {"created", "Created", 120.0f, true, true, true},
        {"user", "User", 100.0f, true, true, true}
    };

    // Sorting and filtering
    std::string default_sort_column = "created";
    bool sort_ascending = false;
    std::string default_status_filter = "";  // Empty = all statuses

    // Visual settings
    ImVec4 status_color_queued = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);      // White
    ImVec4 status_color_active = ImVec4(0.0f, 1.0f, 0.0f, 1.0f);      // Green
    ImVec4 status_color_completed = ImVec4(0.0f, 0.8f, 0.0f, 1.0f);  // Dark Green
    ImVec4 status_color_failed = ImVec4(1.0f, 0.0f, 0.0f, 1.0f);     // Red
    ImVec4 status_color_paused = ImVec4(1.0f, 1.0f, 0.0f, 1.0f);     // Yellow

    // Row height
    float row_height = 24.0f;
    float header_height = 28.0f;

    // Selection
    bool enable_multi_select = true;
    bool enable_drag_drop = true;
};

// =============================================================================
// UI Events and Callbacks
// =============================================================================

/**
 * @brief UI action types
 */
enum class QueueUIAction {
    JOB_SELECTED,
    JOB_DOUBLE_CLICKED,
    JOB_CONTEXT_MENU,
    ADD_JOB,
    EDIT_JOB,
    DELETE_JOB,
    START_JOB,
    PAUSE_JOB,
    RESUME_JOB,
    CANCEL_JOB,
    RETRY_JOB,
    REPRIORITIZE_JOB,
    QUEUE_PAUSED,
    QUEUE_RESUMED,
    QUEUE_CLEARED,
    REFRESH_QUEUE,
    EXPORT_QUEUE,
    IMPORT_QUEUE,
    FILTER_CHANGED,
    SORT_CHANGED,
    COLUMN_VISIBILITY_CHANGED
};

/**
 * @brief UI event data
 */
struct QueueUIEvent {
    QueueUIAction action;
    std::string job_id;
    std::vector<std::string> job_ids;  // For multi-select actions
    std::string message;
    std::map<std::string, std::string> data;
};

// =============================================================================
// Main Print Queue UI Class
// =============================================================================

/**
 * @brief Comprehensive print queue user interface
 *
 * Features:
 * - Job list with sorting, filtering, and search
 * - Drag-and-drop queue reordering
 * - Multi-selection and batch operations
 * - Real-time progress updates
 * - Context menus and toolbars
 * - Responsive design with customizable columns
 * - Integration with queue management system
 */
class PrintQueueUI {
public:
    using UIEventCallback = std::function<void(const QueueUIEvent&)>;

    // =============================================================================
    // Lifecycle Management
    // =============================================================================

    PrintQueueUI();
    ~PrintQueueUI();

    /**
     * @brief Initialize the UI
     * @param config UI configuration
     * @return True if initialization successful
     */
    bool initialize(const PrintQueueUIConfig& config = PrintQueueUIConfig());

    /**
     * @brief Shutdown the UI
     */
    void shutdown();

    /**
     * @brief Check if UI is initialized
     */
    bool is_initialized() const;

    // =============================================================================
    // Rendering
    // =============================================================================

    /**
     * @brief Render the print queue UI
     * @param available_size Available size for rendering
     */
    void render(const ImVec2& available_size);

    /**
     * @brief Render a compact version for embedding
     * @param available_size Available size for rendering
     */
    void render_compact(const ImVec2& available_size);

    // =============================================================================
    // Event Handling
    // =============================================================================

    /**
     * @brief Set UI event callback
     */
    void set_event_callback(UIEventCallback callback);

    /**
     * @brief Handle external events
     * @param event External event to handle
     */
    void handle_external_event(const QueueUIEvent& event);

    // =============================================================================
    // Job Management
    // =============================================================================

    /**
     * @brief Add job to UI display
     * @param job Job to add
     */
    void add_job(const print_queue::PrintJob& job);

    /**
     * @brief Update job in UI display
     * @param job Job to update
     */
    void update_job(const print_queue::PrintJob& job);

    /**
     * @brief Remove job from UI display
     * @param job_id Job ID to remove
     */
    void remove_job(const std::string& job_id);

    /**
     * @brief Clear all jobs from UI display
     */
    void clear_jobs();

    // =============================================================================
    // Selection and Interaction
    // =============================================================================

    /**
     * @brief Get selected job IDs
     */
    std::vector<std::string> get_selected_jobs() const;

    /**
     * @brief Set selected jobs
     * @param job_ids Job IDs to select
     */
    void set_selected_jobs(const std::vector<std::string>& job_ids);

    /**
     * @brief Clear selection
     */
    void clear_selection();

    /**
     * @brief Select all visible jobs
     */
    void select_all();

    // =============================================================================
    // Filtering and Sorting
    // =============================================================================

    /**
     * @brief Set status filter
     * @param status Status to filter by (empty = all)
     */
    void set_status_filter(const std::string& status);

    /**
     * @brief Set search filter
     * @param search_text Text to search for
     */
    void set_search_filter(const std::string& search_text);

    /**
     * @brief Set sorting
     * @param column Column to sort by
     * @param ascending Sort direction
     */
    void set_sorting(const std::string& column, bool ascending);

    // =============================================================================
    // Configuration
    // =============================================================================

    /**
     * @brief Update UI configuration
     * @param config New configuration
     */
    void update_config(const PrintQueueUIConfig& config);

    /**
     * @brief Get current configuration
     */
    PrintQueueUIConfig get_config() const;

    // =============================================================================
    // UI State
    // =============================================================================

    /**
     * @brief Get UI state as JSON (for persistence)
     */
    std::string get_ui_state() const;

    /**
     * @brief Set UI state from JSON
     */
    bool set_ui_state(const std::string& json_state);

    // =============================================================================
    // Advanced Features
    // =============================================================================

    /**
     * @begin Drag and drop support
     */
    void enable_drag_drop(bool enable);
    bool is_drag_drop_enabled() const;

    /**
     * @brief Context menu support
     */
    void show_context_menu(const std::string& job_id, const ImVec2& position);

    /**
     * @brief Tooltips and help
     */
    void set_tooltip_enabled(bool enable);
    void show_help_panel();

    /**
     * @brief Keyboard shortcuts
     */
    void handle_keyboard_shortcuts();

private:
    // UI state
    PrintQueueUIConfig config_;
    std::vector<print_queue::PrintJob> display_jobs_;
    std::vector<std::string> selected_jobs_;
    std::string status_filter_;
    std::string search_filter_;
    std::string sort_column_;
    bool sort_ascending_;

    // Rendering state
    ImGuiTable* table_ = nullptr;
    std::map<std::string, ImGuiID> job_row_ids_;
    std::chrono::system_clock::time_point last_update_;
    bool needs_refresh_ = true;

    // Drag and drop
    bool drag_drop_enabled_ = false;
    std::string dragged_job_id_;
    ImVec2 drag_start_position_;

    // Context menu
    std::string context_menu_job_id_;
    bool show_context_menu_ = false;
    ImVec2 context_menu_position_;

    // Callbacks
    UIEventCallback event_callback_;

    // Private methods
    void render_header();
    void render_toolbar();
    void render_filter_panel();
    void render_job_table();
    void render_details_panel();
    void render_statistics_panel();
    void render_context_menu();

    void render_job_row(const print_queue::PrintJob& job, int row_index);
    void render_status_cell(const print_queue::PrintJob& job);
    void render_progress_cell(const print_queue::PrintJob& job);
    void render_priority_cell(const print_queue::PrintJob& job);

    void handle_table_row_click(const print_queue::PrintJob& job, int row_index);
    void handle_table_row_double_click(const print_queue::PrintJob& job);
    void handle_context_menu_action(const std::string& action);

    void apply_filters_and_sort();
    std::vector<print_queue::PrintJob> get_filtered_jobs() const;
    void sort_jobs(std::vector<print_queue::PrintJob>& jobs) const;

    ImVec4 get_status_color(print_queue::PrintJobStatus status) const;
    std::string get_status_icon(print_queue::PrintJobStatus status) const;
    std::string format_duration(const std::chrono::seconds& duration) const;
    std::string format_timestamp(const std::chrono::system_clock::time_point& timestamp) const;

    void start_drag_drop(const std::string& job_id);
    void handle_drag_drop();
    void end_drag_drop();

    void emit_event(QueueUIAction action, const std::string& job_id = "",
                   const std::vector<std::string>& job_ids = {},
                   const std::string& message = "",
                   const std::map<std::string, std::string>& data = {});
};

// =============================================================================
// Job Details Panel
// =============================================================================

/**
 * @brief Detailed job information panel
 */
class JobDetailsPanel {
public:
    JobDetailsPanel();
    ~JobDetailsPanel();

    void render(const print_queue::PrintJob& job, const ImVec2& available_size);
    void set_job(const print_queue::PrintJob& job);

private:
    print_queue::PrintJob current_job_;
    std::chrono::system_clock::time_point last_update_;

    void render_basic_info();
    void render_progress_info();
    void render_resource_info();
    void render_dependency_info();
    void render_notification_info();
    void render_action_buttons();
};

// =============================================================================
// Queue Statistics Panel
// =============================================================================

/**
 * @brief Queue statistics and monitoring panel
 */
class QueueStatisticsPanel {
public:
    QueueStatisticsPanel();
    ~QueueStatisticsPanel();

    void render(const print_queue::QueueStatistics& stats, const ImVec2& available_size);
    void update_statistics(const print_queue::QueueStatistics& stats);

private:
    print_queue::QueueStatistics current_stats_;
    std::vector<float> throughput_history_;
    std::vector<float> utilization_history_;
    int max_history_points_ = 100;

    void render_overview_stats();
    void render_performance_charts();
    void render_resource_utilization();
    void render_job_distribution();
    void render_timeline_chart();
};

// =============================================================================
// Job Creation Dialog
// =============================================================================

/**
 * @brief Dialog for creating new print jobs
 */
class JobCreationDialog {
public:
    JobCreationDialog();
    ~JobCreationDialog();

    void render(bool* show);
    bool is_job_created() const;
    print_queue::PrintJob get_created_job() const;

private:
    bool job_created_ = false;
    print_queue::PrintJob created_job_;

    // Form fields
    char job_name_[256] = "";
    char job_description_[512] = "";
    std::vector<std::string> input_files_;
    print_queue::JobPriority priority_ = print_queue::JobPriority::NORMAL;
    int quantity_ = 1;
    char material_[64] = "PLA Standard";
    char printer_profile_[64] = "Default";

    // UI state
    bool show_file_dialog_ = false;
    int selected_priority_index_ = 1;

    void render_basic_fields();
    void render_file_selection();
    void render_priority_selection();
    void render_advanced_options();
    void render_action_buttons();
    void create_job();
    void reset_form();
};

// =============================================================================
// Queue Settings Dialog
// =============================================================================

/**
 * @brief Dialog for configuring queue settings
 */
class QueueSettingsDialog {
public:
    QueueSettingsDialog();
    ~QueueSettingsDialog();

    void render(bool* show, PrintQueueUIConfig& config);

private:
    // Temporary config for editing
    PrintQueueUIConfig edit_config_;

    void render_general_settings();
    void render_column_settings();
    void render_visual_settings();
    void render_action_buttons();
    void reset_to_defaults();
};

// =============================================================================
// Utility Classes
// =============================================================================

/**
 * @brief Search and filter utilities
 */
class QueueSearchFilter {
public:
    static bool matches_search(const print_queue::PrintJob& job, const std::string& search_text);
    static bool matches_status_filter(const print_queue::PrintJob& job, const std::string& status);
    static bool matches_priority_filter(const print_queue::PrintJob& job, const std::string& priority);
    static bool matches_date_filter(const print_queue::PrintJob& job,
                                   const std::chrono::system_clock::time_point& start_date,
                                   const std::chrono::system_clock::time_point& end_date);
};

/**
 * @brief Export utilities
 */
class QueueExport {
public:
    static bool export_to_csv(const std::vector<print_queue::PrintJob>& jobs,
                             const std::string& file_path);
    static bool export_to_json(const std::vector<print_queue::PrintJob>& jobs,
                              const std::string& file_path);
    static bool export_to_html(const std::vector<print_queue::PrintJob>& jobs,
                              const std::string& file_path);
    static bool export_to_pdf(const std::vector<print_queue::PrintJob>& jobs,
                              const std::string& file_path);
};

} // namespace ui
} // namespace turbo_snail