#include "printer_interface.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"
#include <algorithm>
#include <random>
#include <cmath>
#include <sstream>
#include <fstream>
#include <iomanip>
#include <regex>
#include <numeric>

namespace mako {
namespace communication {

// Implementation class for printer interface
class RealTimePrinterInterface::Impl {
public:
    std::atomic<int> next_command_id_{1000};
    std::atomic<int> next_job_id_{2000};
    
    // Connection state management
    std::unordered_map<std::string, bool> printer_connections_;
    std::unordered_map<std::string, std::chrono::system_clock::time_point> last_communication_;
    
    std::string generate_command_id() {
        return "cmd_" + std::to_string(next_command_id_++);
    }
    
    std::string generate_job_id() {
        return "job_" + std::to_string(next_job_id_++);
    }
    
    // Simulate printer connection
    bool simulate_printer_connection(const PrinterProfile& profile) {
        // Simulate connection delay
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        
        // 95% success rate for simulation
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_real_distribution<> dis(0.0, 1.0);
        
        return dis(gen) < 0.95;
    }
    
    // Generate realistic sensor data
    PrinterSensorData generate_sensor_data(const std::string& printer_id, 
                                          const PrinterProfile& profile) {
        PrinterSensorData data;
        data.printer_id = printer_id;
        data.timestamp = std::chrono::system_clock::now();
        
        // Simulate realistic temperature readings with some noise
        std::random_device rd;
        std::mt19937 gen(rd());
        std::normal_distribution<> temp_noise(0.0, 0.5);
        std::normal_distribution<> pos_noise(0.0, 0.01);
        
        // Temperature simulation (assume target temps)
        static std::unordered_map<std::string, double> target_hotend_temp;
        static std::unordered_map<std::string, double> target_bed_temp;
        
        if (target_hotend_temp.find(printer_id) == target_hotend_temp.end()) {
            target_hotend_temp[printer_id] = 210.0; // Default PLA temp
            target_bed_temp[printer_id] = 60.0;     // Default bed temp
        }
        
        data.hotend_temperature = target_hotend_temp[printer_id] + temp_noise(gen);
        data.bed_temperature = target_bed_temp[printer_id] + temp_noise(gen);
        data.chamber_temperature = 25.0 + temp_noise(gen);
        data.ambient_temperature = 22.0 + temp_noise(gen) * 0.2;
        
        // Position simulation (moving in a print pattern)
        static std::unordered_map<std::string, double> print_time;
        if (print_time.find(printer_id) == print_time.end()) {
            print_time[printer_id] = 0.0;
        }
        
        print_time[printer_id] += 1.0; // 1 second increment
        
        // Simulate circular print motion
        double t = print_time[printer_id] * 0.1;
        double radius = 50.0;
        double center_x = profile.build_volume_max.x / 2;
        double center_y = profile.build_volume_max.y / 2;
        
        data.current_position.x = center_x + radius * std::cos(t) + pos_noise(gen);
        data.current_position.y = center_y + radius * std::sin(t) + pos_noise(gen);
        data.current_position.z = 0.2 * (static_cast<int>(t / (2 * M_PI)) % 100) + pos_noise(gen);
        
        data.target_position = data.current_position;
        data.position_accuracy = 0.01 + std::abs(pos_noise(gen)) * 0.01;
        
        // Motion parameters
        data.current_speed = 50.0 + std::sin(t * 2) * 10.0;
        data.target_speed = data.current_speed;
        data.acceleration = 1000.0;
        data.jerk = 10.0;
        
        // Extrusion simulation
        data.extruder_position = print_time[printer_id] * 2.5; // 2.5mm/s extrusion
        data.flow_rate = 12.0 + std::sin(t) * 2.0;
        data.filament_diameter = 1.75 + temp_noise(gen) * 0.01;
        data.extrusion_pressure = 2.5 + std::sin(t * 0.5);
        
        // Quality metrics (simulate gradual degradation over time)
        double quality_factor = std::max(0.3, 1.0 - print_time[printer_id] * 0.0001);
        data.layer_adhesion_strength = quality_factor * (0.85 + temp_noise(gen) * 0.1);
        data.surface_roughness = (1.0 - quality_factor) * 5.0 + std::abs(temp_noise(gen));
        data.dimensional_accuracy = quality_factor * 0.95 + std::abs(pos_noise(gen)) * 0.02;
        
        // Environmental conditions
        data.humidity = 45.0 + temp_noise(gen) * 2.0;
        data.air_flow = 0.5 + std::abs(temp_noise(gen)) * 0.2;
        data.vibration_level = 1.0 + std::abs(temp_noise(gen)) * 0.5;
        
        // Power and performance
        data.power_consumption = 200.0 + data.hotend_temperature * 2.0 + data.bed_temperature * 1.5;
        data.cpu_usage = 25.0 + std::abs(temp_noise(gen)) * 10.0;
        data.memory_usage = 35.0 + std::abs(temp_noise(gen)) * 5.0;
        
        // Print progress simulation
        data.completion_percentage = std::min(99.0, print_time[printer_id] * 0.01);
        data.current_layer = static_cast<int>(data.completion_percentage * 2.0); // 200 layer print
        data.total_layers = 200;
        
        int remaining_seconds = static_cast<int>((100.0 - data.completion_percentage) * 60.0);
        data.estimated_time_remaining = std::chrono::seconds(remaining_seconds);
        
        // Occasionally add warnings/errors
        std::uniform_real_distribution<> warning_chance(0.0, 1.0);
        if (warning_chance(gen) < 0.05) { // 5% chance
            data.active_warnings.push_back("Temperature fluctuation detected");
        }
        if (warning_chance(gen) < 0.01) { // 1% chance
            data.active_errors.push_back("Layer adhesion below threshold");
        }
        
        return data;
    }
    
    // Simulate print analysis
    RealTimePrinterInterface::PrintAnalysis analyze_print_data(
        const std::vector<PrinterSensorData>& recent_data) {
        
        RealTimePrinterInterface::PrintAnalysis analysis;
        
        if (recent_data.empty()) return analysis;
        
        const auto& latest = recent_data.back();
        
        // Calculate quality scores based on sensor data
        analysis.current_quality_score = std::min(1.0, std::max(0.0,
            (latest.layer_adhesion_strength + 
             (1.0 - latest.surface_roughness / 10.0) + 
             latest.dimensional_accuracy) / 3.0));
        
        analysis.adhesion_quality = latest.layer_adhesion_strength;
        analysis.dimensional_accuracy = latest.dimensional_accuracy;
        analysis.surface_finish_quality = std::max(0.0, 1.0 - latest.surface_roughness / 10.0);
        
        // Issue detection based on thresholds
        analysis.warping_risk = latest.dimensional_accuracy < 0.7 || latest.bed_temperature < 50.0;
        analysis.stringing_risk = latest.hotend_temperature > 220.0 && latest.current_speed < 30.0;
        analysis.layer_adhesion_risk = latest.layer_adhesion_strength < 0.6;
        analysis.temperature_stability_risk = false;
        
        // Check temperature stability
        if (recent_data.size() >= 5) {
            double temp_variance = 0.0;
            double mean_temp = 0.0;
            
            for (const auto& data : recent_data) {
                mean_temp += data.hotend_temperature;
            }
            mean_temp /= recent_data.size();
            
            for (const auto& data : recent_data) {
                temp_variance += (data.hotend_temperature - mean_temp) * 
                                (data.hotend_temperature - mean_temp);
            }
            temp_variance /= recent_data.size();
            
            analysis.temperature_stability_risk = std::sqrt(temp_variance) > 3.0;
        }
        
        // Predictions based on current trends
        double quality_trend = 0.0;
        if (recent_data.size() >= 10) {
            // Simple linear trend calculation
            double x_sum = 0, y_sum = 0, xy_sum = 0, x2_sum = 0;
            int n = std::min(10, static_cast<int>(recent_data.size()));
            
            for (int i = 0; i < n; ++i) {
                double x = i;
                double y = recent_data[recent_data.size() - n + i].layer_adhesion_strength;
                
                x_sum += x;
                y_sum += y;
                xy_sum += x * y;
                x2_sum += x * x;
            }
            
            quality_trend = (n * xy_sum - x_sum * y_sum) / (n * x2_sum - x_sum * x_sum);
        }
        
        analysis.estimated_final_quality = std::max(0.0, std::min(1.0, 
            analysis.current_quality_score + quality_trend * 100));
        
        analysis.failure_probability = 0.0;
        if (analysis.layer_adhesion_risk) analysis.failure_probability += 0.3;
        if (analysis.warping_risk) analysis.failure_probability += 0.2;
        if (analysis.temperature_stability_risk) analysis.failure_probability += 0.15;
        if (analysis.stringing_risk) analysis.failure_probability += 0.1;
        
        analysis.failure_probability = std::min(1.0, analysis.failure_probability);
        
        // Generate recommendations
        if (analysis.temperature_stability_risk) {
            analysis.immediate_actions.push_back("Check hotend thermal stability");
            analysis.parameter_adjustments.push_back("Reduce temperature by 5°C");
        }
        
        if (analysis.layer_adhesion_risk) {
            analysis.immediate_actions.push_back("Increase bed temperature");
            analysis.parameter_adjustments.push_back("Increase first layer height");
        }
        
        if (analysis.warping_risk) {
            analysis.immediate_actions.push_back("Check bed leveling");
            analysis.parameter_adjustments.push_back("Enable brim or raft");
        }
        
        analysis.recommend_intervention = analysis.failure_probability > 0.4;
        if (analysis.recommend_intervention) {
            analysis.intervention_reason = "High failure probability detected: " + 
                                         std::to_string(analysis.failure_probability * 100) + "%";
        }
        
        // Time estimation based on current progress
        double progress_rate = latest.completion_percentage / 
                              (std::chrono::duration_cast<std::chrono::minutes>(
                                  latest.timestamp.time_since_epoch()).count() % 10000); // Simplified
        
        if (progress_rate > 0) {
            int remaining_minutes = static_cast<int>((100.0 - latest.completion_percentage) / progress_rate);
            analysis.revised_time_estimate = std::chrono::seconds(remaining_minutes * 60);
        }
        
        return analysis;
    }
    
    // Simulate RL adaptation
    RealTimePrinterInterface::AdaptationResult simulate_rl_adaptation(
        const std::string& printer_id,
        const RealTimePrinterInterface::PrintAnalysis& analysis) {
        
        RealTimePrinterInterface::AdaptationResult result;
        result.adaptation_time = std::chrono::system_clock::now();
        
        if (!analysis.recommend_intervention) {
            return result; // No adaptation needed
        }
        
        result.parameters_adjusted = true;
        result.adaptation_reason = analysis.intervention_reason;
        
        // Store original parameters (simulated)
        result.original_parameters["hotend_temperature"] = 210.0;
        result.original_parameters["bed_temperature"] = 60.0;
        result.original_parameters["print_speed"] = 50.0;
        result.original_parameters["flow_rate"] = 100.0;
        
        // Apply adaptations based on detected issues
        result.adjusted_parameters = result.original_parameters;
        
        if (analysis.temperature_stability_risk) {
            result.adjusted_parameters["hotend_temperature"] -= 5.0;
            result.expected_quality_improvement += 0.1;
        }
        
        if (analysis.layer_adhesion_risk) {
            result.adjusted_parameters["bed_temperature"] += 10.0;
            result.adjusted_parameters["print_speed"] *= 0.8; // Slower for better adhesion
            result.expected_quality_improvement += 0.15;
        }
        
        if (analysis.warping_risk) {
            result.adjusted_parameters["bed_temperature"] += 5.0;
            result.expected_quality_improvement += 0.1;
        }
        
        if (analysis.stringing_risk) {
            result.adjusted_parameters["hotend_temperature"] -= 10.0;
            result.adjusted_parameters["print_speed"] *= 1.2; // Faster travel
            result.expected_quality_improvement += 0.05;
        }
        
        result.expected_quality_improvement = std::min(0.3, result.expected_quality_improvement);
        
        return result;
    }
};

RealTimePrinterInterface::RealTimePrinterInterface(const InterfaceConfig& config)
    : pimpl_(std::make_unique<Impl>()), config_(config) {
    
    utils::log_info("RealTimePrinterInterface", "Initializing real-time printer interface");
    
    // Create log directory if it doesn't exist
    if (config_.enable_detailed_logging) {
        // In a real implementation, create directory
        utils::log_info("RealTimePrinterInterface", 
                       "Logging enabled to: " + config_.log_directory);
    }
}

RealTimePrinterInterface::~RealTimePrinterInterface() {
    shutdown_requested_ = true;
    
    // Join all monitor threads
    for (auto& thread : monitor_threads_) {
        if (thread.joinable()) {
            thread.join();
        }
    }
    
    utils::log_info("RealTimePrinterInterface", "Printer interface shutdown complete");
}

std::string RealTimePrinterInterface::connect_printer(const PrinterProfile& profile) {
    utils::log_info("RealTimePrinterInterface", 
                    "Connecting to printer: " + profile.printer_id + 
                    " (" + profile.make_model + ")");
    
    // Simulate connection based on protocol
    bool connected = false;
    
    if (profile.communication_protocol == "marlin") {
        connected = connect_marlin_printer(profile);
    } else if (profile.communication_protocol == "klipper") {
        connected = connect_klipper_printer(profile);
    } else if (profile.communication_protocol == "bambu") {
        connected = connect_bambu_printer(profile);
    } else if (profile.communication_protocol == "prusa") {
        connected = connect_prusa_printer(profile);
    } else {
        // Generic connection attempt
        connected = pimpl_->simulate_printer_connection(profile);
    }
    
    if (connected) {
        printer_profiles_[profile.printer_id] = profile;
        pimpl_->printer_connections_[profile.printer_id] = true;
        pimpl_->last_communication_[profile.printer_id] = std::chrono::system_clock::now();
        
        // Initialize sensor data buffer
        sensor_data_buffers_[profile.printer_id] = {};
        sensor_data_buffers_[profile.printer_id].reserve(config_.data_buffer_size);
        
        utils::log_info("RealTimePrinterInterface", 
                       "Successfully connected to: " + profile.printer_id);
        
        trigger_event(profile.printer_id, PrinterEvent::CONNECTION_ESTABLISHED, "");
        
        return "success";
    } else {
        utils::log_error("RealTimePrinterInterface", 
                        "Failed to connect to: " + profile.printer_id);
        return "connection_failed";
    }
}

void RealTimePrinterInterface::disconnect_printer(const std::string& printer_id) {
    auto it = pimpl_->printer_connections_.find(printer_id);
    if (it != pimpl_->printer_connections_.end()) {
        it->second = false;
        pimpl_->printer_connections_.erase(it);
        
        // Clean up data
        printer_profiles_.erase(printer_id);
        sensor_data_buffers_.erase(printer_id);
        
        trigger_event(printer_id, PrinterEvent::CONNECTION_LOST, "User disconnected");
        
        utils::log_info("RealTimePrinterInterface", "Disconnected printer: " + printer_id);
    }
}

bool RealTimePrinterInterface::is_printer_connected(const std::string& printer_id) const {
    auto it = pimpl_->printer_connections_.find(printer_id);
    return it != pimpl_->printer_connections_.end() && it->second;
}

std::vector<std::string> RealTimePrinterInterface::get_connected_printers() const {
    std::vector<std::string> connected;
    for (const auto& [printer_id, is_connected] : pimpl_->printer_connections_) {
        if (is_connected) {
            connected.push_back(printer_id);
        }
    }
    return connected;
}

std::string RealTimePrinterInterface::send_command(
    const std::string& printer_id, const PrinterCommand& command) {
    
    if (!is_printer_connected(printer_id)) {
        utils::log_error("RealTimePrinterInterface", 
                        "Printer not connected: " + printer_id);
        return "";
    }
    
    PrinterCommand new_command = command;
    new_command.command_id = pimpl_->generate_command_id();
    new_command.printer_id = printer_id;
    new_command.timestamp = std::chrono::system_clock::now();
    new_command.sent_at = std::chrono::system_clock::now();
    new_command.status = PrinterCommand::Status::SENT;
    
    pending_commands_[new_command.command_id] = new_command;
    
    utils::log_info("RealTimePrinterInterface", 
                    "Sent command " + new_command.command_id + " to " + printer_id);
    
    // Simulate command execution in a separate thread
    std::thread([this, new_command]() {
        std::this_thread::sleep_for(std::chrono::milliseconds(100 + std::rand() % 500));
        
        auto it = pending_commands_.find(new_command.command_id);
        if (it != pending_commands_.end()) {
            it->second.status = PrinterCommand::Status::COMPLETED;
            it->second.completed_at = std::chrono::system_clock::now();
            it->second.response_data = "OK";
        }
    }).detach();
    
    return new_command.command_id;
}

PrinterCommand::Status RealTimePrinterInterface::get_command_status(const std::string& command_id) const {
    auto it = pending_commands_.find(command_id);
    if (it != pending_commands_.end()) {
        return it->second.status;
    }
    return PrinterCommand::Status::FAILED;
}

void RealTimePrinterInterface::start_monitoring(const std::string& printer_id) {
    if (!is_printer_connected(printer_id)) {
        utils::log_error("RealTimePrinterInterface", 
                        "Cannot start monitoring, printer not connected: " + printer_id);
        return;
    }
    
    utils::log_info("RealTimePrinterInterface", "Starting monitoring for: " + printer_id);
    
    monitor_threads_.emplace_back(&RealTimePrinterInterface::monitor_printer_thread, 
                                 this, printer_id);
}

void RealTimePrinterInterface::monitor_printer_thread(const std::string& printer_id) {
    utils::log_info("RealTimePrinterInterface", 
                    "Monitor thread started for: " + printer_id);
    
    while (!shutdown_requested_ && is_printer_connected(printer_id)) {
        try {
            auto profile_it = printer_profiles_.find(printer_id);
            if (profile_it == printer_profiles_.end()) break;
            
            // Generate sensor data
            PrinterSensorData data = pimpl_->generate_sensor_data(printer_id, profile_it->second);
            
            // Handle the sensor data
            handle_sensor_data(printer_id, data);
            
            // Sleep until next polling interval
            std::this_thread::sleep_for(config_.sensor_polling_interval);
            
        } catch (const std::exception& e) {
            utils::log_error("RealTimePrinterInterface", 
                           "Error in monitor thread for " + printer_id + ": " + e.what());
            break;
        }
    }
    
    utils::log_info("RealTimePrinterInterface", 
                    "Monitor thread ended for: " + printer_id);
}

void RealTimePrinterInterface::handle_sensor_data(
    const std::string& printer_id, const PrinterSensorData& data) {
    
    std::lock_guard<std::mutex> lock(data_mutex_);
    
    // Add to buffer
    auto& buffer = sensor_data_buffers_[printer_id];
    buffer.push_back(data);
    
    // Maintain buffer size
    if (buffer.size() > static_cast<size_t>(config_.data_buffer_size)) {
        buffer.erase(buffer.begin());
    }
    
    // Update last communication time
    pimpl_->last_communication_[printer_id] = data.timestamp;
    
    // Detect print issues
    detect_print_issues(printer_id, data);
    
    // Apply adaptive control if enabled
    if (config_.enable_adaptive_control) {
        // Get recent data for analysis
        size_t analysis_window = std::min(buffer.size(), size_t(20));
        std::vector<PrinterSensorData> recent_data(
            buffer.end() - analysis_window, buffer.end());
        
        auto analysis = pimpl_->analyze_print_data(recent_data);
        
        if (analysis.recommend_intervention) {
            auto adaptation = apply_rl_adaptation(printer_id, analysis);
            if (adaptation.parameters_adjusted) {
                utils::log_info("RealTimePrinterInterface", 
                               "Applied RL adaptation for " + printer_id + 
                               ": " + adaptation.adaptation_reason);
            }
        }
    }
}

void RealTimePrinterInterface::detect_print_issues(
    const std::string& printer_id, const PrinterSensorData& data) {
    
    // Temperature issues
    if (std::abs(data.hotend_temperature - 210.0) > config_.temperature_tolerance) {
        trigger_event(printer_id, PrinterEvent::WARNING_TRIGGERED, 
                     "Temperature deviation: " + std::to_string(data.hotend_temperature) + "°C");
    }
    
    // Quality issues
    if (data.layer_adhesion_strength < config_.quality_threshold) {
        trigger_event(printer_id, PrinterEvent::QUALITY_DEGRADATION, 
                     "Layer adhesion below threshold: " + 
                     std::to_string(data.layer_adhesion_strength));
    }
    
    // Error conditions
    if (!data.active_errors.empty()) {
        for (const auto& error : data.active_errors) {
            trigger_event(printer_id, PrinterEvent::ERROR_DETECTED, error);
        }
    }
    
    // Emergency conditions
    if (data.emergency_stop_triggered) {
        trigger_event(printer_id, PrinterEvent::EMERGENCY_STOP, "Emergency stop triggered");
    }
}

PrinterSensorData RealTimePrinterInterface::get_current_sensor_data(const std::string& printer_id) const {
    std::lock_guard<std::mutex> lock(data_mutex_);
    
    auto it = sensor_data_buffers_.find(printer_id);
    if (it != sensor_data_buffers_.end() && !it->second.empty()) {
        return it->second.back();
    }
    
    // Return default data if no data available
    PrinterSensorData default_data;
    default_data.printer_id = printer_id;
    default_data.timestamp = std::chrono::system_clock::now();
    return default_data;
}

RealTimePrinterInterface::PrintAnalysis RealTimePrinterInterface::analyze_current_print(
    const std::string& printer_id) const {
    
    std::lock_guard<std::mutex> lock(data_mutex_);
    
    auto it = sensor_data_buffers_.find(printer_id);
    if (it != sensor_data_buffers_.end() && !it->second.empty()) {
        size_t analysis_window = std::min(it->second.size(), size_t(20));
        std::vector<PrinterSensorData> recent_data(
            it->second.end() - analysis_window, it->second.end());
        
        return pimpl_->analyze_print_data(recent_data);
    }
    
    return PrintAnalysis{};
}

RealTimePrinterInterface::AdaptationResult RealTimePrinterInterface::apply_rl_adaptation(
    const std::string& printer_id, const PrintAnalysis& analysis) {
    
    if (!rl_optimizer_ || !config_.enable_rl_adaptation) {
        return AdaptationResult{};
    }
    
    // Use the implementation's simulation for now
    return pimpl_->simulate_rl_adaptation(printer_id, analysis);
}

void RealTimePrinterInterface::trigger_event(
    const std::string& printer_id, PrinterEvent event, const std::string& data) {
    
    auto it = event_callbacks_.find(event);
    if (it != event_callbacks_.end() && it->second) {
        try {
            it->second(printer_id, event, data);
        } catch (const std::exception& e) {
            utils::log_error("RealTimePrinterInterface", 
                           "Error in event callback: " + std::string(e.what()));
        }
    }
    
    // Log the event
    std::string event_name;
    switch (event) {
        case PrinterEvent::CONNECTION_ESTABLISHED: event_name = "CONNECTION_ESTABLISHED"; break;
        case PrinterEvent::CONNECTION_LOST: event_name = "CONNECTION_LOST"; break;
        case PrinterEvent::PRINT_STARTED: event_name = "PRINT_STARTED"; break;
        case PrinterEvent::PRINT_COMPLETED: event_name = "PRINT_COMPLETED"; break;
        case PrinterEvent::QUALITY_DEGRADATION: event_name = "QUALITY_DEGRADATION"; break;
        case PrinterEvent::ERROR_DETECTED: event_name = "ERROR_DETECTED"; break;
        case PrinterEvent::WARNING_TRIGGERED: event_name = "WARNING_TRIGGERED"; break;
        case PrinterEvent::EMERGENCY_STOP: event_name = "EMERGENCY_STOP"; break;
        default: event_name = "UNKNOWN_EVENT"; break;
    }
    
    utils::log_info("RealTimePrinterInterface", 
                    "Event " + event_name + " for " + printer_id + 
                    (data.empty() ? "" : ": " + data));
}

void RealTimePrinterInterface::register_event_callback(PrinterEvent event, EventCallback callback) {
    event_callbacks_[event] = callback;
}

void RealTimePrinterInterface::emergency_stop(const std::string& printer_id) {
    PrinterCommand command;
    command.type = PrinterCommand::CommandType::EMERGENCY_STOP;
    command.command_data = "M112"; // Emergency stop G-code
    command.priority = 10; // Highest priority
    
    send_command(printer_id, command);
    trigger_event(printer_id, PrinterEvent::EMERGENCY_STOP, "User initiated");
}

void RealTimePrinterInterface::pause_print(const std::string& printer_id) {
    PrinterCommand command;
    command.type = PrinterCommand::CommandType::PAUSE_PRINT;
    command.command_data = "M25"; // Pause print G-code
    command.priority = 8;
    
    send_command(printer_id, command);
    trigger_event(printer_id, PrinterEvent::PRINT_PAUSED, "User initiated");
}

void RealTimePrinterInterface::resume_print(const std::string& printer_id) {
    PrinterCommand command;
    command.type = PrinterCommand::CommandType::RESUME_PRINT;
    command.command_data = "M24"; // Resume print G-code
    command.priority = 8;
    
    send_command(printer_id, command);
}

void RealTimePrinterInterface::set_hotend_temperature(const std::string& printer_id, double temperature) {
    PrinterCommand command;
    command.type = PrinterCommand::CommandType::TEMPERATURE_ADJUST;
    command.command_data = "M104 S" + std::to_string(static_cast<int>(temperature));
    command.parameters["hotend_temperature"] = temperature;
    command.priority = 7;
    
    send_command(printer_id, command);
}

void RealTimePrinterInterface::set_bed_temperature(const std::string& printer_id, double temperature) {
    PrinterCommand command;
    command.type = PrinterCommand::CommandType::TEMPERATURE_ADJUST;
    command.command_data = "M140 S" + std::to_string(static_cast<int>(temperature));
    command.parameters["bed_temperature"] = temperature;
    command.priority = 7;
    
    send_command(printer_id, command);
}

// Protocol-specific connection implementations
bool RealTimePrinterInterface::connect_marlin_printer(const PrinterProfile& profile) {
    utils::log_info("RealTimePrinterInterface", "Connecting to Marlin printer: " + profile.printer_id);
    return pimpl_->simulate_printer_connection(profile);
}

bool RealTimePrinterInterface::connect_klipper_printer(const PrinterProfile& profile) {
    utils::log_info("RealTimePrinterInterface", "Connecting to Klipper printer: " + profile.printer_id);
    return pimpl_->simulate_printer_connection(profile);
}

bool RealTimePrinterInterface::connect_bambu_printer(const PrinterProfile& profile) {
    utils::log_info("RealTimePrinterInterface", "Connecting to Bambu printer: " + profile.printer_id);
    return pimpl_->simulate_printer_connection(profile);
}

bool RealTimePrinterInterface::connect_prusa_printer(const PrinterProfile& profile) {
    utils::log_info("RealTimePrinterInterface", "Connecting to Prusa printer: " + profile.printer_id);
    return pimpl_->simulate_printer_connection(profile);
}

std::string RealTimePrinterInterface::start_print_job(
    const std::string& printer_id, const std::string& gcode_file) {
    
    if (!is_printer_connected(printer_id)) {
        utils::log_error("RealTimePrinterInterface", 
                        "Cannot start print job, printer not connected: " + printer_id);
        return "";
    }
    
    PrintJob job;
    job.job_id = pimpl_->generate_job_id();
    job.printer_id = printer_id;
    job.file_name = gcode_file;
    job.started_at = std::chrono::system_clock::now();
    job.status = PrintJob::PRINTING;
    
    active_jobs_[job.job_id] = job;
    
    trigger_event(printer_id, PrinterEvent::PRINT_STARTED, gcode_file);
    
    utils::log_info("RealTimePrinterInterface", 
                    "Started print job " + job.job_id + " on " + printer_id);
    
    return job.job_id;
}

RealTimePrinterInterface::PrintJob RealTimePrinterInterface::get_print_job_status(
    const std::string& job_id) const {
    
    auto it = active_jobs_.find(job_id);
    if (it != active_jobs_.end()) {
        return it->second;
    }
    
    PrintJob not_found;
    not_found.status = PrintJob::CANCELLED; // Use as "not found" indicator
    return not_found;
}

PrinterProfile RealTimePrinterInterface::get_printer_profile(const std::string& printer_id) const {
    auto it = printer_profiles_.find(printer_id);
    if (it != printer_profiles_.end()) {
        return it->second;
    }
    
    PrinterProfile empty;
    empty.printer_id = "not_found";
    return empty;
}

void RealTimePrinterInterface::integrate_rl_optimizer(
    std::shared_ptr<ai::learning::ReinforcementOptimizer> optimizer) {
    rl_optimizer_ = optimizer;
    utils::log_info("RealTimePrinterInterface", "Integrated RL optimizer for adaptive control");
}

// Utility functions implementation
namespace printer_utils {

std::string generate_temperature_command(double hotend_temp, double bed_temp) {
    std::string command = "M104 S" + std::to_string(static_cast<int>(hotend_temp));
    if (bed_temp >= 0) {
        command += "\nM140 S" + std::to_string(static_cast<int>(bed_temp));
    }
    return command;
}

std::string generate_move_command(const geometry::Point3D& position, double speed) {
    std::stringstream ss;
    ss << "G1 X" << std::fixed << std::setprecision(3) << position.x
       << " Y" << position.y
       << " Z" << position.z;
    
    if (speed > 0) {
        ss << " F" << static_cast<int>(speed * 60); // Convert mm/s to mm/min
    }
    
    return ss.str();
}

std::string generate_extrude_command(double amount, double speed) {
    std::stringstream ss;
    ss << "G1 E" << std::fixed << std::setprecision(4) << amount;
    
    if (speed > 0) {
        ss << " F" << static_cast<int>(speed * 60);
    }
    
    return ss.str();
}

std::string generate_home_command(const std::string& axes) {
    if (axes.empty() || axes == "XYZ") {
        return "G28";
    } else {
        return "G28 " + axes;
    }
}

double extract_temperature_from_response(const std::string& response, const std::string& sensor) {
    // Parse responses like "T:210.0 B:60.0"
    std::regex temp_regex(sensor + R"(:(\d+\.?\d*))");
    std::smatch match;
    
    if (std::regex_search(response, match, temp_regex)) {
        return std::stod(match[1].str());
    }
    
    return 0.0;
}

geometry::Point3D extract_position_from_response(const std::string& response) {
    geometry::Point3D position{0.0, 0.0, 0.0};
    
    std::regex x_regex(R"(X:(\d+\.?\d*))");
    std::regex y_regex(R"(Y:(\d+\.?\d*))");
    std::regex z_regex(R"(Z:(\d+\.?\d*))");
    std::smatch match;
    
    if (std::regex_search(response, match, x_regex)) {
        position.x = std::stod(match[1].str());
    }
    if (std::regex_search(response, match, y_regex)) {
        position.y = std::stod(match[1].str());
    }
    if (std::regex_search(response, match, z_regex)) {
        position.z = std::stod(match[1].str());
    }
    
    return position;
}

bool validate_sensor_data(const PrinterSensorData& data) {
    // Basic validation checks
    if (data.hotend_temperature < -50 || data.hotend_temperature > 500) return false;
    if (data.bed_temperature < -50 || data.bed_temperature > 200) return false;
    if (data.completion_percentage < 0 || data.completion_percentage > 100) return false;
    if (data.layer_adhesion_strength < 0 || data.layer_adhesion_strength > 1) return false;
    if (data.dimensional_accuracy < 0 || data.dimensional_accuracy > 1) return false;
    
    return true;
}

PrinterSensorData smooth_sensor_data(const std::vector<PrinterSensorData>& history, int window_size) {
    if (history.empty()) {
        return PrinterSensorData{};
    }
    
    if (history.size() == 1 || window_size <= 1) {
        return history.back();
    }
    
    PrinterSensorData smoothed = history.back();
    
    int actual_window = std::min(window_size, static_cast<int>(history.size()));
    
    // Smooth temperature readings
    double hotend_sum = 0.0, bed_sum = 0.0;
    double quality_sum = 0.0, accuracy_sum = 0.0;
    
    for (int i = history.size() - actual_window; i < static_cast<int>(history.size()); ++i) {
        hotend_sum += history[i].hotend_temperature;
        bed_sum += history[i].bed_temperature;
        quality_sum += history[i].layer_adhesion_strength;
        accuracy_sum += history[i].dimensional_accuracy;
    }
    
    smoothed.hotend_temperature = hotend_sum / actual_window;
    smoothed.bed_temperature = bed_sum / actual_window;
    smoothed.layer_adhesion_strength = quality_sum / actual_window;
    smoothed.dimensional_accuracy = accuracy_sum / actual_window;
    
    return smoothed;
}

double calculate_layer_quality(const PrinterSensorData& data) {
    double quality = 0.0;
    
    // Temperature stability contribution (30%)
    double temp_stability = 1.0;
    if (std::abs(data.hotend_temperature - 210.0) > 5.0) {
        temp_stability = std::max(0.0, 1.0 - std::abs(data.hotend_temperature - 210.0) / 50.0);
    }
    quality += temp_stability * 0.3;
    
    // Layer adhesion contribution (40%)
    quality += data.layer_adhesion_strength * 0.4;
    
    // Dimensional accuracy contribution (20%)
    quality += data.dimensional_accuracy * 0.2;
    
    // Surface finish contribution (10%)
    double surface_quality = std::max(0.0, 1.0 - data.surface_roughness / 10.0);
    quality += surface_quality * 0.1;
    
    return std::max(0.0, std::min(1.0, quality));
}

bool detect_print_anomaly(const std::vector<PrinterSensorData>& recent_data) {
    if (recent_data.size() < 5) return false;
    
    const auto& latest = recent_data.back();
    
    // Check for sudden temperature drops
    if (recent_data.size() >= 3) {
        double temp_change = recent_data.back().hotend_temperature - 
                           recent_data[recent_data.size()-3].hotend_temperature;
        if (temp_change < -10.0) return true; // 10°C drop in 3 readings
    }
    
    // Check for quality degradation
    if (latest.layer_adhesion_strength < 0.5) return true;
    if (latest.dimensional_accuracy < 0.7) return true;
    if (latest.surface_roughness > 8.0) return true;
    
    // Check for error flags
    if (!latest.active_errors.empty()) return true;
    if (latest.emergency_stop_triggered) return true;
    if (latest.layer_shift_detected || latest.warping_detected) return true;
    
    return false;
}

std::vector<geometry::Point3D> generate_bed_probe_points(const geometry::Point3D& bed_size, int density) {
    std::vector<geometry::Point3D> points;
    
    double x_step = bed_size.x / (density - 1);
    double y_step = bed_size.y / (density - 1);
    
    for (int i = 0; i < density; ++i) {
        for (int j = 0; j < density; ++j) {
            geometry::Point3D point;
            point.x = i * x_step;
            point.y = j * y_step;
            point.z = 0.0; // Will be measured
            points.push_back(point);
        }
    }
    
    return points;
}

} // namespace printer_utils

} // namespace communication
} // namespace mako