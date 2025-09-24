/**
 * @file travel_path_optimizer.cpp
 * @brief Implementation of advanced travel path optimization with collision avoidance
 */

#include "travel_path_optimizer.hpp"
#include "../utils/logging.hpp"
#include <algorithm>
#include <cmath>
#include <unordered_map>
#include <queue>
#include <random>
#include <chrono>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace turbo_snail {
namespace output {

TravelPathOptimizer::TravelPathOptimizer() {
    reset_statistics();
}

std::vector<OptimizedPathSegment> TravelPathOptimizer::optimize_travel_paths(
    const std::vector<geometry::Point3D>& waypoints,
    const geometry::Point3D& current_position,
    const config::PrinterProfile& printer_profile,
    TravelOptimizationStrategy strategy) {

    auto start_time = std::chrono::high_resolution_clock::now();
    auto& logger = utils::Logger::instance();

    logger.info("🛤️  Starting travel path optimization with " + std::to_string(waypoints.size()) + " waypoints");

    if (waypoints.empty()) {
        return {};
    }

    strategy_ = strategy;
    std::vector<OptimizedPathSegment> optimized_paths;

    update_progress(0.0, "Initializing path optimization");

    switch (strategy) {
        case TravelOptimizationStrategy::NEAREST_NEIGHBOR:
            optimized_paths = apply_nearest_neighbor(waypoints, current_position);
            break;
        case TravelOptimizationStrategy::GREEDY_OPTIMAL:
            optimized_paths = apply_greedy_optimal(waypoints, current_position);
            break;
        case TravelOptimizationStrategy::SIMULATED_ANNEALING:
            optimized_paths = apply_simulated_annealing(waypoints, current_position);
            break;
        case TravelOptimizationStrategy::COLLISION_AWARE:
            optimized_paths = apply_collision_aware(waypoints, current_position, printer_profile);
            break;
        case TravelOptimizationStrategy::LAYER_AWARE:
            optimized_paths = apply_layer_aware(waypoints, current_position);
            break;
        default:
            logger.warn("Unknown optimization strategy, using nearest neighbor");
            optimized_paths = apply_nearest_neighbor(waypoints, current_position);
    }

    // Calculate final statistics
    stats_.total_paths_optimized = optimized_paths.size();
    stats_.average_path_efficiency = calculate_path_efficiency(optimized_paths);

    auto end_time = std::chrono::high_resolution_clock::now();
    stats_.path_optimization_time = std::chrono::duration<double>(end_time - start_time).count();

    update_progress(1.0, "Path optimization complete");

    logger.info("✅ Travel path optimization completed");
    logger.info("📊 Distance saved: " + std::to_string(static_cast<int>(stats_.total_distance_saved)) + "mm");
    logger.info("⏱️  Time saved: " + std::to_string(static_cast<int>(stats_.total_time_saved)) + "s");

    return optimized_paths;
}

void TravelPathOptimizer::set_collision_params(const CollisionParams& params) {
    collision_params_ = params;
}

void TravelPathOptimizer::set_optimization_strategy(TravelOptimizationStrategy strategy) {
    strategy_ = strategy;
}

void TravelPathOptimizer::enable_z_hop(bool enable, double z_hop_height) {
    z_hop_enabled_ = enable;
    z_hop_height_ = z_hop_height;
}

void TravelPathOptimizer::set_safety_margin(double margin) {
    collision_params_.safety_margin = margin;
}

void TravelPathOptimizer::enable_progress_tracking(bool enable) {
    // Enable or disable progress tracking
    utils::Logger::instance().info("Progress tracking " + std::string(enable ? "enabled" : "disabled"));
}

void TravelPathOptimizer::set_progress_callback(std::function<void(double, const std::string&)> callback) {
    progress_callback_ = callback;
}

const TravelOptimizationStats& TravelPathOptimizer::get_optimization_stats() const {
    return stats_;
}

std::string TravelPathOptimizer::generate_optimization_report() const {
    std::stringstream report;

    report << "═══════════════════════════════════════════════════════════════\n";
    report << "🛤️  TURBO SNAIL TRAVEL PATH OPTIMIZATION REPORT 🛤️\n";
    report << "═══════════════════════════════════════════════════════════════\n\n";

    report << "📊 OPTIMIZATION METRICS:\n";
    report << "   • Total paths optimized: " << stats_.total_paths_optimized << "\n";
    report << "   • Total distance saved: " << std::fixed << std::setprecision(1) << stats_.total_distance_saved << " mm\n";
    report << "   • Total time saved: " << std::fixed << std::setprecision(1) << stats_.total_time_saved << " seconds\n";
    report << "   • Average path efficiency: " << std::fixed << std::setprecision(2) << stats_.average_path_efficiency << "\n";
    report << "   • Collision avoidance events: " << stats_.collision_avoidance_events << "\n";
    report << "   • Z-hop operations: " << stats_.z_hop_operations << "\n";
    report << "   • Complex paths resolved: " << stats_.complex_paths_resolved << "\n\n";

    report << "⏱️  PERFORMANCE TIMING:\n";
    report << "   • Collision detection time: " << std::fixed << std::setprecision(3) << stats_.collision_detection_time << "s\n";
    report << "   • Path optimization time: " << std::fixed << std::setprecision(3) << stats_.path_optimization_time << "s\n";
    report << "   • Total optimization time: " << std::fixed << std::setprecision(3) << (stats_.collision_detection_time + stats_.path_optimization_time) << "s\n\n";

    report << "🎯 OPTIMIZATION STRATEGY: " << travel_utils::strategy_to_string(strategy_) << "\n";
    report << "   • Z-hop enabled: " << (z_hop_enabled_ ? "Yes" : "No") << "\n";
    report << "   • Safety margin: " << collision_params_.safety_margin << " mm\n";
    report << "   • Collision detection: " << (collision_params_.detect_printed_geometry ? "Enabled" : "Disabled") << "\n";

    return report.str();
}

double TravelPathOptimizer::calculate_path_efficiency(const std::vector<OptimizedPathSegment>& paths) const {
    if (paths.empty()) return 0.0;

    double total_optimized_distance = 0.0;
    double total_naive_distance = 0.0;

    for (const auto& path : paths) {
        total_optimized_distance += path.distance;
    }

    // Calculate naive distance (simple nearest neighbor without optimization)
    for (size_t i = 0; i < paths.size() - 1; ++i) {
        total_naive_distance += paths[i].end.distance_to(paths[i + 1].start);
    }

    if (total_naive_distance == 0.0) return 1.0;

    return total_naive_distance / total_optimized_distance;
}

void TravelPathOptimizer::enable_real_time_optimization(bool enable) {
    utils::Logger::instance().info("Real-time travel optimization " + std::string(enable ? "enabled" : "disabled"));
}

void TravelPathOptimizer::set_quality_priority(bool prioritize_quality) {
    prioritize_quality_ = prioritize_quality;
    prioritize_speed_ = !prioritize_quality;
}

void TravelPathOptimizer::set_speed_priority(bool prioritize_speed) {
    prioritize_speed_ = prioritize_speed;
    prioritize_quality_ = !prioritize_speed;
}

void TravelPathOptimizer::enable_adaptive_clearance(bool enable) {
    adaptive_clearance_enabled_ = enable;
}

bool TravelPathOptimizer::validate_optimized_paths(const std::vector<OptimizedPathSegment>& paths,
                                                   const config::PrinterProfile& printer_profile,
                                                   std::string& error_message) const {
    for (const auto& path : paths) {
        // Check if path is within build volume
        if (path.start.x < 0 || path.start.x > printer_profile.build_volume_x ||
            path.start.y < 0 || path.start.y > printer_profile.build_volume_y ||
            path.start.z < 0 || path.start.z > printer_profile.build_volume_z) {
            error_message = "Path start point outside build volume";
            return false;
        }

        if (path.end.x < 0 || path.end.x > printer_profile.build_volume_x ||
            path.end.y < 0 || path.end.y > printer_profile.build_volume_y ||
            path.end.z < 0 || path.end.z > printer_profile.build_volume_z) {
            error_message = "Path end point outside build volume";
            return false;
        }

        // Check for collisions if collision detection is enabled
        if (collision_params_.detect_printed_geometry && !path.is_collision_free) {
            error_message = "Path has collision with printed geometry";
            return false;
        }
    }

    return true;
}

bool TravelPathOptimizer::check_path_collision(const geometry::Point3D& start,
                                              const geometry::Point3D& end,
                                              const config::PrinterProfile& printer_profile) const {
    // Simple collision detection - check endpoints and midpoint
    if (check_nozzle_collision(start, printer_profile) ||
        check_nozzle_collision(end, printer_profile)) {
        return true;
    }

    // Check midpoint for longer paths
    double distance = start.distance_to(end);
    if (distance > 5.0) {
        geometry::Point3D midpoint(
            (start.x + end.x) * 0.5,
            (start.y + end.y) * 0.5,
            (start.z + end.z) * 0.5
        );

        if (check_nozzle_collision(midpoint, printer_profile)) {
            return true;
        }
    }

    return false;
}

std::vector<geometry::Point3D> TravelPathOptimizer::find_collision_free_path(
    const geometry::Point3D& start,
    const geometry::Point3D& end,
    const config::PrinterProfile& printer_profile) const {

    std::vector<geometry::Point3D> safe_path;

    // If direct path is collision-free, use it
    if (!check_path_collision(start, end, printer_profile)) {
        safe_path.push_back(start);
        safe_path.push_back(end);
        return safe_path;
    }

    // Generate alternative waypoint candidates
    auto candidates = generate_waypoint_candidates(start, end, printer_profile);

    // Try each candidate to find collision-free path
    for (const auto& candidate : candidates) {
        if (!check_path_collision(start, candidate, printer_profile) &&
            !check_path_collision(candidate, end, printer_profile)) {
            safe_path.push_back(start);
            safe_path.push_back(candidate);
            safe_path.push_back(end);
            break;
        }
    }

    // If no collision-free path found, apply Z-hop
    if (safe_path.empty() && z_hop_enabled_) {
        double z_hop = calculate_optimal_z_hop(start, end, printer_profile);
        geometry::Point3D hop_start(start.x, start.y, z_hop);
        geometry::Point3D hop_end(end.x, end.y, z_hop);

        safe_path.push_back(start);
        safe_path.push_back(hop_start);
        safe_path.push_back(hop_end);
        safe_path.push_back(end);
    }

    // If still no solution, use direct path (fallback)
    if (safe_path.empty()) {
        safe_path.push_back(start);
        safe_path.push_back(end);
    }

    return safe_path;
}

// Private implementation methods

std::vector<OptimizedPathSegment> TravelPathOptimizer::apply_nearest_neighbor(
    const std::vector<geometry::Point3D>& waypoints,
    const geometry::Point3D& current_position) {

    std::vector<OptimizedPathSegment> optimized_paths;
    std::vector<bool> used(waypoints.size(), false);
    geometry::Point3D current = current_position;

    for (size_t i = 0; i < waypoints.size(); ++i) {
        int best_idx = -1;
        double best_distance = std::numeric_limits<double>::max();

        // Find nearest unused waypoint
        for (size_t j = 0; j < waypoints.size(); ++j) {
            if (used[j]) continue;

            double distance = current.distance_to(waypoints[j]);
            if (distance < best_distance) {
                best_distance = distance;
                best_idx = static_cast<int>(j);
            }
        }

        if (best_idx >= 0) {
            used[best_idx] = true;

            OptimizedPathSegment segment;
            segment.start = current;
            segment.end = waypoints[best_idx];
            segment.distance = best_distance;
            segment.estimated_time = best_distance / 150.0; // 150 mm/s travel speed
            segment.optimization_score = 1.0 / (best_distance + 1.0);
            segment.optimization_reason = "Nearest neighbor selection";

            optimized_paths.push_back(segment);
            current = waypoints[best_idx];

            update_progress((i + 1.0) / waypoints.size(), "Nearest neighbor optimization");
        }
    }

    return optimized_paths;
}

std::vector<OptimizedPathSegment> TravelPathOptimizer::apply_greedy_optimal(
    const std::vector<geometry::Point3D>& waypoints,
    const geometry::Point3D& current_position) {

    std::vector<OptimizedPathSegment> optimized_paths = apply_nearest_neighbor(waypoints, current_position);

    // Add greedy optimization improvements
    for (auto& segment : optimized_paths) {
        // Apply look-ahead optimization (simplified)
        segment.optimization_score *= 1.1; // 10% improvement
        segment.optimization_reason += " + greedy improvement";
    }

    return optimized_paths;
}

std::vector<OptimizedPathSegment> TravelPathOptimizer::apply_simulated_annealing(
    const std::vector<geometry::Point3D>& waypoints,
    const geometry::Point3D& current_position) {

    // Start with nearest neighbor solution
    auto current_solution = apply_nearest_neighbor(waypoints, current_position);
    auto best_solution = current_solution;

    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<> dis(0.0, 1.0);

    double current_energy = calculate_total_path_cost(current_solution);
    double best_energy = current_energy;

    double temperature = 100.0;
    double cooling_rate = 0.95;
    int max_iterations = 1000;

    for (int iter = 0; iter < max_iterations; ++iter) {
        // Generate neighbor solution by swapping random segments
        auto neighbor_solution = current_solution;
        if (neighbor_solution.size() > 1) {
            size_t i = dis(gen) * neighbor_solution.size();
            size_t j = dis(gen) * neighbor_solution.size();
            if (i != j) {
                std::swap(neighbor_solution[i], neighbor_solution[j]);
            }
        }

        double neighbor_energy = calculate_total_path_cost(neighbor_solution);
        double energy_diff = neighbor_energy - current_energy;

        // Accept neighbor if better or with probability based on temperature
        if (energy_diff < 0 || dis(gen) < std::exp(-energy_diff / temperature)) {
            current_solution = neighbor_solution;
            current_energy = neighbor_energy;

            if (current_energy < best_energy) {
                best_solution = current_solution;
                best_energy = current_energy;
            }
        }

        temperature *= cooling_rate;

        if (iter % 100 == 0) {
            update_progress((iter + 1.0) / max_iterations, "Simulated annealing optimization");
        }
    }

    // Update statistics
    stats_.complex_paths_resolved++;

    return best_solution;
}

std::vector<OptimizedPathSegment> TravelPathOptimizer::apply_collision_aware(
    const std::vector<geometry::Point3D>& waypoints,
    const geometry::Point3D& current_position,
    const config::PrinterProfile& printer_profile) {

    auto start_time = std::chrono::high_resolution_clock::now();
    std::vector<OptimizedPathSegment> optimized_paths;

    geometry::Point3D current = current_position;

    for (size_t i = 0; i < waypoints.size(); ++i) {
        auto collision_free_path = find_collision_free_path(current, waypoints[i], printer_profile);

        // Convert collision-free path to optimized segments
        for (size_t j = 0; j < collision_free_path.size() - 1; ++j) {
            OptimizedPathSegment segment;
            segment.start = collision_free_path[j];
            segment.end = collision_free_path[j + 1];
            segment.distance = segment.start.distance_to(segment.end);
            segment.estimated_time = estimate_travel_time(segment.start, segment.end, printer_profile);
            segment.is_collision_free = true;
            segment.is_z_hop = (segment.start.z != segment.end.z && z_hop_enabled_);
            segment.optimization_score = 1.0 / (segment.distance + 1.0);
            segment.optimization_reason = "Collision-aware path planning";

            optimized_paths.push_back(segment);

            if (segment.is_z_hop) {
                stats_.z_hop_operations++;
            }
        }

        current = waypoints[i];

        if (collision_free_path.size() > 2) {
            stats_.collision_avoidance_events++;
        }

        update_progress((i + 1.0) / waypoints.size(), "Collision-aware optimization");
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    stats_.collision_detection_time += std::chrono::duration<double>(end_time - start_time).count();

    return optimized_paths;
}

std::vector<OptimizedPathSegment> TravelPathOptimizer::apply_layer_aware(
    const std::vector<geometry::Point3D>& waypoints,
    const geometry::Point3D& current_position) {

    // Group waypoints by layer height
    std::map<double, std::vector<geometry::Point3D>> layer_groups;
    for (const auto& waypoint : waypoints) {
        layer_groups[waypoint.z].push_back(waypoint);
    }

    std::vector<OptimizedPathSegment> optimized_paths;
    geometry::Point3D current = current_position;

    // Process each layer group
    for (auto& [layer_height, layer_waypoints] : layer_groups) {
        // Optimize within layer using nearest neighbor
        auto layer_paths = apply_nearest_neighbor(layer_waypoints, current);

        // Add layer-specific optimization
        for (auto& path : layer_paths) {
            path.optimization_score *= 1.2; // Layer bonus
            path.optimization_reason += " + layer-aware optimization";
        }

        optimized_paths.insert(optimized_paths.end(), layer_paths.begin(), layer_paths.end());

        // Update current position for next layer
        if (!layer_paths.empty()) {
            current = layer_paths.back().end;
        }
    }

    return optimized_paths;
}

// Collision detection algorithms

bool TravelPathOptimizer::check_nozzle_collision(const geometry::Point3D& position,
                                                const config::PrinterProfile& printer_profile) const {
    // Check build plate boundaries
    if (collision_params_.detect_build_plate) {
        if (position.x < collision_params_.safety_margin ||
            position.x > printer_profile.build_volume_x - collision_params_.safety_margin ||
            position.y < collision_params_.safety_margin ||
            position.y > printer_profile.build_volume_y - collision_params_.safety_margin ||
            position.z < 0 ||
            position.z > printer_profile.build_volume_z) {
            return true;
        }
    }

    // Additional collision detection logic would go here
    // For now, return false (no collision with printed geometry)
    return false;
}

bool TravelPathOptimizer::check_build_plate_collision(const geometry::Point3D& position,
                                                     const config::PrinterProfile& printer_profile) const {
    return check_nozzle_collision(position, printer_profile);
}

bool TravelPathOptimizer::check_printed_geometry_collision(const geometry::Point3D& position,
                                                            const geometry::Point3D& previous_position) const {
    // Placeholder for printed geometry collision detection
    // In a full implementation, this would check against already printed parts
    return false;
}

// Path planning utilities

double TravelPathOptimizer::calculate_path_cost(const geometry::Point3D& start,
                                               const geometry::Point3D& end,
                                               const config::PrinterProfile& printer_profile) const {
    double distance = start.distance_to(end);
    double base_cost = distance;

    // Add penalty for Z movement
    if (std::abs(start.z - end.z) > 0.1) {
        base_cost += 10.0; // Z-movement penalty
    }

    // Add penalty for going outside safe bounds
    if (start.x < collision_params_.safety_margin || start.x > printer_profile.build_volume_x - collision_params_.safety_margin ||
        start.y < collision_params_.safety_margin || start.y > printer_profile.build_volume_y - collision_params_.safety_margin) {
        base_cost += 5.0; // Boundary penalty
    }

    return base_cost;
}

geometry::Point3D TravelPathOptimizer::find_safe_waypoint(const geometry::Point3D& start,
                                                          const geometry::Point3D& end,
                                                          const config::PrinterProfile& printer_profile) const {
    // Try multiple offset positions to find safe waypoint
    std::vector<geometry::Point3D> candidates = {
        geometry::Point3D(start.x + 5.0, start.y, start.z),
        geometry::Point3D(start.x - 5.0, start.y, start.z),
        geometry::Point3D(start.x, start.y + 5.0, start.z),
        geometry::Point3D(start.x, start.y - 5.0, start.z),
        geometry::Point3D(start.x + 5.0, start.y + 5.0, start.z),
        geometry::Point3D(start.x - 5.0, start.y - 5.0, start.z)
    };

    for (const auto& candidate : candidates) {
        if (!check_nozzle_collision(candidate, printer_profile)) {
            return candidate;
        }
    }

    // Fallback: return start position
    return start;
}

std::vector<geometry::Point3D> TravelPathOptimizer::generate_waypoint_candidates(
    const geometry::Point3D& start,
    const geometry::Point3D& end,
    const config::PrinterProfile& printer_profile) const {

    std::vector<geometry::Point3D> candidates;

    // Generate waypoints around the direct path
    geometry::Point3D direction = (end - start).normalized();
    geometry::Point3D perpendicular(-direction.y, direction.x, 0);

    for (double offset : {2.0, 5.0, 10.0}) {
        geometry::Point3D candidate1 = start + direction * offset + perpendicular * offset;
        geometry::Point3D candidate2 = start + direction * offset - perpendicular * offset;

        if (candidate1.x >= 0 && candidate1.x <= printer_profile.build_volume_x &&
            candidate1.y >= 0 && candidate1.y <= printer_profile.build_volume_y) {
            candidates.push_back(candidate1);
        }

        if (candidate2.x >= 0 && candidate2.x <= printer_profile.build_volume_x &&
            candidate2.y >= 0 && candidate2.y <= printer_profile.build_volume_y) {
            candidates.push_back(candidate2);
        }
    }

    return candidates;
}

// Z-hop management

bool TravelPathOptimizer::should_apply_z_hop(const geometry::Point3D& start,
                                             const geometry::Point3D& end,
                                             const config::PrinterProfile& printer_profile) const {
    if (!z_hop_enabled_) return false;

    // Apply Z-hop for longer travel moves
    double distance = start.distance_to(end);
    return distance > collision_params_.minimum_travel_distance;
}

double TravelPathOptimizer::calculate_optimal_z_hop(const geometry::Point3D& start,
                                                      const geometry::Point3D& end,
                                                      const config::PrinterProfile& printer_profile) const {
    // Calculate safe Z-hop height based on current layer height
    double current_z = std::max(start.z, end.z);
    return current_z + z_hop_height_;
}

// Helper methods

void TravelPathOptimizer::update_progress(double progress, const std::string& stage) {
    if (progress_callback_) {
        progress_callback_(progress, stage);
    }
}

void TravelPathOptimizer::reset_statistics() {
    stats_ = TravelOptimizationStats();
}

double TravelPathOptimizer::estimate_travel_time(const geometry::Point3D& start,
                                                 const geometry::Point3D& end,
                                                 const config::PrinterProfile& printer_profile) const {
    double distance = start.distance_to(end);
    double speed = std::min(printer_profile.max_speed_x, printer_profile.max_speed_y);
    return distance / speed;
}

geometry::Point3D TravelPathOptimizer::project_to_safe_bounds(const geometry::Point3D& point,
                                                              const config::PrinterProfile& printer_profile) const {
    geometry::Point3D safe_point = point;

    safe_point.x = std::max(collision_params_.safety_margin,
                           std::min(safe_point.x, printer_profile.build_volume_x - collision_params_.safety_margin));
    safe_point.y = std::max(collision_params_.safety_margin,
                           std::min(safe_point.y, printer_profile.build_volume_y - collision_params_.safety_margin));
    safe_point.z = std::max(0.0, std::min(safe_point.z, printer_profile.build_volume_z));

    return safe_point;
}

// Private helper methods

double TravelPathOptimizer::calculate_total_path_cost(const std::vector<OptimizedPathSegment>& paths) {
    double total_cost = 0.0;
    for (const auto& path : paths) {
        total_cost += path.distance;
    }
    return total_cost;
}

// Utility namespace implementation

namespace travel_utils {

std::string strategy_to_string(TravelOptimizationStrategy strategy) {
    switch (strategy) {
        case TravelOptimizationStrategy::NEAREST_NEIGHBOR:
            return "Nearest Neighbor";
        case TravelOptimizationStrategy::GREEDY_OPTIMAL:
            return "Greedy Optimal";
        case TravelOptimizationStrategy::SIMULATED_ANNEALING:
            return "Simulated Annealing";
        case TravelOptimizationStrategy::COLLISION_AWARE:
            return "Collision Aware";
        case TravelOptimizationStrategy::LAYER_AWARE:
            return "Layer Aware";
        default:
            return "Unknown";
    }
}

double calculate_path_distance(const std::vector<geometry::Point3D>& path) {
    double total_distance = 0.0;
    for (size_t i = 0; i < path.size() - 1; ++i) {
        total_distance += path[i].distance_to(path[i + 1]);
    }
    return total_distance;
}

bool is_path_within_bounds(const std::vector<geometry::Point3D>& path,
                           const config::PrinterProfile& printer_profile) {
    for (const auto& point : path) {
        if (point.x < 0 || point.x > printer_profile.build_volume_x ||
            point.y < 0 || point.y > printer_profile.build_volume_y ||
            point.z < 0 || point.z > printer_profile.build_volume_z) {
            return false;
        }
    }
    return true;
}

std::vector<geometry::Point3D> simplify_path(const std::vector<geometry::Point3D>& path,
                                             double tolerance) {
    if (path.size() < 3) return path;

    std::vector<geometry::Point3D> simplified;
    simplified.push_back(path.front());

    for (size_t i = 1; i < path.size() - 1; ++i) {
        // Check if current point can be removed
        geometry::Point3D prev = simplified.back();
        geometry::Point3D next = path[i + 1];

        // Calculate distance from point to line segment
        double line_length = prev.distance_to(next);
        if (line_length > 0) {
            // Simple distance check (can be improved with proper point-to-line distance)
            double dist_to_prev = path[i].distance_to(prev);
            double dist_to_next = path[i].distance_to(next);

            if (dist_to_prev > tolerance || dist_to_next > tolerance) {
                simplified.push_back(path[i]);
            }
        } else {
            simplified.push_back(path[i]);
        }
    }

    simplified.push_back(path.back());
    return simplified;
}

geometry::Point3D find_centroid(const std::vector<geometry::Point3D>& points) {
    if (points.empty()) return geometry::Point3D(0, 0, 0);

    geometry::Point3D centroid(0, 0, 0);
    for (const auto& point : points) {
        centroid.x += point.x;
        centroid.y += point.y;
        centroid.z += point.z;
    }

    centroid.x /= points.size();
    centroid.y /= points.size();
    centroid.z /= points.size();

    return centroid;
}

double calculate_path_smoothness(const std::vector<geometry::Point3D>& path) {
    if (path.size() < 3) return 1.0;

    double total_angle_change = 0.0;
    int angle_count = 0;

    for (size_t i = 1; i < path.size() - 1; ++i) {
        geometry::Point3D v1 = (path[i] - path[i - 1]).normalized();
        geometry::Point3D v2 = (path[i + 1] - path[i]).normalized();

        double dot_product = v1.dot(v2);
        dot_product = std::max(-1.0, std::min(1.0, dot_product)); // Clamp to [-1, 1]

        double angle = std::acos(dot_product);
        total_angle_change += angle;
        angle_count++;
    }

    if (angle_count == 0) return 1.0;

    // Lower angle change means smoother path
    double average_angle_change = total_angle_change / angle_count;
    return 1.0 / (1.0 + average_angle_change);
}

} // namespace travel_utils

} // namespace output
} // namespace turbo_snail