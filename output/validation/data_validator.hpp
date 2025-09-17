#pragma once

#include <string>
#include <vector>
#include <map>
#include <set>
#include <memory>
#include <chrono>
#include <mutex>
#include <atomic>
#include <functional>
#include <regex>
#include <algorithm>

#include <nlohmann/json.hpp>

namespace turbo_snail::validation {

// Validation result
struct ValidationResult {
    bool is_valid = false;
    std::vector<std::string> errors;
    std::vector<std::string> warnings;
    std::map<std::string, std::string> field_errors;
    double confidence_score = 0.0;
    std::chrono::system_clock::time_point validated_at;
};

// Validation severity levels
enum class ValidationSeverity {
    ERROR,      // Critical validation failure
    WARNING,    // Non-critical issue
    INFO,       // Informational message
    DEBUG       // Debug information
};

// Validation context
struct ValidationContext {
    std::string source;                // Source of the data (e.g., "user_input", "api_request")
    std::string user_id;               // User ID for audit trail
    std::string session_id;            // Session ID
    std::string ip_address;            // Client IP address
    std::map<std::string, std::string> metadata;
    std::chrono::system_clock::time_point timestamp;
    bool strict_mode = false;          // Fail fast on first error
    bool enable_suggestions = true;    // Provide improvement suggestions
};

// Input sanitization result
struct SanitizationResult {
    std::string sanitized_value;
    bool was_modified = false;
    std::vector<std::string> modifications;
    ValidationResult validation_result;
};

// Security threat detection
struct SecurityThreat {
    enum class Type {
        SQL_INJECTION,
        XSS_ATTACK,
        COMMAND_INJECTION,
        PATH_TRAVERSAL,
        CSRF_ATTACK,
        BUFFER_OVERFLOW,
        INTEGER_OVERFLOW,
        FORMAT_STRING,
        LDAP_INJECTION,
        XML_INJECTION,
        NO_SQL_INJECTION,
        XXE_ATTACK,
        SSRF_ATTACK,
        UNKNOWN_THREAT
    };

    Type threat_type;
    double severity_score = 0.0;      // 0.0 to 1.0
    std::string description;
    std::string pattern_found;
    std::string location;
    std::vector<std::string> remediation_steps;
    bool is_critical = false;
};

// Data validation rules
class ValidationRules {
public:
    // String validation rules
    struct StringRule {
        std::string name;
        size_t min_length = 0;
        size_t max_length = UINT64_MAX;
        std::string pattern;           // Regex pattern
        std::vector<std::string> allowed_values;
        std::vector<std::string> forbidden_values;
        bool allow_empty = false;
        bool trim_whitespace = true;
        bool case_sensitive = true;
        std::string custom_validator;
    };

    // Numeric validation rules
    struct NumericRule {
        std::string name;
        double min_value = -DBL_MAX;
        double max_value = DBL_MAX;
        bool allow_decimal = true;
        bool allow_negative = true;
        bool allow_zero = true;
        std::vector<double> allowed_values;
        std::vector<double> forbidden_values;
    };

    // File validation rules
    struct FileRule {
        std::string name;
        std::vector<std::string> allowed_extensions;
        std::vector<std::string> forbidden_extensions;
        uint64_t max_file_size = UINT64_MAX;
        uint64_t min_file_size = 0;
        std::vector<std::string> allowed_mime_types;
        std::vector<std::string> forbidden_mime_types;
        bool allow_executable = false;
        bool allow_scripts = false;
    };

    // Network validation rules
    struct NetworkRule {
        std::string name;
        std::vector<std::string> allowed_protocols = {"http", "https"};
        std::vector<std::string> forbidden_protocols = {"file", "javascript", "data"};
        std::vector<std::string> allowed_hosts;
        std::vector<std::string> forbidden_hosts;
        std::vector<std::string> allowed_ports;
        bool allow_localhost = false;
        bool allow_private_ips = false;
    };

    static ValidationRules& instance();

    // Rule management
    void add_string_rule(const StringRule& rule);
    void add_numeric_rule(const NumericRule& rule);
    void add_file_rule(const FileRule& rule);
    void add_network_rule(const NetworkRule& rule);

    // Rule retrieval
    const StringRule* get_string_rule(const std::string& name) const;
    const NumericRule* get_numeric_rule(const std::string& name) const;
    const FileRule* get_file_rule(const std::string& name) const;
    const NetworkRule* get_network_rule(const std::string& name) const;

    // Predefined rules
    void load_predefined_rules();
    void load_security_rules();

private:
    ValidationRules() = default;

    std::map<std::string, StringRule> string_rules_;
    std::map<std::string, NumericRule> numeric_rules_;
    std::map<std::string, FileRule> file_rules_;
    std::map<std::string, NetworkRule> network_rules_;
    mutable std::mutex rules_mutex_;
};

// Input sanitization engine
class InputSanitizer {
public:
    static InputSanitizer& instance();

    // String sanitization
    SanitizationResult sanitize_string(const std::string& input, const std::string& rule_name = "default");
    std::string sanitize_html(const std::string& input);
    std::string sanitize_sql(const std::string& input);
    std::string sanitize_filename(const std::string& filename);
    std::string sanitize_path(const std::string& path);
    std::string sanitize_url(const std::string& url);
    std::string sanitize_email(const std::string& email);

    // Advanced sanitization
    std::string remove_control_characters(const std::string& input);
    std::string normalize_unicode(const std::string& input);
    std::string remove_zero_width_chars(const std::string& input);
    std::string escape_html_entities(const std::string& input);
    std::string encode_base64(const std::string& input);
    std::string decode_base64(const std::string& input);

    // Configuration
    void set_sanitization_level(int level);  // 0-5, where 5 is most restrictive
    void enable_auto_encoding(bool enable);

private:
    InputSanitizer() = default;

    int sanitization_level_ = 3;
    bool auto_encoding_enabled_ = true;

    // Sanitization helpers
    std::string apply_html_sanitization(const std::string& input);
    std::string apply_sql_sanitization(const std::string& input);
    std::string apply_xss_sanitization(const std::string& input);
    std::string apply_path_sanitization(const std::string& input);
};

// Security threat detector
class ThreatDetector {
public:
    static ThreatDetector& instance();

    // Threat detection
    std::vector<SecurityThreat> detect_threats(const std::string& input, const std::string& context = "general");
    bool is_malicious(const std::string& input, const std::string& context = "general");
    SecurityThreat detect_sql_injection(const std::string& input);
    SecurityThreat detect_xss(const std::string& input);
    SecurityThreat detect_command_injection(const std::string& input);
    SecurityThreat detect_path_traversal(const std::string& input);
    SecurityThreat detect_csrf(const std::string& input, const std::string& token);
    SecurityThreat detect_ssrf(const std::string& url);

    // Pattern management
    void add_threat_pattern(const std::string& pattern, SecurityThreat::Type type, double severity);
    void remove_threat_pattern(const std::string& pattern);
    void load_default_patterns();

    // Configuration
    void set_sensitivity(double sensitivity);  // 0.0 to 1.0
    void enable_advanced_detection(bool enable);
    void enable_context_aware_detection(bool enable);

    // Statistics
    std::map<SecurityThreat::Type, int> get_threat_statistics() const;
    std::vector<std::string> get_blocked_ips() const;
    void add_to_blocklist(const std::string& ip_address);

private:
    ThreatDetector() = default;

    struct ThreatPattern {
        std::regex pattern;
        SecurityThreat::Type type;
        double severity;
        std::string description;
        std::vector<std::string> remediation_steps;
    };

    std::vector<ThreatPattern> threat_patterns_;
    std::set<std::string> blocked_ips_;
    std::map<SecurityThreat::Type, int> threat_stats_;
    double sensitivity_ = 0.7;
    bool advanced_detection_enabled_ = true;
    bool context_aware_enabled_ = true;
    mutable std::mutex stats_mutex_;

    // Detection methods
    std::vector<SecurityThreat> analyze_with_patterns(const std::string& input);
    SecurityThreat analyze_contextual(const std::string& input, const std::string& context);
    bool is_blocked_ip(const std::string& ip_address);
};

// JSON schema validator
class JsonSchemaValidator {
public:
    static JsonSchemaValidator& instance();

    // Schema validation
    ValidationResult validate_json(const nlohmann::json& data, const nlohmann::json& schema);
    ValidationResult validate_json_string(const std::string& json_str, const nlohmann::json& schema);
    bool is_valid_json(const std::string& json_str);

    // Schema management
    void add_schema(const std::string& name, const nlohmann::json& schema);
    void remove_schema(const std::string& name);
    const nlohmann::json* get_schema(const std::string& name) const;

    // Predefined schemas
    void load_predefined_schemas();
    void load_printer_schemas();
    void load_api_schemas();

    // Schema generation
    nlohmann::json generate_schema_from_sample(const nlohmann::json& sample);
    nlohmann::json merge_schemas(const nlohmann::json& schema1, const nlohmann::json& schema2);

private:
    JsonSchemaValidator() = default;

    std::map<std::string, nlohmann::json> schemas_;
    mutable std::mutex schemas_mutex_;

    // Validation helpers
    bool validate_type(const nlohmann::json& value, const nlohmann::json& schema_type);
    bool validate_string(const nlohmann::json& value, const nlohmann::json& schema);
    bool validate_number(const nlohmann::json& value, const nlohmann::json& schema);
    bool validate_array(const nlohmann::json& value, const nlohmann::json& schema);
    bool validate_object(const nlohmann::json& value, const nlohmann::json& schema);
    bool validate_enum(const nlohmann::json& value, const nlohmann::json& schema);
    bool validate_required(const nlohmann::json& value, const nlohmann::json& schema);
};

// Data type validator
class DataTypeValidator {
public:
    static DataTypeValidator& instance();

    // Type validation
    ValidationResult validate_email(const std::string& email);
    ValidationResult validate_url(const std::string& url);
    ValidationResult validate_ip_address(const std::string& ip, bool ipv6_allowed = true);
    ValidationResult validate_port(int port);
    ValidationResult validate_mac_address(const std::string& mac);
    ValidationResult validate_uuid(const std::string& uuid);
    ValidationResult validate_date(const std::string& date, const std::string& format = "%Y-%m-%d");
    ValidationResult validate_time(const std::string& time, const std::string& format = "%H:%M:%S");
    ValidationResult validate_datetime(const std::string& datetime, const std::string& format = "%Y-%m-%d %H:%M:%S");

    // Numeric validation
    ValidationResult validate_percentage(double value);
    ValidationResult validate_temperature(double temp, double min = -273.15, double max = 1000.0);
    ValidationResult validate_pressure(double pressure, double min = 0.0, double max = 1000.0);
    ValidationResult validate_coordinate(double coord, double min = -180.0, double max = 180.0);

    // File validation
    ValidationResult validate_filename(const std::string& filename);
    ValidationResult validate_file_extension(const std::string& filename, const std::vector<std::string>& allowed_extensions);
    ValidationResult validate_file_size(uint64_t size, uint64_t max_size);
    ValidationResult validate_mime_type(const std::string& mime_type, const std::vector<std::string>& allowed_types);

    // Printer-specific validation
    ValidationResult validate_printer_model(const std::string& model);
    ValidationResult validate_firmware_version(const std::string& version);
    ValidationResult validate_material_type(const std::string& material);
    ValidationResult validate_gcode_command(const std::string& command);

private:
    DataTypeValidator() = default;

    // Validation helpers
    bool matches_pattern(const std::string& input, const std::string& pattern);
    bool is_within_range(double value, double min, double max);
    std::vector<std::string> split_string(const std::string& input, char delimiter);
};

// Validation pipeline for complex validation scenarios
class ValidationPipeline {
public:
    struct PipelineStep {
        std::string name;
        std::function<ValidationResult(const std::string&, const ValidationContext&)> validator;
        bool continue_on_failure = false;
        bool is_required = true;
    };

    struct PipelineConfig {
        std::string name;
        std::vector<PipelineStep> steps;
        bool stop_on_first_error = true;
        bool collect_all_errors = false;
        bool enable_parallel_execution = false;
    };

    static ValidationPipeline& instance();

    // Pipeline management
    void add_pipeline(const PipelineConfig& config);
    void remove_pipeline(const std::string& name);
    const PipelineConfig* get_pipeline(const std::string& name) const;

    // Pipeline execution
    ValidationResult execute_pipeline(const std::string& name, const std::string& input, const ValidationContext& context);
    std::vector<ValidationResult> execute_pipeline_with_details(const std::string& name, const std::string& input, const ValidationContext& context);

    // Predefined pipelines
    void load_predefined_pipelines();
    void load_security_pipelines();
    void load_api_validation_pipelines();

private:
    ValidationPipeline() = default;

    std::map<std::string, PipelineConfig> pipelines_;
    mutable std::mutex pipelines_mutex_;

    // Execution helpers
    ValidationResult execute_steps_sequential(const std::vector<PipelineStep>& steps, const std::string& input, const ValidationContext& context);
    ValidationResult execute_steps_parallel(const std::vector<PipelineStep>& steps, const std::string& input, const ValidationContext& context);
};

// Validation metrics and monitoring
class ValidationMetrics {
public:
    struct Metrics {
        std::atomic<uint64_t> total_validations{0};
        std::atomic<uint64_t> successful_validations{0};
        std::atomic<uint64_t> failed_validations{0};
        std::atomic<uint64_t> threats_detected{0};
        std::atomic<uint64_t> items_sanitized{0};

        std::chrono::milliseconds average_validation_time{0};
        std::chrono::milliseconds average_sanitization_time{0};
        std::chrono::system_clock::time_point last_validation;

        std::map<std::string, uint64_t> validation_counts_by_type;
        std::map<std::string, uint64_t> threat_counts_by_type;
        std::map<std::string, uint64_t> sanitization_counts_by_type;
    };

    static ValidationMetrics& instance();

    // Metrics recording
    void record_validation(const std::string& type, bool success, std::chrono::milliseconds duration);
    void record_sanitization(const std::string& type, std::chrono::milliseconds duration);
    void record_threat_detection(const std::string& threat_type);
    void record_validation_error(const std::string& field, const std::string& error);

    // Metrics retrieval
    Metrics get_metrics() const;
    std::map<std::string, double> get_validation_success_rates() const;
    std::map<std::string, uint64_t> get_top_threats() const;
    std::map<std::string, uint64_t> get_top_validation_errors() const;

    // Performance monitoring
    void start_performance_monitoring();
    void stop_performance_monitoring();
    bool is_monitoring() const;

    // Configuration
    void set_retention_period(std::chrono::hours period);
    void enable_detailed_metrics(bool enable);

private:
    ValidationMetrics() = default;

    Metrics metrics_;
    std::chrono::hours retention_period_{24 * 7}; // 1 week
    bool detailed_metrics_enabled_ = true;
    bool monitoring_enabled_ = false;

    mutable std::mutex metrics_mutex_;

    // Cleanup
    void cleanup_old_metrics();
};

// Main validator orchestrator
class DataValidator {
public:
    static DataValidator& instance();

    // Main validation interface
    ValidationResult validate_input(const std::string& input, const std::string& rule_name, const ValidationContext& context = ValidationContext{});
    ValidationResult validate_json(const nlohmann::json& data, const std::string& schema_name, const ValidationContext& context = ValidationContext{});
    ValidationResult validate_file(const std::string& file_path, const std::string& rule_name, const ValidationContext& context = ValidationContext{});
    ValidationResult validate_network_request(const std::map<std::string, std::string>& headers, const std::string& body, const ValidationContext& context = ValidationContext{});

    // Batch validation
    std::map<std::string, ValidationResult> validate_batch(const std::map<std::string, std::string>& inputs, const std::map<std::string, std::string>& rule_names, const ValidationContext& context = ValidationContext{});

    // Sanitization interface
    SanitizationResult sanitize_input(const std::string& input, const std::string& rule_name = "default");
    std::map<std::string, SanitizationResult> sanitize_batch(const std::map<std::string, std::string>& inputs, const std::map<std::string, std::string>& rule_names);

    // Threat detection
    std::vector<SecurityThreat> scan_for_threats(const std::string& input, const std::string& context = "general");
    bool contains_threats(const std::string& input, const std::string& context = "general");

    // Configuration
    void enable_strict_mode(bool enable);
    void enable_auto_sanitization(bool enable);
    void enable_threat_detection(bool enable);
    void set_validation_level(int level);  // 0-5

    // Predefined validation sets
    void load_printer_validation_rules();
    void load_api_validation_rules();
    void load_user_input_validation_rules();

    // Validation statistics
    ValidationMetrics::Metrics get_validation_metrics() const;
    void reset_metrics();

private:
    DataValidator() = default;

    bool strict_mode_enabled_ = false;
    bool auto_sanitization_enabled_ = true;
    bool threat_detection_enabled_ = true;
    int validation_level_ = 3;

    // Validation helpers
    ValidationResult apply_validation_rules(const std::string& input, const std::string& rule_name, const ValidationContext& context);
    ValidationResult apply_security_checks(const std::string& input, const ValidationContext& context);
    ValidationResult apply_context_validation(const std::string& input, const ValidationContext& context);

    // Configuration loaders
    void load_common_validation_rules();
    void load_security_validation_rules();
    void load_network_validation_rules();
};

} // namespace turbo_snail::validation