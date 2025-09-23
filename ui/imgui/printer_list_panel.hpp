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

// View modes for the printer list
enum class PrinterListViewMode {
    GRID_VIEW,
    LIST_VIEW,
    TILE_VIEW
};

// Filter options
struct PrinterFilterOptions {
    std::string search_text;
    std::string manufacturer_filter;
    std::string group_filter;
    bool online_only = false;
    bool available_only = false;
    bool printing_only = false;
    bool needs_attention_only = false;
    std::vector<std::string> capability_filters;
};

// Sort options
enum class PrinterSortOption {
    NAME_ASC,
    NAME_DESC,
    STATUS_ASC,
    STATUS_DESC,
    LAST_SEEN_ASC,
    LAST_SEEN_DESC,
    HEALTH_ASC,
    HEALTH_DESC
};

// Printer card information
struct PrinterCardInfo {
    std::string id;
    std::string name;
    std::string manufacturer;
    std::string model;
    std::string location;
    std::string group;

    // Status
    bool is_online = false;
    bool is_printing = false;
    bool is_available = true;
    turbo_snail::printer::management::PrinterHealth health = turbo_snail::printer::management::PrinterHealth::UNKNOWN;

    // Connection
    std::string connection_type;
    std::string ip_address;

    // Current job
    std::string current_job_name;
    float job_progress = 0.0f;
    std::chrono::minutes job_time_remaining{0};

    // Maintenance
    bool needs_maintenance = false;
    int overdue_maintenance_days = 0;

    // Statistics
    int total_prints = 0;
    double success_rate = 0.0;
    std::chrono::system_clock::time_point last_used;

    // Visual
    ImVec4 status_color;
    std::string status_text;
    std::vector<std::string> tags;
};

// Main printer list panel
class PrinterListPanel {
public:
    PrinterListPanel();
    ~PrinterListPanel();

    void render();
    void set_visible(bool visible) { visible_ = visible; }
    bool is_visible() const { return visible_; }

    // Selection management
    void select_printer(const std::string& printer_id);
    void deselect_printer(const std::string& printer_id);
    void clear_selection();
    std::vector<std::string> get_selected_printers() const;
    PrinterCardInfo get_selected_printer_info() const;

    // View configuration
    void set_view_mode(PrinterListViewMode mode);
    PrinterListViewMode get_view_mode() const;
    void set_sort_option(PrinterSortOption sort);
    PrinterSortOption get_sort_option() const;

    // Filter configuration
    void set_filter(const PrinterFilterOptions& filter);
    const PrinterFilterOptions& get_filter() const;

    // Event callbacks
    using PrinterSelectedCallback = std::function<void(const std::string&)>;
    using PrinterDoubleClickedCallback = std::function<void(const std::string&)>;
    using PrinterContextMenuCallback = std::function<void(const std::string&, const ImVec2&)>;
    using RefreshCallback = std::function<void()>;

    void set_printer_selected_callback(PrinterSelectedCallback callback);
    void set_printer_double_clicked_callback(PrinterDoubleClickedCallback callback);
    void set_printer_context_menu_callback(PrinterContextMenuCallback callback);
    void set_refresh_callback(RefreshCallback callback);

private:
    // UI state
    bool visible_ = false;
    PrinterListViewMode view_mode_ = PrinterListViewMode::TILE_VIEW;
    PrinterSortOption sort_option_ = PrinterSortOption::STATUS_ASC;
    PrinterFilterOptions filter_;

    // Selection state
    std::set<std::string> selected_printer_ids_;
    std::string hovered_printer_id_;
    std::string context_menu_printer_id_;

    // Data
    std::vector<PrinterCardInfo> printer_cards_;
    std::vector<std::string> available_groups_;
    std::vector<std::string> available_manufacturers_;

    // UI layout
    ImVec2 card_size_{250, 180};
    float card_spacing_ = 10.0f;
    bool show_status_indicators_ = true;
    bool show_statistics_ = true;
    bool show_tags_ = true;
    bool show_quick_actions_ = true;

    // Search and filter
    std::string search_text_;
    std::string manufacturer_filter_;
    std::string group_filter_;
    bool filter_online_only_ = false;
    bool filter_available_only_ = false;
    bool filter_needs_attention_ = false;

    // Refresh and timing
    double last_refresh_time_ = 0.0;
    double refresh_interval_ = 5.0; // seconds
    bool auto_refresh_ = true;

    // Event callbacks
    PrinterSelectedCallback printer_selected_callback_;
    PrinterDoubleClickedCallback printer_double_clicked_callback_;
    PrinterContextMenuCallback printer_context_menu_callback_;
    RefreshCallback refresh_callback_;

    // Printer manager reference
    turbo_snail::printer::management::PrinterManager& printer_manager_;

    // UI rendering methods
    void render_header();
    void render_toolbar();
    void render_filter_bar();
    void render_view_mode_toggle();
    void render_sort_controls();
    void render_search_box();
    void render_refresh_button();

    void render_printer_list();
    void render_grid_view();
    void render_list_view();
    void render_tile_view();

    void render_printer_card(const PrinterCardInfo& printer);
    void render_list_item(const PrinterCardInfo& printer);
    void render_tile_item(const PrinterCardInfo& printer);

    void render_status_badge(const PrinterCardInfo& printer);
    void render_health_indicator(const PrinterCardInfo& printer);
    void render_job_progress(const PrinterCardInfo& printer);
    void render_quick_actions(const PrinterCardInfo& printer);
    void render_printer_tags(const PrinterCardInfo& printer);

    void render_context_menu(const std::string& printer_id);
    void render_filter_dialog();
    void render_sort_dialog();

    // Data processing
    void update_printer_cards();
    void apply_filters_and_sort();
    std::vector<PrinterCardInfo> get_filtered_printers() const;
    std::vector<PrinterCardInfo> sort_printers(const std::vector<PrinterCardInfo>& printers) const;

    // Printer card creation
    PrinterCardInfo create_printer_card(const turbo_snail::printer::management::ManagedPrinter& printer) const;
    std::string get_status_text(const PrinterCardInfo& printer) const;
    ImVec4 get_status_color(const PrinterCardInfo& printer) const;
    ImVec4 get_health_color(turbo_snail::printer::management::PrinterHealth health) const;
    std::string get_health_text(turbo_snail::printer::management::PrinterHealth health) const;

    // Interaction handling
    void handle_printer_click(const std::string& printer_id);
    void handle_printer_double_click(const std::string& printer_id);
    void handle_printer_right_click(const std::string& printer_id);
    void handle_quick_action(const std::string& printer_id, const std::string& action);

    // Context menu actions
    void connect_to_printer(const std::string& printer_id);
    void disconnect_from_printer(const std::string& printer_id);
    void edit_printer_settings(const std::string& printer_id);
    void view_printer_details(const std::string& printer_id);
    void view_printer_queue(const std::string& printer_id);
    void view_printer_health(const std::string& printer_id);
    void run_maintenance(const std::string& printer_id);
    void restart_printer(const std::string& printer_id);
    void remove_printer(const std::string& printer_id);

    // Quick actions
    void start_quick_print(const std::string& printer_id);
    void pause_current_job(const std::string& printer_id);
    void resume_current_job(const std::string& printer_id);
    void cancel_current_job(const std::string& printer_id);
    void home_printer(const std::string& printer_id);

    // Layout calculations
    ImVec2 calculate_grid_layout(int& columns) const;
    ImVec2 calculate_list_layout() const;
    ImVec2 calculate_tile_layout() const;

    // UI helpers
    void render_badge(const std::string& text, const ImVec4& color);
    void render_icon(const std::string& icon, const ImVec4& color);
    void render_progress_bar(float progress, const ImVec2& size);
    void render_tag(const std::string& tag, const ImVec4& color);

    // Input handling
    bool is_search_filter_active() const;
    void clear_all_filters();
    void save_filter_state();
    void load_filter_state();

    // Utility methods
    bool should_show_printer(const PrinterCardInfo& printer) const;
    bool matches_search(const PrinterCardInfo& printer) const;
    bool matches_manufacturer_filter(const PrinterCardInfo& printer) const;
    bool matches_group_filter(const PrinterCardInfo& printer) const;
    bool matches_capability_filter(const PrinterCardInfo& printer) const;

    // Animation
    void update_animations();
    float get_card_hover_animation(const std::string& printer_id) const;
    float get_selection_animation(const std::string& printer_id) const;
};

// Printer status legend
class PrinterStatusLegend {
public:
    static void render();
    static void render_compact();
    static void render_detailed();

private:
    static void render_status_item(const std::string& label, const ImVec4& color, const std::string& description = "");
    static void render_health_item(const std::string& label, const ImVec4& color, const std::string& description = "");
};

// Printer statistics summary
class PrinterStatisticsSummary {
public:
    static void render(const std::vector<PrinterCardInfo>& printers);
    static void render_compact(const std::vector<PrinterCardInfo>& printers);

private:
    static void render_stat_card(const std::string& title, const std::string& value, const ImVec4& color);
    static void calculate_statistics(const std::vector<PrinterCardInfo>& printers,
                                   int& total_printers, int& online_printers, int& printing_printers,
                                   int& needs_attention, double& average_health);
};

} // namespace turbo_snail::ui