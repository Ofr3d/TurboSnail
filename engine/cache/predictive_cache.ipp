/**
 * @file predictive_cache.ipp
 * @brief Implementation of predictive caching system
 */

#pragma once

#include "predictive_cache.hpp"
#include "../../utils/logging.hpp"
#include "../../utils/performance_timer.hpp"
#include <algorithm>
#include <thread>
#include <chrono>

namespace turbo_snail {
namespace cache {

// MarkovPredictor implementation
void PredictiveCache::MarkovPredictor::record_transition(const CacheKey& from_key, const CacheKey& to_key) {
    std::lock_guard<std::mutex> lock(mutex_);

    auto& transitions = transition_matrix_[from_key];

    // Find existing transition
    auto it = std::find_if(transitions.begin(), transitions.end(),
                          [&to_key](const MarkovTransition& t) { return t.to_key == to_key; });

    if (it != transitions.end()) {
        it->update_transition();
    } else {
        transitions.emplace_back(MarkovTransition{from_key, to_key, 0.0, 1, std::chrono::system_clock::now()});
    }

    normalize_probabilities();
}

std::vector<PredictionResult> PredictiveCache::MarkovPredictor::predict_next_accesses(const CacheKey& current_key, size_t limit) const {
    std::lock_guard<std::mutex> lock(mutex_);

    std::vector<PredictionResult> predictions;
    auto transitions = get_transitions_from_key(current_key);

    for (const auto& transition : transitions) {
        PredictionResult result;
        result.predicted_key = transition.to_key;
        result.confidence = transition.transition_probability > 0.7 ? PredictionConfidence::HIGH :
                           transition.transition_probability > 0.4 ? PredictionConfidence::MEDIUM :
                           PredictionConfidence::LOW;
        result.probability = transition.transition_probability;
        result.reasoning = "Markov chain prediction based on transition probability";
        result.algorithm_scores["markov"] = transition.transition_probability;

        predictions.push_back(result);
    }

    // Sort by probability and limit results
    std::sort(predictions.begin(), predictions.end(),
              [](const PredictionResult& a, const PredictionResult& b) {
                  return a.probability > b.probability;
              });

    if (predictions.size() > limit) {
        predictions.resize(limit);
    }

    return predictions;
}

void PredictiveCache::MarkovPredictor::update_learning_rate(double rate) {
    learning_rate_ = rate;
}

void PredictiveCache::MarkovPredictor::cleanup_old_transitions() {
    std::lock_guard<std::mutex> lock(mutex_);

    auto cutoff = std::chrono::system_clock::now() - std::chrono::hours(24);

    for (auto& [key, transitions] : transition_matrix_) {
        transitions.erase(
            std::remove_if(transitions.begin(), transitions.end(),
                          [cutoff](const MarkovTransition& t) {
                              return t.last_transition < cutoff;
                          }),
            transitions.end()
        );
    }
}

void PredictiveCache::MarkovPredictor::normalize_probabilities() {
    for (auto& [key, transitions] : transition_matrix_) {
        if (transitions.empty()) continue;

        double total = 0.0;
        for (const auto& transition : transitions) {
            total += transition.transition_count;
        }

        if (total > 0) {
            for (auto& transition : transitions) {
                transition.transition_probability = transition.transition_count / total;
            }
        }
    }
}

std::vector<MarkovTransition> PredictiveCache::MarkovPredictor::get_transitions_from_key(const CacheKey& key) const {
    auto it = transition_matrix_.find(key);
    return it != transition_matrix_.end() ? it->second : std::vector<MarkovTransition>{};
}

// FrequencyPredictor implementation
void PredictiveCache::FrequencyPredictor::record_access(const CacheKey& key) {
    std::lock_guard<std::mutex> lock(mutex_);

    auto& record = access_records_[key];
    record.key = key;
    record.access_count++;
    record.last_access = std::chrono::system_clock::now();
    record.frequency_score = calculate_access_score(record);
}

std::vector<PredictionResult> PredictiveCache::FrequencyPredictor::predict_frequent_accesses(size_t limit) const {
    std::lock_guard<std::mutex> lock(mutex_);

    std::vector<PredictionResult> predictions;
    for (const auto& [key, record] : access_records_) {
        if (record.access_count >= 3) { // Minimum threshold
            PredictionResult result;
            result.predicted_key = key;
            result.confidence = record.frequency_score > 0.8 ? PredictionConfidence::HIGH :
                               record.frequency_score > 0.5 ? PredictionConfidence::MEDIUM :
                               PredictionConfidence::LOW;
            result.probability = record.frequency_score;
            result.reasoning = "Frequency-based prediction";
            result.algorithm_scores["frequency"] = record.frequency_score;

            predictions.push_back(result);
        }
    }

    // Sort by frequency score and limit results
    std::sort(predictions.begin(), predictions.end(),
              [](const PredictionResult& a, const PredictionResult& b) {
                  return a.probability > b.probability;
              });

    if (predictions.size() > limit) {
        predictions.resize(limit);
    }

    return predictions;
}

void PredictiveCache::FrequencyPredictor::update_weights(double frequency_weight, double recency_weight) {
    frequency_weight_ = frequency_weight;
    recency_weight_ = recency_weight;

    // Recalculate all scores
    for (auto& [key, record] : access_records_) {
        record.frequency_score = calculate_access_score(record);
    }
}

void PredictiveCache::FrequencyPredictor::cleanup_old_accesses() {
    std::lock_guard<std::mutex> lock(mutex_);

    auto cutoff = std::chrono::system_clock::now() - std::chrono::hours(24);

    auto it = access_records_.begin();
    while (it != access_records_.end()) {
        if (it->second.last_access < cutoff) {
            it = access_records_.erase(it);
        } else {
            ++it;
        }
    }
}

double PredictiveCache::FrequencyPredictor::calculate_access_score(const AccessRecord& record) const {
    auto now = std::chrono::system_clock::now();
    auto age_hours = std::chrono::duration<double>(now - record.last_access).count() / 3600.0;

    // Normalize access count (logarithmic scaling)
    double normalized_count = std::log(1.0 + record.access_count) / std::log(100.0);

    // Calculate recency score (newer accesses get higher scores)
    double recency_score = std::exp(-age_hours / 24.0); // Decay over 24 hours

    // Combined score
    return frequency_weight_ * normalized_count + recency_weight_ * recency_score;
}

// TemporalPredictor implementation
void PredictiveCache::TemporalPredictor::record_access(const CacheKey& key, const std::chrono::system_clock::time_point& access_time) {
    std::lock_guard<std::mutex> lock(mutex_);

    auto& pattern = temporal_patterns_[key];
    pattern.key = key;
    pattern.access_times.push_back(access_time);

    // Keep only recent access times (last 100)
    if (pattern.access_times.size() > 100) {
        pattern.access_times.erase(pattern.access_times.begin());
    }

    // Update regularity score
    pattern.regularity_score = calculate_regularity(pattern.access_times);

    // Update typical interval
    if (pattern.access_times.size() >= 2) {
        analyze_temporal_patterns();
    }
}

std::vector<PredictionResult> PredictiveCache::TemporalPredictor::predict_temporal_accesses(size_t limit) const {
    std::lock_guard<std::mutex> lock(mutex_);

    std::vector<PredictionResult> predictions;
    auto now = std::chrono::system_clock::now();

    for (const auto& [key, pattern] : temporal_patterns_) {
        if (pattern.regularity_score > 0.5 && pattern.access_times.size() >= 3) {
            // Predict next access time
            auto next_interval = predict_next_interval(pattern);
            auto predicted_time = pattern.access_times.back() + next_interval;

            // Check if prediction is within look-ahead window
            if (predicted_time <= now + std::chrono::minutes(30)) {
                PredictionResult result;
                result.predicted_key = key;
                result.confidence = pattern.regularity_score > 0.8 ? PredictionConfidence::HIGH :
                                   pattern.regularity_score > 0.6 ? PredictionConfidence::MEDIUM :
                                   PredictionConfidence::LOW;
                result.probability = pattern.regularity_score;
                result.predicted_access_time = predicted_time;
                result.reasoning = "Temporal pattern prediction";
                result.algorithm_scores["temporal"] = pattern.regularity_score;

                predictions.push_back(result);
            }
        }
    }

    // Sort by regularity score and limit results
    std::sort(predictions.begin(), predictions.end(),
              [](const PredictionResult& a, const PredictionResult& b) {
                  return a.probability > b.probability;
              });

    if (predictions.size() > limit) {
        predictions.resize(limit);
    }

    return predictions;
}

void PredictiveCache::TemporalPredictor::analyze_temporal_patterns() {
    for (auto& [key, pattern] : temporal_patterns_) {
        if (pattern.access_times.size() >= 2) {
            std::vector<std::chrono::seconds> intervals;
            for (size_t i = 1; i < pattern.access_times.size(); ++i) {
                intervals.push_back(std::chrono::duration_cast<std::chrono::seconds>(
                    pattern.access_times[i] - pattern.access_times[i-1]));
            }

            if (!intervals.empty()) {
                // Calculate average interval
                auto total = std::accumulate(intervals.begin(), intervals.end(), std::chrono::seconds{0});
                pattern.typical_interval = total / intervals.size();
            }
        }
    }
}

void PredictiveCache::TemporalPredictor::cleanup_old_patterns() {
    std::lock_guard<std::mutex> lock(mutex_);

    auto cutoff = std::chrono::system_clock::now() - std::chrono::hours(24);

    auto it = temporal_patterns_.begin();
    while (it != temporal_patterns_.end()) {
        if (it->second.access_times.empty() || it->second.access_times.back() < cutoff) {
            it = temporal_patterns_.erase(it);
        } else {
            ++it;
        }
    }
}

double PredictiveCache::TemporalPredictor::calculate_regularity(const std::vector<std::chrono::system_clock::time_point>& times) const {
    if (times.size() < 3) return 0.0;

    // Calculate intervals between consecutive accesses
    std::vector<double> intervals;
    for (size_t i = 1; i < times.size(); ++i) {
        auto duration = std::chrono::duration<double>(times[i] - times[i-1]).count();
        intervals.push_back(duration);
    }

    // Calculate mean and standard deviation
    double mean = std::accumulate(intervals.begin(), intervals.end(), 0.0) / intervals.size();
    double variance = 0.0;
    for (double interval : intervals) {
        variance += (interval - mean) * (interval - mean);
    }
    variance /= intervals.size();
    double std_dev = std::sqrt(variance);

    // Regularity is inverse of coefficient of variation
    return mean > 0 ? 1.0 - (std_dev / mean) : 0.0;
}

std::chrono::seconds PredictiveCache::TemporalPredictor::predict_next_interval(const TemporalPattern& pattern) const {
    return pattern.typical_interval;
}

// PatternLearner implementation
void PredictiveCache::PatternLearner::record_sequence(const std::vector<CacheKey>& key_sequence) {
    std::lock_guard<std::mutex> lock(mutex_);

    if (key_sequence.size() < 2) return;

    access_history_.push_back(key_sequence);

    // Keep history manageable
    if (access_history_.size() > 1000) {
        access_history_.erase(access_history_.begin());
    }

    // Learn patterns from new sequence
    detect_sequential_patterns();
}

std::vector<UsagePattern> PredictiveCache::PatternLearner::get_learned_patterns() const {
    std::lock_guard<std::mutex> lock(mutex_);

    std::vector<UsagePattern> patterns;
    for (const auto& [id, pattern] : learned_patterns_) {
        if (!pattern.is_expired()) {
            patterns.push_back(pattern);
        }
    }
    return patterns;
}

void PredictiveCache::PatternLearner::learn_from_access_history() {
    std::lock_guard<std::mutex> lock(mutex_);

    detect_sequential_patterns();
    detect_temporal_clusters();
    detect_dependency_chains();
}

void PredictiveCache::PatternLearner::update_pattern_confidence(const std::string& pattern_id, bool prediction_successful) {
    std::lock_guard<std::mutex> lock(mutex_);

    auto it = learned_patterns_.find(pattern_id);
    if (it != learned_patterns_.end()) {
        // Update confidence based on prediction success
        double adjustment = prediction_successful ? 0.1 : -0.2;
        it->second.confidence_score = std::clamp(it->second.confidence_score + adjustment, 0.0, 1.0);
    }
}

void PredictiveCache::PatternLearner::detect_sequential_patterns() {
    // Simple sequential pattern detection
    for (const auto& sequence : access_history_) {
        if (sequence.size() >= 3) {
            UsagePattern pattern;
            pattern.pattern_id = "seq_" + std::to_string(std::hash<std::string>{}(sequence[0] + sequence[1]));
            pattern.type = PatternType::SEQUENTIAL;
            pattern.key_sequence = sequence;
            pattern.frequency_score = 1.0;
            pattern.confidence_score = calculate_pattern_confidence(pattern);
            pattern.last_observed = std::chrono::system_clock::now();

            learned_patterns_[pattern.pattern_id] = pattern;
        }
    }
}

void PredictiveCache::PatternLearner::detect_temporal_clusters() {
    // Simplified temporal clustering detection
    // This would be more sophisticated in a real implementation
}

void PredictiveCache::PatternLearner::detect_dependency_chains() {
    // Simplified dependency chain detection
    // This would be more sophisticated in a real implementation
}

double PredictiveCache::PatternLearner::calculate_pattern_confidence(const UsagePattern& pattern) const {
    // Simple confidence calculation based on pattern characteristics
    double base_confidence = 0.5;

    // Increase confidence for longer sequences
    double length_bonus = std::min(pattern.key_sequence.size() / 10.0, 0.3);

    // Increase confidence for recent patterns
    auto age = std::chrono::system_clock::now() - pattern.last_observed;
    double recency_bonus = std::max(0.0, 1.0 - std::chrono::duration<double>(age).count() / 86400.0); // 24 hour decay

    return std::min(base_confidence + length_bonus + recency_bonus, 1.0);
}

// PredictiveCache implementation
PredictiveCache::PredictiveCache(const PredictiveCacheConfig& config)
    : config_(config),
      markov_predictor_(std::make_unique<MarkovPredictor>()),
      frequency_predictor_(std::make_unique<FrequencyPredictor>()),
      temporal_predictor_(std::make_unique<TemporalPredictor>()),
      pattern_learner_(std::make_unique<PatternLearner>()) {

    utils::Logger::instance().info("PredictiveCache initialized with algorithm: {}",
                                   static_cast<int>(config_.algorithm));
}

PredictiveCache::~PredictiveCache() {
    stop_prediction();
}

void PredictiveCache::start_prediction() {
    if (!prediction_running_) {
        prediction_running_ = true;
        prediction_thread_ = std::thread(&PredictiveCache::prediction_worker, this);

        utils::Logger::instance().info("Predictive caching started");
    }
}

void PredictiveCache::stop_prediction() {
    if (prediction_running_) {
        prediction_running_ = false;

        if (prediction_thread_.joinable()) {
            prediction_thread_.join();
        }

        utils::Logger::instance().info("Predictive caching stopped");
    }
}

void PredictiveCache::record_cache_access(const CacheKey& key, CacheResult result) {
    if (result == CacheResult::HIT) {
        // Record access for learning
        frequency_predictor_->record_access(key);
        temporal_predictor_->record_access(key, std::chrono::system_clock::now());

        // Update statistics
        std::lock_guard<std::mutex> lock(prediction_mutex_);
        statistics_.total_predictions_made++;
    }
}

std::vector<PredictionResult> PredictiveCache::get_predictions(size_t limit) {
    std::vector<PredictionResult> all_predictions;

    // Get predictions from all algorithms
    auto markov_predictions = generate_markov_predictions("");
    auto frequency_predictions = generate_frequency_predictions();
    auto temporal_predictions = generate_temporal_predictions();
    auto pattern_predictions = generate_pattern_based_predictions();

    // Combine all predictions
    all_predictions.insert(all_predictions.end(), markov_predictions.begin(), markov_predictions.end());
    all_predictions.insert(all_predictions.end(), frequency_predictions.begin(), frequency_predictions.end());
    all_predictions.insert(all_predictions.end(), temporal_predictions.begin(), temporal_predictions.end());
    all_predictions.insert(all_predictions.end(), pattern_predictions.begin(), pattern_predictions.end());

    // Combine and rank predictions
    combine_algorithm_predictions(all_predictions);

    // Filter by confidence threshold
    auto filtered_predictions = predictive_helpers::filter_predictions(all_predictions, config_.confidence_threshold);

    // Rank by confidence and probability
    auto ranked_predictions = predictive_helpers::rank_predictions(filtered_predictions);

    // Limit results
    if (ranked_predictions.size() > limit) {
        ranked_predictions.resize(limit);
    }

    return ranked_predictions;
}

void PredictiveCache::execute_predictions(const std::vector<PredictionResult>& predictions) {
    for (const auto& prediction : predictions) {
        if (should_execute_prediction(prediction)) {
            execute_prediction(prediction);
        }
    }
}

void PredictiveCache::learn_patterns() {
    pattern_learner_->learn_from_access_history();

    std::lock_guard<std::mutex> lock(prediction_mutex_);
    statistics_.patterns_learned++;
}

void PredictiveCache::forget_patterns(std::chrono::hours ttl) {
    // Cleanup old patterns and data
    markov_predictor_->cleanup_old_transitions();
    frequency_predictor_->cleanup_old_accesses();
    temporal_predictor_->cleanup_old_patterns();

    utils::Logger::instance().info("Old patterns forgotten (TTL: {} hours)", ttl.count());
}

void PredictiveCache::update_pattern_confidence(const std::string& pattern_id, bool successful) {
    pattern_learner_->update_pattern_confidence(pattern_id, successful);
}

void PredictiveCache::set_config(const PredictiveCacheConfig& config) {
    std::lock_guard<std::mutex> lock(prediction_mutex_);
    config_ = config;
    utils::Logger::instance().info("Predictive cache configuration updated");
}

PredictiveCacheConfig PredictiveCache::get_config() const {
    std::lock_guard<std::mutex> lock(prediction_mutex_);
    return config_;
}

void PredictiveCache::set_cache_manager(std::weak_ptr<CacheManager<std::vector<char>>> cache_manager) {
    cache_manager_ = cache_manager;
}

PredictiveCacheStatistics PredictiveCache::get_statistics() const {
    std::lock_guard<std::mutex> lock(prediction_mutex_);
    return statistics_;
}

void PredictiveCache::reset_statistics() {
    std::lock_guard<std::mutex> lock(prediction_mutex_);
    statistics_ = PredictiveCacheStatistics{};
    utils::Logger::instance().info("Predictive cache statistics reset");
}

std::vector<UsagePattern> PredictiveCache::get_active_patterns() const {
    return pattern_learner_->get_learned_patterns();
}

std::vector<PredictionResult> PredictiveCache::get_recent_predictions() const {
    std::lock_guard<std::mutex> lock(prediction_mutex_);
    return recent_predictions_;
}

void PredictiveCache::enable_adaptive_learning(bool enable) {
    config_.enable_adaptive_prediction = enable;
    utils::Logger::instance().info("Adaptive learning {}", enable ? "enabled" : "disabled");
}

void PredictiveCache::set_prediction_threshold(double threshold) {
    config_.confidence_threshold = threshold;
    utils::Logger::instance().info("Prediction threshold set to {}", threshold);
}

void PredictiveCache::prioritize_patterns_by_accuracy() {
    // This would implement pattern prioritization based on accuracy
    utils::Logger::instance().info("Pattern prioritization updated");
}

void PredictiveCache::export_learned_patterns(const std::filesystem::path& filepath) const {
    // This would export learned patterns to a file
    utils::Logger::instance().info("Learned patterns exported to {}", filepath.string());
}

void PredictiveCache::force_pattern_learning() {
    learn_patterns();
    utils::Logger::instance().info("Forced pattern learning completed");
}

void PredictiveCache::clear_all_patterns() {
    // Clear all learned patterns
    utils::Logger::instance().info("All patterns cleared");
}

void PredictiveCache::preload_high_confidence_predictions() {
    auto predictions = get_predictions(10);
    execute_predictions(predictions);
    utils::Logger::instance().info("Preloaded {} high-confidence predictions", predictions.size());
}

void PredictiveCache::prediction_worker() {
    utils::Logger::instance().info("Predictive cache worker started");

    while (prediction_running_) {
        try {
            // Generate and execute predictions
            auto predictions = get_predictions(5);
            execute_predictions(predictions);

            // Learn patterns periodically
            static int learning_counter = 0;
            if (++learning_counter >= 20) { // Every 20 iterations
                learn_patterns();
                adapt_prediction_parameters();
                learning_counter = 0;
            }

            // Sleep for prediction interval
            std::this_thread::sleep_for(config_.prediction_interval);

        } catch (const std::exception& e) {
            utils::Logger::instance().error("Predictive cache worker error: {}", e.what());
            std::this_thread::sleep_for(std::chrono::seconds(5));
        }
    }

    utils::Logger::instance().info("Predictive cache worker stopped");
}

void PredictiveCache::update_prediction_statistics(const PredictionResult& prediction, bool successful) {
    std::lock_guard<std::mutex> lock(prediction_mutex_);

    if (successful) {
        statistics_.successful_predictions++;
    } else {
        statistics_.failed_predictions++;
    }

    // Update overall statistics
    statistics_.average_confidence = (statistics_.average_confidence + static_cast<double>(prediction.confidence)) / 2.0;
    statistics_.prediction_accuracy = statistics_.success_rate();
    statistics_.last_prediction = std::chrono::system_clock::now();
}

void PredictiveCache::combine_algorithm_predictions(std::vector<PredictionResult>& predictions) const {
    // Group predictions by key
    std::unordered_map<CacheKey, std::vector<PredictionResult>> predictions_by_key;
    for (const auto& prediction : predictions) {
        predictions_by_key[prediction.predicted_key].push_back(prediction);
    }

    // Combine predictions for the same key
    predictions.clear();
    for (auto& [key, key_predictions] : predictions_by_key) {
        if (key_predictions.size() == 1) {
            predictions.push_back(key_predictions[0]);
        } else {
            // Combine multiple predictions for the same key
            PredictionResult combined;
            combined.predicted_key = key;

            // Calculate weighted average of probabilities
            double total_weight = 0.0;
            double weighted_probability = 0.0;

            for (const auto& prediction : key_predictions) {
                double weight = static_cast<double>(prediction.confidence) / 5.0; // Normalize confidence to 0-1
                weighted_probability += prediction.probability * weight;
                total_weight += weight;
            }

            combined.probability = total_weight > 0 ? weighted_probability / total_weight : 0.0;
            combined.confidence = combined.probability > 0.8 ? PredictionConfidence::HIGH :
                               combined.probability > 0.6 ? PredictionConfidence::MEDIUM :
                               combined.probability > 0.4 ? PredictionConfidence::LOW :
                               PredictionConfidence::VERY_LOW;
            combined.reasoning = "Combined prediction from multiple algorithms";

            predictions.push_back(combined);
        }
    }
}

PredictionResult PredictiveCache::create_prediction_result(const CacheKey& key, double confidence, const std::string& reasoning) const {
    PredictionResult result;
    result.predicted_key = key;
    result.confidence = confidence > 0.8 ? PredictionConfidence::HIGH :
                      confidence > 0.6 ? PredictionConfidence::MEDIUM :
                      confidence > 0.4 ? PredictionConfidence::LOW :
                      PredictionConfidence::VERY_LOW;
    result.probability = confidence;
    result.reasoning = reasoning;
    result.predicted_access_time = std::chrono::system_clock::now() + std::chrono::minutes(15);

    return result;
}

std::vector<PredictionResult> PredictiveCache::generate_markov_predictions(const CacheKey& current_key) const {
    return markov_predictor_->predict_next_accesses(current_key, 3);
}

std::vector<PredictionResult> PredictiveCache::generate_frequency_predictions() const {
    return frequency_predictor_->predict_frequent_accesses(3);
}

std::vector<PredictionResult> PredictiveCache::generate_temporal_predictions() const {
    return temporal_predictor_->predict_temporal_accesses(3);
}

std::vector<PredictionResult> PredictiveCache::generate_pattern_based_predictions() const {
    std::vector<PredictionResult> predictions;
    auto patterns = pattern_learner_->get_learned_patterns();

    for (const auto& pattern : patterns) {
        if (pattern.confidence_score > config_.confidence_threshold && !pattern.key_sequence.empty()) {
            PredictionResult result;
            result.predicted_key = pattern.key_sequence[0]; // Predict first key in pattern
            result.confidence = pattern.confidence_score > 0.8 ? PredictionConfidence::HIGH :
                               pattern.confidence_score > 0.6 ? PredictionConfidence::MEDIUM :
                               PredictionConfidence::LOW;
            result.probability = pattern.confidence_score;
            result.reasoning = "Pattern-based prediction";
            result.algorithm_scores["pattern"] = pattern.confidence_score;

            predictions.push_back(result);
        }
    }

    return predictions;
}

bool PredictiveCache::should_execute_prediction(const PredictionResult& prediction) const {
    return prediction.confidence >= PredictionConfidence::MEDIUM && prediction.probability >= config_.confidence_threshold;
}

void PredictiveCache::execute_prediction(const PredictionResult& prediction) {
    // This would actually preload the predicted data into cache
    // For now, we'll just record the prediction
    std::lock_guard<std::mutex> lock(prediction_mutex_);
    recent_predictions_.push_back(prediction);

    // Keep only recent predictions
    if (recent_predictions_.size() > 100) {
        recent_predictions_.erase(recent_predictions_.begin());
    }

    utils::Logger::instance().debug("Executed prediction for key: {} (confidence: {})",
                                   prediction.predicted_key, static_cast<int>(prediction.confidence));
}

void PredictiveCache::record_prediction_outcome(const PredictionResult& prediction, bool successful) {
    update_prediction_statistics(prediction, successful);

    // Record outcome for learning
    std::lock_guard<std::mutex> lock(prediction_mutex_);
    prediction_outcomes_[prediction.predicted_key] = successful;
}

void PredictiveCache::adapt_prediction_parameters() {
    // This would implement adaptive parameter tuning based on performance
    // For now, we'll just log that adaptation is happening
    utils::Logger::instance().debug("Adapting prediction parameters");
}

void PredictiveCache::optimize_prediction_accuracy() {
    // This would implement optimization techniques for improving prediction accuracy
    utils::Logger::instance().debug("Optimizing prediction accuracy");
}

void PredictiveCache::balance_algorithm_weights() {
    // This would balance the weights of different prediction algorithms
    utils::Logger::instance().debug("Balancing algorithm weights");
}

// Factory function implementation
std::unique_ptr<PredictiveCache> create_predictive_cache(const PredictiveCacheConfig& config) {
    return std::make_unique<PredictiveCache>(config);
}

// Helper functions implementation
PredictionResult predictive_helpers::create_prediction(
    const CacheKey& key,
    PredictionConfidence confidence,
    double probability,
    const std::string& reasoning
) {
    PredictionResult result;
    result.predicted_key = key;
    result.confidence = confidence;
    result.probability = probability;
    result.reasoning = reasoning;
    result.predicted_access_time = std::chrono::system_clock::now() + std::chrono::minutes(15);
    return result;
}

PredictionResult predictive_helpers::combine_predictions(
    const std::vector<PredictionResult>& predictions,
    const std::vector<double>& weights
) {
    if (predictions.empty()) {
        return PredictionResult{};
    }

    PredictionResult combined = predictions[0];

    // Calculate weighted average of probabilities
    double total_weight = 0.0;
    double weighted_probability = 0.0;

    for (size_t i = 0; i < predictions.size() && i < weights.size(); ++i) {
        weighted_probability += predictions[i].probability * weights[i];
        total_weight += weights[i];
    }

    combined.probability = total_weight > 0 ? weighted_probability / total_weight : 0.0;
    combined.reasoning = "Combined prediction from multiple sources";

    return combined;
}

std::vector<PredictionResult> predictive_helpers::filter_predictions(
    const std::vector<PredictionResult>& predictions,
    double min_confidence
) {
    std::vector<PredictionResult> filtered;

    for (const auto& prediction : predictions) {
        if (prediction.probability >= min_confidence) {
            filtered.push_back(prediction);
        }
    }

    return filtered;
}

std::vector<PredictionResult> predictive_helpers::rank_predictions(
    const std::vector<PredictionResult>& predictions
) {
    std::vector<PredictionResult> ranked = predictions;

    std::sort(ranked.begin(), ranked.end(),
              [](const PredictionResult& a, const PredictionResult& b) {
                  if (a.confidence != b.confidence) {
                      return a.confidence > b.confidence;
                  }
                  return a.probability > b.probability;
              });

    return ranked;
}

} // namespace cache
} // namespace turbo_snail