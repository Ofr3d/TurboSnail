#include "error_handling/circuit_breaker.hpp"
#include <boost/asio.hpp>
#include <nlohmann/json.hpp>
#include <algorithm>
#include <cmath>
#include <random>

namespace turbo_snail::error_handling {

// CircuitBreaker implementation
CircuitBreaker& CircuitBreaker::instance() {
    static CircuitBreaker instance;
    return instance;
}

void CircuitBreaker::initialize(const std::string& name, const CircuitBreakerConfig& config) {
    std::lock_guard<std::mutex> lock(circuits_mutex_);

    auto& circuit = circuits_[name];
    circuit.name = name;
    circuit.config = config;
    circuit.state = CircuitState::CLOSED;
    circuit.last_state_change = std::chrono::system_clock::now();
    circuit.metrics = CircuitBreakerMetrics{};

    // Start background threads if not already running
    if (!running_) {
        running_ = true;
        metrics_thread_ = std::thread(&CircuitBreaker::background_metrics_update, this);
        health_check_thread_ = std::thread(&CircuitBreaker::background_health_check, this);
    }
}

void CircuitBreaker::shutdown(const std::string& name) {
    std::lock_guard<std::mutex> lock(circuits_mutex_);

    auto it = circuits_.find(name);
    if (it != circuits_.end()) {
        circuits_.erase(it);
    }
}

void CircuitBreaker::reconfigure(const std::string& name, const CircuitBreakerConfig& config) {
    std::lock_guard<std::mutex> lock(circuits_mutex_);

    auto it = circuits_.find(name);
    if (it != circuits_.end()) {
        it->second.config = config;
    }
}

CircuitResult CircuitBreaker::execute(
    const std::string& name,
    std::function<CircuitResult()> request,
    const RequestContext& context,
    std::unique_ptr<FallbackFunction> fallback) {

    auto* circuit_data = get_circuit_data(name);
    if (!circuit_data) {
        CircuitResult result;
        result.success = false;
        result.allowed = false;
        result.error_message = "Circuit breaker not initialized: " + name;
        result.circuit_state = "UNKNOWN";
        return result;
    }

    std::lock_guard<std::mutex> lock(circuit_data->mutex);

    // Check if request should be allowed
    if (!should_allow_request(*circuit_data)) {
        CircuitResult result;
        result.success = false;
        result.allowed = false;
        result.error_message = "Circuit breaker open for: " + name;
        result.circuit_state = "OPEN";
        result.latency = std::chrono::milliseconds(0);

        // Execute fallback if provided
        if (fallback && fallback->is_available()) {
            result.fallback_executed = true;
            return fallback->execute(context);
        }

        circuit_data->metrics.rejected_requests++;
        return result;
    }

    // Execute request
    auto start_time = std::chrono::steady_clock::now();
    bool success = false;
    ErrorType error_type = ErrorType::UNKNOWN_ERROR;
    CircuitResult result;

    try {
        result = request();
        success = result.success;
        error_type = result.error_type;
    } catch (const std::exception& e) {
        success = false;
        error_type = ErrorClassifier::instance().classify_error(e);
        result.success = false;
        result.error_message = e.what();
        result.error_type = error_type;
        result.latency = std::chrono::milliseconds(0);
    }

    auto end_time = std::chrono::system_clock::now();
    auto latency = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

    if (result.latency.count() == 0) {
        result.latency = latency;
    }

    // Record request
    record_request(*circuit_data, success, error_type, latency);

    // Update circuit state
    update_circuit_state(*circuit_data, success, error_type);

    result.allowed = true;
    result.circuit_state = get_state_string(circuit_data->state);

    return result;
}

CircuitState CircuitBreaker::get_state(const std::string& name) const {
    std::lock_guard<std::mutex> lock(circuits_mutex_);

    auto it = circuits_.find(name);
    if (it != circuits_.end()) {
        std::lock_guard<std::mutex> circuit_lock(it->second.mutex);
        return it->second.state;
    }

    return CircuitState::CLOSED;
}

void CircuitBreaker::force_open(const std::string& name) {
    auto* circuit_data = get_circuit_data(name);
    if (circuit_data) {
        std::lock_guard<std::mutex> lock(circuit_data->mutex);
        transition_state(*circuit_data, CircuitState::OPEN);
    }
}

void CircuitBreaker::force_close(const std::string& name) {
    auto* circuit_data = get_circuit_data(name);
    if (circuit_data) {
        std::lock_guard<std::mutex> lock(circuit_data->mutex);
        transition_state(*circuit_data, CircuitState::CLOSED);
    }
}

void CircuitBreaker::reset(const std::string& name) {
    auto* circuit_data = get_circuit_data(name);
    if (circuit_data) {
        std::lock_guard<std::mutex> lock(circuit_data->mutex);

        circuit_data->consecutive_failures = 0;
        circuit_data->consecutive_successes = 0;
        circuit_data->current_backoff = std::chrono::milliseconds(1000);
        circuit_data->metrics = CircuitBreakerMetrics{};
        transition_state(*circuit_data, CircuitState::CLOSED);
    }
}

void CircuitBreaker::register_health_check(const std::string& name, std::unique_ptr<HealthCheck> health_check) {
    auto* circuit_data = get_circuit_data(name);
    if (circuit_data) {
        std::lock_guard<std::mutex> lock(circuit_data->mutex);
        circuit_data->health_check = std::move(health_check);
    }
}

void CircuitBreaker::unregister_health_check(const std::string& name) {
    auto* circuit_data = get_circuit_data(name);
    if (circuit_data) {
        std::lock_guard<std::mutex> lock(circuit_data->mutex);
        circuit_data->health_check.reset();
    }
}

void CircuitBreaker::subscribe_to_events(const std::string& name, EventCallback callback) {
    auto* circuit_data = get_circuit_data(name);
    if (circuit_data) {
        std::lock_guard<std::mutex> lock(circuit_data->mutex);
        circuit_data->event_subscribers.push_back(callback);
    }
}

void CircuitBreaker::unsubscribe_from_events(const std::string& name) {
    auto* circuit_data = get_circuit_data(name);
    if (circuit_data) {
        std::lock_guard<std::mutex> lock(circuit_data->mutex);
        circuit_data->event_subscribers.clear();
    }
}

CircuitBreakerMetrics CircuitBreaker::get_metrics(const std::string& name) const {
    std::lock_guard<std::mutex> lock(circuits_mutex_);

    auto it = circuits_.find(name);
    if (it != circuits_.end()) {
        std::lock_guard<std::mutex> circuit_lock(it->second.mutex);
        return it->second.metrics;
    }

    return CircuitBreakerMetrics{};
}

std::vector<CircuitEvent> CircuitBreaker::get_events(
    const std::string& name,
    const std::chrono::system_clock::time_point& start,
    const std::chrono::system_clock::time_point& end) const {

    // This would require storing events, which is beyond the current scope
    // For now, return empty vector
    return {};
}

double CircuitBreaker::get_failure_rate(const std::string& name) const {
    auto metrics = get_metrics(name);
    if (metrics.total_requests.load() == 0) {
        return 0.0;
    }

    return static_cast<double>(metrics.failed_requests.load()) / metrics.total_requests.load();
}

std::chrono::milliseconds CircuitBreaker::get_average_response_time(const std::string& name) const {
    auto metrics = get_metrics(name);
    return std::chrono::milliseconds(static_cast<long>(metrics.average_response_time.load()));
}

int CircuitBreaker::get_active_circuits() const {
    std::lock_guard<std::mutex> lock(circuits_mutex_);
    return circuits_.size();
}

std::vector<std::string> CircuitBreaker::get_circuit_names() const {
    std::lock_guard<std::mutex> lock(circuits_mutex_);

    std::vector<std::string> names;
    for (const auto& [name, circuit] : circuits_) {
        names.push_back(name);
    }

    return names;
}

CircuitBreaker::CircuitData* CircuitBreaker::get_circuit_data(const std::string& name) {
    std::lock_guard<std::mutex> lock(circuits_mutex_);

    auto it = circuits_.find(name);
    if (it != circuits_.end()) {
        return &it->second;
    }

    return nullptr;
}

void CircuitBreaker::update_circuit_state(CircuitData& circuit, bool success, ErrorType error_type) {
    if (success) {
        circuit.consecutive_successes++;
        circuit.consecutive_failures = 0;
        circuit.last_success = std::chrono::system_clock::now();

        if (circuit.state == CircuitState::HALF_OPEN) {
            if (circuit.consecutive_successes >= circuit.config.success_threshold) {
                transition_state(circuit, CircuitState::CLOSED);
            }
        }
    } else {
        circuit.consecutive_failures++;
        circuit.consecutive_successes = 0;
        circuit.last_failure = std::chrono::system_clock::now();

        if (circuit.state == CircuitState::CLOSED) {
            if (circuit.consecutive_failures >= circuit.config.failure_threshold) {
                transition_state(circuit, CircuitState::OPEN);
            }
        } else if (circuit.state == CircuitState::HALF_OPEN) {
            transition_state(circuit, CircuitState::OPEN);
        }
    }
}

void CircuitBreaker::record_request(CircuitData& circuit, bool success, ErrorType error_type, std::chrono::milliseconds latency) {
    circuit.metrics.total_requests++;
    circuit.metrics.requests_in_window++;

    if (success) {
        circuit.metrics.successful_requests++;
    } else {
        circuit.metrics.failed_requests++;
    }

    // Update average response time
    auto current_avg = circuit.metrics.average_response_time.load();
    auto total_requests = circuit.metrics.total_requests.load();
    auto new_avg = (current_avg * (total_requests - 1) + latency.count()) / total_requests;
    circuit.metrics.average_response_time.store(new_avg);

    // Update current failure rate
    double failure_rate = static_cast<double>(circuit.metrics.failed_requests.load()) / total_requests;
    circuit.metrics.current_failure_rate.store(failure_rate);
}

bool CircuitBreaker::should_allow_request(CircuitData& circuit) {
    if (circuit.state == CircuitState::CLOSED) {
        // Check rate limiting
        if (circuit.config.enable_rate_limiting) {
            return check_rate_limit(circuit);
        }
        return true;
    } else if (circuit.state == CircuitState::OPEN) {
        // Check if timeout has passed
        auto time_since_open = std::chrono::system_clock::now() - circuit.last_state_change;
        if (time_since_open >= circuit.config.timeout) {
            transition_state(circuit, CircuitState::HALF_OPEN);
            return true;
        }
        return false;
    } else if (circuit.state == CircuitState::HALF_OPEN) {
        // Allow one request to test the circuit
        return true;
    }

    return false;
}

void CircuitBreaker::emit_event(CircuitData& circuit, const CircuitEvent& event) {
    for (const auto& callback : circuit.event_subscribers) {
        try {
            callback(event);
        } catch (const std::exception&) {
            // Ignore callback errors
        }
    }
}

void CircuitBreaker::transition_state(CircuitData& circuit, CircuitState new_state) {
    if (circuit.state == new_state) {
        return;
    }

    CircuitEvent event;
    event.type = CircuitEvent::Type::STATE_CHANGE;
    event.timestamp = std::chrono::system_clock::now();
    event.old_state = circuit.state;
    event.new_state = new_state;
    event.failure_count = circuit.consecutive_failures;
    event.success_count = circuit.consecutive_successes;

    circuit.state = new_state;
    circuit.last_state_change = std::chrono::system_clock::now();
    circuit.metrics.circuit_transitions++;

    // Reset counters for state transition
    if (new_state == CircuitState::OPEN) {
        circuit.current_backoff = calculate_backoff(circuit);
    } else if (new_state == CircuitState::CLOSED) {
        circuit.current_backoff = std::chrono::milliseconds(1000);
    }

    emit_event(circuit, event);
}

void CircuitBreaker::reset_failure_window(CircuitData& circuit) {
    auto now = std::chrono::system_clock::now();
    auto window_start = now - circuit.config.monitoring_window;

    // This would require tracking request timestamps within the window
    // For simplicity, we'll just reset the counter
    circuit.metrics.requests_in_window.store(0);
}

bool CircuitBreaker::check_rate_limit(CircuitData& circuit) {
    auto now = std::chrono::system_clock::now();

    // Clean up old request timestamps
    while (!circuit.recent_requests.empty() &&
           now - circuit.recent_requests.front() > std::chrono::seconds(1)) {
        circuit.recent_requests.pop();
    }

    // Check if we've exceeded the rate limit
    if (circuit.recent_requests.size() >= circuit.config.max_requests_per_second) {
        return false;
    }

    // Add current request timestamp
    circuit.recent_requests.push(now);

    return true;
}

void CircuitBreaker::calculate_metrics(CircuitData& circuit) {
    auto total_requests = circuit.metrics.total_requests.load();
    if (total_requests == 0) {
        return;
    }

    // Calculate failure rate
    double failure_rate = static_cast<double>(circuit.metrics.failed_requests.load()) / total_requests;
    circuit.metrics.current_failure_rate.store(failure_rate);

    // Update state durations
    auto now = std::chrono::system_clock::now();
    auto state_duration = now - circuit.last_state_change;

    switch (circuit.state) {
        case CircuitState::CLOSED:
            circuit.metrics.total_closed_time += state_duration;
            break;
        case CircuitState::OPEN:
            circuit.metrics.total_open_time += state_duration;
            break;
        case CircuitState::HALF_OPEN:
            circuit.metrics.total_half_open_time += state_duration;
            break;
    }
}

void CircuitBreaker::background_metrics_update() {
    while (running_) {
        std::this_thread::sleep_for(std::chrono::seconds(5));

        if (!running_) {
            break;
        }

        std::lock_guard<std::mutex> lock(circuits_mutex_);

        for (auto& [name, circuit] : circuits_) {
            std::lock_guard<std::mutex> circuit_lock(circuit.mutex);
            calculate_metrics(circuit);
        }
    }
}

void CircuitBreaker::background_health_check() {
    while (running_) {
        std::this_thread::sleep_for(std::chrono::seconds(10));

        if (!running_) {
            break;
        }

        std::lock_guard<std::mutex> lock(circuits_mutex_);

        for (auto& [name, circuit] : circuits_) {
            std::lock_guard<std::mutex> circuit_lock(circuit.mutex);

            if (circuit.health_check && circuit.state == CircuitState::OPEN) {
                bool is_healthy = circuit.health_check->is_healthy();
                if (is_healthy) {
                    transition_state(circuit, CircuitState::HALF_OPEN);
                }
            }
        }
    }
}

std::chrono::milliseconds CircuitBreaker::calculate_backoff(CircuitData& circuit) {
    if (!circuit.config.enable_exponential_backoff) {
        return circuit.config.initial_backoff;
    }

    auto backoff = circuit.config.initial_backoff.count() *
                   std::pow(circuit.config.backoff_multiplier, circuit.consecutive_failures - 1);

    // Cap at maximum backoff
    backoff = std::min(backoff, static_cast<double>(circuit.config.max_backoff.count()));

    return std::chrono::milliseconds(static_cast<long>(backoff));
}

std::string CircuitBreaker::get_state_string(CircuitState state) {
    switch (state) {
        case CircuitState::CLOSED:
            return "CLOSED";
        case CircuitState::OPEN:
            return "OPEN";
        case CircuitState::HALF_OPEN:
            return "HALF_OPEN";
        default:
            return "UNKNOWN";
    }
}

// RetryPolicy implementation
RetryPolicy& RetryPolicy::instance() {
    static RetryPolicy instance;
    return instance;
}

CircuitResult RetryPolicy::execute_with_retry(
    const std::string& circuit_name,
    std::function<CircuitResult()> request,
    const RequestContext& context,
    const RetryConfig& config) {

    CircuitResult result;
    int attempt = 0;

    while (attempt <= config.max_attempts) {
        attempt++;

        try {
            result = request();

            if (result.success || attempt > config.max_attempts) {
                result.attempt_count = attempt;
                return result;
            }

            // Check if we should retry this error
            if (!should_retry(result.error_type, config)) {
                result.attempt_count = attempt;
                return result;
            }

        } catch (const std::exception& e) {
            ErrorType error_type = ErrorClassifier::instance().classify_error(e);

            if (!should_retry(error_type, config) || attempt >= config.max_attempts) {
                CircuitResult error_result;
                error_result.success = false;
                error_result.error_message = e.what();
                error_result.error_type = error_type;
                error_result.attempt_count = attempt;
                return error_result;
            }
        }

        // Calculate delay before next attempt
        auto delay = calculate_delay(attempt, config);
        std::this_thread::sleep_for(delay);
    }

    result.attempt_count = attempt;
    return result;
}

void RetryPolicy::set_default_config(const RetryConfig& config) {
    std::lock_guard<std::mutex> lock(mutex_);
    default_config_ = config;
}

void RetryPolicy::set_circuit_config(const std::string& circuit_name, const RetryConfig& config) {
    std::lock_guard<std::mutex> lock(mutex_);
    circuit_configs_[circuit_name] = config;
}

bool RetryPolicy::should_retry(ErrorType error_type, const RetryConfig& config) {
    return std::find(config.retryable_errors.begin(), config.retryable_errors.end(), error_type) !=
           config.retryable_errors.end();
}

std::chrono::milliseconds RetryPolicy::calculate_delay(int attempt, const RetryConfig& config) {
    auto delay = config.initial_delay.count() * std::pow(config.backoff_multiplier, attempt - 1);
    delay = std::min(delay, static_cast<double>(config.max_delay.count()));

    // Add jitter if enabled
    if (config.enable_jitter) {
        delay *= (1.0 + (std::rand() % 200 - 100) / 1000.0 * config.jitter_factor);
    }

    return std::chrono::milliseconds(static_cast<long>(delay));
}

// Bulkhead implementation
Bulkhead& Bulkhead::instance() {
    static Bulkhead instance;
    return instance;
}

void Bulkhead::initialize(const std::string& name, const BulkheadConfig& config) {
    std::lock_guard<std::mutex> lock(bulkheads_mutex_);

    auto& bulkhead = bulkheads_[name];
    bulkhead.name = name;
    bulkhead.config = config;
    bulkhead.metrics = BulkheadMetrics{};
}

void Bulkhead::shutdown(const std::string& name) {
    std::lock_guard<std::mutex> lock(bulkheads_mutex_);

    auto it = bulkheads_.find(name);
    if (it != bulkheads_.end()) {
        bulkheads_.erase(it);
    }
}

CircuitResult Bulkhead::execute(
    const std::string& name,
    std::function<CircuitResult()> request,
    const RequestContext& context) {

    auto* bulkhead_data = get_bulkhead_data(name);
    if (!bulkhead_data) {
        CircuitResult result;
        result.success = false;
        result.error_message = "Bulkhead not initialized: " + name;
        return result;
    }

    std::unique_lock<std::mutex> lock(bulkhead_data->mutex);

    // Check if we can execute the request
    if (bulkhead_data->active_count >= bulkhead_data->config.max_concurrent_requests) {
        // Check if we can queue the request
        if (bulkhead_data->request_queue.size() >= bulkhead_data->config.max_queue_size) {
            bulkhead_data->metrics.rejected_requests++;

            CircuitResult result;
            result.success = false;
            result.error_message = "Bulkhead queue full for: " + name;
            return result;
        }

        // Queue the request
        auto promise = std::promise<CircuitResult>();
        auto future = promise.get_future();

        bulkhead_data->request_queue.emplace(std::move(promise), context);
        bulkhead_data->metrics.queued_requests++;

        lock.unlock();

        // Wait for the request to be processed
        if (future.wait_for(bulkhead_data->config.request_timeout) == std::future_status::timeout) {
            lock.lock();

            // Remove the request from queue if it's still there
            if (!bulkhead_data->request_queue.empty()) {
                bulkhead_data->request_queue.pop();
                bulkhead_data->metrics.timeout_requests++;
            }

            CircuitResult result;
            result.success = false;
            result.error_message = "Bulkhead request timeout for: " + name;
            return result;
        }

        return future.get();
    }

    // Execute the request
    bulkhead_data->active_count++;
    bulkhead_data->metrics.active_requests.store(bulkhead_data->active_count);

    lock.unlock();

    try {
        auto result = request();
        result.success = true;

        lock.lock();
        bulkhead_data->active_count--;
        bulkhead_data->metrics.active_requests.store(bulkhead_data->active_count);
        bulkhead_data->metrics.completed_requests++;

        // Process next request in queue
        if (!bulkhead_data->request_queue.empty()) {
            auto& [promise, ctx] = bulkhead_data->request_queue.front();
            promise.set_value(execute(name, request, ctx));
            bulkhead_data->request_queue.pop();
        }

        return result;
    } catch (const std::exception& e) {
        lock.lock();
        bulkhead_data->active_count--;
        bulkhead_data->metrics.active_requests.store(bulkhead_data->active_count);

        CircuitResult result;
        result.success = false;
        result.error_message = e.what();

        // Process next request in queue
        if (!bulkhead_data->request_queue.empty()) {
            auto& [promise, ctx] = bulkhead_data->request_queue.front();
            promise.set_value(execute(name, request, ctx));
            bulkhead_data->request_queue.pop();
        }

        return result;
    }
}

void Bulkhead::reconfigure(const std::string& name, const BulkheadConfig& config) {
    std::lock_guard<std::mutex> lock(bulkheads_mutex_);

    auto it = bulkheads_.find(name);
    if (it != bulkheads_.end()) {
        std::lock_guard<std::mutex> bulkhead_lock(it->second.mutex);
        it->second.config = config;
    }
}

Bulkhead::BulkheadMetrics Bulkhead::get_metrics(const std::string& name) const {
    std::lock_guard<std::mutex> lock(bulkheads_mutex_);

    auto it = bulkheads_.find(name);
    if (it != bulkheads_.end()) {
        std::lock_guard<std::mutex> bulkhead_lock(it->second.mutex);
        return it->second.metrics;
    }

    return BulkheadMetrics{};
}

Bulkhead::BulkheadData* Bulkhead::get_bulkhead_data(const std::string& name) {
    std::lock_guard<std::mutex> lock(bulkheads_mutex_);

    auto it = bulkheads_.find(name);
    if (it != bulkheads_.end()) {
        return &it->second;
    }

    return nullptr;
}

// TimeoutManager implementation
TimeoutManager& TimeoutManager::instance() {
    static TimeoutManager instance;
    return instance;
}

CircuitResult TimeoutManager::execute_with_timeout(
    std::function<CircuitResult()> request,
    const TimeoutConfig& config) {

    auto start_time = std::chrono::steady_clock::now();

    try {
        // Set up timeout
        auto future = std::async(std::launch::async, request);

        if (future.wait_for(config.total_timeout) == std::future_status::timeout) {
            CircuitResult result;
            result.success = false;
            result.error_message = "Request timeout";
            result.latency = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now() - start_time);
            return result;
        }

        return future.get();
    } catch (const std::exception& e) {
        CircuitResult result;
        result.success = false;
        result.error_message = e.what();
        result.latency = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - start_time);
        return result;
    }
}

void TimeoutManager::set_default_config(const TimeoutConfig& config) {
    std::lock_guard<std::mutex> lock(mutex_);
    default_config_ = config;
}

// CircuitCache implementation
CircuitCache& CircuitCache::instance() {
    static CircuitCache instance;
    return instance;
}

void CircuitCache::put(const std::string& key, const CircuitResult& result, std::chrono::seconds ttl) {
    if (!cache_enabled_) {
        return;
    }

    std::lock_guard<std::mutex> lock(mutex_);

    CacheEntry entry;
    entry.result = result;
    entry.timestamp = std::chrono::system_clock::now();
    entry.ttl = ttl;
    entry.valid = true;

    cache_[key] = entry;
}

std::optional<CircuitResult> CircuitCache::get(const std::string& key) {
    if (!cache_enabled_) {
        return std::nullopt;
    }

    std::lock_guard<std::mutex> lock(mutex_);

    auto it = cache_.find(key);
    if (it == cache_.end()) {
        return std::nullopt;
    }

    // Check if entry is expired
    auto now = std::chrono::system_clock::now();
    if (now - it->second.timestamp > it->second.ttl) {
        cache_.erase(it);
        return std::nullopt;
    }

    return it->second.result;
}

void CircuitCache::invalidate(const std::string& key) {
    std::lock_guard<std::mutex> lock(mutex_);
    cache_.erase(key);
}

void CircuitCache::clear() {
    std::lock_guard<std::mutex> lock(mutex_);
    cache_.clear();
}

void CircuitCache::set_default_ttl(std::chrono::seconds ttl) {
    std::lock_guard<std::mutex> lock(mutex_);
    default_ttl_ = ttl;
}

void CircuitCache::enable_cache(bool enable) {
    std::lock_guard<std::mutex> lock(mutex_);
    cache_enabled_ = enable;
}

void CircuitCache::cleanup_expired_entries() {
    std::lock_guard<std::mutex> lock(mutex_);

    auto now = std::chrono::system_clock::now();
    auto it = cache_.begin();

    while (it != cache_.end()) {
        if (now - it->second.timestamp > it->second.ttl) {
            it = cache_.erase(it);
        } else {
            ++it;
        }
    }
}

// ErrorClassifier implementation
ErrorClassifier& ErrorClassifier::instance() {
    static ErrorClassifier instance;
    return instance;
}

ErrorType ErrorClassifier::classify_error(const std::exception& e) {
    std::string error_msg = e.what();

    // Try custom rules first
    for (const auto& rule : custom_rules_) {
        try {
            ErrorType type = rule(e);
            if (type != ErrorType::UNKNOWN_ERROR) {
                return type;
            }
        } catch (const std::exception&) {
            // Ignore rule errors
        }
    }

    // Default classification based on error message
    if (error_msg.find("timeout") != std::string::npos ||
        error_msg.find("timed out") != std::string::npos) {
        return ErrorType::TIMEOUT;
    } else if (error_msg.find("connection") != std::string::npos ||
               error_msg.find("connect") != std::string::npos) {
        return ErrorType::CONNECTION_ERROR;
    } else if (error_msg.find("network") != std::string::npos ||
               error_msg.find("resolve") != std::string::npos) {
        return ErrorType::NETWORK_ERROR;
    } else if (error_msg.find("authentication") != std::string::npos ||
               error_msg.find("unauthorized") != std::string::npos ||
               error_msg.find("forbidden") != std::string::npos) {
        return ErrorType::AUTHENTICATION_ERROR;
    } else if (error_msg.find("rate") != std::string::npos ||
               error_msg.find("limit") != std::string::npos ||
               error_msg.find("throttle") != std::string::npos) {
        return ErrorType::RATE_LIMIT_EXCEEDED;
    }

    return ErrorType::UNKNOWN_ERROR;
}

ErrorType ErrorClassifier::classify_error(int http_status_code) {
    // Check custom HTTP status rules first
    auto it = http_status_rules_.find(http_status_code);
    if (it != http_status_rules_.end()) {
        return it->second;
    }

    // Default HTTP status classification
    if (http_status_code >= 500) {
        return ErrorType::SERVER_ERROR;
    } else if (http_status_code == 429) {
        return ErrorType::RATE_LIMIT_EXCEEDED;
    } else if (http_status_code == 401 || http_status_code == 403) {
        return ErrorType::AUTHENTICATION_ERROR;
    } else if (http_status_code >= 400) {
        return ErrorType::HTTP_ERROR;
    }

    return ErrorType::UNKNOWN_ERROR;
}

ErrorType ErrorClassifier::classify_error(const boost::system::error_code& ec) {
    // Convert Boost.System error code to our ErrorType
    if (ec.category() == boost::system::system_category()) {
        switch (ec.value()) {
            case boost::system::errc::timed_out:
                return ErrorType::TIMEOUT;
            case boost::system::errc::connection_refused:
            case boost::system::errc::connection_reset:
            case boost::system::errc::connection_aborted:
                return ErrorType::CONNECTION_ERROR;
            case boost::system::errc::host_unreachable:
            case boost::system::errc::network_unreachable:
                return ErrorType::NETWORK_ERROR;
            default:
                return ErrorType::UNKNOWN_ERROR;
        }
    }

    return ErrorType::UNKNOWN_ERROR;
}

void ErrorClassifier::add_classification_rule(std::function<ErrorType(const std::exception&)> rule) {
    std::lock_guard<std::mutex> lock(mutex_);
    custom_rules_.push_back(rule);
}

void ErrorClassifier::add_http_status_rule(int status_code, ErrorType error_type) {
    std::lock_guard<std::mutex> lock(mutex_);
    http_status_rules_[status_code] = error_type;
}

} // namespace turbo_snail::error_handling