#pragma once

#include "../include/plugin_system.hpp"
#include <string>
#include <vector>
#include <map>

namespace TurboSnail {
namespace Plugin {

/**
 * @brief Example Machine Learning Plugin - AI-powered print optimization
 *
 * This plugin demonstrates how to implement a machine learning plugin
 * that can analyze print quality, predict failures, and optimize parameters.
 */
class ExampleMLPlugin : public IMachineLearningPlugin {
public:
    ExampleMLPlugin();
    ~ExampleMLPlugin() override;

    // IPlugin interface implementation
    bool initialize() override;
    void shutdown() override;
    bool is_initialized() const override;

    PluginMetadata get_metadata() const override;
    PluginType get_type() const override;
    std::vector<PluginCapability> get_capabilities() const override;

    bool configure(const std::map<std::string, std::string>& config) override;
    std::map<std::string, std::string> get_configuration() const override;
    bool validate_configuration() const override;

    bool is_enabled() const override;
    void set_enabled(bool enabled) override;
    double get_performance_score() const override;
    std::string get_status() const override;

    bool send_message(const std::string& message, std::string& response) override;
    bool register_callback(const std::string& event, std::function<void(const std::string&)> callback) override;

    // IMachineLearningPlugin interface implementation
    bool load_model(const std::string& model_path) override;
    bool unload_model() override;
    bool is_model_loaded() const override;
    std::string get_model_info() const override;

    bool can_predict_print_quality() const override;
    bool predict_print_quality(const std::string& gcode, double& quality_score) override;

    bool can_predict_print_time() const override;
    bool predict_print_time(const std::string& gcode, double& predicted_time) override;

    bool can_predict_failures() const override;
    bool predict_failures(const std::string& gcode, std::vector<std::string>& warnings) override;

    bool can_train_models() const override;
    bool train_model(const std::vector<std::string>& training_data,
                    const std::map<std::string, std::string>& training_params) override;

    bool can_optimize_parameters() const override;
    bool optimize_parameters(const std::map<std::string, double>& current_params,
                            std::map<std::string, double>& optimized_params) override;

private:
    // Plugin state
    bool initialized_;
    bool enabled_;
    double performance_score_;
    std::string status_;

    // Configuration
    std::map<std::string, std::string> config_;
    bool enable_gpu_acceleration_;
    int model_complexity_;
    double confidence_threshold_;
    std::string model_type_;

    // Model information
    std::string current_model_path_;
    bool model_loaded_;
    std::string model_info_;
    double model_accuracy_;
    std::chrono::system_clock::time_point model_loaded_at_;

    // ML capabilities flags
    bool quality_prediction_enabled_;
    bool time_prediction_enabled_;
    bool failure_prediction_enabled_;
    bool training_enabled_;
    bool optimization_enabled_;

    // Statistics
    size_t predictions_made_;
    size_t training_sessions_;
    size_t optimization_sessions_;
    double total_prediction_time_;
    double total_training_time_;
    double total_optimization_time_;

    // Model data (simplified for example)
    std::map<std::string, double> model_weights_;
    std::vector<std::string> feature_names_;
    std::map<std::string, double> normalization_params_;

    // Event callbacks
    std::map<std::string, std::function<void(const std::string&)>> callbacks_;

    // Helper functions
    bool load_model_weights(const std::string& model_path);
    bool save_model_weights(const std::string& model_path);
    void initialize_default_model();

    std::vector<double> extract_features(const std::string& gcode);
    double normalize_feature(double value, const std::string& feature_name);
    double apply_model(const std::vector<double>& features);

    bool predict_quality_internal(const std::vector<double>& features, double& quality_score);
    bool predict_time_internal(const std::vector<double>& features, double& predicted_time);
    bool predict_failures_internal(const std::vector<double>& features, std::vector<std::string>& warnings);

    bool train_model_internal(const std::vector<std::vector<double>>& training_features,
                             const std::vector<double>& training_labels,
                             const std::map<std::string, std::string>& training_params);

    bool optimize_parameters_internal(const std::map<std::string, double>& current_params,
                                   const std::vector<double>& features,
                                   std::map<std::string, double>& optimized_params);

    void update_performance_metrics();
    void log_ml_operation(const std::string& operation, bool success, double duration);

    // Feature extraction helpers
    double extract_layer_height_features(const std::string& gcode);
    double extract_speed_features(const std::string& gcode);
    double extract_temperature_features(const std::string& gcode);
    double extract_complexity_features(const std::string& gcode);
    double extract_material_features(const std::string& gcode);

    // Model training helpers
    double calculate_loss(const std::vector<double>& predictions, const std::vector<double>& labels);
    void update_weights(const std::vector<double>& gradients, double learning_rate);
    std::vector<double> forward_pass(const std::vector<double>& features);
    std::vector<double> backward_pass(const std::vector<double>& features, const std::vector<double>& labels);

    // Validation helpers
    bool validate_gcode_input(const std::string& gcode);
    bool validate_parameters(const std::map<std::string, double>& params);
    bool check_model_compatibility(const std::string& model_path);
};

// Factory function for plugin creation
extern "C" {
    __declspec(dllexport) IPlugin* create_plugin();
    __declspec(dllexport) void destroy_plugin(IPlugin* plugin);
}

} // namespace Plugin
} // namespace TurboSnail