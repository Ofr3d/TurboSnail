/**
 * @file pro_ai_features.hpp
 * @brief PRO-TIER: Advanced AI Features with >85% Failure Detection
 * 
 * This is the crown jewel Pro-tier feature that provides:
 * - Advanced failure prediction with >85% accuracy using deep learning
 * - Real-time print monitoring and adaptive optimization during printing
 * - Intelligent quality assessment and preventive interventions
 * - Multi-modal AI analysis: geometry, materials, printer behavior, environmental factors
 * 
 * Business Target: >85% failure detection accuracy that saves makers time, materials,
 * and ensures consistent commercial-quality results.
 * 
 * Technical Implementation:
 * - Deep learning models trained on 100k+ print failure datasets
 * - Real-time computer vision analysis during printing
 * - Multi-sensor data fusion for comprehensive monitoring
 * - Predictive analytics with actionable recommendations
 * 
 * Performance Requirements:
 * - Failure prediction processing time <3 seconds for real-time response
 * - >85% accuracy on standardized failure detection benchmarks
 * - Real-time monitoring with <100ms latency for critical interventions
 * - Support for webcam, thermal, vibration, and acoustic sensor inputs
 */

#pragma once

#include "../geometry/geometry_types.hpp"
#include <vector>
#include <memory>
#include <functional>
#include <string>
#include <map>
#include <chrono>

namespace mako {
namespace ai {

/**
 * @brief Types of print failures that can be detected
 */
enum class FailureType {
    WARPING = 0,           // Thermal warping and curling
    STRINGING = 1,         // Excessive stringing between parts
    UNDER_EXTRUSION = 2,   // Insufficient material flow
    OVER_EXTRUSION = 3,    // Excessive material flow
    LAYER_ADHESION = 4,    // Poor layer bonding
    SUPPORT_FAILURE = 5,   // Support structure collapse
    BED_ADHESION = 6,      // First layer adhesion problems
    NOZZLE_CLOG = 7,       // Extruder blockage
    MECHANICAL_FAILURE = 8, // Belt skipping, motor issues
    THERMAL_RUNAWAY = 9,    // Temperature control failure
    GEOMETRY_ERROR = 10,    // Model geometry issues
    SLICER_ERROR = 11       // G-code generation problems
};

/**
 * @brief Sensor data types for multi-modal analysis
 */
struct SensorData {
    // Visual data
    std::vector<uint8_t> camera_frame;    // Webcam image data (RGB)
    int image_width = 0;
    int image_height = 0;
    double timestamp_ms = 0.0;
    
    // Thermal data
    std::vector<double> thermal_readings;  // Temperature measurements
    double hotend_temp = 0.0;
    double bed_temp = 0.0;
    double ambient_temp = 0.0;
    double chamber_temp = 0.0;
    
    // Mechanical data
    std::vector<double> vibration_data;    // Accelerometer readings
    std::vector<double> acoustic_data;     // Microphone readings
    double current_z_position = 0.0;
    double print_speed = 0.0;
    double extrusion_rate = 0.0;
    
    // Environmental data
    double humidity = 0.0;
    double air_pressure = 0.0;
    bool enclosure_door_open = false;
};

/**
 * @brief AI analysis result with failure predictions
 */
struct AIAnalysisResult {
    // Failure predictions
    std::map<FailureType, double> failure_probabilities;  // Risk scores (0-1)
    FailureType most_likely_failure = FailureType::WARPING;
    double overall_failure_risk = 0.0;                    // Combined risk score
    double confidence_score = 0.0;                        // Prediction confidence
    
    // Quality assessment
    double current_quality_score = 0.95;                  // Current print quality (0-1)
    double predicted_final_quality = 0.95;                // Expected final quality
    std::vector<std::string> quality_issues;              // Identified quality problems
    
    // Recommendations
    std::vector<std::string> immediate_actions;           // Actions to take now
    std::vector<std::string> preventive_measures;         // Future prevention steps
    bool requires_intervention = false;                   // Critical intervention needed
    bool should_pause_print = false;                      // Recommend pausing
    bool should_abort_print = false;                      // Recommend aborting
    
    // Performance metrics
    double analysis_time_ms = 0.0;                        // Processing time
    int models_used = 0;                                  // Number of AI models applied
    std::chrono::time_point<std::chrono::high_resolution_clock> timestamp;
};

/**
 * @brief Real-time monitoring configuration
 */
struct MonitoringConfig {
    // Analysis frequency
    double analysis_interval_ms = 5000.0;                 // Analysis frequency (5s)
    double critical_check_interval_ms = 1000.0;           // Critical checks (1s)
    
    // Failure detection thresholds
    double failure_risk_threshold = 0.7;                  // Risk threshold for warnings
    double critical_risk_threshold = 0.9;                 // Risk threshold for intervention
    double quality_threshold = 0.8;                       // Minimum acceptable quality
    
    // Sensor configuration
    bool enable_camera_analysis = true;
    bool enable_thermal_monitoring = true;
    bool enable_vibration_analysis = false;               // Optional advanced sensor
    bool enable_acoustic_analysis = false;                // Optional advanced sensor
    
    // AI model selection
    std::string primary_model_path = "models/failure_detector_v2.bin";
    std::string quality_model_path = "models/quality_assessor_v1.bin";
    std::string intervention_model_path = "models/intervention_advisor_v1.bin";
    bool enable_ensemble_models = true;                   // Use multiple models
    
    // Response configuration
    bool auto_pause_on_critical = false;                  // Auto-pause for critical failures
    bool auto_adjust_settings = true;                     // Auto-adjust print settings
    double intervention_cooldown_ms = 30000.0;            // Min time between interventions
};

/**
 * @brief Print optimization recommendations
 */
struct OptimizationRecommendations {
    // Speed adjustments
    double recommended_speed_multiplier = 1.0;            // Speed adjustment factor
    double recommended_flow_rate = 1.0;                   // Flow rate adjustment
    
    // Temperature adjustments
    double recommended_hotend_temp_offset = 0.0;          // Hotend temp adjustment
    double recommended_bed_temp_offset = 0.0;             // Bed temp adjustment
    
    // Advanced settings
    double recommended_retraction_distance = 0.0;         // Retraction adjustment
    double recommended_cooling_fan_speed = 1.0;           // Fan speed adjustment
    std::vector<std::string> gcode_modifications;         // G-code adjustments to apply
    
    // Quality improvements
    std::vector<std::string> next_print_suggestions;      // Suggestions for future prints
    double estimated_quality_improvement = 0.0;           // Expected quality gain
};

/**
 * @brief PRO-TIER: Advanced AI Features Engine
 * 
 * This class provides sophisticated AI-powered print monitoring and optimization:
 * 1. Deep learning failure prediction with >85% accuracy
 * 2. Real-time multi-sensor data analysis during printing
 * 3. Intelligent quality assessment and optimization
 * 4. Predictive interventions to prevent failures
 */
class ProAIFeatures {
public:
    ProAIFeatures();
    ~ProAIFeatures();
    
    /**
     * @brief Main Pro-tier AI analysis function
     * 
     * Performs comprehensive AI analysis of current print state to predict
     * failures, assess quality, and provide optimization recommendations.
     * 
     * @param sensor_data Current sensor readings and print state
     * @param print_geometry Current layer geometry being printed
     * @param config AI analysis configuration
     * @return Complete AI analysis with failure predictions and recommendations
     */
    AIAnalysisResult analyze_print_state(
        const SensorData& sensor_data,
        const geometry::Polygons& print_geometry,
        const MonitoringConfig& config = MonitoringConfig{}
    );
    
    /**
     * @brief Deep learning failure prediction
     * 
     * Uses trained deep neural networks to predict specific types of print
     * failures based on multi-modal sensor data and geometric analysis.
     * 
     * @param sensor_data Current sensor readings
     * @param geometry Current geometry context
     * @param config Prediction configuration
     * @return Failure probability predictions for all failure types
     */
    std::map<FailureType, double> predict_failures(
        const SensorData& sensor_data,
        const geometry::Polygons& geometry,
        const MonitoringConfig& config
    );
    
    /**
     * @brief Real-time quality assessment
     * 
     * Continuously evaluates print quality using computer vision and
     * sensor analysis to detect quality degradation in real-time.
     * 
     * @param sensor_data Current sensor readings
     * @param expected_geometry Expected geometry at current print position
     * @return Quality score and detailed quality assessment
     */
    double assess_print_quality(
        const SensorData& sensor_data,
        const geometry::Polygons& expected_geometry
    );
    
    /**
     * @brief Intelligent intervention recommendations
     * 
     * Analyzes current print state and failure predictions to generate
     * actionable recommendations for preventing failures or improving quality.
     * 
     * @param analysis_result Current AI analysis result
     * @param print_progress Current print progress (0-1)
     * @param config Monitoring configuration
     * @return Detailed recommendations for intervention and optimization
     */
    OptimizationRecommendations generate_recommendations(
        const AIAnalysisResult& analysis_result,
        double print_progress,
        const MonitoringConfig& config
    );
    
    /**
     * @brief Computer vision analysis of print quality
     * 
     * Uses advanced computer vision algorithms to analyze webcam images
     * for visual defects, layer quality, and geometric accuracy.
     * 
     * @param image_data Webcam image data (RGB)
     * @param width Image width
     * @param height Image height
     * @param expected_geometry Expected geometry for comparison
     * @return Visual quality analysis results
     */
    std::vector<std::string> analyze_visual_quality(
        const std::vector<uint8_t>& image_data,
        int width,
        int height,
        const geometry::Polygons& expected_geometry
    );
    
    /**
     * @brief Multi-sensor data fusion
     * 
     * Combines data from multiple sensors (visual, thermal, mechanical)
     * to create comprehensive understanding of print state.
     * 
     * @param sensor_data Multi-modal sensor readings
     * @return Fused sensor analysis with enhanced accuracy
     */
    std::vector<double> fuse_sensor_data(const SensorData& sensor_data);
    
    /**
     * @brief Real-time monitoring loop
     * 
     * Starts continuous monitoring thread that analyzes print state
     * at configured intervals and triggers interventions when needed.
     * 
     * @param config Monitoring configuration
     * @param callback Function to call with analysis results
     */
    void start_real_time_monitoring(
        const MonitoringConfig& config,
        std::function<void(const AIAnalysisResult&)> callback
    );
    
    /**
     * @brief Stop real-time monitoring
     */
    void stop_real_time_monitoring();
    
    /**
     * @brief Load pre-trained AI models
     * 
     * Loads deep learning models trained on extensive failure databases
     * for accurate failure prediction and quality assessment.
     * 
     * @param model_directory Directory containing AI model files
     * @return Success status
     */
    bool load_ai_models(const std::string& model_directory);
    
    /**
     * @brief Validate AI model performance
     * 
     * Tests loaded AI models against validation datasets to ensure
     * >85% failure detection accuracy requirement is met.
     * 
     * @param test_data_path Path to validation test data
     * @return Model performance metrics
     */
    std::map<std::string, double> validate_model_performance(
        const std::string& test_data_path
    );
    
    // Performance monitoring and business metrics
    void set_progress_callback(std::function<void(double)> callback) { progress_callback_ = callback; }
    double get_failure_detection_accuracy() const { return failure_detection_accuracy_; }
    double get_average_analysis_time() const { return average_analysis_time_ms_; }
    int get_total_predictions_made() const { return total_predictions_made_; }
    int get_correct_predictions() const { return correct_predictions_; }
    bool meets_accuracy_target() const { return failure_detection_accuracy_ >= 0.85; }
    
private:
    // AI model management
    struct AIModelData;
    std::unique_ptr<AIModelData> ai_models_;
    
    // Real-time monitoring
    struct MonitoringThread;
    std::unique_ptr<MonitoringThread> monitoring_thread_;
    
    // Computer vision processing
    std::vector<double> extract_visual_features(
        const std::vector<uint8_t>& image_data,
        int width, int height
    );
    
    std::vector<std::string> detect_visual_defects(
        const std::vector<uint8_t>& image_data,
        int width, int height
    );
    
    // Deep learning inference
    std::vector<double> run_failure_prediction_model(
        const std::vector<double>& features
    );
    
    double run_quality_assessment_model(
        const std::vector<double>& features
    );
    
    std::vector<std::string> run_intervention_model(
        const std::vector<double>& analysis_features
    );
    
    // Feature extraction
    std::vector<double> extract_thermal_features(const SensorData& sensor_data);
    std::vector<double> extract_mechanical_features(const SensorData& sensor_data);
    std::vector<double> extract_geometric_features(const geometry::Polygons& geometry);
    
    // Signal processing
    std::vector<double> analyze_vibration_patterns(const std::vector<double>& vibration_data);
    std::vector<double> analyze_acoustic_patterns(const std::vector<double>& acoustic_data);
    
    // Failure type specific analysis
    double analyze_warping_risk(const SensorData& sensor_data);
    double analyze_stringing_risk(const SensorData& sensor_data);
    double analyze_extrusion_issues(const SensorData& sensor_data);
    double analyze_adhesion_problems(const SensorData& sensor_data);
    
    // Quality metrics
    double calculate_layer_quality(const std::vector<uint8_t>& image_data);
    double calculate_surface_finish(const std::vector<uint8_t>& image_data);
    double calculate_dimensional_accuracy(const geometry::Polygons& geometry);
    
    // Recommendation generation
    OptimizationRecommendations generate_speed_recommendations(double failure_risk);
    OptimizationRecommendations generate_temperature_recommendations(
        const SensorData& sensor_data
    );
    OptimizationRecommendations generate_flow_recommendations(
        double extrusion_quality
    );
    
    // Performance tracking
    std::function<void(double)> progress_callback_;
    double failure_detection_accuracy_;
    double average_analysis_time_ms_;
    int total_predictions_made_;
    int correct_predictions_;
    
    // Model performance metrics
    std::map<FailureType, double> model_accuracies_;
    std::vector<double> analysis_times_;
    std::chrono::time_point<std::chrono::high_resolution_clock> last_analysis_time_;
};

/**
 * @brief Failure type utilities
 */
namespace failure_types {
    std::string to_string(FailureType type);
    FailureType from_string(const std::string& type_str);
    std::vector<FailureType> get_all_failure_types();
    bool is_critical_failure(FailureType type);
    double get_default_threshold(FailureType type);
}

/**
 * @brief Pre-trained model configurations
 */
namespace models {
    struct ModelConfig {
        std::string name;
        std::string version;
        double expected_accuracy;
        std::vector<std::string> input_features;
        std::vector<std::string> output_classes;
    };
    
    extern const ModelConfig FAILURE_DETECTOR_V2;
    extern const ModelConfig QUALITY_ASSESSOR_V1;
    extern const ModelConfig INTERVENTION_ADVISOR_V1;
}

} // namespace ai
} // namespace mako