#pragma once

#include "../include/plugin_system.hpp"
#include <string>
#include <vector>
#include <map>

namespace TurboSnail {
namespace Plugin {

/**
 * @brief Example Post-Processing Plugin - G-code optimization and analysis
 *
 * This plugin demonstrates how to implement a post-processing plugin
 * that can analyze and optimize G-code files.
 */
class ExamplePostProcessorPlugin : public IPostProcessorPlugin {
public:
    ExamplePostProcessorPlugin();
    ~ExamplePostProcessorPlugin() override;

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

    // IPostProcessorPlugin interface implementation
    bool process_gcode(const std::string& input_gcode, std::string& output_gcode) override;
    bool process_gcode_lines(const std::vector<std::string>& input_lines,
                            std::vector<std::string>& output_lines) override;

    std::vector<std::string> get_processing_options() const override;
    bool set_processing_option(const std::string& option, const std::string& value) override;

    bool can_analyze_gcode() const override;
    bool analyze_gcode(const std::string& gcode, std::map<std::string, double>& metrics) override;

    bool can_optimize_gcode() const override;
    bool optimize_gcode(const std::string& input_gcode, std::string& output_gcode,
                       const std::map<std::string, double>& optimization_params) override;

private:
    // Plugin state
    bool initialized_;
    bool enabled_;
    double performance_score_;
    std::string status_;

    // Configuration
    std::map<std::string, std::string> config_;
    bool enable_optimization_;
    bool enable_analysis_;
    double speed_factor_;
    bool remove_redundant_moves_;
    bool optimize_travel_moves_;

    // Processing options
    std::vector<std::string> processing_options_;
    std::map<std::string, std::string> option_values_;

    // Statistics
    size_t files_processed_;
    double total_processing_time_;
    size_t optimization_count_;
    size_t analysis_count_;

    // Analysis metrics
    std::map<std::string, double> cached_metrics_;
    std::string last_analyzed_gcode_hash_;

    // Event callbacks
    std::map<std::string, std::function<void(const std::string&)>> callbacks_;

    // Helper functions
    std::vector<std::string> parse_gcode_lines(const std::string& gcode);
    std::string serialize_gcode_lines(const std::vector<std::string>& lines);

    bool optimize_speed(const std::vector<std::string>& input_lines, std::vector<std::string>& output_lines);
    bool optimize_travel_moves(const std::vector<std::string>& input_lines, std::vector<std::string>& output_lines);
    bool remove_redundant_commands(const std::vector<std::string>& input_lines, std::vector<std::string>& output_lines);

    bool calculate_print_time(const std::vector<std::string>& lines, double& print_time);
    bool estimate_material_usage(const std::vector<std::string>& lines, double& material_usage);
    bool detect_print_issues(const std::vector<std::string>& lines, std::vector<std::string>& warnings);

    std::string calculate_gcode_hash(const std::string& gcode);
    void update_performance_metrics();
    void log_processing_operation(const std::string& operation, bool success, double duration);

    // G-code analysis helpers
    bool is_movement_command(const std::string& line);
    bool is_extrusion_command(const std::string& line);
    bool is_travel_move(const std::string& line);
    double extract_feed_rate(const std::string& line);
    double extract_distance(const std::string& line);
};

// Factory function for plugin creation
extern "C" {
    __declspec(dllexport) IPlugin* create_plugin();
    __declspec(dllexport) void destroy_plugin(IPlugin* plugin);
}

} // namespace Plugin
} // namespace TurboSnail