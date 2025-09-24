#pragma once

#include <string>
#include <vector>
#include <map>
#include <memory>
#include <functional>
#include <chrono>
#include <atomic>
#include <thread>
#include <mutex>
#include <condition_variable>

#include <boost/asio.hpp>
#include <nlohmann/json.hpp>
#include "../communication/printer_interface.hpp"
#include "../monitoring/live_monitoring_system.hpp"

namespace turbo_snail::printer::control {

// Remote control command types
enum class CommandType {
    START_PRINT,
    PAUSE_PRINT,
    RESUME_PRINT,
    STOP_PRINT,
    EMERGENCY_STOP,
    HOME_PRINTER,
    SET_TEMPERATURE,
    SET_SPEED,
    SET_FLOW,
    SET_FAN_SPEED,
    MOVE_AXIS,
    EXTRUDE,
    RETRACT,
    LOAD_FILAMENT,
    UNLOAD_FILAMENT,
    CHANGE_TOOL,
    RUN_CALIBRATION,
    CUSTOM_GCODE,
    POWER_CONTROL,
    LED_CONTROL,
    CAMERA_CONTROL,
    TIMELAPSE_CONTROL,
    UPDATE_FIRMWARE,
    RESET_PRINTER,
    SEND_NOTIFICATION
};

// Command execution status
enum class CommandStatus {
    PENDING,
    EXECUTING,
    COMPLETED,
    FAILED,
    TIMEOUT,
    CANCELLED
};

// Remote control command
struct RemoteCommand {
    std::string command_id;
    CommandType type;
    std::string printer_id;
    std::map<std::string, std::string> parameters;
    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point executed_at;
    std::chrono::system_clock::time_point completed_at;
    CommandStatus status = CommandStatus::PENDING;
    std::string result_message;
    std::string error_message;
    int timeout_ms = 30000;
    bool requires_confirmation = false;
    bool is_safety_critical = false;
};

// Temperature control parameters
struct TemperatureParams {
    double nozzle_temp = 0.0;
    double bed_temp = 0.0;
    double chamber_temp = 0.0;
    int extruder_id = 0;
    bool wait_for_temperature = false;
    int timeout_ms = 300000; // 5 minutes
};

// Movement parameters
struct MovementParams {
    std::string axis; // "X", "Y", "Z", "E"
    double position = 0.0;
    double speed_mm_per_min = 0.0;
    bool relative = false;
    bool use_firmware_retraction = true;
};

// Speed control parameters
struct SpeedControlParams {
    double speed_factor_percent = 100.0; // 10-200%
    double flow_factor_percent = 100.0;  // 50-150%
    double fan_speed_percent = 100.0;   // 0-100%
    bool apply_to_extruder = true;
    bool apply_to_fan = true;
};

// Calibration types
enum class CalibrationType {
    BED_LEVELING,
    AUTO_BED_LEVELING,
    FLOW_CALIBRATION,
    PRESSURE_ADVANCE,
    VIBRATION_CALIBRATION,
    INPUT_SHAPING,
    Z_OFFSET,
    EXTRUDER_CALIBRATION,
    NOZZLE_CALIBRATION,
    FULL_SYSTEM_CALIBRATION
};

// Power control parameters
struct PowerControlParams {
    bool power_on = false;
    bool auto_power_off = false;
    int idle_timeout_minutes = 30;
    bool emergency_power_off = false;
};

// LED control parameters
struct LEDControlParams {
    std::string color; // "red", "green", "blue", "white", "custom"
    int brightness_percent = 100;
    int red_value = 0;
    int green_value = 0;
    int blue_value = 0;
    std::string pattern; // "solid", "blink", "pulse", "rainbow"
    int blink_rate_ms = 500;
};

// Camera control parameters
struct CameraControlParams {
    bool enable_camera = false;
    int resolution_width = 1920;
    int resolution_height = 1080;
    int quality_percent = 80;
    std::string filter; // "normal", "night", "contrast"
    bool enable_ir = false;
    bool enable_zoom = false;
    double zoom_level = 1.0;
};

// Timelapse control parameters
struct TimelapseControlParams {
    bool enable_timelapse = false;
    std::chrono::seconds capture_interval{30};
    int fps = 30;
    std::string output_format; // "mp4", "gif"
    std::string quality; // "low", "medium", "high"
    bool include_temperature_overlay = true;
    bool include_progress_overlay = true;
};

// Notification parameters
struct NotificationParams {
    std::string message;
    std::string type; // "info", "warning", "error", "success"
    std::string channel; // "app", "email", "push", "sound"
    bool persistent = false;
    int duration_ms = 5000;
    std::string sound_file;
};

// Remote control configuration
struct RemoteControlConfig {
    // Safety settings
    bool enable_emergency_stop = true;
    bool require_confirmation_for_critical = true;
    double max_temperature_c = 300.0;
    double max_speed_mm_per_min = 300.0;
    double max_extrude_speed_mm_per_min = 50.0;
    bool enable_movement_limits = true;
    std::map<std::string, std::pair<double, double>> axis_limits;

    // Command queuing
    bool enable_command_queue = true;
    int max_queue_size = 100;
    bool enable_priority_commands = true;
    std::chrono::milliseconds command_timeout{30000};

    // Notification settings
    bool enable_notifications = true;
    bool enable_sound_alerts = true;
    bool enable_push_notifications = true;
    std::string notification_sound_file;

    // Logging and audit
    bool enable_command_logging = true;
    bool enable_audit_trail = true;
    std::string log_file_path;
    int max_log_entries = 10000;

    // Security
    bool require_authentication = true;
    std::vector<std::string> authorized_users;
    std::chrono::minutes session_timeout{60};
    bool enable_rate_limiting = true;
    int max_commands_per_minute = 60;
};

// Command history entry
struct CommandHistory {
    std::string command_id;
    std::string printer_id;
    CommandType command_type;
    std::map<std::string, std::string> parameters;
    std::string user_id;
    std::chrono::system_clock::time_point timestamp;
    CommandStatus status;
    std::string result_message;
    std::string error_message;
    double execution_time_ms;
};

// Main remote control system
class RemoteControlSystem {
public:
    static RemoteControlSystem& instance();

    // Initialization
    void initialize(const RemoteControlConfig& config = RemoteControlConfig{});
    void shutdown();

    // Command execution
    std::string execute_command(const RemoteCommand& command);
    bool cancel_command(const std::string& command_id);
    CommandStatus get_command_status(const std::string& command_id) const;
    RemoteCommand get_command_details(const std::string& command_id) const;

    // Print control
    std::string start_print(const std::string& printer_id, const std::string& filename, bool requires_confirmation = false);
    std::string pause_print(const std::string& printer_id, bool requires_confirmation = false);
    std::string resume_print(const std::string& printer_id, bool requires_confirmation = false);
    std::string stop_print(const std::string& printer_id, bool requires_confirmation = false);
    std::string emergency_stop(const std::string& printer_id);

    // Temperature control
    std::string set_temperature(const std::string& printer_id, const TemperatureParams& params);
    std::string set_nozzle_temperature(const std::string& printer_id, double temperature, int extruder_id = 0);
    std::string set_bed_temperature(const std::string& printer_id, double temperature);
    std::string set_chamber_temperature(const std::string& printer_id, double temperature);
    std::string wait_for_temperature(const std::string& printer_id, int extruder_id = 0, double temperature = 0.0, int timeout_ms = 300000);

    // Speed control
    std::string set_speed_factor(const std::string& printer_id, double factor_percent);
    std::string set_flow_factor(const std::string& printer_id, double factor_percent);
    std::string set_fan_speed(const std::string& printer_id, double speed_percent);

    // Movement control
    std::string move_axis(const std::string& printer_id, const MovementParams& params);
    std::string home_axis(const std::string& printer_id, const std::string& axis);
    std::string home_all_axes(const std::string& printer_id);
    std::string extrude(const std::string& printer_id, double length_mm, double speed_mm_per_min);
    std::string retract(const std::string& printer_id, double length_mm, double speed_mm_per_min);

    // Filament control
    std::string load_filament(const std::string& printer_id, int tool_id = 0);
    std::string unload_filament(const std::string& printer_id, int tool_id = 0);
    std::string change_tool(const std::string& printer_id, int tool_id);
    std::string purge_tool(const std::string& printer_id, int tool_id, double volume_mm3);

    // Calibration
    std::string run_calibration(const std::string& printer_id, CalibrationType type);
    std::string run_bed_leveling(const std::string& printer_id);
    std::string run_flow_calibration(const std::string& printer_id);
    std::string run_vibration_calibration(const std::string& printer_id);
    std::string run_pressure_advance_calibration(const std::string& printer_id);

    // Power and system control
    std::string set_power_state(const std::string& printer_id, const PowerControlParams& params);
    std::string power_on(const std::string& printer_id);
    std::string power_off(const std::string& printer_id);
    std::string restart_system(const std::string& printer_id);
    std::string reset_to_factory(const std::string& printer_id);

    // LED control
    std::string set_led_control(const std::string& printer_id, const LEDControlParams& params);
    std::string set_led_color(const std::string& printer_id, const std::string& color, int brightness = 100);
    std::string set_led_pattern(const std::string& printer_id, const std::string& pattern, int blink_rate_ms = 500);

    // Camera control
    std::string set_camera_control(const std::string& printer_id, const CameraControlParams& params);
    std::string capture_snapshot(const std::string& printer_id, const std::string& output_path);
    std::string start_recording(const std::string& printer_id);
    std::string stop_recording(const std::string& printer_id);

    // Timelapse control
    std::string set_timelapse_control(const std::string& printer_id, const TimelapseControlParams& params);
    std::string start_timelapse(const std::string& printer_id);
    std::string stop_timelapse(const std::string& printer_id);
    std::string capture_timelapse_frame(const std::string& printer_id);

    // Custom G-code
    std::string send_gcode(const std::string& printer_id, const std::string& gcode, bool requires_confirmation = false);
    std::string send_gcode_sequence(const std::string& printer_id, const std::vector<std::string>& gcodes);

    // Notifications
    std::string send_notification(const std::string& printer_id, const NotificationParams& params);
    std::string send_alert(const std::string& printer_id, const std::string& message, const std::string& type = "warning");

    // Command queue management
    std::vector<RemoteCommand> get_command_queue(const std::string& printer_id) const;
    void clear_command_queue(const std::string& printer_id);
    void prioritize_command(const std::string& command_id);

    // History and audit
    std::vector<CommandHistory> get_command_history(const std::string& printer_id,
                                                    std::chrono::system_clock::time_point start,
                                                    std::chrono::system_clock::time_point end) const;
    std::vector<CommandHistory> get_user_command_history(const std::string& user_id,
                                                        std::chrono::system_clock::time_point start,
                                                        std::chrono::system_clock::time_point end) const;

    // Configuration
    const RemoteControlConfig& get_config() const;
    void set_config(const RemoteControlConfig& config);

    // Statistics
    struct ControlStats {
        size_t total_commands_executed = 0;
        size_t successful_commands = 0;
        size_t failed_commands = 0;
        size_t emergency_stops_triggered = 0;
        double average_execution_time_ms = 0.0;
        std::chrono::system_clock::time_point last_command_time;
        std::map<CommandType, size_t> command_type_counts;
        std::map<std::string, size_t> printer_command_counts;
    };

    ControlStats get_statistics() const;
    void reset_statistics();

    // Event callbacks
    using CommandExecutedCallback = std::function<void(const RemoteCommand&)>;
    using CommandFailedCallback = std::function<void(const RemoteCommand&, const std::string&)>;
    using EmergencyStopCallback = std::function<void(const std::string&)>;
    using TemperatureReachedCallback = std::function<void(const std::string&, int, double)>;

    void set_command_executed_callback(CommandExecutedCallback callback);
    void set_command_failed_callback(CommandFailedCallback callback);
    void set_emergency_stop_callback(EmergencyStopCallback callback);
    void set_temperature_reached_callback(TemperatureReachedCallback callback);

    // Safety and limits
    bool validate_command(const RemoteCommand& command) const;
    std::vector<std::string> get_command_validation_errors(const RemoteCommand& command) const;
    bool is_within_limits(const std::string& axis, double position) const;

    // Emergency procedures
    void trigger_emergency_stop(const std::string& printer_id);
    void trigger_global_emergency_stop();
    bool is_emergency_stop_active(const std::string& printer_id) const;
    void clear_emergency_stop(const std::string& printer_id);

private:
    RemoteControlSystem() = default;
    ~RemoteControlSystem();

    // Configuration
    RemoteControlConfig config_;
    mutable std::mutex config_mutex_;

    // Command management
    struct CommandState {
        RemoteCommand command;
        std::promise<bool> result_promise;
        std::shared_ptr<std::atomic<bool>> cancelled;
        std::chrono::system_clock::time_point execution_start;
    };

    std::map<std::string, std::unique_ptr<CommandState>> active_commands_;
    std::queue<std::unique_ptr<CommandState>> command_queue_;
    mutable std::mutex commands_mutex_;
    std::condition_variable command_cv_;

    // Command execution thread
    std::thread command_thread_;
    std::atomic<bool> running_{false};

    // Emergency stop state
    std::map<std::string, bool> emergency_stop_active_;
    mutable std::mutex emergency_mutex_;

    // History and statistics
    std::vector<CommandHistory> command_history_;
    mutable std::mutex history_mutex_;
    ControlStats stats_;

    // Event callbacks
    CommandExecutedCallback command_executed_callback_;
    CommandFailedCallback command_failed_callback_;
    EmergencyStopCallback emergency_stop_callback_;
    TemperatureReachedCallback temperature_reached_callback_;

    // Rate limiting
    std::map<std::string, std::vector<std::chrono::system_clock::time_point>> command_timestamps_;
    mutable std::mutex rate_limit_mutex_;

    // Private methods
    void command_execution_loop();
    bool execute_command_internal(const RemoteCommand& command);
    void process_command_queue();

    // Command-specific execution methods
    bool execute_print_command(const RemoteCommand& command);
    bool execute_temperature_command(const RemoteCommand& command);
    bool execute_movement_command(const RemoteCommand& command);
    bool execute_calibration_command(const RemoteCommand& command);
    bool execute_power_command(const RemoteCommand& command);
    bool execute_custom_gcode_command(const RemoteCommand& command);

    // Validation methods
    bool validate_temperature_params(double temperature) const;
    bool validate_speed_params(double speed_percent) const;
    bool validate_movement_params(const MovementParams& params) const;
    bool validate_filament_operation(const std::string& operation) const;

    // Utility methods
    std::string generate_command_id() const;
    void update_statistics(const RemoteCommand& command, bool success);
    void log_command(const RemoteCommand& command, const std::string& result);
    void check_rate_limits(const std::string& printer_id);
    bool is_rate_limited(const std::string& printer_id) const;

    // Printer interface access
    std::shared_ptr<communication::PrinterInterface> get_printer_interface(const std::string& printer_id) const;
};

// Remote control scheduler for automated tasks
class RemoteControlScheduler {
public:
    static RemoteControlScheduler& instance();

    // Scheduled task
    struct ScheduledTask {
        std::string task_id;
        std::string printer_id;
        std::string name;
        std::string description;
        RemoteCommand command;
        std::chrono::system_clock::time_point execute_at;
        std::chrono::system_clock::time_point created_at;
        bool recurring = false;
        std::chrono::seconds recurrence_interval{0};
        bool active = true;
        int max_executions = 0;
        int execution_count = 0;
        std::string timezone;
    };

    // Task management
    std::string schedule_task(const ScheduledTask& task);
    bool cancel_task(const std::string& task_id);
    bool pause_task(const std::string& task_id);
    bool resume_task(const std::string& task_id);
    ScheduledTask get_task(const std::string& task_id) const;

    // Task queries
    std::vector<ScheduledTask> get_scheduled_tasks(const std::string& printer_id = "") const;
    std::vector<ScheduledTask> get_active_tasks() const;
    std::vector<ScheduledTask> get_completed_tasks() const;

    // Common scheduled operations
    std::string schedule_power_on(const std::string& printer_id, std::chrono::system_clock::time_point time);
    std::string schedule_power_off(const std::string& printer_id, std::chrono::system_clock::time_point time);
    std::string schedule_preheat(const std::string& printer_id, double nozzle_temp, double bed_temp,
                                std::chrono::system_clock::time_point time);
    std::string schedule_print_start(const std::string& printer_id, const std::string& filename,
                                   std::chrono::system_clock::time_point time);

    // Recurring tasks
    std::string schedule_daily_maintenance(const std::string& printer_id, std::chrono::hours time_of_day);
    std::string schedule_weekly_calibration(const std::string& printer_id, std::chrono::weekday day,
                                           std::chrono::hours time_of_day);
    std::string schedule_status_check(const std::string& printer_id, std::chrono::minutes interval);

    // Initialization
    void initialize();
    void shutdown();

private:
    RemoteControlScheduler() = default;
    ~RemoteControlScheduler();

    std::map<std::string, ScheduledTask> scheduled_tasks_;
    mutable std::mutex tasks_mutex_;
    std::thread scheduler_thread_;
    std::atomic<bool> running_{false};

    void scheduler_loop();
    void execute_task(ScheduledTask& task);
    void schedule_next_recurrence(ScheduledTask& task);
    std::string generate_task_id() const;
};

} // namespace turbo_snail::printer::control