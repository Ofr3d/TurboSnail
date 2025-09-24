#pragma once

#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <chrono>
#include <map>
#include <set>
#include <mutex>
#include <atomic>
#include <thread>
#include <condition_variable>
#include <future>
#include <any>
#include <variant>

namespace turbo_snail {
namespace enterprise {

/**
 * Enterprise API Integration & Extensibility System
 * Provides RESTful APIs, authentication, webhooks, and integration capabilities
 */

// Authentication and Security
enum class AuthMethod {
    NONE,
    API_KEY,
    OAUTH2,
    JWT,
    BASIC_AUTH,
    BEARER_TOKEN,
    CUSTOM
};

enum class Permission {
    READ,
    WRITE,
    DELETE,
    ADMIN,
    MANAGE_TENANTS,
    MANAGE_USERS,
    MANAGE_PRINTERS,
    MANAGE_JOBS,
    VIEW_ANALYTICS,
    MANAGE_API,
    WEBHOOK_CREATE,
    WEBHOOK_MANAGE,
    INTEGRATION_CREATE,
    INTEGRATION_MANAGE
};

struct AuthToken {
    std::string token;
    AuthMethod method = AuthMethod::API_KEY;
    std::string issued_to;
    std::chrono::system_clock::time_point issued_at;
    std::chrono::system_clock::time_point expires_at;
    std::vector<Permission> permissions;
    std::string scope;
    bool is_revoked = false;
    int usage_count = 0;
    int max_usage = -1; // -1 for unlimited
};

struct ApiKey {
    std::string key;
    std::string secret_hash;
    std::string name;
    std::string description;
    std::string owner_id;
    std::string tenant_id;
    std::vector<Permission> permissions;
    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point last_used;
    std::chrono::system_clock::time_point expires_at;
    bool is_active = true;
    std::string ip_whitelist;
    int rate_limit_per_minute = 60;
};

struct OAuth2Config {
    std::string client_id;
    std::string client_secret;
    std::string auth_url;
    std::string token_url;
    std::string callback_url;
    std::vector<std::string> scopes;
    std::string provider; // google, microsoft, github, etc.
    bool enabled = true;
};

// API Rate Limiting
struct RateLimit {
    int requests_per_minute = 60;
    int requests_per_hour = 1000;
    int requests_per_day = 10000;
    std::chrono::system_clock::time_point reset_time;
    int current_count = 0;
    std::string bucket_key;
};

// API Endpoints
struct ApiEndpoint {
    enum class Method {
        GET,
        POST,
        PUT,
        DELETE,
        PATCH,
        HEAD,
        OPTIONS
    };

    std::string path;
    Method method;
    std::string handler_name;
    std::vector<Permission> required_permissions;
    bool requires_auth = true;
    bool rate_limited = true;
    std::string description;
    std::map<std::string, std::string> parameters;
    std::map<std::string, std::string> response_schema;
};

// API Request/Response
struct ApiRequest {
    std::string request_id;
    std::string method;
    std::string path;
    std::map<std::string, std::string> headers;
    std::map<std::string, std::string> query_parameters;
    std::string body;
    std::string remote_ip;
    std::string user_agent;
    std::string auth_token;
    std::chrono::system_clock::time_point timestamp;
    std::string tenant_id;
    std::string user_id;
};

struct ApiResponse {
    enum class Status {
        OK,
        CREATED,
        ACCEPTED,
        BAD_REQUEST,
        UNAUTHORIZED,
        FORBIDDEN,
        NOT_FOUND,
        CONFLICT,
        UNPROCESSABLE_ENTITY,
        TOO_MANY_REQUESTS,
        INTERNAL_ERROR,
        SERVICE_UNAVAILABLE,
        GATEWAY_TIMEOUT
    };

    Status status = Status::OK;
    std::string body;
    std::map<std::string, std::string> headers;
    std::string request_id;
    std::chrono::system_clock::time_point timestamp;
    double processing_time_ms = 0.0;
    std::string error_message;
    int error_code = 0;
};

// Webhooks
struct Webhook {
    enum class Event {
        JOB_CREATED,
        JOB_STARTED,
        JOB_COMPLETED,
        JOB_FAILED,
        JOB_CANCELLED,
        PRINTER_REGISTERED,
        PRINTER_STATUS_CHANGED,
        PRINTER_ERROR,
        TENANT_CREATED,
        TENANT_UPDATED,
        USER_CREATED,
        USER_UPDATED,
        ANALYTICS_GENERATED,
        ALERT_TRIGGERED,
        CUSTOM
    };

    std::string webhook_id;
    std::string name;
    std::string description;
    std::string url;
    std::string secret;
    std::vector<Event> subscribed_events;
    bool active = true;
    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point last_triggered;
    int trigger_count = 0;
    int failure_count = 0;
    int max_retries = 3;
    std::string tenant_id;
    std::string created_by;
    std::map<std::string, std::string> headers;
    int timeout_seconds = 30;
};

struct WebhookPayload {
    Webhook::Event event;
    std::string event_id;
    std::chrono::system_clock::time_point timestamp;
    std::string tenant_id;
    std::string user_id;
    std::map<std::string, std::any> data;
    std::string source; // source system/service
};

// External Integrations
struct ExternalIntegration {
    enum class Type {
        WEBHOOK,
        REST_API,
        MQTT,
        EMAIL,
        SMS,
        SLACK,
        TEAMS,
        DISCORD,
        CUSTOM
    };

    std::string integration_id;
    std::string name;
    std::string description;
    Type type;
    std::string configuration; // JSON configuration
    std::string tenant_id;
    bool active = true;
    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point last_used;
    int success_count = 0;
    int failure_count = 0;
    std::string version;
    std::map<std::string, std::string> metadata;
};

// API Versioning
struct ApiVersion {
    std::string version;
    std::string path_prefix;
    bool deprecated = false;
    std::chrono::system_clock::time_point deprecated_at;
    std::string deprecated_message;
    std::chrono::system_clock::time_point end_of_life;
    std::vector<std::string> breaking_changes;
    bool is_stable = true;
};

// API Documentation
struct ApiDocumentation {
    std::string title;
    std::string description;
    std::string version;
    std::string base_url;
    std::vector<ApiEndpoint> endpoints;
    std::map<std::string, std::string> schemas;
    std::map<std::string, std::string> examples;
    std::vector<AuthToken> sample_tokens;
    std::string contact_email;
    std::string license;
};

class EnterpriseApiSystem {
public:
    EnterpriseApiSystem();
    ~EnterpriseApiSystem();

    // System initialization
    bool initialize();
    void shutdown();
    bool is_initialized() const;

    // Authentication and Authorization
    std::string generate_api_key(const ApiKey& config);
    bool validate_api_key(const std::string& key, const std::string& ip_address = "");
    bool revoke_api_key(const std::string& key);
    std::vector<ApiKey> get_api_keys(const std::string& tenant_id = "") const;
    bool update_api_key_permissions(const std::string& key, const std::vector<Permission>& permissions);

    std::string generate_jwt_token(const std::string& user_id, const std::vector<Permission>& permissions,
                                  const std::chrono::seconds& lifetime = std::chrono::hours(24));
    bool validate_jwt_token(const std::string& token, AuthToken& out_token);
    bool revoke_jwt_token(const std::string& token);

    // OAuth2 Integration
    bool configure_oauth2(const OAuth2Config& config);
    std::string get_oauth2_auth_url(const std::string& state = "");
    bool exchange_oauth2_code(const std::string& code, const std::string& state, AuthToken& out_token);
    bool refresh_oauth2_token(const std::string& refresh_token, AuthToken& out_token);

    // API Endpoint Management
    bool register_endpoint(const ApiEndpoint& endpoint);
    bool unregister_endpoint(const std::string& path, ApiEndpoint::Method method);
    std::vector<ApiEndpoint> get_endpoints() const;
    ApiEndpoint get_endpoint(const std::string& path, ApiEndpoint::Method method) const;

    // API Request Handling
    ApiResponse handle_request(const ApiRequest& request);
    bool validate_request(const ApiRequest& request, std::string& error_message);
    bool check_permissions(const std::string& user_id, const std::vector<Permission>& required_permissions);
    bool check_rate_limit(const std::string& key_or_ip, RateLimit& out_limit);

    // Webhook Management
    std::string create_webhook(const Webhook& config);
    bool update_webhook(const std::string& webhook_id, const Webhook& updates);
    bool delete_webhook(const std::string& webhook_id);
    std::vector<Webhook> get_webhooks(const std::string& tenant_id = "") const;
    bool trigger_webhook(const std::string& webhook_id, const WebhookPayload& payload);
    bool trigger_webhooks_by_event(Webhook::Event event, const WebhookPayload& payload);

    // External Integration Management
    std::string create_integration(const ExternalIntegration& config);
    bool update_integration(const std::string& integration_id, const ExternalIntegration& updates);
    bool delete_integration(const std::string& integration_id);
    std::vector<ExternalIntegration> get_integrations(const std::string& tenant_id = "") const;
    bool test_integration(const std::string& integration_id);

    // API Versioning
    bool add_api_version(const ApiVersion& version);
    bool deprecate_api_version(const std::string& version, const std::string& message);
    std::vector<ApiVersion> get_api_versions() const;
    bool is_version_supported(const std::string& version) const;

    // Rate Limiting
    void set_rate_limit(const std::string& key, const RateLimit& limit);
    RateLimit get_rate_limit(const std::string& key) const;
    void update_rate_limit_counter(const std::string& key);
    std::vector<std::string> get_rate_limited_clients() const;

    // API Documentation
    ApiDocumentation generate_documentation() const;
    bool export_documentation(const std::string& filepath, const std::string& format = "json");
    bool generate_openapi_spec(const std::string& filepath) const;

    // API Analytics
    std::map<std::string, size_t> get_request_stats() const;
    std::map<std::string, double> get_response_time_stats() const;
    std::map<int, size_t> get_error_stats() const;
    std::vector<std::string> get_top_endpoints() const;
    std::map<std::string, std::vector<std::chrono::system_clock::time_point>> get_api_usage_timeline() const;

    // Security and Monitoring
    bool is_ip_allowed(const std::string& ip) const;
    void block_ip(const std::string& ip, const std::chrono::seconds& duration = std::chrono::hours(1));
    void unblock_ip(const std::string& ip);
    std::vector<std::string> get_blocked_ips() const;
    std::vector<std::string> detect_suspicious_activity() const;

    // Configuration Management
    void update_config(const EnterpriseApiConfig& config);
    EnterpriseApiConfig get_config() const;
    bool save_config(const std::string& filepath) const;
    bool load_config(const std::string& filepath);

    // Event Handling and Callbacks
    void set_request_callback(std::function<void(const ApiRequest&, const ApiResponse&)> callback);
    void set_auth_callback(std::function<void(const std::string&, bool)> callback);
    void set_webhook_callback(std::function<void(const Webhook&, bool)> callback);
    void set_error_callback(std::function<void(const std::string&, const std::string&)> callback);

    // API Gateway Features
    bool enable_cors(const std::string& origin = "*");
    bool disable_cors();
    void set_cors_headers(const std::map<std::string, std::string>& headers);
    std::map<std::string, std::string> get_cors_headers() const;

    bool enable_compression();
    bool disable_compression();
    void set_compression_threshold(size_t threshold_bytes);

    // Plugin and Extension Support
    bool load_plugin(const std::string& plugin_path);
    bool unload_plugin(const std::string& plugin_id);
    std::vector<std::string> get_loaded_plugins() const;
    bool register_plugin_handler(const std::string& event_type, std::function<void(const std::any&)> handler);

private:
    struct Impl;
    std::unique_ptr<Impl> pimpl_;

    // Configuration
    EnterpriseApiConfig config_;
    bool initialized_ = false;

    // Data storage
    std::map<std::string, ApiKey> api_keys_;
    std::map<std::string, ApiEndpoint> endpoints_;
    std::map<std::string, Webhook> webhooks_;
    std::map<std::string, ExternalIntegration> integrations_;
    std::map<std::string, RateLimit> rate_limits_;
    std::map<std::string, ApiVersion> api_versions_;
    std::set<std::string> blocked_ips_;

    // Threading
    std::atomic<bool> should_stop_;
    std::thread webhook_thread_;
    std::thread monitor_thread_;
    std::thread cleanup_thread_;

    // Synchronization
    mutable std::mutex auth_mutex_;
    mutable std::mutex endpoints_mutex_;
    mutable std::mutex webhooks_mutex_;
    mutable std::mutex integrations_mutex_;
    mutable std::mutex rate_limits_mutex_;
    mutable std::mutex versions_mutex_;

    // Callbacks
    std::function<void(const ApiRequest&, const ApiResponse&)> request_callback_;
    std::function<void(const std::string&, bool)> auth_callback_;
    std::function<void(const Webhook&, bool)> webhook_callback_;
    std::function<void(const std::string&, const std::string&)> error_callback_;

    // Internal helper functions
    void webhook_thread_func();
    void monitor_thread_func();
    void cleanup_thread_func();
    void process_webhook_queue();
    void monitor_api_usage();
    void cleanup_expired_tokens();

    // Authentication helpers
    std::string hash_secret(const std::string& secret) const;
    bool verify_secret(const std::string& secret, const std::string& hash) const;
    bool is_token_expired(const AuthToken& token) const;
    bool validate_token_permissions(const AuthToken& token, const std::vector<Permission>& required);

    // Request processing helpers
    ApiResponse process_request(const ApiRequest& request);
    bool validate_endpoint(const ApiEndpoint& endpoint, const ApiRequest& request) const;
    void log_request(const ApiRequest& request, const ApiResponse& response);
    void update_metrics(const ApiRequest& request, const ApiResponse& response);

    // Webhook helpers
    bool deliver_webhook(const Webhook& webhook, const WebhookPayload& payload);
    bool sign_webhook_payload(const Webhook& webhook, std::string& payload, std::string& signature) const;
    bool verify_webhook_signature(const Webhook& webhook, const std::string& payload, const std::string& signature) const;
    void handle_webhook_failure(const std::string& webhook_id, const std::string& error);

    // Integration helpers
    bool execute_integration(const ExternalIntegration& integration, const std::map<std::string, std::any>& data);
    std::map<std::string, std::string> parse_integration_config(const std::string& config) const;

    // Security helpers
    bool validate_ip_address(const std::string& ip) const;
    bool is_ip_blocked(const std::string& ip) const;
    bool check_rate_limit_exceeded(const std::string& key);
    void apply_security_headers(ApiResponse& response) const;

    // Utility functions
    std::string generate_uuid() const;
    std::string generate_api_key_string() const;
    std::string create_jwt_payload(const std::string& user_id, const std::vector<Permission>& permissions) const;
    bool parse_jwt_payload(const std::string& token, std::map<std::string, std::string>& out_payload) const;
    std::string status_to_string(ApiResponse::Status status) const;
    ApiResponse::Status string_to_status(const std::string& str) const;
    std::string event_to_string(Webhook::Event event) const;
    Webhook::Event string_to_event(const std::string& str) const;
    std::string permission_to_string(Permission permission) const;
    Permission string_to_permission(const std::string& str) const;
};

// Configuration structure
struct EnterpriseApiConfig {
    // Server configuration
    int port = 8080;
    std::string host = "0.0.0.0";
    bool enable_ssl = false;
    std::string ssl_cert_path;
    std::string ssl_key_path;
    int worker_threads = 4;
    int max_connections = 1000;

    // Authentication
    AuthMethod default_auth_method = AuthMethod::API_KEY;
    std::string jwt_secret;
    std::chrono::seconds jwt_lifetime = std::chrono::hours(24);
    int max_api_keys_per_tenant = 10;
    bool enable_oauth2 = false;

    // Rate limiting
    int default_rate_limit_per_minute = 60;
    int default_rate_limit_per_hour = 1000;
    bool enable_rate_limiting = true;
    std::chrono::seconds rate_limit_window = std::chrono::minutes(1);

    // Webhooks
    bool enable_webhooks = true;
    int max_webhooks_per_tenant = 20;
    int webhook_timeout_seconds = 30;
    int max_webhook_retries = 3;
    std::chrono::seconds webhook_retry_delay = std::chrono::minutes(5);

    // Security
    bool enable_cors = true;
    std::string cors_origin = "*";
    std::vector<std::string> allowed_origins;
    bool enable_compression = true;
    size_t compression_threshold = 1024;
    bool enable_request_logging = true;
    bool enable_security_headers = true;

    // Monitoring
    bool enable_metrics = true;
    std::chrono::seconds metrics_interval = std::chrono::minutes(5);
    bool enable_health_check = true;
    std::string health_check_path = "/health";

    // Performance
    int request_timeout_seconds = 30;
    size_t max_request_size = 10 * 1024 * 1024; // 10MB
    bool enable_response_caching = true;
    std::chrono::seconds cache_ttl = std::chrono::minutes(5);

    // Integration
    bool enable_plugins = true;
    std::string plugin_directory;
    std::vector<std::string> enabled_plugins;
    bool enable_integrations = true;
    int max_integrations_per_tenant = 15;
};

// Helper functions
std::string auth_method_to_string(AuthMethod method);
AuthMethod string_to_auth_method(const std::string& str);
std::string permission_to_string(Permission permission);
Permission string_to_permission(const std::string& str);
std::string endpoint_method_to_string(ApiEndpoint::Method method);
ApiEndpoint::Method string_to_endpoint_method(const std::string& str);
std::string integration_type_to_string(ExternalIntegration::Type type);
ExternalIntegration::Type string_to_integration_type(const std::string& str);
std::string webhook_event_to_string(Webhook::Event event);
Webhook::Event string_to_webhook_event(const std::string& str);

} // namespace enterprise
} // namespace turbo_snail