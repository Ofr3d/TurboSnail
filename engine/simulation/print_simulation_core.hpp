/**
 * @file print_simulation_core.hpp
 * @brief Core print simulation system with physics engine
 * @author TurboSnail Production Team
 * @date September 2025
 */

#pragma once

#include <vector>
#include <string>
#include <memory>
#include <chrono>
#include <atomic>
#include <mutex>
#include <condition_variable>
#include <thread>
#include <functional>
#include <queue>

#include "../engine/geometry/geometry_types.hpp"
#include "../engine/config/printer_profile.hpp"
#include "../engine/config/print_config.hpp"
#include "../output/gcode_generator.hpp"

namespace turbo_snail {
namespace simulation {

/**
 * @brief Print simulation state
 */
enum class SimulationState {
    IDLE,
    LOADING,
    READY,
    PLAYING,
    PAUSED,
    SEEKING,
    COMPLETED,
    ERROR
};

/**
 * @brief Print head state and position
 */
struct PrintHeadState {
    geometry::Point3D position{0.0, 0.0, 0.0};
    geometry::Point3D target_position{0.0, 0.0, 0.0};
    double feed_rate = 0.0;
    double target_feed_rate = 0.0;
    bool is_extruding = false;
    bool is_traveling = false;
    double extrusion_amount = 0.0;
    double temperature = 0.0;
    double bed_temperature = 0.0;
    int current_tool = 0;

    // Motion dynamics
    double current_speed = 0.0;
    double acceleration = 0.0;
    double jerk = 0.0;

    // Status flags
    bool is_homing = false;
    bool is_heating = false;
    bool is_cooling = false;
    bool has_error = false;
    std::string error_message;
};

/**
 * @brief Material deposition information
 */
struct MaterialDeposition {
    geometry::Point3D start_position;
    geometry::Point3D end_position;
    double extrusion_amount = 0.0;
    double line_width = 0.0;
    double layer_height = 0.0;
    double speed = 0.0;
    double temperature = 0.0;
    int material_id = 0;
    std::string color;
    std::chrono::steady_clock::time_point timestamp;

    // Quality metrics
    double estimated_accuracy = 1.0;
    double adhesion_strength = 1.0;
    double cooling_factor = 1.0;
};

/**
 * @brief Layer simulation data
 */
struct LayerSimulation {
    size_t layer_index = 0;
    double layer_height = 0.0;
    double z_position = 0.0;
    std::chrono::steady_clock::time_point start_time;
    std::chrono::steady_clock::time_point end_time;
    double estimated_duration = 0.0;
    double actual_duration = 0.0;

    // Layer statistics
    double filament_used = 0.0;
    double distance_traveled = 0.0;
    size_t move_count = 0;
    size_t extrusion_moves = 0;
    size_t travel_moves = 0;
    size_t retractions = 0;

    // Layer content
    std::vector<MaterialDeposition> depositions;
    std::vector<geometry::Point3D> path_points;

    // Quality assessment
    double quality_score = 1.0;
    std::vector<std::string> warnings;
    std::vector<std::string> errors;

    // Temperature profile
    double min_temperature = 0.0;
    double max_temperature = 0.0;
    double avg_temperature = 0.0;
};

/**
 * @brief Simulation parameters
 */
struct SimulationParameters {
    // Time control
    double simulation_speed = 1.0;  // 1.0 = real-time
    double max_simulation_speed = 100.0;
    double min_simulation_speed = 0.1;

    // Physics settings
    bool enable_physics = true;
    double physics_timestep = 0.001;  // 1ms
    double max_acceleration = 1000.0;
    double max_jerk = 20.0;

    // Visualization settings
    bool show_print_head = true;
    bool show_extrusion_path = true;
    bool show_temperature_gradient = true;
    bool show_speed_indicators = true;
    bool show_collision_warnings = true;

    // Quality analysis
    bool enable_quality_analysis = true;
    bool enable_collision_detection = true;
    bool enable_failure_prediction = true;
    double quality_threshold = 0.8;

    // Performance settings
    bool enable_streaming = true;
    size_t max_layers_in_memory = 100;
    bool enable_gpu_acceleration = true;
};

/**
 * @brief Simulation statistics
 */
struct SimulationStatistics {
    // Time statistics
    double total_estimated_time = 0.0;
    double total_simulation_time = 0.0;
    double current_simulation_time = 0.0;
    double average_layer_time = 0.0;
    double fastest_layer_time = 0.0;
    double slowest_layer_time = 0.0;

    // Material statistics
    double total_filament_used = 0.0;
    double estimated_filament_used = 0.0;
    double material_efficiency = 1.0;

    // Quality statistics
    double overall_quality_score = 1.0;
    size_t warning_count = 0;
    size_t error_count = 0;
    size_t collision_count = 0;

    // Performance statistics
    double simulation_fps = 0.0;
    double physics_calculation_time = 0.0;
    double rendering_time = 0.0;
    size_t frames_rendered = 0;
};

/**
 * @brief Core print simulation engine
 *
 * This class provides a physics-based simulation of 3D printing process,
 * including print head movement, material deposition, collision detection,
 * and quality analysis.
 */
class PrintSimulationCore {
public:
    PrintSimulationCore();
    ~PrintSimulationCore();

    // Core simulation control
    bool initialize(const config::PrinterProfile& printer_profile,
                   const config::PrintConfig& print_config,
                   const SimulationParameters& params = SimulationParameters());

    bool load_gcode(const std::string& gcode);
    bool load_from_contours(const std::vector<geometry::Polygons>& layer_contours,
                           const std::vector<double>& layer_heights,
                           const output::GCodeSettings& gcode_settings);

    void start_simulation();
    void pause_simulation();
    void resume_simulation();
    void stop_simulation();
    void reset_simulation();

    // Time control
    void set_simulation_speed(double speed);
    void seek_to_time(double target_time);
    void seek_to_layer(size_t layer_index);

    // State queries
    SimulationState get_state() const;
    size_t get_current_layer() const;
    double get_current_time() const;
    const PrintHeadState& get_print_head_state() const;
    const LayerSimulation& get_current_layer_data() const;
    const SimulationStatistics& get_statistics() const;

    // Layer access
    size_t get_total_layers() const;
    const LayerSimulation& get_layer_data(size_t layer_index) const;

    // Configuration
    void set_printer_profile(const config::PrinterProfile& profile);
    void set_print_config(const config::PrintConfig& config);
    void set_simulation_parameters(const SimulationParameters& params);

    // Callbacks
    void set_progress_callback(std::function<void(double)> callback);
    void set_state_change_callback(std::function<void(SimulationState)> callback);
    void set_layer_complete_callback(std::function<void(const LayerSimulation&)> callback);
    void set_error_callback(std::function<void(const std::string&)> callback);

    // Quality analysis
    struct QualityIssue {
        enum class Severity { LOW, MEDIUM, HIGH, CRITICAL };
        Severity severity;
        std::string description;
        size_t layer_index;
        geometry::Point3D position;
        std::string suggestion;
    };

    std::vector<QualityIssue> get_quality_issues() const;
    double calculate_quality_score() const;

    // Collision detection
    struct CollisionInfo {
        geometry::Point3D position;
        double time;
        size_t layer_index;
        std::string description;
        std::string prevention_suggestion;
    };

    std::vector<CollisionInfo> get_collisions() const;
    bool has_collisions() const;

    // Failure prediction
    struct FailurePrediction {
        enum class FailureType { LAYER_SEPARATION, WARPING, STRINGING, UNDER_EXTRUSION, OVER_EXTRUSION };
        FailureType type;
        double probability;
        size_t layer_index;
        geometry::Point3D position;
        std::string description;
        std::string mitigation_strategy;
    };

    std::vector<FailurePrediction> get_failure_predictions() const;
    double get_failure_probability() const;

private:
    // Simulation state
    std::atomic<SimulationState> state_{SimulationState::IDLE};
    mutable std::mutex state_mutex_;

    // Configuration
    config::PrinterProfile printer_profile_;
    config::PrintConfig print_config_;
    SimulationParameters params_;

    // Simulation data
    std::vector<LayerSimulation> layers_;
    std::vector<std::string> gcode_lines_;
    PrintHeadState current_head_state_;
    size_t current_layer_index_ = 0;
    size_t current_gcode_line_ = 0;
    double current_simulation_time_ = 0.0;

    // Quality and collision data
    std::vector<QualityIssue> quality_issues_;
    std::vector<CollisionInfo> collisions_;
    std::vector<FailurePrediction> failure_predictions_;

    // Statistics
    SimulationStatistics stats_;

    // Threading
    std::thread simulation_thread_;
    std::atomic<bool> should_stop_{false};
    std::mutex simulation_mutex_;
    std::condition_variable simulation_cv_;

    // Callbacks
    std::function<void(double)> progress_callback_;
    std::function<void(SimulationState)> state_change_callback_;
    std::function<void(const LayerSimulation&)> layer_complete_callback_;
    std::function<void(const std::string&)> error_callback_;

    // Physics simulation
    void simulation_loop();
    void update_physics(double dt);
    void update_print_head(double dt);
    void process_gcode_line(const std::string& line);
    void simulate_layer_movement(const LayerSimulation& layer);

    // Quality analysis
    void analyze_quality();
    void detect_collisions();
    void predict_failures();
    void update_quality_score();

    // Time calculation
    double calculate_layer_time(const LayerSimulation& layer) const;
    double calculate_move_time(const geometry::Point3D& from,
                              const geometry::Point3D& to,
                              double feed_rate) const;

    // Material deposition
    void simulate_extrusion(const geometry::Point3D& from,
                          const geometry::Point3D& to,
                          double extrusion_amount,
                          double line_width,
                          double layer_height);

    // Helper methods
    geometry::Point3D parse_gcode_position(const std::string& line) const;
    double parse_gcode_feedrate(const std::string& line) const;
    bool is_extrusion_move(const std::string& line) const;
    bool is_travel_move(const std::string& line) const;

    void update_progress(double progress);
    void change_state(SimulationState new_state);
    void report_error(const std::string& error);

    // Validation
    bool validate_gcode(const std::string& gcode, std::string& error) const;
    bool validate_printer_config(const config::PrinterProfile& profile, std::string& error) const;

    // Cleanup
    void cleanup();
};

} // namespace simulation
} // namespace turbo_snail