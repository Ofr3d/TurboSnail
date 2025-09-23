#include "enterprise_dashboard.hpp"
#include <algorithm>
#include <chrono>
#include <thread>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <random>
#include <unordered_map>
#include <cmath>

namespace turbo_snail {
namespace enterprise {
namespace admin {

// Color constants for themes
namespace themes {
    const ImVec4 LIGHT_BG = ImVec4(0.90f, 0.90f, 0.90f, 1.00f);
    const ImVec4 LIGHT_TEXT = ImVec4(0.00f, 0.00f, 0.00f, 1.00f);
    const ImVec4 DARK_BG = ImVec4(0.15f, 0.15f, 0.15f, 1.00f);
    const ImVec4 DARK_TEXT = ImVec4(0.90f, 0.90f, 0.90f, 1.00f);
    const ImVec4 BLUE_PRIMARY = ImVec4(0.26f, 0.59f, 0.98f, 1.00f);
    const ImVec4 GREEN_PRIMARY = ImVec4(0.29f, 0.69f, 0.34f, 1.00f);
    const ImVec4 RED_PRIMARY = ImVec4(0.86f, 0.21f, 0.24f, 1.00f);
    const ImVec4 PURPLE_PRIMARY = ImVec4(0.61f, 0.15f, 0.69f, 1.00f);
}

// Helper functions
std::string widget_type_to_string(DashboardWidgetType type) {
    switch (type) {
        case DashboardWidgetType::METRIC_CHART:         return "METRIC_CHART";
        case DashboardWidgetType::ALERT_PANEL:         return "ALERT_PANEL";
        case DashboardWidgetType::HEALTH_STATUS:       return "HEALTH_STATUS";
        case DashboardWidgetType::SYSTEM_OVERVIEW:     return "SYSTEM_OVERVIEW";
        case DashboardWidgetType::USER_ACTIVITY:       return "USER_ACTIVITY";
        case DashboardWidgetType::PERFORMANCE_METRICS: return "PERFORMANCE_METRICS";
        case DashboardWidgetType::BUSINESS_INTELLIGENCE: return "BUSINESS_INTELLIGENCE";
        case DashboardWidgetType::LOG_VIEWER:          return "LOG_VIEWER";
        case DashboardWidgetType::SECURITY_MONITOR:    return "SECURITY_MONITOR";
        case DashboardWidgetType::COMPLIANCE_STATUS:  return "COMPLIANCE_STATUS";
        case DashboardWidgetType::RESOURCE_USAGE:      return "RESOURCE_USAGE";
        case DashboardWidgetType::NETWORK_TRAFFIC:     return "NETWORK_TRAFFIC";
        case DashboardWidgetType::DATABASE_METRICS:    return "DATABASE_METRICS";
        case DashboardWidgetType::APPLICATION_METRICS: return "APPLICATION_METRICS";
        case DashboardWidgetType::CUSTOM_WIDGET:       return "CUSTOM_WIDGET";
        default:                                       return "UNKNOWN";
    }
}

DashboardWidgetType string_to_widget_type(const std::string& type_str) {
    if (type_str == "METRIC_CHART") return DashboardWidgetType::METRIC_CHART;
    if (type_str == "ALERT_PANEL") return DashboardWidgetType::ALERT_PANEL;
    if (type_str == "HEALTH_STATUS") return DashboardWidgetType::HEALTH_STATUS;
    if (type_str == "SYSTEM_OVERVIEW") return DashboardWidgetType::SYSTEM_OVERVIEW;
    if (type_str == "USER_ACTIVITY") return DashboardWidgetType::USER_ACTIVITY;
    if (type_str == "PERFORMANCE_METRICS") return DashboardWidgetType::PERFORMANCE_METRICS;
    if (type_str == "BUSINESS_INTELLIGENCE") return DashboardWidgetType::BUSINESS_INTELLIGENCE;
    if (type_str == "LOG_VIEWER") return DashboardWidgetType::LOG_VIEWER;
    if (type_str == "SECURITY_MONITOR") return DashboardWidgetType::SECURITY_MONITOR;
    if (type_str == "COMPLIANCE_STATUS") return DashboardWidgetType::COMPLIANCE_STATUS;
    if (type_str == "RESOURCE_USAGE") return DashboardWidgetType::RESOURCE_USAGE;
    if (type_str == "NETWORK_TRAFFIC") return DashboardWidgetType::NETWORK_TRAFFIC;
    if (type_str == "DATABASE_METRICS") return DashboardWidgetType::DATABASE_METRICS;
    if (type_str == "APPLICATION_METRICS") return DashboardWidgetType::APPLICATION_METRICS;
    if (type_str == "CUSTOM_WIDGET") return DashboardWidgetType::CUSTOM_WIDGET;
    return DashboardWidgetType::CUSTOM_WIDGET;
}

std::string layout_to_string(DashboardLayout layout) {
    switch (layout) {
        case DashboardLayout::GRID_2X2:        return "GRID_2X2";
        case DashboardLayout::GRID_3X3:        return "GRID_3X3";
        case DashboardLayout::GRID_4X4:        return "GRID_4X4";
        case DashboardLayout::SINGLE_COLUMN:   return "SINGLE_COLUMN";
        case DashboardLayout::DOUBLE_COLUMN:   return "DOUBLE_COLUMN";
        case DashboardLayout::TRIPLE_COLUMN:   return "TRIPLE_COLUMN";
        case DashboardLayout::CUSTOM_LAYOUT:   return "CUSTOM_LAYOUT";
        default:                              return "UNKNOWN";
    }
}

DashboardLayout string_to_layout(const std::string& layout_str) {
    if (layout_str == "GRID_2X2") return DashboardLayout::GRID_2X2;
    if (layout_str == "GRID_3X3") return DashboardLayout::GRID_3X3;
    if (layout_str == "GRID_4X4") return DashboardLayout::GRID_4X4;
    if (layout_str == "SINGLE_COLUMN") return DashboardLayout::SINGLE_COLUMN;
    if (layout_str == "DOUBLE_COLUMN") return DashboardLayout::DOUBLE_COLUMN;
    if (layout_str == "TRIPLE_COLUMN") return DashboardLayout::TRIPLE_COLUMN;
    if (layout_str == "CUSTOM_LAYOUT") return DashboardLayout::CUSTOM_LAYOUT;
    return DashboardLayout::GRID_3X3;
}

ImVec4 get_theme_color(DashboardTheme theme, bool is_bg = true) {
    switch (theme) {
        case DashboardTheme::LIGHT:
            return is_bg ? themes::LIGHT_BG : themes::LIGHT_TEXT;
        case DashboardTheme::DARK:
            return is_bg ? themes::DARK_BG : themes::DARK_TEXT;
        case DashboardTheme::BLUE:
            return is_bg ? ImVec4(0.10f, 0.10f, 0.20f, 1.00f) : themes::BLUE_PRIMARY;
        case DashboardTheme::GREEN:
            return is_bg ? ImVec4(0.05f, 0.15f, 0.10f, 1.00f) : themes::GREEN_PRIMARY;
        case DashboardTheme::RED:
            return is_bg ? ImVec4(0.20f, 0.05f, 0.05f, 1.00f) : themes::RED_PRIMARY;
        case DashboardTheme::PURPLE:
            return is_bg ? ImVec4(0.15f, 0.05f, 0.20f, 1.00f) : themes::PURPLE_PRIMARY;
        default:
            return is_bg ? themes::DARK_BG : themes::DARK_TEXT;
    }
}

// Dashboard implementation
class EnterpriseDashboardImpl : public EnterpriseDashboard {
public:
    EnterpriseDashboardImpl();
    ~EnterpriseDashboardImpl();

    // Initialization
    bool initialize(const EnterpriseConfig& config) override;
    void shutdown() override;
    bool is_initialized() const override { return initialized_; }

    // Dashboard management
    void create_dashboard(const DashboardDefinition& dashboard) override;
    void update_dashboard(const std::string& dashboard_id, const DashboardDefinition& dashboard) override;
    void delete_dashboard(const std::string& dashboard_id) override;
    std::vector<DashboardDefinition> get_dashboards() const override;
    DashboardDefinition get_dashboard(const std::string& dashboard_id) const override;

    // Widget management
    void add_widget(const std::string& dashboard_id, const DashboardWidget& widget) override;
    void update_widget(const std::string& dashboard_id, const std::string& widget_id, const DashboardWidget& widget) override;
    void remove_widget(const std::string& dashboard_id, const std::string& widget_id) override;
    void move_widget(const std::string& dashboard_id, const std::string& widget_id, const ImVec2& new_position) override;
    void resize_widget(const std::string& dashboard_id, const std::string& widget_id, const ImVec2& new_size) override;

    // Data source management
    void register_data_source(const std::string& source_name,
                              std::function<Json::Value()> data_provider) override;
    void unregister_data_source(const std::string& source_name) override;
    Json::Value get_data_source(const std::string& source_name) const override;

    // Real-time data updates
    void update_dashboard_data(const std::string& dashboard_id) override;
    void set_update_interval(const std::string& dashboard_id, std::chrono::seconds interval) override;
    void start_auto_update(const std::string& dashboard_id) override;
    void stop_auto_update(const std::string& dashboard_id) override;

    // Rendering
    void render_dashboard(const std::string& dashboard_id) override;
    void render_widget(const DashboardWidget& widget) override;
    void render_chart(const DashboardChart& chart) override;
    void render_alert_panel(const AlertPanelData& data) override;
    void render_health_status(const HealthStatusData& data) override;
    void render_system_overview(const SystemOverviewData& data) override;
    void render_user_activity(const UserActivityData& data) override;
    void render_performance_metrics(const PerformanceMetricsData& data) override;
    void render_business_intelligence(const BusinessIntelligenceData& data) override;

    // User interaction
    void handle_widget_interaction(const std::string& widget_id, const std::string& action) override;
    void handle_chart_interaction(const std::string& chart_id, const std::string& action) override;
    void handle_alert_interaction(const std::string& alert_id, const std::string& action) override;

    // Data export
    void export_dashboard(const std::string& dashboard_id, const std::string& format, const std::string& output_path) override;
    void export_widget_data(const std::string& widget_id, const std::string& format, const std::string& output_path) override;

    // Configuration
    void set_dashboard_theme(const std::string& dashboard_id, DashboardTheme theme) override;
    void set_dashboard_layout(const std::string& dashboard_id, DashboardLayout layout) override;
    void set_widget_refresh_interval(const std::string& widget_id, int seconds) override;

    // Permissions and access
    bool can_access_dashboard(const std::string& dashboard_id, const EnterpriseContext& context) override;
    bool can_modify_dashboard(const std::string& dashboard_id, const EnterpriseContext& context) override;
    void set_dashboard_permissions(const std::string& dashboard_id, const std::vector<std::string>& allowed_roles) override;

    // Templates and presets
    void create_dashboard_from_template(const std::string& template_name, const std::string& dashboard_id) override;
    void save_dashboard_as_template(const std::string& dashboard_id, const std::string& template_name) override;
    std::vector<std::string> get_available_templates() const override;

    // Performance optimization
    void optimize_dashboard_performance() override;
    void cache_widget_data(const std::string& widget_id, const Json::Value& data) override;
    Json::Value get_cached_widget_data(const std::string& widget_id) const override;
    void clear_cache() override;

    // Integration with other enterprise systems
    void integrate_with_monitoring(std::shared_ptr<monitoring::EnterpriseMonitor> monitor) override;
    void integrate_with_logging(std::shared_ptr<logging::EnterpriseLogger> logger) override;
    void integrate_with_security(std::shared_ptr<SecurityManager> security) override;
    void integrate_with_user_management(std::shared_ptr<UserManager> user_manager) override;

private:
    // Core state
    bool initialized_;
    std::unordered_map<std::string, DashboardDefinition> dashboards_;
    std::unordered_map<std::string, std::function<Json::Value()>> data_sources_;
    std::unordered_map<std::string, Json::Value> widget_cache_;
    std::unordered_map<std::string, std::chrono::system_clock::time_point> cache_timestamps_;

    // Auto-update threads
    std::unordered_map<std::string, std::thread> update_threads_;
    std::unordered_map<std::string, std::atomic<bool>> stop_update_flags_;
    std::unordered_map<std::string, std::chrono::seconds> update_intervals_;

    // System integrations
    std::shared_ptr<monitoring::EnterpriseMonitor> monitor_;
    std::shared_ptr<logging::EnterpriseLogger> logger_;
    std::shared_ptr<SecurityManager> security_;
    std::shared_ptr<UserManager> user_manager_;

    // State management
    std::string active_dashboard_id_;
    DashboardWidget* selected_widget_;
    ImVec2 drag_start_pos_;
    bool is_dragging_;
    bool is_resizing_;
    std::unordered_map<std::string, DashboardChart> charts_;
    std::unordered_map<std::string, AlertPanelData> alert_panels_;
    std::unordered_map<std::string, HealthStatusData> health_status_data_;
    std::unordered_map<std::string, SystemOverviewData> system_overview_data_;
    std::unordered_map<std::string, UserActivityData> user_activity_data_;
    std::unordered_map<std::string, PerformanceMetricsData> performance_metrics_data_;
    std::unordered_map<std::string, BusinessIntelligenceData> business_intelligence_data_;

    // Performance metrics
    std::atomic<uint64_t> frames_rendered_;
    std::atomic<uint64_t> widgets_updated_;
    std::chrono::system_clock::time_point last_performance_check_;

    // Configuration
    EnterpriseConfig config_;
    std::chrono::seconds default_update_interval_;
    std::chrono::seconds cache_ttl_;
    int max_cache_size_;

    // Synchronization
    mutable std::mutex dashboards_mutex_;
    mutable std::mutex data_sources_mutex_;
    mutable std::mutex cache_mutex_;
    mutable std::mutex integrations_mutex_;

    // Internal methods
    void auto_update_loop(const std::string& dashboard_id);
    void update_all_widget_data(const std::string& dashboard_id);
    void update_widget_data(const DashboardWidget& widget);
    Json::Value fetch_widget_data(const DashboardWidget& widget);

    AlertPanelData generate_alert_panel_data();
    HealthStatusData generate_health_status_data();
    SystemOverviewData generate_system_overview_data();
    UserActivityData generate_user_activity_data();
    PerformanceMetricsData generate_performance_metrics_data();
    BusinessIntelligenceData generate_business_intelligence_data();

    void render_chart_line(const DashboardChart& chart);
    void render_chart_bar(const DashboardChart& chart);
    void render_chart_area(const DashboardChart& chart);
    void render_chart_scatter(const DashboardChart& chart);

    void apply_dashboard_theme(DashboardTheme theme);
    void calculate_widget_positions(DashboardDefinition& dashboard);
    ImVec2 get_widget_position(const DashboardDefinition& dashboard, int widget_index) const;
    ImVec2 get_widget_size(const DashboardDefinition& dashboard, DashboardWidgetType type) const;

    void cleanup_expired_cache();
    void log_dashboard_event(const std::string& event, const std::string& dashboard_id);
    void log_performance_metrics();

    // Utility functions
    static std::string generate_id(const std::string& prefix);
    static std::string format_timestamp(std::chrono::system_clock::time_point timestamp);
    static std::string format_duration(std::chrono::milliseconds duration);
    static ImVec2 lerp(const ImVec2& a, const ImVec2& b, float t);
    static float smoothstep(float edge0, float edge1, float x);
};

EnterpriseDashboardImpl::EnterpriseDashboardImpl()
    : initialized_(false), selected_widget_(nullptr), is_dragging_(false),
      is_resizing_(false), frames_rendered_(0), widgets_updated_(0),
      default_update_interval_(std::chrono::seconds(5)),
      cache_ttl_(std::chrono::minutes(5)), max_cache_size_(1000) {}

EnterpriseDashboardImpl::~EnterpriseDashboardImpl() {
    shutdown();
}

bool EnterpriseDashboardImpl::initialize(const EnterpriseConfig& config) {
    if (initialized_) {
        return true;
    }

    config_ = config;

    // Register default data sources
    register_data_source("system_metrics", [this]() -> Json::Value {
        auto data = generate_system_overview_data();
        Json::Value json_data;
        json_data["cpu_usage_percent"] = data.cpu_usage_percent;
        json_data["memory_usage_percent"] = data.memory_usage_percent;
        json_data["disk_usage_percent"] = data.disk_usage_percent;
        json_data["active_users"] = data.active_users;
        json_data["active_sessions"] = data.active_sessions;
        json_data["error_rate_percent"] = data.error_rate_percent;
        json_data["response_time_ms"] = data.response_time_ms;
        return json_data;
    });

    register_data_source("performance_metrics", [this]() -> Json::Value {
        auto data = generate_performance_metrics_data();
        Json::Value json_data;
        json_data["requests_per_second"] = data.requests_per_second;
        json_data["average_response_time_ms"] = data.average_response_time_ms;
        json_data["p95_response_time_ms"] = data.p95_response_time_ms;
        json_data["p99_response_time_ms"] = data.p99_response_time_ms;
        json_data["cpu_efficiency_percent"] = data.cpu_efficiency_percent;
        json_data["memory_efficiency_percent"] = data.memory_efficiency_percent;
        return json_data;
    });

    register_data_source("business_metrics", [this]() -> Json::Value {
        auto data = generate_business_intelligence_data();
        Json::Value json_data;
        json_data["prints_completed_today"] = data.prints_completed_today;
        json_data["revenue_today"] = data.revenue_today;
        json_data["material_used_kg_today"] = data.material_used_kg_today;
        json_data["average_print_time_minutes"] = data.average_print_time_minutes;
        json_data["success_rate_percent"] = data.success_rate_percent;
        return json_data;
    });

    register_data_source("alert_status", [this]() -> Json::Value {
        auto data = generate_alert_panel_data();
        Json::Value json_data;
        json_data["critical_count"] = data.critical_count;
        json_data["warning_count"] = data.warning_count;
        json_data["info_count"] = data.info_count;
        return json_data;
    });

    register_data_source("health_status", [this]() -> Json::Value {
        auto data = generate_health_status_data();
        Json::Value json_data;
        json_data["overall_status"] = health_status_to_string(data.overall_status);
        json_data["healthy_components"] = data.healthy_components;
        json_data["degraded_components"] = data.degraded_components;
        json_data["unhealthy_components"] = data.unhealthy_components;
        return json_data;
    });

    // Create default dashboards
    create_dashboard(dashboard_templates::create_operations_dashboard());
    create_dashboard(dashboard_templates::create_security_dashboard());
    create_dashboard(dashboard_templates::create_performance_dashboard());
    create_dashboard(dashboard_templates::create_business_dashboard());

    initialized_ = true;
    last_performance_check_ = std::chrono::system_clock::now();

    return true;
}

void EnterpriseDashboardImpl::shutdown() {
    if (!initialized_) {
        return;
    }

    // Stop all auto-update threads
    for (auto& [dashboard_id, stop_flag] : stop_update_flags_) {
        stop_flag = true;
    }

    for (auto& [dashboard_id, thread] : update_threads_) {
        if (thread.joinable()) {
            thread.join();
        }
    }

    update_threads_.clear();
    stop_update_flags_.clear();

    // Clear caches
    clear_cache();

    // Log shutdown
    if (logger_) {
        logger_->info("Enterprise dashboard shutdown completed");
    }

    initialized_ = false;
}

void EnterpriseDashboardImpl::create_dashboard(const DashboardDefinition& dashboard) {
    std::lock_guard<std::mutex> lock(dashboards_mutex_);

    DashboardDefinition new_dashboard = dashboard;
    if (new_dashboard.dashboard_id.empty()) {
        new_dashboard.dashboard_id = generate_id("dashboard");
    }

    if (new_dashboard.name.empty()) {
        new_dashboard.name = "Dashboard " + std::to_string(dashboards_.size() + 1);
    }

    new_dashboard.created_at = std::chrono::system_clock::now();
    new_dashboard.last_modified = new_dashboard.created_at;

    // Calculate widget positions if not specified
    calculate_widget_positions(new_dashboard);

    dashboards_[new_dashboard.dashboard_id] = new_dashboard;

    // Start auto-update if monitoring is available
    if (monitor_) {
        start_auto_update(new_dashboard.dashboard_id);
    }

    log_dashboard_event("created", new_dashboard.dashboard_id);
}

void EnterpriseDashboardImpl::update_dashboard(const std::string& dashboard_id, const DashboardDefinition& dashboard) {
    std::lock_guard<std::mutex> lock(dashboards_mutex_);

    auto it = dashboards_.find(dashboard_id);
    if (it == dashboards_.end()) {
        return;
    }

    it->second = dashboard;
    it->second.last_modified = std::chrono::system_clock::now();

    log_dashboard_event("updated", dashboard_id);
}

void EnterpriseDashboardImpl::delete_dashboard(const std::string& dashboard_id) {
    std::lock_guard<std::mutex> lock(dashboards_mutex_);

    // Stop auto-update for this dashboard
    stop_auto_update(dashboard_id);

    dashboards_.erase(dashboard_id);

    log_dashboard_event("deleted", dashboard_id);
}

std::vector<DashboardDefinition> EnterpriseDashboardImpl::get_dashboards() const {
    std::lock_guard<std::mutex> lock(dashboards_mutex_);

    std::vector<DashboardDefinition> result;
    for (const auto& [id, dashboard] : dashboards_) {
        result.push_back(dashboard);
    }

    return result;
}

DashboardDefinition EnterpriseDashboardImpl::get_dashboard(const std::string& dashboard_id) const {
    std::lock_guard<std::mutex> lock(dashboards_mutex_);

    auto it = dashboards_.find(dashboard_id);
    if (it != dashboards_.end()) {
        return it->second;
    }

    return DashboardDefinition();
}

void EnterpriseDashboardImpl::add_widget(const std::string& dashboard_id, const DashboardWidget& widget) {
    std::lock_guard<std::mutex> lock(dashboards_mutex_);

    auto it = dashboards_.find(dashboard_id);
    if (it == dashboards_.end()) {
        return;
    }

    DashboardWidget new_widget = widget;
    if (new_widget.widget_id.empty()) {
        new_widget.widget_id = generate_id("widget");
    }

    it->second.widgets.push_back(new_widget);
    it->second.last_modified = std::chrono::system_clock::now();

    calculate_widget_positions(it->second);

    log_dashboard_event("widget_added", dashboard_id);
}

void EnterpriseDashboardImpl::update_widget(const std::string& dashboard_id, const std::string& widget_id, const DashboardWidget& widget) {
    std::lock_guard<std::mutex> lock(dashboards_mutex_);

    auto it = dashboards_.find(dashboard_id);
    if (it == dashboards_.end()) {
        return;
    }

    for (auto& existing_widget : it->second.widgets) {
        if (existing_widget.widget_id == widget_id) {
            existing_widget = widget;
            existing_widget.widget_id = widget_id; // Preserve original ID
            it->second.last_modified = std::chrono::system_clock::now();
            break;
        }
    }

    log_dashboard_event("widget_updated", dashboard_id);
}

void EnterpriseDashboardImpl::remove_widget(const std::string& dashboard_id, const std::string& widget_id) {
    std::lock_guard<std::mutex> lock(dashboards_mutex_);

    auto it = dashboards_.find(dashboard_id);
    if (it == dashboards_.end()) {
        return;
    }

    it->second.widgets.erase(
        std::remove_if(it->second.widgets.begin(), it->second.widgets.end(),
                      [&widget_id](const DashboardWidget& w) {
                          return w.widget_id == widget_id;
                      }),
        it->second.widgets.end());

    it->second.last_modified = std::chrono::system_clock::now();

    log_dashboard_event("widget_removed", dashboard_id);
}

void EnterpriseDashboardImpl::move_widget(const std::string& dashboard_id, const std::string& widget_id, const ImVec2& new_position) {
    std::lock_guard<std::mutex> lock(dashboards_mutex_);

    auto it = dashboards_.find(dashboard_id);
    if (it == dashboards_.end()) {
        return;
    }

    for (auto& widget : it->second.widgets) {
        if (widget.widget_id == widget_id) {
            widget.position = new_position;
            it->second.last_modified = std::chrono::system_clock::now();
            break;
        }
    }
}

void EnterpriseDashboardImpl::resize_widget(const std::string& dashboard_id, const std::string& widget_id, const ImVec2& new_size) {
    std::lock_guard<std::mutex> lock(dashboards_mutex_);

    auto it = dashboards_.find(dashboard_id);
    if (it == dashboards_.end()) {
        return;
    }

    for (auto& widget : it->second.widgets) {
        if (widget.widget_id == widget_id) {
            widget.size = new_size;
            it->second.last_modified = std::chrono::system_clock::now();
            break;
        }
    }
}

void EnterpriseDashboardImpl::register_data_source(const std::string& source_name,
                                                   std::function<Json::Value()> data_provider) {
    std::lock_guard<std::mutex> lock(data_sources_mutex_);
    data_sources_[source_name] = data_provider;
}

void EnterpriseDashboardImpl::unregister_data_source(const std::string& source_name) {
    std::lock_guard<std::mutex> lock(data_sources_mutex_);
    data_sources_.erase(source_name);
}

Json::Value EnterpriseDashboardImpl::get_data_source(const std::string& source_name) const {
    std::lock_guard<std::mutex> lock(data_sources_mutex_);

    auto it = data_sources_.find(source_name);
    if (it != data_sources_.end()) {
        try {
            return it->second();
        } catch (const std::exception& e) {
            Json::Value error;
            error["error"] = e.what();
            return error;
        }
    }

    Json::Value not_found;
    not_found["error"] = "Data source not found: " + source_name;
    return not_found;
}

void EnterpriseDashboardImpl::update_dashboard_data(const std::string& dashboard_id) {
    std::lock_guard<std::mutex> lock(dashboards_mutex_);

    auto it = dashboards_.find(dashboard_id);
    if (it == dashboards_.end()) {
        return;
    }

    update_all_widget_data(dashboard_id);
}

void EnterpriseDashboardImpl::set_update_interval(const std::string& dashboard_id, std::chrono::seconds interval) {
    update_intervals_[dashboard_id] = interval;
}

void EnterpriseDashboardImpl::start_auto_update(const std::string& dashboard_id) {
    if (update_threads_.find(dashboard_id) != update_threads_.end()) {
        return; // Already running
    }

    stop_update_flags_[dashboard_id] = false;
    update_threads_[dashboard_id] = std::thread(
        &EnterpriseDashboardImpl::auto_update_loop, this, dashboard_id);
}

void EnterpriseDashboardImpl::stop_auto_update(const std::string& dashboard_id) {
    if (stop_update_flags_.find(dashboard_id) != stop_update_flags_.end()) {
        stop_update_flags_[dashboard_id] = true;
    }

    if (update_threads_.find(dashboard_id) != update_threads_.end()) {
        auto& thread = update_threads_[dashboard_id];
        if (thread.joinable()) {
            thread.join();
        }
        update_threads_.erase(dashboard_id);
    }

    stop_update_flags_.erase(dashboard_id);
}

void EnterpriseDashboardImpl::render_dashboard(const std::string& dashboard_id) {
    std::lock_guard<std::mutex> lock(dashboards_mutex_);

    auto it = dashboards_.find(dashboard_id);
    if (it == dashboards_.end()) {
        return;
    }

    const DashboardDefinition& dashboard = it->second;
    active_dashboard_id_ = dashboard_id;

    // Apply theme
    apply_dashboard_theme(dashboard.theme);

    // Dashboard header
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10, 10));
    ImGui::Begin(("Dashboard: " + dashboard.name).c_str(), nullptr, ImGuiWindowFlags_NoCollapse);

    // Dashboard controls
    if (ImGui::Button("Refresh")) {
        update_dashboard_data(dashboard_id);
    }
    ImGui::SameLine();
    if (ImGui::Button("Export")) {
        export_dashboard(dashboard_id, "json", "dashboard_export.json");
    }
    ImGui::SameLine();
    if (ImGui::Button("Settings")) {
        // Show settings dialog
    }

    ImGui::Separator();

    // Render widgets
    for (auto& widget : dashboard.widgets) {
        if (!widget.visible) {
            continue;
        }

        render_widget(widget);
    }

    ImGui::End();
    ImGui::PopStyleVar();

    frames_rendered_++;
}

void EnterpriseDashboardImpl::render_widget(const DashboardWidget& widget) {
    ImGui::PushID(widget.widget_id.c_str());

    // Set widget position and size
    ImGui::SetNextWindowPos(widget.position, ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(widget.size, ImGuiCond_FirstUseEver);

    std::string window_title = widget.title.empty() ? "Widget" : widget.title;
    if (ImGui::Begin(window_title.c_str(), nullptr,
                     ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_AlwaysAutoResize)) {

        // Handle widget dragging
        if (ImGui::IsWindowHovered() && ImGui::IsMouseDragging(0) && widget.draggable) {
            ImVec2 mouse_delta = ImGui::GetMouseDragDelta();
            // Update widget position (this would need to be saved back to the dashboard)
        }

        // Render widget content based on type
        try {
            Json::Value widget_data = fetch_widget_data(widget);

            switch (widget.type) {
                case DashboardWidgetType::ALERT_PANEL:
                    if (widget_data.isMember("critical_count")) {
                        AlertPanelData alert_data;
                        alert_data.critical_count = widget_data["critical_count"].asInt();
                        alert_data.warning_count = widget_data["warning_count"].asInt();
                        alert_data.info_count = widget_data["info_count"].asInt();
                        render_alert_panel(alert_data);
                    }
                    break;

                case DashboardWidgetType::HEALTH_STATUS:
                    if (widget_data.isMember("overall_status")) {
                        HealthStatusData health_data;
                        health_data.overall_status = string_to_health_status(widget_data["overall_status"].asString());
                        health_data.healthy_components = widget_data["healthy_components"].asInt();
                        health_data.degraded_components = widget_data["degraded_components"].asInt();
                        health_data.unhealthy_components = widget_data["unhealthy_components"].asInt();
                        render_health_status(health_data);
                    }
                    break;

                case DashboardWidgetType::SYSTEM_OVERVIEW:
                    if (widget_data.isMember("cpu_usage_percent")) {
                        SystemOverviewData system_data;
                        system_data.cpu_usage_percent = widget_data["cpu_usage_percent"].asDouble();
                        system_data.memory_usage_percent = widget_data["memory_usage_percent"].asDouble();
                        system_data.disk_usage_percent = widget_data["disk_usage_percent"].asDouble();
                        system_data.active_users = widget_data["active_users"].asInt();
                        system_data.active_sessions = widget_data["active_sessions"].asInt();
                        system_data.error_rate_percent = widget_data["error_rate_percent"].asDouble();
                        system_data.response_time_ms = widget_data["response_time_ms"].asDouble();
                        render_system_overview(system_data);
                    }
                    break;

                case DashboardWidgetType::USER_ACTIVITY:
                    if (widget_data.isMember("active_users_today")) {
                        UserActivityData user_data;
                        user_data.active_users_today = widget_data["active_users_today"].asInt();
                        user_data.new_users_today = widget_data["new_users_today"].asInt();
                        user_data.concurrent_users = widget_data["concurrent_users"].asInt();
                        render_user_activity(user_data);
                    }
                    break;

                case DashboardWidgetType::PERFORMANCE_METRICS:
                    if (widget_data.isMember("requests_per_second")) {
                        PerformanceMetricsData perf_data;
                        perf_data.requests_per_second = widget_data["requests_per_second"].asDouble();
                        perf_data.average_response_time_ms = widget_data["average_response_time_ms"].asDouble();
                        perf_data.p95_response_time_ms = widget_data["p95_response_time_ms"].asDouble();
                        perf_data.p99_response_time_ms = widget_data["p99_response_time_ms"].asDouble();
                        perf_data.cpu_efficiency_percent = widget_data["cpu_efficiency_percent"].asDouble();
                        perf_data.memory_efficiency_percent = widget_data["memory_efficiency_percent"].asDouble();
                        render_performance_metrics(perf_data);
                    }
                    break;

                case DashboardWidgetType::BUSINESS_INTELLIGENCE:
                    if (widget_data.isMember("prints_completed_today")) {
                        BusinessIntelligenceData business_data;
                        business_data.prints_completed_today = widget_data["prints_completed_today"].asInt();
                        business_data.revenue_today = widget_data["revenue_today"].asDouble();
                        business_data.material_used_kg_today = widget_data["material_used_kg_today"].asDouble();
                        business_data.average_print_time_minutes = widget_data["average_print_time_minutes"].asDouble();
                        business_data.success_rate_percent = widget_data["success_rate_percent"].asDouble();
                        render_business_intelligence(business_data);
                    }
                    break;

                case DashboardWidgetType::METRIC_CHART:
                    // Render chart widget
                    ImGui::Text("Chart: %s", widget.data_source.c_str());
                    if (ImGui::Button("Refresh Data")) {
                        update_widget_data(widget);
                    }
                    break;

                default:
                    ImGui::Text("Unknown widget type: %s", widget_type_to_string(widget.type).c_str());
                    break;
            }
        } catch (const std::exception& e) {
            ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "Error: %s", e.what());
        }

        // Handle interactions
        if (ImGui::IsItemHovered() && ImGui::IsMouseClicked(0)) {
            handle_widget_interaction(widget.widget_id, "click");
        }
    }

    ImGui::End();
    ImGui::PopID();
}

void EnterpriseDashboardImpl::render_chart(const DashboardChart& chart) {
    ImGui::PushID(chart.chart_id.c_str());

    if (ImGui::Begin(chart.title.c_str())) {
        // Simple chart rendering using ImGui
        ImVec2 canvas_size = ImGui::GetContentRegionAvail();
        ImVec2 canvas_p0 = ImGui::GetCursorScreenPos();
        ImVec2 canvas_p1 = ImVec2(canvas_p0.x + canvas_size.x, canvas_p0.y + canvas_size.y);

        ImDrawList* draw_list = ImGui::GetWindowDrawList();
        draw_list->AddRectFilled(canvas_p0, canvas_p1, IM_COL32(50, 50, 50, 255));

        // Render based on chart type
        if (chart.chart_type == "line") {
            render_chart_line(chart);
        } else if (chart.chart_type == "bar") {
            render_chart_bar(chart);
        } else if (chart.chart_type == "area") {
            render_chart_area(chart);
        } else if (chart.chart_type == "scatter") {
            render_chart_scatter(chart);
        }

        // Chart legend
        if (chart.show_legend) {
            ImGui::Separator();
            for (const auto& series : chart.series) {
                if (series.visible) {
                    ImGui::ColorButton(("##" + series.series_name).c_str(),
                                      ImVec4(0.2f, 0.6f, 0.2f, 1.0f),
                                      ImGuiColorEditFlags_NoTooltip);
                    ImGui::SameLine();
                    ImGui::Text("%s", series.series_name.c_str());
                }
            }
        }
    }

    ImGui::End();
    ImGui::PopID();
}

void EnterpriseDashboardImpl::render_alert_panel(const AlertPanelData& data) {
    ImGui::Text("Alert Panel");
    ImGui::Separator();

    // Critical alerts
    if (data.critical_count > 0) {
        ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f),
                          "Critical: %d", data.critical_count);
    }

    // Warning alerts
    if (data.warning_count > 0) {
        ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.0f, 1.0f),
                          "Warning: %d", data.warning_count);
    }

    // Info alerts
    if (data.info_count > 0) {
        ImGui::TextColored(ImVec4(0.0f, 0.5f, 1.0f, 1.0f),
                          "Info: %d", data.info_count);
    }

    if (data.critical_count == 0 && data.warning_count == 0 && data.info_count == 0) {
        ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.0f, 1.0f), "No active alerts");
    }

    ImGui::Text("Last updated: %s", format_timestamp(data.last_updated).c_str());
}

void EnterpriseDashboardImpl::render_health_status(const HealthStatusData& data) {
    ImGui::Text("System Health");
    ImGui::Separator();

    // Overall status
    const char* status_str = health_status_to_string(data.overall_status);
    ImVec4 status_color;
    switch (data.overall_status) {
        case HealthStatus::HEALTHY:   status_color = ImVec4(0.0f, 1.0f, 0.0f, 1.0f); break;
        case HealthStatus::DEGRADED:  status_color = ImVec4(1.0f, 1.0f, 0.0f, 1.0f); break;
        case HealthStatus::UNHEALTHY: status_color = ImVec4(1.0f, 0.0f, 0.0f, 1.0f); break;
        default:                      status_color = ImVec4(0.5f, 0.5f, 0.5f, 1.0f); break;
    }

    ImGui::TextColored(status_color, "Overall: %s", status_str);
    ImGui::Text("Healthy: %d", data.healthy_components);
    ImGui::Text("Degraded: %d", data.degraded_components);
    ImGui::Text("Unhealthy: %d", data.unhealthy_components);

    ImGui::Text("Last checked: %s", format_timestamp(data.last_checked).c_str());
}

void EnterpriseDashboardImpl::render_system_overview(const SystemOverviewData& data) {
    ImGui::Text("System Overview");
    ImGui::Separator();

    // CPU Usage
    ImGui::Text("CPU Usage: %.1f%%", data.cpu_usage_percent);
    ImGui::SameLine();
    ImGui::ProgressBar(data.cpu_usage_percent / 100.0f, ImVec2(-1, 0));

    // Memory Usage
    ImGui::Text("Memory Usage: %.1f%%", data.memory_usage_percent);
    ImGui::SameLine();
    ImGui::ProgressBar(data.memory_usage_percent / 100.0f, ImVec2(-1, 0));

    // Disk Usage
    ImGui::Text("Disk Usage: %.1f%%", data.disk_usage_percent);
    ImGui::SameLine();
    ImGui::ProgressBar(data.disk_usage_percent / 100.0f, ImVec2(-1, 0));

    ImGui::Separator();

    // Application metrics
    ImGui::Text("Active Users: %d", data.active_users);
    ImGui::Text("Active Sessions: %d", data.active_sessions);
    ImGui::Text("Error Rate: %.2f%%", data.error_rate_percent);
    ImGui::Text("Response Time: %.1f ms", data.response_time_ms);

    ImGui::Text("Last updated: %s", format_timestamp(data.last_updated).c_str());
}

void EnterpriseDashboardImpl::render_user_activity(const UserActivityData& data) {
    ImGui::Text("User Activity");
    ImGui::Separator();

    ImGui::Text("Total Users: %d", data.total_users);
    ImGui::Text("Active Today: %d", data.active_users_today);
    ImGui::Text("New Today: %d", data.new_users_today);
    ImGui::Text("Concurrent: %d", data.concurrent_users);

    if (!data.top_active_users.empty()) {
        ImGui::Separator();
        ImGui::Text("Top Active Users:");
        for (const auto& user : data.top_active_users) {
            ImGui::BulletText("%s", user.c_str());
        }
    }

    ImGui::Text("Last updated: %s", format_timestamp(data.last_updated).c_str());
}

void EnterpriseDashboardImpl::render_performance_metrics(const PerformanceMetricsData& data) {
    ImGui::Text("Performance Metrics");
    ImGui::Separator();

    ImGui::Text("Requests/sec: %.1f", data.requests_per_second);
    ImGui::Text("Avg Response Time: %.1f ms", data.average_response_time_ms);
    ImGui::Text("P95 Response Time: %.1f ms", data.p95_response_time_ms);
    ImGui::Text("P99 Response Time: %.1f ms", data.p99_response_time_ms);
    ImGui::Text("Throughput: %.1f Mbps", data.throughput_mbps);
    ImGui::Text("CPU Efficiency: %.1f%%", data.cpu_efficiency_percent);
    ImGui::Text("Memory Efficiency: %.1f%%", data.memory_efficiency_percent);

    ImGui::Text("Last updated: %s", format_timestamp(data.last_updated).c_str());
}

void EnterpriseDashboardImpl::render_business_intelligence(const BusinessIntelligenceData& data) {
    ImGui::Text("Business Intelligence");
    ImGui::Separator();

    ImGui::Text("Prints Today: %d", data.prints_completed_today);
    ImGui::Text("Revenue Today: $%.2f", data.revenue_today);
    ImGui::Text("Material Used: %.2f kg", data.material_used_kg_today);
    ImGui::Text("Avg Print Time: %.1f min", data.average_print_time_minutes);
    ImGui::Text("Success Rate: %.1f%%", data.success_rate_percent);

    ImGui::Text("Last updated: %s", format_timestamp(data.last_updated).c_str());
}

void EnterpriseDashboardImpl::handle_widget_interaction(const std::string& widget_id, const std::string& action) {
    // Handle widget interactions like click, double-click, right-click, etc.
    if (logger_) {
        logger_->info("Widget interaction: %s - %s", widget_id.c_str(), action.c_str());
    }
}

void EnterpriseDashboardImpl::handle_chart_interaction(const std::string& chart_id, const std::string& action) {
    // Handle chart-specific interactions
    if (logger_) {
        logger_->info("Chart interaction: %s - %s", chart_id.c_str(), action.c_str());
    }
}

void EnterpriseDashboardImpl::handle_alert_interaction(const std::string& alert_id, const std::string& action) {
    // Handle alert interactions like acknowledge, resolve, etc.
    if (logger_) {
        logger_->info("Alert interaction: %s - %s", alert_id.c_str(), action.c_str());
    }
}

void EnterpriseDashboardImpl::export_dashboard(const std::string& dashboard_id, const std::string& format, const std::string& output_path) {
    if (format != "json") {
        return; // Only JSON export supported for now
    }

    std::lock_guard<std::mutex> lock(dashboards_mutex_);

    auto it = dashboards_.find(dashboard_id);
    if (it == dashboards_.end()) {
        return;
    }

    Json::Value export_data;
    export_data["dashboard_id"] = it->second.dashboard_id;
    export_data["name"] = it->second.name;
    export_data["description"] = it->second.description;
    export_data["layout"] = layout_to_string(it->second.layout);
    export_data["theme"] = static_cast<int>(it->second.theme);
    export_data["is_public"] = it->second.is_public;
    export_data["owner_id"] = it->second.owner_id;
    export_data["created_at"] = static_cast<Json::Int64>(
        std::chrono::system_clock::to_time_t(it->second.created_at));
    export_data["last_modified"] = static_cast<Json::Int64>(
        std::chrono::system_clock::to_time_t(it->second.last_modified));

    Json::Value widgets_array;
    for (const auto& widget : it->second.widgets) {
        Json::Value widget_json;
        widget_json["widget_id"] = widget.widget_id;
        widget_json["title"] = widget.title;
        widget_json["type"] = widget_type_to_string(widget.type);
        widget_json["data_source"] = widget.data_source;
        widget_json["visible"] = widget.visible;
        widget_json["draggable"] = widget.draggable;
        widget_json["resizable"] = widget.resizable;
        widget_json["refresh_interval_seconds"] = widget.refresh_interval_seconds;
        widgets_array.append(widget_json);
    }
    export_data["widgets"] = widgets_array;

    std::ofstream output_file(output_path);
    Json::StreamWriterBuilder builder;
    builder["commentStyle"] = "None";
    builder["indentation"] = "  ";
    std::string json_data = Json::writeString(builder, export_data);
    output_file << json_data;
    output_file.close();

    log_dashboard_event("exported", dashboard_id);
}

void EnterpriseDashboardImpl::export_widget_data(const std::string& widget_id, const std::string& format, const std::string& output_path) {
    // Export widget-specific data
    Json::Value cached_data = get_cached_widget_data(widget_id);
    if (!cached_data.isNull()) {
        std::ofstream output_file(output_path);
        Json::StreamWriterBuilder builder;
        builder["commentStyle"] = "None";
        builder["indentation"] = "  ";
        std::string json_data = Json::writeString(builder, cached_data);
        output_file << json_data;
        output_file.close();
    }
}

void EnterpriseDashboardImpl::set_dashboard_theme(const std::string& dashboard_id, DashboardTheme theme) {
    std::lock_guard<std::mutex> lock(dashboards_mutex_);

    auto it = dashboards_.find(dashboard_id);
    if (it != dashboards_.end()) {
        it->second.theme = theme;
        it->second.last_modified = std::chrono::system_clock::now();
    }
}

void EnterpriseDashboardImpl::set_dashboard_layout(const std::string& dashboard_id, DashboardLayout layout) {
    std::lock_guard<std::mutex> lock(dashboards_mutex_);

    auto it = dashboards_.find(dashboard_id);
    if (it != dashboards_.end()) {
        it->second.layout = layout;
        it->second.last_modified = std::chrono::system_clock::now();
        calculate_widget_positions(it->second);
    }
}

void EnterpriseDashboardImpl::set_widget_refresh_interval(const std::string& widget_id, int seconds) {
    // Find the widget and update its refresh interval
    for (auto& [dashboard_id, dashboard] : dashboards_) {
        for (auto& widget : dashboard.widgets) {
            if (widget.widget_id == widget_id) {
                widget.refresh_interval_seconds = seconds;
                dashboard.last_modified = std::chrono::system_clock::now();
                return;
            }
        }
    }
}

bool EnterpriseDashboardImpl::can_access_dashboard(const std::string& dashboard_id, const EnterpriseContext& context) {
    std::lock_guard<std::mutex> lock(dashboards_mutex_);

    auto it = dashboards_.find(dashboard_id);
    if (it == dashboards_.end()) {
        return false;
    }

    const DashboardDefinition& dashboard = it->second;

    // Public dashboards are accessible to everyone
    if (dashboard.is_public) {
        return true;
    }

    // Owner has full access
    if (dashboard.owner_id == context.user_id) {
        return true;
    }

    // Check if user has any of the allowed roles
    for (const auto& role : dashboard.allowed_roles) {
        if (context.has_role(role)) {
            return true;
        }
    }

    return false;
}

bool EnterpriseDashboardImpl::can_modify_dashboard(const std::string& dashboard_id, const EnterpriseContext& context) {
    std::lock_guard<std::mutex> lock(dashboards_mutex_);

    auto it = dashboards_.find(dashboard_id);
    if (it == dashboards_.end()) {
        return false;
    }

    const DashboardDefinition& dashboard = it->second;

    // Only owner can modify the dashboard
    return dashboard.owner_id == context.user_id;
}

void EnterpriseDashboardImpl::set_dashboard_permissions(const std::string& dashboard_id, const std::vector<std::string>& allowed_roles) {
    std::lock_guard<std::mutex> lock(dashboards_mutex_);

    auto it = dashboards_.find(dashboard_id);
    if (it != dashboards_.end()) {
        it->second.allowed_roles = allowed_roles;
        it->second.last_modified = std::chrono::system_clock::now();
    }
}

void EnterpriseDashboardImpl::create_dashboard_from_template(const std::string& template_name, const std::string& dashboard_id) {
    DashboardDefinition template_dashboard;

    if (template_name == "operations") {
        template_dashboard = dashboard_templates::create_operations_dashboard();
    } else if (template_name == "security") {
        template_dashboard = dashboard_templates::create_security_dashboard();
    } else if (template_name == "performance") {
        template_dashboard = dashboard_templates::create_performance_dashboard();
    } else if (template_name == "business") {
        template_dashboard = dashboard_templates::create_business_dashboard();
    } else {
        return; // Unknown template
    }

    template_dashboard.dashboard_id = dashboard_id;
    create_dashboard(template_dashboard);
}

void EnterpriseDashboardImpl::save_dashboard_as_template(const std::string& dashboard_id, const std::string& template_name) {
    // This would save the dashboard as a reusable template
    // For now, just log the action
    log_dashboard_event("template_saved", dashboard_id);
}

std::vector<std::string> EnterpriseDashboardImpl::get_available_templates() const {
    return {
        "operations",
        "security",
        "performance",
        "business",
        "system_health",
        "user_activity",
        "compliance"
    };
}

void EnterpriseDashboardImpl::optimize_dashboard_performance() {
    // Remove old cache entries
    cleanup_expired_cache();

    // Optimize widget update intervals
    for (auto& [dashboard_id, dashboard] : dashboards_) {
        for (auto& widget : dashboard.widgets) {
            // Adjust refresh intervals based on widget type and data volatility
            if (widget.type == DashboardWidgetType::SYSTEM_OVERVIEW ||
                widget.type == DashboardWidgetType::PERFORMANCE_METRICS) {
                // High-frequency updates for performance metrics
                widget.refresh_interval_seconds = std::max(1, widget.refresh_interval_seconds);
            } else if (widget.type == DashboardWidgetType::BUSINESS_INTELLIGENCE ||
                       widget.type == DashboardWidgetType::USER_ACTIVITY) {
                // Lower frequency updates for business metrics
                widget.refresh_interval_seconds = std::max(30, widget.refresh_interval_seconds);
            }
        }
    }

    log_dashboard_event("performance_optimized", "all");
}

void EnterpriseDashboardImpl::cache_widget_data(const std::string& widget_id, const Json::Value& data) {
    std::lock_guard<std::mutex> lock(cache_mutex_);

    widget_cache_[widget_id] = data;
    cache_timestamps_[widget_id] = std::chrono::system_clock::now();

    // Enforce cache size limit
    if (widget_cache_.size() > static_cast<size_t>(max_cache_size_)) {
        // Remove oldest entries
        auto oldest = std::min_element(cache_timestamps_.begin(), cache_timestamps_.end(),
                                     [](const auto& a, const auto& b) {
                                         return a.second < b.second;
                                     });
        widget_cache_.erase(oldest->first);
        cache_timestamps_.erase(oldest->first);
    }
}

Json::Value EnterpriseDashboardImpl::get_cached_widget_data(const std::string& widget_id) const {
    std::lock_guard<std::mutex> lock(cache_mutex_);

    auto it = widget_cache_.find(widget_id);
    if (it != widget_cache_.end()) {
        auto timestamp_it = cache_timestamps_.find(widget_id);
        if (timestamp_it != cache_timestamps_.end()) {
            auto now = std::chrono::system_clock::now();
            if (now - timestamp_it->second < cache_ttl_) {
                return it->second;
            }
        }
    }

    return Json::Value();
}

void EnterpriseDashboardImpl::clear_cache() {
    std::lock_guard<std::mutex> lock(cache_mutex_);
    widget_cache_.clear();
    cache_timestamps_.clear();
}

void EnterpriseDashboardImpl::integrate_with_monitoring(std::shared_ptr<monitoring::EnterpriseMonitor> monitor) {
    std::lock_guard<std::mutex> lock(integrations_mutex_);
    monitor_ = monitor;
}

void EnterpriseDashboardImpl::integrate_with_logging(std::shared_ptr<logging::EnterpriseLogger> logger) {
    std::lock_guard<std::mutex> lock(integrations_mutex_);
    logger_ = logger;
}

void EnterpriseDashboardImpl::integrate_with_security(std::shared_ptr<SecurityManager> security) {
    std::lock_guard<std::mutex> lock(integrations_mutex_);
    security_ = security;
}

void EnterpriseDashboardImpl::integrate_with_user_management(std::shared_ptr<UserManager> user_manager) {
    std::lock_guard<std::mutex> lock(integrations_mutex_);
    user_manager_ = user_manager;
}

// Internal method implementations
void EnterpriseDashboardImpl::auto_update_loop(const std::string& dashboard_id) {
    auto& stop_flag = stop_update_flags_[dashboard_id];
    auto interval = update_intervals_[dashboard_id];
    if (interval.count() == 0) {
        interval = default_update_interval_;
    }

    while (!stop_flag) {
        try {
            update_dashboard_data(dashboard_id);
            widgets_updated_++;
        } catch (const std::exception& e) {
            if (logger_) {
                logger_->error("Auto-update failed for dashboard %s: %s",
                              dashboard_id.c_str(), e.what());
            }
        }

        std::this_thread::sleep_for(interval);
    }
}

void EnterpriseDashboardImpl::update_all_widget_data(const std::string& dashboard_id) {
    std::lock_guard<std::mutex> lock(dashboards_mutex_);

    auto it = dashboards_.find(dashboard_id);
    if (it == dashboards_.end()) {
        return;
    }

    for (const auto& widget : it->second.widgets) {
        if (widget.visible && !widget.data_source.empty()) {
            update_widget_data(widget);
        }
    }
}

void EnterpriseDashboardImpl::update_widget_data(const DashboardWidget& widget) {
    try {
        Json::Value data = fetch_widget_data(widget);
        cache_widget_data(widget.widget_id, data);
    } catch (const std::exception& e) {
        if (logger_) {
            logger_->error("Failed to update widget %s: %s",
                          widget.widget_id.c_str(), e.what());
        }
    }
}

Json::Value EnterpriseDashboardImpl::fetch_widget_data(const DashboardWidget& widget) {
    // Check cache first
    Json::Value cached_data = get_cached_widget_data(widget.widget_id);
    if (!cached_data.isNull()) {
        return cached_data;
    }

    // Fetch from data source
    if (!widget.data_source.empty()) {
        return get_data_source(widget.data_source);
    }

    // Generate synthetic data based on widget type
    switch (widget.type) {
        case DashboardWidgetType::ALERT_PANEL:
            return generate_alert_panel_data_to_json();
        case DashboardWidgetType::HEALTH_STATUS:
            return generate_health_status_data_to_json();
        case DashboardWidgetType::SYSTEM_OVERVIEW:
            return generate_system_overview_data_to_json();
        case DashboardWidgetType::USER_ACTIVITY:
            return generate_user_activity_data_to_json();
        case DashboardWidgetType::PERFORMANCE_METRICS:
            return generate_performance_metrics_data_to_json();
        case DashboardWidgetType::BUSINESS_INTELLIGENCE:
            return generate_business_intelligence_data_to_json();
        default:
            return Json::Value();
    }
}

// Data generation methods
AlertPanelData EnterpriseDashboardImpl::generate_alert_panel_data() {
    AlertPanelData data;
    data.last_updated = std::chrono::system_clock::now();

    // Generate synthetic alert data
    if (monitor_) {
        auto active_alerts = monitor_->get_active_alerts();
        for (const auto& alert : active_alerts) {
            switch (alert.severity) {
                case monitoring::AlertSeverity::CRITICAL:
                case monitoring::AlertSeverity::EMERGENCY:
                    data.critical_count++;
                    break;
                case monitoring::AlertSeverity::WARNING:
                    data.warning_count++;
                    break;
                case monitoring::AlertSeverity::INFO:
                    data.info_count++;
                    break;
                default:
                    break;
            }
        }
    } else {
        // Synthetic data for demonstration
        data.critical_count = 0;
        data.warning_count = 2;
        data.info_count = 5;
    }

    return data;
}

HealthStatusData EnterpriseDashboardImpl::generate_health_status_data() {
    HealthStatusData data;
    data.last_checked = std::chrono::system_clock::now();

    if (monitor_) {
        data.overall_status = monitor_->get_overall_health_status();
        auto health_results = monitor_->get_health_status();

        for (const auto& [check_id, result] : health_results) {
            switch (result.status) {
                case HealthStatus::HEALTHY:
                    data.healthy_components++;
                    break;
                case HealthStatus::DEGRADED:
                    data.degraded_components++;
                    break;
                case HealthStatus::UNHEALTHY:
                    data.unhealthy_components++;
                    break;
                default:
                    break;
            }
        }
    } else {
        // Synthetic data
        data.overall_status = HealthStatus::HEALTHY;
        data.healthy_components = 4;
        data.degraded_components = 1;
        data.unhealthy_components = 0;
    }

    return data;
}

SystemOverviewData EnterpriseDashboardImpl::generate_system_overview_data() {
    SystemOverviewData data;
    data.last_updated = std::chrono::system_clock::now();

    if (monitor_) {
        auto dashboard_data = monitor_->get_dashboard_data();
        if (dashboard_data.isMember("system_overview")) {
            const auto& sys_data = dashboard_data["system_overview"];
            data.cpu_usage_percent = sys_data["cpu_usage_percent"].asDouble();
            data.memory_usage_percent = sys_data["memory_usage_percent"].asDouble();
            data.disk_usage_percent = sys_data["disk_usage_percent"].asDouble();
            data.active_connections = sys_data["active_connections"].asInt();
            data.thread_count = sys_data["thread_count"].asInt();
        }

        if (dashboard_data.isMember("application_metrics")) {
            const auto& app_data = dashboard_data["application_metrics"];
            data.active_users = app_data["active_users"].asInt();
            data.error_rate_percent = app_data["error_rate_percent"].asDouble();
            data.response_time_ms = app_data["average_response_time_ms"].asDouble();
        }
    } else {
        // Synthetic data
        data.cpu_usage_percent = 25.0 + (rand() % 20);
        data.memory_usage_percent = 45.0 + (rand() % 15);
        data.disk_usage_percent = 60.0 + (rand() % 10);
        data.active_users = 150 + (rand() % 50);
        data.active_sessions = 75 + (rand() % 25);
        data.error_rate_percent = 0.5 + (rand() % 2);
        data.response_time_ms = 45.0 + (rand() % 30);
    }

    return data;
}

UserActivityData EnterpriseDashboardImpl::generate_user_activity_data() {
    UserActivityData data;
    data.last_updated = std::chrono::system_clock::now();

    // Synthetic data
    data.total_users = 1250;
    data.active_users_today = 180;
    data.new_users_today = 12;
    data.concurrent_users = 45;

    // Generate hourly activity
    for (int hour = 0; hour < 24; hour++) {
        std::string hour_key = "hour_" + std::to_string(hour);
        data.user_activity_by_hour[hour_key] = std::max(0, 100 - abs(hour - 12) * 5 + (rand() % 20));
    }

    // Feature usage
    data.feature_usage = {
        {"file_loading", 450},
        {"slicing", 380},
        {"gcode_generation", 320},
        {"print_preview", 280},
        {"settings", 200}
    };

    // Top active users
    data.top_active_users = {
        "user_001",
        "user_002",
        "user_003",
        "user_004",
        "user_005"
    };

    return data;
}

PerformanceMetricsData EnterpriseDashboardImpl::generate_performance_metrics_data() {
    PerformanceMetricsData data;
    data.last_updated = std::chrono::system_clock::now();

    if (monitor_) {
        auto dashboard_data = monitor_->get_dashboard_data();
        if (dashboard_data.isMember("application_metrics")) {
            const auto& app_data = dashboard_data["application_metrics"];
            data.requests_per_second = app_data["requests_per_second"].asDouble();
            data.average_response_time_ms = app_data["average_response_time_ms"].asDouble();
            data.error_rate_percent = app_data["error_rate_percent"].asDouble();
        }
    } else {
        // Synthetic data
        data.requests_per_second = 25.0 + (rand() % 15);
        data.average_response_time_ms = 45.0 + (rand() % 30);
        data.p95_response_time_ms = 120.0 + (rand() % 50);
        data.p99_response_time_ms = 200.0 + (rand() % 100);
        data.throughput_mbps = 10.0 + (rand() % 5);
        data.cpu_efficiency_percent = 85.0 + (rand() % 10);
        data.memory_efficiency_percent = 90.0 + (rand() % 8);
    }

    return data;
}

BusinessIntelligenceData EnterpriseDashboardImpl::generate_business_intelligence_data() {
    BusinessIntelligenceData data;
    data.last_updated = std::chrono::system_clock::now();

    // Synthetic data
    data.prints_completed_today = 45;
    data.prints_completed_week = 320;
    data.prints_completed_month = 1250;
    data.revenue_today = 450.75;
    data.revenue_week = 3200.50;
    data.revenue_month = 12500.25;
    data.material_used_kg_today = 2.3;
    data.average_print_time_minutes = 3.5;
    data.success_rate_percent = 98.2;

    // Product metrics
    data.product_metrics = {
        {"small_prints", 25},
        {"medium_prints", 15},
        {"large_prints", 5},
        {"prototypes", 8},
        {"production_parts", 12}
    };

    return data;
}

// Chart rendering methods
void EnterpriseDashboardImpl::render_chart_line(const DashboardChart& chart) {
    // Simple line chart rendering
    // This is a basic implementation - a real implementation would use a proper charting library
    ImGui::Text("Line Chart: %s", chart.title.c_str());
    ImGui::Text("Series: %zu", chart.series.size());
}

void EnterpriseDashboardImpl::render_chart_bar(const DashboardChart& chart) {
    // Simple bar chart rendering
    ImGui::Text("Bar Chart: %s", chart.title.c_str());
    ImGui::Text("Series: %zu", chart.series.size());
}

void EnterpriseDashboardImpl::render_chart_area(const DashboardChart& chart) {
    // Simple area chart rendering
    ImGui::Text("Area Chart: %s", chart.title.c_str());
    ImGui::Text("Series: %zu", chart.series.size());
}

void EnterpriseDashboardImpl::render_chart_scatter(const DashboardChart& chart) {
    // Simple scatter chart rendering
    ImGui::Text("Scatter Chart: %s", chart.title.c_str());
    ImGui::Text("Series: %zu", chart.series.size());
}

// UI and layout methods
void EnterpriseDashboardImpl::apply_dashboard_theme(DashboardTheme theme) {
    ImVec4 bg_color = get_theme_color(theme, true);
    ImVec4 text_color = get_theme_color(theme, false);

    ImGui::StyleColorsDark(); // Start with dark theme as base

    // Customize based on theme
    switch (theme) {
        case DashboardTheme::LIGHT:
            ImGui::StyleColorsLight();
            break;
        case DashboardTheme::BLUE:
            ImGui::GetStyle().Colors[ImGuiCol_WindowBg] = bg_color;
            ImGui::GetStyle().Colors[ImGuiCol_Text] = text_color;
            break;
        case DashboardTheme::GREEN:
            ImGui::GetStyle().Colors[ImGuiCol_WindowBg] = bg_color;
            ImGui::GetStyle().Colors[ImGuiCol_Text] = text_color;
            break;
        case DashboardTheme::RED:
            ImGui::GetStyle().Colors[ImGuiCol_WindowBg] = bg_color;
            ImGui::GetStyle().Colors[ImGuiCol_Text] = text_color;
            break;
        case DashboardTheme::PURPLE:
            ImGui::GetStyle().Colors[ImGuiCol_WindowBg] = bg_color;
            ImGui::GetStyle().Colors[ImGuiCol_Text] = text_color;
            break;
        default:
            break;
    }
}

void EnterpriseDashboardImpl::calculate_widget_positions(DashboardDefinition& dashboard) {
    int widget_index = 0;
    for (auto& widget : dashboard.widgets) {
        widget.position = get_widget_position(dashboard, widget_index);
        widget.size = get_widget_size(dashboard, widget.type);
        widget_index++;
    }
}

ImVec2 EnterpriseDashboardImpl::get_widget_position(const DashboardDefinition& dashboard, int widget_index) const {
    // Simple grid-based positioning
    const float widget_spacing = 10.0f;
    const float sidebar_width = 200.0f; // Account for sidebar

    switch (dashboard.layout) {
        case DashboardLayout::GRID_2X2: {
            int row = widget_index / 2;
            int col = widget_index % 2;
            return ImVec2(sidebar_width + col * (320.0f + widget_spacing) + widget_spacing,
                         80.0f + row * (220.0f + widget_spacing) + widget_spacing);
        }
        case DashboardLayout::GRID_3X3: {
            int row = widget_index / 3;
            int col = widget_index % 3;
            return ImVec2(sidebar_width + col * (320.0f + widget_spacing) + widget_spacing,
                         80.0f + row * (220.0f + widget_spacing) + widget_spacing);
        }
        case DashboardLayout::GRID_4X4: {
            int row = widget_index / 4;
            int col = widget_index % 4;
            return ImVec2(sidebar_width + col * (240.0f + widget_spacing) + widget_spacing,
                         80.0f + row * (180.0f + widget_spacing) + widget_spacing);
        }
        case DashboardLayout::SINGLE_COLUMN: {
            return ImVec2(sidebar_width + widget_spacing,
                         80.0f + widget_index * (250.0f + widget_spacing) + widget_spacing);
        }
        case DashboardLayout::DOUBLE_COLUMN: {
            int col = widget_index % 2;
            int row = widget_index / 2;
            return ImVec2(sidebar_width + col * (400.0f + widget_spacing) + widget_spacing,
                         80.0f + row * (250.0f + widget_spacing) + widget_spacing);
        }
        case DashboardLayout::TRIPLE_COLUMN: {
            int col = widget_index % 3;
            int row = widget_index / 3;
            return ImVec2(sidebar_width + col * (320.0f + widget_spacing) + widget_spacing,
                         80.0f + row * (250.0f + widget_spacing) + widget_spacing);
        }
        default:
            return ImVec2(sidebar_width + widget_spacing, 80.0f + widget_index * 200.0f);
    }
}

ImVec2 EnterpriseDashboardImpl::get_widget_size(const DashboardDefinition& dashboard, DashboardWidgetType type) const {
    // Return appropriate size based on widget type
    switch (type) {
        case DashboardWidgetType::ALERT_PANEL:
        case DashboardWidgetType::HEALTH_STATUS:
            return ImVec2(300.0f, 150.0f);
        case DashboardWidgetType::SYSTEM_OVERVIEW:
        case DashboardWidgetType::PERFORMANCE_METRICS:
        case DashboardWidgetType::BUSINESS_INTELLIGENCE:
            return ImVec2(400.0f, 250.0f);
        case DashboardWidgetType::USER_ACTIVITY:
            return ImVec2(350.0f, 200.0f);
        case DashboardWidgetType::METRIC_CHART:
            return ImVec2(500.0f, 300.0f);
        default:
            return ImVec2(300.0f, 200.0f);
    }
}

void EnterpriseDashboardImpl::cleanup_expired_cache() {
    auto now = std::chrono::system_clock::now();
    std::vector<std::string> to_remove;

    for (const auto& [widget_id, timestamp] : cache_timestamps_) {
        if (now - timestamp > cache_ttl_) {
            to_remove.push_back(widget_id);
        }
    }

    for (const auto& widget_id : to_remove) {
        widget_cache_.erase(widget_id);
        cache_timestamps_.erase(widget_id);
    }
}

void EnterpriseDashboardImpl::log_dashboard_event(const std::string& event, const std::string& dashboard_id) {
    if (logger_) {
        logger_->info("Dashboard event: %s for dashboard %s", event.c_str(), dashboard_id.c_str());
    }
}

void EnterpriseDashboardImpl::log_performance_metrics() {
    auto now = std::chrono::system_clock::now();
    if (now - last_performance_check_ > std::chrono::minutes(5)) {
        if (logger_) {
            logger_->info("Dashboard performance: frames=%lu, widgets_updated=%lu",
                          frames_rendered_.load(), widgets_updated_.load());
        }
        frames_rendered_ = 0;
        widgets_updated_ = 0;
        last_performance_check_ = now;
    }
}

// Helper functions
std::string EnterpriseDashboardImpl::generate_id(const std::string& prefix) {
    static std::atomic<uint64_t> counter{0};
    uint64_t count = counter++;
    auto now = std::chrono::system_clock::now();
    auto timestamp = std::chrono::system_clock::to_time_t(now);

    std::stringstream ss;
    ss << prefix << "-" << timestamp << "-" << std::hex << count;
    return ss.str();
}

std::string EnterpriseDashboardImpl::format_timestamp(std::chrono::system_clock::time_point timestamp) {
    auto time_t = std::chrono::system_clock::to_time_t(timestamp);
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
    return ss.str();
}

std::string EnterpriseDashboardImpl::format_duration(std::chrono::milliseconds duration) {
    auto ms = duration.count();
    if (ms < 1000) {
        return std::to_string(ms) + "ms";
    } else if (ms < 60000) {
        return std::to_string(ms / 1000) + "s";
    } else {
        auto minutes = ms / 60000;
        auto seconds = (ms % 60000) / 1000;
        return std::to_string(minutes) + "m " + std::to_string(seconds) + "s";
    }
}

ImVec2 EnterpriseDashboardImpl::lerp(const ImVec2& a, const ImVec2& b, float t) {
    return ImVec2(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t);
}

float EnterpriseDashboardImpl::smoothstep(float edge0, float edge1, float x) {
    x = std::clamp((x - edge0) / (edge1 - edge0), 0.0f, 1.0f);
    return x * x * (3.0f - 2.0f * x);
}

// Factory function
std::unique_ptr<EnterpriseDashboard> create_enterprise_dashboard() {
    return std::make_unique<EnterpriseDashboardImpl>();
}

// JSON generation helper methods
Json::Value EnterpriseDashboardImpl::generate_alert_panel_data_to_json() {
    auto data = generate_alert_panel_data();
    Json::Value json;
    json["critical_count"] = data.critical_count;
    json["warning_count"] = data.warning_count;
    json["info_count"] = data.info_count;
    return json;
}

Json::Value EnterpriseDashboardImpl::generate_health_status_data_to_json() {
    auto data = generate_health_status_data();
    Json::Value json;
    json["overall_status"] = health_status_to_string(data.overall_status);
    json["healthy_components"] = data.healthy_components;
    json["degraded_components"] = data.degraded_components;
    json["unhealthy_components"] = data.unhealthy_components;
    return json;
}

Json::Value EnterpriseDashboardImpl::generate_system_overview_data_to_json() {
    auto data = generate_system_overview_data();
    Json::Value json;
    json["cpu_usage_percent"] = data.cpu_usage_percent;
    json["memory_usage_percent"] = data.memory_usage_percent;
    json["disk_usage_percent"] = data.disk_usage_percent;
    json["active_users"] = data.active_users;
    json["active_sessions"] = data.active_sessions;
    json["error_rate_percent"] = data.error_rate_percent;
    json["response_time_ms"] = data.response_time_ms;
    return json;
}

Json::Value EnterpriseDashboardImpl::generate_user_activity_data_to_json() {
    auto data = generate_user_activity_data();
    Json::Value json;
    json["active_users_today"] = data.active_users_today;
    json["new_users_today"] = data.new_users_today;
    json["concurrent_users"] = data.concurrent_users;
    return json;
}

Json::Value EnterpriseDashboardImpl::generate_performance_metrics_data_to_json() {
    auto data = generate_performance_metrics_data();
    Json::Value json;
    json["requests_per_second"] = data.requests_per_second;
    json["average_response_time_ms"] = data.average_response_time_ms;
    json["p95_response_time_ms"] = data.p95_response_time_ms;
    json["p99_response_time_ms"] = data.p99_response_time_ms;
    json["cpu_efficiency_percent"] = data.cpu_efficiency_percent;
    json["memory_efficiency_percent"] = data.memory_efficiency_percent;
    return json;
}

Json::Value EnterpriseDashboardImpl::generate_business_intelligence_data_to_json() {
    auto data = generate_business_intelligence_data();
    Json::Value json;
    json["prints_completed_today"] = data.prints_completed_today;
    json["revenue_today"] = data.revenue_today;
    json["material_used_kg_today"] = data.material_used_kg_today;
    json["average_print_time_minutes"] = data.average_print_time_minutes;
    json["success_rate_percent"] = data.success_rate_percent;
    return json;
}

// Dashboard template implementations
namespace dashboard_templates {

DashboardDefinition create_operations_dashboard() {
    DashboardDefinition dashboard;
    dashboard.dashboard_id = "operations-dashboard";
    dashboard.name = "Operations Dashboard";
    dashboard.description = "System operations and performance monitoring";
    dashboard.layout = DashboardLayout::GRID_3X3;
    dashboard.theme = DashboardTheme::DARK;
    dashboard.is_public = true;

    // Add widgets
    DashboardWidget system_overview;
    system_overview.widget_id = "system-overview";
    system_overview.title = "System Overview";
    system_overview.type = DashboardWidgetType::SYSTEM_OVERVIEW;
    system_overview.data_source = "system_metrics";
    system_overview.refresh_interval_seconds = 5;

    DashboardWidget health_status;
    health_status.widget_id = "health-status";
    health_status.title = "Health Status";
    health_status.type = DashboardWidgetType::HEALTH_STATUS;
    health_status.data_source = "health_status";
    health_status.refresh_interval_seconds = 10;

    DashboardWidget performance_metrics;
    performance_metrics.widget_id = "performance-metrics";
    performance_metrics.title = "Performance Metrics";
    performance_metrics.type = DashboardWidgetType::PERFORMANCE_METRICS;
    performance_metrics.data_source = "performance_metrics";
    performance_metrics.refresh_interval_seconds = 5;

    DashboardWidget alert_panel;
    alert_panel.widget_id = "alert-panel";
    alert_panel.title = "Active Alerts";
    alert_panel.type = DashboardWidgetType::ALERT_PANEL;
    alert_panel.data_source = "alert_status";
    alert_panel.refresh_interval_seconds = 10;

    dashboard.widgets = {system_overview, health_status, performance_metrics, alert_panel};

    return dashboard;
}

DashboardDefinition create_security_dashboard() {
    DashboardDefinition dashboard;
    dashboard.dashboard_id = "security-dashboard";
    dashboard.name = "Security Dashboard";
    dashboard.description = "Security monitoring and threat detection";
    dashboard.layout = DashboardLayout::DOUBLE_COLUMN;
    dashboard.theme = DashboardTheme::RED;
    dashboard.is_public = false;

    // Add security-specific widgets
    DashboardWidget security_monitor;
    security_monitor.widget_id = "security-monitor";
    security_monitor.title = "Security Monitor";
    security_monitor.type = DashboardWidgetType::SECURITY_MONITOR;
    security_monitor.data_source = "security_metrics";
    security_monitor.refresh_interval_seconds = 15;

    DashboardWidget alert_panel;
    alert_panel.widget_id = "security-alerts";
    alert_panel.title = "Security Alerts";
    alert_panel.type = DashboardWidgetType::ALERT_PANEL;
    alert_panel.data_source = "security_alerts";
    alert_panel.refresh_interval_seconds = 10;

    dashboard.widgets = {security_monitor, alert_panel};

    return dashboard;
}

DashboardDefinition create_performance_dashboard() {
    DashboardDefinition dashboard;
    dashboard.dashboard_id = "performance-dashboard";
    dashboard.name = "Performance Dashboard";
    dashboard.description = "Application performance and resource usage";
    dashboard.layout = DashboardLayout::GRID_2X2;
    dashboard.theme = DashboardTheme::BLUE;
    dashboard.is_public = true;

    // Add performance widgets
    DashboardWidget perf_metrics;
    perf_metrics.widget_id = "detailed-performance";
    perf_metrics.title = "Detailed Performance";
    perf_metrics.type = DashboardWidgetType::PERFORMANCE_METRICS;
    perf_metrics.data_source = "detailed_performance_metrics";
    perf_metrics.refresh_interval_seconds = 5;

    DashboardWidget resource_usage;
    resource_usage.widget_id = "resource-usage";
    resource_usage.title = "Resource Usage";
    resource_usage.type = DashboardWidgetType::RESOURCE_USAGE;
    resource_usage.data_source = "resource_metrics";
    resource_usage.refresh_interval_seconds = 10;

    dashboard.widgets = {perf_metrics, resource_usage};

    return dashboard;
}

DashboardDefinition create_business_dashboard() {
    DashboardDefinition dashboard;
    dashboard.dashboard_id = "business-dashboard";
    dashboard.name = "Business Intelligence";
    dashboard.description = "Business metrics and analytics";
    dashboard.layout = DashboardLayout::SINGLE_COLUMN;
    dashboard.theme = DashboardTheme::GREEN;
    dashboard.is_public = true;

    // Add business widgets
    DashboardWidget business_metrics;
    business_metrics.widget_id = "business-metrics";
    business_metrics.title = "Business Metrics";
    business_metrics.type = DashboardWidgetType::BUSINESS_INTELLIGENCE;
    business_metrics.data_source = "business_metrics";
    business_metrics.refresh_interval_seconds = 30;

    DashboardWidget user_activity;
    user_activity.widget_id = "user-analytics";
    user_activity.title = "User Analytics";
    user_activity.type = DashboardWidgetType::USER_ACTIVITY;
    user_activity.data_source = "user_activity_metrics";
    user_activity.refresh_interval_seconds = 60;

    dashboard.widgets = {business_metrics, user_activity};

    return dashboard;
}

} // namespace dashboard_templates

} // namespace admin
} // namespace enterprise
} // namespace turbo_snail