#include "post_processor_example.hpp"
#include <sstream>
#include <chrono>
#include <algorithm>
#include <cmath>
#include <map>
#include <numeric>

namespace TurboSnail {
namespace Plugin {

ExamplePostProcessorPlugin::ExamplePostProcessorPlugin()
    : initialized_(false), enabled_(true), performance_score_(1.0), status_("Not initialized"),
      enable_optimization_(true), enable_analysis_(true), speed_factor_(1.0),
      remove_redundant_moves_(true), optimize_travel_moves_(true),
      files_processed_(0), total_processing_time_(0.0), optimization_count_(0), analysis_count_(0) {

    // Initialize processing options
    processing_options_ = {
        "optimize_speed",
        "optimize_travel",
        "remove_redundant",
        "analyze_performance",
        "estimate_time",
        "detect_issues"
    };

    // Set default option values
    option_values_["optimize_speed"] = "true";
    option_values_["optimize_travel"] = "true";
    option_values_["remove_redundant"] = "true";
    option_values_["analyze_performance"] = "true";
    option_values_["estimate_time"] = "true";
    option_values_["detect_issues"] = "true";

    // Set default configuration
    config_["enable_optimization"] = "true";
    config_["enable_analysis"] = "true";
    config_["speed_factor"] = "1.0";
    config_["remove_redundant_moves"] = "true";
    config_["optimize_travel_moves"] = "true";
    config_["max_optimization_passes"] = "3";
    config_["enable_logging"] = "true";
}

ExamplePostProcessorPlugin::~ExamplePostProcessorPlugin() {
    if (initialized_) {
        shutdown();
    }
}

// IPlugin interface implementation
bool ExamplePostProcessorPlugin::initialize() {
    std::cout << "ExamplePostProcessorPlugin: Initializing..." << std::endl;

    try {
        // Load configuration from settings
        if (config_.find("enable_optimization") != config_.end()) {
            enable_optimization_ = (config_["enable_optimization"] == "true");
        }

        if (config_.find("enable_analysis") != config_.end()) {
            enable_analysis_ = (config_["enable_analysis"] == "true");
        }

        if (config_.find("speed_factor") != config_.end()) {
            speed_factor_ = std::stod(config_["speed_factor"]);
        }

        if (config_.find("remove_redundant_moves") != config_.end()) {
            remove_redundant_moves_ = (config_["remove_redundant_moves"] == "true");
        }

        if (config_.find("optimize_travel_moves") != config_.end()) {
            optimize_travel_moves_ = (config_["optimize_travel_moves"] == "true");
        }

        initialized_ = true;
        status_ = "Initialized";
        std::cout << "ExamplePostProcessorPlugin: Successfully initialized" << std::endl;
        return true;
    }
    catch (const std::exception& e) {
        status_ = "Initialization failed: " + std::string(e.what());
        std::cerr << "ExamplePostProcessorPlugin: Initialization failed: " << e.what() << std::endl;
        return false;
    }
}

void ExamplePostProcessorPlugin::shutdown() {
    std::cout << "ExamplePostProcessorPlugin: Shutting down..." << std::endl;

    // Save statistics
    std::cout << "ExamplePostProcessorPlugin: Statistics - Files processed: " << files_processed_
              << ", Optimizations: " << optimization_count_
              << ", Analyses: " << analysis_count_ << std::endl;

    initialized_ = false;
    status_ = "Shutdown";
}

bool ExamplePostProcessorPlugin::is_initialized() const {
    return initialized_;
}

PluginMetadata ExamplePostProcessorPlugin::get_metadata() const {
    PluginMetadata metadata;
    metadata.name = "Example Post-Processing Plugin";
    metadata.description = "A plugin that demonstrates G-code optimization and analysis capabilities";
    metadata.author = "TurboSnail Development Team";
    metadata.version = "1.0.0";
    metadata.min_turbosnail_version = "1.0.0";
    metadata.website = "https://turbosnail.com";
    metadata.email = "plugins@turbosnail.com";
    metadata.categories = {"Post-Processing", "G-code", "Optimization"};
    metadata.tags = {"optimization", "analysis", "gcode", "performance"};
    metadata.enabled = true;
    metadata.auto_load = true;
    metadata.installed_at = std::chrono::system_clock::now();
    metadata.last_updated = metadata.installed_at;

    return metadata;
}

PluginType ExamplePostProcessorPlugin::get_type() const {
    return PluginType::POST_PROCESSOR;
}

std::vector<PluginCapability> ExamplePostProcessorPlugin::get_capabilities() const {
    return {
        PluginCapability::CAN_MODIFY_GCODE,
        PluginCapability::CAN_ANALYZE_GCODE,
        PluginCapability::CAN_OPTIMIZE_SLICING,
        PluginCapability::SUPPORTS_ASYNC,
        PluginCapability::SUPPORTS_PARALLEL
    };
}

bool ExamplePostProcessorPlugin::configure(const std::map<std::string, std::string>& config) {
    std::cout << "ExamplePostProcessorPlugin: Configuring with " << config.size() << " settings" << std::endl;

    try {
        for (const auto& [key, value] : config) {
            config_[key] = value;

            if (key == "enable_optimization") {
                enable_optimization_ = (value == "true");
            }
            else if (key == "enable_analysis") {
                enable_analysis_ = (value == "true");
            }
            else if (key == "speed_factor") {
                speed_factor_ = std::stod(value);
            }
            else if (key == "remove_redundant_moves") {
                remove_redundant_moves_ = (value == "true");
            }
            else if (key == "optimize_travel_moves") {
                optimize_travel_moves_ = (value == "true");
            }
        }

        if (validate_configuration()) {
            status_ = "Configured";
            return true;
        }
        else {
            status_ = "Configuration validation failed";
            return false;
        }
    }
    catch (const std::exception& e) {
        status_ = "Configuration error: " + std::string(e.what());
        std::cerr << "ExamplePostProcessorPlugin: Configuration error: " << e.what() << std::endl;
        return false;
    }
}

std::map<std::string, std::string> ExamplePostProcessorPlugin::get_configuration() const {
    return config_;
}

bool ExamplePostProcessorPlugin::validate_configuration() const {
    // Validate speed factor
    if (speed_factor_ < 0.1 || speed_factor_ > 2.0) {
        std::cerr << "ExamplePostProcessorPlugin: Invalid speed factor: " << speed_factor_ << std::endl;
        return false;
    }

    // Validate optimization passes
    auto it = config_.find("max_optimization_passes");
    if (it != config_.end()) {
        int max_passes = std::stoi(it->second);
        if (max_passes < 1 || max_passes > 10) {
            std::cerr << "ExamplePostProcessorPlugin: Invalid max optimization passes: " << max_passes << std::endl;
            return false;
        }
    }

    return true;
}

bool ExamplePostProcessorPlugin::is_enabled() const {
    return enabled_;
}

void ExamplePostProcessorPlugin::set_enabled(bool enabled) {
    enabled_ = enabled;
    status_ = enabled ? "Enabled" : "Disabled";
}

double ExamplePostProcessorPlugin::get_performance_score() const {
    return performance_score_;
}

std::string ExamplePostProcessorPlugin::get_status() const {
    return status_;
}

bool ExamplePostProcessorPlugin::send_message(const std::string& message, std::string& response) {
    std::cout << "ExamplePostProcessorPlugin: Received message: " << message << std::endl;

    try {
        if (message == "get_statistics") {
            std::ostringstream oss;
            oss << "{\"files_processed\":" << files_processed_
                << ",\"total_processing_time\":" << total_processing_time_
                << ",\"optimizations\":" << optimization_count_
                << ",\"analyses\":" << analysis_count_
                << ",\"avg_processing_time\":" << (files_processed_ > 0 ? total_processing_time_ / files_processed_ : 0.0)
                << "}";
            response = oss.str();
            return true;
        }
        else if (message == "reset_statistics") {
            files_processed_ = 0;
            total_processing_time_ = 0.0;
            optimization_count_ = 0;
            analysis_count_ = 0;
            cached_metrics_.clear();
            response = "Statistics reset";
            return true;
        }
        else if (message == "get_capabilities") {
            response = "Capabilities: optimize_speed, optimize_travel, remove_redundant, analyze_performance, estimate_time, detect_issues";
            return true;
        }
        else if (message.rfind("get_option_", 0) == 0) {
            std::string option = message.substr(11);
            auto it = option_values_.find(option);
            if (it != option_values_.end()) {
                response = it->second;
                return true;
            } else {
                response = "Unknown option: " + option;
                return false;
            }
        }
        else {
            response = "Unknown command: " + message;
            return false;
        }
    }
    catch (const std::exception& e) {
        response = "Error processing message: " + std::string(e.what());
        return false;
    }
}

bool ExamplePostProcessorPlugin::register_callback(const std::string& event, std::function<void(const std::string&)> callback) {
    callbacks_[event] = callback;
    std::cout << "ExamplePostProcessorPlugin: Registered callback for event: " << event << std::endl;
    return true;
}

// IPostProcessorPlugin interface implementation
bool ExamplePostProcessorPlugin::process_gcode(const std::string& input_gcode, std::string& output_gcode) {
    auto start_time = std::chrono::high_resolution_clock::now();

    std::cout << "ExamplePostProcessorPlugin: Processing G-code (" << input_gcode.size() << " characters)" << std::endl;

    try {
        std::vector<std::string> input_lines = parse_gcode_lines(input_gcode);
        std::vector<std::string> output_lines;

        bool success = process_gcode_lines(input_lines, output_lines);

        if (success) {
            output_gcode = serialize_gcode_lines(output_lines);
        }

        auto end_time = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration<double>(end_time - start_time).count();

        files_processed_++;
        total_processing_time_ += duration;
        update_performance_metrics();
        log_processing_operation("process_gcode", success, duration);

        return success;
    }
    catch (const std::exception& e) {
        status_ = "Error processing G-code: " + std::string(e.what());
        std::cerr << "ExamplePostProcessorPlugin: Error processing G-code: " << e.what() << std::endl;
        return false;
    }
}

bool ExamplePostProcessorPlugin::process_gcode_lines(const std::vector<std::string>& input_lines,
                                                    std::vector<std::string>& output_lines) {
    std::cout << "ExamplePostProcessorPlugin: Processing " << input_lines.size() << " G-code lines" << std::endl;

    try {
        output_lines = input_lines;

        // Apply optimizations if enabled
        if (enable_optimization_) {
            if (option_values_["optimize_speed"] == "true") {
                if (!optimize_speed(output_lines, output_lines)) {
                    std::cerr << "ExamplePostProcessorPlugin: Speed optimization failed" << std::endl;
                } else {
                    optimization_count_++;
                }
            }

            if (option_values_["optimize_travel"] == "true") {
                if (!optimize_travel_moves(output_lines, output_lines)) {
                    std::cerr << "ExamplePostProcessorPlugin: Travel optimization failed" << std::endl;
                } else {
                    optimization_count_++;
                }
            }

            if (option_values_["remove_redundant"] == "true") {
                if (!remove_redundant_commands(output_lines, output_lines)) {
                    std::cerr << "ExamplePostProcessorPlugin: Redundant removal failed" << std::endl;
                } else {
                    optimization_count_++;
                }
            }
        }

        // Apply analysis if enabled
        if (enable_analysis_) {
            if (option_values_["analyze_performance"] == "true" ||
                option_values_["estimate_time"] == "true" ||
                option_values_["detect_issues"] == "true") {

                std::map<std::string, double> metrics;
                if (analyze_gcode(serialize_gcode_lines(output_lines), metrics)) {
                    analysis_count_++;
                    cached_metrics_ = metrics;
                }
            }
        }

        std::cout << "ExamplePostProcessorPlugin: Successfully processed G-code lines" << std::endl;
        return true;
    }
    catch (const std::exception& e) {
        status_ = "Error processing G-code lines: " + std::string(e.what());
        std::cerr << "ExamplePostProcessorPlugin: Error processing G-code lines: " << e.what() << std::endl;
        return false;
    }
}

std::vector<std::string> ExamplePostProcessorPlugin::get_processing_options() const {
    return processing_options_;
}

bool ExamplePostProcessorPlugin::set_processing_option(const std::string& option, const std::string& value) {
    auto it = option_values_.find(option);
    if (it != option_values_.end()) {
        it->second = value;
        std::cout << "ExamplePostProcessorPlugin: Set option " << option << " = " << value << std::endl;
        return true;
    } else {
        std::cerr << "ExamplePostProcessorPlugin: Unknown option: " << option << std::endl;
        return false;
    }
}

bool ExamplePostProcessorPlugin::can_analyze_gcode() const {
    return enable_analysis_;
}

bool ExamplePostProcessorPlugin::analyze_gcode(const std::string& gcode, std::map<std::string, double>& metrics) {
    std::cout << "ExamplePostProcessorPlugin: Analyzing G-code" << std::endl;

    try {
        std::vector<std::string> lines = parse_gcode_lines(gcode);
        metrics.clear();

        // Calculate print time
        if (option_values_["estimate_time"] == "true") {
            double print_time = 0.0;
            if (calculate_print_time(lines, print_time)) {
                metrics["print_time_hours"] = print_time;
                metrics["print_time_minutes"] = print_time * 60.0;
            }
        }

        // Estimate material usage
        double material_usage = 0.0;
        if (estimate_material_usage(lines, material_usage)) {
            metrics["material_usage_mm"] = material_usage;
            metrics["material_usage_grams"] = material_usage * 0.004; // Approximate conversion
        }

        // Count lines and commands
        metrics["total_lines"] = static_cast<double>(lines.size());
        metrics["movement_commands"] = std::count_if(lines.begin(), lines.end(), [this](const std::string& line) {
            return is_movement_command(line);
        });
        metrics["extrusion_commands"] = std::count_if(lines.begin(), lines.end(), [this](const std::string& line) {
            return is_extrusion_command(line);
        });
        metrics["travel_moves"] = std::count_if(lines.begin(), lines.end(), [this](const std::string& line) {
            return is_travel_move(line);
        });

        // Detect issues
        if (option_values_["detect_issues"] == "true") {
            std::vector<std::string> warnings;
            if (detect_print_issues(lines, warnings)) {
                metrics["warning_count"] = static_cast<double>(warnings.size());
                metrics["issue_severity"] = warnings.empty() ? 0.0 : 1.0;
            }
        }

        // Performance analysis
        if (option_values_["analyze_performance"] == "true") {
            double avg_feed_rate = 0.0;
            int feed_rate_count = 0;
            double total_distance = 0.0;

            for (const auto& line : lines) {
                if (is_movement_command(line)) {
                    double feed_rate = extract_feed_rate(line);
                    if (feed_rate > 0) {
                        avg_feed_rate += feed_rate;
                        feed_rate_count++;
                    }
                    total_distance += extract_distance(line);
                }
            }

            if (feed_rate_count > 0) {
                metrics["average_feed_rate"] = avg_feed_rate / feed_rate_count;
            }
            metrics["total_distance_mm"] = total_distance;
            metrics["efficiency_score"] = feed_rate_count > 0 ? (metrics["extrusion_commands"] / metrics["movement_commands"]) : 0.0;
        }

        std::cout << "ExamplePostProcessorPlugin: Analysis completed with " << metrics.size() << " metrics" << std::endl;
        return true;
    }
    catch (const std::exception& e) {
        status_ = "Error analyzing G-code: " + std::string(e.what());
        std::cerr << "ExamplePostProcessorPlugin: Error analyzing G-code: " << e.what() << std::endl;
        return false;
    }
}

bool ExamplePostProcessorPlugin::can_optimize_gcode() const {
    return enable_optimization_;
}

bool ExamplePostProcessorPlugin::optimize_gcode(const std::string& input_gcode, std::string& output_gcode,
                                               const std::map<std::string, double>& optimization_params) {
    std::cout << "ExamplePostProcessorPlugin: Optimizing G-code with " << optimization_params.size() << " parameters" << std::endl;

    try {
        // Apply optimization parameters
        for (const auto& [param, value] : optimization_params) {
            if (param == "speed_factor") {
                speed_factor_ = value;
            }
            else if (param == "remove_redundant_moves") {
                remove_redundant_moves_ = (value > 0.5);
            }
            else if (param == "optimize_travel_moves") {
                optimize_travel_moves_ = (value > 0.5);
            }
        }

        // Process the G-code
        bool success = process_gcode(input_gcode, output_gcode);
        if (success) {
            optimization_count_++;
        }

        return success;
    }
    catch (const std::exception& e) {
        status_ = "Error optimizing G-code: " + std::string(e.what());
        std::cerr << "ExamplePostProcessorPlugin: Error optimizing G-code: " << e.what() << std::endl;
        return false;
    }
}

// Private helper functions
std::vector<std::string> ExamplePostProcessorPlugin::parse_gcode_lines(const std::string& gcode) {
    std::vector<std::string> lines;
    std::istringstream iss(gcode);
    std::string line;

    while (std::getline(iss, line)) {
        // Trim whitespace and remove comments
        line.erase(0, line.find_first_not_of(" \t\r\n"));
        line.erase(line.find_last_not_of(" \t\r\n") + 1);

        // Remove comments (everything after ;)
        size_t comment_pos = line.find(';');
        if (comment_pos != std::string::npos) {
            line = line.substr(0, comment_pos);
        }

        // Add non-empty lines
        if (!line.empty()) {
            lines.push_back(line);
        }
    }

    return lines;
}

std::string ExamplePostProcessorPlugin::serialize_gcode_lines(const std::vector<std::string>& lines) {
    std::ostringstream oss;
    for (const auto& line : lines) {
        oss << line << "\n";
    }
    return oss.str();
}

bool ExamplePostProcessorPlugin::optimize_speed(const std::vector<std::string>& input_lines, std::vector<std::string>& output_lines) {
    std::cout << "ExamplePostProcessorPlugin: Optimizing speed with factor: " << speed_factor_ << std::endl;

    output_lines.clear();
    output_lines.reserve(input_lines.size());

    for (const auto& line : input_lines) {
        std::string optimized_line = line;

        // Optimize F (feed rate) commands
        if (line.find('F') != std::string::npos) {
            size_t f_pos = line.find('F');
            if (f_pos != std::string::npos) {
                // Extract the feed rate value
                std::string rest = line.substr(f_pos + 1);
                double feed_rate = 0.0;
                try {
                    feed_rate = std::stod(rest);
                    double optimized_feed_rate = feed_rate * speed_factor_;
                    optimized_line = line.substr(0, f_pos + 1) + std::to_string(optimized_feed_rate);
                }
                catch (const std::exception&) {
                    // Keep original if parsing fails
                }
            }
        }

        output_lines.push_back(optimized_line);
    }

    std::cout << "ExamplePostProcessorPlugin: Speed optimization completed" << std::endl;
    return true;
}

bool ExamplePostProcessorPlugin::optimize_travel_moves(const std::vector<std::string>& input_lines, std::vector<std::string>& output_lines) {
    std::cout << "ExamplePostProcessorPlugin: Optimizing travel moves" << std::endl;

    output_lines = input_lines;

    // Simple travel move optimization (this is just an example)
    // In a real implementation, you would do actual path planning

    // Remove unnecessary Z movements
    double last_z = 0.0;
    for (auto& line : output_lines) {
        if (line.find('Z') != std::string::npos) {
            size_t z_pos = line.find('Z');
            if (z_pos != std::string::npos) {
                std::string rest = line.substr(z_pos + 1);
                try {
                    double z = std::stod(rest);
                    if (std::abs(z - last_z) < 0.01) { // Very small Z change
                        // Skip this Z movement
                        line = ""; // Will be filtered out later
                    } else {
                        last_z = z;
                    }
                }
                catch (const std::exception&) {
                    // Keep original if parsing fails
                }
            }
        }
    }

    // Remove empty lines
    output_lines.erase(
        std::remove_if(output_lines.begin(), output_lines.end(),
                      [](const std::string& line) { return line.empty(); }),
        output_lines.end()
    );

    std::cout << "ExamplePostProcessorPlugin: Travel move optimization completed" << std::endl;
    return true;
}

bool ExamplePostProcessorPlugin::remove_redundant_commands(const std::vector<std::string>& input_lines, std::vector<std::string>& output_lines) {
    std::cout << "ExamplePostProcessorPlugin: Removing redundant commands" << std::endl;

    output_lines.clear();
    std::string last_command;

    for (const auto& line : input_lines) {
        std::string command = line;
        command.erase(0, command.find_first_not_of(" \t")); // Trim leading whitespace

        // Remove duplicate G-code commands
        if (!command.empty() && isalpha(command[0])) {
            char cmd_type = command[0];
            if (cmd_type == 'G' || cmd_type == 'M') {
                // Extract command number
                size_t space_pos = command.find(' ');
                std::string current_cmd = command.substr(0, space_pos);

                // Skip duplicate commands
                if (current_cmd == last_command) {
                    continue;
                }

                last_command = current_cmd;
            }
        }

        output_lines.push_back(line);
    }

    std::cout << "ExamplePostProcessorPlugin: Redundant command removal completed" << std::endl;
    return true;
}

bool ExamplePostProcessorPlugin::calculate_print_time(const std::vector<std::string>& lines, double& print_time) {
    print_time = 0.0;

    try {
        for (const auto& line : lines) {
            if (is_movement_command(line)) {
                double feed_rate = extract_feed_rate(line);
                double distance = extract_distance(line);

                if (feed_rate > 0 && distance > 0) {
                    print_time += distance / feed_rate; // Time in minutes
                }
            }
        }

        // Convert to hours
        print_time /= 60.0;
        std::cout << "ExamplePostProcessorPlugin: Calculated print time: " << print_time << " hours" << std::endl;
        return true;
    }
    catch (const std::exception& e) {
        std::cerr << "ExamplePostProcessorPlugin: Error calculating print time: " << e.what() << std::endl;
        return false;
    }
}

bool ExamplePostProcessorPlugin::estimate_material_usage(const std::vector<std::string>& lines, double& material_usage) {
    material_usage = 0.0;

    try {
        double total_extrusion = 0.0;

        for (const auto& line : lines) {
            if (line.find('E') != std::string::npos) {
                size_t e_pos = line.find('E');
                if (e_pos != std::string::npos) {
                    std::string rest = line.substr(e_pos + 1);
                    try {
                        double extrusion = std::stod(rest);
                        total_extrusion += std::abs(extrusion);
                    }
                    catch (const std::exception&) {
                        // Skip if parsing fails
                    }
                }
            }
        }

        material_usage = total_extrusion;
        std::cout << "ExamplePostProcessorPlugin: Estimated material usage: " << material_usage << " mm" << std::endl;
        return true;
    }
    catch (const std::exception& e) {
        std::cerr << "ExamplePostProcessorPlugin: Error estimating material usage: " << e.what() << std::endl;
        return false;
    }
}

bool ExamplePostProcessorPlugin::detect_print_issues(const std::vector<std::string>& lines, std::vector<std::string>& warnings) {
    warnings.clear();

    try {
        // Check for potential issues
        int layer_count = 0;
        double last_z = -999.0;
        bool has_extrusion = false;
        bool has_heating = false;

        for (const auto& line : lines) {
            // Check for layer changes
            if (line.find('Z') != std::string::npos) {
                size_t z_pos = line.find('Z');
                if (z_pos != std::string::npos) {
                    std::string rest = line.substr(z_pos + 1);
                    try {
                        double z = std::stod(rest);
                        if (z > last_z) {
                            layer_count++;
                            last_z = z;
                        }
                    }
                    catch (const std::exception&) {
                        warnings.push_back("Invalid Z coordinate format");
                    }
                }
            }

            // Check for extrusion commands
            if (line.find('E') != std::string::npos) {
                has_extrusion = true;
            }

            // Check for heating commands
            if (line.find("M104") != std::string::npos || line.find("M109") != std::string::npos) {
                has_heating = true;
            }
        }

        // Add warnings based on analysis
        if (!has_extrusion) {
            warnings.push_back("No extrusion commands found");
        }

        if (!has_heating) {
            warnings.push_back("No heating commands found");
        }

        if (layer_count < 10) {
            warnings.push_back("Very low layer count - possible incomplete file");
        }

        std::cout << "ExamplePostProcessorPlugin: Detected " << warnings.size() << " potential issues" << std::endl;
        return true;
    }
    catch (const std::exception& e) {
        std::cerr << "ExamplePostProcessorPlugin: Error detecting print issues: " << e.what() << std::endl;
        return false;
    }
}

std::string ExamplePostProcessorPlugin::calculate_gcode_hash(const std::string& gcode) {
    // Simple hash function (in production, use a proper cryptographic hash)
    std::hash<std::string> hasher;
    return std::to_string(hasher(gcode));
}

void ExamplePostProcessorPlugin::update_performance_metrics() {
    // Calculate performance score based on processing speed and success rates
    double avg_processing_time = files_processed_ > 0 ? total_processing_time_ / files_processed_ : 0.0;

    // Performance score (higher is better)
    double score = 1.0;

    // Penalty for slow processing
    if (avg_processing_time > 5.0) score -= 0.3;
    if (avg_processing_time > 10.0) score -= 0.2;

    // Bonus for many processed files
    if (files_processed_ > 50) score += 0.1;
    if (files_processed_ > 200) score += 0.1;

    // Bonus for successful optimizations and analyses
    if (optimization_count_ > 20) score += 0.1;
    if (analysis_count_ > 20) score += 0.1;

    performance_score_ = std::max(0.0, std::min(2.0, score));
}

void ExamplePostProcessorPlugin::log_processing_operation(const std::string& operation, bool success, double duration) {
    if (config_["enable_logging"] != "true") {
        return;
    }

    std::cout << "ExamplePostProcessorPlugin: " << operation << " - "
              << (success ? "SUCCESS" : "FAILED") << " - "
              << duration << "s" << std::endl;

    // Call registered callbacks if any
    auto it = callbacks_.find(operation);
    if (it != callbacks_.end()) {
        try {
            it->second(success ? "success" : "failed");
        }
        catch (const std::exception& e) {
            std::cerr << "ExamplePostProcessorPlugin: Error in callback: " << e.what() << std::endl;
        }
    }
}

// G-code analysis helpers
bool ExamplePostProcessorPlugin::is_movement_command(const std::string& line) {
    return line.find('G') == 0 && (line.find('G1') == 0 || line.find('G0') == 0 || line.find('G2') == 0 || line.find('G3') == 0);
}

bool ExamplePostProcessorPlugin::is_extrusion_command(const std::string& line) {
    return is_movement_command(line) && line.find('E') != std::string::npos;
}

bool ExamplePostProcessorPlugin::is_travel_move(const std::string& line) {
    return is_movement_command(line) && line.find('E') == std::string::npos;
}

double ExamplePostProcessorPlugin::extract_feed_rate(const std::string& line) {
    size_t f_pos = line.find('F');
    if (f_pos != std::string::npos) {
        std::string rest = line.substr(f_pos + 1);
        try {
            return std::stod(rest);
        }
        catch (const std::exception&) {
            return 0.0;
        }
    }
    return 0.0;
}

double ExamplePostProcessorPlugin::extract_distance(const std::string& line) {
    double distance = 0.0;
    double x = 0.0, y = 0.0, z = 0.0;

    size_t x_pos = line.find('X');
    if (x_pos != std::string::npos) {
        std::string rest = line.substr(x_pos + 1);
        try {
            x = std::stod(rest);
        }
        catch (const std::exception&) {}
    }

    size_t y_pos = line.find('Y');
    if (y_pos != std::string::npos) {
        std::string rest = line.substr(y_pos + 1);
        try {
            y = std::stod(rest);
        }
        catch (const std::exception&) {}
    }

    size_t z_pos = line.find('Z');
    if (z_pos != std::string::npos) {
        std::string rest = line.substr(z_pos + 1);
        try {
            z = std::stod(rest);
        }
        catch (const std::exception&) {}
    }

    distance = std::sqrt(x*x + y*y + z*z);
    return distance;
}

// Factory functions
extern "C" {
    __declspec(dllexport) IPlugin* create_plugin() {
        return new ExamplePostProcessorPlugin();
    }

    __declspec(dllexport) void destroy_plugin(IPlugin* plugin) {
        delete plugin;
    }
}

} // namespace Plugin
} // namespace TurboSnail