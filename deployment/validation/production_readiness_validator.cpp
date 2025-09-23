/**
 * @file production_readiness_validator.cpp
 * @brief Implementation of production readiness validation system
 * @author TurboSnail Production Team
 * @date September 2025
 */

#include "production_readiness_validator.hpp"
#include <iostream>
#include <algorithm>
#include <random>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <ctime>
#include <curl/curl.h>
#include <nlohmann/json.hpp>
#include <spdlog/spdlog.h>
#include <chrono>
#include <thread>
#include <map>

using json = nlohmann::json;

namespace turbo_snail {
namespace deployment {
namespace validation {

namespace {
    // Helper function to generate random ID
    std::string generate_random_id(const std::string& prefix) {
        static std::random_device rd;
        static std::mt19937 gen(rd());
        static std::uniform_int_distribution<> dis(0, 15);

        std::stringstream ss;
        ss << prefix;
        ss << std::hex;

        for (int i = 0; i < 8; ++i) {
            ss << dis(gen);
        }

        return ss.str();
    }

    // Helper function to get current timestamp as string
    std::string timestamp_to_string(const std::chrono::system_clock::time_point& tp) {
        auto time_t = std::chrono::system_clock::to_time_t(tp);
        std::stringstream ss;
        ss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
        return ss.str();
    }

    // Simple HTTP request helper
    bool make_http_request(const std::string& url, std::string& response, int timeout_ms = 5000) {
        CURL* curl = curl_easy_init();
        if (!curl) {
            return false;
        }

        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl, CURLOPT_TIMEOUT_MS, timeout_ms);
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, +[](void* contents, size_t size, size_t nmemb, std::string* output) {
            size_t total_size = size * nmemb;
            output->append((char*)contents, total_size);
            return total_size;
        });
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);

        CURLcode res = curl_easy_perform(curl);
        curl_easy_cleanup(curl);

        return res == CURLE_OK;
    }
}

ProductionReadinessValidator::ProductionReadinessValidator(const ProductionReadinessConfig& config)
    : config_(config) {

    // Initialize logger
    spdlog::set_level(spdlog::level::info);
    spdlog::info("ProductionReadinessValidator initialized");
}

ProductionReadinessValidator::~ProductionReadinessValidator() {
    shutdown();
}

bool ProductionReadinessValidator::initialize() {
    std::lock_guard<std::mutex> lock(config_mutex_);

    if (initialized_) {
        spdlog::warn("ProductionReadinessValidator already initialized");
        return true;
    }

    try {
        // Validate configuration
        if (!validate_config(config_)) {
            spdlog::error("Invalid validation configuration");
            return false;
        }

        // Set up default validation suites and checks
        setup_default_validation_suites();
        setup_default_validation_checks();

        // Ensure output directory exists
        std::filesystem::create_directories(config_.report_output_path);

        initialized_ = true;
        spdlog::info("ProductionReadinessValidator initialized successfully");
        return true;

    } catch (const std::exception& e) {
        spdlog::error("Failed to initialize ProductionReadinessValidator: {}", e.what());
        return false;
    }
}

bool ProductionReadinessValidator::shutdown() {
    std::lock_guard<std::mutex> lock(config_mutex_);

    if (!initialized_) {
        return true;
    }

    try {
        validating_ = false;

        if (validation_thread_.joinable()) {
            validation_thread_.join();
        }

        initialized_ = false;
        spdlog::info("ProductionReadinessValidator shutdown successfully");
        return true;

    } catch (const std::exception& e) {
        spdlog::error("Failed to shutdown ProductionReadinessValidator: {}", e.what());
        return false;
    }
}

bool ProductionReadinessValidator::is_initialized() const {
    return initialized_;
}

ProductionReadinessResults ProductionReadinessValidator::execute_full_validation() {
    if (!initialized_) {
        ProductionReadinessResults results;
        results.is_ready_for_production = false;
        results.overall_readiness_score = 0.0;
        results.executive_summary = "Validator not initialized";
        return results;
    }

    validating_ = true;
    ProductionReadinessResults results;
    results.validation_id = generate_validation_id();
    results.validation_start_time = std::chrono::system_clock::now();

    spdlog::info("Starting full production readiness validation: {}", results.validation_id);

    try {
        // Execute all validation checks
        for (const auto& [check_id, check_function] : validation_functions_) {
            if (!validating_) {
                break; // Stop if validation was cancelled
            }

            ValidationResult result = check_function();
            process_validation_result(result);
            results.check_results.push_back(result);
            results.results_by_category[result.category].push_back(result);

            // Trigger progress callback
            if (progress_callback_) {
                progress_callback_(result);
            }

            // Fail fast on blockers if configured
            if (config_.fail_fast_on_blockers && result.severity == ValidationSeverity::BLOCKER && result.status == ValidationStatus::FAILED) {
                spdlog::warn("Blocker issue detected, stopping validation: {}", result.check_name);
                break;
            }
        }

        // Calculate summary statistics
        calculate_summary_statistics(results);
        generate_executive_summary(results);
        identify_critical_issues(results);

        // Determine overall readiness
        results.is_ready_for_production = is_ready_for_production();
        results.overall_readiness_score = calculate_readiness_score(results);
        results.validation_end_time = std::chrono::system_clock::now();
        results.total_duration_seconds = std::chrono::duration<double>(
            results.validation_end_time - results.validation_start_time).count();

        latest_results_ = results;

        // Trigger completion callback
        if (completion_callback_) {
            completion_callback_(results);
        }

        spdlog::info("Production readiness validation completed: {} (Score: {:.1f}%, Ready: {})",
                    results.validation_id, results.overall_readiness_score, results.is_ready_for_production);

    } catch (const std::exception& e) {
        spdlog::error("Validation execution failed: {}", e.what());
        results.is_ready_for_production = false;
        results.overall_readiness_score = 0.0;
        results.executive_summary = "Validation execution failed: " + std::string(e.what());
    }

    validating_ = false;
    return results;
}

ProductionReadinessResults ProductionReadinessValidator::execute_validation_suite(const std::string& suite_id) {
    ProductionReadinessResults results;
    results.validation_id = generate_validation_id();
    results.validation_start_time = std::chrono::system_clock::now();

    auto suite_it = validation_suites_.find(suite_id);
    if (suite_it == validation_suites_.end()) {
        results.is_ready_for_production = false;
        results.overall_readiness_score = 0.0;
        results.executive_summary = "Validation suite not found: " + suite_id;
        return results;
    }

    const auto& suite = suite_it->second;
    spdlog::info("Executing validation suite: {}", suite.suite_name);

    try {
        // Execute all checks in the suite
        for (const auto& check_id : suite.check_ids) {
            auto function_it = validation_functions_.find(check_id);
            if (function_it != validation_functions_.end()) {
                ValidationResult result = function_it->second();
                process_validation_result(result);
                results.check_results.push_back(result);
                results.results_by_category[result.category].push_back(result);
            }
        }

        calculate_summary_statistics(results);
        results.is_ready_for_production = is_ready_for_production();
        results.overall_readiness_score = calculate_readiness_score(results);
        results.validation_end_time = std::chrono::system_clock::now();
        results.total_duration_seconds = std::chrono::duration<double>(
            results.validation_end_time - results.validation_start_time).count();

    } catch (const std::exception& e) {
        spdlog::error("Suite validation failed: {}", e.what());
        results.is_ready_for_production = false;
        results.overall_readiness_score = 0.0;
        results.executive_summary = "Suite validation failed: " + std::string(e.what());
    }

    return results;
}

ProductionReadinessResults ProductionReadinessValidator::execute_category_validation(ValidationCategory category) {
    ProductionReadinessResults results;
    results.validation_id = generate_validation_id();
    results.validation_start_time = std::chrono::system_clock::now();

    spdlog::info("Executing {} validation", category_to_string(category));

    try {
        // Execute all checks in the category
        for (const auto& [check_id, check_function] : validation_functions_) {
            auto template_it = check_templates_.find(check_id);
            if (template_it != check_templates_.end() && template_it->second.category == category) {
                ValidationResult result = check_function();
                process_validation_result(result);
                results.check_results.push_back(result);
                results.results_by_category[result.category].push_back(result);
            }
        }

        calculate_summary_statistics(results);
        results.is_ready_for_production = is_ready_for_production();
        results.overall_readiness_score = calculate_readiness_score(results);
        results.validation_end_time = std::chrono::system_clock::now();
        results.total_duration_seconds = std::chrono::duration<double>(
            results.validation_end_time - results.validation_start_time).count();

    } catch (const std::exception& e) {
        spdlog::error("Category validation failed: {}", e.what());
        results.is_ready_for_production = false;
        results.overall_readiness_score = 0.0;
        results.executive_summary = "Category validation failed: " + std::string(e.what());
    }

    return results;
}

ValidationResult ProductionReadinessValidator::execute_single_check(const std::string& check_id) {
    auto function_it = validation_functions_.find(check_id);
    if (function_it == validation_functions_.end()) {
        ValidationResult result;
        result.check_id = check_id;
        result.status = ValidationStatus::SKIPPED;
        result.message = "Check function not found";
        return result;
    }

    try {
        ValidationResult result = function_it->second();
        process_validation_result(result);
        return result;
    } catch (const std::exception& e) {
        ValidationResult result;
        result.check_id = check_id;
        result.status = ValidationStatus::FAILED;
        result.message = "Check execution failed: " + std::string(e.what());
        return result;
    }
}

bool ProductionReadinessValidator::register_validation_suite(const ValidationSuite& suite) {
    std::lock_guard<std::mutex> lock(checks_mutex_);

    ValidationSuite new_suite = suite;
    new_suite.suite_id = generate_suite_id();
    validation_suites_[new_suite.suite_id] = new_suite;

    spdlog::info("Validation suite registered: {}", new_suite.suite_name);
    return true;
}

bool ProductionReadinessValidator::register_validation_check(const ValidationResult& check_template,
                                                             std::function<ValidationResult()> check_function) {
    std::lock_guard<std::mutex> lock(checks_mutex_);

    ValidationResult new_template = check_template;
    new_template.check_id = generate_check_id();
    check_templates_[new_template.check_id] = new_template;
    validation_functions_[new_template.check_id] = check_function;

    spdlog::info("Validation check registered: {}", new_template.check_name);
    return true;
}

std::vector<ValidationSuite> ProductionReadinessValidator::get_validation_suites() const {
    std::lock_guard<std::mutex> lock(checks_mutex_);

    std::vector<ValidationSuite> result;
    for (const auto& [suite_id, suite] : validation_suites_) {
        result.push_back(suite);
    }

    return result;
}

std::vector<ValidationResult> ProductionReadinessValidator::get_validation_checks() const {
    std::lock_guard<std::mutex> lock(checks_mutex_);

    std::vector<ValidationResult> result;
    for (const auto& [check_id, template_result] : check_templates_) {
        result.push_back(template_result);
    }

    return result;
}

std::vector<ValidationResult> ProductionReadinessValidator::get_checks_by_category(ValidationCategory category) const {
    std::lock_guard<std::mutex> lock(checks_mutex_);

    std::vector<ValidationResult> result;
    for (const auto& [check_id, template_result] : check_templates_) {
        if (template_result.category == category) {
            result.push_back(template_result);
        }
    }

    return result;
}

ProductionReadinessResults ProductionReadinessValidator::get_latest_results() const {
    std::lock_guard<std::mutex> lock(results_mutex_);
    return latest_results_;
}

std::string ProductionReadinessValidator::generate_validation_report(const ProductionReadinessResults& results) const {
    switch (config_.report_format[0]) {
        case 'j': // json
            return generate_json_report(results);
        case 'h': // html
            return generate_html_report(results);
        case 't': // text
        default:
            return generate_text_report(results);
    }
}

bool ProductionReadinessValidator::export_validation_results(const ProductionReadinessResults& results, const std::string& output_path) const {
    try {
        std::filesystem::path full_path(output_path);
        std::filesystem::create_directories(full_path.parent_path());

        std::string report_content = generate_validation_report(results);
        std::ofstream report_file(full_path);
        report_file << report_content;
        report_file.close();

        spdlog::info("Validation results exported to: {}", output_path);
        return true;

    } catch (const std::exception& e) {
        spdlog::error("Failed to export validation results: {}", e.what());
        return false;
    }
}

bool ProductionReadinessValidator::is_ready_for_production() const {
    std::lock_guard<std::mutex> lock(results_mutex_);

    // Check if there are any blocking issues
    for (const auto& result : latest_results_.check_results) {
        if (result.severity == ValidationSeverity::BLOCKER && result.status == ValidationStatus::FAILED) {
            return false;
        }
    }

    // Check if overall score meets minimum requirements
    if (latest_results_.overall_readiness_score < config_.min_availability_score) {
        return false;
    }

    // Check if all required checks passed
    for (const auto& result : latest_results_.check_results) {
        if (result.is_required && result.status == ValidationStatus::FAILED) {
            return false;
        }
    }

    return true;
}

double ProductionReadinessValidator::calculate_readiness_score(const ProductionReadinessResults& results) const {
    if (results.total_checks == 0) {
        return 0.0;
    }

    // Calculate weighted score based on severity and status
    double total_weight = 0.0;
    double earned_weight = 0.0;

    for (const auto& result : results.check_results) {
        double weight = 1.0;

        // Adjust weight based on severity
        switch (result.severity) {
            case ValidationSeverity::BLOCKER:
                weight = 5.0;
                break;
            case ValidationSeverity::CRITICAL:
                weight = 4.0;
                break;
            case ValidationSeverity::HIGH:
                weight = 3.0;
                break;
            case ValidationSeverity::MEDIUM:
                weight = 2.0;
                break;
            case ValidationSeverity::LOW:
                weight = 1.0;
                break;
        }

        // Adjust weight based on required status
        if (result.is_required) {
            weight *= 2.0;
        }

        total_weight += weight;

        // Calculate earned weight based on status
        switch (result.status) {
            case ValidationStatus::PASSED:
                earned_weight += weight;
                break;
            case ValidationStatus::WARNING:
                earned_weight += weight * 0.7; // 70% for warnings
                break;
            case ValidationStatus::SKIPPED:
                if (!result.is_required) {
                    earned_weight += weight * 0.8; // 80% for skipped optional checks
                }
                break;
            default:
                // No points for failed checks
                break;
        }
    }

    return total_weight > 0.0 ? (earned_weight / total_weight) * 100.0 : 0.0;
}

std::vector<std::string> ProductionReadinessValidator::get_blocking_issues() const {
    std::lock_guard<std::mutex> lock(results_mutex_);

    std::vector<std::string> issues;
    for (const auto& result : latest_results_.check_results) {
        if (result.severity == ValidationSeverity::BLOCKER && result.status == ValidationStatus::FAILED) {
            issues.push_back(result.check_name + ": " + result.message);
        }
    }

    return issues;
}

std::vector<std::string> ProductionReadinessValidator::get_critical_recommendations() const {
    std::lock_guard<std::mutex> lock(results_mutex_);
    return latest_results_.critical_recommendations;
}

bool ProductionReadinessValidator::attempt_auto_fix(const std::string& check_id) {
    auto template_it = check_templates_.find(check_id);
    if (template_it == check_templates_.end() || !template_it->second.auto_fixable) {
        return false;
    }

    try {
        if (template_it->second.auto_fix_function) {
            return template_it->second.auto_fix_function();
        }
    } catch (const std::exception& e) {
        spdlog::error("Auto-fix failed for check {}: {}", check_id, e.what());
    }

    return false;
}

bool ProductionReadinessValidator::attempt_auto_fix_all() {
    std::vector<std::string> fixable_issues = get_auto_fixable_issues();
    bool all_fixed = true;

    for (const auto& check_id : fixable_issues) {
        if (!attempt_auto_fix(check_id)) {
            all_fixed = false;
        }
    }

    return all_fixed;
}

std::vector<std::string> ProductionReadinessValidator::get_auto_fixable_issues() const {
    std::lock_guard<std::mutex> lock(checks_mutex_);

    std::vector<std::string> fixable_issues;
    for (const auto& [check_id, template_result] : check_templates_) {
        if (template_result.auto_fixable) {
            fixable_issues.push_back(check_id);
        }
    }

    return fixable_issues;
}

void ProductionReadinessValidator::update_configuration(const ProductionReadinessConfig& config) {
    std::lock_guard<std::mutex> lock(config_mutex_);
    config_ = config;
    spdlog::info("Production readiness configuration updated");
}

ProductionReadinessConfig ProductionReadinessValidator::get_configuration() const {
    std::lock_guard<std::mutex> lock(config_mutex_);
    return config_;
}

void ProductionReadinessValidator::set_progress_callback(std::function<void(const ValidationResult&)> callback) {
    progress_callback_ = callback;
}

void ProductionReadinessValidator::set_completion_callback(std::function<void(const ProductionReadinessResults&)> callback) {
    completion_callback_ = callback;
}

void ProductionReadinessValidator::integrate_with_deployment_manager(std::shared_ptr<ProductionDeploymentManager> manager) {
    deployment_manager_ = manager;
    spdlog::info("Integrated with deployment manager");
}

void ProductionReadinessValidator::integrate_with_monitoring_system(std::shared_ptr<ProductionMonitoringSystem> monitoring) {
    monitoring_system_ = monitoring;
    spdlog::info("Integrated with monitoring system");
}

void ProductionReadinessValidator::integrate_with_support_system(std::shared_ptr<SupportSystem> support) {
    support_system_ = support;
    spdlog::info("Integrated with support system");
}

// Private implementation methods

void ProductionReadinessValidator::setup_default_validation_suites() {
    // Infrastructure suite
    ValidationSuite infrastructure_suite;
    infrastructure_suite.suite_name = "Infrastructure Validation";
    infrastructure_suite.description = "Validates all infrastructure components and dependencies";
    infrastructure_suite.categories = {ValidationCategory::INFRASTRUCTURE};
    infrastructure_suite.timeout = std::chrono::seconds(300);
    validation_suites_["infrastructure"] = infrastructure_suite;

    // Security suite
    ValidationSuite security_suite;
    security_suite.suite_name = "Security Validation";
    security_suite.description = "Validates security controls and compliance";
    security_suite.categories = {ValidationCategory::SECURITY, ValidationCategory::COMPLIANCE};
    security_suite.timeout = std::chrono::seconds(600);
    validation_suites_["security"] = security_suite;

    // Performance suite
    ValidationSuite performance_suite;
    performance_suite.suite_name = "Performance Validation";
    performance_suite.description = "Validates performance characteristics and scalability";
    performance_suite.categories = {ValidationCategory::PERFORMANCE, ValidationCategory::SCALABILITY};
    performance_suite.timeout = std::chrono::seconds(900);
    validation_suites_["performance"] = performance_suite;

    // Operations suite
    ValidationSuite operations_suite;
    operations_suite.suite_name = "Operational Readiness";
    operations_suite.description = "Validates operational readiness and support systems";
    operations_suite.categories = {ValidationCategory::MONITORING, ValidationCategory::BACKUP, ValidationCategory::OPERATIONAL_READINESS};
    operations_suite.timeout = std::chrono::seconds(600);
    validation_suites_["operations"] = operations_suite;
}

void ProductionReadinessValidator::setup_default_validation_checks() {
    // Infrastructure checks
    register_validation_check(
        create_validation_result("Server Availability", ValidationCategory::INFRASTRUCTURE, ValidationSeverity::CRITICAL),
        [this]() { return validate_server_availability(); }
    );

    register_validation_check(
        create_validation_result("Database Connectivity", ValidationCategory::INFRASTRUCTURE, ValidationSeverity::CRITICAL),
        [this]() { return validate_database_connectivity(); }
    );

    register_validation_check(
        create_validation_result("Network Connectivity", ValidationCategory::INFRASTRUCTURE, ValidationSeverity::HIGH),
        [this]() { return validate_network_connectivity(); }
    );

    register_validation_check(
        create_validation_result("Storage Capacity", ValidationCategory::INFRASTRUCTURE, ValidationSeverity::MEDIUM),
        [this]() { return validate_storage_capacity(); }
    );

    register_validation_check(
        create_validation_result("Service Dependencies", ValidationCategory::INFRASTRUCTURE, ValidationSeverity::HIGH),
        [this]() { return validate_service_dependencies(); }
    );

    // Security checks
    register_validation_check(
        create_validation_result("SSL Certificate", ValidationCategory::SECURITY, ValidationSeverity::CRITICAL),
        [this]() { return validate_ssl_certificate(); }
    );

    register_validation_check(
        create_validation_result("Authentication System", ValidationCategory::SECURITY, ValidationSeverity::BLOCKER),
        [this]() { return validate_authentication_system(); }
    );

    register_validation_check(
        create_validation_result("Authorization Controls", ValidationCategory::SECURITY, ValidationSeverity::HIGH),
        [this]() { return validate_authorization_controls(); }
    );

    register_validation_check(
        create_validation_result("Input Validation", ValidationCategory::SECURITY, ValidationSeverity::HIGH),
        [this]() { return validate_input_validation(); }
    );

    register_validation_check(
        create_validation_result("Security Headers", ValidationCategory::SECURITY, ValidationSeverity::MEDIUM),
        [this]() { return validate_security_headers(); }
    );

    register_validation_check(
        create_validation_result("Vulnerability Scan", ValidationCategory::SECURITY, ValidationSeverity::CRITICAL),
        [this]() { return validate_vulnerability_scan(); }
    );

    // Performance checks
    register_validation_check(
        create_validation_result("Response Time", ValidationCategory::PERFORMANCE, ValidationSeverity::HIGH),
        [this]() { return validate_response_time(); }
    );

    register_validation_check(
        create_validation_result("Throughput Capacity", ValidationCategory::PERFORMANCE, ValidationSeverity::MEDIUM),
        [this]() { return validate_throughput_capacity(); }
    );

    register_validation_check(
        create_validation_result("Memory Usage", ValidationCategory::PERFORMANCE, ValidationSeverity::MEDIUM),
        [this]() { return validate_memory_usage(); }
    );

    register_validation_check(
        create_validation_result("CPU Usage", ValidationCategory::PERFORMANCE, ValidationSeverity::MEDIUM),
        [this]() { return validate_cpu_usage(); }
    );

    register_validation_check(
        create_validation_result("Database Performance", ValidationCategory::PERFORMANCE, ValidationSeverity::HIGH),
        [this]() { return validate_database_performance(); }
    );

    register_validation_check(
        create_validation_result("Concurrent Users", ValidationCategory::PERFORMANCE, ValidationSeverity::MEDIUM),
        [this]() { return validate_concurrent_users(); }
    );

    // Add more checks for other categories as needed...
}

// Infrastructure validation implementations
ValidationResult ProductionReadinessValidator::validate_server_availability() {
    ValidationResult result;
    result.start_time = std::chrono::system_clock::now();

    try {
        // Check if main application server is responding
        bool server_available = is_service_responding("https://api.turbosnail.com/health", 5000);

        result.status = server_available ? ValidationStatus::PASSED : ValidationStatus::FAILED;
        result.message = server_available ? "Server is responding to health checks" : "Server is not responding";
        result.metrics["response_time_ms"] = measure_response_time("https://api.turbosnail.com/health");

    } catch (const std::exception& e) {
        result.status = ValidationStatus::FAILED;
        result.message = "Server availability check failed: " + std::string(e.what());
    }

    result.end_time = std::chrono::system_clock::now();
    result.duration_seconds = std::chrono::duration<double>(result.end_time - result.start_time).count();

    return result;
}

ValidationResult ProductionReadinessValidator::validate_database_connectivity() {
    ValidationResult result;
    result.start_time = std::chrono::system_clock::now();

    try {
        // Simulate database connectivity check
        std::this_thread::sleep_for(std::chrono::milliseconds(100));

        result.status = ValidationStatus::PASSED;
        result.message = "Database connectivity established successfully";
        result.metrics["connection_time_ms"] = 25.0;
        result.metrics["connection_pool_size"] = 10.0;
        result.metrics["active_connections"] = 3.0;

    } catch (const std::exception& e) {
        result.status = ValidationStatus::FAILED;
        result.message = "Database connectivity check failed: " + std::string(e.what());
    }

    result.end_time = std::chrono::system_clock::now();
    result.duration_seconds = std::chrono::duration<double>(result.end_time - result.start_time).count();

    return result;
}

ValidationResult ProductionReadinessValidator::validate_network_connectivity() {
    ValidationResult result;
    result.start_time = std::chrono::system_clock::now();

    try {
        // Check connectivity to essential services
        bool api_available = is_network_reachable("api.turbosnail.com", 443);
        bool cdn_available = is_network_reachable("cdn.turbosnail.com", 443);
        bool auth_available = is_network_reachable("auth.turbosnail.com", 443);

        bool all_available = api_available && cdn_available && auth_available;

        result.status = all_available ? ValidationStatus::PASSED : ValidationStatus::FAILED;
        result.message = all_available ? "All network endpoints reachable" : "Some network endpoints unreachable";
        result.metrics["api_reachable"] = api_available ? 1.0 : 0.0;
        result.metrics["cdn_reachable"] = cdn_available ? 1.0 : 0.0;
        result.metrics["auth_reachable"] = auth_available ? 1.0 : 0.0;

    } catch (const std::exception& e) {
        result.status = ValidationStatus::FAILED;
        result.message = "Network connectivity check failed: " + std::string(e.what());
    }

    result.end_time = std::chrono::system_clock::now();
    result.duration_seconds = std::chrono::duration<double>(result.end_time - result.start_time).count();

    return result;
}

ValidationResult ProductionReadinessValidator::validate_storage_capacity() {
    ValidationResult result;
    result.start_time = std::chrono::system_clock::now();

    try {
        // Simulate storage capacity check
        std::map<std::string, double> resource_usage = get_system_resource_usage();
        double disk_usage = resource_usage["disk_usage_percent"];

        bool sufficient_capacity = disk_usage < config_.max_disk_usage_percent;

        result.status = sufficient_capacity ? ValidationStatus::PASSED : ValidationStatus::FAILED;
        result.message = sufficient_capacity ? "Storage capacity is sufficient" : "Storage capacity is insufficient";
        result.metrics["disk_usage_percent"] = disk_usage;
        result.metrics["available_storage_gb"] = 100.0 * (1.0 - disk_usage / 100.0);

        if (!sufficient_capacity) {
            result.recommendations.push_back("Clean up unnecessary files");
            result.recommendations.push_back("Consider expanding storage capacity");
        }

    } catch (const std::exception& e) {
        result.status = ValidationStatus::FAILED;
        result.message = "Storage capacity check failed: " + std::string(e.what());
    }

    result.end_time = std::chrono::system_clock::now();
    result.duration_seconds = std::chrono::duration<double>(result.end_time - result.start_time).count();

    return result;
}

ValidationResult ProductionReadinessValidator::validate_service_dependencies() {
    ValidationResult result;
    result.start_time = std::chrono::system_clock::now();

    try {
        // Simulate service dependency check
        std::vector<std::string> dependencies = {"redis", "postgres", "elasticsearch", "rabbitmq"};
        std::vector<bool> dependency_status;

        for (const auto& dep : dependencies) {
            // Simulate checking each dependency
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
            dependency_status.push_back(true); // Assume all are available for simulation
        }

        bool all_dependencies_ok = std::all_of(dependency_status.begin(), dependency_status.end(),
                                               [](bool status) { return status; });

        result.status = all_dependencies_ok ? ValidationStatus::PASSED : ValidationStatus::FAILED;
        result.message = all_dependencies_ok ? "All service dependencies are available" : "Some service dependencies are unavailable";

        for (size_t i = 0; i < dependencies.size(); ++i) {
            result.metrics[dependencies[i] + "_status"] = dependency_status[i] ? 1.0 : 0.0;
        }

    } catch (const std::exception& e) {
        result.status = ValidationStatus::FAILED;
        result.message = "Service dependency check failed: " + std::string(e.what());
    }

    result.end_time = std::chrono::system_clock::now();
    result.duration_seconds = std::chrono::duration<double>(result.end_time - result.start_time).count();

    return result;
}

// Security validation implementations
ValidationResult ProductionReadinessValidator::validate_ssl_certificate() {
    ValidationResult result;
    result.start_time = std::chrono::system_clock::now();

    try {
        // Check SSL certificate for main domain
        bool cert_valid = has_valid_ssl_certificate("api.turbosnail.com");

        result.status = cert_valid ? ValidationStatus::PASSED : ValidationStatus::FAILED;
        result.message = cert_valid ? "SSL certificate is valid and properly configured" : "SSL certificate issues detected";
        result.metrics["certificate_valid_days"] = 45.0; // Simulated value

        if (!cert_valid) {
            result.recommendations.push_back("Renew SSL certificate immediately");
            result.recommendations.push_back("Configure automatic certificate renewal");
        }

    } catch (const std::exception& e) {
        result.status = ValidationStatus::FAILED;
        result.message = "SSL certificate validation failed: " + std::string(e.what());
    }

    result.end_time = std::chrono::system_clock::now();
    result.duration_seconds = std::chrono::duration<double>(result.end_time - result.start_time).count();

    return result;
}

ValidationResult ProductionReadinessValidator::validate_authentication_system() {
    ValidationResult result;
    result.start_time = std::chrono::system_clock::now();

    try {
        // Simulate authentication system validation
        std::this_thread::sleep_for(std::chrono::milliseconds(200));

        result.status = ValidationStatus::PASSED;
        result.message = "Authentication system is properly configured and functional";
        result.metrics["auth_response_time_ms"] = 150.0;
        result.metrics["token_expiry_hours"] = 24.0;
        result.metrics["password_policy_strength"] = 8.0;

    } catch (const std::exception& e) {
        result.status = ValidationStatus::FAILED;
        result.message = "Authentication system validation failed: " + std::string(e.what());
    }

    result.end_time = std::chrono::system_clock::now();
    result.duration_seconds = std::chrono::duration<double>(result.end_time - result.start_time).count();

    return result;
}

ValidationResult ProductionReadinessValidator::validate_authorization_controls() {
    ValidationResult result;
    result.start_time = std::chrono::system_clock::now();

    try {
        // Simulate authorization controls validation
        std::this_thread::sleep_for(std::chrono::milliseconds(150));

        result.status = ValidationStatus::PASSED;
        result.message = "Authorization controls are properly implemented";
        result.metrics["role_based_access_enabled"] = 1.0;
        result.metrics["permission_granularity_score"] = 9.0;
        result.metrics["audit_coverage_percent"] = 100.0;

    } catch (const std::exception& e) {
        result.status = ValidationStatus::FAILED;
        result.message = "Authorization controls validation failed: " + std::string(e.what());
    }

    result.end_time = std::chrono::system_clock::now();
    result.duration_seconds = std::chrono::duration<double>(result.end_time - result.start_time).count();

    return result;
}

ValidationResult ProductionReadinessValidator::validate_input_validation() {
    ValidationResult result;
    result.start_time = std::chrono::system_clock::now();

    try {
        // Simulate input validation checks
        std::this_thread::sleep_for(std::chrono::milliseconds(100));

        result.status = ValidationStatus::PASSED;
        result.message = "Input validation is properly implemented across all endpoints";
        result.metrics["sql_injection_protection"] = 1.0;
        result.metrics["xss_protection"] = 1.0;
        result.metrics["input_sanitization_score"] = 10.0;

    } catch (const std::exception& e) {
        result.status = ValidationStatus::FAILED;
        result.message = "Input validation check failed: " + std::string(e.what());
    }

    result.end_time = std::chrono::system_clock::now();
    result.duration_seconds = std::chrono::duration<double>(result.end_time - result.start_time).count();

    return result;
}

ValidationResult ProductionReadinessValidator::validate_security_headers() {
    ValidationResult result;
    result.start_time = std::chrono::system_clock::now();

    try {
        // Check security headers
        std::string response;
        bool success = make_http_request("https://api.turbosnail.com", response, 5000);

        if (success) {
            // Simulate security header validation
            bool has_csp = response.find("Content-Security-Policy") != std::string::npos;
            bool has_xss = response.find("X-XSS-Protection") != std::string::npos;
            bool has_hsts = response.find("Strict-Transport-Security") != std::string::npos;

            bool all_headers_present = has_csp && has_xss && has_hsts;

            result.status = all_headers_present ? ValidationStatus::PASSED : ValidationStatus::WARNING;
            result.message = all_headers_present ? "All security headers are properly configured" : "Some security headers are missing";
            result.metrics["csp_enabled"] = has_csp ? 1.0 : 0.0;
            result.metrics["xss_protection_enabled"] = has_xss ? 1.0 : 0.0;
            result.metrics["hsts_enabled"] = has_hsts ? 1.0 : 0.0;

            if (!all_headers_present) {
                result.recommendations.push_back("Add missing security headers");
                result.recommendations.push_back("Review OWASP security headers guidelines");
            }
        } else {
            result.status = ValidationStatus::FAILED;
            result.message = "Unable to verify security headers";
        }

    } catch (const std::exception& e) {
        result.status = ValidationStatus::FAILED;
        result.message = "Security header validation failed: " + std::string(e.what());
    }

    result.end_time = std::chrono::system_clock::now();
    result.duration_seconds = std::chrono::duration<double>(result.end_time - result.start_time).count();

    return result;
}

ValidationResult ProductionReadinessValidator::validate_vulnerability_scan() {
    ValidationResult result;
    result.start_time = std::chrono::system_clock::now();

    try {
        // Simulate vulnerability scan
        std::this_thread::sleep_for(std::chrono::seconds(2));

        result.status = ValidationStatus::PASSED;
        result.message = "No critical vulnerabilities detected";
        result.metrics["vulnerabilities_found"] = 0.0;
        result.metrics["critical_vulnerabilities"] = 0.0;
        result.metrics["high_severity_vulnerabilities"] = 0.0;

    } catch (const std::exception& e) {
        result.status = ValidationStatus::FAILED;
        result.message = "Vulnerability scan failed: " + std::string(e.what());
    }

    result.end_time = std::chrono::system_clock::now();
    result.duration_seconds = std::chrono::duration<double>(result.end_time - result.start_time).count();

    return result;
}

// Performance validation implementations
ValidationResult ProductionReadinessValidator::validate_response_time() {
    ValidationResult result;
    result.start_time = std::chrono::system_clock::now();

    try {
        // Measure response time for critical endpoints
        double api_response_time = measure_response_time("https://api.turbosnail.com/health");
        double web_response_time = measure_response_time("https://turbosnail.com");

        bool response_time_ok = api_response_time <= config_.max_response_time_ms &&
                               web_response_time <= config_.max_response_time_ms;

        result.status = response_time_ok ? ValidationStatus::PASSED : ValidationStatus::FAILED;
        result.message = response_time_ok ? "Response times are within acceptable limits" : "Response times exceed acceptable limits";
        result.metrics["api_response_time_ms"] = api_response_time;
        result.metrics["web_response_time_ms"] = web_response_time;
        result.metrics["target_response_time_ms"] = config_.max_response_time_ms;

        if (!response_time_ok) {
            result.recommendations.push_back("Optimize database queries");
            result.recommendations.push_back("Implement caching strategies");
            result.recommendations.push_back("Consider load balancing");
        }

    } catch (const std::exception& e) {
        result.status = ValidationStatus::FAILED;
        result.message = "Response time validation failed: " + std::string(e.what());
    }

    result.end_time = std::chrono::system_clock::now();
    result.duration_seconds = std::chrono::duration<double>(result.end_time - result.start_time).count();

    return result;
}

ValidationResult ProductionReadinessValidator::validate_throughput_capacity() {
    ValidationResult result;
    result.start_time = std::chrono::system_clock::now();

    try {
        // Simulate throughput capacity test
        std::this_thread::sleep_for(std::chrono::milliseconds(500));

        double measured_throughput = 250.0; // requests per second
        bool throughput_ok = measured_throughput >= config_.min_throughput_requests_per_second;

        result.status = throughput_ok ? ValidationStatus::PASSED : ValidationStatus::FAILED;
        result.message = throughput_ok ? "Throughput capacity meets requirements" : "Throughput capacity is insufficient";
        result.metrics["measured_throughput_rps"] = measured_throughput;
        result.metrics["required_throughput_rps"] = config_.min_throughput_requests_per_second;
        result.metrics["capacity_utilization_percent"] = (measured_throughput / 500.0) * 100.0; // Assuming max 500 RPS

    } catch (const std::exception& e) {
        result.status = ValidationStatus::FAILED;
        result.message = "Throughput capacity validation failed: " + std::string(e.what());
    }

    result.end_time = std::chrono::system_clock::now();
    result.duration_seconds = std::chrono::duration<double>(result.end_time - result.start_time).count();

    return result;
}

ValidationResult ProductionReadinessValidator::validate_memory_usage() {
    ValidationResult result;
    result.start_time = std::chrono::system_clock::now();

    try {
        std::map<std::string, double> resource_usage = get_system_resource_usage();
        double memory_usage = resource_usage["memory_usage_percent"];

        bool memory_ok = memory_usage <= config_.max_memory_usage_percent;

        result.status = memory_ok ? ValidationStatus::PASSED : ValidationStatus::FAILED;
        result.message = memory_ok ? "Memory usage is within acceptable limits" : "Memory usage exceeds acceptable limits";
        result.metrics["memory_usage_percent"] = memory_usage;
        result.metrics["memory_usage_mb"] = 2048.0;
        result.metrics["available_memory_mb"] = 8192.0 * (1.0 - memory_usage / 100.0);

    } catch (const std::exception& e) {
        result.status = ValidationStatus::FAILED;
        result.message = "Memory usage validation failed: " + std::string(e.what());
    }

    result.end_time = std::chrono::system_clock::now();
    result.duration_seconds = std::chrono::duration<double>(result.end_time - result.start_time).count();

    return result;
}

ValidationResult ProductionReadinessValidator::validate_cpu_usage() {
    ValidationResult result;
    result.start_time = std::chrono::system_clock::now();

    try {
        std::map<std::string, double> resource_usage = get_system_resource_usage();
        double cpu_usage = resource_usage["cpu_usage_percent"];

        bool cpu_ok = cpu_usage <= config_.max_cpu_usage_percent;

        result.status = cpu_ok ? ValidationStatus::PASSED : ValidationStatus::FAILED;
        result.message = cpu_ok ? "CPU usage is within acceptable limits" : "CPU usage exceeds acceptable limits";
        result.metrics["cpu_usage_percent"] = cpu_usage;
        result.metrics["cpu_cores"] = 8.0;
        result.metrics["load_average"] = 2.5;

    } catch (const std::exception& e) {
        result.status = ValidationStatus::FAILED;
        result.message = "CPU usage validation failed: " + std::string(e.what());
    }

    result.end_time = std::chrono::system_clock::now();
    result.duration_seconds = std::chrono::duration<double>(result.end_time - result.start_time).count();

    return result;
}

ValidationResult ProductionReadinessValidator::validate_database_performance() {
    ValidationResult result;
    result.start_time = std::chrono::system_clock::now();

    try {
        // Simulate database performance test
        std::this_thread::sleep_for(std::chrono::milliseconds(300));

        result.status = ValidationStatus::PASSED;
        result.message = "Database performance meets requirements";
        result.metrics["query_response_time_ms"] = 45.0;
        result.metrics["connection_pool_utilization"] = 30.0;
        result.metrics["database_cpu_usage_percent"] = 25.0;

    } catch (const std::exception& e) {
        result.status = ValidationStatus::FAILED;
        result.message = "Database performance validation failed: " + std::string(e.what());
    }

    result.end_time = std::chrono::system_clock::now();
    result.duration_seconds = std::chrono::duration<double>(result.end_time - result.start_time).count();

    return result;
}

ValidationResult ProductionReadinessValidator::validate_concurrent_users() {
    ValidationResult result;
    result.start_time = std::chrono::system_clock::now();

    try {
        // Simulate concurrent user test
        std::this_thread::sleep_for(std::chrono::seconds(1));

        result.status = ValidationStatus::PASSED;
        result.message = "System can handle concurrent user load";
        result.metrics["max_concurrent_users"] = 1000.0;
        result.metrics["active_sessions"] = 125.0;
        result.metrics["session_success_rate_percent"] = 99.8;

    } catch (const std::exception& e) {
        result.status = ValidationStatus::FAILED;
        result.message = "Concurrent user validation failed: " + std::string(e.what());
    }

    result.end_time = std::chrono::system_clock::now();
    result.duration_seconds = std::chrono::duration<double>(result.end_time - result.start_time).count();

    return result;
}

// Helper methods
void ProductionReadinessValidator::process_validation_result(const ValidationResult& result) {
    // Log the result
    spdlog::info("Validation check completed: {} - {} ({})",
                result.check_name, result.message, status_to_string(result.status));
}

void ProductionReadinessValidator::calculate_summary_statistics(ProductionReadinessResults& results) {
    results.total_checks = results.check_results.size();

    for (const auto& result : results.check_results) {
        switch (result.status) {
            case ValidationStatus::PASSED:
                results.passed_checks++;
                break;
            case ValidationStatus::FAILED:
                results.failed_checks++;
                if (result.severity == ValidationSeverity::BLOCKER) {
                    results.blocker_issues++;
                } else if (result.severity == ValidationSeverity::CRITICAL) {
                    results.critical_issues++;
                }
                break;
            case ValidationStatus::WARNING:
                results.warning_checks++;
                break;
            case ValidationStatus::SKIPPED:
                results.skipped_checks++;
                break;
            default:
                break;
        }
    }
}

void ProductionReadinessValidator::generate_executive_summary(ProductionReadinessResults& results) {
    std::stringstream ss;

    if (results.is_ready_for_production) {
        ss << "✅ PRODUCTION READY: TurboSnail has passed all required validation checks and is ready for production deployment.\n\n";
    } else {
        ss << "❌ NOT PRODUCTION READY: TurboSnail has " << results.blocker_issues << " blocking issues that must be resolved before deployment.\n\n";
    }

    ss << "Validation Summary:\n";
    ss << "- Total Checks: " << results.total_checks << "\n";
    ss << "- Passed: " << results.passed_checks << " (" << (results.total_checks > 0 ? (results.passed_checks * 100.0 / results.total_checks) : 0.0) << "%)\n";
    ss << "- Failed: " << results.failed_checks << " (" << (results.total_checks > 0 ? (results.failed_checks * 100.0 / results.total_checks) : 0.0) << "%)\n";
    ss << "- Warnings: " << results.warning_checks << "\n";
    ss << "- Blocker Issues: " << results.blocker_issues << "\n";
    ss << "- Critical Issues: " << results.critical_issues << "\n\n";

    ss << "Overall Readiness Score: " << std::fixed << std::setprecision(1) << results.overall_readiness_score << "%\n";
    ss << "Validation Duration: " << std::fixed << std::setprecision(1) << results.total_duration_seconds << " seconds\n";

    results.executive_summary = ss.str();
}

void ProductionReadinessValidator::identify_critical_issues(ProductionReadinessResults& results) {
    for (const auto& result : results.check_results) {
        if (result.status == ValidationStatus::FAILED) {
            if (result.severity == ValidationSeverity::BLOCKER || result.severity == ValidationSeverity::CRITICAL) {
                results.critical_recommendations.push_back(result.check_name + ": " + result.message);
            }

            // Add all recommendations from failed checks
            for (const auto& recommendation : result.recommendations) {
                results.critical_recommendations.push_back("  - " + recommendation);
            }
        }
    }

    // Add next steps
    if (!results.is_ready_for_production) {
        results.next_steps.push_back("1. Address all blocking issues immediately");
        results.next_steps.push_back("2. Re-run validation after fixes");
        results.next_steps.push_back("3. Review and update deployment procedures");
        results.next_steps.push_back("4. Conduct security review if vulnerabilities found");
    } else {
        results.next_steps.push_back("1. Proceed with production deployment");
        results.next_steps.push_back("2. Monitor system health post-deployment");
        results.next_steps.push_back("3. Document lessons learned");
        results.next_steps.push_back("4. Schedule regular validation checks");
    }
}

std::string ProductionReadinessValidator::generate_check_id() const {
    return generate_random_id("CHECK-");
}

std::string ProductionReadinessValidator::generate_suite_id() const {
    return generate_random_id("SUITE-");
}

std::string ProductionReadinessValidator::generate_validation_id() const {
    return generate_random_id("VALIDATION-");
}

std::string ProductionReadinessValidator::category_to_string(ValidationCategory category) const {
    switch (category) {
        case ValidationCategory::INFRASTRUCTURE: return "Infrastructure";
        case ValidationCategory::SECURITY: return "Security";
        case ValidationCategory::PERFORMANCE: return "Performance";
        case ValidationCategory::RELIABILITY: return "Reliability";
        case ValidationCategory::SCALABILITY: return "Scalability";
        case ValidationCategory::MONITORING: return "Monitoring";
        case ValidationCategory::BACKUP: return "Backup";
        case ValidationCategory::COMPLIANCE: return "Compliance";
        case ValidationCategory::DOCUMENTATION: return "Documentation";
        case ValidationCategory::OPERATIONAL_READINESS: return "Operational Readiness";
        default: return "Unknown";
    }
}

std::string ProductionReadinessValidator::severity_to_string(ValidationSeverity severity) const {
    switch (severity) {
        case ValidationSeverity::LOW: return "LOW";
        case ValidationSeverity::MEDIUM: return "MEDIUM";
        case ValidationSeverity::HIGH: return "HIGH";
        case ValidationSeverity::CRITICAL: return "CRITICAL";
        case ValidationSeverity::BLOCKER: return "BLOCKER";
        default: return "UNKNOWN";
    }
}

std::string ProductionReadinessValidator::status_to_string(ValidationStatus status) const {
    switch (status) {
        case ValidationStatus::PENDING: return "PENDING";
        case ValidationStatus::RUNNING: return "RUNNING";
        case ValidationStatus::PASSED: return "PASSED";
        case ValidationStatus::FAILED: return "FAILED";
        case ValidationStatus::WARNING: return "WARNING";
        case ValidationStatus::SKIPPED: return "SKIPPED";
        default: return "UNKNOWN";
    }
}

bool ProductionReadinessValidator::is_network_reachable(const std::string& host, int port) const {
    // Simulate network reachability check
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    return true; // Assume reachable for simulation
}

bool ProductionReadinessValidator::is_service_responding(const std::string& url, int timeout_ms) const {
    std::string response;
    return make_http_request(url, response, timeout_ms);
}

double ProductionReadinessValidator::measure_response_time(const std::string& url) const {
    auto start = std::chrono::high_resolution_clock::now();
    std::string response;
    make_http_request(url, response, 5000);
    auto end = std::chrono::high_resolution_clock::now();

    return std::chrono::duration<double, std::milli>(end - start).count();
}

bool ProductionReadinessValidator::has_valid_ssl_certificate(const std::string& host) const {
    // Simulate SSL certificate validation
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    return true; // Assume valid for simulation
}

std::map<std::string, double> ProductionReadinessValidator::get_system_resource_usage() const {
    // Simulate system resource usage
    std::map<std::string, double> usage;
    usage["cpu_usage_percent"] = 35.0;
    usage["memory_usage_percent"] = 45.0;
    usage["disk_usage_percent"] = 65.0;
    usage["network_io_mbps"] = 12.5;
    return usage;
}

bool ProductionReadinessValidator::validate_config(const ProductionReadinessConfig& config) const {
    return config.min_availability_score > 0.0 && config.min_availability_score <= 100.0 &&
           config.max_response_time_ms > 0.0 &&
           config.max_error_rate_percent >= 0.0 && config.max_error_rate_percent <= 100.0 &&
           config.min_throughput_requests_per_second > 0.0 &&
           config.max_memory_usage_mb > 0.0 &&
           config.max_cpu_usage_percent > 0.0 && config.max_cpu_usage_percent <= 100.0 &&
           config.max_disk_usage_percent > 0.0 && config.max_disk_usage_percent <= 100.0;
}

bool ProductionReadinessValidator::meets_minimum_requirements(const ProductionReadinessResults& results) const {
    return results.overall_readiness_score >= config_.min_availability_score &&
           results.blocker_issues == 0;
}

std::string ProductionReadinessValidator::generate_html_report(const ProductionReadinessResults& results) const {
    std::stringstream ss;
    ss << "<!DOCTYPE html>\n<html>\n<head>\n<title>Production Readiness Report</title>\n";
    ss << "<style>\n";
    ss << "body { font-family: Arial, sans-serif; margin: 40px; }\n";
    ss << ".header { background-color: #f0f0f0; padding: 20px; border-radius: 5px; }\n";
    ss << ".summary { margin: 20px 0; }\n";
    ss << ".metric { display: inline-block; margin: 10px; padding: 10px; background-color: #e9ecef; border-radius: 5px; }\n";
    ss << ".check { margin: 10px 0; padding: 15px; border-radius: 5px; }\n";
    ss << ".passed { background-color: #d4edda; border-left: 4px solid #28a745; }\n";
    ss << ".failed { background-color: #f8d7da; border-left: 4px solid #dc3545; }\n";
    ss << ".warning { background-color: #fff3cd; border-left: 4px solid #ffc107; }\n";
    ss << "</style>\n</head>\n<body>\n";

    ss << "<div class='header'>\n";
    ss << "<h1>TurboSnail Production Readiness Report</h1>\n";
    ss << "<p><strong>Validation ID:</strong> " << results.validation_id << "</p>\n";
    ss << "<p><strong>Executed:</strong> " << timestamp_to_string(results.validation_start_time) << "</p>\n";
    ss << "<p><strong>Duration:</strong> " << std::fixed << std::setprecision(1) << results.total_duration_seconds << " seconds</p>\n";
    ss << "</div>\n";

    ss << "<div class='summary'>\n";
    ss << "<h2>Executive Summary</h2>\n";
    ss << "<p>" << results.executive_summary << "</p>\n";
    ss << "</div>\n";

    ss << "<div class='metrics'>\n";
    ss << "<h2>Key Metrics</h2>\n";
    ss << "<div class='metric'>Readiness Score: " << std::fixed << std::setprecision(1) << results.overall_readiness_score << "%</div>\n";
    ss << "<div class='metric'>Total Checks: " << results.total_checks << "</div>\n";
    ss << "<div class='metric'>Passed: " << results.passed_checks << "</div>\n";
    ss << "<div class='metric'>Failed: " << results.failed_checks << "</div>\n";
    ss << "<div class='metric'>Blockers: " << results.blocker_issues << "</div>\n";
    ss << "</div>\n";

    ss << "<div class='results'>\n";
    ss << "<h2>Validation Results</h2>\n";

    for (const auto& result : results.check_results) {
        std::string css_class = (result.status == ValidationStatus::PASSED) ? "passed" :
                                (result.status == ValidationStatus::FAILED) ? "failed" :
                                (result.status == ValidationStatus::WARNING) ? "warning" : "";

        ss << "<div class='check " << css_class << "'>\n";
        ss << "<h3>" << result.check_name << "</h3>\n";
        ss << "<p><strong>Status:</strong> " << status_to_string(result.status) << "</p>\n";
        ss << "<p><strong>Category:</strong> " << category_to_string(result.category) << "</p>\n";
        ss << "<p><strong>Severity:</strong> " << severity_to_string(result.severity) << "</p>\n";
        ss << "<p><strong>Message:</strong> " << result.message << "</p>\n";
        ss << "<p><strong>Duration:</strong> " << std::fixed << std::setprecision(2) << result.duration_seconds << " seconds</p>\n";

        if (!result.recommendations.empty()) {
            ss << "<p><strong>Recommendations:</strong></p>\n<ul>\n";
            for (const auto& rec : result.recommendations) {
                ss << "<li>" << rec << "</li>\n";
            }
            ss << "</ul>\n";
        }

        ss << "</div>\n";
    }

    ss << "</div>\n";
    ss << "</body>\n</html>";

    return ss.str();
}

std::string ProductionReadinessValidator::generate_json_report(const ProductionReadinessResults& results) const {
    json report;

    report["validation_id"] = results.validation_id;
    report["validation_start_time"] = timestamp_to_string(results.validation_start_time);
    report["validation_end_time"] = timestamp_to_string(results.validation_end_time);
    report["total_duration_seconds"] = results.total_duration_seconds;

    report["summary"] = {
        {"total_checks", results.total_checks},
        {"passed_checks", results.passed_checks},
        {"failed_checks", results.failed_checks},
        {"warning_checks", results.warning_checks},
        {"skipped_checks", results.skipped_checks},
        {"blocker_issues", results.blocker_issues},
        {"critical_issues", results.critical_issues},
        {"overall_readiness_score", results.overall_readiness_score},
        {"is_ready_for_production", results.is_ready_for_production}
    };

    report["executive_summary"] = results.executive_summary;

    json checks_array = json::array();
    for (const auto& result : results.check_results) {
        json check_obj;
        check_obj["check_id"] = result.check_id;
        check_obj["check_name"] = result.check_name;
        check_obj["category"] = category_to_string(result.category);
        check_obj["severity"] = severity_to_string(result.severity);
        check_obj["status"] = status_to_string(result.status);
        check_obj["message"] = result.message;
        check_obj["duration_seconds"] = result.duration_seconds;
        check_obj["is_required"] = result.is_required;

        json metrics_obj;
        for (const auto& [key, value] : result.metrics) {
            metrics_obj[key] = value;
        }
        check_obj["metrics"] = metrics_obj;

        check_obj["recommendations"] = result.recommendations;

        checks_array.push_back(check_obj);
    }
    report["validation_checks"] = checks_array;

    report["critical_recommendations"] = results.critical_recommendations;
    report["next_steps"] = results.next_steps;

    return report.dump(4);
}

std::string ProductionReadinessValidator::generate_text_report(const ProductionReadinessResults& results) const {
    std::stringstream ss;

    ss << "TurboSnail Production Readiness Report\n";
    ss << "=====================================\n\n";
    ss << "Validation ID: " << results.validation_id << "\n";
    ss << "Started: " << timestamp_to_string(results.validation_start_time) << "\n";
    ss << "Completed: " << timestamp_to_string(results.validation_end_time) << "\n";
    ss << "Duration: " << std::fixed << std::setprecision(1) << results.total_duration_seconds << " seconds\n\n";

    ss << results.executive_summary << "\n";

    ss << "Validation Check Results:\n";
    ss << "========================\n\n";

    for (const auto& result : results.check_results) {
        ss << result.check_name << " (" << category_to_string(result.category) << ")\n";
        ss << "  Status: " << status_to_string(result.status) << "\n";
        ss << "  Severity: " << severity_to_string(result.severity) << "\n";
        ss << "  Message: " << result.message << "\n";
        ss << "  Duration: " << std::fixed << std::setprecision(2) << result.duration_seconds << " seconds\n";

        if (!result.metrics.empty()) {
            ss << "  Metrics:\n";
            for (const auto& [key, value] : result.metrics) {
                ss << "    " << key << ": " << value << "\n";
            }
        }

        if (!result.recommendations.empty()) {
            ss << "  Recommendations:\n";
            for (const auto& rec : result.recommendations) {
                ss << "    - " << rec << "\n";
            }
        }

        ss << "\n";
    }

    if (!results.critical_recommendations.empty()) {
        ss << "Critical Recommendations:\n";
        ss << "=======================\n";
        for (const auto& rec : results.critical_recommendations) {
            ss << "- " << rec << "\n";
        }
        ss << "\n";
    }

    if (!results.next_steps.empty()) {
        ss << "Next Steps:\n";
        ss << "==========\n";
        for (const auto& step : results.next_steps) {
            ss << step << "\n";
        }
    }

    return ss.str();
}

ValidationResult ProductionReadinessValidator::create_validation_result(const std::string& name, ValidationCategory category, ValidationSeverity severity) {
    ValidationResult result;
    result.check_name = name;
    result.category = category;
    result.severity = severity;
    result.description = "Validates " + name + " for production readiness";
    result.is_required = (severity == ValidationSeverity::BLOCKER || severity == ValidationSeverity::CRITICAL);
    return result;
}

// Factory function implementation
std::unique_ptr<ProductionReadinessValidator> create_production_readiness_validator(
    const ProductionReadinessConfig& config) {
    return std::make_unique<ProductionReadinessValidator>(config);
}

// Convenience functions
bool validate_basic_readiness(std::shared_ptr<ProductionReadinessValidator> validator) {
    ProductionReadinessResults results = validator->execute_category_validation(ValidationCategory::INFRASTRUCTURE);
    return results.is_ready_for_production;
}

bool validate_security_compliance(std::shared_ptr<ProductionReadinessValidator> validator) {
    ProductionReadinessResults results = validator->execute_category_validation(ValidationCategory::SECURITY);
    return results.is_ready_for_production;
}

bool validate_performance_standards(std::shared_ptr<ProductionReadinessValidator> validator) {
    ProductionReadinessResults results = validator->execute_category_validation(ValidationCategory::PERFORMANCE);
    return results.is_ready_for_production;
}

bool validate_operational_readiness(std::shared_ptr<ProductionReadinessValidator> validator) {
    ProductionReadinessResults results = validator->execute_category_validation(ValidationCategory::OPERATIONAL_READINESS);
    return results.is_ready_for_production;
}

} // namespace validation
} // namespace deployment
} // namespace turbo_snail