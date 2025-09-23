/**
 * @file print_simulation_core.cpp
 * @brief Implementation of print simulation core
 * @author TurboSnail Production Team
 * @date September 2025
 */

#include "print_simulation_core.hpp"
#include <sstream>
#include <algorithm>
#include <cmath>
#include <thread>
#include <chrono>

namespace turbo_snail {
namespace simulation {

PrintSimulationCore::PrintSimulationCore() {
    state_.store(SimulationState::IDLE);
}

PrintSimulationCore::~PrintSimulationCore() {
    cleanup();
}

bool PrintSimulationCore::initialize(const config::PrinterProfile& printer_profile,
                                     const config::PrintConfig& print_config,
                                     const SimulationParameters& params) {
    std::lock_guard<std::mutex> lock(state_mutex_);

    // Validate printer configuration
    std::string error;
    if (!validate_printer_config(printer_profile, error)) {
        report_error("Invalid printer configuration: " + error);
        return false;
    }

    printer_profile_ = printer_profile;
    print_config_ = print_config;
    params_ = params;

    // Initialize print head state
    current_head_state_ = PrintHeadState{};
    current_head_state_.temperature = printer_profile.nozzle_temperature_range.first;
    current_head_state_.bed_temperature = printer_profile.bed_temperature_range.first;
    current_head_state_.position = {0.0, 0.0, 0.0};

    // Reset simulation data
    layers_.clear();
    gcode_lines_.clear();
    quality_issues_.clear();
    collisions_.clear();
    failure_predictions_.clear();

    // Reset statistics
    stats_ = SimulationStatistics{};

    change_state(SimulationState::READY);
    return true;
}

bool PrintSimulationCore::load_gcode(const std::string& gcode) {
    std::lock_guard<std::mutex> lock(state_mutex_);

    if (state_ != SimulationState::READY && state_ != SimulationState::IDLE) {
        report_error("Cannot load G-code while simulation is running");
        return false;
    }

    // Validate G-code
    std::string error;
    if (!validate_gcode(gcode, error)) {
        report_error("Invalid G-code: " + error);
        return false;
    }

    change_state(SimulationState::LOADING);

    try {
        // Parse G-code lines
        std::istringstream stream(gcode);
        std::string line;
        gcode_lines_.clear();

        while (std::getline(stream, line)) {
            // Trim whitespace and comments
            line.erase(0, line.find_first_not_of(" \t"));
            if (!line.empty() && line[0] != ';') {
                gcode_lines_.push_back(line);
            }
        }

        // Process G-code into layers
        process_gcode_to_layers();

        change_state(SimulationState::READY);
        return true;

    } catch (const std::exception& e) {
        report_error("Error processing G-code: " + std::string(e.what()));
        change_state(SimulationState::ERROR);
        return false;
    }
}

bool PrintSimulationCore::load_from_contours(const std::vector<geometry::Polygons>& layer_contours,
                                           const std::vector<double>& layer_heights,
                                           const output::GCodeSettings& gcode_settings) {
    std::lock_guard<std::mutex> lock(state_mutex_);

    if (state_ != SimulationState::READY && state_ != SimulationState::IDLE) {
        report_error("Cannot load contours while simulation is running");
        return false;
    }

    change_state(SimulationState::LOADING);

    try {
        // Generate G-code from contours
        output::GCodeGenerator gcode_gen;
        auto result = gcode_gen.generate_gcode(layer_contours, layer_heights, gcode_settings);

        if (!result.success) {
            report_error("G-code generation failed: " + result.error_message);
            change_state(SimulationState::ERROR);
            return false;
        }

        // Load generated G-code
        return load_gcode(result.gcode);

    } catch (const std::exception& e) {
        report_error("Error generating G-code from contours: " + std::string(e.what()));
        change_state(SimulationState::ERROR);
        return false;
    }
}

void PrintSimulationCore::start_simulation() {
    std::lock_guard<std::mutex> lock(state_mutex_);

    if (state_ != SimulationState::READY) {
        report_error("Simulation must be in READY state to start");
        return;
    }

    if (layers_.empty()) {
        report_error("No simulation data loaded");
        return;
    }

    should_stop_.store(false);
    change_state(SimulationState::PLAYING);

    // Start simulation thread
    simulation_thread_ = std::thread(&PrintSimulationCore::simulation_loop, this);
}

void PrintSimulationCore::pause_simulation() {
    std::lock_guard<std::mutex> lock(state_mutex_);

    if (state_ == SimulationState::PLAYING) {
        change_state(SimulationState::PAUSED);
        simulation_cv_.notify_all();
    }
}

void PrintSimulationCore::resume_simulation() {
    std::lock_guard<std::mutex> lock(state_mutex_);

    if (state_ == SimulationState::PAUSED) {
        change_state(SimulationState::PLAYING);
        simulation_cv_.notify_all();
    }
}

void PrintSimulationCore::stop_simulation() {
    should_stop_.store(true);
    simulation_cv_.notify_all();

    if (simulation_thread_.joinable()) {
        simulation_thread_.join();
    }

    change_state(SimulationState::READY);
}

void PrintSimulationCore::reset_simulation() {
    std::lock_guard<std::mutex> lock(state_mutex_);

    stop_simulation();

    // Reset simulation state
    current_layer_index_ = 0;
    current_gcode_line_ = 0;
    current_simulation_time_ = 0.0;
    current_head_state_ = PrintHeadState{};
    current_head_state_.temperature = printer_profile_.nozzle_temperature_range.first;
    current_head_state_.bed_temperature = printer_profile_.bed_temperature_range.first;

    // Reset statistics
    stats_ = SimulationStatistics{};

    // Clear quality issues and collisions
    quality_issues_.clear();
    collisions_.clear();
    failure_predictions_.clear();

    change_state(SimulationState::READY);
}

void PrintSimulationCore::set_simulation_speed(double speed) {
    std::lock_guard<std::mutex> lock(state_mutex_);
    params_.simulation_speed = std::clamp(speed, params_.min_simulation_speed, params_.max_simulation_speed);
}

void PrintSimulationCore::seek_to_time(double target_time) {
    std::lock_guard<std::mutex> lock(state_mutex_);

    if (state_ == SimulationState::PLAYING || state_ == SimulationState::PAUSED) {
        // Find the layer at the target time
        double accumulated_time = 0.0;
        for (size_t i = 0; i < layers_.size(); ++i) {
            if (accumulated_time + layers_[i].estimated_duration >= target_time) {
                current_layer_index_ = i;
                current_simulation_time_ = target_time;
                break;
            }
            accumulated_time += layers_[i].estimated_duration;
        }
    }
}

void PrintSimulationCore::seek_to_layer(size_t layer_index) {
    std::lock_guard<std::mutex> lock(state_mutex_);

    if (layer_index < layers_.size()) {
        current_layer_index_ = layer_index;

        // Calculate simulation time at this layer
        current_simulation_time_ = 0.0;
        for (size_t i = 0; i < layer_index; ++i) {
            current_simulation_time_ += layers_[i].estimated_duration;
        }
    }
}

// State query methods
SimulationState PrintSimulationCore::get_state() const {
    return state_.load();
}

size_t PrintSimulationCore::get_current_layer() const {
    return current_layer_index_;
}

double PrintSimulationCore::get_current_time() const {
    return current_simulation_time_;
}

const PrintHeadState& PrintSimulationCore::get_print_head_state() const {
    return current_head_state_;
}

const LayerSimulation& PrintSimulationCore::get_current_layer_data() const {
    if (current_layer_index_ < layers_.size()) {
        return layers_[current_layer_index_];
    }
    static LayerSimulation empty_layer;
    return empty_layer;
}

const SimulationStatistics& PrintSimulationCore::get_statistics() const {
    return stats_;
}

size_t PrintSimulationCore::get_total_layers() const {
    return layers_.size();
}

const LayerSimulation& PrintSimulationCore::get_layer_data(size_t layer_index) const {
    if (layer_index < layers_.size()) {
        return layers_[layer_index];
    }
    static LayerSimulation empty_layer;
    return empty_layer;
}

// Configuration methods
void PrintSimulationCore::set_printer_profile(const config::PrinterProfile& profile) {
    std::lock_guard<std::mutex> lock(state_mutex_);
    printer_profile_ = profile;
}

void PrintSimulationCore::set_print_config(const config::PrintConfig& config) {
    std::lock_guard<std::mutex> lock(state_mutex_);
    print_config_ = config;
}

void PrintSimulationCore::set_simulation_parameters(const SimulationParameters& params) {
    std::lock_guard<std::mutex> lock(state_mutex_);
    params_ = params;
}

// Callback methods
void PrintSimulationCore::set_progress_callback(std::function<void(double)> callback) {
    progress_callback_ = callback;
}

void PrintSimulationCore::set_state_change_callback(std::function<void(SimulationState)> callback) {
    state_change_callback_ = callback;
}

void PrintSimulationCore::set_layer_complete_callback(std::function<void(const LayerSimulation&)> callback) {
    layer_complete_callback_ = callback;
}

void PrintSimulationCore::set_error_callback(std::function<void(const std::string&)> callback) {
    error_callback_ = callback;
}

// Quality analysis methods
std::vector<PrintSimulationCore::QualityIssue> PrintSimulationCore::get_quality_issues() const {
    return quality_issues_;
}

double PrintSimulationCore::calculate_quality_score() const {
    if (quality_issues_.empty()) {
        return 1.0;
    }

    double total_penalty = 0.0;
    for (const auto& issue : quality_issues_) {
        switch (issue.severity) {
            case QualityIssue::Severity::LOW:
                total_penalty += 0.1;
                break;
            case QualityIssue::Severity::MEDIUM:
                total_penalty += 0.3;
                break;
            case QualityIssue::Severity::HIGH:
                total_penalty += 0.6;
                break;
            case QualityIssue::Severity::CRITICAL:
                total_penalty += 1.0;
                break;
        }
    }

    return std::max(0.0, 1.0 - total_penalty / quality_issues_.size());
}

// Collision detection methods
std::vector<PrintSimulationCore::CollisionInfo> PrintSimulationCore::get_collisions() const {
    return collisions_;
}

bool PrintSimulationCore::has_collisions() const {
    return !collisions_.empty();
}

// Failure prediction methods
std::vector<PrintSimulationCore::FailurePrediction> PrintSimulationCore::get_failure_predictions() const {
    return failure_predictions_;
}

double PrintSimulationCore::get_failure_probability() const {
    if (failure_predictions_.empty()) {
        return 0.0;
    }

    double total_probability = 0.0;
    for (const auto& prediction : failure_predictions_) {
        total_probability += prediction.probability;
    }

    return std::min(1.0, total_probability / failure_predictions_.size());
}

// Private implementation methods
void PrintSimulationCore::simulation_loop() {
    auto last_time = std::chrono::steady_clock::now();

    while (!should_stop_.load()) {
        // Handle paused state
        if (state_ == SimulationState::PAUSED) {
            std::unique_lock<std::mutex> lock(simulation_mutex_);
            simulation_cv_.wait(lock, [this] {
                return state_ != SimulationState::PAUSED || should_stop_.load();
            });
            continue;
        }

        if (state_ != SimulationState::PLAYING) {
            break;
        }

        // Calculate time delta
        auto current_time = std::chrono::steady_clock::now();
        double real_dt = std::chrono::duration<double>(current_time - last_time).count();
        last_time = current_time;

        // Apply simulation speed
        double sim_dt = real_dt * params_.simulation_speed;

        // Update physics
        if (params_.enable_physics) {
            update_physics(sim_dt);
        }

        // Process current layer
        if (current_layer_index_ < layers_.size()) {
            auto& layer = layers_[current_layer_index_];

            // Simulate layer movement
            simulate_layer_movement(layer);

            // Check if layer is complete
            if (current_simulation_time_ >= layer.start_time.time_since_epoch().count() / 1000.0 + layer.estimated_duration) {
                layer.actual_duration = current_simulation_time_ - (layer.start_time.time_since_epoch().count() / 1000.0);

                // Trigger callback
                if (layer_complete_callback_) {
                    layer_complete_callback_(layer);
                }

                // Move to next layer
                current_layer_index_++;
                if (current_layer_index_ >= layers_.size()) {
                    change_state(SimulationState::COMPLETED);
                    break;
                }
            }
        }

        // Update progress
        double progress = layers_.empty() ? 0.0 : static_cast<double>(current_layer_index_) / layers_.size();
        update_progress(progress);

        // Update statistics
        stats_.current_simulation_time = current_simulation_time_;
        stats_.frames_rendered++;

        // Sleep to maintain frame rate
        std::this_thread::sleep_for(std::chrono::milliseconds(16)); // ~60 FPS
    }
}

void PrintSimulationCore::update_physics(double dt) {
    // Update print head physics
    update_print_head(dt);

    // Update material deposition physics
    if (params_.enable_quality_analysis) {
        analyze_quality();
    }

    // Check for collisions
    if (params_.enable_collision_detection) {
        detect_collisions();
    }

    // Predict failures
    if (params_.enable_failure_prediction) {
        predict_failures();
    }
}

void PrintSimulationCore::update_print_head(double dt) {
    // Simple physics simulation for print head movement
    auto& head = current_head_state_;

    // Calculate distance to target
    double dx = head.target_position.x - head.position.x;
    double dy = head.target_position.y - head.position.y;
    double dz = head.target_position.z - head.position.z;
    double distance = std::sqrt(dx*dx + dy*dy + dz*dz);

    if (distance > 0.001) {
        // Calculate direction
        geometry::Point3D direction{dx/distance, dy/distance, dz/distance};

        // Update speed with acceleration limits
        double speed_change = head.acceleration * dt;
        double target_speed = std::min(head.target_feed_rate, params_.max_acceleration * dt);

        if (head.current_speed < target_speed) {
            head.current_speed = std::min(head.current_speed + speed_change, target_speed);
        } else {
            head.current_speed = std::max(head.current_speed - speed_change, target_speed);
        }

        // Update position
        double move_distance = head.current_speed * dt;
        if (move_distance > distance) {
            head.position = head.target_position;
            head.current_speed = 0.0;
        } else {
            head.position.x += direction.x * move_distance;
            head.position.y += direction.y * move_distance;
            head.position.z += direction.z * move_distance;
        }
    } else {
        head.current_speed = 0.0;
    }

    // Update temperature (simple thermal model)
    if (head.is_heating && head.temperature < head.target_feed_rate) {
        head.temperature += 10.0 * dt; // 10°C/s heating rate
    } else if (head.is_cooling && head.temperature > head.target_feed_rate) {
        head.temperature -= 5.0 * dt; // 5°C/s cooling rate
    }
}

void PrintSimulationCore::simulate_layer_movement(const LayerSimulation& layer) {
    // Simulate the movement patterns for the current layer
    // This would involve processing the G-code commands for the layer
    // and updating the print head position accordingly

    if (!layer.path_points.empty()) {
        // Find the next target position based on simulation time
        double layer_time = current_simulation_time_ - (layer.start_time.time_since_epoch().count() / 1000.0);
        double layer_progress = layer.estimated_duration > 0 ? layer_time / layer.estimated_duration : 0.0;

        size_t target_point_index = static_cast<size_t>(layer_progress * layer.path_points.size());
        target_point_index = std::min(target_point_index, layer.path_points.size() - 1);

        if (target_point_index < layer.path_points.size()) {
            current_head_state_.target_position = layer.path_points[target_point_index];
        }
    }
}

void PrintSimulationCore::analyze_quality() {
    // Analyze current layer quality
    if (current_layer_index_ < layers_.size()) {
        auto& layer = layers_[current_layer_index_];

        // Check for quality issues
        if (layer.avg_temperature < print_config_.nozzle_temperature - 10) {
            QualityIssue issue;
            issue.severity = QualityIssue::Severity::MEDIUM;
            issue.description = "Low temperature detected - may affect layer adhesion";
            issue.layer_index = current_layer_index_;
            issue.position = current_head_state_.position;
            issue.suggestion = "Increase nozzle temperature or reduce print speed";
            quality_issues_.push_back(issue);
        }

        // Check for speed variations
        if (current_head_state_.current_speed > print_config_.print_speed * 1.5) {
            QualityIssue issue;
            issue.severity = QualityIssue::Severity::LOW;
            issue.description = "High speed detected - may affect print quality";
            issue.layer_index = current_layer_index_;
            issue.position = current_head_state_.position;
            issue.suggestion = "Reduce print speed for better quality";
            quality_issues_.push_back(issue);
        }

        // Update layer quality score
        layer.quality_score = calculate_quality_score();
    }
}

void PrintSimulationCore::detect_collisions() {
    // Simple collision detection based on print head position
    auto& head = current_head_state_;

    // Check if print head is within build volume
    if (head.position.x < 0 || head.position.x > printer_profile_.build_volume_x ||
        head.position.y < 0 || head.position.y > printer_profile_.build_volume_y ||
        head.position.z < 0 || head.position.z > printer_profile_.build_volume_z) {

        CollisionInfo collision;
        collision.position = head.position;
        collision.time = current_simulation_time_;
        collision.layer_index = current_layer_index_;
        collision.description = "Print head outside build volume";
        collision.prevention_suggestion = "Check G-code for movement commands outside build area";
        collisions_.push_back(collision);
    }
}

void PrintSimulationCore::predict_failures() {
    // Predict potential print failures
    if (current_layer_index_ < layers_.size()) {
        auto& layer = layers_[current_layer_index_];

        // Check for under-extrusion
        if (layer.filament_used < layer.estimated_duration * 0.5) {
            FailurePrediction prediction;
            prediction.type = FailurePrediction::FailureType::UNDER_EXTRUSION;
            prediction.probability = 0.7;
            prediction.layer_index = current_layer_index_;
            prediction.position = current_head_state_.position;
            prediction.description = "Low filament usage detected - potential under-extrusion";
            prediction.mitigation_strategy = "Check extruder calibration and filament feed";
            failure_predictions_.push_back(prediction);
        }

        // Check for layer separation risk
        if (layer.avg_temperature < print_config_.bed_temperature - 5) {
            FailurePrediction prediction;
            prediction.type = FailurePrediction::FailureType::LAYER_SEPARATION;
            prediction.probability = 0.6;
            prediction.layer_index = current_layer_index_;
            prediction.position = current_head_state_.position;
            prediction.description = "Low bed temperature - risk of layer separation";
            prediction.mitigation_strategy = "Increase bed temperature or use adhesion promoter";
            failure_predictions_.push_back(prediction);
        }
    }
}

void PrintSimulationCore::process_gcode_to_layers() {
    // Process G-code lines into layer structure
    layers_.clear();
    LayerSimulation current_layer;
    current_layer.layer_index = 0;
    current_layer.start_time = std::chrono::steady_clock::now();

    for (const auto& line : gcode_lines_) {
        // Check for layer change (G1 Z move)
        if (line.find("G1") != std::string::npos && line.find('Z') != std::string::npos) {
            if (current_layer.move_count > 0) {
                layers_.push_back(current_layer);
            }

            current_layer = LayerSimulation{};
            current_layer.layer_index = layers_.size();
            current_layer.start_time = std::chrono::steady_clock::now();

            // Parse layer height
            auto z_pos = parse_gcode_position(line);
            current_layer.z_position = z_pos.z;
            current_layer.layer_height = current_layer.z_position - (layers_.empty() ? 0.0 : layers_.back().z_position);
        }

        // Process movement commands
        if (line.find("G1") != std::string::npos) {
            auto pos = parse_gcode_position(line);
            double feed_rate = parse_gcode_feedrate(line);

            current_layer.path_points.push_back(pos);
            current_layer.distance_traveled += calculate_move_time(current_head_state_.position, pos, feed_rate);
            current_layer.move_count++;

            if (is_extrusion_move(line)) {
                current_layer.extrusion_moves++;
            } else {
                current_layer.travel_moves++;
            }

            current_head_state_.position = pos;
        }
    }

    // Add final layer
    if (current_layer.move_count > 0) {
        layers_.push_back(current_layer);
    }

    // Estimate layer times
    for (auto& layer : layers_) {
        layer.estimated_duration = calculate_layer_time(layer);
        layer.end_time = layer.start_time + std::chrono::milliseconds(static_cast<int>(layer.estimated_duration * 1000));
    }
}

// Helper methods
double PrintSimulationCore::calculate_layer_time(const LayerSimulation& layer) const {
    // Simple time calculation based on distance and speed
    if (layer.distance_traveled == 0) {
        return 0.0;
    }

    return layer.distance_traveled / print_config_.print_speed;
}

double PrintSimulationCore::calculate_move_time(const geometry::Point3D& from,
                                               const geometry::Point3D& to,
                                               double feed_rate) const {
    double distance = std::sqrt(
        std::pow(to.x - from.x, 2) +
        std::pow(to.y - from.y, 2) +
        std::pow(to.z - from.z, 2)
    );

    return feed_rate > 0 ? distance / feed_rate : 0.0;
}

geometry::Point3D PrintSimulationCore::parse_gcode_position(const std::string& line) const {
    geometry::Point3D pos = current_head_state_.position;

    size_t x_pos = line.find('X');
    size_t y_pos = line.find('Y');
    size_t z_pos = line.find('Z');

    if (x_pos != std::string::npos) {
        pos.x = std::stod(line.substr(x_pos + 1));
    }
    if (y_pos != std::string::npos) {
        pos.y = std::stod(line.substr(y_pos + 1));
    }
    if (z_pos != std::string::npos) {
        pos.z = std::stod(line.substr(z_pos + 1));
    }

    return pos;
}

double PrintSimulationCore::parse_gcode_feedrate(const std::string& line) const {
    size_t f_pos = line.find('F');
    if (f_pos != std::string::npos) {
        return std::stod(line.substr(f_pos + 1)) / 60.0; // Convert mm/min to mm/s
    }
    return current_head_state_.feed_rate;
}

bool PrintSimulationCore::is_extrusion_move(const std::string& line) const {
    return line.find('E') != std::string::npos;
}

bool PrintSimulationCore::is_travel_move(const std::string& line) const {
    return line.find("G1") != std::string::npos && line.find('E') == std::string::npos;
}

void PrintSimulationCore::update_progress(double progress) {
    if (progress_callback_) {
        progress_callback_(progress);
    }
}

void PrintSimulationCore::change_state(SimulationState new_state) {
    SimulationState old_state = state_.exchange(new_state);
    if (old_state != new_state && state_change_callback_) {
        state_change_callback_(new_state);
    }
}

void PrintSimulationCore::report_error(const std::string& error) {
    if (error_callback_) {
        error_callback_(error);
    }
}

bool PrintSimulationCore::validate_gcode(const std::string& gcode, std::string& error) const {
    // Basic G-code validation
    if (gcode.empty()) {
        error = "G-code is empty";
        return false;
    }

    // Check for required commands
    if (gcode.find("G28") == std::string::npos) {
        error = "G-code missing homing command (G28)";
        return false;
    }

    return true;
}

bool PrintSimulationCore::validate_printer_config(const config::PrinterProfile& profile, std::string& error) const {
    if (profile.build_volume_x <= 0 || profile.build_volume_y <= 0 || profile.build_volume_z <= 0) {
        error = "Invalid build volume dimensions";
        return false;
    }

    if (profile.nozzle_diameter <= 0) {
        error = "Invalid nozzle diameter";
        return false;
    }

    return true;
}

void PrintSimulationCore::cleanup() {
    should_stop_.store(true);
    simulation_cv_.notify_all();

    if (simulation_thread_.joinable()) {
        simulation_thread_.join();
    }
}

} // namespace simulation
} // namespace turbo_snail