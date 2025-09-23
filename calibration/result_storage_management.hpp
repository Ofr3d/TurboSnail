#pragma once

#include "../config/calibration/calibration_types.hpp"
#include "../config/printers/printer_profile.hpp"
#include "../config/materials/material_profile.hpp"

#include <string>
#include <vector>
#include <map>
#include <memory>
#include <chrono>
#include <functional>

namespace turbo_snail {
namespace calibration {

/**
 * @brief Calibration result storage and management system
 *
 * This class provides comprehensive storage, retrieval, and management
 * of calibration results with professional-grade data integrity.
 */
class ResultStorageManagement {
public:
    ResultStorageManagement();
    ~ResultStorageManagement() = default;

    // Storage initialization
    bool initialize(const std::string& storage_path);
    bool shutdown();
    bool is_initialized() const;

    // Result storage operations
    bool store_calibration_result(const CalibrationResult& result);
    bool store_calibration_results(const std::vector<CalibrationResult>& results);
    bool retrieve_calibration_results(const std::string& calibration_type, std::vector<CalibrationResult>& results) const;
    bool retrieve_all_calibration_results(std::vector<CalibrationResult>& results) const;

    // Result queries
    CalibrationResult get_latest_result(const std::string& calibration_type) const;
    CalibrationResult get_best_result(const std::string& calibration_type) const;
    std::vector<CalibrationResult> get_results_by_printer(const std::string& printer_id) const;
    std::vector<CalibrationResult> get_results_by_material(const std::string& material_type) const;
    std::vector<CalibrationResult> get_results_by_time_range(
        const std::chrono::system_clock::time_point& start,
        const std::chrono::system_clock::time_point& end
    ) const;

    // Result management
    bool delete_result(const std::string& result_id);
    bool delete_results_by_type(const std::string& calibration_type);
    bool delete_old_results(int days_to_keep = 30);
    bool delete_all_results();

    // Result validation
    bool validate_result(const CalibrationResult& result) const;
    std::vector<std::string> get_result_validation_errors(const CalibrationResult& result) const;
    bool verify_data_integrity() const;
    bool repair_corrupted_data();

    // Export/Import operations
    bool export_results_to_json(const std::string& filepath) const;
    bool export_results_to_csv(const std::string& filepath) const;
    bool import_results_from_json(const std::string& filepath);
    bool export_results_report(const std::string& filepath, const std::string& format = "html") const;

    // Backup and recovery
    bool create_backup(const std::string& backup_path) const;
    bool restore_from_backup(const std::string& backup_path);
    std::vector<std::string> get_available_backups() const;
    bool schedule_automatic_backup(int interval_days = 7);

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

/**
 * @brief Calibration result analysis and insights
 */
class ResultAnalysisEngine {
public:
    ResultAnalysisEngine();
    ~ResultAnalysisEngine() = default;

    // Trend analysis
    struct TrendAnalysis {
        std::string parameter_name;
        double trend_slope;
        double trend_confidence;
        std::string trend_direction; // "increasing", "decreasing", "stable"
        std::chrono::system_clock::time_point analysis_time;
        std::vector<double> trend_data;
        std::vector<std::string> insights;
    };

    TrendAnalysis analyze_parameter_trend(
        const std::string& parameter_name,
        const std::vector<CalibrationResult>& results
    ) const;

    std::map<std::string, TrendAnalysis> analyze_all_parameter_trends(
        const std::vector<CalibrationResult>& results
    ) const;

    // Performance analysis
    struct PerformanceAnalysis {
        double average_accuracy_score;
        double average_repeatability_score;
        double average_stability_score;
        double overall_performance_score;
        std::map<std::string, double> parameter_performance;
        std::vector<std::string> performance_insights;
        std::vector<std::string> improvement_areas;
    };

    PerformanceAnalysis analyze_calibration_performance(
        const std::vector<CalibrationResult>& results
    ) const;

    // Comparative analysis
    struct ComparativeAnalysis {
        std::vector<std::string> compared_results;
        std::map<std::string, double> parameter_differences;
        std::map<std::string, double> performance_differences;
        std::string best_result_id;
        std::vector<std::string> comparison_insights;
        double similarity_score;
    };

    ComparativeAnalysis compare_calibration_results(
        const std::vector<CalibrationResult>& results,
        const std::vector<std::string>& comparison_criteria
    ) const;

    // Predictive analysis
    struct PredictiveAnalysis {
        std::string parameter_name;
        double predicted_value;
        double prediction_confidence;
        std::chrono::system_clock::time_point prediction_time;
        std::vector<std::string> prediction_factors;
        std::string recommendation;
    };

    PredictiveAnalysis predict_next_calibration_value(
        const std::string& parameter_name,
        const std::vector<CalibrationResult>& historical_results
    ) const;

    // Quality degradation detection
    struct QualityAssessment {
        bool is_degradation_detected;
        double degradation_severity;
        std::vector<std::string> affected_parameters;
        std::chrono::system_clock::time_point estimated_calibration_due;
        std::vector<std::string> recommendations;
    };

    QualityAssessment assess_quality_degradation(
        const std::vector<CalibrationResult>& recent_results
    ) const;

    // Calibration optimization recommendations
    struct OptimizationRecommendation {
        std::string parameter_name;
        double recommended_value;
        double expected_improvement;
        std::string recommendation_reason;
        double confidence_level;
        std::vector<std::string> supporting_evidence;
    };

    std::vector<OptimizationRecommendation> generate_optimization_recommendations(
        const std::vector<CalibrationResult>& results
    ) const;

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

/**
 * @brief Calibration result visualization and reporting
 */
class ResultVisualization {
public:
    ResultVisualization();
    ~ResultVisualization() = default;

    // Chart generation
    std::string generate_parameter_trend_chart(
        const std::string& parameter_name,
        const std::vector<CalibrationResult>& results,
        const std::string& format = "svg"
    ) const;

    std::string generate_performance_comparison_chart(
        const std::vector<CalibrationResult>& results,
        const std::string& format = "svg"
    ) const;

    std::string generate_accuracy_distribution_chart(
        const std::vector<CalibrationResult>& results,
        const std::string& format = "svg"
    ) const;

    // Report generation
    std::string generate_calibration_summary_report(
        const std::vector<CalibrationResult>& results,
        const std::string& format = "html"
    ) const;

    std::string generate_detailed_result_report(
        const CalibrationResult& result,
        const std::string& format = "html"
    ) const;

    std::string generate_comparative_analysis_report(
        const std::vector<CalibrationResult>& results,
        const std::string& format = "html"
    ) const;

    // Dashboard generation
    std::string generate_calibration_dashboard(
        const std::vector<CalibrationResult>& results,
        const std::string& format = "html"
    ) const;

    // Data export for external tools
    bool export_data_for_analysis(
        const std::vector<CalibrationResult>& results,
        const std::string& filepath,
        const std::string& format = "json"
    ) const;

    // Interactive visualizations
    std::string generate_interactive_parameter_explorer(
        const std::vector<CalibrationResult>& results
    ) const;

    std::string generate_calibration_timeline(
        const std::vector<CalibrationResult>& results
    ) const;

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

/**
 * @brief Calibration result indexing and search
 */
class ResultIndexing {
public:
    ResultIndexing();
    ~ResultIndexing() = default;

    // Indexing operations
    bool build_index(const std::vector<CalibrationResult>& results);
    bool update_index(const CalibrationResult& new_result);
    bool rebuild_index();
    bool is_index_valid() const;

    // Search operations
    std::vector<CalibrationResult> search_by_parameter(
        const std::string& parameter_name,
        double min_value,
        double max_value
    ) const;

    std::vector<CalibrationResult> search_by_quality(
        double min_accuracy_score,
        double min_repeatability_score
    ) const;

    std::vector<CalibrationResult> search_by_date_range(
        const std::chrono::system_clock::time_point& start,
        const std::chrono::system_clock::time_point& end
    ) const;

    std::vector<CalibrationResult> search_by_printer_and_material(
        const std::string& printer_id,
        const std::string& material_type
    ) const;

    std::vector<CalibrationResult> full_text_search(
        const std::string& query
    ) const;

    // Advanced search
    struct SearchQuery {
        std::map<std::string, std::pair<double, double>> parameter_ranges;
        std::vector<std::string> calibration_types;
        std::vector<std::string> printer_ids;
        std::vector<std::string> material_types;
        std::pair<std::chrono::system_clock::time_point, std::chrono::system_clock::time_point> time_range;
        std::pair<double, double> accuracy_range;
        std::pair<double, double> repeatability_range;
        std::string text_query;
        int max_results = 100;
        std::string sort_by = "timestamp";
        bool sort_ascending = false;
    };

    std::vector<CalibrationResult> advanced_search(const SearchQuery& query) const;

    // Index statistics
    struct IndexStatistics {
        size_t total_results;
        size_t indexed_parameters;
        std::map<std::string, size_t> calibration_type_counts;
        std::map<std::string, size_t> printer_counts;
        std::map<std::string, size_t> material_counts;
        std::chrono::system_clock::time_point last_update;
        double index_size_mb;
    };

    IndexStatistics get_index_statistics() const;

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

/**
 * @brief Calibration result backup and synchronization
 */
class ResultBackup {
public:
    ResultBackup();
    ~ResultBackup() = default;

    // Backup operations
    bool create_full_backup(const std::string& backup_path);
    bool create_incremental_backup(const std::string& backup_path);
    bool restore_from_backup(const std::string& backup_path);
    bool verify_backup_integrity(const std::string& backup_path) const;

    // Automated backup scheduling
    bool schedule_automatic_backup(
        const std::string& backup_path,
        int interval_days,
        int max_backups = 10
    );

    bool enable_automatic_backup(bool enable);
    bool is_automatic_backup_enabled() const;

    // Cloud backup (optional)
    bool configure_cloud_backup(
        const std::string& service_provider,
        const std::string& api_key,
        const std::string& backup_location
    );

    bool sync_to_cloud();
    bool sync_from_cloud();
    bool is_cloud_sync_available() const;

    // Backup management
    std::vector<std::string> get_available_backups() const;
    bool delete_backup(const std::string& backup_path);
    bool compress_backup(const std::string& backup_path);
    bool decompress_backup(const std::string& backup_path);

    // Backup verification
    struct BackupVerification {
        bool is_valid;
        std::vector<std::string> issues;
        std::chrono::system_clock::time_point verification_time;
        double backup_size_mb;
        size_t result_count;
    };

    BackupVerification verify_backup(const std::string& backup_path) const;

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

/**
 * @brief Calibration result security and access control
 */
class ResultSecurity {
public:
    ResultSecurity();
    ~ResultSecurity() = default();

    // Access control
    bool set_access_permissions(const std::string& user_id, const std::map<std::string, bool>& permissions);
    bool check_access_permission(const std::string& user_id, const std::string& permission) const;
    std::map<std::string, bool> get_user_permissions(const std::string& user_id) const;

    // Data encryption
    bool enable_encryption(const std::string& encryption_key);
    bool disable_encryption();
    bool is_encryption_enabled() const;
    bool encrypt_sensitive_data(CalibrationResult& result) const;
    bool decrypt_sensitive_data(CalibrationResult& result) const;

    // Audit logging
    bool enable_audit_logging(bool enable);
    bool is_audit_logging_enabled() const;
    bool log_access_attempt(const std::string& user_id, const std::string& action, bool success);
    std::vector<std::map<std::string, std::string>> get_audit_log(
        const std::chrono::system_clock::time_point& start,
        const std::chrono::system_clock::time_point& end
    ) const;

    // Data integrity
    bool calculate_checksum(const CalibrationResult& result, std::string& checksum) const;
    bool verify_checksum(const CalibrationResult& result, const std::string& checksum) const;
    bool detect_tampering(const CalibrationResult& result) const;

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

} // namespace calibration
} // namespace turbo_snail