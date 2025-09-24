/**
 * @file real_time_adaptation_system.hpp
 * @brief Real-time Adaptation System for AI Toolpath Optimization
 *
 * Live monitoring and adaptive optimization including:
 * - Real-time print quality monitoring
 * - Dynamic parameter adjustment
 * - Predictive quality control
 * - Live defect detection and correction
 * - Adaptive cooling and flow control
 */

#pragma once

#include <vector>
#include <memory>
#include <functional>
#include <chrono>
#include <atomic>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>

#include "ai_toolpath_optimizer.hpp"
#include "smart_corner_optimizer.hpp"
#include "../ai/realtime_monitoring.hpp"
#include "../core/geometry/geometry_types.hpp"
#include "../utils/logging.hpp"

namespace turbo_snail {
namespace ai {

/**
 * @brief Real-time adaptation modes
 */
enum class AdaptationMode {
    PASSIVE,            // Monitor only, no automatic changes
    CONSERVATIVE,       // Cautious adaptation
    BALANCED,          // Balanced quality vs speed
    AGGRESSIVE,        // Speed-focused adaptation
    ULTIMATE           // Maximum optimization with risk
};

/**
 * @brief Real-time monitoring data
 */
struct RealTimeMonitoringData {
    double current_quality_score = 0.8;        // Current print quality (0-1)
    double average_quality_score = 0.8;        // Rolling average quality
    double layer_quality_score = 0.8;           // Current layer quality
    double predicted_quality_score = 0.8;       // AI-predicted next layer quality

    // Speed and performance metrics
    double current_print_speed = 60.0;          // mm/s
    double average_print_speed = 60.0;          // Rolling average speed
    double target_print_speed = 60.0;           // AI-optimized target speed
    double speed_adjustment_factor = 1.0;      // Current speed multiplier

    // Defect detection
    std::vector<std::string> detected_defects;  // Current defects
    std::vector<double> defect_severities;      // Defect severity scores (0-1)
    double overall_defect_risk = 0.0;           // Overall defect risk (0-1)

    // Thermal and material metrics
    double nozzle_temperature = 210.0;          // Current nozzle temp
    double bed_temperature = 60.0;              // Current bed temp
    double chamber_temperature = 25.0;          // Current chamber temp
    double material_flow_rate = 100.0;          // Current flow rate percentage

    // Vibration and stability metrics
    double vibration_level = 0.0;               // Current vibration level (0-1)
    double resonance_risk = 0.0;                 // Resonance risk score (0-1)
    double stability_score = 1.0;                // System stability (0-1)

    // Layer and timing information
    int current_layer = 0;                       // Current layer number
    double layer_progress = 0.0;                  // Current layer progress (0-1)
    double estimated_time_remaining = 0.0;       // Estimated time remaining (seconds)
    std::chrono::system_clock::time_point last_update;

    // AI optimization state
    bool adaptation_active = false;              // Is adaptation currently active?
    double adaptation_confidence = 0.8;         // AI confidence in adaptations
    std::string adaptation_strategy;             // Current adaptation strategy
    std::vector<std::string> adaptation_history; // History of adaptations
};

/**
 * @brief Adaptation decision and action
 */
struct AdaptationAction {
    enum class Type {
        SPEED_ADJUSTMENT,           // Adjust print speed
        TEMPERATURE_ADJUSTMENT,     // Adjust temperature
        FLOW_RATE_ADJUSTMENT,       // Adjust material flow
        COOLING_ADJUSTMENT,         // Adjust cooling fan
        RETRACTION_ADJUSTMENT,      // Adjust retraction settings
        ACCELERATION_ADJUSTMENT,    // Adjust acceleration
        QUALITY_CORRECTION,         // Quality-focused correction
        EMERGENCY_STOP             // Emergency stop action
    };

    Type action_type;
    double parameter_value;                  // New parameter value
    double confidence;                        // AI confidence (0-1)
    std::string reason;                      // Reason for adaptation
    std::chrono::system_clock::time_point timestamp;
    double expected_improvement;             // Expected improvement (0-1)
    bool requires_immediate_action = false;  // Requires immediate execution

    AdaptationAction(Type type, double value, double conf, const std::string& why)
        : action_type(type), parameter_value(value), confidence(conf),
          reason(why), expected_improvement(0.1), requires_immediate_action(false) {
        timestamp = std::chrono::system_clock::now();
    }
};

/**
 * @brief Real-time adaptation parameters
 */
struct RealTimeAdaptationParams {
    // Adaptation behavior
    AdaptationMode adaptation_mode = AdaptationMode::BALANCED;
    bool enable_automatic_adaptation = true;
    bool enable_emergency_stop = true;
    double emergency_quality_threshold = 0.3;   // Quality below this triggers emergency stop

    // Adaptation sensitivity
    double quality_sensitivity = 0.5;           // How sensitive to quality changes (0-1)
    double speed_sensitivity = 0.3;             // How sensitive to speed changes (0-1)
    double defect_sensitivity = 0.8;            // How sensitive to defects (0-1)

    // Adaptation limits
    double max_speed_adjustment = 0.3;          // Maximum speed adjustment per cycle
    double max_temperature_adjustment = 10.0;   // Maximum temperature adjustment (°C)
    double max_flow_adjustment = 0.2;           // Maximum flow adjustment (0-1)
    double min_quality_threshold = 0.6;         // Minimum acceptable quality

    // Monitoring intervals
    std::chrono::milliseconds monitoring_interval = std::chrono::milliseconds(100);
    std::chrono::milliseconds analysis_interval = std::chrono::milliseconds(1000);
    std::chrono::milliseconds adaptation_interval = std::chrono::milliseconds(5000);

    // Learning and adaptation
    bool enable_online_learning = true;
    double learning_rate = 0.05;
    int history_window = 100;                   // Number of data points to consider
    bool enable_predictive_adaptation = true;

    // Advanced features
    bool enable_multi_parameter_adaptation = true;
    bool enable_context_aware_adaptation = true;
    bool enable_collaborative_adaptation = false; // For multi-printer scenarios
};

/**
 * @brief Real-time adaptation system for AI toolpath optimization
 */
class RealTimeAdaptationSystem {
public:
    /**
     * @brief Constructor
     * @param adaptation_params Adaptation system parameters
     */
    explicit RealTimeAdaptationSystem(const RealTimeAdaptationParams& adaptation_params = RealTimeAdaptationParams());

    /**
     * @brief Destructor
     */
    ~RealTimeAdaptationSystem();

    /**
     * @brief Initialize the real-time adaptation system
     * @param ai_optimizer AI toolpath optimizer reference
     * @param corner_optimizer Smart corner optimizer reference
     * @return True if initialization successful
     */
    bool initialize(std::shared_ptr<AIToolpathOptimizer> ai_optimizer,
                   std::shared_ptr<SmartCornerOptimizer> corner_optimizer);

    /**
     * @brief Start real-time monitoring and adaptation
     * @return True if started successfully
     */
    bool start_adaptation();

    /**
     * @brief Stop real-time monitoring and adaptation
     */
    void stop_adaptation();

    /**
     * @brief Check if adaptation is currently running
     * @return True if adaptation is active
     */
    bool is_adapting() const;

    /**
     * @brief Update monitoring data from external sources
     * @param monitoring_data New monitoring data
     */
    void update_monitoring_data(const RealTimeMonitoringData& monitoring_data);

    /**
     * @brief Process defect detection event
     * @param defect_type Type of defect detected
     * @param severity Severity of defect (0-1)
     * @param location Location information
     */
    void process_defect_detection(const std::string& defect_type, double severity,
                                 const geometry::Point2D& location);

    /**
     * @brief Get current adaptation actions
     * @return Vector of current adaptation actions
     */
    std::vector<AdaptationAction> get_current_actions() const;

    /**
     * @brief Get current monitoring data
     * @return Current monitoring data
     */
    RealTimeMonitoringData get_current_monitoring_data() const;

    /**
     * @brief Set quality feedback from print monitoring
     * @param actual_quality Actual quality achieved (0-1)
     * @param layer_info Layer information
     */
    void set_quality_feedback(double actual_quality, const std::string& layer_info);

    /**
     * @brief Adapt parameters for next layer based on current data
     * @param next_layer_number Next layer number
     * @return Adapted parameters for next layer
     */
    SpeedOptimizationParams adapt_for_next_layer(int next_layer_number);

    /**
     * @brief Get adaptation statistics
     * @return Adaptation statistics
     */
    struct AdaptationStats {
        size_t total_adaptations_made = 0;
        size_t emergency_stops_triggered = 0;
        double average_quality_improvement = 0.0;
        double average_speed_optimization = 0.0;
        size_t defects_detected = 0;
        size_t defects_prevented = 0;
        double total_adaptation_time = 0.0;
        std::chrono::system_clock::time_point session_start;
        std::chrono::system_clock::time_point last_adaptation;

        // Learning metrics
        size_t learning_iterations = 0;
        double model_accuracy = 0.8;
        double prediction_confidence = 0.8;

        // Performance metrics
        double monitoring_frequency = 0.0;      // Hz
        double adaptation_latency = 0.0;         // milliseconds
    };

    AdaptationStats get_statistics() const;

    /**
     * @brief Set adaptation mode
     * @param mode New adaptation mode
     */
    void set_adaptation_mode(AdaptationMode mode);

    /**
     * @brief Export adaptation data for analysis
     * @param filepath Output file path
     * @return True if export successful
     */
    bool export_adaptation_data(const std::string& filepath) const;

    /**
     * @brief Set callbacks for adaptation events
     * @param action_callback Called when adaptation action is taken
     * @param emergency_callback Called for emergency situations
     */
    void set_adaptation_callbacks(
        std::function<void(const AdaptationAction&)> action_callback,
        std::function<void(const std::string&)> emergency_callback);

private:
    // Main adaptation loop
    void adaptation_loop();
    void monitoring_loop();
    void analysis_loop();

    // Adaptation decision making
    std::vector<AdaptationAction> analyze_and_decide_adaptations();
    AdaptationAction create_speed_adaptation();
    AdaptationAction create_temperature_adaptation();
    AdaptationAction create_flow_rate_adaptation();
    AdaptationAction create_cooling_adaptation();
    AdaptationAction create_quality_correction_adaptation();

    // Predictive analysis
    double predict_next_layer_quality();
    double predict_optimal_speed();
    std::vector<std::string> predict_potential_defects();

    // Quality and defect analysis
    double calculate_quality_trend();
    double calculate_defect_risk_score();
    bool is_emergency_situation();

    // Learning and adaptation
    void update_adaptation_model(const AdaptationAction& action, double outcome);
    void learn_from_pattern(const std::vector<RealTimeMonitoringData>& history);
    void optimize_adaptation_strategy();

    // Parameter adjustment
    SpeedOptimizationParams adjust_speed_parameters(const SpeedOptimizationParams& current_params);
    void adjust_thermal_parameters(double& nozzle_temp, double& bed_temp);
    void adjust_flow_parameters(double& flow_rate);
    void adjust_cooling_parameters(double& fan_speed);

    // Safety and validation
    bool validate_adaptation_action(const AdaptationAction& action);
    bool is_parameter_safe(double new_value, double current_value, double max_change);
    void apply_safety_limits(AdaptationAction& action);

    // Communication with other systems
    void notify_optimizer_of_changes();
    void update_corner_optimizer_settings();

    // Utility methods
    void calculate_statistics();
    double calculate_adaptation_confidence(const AdaptationAction& action);
    std::string generate_adaptation_reason(const AdaptationAction& action);
    void log_adaptation_action(const AdaptationAction& action);

    // Member variables
    RealTimeAdaptationParams params_;
    AdaptationStats stats_;

    // External system references
    std::shared_ptr<AIToolpathOptimizer> ai_optimizer_;
    std::shared_ptr<SmartCornerOptimizer> corner_optimizer_;

    // Thread management
    std::atomic<bool> is_running_;
    std::unique_ptr<std::thread> adaptation_thread_;
    std::unique_ptr<std::thread> monitoring_thread_;
    std::unique_ptr<std::thread> analysis_thread_;

    // Data synchronization
    mutable std::mutex data_mutex_;
    mutable std::mutex action_mutex_;
    std::condition_variable data_condition_;

    // Current state
    RealTimeMonitoringData current_data_;
    std::vector<AdaptationAction> current_actions_;
    std::vector<RealTimeMonitoringData> monitoring_history_;

    // Callbacks
    std::function<void(const AdaptationAction&)> action_callback_;
    std::function<void(const std::string&)> emergency_callback_;

    bool is_initialized_ = false;
};

/**
 * @brief Factory functions for creating real-time adaptation systems
 */

/**
 * @brief Create conservative adaptation system
 * @param ai_optimizer AI toolpath optimizer
 * @param corner_optimizer Smart corner optimizer
 * @return Conservative adaptation system
 */
std::unique_ptr<RealTimeAdaptationSystem> create_conservative_adaptation_system(
    std::shared_ptr<AIToolpathOptimizer> ai_optimizer,
    std::shared_ptr<SmartCornerOptimizer> corner_optimizer);

/**
 * @brief Create balanced adaptation system
 * @param ai_optimizer AI toolpath optimizer
 * @param corner_optimizer Smart corner optimizer
 * @return Balanced adaptation system
 */
std::unique_ptr<RealTimeAdaptationSystem> create_balanced_adaptation_system(
    std::shared_ptr<AIToolpathOptimizer> ai_optimizer,
    std::shared_ptr<SmartCornerOptimizer> corner_optimizer);

/**
 * @brief Create aggressive adaptation system
 * @param ai_optimizer AI toolpath optimizer
 * @param corner_optimizer Smart corner optimizer
 * @return Aggressive adaptation system
 */
std::unique_ptr<RealTimeAdaptationSystem> create_aggressive_adaptation_system(
    std::shared_ptr<AIToolpathOptimizer> ai_optimizer,
    std::shared_ptr<SmartCornerOptimizer> corner_optimizer);

/**
 * @brief Create ultimate adaptation system with all features
 * @param ai_optimizer AI toolpath optimizer
 * @param corner_optimizer Smart corner optimizer
 * @return Ultimate adaptation system
 */
std::unique_ptr<RealTimeAdaptationSystem> create_ultimate_adaptation_system(
    std::shared_ptr<AIToolpathOptimizer> ai_optimizer,
    std::shared_ptr<SmartCornerOptimizer> corner_optimizer);

} // namespace ai
} // namespace turbo_snail