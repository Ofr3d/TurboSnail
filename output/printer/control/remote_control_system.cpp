#include "remote_control_system.hpp"
#include "../../utils/logging.hpp"
#include "../../utils/config.hpp"

#include <algorithm>
#include <sstream>
#include <iomanip>
#include <random>
#include <chrono>

namespace turbo_snail::printer::control {

// Singleton instance
RemoteControlSystem& RemoteControlSystem::instance() {
    static RemoteControlSystem instance;
    return instance;
}

// Initialize the remote control system
void RemoteControlSystem::initialize(const RemoteControlConfig& config) {
    std::lock_guard<std::mutex> lock(config_mutex_);
    config_ = config;

    // Start command execution thread
    running_ = true;
    command_thread_ = std::thread(&RemoteControlSystem::command_execution_loop, this);

    Logging::get().info("Remote control system initialized");
}

// Shutdown the remote control system
void RemoteControlSystem::shutdown() {
    running_ = false;
    command_cv_.notify_all();

    if (command_thread_.joinable()) {
        command_thread_.join();
    }

    Logging::get().info("Remote control system shutdown complete");
}

// Execute a command
std::string RemoteControlSystem::execute_command(const RemoteCommand& command) {
    std::lock_guard<std::mutex> lock(commands_mutex_);

    // Validate the command
    if (!validate_command(command)) {
        auto errors = get_command_validation_errors(command);
        std::string error_msg = "Command validation failed: ";
        for (const auto& error : errors) {
            error_msg += error + "; ";
        }
        Logging::get().error("Command validation failed: {}", error_msg);
        return "validation_failed";
    }

    // Check rate limits
    if (config_.enable_rate_limiting && is_rate_limited(command.printer_id)) {
        Logging::get().warning("Rate limit exceeded for printer {}", command.printer_id);
        return "rate_limited";
    }

    // Create command state
    auto command_state = std::make_unique<CommandState>();
    command_state->command = command;
    command_state->cancelled = std::make_shared<std::atomic<bool>>(false);
    command_state->command.command_id = generate_command_id();
    command_state->command.created_at = std::chrono::system_clock::now();

    // Add to queue or execute immediately
    if (config_.enable_command_queue && !command.requires_confirmation) {
        command_queue_.push(std::move(command_state));
        command_cv_.notify_one();
    } else {
        // Execute immediately
        execute_command_internal(command_state->command);
    }

    Logging::get().info("Command {} queued for printer {}", command_state->command.command_id, command.printer_id);
    return command_state->command.command_id;
}

// Cancel a command
bool RemoteControlSystem::cancel_command(const std::string& command_id) {
    std::lock_guard<std::mutex> lock(commands_mutex_);

    // Check active commands
    auto it = active_commands_.find(command_id);
    if (it != active_commands_.end()) {
        *it->second->cancelled = true;
        it->second->command.status = CommandStatus::CANCELLED;
        Logging::get().info("Command {} cancelled", command_id);
        return true;
    }

    // Check command queue
    std::queue<std::unique_ptr<CommandState>> temp_queue;
    bool found = false;

    while (!command_queue_.empty()) {
        auto cmd = std::move(command_queue_.front());
        command_queue_.pop();

        if (cmd->command.command_id == command_id) {
            cmd->command.status = CommandStatus::CANCELLED;
            found = true;
        } else {
            temp_queue.push(std::move(cmd));
        }
    }

    // Restore remaining commands
    command_queue_ = std::move(temp_queue);

    if (found) {
        Logging::get().info("Queued command {} cancelled", command_id);
        return true;
    }

    return false;
}

// Get command status
CommandStatus RemoteControlSystem::get_command_status(const std::string& command_id) const {
    std::lock_guard<std::mutex> lock(commands_mutex_);

    // Check active commands
    auto it = active_commands_.find(command_id);
    if (it != active_commands_.end()) {
        return it->second->command.status;
    }

    // Check command history
    std::lock_guard<std::mutex> history_lock(history_mutex_);
    auto history_it = std::find_if(command_history_.begin(), command_history_.end(),
        [&command_id](const CommandHistory& history) {
            return history.command_id == command_id;
        });

    if (history_it != command_history_.end()) {
        return history_it->status;
    }

    return CommandStatus::FAILED;
}

// Get command details
RemoteCommand RemoteControlSystem::get_command_details(const std::string& command_id) const {
    std::lock_guard<std::mutex> lock(commands_mutex_);

    // Check active commands
    auto it = active_commands_.find(command_id);
    if (it != active_commands_.end()) {
        return it->second->command;
    }

    // Check command history
    std::lock_guard<std::mutex> history_lock(history_mutex_);
    auto history_it = std::find_if(command_history_.begin(), command_history_.end(),
        [&command_id](const CommandHistory& history) {
            return history.command_id == command_id;
        });

    if (history_it != command_history_.end()) {
        RemoteCommand cmd;
        cmd.command_id = history_it->command_id;
        cmd.type = history_it->command_type;
        cmd.printer_id = history_it->printer_id;
        cmd.parameters = history_it->parameters;
        cmd.status = history_it->status;
        cmd.result_message = history_it->result_message;
        cmd.error_message = history_it->error_message;
        cmd.executed_at = history_it->timestamp;
        return cmd;
    }

    return RemoteCommand{};
}

// Start print
std::string RemoteControlSystem::start_print(const std::string& printer_id, const std::string& filename, bool requires_confirmation) {
    RemoteCommand cmd;
    cmd.type = CommandType::START_PRINT;
    cmd.printer_id = printer_id;
    cmd.parameters["filename"] = filename;
    cmd.requires_confirmation = requires_confirmation;
    cmd.is_safety_critical = false;

    return execute_command(cmd);
}

// Pause print
std::string RemoteControlSystem::pause_print(const std::string& printer_id, bool requires_confirmation) {
    RemoteCommand cmd;
    cmd.type = CommandType::PAUSE_PRINT;
    cmd.printer_id = printer_id;
    cmd.requires_confirmation = requires_confirmation;
    cmd.is_safety_critical = false;

    return execute_command(cmd);
}

// Resume print
std::string RemoteControlSystem::resume_print(const std::string& printer_id, bool requires_confirmation) {
    RemoteCommand cmd;
    cmd.type = CommandType::RESUME_PRINT;
    cmd.printer_id = printer_id;
    cmd.requires_confirmation = requires_confirmation;
    cmd.is_safety_critical = false;

    return execute_command(cmd);
}

// Stop print
std::string RemoteControlSystem::stop_print(const std::string& printer_id, bool requires_confirmation) {
    RemoteCommand cmd;
    cmd.type = CommandType::STOP_PRINT;
    cmd.printer_id = printer_id;
    cmd.requires_confirmation = requires_confirmation;
    cmd.is_safety_critical = true;

    return execute_command(cmd);
}

// Emergency stop
std::string RemoteControlSystem::emergency_stop(const std::string& printer_id) {
    RemoteCommand cmd;
    cmd.type = CommandType::EMERGENCY_STOP;
    cmd.printer_id = printer_id;
    cmd.is_safety_critical = true;
    cmd.timeout_ms = 5000; // Emergency commands should timeout quickly

    return execute_command(cmd);
}

// Set temperature
std::string RemoteControlSystem::set_temperature(const std::string& printer_id, const TemperatureParams& params) {
    RemoteCommand cmd;
    cmd.type = CommandType::SET_TEMPERATURE;
    cmd.printer_id = printer_id;
    cmd.parameters["nozzle_temp"] = std::to_string(params.nozzle_temp);
    cmd.parameters["bed_temp"] = std::to_string(params.bed_temp);
    cmd.parameters["chamber_temp"] = std::to_string(params.chamber_temp);
    cmd.parameters["extruder_id"] = std::to_string(params.extruder_id);
    cmd.parameters["wait_for_temperature"] = params.wait_for_temperature ? "true" : "false";
    cmd.timeout_ms = params.timeout_ms;

    return execute_command(cmd);
}

// Set nozzle temperature
std::string RemoteControlSystem::set_nozzle_temperature(const std::string& printer_id, double temperature, int extruder_id) {
    TemperatureParams params;
    params.nozzle_temp = temperature;
    params.extruder_id = extruder_id;
    params.wait_for_temperature = false;

    return set_temperature(printer_id, params);
}

// Set bed temperature
std::string RemoteControlSystem::set_bed_temperature(const std::string& printer_id, double temperature) {
    TemperatureParams params;
    params.bed_temp = temperature;
    params.wait_for_temperature = false;

    return set_temperature(printer_id, params);
}

// Set speed factor
std::string RemoteControlSystem::set_speed_factor(const std::string& printer_id, double factor_percent) {
    RemoteCommand cmd;
    cmd.type = CommandType::SET_SPEED;
    cmd.printer_id = printer_id;
    cmd.parameters["speed_factor"] = std::to_string(factor_percent);

    return execute_command(cmd);
}

// Set flow factor
std::string RemoteControlSystem::set_flow_factor(const std::string& printer_id, double factor_percent) {
    RemoteCommand cmd;
    cmd.type = CommandType::SET_FLOW;
    cmd.printer_id = printer_id;
    cmd.parameters["flow_factor"] = std::to_string(factor_percent);

    return execute_command(cmd);
}

// Move axis
std::string RemoteControlSystem::move_axis(const std::string& printer_id, const MovementParams& params) {
    RemoteCommand cmd;
    cmd.type = CommandType::MOVE_AXIS;
    cmd.printer_id = printer_id;
    cmd.parameters["axis"] = params.axis;
    cmd.parameters["position"] = std::to_string(params.position);
    cmd.parameters["speed"] = std::to_string(params.speed_mm_per_min);
    cmd.parameters["relative"] = params.relative ? "true" : "false";

    return execute_command(cmd);
}

// Home axis
std::string RemoteControlSystem::home_axis(const std::string& printer_id, const std::string& axis) {
    RemoteCommand cmd;
    cmd.type = CommandType::HOME_PRINTER;
    cmd.printer_id = printer_id;
    cmd.parameters["axis"] = axis;

    return execute_command(cmd);
}

// Home all axes
std::string RemoteControlSystem::home_all_axes(const std::string& printer_id) {
    return home_axis(printer_id, "ALL");
}

// Load filament
std::string RemoteControlSystem::load_filament(const std::string& printer_id, int tool_id) {
    RemoteCommand cmd;
    cmd.type = CommandType::LOAD_FILAMENT;
    cmd.printer_id = printer_id;
    cmd.parameters["tool_id"] = std::to_string(tool_id);

    return execute_command(cmd);
}

// Run calibration
std::string RemoteControlSystem::run_calibration(const std::string& printer_id, CalibrationType type) {
    RemoteCommand cmd;
    cmd.type = CommandType::RUN_CALIBRATION;
    cmd.printer_id = printer_id;

    switch (type) {
        case CalibrationType::BED_LEVELING:
            cmd.parameters["calibration_type"] = "bed_leveling";
            break;
        case CalibrationType::FLOW_CALIBRATION:
            cmd.parameters["calibration_type"] = "flow_calibration";
            break;
        case CalibrationType::VIBRATION_CALIBRATION:
            cmd.parameters["calibration_type"] = "vibration_calibration";
            break;
        case CalibrationType::PRESSURE_ADVANCE:
            cmd.parameters["calibration_type"] = "pressure_advance";
            break;
        default:
            cmd.parameters["calibration_type"] = "auto_bed_leveling";
            break;
    }

    return execute_command(cmd);
}

// Run bed leveling
std::string RemoteControlSystem::run_bed_leveling(const std::string& printer_id) {
    return run_calibration(printer_id, CalibrationType::BED_LEVELING);
}

// Run flow calibration
std::string RemoteControlSystem::run_flow_calibration(const std::string& printer_id) {
    return run_calibration(printer_id, CalibrationType::FLOW_CALIBRATION);
}

// Send G-code
std::string RemoteControlSystem::send_gcode(const std::string& printer_id, const std::string& gcode, bool requires_confirmation) {
    RemoteCommand cmd;
    cmd.type = CommandType::CUSTOM_GCODE;
    cmd.printer_id = printer_id;
    cmd.parameters["gcode"] = gcode;
    cmd.requires_confirmation = requires_confirmation;

    return execute_command(cmd);
}

// Get command queue
std::vector<RemoteCommand> RemoteControlSystem::get_command_queue(const std::string& printer_id) const {
    std::lock_guard<std::mutex> lock(commands_mutex_);
    std::vector<RemoteCommand> queue;

    std::queue<std::unique_ptr<CommandState>> temp_queue = command_queue_;
    while (!temp_queue.empty()) {
        if (printer_id.empty() || temp_queue.front()->command.printer_id == printer_id) {
            queue.push_back(temp_queue.front()->command);
        }
        temp_queue.pop();
    }

    return queue;
}

// Clear command queue
void RemoteControlSystem::clear_command_queue(const std::string& printer_id) {
    std::lock_guard<std::mutex> lock(commands_mutex_);

    if (printer_id.empty()) {
        std::queue<std::unique_ptr<CommandState>> empty_queue;
        command_queue_.swap(empty_queue);
    } else {
        std::queue<std::unique_ptr<CommandState>> temp_queue;
        while (!command_queue_.empty()) {
            if (command_queue_.front()->command.printer_id != printer_id) {
                temp_queue.push(std::move(command_queue_.front()));
            }
            command_queue_.pop();
        }
        command_queue_ = std::move(temp_queue);
    }

    Logging::get().info("Cleared command queue for printer {}", printer_id);
}

// Get command history
std::vector<CommandHistory> RemoteControlSystem::get_command_history(
    const std::string& printer_id,
    std::chrono::system_clock::time_point start,
    std::chrono::system_clock::time_point end) const {

    std::lock_guard<std::mutex> lock(history_mutex_);
    std::vector<CommandHistory> filtered;

    std::copy_if(command_history_.begin(), command_history_.end(), std::back_inserter(filtered),
        [printer_id, start, end](const CommandHistory& history) {
            return (printer_id.empty() || history.printer_id == printer_id) &&
                   history.timestamp >= start && history.timestamp <= end;
        });

    return filtered;
}

// Get statistics
RemoteControlSystem::ControlStats RemoteControlSystem::get_statistics() const {
    std::lock_guard<std::mutex> lock(history_mutex_);
    return stats_;
}

// Reset statistics
void RemoteControlSystem::reset_statistics() {
    std::lock_guard<std::mutex> lock(history_mutex_);
    stats_ = ControlStats{};
    Logging::get().info("Remote control statistics reset");
}

// Validate command
bool RemoteControlSystem::validate_command(const RemoteCommand& command) const {
    return get_command_validation_errors(command).empty();
}

// Get command validation errors
std::vector<std::string> RemoteControlSystem::get_command_validation_errors(const RemoteCommand& command) const {
    std::vector<std::string> errors;

    // Check if printer exists (simplified)
    if (command.printer_id.empty()) {
        errors.push_back("Printer ID is required");
    }

    // Validate based on command type
    switch (command.type) {
        case CommandType::SET_TEMPERATURE: {
            if (command.parameters.count("nozzle_temp")) {
                double temp = std::stod(command.parameters.at("nozzle_temp"));
                if (!validate_temperature_params(temp)) {
                    errors.push_back("Nozzle temperature out of range");
                }
            }
            if (command.parameters.count("bed_temp")) {
                double temp = std::stod(command.parameters.at("bed_temp"));
                if (!validate_temperature_params(temp)) {
                    errors.push_back("Bed temperature out of range");
                }
            }
            break;
        }
        case CommandType::SET_SPEED:
        case CommandType::SET_FLOW: {
            if (command.parameters.count("speed_factor") || command.parameters.count("flow_factor")) {
                double factor = std::stod(command.parameters.count("speed_factor") ?
                                        command.parameters.at("speed_factor") :
                                        command.parameters.at("flow_factor"));
                if (!validate_speed_params(factor)) {
                    errors.push_back("Speed/flow factor out of range");
                }
            }
            break;
        }
        case CommandType::MOVE_AXIS: {
            MovementParams params;
            if (command.parameters.count("axis")) params.axis = command.parameters.at("axis");
            if (command.parameters.count("position")) params.position = std::stod(command.parameters.at("position"));
            if (!validate_movement_params(params)) {
                errors.push_back("Movement parameters invalid");
            }
            break;
        }
        default:
            break;
    }

    return errors;
}

// Trigger emergency stop
void RemoteControlSystem::trigger_emergency_stop(const std::string& printer_id) {
    std::lock_guard<std::mutex> lock(emergency_mutex_);
    emergency_stop_active_[printer_id] = true;

    // Clear command queue for this printer
    clear_command_queue(printer_id);

    // Execute emergency stop command
    emergency_stop(printer_id);

    if (emergency_stop_callback_) {
        emergency_stop_callback_(printer_id);
    }

    Logging::get().warning("Emergency stop triggered for printer {}", printer_id);
}

// Check if emergency stop is active
bool RemoteControlSystem::is_emergency_stop_active(const std::string& printer_id) const {
    std::lock_guard<std::mutex> lock(emergency_mutex_);
    auto it = emergency_stop_active_.find(printer_id);
    return it != emergency_stop_active_.end() && it->second;
}

// Clear emergency stop
void RemoteControlSystem::clear_emergency_stop(const std::string& printer_id) {
    std::lock_guard<std::mutex> lock(emergency_mutex_);
    emergency_stop_active_[printer_id] = false;
    Logging::get().info("Emergency stop cleared for printer {}", printer_id);
}

// Command execution loop
void RemoteControlSystem::command_execution_loop() {
    while (running_) {
        std::unique_lock<std::mutex> lock(commands_mutex_);
        command_cv_.wait(lock, [this]() { return !command_queue_.empty() || !running_; });

        if (!running_) break;

        if (!command_queue_.empty()) {
            auto command_state = std::move(command_queue_.front());
            command_queue_.pop();
            lock.unlock();

            // Execute the command
            bool success = execute_command_internal(command_state->command);

            // Update statistics
            update_statistics(command_state->command, success);

            // Notify callbacks
            if (success && command_executed_callback_) {
                command_executed_callback_(command_state->command);
            } else if (!success && command_failed_callback_) {
                command_failed_callback_(command_state->command, command_state->command.error_message);
            }
        }
    }
}

// Execute command internally
bool RemoteControlSystem::execute_command_internal(const RemoteCommand& command) {
    command.status = CommandStatus::EXECUTING;
    command.executed_at = std::chrono::system_clock::now();

    auto start_time = std::chrono::steady_clock::now();

    try {
        bool success = false;

        switch (command.type) {
            case CommandType::START_PRINT:
            case CommandType::PAUSE_PRINT:
            case CommandType::RESUME_PRINT:
            case CommandType::STOP_PRINT:
                success = execute_print_command(command);
                break;
            case CommandType::SET_TEMPERATURE:
                success = execute_temperature_command(command);
                break;
            case CommandType::EMERGENCY_STOP:
                success = execute_emergency_stop_command(command);
                break;
            case CommandType::MOVE_AXIS:
            case CommandType::HOME_PRINTER:
                success = execute_movement_command(command);
                break;
            case CommandType::RUN_CALIBRATION:
                success = execute_calibration_command(command);
                break;
            case CommandType::CUSTOM_GCODE:
                success = execute_custom_gcode_command(command);
                break;
            default:
                command.error_message = "Unsupported command type";
                success = false;
                break;
        }

        auto end_time = std::chrono::steady_clock::now();
        auto execution_time = std::chrono::duration<double, std::milli>(end_time - command.executed_at).count();

        command.completed_at = end_time;
        command.status = success ? CommandStatus::COMPLETED : CommandStatus::FAILED;

        // Log the command
        log_command(command, success ? "completed" : "failed");

        return success;

    } catch (const std::exception& e) {
        command.error_message = e.what();
        command.status = CommandStatus::FAILED;
        command.completed_at = std::chrono::system_clock::now();

        Logging::get().error("Command execution failed: {}", e.what());
        return false;
    }
}

// Execute print command
bool RemoteControlSystem::execute_print_command(const RemoteCommand& command) {
    auto printer = get_printer_interface(command.printer_id);
    if (!printer || !printer->is_connected()) {
        command.error_message = "Printer not connected";
        return false;
    }

    try {
        switch (command.type) {
            case CommandType::START_PRINT: {
                std::string filename = command.parameters.at("filename");
                return printer->start_print(filename);
            }
            case CommandType::PAUSE_PRINT:
                return printer->pause_print();
            case CommandType::RESUME_PRINT:
                return printer->resume_print();
            case CommandType::STOP_PRINT:
                return printer->stop_print();
            default:
                return false;
        }
    } catch (const std::exception& e) {
        command.error_message = e.what();
        return false;
    }
}

// Execute temperature command
bool RemoteControlSystem::execute_temperature_command(const RemoteCommand& command) {
    auto printer = get_printer_interface(command.printer_id);
    if (!printer || !printer->is_connected()) {
        command.error_message = "Printer not connected";
        return false;
    }

    try {
        if (command.parameters.count("nozzle_temp")) {
            double temp = std::stod(command.parameters.at("nozzle_temp"));
            int extruder_id = command.parameters.count("extruder_id") ?
                              std::stoi(command.parameters.at("extruder_id")) : 0;
            printer->set_extruder_temperature(extruder_id, temp);
        }

        if (command.parameters.count("bed_temp")) {
            double temp = std::stod(command.parameters.at("bed_temp"));
            printer->set_bed_temperature(temp);
        }

        if (command.parameters.count("chamber_temp")) {
            double temp = std::stod(command.parameters.at("chamber_temp"));
            printer->set_chamber_temperature(temp);
        }

        return true;
    } catch (const std::exception& e) {
        command.error_message = e.what();
        return false;
    }
}

// Execute movement command
bool RemoteControlSystem::execute_movement_command(const RemoteCommand& command) {
    auto printer = get_printer_interface(command.printer_id);
    if (!printer || !printer->is_connected()) {
        command.error_message = "Printer not connected";
        return false;
    }

    try {
        if (command.type == CommandType::HOME_PRINTER) {
            std::string axis = command.parameters.count("axis") ? command.parameters.at("axis") : "ALL";
            if (axis == "ALL") {
                return printer->home_all_axes();
            } else {
                return printer->home_axis(axis);
            }
        } else if (command.type == CommandType::MOVE_AXIS) {
            std::string axis = command.parameters.at("axis");
            double position = std::stod(command.parameters.at("position"));
            double speed = command.parameters.count("speed") ?
                           std::stod(command.parameters.at("speed")) : 1000.0;
            return printer->move_axis(axis, position, speed);
        }
        return false;
    } catch (const std::exception& e) {
        command.error_message = e.what();
        return false;
    }
}

// Execute calibration command
bool RemoteControlSystem::execute_calibration_command(const RemoteCommand& command) {
    auto printer = get_printer_interface(command.printer_id);
    if (!printer || !printer->is_connected()) {
        command.error_message = "Printer not connected";
        return false;
    }

    try {
        std::string cal_type = command.parameters.at("calibration_type");

        if (cal_type == "bed_leveling") {
            return printer->run_bed_leveling();
        } else if (cal_type == "flow_calibration") {
            return printer->run_flow_calibration();
        } else if (cal_type == "pressure_advance") {
            return printer->run_pressure_advance_calibration();
        } else if (cal_type == "auto_bed_leveling") {
            return printer->run_auto_bed_leveling();
        }

        return false;
    } catch (const std::exception& e) {
        command.error_message = e.what();
        return false;
    }
}

// Execute custom G-code command
bool RemoteControlSystem::execute_custom_gcode_command(const RemoteCommand& command) {
    auto printer = get_printer_interface(command.printer_id);
    if (!printer || !printer->is_connected()) {
        command.error_message = "Printer not connected";
        return false;
    }

    try {
        std::string gcode = command.parameters.at("gcode");
        std::string response = printer->send_command(gcode, command.timeout_ms);
        command.result_message = response;
        return !response.empty();
    } catch (const std::exception& e) {
        command.error_message = e.what();
        return false;
    }
}

// Execute emergency stop command
bool RemoteControlSystem::execute_emergency_stop_command(const RemoteCommand& command) {
    auto printer = get_printer_interface(command.printer_id);
    if (!printer) {
        command.error_message = "Printer not found";
        return false;
    }

    try {
        return printer->emergency_stop();
    } catch (const std::exception& e) {
        command.error_message = e.what();
        return false;
    }
}

// Validate temperature parameters
bool RemoteControlSystem::validate_temperature_params(double temperature) const {
    return temperature >= -50.0 && temperature <= config_.max_temperature_c;
}

// Validate speed parameters
bool RemoteControlSystem::validate_speed_params(double speed_percent) const {
    return speed_percent >= 10.0 && speed_percent <= 200.0;
}

// Validate movement parameters
bool RemoteControlSystem::validate_movement_params(const MovementParams& params) const {
    if (params.axis.empty()) return false;
    if (params.speed_mm_per_min <= 0) return false;
    if (config_.enable_movement_limits && !is_within_limits(params.axis, params.position)) {
        return false;
    }
    return true;
}

// Check if position is within limits
bool RemoteControlSystem::is_within_limits(const std::string& axis, double position) const {
    auto it = config_.axis_limits.find(axis);
    if (it != config_.axis_limits.end()) {
        return position >= it->second.first && position <= it->second.second;
    }
    return true;
}

// Generate command ID
std::string RemoteControlSystem::generate_command_id() const {
    static std::atomic<uint32_t> counter{0};
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(1000, 9999);

    std::ostringstream oss;
    oss << "cmd_" << std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count()
        << "_" << counter++ << "_" << dis(gen);

    return oss.str();
}

// Update statistics
void RemoteControlSystem::update_statistics(const RemoteCommand& command, bool success) {
    std::lock_guard<std::mutex> lock(history_mutex_);

    stats_.total_commands_executed++;
    if (success) {
        stats_.successful_commands++;
    } else {
        stats_.failed_commands++;
    }

    if (command.type == CommandType::EMERGENCY_STOP) {
        stats_.emergency_stops_triggered++;
    }

    stats_.command_type_counts[command.type]++;
    stats_.printer_command_counts[command.printer_id]++;

    auto execution_time = std::chrono::duration<double, std::milli>(
        command.completed_at - command.executed_at).count();

    // Update average execution time
    double total_time = stats_.average_execution_time_ms * (stats_.total_commands_executed - 1);
    stats_.average_execution_time_ms = (total_time + execution_time) / stats_.total_commands_executed;

    stats_.last_command_time = std::chrono::system_clock::now();

    // Add to history
    CommandHistory history;
    history.command_id = command.command_id;
    history.printer_id = command.printer_id;
    history.command_type = command.type;
    history.parameters = command.parameters;
    history.timestamp = command.executed_at;
    history.status = command.status;
    history.result_message = command.result_message;
    history.error_message = command.error_message;
    history.execution_time_ms = execution_time;

    command_history_.push_back(history);

    // Limit history size
    if (command_history_.size() > config_.max_log_entries) {
        command_history_.erase(command_history_.begin(),
                               command_history_.begin() + 100);
    }
}

// Log command
void RemoteControlSystem::log_command(const RemoteCommand& command, const std::string& result) {
    if (!config_.enable_command_logging) return;

    auto time_t = std::chrono::system_clock::to_time_t(command.executed_at);
    std::ostringstream oss;
    oss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");

    Logging::get().info("Command {} for printer {}: {} - {}",
                       command.command_id, command.printer_id,
                       static_cast<int>(command.type), result);
}

// Check rate limits
void RemoteControlSystem::check_rate_limits(const std::string& printer_id) {
    if (!config_.enable_rate_limiting) return;

    auto now = std::chrono::system_clock::now();
    std::lock_guard<std::mutex> lock(rate_limit_mutex_);

    auto& timestamps = command_timestamps_[printer_id];

    // Remove old timestamps (older than 1 minute)
    auto cutoff = now - std::chrono::minutes(1);
    timestamps.erase(
        std::remove_if(timestamps.begin(), timestamps.end(),
                      [cutoff](const auto& ts) { return ts < cutoff; }),
        timestamps.end()
    );
}

// Check if rate limited
bool RemoteControlSystem::is_rate_limited(const std::string& printer_id) const {
    if (!config_.enable_rate_limiting) return false;

    std::lock_guard<std::mutex> lock(rate_limit_mutex_);
    auto it = command_timestamps_.find(printer_id);
    return it != command_timestamps_.end() && it->second.size() >= config_.max_commands_per_minute;
}

// Get printer interface
std::shared_ptr<communication::PrinterInterface> RemoteControlSystem::get_printer_interface(const std::string& printer_id) const {
    // In a real implementation, this would get the printer interface from the connection manager
    // For now, return nullptr to indicate it needs to be integrated
    return nullptr;
}

// Remote Control Scheduler Implementation
RemoteControlScheduler& RemoteControlScheduler::instance() {
    static RemoteControlScheduler instance;
    return instance;
}

// Initialize scheduler
void RemoteControlScheduler::initialize() {
    running_ = true;
    scheduler_thread_ = std::thread(&RemoteControlScheduler::scheduler_loop, this);
}

// Shutdown scheduler
void RemoteControlScheduler::shutdown() {
    running_ = false;
    if (scheduler_thread_.joinable()) {
        scheduler_thread_.join();
    }
}

// Schedule a task
std::string RemoteControlScheduler::schedule_task(const ScheduledTask& task) {
    std::lock_guard<std::mutex> lock(tasks_mutex_);

    auto scheduled_task = task;
    scheduled_task.task_id = generate_task_id();
    scheduled_task.created_at = std::chrono::system_clock::now();

    scheduled_tasks_[scheduled_task.task_id] = scheduled_task;

    Logging::get().info("Scheduled task {} for printer {} at {}",
                       scheduled_task.task_id, task.printer_id,
                       std::chrono::system_clock::to_time_t(task.execute_at));

    return scheduled_task.task_id;
}

// Cancel a task
bool RemoteControlScheduler::cancel_task(const std::string& task_id) {
    std::lock_guard<std::mutex> lock(tasks_mutex_);
    auto it = scheduled_tasks_.find(task_id);
    if (it != scheduled_tasks_.end()) {
        it->second.active = false;
        Logging::get().info("Cancelled scheduled task {}", task_id);
        return true;
    }
    return false;
}

// Get scheduled tasks
std::vector<RemoteControlScheduler::ScheduledTask> RemoteControlScheduler::get_scheduled_tasks(const std::string& printer_id) const {
    std::lock_guard<std::mutex> lock(tasks_mutex_);
    std::vector<ScheduledTask> tasks;

    for (const auto& [task_id, task] : scheduled_tasks_) {
        if (printer_id.empty() || task.printer_id == printer_id) {
            tasks.push_back(task);
        }
    }

    return tasks;
}

// Schedule power on
std::string RemoteControlScheduler::schedule_power_on(const std::string& printer_id, std::chrono::system_clock::time_point time) {
    ScheduledTask task;
    task.printer_id = printer_id;
    task.name = "Power On";
    task.description = "Automatically power on the printer";
    task.execute_at = time;

    PowerControlParams params;
    params.power_on = true;
    RemoteCommand cmd;
    cmd.type = CommandType::POWER_CONTROL;
    cmd.parameters["power_on"] = "true";
    task.command = cmd;

    return schedule_task(task);
}

// Schedule preheat
std::string RemoteControlScheduler::schedule_preheat(const std::string& printer_id, double nozzle_temp, double bed_temp,
                                                   std::chrono::system_clock::time_point time) {
    ScheduledTask task;
    task.printer_id = printer_id;
    task.name = "Preheat";
    task.description = "Preheat printer for printing";
    task.execute_at = time;

    TemperatureParams params;
    params.nozzle_temp = nozzle_temp;
    params.bed_temp = bed_temp;
    RemoteCommand cmd;
    cmd.type = CommandType::SET_TEMPERATURE;
    cmd.parameters["nozzle_temp"] = std::to_string(nozzle_temp);
    cmd.parameters["bed_temp"] = std::to_string(bed_temp);
    task.command = cmd;

    return schedule_task(task);
}

// Scheduler loop
void RemoteControlScheduler::scheduler_loop() {
    while (running_) {
        auto now = std::chrono::system_clock::now();
        std::vector<std::string> tasks_to_execute;

        {
            std::lock_guard<std::mutex> lock(tasks_mutex_);
            for (auto& [task_id, task] : scheduled_tasks_) {
                if (task.active && task.execute_at <= now) {
                    tasks_to_execute.push_back(task_id);
                }
            }
        }

        // Execute ready tasks
        for (const auto& task_id : tasks_to_execute) {
            std::lock_guard<std::mutex> lock(tasks_mutex_);
            auto it = scheduled_tasks_.find(task_id);
            if (it != scheduled_tasks_.end() && it->second.active) {
                execute_task(it->second);
            }
        }

        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
}

// Execute a task
void RemoteControlScheduler::execute_task(ScheduledTask& task) {
    try {
        task.execution_count++;
        task.command.printer_id = task.printer_id;

        // Execute the command via remote control system
        auto& remote_control = RemoteControlSystem::instance();
        std::string result = remote_control.execute_command(task.command);

        Logging::get().info("Executed scheduled task {} for printer {}: {}",
                           task.task_id, task.printer_id, result);

        // Schedule next occurrence if recurring
        if (task.recurring && task.recurrence_interval.count() > 0 &&
            (task.max_executions == 0 || task.execution_count < task.max_executions)) {
            schedule_next_recurrence(task);
        } else {
            task.active = false;
        }

    } catch (const std::exception& e) {
        Logging::get().error("Failed to execute scheduled task {}: {}", task.task_id, e.what());
        task.active = false;
    }
}

// Schedule next recurrence
void RemoteControlScheduler::schedule_next_recurrence(ScheduledTask& task) {
    task.execute_at += task.recurrence_interval;
    Logging::get().info("Rescheduled recurring task {} for next execution at {}",
                       task.task_id, std::chrono::system_clock::to_time_t(task.execute_at));
}

// Generate task ID
std::string RemoteControlScheduler::generate_task_id() const {
    static std::atomic<uint32_t> counter{0};
    std::ostringstream oss;
    oss << "task_" << std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count()
        << "_" << counter++;

    return oss.str();
}

} // namespace turbo_snail::printer::control