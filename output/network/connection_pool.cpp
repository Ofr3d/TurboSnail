#include "network/connection_pool.hpp"
#include <boost/asio.hpp>
#include <boost/beast.hpp>
#include <boost/beast/ssl.hpp>
#include <nlohmann/json.hpp>
#include <algorithm>
#include <cmath>
#include <random>

namespace turbo_snail::network {

// ConnectionPool implementation
ConnectionPool& ConnectionPool::instance() {
    static ConnectionPool instance;
    return instance;
}

void ConnectionPool::initialize(const ConnectionPoolConfig& config) {
    std::lock_guard<std::mutex> lock(pool_mutex_);
    config_ = config;

    // Initialize SSL context if needed
    if (config_.use_ssl) {
        ssl_context_ = std::make_unique<boost::asio::ssl::context>(boost::asio::ssl::context::tlsv12);
        ssl_context_->set_options(
            boost::asio::ssl::context::default_workarounds |
            boost::asio::ssl::context::no_sslv2 |
            boost::asio::ssl::context::no_sslv3 |
            boost::asio::ssl::context::single_dh_use
        );

        if (!config_.ssl_cert_path.empty()) {
            ssl_context_->use_certificate_chain_file(config_.ssl_cert_path);
            ssl_context_->use_private_key_file(config_.ssl_key_path, boost::asio::ssl::context::pem);
        }

        if (!config_.ssl_ca_path.empty()) {
            ssl_context_->load_verify_file(config_.ssl_ca_path);
        }
    }

    // Start maintenance thread
    running_ = true;
    maintenance_thread_ = std::thread(&ConnectionPool::maintenance_worker, this);

    initialized_ = true;
}

void ConnectionPool::shutdown() {
    std::lock_guard<std::mutex> lock(pool_mutex_);

    running_ = false;
    if (maintenance_thread_.joinable()) {
        maintenance_thread_.join();
    }

    // Close all connections
    for (auto& [endpoint, pool] : pools_) {
        std::lock_guard<std::mutex> pool_lock(pool.mutex);
        for (auto& entry : pool.connections) {
            close_connection(*entry);
        }
        pool.connections.clear();
    }

    pools_.clear();
    initialized_ = false;
}

std::shared_ptr<ConnectionPool::PoolEntry> ConnectionPool::get_connection(
    const std::string& host, int port, bool use_ssl) {

    if (!initialized_) {
        throw std::runtime_error("Connection pool not initialized");
    }

    std::string endpoint = create_endpoint_key(host, port, use_ssl);
    std::lock_guard<std::mutex> lock(pool_mutex_);

    auto& pool = pools_[endpoint];

    std::lock_guard<std::mutex> pool_lock(pool.mutex);

    // Clean up expired connections
    cleanup_expired_connections(pool);

    // Find an available connection
    auto it = std::find_if(pool.connections.begin(), pool.connections.end(),
        [](const auto& entry) { return !entry->in_use && entry->is_healthy; });

    if (it != pool.connections.end()) {
        // Found available connection
        (*it)->in_use = true;
        (*it)->last_used = std::chrono::system_clock::now();
        return *it;
    }

    // Check if we can create a new connection
    if (pool.connections.size() < config_.max_connections_per_endpoint) {
        auto entry = create_connection(host, port, use_ssl);
        if (entry) {
            entry->in_use = true;
            pool.connections.push_back(entry);
            return entry;
        }
    }

    // Pool is full, wait for a connection to be released
    throw std::runtime_error("Connection pool exhausted for endpoint: " + endpoint);
}

void ConnectionPool::release_connection(std::shared_ptr<PoolEntry> connection) {
    if (!connection) {
        return;
    }

    std::lock_guard<std::mutex> lock(pool_mutex_);
    std::string endpoint = connection->endpoint;

    auto pool_it = pools_.find(endpoint);
    if (pool_it == pools_.end()) {
        return;
    }

    std::lock_guard<std::mutex> pool_lock(pool_it->second.mutex);

    connection->in_use = false;
    connection->last_used = std::chrono::system_clock::now();

    // Update connection health
    connection->is_healthy = test_connection_health(connection);
}

void ConnectionPool::close_connection(std::shared_ptr<PoolEntry> connection) {
    if (!connection) {
        return;
    }

    std::lock_guard<std::mutex> lock(pool_mutex_);
    std::string endpoint = connection->endpoint;

    auto pool_it = pools_.find(endpoint);
    if (pool_it == pools_.end()) {
        return;
    }

    std::lock_guard<std::mutex> pool_lock(pool_it->second.mutex);

    // Remove from pool and close
    auto& connections = pool_it->second.connections;
    auto it = std::find(connections.begin(), connections.end(), connection);
    if (it != connections.end()) {
        close_connection(*connection);
        connections.erase(it);
    }
}

RequestResult ConnectionPool::execute_request(
    const std::string& method,
    const std::string& path,
    const std::string& body,
    std::chrono::milliseconds timeout) {

    if (!initialized_) {
        throw std::runtime_error("Connection pool not initialized");
    }

    // Parse URL to extract host and port
    auto [host, port, use_ssl] = parse_url(path);

    // Get connection from pool
    auto connection = get_connection(host, port, use_ssl);

    try {
        // Execute request
        auto result = execute_request_on_connection(connection, method, path, body, timeout);

        // Release connection back to pool
        release_connection(connection);

        return result;
    } catch (const std::exception& e) {
        // Mark connection as unhealthy
        connection->is_healthy = false;
        close_connection(connection);

        // Retry with new connection if configured
        if (config_.enable_retry && connection->retry_count < config_.max_retry_attempts) {
            connection->retry_count++;
            return execute_request(method, path, body, timeout);
        }

        throw;
    }
}

ConnectionPool::PoolStats ConnectionPool::get_stats() const {
    std::lock_guard<std::mutex> lock(pool_mutex_);

    PoolStats stats;
    stats.total_connections = 0;
    stats.active_connections = 0;
    stats.idle_connections = 0;
    stats.total_requests = total_requests_.load();
    stats.failed_requests = failed_requests_.load();

    for (const auto& [endpoint, pool] : pools_) {
        std::lock_guard<std::mutex> pool_lock(pool.mutex);

        for (const auto& entry : pool.connections) {
            stats.total_connections++;
            if (entry->in_use) {
                stats.active_connections++;
            } else {
                stats.idle_connections++;
            }
        }
    }

    return stats;
}

std::map<std::string, ConnectionPool::PoolStats> ConnectionPool::get_endpoint_stats() const {
    std::lock_guard<std::mutex> lock(pool_mutex_);

    std::map<std::string, PoolStats> endpoint_stats;

    for (const auto& [endpoint, pool] : pools_) {
        std::lock_guard<std::mutex> pool_lock(pool.mutex);

        PoolStats stats;
        stats.total_connections = pool.connections.size();
        stats.active_connections = 0;
        stats.idle_connections = 0;

        for (const auto& entry : pool.connections) {
            if (entry->in_use) {
                stats.active_connections++;
            } else {
                stats.idle_connections++;
            }
        }

        endpoint_stats[endpoint] = stats;
    }

    return endpoint_stats;
}

void ConnectionPool::clear_idle_connections() {
    std::lock_guard<std::mutex> lock(pool_mutex_);

    for (auto& [endpoint, pool] : pools_) {
        std::lock_guard<std::mutex> pool_lock(pool.mutex);

        auto it = pool.connections.begin();
        while (it != pool.connections.end()) {
            if (!(*it)->in_use && (*it)->is_healthy) {
                auto idle_time = std::chrono::system_clock::now() - (*it)->last_used;
                if (idle_time > config_.connection_idle_timeout) {
                    close_connection(*(*it));
                    it = pool.connections.erase(it);
                } else {
                    ++it;
                }
            } else {
                ++it;
            }
        }
    }
}

void ConnectionPool::clear_all_connections() {
    std::lock_guard<std::mutex> lock(pool_mutex_);

    for (auto& [endpoint, pool] : pools_) {
        std::lock_guard<std::mutex> pool_lock(pool.mutex);

        for (auto& entry : pool.connections) {
            close_connection(*entry);
        }
        pool.connections.clear();
    }

    pools_.clear();
}

std::shared_ptr<ConnectionPool::PoolEntry> ConnectionPool::create_connection(
    const std::string& host, int port, bool use_ssl) {

    auto entry = std::make_shared<PoolEntry>();
    entry->endpoint = create_endpoint_key(host, port, use_ssl);
    entry->host = host;
    entry->port = port;
    entry->use_ssl = use_ssl;
    entry->created_at = std::chrono::system_clock::now();
    entry->last_used = entry->created_at;
    entry->in_use = false;
    entry->is_healthy = true;
    entry->retry_count = 0;

    try {
        // Create IO context
        entry->io_context = std::make_unique<boost::asio::io_context>();

        // Create resolver
        entry->resolver = std::make_unique<boost::asio::ip::tcp::resolver>(*entry->io_context);

        // Resolve host
        auto results = entry->resolver->resolve(host, std::to_string(port));

        // Create socket
        if (use_ssl && ssl_context_) {
            entry->ssl_socket = std::make_unique<boost::asio::ssl::stream<boost::asio::ip::tcp::socket>>(
                *entry->io_context, *ssl_context_);
            entry->ssl_socket->lowest_layer().connect(*results.begin());
            entry->ssl_socket->handshake(boost::asio::ssl::stream_base::client);
        } else {
            entry->socket = std::make_unique<boost::asio::ip::tcp::socket>(*entry->io_context);
            entry->socket->connect(*results.begin());
        }

        return entry;
    } catch (const std::exception& e) {
        close_connection(*entry);
        return nullptr;
    }
}

void ConnectionPool::close_connection(PoolEntry& entry) {
    try {
        if (entry.ssl_socket) {
            entry.ssl_socket->shutdown();
            entry.ssl_socket->lowest_layer().close();
        } else if (entry.socket) {
            entry.socket->shutdown(boost::asio::ip::tcp::socket::shutdown_both);
            entry.socket->close();
        }
    } catch (const std::exception&) {
        // Ignore errors during close
    }
}

bool ConnectionPool::test_connection_health(std::shared_ptr<PoolEntry> connection) {
    try {
        // Simple health check - send a small request
        if (connection->ssl_socket) {
            boost::asio::write(*connection->ssl_socket, boost::asio::buffer("GET / HTTP/1.1\r\nHost: " + connection->host + "\r\n\r\n"));
        } else if (connection->socket) {
            boost::asio::write(*connection->socket, boost::asio::buffer("GET / HTTP/1.1\r\nHost: " + connection->host + "\r\n\r\n"));
        }

        return true;
    } catch (const std::exception&) {
        return false;
    }
}

RequestResult ConnectionPool::execute_request_on_connection(
    std::shared_ptr<PoolEntry> connection,
    const std::string& method,
    const std::string& path,
    const std::string& body,
    std::chrono::milliseconds timeout) {

    auto start_time = std::chrono::steady_clock::now();

    try {
        // Build HTTP request
        boost::beast::http::request<boost::beast::http::string_body> request;
        request.method(boost::beast::http::string_to_verb(method));
        request.target(path);
        request.version(11);
        request.set(boost::beast::http::field::host, connection->host);
        request.set(boost::beast::http::field::user_agent, "TurboSnail/1.0");
        request.set(boost::beast::http::field::accept, "application/json");

        if (!body.empty()) {
            request.body() = body;
            request.set(boost::beast::http::field::content_length, std::to_string(body.size()));
            request.set(boost::beast::http::field::content_type, "application/json");
        }

        // Send request
        if (connection->ssl_socket) {
            boost::beast::http::write(*connection->ssl_socket, request);
        } else {
            boost::beast::http::write(*connection->socket, request);
        }

        // Read response
        boost::beast::flat_buffer buffer;
        boost::beast::http::response<boost::beast::http::string_body> response;

        if (connection->ssl_socket) {
            boost::beast::http::read(*connection->ssl_socket, buffer, response);
        } else {
            boost::beast::http::read(*connection->socket, buffer, response);
        }

        auto end_time = std::chrono::steady_clock::now();
        auto latency = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

        // Create result
        RequestResult result;
        result.success = (response.result_int() >= 200 && response.result_int() < 300);
        result.status_code = response.result_int();
        result.response_data = response.body();
        result.error_message = result.success ? "" : "HTTP " + std::to_string(response.result_int());
        result.latency = latency;

        // Update metrics
        total_requests_++;
        if (!result.success) {
            failed_requests_++;
        }

        return result;
    } catch (const std::exception& e) {
        auto end_time = std::chrono::steady_clock::now();
        auto latency = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

        RequestResult result;
        result.success = false;
        result.status_code = 0;
        result.response_data = "";
        result.error_message = e.what();
        result.latency = latency;

        total_requests_++;
        failed_requests_++;

        return result;
    }
}

void ConnectionPool::cleanup_expired_connections(ConnectionPoolData& pool) {
    auto now = std::chrono::system_clock::now();
    auto it = pool.connections.begin();

    while (it != pool.connections.end()) {
        auto idle_time = now - (*it)->last_used;
        if (idle_time > config_.connection_idle_timeout || !(*it)->is_healthy) {
            close_connection(*(*it));
            it = pool.connections.erase(it);
        } else {
            ++it;
        }
    }
}

void ConnectionPool::maintenance_worker() {
    while (running_) {
        std::this_thread::sleep_for(std::chrono::minutes(1));

        if (!running_) {
            break;
        }

        clear_idle_connections();
    }
}

std::string ConnectionPool::create_endpoint_key(const std::string& host, int port, bool use_ssl) {
    return host + ":" + std::to_string(port) + (use_ssl ? "s" : "");
}

std::tuple<std::string, int, bool> ConnectionPool::parse_url(const std::string& url) {
    // Simple URL parsing - extract host and port
    size_t protocol_pos = url.find("://");
    std::string remaining = (protocol_pos == std::string::npos) ? url : url.substr(protocol_pos + 3);

    size_t path_pos = remaining.find('/');
    std::string host_port = (path_pos == std::string::npos) ? remaining : remaining.substr(0, path_pos);

    size_t port_pos = host_port.find(':');
    std::string host = (port_pos == std::string::npos) ? host_port : host_port.substr(0, port_pos);
    int port = (port_pos == std::string::npos) ? 80 : std::stoi(host_port.substr(port_pos + 1));
    bool use_ssl = (protocol_pos != std::string::npos && url.substr(0, protocol_pos) == "https");

    if (use_ssl && port == 80) {
        port = 443;
    }

    return {host, port, use_ssl};
}

// RateLimiter implementation
RateLimiter& RateLimiter::instance() {
    static RateLimiter instance;
    return instance;
}

void RateLimiter::initialize(const RateLimiterConfig& config) {
    std::lock_guard<std::mutex> lock(config_mutex_);
    config_ = config;

    // Start cleanup thread
    running_ = true;
    cleanup_thread_ = std::thread(&RateLimiter::cleanup_worker, this);
}

void RateLimiter::shutdown() {
    std::lock_guard<std::mutex> lock(config_mutex_);

    running_ = false;
    if (cleanup_thread_.joinable()) {
        cleanup_thread_.join();
    }
}

bool RateLimiter::is_allowed(const std::string& key, int cost) {
    std::lock_guard<std::mutex> lock(limiter_mutex_);

    auto now = std::chrono::system_clock::now();
    auto& bucket = buckets_[key];

    // Clean up old timestamps
    while (!bucket.timestamps.empty() &&
           now - bucket.timestamps.front() > config_.window_size) {
        bucket.timestamps.pop();
    }

    // Check if we have enough tokens
    if (bucket.timestamps.size() + cost <= config_.max_requests) {
        for (int i = 0; i < cost; i++) {
            bucket.timestamps.push(now);
        }
        return true;
    }

    return false;
}

std::chrono::milliseconds RateLimiter::get_time_until_next_allowed(const std::string& key, int cost) {
    std::lock_guard<std::mutex> lock(limiter_mutex_);

    auto it = buckets_.find(key);
    if (it == buckets_.end()) {
        return std::chrono::milliseconds(0);
    }

    auto& bucket = it->second;
    auto now = std::chrono::system_clock::now();

    // Clean up old timestamps
    while (!bucket.timestamps.empty() &&
           now - bucket.timestamps.front() > config_.window_size) {
        bucket.timestamps.pop();
    }

    if (bucket.timestamps.size() + cost <= config_.max_requests) {
        return std::chrono::milliseconds(0);
    }

    if (bucket.timestamps.empty()) {
        return std::chrono::milliseconds(0);
    }

    auto oldest_time = bucket.timestamps.front();
    auto time_until_available = (oldest_time + config_.window_size) - now;

    return std::chrono::duration_cast<std::chrono::milliseconds>(time_until_available);
}

void RateLimiter::reset_bucket(const std::string& key) {
    std::lock_guard<std::mutex> lock(limiter_mutex_);
    buckets_.erase(key);
}

RateLimiter::RateLimiterStats RateLimiter::get_stats() const {
    std::lock_guard<std::mutex> lock(limiter_mutex_);

    RateLimiterStats stats;
    stats.total_buckets = buckets_.size();
    stats.active_buckets = 0;
    stats.total_requests = total_requests_.load();
    stats.rejected_requests = rejected_requests_.load();

    auto now = std::chrono::system_clock::now();

    for (const auto& [key, bucket] : buckets_) {
        if (!bucket.timestamps.empty()) {
            auto age = now - bucket.timestamps.front();
            if (age <= config_.window_size) {
                stats.active_buckets++;
            }
        }
    }

    return stats;
}

void RateLimiter::cleanup_worker() {
    while (running_) {
        std::this_thread::sleep_for(std::chrono::minutes(5));

        if (!running_) {
            break;
        }

        cleanup_expired_buckets();
    }
}

void RateLimiter::cleanup_expired_buckets() {
    std::lock_guard<std::mutex> lock(limiter_mutex_);

    auto now = std::chrono::system_clock::now();
    auto it = buckets_.begin();

    while (it != buckets_.end()) {
        if (it->second.timestamps.empty() ||
            now - it->second.timestamps.front() > config_.window_size * 2) {
            it = buckets_.erase(it);
        } else {
            ++it;
        }
    }
}

// RequestQueue implementation
RequestQueue& RequestQueue::instance() {
    static RequestQueue instance;
    return instance;
}

void RequestQueue::initialize(const RequestQueueConfig& config) {
    std::lock_guard<std::mutex> lock(queue_mutex_);
    config_ = config;

    // Start worker threads
    running_ = true;
    for (int i = 0; i < config_.worker_threads; i++) {
        worker_threads_.emplace_back(&RequestQueue::worker, this);
    }
}

void RequestQueue::shutdown() {
    std::lock_guard<std::mutex> lock(queue_mutex_);

    running_ = false;
    queue_condition_.notify_all();

    for (auto& thread : worker_threads_) {
        if (thread.joinable()) {
            thread.join();
        }
    }

    worker_threads_.clear();
}

std::future<RequestResult> RequestQueue::enqueue_request(
    const std::string& method,
    const std::string& path,
    const std::string& body,
    std::chrono::milliseconds timeout) {

    if (!initialized_) {
        throw std::runtime_error("Request queue not initialized");
    }

    auto promise = std::make_shared<std::promise<RequestResult>>();
    auto future = promise->get_future();

    QueueRequest request;
    request.method = method;
    request.path = path;
    request.body = body;
    request.timeout = timeout;
    request.promise = promise;
    request.enqueued_at = std::chrono::system_clock::now();

    {
        std::lock_guard<std::mutex> lock(queue_mutex_);

        if (queue_.size() >= config_.max_queue_size) {
            request.promise->set_value(RequestResult{
                false, 0, "", "Queue full", std::chrono::milliseconds(0)
            });
            return future;
        }

        queue_.push(request);
        queue_condition_.notify_one();
    }

    return future;
}

RequestQueue::QueueStats RequestQueue::get_stats() const {
    std::lock_guard<std::mutex> lock(queue_mutex_);

    QueueStats stats;
    stats.queue_size = queue_.size();
    stats.max_queue_size = config_.max_queue_size;
    stats.active_workers = worker_threads_.size();
    stats.total_requests = total_requests_.load();
    stats.completed_requests = completed_requests_.load();
    stats.failed_requests = failed_requests_.load();
    stats.average_queue_time = average_queue_time_.load();

    return stats;
}

void RequestQueue::worker() {
    while (running_) {
        QueueRequest request;

        {
            std::lock_guard<std::mutex> lock(queue_mutex_);

            if (queue_.empty()) {
                queue_condition_.wait(lock, [this] { return !running_ || !queue_.empty(); });
                if (!running_) {
                    break;
                }
            }

            if (!queue_.empty()) {
                request = queue_.front();
                queue_.pop();
            }
        }

        if (request.promise) {
            process_request(request);
        }
    }
}

void RequestQueue::process_request(const QueueRequest& request) {
    auto start_time = std::chrono::steady_clock::now();
    auto queue_time = start_time - request.enqueued_at;

    try {
        // Execute request using connection pool
        auto result = ConnectionPool::instance().execute_request(
            request.method, request.path, request.body, request.timeout);

        auto end_time = std::chrono::steady_clock::now();
        auto processing_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

        result.queue_time = queue_time;
        result.processing_time = processing_time;

        request.promise->set_value(result);

        total_requests_++;
        completed_requests_++;

        // Update average queue time
        auto current_avg = average_queue_time_.load();
        auto new_avg = (current_avg * (completed_requests_.load() - 1) +
                       std::chrono::duration_cast<std::chrono::milliseconds>(queue_time).count()) /
                      completed_requests_.load();
        average_queue_time_.store(new_avg);

    } catch (const std::exception& e) {
        RequestResult result;
        result.success = false;
        result.status_code = 0;
        result.response_data = "";
        result.error_message = e.what();
        result.latency = std::chrono::milliseconds(0);
        result.queue_time = queue_time;
        result.processing_time = std::chrono::milliseconds(0);

        request.promise->set_value(result);

        total_requests_++;
        failed_requests_++;
    }
}

// LoadBalancer implementation
LoadBalancer& LoadBalancer::instance() {
    static LoadBalancer instance;
    return instance;
}

void LoadBalancer::initialize(const LoadBalancerConfig& config) {
    std::lock_guard<std::mutex> lock(config_mutex_);
    config_ = config;

    // Start health check thread
    running_ = true;
    health_check_thread_ = std::thread(&LoadBalancer::health_check_worker, this);
}

void LoadBalancer::shutdown() {
    std::lock_guard<std::mutex> lock(config_mutex_);

    running_ = false;
    if (health_check_thread_.joinable()) {
        health_check_thread_.join();
    }
}

void LoadBalancer::add_endpoint(const std::string& endpoint, const EndpointInfo& info) {
    std::lock_guard<std::mutex> lock(endpoints_mutex_);

    endpoints_[endpoint] = info;
    endpoints_[endpoint].current_connections = 0;
    endpoints_[endpoint].health_status = HealthStatus::HEALTHY;
    endpoints_[endpoint].last_health_check = std::chrono::system_clock::now();
}

void LoadBalancer::remove_endpoint(const std::string& endpoint) {
    std::lock_guard<std::mutex> lock(endpoints_mutex_);
    endpoints_.erase(endpoint);
}

std::string LoadBalancer::select_endpoint(LoadBalancingStrategy strategy) {
    std::lock_guard<std::mutex> lock(endpoints_mutex_);

    if (endpoints_.empty()) {
        throw std::runtime_error("No endpoints available");
    }

    // Filter healthy endpoints
    std::vector<std::string> healthy_endpoints;
    for (const auto& [endpoint, info] : endpoints_) {
        if (info.health_status == HealthStatus::HEALTHY) {
            healthy_endpoints.push_back(endpoint);
        }
    }

    if (healthy_endpoints.empty()) {
        throw std::runtime_error("No healthy endpoints available");
    }

    switch (strategy) {
        case LoadBalancingStrategy::ROUND_ROBIN:
            return select_round_robin(healthy_endpoints);
        case LoadBalancingStrategy::LEAST_CONNECTIONS:
            return select_least_connections(healthy_endpoints);
        case LoadBalancingStrategy::FASTEST_RESPONSE:
            return select_fastest_response(healthy_endpoints);
        case LoadBalancingStrategy::RANDOM:
            return select_random(healthy_endpoints);
        default:
            return select_round_robin(healthy_endpoints);
    }
}

LoadBalancer::EndpointInfo LoadBalancer::get_endpoint_info(const std::string& endpoint) const {
    std::lock_guard<std::mutex> lock(endpoints_mutex_);

    auto it = endpoints_.find(endpoint);
    if (it == endpoints_.end()) {
        throw std::runtime_error("Endpoint not found: " + endpoint);
    }

    return it->second;
}

std::map<std::string, LoadBalancer::EndpointInfo> LoadBalancer::get_all_endpoints() const {
    std::lock_guard<std::mutex> lock(endpoints_mutex_);
    return endpoints_;
}

LoadBalancer::LoadBalancerStats LoadBalancer::get_stats() const {
    std::lock_guard<std::mutex> lock(endpoints_mutex_);

    LoadBalancerStats stats;
    stats.total_endpoints = endpoints_.size();
    stats.healthy_endpoints = 0;
    stats.unhealthy_endpoints = 0;
    stats.total_requests = total_requests_.load();

    for (const auto& [endpoint, info] : endpoints_) {
        if (info.health_status == HealthStatus::HEALTHY) {
            stats.healthy_endpoints++;
        } else {
            stats.unhealthy_endpoints++;
        }
    }

    return stats;
}

void LoadBalancer::update_endpoint_health(const std::string& endpoint, bool is_healthy) {
    std::lock_guard<std::mutex> lock(endpoints_mutex_);

    auto it = endpoints_.find(endpoint);
    if (it != endpoints_.end()) {
        it->second.health_status = is_healthy ? HealthStatus::HEALTHY : HealthStatus::UNHEALTHY;
        it->second.last_health_check = std::chrono::system_clock::now();
    }
}

void LoadBalancer::record_request(const std::string& endpoint, bool success, std::chrono::milliseconds latency) {
    std::lock_guard<std::mutex> lock(endpoints_mutex_);

    auto it = endpoints_.find(endpoint);
    if (it != endpoints_.end()) {
        it->second.total_requests++;
        it->second.current_connections--;

        if (success) {
            it->second.successful_requests++;
        }

        // Update average latency
        auto current_avg = it->second.average_latency.count();
        auto request_count = it->second.total_requests;
        auto new_avg = (current_avg * (request_count - 1) + latency.count()) / request_count;
        it->second.average_latency = std::chrono::milliseconds(static_cast<long>(new_avg));
    }

    total_requests_++;
}

void LoadBalancer::health_check_worker() {
    while (running_) {
        std::this_thread::sleep_for(config_.health_check_interval);

        if (!running_) {
            break;
        }

        perform_health_checks();
    }
}

void LoadBalancer::perform_health_checks() {
    std::lock_guard<std::mutex> lock(endpoints_mutex_);

    auto now = std::chrono::system_clock::now();

    for (auto& [endpoint, info] : endpoints_) {
        // Skip if recently checked
        if (now - info.last_health_check < config_.health_check_interval) {
            continue;
        }

        bool is_healthy = test_endpoint_health(endpoint, info);
        info.health_status = is_healthy ? HealthStatus::HEALTHY : HealthStatus::UNHEALTHY;
        info.last_health_check = now;
    }
}

bool LoadBalancer::test_endpoint_health(const std::string& endpoint, const EndpointInfo& info) {
    try {
        // Parse endpoint to get host and port
        size_t colon_pos = endpoint.find(':');
        if (colon_pos == std::string::npos) {
            return false;
        }

        std::string host = endpoint.substr(0, colon_pos);
        int port = std::stoi(endpoint.substr(colon_pos + 1));

        // Try to connect to endpoint
        boost::asio::io_context io_context;
        boost::asio::ip::tcp::socket socket(io_context);
        boost::asio::ip::tcp::resolver resolver(io_context);

        auto results = resolver.resolve(host, std::to_string(port));
        boost::system::error_code ec;
        socket.connect(*results.begin(), ec);

        if (!ec) {
            socket.close();
            return true;
        }

        return false;
    } catch (const std::exception&) {
        return false;
    }
}

std::string LoadBalancer::select_round_robin(const std::vector<std::string>& endpoints) {
    static size_t index = 0;
    if (index >= endpoints.size()) {
        index = 0;
    }
    return endpoints[index++];
}

std::string LoadBalancer::select_least_connections(const std::vector<std::string>& endpoints) {
    std::string selected = endpoints[0];
    int min_connections = endpoints_[selected].current_connections;

    for (size_t i = 1; i < endpoints.size(); i++) {
        const auto& endpoint = endpoints[i];
        int connections = endpoints_[endpoint].current_connections;
        if (connections < min_connections) {
            min_connections = connections;
            selected = endpoint;
        }
    }

    return selected;
}

std::string LoadBalancer::select_fastest_response(const std::vector<std::string>& endpoints) {
    std::string selected = endpoints[0];
    auto fastest_latency = endpoints_[selected].average_latency;

    for (size_t i = 1; i < endpoints.size(); i++) {
        const auto& endpoint = endpoints[i];
        auto latency = endpoints_[endpoint].average_latency;
        if (latency < fastest_latency) {
            fastest_latency = latency;
            selected = endpoint;
        }
    }

    return selected;
}

std::string LoadBalancer::select_random(const std::vector<std::string>& endpoints) {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    std::uniform_int_distribution<size_t> dist(0, endpoints.size() - 1);
    return endpoints[dist(gen)];
}

} // namespace turbo_snail::network