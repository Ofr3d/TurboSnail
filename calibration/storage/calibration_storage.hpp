#pragma once

#include "../calibration_system.hpp"
#include <string>
#include <vector>
#include <map>
#include <memory>
#include <fstream>
#include <chrono>
#include <filesystem>

#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace turbo_snail::calibration {

// File-based calibration storage implementation
class FileCalibrationStorage : public ICalibrationStorage {
public:
    FileCalibrationStorage(const std::string& base_directory = "calibration_data");
    virtual ~FileCalibrationStorage() = default;

    // ICalibrationStorage interface implementation
    bool save_result(const CalibrationResult& result) override;
    bool load_result(const std::string& calibration_id, CalibrationResult& result) const override;
    bool delete_result(const std::string& calibration_id) override;

    std::vector<CalibrationResult> get_results_by_type(CalibrationType type) const override;
    std::vector<CalibrationResult> get_results_by_printer(const std::string& printer_id) const override;
    std::vector<CalibrationResult> get_recent_results(int count) const override;
    std::vector<CalibrationResult> get_results_by_quality(CalibrationQuality min_quality) const override;

    int get_total_calibration_count() const override;
    std::map<CalibrationType, int> get_calibration_type_distribution() const override;
    double get_average_quality_score() const override;
    std::map<std::string, double> get_printer_performance_metrics() const override;

    bool export_results(const std::string& filepath, const std::vector<std::string>& calibration_ids) const override;
    bool import_results(const std::string& filepath) override;
    bool export_summary_report(const std::string& filepath) const override;

    // Additional storage management methods
    bool set_base_directory(const std::string& directory);
    std::string get_base_directory() const;
    bool create_directory_structure();
    bool cleanup_old_results(int days_to_keep = 365);
    bool backup_storage(const std::string& backup_path) const;
    bool restore_storage(const std::string& backup_path);

    // Index management
    bool rebuild_index();
    bool is_index_valid() const;
    std::vector<std::string> get_all_calibration_ids() const;

    // Data integrity
    bool validate_storage_integrity() const;
    bool repair_storage_issues();
    std::map<std::string, std::string> get_storage_statistics() const;

private:
    std::string base_directory_;
    std::string index_file_path_;
    mutable std::mutex storage_mutex_;

    // Directory structure
    std::string get_type_directory(CalibrationType type) const;
    std::string get_printer_directory(const std::string& printer_id) const;
    std::string get_result_file_path(const std::string& calibration_id) const;

    // File operations
    bool write_result_file(const std::string& filepath, const CalibrationResult& result) const;
    bool read_result_file(const std::string& filepath, CalibrationResult& result) const;
    bool file_exists(const std::string& filepath) const;
    bool delete_file(const std::string& filepath) const;

    // JSON serialization
    json result_to_json(const CalibrationResult& result) const;
    CalibrationResult json_to_result(const json& j) const;
    std::string quality_to_string(CalibrationQuality quality) const;
    CalibrationQuality string_to_quality(const std::string& str) const;

    // Index management
    struct IndexEntry {
        std::string calibration_id;
        CalibrationType type;
        std::string printer_id;
        CalibrationQuality quality;
        std::chrono::system_clock::time_point timestamp;
        std::string filepath;
    };

    std::vector<IndexEntry> index_;
    bool load_index();
    bool save_index() const;
    void add_to_index(const CalibrationResult& result, const std::string& filepath);
    bool remove_from_index(const std::string& calibration_id);

    // Query helpers
    std::vector<IndexEntry> query_index(const std::function<bool(const IndexEntry&)>& filter) const;
    std::vector<CalibrationResult> load_results_from_entries(const std::vector<IndexEntry>& entries) const;

    // Statistics calculation
    std::map<std::string, double> calculate_printer_performance_metrics() const;
    double calculate_average_quality_score() const;
    std::map<CalibrationType, int> calculate_type_distribution() const;

    // Path helpers
    std::string ensure_directory_exists(const std::string& path) const;
    std::string sanitize_filename(const std::string& filename) const;
    std::string generate_filename(const std::string& calibration_id) const;
};

// In-memory calibration storage (for testing)
class MemoryCalibrationStorage : public ICalibrationStorage {
public:
    MemoryCalibrationStorage() = default;
    virtual ~MemoryCalibrationStorage() = default;

    // ICalibrationStorage interface implementation
    bool save_result(const CalibrationResult& result) override;
    bool load_result(const std::string& calibration_id, CalibrationResult& result) const override;
    bool delete_result(const std::string& calibration_id) override;

    std::vector<CalibrationResult> get_results_by_type(CalibrationType type) const override;
    std::vector<CalibrationResult> get_results_by_printer(const std::string& printer_id) const override;
    std::vector<CalibrationResult> get_recent_results(int count) const override;
    std::vector<CalibrationResult> get_results_by_quality(CalibrationQuality min_quality) const override;

    int get_total_calibration_count() const override;
    std::map<CalibrationType, int> get_calibration_type_distribution() const override;
    double get_average_quality_score() const override;
    std::map<std::string, double> get_printer_performance_metrics() const override;

    bool export_results(const std::string& filepath, const std::vector<std::string>& calibration_ids) const override;
    bool import_results(const std::string& filepath) override;
    bool export_summary_report(const std::string& filepath) const override;

    // Memory-specific methods
    void clear_all_results();
    size_t get_memory_usage() const;
    std::vector<std::string> get_all_calibration_ids() const;

private:
    mutable std::mutex storage_mutex_;
    std::map<std::string, CalibrationResult> results_;

    std::vector<CalibrationResult> filter_results(const std::function<bool(const CalibrationResult&)>& filter) const;
};

// Cloud-based calibration storage (interface for future implementation)
class CloudCalibrationStorage : public ICalibrationStorage {
public:
    CloudCalibrationStorage(const std::string& api_endpoint, const std::string& api_key);
    virtual ~CloudCalibrationStorage() = default;

    // ICalibrationStorage interface implementation
    bool save_result(const CalibrationResult& result) override;
    bool load_result(const std::string& calibration_id, CalibrationResult& result) const override;
    bool delete_result(const std::string& calibration_id) override;

    std::vector<CalibrationResult> get_results_by_type(CalibrationType type) const override;
    std::vector<CalibrationResult> get_results_by_printer(const std::string& printer_id) const override;
    std::vector<CalibrationResult> get_recent_results(int count) const override;
    std::vector<CalibrationResult> get_results_by_quality(CalibrationQuality min_quality) const override;

    int get_total_calibration_count() const override;
    std::map<CalibrationType, int> get_calibration_type_distribution() const override;
    double get_average_quality_score() const override;
    std::map<std::string, double> get_printer_performance_metrics() const override;

    bool export_results(const std::string& filepath, const std::vector<std::string>& calibration_ids) const override;
    bool import_results(const std::string& filepath) override;
    bool export_summary_report(const std::string& filepath) const override;

    // Cloud-specific methods
    bool sync_with_cloud();
    bool set_offline_mode(bool offline);
    bool is_connected() const;
    std::string get_last_sync_time() const;

private:
    std::string api_endpoint_;
    std::string api_key_;
    bool offline_mode_ = false;
    std::chrono::system_clock::time_point last_sync_;

    // HTTP client methods (simplified interface)
    bool send_request(const std::string& endpoint, const std::string& method,
                     const std::string& data, std::string& response) const;
    bool handle_api_error(int status_code, const std::string& response) const;

    // Serialization helpers
    std::string serialize_request(const std::string& operation, const json& data) const;
    bool deserialize_response(const std::string& response, json& result) const;
};

// Storage factory
class CalibrationStorageFactory {
public:
    static std::unique_ptr<ICalibrationStorage> create_storage(
        const std::string& storage_type,
        const std::map<std::string, std::string>& config = {});

    static std::vector<std::string> get_available_storage_types();
    static std::map<std::string, std::string> get_default_config(const std::string& storage_type);
};

} // namespace turbo_snail::calibration