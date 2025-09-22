#include "multi_material_gcode_generator.hpp"
#include "../utils/logging.hpp"
#include <algorithm>
#include <sstream>
#include <iomanip>
#include <cmath>

namespace turbo_snail {
namespace output {

// MultiMaterialGCodeSettings implementation
bool MultiMaterialGCodeSettings::validate() const {
    if (!enable_multi_material) {
        return true;  // Single material is always valid
    }

    if (max_tools <= 0) {
        return false;
    }

    // Validate material profiles
    for (const auto& [tool_id, profile] : material_profiles) {
        if (tool_id < 0 || tool_id >= max_tools) {
            return false;
        }
    }

    // Validate temperatures
    for (const auto& [tool_id, temp] : tool_temperatures) {
        if (temp < 150.0 || temp > 500.0) {
            return false;
        }
    }

    return true;
}

std::vector<std::string> MultiMaterialGCodeSettings::get_validation_errors() const {
    std::vector<std::string> errors;

    if (enable_multi_material && max_tools <= 0) {
        errors.push_back("Max tools must be positive when multi-material is enabled");
    }

    for (const auto& [tool_id, profile] : material_profiles) {
        if (tool_id < 0 || tool_id >= max_tools) {
            errors.push_back("Tool ID " + std::to_string(tool_id) + " is out of range");
        }
    }

    for (const auto& [tool_id, temp] : tool_temperatures) {
        if (temp < 150.0 || temp > 500.0) {
            errors.push_back("Tool " + std::to_string(tool_id) + " has invalid temperature: " + std::to_string(temp));
        }
    }

    return errors;
}

// MultiMaterialGCodeGenerator implementation
MultiMaterialGCodeGenerator::MultiMaterialGCodeGenerator()
    : current_tool_(0),
      tool_change_optimizer_(std::make_unique<multimat::ToolChangeOptimizer>()),
      tool_change_predictor_(std::make_unique<multimat::ToolChangePredictor>()) {

    // Initialize default tool states
    for (int i = 0; i < 4; ++i) {
        current_temperatures_[i] = 200.0;
        tool_is_ready_[i] = false;
        material_usage_mm_[i] = 0.0;
        material_usage_grams_[i] = 0.0;
    }
}

MultiMaterialGCodeResult MultiMaterialGCodeGenerator::generate_multi_material_gcode(
    const std::vector<geometry::Polygons>& layer_contours,
    const std::vector<double>& layer_heights,
    const multimat::MultiMaterialMesh& mesh,
    const MultiMaterialGCodeSettings& settings) {

    utils::Logger::instance().info("Generating multi-material G-code for " +
                                 std::to_string(mesh.total_materials) + " materials");

    current_settings_ = settings;
    current_mesh_ = mesh;
    current_result_ = MultiMaterialGCodeResult();

    // Validate setup
    std::vector<std::string> validation_errors;
    if (!validate_multi_material_setup(mesh, settings, validation_errors)) {
        current_result_.success = false;
        current_result_.error_message = "Validation failed: " + validation_errors[0];
        return current_result_;
    }

    // Start G-code generation
    generate_multi_material_header(settings);

    if (settings.enable_multi_material) {
        // Optimize material sequence and tool changes
        std::vector<int> material_order;
        for (const auto& material_name : mesh.material_names) {
            material_order.push_back(&material_name - &mesh.material_names[0]);
        }

        multimat::MaterialSequence sequence = optimize_material_sequence(material_order, mesh, layer_heights);
        std::vector<multimat::ToolChange> tool_changes = optimize_tool_changes(sequence, settings);

        current_result_.tool_changes = tool_changes;

        // Generate purge tower if enabled
        if (settings.enable_purge_tower) {
            generate_purge_tower_gcode(settings.purge_tower_config, layer_heights);
        }

        // Generate main print with multi-material support
        for (size_t layer_idx = 0; layer_idx < layer_contours.size(); ++layer_idx) {
            double layer_z = layer_heights[layer_idx];
            const auto& contours = layer_contours[layer_idx];

            generate_multi_material_layer(contours, layer_z, layer_idx, sequence.material_order, settings);
            update_optimization_progress(static_cast<double>(layer_idx) / static_cast<double>(layer_contours.size()),
                                         "Generating layer " + std::to_string(layer_idx + 1));
        }
    } else {
        // Single material fallback
        for (size_t layer_idx = 0; layer_idx < layer_contours.size(); ++layer_idx) {
            double layer_z = layer_heights[layer_idx];
            const auto& contours = layer_contours[layer_idx];

            generate_layer(contours, layer_z, layer_idx, settings);
        }
    }

    generate_multi_material_footer(settings);

    // Calculate enhanced statistics
    calculate_enhanced_material_usage(layer_contours, layer_heights, mesh);

    // Finalize result
    current_result_.gcode = gcode_stream_.str();
    current_result_.success = true;
    current_result_.total_lines = std::count(current_result_.gcode.begin(), current_result_.gcode.end(), '\n');
    current_result_.layer_count = static_cast<size_t>(layer_heights.size());

    // Calculate tool change statistics
    current_result_.total_tool_change_time = calculate_total_time(current_result_.tool_changes);
    current_result_.average_tool_change_time = current_result_.tool_changes.empty() ? 0.0 :
        current_result_.total_tool_change_time / static_cast<double>(current_result_.tool_changes.size());

    // Calculate material costs and other statistics
    for (const auto& [material_id, usage_mm] : material_usage_mm_) {
        auto profile_it = settings.material_profiles.find(material_id);
        if (profile_it != settings.material_profiles.end()) {
            double weight = calculate_material_weight(material_id, usage_mm);
            double cost = multi_material_gcode_utils::calculate_material_cost(profile_it->second, usage_mm);

            current_result_.material_usage_mm[material_id] = usage_mm;
            current_result_.material_usage_grams[material_id] = weight;
            current_result_.material_cost[material_id] = cost;
            current_result_.filament_used += usage_mm;
            current_result_.filament_cost += cost;
        }
    }

    utils::Logger::instance().info("Multi-material G-code generation complete. " +
                                 std::to_string(current_result_.tool_changes.size()) + " tool changes planned.");

    return current_result_;
}

MultiMaterialGCodeResult MultiMaterialGCodeGenerator::generate_advanced_multi_material_gcode(
    const std::vector<geometry::Polygons>& layer_contours,
    const std::vector<double>& layer_heights,
    const multimat::MultiMaterialMesh& mesh,
    const MultiMaterialGCodeSettings& settings,
    bool enable_advanced_optimization) {

    utils::Logger::instance().info("Generating advanced multi-material G-code with optimization");

    // Enable advanced features
    if (enable_advanced_optimization) {
        tool_change_optimizer_->set_optimization_strategy(settings.optimization_strategy);
        tool_change_optimizer_->enable_detailed_logging(true);
        tool_change_optimizer_->set_progress_callback(
            [this](double progress) {
                update_optimization_progress(progress, "Optimizing tool changes");
            });
    }

    // Generate with advanced optimization
    MultiMaterialGCodeResult result = generate_multi_material_gcode(layer_contours, layer_heights, mesh, settings);

    if (enable_advanced_optimization) {
        // Add optimization analysis
        result.optimization_notes = get_optimization_recommendations(result);

        // Enhanced validation and analysis
        auto quality_analysis = analyze_print_quality(result);
        result.multi_material_warnings.insert(result.multi_material_warnings.end(),
                                             quality_analysis.begin(), quality_analysis.end());
    }

    return result;
}

void MultiMaterialGCodeGenerator::set_optimization_progress_callback(std::function<void(double, const std::string&)> callback) {
    optimization_progress_callback_ = callback;
}

void MultiMaterialGCodeGenerator::set_material_usage_callback(std::function<void(const std::map<int, double>&)> callback) {
    material_usage_callback_ = callback;
}

MultiMaterialGCodeResult MultiMaterialGCodeGenerator::generate_bambu_ams_gcode(
    const std::vector<geometry::Polygons>& layer_contours,
    const std::vector<double>& layer_heights,
    const multimat::MultiMaterialMesh& mesh,
    const MultiMaterialGCodeSettings& settings) {

    utils::Logger::instance().info("Generating Bambu Lab AMS G-code");

    MultiMaterialGCodeSettings bambu_settings = settings;
    bambu_settings.printer_type = "bambu_ams";
    bambu_settings.ams_settings.enable_ams_commands = true;

    return generate_multi_material_gcode(layer_contours, layer_heights, mesh, bambu_settings);
}

MultiMaterialGCodeResult MultiMaterialGCodeGenerator::generate_prusa_mmu_gcode(
    const std::vector<geometry::Polygons>& layer_contours,
    const std::vector<double>& layer_heights,
    const multimat::MultiMaterialMesh& mesh,
    const MultiMaterialGCodeSettings& settings) {

    utils::Logger::instance().info("Generating Prusa MMU G-code");

    MultiMaterialGCodeSettings prusa_settings = settings;
    prusa_settings.printer_type = "prusa_mmu";
    prusa_settings.mmu_settings.enable_mmu_commands = true;

    return generate_multi_material_gcode(layer_contours, layer_heights, mesh, prusa_settings);
}

MultiMaterialGCodeResult MultiMaterialGCodeGenerator::generate_generic_multi_tool_gcode(
    const std::vector<geometry::Polygons>& layer_contours,
    const std::vector<double>& layer_heights,
    const multimat::MultiMaterialMesh& mesh,
    const MultiMaterialGCodeSettings& settings) {

    utils::Logger::instance().info("Generating generic multi-tool G-code");

    MultiMaterialGCodeSettings generic_settings = settings;
    generic_settings.printer_type = "generic";

    return generate_multi_material_gcode(layer_contours, layer_heights, mesh, generic_settings);
}

multimat::MaterialSequence MultiMaterialGCodeGenerator::optimize_material_sequence(
    const std::vector<int>& material_order,
    const multimat::MultiMaterialMesh& mesh,
    const std::vector<double>& layer_heights) {

    return tool_change_optimizer_->optimize_material_sequence(
        material_order, mesh, layer_heights, current_settings_.optimization_strategy);
}

std::vector<multimat::ToolChange> MultiMaterialGCodeGenerator::optimize_tool_changes(
    const multimat::MaterialSequence& sequence,
    const MultiMaterialGCodeSettings& settings) {

    return tool_change_optimizer_->plan_tool_changes(
        sequence, settings.purge_tower_config, settings.wipe_prime_config, multimat::TemperatureManager());
}

void MultiMaterialGCodeGenerator::set_optimization_strategy(multimat::ToolChangeOptimizer::OptimizationStrategy strategy) {
    tool_change_optimizer_->set_optimization_strategy(strategy);
}

void MultiMaterialGCodeGenerator::enable_detailed_optimization_logging(bool enabled) {
    tool_change_optimizer_->enable_detailed_logging(enabled);
}

void MultiMaterialGCodeGenerator::enable_waste_reduction(bool enabled) {
    if (enabled) {
        current_settings_.optimization_strategy = multimat::ToolChangeOptimizer::OptimizationStrategy::MINIMAL_PURGE;
    } else {
        current_settings_.optimization_strategy = multimat::ToolChangeOptimizer::OptimizationStrategy::BALANCED;
    }
}

bool MultiMaterialGCodeGenerator::validate_multi_material_setup(
    const multimat::MultiMaterialMesh& mesh,
    const MultiMaterialGCodeSettings& settings,
    std::vector<std::string>& errors) {

    bool is_valid = true;

    // Validate mesh
    if (!mesh.validate()) {
        auto mesh_errors = mesh.get_validation_errors();
        errors.insert(errors.end(), mesh_errors.begin(), mesh_errors.end());
        is_valid = false;
    }

    // Validate settings
    auto setting_errors = settings.get_validation_errors();
    errors.insert(errors.end(), setting_errors.begin(), setting_errors.end());
    if (!setting_errors.empty()) {
        is_valid = false;
    }

    // Validate material assignments
    if (mesh.is_multi_material && settings.material_profiles.empty()) {
        errors.push_back("Multi-material mesh requires material profiles");
        is_valid = false;
    }

    // Validate tool assignments
    if (mesh.is_multi_material && mesh.available_tools.empty()) {
        errors.push_back("Multi-material mesh requires tool assignments");
        is_valid = false;
    }

    return is_valid;
}

std::map<std::string, double> MultiMaterialGCodeGenerator::analyze_material_efficiency(
    const MultiMaterialGCodeResult& result) {

    std::map<std::string, double> efficiency_metrics;

    if (result.material_usage_mm.empty()) {
        return efficiency_metrics;
    }

    double total_usage = 0.0;
    double total_waste = result.total_waste_volume;
    double total_print_time = result.estimated_print_time;

    for (const auto& [material_id, usage] : result.material_usage_mm) {
        total_usage += usage;
    }

    efficiency_metrics["total_material_efficiency"] = total_usage > 0 ? (total_usage - total_waste) / total_usage : 0.0;
    efficiency_metrics["tool_change_efficiency"] = result.estimated_print_time > 0 ?
        1.0 - (result.total_tool_change_time / result.estimated_print_time) : 0.0;
    efficiency_metrics["waste_percentage"] = total_usage > 0 ? (total_waste / total_usage) * 100.0 : 0.0;
    efficiency_metrics["avg_material_per_tool_change"] = result.tool_changes.size() > 0 ?
        total_usage / static_cast<double>(result.tool_changes.size()) : 0.0;

    return efficiency_metrics;
}

std::vector<std::string> MultiMaterialGCodeGenerator::get_optimization_recommendations(
    const MultiMaterialGCodeResult& result) {

    std::vector<std::string> recommendations;

    // Analyze tool change efficiency
    if (result.tool_change_percentage > 30.0) {
        recommendations.push_back("High tool change overhead (" + std::to_string(result.tool_change_percentage) +
                               "%). Consider optimizing material order.");
    }

    // Analyze material waste
    if (result.total_waste_volume > 5000.0) {  // 5cm³ waste
        recommendations.push_back("High material waste detected. Consider using minimal purge strategy.");
    }

    // Analyze temperature changes
    if (!result.temperature_changes.empty()) {
        double total_temp_time = 0.0;
        for (const auto& change : result.temperature_changes) {
            total_temp_time += change.estimated_time;
        }

        if (total_temp_time > result.estimated_print_time * 0.1) {  // > 10% of print time
            recommendations.push_back("Significant time spent on temperature changes. Consider preheating optimization.");
        }
    }

    // Material-specific recommendations
    for (const auto& [material_id, usage] : result.material_usage_mm) {
        if (usage < 1000.0) {  // Less than 1 meter
            recommendations.push_back("Material " + std::to_string(material_id) + " has low usage. Consider consolidating materials.");
        }
    }

    return recommendations;
}

// Private implementation methods
void MultiMaterialGCodeGenerator::generate_multi_material_header(const MultiMaterialGCodeSettings& settings) {
    emit_comment("TurboSnail Multi-Material G-code");
    emit_comment("Generated: " + getCurrentTimestamp());
    emit_comment("Printer: " + settings.printer_type);
    emit_comment("Max Tools: " + std::to_string(settings.max_tools));

    // Standard G-code header
    emit_gcode_line("G21 ; Set units to millimeters");
    emit_gcode_line("G90 ; Use absolute positioning");
    emit_gcode_line("M82 ; Use absolute extruder positioning");

    // Multi-material setup
    if (settings.enable_multi_material) {
        emit_comment("Multi-Material Configuration");
        emit_gcode_line("M200 D" + std::to_string(settings.filament_diameter) + " ; Set filament diameter");

        // Initialize tools
        for (int tool = 0; tool < settings.max_tools; ++tool) {
            emit_gcode_line("T" + std::to_string(tool));
            auto temp_it = settings.tool_temperatures.find(tool);
            if (temp_it != settings.tool_temperatures.end()) {
                emit_gcode_line("M104 S" + std::to_string(temp_it->second) + " ; Set tool " + std::to_string(tool) + " temperature");
            }
        }

        // Return to first tool
        emit_gcode_line("T0");
    }

    // Set initial temperatures
    if (settings.enable_temperature_management) {
        emit_gcode_line("M140 S" + std::to_string(settings.bed_temperature) + " ; Set bed temperature");
        emit_gcode_line("M190 S" + std::to_string(settings.bed_temperature) + " ; Wait for bed temperature");

        if (settings.enable_multi_material) {
            auto temp_it = settings.tool_temperatures.find(0);
            if (temp_it != settings.tool_temperatures.end()) {
                emit_gcode_line("M109 S" + std::to_string(temp_it->second) + " ; Wait for tool 0 temperature");
            }
        } else {
            emit_gcode_line("M109 S" + std::to_string(settings.nozzle_temperature) + " ; Wait for nozzle temperature");
        }
    }

    // Reset extruder
    emit_gcode_line("G92 E0 ; Reset extruder position");
    emit_comment("Multi-Material Header Complete");
}

void MultiMaterialGCodeGenerator::generate_multi_material_footer(const MultiMaterialGCodeSettings& settings) {
    emit_comment("Multi-Material Footer");

    // Cool down
    if (settings.enable_temperature_management) {
        emit_gcode_line("M104 S0 ; Turn off nozzle");
        emit_gcode_line("M140 S0 ; Turn off bed");
    }

    // End position
    emit_gcode_line("G1 X0 Y0 F3000 ; Return to home");
    emit_gcode_line("G1 Z10 F500 ; Raise Z");

    // Final commands
    emit_gcode_line("M84 ; Disable motors");
    emit_gcode_line("M400 ; Finish all moves");

    emit_comment("Multi-Material Print Complete");
}

void MultiMaterialGCodeGenerator::generate_purge_tower_gcode(
    const multimat::PurgeTowerConfig& config,
    const std::vector<double>& layer_heights) {

    if (!config.enabled) return;

    emit_comment("Generating Purge Tower");
    emit_comment("Position: X" + std::to_string(config.position.x) + " Y" + std::to_string(config.position.y));
    emit_comment("Size: " + std::to_string(config.width) + "x" + std::to_string(config.length) + "mm");

    // Simple purge tower generation - would be enhanced with actual geometry
    for (size_t layer_idx = 0; layer_idx < layer_heights.size(); ++layer_idx) {
        double z = layer_heights[layer_idx];

        emit_gcode_line("; Purge Tower Layer " + std::to_string(layer_idx + 1));
        emit_gcode_line("G1 Z" + std::to_string(z));

        // Move to purge tower position
        emit_gcode_line("G1 X" + std::to_string(config.position.x) + " Y" + std::to_string(config.position.y));

        // Simple square purge pattern
        emit_gcode_line("G1 X" + std::to_string(config.position.x + config.width) + " E5");
        emit_gcode_line("G1 Y" + std::to_string(config.position.y + config.length) + " E5");
        emit_gcode_line("G1 X" + std::to_string(config.position.x) + " E5");
        emit_gcode_line("G1 Y" + std::to_string(config.position.y) + " E5");
    }

    emit_comment("Purge Tower Generation Complete");
}

void MultiMaterialGCodeGenerator::generate_tool_change_gcode(
    const multimat::ToolChange& change,
    const MultiMaterialGCodeSettings& settings) {

    emit_comment("Tool Change: T" + std::to_string(change.from_tool) + " -> T" + std::to_string(change.to_tool));

    // Printer-specific tool change
    if (settings.printer_type == "bambu_ams") {
        generate_bambu_ams_tool_change(change.from_tool, change.to_tool, settings);
    } else if (settings.printer_type == "prusa_mmu") {
        generate_prusa_mmu_tool_change(change.from_tool, change.to_tool, settings);
    } else {
        generate_generic_tool_change(change.from_tool, change.to_tool, settings);
    }

    // Temperature management
    if (settings.enable_temperature_management && change.temperature_change > 0) {
        auto temp_it = settings.tool_temperatures.find(change.to_tool);
        if (temp_it != settings.tool_temperatures.end()) {
            emit_gcode_line("M109 S" + std::to_string(temp_it->second) + " ; Wait for tool temperature");
        }
    }

    // Purge sequence
    if (change.purge_volume > 0) {
        generate_purge_sequence(change, settings);
    }

    // Wipe sequence
    if (change.wipe_distance > 0) {
        generate_wipe_sequence(change, settings);
    }

    // Prime sequence
    if (settings.wipe_prime_config.enable_prime) {
        generate_prime_sequence(change.to_tool, settings);
    }

    emit_comment("Tool Change Complete");
}

void MultiMaterialGCodeGenerator::execute_tool_change(
    int from_tool, int to_tool,
    double layer_z,
    const MultiMaterialGCodeSettings& settings) {

    multimat::ToolChange change;
    change.from_tool = from_tool;
    change.to_tool = to_tool;
    change.layer_z = layer_z;
    change.is_required = true;
    change.is_optimized = true;

    // Calculate purge volume based on material transition
    std::string from_material = settings.material_profiles.count(from_tool) ?
        settings.material_profiles.at(from_tool).material_type : "Unknown";
    std::string to_material = settings.material_profiles.count(to_tool) ?
        settings.material_profiles.at(to_tool).material_type : "Unknown";

    change.purge_volume = tool_change_optimizer_->calculate_purge_volume(
        from_material, to_material, settings.purge_tower_config);
    change.wipe_distance = settings.wipe_prime_config.enable_wipe ?
        settings.wipe_prime_config.wipe_distance : 0.0;

    // Calculate temperature change
    auto from_temp_it = settings.tool_temperatures.find(from_tool);
    auto to_temp_it = settings.tool_temperatures.find(to_tool);
    if (from_temp_it != settings.tool_temperatures.end() &&
        to_temp_it != settings.tool_temperatures.end()) {
        change.temperature_change = std::abs(to_temp_it->second - from_temp_it->second);
    }

    change.estimated_time = tool_change_optimizer_->estimate_tool_change_time(
        change, settings.purge_tower_config, settings.wipe_prime_config);

    generate_tool_change_gcode(change, settings);
    current_tool_ = to_tool;
}

void MultiMaterialGCodeGenerator::manage_tool_temperature(
    int tool_index, double target_temperature,
    const MultiMaterialGCodeSettings& settings) {

    auto current_temp_it = current_temperatures_.find(tool_index);
    if (current_temp_it != current_temperatures_.end()) {
        if (std::abs(current_temp_it->second - target_temperature) > 5.0) {
            emit_gcode_line("M104 S" + std::to_string(target_temperature) + " ; Set tool " +
                           std::to_string(tool_index) + " temperature");
            current_temperatures_[tool_index] = target_temperature;
        }
    }
}

void MultiMaterialGCodeGenerator::generate_temperature_change_gcode(
    const multimat::TemperatureManager::TemperatureChange& change) {

    emit_comment("Temperature Change: Tool " + std::to_string(change.tool_index) +
                " from " + std::to_string(change.current_temperature) + "°C to " +
                std::to_string(change.target_temperature) + "°C");

    emit_gcode_line("M104 S" + std::to_string(change.target_temperature) + " ; Set tool temperature");

    if (change.wait_for_completion) {
        emit_gcode_line("M109 S" + std::to_string(change.target_temperature) + " ; Wait for temperature");
    }
}

void MultiMaterialGCodeGenerator::generate_purge_sequence(
    const multimat::ToolChange& change,
    const MultiMaterialGCodeSettings& settings) {

    emit_comment("Purging " + std::to_string(change.purge_volume) + " mm³");

    if (settings.enable_purge_tower) {
        // Purge at purge tower
        emit_gcode_line("G1 X" + std::to_string(settings.purge_tower_config.position.x) +
                      " Y" + std::to_string(settings.purge_tower_config.position.y));
    }

    // Simple purge - extrude calculated volume
    double purge_length = change.purge_volume / (3.14159 * pow(settings.filament_diameter / 2.0, 2));
    emit_gcode_line("G1 E" + std::to_string(current_e_ + purge_length) + " F300");
    current_e_ += purge_length;
}

void MultiMaterialGCodeGenerator::generate_wipe_sequence(
    const multimat::ToolChange& change,
    const MultiMaterialGCodeSettings& settings) {

    if (!settings.wipe_prime_config.enable_wipe) return;

    emit_comment("Wiping " + std::to_string(change.wipe_distance) + " mm");

    switch (settings.wipe_prime_config.wipe_location) {
        case multimat::WipePrimeConfig::WipeLocation::PURGE_TOWER:
            emit_gcode_line("G1 X" + std::to_string(settings.purge_tower_config.position.x) +
                          " Y" + std::to_string(settings.purge_tower_config.position.y));
            break;
        case multimat::WipePrimeConfig::WipeLocation::DEDICATED_AREA:
            emit_gcode_line("G1 X" + std::to_string(settings.wipe_prime_config.custom_wipe_point.x) +
                          " Y" + std::to_string(settings.wipe_prime_config.custom_wipe_point.y));
            break;
        default:
            break;
    }

    // Simple wipe movement
    emit_gcode_line("G1 X" + std::to_string(settings.wipe_prime_config.custom_wipe_point.x + change.wipe_distance) +
                  " F" + std::to_string(settings.wipe_prime_config.wipe_speed * 60));
}

void MultiMaterialGCodeGenerator::generate_prime_sequence(
    int tool_index,
    const MultiMaterialGCodeSettings& settings) {

    if (!settings.wipe_prime_config.enable_prime) return;

    emit_comment("Priming tool " + std::to_string(tool_index));

    double prime_length = settings.wipe_prime_config.prime_volume /
                        (3.14159 * pow(settings.filament_diameter / 2.0, 2));

    for (int i = 0; i < settings.wipe_prime_config.prime_lines; ++i) {
        emit_gcode_line("G1 E" + std::to_string(current_e_ + prime_length) +
                      " F" + std::to_string(settings.wipe_prime_config.prime_speed * 60));
        current_e_ += prime_length;
    }
}

void MultiMaterialGCodeGenerator::generate_bambu_ams_tool_change(
    int from_tool, int to_tool,
    const MultiMaterialGCodeSettings& settings) {

    emit_comment("Bambu Lab AMS Tool Change");

    // AMS-specific commands
    std::string load_cmd = settings.ams_settings.ams_load_gcode;
    load_cmd = replace_string(load_cmd, "{slot}", std::to_string(to_tool));
    emit_gcode_line(load_cmd);

    // Standard tool change
    emit_gcode_line("T" + std::to_string(to_tool));
}

void MultiMaterialGCodeGenerator::generate_prusa_mmu_tool_change(
    int from_tool, int to_tool,
    const MultiMaterialGCodeSettings& settings) {

    emit_comment("Prusa MMU Tool Change");

    // MMU-specific commands
    std::string select_cmd = settings.mmu_settings.mmu_select_gcode;
    select_cmd = replace_string(select_cmd, "{tool}", std::to_string(to_tool));
    emit_gcode_line(select_cmd);

    emit_gcode_line(settings.mmu_settings.mmu_load_gcode);
}

void MultiMaterialGCodeGenerator::generate_generic_tool_change(
    int from_tool, int to_tool,
    const MultiMaterialGCodeSettings& settings) {

    emit_comment("Generic Tool Change");
    emit_gcode_line("T" + std::to_string(to_tool));
}

void MultiMaterialGCodeGenerator::generate_multi_material_layer(
    const geometry::Polygons& contours,
    double layer_z,
    size_t layer_index,
    const std::vector<int>& material_order,
    const MultiMaterialGCodeSettings& settings) {

    emit_comment("Multi-Material Layer " + std::to_string(layer_index + 1) + " at Z=" + std::to_string(layer_z));

    // Determine which materials are used in this layer
    // This is simplified - would need actual layer-by-layer material analysis
    int material_for_layer = material_order[layer_index % material_order.size()];

    // Change tool if needed
    if (material_for_layer != current_tool_) {
        execute_tool_change(current_tool_, material_for_layer, layer_z, settings);
    }

    // Generate layer content
    generate_layer(contours, layer_z, layer_index, settings);

    // Update material usage
    update_material_usage(material_for_layer, 100.0);  // Simplified usage calculation
}

void MultiMaterialGCodeGenerator::integrate_optimization_results(
    const multimat::MaterialSequence& sequence,
    const std::vector<multimat::ToolChange>& tool_changes) {

    current_result_.material_sequence = sequence;
    current_result_.tool_changes = tool_changes;

    // Calculate transition statistics
    for (const auto& change : tool_changes) {
        auto key = std::make_pair(change.from_tool, change.to_tool);
        current_result_.transition_counts[key]++;
        current_result_.transition_costs[key] += change.purge_volume;
    }
}

void MultiMaterialGCodeGenerator::calculate_enhanced_material_usage(
    const std::vector<geometry::Polygons>& layer_contours,
    const std::vector<double>& layer_heights,
    const multimat::MultiMaterialMesh& mesh) {

    // Simplified material usage calculation
    // In a real implementation, this would calculate actual per-material geometry

    double total_length = 0.0;
    for (const auto& contours : layer_contours) {
        for (const auto& polygon : contours) {
            total_length += polygon.perimeter();  // Simplified calculation
        }
    }

    // Distribute usage among materials
    double length_per_material = total_length / std::max(1.0, static_cast<double>(mesh.total_materials));

    for (int i = 0; i < mesh.total_materials; ++i) {
        update_material_usage(i, length_per_material);
    }
}

bool MultiMaterialGCodeGenerator::validate_tool_change_sequence(
    const std::vector<multimat::ToolChange>& tool_changes) {

    // Basic validation
    for (size_t i = 1; i < tool_changes.size(); ++i) {
        if (tool_changes[i].from_tool != tool_changes[i-1].to_tool) {
            utils::Logger::instance().error("Tool change sequence discontinuity at change " + std::to_string(i));
            return false;
        }
    }

    return true;
}

std::vector<std::string> MultiMaterialGCodeGenerator::analyze_print_quality(
    const MultiMaterialGCodeResult& result) {

    std::vector<std::string> quality_notes;

    // Analyze tool change frequency
    double changes_per_layer = static_cast<double>(result.tool_changes.size()) / static_cast<double>(result.layer_count);
    if (changes_per_layer > 2.0) {
        quality_notes.push_back("High tool change frequency (" + std::to_string(changes_per_layer) +
                              " changes per layer) may affect print quality");
    }

    // Analyze purge volume
    if (result.total_waste_volume > 10000.0) {  // 10cm³
        quality_notes.push_back("High purge volume may indicate optimization opportunities");
    }

    // Analyze temperature stability
    for (const auto& change : result.temperature_changes) {
        if (change.estimated_time > 60.0) {  // More than 1 minute
            quality_notes.push_back("Long temperature changes may affect print quality");
        }
    }

    return quality_notes;
}

void MultiMaterialGCodeGenerator::update_optimization_progress(double progress, const std::string& step) {
    if (optimization_progress_callback_) {
        optimization_progress_callback_(progress, step);
    }
}

void MultiMaterialGCodeGenerator::update_material_usage(int material_id, double length_mm) {
    material_usage_mm_[material_id] += length_mm;

    // Calculate weight (simplified)
    double volume = 3.14159 * pow(current_settings_.filament_diameter / 2.0, 2) * length_mm;
    double density = 1.24;  // g/cm³ (typical for PLA)
    material_usage_grams_[material_id] += volume * density / 1000.0;  // Convert to grams

    if (material_usage_callback_) {
        material_usage_callback_(material_usage_mm_);
    }
}

std::string MultiMaterialGCodeGenerator::format_tool_change_gcode(const std::string& template_str, int tool_index) const {
    std::string result = template_str;
    result = replace_string(result, "{tool}", std::to_string(tool_index));
    return result;
}

double MultiMaterialGCodeGenerator::calculate_material_weight(int material_id, double length_mm) const {
    double volume = 3.14159 * pow(current_settings_.filament_diameter / 2.0, 2) * length_mm;
    double density = 1.24;  // g/cm³ (typical for PLA)

    // Use material-specific density if available
    auto profile_it = current_settings_.material_profiles.find(material_id);
    if (profile_it != current_settings_.material_profiles.end()) {
        // Material-specific density calculation would go here
    }

    return volume * density / 1000.0;  // Convert to grams
}

void MultiMaterialGCodeGenerator::generate_ams_load_sequence(int tool_index, const MultiMaterialGCodeSettings& settings) {
    std::string cmd = settings.ams_settings.ams_load_gcode;
    cmd = replace_string(cmd, "{slot}", std::to_string(tool_index));
    emit_gcode_line(cmd);
}

void MultiMaterialGCodeGenerator::generate_mmu_load_sequence(int tool_index, const MultiMaterialGCodeSettings& settings) {
    emit_gcode_line(settings.mmu_settings.mmu_load_gcode);
}

void MultiMaterialGCodeGenerator::generate_filament_unload_sequence(int tool_index, const MultiMaterialGCodeSettings& settings) {
    if (settings.printer_type == "bambu_ams") {
        std::string cmd = settings.ams_settings.ams_unload_gcode;
        cmd = replace_string(cmd, "{slot}", std::to_string(tool_index));
        emit_gcode_line(cmd);
    } else if (settings.printer_type == "prusa_mmu") {
        emit_gcode_line(settings.mmu_settings.mmu_unload_gcode);
    }
}

multimat::MaterialSequence MultiMaterialGCodeGenerator::predict_optimal_material_sequence(
    const multimat::MultiMaterialMesh& mesh,
    const std::vector<double>& layer_heights) {

    std::vector<int> material_order;
    for (size_t i = 0; i < mesh.material_names.size(); ++i) {
        material_order.push_back(static_cast<int>(i));
    }

    return tool_change_optimizer_->optimize_material_sequence(
        material_order, mesh, layer_heights, current_settings_.optimization_strategy);
}

std::vector<multimat::ToolChange> MultiMaterialGCodeGenerator::adapt_tool_changes_to_printing_conditions(
    const std::vector<multimat::ToolChange>& predicted_changes,
    const multimat::MultiMaterialMesh& mesh,
    const std::vector<double>& layer_heights) {

    return tool_change_predictor->adapt_to_printing_conditions(
        predicted_changes, predicted_changes, predicted_changes) ? predicted_changes : predicted_changes;
}

// Utility function implementations
std::string getCurrentTimestamp() {
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
    return ss.str();
}

std::string replace_string(std::string subject, const std::string& search, const std::string& replace) {
    size_t pos = 0;
    while ((pos = subject.find(search, pos)) != std::string::npos) {
        subject.replace(pos, search.length(), replace);
        pos += replace.length();
    }
    return subject;
}

// Multi-material G-code utilities implementation
namespace multi_material_gcode_utils {

double calculate_material_cost(const config::MaterialProfile& material,
                              double length_mm,
                              double cost_per_kg) {

    double volume = 3.14159 * pow(1.75 / 2.0, 2) * length_mm / 1000.0;  // cm³
    double density = 1.24;  // g/cm³ (typical for PLA)
    double weight = volume * density;  // grams

    return (weight / 1000.0) * cost_per_kg;  // cost
}

double estimate_multi_material_print_time(const std::string& gcode,
                                          const std::vector<multimat::ToolChange>& tool_changes) {

    double base_time = gcode_utils::estimate_print_time(gcode);
    double tool_change_time = 0.0;

    for (const auto& change : tool_changes) {
        tool_change_time += change.estimated_time;
    }

    return base_time + tool_change_time;
}

double calculate_material_waste(const std::vector<multimat::ToolChange>& tool_changes,
                               const multimat::PurgeTowerConfig& purge_config) {

    double total_waste = 0.0;
    for (const auto& change : tool_changes) {
        total_waste += change.purge_volume;
    }

    // Add purge tower volume if enabled
    if (purge_config.enabled) {
        double tower_volume = purge_config.width * purge_config.length * 0.2;  // Simplified calculation
        total_waste += tower_volume;
    }

    return total_waste;
}

geometry::Point3D optimize_purge_tower_placement(
    const geometry::Point3D& model_bounds_min,
    const geometry::Point3D& model_bounds_max,
    const std::vector<geometry::Point3D>& tool_change_positions) {

    // Simple corner placement strategy
    double bed_width = 220.0;  // Standard bed size
    double bed_depth = 220.0;

    // Place in corner with maximum clearance
    std::vector<geometry::Point3D> corners = {
        geometry::Point3D(10.0, 10.0, 0.0),
        geometry::Point3D(bed_width - 30.0, 10.0, 0.0),
        geometry::Point3D(10.0, bed_depth - 30.0, 0.0),
        geometry::Point3D(bed_width - 30.0, bed_depth - 30.0, 0.0)
    };

    // Choose corner farthest from model center
    geometry::Point3D model_center(
        (model_bounds_min.x + model_bounds_max.x) / 2.0,
        (model_bounds_min.y + model_bounds_max.y) / 2.0,
        0.0
    );

    geometry::Point3D best_corner = corners[0];
    double max_distance = 0.0;

    for (const auto& corner : corners) {
        double distance = std::sqrt(
            pow(corner.x - model_center.x, 2) + pow(corner.y - model_center.y, 2));
        if (distance > max_distance) {
            max_distance = distance;
            best_corner = corner;
        }
    }

    return best_corner;
}

bool validate_multi_material_gcode(const std::string& gcode,
                                    std::vector<std::string>& errors) {

    bool is_valid = true;

    // Check for tool change commands
    if (gcode.find("T1") == std::string::npos && gcode.find("T2") == std::string::npos &&
        gcode.find("T3") == std::string::npos) {
        errors.push_back("No multi-material tool change commands found");
        is_valid = false;
    }

    // Check for temperature management
    if (gcode.find("M104") == std::string::npos && gcode.find("M109") == std::string::npos) {
        errors.push_back("No temperature management commands found");
        is_valid = false;
    }

    // Basic G-code validation
    if (!gcode_utils::validate_gcode(gcode, errors)) {
        is_valid = false;
    }

    return is_valid;
}

std::string generate_material_usage_report(const MultiMaterialGCodeResult& result) {
    std::stringstream ss;

    ss << "Material Usage Report\n";
    ss << "=====================\n\n";

    for (const auto& [material_id, usage_mm] : result.material_usage_mm) {
        ss << "Material " << material_id << ":\n";
        ss << "  Length: " << std::fixed << std::setprecision(2) << usage_mm << " mm\n";
        ss << "  Weight: " << result.material_usage_grams.at(material_id) << " g\n";
        ss << "  Cost: $" << std::fixed << std::setprecision(2) << result.material_cost.at(material_id) << "\n";
        ss << "  Tool changes: " << result.tool_usage_count.at(material_id) << "\n\n";
    }

    ss << "Total:\n";
    ss << "  Total filament: " << std::fixed << std::setprecision(2) << result.filament_used << " mm\n";
    ss << "  Total cost: $" << std::fixed << std::setprecision(2) << result.filament_cost << "\n";
    ss << "  Total waste: " << std::fixed << std::setprecision(2) << result.total_waste_volume << " mm³\n";
    ss << "  Tool changes: " << result.tool_changes.size() << "\n";

    return ss.str();
}

std::string generate_tool_change_report(const MultiMaterialGCodeResult& result) {
    std::stringstream ss;

    ss << "Tool Change Analysis Report\n";
    ss << "==========================\n\n";

    ss << "Summary:\n";
    ss << "  Total tool changes: " << result.tool_changes.size() << "\n";
    ss << "  Total tool change time: " << std::fixed << std::setprecision(2) << result.total_tool_change_time << " seconds\n";
    ss << "  Average tool change time: " << std::fixed << std::setprecision(2) << result.average_tool_change_time << " seconds\n";
    ss << "  Tool change percentage: " << std::fixed << std::setprecision(1) << result.tool_change_percentage << "%\n\n";

    ss << "Transition Analysis:\n";
    for (const auto& [transition, count] : result.transition_counts) {
        ss << "  T" << transition.first << " -> T" << transition.second << ": " << count << " changes\n";
    }

    ss << "\nTemperature Changes:\n";
    for (const auto& change : result.temperature_changes) {
        ss << "  Tool " << change.tool_index << ": " << change.current_temperature << "°C -> "
           << change.target_temperature << "°C (" << std::fixed << std::setprecision(1) << change.estimated_time << "s)\n";
    }

    return ss.str();
}

} // namespace multi_material_gcode_utils
} // namespace output
} // namespace turbo_snail