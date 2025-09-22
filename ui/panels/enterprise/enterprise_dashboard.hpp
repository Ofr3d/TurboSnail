#pragma once

#include "../../enterprise/enterprise_core.hpp"
#include <memory>
#include <functional>
#include <vector>
#include <map>

namespace turbo_snail {
namespace ui {

// Enterprise dashboard widget types
enum class DashboardWidgetType {
    SYSTEM_HEALTH,
    USER_ACTIVITY,
    COMPLIANCE_STATUS,
    SECURITY_ALERTS,
    PERFORMANCE_METRICS,
    INTEGRATION_STATUS,
    ANALYTICS_CHARTS,
    ADMIN_TASKS,
    LICENSE_INFO,
    BACKUP_STATUS,
    AUDIT_LOG,
    NOTIFICATIONS,
    RESOURCE_UTILIZATION,
    COST_ANALYSIS,
    RISK_ASSESSMENT,
    TRAINING_STATUS,
    INCIDENT_MANAGEMENT,
    CHANGE_LOG,
    KNOWLEDGE_BASE,
    CUSTOM_WIDGET
};

// Dashboard layout
struct DashboardLayout {
    int columns = 4;
    int rows = 3;
    std::map<std::string, std::pair<int, int>> widget_positions;
    std::map<std::string, std::pair<int, int>> widget_sizes;
    std::string theme = "default";
    bool auto_refresh = true;
    int refresh_interval_seconds = 60;
};

// Dashboard widget configuration
struct DashboardWidget {
    std::string widget_id;
    std::string title;
    DashboardWidgetType type;
    std::pair<int, int> position;
    std::pair<int, int> size;
    std::map<std::string, std::string> configuration;
    bool is_visible = true;
    bool is_collapsible = true;
    std::string refresh_rate;
    std::vector<std::string> permissions_required;
};

// Enterprise dashboard panel
class EnterpriseDashboardPanel {
public:
    virtual ~EnterpriseDashboardPanel() = default;

    // Initialization
    virtual bool initialize() = 0;
    virtual void shutdown() = 0;
    virtual void render() = 0;
    virtual void update() = 0;

    // Layout management
    virtual bool set_layout(const DashboardLayout& layout) = 0;
    virtual DashboardLayout get_layout() const = 0;
    virtual bool save_layout(const std::string& layout_name) = 0;
    virtual bool load_layout(const std::string& layout_name) = 0;
    virtual std::vector<std::string> get_available_layouts() const = 0;

    // Widget management
    virtual std::string add_widget(const DashboardWidget& widget) = 0;
    virtual bool update_widget(const std::string& widget_id, const DashboardWidget& widget) = 0;
    virtual bool remove_widget(const std::string& widget_id) = 0;
    virtual bool move_widget(const std::string& widget_id, const std::pair<int, int>& new_position) = 0;
    virtual bool resize_widget(const std::string& widget_id, const std::pair<int, int>& new_size) = 0;
    virtual std::vector<DashboardWidget> get_widgets() const = 0;

    // Data updates
    virtual void refresh_all_widgets() = 0;
    virtual void refresh_widget(const std::string& widget_id) = 0;
    virtual void set_auto_refresh(bool enabled) = 0;
    virtual void set_refresh_interval(int seconds) = 0;

    // User preferences
    virtual bool save_user_preferences(const std::string& user_id) = 0;
    virtual bool load_user_preferences(const std::string& user_id) = 0;
    virtual bool reset_to_default_layout() = 0;

    // Event handling
    virtual void handle_widget_click(const std::string& widget_id) = 0;
    virtual void handle_widget_drag(const std::string& widget_id, int x, int y) = 0;
    virtual void handle_widget_resize(const std::string& widget_id, int width, int height) = 0;

    // Export and sharing
    virtual bool export_dashboard(const std::string& format, const std::string& output_path) = 0;
    virtual bool share_dashboard(const std::string& user_id, const std::vector<std::string>& permissions) = 0;
    virtual std::string generate_dashboard_link() const = 0;

    // Filtering and search
    virtual void filter_widgets(const std::string& search_query) = 0;
    virtual void sort_widgets(const std::string& sort_criteria) = 0;
    virtual void group_widgets(const std::string& group_by) = 0;

    // Mobile responsiveness
    virtual void set_mobile_layout(bool is_mobile) = 0;
    virtual bool is_mobile_layout() const = 0;
    virtual void adjust_layout_for_screen_size(int width, int height) = 0;

    // Theming and styling
    virtual void set_theme(const std::string& theme_name) = 0;
    virtual std::vector<std::string> get_available_themes() const = 0;
    virtual bool customize_widget_style(const std::string& widget_id, const std::map<std::string, std::string>& styles) = 0;

    // Performance monitoring
    virtual std::map<std::string, double> get_widget_performance_metrics() const = 0;
    virtual std::map<std::string, int> get_widget_refresh_counts() const = 0;
    virtual bool optimize_widget_performance(const std::string& widget_id) = 0;

    // Notifications and alerts
    virtual void show_dashboard_notification(const std::string& title, const std::string& message) = 0;
    virtual void show_widget_alert(const std::string& widget_id, const std::string& alert_message) = 0;
    virtual std::vector<std::map<std::string, std::string>> get_dashboard_alerts() const = 0;

    // Data export
    virtual bool export_widget_data(const std::string& widget_id, const std::string& format, const std::string& output_path) = 0;
    virtual bool export_all_widget_data(const std::string& format, const std::string& output_directory) = 0;

    // Accessibility
    virtual void enable_accessibility_mode(bool enabled) = 0;
    virtual void set_widget_accessibility_options(const std::string& widget_id, const std::map<std::string, std::string>& options) = 0;
    virtual bool perform_accessibility_audit() = 0;

    // Integration with other panels
    virtual void integrate_with_user_management_panel(std::shared_ptr<class UserManagementPanel> user_panel) = 0;
    virtual void integrate_with_security_panel(std::shared_ptr<class SecurityPanel> security_panel) = 0;
    virtual void integrate_with_compliance_panel(std::shared_ptr<class CompliancePanel> compliance_panel) = 0;
    virtual void integrate_with_analytics_panel(std::shared_ptr<class AnalyticsPanel> analytics_panel) = 0;

    // Real-time updates
    virtual void enable_real_time_updates() = 0;
    virtual void disable_real_time_updates() = 0;
    virtual void handle_real_time_data(const std::string& widget_type, const json& data) = 0;

    // User interaction
    virtual void handle_user_interaction(const std::string& widget_id, const std::string& action, const json& parameters) = 0;
    virtual void show_widget_details(const std::string& widget_id) = 0;
    virtual void show_widget_help(const std::string& widget_id) = 0;

    // Error handling
    virtual void handle_widget_error(const std::string& widget_id, const std::string& error_message) = 0;
    virtual void show_error_dialog(const std::string& error_title, const std::string& error_description) = 0;
    virtual std::vector<std::map<std::string, std::string>> get_widget_error_logs() const = 0;

    // Dashboard templates
    virtual std::vector<std::string> get_available_templates() const = 0;
    virtual bool apply_template(const std::string& template_name) = 0;
    virtual bool create_custom_template(const std::string& template_name, const std::string& description) = 0;

    // Analytics and insights
    virtual std::map<std::string, double> get_dashboard_usage_analytics() const = 0;
    virtual std::vector<std::map<std::string, std::string>> get_user_interaction_patterns() const = 0;
    virtual bool generate_dashboard_insights_report(const std::string& output_path) = 0;
};

// Enterprise dashboard factory
std::shared_ptr<EnterpriseDashboardPanel> create_enterprise_dashboard_panel();

} // namespace ui
} // namespace turbo_snail