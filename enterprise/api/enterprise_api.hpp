#pragma once

#include "../enterprise_core.hpp"
#include <string>
#include <vector>
#include <map>
#include <memory>
#include <functional>
#include <httplib.h>

namespace turbo_snail {
namespace enterprise {

// API versioning
enum class ApiVersion {
    V1,
    V2,
    V3,
    LATEST
};

// API endpoint categories
enum class ApiCategory {
    USER_MANAGEMENT,
    SECURITY,
    COMPLIANCE,
    INTEGRATION,
    ANALYTICS,
    ADMINISTRATION,
    SYSTEM,
    UTILITIES
};

// HTTP methods
enum class HttpMethod {
    GET,
    POST,
    PUT,
    DELETE,
    PATCH,
    HEAD,
    OPTIONS
};

// API response status
enum class ApiStatus {
    SUCCESS,
    ERROR,
    UNAUTHORIZED,
    FORBIDDEN,
    NOT_FOUND,
    VALIDATION_ERROR,
    RATE_LIMITED,
    SERVER_ERROR,
    SERVICE_UNAVAILABLE
};

// API rate limiting
struct ApiRateLimit {
    int requests_per_minute;
    int requests_per_hour;
    int requests_per_day;
    std::chrono::system_clock::time_point reset_time;
};

// API documentation
struct ApiDocumentation {
    std::string endpoint;
    HttpMethod method;
    std::string description;
    std::vector<std::string> parameters;
    std::vector<std::string> response_codes;
    std::string example_request;
    std::string example_response;
    std::vector<std::string> authentication_required;
};

// API key
struct ApiKey {
    std::string key_id;
    std::string key_value;
    std::string description;
    std::vector<std::string> permissions;
    std::vector<std::string> allowed_ips;
    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point expires_at;
    bool is_active = true;
    std::string created_by;
    int usage_count = 0;
};

// API response
struct ApiResponse {
    ApiStatus status;
    int http_code;
    std::string message;
    json data;
    std::map<std::string, std::string> metadata;
    std::string request_id;
    std::chrono::system_clock::time_point timestamp;
};

// API middleware
class ApiMiddleware {
public:
    virtual ~ApiMiddleware() = default;
    virtual bool process_request(const httplib::Request& req, httplib::Response& res) = 0;
    virtual bool process_response(const httplib::Request& req, httplib::Response& res) = 0;
};

// Authentication middleware
class AuthenticationMiddleware : public ApiMiddleware {
public:
    bool process_request(const httplib::Request& req, httplib::Response& res) override;
    bool process_response(const httplib::Request& req, httplib::Response& res) override;
};

// Rate limiting middleware
class RateLimitMiddleware : public ApiMiddleware {
public:
    bool process_request(const httplib::Request& req, httplib::Response& res) override;
    bool process_response(const httplib::Request& req, httplib::Response& res) override;
};

// CORS middleware
class CORSMiddleware : public ApiMiddleware {
public:
    bool process_request(const httplib::Request& req, httplib::Response& res) override;
    bool process_response(const httplib::Request& req, httplib::Response& res) override;
};

// Logging middleware
class LoggingMiddleware : public ApiMiddleware {
public:
    bool process_request(const httplib::Request& req, httplib::Response& res) override;
    bool process_response(const httplib::Request& req, httplib::Response& res) override;
};

// Enterprise API interface
class EnterpriseAPI {
public:
    virtual ~EnterpriseAPI() = default;

    // Initialization
    virtual bool initialize(const EnterpriseConfig& config) = 0;
    virtual void shutdown() = 0;
    virtual bool start_server(int port) = 0;
    virtual void stop_server() = 0;

    // API key management
    virtual std::string generate_api_key(const std::string& description,
                                        const std::vector<std::string>& permissions = {},
                                        const std::vector<std::string>& allowed_ips = {}) = 0;
    virtual bool revoke_api_key(const std::string& key_id) = 0;
    virtual std::vector<ApiKey> get_api_keys() const = 0;
    virtual bool validate_api_key(const std::string& key_value) const = 0;

    // Rate limiting
    virtual bool set_rate_limits(const std::string& key_id, const ApiRateLimit& limits) = 0;
    virtual bool check_rate_limit(const std::string& key_id) const = 0;
    virtual std::map<std::string, int> get_rate_limit_status(const std::string& key_id) const = 0;

    // Endpoint registration
    virtual bool register_endpoint(const std::string& path,
                                 HttpMethod method,
                                 std::function<void(const httplib::Request&, httplib::Response&)> handler,
                                 const std::vector<std::string>& required_permissions = {}) = 0;
    virtual bool unregister_endpoint(const std::string& path, HttpMethod method) = 0;
    virtual std::vector<ApiDocumentation> get_api_documentation() const = 0;

    // Middleware management
    virtual bool add_middleware(std::unique_ptr<ApiMiddleware> middleware) = 0;
    virtual bool remove_middleware(const std::string& middleware_name) = 0;
    virtual std::vector<std::string> get_active_middleware() const = 0;

    // API health check
    virtual bool is_healthy() const = 0;
    virtual std::map<std::string, std::string> get_health_status() const = 0;

    // OpenAPI/Swagger generation
    virtual std::string generate_openapi_specification() const = 0;
    virtual bool serve_swagger_ui(const std::string& path) = 0;

    // API versioning
    virtual bool set_api_version(ApiVersion version) = 0;
    virtual ApiVersion get_current_version() const = 0;
    virtual std::vector<ApiVersion> get_supported_versions() const = 0;

    // WebSocket support
    virtual bool enable_websocket_support(const std::string& path) = 0;
    virtual bool broadcast_websocket_message(const std::string& channel, const std::string& message) = 0;

    // API analytics
    virtual std::map<std::string, int> get_api_usage_statistics() const = 0;
    virtual std::map<std::string, double> get_api_performance_metrics() const = 0;
    virtual std::vector<std::map<std::string, std::string>> get_api_error_logs(int limit = 100) const = 0;

    // Security features
    virtual bool enable_api_security(const std::map<std::string, std::string>& security_config) = 0;
    virtual bool perform_security_scan() = 0;
    virtual std::vector<std::map<std::string, std::string>> get_security_audit_logs() const = 0;

    // Configuration management
    virtual bool update_api_config(const std::map<std::string, std::string>& config) = 0;
    virtual std::map<std::string, std::string> get_api_config() const = 0;
    virtual bool reload_api_config() = 0;

    // User Management APIs
    virtual void register_user_management_endpoints() = 0;
    virtual void register_security_management_endpoints() = 0;
    virtual void register_compliance_management_endpoints() = 0;
    virtual void register_integration_management_endpoints() = 0;
    virtual void register_analytics_management_endpoints() = 0;
    virtual void register_administration_endpoints() = 0;

    // Utility endpoints
    virtual void register_utility_endpoints() = 0;
    virtual void register_health_check_endpoints() = 0;
    virtual void register_documentation_endpoints() = 0;

    // Custom endpoints
    virtual bool register_custom_endpoint(const std::string& path,
                                        HttpMethod method,
                                        std::function<void(const httplib::Request&, httplib::Response&)> handler,
                                        const ApiDocumentation& documentation) = 0;

    // API gateway features
    virtual bool enable_api_gateway(const std::map<std::string, std::string>& gateway_config) = 0;
    virtual bool configure_load_balancer(const std::vector<std::string>& backend_servers) = 0;
    virtual bool enable_caching(const std::map<std::string, std::string>& cache_config) = 0;

    // Monitoring and alerting
    virtual bool setup_api_monitoring(const std::map<std::string, std::string>& monitoring_config) = 0;
    virtual bool configure_alerts(const std::map<std::string, std::string>& alert_config) = 0;
    virtual std::vector<std::map<std::string, std::string>> get_api_alerts() const = 0;

    // API testing
    virtual bool run_api_tests(const std::string& test_suite) = 0;
    virtual std::map<std::string, bool> get_api_test_results() const = 0;
    virtual bool generate_api_test_report(const std::string& output_path) const = 0;

    // Performance optimization
    virtual bool optimize_api_performance() = 0;
    virtual bool enable_compression(const std::string& compression_type = "gzip") = 0;
    virtual bool configure_response_caching(const std::map<std::string, std::string>& cache_config) = 0;

    // API marketplace/integration
    virtual bool publish_to_api_marketplace(const std::string& marketplace_config) = 0;
    virtual std::vector<std::map<std::string, std::string>> get_api_subscribers() const = 0;
    virtual bool manage_api_subscriptions(const std::map<std::string, std::string>& subscription_config) = 0;

    // Data export/import
    virtual bool export_api_data(const std::string& export_format, const std::string& output_path) const = 0;
    virtual bool import_api_data(const std::string& import_file) = 0;
    virtual std::string generate_api_data_backup() const = 0;
    virtual bool restore_api_data_from_backup(const std::string& backup_data) = 0;
};

// Enterprise API factory
std::unique_ptr<EnterpriseAPI> create_enterprise_api();

} // namespace enterprise
} // namespace turbo_snail