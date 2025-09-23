/**
 * @file predictive_cache.hpp
 * @brief Predictive caching system based on usage patterns
 */

#pragma once

#include "cache_types.hpp"
#include "cache_manager.hpp"
#include <memory>
#include <vector>
#include <unordered_map>
#include <chrono>
#include <functional>
#include <queue>
#include <atomic>

namespace turbo_snail {
namespace cache {

/**
 * @brief Prediction algorithms for predictive caching
 */
enum class PredictionAlgorithm {
    MARKOV_CHAIN,       // Markov chain-based prediction
    FREQUENCY_ANALYSIS, // Frequency-based prediction
    TEMPORAL_PATTERN,   // Temporal pattern analysis
    ML_BASED,          // Machine learning-based prediction
    HYBRID            // Hybrid approach combining multiple algorithms
};

/**
 * @brief Prediction confidence levels
 */
enum class PredictionConfidence {
    VERY_LOW = 1,
    LOW = 2,
    MEDIUM = 3,
    HIGH = 4,
    VERY_HIGH = 5
};

/**
 * @brief Usage pattern types
 */
enum class PatternType {
    SEQUENTIAL,        // Sequential access patterns
    TEMPORAL_CLUSTER,  // Temporally clustered access
    FREQUENCY_BASED,   // Frequency-based patterns
    DEPENDENCY_CHAIN,  // Dependency-based patterns
    USER_BEHAVIOR,     // User behavior patterns
    SYSTEM_TRIGGERED   // System-triggered patterns
};

/**
 * @brief Usage pattern definition
 */
struct UsagePattern {
    std::string pattern_id;
    PatternType type;
    std::vector<CacheKey> key_sequence;
    std::chrono::system_clock::time_pattern time_pattern;
    double frequency_score = 0.0;
    double confidence_score = 0.0;
    std::chrono::system_clock::time_point last_observed;
    std::chrono::system_clock::time_point next_predicted;
    std::unordered_map<std::string, double> metadata;

    bool is_expired(std::chrono::hours ttl = std::chrono::hours(24)) const {
        auto now = std::chrono::system_clock::now();
        return (now - last_observed) > ttl;
    }
};

/**
 * @brief Prediction result
 */
struct PredictionResult {
    CacheKey predicted_key;
    PredictionConfidence confidence;
    double probability = 0.0;
    std::chrono::system_clock::time_point predicted_access_time;
    std::string reasoning;
    std::vector<std::string> supporting_evidence;
    std::unordered_map<std::string, double> algorithm_scores;
};

/**
 * @brief Predictive cache configuration
 */
struct PredictiveCacheConfig {
    PredictionAlgorithm algorithm = PredictionAlgorithm::HYBRID;
    bool enable_learning = true;
    bool enable_adaptive_prediction = true;

    size_t max_patterns_tracked = 10000;
    size_t min_pattern_occurrences = 3;
    double confidence_threshold = 0.6;

    std::chrono::seconds prediction_interval = std::chrono::seconds(30);
    std::chrono::hours pattern_ttl = std::chrono::hours(48);
    std::chrono::minutes look_ahead_window = std::chrono::minutes(30);

    double markov_learning_rate = 0.1;
    double temporal_weight = 0.3;
    double frequency_weight = 0.4;
    double recency_weight = 0.3;

    // Algorithm-specific weights
    double markov_weight = 0.3;
    double frequency_weight_specific = 0.2;
    double temporal_weight_specific = 0.2;
    double ml_weight = 0.3;
};

/**
 * @brief Markov chain state transition
 */
struct MarkovTransition {
    CacheKey from_key;
    CacheKey to_key;
    double transition_probability = 0.0;
    size_t transition_count = 0;
    std::chrono::system_clock::time_point last_transition;

    void update_transition() {
        transition_count++;
        last_transition = std::chrono::system_clock::now();
    }
};

/**
 * @brief Predictive caching statistics
 */
struct PredictiveCacheStatistics {
    size_t total_predictions_made = 0;
    size_t successful_predictions = 0;
    size_t failed_predictions = 0;
    size_t patterns_learned = 0;
    size_t active_patterns = 0;

    double average_confidence = 0.0;
    double prediction_accuracy = 0.0;
    double pattern_coverage = 0.0;

    std::chrono::system_clock::time_point prediction_started;
    std::chrono::system_clock::time_point last_prediction;

    std::unordered_map<PredictionAlgorithm, size_t> predictions_by_algorithm;
    std::unordered_map<PatternType, size_t> patterns_by_type;

    double success_rate() const {
        size_t total = successful_predictions + failed_predictions;
        return total > 0 ? static_cast<double>(successful_predictions) / total : 0.0;
    }

    double accuracy_rate() const {
        return prediction_accuracy;
    }
};

/**
 * @brief Predictive caching system
 *
 * Features:
 * - Multiple prediction algorithms (Markov chains, frequency analysis, temporal patterns)
 * - Adaptive learning and pattern recognition
 * - Confidence-based prediction and preloading
 * - Performance monitoring and optimization
 */
class PredictiveCache {
public:
    /**
     * @brief Markov chain predictor
     */
    class MarkovPredictor {
    public:
        void record_transition(const CacheKey& from_key, const CacheKey& to_key);
        std::vector<PredictionResult> predict_next_accesses(const CacheKey& current_key, size_t limit = 5) const;
        void update_learning_rate(double rate);
        void cleanup_old_transitions();

    private:
        std::unordered_map<CacheKey, std::vector<MarkovTransition>> transition_matrix_;
        mutable std::mutex mutex_;
        double learning_rate_ = 0.1;

        void normalize_probabilities();
        std::vector<MarkovTransition> get_transitions_from_key(const CacheKey& key) const;
    };

    /**
     * @brief Frequency-based predictor
     */
    class FrequencyPredictor {
    public:
        void record_access(const CacheKey& key);
        std::vector<PredictionResult> predict_frequent_accesses(size_t limit = 10) const;
        void update_weights(double frequency_weight, double recency_weight);
        void cleanup_old_accesses();

    private:
        struct AccessRecord {
            CacheKey key;
            size_t access_count = 0;
            std::chrono::system_clock::time_point last_access;
            double frequency_score = 0.0;
        };

        std::unordered_map<CacheKey, AccessRecord> access_records_;
        mutable std::mutex mutex_;
        double frequency_weight_ = 0.4;
        double recency_weight_ = 0.3;

        double calculate_access_score(const AccessRecord& record) const;
    };

    /**
     * @brief Temporal pattern predictor
     */
    class TemporalPredictor {
    public:
        void record_access(const CacheKey& key, const std::chrono::system_clock::time_point& access_time);
        std::vector<PredictionResult> predict_temporal_accesses(size_t limit = 5) const;
        void analyze_temporal_patterns();
        void cleanup_old_patterns();

    private:
        struct TemporalPattern {
            CacheKey key;
            std::vector<std::chrono::system_clock::time_point> access_times;
            std::chrono::seconds typical_interval;
            double regularity_score = 0.0;
        };

        std::unordered_map<CacheKey, TemporalPattern> temporal_patterns_;
        mutable std::mutex mutex_;

        double calculate_regularity(const std::vector<std::chrono::system_clock::time_point>& times) const;
        std::chrono::seconds predict_next_interval(const TemporalPattern& pattern) const;
    };

    /**
     * @brief Pattern learning engine
     */
    class PatternLearner {
    public:
        void record_sequence(const std::vector<CacheKey>& key_sequence);
        std::vector<UsagePattern> get_learned_patterns() const;
        void learn_from_access_history();
        void update_pattern_confidence(const std::string& pattern_id, bool prediction_successful);

    private:
        std::unordered_map<std::string, UsagePattern> learned_patterns_;
        mutable std::mutex mutex_;
        std::vector<std::vector<CacheKey>> access_history_;

        void detect_sequential_patterns();
        void detect_temporal_clusters();
        void detect_dependency_chains();
        double calculate_pattern_confidence(const UsagePattern& pattern) const;
    };

    /**
     * @brief Construct a new Predictive Cache
     */
    PredictiveCache(const PredictiveCacheConfig& config = PredictiveCacheConfig{});

    /**
     * @brief Destroy the Predictive Cache
     */
    ~PredictiveCache();

    // Core prediction operations
    void start_prediction();
    void stop_prediction();
    void record_cache_access(const CacheKey& key, CacheResult result);
    std::vector<PredictionResult> get_predictions(size_t limit = 10);
    void execute_predictions(const std::vector<PredictionResult>& predictions);

    // Pattern learning
    void learn_patterns();
    void forget_patterns(std::chrono::hours ttl = std::chrono::hours(24));
    void update_pattern_confidence(const std::string& pattern_id, bool successful);

    // Configuration and control
    void set_config(const PredictiveCacheConfig& config);
    PredictiveCacheConfig get_config() const;
    void set_cache_manager(std::weak_ptr<CacheManager<std::vector<char>>> cache_manager);

    // Statistics and monitoring
    PredictiveCacheStatistics get_statistics() const;
    void reset_statistics();
    std::vector<UsagePattern> get_active_patterns() const;
    std::vector<PredictionResult> get_recent_predictions() const;

    // Advanced features
    void enable_adaptive_learning(bool enable);
    void set_prediction_threshold(double threshold);
    void prioritize_patterns_by_accuracy();
    void export_learned_patterns(const std::filesystem::path& filepath) const;

    // Manual control
    void force_pattern_learning();
    void clear_all_patterns();
    void preload_high_confidence_predictions();

private:
    PredictiveCacheConfig config_;
    std::weak_ptr<CacheManager<std::vector<char>>> cache_manager_;

    // Predictors
    std::unique_ptr<MarkovPredictor> markov_predictor_;
    std::unique_ptr<FrequencyPredictor> frequency_predictor_;
    std::unique_ptr<TemporalPredictor> temporal_predictor_;
    std::unique_ptr<PatternLearner> pattern_learner_;

    // Prediction management
    std::thread prediction_thread_;
    std::atomic<bool> prediction_running_{false};
    mutable std::mutex prediction_mutex_;

    // Analytics
    PredictiveCacheStatistics statistics_;
    std::vector<PredictionResult> recent_predictions_;
    std::unordered_map<std::string, bool> prediction_outcomes_;

    // Private methods
    void prediction_worker();
    void update_prediction_statistics(const PredictionResult& prediction, bool successful);
    void combine_algorithm_predictions(std::vector<PredictionResult>& predictions) const;
    PredictionResult create_prediction_result(const CacheKey& key, double confidence, const std::string& reasoning) const;

    std::vector<PredictionResult> generate_markov_predictions(const CacheKey& current_key) const;
    std::vector<PredictionResult> generate_frequency_predictions() const;
    std::vector<PredictionResult> generate_temporal_predictions() const;
    std::vector<PredictionResult> generate_pattern_based_predictions() const;

    bool should_execute_prediction(const PredictionResult& prediction) const;
    void execute_prediction(const PredictionResult& prediction);
    void record_prediction_outcome(const PredictionResult& prediction, bool successful);

    // Adaptive learning
    void adapt_prediction_parameters();
    void optimize_prediction_accuracy();
    void balance_algorithm_weights();
};

/**
 * @brief Factory function to create predictive cache
 */
std::unique_ptr<PredictiveCache> create_predictive_cache(
    const PredictiveCacheConfig& config = PredictiveCacheConfig{}
);

/**
 * @brief Helper functions for predictive caching scenarios
 */
namespace predictive_helpers {

// Create prediction result
PredictionResult create_prediction(
    const CacheKey& key,
    PredictionConfidence confidence,
    double probability,
    const std::string& reasoning
);

// Combine multiple predictions with confidence weighting
PredictionResult combine_predictions(
    const std::vector<PredictionResult>& predictions,
    const std::vector<double>& weights
);

// Filter predictions by confidence threshold
std::vector<PredictionResult> filter_predictions(
    const std::vector<PredictionResult>& predictions,
    double min_confidence = 0.6
);

// Rank predictions by confidence and probability
std::vector<PredictionResult> rank_predictions(
    const std::vector<PredictionResult>& predictions
);

} // namespace predictive_helpers

} // namespace cache
} // namespace turbo_snail

#include "predictive_cache.ipp" // Implementation file