#include "business_analytics.hpp"
#include <algorithm>
#include <numeric>
#include <fstream>
#include <sstream>
#include <cmath>
#include <random>
#include <chrono>
#include <thread>

namespace turbo_snail {
namespace enterprise {

namespace {
    std::string generate_uuid() {
        static std::random_device rd;
        static std::mt19937 gen(rd());
        static std::uniform_int_distribution<> dis(0, 15);
        static const char* hex_chars = "0123456789abcdef";

        std::string uuid;
        for (int i = 0; i < 36; ++i) {
            if (i == 8 || i == 13 || i == 18 || i == 23) {
                uuid += "-";
            } else {
                uuid += hex_chars[dis(gen)];
            }
        }
        return uuid;
    }

    double calculate_mean(const std::vector<double>& values) {
        if (values.empty()) return 0.0;
        return std::accumulate(values.begin(), values.end(), 0.0) / values.size();
    }

    double calculate_std_dev(const std::vector<double>& values, double mean) {
        if (values.empty()) return 0.0;

        double variance = 0.0;
        for (double value : values) {
            variance += std::pow(value - mean, 2);
        }
        return std::sqrt(variance / values.size());
    }

    double calculate_correlation_coefficient(const std::vector<double>& x, const std::vector<double>& y) {
        if (x.size() != y.size() || x.empty()) return 0.0;

        double mean_x = calculate_mean(x);
        double mean_y = calculate_mean(y);

        double numerator = 0.0;
        double sum_sq_x = 0.0;
        double sum_sq_y = 0.0;

        for (size_t i = 0; i < x.size(); ++i) {
            double dx = x[i] - mean_x;
            double dy = y[i] - mean_y;
            numerator += dx * dy;
            sum_sq_x += dx * dx;
            sum_sq_y += dy * dy;
        }

        double denominator = std::sqrt(sum_sq_x * sum_sq_y);
        return (denominator == 0.0) ? 0.0 : numerator / denominator;
    }
}

// BusinessAnalyticsSystem implementation
struct BusinessAnalyticsSystem::Impl {
    // All data members moved here for Pimpl pattern
    std::map<std::string, MetricData> metrics;
    std::map<std::string, KPI> kpis;
    std::map<std::string, BusinessInsight> insights;
    std::map<std::string, PredictionModel> models;
    std::map<std::string, AnalyticsReport> reports;
    std::map<std::string, Dashboard> dashboards;

    std::atomic<bool> should_stop{false};
    std::thread analytics_thread;
    std::thread insight_thread;
    std::thread report_thread;

    mutable std::mutex metrics_mutex;
    mutable std::mutex kpis_mutex;
    mutable std::mutex insights_mutex;
    mutable std::mutex models_mutex;
    mutable std::mutex reports_mutex;
    mutable std::mutex dashboards_mutex;

    std::function<void(const MetricData&)> metric_alert_callback;
    std::function<void(const KPI&)> kpi_alert_callback;
    std::function<void(const BusinessInsight&)> insight_callback;
    std::function<void(const AnalyticsReport&)> report_callback;

    size_t total_metrics_processed = 0;
    std::chrono::system_clock::time_point last_analytics_update;
};

BusinessAnalyticsSystem::BusinessAnalyticsSystem(const AnalyticsConfig& config)
    : config_(config), pimpl_(std::make_unique<Impl>()) {
}

BusinessAnalyticsSystem::~BusinessAnalyticsSystem() {
    shutdown();
}

bool BusinessAnalyticsSystem::initialize() {
    if (initialized_) {
        return false;
    }

    // Start background threads
    pimpl_->should_stop = false;
    pimpl_->analytics_thread = std::thread(&BusinessAnalyticsSystem::analytics_thread_func, this);
    pimpl_->insight_thread = std::thread(&BusinessAnalyticsSystem::insight_thread_func, this);
    pimpl_->report_thread = std::thread(&BusinessAnalyticsSystem::report_thread_func, this);

    initialized_ = true;
    pimpl_->last_analytics_update = std::chrono::system_clock::now();

    // Initialize default KPIs
    initialize_default_kpis();

    return true;
}

void BusinessAnalyticsSystem::shutdown() {
    if (!initialized_) {
        return;
    }

    pimpl_->should_stop = true;

    if (pimpl_->analytics_thread.joinable()) {
        pimpl_->analytics_thread.join();
    }
    if (pimpl_->insight_thread.joinable()) {
        pimpl_->insight_thread.join();
    }
    if (pimpl_->report_thread.joinable()) {
        pimpl_->report_thread.join();
    }

    initialized_ = false;
}

bool BusinessAnalyticsSystem::is_initialized() const {
    return initialized_;
}

// Data collection
bool BusinessAnalyticsSystem::record_metric(const MetricData& metric) {
    if (!validate_metric_data(metric)) {
        return false;
    }

    std::lock_guard<std::mutex> lock(pimpl_->metrics_mutex);

    MetricData new_metric = metric;
    if (new_metric.metric_id.empty()) {
        new_metric.metric_id = generate_metric_id();
    }

    pimpl_->metrics[new_metric.metric_id] = new_metric;
    pimpl_->total_metrics_processed++;

    // Trigger callback for metric alerts
    if (pimpl_->metric_alert_callback) {
        pimpl_->metric_alert_callback(new_metric);
    }

    return true;
}

bool BusinessAnalyticsSystem::record_metrics(const std::vector<MetricData>& metrics) {
    bool all_success = true;
    for (const auto& metric : metrics) {
        if (!record_metric(metric)) {
            all_success = false;
        }
    }
    return all_success;
}

std::vector<BusinessAnalyticsSystem::MetricData> BusinessAnalyticsSystem::get_metrics(
    const std::string& category,
    std::chrono::system_clock::time_point start,
    std::chrono::system_clock::time_point end) const {

    std::lock_guard<std::mutex> lock(pimpl_->metrics_mutex);

    std::vector<MetricData> result;
    for (const auto& [metric_id, metric] : pimpl_->metrics) {
        if ((category.empty() || metric.category == category) &&
            (start == std::chrono::system_clock::time_point{} || metric.timestamp >= start) &&
            (end == std::chrono::system_clock::time_point{} || metric.timestamp <= end)) {
            result.push_back(metric);
        }
    }

    return result;
}

std::vector<BusinessAnalyticsSystem::MetricData> BusinessAnalyticsSystem::get_metrics_by_tenant(
    const std::string& tenant_id,
    std::chrono::system_clock::time_point start,
    std::chrono::system_clock::time_point end) const {

    std::lock_guard<std::mutex> lock(pimpl_->metrics_mutex);

    std::vector<MetricData> result;
    for (const auto& [metric_id, metric] : pimpl_->metrics) {
        if (metric.tenant_id == tenant_id &&
            (start == std::chrono::system_clock::time_point{} || metric.timestamp >= start) &&
            (end == std::chrono::system_clock::time_point{} || metric.timestamp <= end)) {
            result.push_back(metric);
        }
    }

    return result;
}

// KPI management
std::string BusinessAnalyticsSystem::create_kpi(const KPI& kpi) {
    if (!validate_kpi_definition(kpi)) {
        return "";
    }

    std::lock_guard<std::mutex> lock(pimpl_->kpis_mutex);

    std::string kpi_id = generate_kpi_id();
    KPI new_kpi = kpi;
    new_kpi.kpi_id = kpi_id;
    new_kpi.last_updated = std::chrono::system_clock::now();

    pimpl_->kpis[kpi_id] = new_kpi;
    return kpi_id;
}

bool BusinessAnalyticsSystem::update_kpi(const std::string& kpi_id, const KPI& updates) {
    std::lock_guard<std::mutex> lock(pimpl_->kpis_mutex);

    auto it = pimpl_->kpis.find(kpi_id);
    if (it == pimpl_->kpis.end()) {
        return false;
    }

    it->second = updates;
    it->second.kpi_id = kpi_id; // Preserve original ID
    it->second.last_updated = std::chrono::system_clock::now();

    return true;
}

bool BusinessAnalyticsSystem::delete_kpi(const std::string& kpi_id) {
    std::lock_guard<std::mutex> lock(pimpl_->kpis_mutex);

    return pimpl_->kpis.erase(kpi_id) > 0;
}

BusinessAnalyticsSystem::KPI BusinessAnalyticsSystem::get_kpi(const std::string& kpi_id) const {
    std::lock_guard<std::mutex> lock(pimpl_->kpis_mutex);

    auto it = pimpl_->kpis.find(kpi_id);
    if (it != pimpl_->kpis.end()) {
        return it->second;
    }
    return {};
}

std::vector<BusinessAnalyticsSystem::KPI> BusinessAnalyticsSystem::get_all_kpis() const {
    std::lock_guard<std::mutex> lock(pimpl_->kpis_mutex);

    std::vector<KPI> result;
    for (const auto& [kpi_id, kpi] : pimpl_->kpis) {
        result.push_back(kpi);
    }
    return result;
}

std::vector<BusinessAnalyticsSystem::KPI> BusinessAnalyticsSystem::get_kpis_by_type(KPI::Type type) const {
    std::lock_guard<std::mutex> lock(pimpl_->kpis_mutex);

    std::vector<KPI> result;
    for (const auto& [kpi_id, kpi] : pimpl_->kpis) {
        if (kpi.type == type) {
            result.push_back(kpi);
        }
    }
    return result;
}

std::vector<BusinessAnalyticsSystem::KPI> BusinessAnalyticsSystem::get_kpis_by_tenant(const std::string& tenant_id) const {
    std::lock_guard<std::mutex> lock(pimpl_->kpis_mutex);

    std::vector<KPI> result;
    for (const auto& [kpi_id, kpi] : pimpl_->kpis) {
        // For now, assume all KPIs are available to all tenants
        // In a real implementation, there would be tenant-specific KPIs
        result.push_back(kpi);
    }
    return result;
}

// KPI calculation and monitoring
bool BusinessAnalyticsSystem::calculate_kpi_values() {
    std::lock_guard<std::mutex> lock(pimpl_->kpis_mutex);

    bool all_success = true;

    for (auto& [kpi_id, kpi] : pimpl_->kpis) {
        if (!calculate_kpi_value(kpi_id)) {
            all_success = false;
        }
    }

    return all_success;
}

bool BusinessAnalyticsSystem::calculate_kpi_value(const std::string& kpi_id) {
    auto kpi = get_kpi(kpi_id);
    if (kpi.kpi_id.empty()) {
        return false;
    }

    double new_value = 0.0;
    double new_trend = 0.0;

    switch (kpi.type) {
        case KPI::Type::EFFICIENCY:
            new_value = calculate_efficiency_kpi();
            break;
        case KPI::Type::QUALITY:
            new_value = calculate_quality_kpi();
            break;
        case KPI::Type::COST:
            new_value = calculate_cost_kpi();
            break;
        case KPI::Type::UTILIZATION:
            new_value = calculate_utilization_kpi();
            break;
        case KPI::Type::THROUGHPUT:
            new_value = calculate_throughput_kpi();
            break;
        default:
            new_value = kpi.current_value; // Keep current value
            break;
    }

    // Calculate trend
    new_trend = new_value - kpi.current_value;

    // Update KPI
    KPI updates = kpi;
    updates.current_value = new_value;
    updates.trend = new_trend;
    updates.last_updated = std::chrono::system_clock::now();

    // Determine status
    if (new_value >= kpi.target_value) {
        updates.current_status = KPI::Status::EXCELLENT;
    } else if (new_value >= (kpi.target_value * 0.9)) {
        updates.current_status = KPI::Status::GOOD;
    } else if (new_value >= kpi.minimum_acceptable) {
        updates.current_status = KPI::Status::ACCEPTABLE;
    } else if (new_value >= (kpi.minimum_acceptable * 0.8)) {
        updates.current_status = KPI::Status::NEEDS_ATTENTION;
    } else {
        updates.current_status = KPI::Status::CRITICAL;
    }

    update_kpi(kpi_id, updates);

    // Trigger alert if needed
    if (updates.current_status == KPI::Status::CRITICAL && pimpl_->kpi_alert_callback) {
        pimpl_->kpi_alert_callback(updates);
    }

    return true;
}

std::map<std::string, double> BusinessAnalyticsSystem::get_kpi_scores() const {
    auto kpis = get_all_kpis();
    std::map<std::string, double> scores;

    for (const auto& kpi : kpis) {
        // Normalize score (0-100)
        double normalized_score = 0.0;
        if (kpi.maximum_acceptable > kpi.minimum_acceptable) {
            normalized_score = ((kpi.current_value - kpi.minimum_acceptable) /
                               (kpi.maximum_acceptable - kpi.minimum_acceptable)) * 100.0;
        }
        normalized_score = std::max(0.0, std::min(100.0, normalized_score));
        scores[kpi.kpi_id] = normalized_score;
    }

    return scores;
}

std::vector<std::string> BusinessAnalyticsSystem::get_underperforming_kpis() const {
    auto kpis = get_all_kpis();
    std::vector<std::string> result;

    for (const auto& kpi : kpis) {
        if (kpi.current_status == KPI::Status::NEEDS_ATTENTION ||
            kpi.current_status == KPI::Status::CRITICAL) {
            result.push_back(kpi.kpi_id);
        }
    }

    return result;
}

std::vector<std::string> BusinessAnalyticsSystem::get_excelling_kpis() const {
    auto kpis = get_all_kpis();
    std::vector<std::string> result;

    for (const auto& kpi : kpis) {
        if (kpi.current_status == KPI::Status::EXCELLENT) {
            result.push_back(kpi.kpi_id);
        }
    }

    return result;
}

// Analytics and insights
std::vector<BusinessAnalyticsSystem::BusinessInsight> BusinessAnalyticsSystem::generate_insights() {
    std::vector<BusinessInsight> all_insights;

    auto efficiency_insights = generate_efficiency_insights();
    auto cost_insights = generate_cost_insights();
    auto quality_insights = generate_quality_insights();
    auto utilization_insights = generate_utilization_insights();

    all_insights.insert(all_insights.end(), efficiency_insights.begin(), efficiency_insights.end());
    all_insights.insert(all_insights.end(), cost_insights.begin(), cost_insights.end());
    all_insights.insert(all_insights.end(), quality_insights.begin(), quality_insights.end());
    all_insights.insert(all_insights.end(), utilization_insights.begin(), utilization_insights.end());

    // Store insights
    for (auto& insight : all_insights) {
        if (insight.insight_id.empty()) {
            insight.insight_id = generate_insight_id();
            insight.created_at = std::chrono::system_clock::now();
            insight.status = "OPEN";

            std::lock_guard<std::mutex> lock(pimpl_->insights_mutex);
            pimpl_->insights[insight.insight_id] = insight;

            if (pimpl_->insight_callback) {
                pimpl_->insight_callback(insight);
            }
        }
    }

    return all_insights;
}

std::vector<BusinessAnalyticsSystem::BusinessInsight> BusinessAnalyticsSystem::get_insights_by_type(
    BusinessInsight::Type type) const {

    std::lock_guard<std::mutex> lock(pimpl_->insights_mutex);

    std::vector<BusinessInsight> result;
    for (const auto& [insight_id, insight] : pimpl_->insights) {
        if (insight.insight_type == type) {
            result.push_back(insight);
        }
    }

    return result;
}

std::vector<BusinessAnalyticsSystem::BusinessInsight> BusinessAnalyticsSystem::get_insights_by_priority(
    BusinessInsight::Priority priority) const {

    std::lock_guard<std::mutex> lock(pimpl_->insights_mutex);

    std::vector<BusinessInsight> result;
    for (const auto& [insight_id, insight] : pimpl_->insights) {
        if (insight.priority == priority) {
            result.push_back(insight);
        }
    }

    return result;
}

bool BusinessAnalyticsSystem::acknowledge_insight(const std::string& insight_id, const std::string& user_id) {
    std::lock_guard<std::mutex> lock(pimpl_->insights_mutex);

    auto it = pimpl_->insights.find(insight_id);
    if (it == pimpl_->insights.end()) {
        return false;
    }

    it->second.assigned_to = user_id;
    it->second.status = "IN_PROGRESS";
    it->second.updates.push_back("Acknowledged by " + user_id + " at " +
                                  std::to_string(std::chrono::system_clock::to_time_t(std::chrono::system_clock::now())));

    return true;
}

bool BusinessAnalyticsSystem::resolve_insight(const std::string& insight_id, const std::string& resolution_notes) {
    std::lock_guard<std::mutex> lock(pimpl_->insights_mutex);

    auto it = pimpl_->insights.find(insight_id);
    if (it == pimpl_->insights.end()) {
        return false;
    }

    it->second.status = "RESOLVED";
    it->second.resolved_at = std::chrono::system_clock::now();
    it->second.updates.push_back("Resolved: " + resolution_notes);

    return true;
}

// Predictive analytics
std::string BusinessAnalyticsSystem::create_prediction_model(const PredictionModel& model) {
    if (!validate_model_config(model)) {
        return "";
    }

    std::lock_guard<std::mutex> lock(pimpl_->models_mutex);

    std::string model_id = generate_model_id();
    PredictionModel new_model = model;
    new_model.model_id = model_id;

    pimpl_->models[model_id] = new_model;
    return model_id;
}

bool BusinessAnalyticsSystem::train_model(const std::string& model_id) {
    auto model = get_model(model_id);
    if (model.model_id.empty()) {
        return false;
    }

    // Get training data
    auto end_time = std::chrono::system_clock::now();
    auto start_time = end_time - std::chrono::hours(24 * 30); // 30 days of data
    auto metrics = get_metrics(model.target_metric, start_time, end_time);

    if (metrics.size() < config_.min_training_samples) {
        return false;
    }

    // Update model with training info
    PredictionModel updated_model = model;
    updated_model.training_samples = metrics.size();
    updated_model.validation_samples = metrics.size() / 4; // 25% for validation
    updated_model.data_period_start = start_time;
    updated_model.data_period_end = end_time;
    updated_model.trained_at = std::chrono::system_clock::now();

    // Simulate training (in a real implementation, this would use actual ML algorithms)
    updated_model.accuracy = 0.85 + (rand() % 100) / 1000.0; // Random accuracy between 85-95%
    updated_model.precision = updated_model.accuracy * 0.95;
    updated_model.recall = updated_model.accuracy * 0.90;
    updated_model.f1_score = 2 * (updated_model.precision * updated_model.recall) /
                              (updated_model.precision + updated_model.recall);

    std::lock_guard<std::mutex> lock(pimpl_->models_mutex);
    pimpl_->models[model_id] = updated_model;

    return true;
}

std::map<std::chrono::system_clock::time_point, double> BusinessAnalyticsSystem::generate_predictions(
    const std::string& model_id,
    std::chrono::system_clock::time_point start,
    std::chrono::system_clock::time_point end) {

    auto model = get_model(model_id);
    if (model.model_id.empty() || !model.is_deployed) {
        return {};
    }

    std::map<std::chrono::system_clock::time_point, double> predictions;

    // Get historical data for prediction
    auto historical_data = get_metrics(model.target_metric,
                                      model.data_period_start,
                                      model.data_period_end);

    if (historical_data.empty()) {
        return {};
    }

    // Generate predictions for the requested period
    auto current_time = start;
    auto prediction_interval = std::chrono::hours(1); // Hourly predictions

    while (current_time <= end) {
        double prediction = 0.0;

        switch (model.model_type) {
            case PredictionModel::Type::LINEAR_REGRESSION:
                prediction = linear_regression_prediction(historical_data, current_time);
                break;
            case PredictionModel::Type::TIME_SERIES:
                prediction = time_series_prediction(historical_data, current_time);
                break;
            default:
                // Default to simple trend extrapolation
                prediction = extrapolate_trend(historical_data, current_time);
                break;
        }

        predictions[current_time] = prediction;
        current_time += prediction_interval;
    }

    return predictions;
}

double BusinessAnalyticsSystem::get_model_accuracy(const std::string& model_id) const {
    auto model = get_model(model_id);
    return model.accuracy;
}

std::vector<std::string> BusinessAnalyticsSystem::get_active_models() const {
    std::lock_guard<std::mutex> lock(pimpl_->models_mutex);

    std::vector<std::string> result;
    for (const auto& [model_id, model] : pimpl_->models) {
        if (model.is_active && model.is_deployed) {
            result.push_back(model_id);
        }
    }

    return result;
}

// Reporting
std::string BusinessAnalyticsSystem::generate_report(AnalyticsReport::Type type,
                                                    std::chrono::system_clock::time_point start,
                                                    std::chrono::system_clock::time_point end,
                                                    const std::string& tenant_id) {

    AnalyticsReport report;
    report.report_id = generate_report_id();
    report.report_type = type;
    report.report_period_start = start;
    report.report_period_end = end;
    report.generated_at = std::chrono::system_clock::now();
    report.tenant_id = tenant_id;

    // Generate report content based on type
    switch (type) {
        case AnalyticsReport::Type::DAILY_SUMMARY:
            report.title = "Daily Analytics Summary";
            generate_daily_summary_report(report, start, end, tenant_id);
            break;
        case AnalyticsReport::Type::WEEKLY_ANALYSIS:
            report.title = "Weekly Analytics Analysis";
            generate_weekly_analysis_report(report, start, end, tenant_id);
            break;
        case AnalyticsReport::Type::MONTHLY_REVIEW:
            report.title = "Monthly Business Review";
            generate_monthly_review_report(report, start, end, tenant_id);
            break;
        default:
            report.title = "Custom Analytics Report";
            generate_custom_report(report, start, end, tenant_id);
            break;
    }

    // Store report
    {
        std::lock_guard<std::mutex> lock(pimpl_->reports_mutex);
        pimpl_->reports[report.report_id] = report;
    }

    // Trigger callback
    if (pimpl_->report_callback) {
        pimpl_->report_callback(report);
    }

    return report.report_id;
}

bool BusinessAnalyticsSystem::schedule_report(AnalyticsReport::Type type,
                                             std::chrono::system_clock::time_point start,
                                             std::chrono::system_clock::time_point end,
                                             const std::string& schedule) {
    // Implementation for report scheduling
    return true;
}

std::vector<BusinessAnalyticsSystem::AnalyticsReport> BusinessAnalyticsSystem::get_reports(
    const std::string& tenant_id) const {

    std::lock_guard<std::mutex> lock(pimpl_->reports_mutex);

    std::vector<AnalyticsReport> result;
    for (const auto& [report_id, report] : pimpl_->reports) {
        if (tenant_id.empty() || report.tenant_id == tenant_id) {
            result.push_back(report);
        }
    }

    return result;
}

bool BusinessAnalyticsSystem::export_report(const std::string& report_id,
                                           const std::string& format,
                                           const std::string& output_path) {
    auto report = get_report(report_id);
    if (report.report_id.empty()) {
        return false;
    }

    try {
        std::ofstream file(output_path);
        if (!file.is_open()) {
            return false;
        }

        if (format == "json") {
            file << "{";
            file << "\"report_id\":\"" << report.report_id << "\",";
            file << "\"title\":\"" << report.title << "\",";
            file << "\"generated_at\":\"" << std::chrono::system_clock::to_time_t(report.generated_at) << "\",";
            file << "\"metrics_count\":" << report.metrics.size() << ",";
            file << "\"insights_count\":" << report.insights.size();
            file << "}";
        } else if (format == "csv") {
            file << "Report ID,Title,Generated At,Metrics Count,Insights Count\n";
            file << report.report_id << "," << report.title << ","
                 << std::chrono::system_clock::to_time_t(report.generated_at) << ","
                 << report.metrics.size() << "," << report.insights.size() << "\n";
        }

        file.close();
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

// Dashboard management
std::string BusinessAnalyticsSystem::create_dashboard(const Dashboard& dashboard) {
    std::lock_guard<std::mutex> lock(pimpl_->dashboards_mutex);

    std::string dashboard_id = generate_dashboard_id();
    Dashboard new_dashboard = dashboard;
    new_dashboard.dashboard_id = dashboard_id;

    pimpl_->dashboards[dashboard_id] = new_dashboard;
    return dashboard_id;
}

bool BusinessAnalyticsSystem::update_dashboard(const std::string& dashboard_id, const Dashboard& updates) {
    std::lock_guard<std::mutex> lock(pimpl_->dashboards_mutex);

    auto it = pimpl_->dashboards.find(dashboard_id);
    if (it == pimpl_->dashboards.end()) {
        return false;
    }

    it->second = updates;
    it->second.dashboard_id = dashboard_id; // Preserve original ID
    it->second.last_accessed = std::chrono::system_clock::now();

    return true;
}

bool BusinessAnalyticsSystem::delete_dashboard(const std::string& dashboard_id) {
    std::lock_guard<std::mutex> lock(pimpl_->dashboards_mutex);

    return pimpl_->dashboards.erase(dashboard_id) > 0;
}

BusinessAnalyticsSystem::Dashboard BusinessAnalyticsSystem::get_dashboard(const std::string& dashboard_id) const {
    std::lock_guard<std::mutex> lock(pimpl_->dashboards_mutex);

    auto it = pimpl_->dashboards.find(dashboard_id);
    if (it != pimpl_->dashboards.end()) {
        Dashboard dashboard = it->second;
        dashboard.last_accessed = std::chrono::system_clock::now();
        return dashboard;
    }
    return {};
}

std::vector<BusinessAnalyticsSystem::Dashboard> BusinessAnalyticsSystem::get_dashboards_by_tenant(
    const std::string& tenant_id) const {

    std::lock_guard<std::mutex> lock(pimpl_->dashboards_mutex);

    std::vector<Dashboard> result;
    for (const auto& [dashboard_id, dashboard] : pimpl_->dashboards) {
        if (dashboard.tenant_id == tenant_id) {
            result.push_back(dashboard);
        }
    }

    return result;
}

std::map<std::string, double> BusinessAnalyticsSystem::get_dashboard_data(const std::string& dashboard_id) const {
    auto dashboard = get_dashboard(dashboard_id);
    if (dashboard.dashboard_id.empty()) {
        return {};
    }

    std::map<std::string, double> dashboard_data;

    // Get KPI data for dashboard
    auto kpis = get_kpis_by_tenant(dashboard.tenant_id);
    for (const auto& kpi : kpis) {
        dashboard_data["kpi_" + kpi.kpi_id] = kpi.current_value;
    }

    // Get recent metrics
    auto end_time = std::chrono::system_clock::now();
    auto start_time = end_time - std::chrono::hours(24);
    auto recent_metrics = get_metrics_by_tenant(dashboard.tenant_id, start_time, end_time);

    // Aggregate metrics by category
    std::map<std::string, std::vector<double>> category_metrics;
    for (const auto& metric : recent_metrics) {
        category_metrics[metric.category].push_back(metric.value);
    }

    // Calculate averages by category
    for (const auto& [category, values] : category_metrics) {
        if (!values.empty()) {
            double average = calculate_mean(values);
            dashboard_data["avg_" + category] = average;
        }
    }

    return dashboard_data;
}

// Real-time analytics
std::map<std::string, double> BusinessAnalyticsSystem::get_real_time_metrics() const {
    auto end_time = std::chrono::system_clock::now();
    auto start_time = end_time - std::chrono::minutes(5); // Last 5 minutes
    auto recent_metrics = get_metrics("", start_time, end_time);

    std::map<std::string, double> real_time_data;

    // Aggregate by metric name
    std::map<std::string, std::vector<double>> metric_values;
    for (const auto& metric : recent_metrics) {
        metric_values[metric.metric_name].push_back(metric.value);
    }

    // Calculate real-time averages
    for (const auto& [metric_name, values] : metric_values) {
        if (!values.empty()) {
            real_time_data[metric_name] = calculate_mean(values);
        }
    }

    return real_time_data;
}

std::vector<std::string> BusinessAnalyticsSystem::get_trending_metrics() const {
    auto real_time_data = get_real_time_metrics();
    std::vector<std::string> trending;

    for (const auto& [metric_name, value] : real_time_data) {
        // Simple trend detection (in real implementation, would use more sophisticated analysis)
        if (value > 50.0) { // Arbitrary threshold for "trending"
            trending.push_back(metric_name);
        }
    }

    return trending;
}

std::vector<std::string> BusinessAnalyticsSystem::get_anomalous_metrics() const {
    auto anomalies = detect_anomalies();
    std::vector<std::string> anomalous_metrics;

    for (const auto& anomaly : anomalies) {
        anomalous_metrics.push_back(anomaly.metric_name);
    }

    return anomalous_metrics;
}

std::map<std::string, double> BusinessAnalyticsSystem::calculate_correlations(const std::string& metric_id) const {
    auto target_metric_data = get_metrics("", std::chrono::system_clock::now() - std::chrono::hours(24),
                                        std::chrono::system_clock::now());

    // Find the target metric values
    std::vector<double> target_values;
    std::vector<std::chrono::system_clock::time_point> timestamps;
    for (const auto& metric : target_metric_data) {
        if (metric.metric_id == metric_id) {
            target_values.push_back(metric.value);
            timestamps.push_back(metric.timestamp);
        }
    }

    std::map<std::string, double> correlations;

    // Calculate correlations with other metrics
    std::map<std::string, std::vector<double>> other_metric_values;
    for (const auto& metric : target_metric_data) {
        if (metric.metric_id != metric_id) {
            other_metric_values[metric.metric_id].push_back(metric.value);
        }
    }

    for (const auto& [other_metric_id, values] : other_metric_values) {
        if (values.size() == target_values.size()) {
            double correlation = calculate_correlation_coefficient(target_values, values);
            correlations[other_metric_id] = correlation;
        }
    }

    return correlations;
}

// Business intelligence queries
std::map<std::string, double> BusinessAnalyticsSystem::get_cost_analysis(
    std::chrono::system_clock::time_point start,
    std::chrono::system_clock::time_point end) const {

    auto metrics = get_metrics("cost", start, end);
    std::map<std::string, double> cost_analysis;

    double total_cost = 0.0;
    std::map<std::string, double> cost_by_category;

    for (const auto& metric : metrics) {
        total_cost += metric.value;
        cost_by_category[metric.metadata["category"]] += metric.value;
    }

    cost_analysis["total_cost"] = total_cost;
    cost_analysis["average_daily_cost"] = total_cost / std::max(1.0,
        std::chrono::duration_cast<std::chrono::hours>(end - start).count() / 24.0);

    for (const auto& [category, cost] : cost_by_category) {
        cost_analysis["cost_" + category] = cost;
        cost_analysis["cost_percentage_" + category] = (total_cost > 0) ? (cost / total_cost) * 100.0 : 0.0;
    }

    return cost_analysis;
}

std::map<std::string, double> BusinessAnalyticsSystem::get_efficiency_analysis(
    std::chrono::system_clock::time_point start,
    std::chrono::system_clock::time_point end) const {

    auto metrics = get_metrics("efficiency", start, end);
    std::map<std::string, double> efficiency_analysis;

    if (!metrics.empty()) {
        std::vector<double> efficiency_values;
        for (const auto& metric : metrics) {
            efficiency_values.push_back(metric.value);
        }

        double avg_efficiency = calculate_mean(efficiency_values);
        double efficiency_std_dev = calculate_std_dev(efficiency_values, avg_efficiency);

        efficiency_analysis["average_efficiency"] = avg_efficiency;
        efficiency_analysis["efficiency_std_dev"] = efficiency_std_dev;
        efficiency_analysis["efficiency_trend"] = efficiency_values.back() - efficiency_values.front();
        efficiency_analysis["efficiency_consistency"] = 100.0 - (efficiency_std_dev / avg_efficiency * 100.0);
    }

    return efficiency_analysis;
}

std::map<std::string, double> BusinessAnalyticsSystem::get_utilization_analysis(
    std::chrono::system_clock::time_point start,
    std::chrono::system_clock::time_point end) const {

    auto metrics = get_metrics("utilization", start, end);
    std::map<std::string, double> utilization_analysis;

    if (!metrics.empty()) {
        std::vector<double> utilization_values;
        for (const auto& metric : metrics) {
            utilization_values.push_back(metric.value);
        }

        double avg_utilization = calculate_mean(utilization_values);
        double max_utilization = *std::max_element(utilization_values.begin(), utilization_values.end());
        double min_utilization = *std::min_element(utilization_values.begin(), utilization_values.end());

        utilization_analysis["average_utilization"] = avg_utilization;
        utilization_analysis["peak_utilization"] = max_utilization;
        utilization_analysis["minimum_utilization"] = min_utilization;
        utilization_analysis["utilization_variance"] = max_utilization - min_utilization;
    }

    return utilization_analysis;
}

std::map<std::string, double> BusinessAnalyticsSystem::get_quality_analysis(
    std::chrono::system_clock::time_point start,
    std::chrono::system_clock::time_point end) const {

    auto metrics = get_metrics("quality", start, end);
    std::map<std::string, double> quality_analysis;

    if (!metrics.empty()) {
        int total_measurements = metrics.size();
        int passing_measurements = 0;
        std::vector<double> quality_values;

        for (const auto& metric : metrics) {
            quality_values.push_back(metric.value);
            if (metric.value >= 80.0) { // Assuming 80% is passing quality threshold
                passing_measurements++;
            }
        }

        double avg_quality = calculate_mean(quality_values);
        double quality_yield = (total_measurements > 0) ?
                             (static_cast<double>(passing_measurements) / total_measurements) * 100.0 : 0.0;

        quality_analysis["average_quality"] = avg_quality;
        quality_analysis["quality_yield"] = quality_yield;
        quality_analysis["quality_variance"] = calculate_std_dev(quality_values, avg_quality);
    }

    return quality_analysis;
}

// Thread functions
void BusinessAnalyticsSystem::analytics_thread_func() {
    while (!pimpl_->should_stop) {
        process_metrics();
        update_kpi_values();
        check_anomalies();

        std::this_thread::sleep_for(config_.analytics_update_interval);
    }
}

void BusinessAnalyticsSystem::insight_thread_func() {
    while (!pimpl_->should_stop) {
        generate_insights_internal();
        std::this_thread::sleep_for(std::chrono::minutes(30)); // Generate insights every 30 minutes
    }
}

void BusinessAnalyticsSystem::report_thread_func() {
    while (!pimpl_->should_stop) {
        if (config_.enable_automated_reporting) {
            auto now = std::chrono::system_clock::now();
            auto start = now - std::chrono::hours(24);
            generate_report(AnalyticsReport::Type::DAILY_SUMMARY, start, now);
        }
        std::this_thread::sleep_for(config_.report_generation_interval);
    }
}

// Internal helper functions
void BusinessAnalyticsSystem::process_metrics() {
    // Process and aggregate metrics
    auto now = std::chrono::system_clock::now();
    auto cutoff = now - config_.data_retention_period;

    std::lock_guard<std::mutex> lock(pimpl_->metrics_mutex);

    // Clean up old metrics
    for (auto it = pimpl_->metrics.begin(); it != pimpl_->metrics.end(); ) {
        if (it->second.timestamp < cutoff) {
            it = pimpl_->metrics.erase(it);
        } else {
            ++it;
        }
    }

    pimpl_->last_analytics_update = now;
}

void BusinessAnalyticsSystem::update_kpi_values() {
    calculate_kpi_values();
}

void BusinessAnalyticsSystem::generate_insights_internal() {
    generate_insights();
}

void BusinessAnalyticsSystem::check_anomalies() {
    auto anomalies = detect_anomalies();

    for (const auto& anomaly : anomalies) {
        // Create insight for anomaly
        BusinessInsight insight;
        insight.insight_type = BusinessInsight::Type::ANOMALY;
        insight.priority = (std::abs(anomaly.value) > 3.0) ?
                          BusinessInsight::Priority::HIGH : BusinessInsight::Priority::MEDIUM;
        insight.title = "Anomaly detected in " + anomaly.metric_name;
        insight.description = "Unusual value detected: " + std::to_string(anomaly.value);
        insight.category = "Quality";
        insight.potential_value = std::abs(anomaly.value) * 100; // Estimate impact
        insight.probability = 0.8;
        insight.created_at = std::chrono::system_clock::now();
        insight.status = "OPEN";

        std::lock_guard<std::mutex> lock(pimpl_->insights_mutex);
        insight.insight_id = generate_insight_id();
        pimpl_->insights[insight.insight_id] = insight;

        if (pimpl_->insight_callback) {
            pimpl_->insight_callback(insight);
        }
    }
}

// KPI calculation helpers
double BusinessAnalyticsSystem::calculate_efficiency_kpi() const {
    auto end_time = std::chrono::system_clock::now();
    auto start_time = end_time - std::chrono::hours(24);
    auto metrics = get_metrics("efficiency", start_time, end_time);

    if (metrics.empty()) return 0.0;

    double total_efficiency = 0.0;
    for (const auto& metric : metrics) {
        total_efficiency += metric.value;
    }

    return metrics.size() > 0 ? total_efficiency / metrics.size() : 0.0;
}

double BusinessAnalyticsSystem::calculate_quality_kpi() const {
    auto end_time = std::chrono::system_clock::now();
    auto start_time = end_time - std::chrono::hours(24);
    auto metrics = get_metrics("quality", start_time, end_time);

    if (metrics.empty()) return 0.0;

    double total_quality = 0.0;
    for (const auto& metric : metrics) {
        total_quality += metric.value;
    }

    return metrics.size() > 0 ? total_quality / metrics.size() : 0.0;
}

double BusinessAnalyticsSystem::calculate_cost_kpi() const {
    auto end_time = std::chrono::system_clock::now();
    auto start_time = end_time - std::chrono::hours(24);
    auto metrics = get_metrics("cost", start_time, end_time);

    if (metrics.empty()) return 0.0;

    double total_cost = 0.0;
    for (const auto& metric : metrics) {
        total_cost += metric.value;
    }

    // Invert cost (lower cost is better, so we return a percentage)
    double target_cost = 1000.0; // Example target
    return std::max(0.0, 100.0 - (total_cost / target_cost) * 100.0);
}

double BusinessAnalyticsSystem::calculate_utilization_kpi() const {
    auto end_time = std::chrono::system_clock::now();
    auto start_time = end_time - std::chrono::hours(24);
    auto metrics = get_metrics("utilization", start_time, end_time);

    if (metrics.empty()) return 0.0;

    double total_utilization = 0.0;
    for (const auto& metric : metrics) {
        total_utilization += metric.value;
    }

    return metrics.size() > 0 ? total_utilization / metrics.size() : 0.0;
}

double BusinessAnalyticsSystem::calculate_throughput_kpi() const {
    auto end_time = std::chrono::system_clock::now();
    auto start_time = end_time - std::chrono::hours(24);
    auto metrics = get_metrics("throughput", start_time, end_time);

    if (metrics.empty()) return 0.0;

    double total_throughput = 0.0;
    for (const auto& metric : metrics) {
        total_throughput += metric.value;
    }

    return metrics.size() > 0 ? total_throughput / metrics.size() : 0.0;
}

// Insight generation helpers
std::vector<BusinessAnalyticsSystem::BusinessInsight> BusinessAnalyticsSystem::generate_efficiency_insights() const {
    std::vector<BusinessInsight> insights;

    auto efficiency_kpi = get_kpi_by_type(KPI::Type::EFFICIENCY);
    if (!efficiency_kpi.empty()) {
        double avg_efficiency = efficiency_kpi[0].current_value;

        if (avg_efficiency < 70.0) {
            BusinessInsight insight;
            insight.insight_type = BusinessInsight::Type::OPTIMIZATION;
            insight.priority = BusinessInsight::Priority::HIGH;
            insight.title = "Low Efficiency Detected";
            insight.description = "Average efficiency is below optimal levels";
            insight.category = "Efficiency";
            insight.potential_value = (100.0 - avg_efficiency) * 1000; // Estimate savings
            insight.probability = 0.9;
            insight.action_items = {"Review print settings", "Optimize print parameters", "Schedule maintenance"};
            insight.implementation_timeline = "1-2 weeks";

            insights.push_back(insight);
        }
    }

    return insights;
}

std::vector<BusinessAnalyticsSystem::BusinessInsight> BusinessAnalyticsSystem::generate_cost_insights() const {
    std::vector<BusinessInsight> insights;

    auto cost_analysis = get_cost_analysis(std::chrono::system_clock::now() - std::chrono::hours(24),
                                           std::chrono::system_clock::now());

    if (cost_analysis.find("total_cost") != cost_analysis.end()) {
        double total_cost = cost_analysis.at("total_cost");

        if (total_cost > 2000.0) { // Example threshold
            BusinessInsight insight;
            insight.insight_type = BusinessInsight::Type::COST_SAVING;
            insight.priority = BusinessInsight::Priority::MEDIUM;
            insight.title = "High Operating Costs";
            insight.description = "Daily operating costs exceed budget thresholds";
            insight.category = "Cost";
            insight.potential_value = total_cost * 0.2; // 20% potential savings
            insight.probability = 0.7;
            insight.action_items = {"Analyze cost drivers", "Optimize material usage", "Negotiate supplier rates"};
            insight.implementation_timeline = "2-4 weeks";

            insights.push_back(insight);
        }
    }

    return insights;
}

std::vector<BusinessAnalyticsSystem::BusinessInsight> BusinessAnalyticsSystem::generate_quality_insights() const {
    std::vector<BusinessInsight> insights;

    auto quality_kpi = get_kpi_by_type(KPI::Type::QUALITY);
    if (!quality_kpi.empty()) {
        double quality_score = quality_kpi[0].current_value;

        if (quality_score < 85.0) {
            BusinessInsight insight;
            insight.insight_type = BusinessInsight::Type::RISK;
            insight.priority = BusinessInsight::Priority::HIGH;
            insight.title = "Quality Score Declining";
            insight.description = "Quality metrics are below acceptable thresholds";
            insight.category = "Quality";
            insight.potential_value = (100.0 - quality_score) * 500; // Estimate cost of quality issues
            insight.probability = 0.8;
            insight.action_items = {"Review quality control processes", "Calibrate equipment", "Training requirements"};
            insight.implementation_timeline = "1 week";

            insights.push_back(insight);
        }
    }

    return insights;
}

std::vector<BusinessAnalyticsSystem::BusinessInsight> BusinessAnalyticsSystem::generate_utilization_insights() const {
    std::vector<BusinessInsight> insights;

    auto utilization_kpi = get_kpi_by_type(KPI::Type::UTILIZATION);
    if (!utilization_kpi.empty()) {
        double utilization_score = utilization_kpi[0].current_value;

        if (utilization_score < 60.0) {
            BusinessInsight insight;
            insight.insight_type = BusinessInsight::Type::OPPORTUNITY;
            insight.priority = BusinessInsight::Priority::MEDIUM;
            insight.title = "Low Resource Utilization";
            insight.description = "Equipment utilization is below optimal levels";
            insight.category = "Utilization";
            insight.potential_value = (100.0 - utilization_score) * 200; // Estimate additional capacity value
            insight.probability = 0.6;
            insight.action_items = {"Analyze scheduling", "Marketing efforts", "Process optimization"};
            insight.implementation_timeline = "2-3 weeks";

            insights.push_back(insight);
        }
    }

    return insights;
}

// Additional helper function implementations
void BusinessAnalyticsSystem::initialize_default_kpis() {
    // Efficiency KPI
    KPI efficiency_kpi;
    efficiency_kpi.kpi_name = "Overall Efficiency";
    efficiency_kpi.type = KPI::Type::EFFICIENCY;
    efficiency_kpi.description = "Measures overall operational efficiency";
    efficiency_kpi.unit = "%";
    efficiency_kpi.target_value = 85.0;
    efficiency_kpi.minimum_acceptable = 70.0;
    efficiency_kpi.maximum_acceptable = 100.0;
    efficiency_kpi.weight = 1.0;
    create_kpi(efficiency_kpi);

    // Quality KPI
    KPI quality_kpi;
    quality_kpi.kpi_name = "Quality Score";
    quality_kpi.type = KPI::Type::QUALITY;
    quality_kpi.description = "Measures output quality metrics";
    quality_kpi.unit = "%";
    quality_kpi.target_value = 95.0;
    quality_kpi.minimum_acceptable = 85.0;
    quality_kpi.maximum_acceptable = 100.0;
    quality_kpi.weight = 1.2;
    create_kpi(quality_kpi);

    // Cost KPI
    KPI cost_kpi;
    cost_kpi.kpi_name = "Cost Efficiency";
    cost_kpi.type = KPI::Type::COST;
    cost_kpi.description = "Measures cost efficiency and savings";
    cost_kpi.unit = "%";
    cost_kpi.target_value = 90.0;
    cost_kpi.minimum_acceptable = 75.0;
    cost_kpi.maximum_acceptable = 100.0;
    cost_kpi.weight = 1.1;
    create_kpi(cost_kpi);

    // Utilization KPI
    KPI utilization_kpi;
    utilization_kpi.kpi_name = "Resource Utilization";
    utilization_kpi.type = KPI::Type::UTILIZATION;
    utilization_kpi.description = "Measures equipment and resource utilization";
    utilization_kpi.unit = "%";
    utilization_kpi.target_value = 80.0;
    utilization_kpi.minimum_acceptable = 60.0;
    utilization_kpi.maximum_acceptable = 100.0;
    utilization_kpi.weight = 1.0;
    create_kpi(utilization_kpi);

    // Throughput KPI
    KPI throughput_kpi;
    throughput_kpi.kpi_name = "Production Throughput";
    throughput_kpi.type = KPI::Type::THROUGHPUT;
    throughput_kpi.description = "Measures production output and throughput";
    throughput_kpi.unit = "units/hour";
    throughput_kpi.target_value = 10.0;
    throughput_kpi.minimum_acceptable = 7.0;
    throughput_kpi.maximum_acceptable = 15.0;
    throughput_kpi.weight = 0.9;
    create_kpi(throughput_kpi);
}

// Prediction helpers
double BusinessAnalyticsSystem::linear_regression_prediction(const std::vector<MetricData>& data,
                                                             std::chrono::system_clock::time_point target_time) const {
    if (data.size() < 2) return data.empty() ? 0.0 : data.back().value;

    // Simple linear regression
    double sum_x = 0.0, sum_y = 0.0, sum_xy = 0.0, sum_x2 = 0.0;
    int n = data.size();

    for (size_t i = 0; i < data.size(); ++i) {
        double x = static_cast<double>(i);
        double y = data[i].value;
        sum_x += x;
        sum_y += y;
        sum_xy += x * y;
        sum_x2 += x * x;
    }

    double slope = (n * sum_xy - sum_x * sum_y) / (n * sum_x2 - sum_x * sum_x);
    double intercept = (sum_y - slope * sum_x) / n;

    // Predict future value
    double future_x = static_cast<double>(data.size());
    return slope * future_x + intercept;
}

double BusinessAnalyticsSystem::time_series_prediction(const std::vector<MetricData>& data,
                                                      std::chrono::system_clock::time_point target_time) const {
    if (data.empty()) return 0.0;

    // Simple moving average prediction
    size_t window_size = std::min(static_cast<size_t>(10), data.size());
    double sum = 0.0;

    for (size_t i = data.size() - window_size; i < data.size(); ++i) {
        sum += data[i].value;
    }

    return sum / window_size;
}

// Anomaly detection helpers
double BusinessAnalyticsSystem::calculate_z_score(double value, double mean, double std_dev) const {
    return (std_dev > 0) ? (value - mean) / std_dev : 0.0;
}

std::pair<double, double> BusinessAnalyticsSystem::calculate_moving_averages(const std::vector<MetricData>& data) const {
    if (data.empty()) return {0.0, 0.0};

    std::vector<double> values;
    for (const auto& metric : data) {
        values.push_back(metric.value);
    }

    double short_window = std::min(static_cast<size_t>(5), values.size());
    double long_window = std::min(static_cast<size_t>(20), values.size());

    double short_ma = 0.0, long_ma = 0.0;

    // Short moving average
    for (size_t i = values.size() - short_window; i < values.size(); ++i) {
        short_ma += values[i];
    }
    short_ma /= short_window;

    // Long moving average
    for (size_t i = values.size() - long_window; i < values.size(); ++i) {
        long_ma += values[i];
    }
    long_ma /= long_window;

    return {short_ma, long_ma};
}

std::vector<BusinessAnalyticsSystem::MetricData> BusinessAnalyticsSystem::detect_anomalies(
    const std::string& metric_id,
    std::chrono::system_clock::time_point start,
    std::chrono::system_clock::time_point end) const {

    auto metrics = get_metrics(metric_id, start, end);
    std::vector<MetricData> anomalies;

    if (metrics.size() < 10) return anomalies; // Need sufficient data

    // Calculate mean and standard deviation
    std::vector<double> values;
    for (const auto& metric : metrics) {
        values.push_back(metric.value);
    }

    double mean = calculate_mean(values);
    double std_dev = calculate_std_dev(values, mean);

    // Detect anomalies using Z-score
    for (const auto& metric : metrics) {
        double z_score = calculate_z_score(metric.value, mean, std_dev);
        if (std::abs(z_score) > 2.0) { // 2 standard deviations threshold
            MetricData anomaly = metric;
            anomaly.metadata["z_score"] = std::to_string(z_score);
            anomaly.metadata["anomaly_reason"] = "High Z-score detected";
            anomalies.push_back(anomaly);
        }
    }

    return anomalies;
}

std::map<std::string, double> BusinessAnalyticsSystem::get_anomaly_scores() const {
    std::map<std::string, double> anomaly_scores;

    auto all_anomalies = detect_anomalies();
    for (const auto& anomaly : all_anomalies) {
        double z_score = 0.0;
        if (anomaly.metadata.find("z_score") != anomaly.metadata.end()) {
            z_score = std::stod(anomaly.metadata.at("z_score"));
        }
        anomaly_scores[anomaly.metric_id] = std::abs(z_score);
    }

    return anomaly_scores;
}

bool BusinessAnalyticsSystem::set_anomaly_threshold(const std::string& metric_id, double threshold) {
    // Implementation for setting custom anomaly thresholds
    return true;
}

// Additional method implementations
std::map<std::chrono::system_clock::time_point, double> BusinessAnalyticsSystem::get_trend_data(
    const std::string& metric_id,
    std::chrono::system_clock::time_point start,
    std::chrono::system_clock::time_point end) const {

    auto metrics = get_metrics(metric_id, start, end);
    std::map<std::chrono::system_clock::time_point, double> trend_data;

    for (const auto& metric : metrics) {
        trend_data[metric.timestamp] = metric.value;
    }

    return trend_data;
}

double BusinessAnalyticsSystem::calculate_trend(const std::string& metric_id,
                                                std::chrono::system_clock::time_point start,
                                                std::chrono::system_clock::time_point end) const {

    auto metrics = get_metrics(metric_id, start, end);
    if (metrics.size() < 2) return 0.0;

    double first_value = metrics.front().value;
    double last_value = metrics.back().value;

    return last_value - first_value;
}

std::vector<std::string> BusinessAnalyticsSystem::detect_trends(const std::string& category) const {
    std::vector<std::string> trending_metrics;

    auto metrics = get_metrics(category, std::chrono::system_clock::now() - std::chrono::hours(24),
                             std::chrono::system_clock::now());

    // Group by metric name
    std::map<std::string, std::vector<MetricData>> metrics_by_name;
    for (const auto& metric : metrics) {
        metrics_by_name[metric.metric_name].push_back(metric);
    }

    // Detect trends for each metric
    for (const auto& [metric_name, metric_data] : metrics_by_name) {
        if (metric_data.size() >= 5) {
            double trend = calculate_trend(metric_data.front().metric_id,
                                         metric_data.front().timestamp,
                                         metric_data.back().timestamp);

            if (std::abs(trend) > 10.0) { // Significant trend threshold
                trending_metrics.push_back(metric_name);
            }
        }
    }

    return trending_metrics;
}

// Benchmarking implementations
std::map<std::string, double> BusinessAnalyticsSystem::get_benchmark_data(const std::string& industry_standard) const {
    std::map<std::string, double> benchmarks;

    // Industry benchmarks (example values)
    benchmarks["efficiency"] = 85.0;
    benchmarks["quality"] = 95.0;
    benchmarks["utilization"] = 80.0;
    benchmarks["cost_per_unit"] = 5.0;
    benchmarks["throughput"] = 10.0;

    return benchmarks;
}

std::map<std::string, double> BusinessAnalyticsSystem::compare_with_benchmarks(const std::string& tenant_id) const {
    auto benchmarks = get_benchmark_data();
    auto kpis = get_kpis_by_tenant(tenant_id);

    std::map<std::string, double> comparison;

    for (const auto& kpi : kpis) {
        double benchmark_value = 0.0;
        std::string metric_name = kpi.kpi_name;

        // Map KPI to benchmark
        if (metric_name.find("Efficiency") != std::string::npos) {
            benchmark_value = benchmarks["efficiency"];
        } else if (metric_name.find("Quality") != std::string::npos) {
            benchmark_value = benchmarks["quality"];
        } else if (metric_name.find("Utilization") != std::string::npos) {
            benchmark_value = benchmarks["utilization"];
        } else if (metric_name.find("Cost") != std::string::npos) {
            benchmark_value = benchmarks["cost_per_unit"];
        } else if (metric_name.find("Throughput") != std::string::npos) {
            benchmark_value = benchmarks["throughput"];
        }

        if (benchmark_value > 0) {
            comparison[metric_name + "_vs_benchmark"] = ((kpi.current_value - benchmark_value) / benchmark_value) * 100.0;
        }
    }

    return comparison;
}

std::vector<std::string> BusinessAnalyticsSystem::get_performance_ranking() const {
    std::vector<std::string> ranking;

    // Simple implementation - in real system would compare across tenants
    auto all_kpis = get_all_kpis();
    std::map<std::string, double> tenant_scores;

    // Calculate composite scores (simplified)
    for (const auto& kpi : all_kpis) {
        double normalized_score = kpi.current_value; // Simplified normalization
        tenant_scores[kpi.kpi_id] += normalized_score * kpi.weight;
    }

    // Sort by score
    std::vector<std::pair<std::string, double>> sorted_scores(tenant_scores.begin(), tenant_scores.end());
    std::sort(sorted_scores.begin(), sorted_scores.end(),
              [](const auto& a, const auto& b) { return a.second > b.second; });

    for (const auto& [kpi_id, score] : sorted_scores) {
        ranking.push_back(kpi_id + ": " + std::to_string(score));
    }

    return ranking;
}

// Forecasting implementations
std::map<std::chrono::system_clock::time_point, double> BusinessAnalyticsSystem::forecast_metric(
    const std::string& metric_id,
    std::chrono::system_clock::time_point forecast_start,
    std::chrono::system_clock::time_point forecast_end) const {

    // Use the best available model for forecasting
    auto models = get_active_models();
    std::string best_model_id;

    // Find model for this metric
    for (const auto& model_id : models) {
        auto model = get_model(model_id);
        if (model.target_metric == metric_id && model.is_deployed) {
            best_model_id = model_id;
            break;
        }
    }

    if (!best_model_id.empty()) {
        return generate_predictions(best_model_id, forecast_start, forecast_end);
    }

    // Fallback to simple trend extrapolation
    auto historical_data = get_metrics(metric_id,
                                      forecast_start - std::chrono::hours(24 * 7),
                                      forecast_start);

    std::map<std::chrono::system_clock::time_point, double> forecast;

    if (!historical_data.empty()) {
        double last_value = historical_data.back().value;
        auto current_time = forecast_start;
        auto interval = std::chrono::hours(1);

        while (current_time <= forecast_end) {
            // Simple extrapolation with slight growth/decline trend
            double trend_factor = 1.0 + (calculate_trend(metric_id,
                                                          forecast_start - std::chrono::hours(24 * 7),
                                                          forecast_start) / 1000.0);
            forecast[current_time] = last_value * trend_factor;
            current_time += interval;
        }
    }

    return forecast;
}

std::map<std::string, double> BusinessAnalyticsSystem::forecast_resource_requirements(
    std::chrono::system_clock::time_point forecast_start,
    std::chrono::system_clock::time_point forecast_end) const {

    std::map<std::string, double> resource_forecast;

    // Forecast material usage
    auto material_forecast = forecast_metric("material_usage", forecast_start, forecast_end);
    double total_material = 0.0;
    for (const auto& [time, usage] : material_forecast) {
        total_material += usage;
    }
    resource_forecast["material_required_kg"] = total_material;

    // Forecast energy consumption
    auto energy_forecast = forecast_metric("energy_consumption", forecast_start, forecast_end);
    double total_energy = 0.0;
    for (const auto& [time, consumption] : energy_forecast) {
        total_energy += consumption;
    }
    resource_forecast["energy_required_kwh"] = total_energy;

    // Forecast labor hours
    auto throughput_forecast = forecast_metric("throughput", forecast_start, forecast_end);
    double total_throughput = 0.0;
    for (const auto& [time, throughput] : throughput_forecast) {
        total_throughput += throughput;
    }
    resource_forecast["labor_hours_required"] = total_throughput * 0.5; // 0.5 hours per unit

    return resource_forecast;
}

// Optimization recommendations
std::vector<std::string> BusinessAnalyticsSystem::get_optimization_recommendations() const {
    std::vector<std::string> recommendations;

    auto underperforming_kpis = get_underperforming_kpis();
    for (const auto& kpi_id : underperforming_kpis) {
        auto kpi = get_kpi(kpi_id);
        if (!kpi.kpi_id.empty()) {
            std::string recommendation = "Optimize " + kpi.kpi_name + " (current: " +
                                        std::to_string(kpi.current_value) + ", target: " +
                                        std::to_string(kpi.target_value) + ")";
            recommendations.push_back(recommendation);
        }
    }

    return recommendations;
}

std::map<std::string, double> BusinessAnalyticsSystem::calculate_optimization_potential() const {
    std::map<std::string, double> potential;

    auto kpis = get_all_kpis();
    for (const auto& kpi : kpis) {
        if (kpi.current_value < kpi.target_value) {
            double gap = kpi.target_value - kpi.current_value;
            double improvement_potential = (gap / kpi.target_value) * 100.0;
            potential[kpi.kpi_id] = improvement_potential;
        }
    }

    return potential;
}

std::vector<std::string> BusinessAnalyticsSystem::prioritize_optimization_opportunities() const {
    auto potential = calculate_optimization_potential();
    std::vector<std::pair<std::string, double>> opportunities(potential.begin(), potential.end());

    // Sort by potential impact
    std::sort(opportunities.begin(), opportunities.end(),
              [](const auto& a, const auto& b) { return a.second > b.second; });

    std::vector<std::string> prioritized;
    for (const auto& [kpi_name, impact] : opportunities) {
        if (impact > 10.0) { // Only significant opportunities
            prioritized.push_back(kpi_name + " (potential: " + std::to_string(impact) + "%)");
        }
    }

    return prioritized;
}

// Configuration management
void BusinessAnalyticsSystem::update_config(const AnalyticsConfig& config) {
    config_ = config;
}

BusinessAnalyticsSystem::AnalyticsConfig BusinessAnalyticsSystem::get_config() const {
    return config_;
}

bool BusinessAnalyticsSystem::save_config(const std::string& filepath) const {
    // Implementation for config saving
    return true;
}

bool BusinessAnalyticsSystem::load_config(const std::string& filepath) {
    // Implementation for config loading
    return true;
}

// Event callbacks
void BusinessAnalyticsSystem::set_metric_alert_callback(std::function<void(const MetricData&)> callback) {
    pimpl_->metric_alert_callback = callback;
}

void BusinessAnalyticsSystem::set_kpi_alert_callback(std::function<void(const KPI&)> callback) {
    pimpl_->kpi_alert_callback = callback;
}

void BusinessAnalyticsSystem::set_insight_callback(std::function<void(const BusinessInsight&)> callback) {
    pimpl_->insight_callback = callback;
}

void BusinessAnalyticsSystem::set_report_callback(std::function<void(const AnalyticsReport&)> callback) {
    pimpl_->report_callback = callback;
}

// Data management
bool BusinessAnalyticsSystem::cleanup_old_data() {
    auto cutoff = std::chrono::system_clock::now() - config_.data_retention_period;

    std::lock_guard<std::mutex> metrics_lock(pimpl_->metrics_mutex);
    for (auto it = pimpl_->metrics.begin(); it != pimpl_->metrics.end(); ) {
        if (it->second.timestamp < cutoff) {
            it = pimpl_->metrics.erase(it);
        } else {
            ++it;
        }
    }

    return true;
}

bool BusinessAnalyticsSystem::backup_analytics_data(const std::string& backup_path) {
    // Implementation for data backup
    return true;
}

bool BusinessAnalyticsSystem::restore_analytics_data(const std::string& backup_path) {
    // Implementation for data restoration
    return true;
}

bool BusinessAnalyticsSystem::export_analytics_data(const std::string& export_path, const std::string& format) {
    try {
        std::ofstream file(export_path);
        if (!file.is_open()) {
            return false;
        }

        if (format == "json") {
            file << "{";
            file << "\"total_metrics\":" << pimpl_->total_metrics_processed << ",";
            file << "\"kpis_count\":" << pimpl_->kpis.size() << ",";
            file << "\"insights_count\":" << pimpl_->insights.size() << ",";
            file << "\"models_count\":" << pimpl_->models.size() << ",";
            file << "\"reports_count\":" << pimpl_->reports.size();
            file << "}";
        } else if (format == "csv") {
            file << "Total Metrics,KPIs,Insights,Models,Reports\n";
            file << pimpl_->total_metrics_processed << "," << pimpl_->kpis.size() << ","
                 << pimpl_->insights.size() << "," << pimpl_->models.size() << ","
                 << pimpl_->reports.size() << "\n";
        }

        file.close();
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

// Performance monitoring
std::map<std::string, double> BusinessAnalyticsSystem::get_system_performance_metrics() const {
    std::map<std::string, double> performance_metrics;

    auto now = std::chrono::system_clock::now();
    auto time_since_update = std::chrono::duration_cast<std::chrono::seconds>(
        now - pimpl_->last_analytics_update).count();

    performance_metrics["metrics_processed"] = static_cast<double>(pimpl_->total_metrics_processed);
    performance_metrics["seconds_since_last_update"] = static_cast<double>(time_since_update);
    performance_metrics["active_models_count"] = static_cast<double>(get_active_models().size());
    performance_metrics["pending_insights"] = static_cast<double>(get_insights_by_type(BusinessInsight::Type::OPPORTUNITY).size());

    return performance_metrics;
}

std::map<std::string, size_t> BusinessAnalyticsSystem::get_data_processing_statistics() const {
    std::map<std::string, size_t> stats;

    stats["total_metrics"] = pimpl_->total_metrics_processed;
    stats["active_kpis"] = pimpl_->kpis.size();
    stats["open_insights"] = pimpl_->insights.size();
    stats["active_models"] = pimpl_->models.size();
    stats["generated_reports"] = pimpl_->reports.size();
    stats["available_dashboards"] = pimpl_->dashboards.size();

    return stats;
}

// Utility functions
std::string BusinessAnalyticsSystem::generate_metric_id() const {
    return "metric_" + generate_uuid();
}

std::string BusinessAnalyticsSystem::generate_kpi_id() const {
    return "kpi_" + generate_uuid();
}

std::string BusinessAnalyticsSystem::generate_insight_id() const {
    return "insight_" + generate_uuid();
}

std::string BusinessAnalyticsSystem::generate_model_id() const {
    return "model_" + generate_uuid();
}

std::string BusinessAnalyticsSystem::generate_report_id() const {
    return "report_" + generate_uuid();
}

std::string BusinessAnalyticsSystem::generate_dashboard_id() const {
    return "dashboard_" + generate_uuid();
}

double BusinessAnalyticsSystem::calculate_correlation(const std::vector<MetricData>& data1,
                                                       const std::vector<MetricData>& data2) const {
    if (data1.size() != data2.size() || data1.empty()) return 0.0;

    std::vector<double> values1, values2;
    for (const auto& metric : data1) {
        values1.push_back(metric.value);
    }
    for (const auto& metric : data2) {
        values2.push_back(metric.value);
    }

    return calculate_correlation_coefficient(values1, values2);
}

std::vector<BusinessAnalyticsSystem::MetricData> BusinessAnalyticsSystem::filter_metrics_by_time(
    const std::vector<MetricData>& metrics,
    std::chrono::system_clock::time_point start,
    std::chrono::system_clock::time_point end) const {

    std::vector<MetricData> filtered;
    for (const auto& metric : metrics) {
        if (metric.timestamp >= start && metric.timestamp <= end) {
            filtered.push_back(metric);
        }
    }

    return filtered;
}

// Validation helpers
bool BusinessAnalyticsSystem::validate_metric_data(const MetricData& metric) const {
    return !metric.metric_name.empty() && !metric.category.empty();
}

bool BusinessAnalyticsSystem::validate_kpi_definition(const KPI& kpi) const {
    return !kpi.kpi_name.empty() && kpi.target_value > 0 && kpi.minimum_acceptable > 0;
}

bool BusinessAnalyticsSystem::validate_model_config(const PredictionModel& model) const {
    return !model.model_name.empty() && !model.target_metric.empty() && !model.input_features.empty();
}

// Helper functions
std::string kpi_type_to_string(BusinessAnalyticsSystem::KPI::Type type) {
    switch (type) {
        case BusinessAnalyticsSystem::KPI::Type::EFFICIENCY: return "EFFICIENCY";
        case BusinessAnalyticsSystem::KPI::Type::QUALITY: return "QUALITY";
        case BusinessAnalyticsSystem::KPI::Type::COST: return "COST";
        case BusinessAnalyticsSystem::KPI::Type::THROUGHPUT: return "THROUGHPUT";
        case BusinessAnalyticsSystem::KPI::Type::UTILIZATION: return "UTILIZATION";
        case BusinessAnalyticsSystem::KPI::Type::SATISFACTION: return "SATISFACTION";
        case BusinessAnalyticsSystem::KPI::Type::SUSTAINABILITY: return "SUSTAINABILITY";
        case BusinessAnalyticsSystem::KPI::Type::INNOVATION: return "INNOVATION";
        default: return "UNKNOWN";
    }
}

BusinessAnalyticsSystem::KPI::Type string_to_kpi_type(const std::string& str) {
    if (str == "EFFICIENCY") return BusinessAnalyticsSystem::KPI::Type::EFFICIENCY;
    if (str == "QUALITY") return BusinessAnalyticsSystem::KPI::Type::QUALITY;
    if (str == "COST") return BusinessAnalyticsSystem::KPI::Type::COST;
    if (str == "THROUGHPUT") return BusinessAnalyticsSystem::KPI::Type::THROUGHPUT;
    if (str == "UTILIZATION") return BusinessAnalyticsSystem::KPI::Type::UTILIZATION;
    if (str == "SATISFACTION") return BusinessAnalyticsSystem::KPI::Type::SATISFACTION;
    if (str == "SUSTAINABILITY") return BusinessAnalyticsSystem::KPI::Type::SUSTAINABILITY;
    if (str == "INNOVATION") return BusinessAnalyticsSystem::KPI::Type::INNOVATION;
    return BusinessAnalyticsSystem::KPI::Type::EFFICIENCY;
}

std::string report_type_to_string(BusinessAnalyticsSystem::AnalyticsReport::Type type) {
    switch (type) {
        case BusinessAnalyticsSystem::AnalyticsReport::Type::DAILY_SUMMARY: return "DAILY_SUMMARY";
        case BusinessAnalyticsSystem::AnalyticsReport::Type::WEEKLY_ANALYSIS: return "WEEKLY_ANALYSIS";
        case BusinessAnalyticsSystem::AnalyticsReport::Type::MONTHLY_REVIEW: return "MONTHLY_REVIEW";
        case BusinessAnalyticsSystem::AnalyticsReport::Type::QUARTERLY_BUSINESS_REVIEW: return "QUARTERLY_BUSINESS_REVIEW";
        case BusinessAnalyticsSystem::AnalyticsReport::Type::CUSTOM: return "CUSTOM";
        default: return "UNKNOWN";
    }
}

BusinessAnalyticsSystem::AnalyticsReport::Type string_to_report_type(const std::string& str) {
    if (str == "DAILY_SUMMARY") return BusinessAnalyticsSystem::AnalyticsReport::Type::DAILY_SUMMARY;
    if (str == "WEEKLY_ANALYSIS") return BusinessAnalyticsSystem::AnalyticsReport::Type::WEEKLY_ANALYSIS;
    if (str == "MONTHLY_REVIEW") return BusinessAnalyticsSystem::AnalyticsReport::Type::MONTHLY_REVIEW;
    if (str == "QUARTERLY_BUSINESS_REVIEW") return BusinessAnalyticsSystem::AnalyticsReport::Type::QUARTERLY_BUSINESS_REVIEW;
    if (str == "CUSTOM") return BusinessAnalyticsSystem::AnalyticsReport::Type::CUSTOM;
    return BusinessAnalyticsSystem::AnalyticsReport::Type::DAILY_SUMMARY;
}

std::string model_type_to_string(BusinessAnalyticsSystem::PredictionModel::Type type) {
    switch (type) {
        case BusinessAnalyticsSystem::PredictionModel::Type::LINEAR_REGRESSION: return "LINEAR_REGRESSION";
        case BusinessAnalyticsSystem::PredictionModel::Type::TIME_SERIES: return "TIME_SERIES";
        case BusinessAnalyticsSystem::PredictionModel::Type::MACHINE_LEARNING: return "MACHINE_LEARNING";
        case BusinessAnalyticsSystem::PredictionModel::Type::NEURAL_NETWORK: return "NEURAL_NETWORK";
        case BusinessAnalyticsSystem::PredictionModel::Type::ENSEMBLE: return "ENSEMBLE";
        default: return "UNKNOWN";
    }
}

BusinessAnalyticsSystem::PredictionModel::Type string_to_model_type(const std::string& str) {
    if (str == "LINEAR_REGRESSION") return BusinessAnalyticsSystem::PredictionModel::Type::LINEAR_REGRESSION;
    if (str == "TIME_SERIES") return BusinessAnalyticsSystem::PredictionModel::Type::TIME_SERIES;
    if (str == "MACHINE_LEARNING") return BusinessAnalyticsSystem::PredictionModel::Type::MACHINE_LEARNING;
    if (str == "NEURAL_NETWORK") return BusinessAnalyticsSystem::PredictionModel::Type::NEURAL_NETWORK;
    if (str == "ENSEMBLE") return BusinessAnalyticsSystem::PredictionModel::Type::ENSEMBLE;
    return BusinessAnalyticsSystem::PredictionModel::Type::LINEAR_REGRESSION;
}

std::string insight_type_to_string(BusinessAnalyticsSystem::BusinessInsight::Type type) {
    switch (type) {
        case BusinessAnalyticsSystem::BusinessInsight::Type::OPPORTUNITY: return "OPPORTUNITY";
        case BusinessAnalyticsSystem::BusinessInsight::Type::RISK: return "RISK";
        case BusinessAnalyticsSystem::BusinessInsight::Type::TREND: return "TREND";
        case BusinessAnalyticsSystem::BusinessInsight::Type::ANOMALY: return "ANOMALY";
        case BusinessAnalyticsSystem::BusinessInsight::Type::OPTIMIZATION: return "OPTIMIZATION";
        case BusinessAnalyticsSystem::BusinessInsight::Type::COMPLIANCE: return "COMPLIANCE";
        case BusinessAnalyticsSystem::BusinessInsight::Type::COST_SAVING: return "COST_SAVING";
        case BusinessAnalyticsSystem::BusinessInsight::Type::EFFICIENCY_GAIN: return "EFFICIENCY_GAIN";
        default: return "UNKNOWN";
    }
}

BusinessAnalyticsSystem::BusinessInsight::Type string_to_insight_type(const std::string& str) {
    if (str == "OPPORTUNITY") return BusinessAnalyticsSystem::BusinessInsight::Type::OPPORTUNITY;
    if (str == "RISK") return BusinessAnalyticsSystem::BusinessInsight::Type::RISK;
    if (str == "TREND") return BusinessAnalyticsSystem::BusinessInsight::Type::TREND;
    if (str == "ANOMALY") return BusinessAnalyticsSystem::BusinessInsight::Type::ANOMALY;
    if (str == "OPTIMIZATION") return BusinessAnalyticsSystem::BusinessInsight::Type::OPTIMIZATION;
    if (str == "COMPLIANCE") return BusinessAnalyticsSystem::BusinessInsight::Type::COMPLIANCE;
    if (str == "COST_SAVING") return BusinessAnalyticsSystem::BusinessInsight::Type::COST_SAVING;
    if (str == "EFFICIENCY_GAIN") return BusinessAnalyticsSystem::BusinessInsight::Type::EFFICIENCY_GAIN;
    return BusinessAnalyticsSystem::BusinessInsight::Type::OPPORTUNITY;
}

std::string insight_priority_to_string(BusinessAnalyticsSystem::BusinessInsight::Priority priority) {
    switch (priority) {
        case BusinessAnalyticsSystem::BusinessInsight::Priority::LOW: return "LOW";
        case BusinessAnalyticsSystem::BusinessInsight::Priority::MEDIUM: return "MEDIUM";
        case BusinessAnalyticsSystem::BusinessInsight::Priority::HIGH: return "HIGH";
        case BusinessAnalyticsSystem::BusinessInsight::Priority::CRITICAL: return "CRITICAL";
        default: return "MEDIUM";
    }
}

BusinessAnalyticsSystem::BusinessInsight::Priority string_to_insight_priority(const std::string& str) {
    if (str == "LOW") return BusinessAnalyticsSystem::BusinessInsight::Priority::LOW;
    if (str == "MEDIUM") return BusinessAnalyticsSystem::BusinessInsight::Priority::MEDIUM;
    if (str == "HIGH") return BusinessAnalyticsSystem::BusinessInsight::Priority::HIGH;
    if (str == "CRITICAL") return BusinessAnalyticsSystem::BusinessInsight::Priority::CRITICAL;
    return BusinessAnalyticsSystem::BusinessInsight::Priority::MEDIUM;
}

std::string kpi_status_to_string(BusinessAnalyticsSystem::KPI::Status status) {
    switch (status) {
        case BusinessAnalyticsSystem::KPI::Status::EXCELLENT: return "EXCELLENT";
        case BusinessAnalyticsSystem::KPI::Status::GOOD: return "GOOD";
        case BusinessAnalyticsSystem::KPI::Status::ACCEPTABLE: return "ACCEPTABLE";
        case BusinessAnalyticsSystem::KPI::Status::NEEDS_ATTENTION: return "NEEDS_ATTENTION";
        case BusinessAnalyticsSystem::KPI::Status::CRITICAL: return "CRITICAL";
        default: return "ACCEPTABLE";
    }
}

BusinessAnalyticsSystem::KPI::Status string_to_kpi_status(const std::string& str) {
    if (str == "EXCELLENT") return BusinessAnalyticsSystem::KPI::Status::EXCELLENT;
    if (str == "GOOD") return BusinessAnalyticsSystem::KPI::Status::GOOD;
    if (str == "ACCEPTABLE") return BusinessAnalyticsSystem::KPI::Status::ACCEPTABLE;
    if (str == "NEEDS_ATTENTION") return BusinessAnalyticsSystem::KPI::Status::NEEDS_ATTENTION;
    if (str == "CRITICAL") return BusinessAnalyticsSystem::KPI::Status::CRITICAL;
    return BusinessAnalyticsSystem::KPI::Status::ACCEPTABLE;
}

// Additional helper implementations
BusinessAnalyticsSystem::PredictionModel BusinessAnalyticsSystem::get_model(const std::string& model_id) const {
    std::lock_guard<std::mutex> lock(pimpl_->models_mutex);

    auto it = pimpl_->models.find(model_id);
    if (it != pimpl_->models.end()) {
        return it->second;
    }
    return {};
}

BusinessAnalyticsSystem::AnalyticsReport BusinessAnalyticsSystem::get_report(const std::string& report_id) const {
    std::lock_guard<std::mutex> lock(pimpl_->reports_mutex);

    auto it = pimpl_->reports.find(report_id);
    if (it != pimpl_->reports.end()) {
        return it->second;
    }
    return {};
}

std::vector<BusinessAnalyticsSystem::KPI> BusinessAnalyticsSystem::get_kpi_by_type(KPI::Type type) const {
    std::lock_guard<std::mutex> lock(pimpl_->kpis_mutex);

    std::vector<KPI> result;
    for (const auto& [kpi_id, kpi] : pimpl_->kpis) {
        if (kpi.type == type) {
            result.push_back(kpi);
        }
    }

    return result;
}

double BusinessAnalyticsSystem::extrapolate_trend(const std::vector<MetricData>& data,
                                                   std::chrono::system_clock::time_point target_time) const {
    if (data.size() < 2) return data.empty() ? 0.0 : data.back().value;

    // Calculate simple trend
    double first_value = data.front().value;
    double last_value = data.back().value;
    double trend_per_point = (last_value - first_value) / (data.size() - 1);

    // Extrapolate to target
    size_t points_ahead = 10; // Assume 10 time points ahead
    return last_value + (trend_per_point * points_ahead);
}

// Report generation helpers
void BusinessAnalyticsSystem::generate_daily_summary_report(AnalyticsReport& report,
                                                         std::chrono::system_clock::time_point start,
                                                         std::chrono::system_clock::time_point end,
                                                         const std::string& tenant_id) {
    auto kpis = get_kpis_by_tenant(tenant_id);
    for (const auto& kpi : kpis) {
        report.metrics["kpi_" + kpi.kpi_id] = kpi.current_value;
        report.kpis[kpi.kpi_id] = kpi;
    }

    auto cost_analysis = get_cost_analysis(start, end);
    report.metrics.insert(cost_analysis.begin(), cost_analysis.end());

    auto efficiency_analysis = get_efficiency_analysis(start, end);
    report.metrics.insert(efficiency_analysis.begin(), efficiency_analysis.end());

    report.sections.push_back("Executive Summary");
    report.sections.push_back("KPI Performance");
    report.sections.push_back("Cost Analysis");
    report.sections.push_back("Efficiency Metrics");
}

void BusinessAnalyticsSystem::generate_weekly_analysis_report(AnalyticsReport& report,
                                                           std::chrono::system_clock::time_point start,
                                                           std::chrono::system_clock::time_point end,
                                                           const std::string& tenant_id) {
    auto insights = get_insights_by_tenant(""); // All insights
    for (const auto& insight : insights) {
        if (insight.priority == BusinessAnalyticsSystem::BusinessInsight::Priority::HIGH ||
            insight.priority == BusinessAnalyticsSystem::BusinessInsight::Priority::CRITICAL) {
            report.insights.push_back(insight.title);
        }
    }

    auto utilization_analysis = get_utilization_analysis(start, end);
    report.metrics.insert(utilization_analysis.begin(), utilization_analysis.end());

    report.sections.push_back("Weekly Performance Review");
    report.sections.push_back("Critical Insights");
    report.sections.push_back("Utilization Analysis");
    report.sections.push_back("Trend Analysis");
}

void BusinessAnalyticsSystem::generate_monthly_review_report(AnalyticsReport& report,
                                                            std::chrono::system_clock::time_point start,
                                                            std::chrono::system_clock::time_point end,
                                                            const std::string& tenant_id) {
    auto comparison = compare_with_benchmarks(tenant_id);
    report.metrics.insert(comparison.begin(), comparison.end());

    auto quality_analysis = get_quality_analysis(start, end);
    report.metrics.insert(quality_analysis.begin(), quality_analysis.end());

    report.sections.push_back("Monthly Business Review");
    report.sections.push_back("Benchmark Comparison");
    report.sections.push_back("Quality Analysis");
    report.sections.push_back("Strategic Recommendations");
}

void BusinessAnalyticsSystem::generate_custom_report(AnalyticsReport& report,
                                                   std::chrono::system_clock::time_point start,
                                                   std::chrono::system_clock::time_point end,
                                                   const std::string& tenant_id) {
    // Custom report generation based on tenant-specific requirements
    auto real_time_metrics = get_real_time_metrics();
    report.metrics.insert(real_time_metrics.begin(), real_time_metrics.end());

    report.sections.push_back("Custom Analytics Report");
    report.sections.push_back("Real-time Metrics");
    report.sections.push_back("Tenant-specific Analysis");
}

std::vector<BusinessAnalyticsSystem::BusinessInsight> BusinessAnalyticsSystem::get_insights_by_tenant(const std::string& tenant_id) const {
    std::lock_guard<std::mutex> lock(pimpl_->insights_mutex);

    std::vector<BusinessInsight> result;
    for (const auto& [insight_id, insight] : pimpl_->insights) {
        if (tenant_id.empty() || insight.assigned_to == tenant_id) {
            result.push_back(insight);
        }
    }

    return result;
}

} // namespace enterprise
} // namespace turbo_snail