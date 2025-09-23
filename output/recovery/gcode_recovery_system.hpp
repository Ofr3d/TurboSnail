/**
 * @file gcode_recovery_system.hpp
 * @brief G-code recovery and restart system for interrupted prints
 *
 * Implements comprehensive print recovery capabilities including power loss recovery,
 * pause/resume functionality, and print state management.
 */

#pragma once

#include <string>
#include <vector>
#include <map>
#include <memory>
#include <functional>
#include "../core/geometry/geometry_types.hpp"
#include "../config/printers/printer_profile.hpp"

namespace turbo_snail {
namespace recovery {

/**
 * @brief Print state information for recovery
 */
struct PrintState {
    // Basic information
    std::string filename;
    std::string printer_name;
    std::chrono::system_clock::time_point start_time;
    std::chrono::system_clock::time_point last_update;
    double estimated_completion_time = 0.0;

    // Current position
    geometry::Point3D current_position;
    double current_extruder_position = 0.0;
    int current_tool = 0;
    double current_z_height = 0.0;

    // Layer information
    size_t current_layer = 0;
    size_t total_layers = 0;
    double layer_progress = 0.0; // 0.0 to 1.0

    // Temperature state
    std::map<int, double> nozzle_temperatures;
    double bed_temperature = 0.0;
    double chamber_temperature = 0.0;
    std::map<int, bool> heater_states;

    // Fan and cooling state
    double fan_speed = 0.0;
    bool fan_enabled = false;
    std::map<int, double> cooling_fan_speeds;

    // Material usage
    std::map<int, double> material_used_mm;
    std::map<int, double> material_used_grams;
    double total_filament_used = 0.0;

    // Statistics
    size_t total_commands_processed = 0;
    size_t commands_in_current_layer = 0;
    double print_time_elapsed = 0.0;
    double estimated_time_remaining = 0.0;

    // Recovery information
    bool is_interrupted = false;
    std::string interruption_reason;
    std::string last_command_before_interruption;
    size_t command_index_at_interruption = 0;

    // Power loss specific
    bool power_loss_detected = false;
    double power_loss_z_height = 0.0;
    geometry::Point3D power_loss_position;
    std::chrono::system_clock::time_point power_loss_time;

    PrintState() = default;
};

/**
 * @brief Recovery configuration
 */
struct RecoveryConfig {
    // General settings
    bool enable_power_loss_recovery = true;       // Enable power loss recovery
    bool enable_pause_resume = true;               // Enable pause/resume functionality
    bool enable_state_tracking = true;             // Enable continuous state tracking
    bool enable_auto_save = true;                  // Enable automatic state saving
    double auto_save_interval = 30.0;             // Auto-save interval (seconds)

    // Recovery behavior
    bool enable_z_hop_before_recovery = true;      // Z-hop before recovery move
    double recovery_z_hop_height = 5.0;            // Recovery Z-hop height (mm)
    bool enable_extruder_prime = true;             // Prime extruder on recovery
    double recovery_prime_amount = 5.0;            // Recovery prime amount (mm)
    bool enable_temperature_stabilization = true;  // Wait for temperatures on recovery

    // File locations
    std::string state_directory = "./recovery";    // Directory for state files
    std::string backup_directory = "./backups";    // Directory for G-code backups
    int max_backup_files = 10;                     // Maximum backup files to keep

    // Validation
    bool validate() const;
    std::vector<std::string> get_validation_errors() const;
};

/**
 * @brief Recovery result
 */
struct RecoveryResult {
    bool success = false;
    std::string recovery_message;
    PrintState recovered_state;
    std::string recovered_gcode;
    std::vector<std::string> warnings;
    std::vector<std::string> recovery_actions;

    // Statistics
    double recovery_time = 0.0;                  // Time taken for recovery (seconds)
    size_t commands_recovered = 0;                 // Number of commands recovered
    size_t layers_skipped = 0;                     // Number of layers skipped
    double filament_wasted = 0.0;                 // Filament wasted during recovery (mm)

    RecoveryResult() = default;
};

/**
 * @brief Comprehensive G-code recovery and restart system
 *
 * This system provides:
 * - Power loss recovery
 * - Pause/resume functionality
 * - Continuous state tracking
 * - Automatic state saving
 * - Print restart from interruption point
 */
class GCodeRecoverySystem {
public:
    explicit GCodeRecoverySystem(const RecoveryConfig& config = RecoveryConfig());
    ~GCodeRecoverySystem();

    /**
     * @brief Initialize the recovery system
     */
    bool initialize();

    /**
     * @brief Start tracking a new print
     * @param filename G-code filename
     * @param gcode_content G-code content
     * @param printer_profile Printer profile
     * @return True if tracking started successfully
     */
    bool start_print_tracking(const std::string& filename,
                              const std::string& gcode_content,
                              const config::PrinterProfile& printer_profile);

    /**
     * @brief Update print state with current command
     * @param gcode_command Current G-code command
     * @param result Updated print state
     * @return True if state updated successfully
     */
    bool update_print_state(const std::string& gcode_command, PrintState& result);

    /**
     * @brief Handle print interruption (power loss, pause, etc.)
     * @param reason Reason for interruption
     * @param last_command Last command executed
     * @return Recovery result
     */
    RecoveryResult handle_interruption(const std::string& reason,
                                       const std::string& last_command = "");

    /**
     * @brief Recover from interruption
     * @param filename Filename to recover
     * @return Recovery result with recovery G-code
     */
    RecoveryResult recover_print(const std::string& filename);

    /**
     * @brief Generate recovery G-code to resume from interruption
     * @param state Print state to recover from
     * @return Recovery G-code sequence
     */
    std::string generate_recovery_gcode(const PrintState& state);

    /**
     * @brief Pause current print
     * @param reason Reason for pause
     * @return Pause G-code sequence
     */
    std::string pause_print(const std::string& reason = "User requested pause");

    /**
     * @brief Resume paused print
     * @param state Current print state
     * @return Resume G-code sequence
     */
    std::string resume_print(const PrintState& state);

    /**
     * @brief Save current print state to disk
     * @param state Print state to save
     * @return True if saved successfully
     */
    bool save_print_state(const PrintState& state);

    /**
     * @brief Load print state from disk
     * @param filename State filename
     * @return Loaded print state
     */
    PrintState load_print_state(const std::string& filename);

    /**
     * @brief Get available recovery points
     * @return List of available recovery files
     */
    std::vector<std::string> get_available_recovery_points();

    /**
     * @brief Clean up old recovery files
     * @param max_age Maximum age in days
     * @return Number of files cleaned up
     */
    int cleanup_recovery_files(int max_age = 7);

    /**
     * @brief Set progress callback
     */
    void set_progress_callback(std::function<void(double, const std::string&)> callback);

    /**
     * @brief Get current print state
     */
    const PrintState& get_current_state() const { return current_state_; }

    /**
     * @brief Check if recovery is possible for given file
     */
    bool can_recover(const std::string& filename) const;

private:
    RecoveryConfig config_;
    PrintState current_state_;
    std::string current_gcode_;
    config::PrinterProfile printer_profile_;
    std::function<void(double, const std::string&)> progress_callback_;
    std::chrono::system_clock::time_point last_auto_save_;

    // Recovery state management
    std::map<std::string, PrintState> recovery_states_;
    std::vector<std::string> command_history_;

    // Core recovery methods
    RecoveryResult perform_power_loss_recovery(const PrintState& state);
    RecoveryResult perform_pause_resume_recovery(const PrintState& state);
    RecoveryResult perform_manual_restart_recovery(const PrintState& state);

    // State tracking methods
    void parse_command_and_update_state(const std::string& command, PrintState& state);
    void update_position_from_command(const std::string& command, PrintState& state);
    void update_temperature_from_command(const std::string& command, PrintState& state);
    void update_extrusion_from_command(const std::string& command, PrintState& state);

    // Recovery G-code generation
    std::string generate_power_loss_recovery(const PrintState& state);
    std::string generate_pause_recovery(const PrintState& state);
    std::string generate_z_hop_sequence(const PrintState& state);
    std::string generate_priming_sequence(const PrintState& state);
    std::string generate_positioning_sequence(const PrintState& state);
    std::string generate_temperature_recovery(const PrintState& state);

    // File management
    std::string generate_state_filename(const std::string& original_filename) const;
    std::string generate_backup_filename(const std::string& original_filename) const;
    bool ensure_directory_exists(const std::string& path) const;

    // Analysis and validation
    bool validate_recovery_state(const PrintState& state) const;
    std::vector<std::string> analyze_recovery_feasibility(const PrintState& state) const;
    double calculate_recovery_confidence(const PrintState& state) const;

    // Utility methods
    void update_progress(double progress, const std::string& message);
    std::string get_timestamp_string() const;
    std::string generate_recovery_comment(const std::string& message) const;
    void log_recovery_event(const std::string& event, const std::string& details) const;
};

/**
 * @brief Recovery system utilities
 */
namespace recovery_utils {
    /**
     * @brief Detect power loss from G-code analysis
     */
    bool detect_power_loss(const std::string& gcode_content);

    /**
     * @brief Find last complete layer in G-code
     */
    size_t find_last_complete_layer(const std::string& gcode_content);

    /**
     * @brief Extract print statistics from G-code
     */
    std::map<std::string, double> extract_print_statistics(const std::string& gcode_content);

    /**
     * @brief Validate recovery G-code
     */
    bool validate_recovery_gcode(const std::string& recovery_gcode);

    /**
     * @brief Calculate optimal recovery point
     */
    size_t calculate_optimal_recovery_point(const std::string& gcode_content, size_t interruption_point);

    /**
     * @brief Generate recovery report
     */
    std::string generate_recovery_report(const RecoveryResult& result);

    /**
     * @brief Estimate recovery success probability
     */
    double estimate_recovery_success_probability(const PrintState& state);

    /**
     * @brief Get recovery recommendations
     */
    std::vector<std::string> get_recovery_recommendations(const PrintState& state);
}

/**
 * @brief Print monitor for real-time state tracking
 */
class PrintMonitor {
public:
    PrintMonitor();
    ~PrintMonitor() = default;

    /**
     * @brief Start monitoring a print
     */
    void start_monitoring(const std::string& filename, const std::string& gcode_content);

    /**
     * @brief Stop monitoring
     */
    void stop_monitoring();

    /**
     * @brief Get real-time print state
     */
    PrintState get_current_state() const;

    /**
     * @brief Check for print issues
     */
    std::vector<std::string> check_for_issues() const;

    /**
     * @brief Get print progress
     */
    double get_progress() const;

private:
    std::thread monitoring_thread_;
    std::atomic<bool> monitoring_active_;
    PrintState current_state_;
    mutable std::mutex state_mutex_;

    void monitoring_loop();
    void update_state_from_file();
};

} // namespace recovery
} // namespace turbo_snail