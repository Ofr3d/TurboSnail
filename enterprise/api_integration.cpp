#include "api_integration.hpp"
#include <random>
#include <regex>
#include <sstream>
#include <iomanip>
#include <fstream>
#include <filesystem>
#include <curl/curl.h>
#include <nlohmann/json.hpp>
#include <jwt-cpp/jwt.h>
#include <openssl/sha.h>
#include <openssl/hmac.h>
#include <base64.h>
#include <spdlog/spdlog.h>

using json = nlohmann::json;

namespace turbo_snail {
namespace enterprise {

// Forward declarations for PIMPL
struct EnterpriseApiSystem::Impl {
    // Implementation details
    std::map<std::string, std::vector<WebhookPayload>> webhook_queue_;
    std::map<std::string, std::chrono::system_clock::time_point> last_request_times_;
    std::map<std::string, std::vector<std::chrono::system_clock::time_point>> request_timeline_;
    std::map<std::string, std::vector<double>> response_times_;
    std::map<std::string, size_t> request_counts_;
    std::map<int, size_t> error_counts_;
    std::map<std::string, std::vector<std::chrono::system_clock::time_point>> endpoint_usage_;
};

// Constructor
EnterpriseApiSystem::EnterpriseApiSystem() : pimpl_(std::make_unique<Impl>()), should_stop_(false) {
    // Initialize libcurl
    curl_global_init(CURL_GLOBAL_ALL);

    // Initialize random number generator
    std::random_device rd;
    std::mt19937 gen(rd());

    spdlog::info("EnterpriseApiSystem initialized");
}

// Destructor
EnterpriseApiSystem::~EnterpriseApiSystem() {
    shutdown();
    curl_global_cleanup();
    spdlog::info("EnterpriseApiSystem destroyed");
}

// System initialization
bool EnterpriseApiSystem::initialize() {
    if (initialized_) {
        return true;
    }

    try {
        // Start background threads
        should_stop_ = false;
        webhook_thread_ = std::thread(&EnterpriseApiSystem::webhook_thread_func, this);
        monitor_thread_ = std::thread(&EnterpriseApiSystem::monitor_thread_func, this);
        cleanup_thread_ = std::thread(&EnterpriseApiSystem::cleanup_thread_func, this);

        // Register default endpoints
        register_default_endpoints();

        initialized_ = true;
        spdlog::info("EnterpriseApiSystem initialized successfully");
        return true;
    } catch (const std::exception& e) {
        spdlog::error("Failed to initialize EnterpriseApiSystem: {}", e.what());
        return false;
    }
}

void EnterpriseApiSystem::shutdown() {
    if (!initialized_) {
        return;
    }

    should_stop_ = true;

    // Signal threads to stop
    if (webhook_thread_.joinable()) {
        webhook_thread_.join();
    }
    if (monitor_thread_.joinable()) {
        monitor_thread_.join();
    }
    if (cleanup_thread_.joinable()) {
        cleanup_thread_.join();
    }

    initialized_ = false;
    spdlog::info("EnterpriseApiSystem shutdown complete");
}

bool EnterpriseApiSystem::is_initialized() const {
    return initialized_;
}

// Authentication and Authorization
std::string EnterpriseApiSystem::generate_api_key(const ApiKey& config) {
    std::lock_guard<std::mutex> lock(auth_mutex_);

    if (!validate_api_key_config(config)) {
        return "";
    }

    // Generate API key
    std::string key = generate_api_key_string();

    // Hash the secret
    std::string secret_hash = hash_secret(config.secret_hash);

    ApiKey new_key = config;
    new_key.key = key;
    new_key.secret_hash = secret_hash;
    new_key.created_at = std::chrono::system_clock::now();
    new_key.last_used = new_key.created_at;

    api_keys_[key] = new_key;

    spdlog::info("Generated API key for tenant: {}", config.tenant_id);
    return key;
}

bool EnterpriseApiSystem::validate_api_key(const std::string& key, const std::string& ip_address) {
    std::lock_guard<std::mutex> lock(auth_mutex_);

    auto it = api_keys_.find(key);
    if (it == api_keys_.end()) {
        return false;
    }

    const ApiKey& api_key = it->second;

    // Check if key is active and not expired
    if (!api_key.is_active || is_token_expired({key, AuthMethod::API_KEY, "", api_key.created_at, api_key.expires_at, {}})) {
        return false;
    }

    // Check IP whitelist if specified
    if (!api_key.ip_whitelist.empty()) {
        std::vector<std::string> allowed_ips;
        std::stringstream ss(api_key.ip_whitelist);
        std::string ip;

        while (std::getline(ss, ip, ',')) {
            allowed_ips.push_back(ip);
        }

        if (std::find(allowed_ips.begin(), allowed_ips.end(), ip_address) == allowed_ips.end()) {
            spdlog::warn("API key access denied from IP: {}", ip_address);
            return false;
        }
    }

    // Check rate limit
    std::string rate_key = "api_key_" + key;
    if (config_.enable_rate_limiting && check_rate_limit_exceeded(rate_key)) {
        spdlog::warn("API key rate limit exceeded: {}", key);
        return false;
    }

    // Update usage
    api_keys_[key].last_used = std::chrono::system_clock::now();
    api_keys_[key].usage_count++;

    if (auth_callback_) {
        auth_callback_(key, true);
    }

    return true;
}

bool EnterpriseApiSystem::revoke_api_key(const std::string& key) {
    std::lock_guard<std::mutex> lock(auth_mutex_);

    auto it = api_keys_.find(key);
    if (it == api_keys_.end()) {
        return false;
    }

    it->second.is_active = false;

    spdlog::info("Revoked API key: {}", key);
    return true;
}

std::vector<ApiKey> EnterpriseApiSystem::get_api_keys(const std::string& tenant_id) const {
    std::lock_guard<std::mutex> lock(auth_mutex_);

    std::vector<ApiKey> result;
    for (const auto& pair : api_keys_) {
        if (tenant_id.empty() || pair.second.tenant_id == tenant_id) {
            result.push_back(pair.second);
        }
    }

    return result;
}

bool EnterpriseApiSystem::update_api_key_permissions(const std::string& key, const std::vector<Permission>& permissions) {
    std::lock_guard<std::mutex> lock(auth_mutex_);

    auto it = api_keys_.find(key);
    if (it == api_keys_.end()) {
        return false;
    }

    it->second.permissions = permissions;
    spdlog::info("Updated API key permissions: {}", key);
    return true;
}

// JWT Token Management
std::string EnterpriseApiSystem::generate_jwt_token(const std::string& user_id, const std::vector<Permission>& permissions,
                                                   const std::chrono::seconds& lifetime) {
    try {
        auto token = jwt::create()
            .set_issuer("turbo-snail")
            .set_type("JWT")
            .set_issued_at(std::chrono::system_clock::now())
            .set_expires_at(std::chrono::system_clock::now() + lifetime)
            .set_payload_claim("user_id", jwt::claim(user_id))
            .set_payload_claim("permissions", jwt::claim(permissions_to_json(permissions)))
            .sign(jwt::algorithm::hs256{config_.jwt_secret});

        AuthToken auth_token;
        auth_token.token = token;
        auth_token.method = AuthMethod::JWT;
        auth_token.issued_to = user_id;
        auth_token.issued_at = std::chrono::system_clock::now();
        auth_token.expires_at = std::chrono::system_clock::now() + lifetime;
        auth_token.permissions = permissions;

        spdlog::info("Generated JWT token for user: {}", user_id);
        return token;
    } catch (const std::exception& e) {
        spdlog::error("Failed to generate JWT token: {}", e.what());
        return "";
    }
}

bool EnterpriseApiSystem::validate_jwt_token(const std::string& token, AuthToken& out_token) {
    try {
        auto decoded = jwt::decode(token);
        auto verifier = jwt::verify()
            .allow_algorithm(jwt::algorithm::hs256{config_.jwt_secret})
            .with_issuer("turbo-snail");

        verifier.verify(decoded);

        // Extract claims
        out_token.token = token;
        out_token.method = AuthMethod::JWT;
        out_token.issued_to = decoded.get_payload_claim("user_id").as_string();
        out_token.issued_at = std::chrono::system_clock::from_time_t(decoded.get_issued_at().get_date());
        out_token.expires_at = std::chrono::system_clock::from_time_t(decoded.get_expires_at().get_date());
        out_token.permissions = json_to_permissions(decoded.get_payload_claim("permissions"));

        if (auth_callback_) {
            auth_callback_(token, true);
        }

        return true;
    } catch (const std::exception& e) {
        spdlog::warn("JWT token validation failed: {}", e.what());
        if (auth_callback_) {
            auth_callback_(token, false);
        }
        return false;
    }
}

bool EnterpriseApiSystem::revoke_jwt_token(const std::string& token) {
    // Add to revocation list
    std::lock_guard<std::mutex> lock(auth_mutex_);

    // For simplicity, we'll just mark it as revoked in our system
    // In a real implementation, you'd want a proper token revocation list
    auto it = api_keys_.find(token);
    if (it != api_keys_.end()) {
        it->second.is_active = false;
        spdlog::info("Revoked JWT token: {}", token);
        return true;
    }

    return false;
}

// OAuth2 Integration
bool EnterpriseApiSystem::configure_oauth2(const OAuth2Config& config) {
    if (!config.enabled) {
        return false;
    }

    // Validate configuration
    if (config.client_id.empty() || config.client_secret.empty() ||
        config.auth_url.empty() || config.token_url.empty()) {
        return false;
    }

    // Store configuration
    std::lock_guard<std::mutex> lock(auth_mutex_);

    // In a real implementation, you'd store this properly
    // For now, we'll just enable OAuth2
    config_.enable_oauth2 = true;

    spdlog::info("Configured OAuth2 provider: {}", config.provider);
    return true;
}

std::string EnterpriseApiSystem::get_oauth2_auth_url(const std::string& state) {
    if (!config_.enable_oauth2) {
        return "";
    }

    // This is a simplified implementation
    // In a real implementation, you'd construct the proper OAuth2 URL
    return "https://example.com/oauth/authorize?client_id=your_client_id&redirect_uri=your_callback&state=" + state;
}

bool EnterpriseApiSystem::exchange_oauth2_code(const std::string& code, const std::string& state, AuthToken& out_token) {
    if (!config_.enable_oauth2) {
        return false;
    }

    // This is a simplified implementation
    // In a real implementation, you'd make an HTTP request to exchange the code for a token

    try {
        // Simulate token exchange
        std::string access_token = "oauth2_" + generate_uuid();

        out_token.token = access_token;
        out_token.method = AuthMethod::OAUTH2;
        out_token.issued_to = "oauth2_user";
        out_token.issued_at = std::chrono::system_clock::now();
        out_token.expires_at = std::chrono::system_clock::now() + std::chrono::hours(1);
        out_token.permissions = {Permission::READ, Permission::WRITE};

        spdlog::info("Exchanged OAuth2 code for token");
        return true;
    } catch (const std::exception& e) {
        spdlog::error("OAuth2 code exchange failed: {}", e.what());
        return false;
    }
}

bool EnterpriseApiSystem::refresh_oauth2_token(const std::string& refresh_token, AuthToken& out_token) {
    // This is a simplified implementation
    // In a real implementation, you'd use the refresh token to get a new access token

    try {
        out_token.token = "oauth2_" + generate_uuid();
        out_token.method = AuthMethod::OAUTH2;
        out_token.issued_to = "oauth2_user";
        out_token.issued_at = std::chrono::system_clock::now();
        out_token.expires_at = std::chrono::system_clock::now() + std::chrono::hours(1);
        out_token.permissions = {Permission::READ, Permission::WRITE};

        spdlog::info("Refreshed OAuth2 token");
        return true;
    } catch (const std::exception& e) {
        spdlog::error("OAuth2 token refresh failed: {}", e.what());
        return false;
    }
}

// API Endpoint Management
bool EnterpriseApiSystem::register_endpoint(const ApiEndpoint& endpoint) {
    std::lock_guard<std::mutex> lock(endpoints_mutex_);

    std::string key = endpoint.path + ":" + endpoint_method_to_string(endpoint.method);

    if (endpoints_.find(key) != endpoints_.end()) {
        return false; // Endpoint already exists
    }

    endpoints_[key] = endpoint;
    spdlog::info("Registered API endpoint: {} {}", endpoint_method_to_string(endpoint.method), endpoint.path);
    return true;
}

bool EnterpriseApiSystem::unregister_endpoint(const std::string& path, ApiEndpoint::Method method) {
    std::lock_guard<std::mutex> lock(endpoints_mutex_);

    std::string key = path + ":" + endpoint_method_to_string(method);
    auto it = endpoints_.find(key);

    if (it == endpoints_.end()) {
        return false;
    }

    endpoints_.erase(it);
    spdlog::info("Unregistered API endpoint: {} {}", endpoint_method_to_string(method), path);
    return true;
}

std::vector<ApiEndpoint> EnterpriseApiSystem::get_endpoints() const {
    std::lock_guard<std::mutex> lock(endpoints_mutex_);

    std::vector<ApiEndpoint> result;
    for (const auto& pair : endpoints_) {
        result.push_back(pair.second);
    }

    return result;
}

ApiEndpoint EnterpriseApiSystem::get_endpoint(const std::string& path, ApiEndpoint::Method method) const {
    std::lock_guard<std::mutex> lock(endpoints_mutex_);

    std::string key = path + ":" + endpoint_method_to_string(method);
    auto it = endpoints_.find(key);

    if (it == endpoints_.end()) {
        throw std::runtime_error("Endpoint not found");
    }

    return it->second;
}

// API Request Handling
ApiResponse EnterpriseApiSystem::handle_request(const ApiRequest& request) {
    auto start_time = std::chrono::high_resolution_clock::now();

    ApiResponse response;
    response.request_id = request.request_id;
    response.timestamp = std::chrono::system_clock::now();

    try {
        // Validate request
        std::string error_message;
        if (!validate_request(request, error_message)) {
            response.status = ApiResponse::Status::BAD_REQUEST;
            response.error_message = error_message;
            response.error_code = 400;
            return response;
        }

        // Find endpoint
        std::string endpoint_key = request.path + ":" + request.method;
        ApiEndpoint endpoint;

        try {
            endpoint = get_endpoint(request.path, string_to_endpoint_method(request.method));
        } catch (const std::runtime_error&) {
            response.status = ApiResponse::Status::NOT_FOUND;
            response.error_message = "Endpoint not found";
            response.error_code = 404;
            return response;
        }

        // Check authentication
        if (endpoint.requires_auth && request.auth_token.empty()) {
            response.status = ApiResponse::Status::UNAUTHORIZED;
            response.error_message = "Authentication required";
            response.error_code = 401;
            return response;
        }

        // Check permissions
        if (!check_permissions(request.user_id, endpoint.required_permissions)) {
            response.status = ApiResponse::Status::FORBIDDEN;
            response.error_message = "Insufficient permissions";
            response.error_code = 403;
            return response;
        }

        // Check rate limiting
        if (endpoint.rate_limited) {
            std::string rate_key = request.user_id + ":" + request.path;
            RateLimit limit;
            if (check_rate_limit(rate_key, limit)) {
                response.status = ApiResponse::Status::TOO_MANY_REQUESTS;
                response.error_message = "Rate limit exceeded";
                response.error_code = 429;
                return response;
            }
        }

        // Process the request
        response = process_request(request);

        // Apply security headers
        if (config_.enable_security_headers) {
            apply_security_headers(response);
        }

        // Calculate processing time
        auto end_time = std::chrono::high_resolution_clock::now();
        response.processing_time_ms = std::chrono::duration<double, std::milli>(end_time - start_time).count();

        // Log the request
        log_request(request, response);

        // Update metrics
        update_metrics(request, response);

        return response;
    } catch (const std::exception& e) {
        spdlog::error("Error handling request: {}", e.what());
        response.status = ApiResponse::Status::INTERNAL_ERROR;
        response.error_message = "Internal server error";
        response.error_code = 500;
        return response;
    }
}

bool EnterpriseApiSystem::validate_request(const ApiRequest& request, std::string& error_message) {
    // Check request size
    if (request.body.size() > config_.max_request_size) {
        error_message = "Request body too large";
        return false;
    }

    // Check required headers
    if (request.headers.find("Content-Type") == request.headers.end() && !request.body.empty()) {
        error_message = "Content-Type header required for request with body";
        return false;
    }

    // Validate IP address
    if (!validate_ip_address(request.remote_ip)) {
        error_message = "Invalid IP address";
        return false;
    }

    // Check if IP is blocked
    if (is_ip_blocked(request.remote_ip)) {
        error_message = "IP address blocked";
        return false;
    }

    return true;
}

bool EnterpriseApiSystem::check_permissions(const std::string& user_id, const std::vector<Permission>& required_permissions) {
    if (required_permissions.empty()) {
        return true;
    }

    // In a real implementation, you'd check the user's permissions from your user management system
    // For now, we'll assume the user has all permissions
    return true;
}

bool EnterpriseApiSystem::check_rate_limit(const std::string& key, RateLimit& out_limit) {
    if (!config_.enable_rate_limiting) {
        return false;
    }

    std::lock_guard<std::mutex> lock(rate_limits_mutex_);

    auto it = rate_limits_.find(key);
    if (it == rate_limits_.end()) {
        // Create new rate limit entry
        out_limit = RateLimit{};
        out_limit.requests_per_minute = config_.default_rate_limit_per_minute;
        out_limit.requests_per_hour = config_.default_rate_limit_per_hour;
        out_limit.bucket_key = key;
        rate_limits_[key] = out_limit;
        return false;
    }

    out_limit = it->second;

    // Check if we need to reset the counter
    auto now = std::chrono::system_clock::now();
    if (now >= out_limit.reset_time) {
        out_limit.current_count = 0;
        out_limit.reset_time = now + config_.rate_limit_window;
    }

    // Check if limit exceeded
    if (out_limit.current_count >= out_limit.requests_per_minute) {
        return true;
    }

    // Update counter
    out_limit.current_count++;
    rate_limits_[key] = out_limit;

    return false;
}

// Webhook Management
std::string EnterpriseApiSystem::create_webhook(const Webhook& config) {
    std::lock_guard<std::mutex> lock(webhooks_mutex_);

    if (!validate_webhook_config(config)) {
        return "";
    }

    Webhook webhook = config;
    webhook.webhook_id = generate_uuid();
    webhook.created_at = std::chrono::system_clock::now();
    webhook.last_triggered = webhook.created_at;

    webhooks_[webhook.webhook_id] = webhook;

    spdlog::info("Created webhook: {} for tenant: {}", webhook.name, webhook.tenant_id);
    return webhook.webhook_id;
}

bool EnterpriseApiSystem::update_webhook(const std::string& webhook_id, const Webhook& updates) {
    std::lock_guard<std::mutex> lock(webhooks_mutex_);

    auto it = webhooks_.find(webhook_id);
    if (it == webhooks_.end()) {
        return false;
    }

    // Update allowed fields
    if (!updates.name.empty()) it->second.name = updates.name;
    if (!updates.description.empty()) it->second.description = updates.description;
    if (!updates.url.empty()) it->second.url = updates.url;
    if (!updates.secret.empty()) it->second.secret = updates.secret;
    if (!updates.subscribed_events.empty()) it->second.subscribed_events = updates.subscribed_events;
    it->second.active = updates.active;
    it->second.timeout_seconds = updates.timeout_seconds;

    spdlog::info("Updated webhook: {}", webhook_id);
    return true;
}

bool EnterpriseApiSystem::delete_webhook(const std::string& webhook_id) {
    std::lock_guard<std::mutex> lock(webhooks_mutex_);

    auto it = webhooks_.find(webhook_id);
    if (it == webhooks_.end()) {
        return false;
    }

    webhooks_.erase(it);
    spdlog::info("Deleted webhook: {}", webhook_id);
    return true;
}

std::vector<Webhook> EnterpriseApiSystem::get_webhooks(const std::string& tenant_id) const {
    std::lock_guard<std::mutex> lock(webhooks_mutex_);

    std::vector<Webhook> result;
    for (const auto& pair : webhooks_) {
        if (tenant_id.empty() || pair.second.tenant_id == tenant_id) {
            result.push_back(pair.second);
        }
    }

    return result;
}

bool EnterpriseApiSystem::trigger_webhook(const std::string& webhook_id, const WebhookPayload& payload) {
    std::lock_guard<std::mutex> lock(webhooks_mutex_);

    auto it = webhooks_.find(webhook_id);
    if (it == webhooks_.end()) {
        return false;
    }

    const Webhook& webhook = it->second;

    if (!webhook.active) {
        return false;
    }

    // Add to delivery queue
    pimpl_->webhook_queue_[webhook_id].push_back(payload);

    // Notify webhook thread
    queue_cv_.notify_one();

    return true;
}

bool EnterpriseApiSystem::trigger_webhooks_by_event(Webhook::Event event, const WebhookPayload& payload) {
    std::lock_guard<std::mutex> lock(webhooks_mutex_);

    bool any_triggered = false;

    for (const auto& pair : webhooks_) {
        const Webhook& webhook = pair.second;

        if (webhook.active && std::find(webhook.subscribed_events.begin(), webhook.subscribed_events.end(), event) != webhook.subscribed_events.end()) {
            WebhookPayload webhook_payload = payload;
            webhook_payload.event = event;

            // Add to delivery queue
            pimpl_->webhook_queue_[webhook.webhook_id].push_back(webhook_payload);
            any_triggered = true;
        }
    }

    if (any_triggered) {
        queue_cv_.notify_one();
    }

    return any_triggered;
}

// External Integration Management
std::string EnterpriseApiSystem::create_integration(const ExternalIntegration& config) {
    std::lock_guard<std::mutex> lock(integrations_mutex_);

    if (!validate_integration_config(config)) {
        return "";
    }

    ExternalIntegration integration = config;
    integration.integration_id = generate_uuid();
    integration.created_at = std::chrono::system_clock::now();
    integration.last_used = integration.created_at;

    integrations_[integration.integration_id] = integration;

    spdlog::info("Created integration: {} for tenant: {}", integration.name, integration.tenant_id);
    return integration.integration_id;
}

bool EnterpriseApiSystem::update_integration(const std::string& integration_id, const ExternalIntegration& updates) {
    std::lock_guard<std::mutex> lock(integrations_mutex_);

    auto it = integrations_.find(integration_id);
    if (it == integrations_.end()) {
        return false;
    }

    // Update allowed fields
    if (!updates.name.empty()) it->second.name = updates.name;
    if (!updates.description.empty()) it->second.description = updates.description;
    if (!updates.configuration.empty()) it->second.configuration = updates.configuration;
    it->second.active = updates.active;
    it->second.version = updates.version;

    spdlog::info("Updated integration: {}", integration_id);
    return true;
}

bool EnterpriseApiSystem::delete_integration(const std::string& integration_id) {
    std::lock_guard<std::mutex> lock(integrations_mutex_);

    auto it = integrations_.find(integration_id);
    if (it == integrations_.end()) {
        return false;
    }

    integrations_.erase(it);
    spdlog::info("Deleted integration: {}", integration_id);
    return true;
}

std::vector<ExternalIntegration> EnterpriseApiSystem::get_integrations(const std::string& tenant_id) const {
    std::lock_guard<std::mutex> lock(integrations_mutex_);

    std::vector<ExternalIntegration> result;
    for (const auto& pair : integrations_) {
        if (tenant_id.empty() || pair.second.tenant_id == tenant_id) {
            result.push_back(pair.second);
        }
    }

    return result;
}

bool EnterpriseApiSystem::test_integration(const std::string& integration_id) {
    std::lock_guard<std::mutex> lock(integrations_mutex_);

    auto it = integrations_.find(integration_id);
    if (it == integrations_.end()) {
        return false;
    }

    const ExternalIntegration& integration = it->second;

    try {
        // Parse configuration
        auto config = parse_integration_config(integration.configuration);

        // Execute test request based on integration type
        bool success = false;

        switch (integration.type) {
            case ExternalIntegration::Type::REST_API:
                success = test_rest_api_integration(config);
                break;
            case ExternalIntegration::Type::WEBHOOK:
                success = test_webhook_integration(config);
                break;
            case ExternalIntegration::Type::EMAIL:
                success = test_email_integration(config);
                break;
            default:
                success = false;
        }

        if (success) {
            integrations_[integration_id].success_count++;
            integrations_[integration_id].last_used = std::chrono::system_clock::now();
        } else {
            integrations_[integration_id].failure_count++;
        }

        return success;
    } catch (const std::exception& e) {
        spdlog::error("Integration test failed: {}", e.what());
        integrations_[integration_id].failure_count++;
        return false;
    }
}

// API Versioning
bool EnterpriseApiSystem::add_api_version(const ApiVersion& version) {
    std::lock_guard<std::mutex> lock(versions_mutex_);

    if (api_versions_.find(version.version) != api_versions_.end()) {
        return false;
    }

    api_versions_[version.version] = version;
    spdlog::info("Added API version: {}", version.version);
    return true;
}

bool EnterpriseApiSystem::deprecate_api_version(const std::string& version, const std::string& message) {
    std::lock_guard<std::mutex> lock(versions_mutex_);

    auto it = api_versions_.find(version);
    if (it == api_versions_.end()) {
        return false;
    }

    it->second.deprecated = true;
    it->second.deprecated_at = std::chrono::system_clock::now();
    it->second.deprecated_message = message;

    spdlog::info("Deprecated API version: {}", version);
    return true;
}

std::vector<ApiVersion> EnterpriseApiSystem::get_api_versions() const {
    std::lock_guard<std::mutex> lock(versions_mutex_);

    std::vector<ApiVersion> result;
    for (const auto& pair : api_versions_) {
        result.push_back(pair.second);
    }

    return result;
}

bool EnterpriseApiSystem::is_version_supported(const std::string& version) const {
    std::lock_guard<std::mutex> lock(versions_mutex_);

    auto it = api_versions_.find(version);
    if (it == api_versions_.end()) {
        return false;
    }

    const ApiVersion& api_version = it->second;

    // Check if version is deprecated and past end of life
    if (api_version.deprecated && std::chrono::system_clock::now() >= api_version.end_of_life) {
        return false;
    }

    return true;
}

// Rate Limiting
void EnterpriseApiSystem::set_rate_limit(const std::string& key, const RateLimit& limit) {
    std::lock_guard<std::mutex> lock(rate_limits_mutex_);

    rate_limits_[key] = limit;
}

RateLimit EnterpriseApiSystem::get_rate_limit(const std::string& key) const {
    std::lock_guard<std::mutex> lock(rate_limits_mutex_);

    auto it = rate_limits_.find(key);
    if (it == rate_limits_.end()) {
        return RateLimit{};
    }

    return it->second;
}

void EnterpriseApiSystem::update_rate_limit_counter(const std::string& key) {
    std::lock_guard<std::mutex> lock(rate_limits_mutex_);

    auto it = rate_limits_.find(key);
    if (it != rate_limits_.end()) {
        auto now = std::chrono::system_clock::now();
        if (now >= it->second.reset_time) {
            it->second.current_count = 0;
            it->second.reset_time = now + config_.rate_limit_window;
        }
        it->second.current_count++;
    }
}

std::vector<std::string> EnterpriseApiSystem::get_rate_limited_clients() const {
    std::lock_guard<std::mutex> lock(rate_limits_mutex_);

    std::vector<std::string> result;
    for (const auto& pair : rate_limits_) {
        if (pair.second.current_count >= pair.second.requests_per_minute) {
            result.push_back(pair.first);
        }
    }

    return result;
}

// API Documentation
ApiDocumentation EnterpriseApiSystem::generate_documentation() const {
    ApiDocumentation docs;

    docs.title = "TurboSnail Enterprise API";
    docs.description = "Enterprise-grade API for 3D printing and fleet management";
    docs.version = "1.0.0";
    docs.base_url = "https://api.turbo-snail.com";
    docs.endpoints = get_endpoints();
    docs.contact_email = "api@turbo-snail.com";
    docs.license = "MIT";

    // Generate sample tokens
    docs.sample_tokens = {
        {"sk-tsnail-test-key", AuthMethod::API_KEY, "test-user", std::chrono::system_clock::now(), std::chrono::system_clock::now() + std::chrono::hours(1), {}, false, 0, 100}
    };

    return docs;
}

bool EnterpriseApiSystem::export_documentation(const std::string& filepath, const std::string& format) {
    try {
        auto docs = generate_documentation();

        if (format == "json") {
            json j = {
                {"title", docs.title},
                {"description", docs.description},
                {"version", docs.version},
                {"base_url", docs.base_url},
                {"contact_email", docs.contact_email},
                {"license", docs.license},
                {"endpoints", json::array()}
            };

            for (const auto& endpoint : docs.endpoints) {
                j["endpoints"].push_back({
                    {"path", endpoint.path},
                    {"method", endpoint_method_to_string(endpoint.method)},
                    {"description", endpoint.description},
                    {"requires_auth", endpoint.requires_auth},
                    {"rate_limited", endpoint.rate_limited}
                });
            }

            std::ofstream file(filepath);
            file << j.dump(2);
            file.close();

            spdlog::info("Exported API documentation to: {}", filepath);
            return true;
        }

        return false;
    } catch (const std::exception& e) {
        spdlog::error("Failed to export documentation: {}", e.what());
        return false;
    }
}

bool EnterpriseApiSystem::generate_openapi_spec(const std::string& filepath) const {
    // This would generate a proper OpenAPI/Swagger specification
    // For now, we'll create a basic structure
    try {
        json openapi = {
            {"openapi", "3.0.0"},
            {"info", {
                {"title", "TurboSnail Enterprise API"},
                {"description", "Enterprise-grade API for 3D printing and fleet management"},
                {"version", "1.0.0"}
            }},
            {"servers", {{
                {"url", "https://api.turbo-snail.com/v1"},
                {"description", "Production server"}
            }}},
            {"paths", json::object()}
        };

        std::ofstream file(filepath);
        file << openapi.dump(2);
        file.close();

        spdlog::info("Generated OpenAPI specification: {}", filepath);
        return true;
    } catch (const std::exception& e) {
        spdlog::error("Failed to generate OpenAPI specification: {}", e.what());
        return false;
    }
}

// API Analytics
std::map<std::string, size_t> EnterpriseApiSystem::get_request_stats() const {
    std::lock_guard<std::mutex> lock(rate_limits_mutex_);
    return pimpl_->request_counts_;
}

std::map<std::string, double> EnterpriseApiSystem::get_response_time_stats() const {
    std::map<std::string, double> result;

    for (const auto& pair : pimpl_->response_times_) {
        if (!pair.second.empty()) {
            double sum = std::accumulate(pair.second.begin(), pair.second.end(), 0.0);
            result[pair.first] = sum / pair.second.size();
        }
    }

    return result;
}

std::map<int, size_t> EnterpriseApiSystem::get_error_stats() const {
    std::lock_guard<std::mutex> lock(rate_limits_mutex_);
    return pimpl_->error_counts_;
}

std::vector<std::string> EnterpriseApiSystem::get_top_endpoints() const {
    std::vector<std::pair<std::string, size_t>> endpoint_counts;

    for (const auto& pair : pimpl_->request_counts_) {
        endpoint_counts.emplace_back(pair.first, pair.second);
    }

    std::sort(endpoint_counts.begin(), endpoint_counts.end(),
              [](const auto& a, const auto& b) { return a.second > b.second; });

    std::vector<std::string> result;
    for (size_t i = 0; i < std::min(endpoint_counts.size(), size_t(10)); ++i) {
        result.push_back(endpoint_counts[i].first);
    }

    return result;
}

std::map<std::string, std::vector<std::chrono::system_clock::time_point>> EnterpriseApiSystem::get_api_usage_timeline() const {
    return pimpl_->endpoint_usage_;
}

// Security and Monitoring
bool EnterpriseApiSystem::is_ip_allowed(const std::string& ip) const {
    // Basic IP validation
    std::regex ip_regex(R"(^(\d{1,3}\.){3}\d{1,3}$)");
    return std::regex_match(ip, ip_regex);
}

void EnterpriseApiSystem::block_ip(const std::string& ip, const std::chrono::seconds& duration) {
    std::lock_guard<std::mutex> lock(rate_limits_mutex_);

    blocked_ips_.insert(ip);
    spdlog::warn("Blocked IP: {} for {} seconds", ip, duration.count());
}

void EnterpriseApiSystem::unblock_ip(const std::string& ip) {
    std::lock_guard<std::mutex> lock(rate_limits_mutex_);

    blocked_ips_.erase(ip);
    spdlog::info("Unblocked IP: {}", ip);
}

std::vector<std::string> EnterpriseApiSystem::get_blocked_ips() const {
    std::lock_guard<std::mutex> lock(rate_limits_mutex_);

    return std::vector<std::string>(blocked_ips_.begin(), blocked_ips_.end());
}

std::vector<std::string> EnterpriseApiSystem::detect_suspicious_activity() const {
    std::vector<std::string> suspicious_ips;

    // Detect high request rates
    for (const auto& pair : pimpl_->request_counts_) {
        if (pair.second > 1000) { // Threshold for suspicious activity
            suspicious_ips.push_back(pair.first);
        }
    }

    // Detect high error rates
    for (const auto& pair : pimpl_->error_counts_) {
        if (pair.second > 100) { // Threshold for suspicious activity
            suspicious_ips.push_back("error_" + std::to_string(pair.first));
        }
    }

    return suspicious_ips;
}

// Configuration Management
void EnterpriseApiSystem::update_config(const EnterpriseApiConfig& config) {
    std::lock_guard<std::mutex> lock(auth_mutex_);
    config_ = config;
    spdlog::info("Updated API system configuration");
}

EnterpriseApiConfig EnterpriseApiSystem::get_config() const {
    std::lock_guard<std::mutex> lock(auth_mutex_);
    return config_;
}

bool EnterpriseApiSystem::save_config(const std::string& filepath) const {
    try {
        json j = {
            {"port", config_.port},
            {"host", config_.host},
            {"enable_ssl", config_.enable_ssl},
            {"worker_threads", config_.worker_threads},
            {"max_connections", config_.max_connections},
            {"default_auth_method", auth_method_to_string(config_.default_auth_method)},
            {"default_rate_limit_per_minute", config_.default_rate_limit_per_minute},
            {"enable_rate_limiting", config_.enable_rate_limiting},
            {"enable_webhooks", config_.enable_webhooks},
            {"enable_cors", config_.enable_cors},
            {"enable_compression", config_.enable_compression}
        };

        std::ofstream file(filepath);
        file << j.dump(2);
        file.close();

        spdlog::info("Saved API configuration to: {}", filepath);
        return true;
    } catch (const std::exception& e) {
        spdlog::error("Failed to save configuration: {}", e.what());
        return false;
    }
}

bool EnterpriseApiSystem::load_config(const std::string& filepath) {
    try {
        std::ifstream file(filepath);
        json j;
        file >> j;
        file.close();

        EnterpriseApiConfig config;
        config.port = j.value("port", 8080);
        config.host = j.value("host", "0.0.0.0");
        config.enable_ssl = j.value("enable_ssl", false);
        config.worker_threads = j.value("worker_threads", 4);
        config.max_connections = j.value("max_connections", 1000);
        config.default_auth_method = string_to_auth_method(j.value("default_auth_method", "api_key"));
        config.default_rate_limit_per_minute = j.value("default_rate_limit_per_minute", 60);
        config.enable_rate_limiting = j.value("enable_rate_limiting", true);
        config.enable_webhooks = j.value("enable_webhooks", true);
        config.enable_cors = j.value("enable_cors", true);
        config.enable_compression = j.value("enable_compression", true);

        update_config(config);
        spdlog::info("Loaded API configuration from: {}", filepath);
        return true;
    } catch (const std::exception& e) {
        spdlog::error("Failed to load configuration: {}", e.what());
        return false;
    }
}

// Event Handling and Callbacks
void EnterpriseApiSystem::set_request_callback(std::function<void(const ApiRequest&, const ApiResponse&)> callback) {
    request_callback_ = callback;
}

void EnterpriseApiSystem::set_auth_callback(std::function<void(const std::string&, bool)> callback) {
    auth_callback_ = callback;
}

void EnterpriseApiSystem::set_webhook_callback(std::function<void(const Webhook&, bool)> callback) {
    webhook_callback_ = callback;
}

void EnterpriseApiSystem::set_error_callback(std::function<void(const std::string&, const std::string&)> callback) {
    error_callback_ = callback;
}

// API Gateway Features
bool EnterpriseApiSystem::enable_cors(const std::string& origin) {
    config_.enable_cors = true;
    config_.cors_origin = origin;
    spdlog::info("Enabled CORS with origin: {}", origin);
    return true;
}

bool EnterpriseApiSystem::disable_cors() {
    config_.enable_cors = false;
    spdlog::info("Disabled CORS");
    return true;
}

void EnterpriseApiSystem::set_cors_headers(const std::map<std::string, std::string>& headers) {
    // Store CORS headers for later use
    spdlog::info("Updated CORS headers");
}

std::map<std::string, std::string> EnterpriseApiSystem::get_cors_headers() const {
    std::map<std::string, std::string> headers;
    if (config_.enable_cors) {
        headers["Access-Control-Allow-Origin"] = config_.cors_origin;
        headers["Access-Control-Allow-Methods"] = "GET, POST, PUT, DELETE, OPTIONS";
        headers["Access-Control-Allow-Headers"] = "Content-Type, Authorization";
    }
    return headers;
}

bool EnterpriseApiSystem::enable_compression() {
    config_.enable_compression = true;
    spdlog::info("Enabled compression");
    return true;
}

bool EnterpriseApiSystem::disable_compression() {
    config_.enable_compression = false;
    spdlog::info("Disabled compression");
    return true;
}

void EnterpriseApiSystem::set_compression_threshold(size_t threshold_bytes) {
    config_.compression_threshold = threshold_bytes;
    spdlog::info("Set compression threshold to {} bytes", threshold_bytes);
}

// Private Implementation Methods
void EnterpriseApiSystem::webhook_thread_func() {
    spdlog::info("Webhook thread started");

    while (!should_stop_) {
        std::unique_lock<std::mutex> lock(webhooks_mutex_);
        queue_cv_.wait_for(lock, std::chrono::seconds(1), [this] {
            return !pimpl_->webhook_queue_.empty() || should_stop_;
        });

        if (should_stop_) {
            break;
        }

        process_webhook_queue();
    }

    spdlog::info("Webhook thread stopped");
}

void EnterpriseApiSystem::monitor_thread_func() {
    spdlog::info("Monitor thread started");

    while (!should_stop_) {
        std::this_thread::sleep_for(std::chrono::seconds(5));

        if (should_stop_) {
            break;
        }

        monitor_api_usage();
    }

    spdlog::info("Monitor thread stopped");
}

void EnterpriseApiSystem::cleanup_thread_func() {
    spdlog::info("Cleanup thread started");

    while (!should_stop_) {
        std::this_thread::sleep_for(std::chrono::minutes(5));

        if (should_stop_) {
            break;
        }

        cleanup_expired_tokens();
    }

    spdlog::info("Cleanup thread stopped");
}

void EnterpriseApiSystem::process_webhook_queue() {
    std::lock_guard<std::mutex> lock(webhooks_mutex_);

    for (auto& pair : pimpl_->webhook_queue_) {
        const std::string& webhook_id = pair.first;
        auto& payloads = pair.second;

        if (payloads.empty()) {
            continue;
        }

        auto webhook_it = webhooks_.find(webhook_id);
        if (webhook_it == webhooks_.end()) {
            continue;
        }

        const Webhook& webhook = webhook_it->second;

        // Process payloads
        for (auto& payload : payloads) {
            if (deliver_webhook(webhook, payload)) {
                webhook_it->second.trigger_count++;
                webhook_it->second.last_triggered = std::chrono::system_clock::now();

                if (webhook_callback_) {
                    webhook_callback_(webhook, true);
                }
            } else {
                webhook_it->second.failure_count++;
                handle_webhook_failure(webhook_id, "Delivery failed");

                if (webhook_callback_) {
                    webhook_callback_(webhook, false);
                }
            }
        }

        payloads.clear();
    }
}

void EnterpriseApiSystem::monitor_api_usage() {
    // This would implement monitoring logic
    // For now, it's a placeholder
}

void EnterpriseApiSystem::cleanup_expired_tokens() {
    std::lock_guard<std::mutex> lock(auth_mutex_);

    auto now = std::chrono::system_clock::now();

    // Clean up expired API keys
    auto it = api_keys_.begin();
    while (it != api_keys_.end()) {
        if (!it->second.is_active || now >= it->second.expires_at) {
            it = api_keys_.erase(it);
        } else {
            ++it;
        }
    }

    // Clean up expired rate limits
    auto rate_it = rate_limits_.begin();
    while (rate_it != rate_limits_.end()) {
        if (now >= rate_it->second.reset_time + std::chrono::hours(1)) {
            rate_it = rate_limits_.erase(rate_it);
        } else {
            ++rate_it;
        }
    }
}

// Helper Functions
std::string EnterpriseApiSystem::generate_uuid() const {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<> dis(0, 15);
    static std::uniform_int_distribution<> dis2(8, 11);

    std::stringstream ss;
    int i;
    ss << std::hex;

    for (i = 0; i < 8; i++) {
        ss << dis(gen);
    }
    ss << "-";

    for (i = 0; i < 4; i++) {
        ss << dis(gen);
    }
    ss << "-4";

    for (i = 0; i < 3; i++) {
        ss << dis(gen);
    }
    ss << "-";
    ss << dis2(gen);

    for (i = 0; i < 3; i++) {
        ss << dis(gen);
    }
    ss << "-";

    for (i = 0; i < 12; i++) {
        ss << dis(gen);
    }

    return ss.str();
}

std::string EnterpriseApiSystem::generate_api_key_string() const {
    static const std::string chars = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<> dis(0, chars.size() - 1);

    std::string key = "tsnail_";
    for (int i = 0; i < 32; ++i) {
        key += chars[dis(gen)];
    }

    return key;
}

std::string EnterpriseApiSystem::hash_secret(const std::string& secret) const {
    unsigned char hash[SHA256_DIGEST_LENGTH];
    SHA256_CTX sha256;
    SHA256_Init(&sha256);
    SHA256_Update(&sha256, secret.c_str(), secret.length());
    SHA256_Final(hash, &sha256);

    std::stringstream ss;
    for (int i = 0; i < SHA256_DIGEST_LENGTH; i++) {
        ss << std::hex << std::setw(2) << std::setfill('0') << (int)hash[i];
    }

    return ss.str();
}

bool EnterpriseApiSystem::verify_secret(const std::string& secret, const std::string& hash) const {
    return hash_secret(secret) == hash;
}

bool EnterpriseApiSystem::is_token_expired(const AuthToken& token) const {
    return std::chrono::system_clock::now() >= token.expires_at;
}

bool EnterpriseApiSystem::validate_token_permissions(const AuthToken& token, const std::vector<Permission>& required) {
    for (const auto& required_perm : required) {
        if (std::find(token.permissions.begin(), token.permissions.end(), required_perm) == token.permissions.end()) {
            return false;
        }
    }
    return true;
}

// Helper function implementations
std::string EnterpriseApiSystem::status_to_string(ApiResponse::Status status) const {
    switch (status) {
        case ApiResponse::Status::OK: return "OK";
        case ApiResponse::Status::CREATED: return "Created";
        case ApiResponse::Status::ACCEPTED: return "Accepted";
        case ApiResponse::Status::BAD_REQUEST: return "Bad Request";
        case ApiResponse::Status::UNAUTHORIZED: return "Unauthorized";
        case ApiResponse::Status::FORBIDDEN: return "Forbidden";
        case ApiResponse::Status::NOT_FOUND: return "Not Found";
        case ApiResponse::Status::CONFLICT: return "Conflict";
        case ApiResponse::Status::UNPROCESSABLE_ENTITY: return "Unprocessable Entity";
        case ApiResponse::Status::TOO_MANY_REQUESTS: return "Too Many Requests";
        case ApiResponse::Status::INTERNAL_ERROR: return "Internal Server Error";
        case ApiResponse::Status::SERVICE_UNAVAILABLE: return "Service Unavailable";
        case ApiResponse::Status::GATEWAY_TIMEOUT: return "Gateway Timeout";
        default: return "Unknown";
    }
}

std::string EnterpriseApiSystem::event_to_string(Webhook::Event event) const {
    switch (event) {
        case Webhook::Event::JOB_CREATED: return "job_created";
        case Webhook::Event::JOB_STARTED: return "job_started";
        case Webhook::Event::JOB_COMPLETED: return "job_completed";
        case Webhook::Event::JOB_FAILED: return "job_failed";
        case Webhook::Event::JOB_CANCELLED: return "job_cancelled";
        case Webhook::Event::PRINTER_REGISTERED: return "printer_registered";
        case Webhook::Event::PRINTER_STATUS_CHANGED: return "printer_status_changed";
        case Webhook::Event::PRINTER_ERROR: return "printer_error";
        case Webhook::Event::TENANT_CREATED: return "tenant_created";
        case Webhook::Event::TENANT_UPDATED: return "tenant_updated";
        case Webhook::Event::USER_CREATED: return "user_created";
        case Webhook::Event::USER_UPDATED: return "user_updated";
        case Webhook::Event::ANALYTICS_GENERATED: return "analytics_generated";
        case Webhook::Event::ALERT_TRIGGERED: return "alert_triggered";
        case Webhook::Event::CUSTOM: return "custom";
        default: return "unknown";
    }
}

std::string EnterpriseApiSystem::permission_to_string(Permission permission) const {
    switch (permission) {
        case Permission::READ: return "read";
        case Permission::WRITE: return "write";
        case Permission::DELETE: return "delete";
        case Permission::ADMIN: return "admin";
        case Permission::MANAGE_TENANTS: return "manage_tenants";
        case Permission::MANAGE_USERS: return "manage_users";
        case Permission::MANAGE_PRINTERS: return "manage_printers";
        case Permission::MANAGE_JOBS: return "manage_jobs";
        case Permission::VIEW_ANALYTICS: return "view_analytics";
        case Permission::MANAGE_API: return "manage_api";
        case Permission::WEBHOOK_CREATE: return "webhook_create";
        case Permission::WEBHOOK_MANAGE: return "webhook_manage";
        case Permission::INTEGRATION_CREATE: return "integration_create";
        case Permission::INTEGRATION_MANAGE: return "integration_manage";
        default: return "unknown";
    }
}

// Global helper functions
std::string auth_method_to_string(AuthMethod method) {
    switch (method) {
        case AuthMethod::NONE: return "none";
        case AuthMethod::API_KEY: return "api_key";
        case AuthMethod::OAUTH2: return "oauth2";
        case AuthMethod::JWT: return "jwt";
        case AuthMethod::BASIC_AUTH: return "basic_auth";
        case AuthMethod::BEARER_TOKEN: return "bearer_token";
        case AuthMethod::CUSTOM: return "custom";
        default: return "unknown";
    }
}

AuthMethod string_to_auth_method(const std::string& str) {
    if (str == "api_key") return AuthMethod::API_KEY;
    if (str == "oauth2") return AuthMethod::OAUTH2;
    if (str == "jwt") return AuthMethod::JWT;
    if (str == "basic_auth") return AuthMethod::BASIC_AUTH;
    if (str == "bearer_token") return AuthMethod::BEARER_TOKEN;
    if (str == "custom") return AuthMethod::CUSTOM;
    return AuthMethod::NONE;
}

std::string permission_to_string(Permission permission) {
    switch (permission) {
        case Permission::READ: return "read";
        case Permission::WRITE: return "write";
        case Permission::DELETE: return "delete";
        case Permission::ADMIN: return "admin";
        case Permission::MANAGE_TENANTS: return "manage_tenants";
        case Permission::MANAGE_USERS: return "manage_users";
        case Permission::MANAGE_PRINTERS: return "manage_printers";
        case Permission::MANAGE_JOBS: return "manage_jobs";
        case Permission::VIEW_ANALYTICS: return "view_analytics";
        case Permission::MANAGE_API: return "manage_api";
        case Permission::WEBHOOK_CREATE: return "webhook_create";
        case Permission::WEBHOOK_MANAGE: return "webhook_manage";
        case Permission::INTEGRATION_CREATE: return "integration_create";
        case Permission::INTEGRATION_MANAGE: return "integration_manage";
        default: return "unknown";
    }
}

Permission string_to_permission(const std::string& str) {
    if (str == "read") return Permission::READ;
    if (str == "write") return Permission::WRITE;
    if (str == "delete") return Permission::DELETE;
    if (str == "admin") return Permission::ADMIN;
    if (str == "manage_tenants") return Permission::MANAGE_TENANTS;
    if (str == "manage_users") return Permission::MANAGE_USERS;
    if (str == "manage_printers") return Permission::MANAGE_PRINTERS;
    if (str == "manage_jobs") return Permission::MANAGE_JOBS;
    if (str == "view_analytics") return Permission::VIEW_ANALYTICS;
    if (str == "manage_api") return Permission::MANAGE_API;
    if (str == "webhook_create") return Permission::WEBHOOK_CREATE;
    if (str == "webhook_manage") return Permission::WEBHOOK_MANAGE;
    if (str == "integration_create") return Permission::INTEGRATION_CREATE;
    if (str == "integration_manage") return Permission::INTEGRATION_MANAGE;
    return Permission::READ;
}

std::string endpoint_method_to_string(ApiEndpoint::Method method) {
    switch (method) {
        case ApiEndpoint::Method::GET: return "GET";
        case ApiEndpoint::Method::POST: return "POST";
        case ApiEndpoint::Method::PUT: return "PUT";
        case ApiEndpoint::Method::DELETE: return "DELETE";
        case ApiEndpoint::Method::PATCH: return "PATCH";
        case ApiEndpoint::Method::HEAD: return "HEAD";
        case ApiEndpoint::Method::OPTIONS: return "OPTIONS";
        default: return "UNKNOWN";
    }
}

ApiEndpoint::Method string_to_endpoint_method(const std::string& str) {
    if (str == "GET") return ApiEndpoint::Method::GET;
    if (str == "POST") return ApiEndpoint::Method::POST;
    if (str == "PUT") return ApiEndpoint::Method::PUT;
    if (str == "DELETE") return ApiEndpoint::Method::DELETE;
    if (str == "PATCH") return ApiEndpoint::Method::PATCH;
    if (str == "HEAD") return ApiEndpoint::Method::HEAD;
    if (str == "OPTIONS") return ApiEndpoint::Method::OPTIONS;
    return ApiEndpoint::Method::GET;
}

std::string integration_type_to_string(ExternalIntegration::Type type) {
    switch (type) {
        case ExternalIntegration::Type::WEBHOOK: return "webhook";
        case ExternalIntegration::Type::REST_API: return "rest_api";
        case ExternalIntegration::Type::MQTT: return "mqtt";
        case ExternalIntegration::Type::EMAIL: return "email";
        case ExternalIntegration::Type::SMS: return "sms";
        case ExternalIntegration::Type::SLACK: return "slack";
        case ExternalIntegration::Type::TEAMS: return "teams";
        case ExternalIntegration::Type::DISCORD: return "discord";
        case ExternalIntegration::Type::CUSTOM: return "custom";
        default: return "unknown";
    }
}

ExternalIntegration::Type string_to_integration_type(const std::string& str) {
    if (str == "webhook") return ExternalIntegration::Type::WEBHOOK;
    if (str == "rest_api") return ExternalIntegration::Type::REST_API;
    if (str == "mqtt") return ExternalIntegration::Type::MQTT;
    if (str == "email") return ExternalIntegration::Type::EMAIL;
    if (str == "sms") return ExternalIntegration::Type::SMS;
    if (str == "slack") return ExternalIntegration::Type::SLACK;
    if (str == "teams") return ExternalIntegration::Type::TEAMS;
    if (str == "discord") return ExternalIntegration::Type::DISCORD;
    if (str == "custom") return ExternalIntegration::Type::CUSTOM;
    return ExternalIntegration::Type::CUSTOM;
}

std::string webhook_event_to_string(Webhook::Event event) {
    switch (event) {
        case Webhook::Event::JOB_CREATED: return "job_created";
        case Webhook::Event::JOB_STARTED: return "job_started";
        case Webhook::Event::JOB_COMPLETED: return "job_completed";
        case Webhook::Event::JOB_FAILED: return "job_failed";
        case Webhook::Event::JOB_CANCELLED: return "job_cancelled";
        case Webhook::Event::PRINTER_REGISTERED: return "printer_registered";
        case Webhook::Event::PRINTER_STATUS_CHANGED: return "printer_status_changed";
        case Webhook::Event::PRINTER_ERROR: return "printer_error";
        case Webhook::Event::TENANT_CREATED: return "tenant_created";
        case Webhook::Event::TENANT_UPDATED: return "tenant_updated";
        case Webhook::Event::USER_CREATED: return "user_created";
        case Webhook::Event::USER_UPDATED: return "user_updated";
        case Webhook::Event::ANALYTICS_GENERATED: return "analytics_generated";
        case Webhook::Event::ALERT_TRIGGERED: return "alert_triggered";
        case Webhook::Event::CUSTOM: return "custom";
        default: return "unknown";
    }
}

Webhook::Event string_to_webhook_event(const std::string& str) {
    if (str == "job_created") return Webhook::Event::JOB_CREATED;
    if (str == "job_started") return Webhook::Event::JOB_STARTED;
    if (str == "job_completed") return Webhook::Event::JOB_COMPLETED;
    if (str == "job_failed") return Webhook::Event::JOB_FAILED;
    if (str == "job_cancelled") return Webhook::Event::JOB_CANCELLED;
    if (str == "printer_registered") return Webhook::Event::PRINTER_REGISTERED;
    if (str == "printer_status_changed") return Webhook::Event::PRINTER_STATUS_CHANGED;
    if (str == "printer_error") return Webhook::Event::PRINTER_ERROR;
    if (str == "tenant_created") return Webhook::Event::TENANT_CREATED;
    if (str == "tenant_updated") return Webhook::Event::TENANT_UPDATED;
    if (str == "user_created") return Webhook::Event::USER_CREATED;
    if (str == "user_updated") return Webhook::Event::USER_UPDATED;
    if (str == "analytics_generated") return Webhook::Event::ANALYTICS_GENERATED;
    if (str == "alert_triggered") return Webhook::Event::ALERT_TRIGGERED;
    if (str == "custom") return Webhook::Event::CUSTOM;
    return Webhook::Event::CUSTOM;
}

} // namespace enterprise
} // namespace turbo_snail