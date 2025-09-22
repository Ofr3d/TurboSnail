/**
 * @file motion_planning_optimizer.cpp
 * @brief Implementation of advanced motion planning with industrial-grade optimization
 */

#include "motion_planning_optimizer.hpp"
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <cmath>
#include <numeric>

namespace turbo_snail {
namespace optimization {

// =================================================================
// MOTION PLANNING OPTIMIZER IMPLEMENTATION
// =================================================================

MotionPlanningOptimizer::MotionPlanningOptimizer(const MotionControlParams& params)
    : params_(params) {
}

std::string MotionPlanningOptimizer::optimize_motion(const std::string& gcode) {
    std::cout << "🚀 Starting advanced motion planning optimization..." << std::endl;

    auto start_time = std::chrono::high_resolution_clock::now();

    // Parse G-code into structured commands
    std::vector<GCommand> commands = parse_gcode_to_commands(gcode);
    std::cout << "  📝 Parsed " << commands.size() << " G-code commands" << std::endl;

    // Apply optimization stages
    if (params_.enable_pressure_advance) {
        commands = apply_pressure_advance_to_commands(commands);
        std::cout << "  ⚡ Applied pressure advance compensation" << std::endl;
    }

    if (params_.enable_coasting || params_.enable_wiping) {
        commands = apply_coasting(commands);
        commands = apply_wiping(commands);
        std::cout << "  🌊 Applied coasting and wiping optimization" << std::endl;
    }

    if (params_.enable_z_hop) {
        commands = optimize_z_hops_for_commands(commands);
        std::cout << "  🛸 Optimized Z-hop movements" << std::endl;
    }

    if (params_.enable_linear_advance) {
        commands = apply_linear_advance_to_commands(commands);
        std::cout << "  📈 Applied linear advance compensation" << std::endl;
    }

    // Apply jerk and acceleration optimization
    commands = optimize_command_sequence(commands);
    std::cout << "  ⚙️  Optimized jerk and acceleration profiles" << std::endl;

    // Apply corner speed optimization
    commands = apply_corner_slowdown(commands);
    std::cout << "  📐 Optimized corner speeds" << std::endl;

    // Generate optimized G-code
    std::string optimized_gcode = generate_smoothed_gcode(commands);

    auto end_time = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration<double>(end_time - start_time).count();

    std::cout << "✅ Motion planning optimization completed in " << std::fixed
              << std::setprecision(2) << duration << " seconds" << std::endl;

    return optimized_gcode;
}

std::vector<MotionPlanningOptimizer::GCommand>
MotionPlanningOptimizer::parse_gcode_to_commands(const std::string& gcode) {
    std::vector<GCommand> commands;
    std::istringstream stream(gcode);
    std::string line;
    size_t line_number = 0;

    geometry::Point3D current_pos(0, 0, 0);
    double current_feed_rate = 0;
    double current_extrusion = 0;

    while (std::getline(stream, line)) {
        line_number++;

        // Skip empty lines and comments
        if (line.empty() || line[0] == ';') {
            continue;
        }

        GCommand cmd;
        cmd.original = line;
        cmd.line_number = line_number;
        cmd.position = current_pos;
        cmd.feed_rate = current_feed_rate;
        cmd.extrusion = current_extrusion;

        // Parse G-code command
        std::istringstream line_stream(line);
        std::string cmd_type;
        line_stream >> cmd_type;

        if (cmd_type == "G1" || cmd_type == "G0") {
            cmd.is_g1 = true;

            double x = current_pos.x, y = current_pos.y, z = current_pos.z;
            double e = current_extrusion;
            double f = current_feed_rate;

            char coord;
            while (line_stream >> coord) {
                if (coord == 'X') line_stream >> x;
                else if (coord == 'Y') line_stream >> y;
                else if (coord == 'Z') line_stream >> z;
                else if (coord == 'E') line_stream >> e;
                else if (coord == 'F') line_stream >> f;
            }

            cmd.position = geometry::Point3D(x, y, z);
            cmd.feed_rate = f;

            // Determine if this is an extrusion move
            double extrusion_delta = e - current_extrusion;
            cmd.is_extruding = (extrusion_delta > 0.001) && (cmd_type == "G1");
            cmd.is_travel = !cmd.is_extruding;

            current_pos = cmd.position;
            current_feed_rate = f;
            current_extrusion = e;
        }

        commands.push_back(cmd);
    }

    return commands;
}

std::vector<MotionPlanningOptimizer::GCommand>
MotionPlanningOptimizer::optimize_command_sequence(const std::vector<GCommand>& commands) {
    if (commands.size() < 2) return commands;

    std::vector<GCommand> optimized = commands;
    JerkController jerk_controller(params_);

    for (size_t i = 0; i < optimized.size() - 1; ++i) {
        GCommand& current = optimized[i];
        GCommand& next = optimized[i + 1];

        if (!current.is_g1 || !next.is_g1) continue;

        // Calculate distance between commands
        double distance = calculate_distance(current.position, next.position);

        // Calculate optimal speed considering jerk and acceleration limits
        double optimal_speed = jerk_controller.calculate_optimal_speed(
            current.feed_rate, next.feed_rate, distance);

        // Apply speed optimization
        if (optimal_speed < next.feed_rate) {
            next.feed_rate = optimal_speed;
            stats_.jerk_optimized_moves++;
        }

        // Calculate and apply acceleration profile
        MotionProfile profile = calculate_motion_profile(current, next);
        if (profile.acceleration < params_.max_acceleration_x) {
            // We can accelerate more aggressively
            double acceleration_factor = params_.max_acceleration_x / profile.acceleration;
            double adjusted_speed = std::min(next.feed_rate * acceleration_factor,
                                           params_.max_acceleration_x);

            if (adjusted_speed > next.feed_rate) {
                next.feed_rate = adjusted_speed;
                stats_.acceleration_optimized_moves++;
            }
        }
    }

    return optimized;
}

MotionPlanningOptimizer::MotionProfile
MotionPlanningOptimizer::calculate_motion_profile(const GCommand& cmd, const GCommand& next_cmd) {
    MotionProfile profile;

    if (!cmd.is_g1 || !next_cmd.is_g1) {
        return profile;
    }

    double distance = calculate_distance(cmd.position, next_cmd.position);
    double speed_change = next_cmd.feed_rate - cmd.feed_rate;

    profile.start_speed = cmd.feed_rate;
    profile.end_speed = next_cmd.feed_rate;
    profile.max_speed = std::max(cmd.feed_rate, next_cmd.feed_rate);
    profile.acceleration = speed_change / (distance / ((cmd.feed_rate + next_cmd.feed_rate) / 2.0));
    profile.jerk = profile.acceleration / 0.1; // Assume 0.1s time step for jerk calculation

    return profile;
}

std::vector<MotionPlanningOptimizer::GCommand>
MotionPlanningOptimizer::apply_corner_slowdown(const std::vector<GCommand>& commands) {
    if (commands.size() < 3) return commands;

    CornerOptimizer corner_optimizer(params_);
    return corner_optimizer.optimize_corners(commands);
}

std::vector<MotionPlanningOptimizer::GCommand>
MotionPlanningOptimizer::apply_pressure_advance_to_commands(const std::vector<GCommand>& commands) {
    PressureAdvanceCompensator compensator(params_);
    std::vector<GCommand> optimized = commands;

    for (size_t i = 1; i < optimized.size(); ++i) {
        GCommand& current = optimized[i];
        const GCommand& prev = optimized[i - 1];

        if (!current.is_g1 || !current.is_extruding) continue;

        double distance = calculate_distance(prev.position, current.position);
        double base_extrusion = current.extrusion - prev.extrusion;

        // Apply pressure advance compensation
        double compensated_extrusion = compensator.apply_pressure_advance(
            base_extrusion, distance, current.feed_rate);

        if (std::abs(compensated_extrusion - base_extrusion) > 0.001) {
            current.extrusion = prev.extrusion + compensated_extrusion;
            stats_.pressure_advance_moves++;
        }
    }

    return optimized;
}

std::vector<MotionPlanningOptimizer::GCommand>
MotionPlanningOptimizer::optimize_z_hops_for_commands(const std::vector<GCommand>& commands) {
    ZHopOptimizer z_hop_optimizer(params_);
    return z_hop_optimizer.optimize_z_hops(commands);
}

std::vector<MotionPlanningOptimizer::GCommand>
MotionPlanningOptimizer::apply_coasting(const std::vector<GCommand>& commands) {
    CoastingWipingOptimizer coasting_optimizer(params_);
    return coasting_optimizer.apply_coasting(commands);
}

std::vector<MotionPlanningOptimizer::GCommand>
MotionPlanningOptimizer::apply_wiping(const std::vector<GCommand>& commands) {
    CoastingWipingOptimizer wiping_optimizer(params_);
    return wiping_optimizer.apply_wiping(commands);
}

std::vector<MotionPlanningOptimizer::GCommand>
MotionPlanningOptimizer::apply_linear_advance_to_commands(const std::vector<GCommand>& commands) {
    LinearAdvanceOptimizer linear_advance_optimizer(params_);
    return linear_advance_optimizer.apply_linear_advance(commands);
}

std::string MotionPlanningOptimizer::generate_smoothed_gcode(const std::vector<GCommand>& commands) {
    std::stringstream result;
    geometry::Point3D last_pos(0, 0, 0);
    double last_e = 0;
    double last_f = 0;

    for (const auto& cmd : commands) {
        if (!cmd.is_g1) {
            // Keep original non-G1 commands
            result << cmd.original << "\n";
            continue;
        }

        std::stringstream gcode_cmd;
        gcode_cmd << "G1";

        // Add coordinates if they changed
        if (std::abs(cmd.position.x - last_pos.x) > 0.001) {
            gcode_cmd << " X" << std::fixed << std::setprecision(3) << cmd.position.x;
        }
        if (std::abs(cmd.position.y - last_pos.y) > 0.001) {
            gcode_cmd << " Y" << std::fixed << std::setprecision(3) << cmd.position.y;
        }
        if (std::abs(cmd.position.z - last_pos.z) > 0.001) {
            gcode_cmd << " Z" << std::fixed << std::setprecision(3) << cmd.position.z;
        }

        // Add extrusion if changed
        if (std::abs(cmd.extrusion - last_e) > 0.001) {
            gcode_cmd << " E" << std::fixed << std::setprecision(5) << cmd.extrusion;
        }

        // Add feed rate if changed
        if (std::abs(cmd.feed_rate - last_f) > 0.1) {
            gcode_cmd << " F" << std::fixed << std::setprecision(0) << cmd.feed_rate * 60;
        }

        std::string gcode_str = gcode_cmd.str();
        if (gcode_str != "G1") {  // Only add if we have actual movement
            result << gcode_str << "\n";
        }

        last_pos = cmd.position;
        last_e = cmd.extrusion;
        last_f = cmd.feed_rate;
    }

    return result.str();
}

double MotionPlanningOptimizer::calculate_distance(const geometry::Point3D& p1,
                                                   const geometry::Point3D& p2) {
    double dx = p2.x - p1.x;
    double dy = p2.y - p1.y;
    double dz = p2.z - p1.z;
    return std::sqrt(dx*dx + dy*dy + dz*dz);
}

// =================================================================
// JERK CONTROLLER IMPLEMENTATION
// =================================================================

JerkController::JerkController(const MotionControlParams& params) : params_(params) {}

double JerkController::calculate_optimal_speed(double current_speed, double target_speed, double distance) {
    if (distance <= 0) return current_speed;

    double speed_diff = std::abs(target_speed - current_speed);
    double jerk_limited_distance = calculate_jerk_distance(current_speed, target_speed, params_.max_jerk_x);
    double accel_limited_distance = calculate_acceleration_distance(current_speed, target_speed, params_.max_acceleration_x);

    double required_distance = std::max(jerk_limited_distance, accel_limited_distance);

    if (distance >= required_distance) {
        return target_speed;
    } else {
        // Scale speed based on available distance
        double speed_factor = distance / required_distance;
        return current_speed + (target_speed - current_speed) * speed_factor;
    }
}

double JerkController::calculate_jerk_limited_acceleration(double current_acceleration,
                                                          double target_acceleration,
                                                          double time_step) {
    double max_acceleration_change = params_.max_jerk_x * time_step;
    double acceleration_change = target_acceleration - current_acceleration;

    if (std::abs(acceleration_change) <= max_acceleration_change) {
        return target_acceleration;
    } else {
        return current_acceleration + (acceleration_change > 0 ? max_acceleration_change : -max_acceleration_change);
    }
}

double JerkController::calculate_jerk_distance(double v1, double v2, double jerk) {
    if (jerk <= 0) return std::numeric_limits<double>::max();

    double delta_v = std::abs(v2 - v1);
    double t1 = std::sqrt(delta_v / jerk);  // Time to reach max acceleration
    double t2 = delta_v / jerk;             // Time at constant acceleration

    // Distance = integral of velocity over time
    return v1 * t1 + 0.5 * jerk * t1 * t1 * t1 + (v1 + jerk * t1 * t1) * t2;
}

double JerkController::calculate_acceleration_distance(double v1, double v2, double acceleration) {
    if (acceleration <= 0) return std::numeric_limits<double>::max();

    double delta_v = std::abs(v2 - v1);
    double t = delta_v / acceleration;
    return (v1 + v2) * t / 2.0;
}

// =================================================================
// PRESSURE ADVANCE COMPENSATOR IMPLEMENTATION
// =================================================================

PressureAdvanceCompensator::PressureAdvanceCompensator(const MotionControlParams& params)
    : params_(params) {
    pressure_advance_factor_ = calculate_pressure_advance_factor(0.4, 1.75); // Default nozzle/filament
    smooth_time_ = params_.pressure_advance_smooth_time;
}

double PressureAdvanceCompensator::apply_pressure_advance(double base_extrusion,
                                                         double distance,
                                                         double speed) {
    if (distance <= 0 || speed <= 0) return base_extrusion;

    // Pressure advance = base_extrusion + (pressure_advance_factor * speed * distance)
    double time = distance / speed;
    double advance_extrusion = pressure_advance_factor_ * speed * time;

    // Apply smoothing to avoid sudden changes
    double smoothing_factor = std::min(time / smooth_time_, 1.0);
    double compensated_extrusion = base_extrusion + advance_extrusion * smoothing_factor;

    return compensated_extrusion;
}

double PressureAdvanceCompensator::calculate_pressure_advance_factor(double nozzle_diameter,
                                                                   double filament_diameter) {
    // Calculate pressure advance factor based on nozzle and filament geometry
    double nozzle_area = M_PI * std::pow(nozzle_diameter / 2.0, 2);
    double filament_area = M_PI * std::pow(filament_diameter / 2.0, 2);

    // Factor compensates for compressibility of the filament
    return params_.pressure_advance_factor * (nozzle_area / filament_area);
}

// =================================================================
// CORNER OPTIMIZER IMPLEMENTATION
// =================================================================

CornerOptimizer::CornerOptimizer(const MotionControlParams& params) : params_(params) {}

std::vector<MotionPlanningOptimizer::GCommand>
CornerOptimizer::optimize_corners(const std::vector<GCommand>& commands) {
    if (commands.size() < 3) return commands;

    std::vector<Corner> corners = detect_corners(commands);
    return apply_corner_optimization(commands, corners);
}

std::vector<CornerOptimizer::Corner>
CornerOptimizer::detect_corners(const std::vector<GCommand>& commands) {
    std::vector<Corner> corners;

    for (size_t i = 1; i < commands.size() - 1; ++i) {
        const GCommand& prev = commands[i - 1];
        const GCommand& current = commands[i];
        const GCommand& next = commands[i + 1];

        if (!prev.is_g1 || !current.is_g1 || !next.is_g1) continue;

        double angle;
        if (is_corner(prev, current, next, angle)) {
            Corner corner;
            corner.index = i;
            corner.position = geometry::Point2D(current.position.x, current.position.y);
            corner.angle = angle;
            corner.optimal_speed = calculate_corner_speed(current.feed_rate, angle);
            corner.slowdown_distance = calculate_slowdown_distance(
                prev.feed_rate, next.feed_rate, params_.max_acceleration_x);

            if (angle < params_.minimum_corner_angle) {
                corners.push_back(corner);
            }
        }
    }

    return corners;
}

bool CornerOptimizer::is_corner(const GCommand& prev, const GCommand& current,
                               const GCommand& next, double& angle) {
    geometry::Point2D v1(prev.position.x - current.position.x, prev.position.y - current.position.y);
    geometry::Point2D v2(next.position.x - current.position.x, next.position.y - current.position.y);

    // Check if we have significant direction change
    if (v1.length() < 0.001 || v2.length() < 0.001) return false;

    angle = calculate_vector_angle(v1, v2);
    return angle < 150.0; // Consider angles less than 150 degrees as corners
}

double CornerOptimizer::calculate_vector_angle(const geometry::Point2D& v1, const geometry::Point2D& v2) {
    double dot = v1.x * v2.x + v1.y * v2.y;
    double cross = v1.x * v2.y - v1.y * v2.x;

    double angle = std::atan2(std::abs(cross), dot) * 180.0 / M_PI;
    return angle;
}

double CornerOptimizer::calculate_corner_speed(double base_speed, double angle) {
    // Reduce speed based on corner sharpness
    double speed_factor = params_.corner_speed_factor;
    double angle_factor = angle / 180.0; // Normalize to 0-1 range

    return base_speed * (speed_factor + (1.0 - speed_factor) * angle_factor);
}

double CornerOptimizer::calculate_slowdown_distance(double speed_before, double speed_after,
                                                  double deceleration) {
    double speed_reduction = speed_before - speed_after;
    if (speed_reduction <= 0) return 0;

    return (speed_before * speed_before - speed_after * speed_after) / (2.0 * deceleration);
}

std::vector<MotionPlanningOptimizer::GCommand>
CornerOptimizer::apply_corner_optimization(const std::vector<GCommand>& commands,
                                         const std::vector<Corner>& corners) {
    std::vector<GCommand> optimized = commands;

    for (const auto& corner : corners) {
        // Apply slowdown before corner
        size_t slowdown_start = std::max(static_cast<size_t>(1), corner.index - 5);

        for (size_t i = slowdown_start; i < corner.index; ++i) {
            double distance_to_corner = calculate_distance(
                commands[i].position, commands[corner.index].position);

            if (distance_to_corner < corner.slowdown_distance) {
                double slowdown_factor = distance_to_corner / corner.slowdown_distance;
                optimized[i].feed_rate = commands[i].feed_rate * slowdown_factor;
            }
        }

        // Set corner speed
        optimized[corner.index].feed_rate = corner.optimal_speed;

        stats_.corner_optimized_moves++;
    }

    return optimized;
}

// =================================================================
// Z-HOP OPTIMIZER IMPLEMENTATION
// =================================================================

ZHopOptimizer::ZHopOptimizer(const MotionControlParams& params) : params_(params) {}

std::vector<MotionPlanningOptimizer::GCommand>
ZHopOptimizer::optimize_z_hops(const std::vector<GCommand>& commands) {
    std::vector<TravelSegment> segments = analyze_travel_segments(commands);
    return apply_z_hops(commands, segments);
}

std::vector<ZHopOptimizer::TravelSegment>
ZHopOptimizer::analyze_travel_segments(const std::vector<GCommand>& commands) {
    std::vector<TravelSegment> segments;

    for (size_t i = 0; i < commands.size(); ++i) {
        if (!commands[i].is_travel || !commands[i].is_g1) continue;

        TravelSegment segment;
        segment.start_index = i;
        segment.start_pos = commands[i].position;

        // Find end of this travel segment
        size_t j = i + 1;
        while (j < commands.size() && commands[j].is_travel && commands[j].is_g1) {
            j++;
        }

        if (j > i + 1) {
            segment.end_index = j - 1;
            segment.end_pos = commands[j - 1].position;
            segment.distance = calculate_distance(segment.start_pos, segment.end_pos);
            segment.should_hop = should_z_hop_for_segment(segment, commands);

            segments.push_back(segment);
            i = j - 1; // Skip ahead
        }
    }

    return segments;
}

bool ZHopOptimizer::should_z_hop_for_segment(const TravelSegment& segment,
                                             const std::vector<GCommand>& context) {
    if (segment.distance < 5.0) return false; // Don't hop for short moves

    if (params_.z_hop_only_when_retracted) {
        // Check if this travel follows a retraction
        for (size_t i = segment.start_index; i > 0; --i) {
            if (context[i].is_extruding) break;
            if (context[i].original.find("G1 E-") != std::string::npos) {
                return true; // Found retraction before travel
            }
        }
        return false;
    }

    return true; // Default behavior - hop for all significant travel moves
}

std::vector<MotionPlanningOptimizer::GCommand>
ZHopOptimizer::apply_z_hops(const std::vector<GCommand>& commands,
                           const std::vector<TravelSegment>& segments) {
    std::vector<GCommand> optimized = commands;

    for (const auto& segment : segments) {
        if (!segment.should_hop) continue;

        // Insert Z-hop before travel
        geometry::Point3D hop_pos(segment.start_pos.x, segment.start_pos.y,
                               segment.start_pos.z + params_.z_hop_height);

        GCommand hop_up;
        hop_up.original = "G1 Z" + std::to_string(hop_pos.z) + " F" +
                         std::to_string(params_.z_hop_speed * 60);
        hop_up.position = hop_pos;
        hop_up.feed_rate = params_.z_hop_speed;
        hop_up.is_g1 = true;
        hop_up.is_travel = true;
        hop_up.line_number = segment.start_index;

        GCommand hop_down;
        hop_down.original = "G1 Z" + std::to_string(segment.end_pos.z) + " F" +
                           std::to_string(params_.z_hop_speed * 60);
        hop_down.position = geometry::Point3D(segment.end_pos.x, segment.end_pos.y, segment.end_pos.z);
        hop_down.feed_rate = params_.z_hop_speed;
        hop_down.is_g1 = true;
        hop_down.is_travel = true;
        hop_down.line_number = segment.end_index + 1;

        // Insert commands (in reverse order to maintain indices)
        optimized.insert(optimized.begin() + segment.end_index + 1, hop_down);
        optimized.insert(optimized.begin() + segment.start_index, hop_up);

        stats_.corner_optimized_moves++; // Reuse this stat for now
    }

    return optimized;
}

// =================================================================
// COASTING AND WIPING OPTIMIZER IMPLEMENTATION
// =================================================================

CoastingWipingOptimizer::CoastingWipingOptimizer(const MotionControlParams& params)
    : params_(params) {}

std::vector<MotionPlanningOptimizer::GCommand>
CoastingWipingOptimizer::apply_coasting_wiping(const std::vector<GCommand>& commands) {
    auto optimized = apply_coasting(commands);
    return apply_wiping(optimized);
}

std::vector<CoastingWipingOptimizer::ExtrusionEnd>
CoastingWipingOptimizer::detect_extrusion_ends(const std::vector<GCommand>& commands) {
    std::vector<ExtrusionEnd> ends;

    for (size_t i = 1; i < commands.size(); ++i) {
        const GCommand& current = commands[i];
        const GCommand& prev = commands[i - 1];

        if (prev.is_extruding && !current.is_extruding) {
            ExtrusionEnd end;
            end.command_index = i;
            end.position = prev.position;

            double distance = calculate_distance(commands[i-2].position, prev.position);
            end.coast_distance = calculate_coast_distance(prev.feed_rate,
                                                       (prev.extrusion - commands[i-2].extrusion) / distance);
            end.wipe_distance = params_.wipe_distance;

            ends.push_back(end);
        }
    }

    return ends;
}

std::vector<MotionPlanningOptimizer::GCommand>
CoastingWipingOptimizer::apply_coasting(const std::vector<GCommand>& commands,
                                       const std::vector<ExtrusionEnd>& ends) {
    if (!params_.enable_coasting || ends.empty()) return commands;

    std::vector<GCommand> optimized = commands;

    for (const auto& end : ends) {
        if (end.coast_distance <= 0) continue;

        size_t coast_index = end.command_index - 1;
        if (coast_index >= optimized.size()) continue;

        // Reduce extrusion in the last segment before stopping
        geometry::Point3D coast_start = optimized[coast_index].position;
        geometry::Point3D coast_end = end.position;
        double total_distance = calculate_distance(coast_start, coast_end);

        if (total_distance > 0) {
            double coast_factor = end.coast_distance / total_distance;
            double reduced_extrusion = optimized[coast_index].extrusion * (1.0 - coast_factor * 0.5);
            optimized[coast_index].extrusion = reduced_extrusion;
        }
    }

    return optimized;
}

std::vector<MotionPlanningOptimizer::GCommand>
CoastingWipingOptimizer::apply_wiping(const std::vector<GCommand>& commands,
                                       const std::vector<ExtrusionEnd>& ends) {
    if (!params_.enable_wiping || ends.empty()) return commands;

    std::vector<GCommand> optimized = commands;

    for (const auto& end : ends) {
        if (end.wipe_distance <= 0) continue;

        geometry::Point2D wipe_dir = calculate_wipe_direction(end.position, commands);
        geometry::Point3D wipe_end(end.position.x + wipe_dir.x * end.wipe_distance,
                                  end.position.y + wipe_dir.y * end.wipe_distance,
                                  end.position.z);

        GCommand wipe_cmd;
        wipe_cmd.original = "G1 X" + std::to_string(wipe_end.x) + " Y" + std::to_string(wipe_end.y) + " F3000";
        wipe_cmd.position = wipe_end;
        wipe_cmd.feed_rate = 50.0; // 50mm/s wipe speed
        wipe_cmd.is_g1 = true;
        wipe_cmd.is_travel = true;
        wipe_cmd.extrusion = optimized[end.command_index - 1].extrusion;
        wipe_cmd.line_number = end.command_index;

        optimized.insert(optimized.begin() + end.command_index, wipe_cmd);
    }

    return optimized;
}

double CoastingWipingOptimizer::calculate_coast_distance(double speed, double extrusion_rate) {
    return params_.coasting_distance * (speed / 50.0) * (extrusion_rate / 0.1);
}

geometry::Point2D CoastingWipingOptimizer::calculate_wipe_direction(
    const geometry::Point3D& position, const std::vector<GCommand>& context) {
    // Simple wipe direction calculation - move perpendicular to last extrusion direction
    for (size_t i = 0; i < context.size(); ++i) {
        if (context[i].position.x == position.x && context[i].position.y == position.y) {
            if (i > 0 && context[i-1].is_extruding) {
                geometry::Point2D dir(context[i].position.x - context[i-1].position.x,
                                    context[i].position.y - context[i-1].position.y);
                if (dir.length() > 0) {
                    // Perpendicular direction (90 degrees rotation)
                    return geometry::Point2D(-dir.y, dir.x).normalized();
                }
            }
            break;
        }
    }

    return geometry::Point2D(1, 0); // Default direction
}

// =================================================================
// LINEAR ADVANCE OPTIMIZER IMPLEMENTATION
// =================================================================

LinearAdvanceOptimizer::LinearAdvanceOptimizer(const MotionControlParams& params)
    : params_(params) {
    linear_advance_factor_ = params_.linear_advance_factor;
}

std::vector<MotionPlanningOptimizer::GCommand>
LinearAdvanceOptimizer::apply_linear_advance(const std::vector<GCommand>& commands) {
    if (!params_.enable_linear_advance) return commands;

    std::vector<GCommand> optimized = commands;

    for (size_t i = 1; i < optimized.size(); ++i) {
        GCommand& current = optimized[i];
        const GCommand& prev = optimized[i - 1];

        if (!current.is_g1 || !current.is_extruding) continue;

        double distance = calculate_distance(prev.position, current.position);
        double base_extrusion = current.extrusion - prev.extrusion;

        // Calculate acceleration (simple approximation)
        double acceleration = (current.feed_rate - prev.feed_rate) / (distance / ((prev.feed_rate + current.feed_rate) / 2.0));

        // Apply linear advance compensation
        double compensated_extrusion = calculate_linear_advance_extrusion(
            base_extrusion, distance, current.feed_rate, acceleration);

        if (std::abs(compensated_extrusion - base_extrusion) > 0.001) {
            current.extrusion = prev.extrusion + compensated_extrusion;
            stats_.pressure_advance_moves++; // Reuse stat for now
        }
    }

    return optimized;
}

double LinearAdvanceOptimizer::calculate_linear_advance_extrusion(double base_extrusion,
                                                               double distance,
                                                               double speed,
                                                               double acceleration) {
    // Linear advance formula: E_corrected = E_base + K * v * a
    double pressure_velocity = calculate_pressure_velocity(speed, acceleration);
    double advance_extrusion = linear_advance_factor_ * pressure_velocity;

    return base_extrusion + advance_extrusion;
}

double LinearAdvanceOptimizer::calculate_pressure_velocity(double speed, double acceleration) {
    // Simplified pressure velocity calculation
    return speed * (1.0 + acceleration / 1000.0);
}

} // namespace optimization
} // namespace turbo_snail