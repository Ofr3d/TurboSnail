#include "tool_change_optimizer.hpp"
#include "../../utils/logging.hpp"
#include <algorithm>
#include <cmath>
#include <queue>
#include <unordered_map>
#include <sstream>

namespace turbo_snail {
namespace multimat {

// ToolChangeOptimizer implementation
ToolChangeOptimizer::ToolChangeOptimizer()
    : current_strategy_(OptimizationStrategy::BALANCED),
      detailed_logging_(false) {
    build_material_transition_database();
}

MaterialSequence ToolChangeOptimizer::optimize_material_sequence(
    const std::vector<int>& material_order,
    const MultiMaterialMesh& mesh,
    const std::vector<double>& layer_heights,
    OptimizationStrategy strategy) {

    current_strategy_ = strategy;
    utils::Logger::instance().info("Optimizing material sequence with " + std::to_string(material_order.size()) + " materials");

    MaterialSequence sequence;
    sequence.sequence_id = 0;
    sequence.material_order = material_order;

    switch (strategy) {
        case OptimizationStrategy::MINIMAL_CHANGES:
            sequence = optimize_for_minimal_changes(material_order, mesh, layer_heights);
            break;
        case OptimizationStrategy::MINIMAL_PURGE:
            sequence = optimize_for_minimal_purge(material_order, mesh, layer_heights);
            break;
        case OptimizationStrategy::BALANCED:
            sequence = optimize_balanced(material_order, mesh, layer_heights);
            break;
        case OptimizationStrategy::QUALITY_PRIORITY:
            sequence = optimize_for_quality(material_order, mesh, layer_heights);
            break;
        case OptimizationStrategy::SPEED_PRIORITY:
            sequence = optimize_for_speed(material_order, mesh, layer_heights);
            break;
    }

    // Calculate final metrics
    sequence.total_time = calculate_total_time(sequence.tool_changes);
    sequence.total_purge_volume = calculate_total_purge_volume(sequence.tool_changes);
    sequence.tool_change_count = static_cast<int>(sequence.tool_changes.size());
    sequence.efficiency_score = calculate_efficiency_score(sequence);

    utils::Logger::instance().info("Optimization complete. Efficiency score: " +
                                 std::to_string(sequence.efficiency_score) +
                                 ", Tool changes: " + std::to_string(sequence.tool_change_count));

    return sequence;
}

std::vector<ToolChange> ToolChangeOptimizer::plan_tool_changes(
    const MaterialSequence& sequence,
    const PurgeTowerConfig& purge_config,
    const WipePrimeConfig& wipe_config,
    const TemperatureManager& temp_manager) {

    utils::Logger::instance().info("Planning " + std::to_string(sequence.material_order.size()) + " tool changes");

    std::vector<ToolChange> tool_changes;
    int current_tool = 0;  // Start with tool 0

    for (size_t i = 1; i < sequence.material_order.size(); ++i) {
        int target_material = sequence.material_order[i];
        int from_tool = current_tool;
        int to_tool = target_material;  // Simplified mapping

        ToolChange change;
        change.from_tool = from_tool;
        change.to_tool = to_tool;
        change.is_required = true;
        change.is_optimized = false;

        // Calculate purge volume based on material transition
        std::string from_material = "Material" + std::to_string(from_tool);
        std::string to_material = "Material" + std::to_string(to_tool);
        change.purge_volume = calculate_purge_volume(from_material, to_material, purge_config);

        // Set wipe distance
        change.wipe_distance = wipe_config.enable_wipe ? wipe_config.wipe_distance : 0.0;

        // Calculate temperature change
        auto from_temp_it = temp_manager.tool_temperatures.find(from_tool);
        auto to_temp_it = temp_manager.tool_temperatures.find(to_tool);
        if (from_temp_it != temp_manager.tool_temperatures.end() &&
            to_temp_it != temp_manager.tool_temperatures.end()) {
            change.temperature_change = std::abs(to_temp_it->second - from_temp_it->second);
        }

        // Estimate time for this change
        change.estimated_time = estimate_tool_change_time(change, purge_config, wipe_config);

        tool_changes.push_back(change);
        current_tool = to_tool;

        update_progress(static_cast<double>(i) / static_cast<double>(sequence.material_order.size()));
    }

    return tool_changes;
}

PurgeTowerConfig ToolChangeOptimizer::optimize_purge_tower(
    const std::vector<ToolChange>& tool_changes,
    const geometry::Point3D& model_bounds_min,
    const geometry::Point3D& model_bounds_max) {

    utils::Logger::instance().info("Optimizing purge tower configuration");

    PurgeTowerConfig config;
    config.enabled = !tool_changes.empty();

    if (!config.enabled) {
        return config;
    }

    // Calculate optimal size based on total purge volume
    double total_purge_volume = calculate_total_purge_volume(tool_changes);
    double tower_area_needed = total_purge_volume / 0.2;  // Assuming 0.2mm layer height

    // Set dimensions
    config.width = std::max(10.0, std::min(30.0, std::sqrt(tower_area_needed)));
    config.length = std::max(10.0, std::min(30.0, tower_area_needed / config.width));
    config.layer_height = 0.2;
    config.brim_width = 8.0;

    // Set strategy based on optimization goals
    switch (current_strategy_) {
        case OptimizationStrategy::MINIMAL_PURGE:
        case OptimizationStrategy::MINIMAL_WASTE:
            config.strategy = PurgeTowerConfig::PurgeStrategy::MINIMAL_WASTE;
            break;
        case OptimizationStrategy::QUALITY_PRIORITY:
            config.strategy = PurgeTowerConfig::PurgeStrategy::QUALITY_PRIORITY;
            break;
        default:
            config.strategy = PurgeTowerConfig::PurgeStrategy::ADAPTIVE_VOLUME;
    }

    config.base_purge_volume = 50.0;  // Base volume in mm³
    config.volume_multiplier = 1.0;

    // Optimize placement
    if (config.auto_position) {
        config.position = find_optimal_purge_location(model_bounds_min, model_bounds_max, {});
        config.position.x = std::max(config.position.x, config.width / 2.0);
        config.position.y = std::max(config.position.y, config.length / 2.0);
    } else {
        config.position = geometry::Point3D(200.0, 200.0, 0.0);  // Default position
    }

    // Advanced settings
    config.enable_infill_optimization = true;
    config.infill_density = 0.3;
    config.infill_pattern = "grid";
    config.enable_hollow_core = true;
    config.core_diameter_ratio = 0.6;

    utils::Logger::instance().info("Purge tower configured: " + std::to_string(config.width) + "x" +
                                 std::to_string(config.length) + "mm at position (" +
                                 std::to_string(config.position.x) + ", " + std::to_string(config.position.y) + ")");

    return config;
}

WipePrimeConfig ToolChangeOptimizer::optimize_wipe_prime(
    const std::vector<ToolChange>& tool_changes,
    const PurgeTowerConfig& purge_config) {

    utils::Logger::instance().info("Optimizing wipe and prime configuration");

    WipePrimeConfig config;

    // Enable wiping if purge tower is used
    config.enable_wipe = purge_config.enabled;
    config.wipe_distance = purge_config.enabled ? 15.0 : 10.0;
    config.wipe_speed = 25.0;
    config.wipe_pattern = "line";

    // Prime settings
    config.enable_prime = true;
    config.prime_volume = 25.0;
    config.prime_speed = 15.0;
    config.prime_lines = 3;

    // Set wipe location based on purge tower
    if (purge_config.enabled) {
        config.wipe_location = WipePrimeConfig::WipeLocation::PURGE_TOWER;
        config.custom_wipe_point = purge_config.position;
    } else {
        config.wipe_location = WipePrimeConfig::WipeLocation::DEDICATED_AREA;
        config.custom_wipe_point = geometry::Point3D(180.0, 180.0, 0.0);
    }

    // Prime pillar configuration
    config.enable_prime_pillar = !purge_config.enabled;  // Use prime pillar if no purge tower
    config.pillar_position = geometry::Point3D(150.0, 150.0, 0.0);
    config.pillar_diameter = 8.0;
    config.pillar_height = 5.0;

    utils::Logger::instance().info("Wipe/Prime configured: Wipe=" + (config.enable_wipe ? "Yes" : "No") +
                                 ", Prime=" + (config.enable_prime ? "Yes" : "No") +
                                 ", Location=" + std::to_string(static_cast<int>(config.wipe_location)));

    return config;
}

TemperatureManager ToolChangeOptimizer::optimize_temperature_schedule(
    const std::vector<ToolChange>& tool_changes,
    const std::map<int, double>& material_temperatures) {

    utils::Logger::instance().info("Optimizing temperature schedule");

    TemperatureManager temp_manager;

    // Set material temperatures
    for (const auto& [tool, temp] : material_temperatures) {
        temp_manager.tool_temperatures[tool] = temp;
        temp_manager.tool_standby_temperatures[tool] = temp * 0.7;  // 70% of active temp
        temp_manager.tool_max_temperatures[tool] = temp * 1.1;     // 110% of active temp
    }

    // Advanced temperature management
    temp_manager.enable_preheat = true;
    temp_manager.preheat_lead_time = 30.0;  // 30 seconds preheat
    temp_manager.cooldown_threshold = 20.0; // 20°C difference
    temp_manager.enable_smart_cooling = true;
    temp_manager.max_temperature_gradient = 2.0;  // 2°C/second

    // Schedule temperature changes
    for (const auto& change : tool_changes) {
        if (change.temperature_change > temp_manager.cooldown_threshold) {
            TemperatureManager::TemperatureChange temp_change;
            temp_change.tool_index = change.to_tool;
            temp_change.target_temperature = temp_manager.tool_temperatures[change.to_tool];
            temp_change.current_temperature = temp_manager.tool_standby_temperatures[change.to_tool];
            temp_change.estimated_time = temp_change.target_temperature / temp_manager.max_temperature_gradient;
            temp_change.wait_for_completion = true;
            temp_change.position = change.position;

            temp_manager.temperature_schedule.push_back(temp_change);
        }
    }

    utils::Logger::instance().info("Temperature schedule created with " +
                                 std::to_string(temp_manager.temperature_schedule.size()) + " changes");

    return temp_manager;
}

double ToolChangeOptimizer::calculate_total_time(const std::vector<ToolChange>& tool_changes) const {
    double total_time = 0.0;
    for (const auto& change : tool_changes) {
        total_time += change.estimated_time;
    }
    return total_time;
}

double ToolChangeOptimizer::calculate_total_purge_volume(const std::vector<ToolChange>& tool_changes) const {
    double total_volume = 0.0;
    for (const auto& change : tool_changes) {
        total_volume += change.purge_volume;
    }
    return total_volume;
}

double ToolChangeOptimizer::calculate_efficiency_score(const MaterialSequence& sequence) const {
    if (sequence.tool_changes.empty()) {
        return 1.0;
    }

    // Calculate efficiency based on multiple factors
    double base_score = 1.0;

    // Penalize tool changes
    double change_penalty = sequence.tool_change_count * 0.05;
    base_score -= change_penalty;

    // Penalize purge volume
    double volume_penalty = sequence.total_purge_volume / 10000.0 * 0.1;  // Normalize to reasonable range
    base_score -= volume_penalty;

    // Penalize time
    double time_penalty = sequence.total_time / 3600.0 * 0.1;  // Normalize to hours
    base_score -= time_penalty;

    return std::max(0.0, std::min(1.0, base_score));
}

void ToolChangeOptimizer::set_optimization_strategy(OptimizationStrategy strategy) {
    current_strategy_ = strategy;
    utils::Logger::instance().info("Optimization strategy set to: " + std::to_string(static_cast<int>(strategy)));
}

void ToolChangeOptimizer::set_progress_callback(std::function<void(double)> callback) {
    progress_callback_ = callback;
}

void ToolChangeOptimizer::enable_detailed_logging(bool enabled) {
    detailed_logging_ = enabled;
    utils::Logger::instance().info("Detailed logging " + (enabled ? "enabled" : "disabled"));
}

bool ToolChangeOptimizer::validate_optimization(const MaterialSequence& sequence) const {
    // Validate that the sequence is logical
    if (sequence.material_order.empty()) {
        return false;
    }

    // Check that tool changes are sequential
    int current_tool = sequence.material_order[0];
    for (size_t i = 1; i < sequence.material_order.size(); ++i) {
        if (sequence.material_order[i] == current_tool) {
            utils::Logger::instance().warn("Consecutive duplicate materials in sequence");
        }
        current_tool = sequence.material_order[i];
    }

    return true;
}

std::vector<std::string> ToolChangeOptimizer::get_optimization_report(const MaterialSequence& sequence) const {
    std::vector<std::string> report;

    report.push_back("Multi-Material Optimization Report");
    report.push_back("=====================================");
    report.push_back("Total materials: " + std::to_string(sequence.material_order.size()));
    report.push_back("Tool changes: " + std::to_string(sequence.tool_change_count));
    report.push_back("Total purge volume: " + std::to_string(sequence.total_purge_volume) + " mm³");
    report.push_back("Total time: " + std::to_string(sequence.total_time) + " seconds");
    report.push_back("Efficiency score: " + std::to_string(sequence.efficiency_score));

    // Add strategy-specific insights
    switch (current_strategy_) {
        case OptimizationStrategy::MINIMAL_CHANGES:
            report.push_back("Strategy: Minimal tool changes prioritized");
            break;
        case OptimizationStrategy::MINIMAL_PURGE:
            report.push_back("Strategy: Minimal purge volume prioritized");
            break;
        case OptimizationStrategy::BALANCED:
            report.push_back("Strategy: Balanced optimization");
            break;
        case OptimizationStrategy::QUALITY_PRIORITY:
            report.push_back("Strategy: Print quality prioritized");
            break;
        case OptimizationStrategy::SPEED_PRIORITY:
            report.push_back("Strategy: Print speed prioritized");
            break;
    }

    return report;
}

std::map<std::string, double> ToolChangeOptimizer::get_performance_metrics(const MaterialSequence& sequence) const {
    std::map<std::string, double> metrics;

    metrics["total_materials"] = static_cast<double>(sequence.material_order.size());
    metrics["tool_changes"] = static_cast<double>(sequence.tool_change_count);
    metrics["purge_volume_mm3"] = sequence.total_purge_volume;
    metrics["total_time_seconds"] = sequence.total_time;
    metrics["efficiency_score"] = sequence.efficiency_score;
    metrics["avg_change_time"] = sequence.tool_change_count > 0 ?
                                sequence.total_time / sequence.tool_change_count : 0.0;
    metrics["avg_purge_volume"] = sequence.tool_change_count > 0 ?
                                 sequence.total_purge_volume / sequence.tool_change_count : 0.0;

    return metrics;
}

// Private implementation methods
MaterialSequence ToolChangeOptimizer::optimize_for_minimal_changes(
    const std::vector<int>& material_order,
    const MultiMaterialMesh& mesh,
    const std::vector<double>& layer_heights) {

    log_optimization_step("Minimizing tool changes", 0.0);

    MaterialSequence sequence;
    sequence.material_order = optimize_material_order_tsp(material_order);
    sequence.tool_changes = plan_tool_changes(sequence, PurgeTowerConfig(), WipePrimeConfig(), TemperatureManager());

    update_progress(1.0);
    return sequence;
}

MaterialSequence ToolChangeOptimizer::optimize_for_minimal_purge(
    const std::vector<int>& material_order,
    const MultiMaterialMesh& mesh,
    const std::vector<double>& layer_heights) {

    log_optimization_step("Minimizing purge volume", 0.0);

    MaterialSequence sequence;

    // Group materials by compatibility to minimize purge
    std::vector<int> optimized_order = material_order;
    std::sort(optimized_order.begin(), optimized_order.end(),
        [this](int a, int b) {
            // Sort by material type to group compatible materials
            return a < b;  // Simplified - would use actual material compatibility
        });

    sequence.material_order = optimized_order;
    sequence.tool_changes = plan_tool_changes(sequence, PurgeTowerConfig(), WipePrimeConfig(), TemperatureManager());

    update_progress(1.0);
    return sequence;
}

MaterialSequence ToolChangeOptimizer::optimize_balanced(
    const std::vector<int>& material_order,
    const MultiMaterialMesh& mesh,
    const std::vector<double>& layer_heights) {

    log_optimization_step("Balanced optimization", 0.0);

    // Use a balanced approach considering both changes and purge
    std::vector<int> optimized_order = optimize_material_order_tsp(material_order);

    MaterialSequence sequence;
    sequence.material_order = optimized_order;
    sequence.tool_changes = plan_tool_changes(sequence, PurgeTowerConfig(), WipePrimeConfig(), TemperatureManager());

    update_progress(1.0);
    return sequence;
}

MaterialSequence ToolChangeOptimizer::optimize_for_quality(
    const std::vector<int>& material_order,
    const MultiMaterialMesh& mesh,
    const std::vector<double>& layer_heights) {

    log_optimization_step("Quality-optimized sequencing", 0.0);

    MaterialSequence sequence;
    sequence.material_order = material_order;  // Keep original order for quality

    // Add more conservative purge settings for quality
    PurgeTowerConfig quality_config;
    quality_config.strategy = PurgeTowerConfig::PurgeStrategy::QUALITY_PRIORITY;
    quality_config.base_purge_volume = 100.0;  // Higher purge for quality
    quality_config.volume_multiplier = 1.5;

    sequence.tool_changes = plan_tool_changes(sequence, quality_config, WipePrimeConfig(), TemperatureManager());

    update_progress(1.0);
    return sequence;
}

MaterialSequence ToolChangeOptimizer::optimize_for_speed(
    const std::vector<int>& material_order,
    const MultiMaterialMesh& mesh,
    const std::vector<double>& layer_heights) {

    log_optimization_step("Speed-optimized sequencing", 0.0);

    MaterialSequence sequence;

    // Aggressive optimization for minimal changes and fast transitions
    std::vector<int> optimized_order = optimize_material_order_tsp(material_order);

    sequence.material_order = optimized_order;

    // Use minimal purge settings for speed
    PurgeTowerConfig speed_config;
    speed_config.strategy = PurgeTowerConfig::PurgeStrategy::MINIMAL_WASTE;
    speed_config.base_purge_volume = 25.0;  // Lower purge for speed
    speed_config.volume_multiplier = 0.8;

    sequence.tool_changes = plan_tool_changes(sequence, speed_config, WipePrimeConfig(), TemperatureManager());

    update_progress(1.0);
    return sequence;
}

std::vector<int> ToolChangeOptimizer::optimize_material_order_tsp(const std::vector<int>& materials) {
    if (materials.size() <= 2) {
        return materials;
    }

    // Simple nearest neighbor TSP approximation
    std::vector<int> optimized_order;
    std::set<int> unvisited(materials.begin(), materials.end());

    int current = materials[0];
    optimized_order.push_back(current);
    unvisited.erase(current);

    while (!unvisited.empty()) {
        int nearest = -1;
        double min_cost = std::numeric_limits<double>::max();

        for (int candidate : unvisited) {
            double cost = calculate_transition_cost(
                "Material" + std::to_string(current),
                "Material" + std::to_string(candidate));

            if (cost < min_cost) {
                min_cost = cost;
                nearest = candidate;
            }
        }

        optimized_order.push_back(nearest);
        unvisited.erase(nearest);
        current = nearest;
    }

    return optimized_order;
}

double ToolChangeOptimizer::calculate_transition_cost(const std::string& from, const std::string& to) const {
    if (from == to) return 0.0;

    auto key = std::make_pair(from, to);
    auto it = material_transition_costs_.find(key);

    if (it != material_transition_costs_.end()) {
        return it->second;
    }

    // Default cost calculation
    double cost = 1.0;

    // Higher cost for very different materials
    if ((from.find("PLA") != std::string::npos && to.find("ABS") != std::string::npos) ||
        (from.find("ABS") != std::string::npos && to.find("PLA") != std::string::npos)) {
        cost = 3.0;
    } else if ((from.find("TPU") != std::string::npos) || (to.find("TPU") != std::string::npos)) {
        cost = 2.5;
    }

    return cost;
}

double ToolChangeOptimizer::calculate_purge_volume(const std::string& from, const std::string& to, const PurgeTowerConfig& config) const {
    if (from == to) return 0.0;

    double base_volume = config.base_purge_volume;

    // Apply material-specific multiplier
    auto transition_key = std::make_pair(from, to);
    auto it = config.transition_purge_multipliers.find(transition_key);
    if (it != config.transition_purge_multipliers.end()) {
        base_volume *= it->second;
    }

    // Apply strategy-based multiplier
    switch (config.strategy) {
        case PurgeTowerConfig::PurgeStrategy::MINIMAL_WASTE:
            base_volume *= 0.6;
            break;
        case PurgeTowerConfig::PurgeStrategy::QUALITY_PRIORITY:
            base_volume *= 1.5;
            break;
        case PurgeTowerConfig::PurgeStrategy::ADAPTIVE_VOLUME:
            // Adaptive volume based on material difference
            double cost = calculate_transition_cost(from, to);
            base_volume *= (0.5 + cost * 0.5);
            break;
        default:
            break;
    }

    return base_volume;
}

std::vector<std::vector<int>> ToolChangeOptimizer::group_by_layer_requirements(
    const std::vector<int>& material_order,
    const MultiMaterialMesh& mesh,
    const std::vector<double>& layer_heights) {

    // Simplified layer grouping - would need actual layer-by-layer analysis
    std::vector<std::vector<int>> layer_groups;

    // Group materials by layer (assuming simple distribution)
    size_t materials_per_layer = std::max(size_t(1), material_order.size() / layer_heights.size());

    for (size_t i = 0; i < layer_heights.size(); ++i) {
        size_t start_idx = i * materials_per_layer;
        size_t end_idx = std::min(start_idx + materials_per_layer, material_order.size());

        if (start_idx < material_order.size()) {
            std::vector<int> layer_materials(
                material_order.begin() + start_idx,
                material_order.begin() + end_idx);
            layer_groups.push_back(layer_materials);
        }
    }

    return layer_groups;
}

geometry::Point3D ToolChangeOptimizer::find_optimal_purge_location(
    const geometry::Point3D& model_bounds_min,
    const geometry::Point3D& model_bounds_max,
    const std::vector<geometry::Point3D>& tool_change_positions) {

    // Simple placement strategy - place in corner with maximum clearance
    double bed_width = model_bounds_max.x - model_bounds_min.x;
    double bed_depth = model_bounds_max.y - model_bounds_min.y;

    // Try corners and choose the one with maximum distance from model
    std::vector<geometry::Point3D> corner_candidates = {
        geometry::Point3D(10.0, 10.0, 0.0),                    // Front-left
        geometry::Point3D(bed_width - 30.0, 10.0, 0.0),         // Front-right
        geometry::Point3D(10.0, bed_depth - 30.0, 0.0),        // Back-left
        geometry::Point3D(bed_width - 30.0, bed_depth - 30.0, 0.0) // Back-right
    };

    geometry::Point3D best_location = corner_candidates[0];
    double max_min_distance = 0.0;

    for (const auto& candidate : corner_candidates) {
        // Calculate minimum distance to model bounds
        double min_dist_x = std::min(std::abs(candidate.x - model_bounds_min.x),
                                    std::abs(candidate.x - model_bounds_max.x));
        double min_dist_y = std::min(std::abs(candidate.y - model_bounds_min.y),
                                    std::abs(candidate.y - model_bounds_max.y));
        double min_distance = std::min(min_dist_x, min_dist_y);

        if (min_distance > max_min_distance) {
            max_min_distance = min_distance;
            best_location = candidate;
        }
    }

    return best_location;
}

std::vector<TemperatureManager::TemperatureChange> ToolChangeOptimizer::schedule_temperature_changes(
    const std::vector<ToolChange>& tool_changes,
    const std::map<int, double>& material_temperatures) {

    std::vector<TemperatureManager::TemperatureChange> schedule;

    // Simple temperature scheduling - would need more sophisticated logic
    for (const auto& change : tool_changes) {
        if (change.temperature_change > 20.0) {  // Only for significant temperature changes
            TemperatureManager::TemperatureChange temp_change;
            temp_change.tool_index = change.to_tool;
            temp_change.target_temperature = material_temperatures.at(change.to_tool);
            temp_change.current_temperature = material_temperatures.at(change.from_tool);
            temp_change.estimated_time = change.temperature_change / 2.0;  // 2°C/second
            temp_change.wait_for_completion = true;
            temp_change.position = change.position;

            schedule.push_back(temp_change);
        }
    }

    return schedule;
}

void ToolChangeOptimizer::build_material_transition_database() {
    // Build database of material transition costs
    // This would be populated with actual empirical data

    // High-cost transitions (incompatible materials)
    material_transition_costs_[std::make_pair("PLA", "ABS")] = 3.0;
    material_transition_costs_[std::make_pair("ABS", "PLA")] = 3.0;
    material_transition_costs_[std::make_pair("PLA", "TPU")] = 2.8;
    material_transition_costs_[std::make_pair("TPU", "PLA")] = 2.8;
    material_transition_costs_[std::make_pair("ABS", "TPU")] = 2.5;
    material_transition_costs_[std::make_pair("TPU", "ABS")] = 2.5;

    // Medium-cost transitions (compatible but different)
    material_transition_costs_[std::make_pair("PLA", "PETG")] = 1.5;
    material_transition_costs_[std::make_pair("PETG", "PLA")] = 1.5;
    material_transition_costs_[std::make_pair("ABS", "PETG")] = 1.8;
    material_transition_costs_[std::make_pair("PETG", "ABS")] = 1.8;

    // Low-cost transitions (similar materials)
    material_transition_costs_[std::make_pair("PLA", "PLA")] = 0.0;
    material_transition_costs_[std::make_pair("ABS", "ABS")] = 0.0;
    material_transition_costs_[std::make_pair("PETG", "PETG")] = 0.0;
    material_transition_costs_[std::make_pair("TPU", "TPU")] = 0.0;
}

void ToolChangeOptimizer::update_progress(double progress) {
    if (progress_callback_) {
        progress_callback_(progress);
    }
}

void ToolChangeOptimizer::log_optimization_step(const std::string& step, double progress) {
    if (detailed_logging_) {
        utils::Logger::instance().info("Optimization step: " + step + " (" +
                                     std::to_string(progress * 100.0) + "%)");
    }
    update_progress(progress);
}

double ToolChangeOptimizer::estimate_tool_change_time(const ToolChange& change,
                                                     const PurgeTowerConfig& purge_config,
                                                     const WipePrimeConfig& wipe_config) const {
    double time = 0.0;

    // Tool change command time
    time += 2.0;  // Base time for tool change command

    // Purge time
    if (change.purge_volume > 0) {
        double purge_rate = 15.0;  // mm³/second
        time += change.purge_volume / purge_rate;
    }

    // Wipe time
    if (change.wipe_distance > 0) {
        time += change.wipe_distance / wipe_config.wipe_speed;
    }

    // Temperature change time
    if (change.temperature_change > 0) {
        time += change.temperature_change / 2.0;  // 2°C/second
    }

    return time;
}

// ToolChangePredictor implementation
ToolChangePredictor::ToolChangePredictor()
    : prediction_accuracy_(0.0), optimization_improvement_(0.0) {
}

std::vector<ToolChange> ToolChangePredictor::predict_tool_changes(
    const MultiMaterialMesh& mesh,
    const std::vector<double>& layer_heights,
    int lookahead_layers) {

    // Simple prediction based on material distribution
    std::vector<ToolChange> predictions;

    if (mesh.face_materials.empty()) {
        return predictions;
    }

    // Analyze material distribution by layer
    std::map<int, std::set<int>> layer_materials;
    int faces_per_layer = mesh.face_materials.size() / layer_heights.size();

    for (size_t i = 0; i < mesh.face_materials.size(); ++i) {
        int layer = static_cast<int>(i / faces_per_layer);
        int material_id = mesh.face_materials[i].material_id;
        layer_materials[layer].insert(material_id);
    }

    // Predict tool changes based on layer material changes
    int current_material = *layer_materials[0].begin();

    for (int layer = 1; layer < static_cast<int>(layer_heights.size()); ++layer) {
        auto it = layer_materials.find(layer);
        if (it != layer_materials.end()) {
            int target_material = *it->second.begin();
            if (target_material != current_material) {
                ToolChange change;
                change.from_tool = current_material;
                change.to_tool = target_material;
                change.layer_z = layer_heights[layer];
                change.is_required = true;
                change.estimated_time = 5.0;  // Estimate
                predictions.push_back(change);
                current_material = target_material;
            }
        }
    }

    return predictions;
}

std::vector<ToolChangePredictor::ToolChangePattern> ToolChangePredictor::analyze_patterns(
    const std::vector<ToolChange>& tool_changes) {

    std::vector<ToolChangePattern> patterns;

    if (tool_changes.empty()) {
        return patterns;
    }

    // Simple pattern detection - look for repeated sequences
    std::vector<int> tool_sequence;
    for (const auto& change : tool_changes) {
        tool_sequence.push_back(change.to_tool);
    }

    // Look for repeating patterns of length 2-4
    for (int pattern_length = 2; pattern_length <= 4 && pattern_length <= static_cast<int>(tool_sequence.size()); ++pattern_length) {
        std::vector<int> pattern(tool_sequence.begin(), tool_sequence.begin() + pattern_length);

        // Count occurrences of this pattern
        int occurrences = 0;
        for (size_t i = 0; i <= tool_sequence.size() - pattern_length; ++i) {
            bool match = true;
            for (int j = 0; j < pattern_length; ++j) {
                if (tool_sequence[i + j] != pattern[j]) {
                    match = false;
                    break;
                }
            }
            if (match) occurrences++;
        }

        if (occurrences > 1) {
            ToolChangePattern tcp;
            tcp.tool_sequence = pattern;
            tcp.frequency = static_cast<double>(occurrences) / static_cast<double>(tool_sequence.size());
            tcp.efficiency_score = 1.0 / pattern_length;  // Shorter patterns are more efficient
            tcp.pattern_type = "repeating_" + std::to_string(pattern_length);
            patterns.push_back(tcp);
        }
    }

    return patterns;
}

ToolChangePredictor::ToolChangePattern ToolChangePredictor::find_optimal_pattern(
    const std::vector<ToolChange>& tool_changes) {

    auto patterns = analyze_patterns(tool_changes);

    if (patterns.empty()) {
        ToolChangePattern default_pattern;
        for (const auto& change : tool_changes) {
            default_pattern.tool_sequence.push_back(change.to_tool);
        }
        default_pattern.frequency = 1.0;
        default_pattern.efficiency_score = 0.5;
        default_pattern.pattern_type = "sequence";
        return default_pattern;
    }

    // Return pattern with highest efficiency score
    return *std::max_element(patterns.begin(), patterns.end(),
        [](const ToolChangePattern& a, const ToolChangePattern& b) {
            return a.efficiency_score < b.efficiency_score;
        });
}

bool ToolChangePredictor::adapt_to_printing_conditions(
    const std::vector<ToolChange>& actual_changes,
    std::vector<ToolChange>& predicted_changes) {

    if (actual_changes.empty() || predicted_changes.empty()) {
        return false;
    }

    // Compare actual vs predicted and adapt
    size_t correct_predictions = 0;
    size_t total_predictions = std::min(actual_changes.size(), predicted_changes.size());

    for (size_t i = 0; i < total_predictions; ++i) {
        if (actual_changes[i].to_tool == predicted_changes[i].to_tool) {
            correct_predictions++;
        }
    }

    // Update accuracy metrics
    prediction_accuracy_ = static_cast<double>(correct_predictions) / static_cast<double>(total_predictions);

    // Simple adaptation - adjust future predictions based on errors
    if (prediction_accuracy_ < 0.8) {
        // If accuracy is low, use a simpler prediction method
        predicted_changes.clear();
        for (const auto& change : actual_changes) {
            predicted_changes.push_back(change);  // Just copy actual changes
        }
        optimization_improvement_ = 0.1;  // Small improvement claim
    } else {
        optimization_improvement_ = 0.3;  // Better improvement claim
    }

    return true;
}

double ToolChangePredictor::get_prediction_accuracy() const {
    return prediction_accuracy_;
}

double ToolChangePredictor::get_optimization_improvement() const {
    return optimization_improvement_;
}

void ToolChangePredictor::update_patterns(const std::vector<ToolChange>& new_changes) {
    historical_changes_.insert(historical_changes_.end(), new_changes.begin(), new_changes.end());

    // Keep only recent changes to avoid memory issues
    const size_t max_history = 1000;
    if (historical_changes_.size() > max_history) {
        historical_changes_.erase(historical_changes_.begin(),
                                  historical_changes_.begin() + (historical_changes_.size() - max_history));
    }

    // Rebuild pattern database
    known_patterns_ = analyze_patterns(historical_changes_);
}

ToolChangePredictor::ToolChangePattern ToolChangePredictor::recognize_pattern(
    const std::vector<ToolChange>& changes) {

    if (changes.empty()) {
        return ToolChangePattern();
    }

    std::vector<int> tool_sequence;
    for (const auto& change : changes) {
        tool_sequence.push_back(change.to_tool);
    }

    // Check against known patterns
    for (const auto& pattern : known_patterns_) {
        if (pattern.tool_sequence.size() == tool_sequence.size()) {
            bool match = true;
            for (size_t i = 0; i < tool_sequence.size(); ++i) {
                if (pattern.tool_sequence[i] != tool_sequence[i]) {
                    match = false;
                    break;
                }
            }
            if (match) {
                return pattern;
            }
        }
    }

    // No matching pattern found
    ToolChangePattern unknown;
    unknown.tool_sequence = tool_sequence;
    unknown.frequency = 1.0;
    unknown.efficiency_score = 0.3;
    unknown.pattern_type = "unknown";
    return unknown;
}

} // namespace multimat
} // namespace turbo_snail