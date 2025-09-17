#pragma once

#include <string>
#include <memory>
#include <vector>
#include <map>
#include <chrono>
#include <mutex>
#include <atomic>
#include <functional>
#include <thread>
#include <condition_variable>

#include <boost/asio.hpp>

namespace turbo_snail::error_handling {

// Circuit breaker states
enum class CircuitState {
    CLOSED,      // Normal operation, requests pass through
    OPEN,        // Circuit is open, requests fail fast
    HALF_OPEN    // Circuit is half-open, testing if service is healthy
};

// Error types for circuit breaker
enum class ErrorType {
    TIMEOUT,
    CONNECTION_ERROR,
    HTTP_ERROR,
    AUTHENTICATION_ERROR,
    RATE_LIMIT_EXCEEDED,
    SERVER_ERROR,
    NETWORK_ERROR,
    UNKNOWN_ERROR
};

// Circuit breaker event
struct CircuitEvent {
    enum class Type {
        STATE_CHANGE,
        ERROR_OCCURRED,
        SUCCESS_OCCURRED,
        THRESHOLD_REACHED,
        TIMEOUT_OCCURRED,
        RESET_ATTEMPT
    };

    Type type;
    std::chrono::system_clock::time_point timestamp;
    CircuitState old_state;
    CircuitState new_state;
    ErrorType error_type;
    std::string error_message;
    int failure_count;
    int success_count;
};

// Circuit breaker configuration
struct CircuitBreakerConfig {
    // Thresholds
    int failure_threshold = 5;                    // Number of failures before opening circuit
    int success_threshold = 3;                    // Number of successes before closing circuit
    std::chrono::milliseconds timeout{30000};     // Time to wait before attempting to reset

    // Time windows
    std::chrono::seconds monitoring_window{60};    // Window for failure rate calculation
    std::chrono::seconds recovery_window{30};      // Window for recovery monitoring

    // Rate limiting
    double max_failure_rate = 0.5;                 // Maximum failure rate (0.5 = 50%)
    int min_request_volume = 10;                   // Minimum requests before applying rate limit

    // Advanced features
    bool enable_half_open = true;                  // Enable half-open state
    bool enable_exponential_backoff = true;       // Enable exponential backoff for retries
    bool enable_rate_limiting = true;              // Enable rate limiting
    bool enable_metrics = true;                    // Enable metrics collection

    // Exponential backoff configuration
    double backoff_multiplier = 2.0;               // Backoff multiplier
    std::chrono::milliseconds max_backoff{300000}; // Maximum backoff (5 minutes)
    std::chrono::milliseconds initial_backoff{1000}; // Initial backoff (1 second)

    // Rate limiting configuration
    int max_requests_per_second = 10;             // Maximum requests per second
    int burst_capacity = 20;                       // Burst capacity
};

// Circuit breaker metrics
struct CircuitBreakerMetrics {
    std::atomic<int> total_requests{0};
    std::atomic<int> successful_requests{0};
    std::atomic<int> failed_requests{0};
    std::atomic<int> timeout_requests{0};
    std::atomic<int> rejected_requests{0};
    std::atomic<int> circuit_transitions{0};

    std::chrono::system_clock::time_point last_failure_time;
    std::chrono::system_clock::time_point last_success_time;
    std::chrono::system_clock::time_point last_reset_time;

    // Rate calculations
    std::atomic<double> current_failure_rate{0.0};
    std::atomic<double> average_response_time{0.0};
    std::atomic<int> requests_in_window{0};

    // State durations
    std::atomic<std::chrono::milliseconds> total_closed_time{0};
    std::atomic<std::chrono::milliseconds> total_open_time{0};
    std::atomic<std::chrono::milliseconds> total_half_open_time{0};
};

// Request context for circuit breaker
struct RequestContext {
    std::string request_id;
    std::string endpoint;
    std::chrono::system_clock::time_point start_time;
    std::chrono::milliseconds timeout;
    int attempt_count = 0;
    std::map<std::string, std::string> metadata;
};

// Circuit breaker result
struct CircuitResult {
    bool success = false;
    bool allowed = false;                           // Whether request was allowed to proceed
    bool fallback_executed = false;                // Whether fallback was executed
    std::string response_data;
    std::string error_message;
    ErrorType error_type = ErrorType::UNKNOWN_ERROR;
    std::chrono::milliseconds latency{0};
    std::string circuit_state;
    int attempt_count = 0;
};

// Health check interface
class HealthCheck {
public:
    virtual ~HealthCheck() = default;
    virtual bool is_healthy() = 0;
    virtual std::string get_health_status() = 0;
    virtual std::chrono::milliseconds get_check_interval() = 0;
};

// Fallback function interface
class FallbackFunction {
public:
    virtual ~FallbackFunction() = default;
    virtual CircuitResult execute(const RequestContext& context) = 0;
    virtual bool is_available() = 0;
    virtual std::string get_name() = 0;
};

// Circuit breaker implementation
class CircuitBreaker {
public:
    static CircuitBreaker& instance();

    // Circuit breaker management
    void initialize(const std::string& name, const CircuitBreakerConfig& config = CircuitBreakerConfig{});
    void shutdown(const std::string& name);
    void reconfigure(const std::string& name, const CircuitBreakerConfig& config);

    // Request execution
    CircuitResult execute(const std::string& name,
                         std::function<CircuitResult()> request,
                         const RequestContext& context = RequestContext{},
                         std::unique_ptr<FallbackFunction> fallback = nullptr);

    // State management
    CircuitState get_state(const std::string& name) const;
    void force_open(const std::string& name);
    void force_close(const std::string& name);
    void reset(const std::string& name);

    // Health check registration
    void register_health_check(const std::string& name, std::unique_ptr<HealthCheck> health_check);
    void unregister_health_check(const std::string& name);

    // Event subscription
    using EventCallback = std::function<void(const CircuitEvent&)>;
    void subscribe_to_events(const std::string& name, EventCallback callback);
    void unsubscribe_from_events(const std::string& name);

    // Metrics and monitoring
    CircuitBreakerMetrics get_metrics(const std::string& name) const;
    std::vector<CircuitEvent> get_events(const std::string& name,
                                        const std::chrono::system_clock::time_point& start,
                                        const std::chrono::system_clock::time_point& end) const;

    // Statistics
    double get_failure_rate(const std::string& name) const;
    std::chrono::milliseconds get_average_response_time(const std::string& name) const;
    int get_active_circuits() const;
    std::vector<std::string> get_circuit_names() const;

private:
    CircuitBreaker() = default;

    struct CircuitData {
        std::string name;
        CircuitBreakerConfig config;
        CircuitState state = CircuitState::CLOSED;
        CircuitBreakerMetrics metrics;

        // State tracking
        int consecutive_failures = 0;
        int consecutive_successes = 0;
        std::chrono::system_clock::time_point last_state_change;
        std::chrono::system_clock::time_point last_failure;
        std::chrono::system_clock::time_point last_success;

        // Rate limiting
        std::vector<std::chrono::system_clock::time_point> recent_requests;
        std::chrono::system_clock::time_point last_rate_limit_reset;

        // Backoff state
        std::chrono::milliseconds current_backoff{1000};
        std::chrono::system_clock::time_point last_attempt;

        // Health check
        std::unique_ptr<HealthCheck> health_check;
        bool health_check_scheduled = false;

        // Event subscribers
        std::vector<EventCallback> event_subscribers;

        // Synchronization
        mutable std::mutex mutex;
    };

    std::map<std::string, std::unique_ptr<CircuitData>> circuits_;
    mutable std::mutex circuits_mutex_;

    // Background threads
    std::thread metrics_thread_;
    std::thread health_check_thread_;
    std::atomic<bool> running_{false};

    // Private methods
    CircuitData* get_circuit_data(const std::string& name);
    void update_circuit_state(CircuitData& circuit, bool success, ErrorType error_type);
    void record_request(CircuitData& circuit, bool success, ErrorType error_type, std::chrono::milliseconds latency);
    bool should_allow_request(CircuitData& circuit);
    void emit_event(CircuitData& circuit, const CircuitEvent& event);
    void transition_state(CircuitData& circuit, CircuitState new_state);
    void reset_failure_window(CircuitData& circuit);
    bool check_rate_limit(CircuitData& circuit);
    void calculate_metrics(CircuitData& circuit);
    void background_metrics_update();
    void background_health_check();
    std::chrono::milliseconds calculate_backoff(CircuitData& circuit);
};

// Retry mechanism with exponential backoff
class RetryPolicy {
public:
    struct RetryConfig {
        int max_attempts = 3;
        std::chrono::milliseconds initial_delay{1000};
        double backoff_multiplier = 2.0;
        std::chrono::milliseconds max_delay{30000};
        std::vector<ErrorType> retryable_errors = {
            ErrorType::TIMEOUT,
            ErrorType::CONNECTION_ERROR,
            ErrorType::NETWORK_ERROR,
            ErrorType::SERVER_ERROR
        };
        bool enable_jitter = true;
        double jitter_factor = 0.1;
    };

    static RetryPolicy& instance();

    // Retry execution
    CircuitResult execute_with_retry(const std::string& circuit_name,
                                   std::function<CircuitResult()> request,
                                   const RequestContext& context = RequestContext{},
                                   const RetryConfig& config = RetryConfig{});

    // Configuration
    void set_default_config(const RetryConfig& config);
    void set_circuit_config(const std::string& circuit_name, const RetryConfig& config);

private:
    RetryPolicy() = default;

    RetryConfig default_config_;
    std::map<std::string, RetryConfig> circuit_configs_;
    std::mutex mutex_;

    bool should_retry(ErrorType error_type, const RetryConfig& config);
    std::chrono::milliseconds calculate_delay(int attempt, const RetryConfig& config);
    std::chrono::milliseconds add_jitter(std::chrono::milliseconds delay, const RetryConfig& config);
};

// Bulkhead pattern for isolation
class Bulkhead {
public:
    struct BulkheadConfig {
        int max_concurrent_requests = 10;
        int max_queue_size = 100;
        std::chrono::milliseconds request_timeout{30000};
        bool enable_metrics = true;
    };

    static Bulkhead& instance();

    // Bulkhead management
    void initialize(const std::string& name, const BulkheadConfig& config = BulkheadConfig{});
    void shutdown(const std::string& name);

    // Request execution
    CircuitResult execute(const std::string& name,
                         std::function<CircuitResult()> request,
                         const RequestContext& context = RequestContext{});

    // Configuration
    void reconfigure(const std::string& name, const BulkheadConfig& config);

    // Metrics
    struct BulkheadMetrics {
        std::atomic<int> active_requests{0};
        std::atomic<int> queued_requests{0};
        std::atomic<int> rejected_requests{0};
        std::atomic<int> completed_requests{0};
        std::atomic<int> timeout_requests{0};
        std::chrono::system_clock::time_point last_metrics_update;
    };

    BulkheadMetrics get_metrics(const std::string& name) const;

private:
    Bulkhead() = default;

    struct BulkheadData {
        std::string name;
        BulkheadConfig config;
        BulkheadMetrics metrics;

        // Concurrency control
        std::atomic<int> active_count{0};
        std::queue<std::pair<std::promise<CircuitResult>, RequestContext>> request_queue;

        // Synchronization
        mutable std::mutex mutex;
        std::condition_variable queue_condition;
    };

    std::map<std::string, std::unique_ptr<BulkheadData>> bulkheads_;
    mutable std::mutex bulkheads_mutex_;
};

// Timeout management
class TimeoutManager {
public:
    struct TimeoutConfig {
        std::chrono::milliseconds connect_timeout{5000};
        std::chrono::milliseconds read_timeout{30000};
        std::chrono::milliseconds write_timeout{30000};
        std::chrono::milliseconds total_timeout{60000};
        bool enable_deadline_detection = true;
    };

    static TimeoutManager& instance();

    // Timeout execution
    CircuitResult execute_with_timeout(std::function<CircuitResult()> request,
                                      const TimeoutConfig& config = TimeoutConfig{});

    // Configuration
    void set_default_config(const TimeoutConfig& config);

private:
    TimeoutManager() = default;

    TimeoutConfig default_config_;
};

// Cache for circuit breaker configurations
class CircuitCache {
public:
    struct CacheEntry {
        CircuitResult result;
        std::chrono::system_clock::time_point timestamp;
        std::chrono::seconds ttl;
        bool valid = true;
    };

    static CircuitCache& instance();

    // Cache operations
    void put(const std::string& key, const CircuitResult& result, std::chrono::seconds ttl);
    std::optional<CircuitResult> get(const std::string& key);
    void invalidate(const std::string& key);
    void clear();

    // Configuration
    void set_default_ttl(std::chrono::seconds ttl);
    void enable_cache(bool enable);

private:
    CircuitCache() = default;

    std::map<std::string, CacheEntry> cache_;
    std::chrono::seconds default_ttl_{300}; // 5 minutes
    bool cache_enabled_ = true;
    mutable std::mutex mutex_;

    void cleanup_expired_entries();
};

// Error classifier for automatic error type detection
class ErrorClassifier {
public:
    static ErrorClassifier& instance();

    // Error classification
    ErrorType classify_error(const std::exception& e);
    ErrorType classify_error(int http_status_code);
    ErrorType classify_error(const boost::system::error_code& ec);

    // Custom classification rules
    void add_classification_rule(std::function<ErrorType(const std::exception&)> rule);
    void add_http_status_rule(int status_code, ErrorType error_type);

private:
    ErrorClassifier() = default;

    std::vector<std::function<ErrorType(const std::exception&)>> custom_rules_;
    std::map<int, ErrorType> http_status_rules_;
    std::mutex mutex_;
};

} // namespace turbo_snail::error_handling