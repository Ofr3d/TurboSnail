#pragma once

#include <string>
#include <memory>
#include <vector>
#include <queue>
#include <map>
#include <mutex>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <functional>
#include <thread>

#include <boost/asio.hpp>
#include <boost/asio/ssl.hpp>

namespace turbo_snail::network {

// Connection statistics
struct ConnectionStats {
    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point last_used;
    uint64_t requests_served = 0;
    uint64_t bytes_sent = 0;
    uint64_t bytes_received = 0;
    std::chrono::milliseconds average_latency{0};
    int error_count = 0;
    bool is_healthy = true;
};

// Connection pool configuration
struct ConnectionPoolConfig {
    size_t min_connections = 2;
    size_t max_connections = 10;
    std::chrono::seconds connection_timeout{30};
    std::chrono::seconds idle_timeout{300};
    std::chrono::seconds health_check_interval{60};
    std::chrono::seconds max_connection_age{3600};
    bool enable_health_checks = true;
    bool enable_connection_recycling = true;
    bool enable_latency_tracking = true;
    size_t max_requests_per_connection = 1000;
};

// Pool metrics for monitoring
struct PoolMetrics {
    size_t total_connections = 0;
    size_t active_connections = 0;
    size_t idle_connections = 0;
    size_t pending_requests = 0;
    size_t total_requests = 0;
    size_t failed_requests = 0;
    double average_wait_time_ms = 0.0;
    double average_connection_lifetime_ms = 0.0;
    std::chrono::system_clock::time_point last_metrics_update;
};

// Connection interface
class IConnection {
public:
    virtual ~IConnection() = default;

    // Connection management
    virtual bool connect() = 0;
    virtual void disconnect() = 0;
    virtual bool is_connected() const = 0;
    virtual bool is_healthy() const = 0;

    // Communication
    virtual bool send_request(const std::string& method, const std::string& path,
                             const std::string& body, std::string& response) = 0;
    virtual bool send_https_request(const std::string& method, const std::string& path,
                                  const std::string& body, std::string& response) = 0;

    // Properties
    virtual const ConnectionStats& get_stats() const = 0;
    virtual void reset_stats() = 0;
    virtual void mark_unhealthy() = 0;

    // Connection info
    virtual std::string get_endpoint() const = 0;
    virtual std::chrono::system_clock::time_point get_last_used() const = 0;
};

// HTTP connection implementation
class HttpConnection : public IConnection {
public:
    HttpConnection(const std::string& host, int port, bool use_ssl = false);
    ~HttpConnection();

    bool connect() override;
    void disconnect() override;
    bool is_connected() const override;
    bool is_healthy() const override;

    bool send_request(const std::string& method, const std::string& path,
                     const std::string& body, std::string& response) override;
    bool send_https_request(const std::string& method, const std::string& path,
                           const std::string& body, std::string& response) override;

    const ConnectionStats& get_stats() const override { return stats_; }
    void reset_stats() override;
    void mark_unhealthy() override;

    std::string get_endpoint() const override;
    std::chrono::system_clock::time_point get_last_used() const override;

private:
    std::string host_;
    int port_;
    bool use_ssl_;
    std::unique_ptr<boost::asio::io_context> io_context_;
    std::unique_ptr<boost::asio::ip::tcp::socket> socket_;
    std::unique_ptr<boost::asio::ssl::stream<boost::asio::ip::tcp::socket>> ssl_socket_;
    std::unique_ptr<boost::asio::ssl::context> ssl_context_;

    ConnectionStats stats_;
    mutable std::mutex stats_mutex_;

    bool setup_ssl_context();
    bool perform_http_request(const std::string& method, const std::string& path,
                              const std::string& body, std::string& response);
    bool perform_https_request(const std::string& method, const std::string& path,
                               const std::string& body, std::string& response);
};

// Connection pool implementation
class ConnectionPool {
public:
    // Pool entry wrapper
    struct PoolEntry {
        std::unique_ptr<IConnection> connection;
        std::chrono::system_clock::time_point acquired_at;
        std::chrono::system_clock::time_point released_at;
        bool in_use = false;

        PoolEntry(std::unique_ptr<IConnection> conn)
            : connection(std::move(conn))
            , acquired_at(std::chrono::system_clock::now())
            , released_at(std::chrono::system_clock::now()) {}
    };

    // Request result
    struct RequestResult {
        bool success = false;
        std::string response;
        std::string error_message;
        std::chrono::milliseconds latency{0};
        std::string connection_id;
    };

    using ConnectionFactory = std::function<std::unique_ptr<IConnection>(const std::string&, int)>;

    static ConnectionPool& instance();

    // Pool management
    void initialize(const std::string& host, int port, const ConnectionPoolConfig& config = ConnectionPoolConfig{});
    void shutdown();
    void reconfigure(const ConnectionPoolConfig& config);

    // Connection acquisition
    std::shared_ptr<PoolEntry> acquire_connection(std::chrono::milliseconds timeout = std::chrono::milliseconds(5000));
    void release_connection(std::shared_ptr<PoolEntry> entry);
    void return_connection(std::shared_ptr<PoolEntry> entry);

    // Direct request execution
    RequestResult execute_request(const std::string& method, const std::string& path,
                                 const std::string& body = "", std::chrono::milliseconds timeout = std::chrono::milliseconds(30000));
    RequestResult execute_https_request(const std::string& method, const std::string& path,
                                       const std::string& body = "", std::chrono::milliseconds timeout = std::chrono::milliseconds(30000));

    // Connection factory
    void set_connection_factory(ConnectionFactory factory);

    // Health checks
    void start_health_checks();
    void stop_health_checks();
    bool perform_health_check(IConnection* connection);

    // Metrics and monitoring
    PoolMetrics get_metrics() const;
    std::vector<ConnectionStats> get_connection_stats() const;
    void update_metrics();

    // Pool management
    size_t get_pool_size() const;
    size_t get_active_connections() const;
    size_t get_idle_connections() const;
    size_t get_pending_requests() const;

    // Cleanup and maintenance
    void cleanup_idle_connections();
    void cleanup_expired_connections();
    void recycle_connection(std::shared_ptr<PoolEntry> entry);

    // Configuration
    const ConnectionPoolConfig& get_config() const;
    void set_config(const ConnectionPoolConfig& config);

private:
    ConnectionPool() = default;
    ~ConnectionPool();

    std::string host_;
    int port_;
    ConnectionPoolConfig config_;
    ConnectionFactory connection_factory_;

    // Connection storage
    std::vector<std::shared_ptr<PoolEntry>> connections_;
    std::queue<std::shared_ptr<PoolEntry>> idle_connections_;
    std::queue<std::pair<std::promise<std::shared_ptr<PoolEntry>>, std::chrono::system_clock::time_point>> pending_requests_;

    // Synchronization
    mutable std::mutex pool_mutex_;
    std::condition_variable connection_available_;
    std::atomic<bool> running_{false};

    // Background threads
    std::thread health_check_thread_;
    std::thread cleanup_thread_;
    std::thread metrics_thread_;

    // Metrics
    mutable std::mutex metrics_mutex_;
    PoolMetrics metrics_;
    std::chrono::system_clock::time_point last_health_check_;
    std::chrono::system_clock::time_point last_cleanup_;

    // Private methods
    std::unique_ptr<IConnection> create_connection();
    std::shared_ptr<PoolEntry> create_pool_entry();
    bool should_recycle_connection(const PoolEntry& entry) const;
    void remove_connection(std::shared_ptr<PoolEntry> entry);
    void background_health_check();
    void background_cleanup();
    void background_metrics_update();
    void update_request_metrics(const RequestResult& result, std::chrono::milliseconds wait_time);
};

// Rate limiter for API protection
class RateLimiter {
public:
    struct RateLimitConfig {
        int max_requests_per_minute = 60;
        int max_requests_per_hour = 1000;
        int max_requests_per_day = 10000;
        bool enable_burst_protection = true;
        int burst_size = 10;
    };

    static RateLimiter& instance();

    // Rate limiting
    bool is_allowed(const std::string& client_id);
    bool is_allowed(const std::string& client_id, const RateLimitConfig& config);
    void record_request(const std::string& client_id);
    void reset_limits(const std::string& client_id);

    // Configuration
    void set_default_config(const RateLimitConfig& config);
    void set_client_config(const std::string& client_id, const RateLimitConfig& config);

    // Query limits
    int get_remaining_requests(const std::string& client_id);
    std::chrono::system_clock::time_point get_reset_time(const std::string& client_id);

    // Statistics
    int get_total_requests(const std::string& client_id);
    int get_blocked_requests(const std::string& client_id);

private:
    RateLimiter() = default;

    struct ClientRateLimit {
        RateLimitConfig config;
        std::vector<std::chrono::system_clock::time_point> requests;
        int blocked_count = 0;
        std::chrono::system_clock::time_point last_reset;
    };

    RateLimitConfig default_config_;
    std::map<std::string, ClientRateLimit> client_limits_;
    std::mutex mutex_;

    void cleanup_old_requests(ClientRateLimit& limit);
    bool is_rate_limited(const ClientRateLimit& limit);
};

// Request queue for async processing
class RequestQueue {
public:
    struct Request {
        std::string id;
        std::string method;
        std::string path;
        std::string body;
        std::function<void(const RequestResult&)> callback;
        std::chrono::system_clock::time_point created_at;
        std::chrono::milliseconds timeout;
        int priority = 0;
        bool https = false;
    };

    static RequestQueue& instance();

    // Queue management
    void initialize(size_t worker_threads = 4);
    void shutdown();
    void enqueue_request(const Request& request);
    void enqueue_priority_request(const Request& request);

    // Configuration
    void set_max_queue_size(size_t size);
    void set_worker_threads(size_t count);
    void set_timeout(std::chrono::milliseconds timeout);

    // Statistics
    size_t get_queue_size() const;
    size_t get_pending_requests() const;
    size_t get_completed_requests() const;
    size_t get_failed_requests() const;

private:
    RequestQueue() = default;
    ~RequestQueue();

    std::queue<Request> request_queue_;
    std::priority_queue<Request, std::vector<Request>, std::function<bool(const Request&, const Request&)>> priority_queue_;
    std::vector<std::thread> worker_threads_;

    mutable std::mutex queue_mutex_;
    std::condition_variable queue_condition_;
    std::atomic<bool> running_{false};

    size_t max_queue_size_ = 1000;
    size_t worker_count_ = 4;
    std::chrono::milliseconds default_timeout_{30000};

    // Statistics
    std::atomic<size_t> total_requests_{0};
    std::atomic<size_t> completed_requests_{0};
    std::atomic<size_t> failed_requests_{0};

    void worker_thread();
    void process_request(const Request& request);
    RequestResult execute_request_internal(const Request& request);
};

// Load balancer for multiple printer connections
class LoadBalancer {
public:
    enum class LoadBalancingStrategy {
        ROUND_ROBIN,
        LEAST_CONNECTIONS,
        WEIGHTED_ROUND_ROBIN,
        LEAST_LATENCY,
        HEALTH_BASED
    };

    struct Backend {
        std::string id;
        std::string host;
        int port;
        int weight = 1;
        bool healthy = true;
        double current_load = 0.0;
        std::chrono::milliseconds average_latency{0};
        std::chrono::system_clock::time_point last_health_check;
    };

    static LoadBalancer& instance();

    // Backend management
    void add_backend(const Backend& backend);
    void remove_backend(const std::string& backend_id);
    void update_backend_health(const std::string& backend_id, bool healthy);
    void update_backend_metrics(const std::string& backend_id, double load, std::chrono::milliseconds latency);

    // Load balancing
    std::shared_ptr<Backend> select_backend();
    std::shared_ptr<Backend> select_backend(LoadBalancingStrategy strategy);

    // Configuration
    void set_strategy(LoadBalancingStrategy strategy);
    void enable_health_checking(bool enable);
    void set_health_check_interval(std::chrono::seconds interval);

    // Statistics
    std::vector<Backend> get_backends() const;
    std::map<std::string, int> get_request_distribution() const;
    double get_average_response_time() const;

private:
    LoadBalancer() = default;

    LoadBalancingStrategy strategy_ = LoadBalancingStrategy::ROUND_ROBIN;
    bool health_checking_enabled_ = true;
    std::chrono::seconds health_check_interval_{30};

    std::vector<Backend> backends_;
    std::map<std::string, int> request_counts_;
    std::atomic<size_t> current_index_{0};

    mutable std::mutex backends_mutex_;
    std::thread health_check_thread_;

    void health_check_worker();
    std::shared_ptr<Backend> select_round_robin();
    std::shared_ptr<Backend> select_least_connections();
    std::shared_ptr<Backend> select_weighted_round_robin();
    std::shared_ptr<Backend> select_least_latency();
    std::shared_ptr<Backend> select_health_based();
};

} // namespace turbo_snail::network