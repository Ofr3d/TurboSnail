#include "gcode_macro_system.hpp"
#include "../utilities/logging.hpp"
#include <sstream>
#include <fstream>
#include <algorithm>
#include <iomanip>

namespace mako {
namespace gcode {

GCodeMacroSystem::GCodeMacroSystem() {
    // Constructor implementation
}

bool GCodeMacroSystem::initialize() {
    try {
        // Initialize built-in parameter actions
        initialize_builtin_actions();
        
        // Load built-in presets
        load_builtin_presets();
        
        // Initialize current parameters with defaults
        current_parameters_[ParameterType::TEMPERATURE_HOTEND] = 200.0;
        current_parameters_[ParameterType::TEMPERATURE_BED] = 60.0;
        current_parameters_[ParameterType::SPEED_PRINT] = 50.0;
        current_parameters_[ParameterType::FLOW_RATE] = 1.0;
        current_parameters_[ParameterType::FAN_SPEED] = 100.0;
        
        LOG_INFO("GCodeMacroSystem initialized with {} presets", macro_presets_.size());
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Failed to initialize GCodeMacroSystem: {}", e.what());
        return false;
    }
}

std::string GCodeMacroSystem::create_macro_sequence(const std::string& name, MacroTrigger trigger_type) {
    std::string sequence_id = generate_sequence_id(name, trigger_type);
    
    MacroSequence sequence;
    sequence.sequence_id = sequence_id;
    sequence.name = name;
    sequence.trigger_type = trigger_type;
    sequence.user_created = true;
    sequence.created_at = std::chrono::system_clock::now();
    sequence.modified_at = sequence.created_at;
    
    macro_sequences_[sequence_id] = sequence;
    
    LOG_INFO("Created macro sequence: {} ({})", name, sequence_id);
    return sequence_id;
}

bool GCodeMacroSystem::add_action_to_sequence(const std::string& sequence_id, const MacroAction& action) {
    auto it = macro_sequences_.find(sequence_id);
    if (it == macro_sequences_.end()) {
        LOG_ERROR("Macro sequence not found: {}", sequence_id);
        return false;
    }
    
    it->second.actions.push_back(action);
    it->second.modified_at = std::chrono::system_clock::now();
    
    LOG_INFO("Added action '{}' to sequence '{}'", action.name, sequence_id);
    return true;
}

bool GCodeMacroSystem::remove_action_from_sequence(const std::string& sequence_id, const std::string& action_id) {
    auto seq_it = macro_sequences_.find(sequence_id);
    if (seq_it == macro_sequences_.end()) {
        return false;
    }
    
    auto& actions = seq_it->second.actions;
    auto action_it = std::remove_if(actions.begin(), actions.end(),
        [&action_id](const MacroAction& action) {
            return action.action_id == action_id;
        });
    
    if (action_it != actions.end()) {
        actions.erase(action_it, actions.end());
        seq_it->second.modified_at = std::chrono::system_clock::now();
        return true;
    }
    
    return false;
}

std::vector<GCodeMacroSystem::MacroSequence> GCodeMacroSystem::get_macro_sequences(MacroTrigger trigger_type) const {
    std::vector<MacroSequence> sequences;
    
    for (const auto& [id, sequence] : macro_sequences_) {
        if (trigger_type == static_cast<MacroTrigger>(-1) || sequence.trigger_type == trigger_type) {
            sequences.push_back(sequence);
        }
    }
    
    return sequences;
}

void GCodeMacroSystem::set_layer_macro_config(int layer_number, const LayerMacroConfig& config) {
    layer_configs_[layer_number] = config;
    layer_configs_[layer_number].layer_number = layer_number;
    
    LOG_INFO("Set macro configuration for layer {}", layer_number);
}

GCodeMacroSystem::LayerMacroConfig GCodeMacroSystem::get_layer_macro_config(int layer_number) const {
    auto it = layer_configs_.find(layer_number);
    if (it != layer_configs_.end()) {
        return it->second;
    }
    
    // Return default config if not found
    LayerMacroConfig default_config;
    default_config.layer_number = layer_number;
    return default_config;
}

std::vector<std::string> GCodeMacroSystem::execute_macros_for_trigger(
    MacroTrigger trigger,
    int layer_number,
    double z_height,
    std::chrono::seconds print_time) {
    
    std::vector<std::string> generated_gcode;
    
    // Update current context
    current_layer_ = layer_number;
    current_z_height_ = z_height;
    current_print_time_ = print_time;
    
    // Find applicable macro sequences
    for (const auto& [id, sequence] : macro_sequences_) {
        if (!sequence.enabled || sequence.trigger_type != trigger) {
            continue;
        }
        
        // Check if sequence should execute based on conditions
        bool should_execute = true;
        
        if (sequence.layer_number >= 0 && layer_number >= 0 && sequence.layer_number != layer_number) {
            should_execute = false;
        }
        
        if (sequence.z_height >= 0.0 && z_height >= 0.0 && std::abs(sequence.z_height - z_height) > 0.1) {
            should_execute = false;
        }
        
        if (sequence.print_time >= std::chrono::seconds(0) && print_time >= std::chrono::seconds(0) && 
            sequence.print_time != print_time) {
            should_execute = false;
        }
        
        if (sequence.execution_count >= sequence.max_executions && sequence.max_executions > 0) {
            should_execute = false;
        }
        
        if (!should_execute) {
            continue;
        }
        
        // Check dependencies
        if (!check_sequence_dependencies(id)) {
            continue;
        }
        
        // Execute sequence
        generated_gcode.push_back("; Macro Sequence: " + sequence.name);
        
        for (const auto& action : sequence.actions) {
            // Execute action
            if (!action.gcode_commands.empty()) {
                for (const auto& gcode_cmd : action.gcode_commands) {
                    generated_gcode.push_back(gcode_cmd);
                }
            }
            
            // Handle parameter changes
            std::string param_gcode = parameter_type_to_gcode(action.parameter_type, action.new_value);
            if (!param_gcode.empty()) {
                generated_gcode.push_back(param_gcode);
                current_parameters_[action.parameter_type] = action.new_value;
                
                // Notify callback
                if (parameter_changed_callback_) {
                    parameter_changed_callback_(action.parameter_type, action.new_value, layer_number);
                }
            }
            
            // Add action notification
            if (action.show_notification) {
                generated_gcode.push_back("; Action: " + action.name);
            }
        }
        
        // Update execution count
        update_execution_count(id);
        
        // Notify callback
        if (macro_executed_callback_) {
            macro_executed_callback_(id, layer_number);
        }
    }
    
    return generated_gcode;
}

std::vector<std::string> GCodeMacroSystem::execute_layer_macros(int layer_number) {
    std::vector<std::string> generated_gcode;
    
    // Get layer-specific configuration
    LayerMacroConfig layer_config = get_layer_macro_config(layer_number);
    
    if (!layer_config.active_sequences.empty() || !layer_config.parameter_overrides.empty() || 
        !layer_config.custom_gcode.empty()) {
        
        generated_gcode.push_back("; Layer " + std::to_string(layer_number) + " Macros");
        
        // Execute active sequences
        for (const std::string& sequence_id : layer_config.active_sequences) {
            auto seq_it = macro_sequences_.find(sequence_id);
            if (seq_it != macro_sequences_.end()) {
                auto layer_gcode = execute_macros_for_trigger(MacroTrigger::LAYER_SPECIFIC, layer_number);
                generated_gcode.insert(generated_gcode.end(), layer_gcode.begin(), layer_gcode.end());
            }
        }
        
        // Apply parameter overrides
        for (const auto& [param_type, value] : layer_config.parameter_overrides) {
            std::string param_gcode = parameter_type_to_gcode(param_type, value);
            if (!param_gcode.empty()) {
                generated_gcode.push_back(param_gcode);
                current_parameters_[param_type] = value;
            }
        }
        
        // Add custom G-code
        if (!layer_config.custom_gcode.empty()) {
            generated_gcode.push_back(layer_config.custom_gcode);
        }
    }
    
    return generated_gcode;
}

GCodeMacroSystem::MacroAction GCodeMacroSystem::create_parameter_action(
    ParameterType parameter_type,
    const std::variant<double, int, std::string, bool>& new_value,
    const std::string& name) {
    
    MacroAction action;
    action.action_id = "param_" + std::to_string(static_cast<int>(parameter_type)) + "_" + 
                      std::to_string(std::chrono::system_clock::now().time_since_epoch().count());
    action.name = name.empty() ? "Change Parameter" : name;
    action.parameter_type = parameter_type;
    action.new_value = new_value;
    
    // Store original value for potential restoration
    auto current_it = current_parameters_.find(parameter_type);
    if (current_it != current_parameters_.end()) {
        action.original_value = current_it->second;
    }
    
    // Set appropriate icon and color
    switch (parameter_type) {
        case ParameterType::TEMPERATURE_HOTEND:
        case ParameterType::TEMPERATURE_BED:
            action.icon = "temperature";
            action.color = "#FF6B35";
            break;
        case ParameterType::SPEED_PRINT:
        case ParameterType::SPEED_TRAVEL:
            action.icon = "speed";
            action.color = "#4ECDC4";
            break;
        case ParameterType::FLOW_RATE:
            action.icon = "flow";
            action.color = "#45B7D1";
            break;
        default:
            action.icon = "settings";
            action.color = "#96CEB4";
            break;
    }
    
    return action;
}

GCodeMacroSystem::MacroAction GCodeMacroSystem::create_gcode_action(
    const std::vector<std::string>& gcode_commands,
    const std::string& name) {
    
    MacroAction action;
    action.action_id = "gcode_" + std::to_string(std::chrono::system_clock::now().time_since_epoch().count());
    action.name = name.empty() ? "Custom G-code" : name;
    action.gcode_commands = gcode_commands;
    action.parameter_type = ParameterType::CUSTOM_PARAMETER;
    action.icon = "code";
    action.color = "#DDA0DD";
    
    return action;
}

void GCodeMacroSystem::load_builtin_presets() {
    // Create filament change preset
    create_filament_change_preset();
    
    // Create temperature control preset
    create_temperature_control_preset();
    
    // Create speed control preset
    create_speed_control_preset();
    
    // Create tool change preset
    create_tool_change_preset();
}

void GCodeMacroSystem::create_filament_change_preset() {
    MacroPreset preset;
    preset.preset_id = "filament_change_basic";
    preset.name = "Basic Filament Change";
    preset.description = "Standard filament change sequence with pause, unload, and reload";
    preset.category = "filament_change";
    preset.is_builtin = true;
    
    // Create filament change sequence
    MacroSequence sequence;
    sequence.sequence_id = "filament_change_seq";
    sequence.name = "Filament Change";
    sequence.description = "Complete filament change procedure";
    sequence.trigger_type = MacroTrigger::FILAMENT_CHANGE;
    
    // Action 1: Move to safe position
    MacroAction move_action = create_gcode_action({
        "G91 ; Relative positioning",
        "G1 Z10 F300 ; Lift Z 10mm",
        "G90 ; Absolute positioning", 
        "G1 X0 Y200 F3000 ; Move to front"
    }, "Move to Safe Position");
    sequence.actions.push_back(move_action);
    
    // Action 2: Unload filament
    MacroAction unload_action = create_gcode_action({
        "M83 ; Relative extrusion",
        "G1 E5 F300 ; Extrude a bit",
        "G1 E-50 F1800 ; Retract filament",
        "M82 ; Absolute extrusion"
    }, "Unload Filament");
    sequence.actions.push_back(unload_action);
    
    // Action 3: Pause for manual change
    MacroAction pause_action = create_gcode_action({
        "M0 ; Pause print - Change filament now"
    }, "Pause for Change");
    sequence.actions.push_back(pause_action);
    
    // Action 4: Load new filament
    MacroAction load_action = create_gcode_action({
        "M83 ; Relative extrusion",
        "G1 E50 F300 ; Load filament",
        "G1 E20 F150 ; Prime nozzle", 
        "M82 ; Absolute extrusion"
    }, "Load New Filament");
    sequence.actions.push_back(load_action);
    
    preset.sequences.push_back(sequence);
    preset.usage_instructions = "Trigger this sequence when you want to change filament mid-print";
    macro_presets_[preset.preset_id] = preset;
}

void GCodeMacroSystem::create_temperature_control_preset() {
    MacroPreset preset;
    preset.preset_id = "temperature_control";
    preset.name = "Temperature Control";
    preset.description = "Advanced temperature control for different print phases";
    preset.category = "temperature";
    preset.is_builtin = true;
    
    // Temperature ramp sequence
    MacroSequence temp_ramp;
    temp_ramp.sequence_id = "temperature_ramp";
    temp_ramp.name = "Temperature Ramp";
    temp_ramp.description = "Gradual temperature change over layers";
    temp_ramp.trigger_type = MacroTrigger::LAYER_SPECIFIC;
    
    // Temperature increase action
    MacroAction temp_action = create_parameter_action(
        ParameterType::TEMPERATURE_HOTEND, 
        210.0, 
        "Increase Temperature"
    );
    temp_ramp.actions.push_back(temp_action);
    
    preset.sequences.push_back(temp_ramp);
    macro_presets_[preset.preset_id] = preset;
}

void GCodeMacroSystem::create_speed_control_preset() {
    MacroPreset preset;
    preset.preset_id = "speed_control";
    preset.name = "Speed Control";
    preset.description = "Dynamic speed adjustments during printing";
    preset.category = "speed";
    preset.is_builtin = true;
    
    // Speed adjustment sequence
    MacroSequence speed_seq;
    speed_seq.sequence_id = "speed_adjustment";
    speed_seq.name = "Speed Adjustment";
    speed_seq.description = "Change print speed for specific sections";
    speed_seq.trigger_type = MacroTrigger::LAYER_SPECIFIC;
    
    MacroAction speed_action = create_parameter_action(
        ParameterType::SPEED_PRINT,
        30.0,
        "Slow Print Speed"
    );
    speed_seq.actions.push_back(speed_action);
    
    preset.sequences.push_back(speed_seq);
    macro_presets_[preset.preset_id] = preset;
}

void GCodeMacroSystem::create_tool_change_preset() {
    MacroPreset preset;
    preset.preset_id = "tool_change";
    preset.name = "Tool Change";
    preset.description = "Multi-extruder tool change sequences";
    preset.category = "tool_change";
    preset.is_builtin = true;
    
    MacroSequence tool_change;
    tool_change.sequence_id = "basic_tool_change";
    tool_change.name = "Basic Tool Change";
    tool_change.trigger_type = MacroTrigger::TOOL_CHANGE;
    
    MacroAction tool_action = create_gcode_action({
        "T1 ; Switch to tool 1",
        "G92 E0 ; Reset extruder position",
        "G1 E10 F300 ; Prime new tool"
    }, "Switch Tool");
    tool_change.actions.push_back(tool_action);
    
    preset.sequences.push_back(tool_change);
    macro_presets_[preset.preset_id] = preset;
}

std::vector<GCodeMacroSystem::MacroPreset> GCodeMacroSystem::get_macro_presets(const std::string& category) const {
    std::vector<MacroPreset> presets;
    
    for (const auto& [id, preset] : macro_presets_) {
        if (category.empty() || preset.category == category) {
            presets.push_back(preset);
        }
    }
    
    return presets;
}

bool GCodeMacroSystem::apply_macro_preset(const std::string& preset_id) {
    auto preset_it = macro_presets_.find(preset_id);
    if (preset_it == macro_presets_.end()) {
        LOG_ERROR("Macro preset not found: {}", preset_id);
        return false;
    }
    
    const MacroPreset& preset = preset_it->second;
    
    // Add all sequences from preset
    for (const MacroSequence& sequence : preset.sequences) {
        macro_sequences_[sequence.sequence_id] = sequence;
    }
    
    // Update usage count
    const_cast<MacroPreset&>(preset).usage_count++;
    
    LOG_INFO("Applied macro preset: {}", preset.name);
    return true;
}

GCodeMacroSystem::LayerPreview GCodeMacroSystem::get_layer_preview(int layer_number) const {
    LayerPreview preview;
    preview.layer_number = layer_number;
    preview.z_height = layer_number * 0.2; // Assume 0.2mm layer height for preview
    preview.has_changes = false;
    
    // Get layer configuration
    LayerMacroConfig layer_config = get_layer_macro_config(layer_number);
    
    // Check for active sequences
    preview.active_macros = layer_config.active_sequences;
    if (!preview.active_macros.empty()) {
        preview.has_changes = true;
    }
    
    // Check for parameter overrides
    for (const auto& [param_type, value] : layer_config.parameter_overrides) {
        std::string param_name;
        switch (param_type) {
            case ParameterType::TEMPERATURE_HOTEND: param_name = "Hotend Temp"; break;
            case ParameterType::SPEED_PRINT: param_name = "Print Speed"; break;
            case ParameterType::FLOW_RATE: param_name = "Flow Rate"; break;
            default: param_name = "Parameter"; break;
        }
        
        std::visit([&preview, &param_name](const auto& val) {
            preview.parameter_changes[param_name] = std::to_string(val);
        }, value);
        
        preview.has_changes = true;
    }
    
    // Check for custom G-code
    if (!layer_config.custom_gcode.empty()) {
        preview.gcode_insertions.push_back("Custom G-code");
        preview.has_changes = true;
    }
    
    // Generate summary
    if (preview.has_changes) {
        std::stringstream summary;
        summary << "Layer " << layer_number << " changes: ";
        if (!preview.active_macros.empty()) {
            summary << preview.active_macros.size() << " macros, ";
        }
        if (!preview.parameter_changes.empty()) {
            summary << preview.parameter_changes.size() << " parameters, ";
        }
        if (!preview.gcode_insertions.empty()) {
            summary << "custom G-code";
        }
        preview.preview_summary = summary.str();
    } else {
        preview.preview_summary = "No changes";
    }
    
    return preview;
}

std::string GCodeMacroSystem::parameter_type_to_gcode(
    ParameterType type, 
    const std::variant<double, int, std::string, bool>& value) {
    
    std::stringstream gcode;
    
    switch (type) {
        case ParameterType::TEMPERATURE_HOTEND:
            gcode << "M104 S" << std::get<double>(value);
            break;
        case ParameterType::TEMPERATURE_BED:
            gcode << "M140 S" << std::get<double>(value);
            break;
        case ParameterType::SPEED_PRINT:
            gcode << "M220 S" << static_cast<int>(std::get<double>(value));
            break;
        case ParameterType::FLOW_RATE:
            gcode << "M221 S" << static_cast<int>(std::get<double>(value) * 100);
            break;
        case ParameterType::FAN_SPEED:
            gcode << "M106 S" << static_cast<int>(std::get<double>(value) * 2.55);
            break;
        case ParameterType::Z_OFFSET:
            gcode << "M851 Z" << std::get<double>(value);
            break;
        default:
            return "";
    }
    
    return gcode.str();
}

void GCodeMacroSystem::initialize_builtin_actions() {
    // Initialize default parameter values and validation
    LOG_INFO("Initialized built-in macro actions");
}

std::string GCodeMacroSystem::generate_sequence_id(const std::string& name, MacroTrigger trigger) {
    std::string trigger_prefix;
    switch (trigger) {
        case MacroTrigger::PRINT_START: trigger_prefix = "start_"; break;
        case MacroTrigger::PRINT_END: trigger_prefix = "end_"; break;
        case MacroTrigger::LAYER_CHANGE: trigger_prefix = "layer_"; break;
        case MacroTrigger::TOOL_CHANGE: trigger_prefix = "tool_"; break;
        case MacroTrigger::FILAMENT_CHANGE: trigger_prefix = "filament_"; break;
        default: trigger_prefix = "custom_"; break;
    }
    
    std::string clean_name = name;
    std::replace_if(clean_name.begin(), clean_name.end(), 
                   [](char c) { return !std::isalnum(c); }, '_');
    
    return trigger_prefix + clean_name + "_" + std::to_string(macro_sequences_.size());
}

bool GCodeMacroSystem::check_sequence_dependencies(const std::string& sequence_id) {
    // Simplified dependency check - could be enhanced
    return true;
}

void GCodeMacroSystem::update_execution_count(const std::string& sequence_id) {
    auto it = macro_sequences_.find(sequence_id);
    if (it != macro_sequences_.end()) {
        it->second.execution_count++;
    }
}

// Template implementations
GCodeMacroSystem::MacroSequence MacroTemplates::create_filament_change_sequence(
    int trigger_layer, int new_temperature) {
    
    GCodeMacroSystem::MacroSequence sequence;
    sequence.sequence_id = "filament_change_layer_" + std::to_string(trigger_layer);
    sequence.name = "Filament Change at Layer " + std::to_string(trigger_layer);
    sequence.trigger_type = GCodeMacroSystem::MacroTrigger::LAYER_SPECIFIC;
    sequence.layer_number = trigger_layer;
    
    // Temperature change action
    GCodeMacroSystem::MacroAction temp_action;
    temp_action.parameter_type = GCodeMacroSystem::ParameterType::TEMPERATURE_HOTEND;
    temp_action.new_value = static_cast<double>(new_temperature);
    temp_action.name = "Set New Temperature";
    sequence.actions.push_back(temp_action);
    
    // Pause action
    GCodeMacroSystem::MacroAction pause_action;
    pause_action.gcode_commands = {"M0 ; Pause for filament change"};
    pause_action.name = "Pause Print";
    sequence.actions.push_back(pause_action);
    
    return sequence;
}

} // namespace gcode
} // namespace mako