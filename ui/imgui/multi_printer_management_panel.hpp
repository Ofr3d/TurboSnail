#pragma once

#include <string>
#include <vector>
#include <memory>
#include <map>
#include <chrono>
#include <functional>

#include "../../printer/management/printer_manager.hpp"
#include "../imgui/imgui.h"
#include "../imgui/imgui_stdlib.h"

namespace turbo_snail::ui {

// Management view modes
enum class ManagementViewMode {
    DASHBOARD,
    JOB_QUEUE,
    MONITORING,
    SCHEDULING,
    ANALYTICS
};

// Queue view modes
enum class QueueViewMode {
    ALL_PRINTERS,
    SINGLE_PRINTER,
    GROUP_VIEW,
    TIMELINE_VIEW
};

// Job filter options
struct JobFilterOptions {
    std::string search_text;
    std::string printer_filter;
    std::string status_filter;
    std::string material_filter;
    std::chrono::system_clock::time_point date_from;
    std::chrono::system_clock::time_point date_to;
    bool show_completed = true;
    bool show_failed = true;
    bool show_active = true;
    bool show_queued = true;
};

// Job statistics
struct JobStatistics {
    int total_jobs = 0;
    int completed_jobs = 0;
    int failed_jobs = 0;
    int active_jobs = 0;
    int queued_jobs = 0;

    double completion_rate = 0.0;
    double average_print_time = 0.0;
    double total_filament_used = 0.0;
    std::chrono::system_clock::time_point oldest_job;
    std::chrono::system_clock::time_point newest_job;

    // By printer
    std::map<std::string, int> printer_job_counts;
    std::map<std::string, double> printer_success_rates;

    // By material
    std::map<std::string, double> material_usage;
};

// Queue management actions
enum class QueueAction {
    PAUSE_QUEUE,
    RESUME_QUEUE,
    CANCEL_ALL_JOBS,
    REORDER_JOBS,
    BATCH_PROCESS,
    EXPORT_QUEUE,
    IMPORT_QUEUE
};

// Schedule visualization data
struct ScheduleVisualization {
    std::string printer_id;
    std::string printer_name;
    std::vector<std::pair<std::chrono::system_clock::time_point, std::chrono::system_clock::time_point>> job_slots;
    std::vector<std::string> job_names;
    std::vector<ImVec4> job_colors;
    std::chrono::system_clock::time_point view_start;
    std::chrono::system_clock::time_point view_end;
};

// Multi-printer management panel
class MultiPrinterManagementPanel {
public:
    MultiPrinterManagementPanel();
    ~MultiPrinterManagementPanel();

    void render();
    void set_visible(bool visible) { visible_ = visible; }
    bool is_visible() const { return visible_; }

    // View management
    void set_view_mode(ManagementViewMode mode);
    ManagementViewMode get_view_mode() const;
    void set_queue_view_mode(QueueViewMode mode);
    QueueViewMode get_queue_view_mode() const;

    // Printer selection
    void select_printer(const std::string& printer_id);
    void select_printers(const std::vector<std::string>& printer_ids);
    void clear_selection();
    std::vector<std::string> get_selected_printers() const;

    // Job management
    bool enqueue_job(const turbo_snail::printer::management::QueueItem& job);
    bool dequeue_job(const std::string& job_id);
    bool prioritize_job(const std::string& job_id, int priority);
    bool schedule_job(const std::string& job_id, const std::chrono::system_clock::time_point& start_time);
    bool cancel_job(const std::string& job_id);
    bool pause_job(const std::string& job_id);
    bool resume_job(const std::string& job_id);

    // Queue management
    bool pause_queue(const std::string& printer_id = "");
    bool resume_queue(const std::string& printer_id = "");
    bool reorder_jobs(const std::vector<std::string>& job_order);
    bool export_queue(const std::string& file_path);
    bool import_queue(const std::string& file_path);

    // Batch operations
    bool batch_cancel_jobs(const std::vector<std::string>& job_ids);
    bool batch_prioritize_jobs(const std::vector<std::string>& job_ids, int priority);
    bool batch_reschedule_jobs(const std::vector<std::string>& job_ids, const std::chrono::system_clock::time_point& new_time);

    // Event callbacks
    using JobActionCallback = std::function<void(const std::string&, const std::string&)>;
    using QueueStatusCallback = std::function<void(const std::string&, bool)>;
    using PrinterSelectedCallback = std::function<void(const std::vector<std::string>&)>;

    void set_job_action_callback(JobActionCallback callback);
    void set_queue_status_callback(QueueStatusCallback callback);
    void set_printer_selected_callback(PrinterSelectedCallback callback);

private:
    // UI state
    bool visible_ = false;
    ManagementViewMode view_mode_ = ManagementViewMode::DASHBOARD;
    QueueViewMode queue_view_mode_ = QueueViewMode::ALL_PRINTERS;

    // Selection state
    std::vector<std::string> selected_printer_ids_;
    std::string hovered_printer_id_;
    std::string selected_job_id_;
    std::vector<std::string> selected_job_ids_;

    // Data
    std::vector<turbo_snail::printer::management::ManagedPrinter> managed_printers_;
    std::vector<turbo_snail::printer::management::QueueItem> queue_items_;
    JobStatistics job_statistics_;

    // Filter options
    JobFilterOptions job_filter_;
    std::string printer_search_text_;
    std::string job_search_text_;

    // Queue state
    bool queue_paused_ = false;
    std::string paused_printer_id_; // Empty means all printers
    bool auto_refresh_ = true;
    double last_refresh_time_ = 0.0;
    double refresh_interval_ = 2.0; // seconds

    // Scheduling
    std::chrono::system_clock::time_point schedule_view_start_;
    std::chrono::system_clock::time_point schedule_view_end_;
    bool show_weekend_ = true;
    bool show_legend_ = true;

    // UI layout
    ImVec2 panel_size_{1200, 800};
    float sidebar_width_ = 250.0f;
    float timeline_height_ = 200.0f;
    bool show_statistics_ = true;
    bool show_timeline_ = true;
    bool show_filters_ = true;

    // Dialog state
    bool show_job_details_ = false;
    bool show_schedule_dialog_ = false;
    bool show_batch_dialog_ = false;
    bool show_export_dialog_ = false;

    // Event callbacks
    JobActionCallback job_action_callback_;
    QueueStatusCallback queue_status_callback_;
    PrinterSelectedCallback printer_selected_callback_;

    // Printer manager reference
    turbo_snail::printer::management::PrinterManager& printer_manager_;

    // UI rendering methods
    void render_header();
    void render_toolbar();
    void render_view_mode_selector();
    void render_action_buttons();
    void render_search_and_filter();

    void render_main_content();
    void render_dashboard_view();
    void render_job_queue_view();
    void render_monitoring_view();
    void render_scheduling_view();
    void render_analytics_view();

    // Dashboard components
    void render_overview_cards();
    void render_printer_status_grid();
    void render_active_jobs_summary();
    void render_queue_summary();
    void render_system_health_indicators();

    // Job queue components
    void render_job_queue_table();
    void render_job_queue_timeline();
    void render_job_queue_filters();
    void render_queue_statistics();
    void render_batch_operations();

    // Monitoring components
    void render_real_time_monitoring();
    void render_printer_health_grid();
    void render_job_progress_grid();
    void render_alert_stream();
    void render_performance_metrics();

    // Scheduling components
    void render_schedule_calendar();
    void render_schedule_timeline();
    void render_resource_utilization();
    void render_conflict_detection();
    void render_optimization_suggestions();

    // Analytics components
    void render_performance_charts();
    void render_utilization_analytics();
    void render_failure_analysis();
    void render_efficiency_metrics();
    void render_predictive_insights();

    // Individual item rendering
    void render_printer_card(const turbo_snail::printer::management::ManagedPrinter& printer);
    void render_job_row(const turbo_snail::printer::management::QueueItem& job);
    void render_job_card(const turbo_snail::printer::management::QueueItem& job);
    void render_schedule_slot(const ScheduleVisualization& slot, const ImVec2& position);

    void render_job_details_dialog(const turbo_snail::printer::management::QueueItem& job);
    void render_schedule_job_dialog(const std::string& job_id);
    void render_batch_operations_dialog();
    void render_export_queue_dialog();

    // Action buttons and controls
    void render_job_actions(const std::string& job_id);
    void render_queue_actions(const std::string& printer_id = "");
    void render_printer_actions(const std::string& printer_id);
    void render_batch_actions();

    // Context menus
    void render_job_context_menu(const std::string& job_id);
    void render_printer_context_menu(const std::string& printer_id);
    void render_queue_context_menu();

    // Data processing and updates
    void update_printer_data();
    void update_queue_data();
    void update_statistics();
    void apply_filters();

    std::vector<turbo_snail::printer::management::ManagedPrinter> get_filtered_printers() const;
    std::vector<turbo_snail::printer::management::QueueItem> get_filtered_jobs() const;
    JobStatistics calculate_job_statistics(const std::vector<turbo_snail::printer::management::QueueItem>& jobs) const;

    // Schedule visualization
    ScheduleVisualization create_schedule_visualization(const std::string& printer_id) const;
    void render_schedule_grid(const std::vector<ScheduleVisualization>& schedule);
    void render_schedule_legend(const std::vector<ScheduleVisualization>& schedule);

    // Job management operations
    void execute_job_action(const std::string& job_id, const std::string& action);
    void execute_queue_action(QueueAction action, const std::string& printer_id = "");
    void execute_batch_action(const std::string& action, const std::vector<std::string>& job_ids);

    // Queue operations
    void move_job_up(const std::string& job_id);
    void move_job_down(const std::string& job_id);
    void move_job_to_position(const std::string& job_id, int new_position);

    // Scheduling operations
    void auto_schedule_jobs();
    void optimize_schedule();
    void detect_schedule_conflicts();
    std::vector<std::string> get_schedule_conflicts() const;

    // Analytics calculations
    std::map<std::string, double> calculate_printer_utilization() const;
    std::map<std::string, double> calculate_material_efficiency() const;
    std::vector<std::string> get_bottleneck_printers() const;
    std::vector<std::string> get_performance_recommendations() const;

    // Chart rendering
    void render_utilization_chart(const std::map<std::string, double>& utilization);
    void render_success_rate_chart(const std::map<std::string, double>& success_rates);
    void render_print_time_chart(const std::vector<std::pair<std::chrono::system_clock::time_point, double>>& print_times);
    void render_failure_analysis_chart(const std::map<std::string, int>& failure_reasons);

    // Timeline and scheduling
    void render_timeline_header(const std::chrono::system_clock::time_point& start,
                                const std::chrono::system_clock::time_point& end);
    ImVec2 time_to_position(const std::chrono::system_clock::time_point& time,
                            const std::chrono::system_clock::time_point& start,
                            const std::chrono::system_clock::time_point& end,
                            const ImVec2& area_size) const;
    std::chrono::system_clock::time_point position_to_time(const ImVec2& position,
                                                           const std::chrono::system_clock::time_point& start,
                                                           const std::chrono::system_clock::time_point& end,
                                                           const ImVec2& area_size) const;

    // UI helpers
    void render_status_badge(const std::string& text, const ImVec4& color);
    void render_priority_badge(int priority);
    void render_progress_bar(float progress, const ImVec2& size);
    void render_time_remaining(const std::chrono::system_clock::time_point& end_time);
    void render_duration(const std::chrono::seconds& duration);

    ImVec4 get_job_status_color(const turbo_snail::printer::management::QueueItem& job) const;
    std::string get_job_status_text(const turbo_snail::printer::management::QueueItem& job) const;
    ImVec4 get_health_color(turbo_snail::printer::management::PrinterHealth health) const;

    // Input handling
    void handle_job_click(const std::string& job_id);
    void handle_job_double_click(const std::string& job_id);
    void handle_job_right_click(const std::string& job_id);
    void handle_printer_click(const std::string& printer_id);
    void handle_schedule_click(const ImVec2& position);

    // Dialog and interaction
    void show_job_schedule_dialog(const std::string& job_id);
    void show_batch_dialog();
    void show_export_dialog();
    void process_schedule_dialog_result();
    void process_batch_dialog_result();

    // Drag and drop
    bool is_dragging_job_ = false;
    std::string dragged_job_id_;
    void handle_job_drag_start(const std::string& job_id);
    void handle_job_drag_end();
    void handle_job_drop(const std::string& target_printer_id, int position);

    // Layout calculations
    ImVec2 calculate_grid_layout(int count, const ImVec2& item_size, float spacing) const;
    ImVec2 get_timeline_area_size() const;
    int get_visible_timeline_hours() const;

    // Filtering and search
    bool matches_job_filter(const turbo_snail::printer::management::QueueItem& job) const;
    bool matches_printer_filter(const turbo_snail::printer::management::ManagedPrinter& printer) const;
    void clear_all_filters();

    // Utility methods
    std::string format_duration(const std::chrono::seconds& duration) const;
    std::string format_time_point(const std::chrono::system_clock::time_point& time) const;
    std::string format_file_size(size_t size) const;
    int get_job_position(const std::string& job_id) const;

    // Performance optimization
    void enable_optimized_rendering(bool enable);
    void update_rendering_cache();
    bool is_item_visible(const std::string& item_id) const;
};

// Job batch processor
class JobBatchProcessor {
public:
    struct BatchJob {
        std::string gcode_file;
        std::string name;
        int copies = 1;
        std::string material;
        std::vector<std::string> target_printers;
        std::map<std::string, std::string> settings;
    };

    static void render_batch_dialog();
    static bool process_batch(const std::vector<BatchJob>& batch_jobs);
    static std::vector<std::string> estimate_batch_time(const std::vector<BatchJob>& batch_jobs);

private:
    static std::vector<BatchJob> batch_jobs_;
    static bool show_progress_;
    static float batch_progress_;
    static std::string batch_status_;

    static void render_batch_job_list();
    static void render_batch_settings();
    static void render_batch_progress();
    static void render_batch_summary();
};

// Queue optimization service
class QueueOptimizationService {
public:
    struct OptimizationResult {
        std::vector<std::string> optimal_order;
        double estimated_time_saving = 0.0;
        double estimated_efficiency_improvement = 0.0;
        std::vector<std::string> recommendations;
    };

    static OptimizationResult optimize_queue(const std::vector<turbo_snail::printer::management::QueueItem>& jobs,
                                           const std::vector<turbo_snail::printer::management::ManagedPrinter>& printers);
    static bool apply_optimization(const OptimizationResult& result);
    static std::vector<std::string> get_queue_bottlenecks();
    static std::map<std::string, double> calculate_printer_load_balance();

private:
    static OptimizationResult calculate_optimal_order(
        const std::vector<turbo_snail::printer::management::QueueItem>& jobs,
        const std::vector<turbo_snail::printer::management::ManagedPrinter>& printers);
    static double estimate_job_duration(const turbo_snail::printer::management::QueueItem& job,
                                       const turbo_snail::printer::management::ManagedPrinter& printer);
};

} // namespace turbo_snail::ui