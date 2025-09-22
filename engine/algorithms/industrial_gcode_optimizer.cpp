/**
 * @file industrial_gcode_optimizer.cpp
 * @brief Implementation of industrial-grade G-code optimization
 */

#include "industrial_gcode_optimizer.hpp"
#include "../geometry/geometry_types.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"
#include <algorithm>
#include <cmath>
#include <unordered_map>
#include <unordered_set>
#include <queue>
#include <regex>
#include <sstream>
#include <thread>
#include <mutex>

#define _USE_MATH_DEFINES
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace turbo_snail {
namespace algorithms {

// Spatial index for G-code collision detection
class GCodeSpatialIndex {
private:
    std::vector<geometry::Triangle> triangles_;
    std::vector<std::vector<geometry::LineSegment2D>> layer_toolpaths_;
    double voxel_size_ = 2.0; // 2mm voxels for fine-grained collision detection
    std::unordered_map<int, std::unordered_map<size_t, std::vector<size_t>>> layer_spatial_grid_;

public:
    void build(const geometry::Mesh& mesh, const std::vector<std::vector<geometry::LineSegment2D>>& layer_toolpaths) {
        triangles_ = mesh.triangles;
        layer_toolpaths_ = layer_toolpaths;

        // Build spatial grid for each layer
        layer_spatial_grid_.clear();
        for (size_t layer_idx = 0; layer_idx < layer_toolpaths.size(); ++layer_idx) {
            build_layer_grid(layer_idx, layer_toolpaths[layer_idx]);
        }
    }

    void build_layer_grid(int layer_idx, const std::vector<geometry::LineSegment2D>& toolpaths) {
        auto& layer_grid = layer_spatial_grid_[layer_idx];

        for (size_t i = 0; i < toolpaths.size(); ++i) {
            const auto& segment = toolpaths[i];

            // Calculate voxel bounds for this segment
            geometry::Point2D min_point(std::min(segment.start.x, segment.end.x),
                                       std::min(segment.start.y, segment.end.y));
            geometry::Point2D max_point(std::max(segment.start.x, segment.end.x),
                                       std::max(segment.start.y, segment.end.y));

            int min_x = static_cast<int>(std::floor(min_point.x / voxel_size_));
            int min_y = static_cast<int>(std::floor(min_point.y / voxel_size_));
            int max_x = static_cast<int>(std::ceil(max_point.x / voxel_size_));
            int max_y = static_cast<int>(std::ceil(max_point.y / voxel_size_));

            for (int x = min_x; x <= max_x; ++x) {
                for (int y = min_y; y <= max_y; ++y) {
                    size_t voxel_key = static_cast<size_t>(x) << 32 | static_cast<size_t>(y);
                    layer_grid[voxel_key].push_back(i);
                }
            }
        }
    }

    bool check_collision_2d(
        const geometry::Point2D& start,
        const geometry::Point2D& end,
        int layer_idx
    ) const {
        auto layer_it = layer_spatial_grid_.find(layer_idx);
        if (layer_it == layer_spatial_grid_.end()) return false;

        const auto& layer_grid = layer_it->second;

        // Check all voxels along the path
        geometry::Point2D direction = (end - start).normalized();
        double length = (end - start).length();
        int steps = std::max(10, static_cast<int>(length / voxel_size_));

        for (int step = 0; step <= steps; ++step) {
            double t = static_cast<double>(step) / steps;
            geometry::Point2D point = start + direction * (length * t);

            // Check voxel at this point
            int voxel_x = static_cast<int>(std::floor(point.x / voxel_size_));
            int voxel_y = static_cast<int>(std::floor(point.y / voxel_size_));
            size_t voxel_key = static_cast<size_t>(voxel_x) << 32 | static_cast<size_t>(voxel_y);

            auto voxel_it = layer_grid.find(voxel_key);
            if (voxel_it != layer_grid.end()) {
                // Check collision with segments in this voxel
                for (size_t seg_idx : voxel_it->second) {
                    const auto& segment = layer_toolpaths_[layer_idx][seg_idx];
                    if (segment_distance_to_point(segment, point) < 0.5) { // 0.5mm collision threshold
                        return true;
                    }
                }
            }
        }

        return false;
    }

private:
    double segment_distance_to_point(
        const geometry::LineSegment2D& segment,
        const geometry::Point2D& point
    ) const {
        // Calculate distance from point to line segment
        geometry::Point2D segment_vec = segment.end - segment.start;
        geometry::Point2D point_vec = point - segment.start;

        double segment_length_sq = segment_vec.x * segment_vec.x + segment_vec.y * segment_vec.y;
        if (segment_length_sq < 1e-10) return (point - segment.start).length();

        double t = std::max(0.0, std::min(1.0,
            (point_vec.x * segment_vec.x + point_vec.y * segment_vec.y) / segment_length_sq));

        geometry::Point2D projection = segment.start + segment_vec * t;
        return (point - projection).length();
    }
};

IndustrialGCodeOptimizer::IndustrialGCodeOptimizer(const IndustrialGCodeOptimizerConfig& config)
    : config_(config), debug_mode_(false) {
    spatial_index_ = std::make_unique<GCodeSpatialIndex>();
}

IndustrialGCodeOptimizer::~IndustrialGCodeOptimizer() = default;

std::string IndustrialGCodeOptimizer::optimize_gcode(
    const std::string& original_gcode,
    const geometry::Mesh& mesh,
    const std::vector<double>& layer_heights
) {
    auto& logger = utils::Logger::instance();
    utils::PerformanceTimer timer;
    timer.start("gcode_optimization");

    logger.info("⚡ Optimizing G-code with industrial-grade algorithms...");

    // Reset optimization result
    optimization_result_ = OptimizationResult();

    // Parse G-code into commands
    auto commands = parse_gcode_commands(original_gcode);
    optimization_result_.original_estimated_time = estimate_total_time(commands);
    optimization_result_.original_retraction_count = count_retractions(commands);
    optimization_result_.original_travel_distance = calculate_travel_distance(commands);

    logger.info("📊 Original G-code: " + std::to_string(commands.size()) + " commands, " +
               std::to_string(optimization_result_.original_estimated_time) + "s estimated time");

    // Build spatial index for collision detection
    spatial_index_->build(mesh, {});

    // Apply optimization steps
    update_progress(0.0);

    // 1. Apply pressure advance
    if (config_.pressure_advance.enable_extrusion_rate_comp ||
        config_.pressure_advance.enable_volumetric_comp) {
        utils::PerformanceTimer pa_timer;
        pa_timer.start("pressure_advance");
        commands = apply_pressure_advance(commands, mesh);
        optimization_result_.pressure_advance_commands = stats_.pressure_advance_applied;
        optimization_result_.pressure_advance_quality = calculate_pressure_advance_quality(commands);
        stats_.pressure_advance_time = pa_timer.end("pressure_advance") / 1000.0;
        update_progress(0.25);
    }

    // 2. Optimize travel paths
    if (config_.travel.enable_path_optimization) {
        utils::PerformanceTimer travel_timer;
        travel_timer.start("travel_optimization");
        commands = optimize_travel_paths(commands, mesh, layer_heights);
        optimization_result_.travel_optimizations = stats_.travel_paths_optimized;
        optimization_result_.travel_optimization_quality = calculate_travel_optimization_quality(commands);
        stats_.travel_optimization_time = travel_timer.end("travel_optimization") / 1000.0;
        update_progress(0.5);
    }

    // 3. Optimize retractions
    if (config_.retraction.adaptive_retraction || config_.retraction.enable_coast_retraction) {
        utils::PerformanceTimer retraction_timer;
        retraction_timer.start("retraction_optimization");
        commands = optimize_retractions(commands, mesh);
        optimization_result_.retraction_optimizations = stats_.retractions_optimized;
        stats_.retraction_optimization_time = retraction_timer.end("retraction_optimization") / 1000.0;
        update_progress(0.75);
    }

    // 4. Optimize speeds
    if (config_.speed.enable_geometry_adaptive || config_.speed.enable_corner_slowdown) {
        utils::PerformanceTimer speed_timer;
        speed_timer.start("speed_optimization");
        commands = optimize_speeds(commands, mesh);
        optimization_result_.speed_adjustments = stats_.speeds_adjusted;
        optimization_result_.speed_optimization_quality = calculate_speed_optimization_quality(commands);
        stats_.speed_optimization_time = speed_timer.end("speed_optimization") / 1000.0;
        update_progress(0.9);
    }

    // Calculate final metrics
    optimization_result_.optimized_estimated_time = estimate_total_time(commands);
    optimization_result_.optimized_retraction_count = count_retractions(commands);
    optimization_result_.optimized_travel_distance = calculate_travel_distance(commands);

    // Calculate improvement metrics
    optimization_result_.time_saved = optimization_result_.original_estimated_time -
                                      optimization_result_.optimized_estimated_time;
    optimization_result_.time_saved_percentage = (optimization_result_.original_estimated_time > 0) ?
        (optimization_result_.time_saved / optimization_result_.original_estimated_time) * 100.0 : 0.0;

    optimization_result_.retraction_reduction = (optimization_result_.original_retraction_count > 0) ?
        ((optimization_result_.original_retraction_count - optimization_result_.optimized_retraction_count) /
         optimization_result_.original_retraction_count) * 100.0 : 0.0;

    optimization_result_.travel_distance_reduction = (optimization_result_.original_travel_distance > 0) ?
        ((optimization_result_.original_travel_distance - optimization_result_.optimized_travel_distance) /
         optimization_result_.original_travel_distance) * 100.0 : 0.0;

    // Calculate overall quality score
    optimization_result_.overall_quality_score =
        (optimization_result_.pressure_advance_quality * 0.3 +
         optimization_result_.travel_optimization_quality * 0.3 +
         optimization_result_.speed_optimization_quality * 0.4);

    double total_optimization_time = timer.end("gcode_optimization") / 1000.0;
    optimization_result_.optimization_time_ms = total_optimization_time * 1000.0;

    // Generate optimized G-code
    std::string optimized_gcode = generate_gcode_from_commands(commands);

    // Validate output if requested
    if (config_.validate_output) {
        bool is_valid = validate_optimized_gcode(optimized_gcode);
        if (!is_valid) {
            logger.warning("⚠️  Optimized G-code validation failed - using original");
            return original_gcode;
        }
    }

    logger.info("✅ G-code optimization completed in " + std::to_string(total_optimization_time * 1000) + "ms");
    logger.info("⏱️  Time saved: " + std::to_string(optimization_result_.time_saved) + "s (" +
               std::to_string(optimization_result_.time_saved_percentage) + "%)");
    logger.info("🔄 Retraction reduction: " + std::to_string(optimization_result_.retraction_reduction) + "%");
    logger.info("🛣️  Travel distance reduction: " + std::to_string(optimization_result_.travel_distance_reduction) + "%");
    logger.info("🎯 Overall quality: " + std::to_string(optimization_result_.overall_quality_score * 100) + "%");

    if (config_.generate_optimization_report) {
        print_optimization_report();
    }

    return optimized_gcode;
}

std::vector<GCodeCommand> IndustrialGCodeOptimizer::parse_gcode_commands(const std::string& gcode) const {
    std::vector<GCodeCommand> commands;
    std::istringstream stream(gcode);
    std::string line;
    geometry::Point3D current_position(0, 0, 0);
    int layer_index = 0;

    while (std::getline(stream, line)) {
        // Remove comments and trim
        std::string clean_line = std::regex_replace(line, std::regex(";.*$"), "");
        clean_line.erase(clean_line.find_last_not_of(" \t\n\r\f\v") + 1);

        if (clean_line.empty()) {
            // Create comment command for preserved comments
            if (line.find(';') == 0) {
                GCodeCommand comment_cmd;
                comment_cmd.type = GCodeCommand::Type::COMMENT;
                comment_cmd.raw_command = line;
                comment_cmd.start_position = current_position;
                comment_cmd.end_position = current_position;
                comment_cmd.layer_index = layer_index;
                commands.push_back(comment_cmd);
            }
            continue;
        }

        GCodeCommand command;
        command.raw_command = line;
        command.start_position = current_position;
        command.type = classify_command(clean_line);
        command.layer_index = layer_index;

        // Parse position and other parameters
        geometry::Point3D new_position = current_position;
        command.feed_rate = parse_feed_rate(clean_line);
        command.extrusion_amount = parse_extrusion_amount(clean_line);

        // Extract coordinates
        std::regex coord_regex("([XYZE])([+-]?\\d*\\.?\\d+)");
        std::sregex_iterator it(clean_line.begin(), clean_line.end(), coord_regex);
        std::sregex_iterator end;

        for (; it != end; ++it) {
            char axis = (*it)[1].str()[0];
            double value = std::stod((*it)[2].str());

            switch (axis) {
                case 'X': new_position.x = value; break;
                case 'Y': new_position.y = value; break;
                case 'Z': new_position.z = value; break;
                case 'E': command.extrusion_amount = value; break;
            }
        }

        command.end_position = new_position;
        command.estimated_time = estimate_command_time(command);

        // Track layer changes
        if (new_position.z != current_position.z) {
            layer_index++;
        }

        current_position = new_position;
        commands.push_back(command);
    }

    return commands;
}

std::string IndustrialGCodeOptimizer::generate_gcode_from_commands(const std::vector<GCodeCommand>& commands) const {
    std::ostringstream stream;

    for (const auto& command : commands) {
        if (config_.preserve_comments || command.type != GCodeCommand::Type::COMMENT) {
            stream << command.raw_command << "\n";
        }
    }

    return stream.str();
}

std::vector<GCodeCommand> IndustrialGCodeOptimizer::apply_pressure_advance(
    const std::vector<GCodeCommand>& commands,
    const geometry::Mesh& mesh
) {
    std::vector<GCodeCommand> optimized_commands;
    double previous_extrusion_rate = 0.0;
    double current_pressure_multiplier = 1.0;

    for (size_t i = 0; i < commands.size(); ++i) {
        const auto& command = commands[i];

        if (command.type == GCodeCommand::Type::EXTRUDE) {
            // Calculate extrusion rate
            double extrusion_rate = calculate_extrusion_rate(command, 0.4, 1.75); // Default nozzle/filament diameters

            // Calculate required pressure advance
            double required_pa = calculate_required_pressure_advance(command, extrusion_rate);

            // Apply smoothing
            double target_pressure = 1.0 + required_pa;
            current_pressure_multiplier += (target_pressure - current_pressure_multiplier) * config_.pressure_advance.smoothing_factor;
            current_pressure_multiplier = std::clamp(current_pressure_multiplier, 1.0, config_.pressure_advance.max_pressure);

            // Create pressure-optimized command
            GCodeCommand optimized_command = command;
            optimized_command.extrusion_amount *= current_pressure_multiplier;

            // Add pressure advance comment for debugging
            if (debug_mode_ && std::abs(current_pressure_multiplier - 1.0) > 0.01) {
                optimized_command.raw_command += std::string(" ; PA: ") +
                    std::to_string(current_pressure_multiplier * 100.0) + "%";
            }

            optimized_commands.push_back(optimized_command);
            stats_.pressure_advance_applied++;

            previous_extrusion_rate = extrusion_rate;
        } else {
            // Reset pressure multiplier for non-extrusion moves
            if (command.type != GCodeCommand::Type::OTHER) {
                current_pressure_multiplier = 1.0;
            }
            optimized_commands.push_back(command);
        }
    }

    return optimized_commands;
}

std::vector<GCodeCommand> IndustrialGCodeOptimizer::optimize_travel_paths(
    const std::vector<GCodeCommand>& commands,
    const geometry::Mesh& mesh,
    const std::vector<double>& layer_heights
) {
    std::vector<GCodeCommand> optimized_commands;
    geometry::Point3D current_position(0, 0, 0);

    for (size_t i = 0; i < commands.size(); ++i) {
        const auto& command = commands[i];

        if (command.type == GCodeCommand::Type::TRAVEL) {
            // Find optimal travel path
            geometry::Point3D optimal_end = find_optimal_travel_path(
                current_position,
                command.end_position,
                mesh,
                command.layer_index
            );

            // Create optimized travel command
            GCodeCommand optimized_command = command;
            optimized_command.end_position = optimal_end;

            // Add Z-hop if configured
            if (config_.travel.z_hop_height > 0) {
                geometry::Point3D hop_position = current_position;
                hop_position.z += config_.travel.z_hop_height;

                // Add Z-hop move
                GCodeCommand hop_command;
                hop_command.type = GCodeCommand::Type::TRAVEL;
                hop_command.start_position = current_position;
                hop_command.end_position = hop_position;
                hop_command.feed_rate = config_.travel.travel_speed;
                hop_command.raw_command = "G1 Z" + std::to_string(hop_position.z);
                optimized_commands.push_back(hop_command);

                // Modify main travel to start from hop height
                optimized_command.start_position = hop_position;
            }

            optimized_commands.push_back(optimized_command);
            stats_.travel_paths_optimized++;
            current_position = optimal_end;
        } else {
            optimized_commands.push_back(command);
            current_position = command.end_position;
        }
    }

    return optimized_commands;
}

std::vector<GCodeCommand> IndustrialGCodeOptimizer::optimize_retractions(
    const std::vector<GCodeCommand>& commands,
    const geometry::Mesh& mesh
) {
    std::vector<GCodeCommand> optimized_commands;

    for (size_t i = 0; i < commands.size(); ++i) {
        const auto& command = commands[i];

        if (command.type == GCodeCommand::Type::EXTRUDE) {
            // Check if next command requires retraction
            bool should_retract_next = false;
            if (i + 1 < commands.size()) {
                const auto& next_command = commands[i + 1];
                should_retract_next = should_retract(command, next_command, mesh);
            }

            // Apply coast retraction if needed
            if (should_retract_next && config_.retraction.enable_coast_retraction) {
                auto coast_commands = apply_coast_retraction({command});
                optimized_commands.insert(optimized_commands.end(), coast_commands.begin(), coast_commands.end());
            } else {
                optimized_commands.push_back(command);
            }
        } else if (command.type == GCodeCommand::Type::TRAVEL) {
            // Only add retraction if needed
            bool needs_retraction = false;
            if (i > 0) {
                const auto& prev_command = commands[i - 1];
                needs_retraction = should_retract(prev_command, command, mesh);
            }

            if (needs_retraction) {
                // Add retraction before travel
                GCodeCommand retract_command;
                retract_command.type = GCodeCommand::Type::RETRACT;
                retract_command.start_position = command.start_position;
                retract_command.end_position = command.start_position;
                retract_command.extrusion_amount = -config_.retraction.retraction_distance;
                retract_command.feed_rate = config_.retraction.retraction_speed;
                retract_command.raw_command = "G1 E" + std::to_string(retract_command.extrusion_amount) +
                                           " F" + std::to_string(retract_command.feed_rate * 60);
                retract_command.layer_index = command.layer_index;
                optimized_commands.push_back(retract_command);

                // Add deretraction after travel
                GCodeCommand deretract_command;
                deretract_command.type = GCodeCommand::Type::DERETRACT;
                deretract_command.start_position = command.end_position;
                deretract_command.end_position = command.end_position;
                deretract_command.extrusion_amount = config_.retraction.retraction_distance +
                                                     config_.retraction.retraction_extra_prime;
                deretract_command.feed_rate = config_.retraction.deretraction_speed;
                deretract_command.raw_command = "G1 E" + std::to_string(deretract_command.extrusion_amount) +
                                              " F" + std::to_string(deretract_command.feed_rate * 60);
                deretract_command.layer_index = command.layer_index;
                optimized_commands.push_back(deretract_command);

                stats_.retractions_optimized++;
            }

            optimized_commands.push_back(command);
        } else {
            optimized_commands.push_back(command);
        }
    }

    return optimized_commands;
}

std::vector<GCodeCommand> IndustrialGCodeOptimizer::optimize_speeds(
    const std::vector<GCodeCommand>& commands,
    const geometry::Mesh& mesh
) {
    std::vector<GCodeCommand> optimized_commands;

    for (size_t i = 0; i < commands.size(); ++i) {
        const auto& command = commands[i];

        if (command.type == GCodeCommand::Type::EXTRUDE) {
            // Get nearby commands for context
            std::vector<GCodeCommand> nearby_commands;
            for (int j = std::max(0, static_cast<int>(i) - 5);
                 j <= std::min(static_cast<int>(commands.size()) - 1, static_cast<int>(i) + 5); ++j) {
                nearby_commands.push_back(commands[j]);
            }

            // Calculate optimal speed
            double optimal_speed = calculate_optimal_speed(command, mesh, nearby_commands);

            // Create speed-optimized command
            GCodeCommand optimized_command = command;
            optimized_command.feed_rate = optimal_speed;

            // Update G-code with new speed
            std::regex speed_regex("F(\\d*\\.?\\d+)");
            std::string new_command = std::regex_replace(optimized_command.raw_command, speed_regex, "");
            optimized_command.raw_command = new_command + " F" + std::to_string(optimal_speed * 60);

            optimized_commands.push_back(optimized_command);
            stats_.speeds_adjusted++;
        } else {
            optimized_commands.push_back(command);
        }
    }

    return optimized_commands;
}

// Private helper methods

double IndustrialGCodeOptimizer::calculate_required_pressure_advance(
    const GCodeCommand& command,
    double extrusion_rate
) const {
    if (extrusion_rate < config_.pressure_advance.min_extrusion_rate) {
        return 0.0;
    }

    // Basic pressure advance calculation based on extrusion rate
    double base_pa = config_.pressure_advance.advance_factor;

    // Scale by extrusion rate (higher rates need more pressure)
    double rate_factor = std::min(2.0, extrusion_rate / 10.0);

    // Apply smoothing factor
    double required_pa = base_pa * rate_factor;

    return required_pa;
}

double IndustrialGCodeOptimizer::calculate_extrusion_rate(
    const GCodeCommand& command,
    double nozzle_diameter,
    double filament_diameter
) const {
    // Calculate extrusion rate in mm³/s
    double filament_area = M_PI * (filament_diameter / 2.0) * (filament_diameter / 2.0);
    double nozzle_area = M_PI * (nozzle_diameter / 2.0) * (nozzle_diameter / 2.0);

    // Extrusion rate = commanded extrusion amount * filament_area / time
    if (command.estimated_time > 0) {
        return std::abs(command.extrusion_amount) * filament_area / command.estimated_time;
    }

    return 0.0;
}

geometry::Point3D IndustrialGCodeOptimizer::find_optimal_travel_path(
    const geometry::Point3D& start,
    const geometry::Point3D& end,
    const geometry::Mesh& mesh,
    int current_layer
) {
    // For short distances, use direct path
    double distance = (end - start).length();
    if (distance < config_.travel.max_travel_distance) {
        return end;
    }

    // Check if direct path is collision-free
    if (!check_travel_collision(start, end, mesh, current_layer)) {
        return end;
    }

    // Find collision-free path with waypoints
    auto waypoints = find_optimal_travel_waypoints(start, end, mesh, current_layer);

    // Return first waypoint (simplified pathfinding)
    if (!waypoints.empty()) {
        return waypoints[0];
    }

    return end; // Fallback to direct path
}

bool IndustrialGCodeOptimizer::should_retract(
    const GCodeCommand& current_command,
    const GCodeCommand& next_command,
    const geometry::Mesh& mesh
) const {
    // Don't retract for short distances
    double distance = (next_command.end_position - current_command.end_position).length();
    if (distance < config_.retraction.minimum_travel) {
        return false;
    }

    // Don't retract for small extrusions
    if (current_command.extrusion_amount < config_.retraction.minimum_extrusion) {
        return false;
    }

    // Check if travel path is long enough to justify retraction
    if (distance < config_.retraction.minimum_travel) {
        return false;
    }

    return true; // Default to retracting for travel moves
}

std::vector<GCodeCommand> IndustrialGCodeOptimizer::apply_coast_retraction(
    const std::vector<GCodeCommand>& commands
) {
    std::vector<GCodeCommand> coast_commands;

    for (const auto& command : commands) {
        if (command.type == GCodeCommand::Type::EXTRUDE &&
            command.extrusion_amount > config_.retraction.coast_distance) {

            // Split command into coast and main extrusion
            double total_extrusion = command.extrusion_amount;
            double coast_amount = config_.retraction.coast_distance;
            double main_extrusion = total_extrusion - coast_amount;

            // Create coast command (reduced speed)
            GCodeCommand coast_command = command;
            coast_command.extrusion_amount = coast_amount;
            coast_command.feed_rate *= 0.5; // Slow down for coasting
            coast_commands.push_back(coast_command);

            // Create main extrusion command
            GCodeCommand main_command = command;
            main_command.extrusion_amount = main_extrusion;
            main_command.start_position = command.start_position +
                (command.end_position - command.start_position) * (coast_amount / total_extrusion);
            coast_commands.push_back(main_command);
        } else {
            coast_commands.push_back(command);
        }
    }

    return coast_commands;
}

double IndustrialGCodeOptimizer::calculate_optimal_speed(
    const GCodeCommand& command,
    const geometry::Mesh& mesh,
    const std::vector<GCodeCommand>& nearby_commands
) const {
    double base_speed = command.feed_rate;
    double optimal_speed = base_speed;

    // Apply corner slowdown
    if (config_.speed.enable_corner_slowdown && is_corner_move(command, nearby_commands)) {
        double slowdown_factor = calculate_corner_slowdown_factor(command, nearby_commands);
        optimal_speed *= slowdown_factor;
    }

    // Apply geometry-based adaptation
    if (config_.speed.enable_geometry_adaptive) {
        // Simple geometry adaptation based on extrusion rate
        double extrusion_rate = calculate_extrusion_rate(command, 0.4, 1.75);
        if (extrusion_rate > 15.0) { // High extrusion rate
            optimal_speed *= 0.8; // Slow down for high extrusion rates
        }
    }

    // Ensure minimum speed
    optimal_speed = std::max(optimal_speed, base_speed * config_.speed.minimum_speed_factor);

    return optimal_speed;
}

bool IndustrialGCodeOptimizer::is_corner_move(
    const GCodeCommand& command,
    const std::vector<GCodeCommand>& nearby_commands
) const {
    // Find direction changes in nearby commands
    for (size_t i = 1; i < nearby_commands.size(); ++i) {
        if (nearby_commands[i].type == GCodeCommand::Type::EXTRUDE &&
            nearby_commands[i - 1].type == GCodeCommand::Type::EXTRUDE) {

            geometry::Point3D dir1 = (nearby_commands[i - 1].end_position -
                                   nearby_commands[i - 1].start_position).normalized();
            geometry::Point3D dir2 = (nearby_commands[i].end_position -
                                   nearby_commands[i].start_position).normalized();

            double dot_product = dir1.x * dir2.x + dir1.y * dir2.y + dir1.z * dir2.z;
            double angle = std::acos(std::clamp(dot_product, -1.0, 1.0)) * 180.0 / M_PI;

            if (angle < config_.speed.corner_angle_threshold) {
                return true;
            }
        }
    }

    return false;
}

double IndustrialGCodeOptimizer::calculate_corner_slowdown_factor(
    const GCodeCommand& command,
    const std::vector<GCodeCommand>& nearby_commands
) const {
    // Calculate maximum direction change
    double max_angle_change = 0.0;

    for (size_t i = 1; i < nearby_commands.size(); ++i) {
        if (nearby_commands[i].type == GCodeCommand::Type::EXTRUDE &&
            nearby_commands[i - 1].type == GCodeCommand::Type::EXTRUDE) {

            geometry::Point3D dir1 = (nearby_commands[i - 1].end_position -
                                   nearby_commands[i - 1].start_position).normalized();
            geometry::Point3D dir2 = (nearby_commands[i].end_position -
                                   nearby_commands[i].start_position).normalized();

            double dot_product = dir1.x * dir2.x + dir1.y * dir2.y + dir1.z * dir2.z;
            double angle = std::acos(std::clamp(dot_product, -1.0, 1.0)) * 180.0 / M_PI;

            max_angle_change = std::max(max_angle_change, 90.0 - angle);
        }
    }

    // Calculate slowdown factor based on angle change
    double angle_ratio = max_angle_change / 90.0; // Normalize to 0-1
    double slowdown_factor = 1.0 - (angle_ratio * (1.0 - config_.speed.corner_slowdown_factor));

    return std::max(config_.speed.minimum_speed_factor, slowdown_factor);
}

// Analysis and calculation methods

double IndustrialGCodeOptimizer::estimate_command_time(const GCodeCommand& command) const {
    if (command.type == GCodeCommand::Type::MOVE ||
        command.type == GCodeCommand::Type::EXTRUDE ||
        command.type == GCodeCommand::Type::TRAVEL) {

        double distance = (command.end_position - command.start_position).length();
        if (command.feed_rate > 0) {
            return distance / command.feed_rate;
        }
    }

    return 0.01; // Default time for other commands
}

double IndustrialGCodeOptimizer::estimate_total_time(const std::vector<GCodeCommand>& commands) const {
    double total_time = 0.0;
    for (const auto& command : commands) {
        total_time += command.estimated_time;
    }
    return total_time;
}

double IndustrialGCodeOptimizer::calculate_travel_distance(const std::vector<GCodeCommand>& commands) const {
    double total_distance = 0.0;
    for (const auto& command : commands) {
        if (command.type == GCodeCommand::Type::TRAVEL) {
            total_distance += (command.end_position - command.start_position).length();
        }
    }
    return total_distance;
}

int IndustrialGCodeOptimizer::count_retractions(const std::vector<GCodeCommand>& commands) const {
    int count = 0;
    for (const auto& command : commands) {
        if (command.type == GCodeCommand::Type::RETRACT) {
            count++;
        }
    }
    return count;
}

bool IndustrialGCodeOptimizer::check_travel_collision(
    const geometry::Point3D& start,
    const geometry::Point3D& end,
    const geometry::Mesh& mesh,
    int current_layer
) const {
    // Convert to 2D for collision checking
    geometry::Point2D start_2d(start.x, start.y);
    geometry::Point2D end_2d(end.x, end.y);

    return spatial_index_->check_collision_2d(start_2d, end_2d, current_layer);
}

std::vector<geometry::Point3D> IndustrialGCodeOptimizer::find_optimal_travel_waypoints(
    const geometry::Point3D& start,
    const geometry::Point3D& end,
    const geometry::Mesh& mesh,
    int current_layer
) {
    std::vector<geometry::Point3D> waypoints;

    // Simple waypoint generation - try different angles around the direct path
    geometry::Point3D direction = (end - start).normalized();
    double distance = (end - start).length();

    // Try different offset directions
    for (int angle = 0; angle < 360; angle += 45) {
        double angle_rad = angle * M_PI / 180.0;
        geometry::Point3D offset(
            std::cos(angle_rad) * 5.0,  // 5mm offset
            std::sin(angle_rad) * 5.0,
            0.0
        );

        geometry::Point3D waypoint = start + direction * (distance * 0.5) + offset;

        // Check if waypoint provides collision-free path
        if (!check_travel_collision(start, waypoint, mesh, current_layer) &&
            !check_travel_collision(waypoint, end, mesh, current_layer)) {
            waypoints.push_back(waypoint);
            break; // Use first valid waypoint
        }
    }

    return waypoints;
}

// Command classification and parsing

GCodeCommand::Type IndustrialGCodeOptimizer::classify_command(const std::string& command) const {
    if (command.find('G') == 0) {
        if (command.find("G0") == 0 || command.find("G1") == 0) {
            if (command.find('E') != std::string::npos) {
                double e_value = parse_extrusion_amount(command);
                if (e_value > 0) {
                    return GCodeCommand::Type::EXTRUDE;
                } else if (e_value < 0) {
                    return GCodeCommand::Type::RETRACT;
                }
            }
            return GCodeCommand::Type::MOVE;
        }
    } else if (command.find('M') == 0) {
        if (command.find("M104") == 0 || command.find("M109") == 0) {
            return GCodeCommand::Type::TEMP_CHANGE;
        } else if (command.find("M106") == 0 || command.find("M107") == 0) {
            return GCodeCommand::Type::FAN_CHANGE;
        }
    }

    return GCodeCommand::Type::OTHER;
}

geometry::Point3D IndustrialGCodeOptimizer::parse_position(const std::string& command) const {
    geometry::Point3D position(0, 0, 0);

    std::regex coord_regex("([XYZ])([+-]?\\d*\\.?\\d+)");
    std::sregex_iterator it(command.begin(), command.end(), coord_regex);
    std::sregex_iterator end;

    for (; it != end; ++it) {
        char axis = (*it)[1].str()[0];
        double value = std::stod((*it)[2].str());

        switch (axis) {
            case 'X': position.x = value; break;
            case 'Y': position.y = value; break;
            case 'Z': position.z = value; break;
        }
    }

    return position;
}

double IndustrialGCodeOptimizer::parse_feed_rate(const std::string& command) const {
    std::regex feed_regex("F(\\d*\\.?\\d+)");
    std::smatch match;

    if (std::regex_search(command, match, feed_regex) && match.size() > 1) {
        return std::stod(match[1].str()) / 60.0; // Convert mm/min to mm/s
    }

    return 0.0;
}

double IndustrialGCodeOptimizer::parse_extrusion_amount(const std::string& command) const {
    std::regex extrude_regex("E([+-]?\\d*\\.?\\d+)");
    std::smatch match;

    if (std::regex_search(command, match, extrude_regex) && match.size() > 1) {
        return std::stod(match[1].str());
    }

    return 0.0;
}

// Quality assessment methods

double IndustrialGCodeOptimizer::calculate_pressure_advance_quality(const std::vector<GCodeCommand>& commands) const {
    if (stats_.pressure_advance_applied == 0) return 0.0;

    // Quality based on smoothness and appropriate application
    int extrusion_commands = 0;
    int smooth_transitions = 0;

    for (size_t i = 1; i < commands.size(); ++i) {
        if (commands[i].type == GCodeCommand::Type::EXTRUDE) {
            extrusion_commands++;

            // Check for smooth transitions
            if (i > 0 && commands[i - 1].type == GCodeCommand::Type::EXTRUDE) {
                double rate1 = calculate_extrusion_rate(commands[i - 1], 0.4, 1.75);
                double rate2 = calculate_extrusion_rate(commands[i], 0.4, 1.75);
                double rate_change = std::abs(rate2 - rate1) / std::max(rate1, 0.1);

                if (rate_change < 0.5) { // Smooth transition threshold
                    smooth_transitions++;
                }
            }
        }
    }

    if (extrusion_commands == 0) return 0.0;
    return static_cast<double>(smooth_transitions) / extrusion_commands;
}

double IndustrialGCodeOptimizer::calculate_travel_optimization_quality(const std::vector<GCodeCommand>& commands) const {
    if (stats_.travel_paths_optimized == 0) return 0.0;

    // Quality based on collision avoidance and path efficiency
    double optimized_distance = calculate_travel_distance(commands);
    double original_distance = optimization_result_.original_travel_distance;

    if (original_distance <= 0) return 0.0;
    double efficiency = 1.0 - (optimized_distance / original_distance);
    return std::max(0.0, efficiency);
}

double IndustrialGCodeOptimizer::calculate_speed_optimization_quality(const std::vector<GCodeCommand>& commands) const {
    if (stats_.speed_adjustments == 0) return 0.0;

    // Quality based on appropriate speed adjustments
    int appropriate_adjustments = 0;

    for (const auto& command : commands) {
        if (command.type == GCodeCommand::Type::EXTRUDE) {
            // Check if speed is within reasonable bounds
            if (command.feed_rate >= 10.0 && command.feed_rate <= 150.0) {
                appropriate_adjustments++;
            }
        }
    }

    if (stats_.speed_adjustments == 0) return 0.0;
    return static_cast<double>(appropriate_adjustments) / stats_.speed_adjustments;
}

bool IndustrialGCodeOptimizer::validate_optimized_gcode(const std::string& optimized_gcode) const {
    // Basic validation checks
    std::vector<std::string> required_commands = {"G21", "G90", "G28"};
    std::vector<std::string> found_commands;

    std::istringstream stream(optimized_gcode);
    std::string line;

    while (std::getline(stream, line)) {
        std::string clean_line = std::regex_replace(line, std::regex(";.*$"), "");
        clean_line.erase(clean_line.find_last_not_of(" \t\n\r\f\v") + 1);

        for (const auto& required : required_commands) {
            if (clean_line.find(required) != std::string::npos) {
                found_commands.push_back(required);
            }
        }
    }

    // Check if all required commands are present
    for (const auto& required : required_commands) {
        if (std::find(found_commands.begin(), found_commands.end(), required) == found_commands.end()) {
            return false;
        }
    }

    return true;
}

std::vector<std::string> IndustrialGCodeOptimizer::get_optimization_warnings() const {
    std::vector<std::string> warnings;

    if (optimization_result_.overall_quality_score < 0.5) {
        warnings.push_back("Low overall optimization quality detected");
    }

    if (optimization_result_.time_saved_percentage < 5.0) {
        warnings.push_back("Minimal time savings achieved");
    }

    if (optimization_result_.retraction_reduction < 10.0) {
        warnings.push_back("Limited retraction optimization");
    }

    return warnings;
}

// Configuration and utility methods

void IndustrialGCodeOptimizer::set_config(const IndustrialGCodeOptimizerConfig& config) {
    config_ = config;
}

const IndustrialGCodeOptimizerConfig& IndustrialGCodeOptimizer::get_config() const {
    return config_;
}

void IndustrialGCodeOptimizer::set_progress_callback(std::function<void(double)> callback) {
    progress_callback_ = callback;
}

void IndustrialGCodeOptimizer::print_optimization_report() const {
    auto& logger = utils::Logger::instance();

    logger.info("=== Industrial G-code Optimization Report ===");
    logger.info("Original print time: " + std::to_string(optimization_result_.original_estimated_time) + "s");
    logger.info("Optimized print time: " + std::to_string(optimization_result_.optimized_estimated_time) + "s");
    logger.info("Time saved: " + std::to_string(optimization_result_.time_saved) + "s (" +
               std::to_string(optimization_result_.time_saved_percentage) + "%)");
    logger.info("Retraction reduction: " + std::to_string(optimization_result_.retraction_reduction) + "%");
    logger.info("Travel distance reduction: " + std::to_string(optimization_result_.travel_distance_reduction) + "%");
    logger.info("Overall quality score: " + std::to_string(optimization_result_.overall_quality_score * 100) + "%");
    logger.info("Optimization time: " + std::to_string(optimization_result_.optimization_time_ms) + "ms");
}

std::string IndustrialGCodeOptimizer::get_optimization_stats() const {
    std::ostringstream stats;
    stats << "G-code Optimization Statistics:\n";
    stats << "  Commands processed: " << stats_.commands_processed << "\n";
    stats << "  Pressure advance applied: " << stats_.pressure_advance_applied << "\n";
    stats << "  Travel paths optimized: " << stats_.travel_paths_optimized << "\n";
    stats << "  Retractions optimized: " << stats_.retractions_optimized << "\n";
    stats << "  Speeds adjusted: " << stats_.speeds_adjusted << "\n";
    stats << "  Total optimization time: " << stats_.total_optimization_time << "ms\n";
    stats << "  Time saved: " << optimization_result_.time_saved << "s (" <<
          optimization_result_.time_saved_percentage << "%)";
    return stats.str();
}

void IndustrialGCodeOptimizer::enable_debug_mode(bool enable) {
    debug_mode_ = enable;
}

void IndustrialGCodeOptimizer::update_progress(double progress) {
    if (progress_callback_) {
        progress_callback_(progress);
    }
}

OptimizationResult IndustrialGCodeOptimizer::get_optimization_result() const {
    return optimization_result_;
}

// Factory functions for common configurations

IndustrialGCodeOptimizerConfig create_quality_optimizer_config() {
    IndustrialGCodeOptimizerConfig config;
    config.pressure_advance.enable_extrusion_rate_comp = true;
    config.pressure_advance.enable_volumetric_comp = true;
    config.pressure_advance.advance_factor = 0.06;
    config.travel.enable_path_optimization = true;
    config.travel.z_hop_height = 0.8;
    config.retraction.enable_coast_retraction = true;
    config.retraction.adaptive_retraction = true;
    config.speed.enable_geometry_adaptive = true;
    config.speed.enable_corner_slowdown = true;
    config.speed.corner_angle_threshold = 30.0;
    config.enable_quality_optimization = true;
    config.validate_output = true;
    return config;
}

IndustrialGCodeOptimizerConfig create_speed_optimizer_config() {
    IndustrialGCodeOptimizerConfig config;
    config.pressure_advance.advance_factor = 0.04;
    config.travel.enable_path_optimization = true;
    config.travel.z_hop_height = 0.4;
    config.retraction.minimum_travel = 5.0;
    config.speed.enable_acceleration_control = true;
    config.speed.max_acceleration = 3000.0;
    config.speed.enable_layer_time_optimization = true;
    config.speed.target_layer_time = 6.0;
    return config;
}

IndustrialGCodeOptimizerConfig create_balanced_optimizer_config() {
    IndustrialGCodeOptimizerConfig config;
    config.pressure_advance.advance_factor = 0.05;
    config.travel.enable_path_optimization = true;
    config.travel.z_hop_height = 0.6;
    config.retraction.enable_coast_retraction = true;
    config.speed.enable_corner_slowdown = true;
    config.speed.corner_angle_threshold = 45.0;
    config.enable_quality_optimization = true;
    return config;
}

IndustrialGCodeOptimizerConfig create_precision_optimizer_config() {
    IndustrialGCodeOptimizerConfig config;
    config.pressure_advance.enable_extrusion_rate_comp = true;
    config.pressure_advance.enable_volumetric_comp = true;
    config.pressure_advance.advance_factor = 0.08;
    config.pressure_advance.smoothing_factor = 0.15;
    config.travel.enable_path_optimization = true;
    config.travel.avoid_printed_areas = true;
    config.retraction.enable_coast_retraction = true;
    config.retraction.enable_wipe = true;
    config.speed.enable_corner_slowdown = true;
    config.speed.corner_slowdown_factor = 0.3;
    config.speed.corner_angle_threshold = 60.0;
    config.enable_quality_optimization = true;
    config.validate_output = true;
    config.tolerance = 0.005;
    return config;
}

// Utility functions
double calculate_optimal_pressure_advance(double nozzle_diameter, double filament_diameter) {
    // Empirical formula for pressure advance based on nozzle and filament diameter
    double nozzle_factor = nozzle_diameter / 0.4; // Normalize to 0.4mm nozzle
    double filament_factor = filament_diameter / 1.75; // Normalize to 1.75mm filament

    return 0.05 * nozzle_factor * filament_factor;
}

double estimate_print_time_reduction(const OptimizationResult& result) {
    return result.time_saved;
}

bool validate_optimization_config(const IndustrialGCodeOptimizerConfig& config) {
    // Basic validation of configuration parameters
    if (config.pressure_advance.advance_factor < 0.0 || config.pressure_advance.advance_factor > 0.2) {
        return false;
    }

    if (config.travel.z_hop_height < 0.0 || config.travel.z_hop_height > 5.0) {
        return false;
    }

    if (config.retraction.retraction_distance < 0.0 || config.retraction.retraction_distance > 10.0) {
        return false;
    }

    if (config.speed.max_acceleration <= 0.0 || config.speed.max_acceleration > 10000.0) {
        return false;
    }

    return true;
}

} // namespace algorithms
} // namespace turbo_snail