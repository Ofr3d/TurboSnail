/**
 * @file security_scanner.hpp
 * @brief Security vulnerability scanner and analysis system
 */

#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include <memory>
#include <functional>
#include <fstream>
#include <chrono>

namespace turbo_snail {
namespace qa {

/**
 * @brief Vulnerability severity levels
 */
enum class VulnerabilitySeverity {
    CRITICAL,    // Critical security vulnerability
    HIGH,        // High severity vulnerability
    MEDIUM,      // Medium severity vulnerability
    LOW,         // Low severity vulnerability
    INFO         // Informational finding
};

/**
 * @brief Vulnerability categories
 */
enum class VulnerabilityCategory {
    INPUT_VALIDATION,      // Input validation issues
    BUFFER_OVERFLOW,       // Buffer overflow vulnerabilities
    MEMORY_SAFETY,         // Memory safety issues
    RESOURCE_MANAGEMENT,   // Resource management problems
    AUTHORIZATION,         // Authorization issues
    AUTHENTICATION,        // Authentication problems
    DATA_PROTECTION,       // Data protection issues
    INJECTION,             // Injection vulnerabilities
    ENCRYPTION,            // Encryption issues
    ERROR_HANDLING,        // Error handling problems
    CONFIGURATION,         // Configuration issues
    DEPENDENCY,            // Dependency vulnerabilities
    UNKNOWN               // Unknown category
};

/**
 * @brief Security vulnerability
 */
struct SecurityVulnerability {
    std::string id;
    std::string title;
    std::string description;
    VulnerabilitySeverity severity;
    VulnerabilityCategory category;

    // Location information
    std::string file_name;
    int line_start;
    int line_end;
    std::string function_name;
    std::string code_snippet;

    // Technical details
    std::string cwe_id;           // Common Weakness Enumeration ID
    std::string cvss_score;       // CVSS score if available
    std::vector<std::string> affected_components;
    std::vector<std::string> references;

    // Impact assessment
    std::string impact_description;
    std::vector<std::string> attack_vectors;
    std::string likelihood;
    std::string business_impact;

    // Remediation
    std::string remediation_steps;
    std::string code_fix_example;
    std::vector<std::string> prevention_measures;
    int estimated_fix_time_hours;

    // Detection information
    std::string scanner_name;
    std::string detection_method;
    std::chrono::system_clock::time_point detected_time;
    bool confirmed;
    bool false_positive;

    // Metadata
    std::unordered_map<std::string, std::string> additional_info;
};

/**
 * @brief Security scan configuration
 */
struct SecurityScanConfig {
    std::string scan_name;
    std::string target_directory;
    std::vector<std::string> include_patterns;
    std::vector<std::string> exclude_patterns;
    bool enable_static_analysis = true;
    bool enable_dynamic_analysis = false;
    bool enable_dependency_analysis = true;
    bool enable_configuration_analysis = true;

    // Severity filtering
    bool scan_critical = true;
    bool scan_high = true;
    bool scan_medium = true;
    bool scan_low = false;
    bool scan_info = false;

    // Performance settings
    int max_threads = 4;
    std::chrono::seconds timeout{300};  // 5 minutes
    size_t max_file_size_mb = 10;

    // Output settings
    bool generate_report = true;
    std::string report_format = "html";  // html, json, xml
    std::string output_directory = "security_reports";
};

/**
 * @brief Security scan result
 */
struct SecurityScanResult {
    std::string scan_id;
    std::string scan_name;
    std::chrono::system_clock::time_point start_time;
    std::chrono::system_clock::time_point end_time;
    std::chrono::seconds duration;
    bool success;

    // Scan statistics
    int files_scanned = 0;
    int lines_analyzed = 0;
    int functions_analyzed = 0;
    int vulnerabilities_found = 0;

    // Vulnerability summary
    int critical_count = 0;
    int high_count = 0;
    int medium_count = 0;
    int low_count = 0;
    int info_count = 0;

    // Vulnerability details
    std::vector<SecurityVulnerability> vulnerabilities;
    std::vector<SecurityVulnerability> confirmed_vulnerabilities;
    std::vector<SecurityVulnerability> false_positives;

    // Category breakdown
    std::unordered_map<VulnerabilityCategory, int> vulnerability_counts;
    std::unordered_map<std::string, int> file_vulnerability_counts;

    // Scan issues
    std::vector<std::string> scan_errors;
    std::vector<std::string> scan_warnings;
    std::vector<std::string> files_not_scanned;

    // Recommendations
    std::vector<std::string> security_recommendations;
    std::vector<std::string> immediate_actions;
    std::vector<std::string> long_term_improvements;

    // Risk assessment
    double overall_risk_score = 0.0;  // 0-100
    std::string risk_level;            // Low, Medium, High, Critical
    bool meets_security_baseline = true;
};

/**
 * @brief Security scanner interface
 */
class SecurityScanner {
public:
    virtual ~SecurityScanner() = default;

    // Scanning operations
    virtual SecurityScanResult perform_scan(const SecurityScanConfig& config) = 0;
    virtual SecurityScanResult perform_quick_scan(const std::string& target_path) = 0;
    virtual SecurityScanResult perform_comprehensive_scan(const std::string& target_path) = 0;

    // Vulnerability management
    virtual std::vector<SecurityVulnerability> get_vulnerabilities() const = 0;
    virtual std::vector<SecurityVulnerability> get_vulnerabilities_by_severity(VulnerabilitySeverity severity) const = 0;
    virtual std::vector<SecurityVulnerability> get_vulnerabilities_by_category(VulnerabilityCategory category) const = 0;

    // Analysis
    virtual std::vector<std::string> analyze_security_posture() = 0;
    virtual std::vector<std::string> generate_remediation_plan() = 0;
    virtual double calculate_security_score() const = 0;

    // Reporting
    virtual std::string generate_security_report(const SecurityScanResult& result) const = 0;
    virtual bool export_scan_results(const SecurityScanResult& result, const std::string& filename) const = 0;
    virtual bool import_scan_results(const std::string& filename) = 0;

    // Configuration
    virtual void set_severity_threshold(VulnerabilitySeverity threshold) = 0;
    virtual void add_custom_rule(const std::string& rule_name, std::function<bool(const std::string&)> rule_function) = 0;
    virtual void enable_auto_fix(bool enabled) = 0;
};

/**
 * @brief Comprehensive security scanner implementation
 */
class ComprehensiveSecurityScanner : public SecurityScanner {
public:
    ComprehensiveSecurityScanner();
    ~ComprehensiveSecurityScanner() override;

    // SecurityScanner implementation
    SecurityScanResult perform_scan(const SecurityScanConfig& config) override;
    SecurityScanResult perform_quick_scan(const std::string& target_path) override;
    SecurityScanResult perform_comprehensive_scan(const std::string& target_path) override;

    std::vector<SecurityVulnerability> get_vulnerabilities() const override;
    std::vector<SecurityVulnerability> get_vulnerabilities_by_severity(VulnerabilitySeverity severity) const override;
    std::vector<SecurityVulnerability> get_vulnerabilities_by_category(VulnerabilityCategory category) const override;

    std::vector<std::string> analyze_security_posture() override;
    std::vector<std::string> generate_remediation_plan() override;
    double calculate_security_score() const override;

    std::string generate_security_report(const SecurityScanResult& result) const override;
    bool export_scan_results(const SecurityScanResult& result, const std::string& filename) const override;
    bool import_scan_results(const std::string& filename) override;

    void set_severity_threshold(VulnerabilitySeverity threshold) override;
    void add_custom_rule(const std::string& rule_name, std::function<bool(const std::string&)> rule_function) override;
    void enable_auto_fix(bool enabled) override;

    // Additional features
    void add_known_vulnerability(const SecurityVulnerability& vulnerability);
    void set_baseline_file(const std::string& baseline_file);
    std::vector<SecurityVulnerability> get_new_vulnerabilities() const;
    std::vector<SecurityVulnerability> get_regressions() const;

    // Real-time monitoring
    void start_monitoring(const std::string& target_path);
    void stop_monitoring();
    bool is_monitoring() const;
    std::vector<SecurityVulnerability> get_recent_findings(int hours = 24) const;

private:
    class Impl;
    std::unique_ptr<Impl> impl_;
};

/**
 * @brief Static code analyzer for C++
 */
class StaticCodeAnalyzer {
public:
    struct AnalysisConfig {
        std::string target_file;
        bool check_buffer_overflows = true;
        bool check_memory_leaks = true;
        bool check_input_validation = true;
        bool check_error_handling = true;
        bool check_resource_management = true;
        bool check_integer_overflows = true;
        bool check_thread_safety = true;
    };

    struct AnalysisResult {
        std::string file_name;
        std::vector<SecurityVulnerability> vulnerabilities;
        int total_issues = 0;
        std::chrono::milliseconds analysis_time;
    };

    StaticCodeAnalyzer();
    ~StaticCodeAnalyzer();

    AnalysisResult analyze_file(const std::string& file_path, const AnalysisConfig& config);
    AnalysisResult analyze_code(const std::string& code, const std::string& file_name, const AnalysisConfig& config);

    // Rule management
    void enable_rule(const std::string& rule_name);
    void disable_rule(const std::string& rule_name);
    std::vector<std::string> get_available_rules() const;
    std::vector<std::string> get_enabled_rules() const;

    // Custom rules
    void add_custom_pattern_rule(const std::string& rule_name, const std::string& pattern,
                               VulnerabilitySeverity severity, const std::string& description);

private:
    class Impl;
    std::unique_ptr<Impl> impl_;
};

/**
 * @brief Dependency vulnerability scanner
 */
class DependencyScanner {
public:
    struct Dependency {
        std::string name;
        std::string version;
        std::string license;
        std::vector<std::string> vulnerabilities;
        bool has_known_vulnerabilities;
        std::string severity;
    };

    struct ScanResult {
        std::vector<Dependency> dependencies;
        int vulnerable_dependencies = 0;
        int total_dependencies = 0;
        std::vector<std::string> recommendations;
    };

    DependencyScanner();
    ~DependencyScanner();

    ScanResult scan_vcpkg_dependencies();
    ScanResult scan_system_dependencies();
    ScanResult scan_custom_dependencies(const std::string& dependency_file);

    std::vector<Dependency> get_vulnerable_dependencies() const;
    std::vector<std::string> generate_remediation_advice() const;
    bool check_license_compatibility(const std::string& required_license) const;

private:
    class Impl;
    std::unique_ptr<Impl> impl_;
};

/**
 * @brief Configuration security analyzer
 */
class ConfigurationAnalyzer {
public:
    struct ConfigIssue {
        std::string setting_name;
        std::string current_value;
        std::string recommended_value;
        std::string risk_description;
        VulnerabilitySeverity severity;
    };

    struct AnalysisResult {
        std::vector<ConfigIssue> issues;
        int high_risk_issues = 0;
        int medium_risk_issues = 0;
        int low_risk_issues = 0;
        std::vector<std::string> recommendations;
    };

    ConfigurationAnalyzer();
    ~ConfigurationAnalyzer();

    AnalysisResult analyze_build_configuration();
    AnalysisResult analyze_runtime_configuration(const std::string& config_file);
    AnalysisResult analyze_security_settings();

    std::vector<ConfigIssue> get_critical_issues() const;
    std::string generate_secure_configuration_template() const;
    bool validate_security_hardening() const;

private:
    class Impl;
    std::unique_ptr<Impl> impl_;
};

/**
 * @brief Security testing utilities
 */
class SecurityTestUtils {
public:
    // Input validation testing
    static void test_input_validation(const std::string& function_name,
                                     std::function<void(const std::string&)> test_function,
                                     const std::vector<std::string>& malicious_inputs);
    static bool test_buffer_safety(const std::string& function_name,
                                 std::function<void(const std::vector<uint8_t>&)> test_function,
                                 size_t buffer_size);
    static void test_error_handling(const std::string& function_name,
                                  std::function<void()> test_function,
                                  const std::vector<std::exception>& expected_exceptions);

    // Fuzz testing
    static void fuzz_test_function(const std::string& function_name,
                                 std::function<void(const std::vector<uint8_t>&)> test_function,
                                 int iterations = 1000);
    static void fuzz_test_with_dictionary(const std::string& function_name,
                                       std::function<void(const std::vector<uint8_t>&)> test_function,
                                       const std::vector<std::vector<uint8_t>>& dictionary);

    // Penetration testing helpers
    static std::vector<std::string> generate_attack_vectors();
    static std::vector<std::string> generate_malformed_inputs();
    static std::vector<std::string> generate_injection_strings();

private:
    SecurityTestUtils() = delete;  // Static class
};

/**
 * @brief Security assertion macros for testing
 */
#define TURBOSNAIL_ASSERT_NO_BUFFER_OVERFLOW(func, buffer, size) \
    { \
        std::vector<uint8_t> test_buffer(size); \
        EXPECT_NO_THROW(func(test_buffer.data(), size)); \
        for (size_t i = 0; i < size; ++i) { \
            EXPECT_NO_THROW(func(test_buffer.data(), i)); \
        } \
    }

#define TURBOSNAIL_ASSERT_INPUT_VALIDATION(func, valid_input, invalid_inputs) \
    { \
        EXPECT_NO_THROW(func(valid_input)); \
        for (const auto& invalid : invalid_inputs) { \
            EXPECT_ANY_THROW(func(invalid)); \
        } \
    }

#define TURBOSNAIL_ASSERT_RESOURCE_CLEANUP(func) \
    { \
        size_t initial_memory = get_current_memory_usage(); \
        { \
            func(); \
        } \
        size_t final_memory = get_current_memory_usage(); \
        EXPECT_LE(final_memory - initial_memory, 1024); /* Allow small overhead */ \
    }

// Global security scanner instance
extern ComprehensiveSecurityScanner* g_security_scanner;

} // namespace qa
} // namespace turbo_snail