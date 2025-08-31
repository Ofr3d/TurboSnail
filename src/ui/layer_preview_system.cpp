#include "layer_preview_system.hpp"
#include "../core/utilities/logging.hpp"
#include <algorithm>
#include <fstream>
#include <sstream>
#include <regex>

namespace mako {
namespace ui {

LayerPreviewSystem::LayerPreviewSystem(gcode::GCodeMacroSystem& macro_system)
    : macro_system_(macro_system) {
    // Constructor implementation
}

bool LayerPreviewSystem::initialize() {
    try {
        // Initialize default timeline
        timeline_.total_layers = 0;
        timeline_.total_print_time = std::chrono::seconds(0);
        timeline_.total_height_mm = 0.0;
        timeline_.total_material_mm3 = 0.0;
        
        // Set default slider configuration
        slider_config_.min_layer = 1;
        slider_config_.max_layer = 1;
        slider_config_.current_layer = 1;
        
        // Set default viewport settings
        viewport_settings_.zoom_level = 1.0;
        viewport_settings_.pan_offset = {0.0, 0.0};
        viewport_settings_.auto_center = true;
        
        current_layer_ = 1;
        last_update_time_ = std::chrono::steady_clock::now();
        
        LOG_INFO("LayerPreviewSystem initialized successfully");
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Failed to initialize LayerPreviewSystem: {}", e.what());
        return false;
    }
}

bool LayerPreviewSystem::load_timeline(const std::vector<LayerInfo>& layer_data) {
    if (layer_data.empty()) {
        LOG_ERROR("Cannot load empty layer data");
        return false;
    }
    
    // Clear existing timeline
    timeline_.layers.clear();
    timeline_.events.clear();
    timeline_.layer_timestamps.clear();
    
    // Load layer data
    timeline_.layers = layer_data;
    timeline_.total_layers = static_cast<int>(layer_data.size());
    
    // Calculate totals
    timeline_.total_height_mm = 0.0;
    timeline_.total_material_mm3 = 0.0;
    timeline_.total_print_time = std::chrono::seconds(0);
    
    std::chrono::seconds accumulated_time(0);
    
    for (const auto& layer : layer_data) {
        timeline_.total_height_mm = std::max(timeline_.total_height_mm, layer.z_height);
        timeline_.total_material_mm3 += layer.material_usage_mm3;
        
        accumulated_time += std::chrono::seconds(static_cast<long long>(layer.layer_print_time_seconds));
        timeline_.layer_timestamps[layer.layer_number] = accumulated_time;
        
        // Check for events (macros, parameter changes)
        if (!layer.active_macros.empty() || !layer.parameter_changes.empty()) {
            PrintTimeline::TimelineEvent event;
            event.layer_number = layer.layer_number;
            event.timestamp = accumulated_time;
            
            if (!layer.active_macros.empty()) {
                event.event_type = "macro";
                event.description = "Macro: " + layer.active_macros[0];
                event.icon = "macro";
            } else if (!layer.parameter_changes.empty()) {
                event.event_type = "parameter";
                event.description = "Parameter: " + layer.parameter_changes[0];
                event.icon = "parameter";
            }
            
            timeline_.events.push_back(event);
        }
    }
    
    timeline_.total_print_time = accumulated_time;
    
    // Update slider configuration
    slider_config_.min_layer = 1;
    slider_config_.max_layer = timeline_.total_layers;
    slider_config_.current_layer = std::min(current_layer_, timeline_.total_layers);
    
    LOG_INFO("Loaded timeline with {} layers, total time: {}s", 
             timeline_.total_layers, timeline_.total_print_time.count());
    return true;
}

bool LayerPreviewSystem::generate_timeline_from_gcode(const std::string& gcode_file) {
    std::ifstream file(gcode_file);
    if (!file.is_open()) {
        LOG_ERROR("Cannot open G-code file: {}", gcode_file);
        return false;
    }
    
    std::vector<std::string> gcode_lines;
    std::string line;
    
    while (std::getline(file, line)) {
        gcode_lines.push_back(line);
    }
    file.close();
    
    if (gcode_lines.empty()) {
        LOG_ERROR("G-code file is empty");
        return false;
    }
    
    // Parse G-code to extract layer information
    std::vector<LayerInfo> layer_data;
    int current_layer_num = 0;
    double current_z = 0.0;
    LayerInfo current_layer;
    
    // Initialize first layer
    current_layer.layer_number = 0;
    current_layer.z_height = 0.0;
    current_layer.layer_height = 0.2; // Default
    current_layer.temperature_hotend = 200.0;
    current_layer.temperature_bed = 60.0;
    current_layer.print_speed = 50.0;
    current_layer.flow_rate = 1.0;
    current_layer.fan_speed = 100.0;
    current_layer.layer_print_time_seconds = 0.0;
    current_layer.material_usage_mm3 = 0.0;
    current_layer.toolpath_count = 0;
    current_layer.travel_distance_mm = 0.0;
    
    std::regex layer_change_regex(R"(;LAYER_CHANGE|;LAYER:(\d+)|; layer (\d+))");
    std::regex z_change_regex(R"(G1.*Z([\d.]+))");
    std::regex temp_regex(R"(M104 S(\d+)|M109 S(\d+))");
    std::regex speed_regex(R"(M220 S(\d+))");
    std::regex flow_regex(R"(M221 S(\d+))");
    std::regex fan_regex(R"(M106 S(\d+))");
    
    for (size_t i = 0; i < gcode_lines.size(); ++i) {
        const std::string& line = gcode_lines[i];
        
        // Check for layer changes
        std::smatch layer_match;
        if (std::regex_search(line, layer_match, layer_change_regex)) {
            // Save current layer if it has data
            if (current_layer_num > 0) {
                // Get macro information for this layer
                auto layer_preview = macro_system_.get_layer_preview(current_layer_num);
                current_layer.active_macros.clear();
                for (const auto& macro : layer_preview.active_macros) {
                    current_layer.active_macros.push_back(macro);
                }
                
                current_layer.parameter_changes.clear();
                for (const auto& [param_name, param_value] : layer_preview.parameter_changes) {
                    current_layer.parameter_changes.push_back(param_name + ": " + param_value);
                }
                
                layer_data.push_back(current_layer);
            }
            
            // Start new layer
            current_layer_num++;
            current_layer = LayerInfo();
            current_layer.layer_number = current_layer_num;
            current_layer.z_height = current_z;
            
            // Set defaults
            current_layer.temperature_hotend = 200.0;
            current_layer.temperature_bed = 60.0;
            current_layer.print_speed = 50.0;
            current_layer.flow_rate = 1.0;
            current_layer.fan_speed = 100.0;
        }
        
        // Check for Z height changes
        std::smatch z_match;
        if (std::regex_search(line, z_match, z_change_regex)) {
            double new_z = std::stod(z_match[1].str());
            if (new_z > current_z) {
                current_layer.layer_height = new_z - current_z;
                current_z = new_z;
                current_layer.z_height = current_z;
            }
        }
        
        // Check for temperature changes
        std::smatch temp_match;
        if (std::regex_search(line, temp_match, temp_regex)) {
            current_layer.temperature_hotend = std::stod(temp_match[1].str());
        }
        
        // Check for speed changes
        std::smatch speed_match;
        if (std::regex_search(line, speed_match, speed_regex)) {
            current_layer.print_speed = std::stod(speed_match[1].str());
        }
        
        // Check for flow rate changes
        std::smatch flow_match;
        if (std::regex_search(line, flow_match, flow_regex)) {
            current_layer.flow_rate = std::stod(flow_match[1].str()) / 100.0;
        }
        
        // Count toolpath moves (G1 with E parameter)
        if (line.find("G1") == 0 && line.find(" E") != std::string::npos) {
            current_layer.toolpath_count++;
            // Estimate material usage (simplified)
            current_layer.material_usage_mm3 += 0.1; // Rough estimate
        }
        
        // Estimate layer print time (very simplified)
        if (line.find("G1") == 0 || line.find("G0") == 0) {
            current_layer.layer_print_time_seconds += 0.1; // Rough estimate
        }
    }
    
    // Add final layer
    if (current_layer_num > 0) {
        auto layer_preview = macro_system_.get_layer_preview(current_layer_num);
        for (const auto& macro : layer_preview.active_macros) {
            current_layer.active_macros.push_back(macro);
        }
        for (const auto& [param_name, param_value] : layer_preview.parameter_changes) {
            current_layer.parameter_changes.push_back(param_name + ": " + param_value);
        }
        layer_data.push_back(current_layer);
    }
    
    LOG_INFO("Generated timeline from G-code: {} layers", layer_data.size());
    return load_timeline(layer_data);
}

bool LayerPreviewSystem::set_current_layer(int layer_number) {
    if (layer_number < 1 || layer_number > timeline_.total_layers) {
        return false;
    }
    
    int old_layer = current_layer_;
    current_layer_ = layer_number;
    slider_config_.current_layer = layer_number;
    
    // Update display
    update_layer_display();
    
    // Notify callback
    notify_layer_changed(old_layer, current_layer_);
    
    // Check for macro triggers
    check_macro_triggers(layer_number);
    
    return true;
}

bool LayerPreviewSystem::next_layer() {
    return set_current_layer(current_layer_ + 1);
}

bool LayerPreviewSystem::previous_layer() {
    return set_current_layer(current_layer_ - 1);
}

bool LayerPreviewSystem::jump_to_layer(int layer_number, bool animate) {
    if (layer_number < 1 || layer_number > timeline_.total_layers) {
        return false;
    }
    
    if (animate && std::abs(layer_number - current_layer_) > 1) {
        // Start animation
        is_animating_ = true;
        animation_target_layer_ = layer_number;
        animation_progress_ = std::chrono::milliseconds(0);
        return true;
    } else {
        return set_current_layer(layer_number);
    }
}

int LayerPreviewSystem::jump_to_time(std::chrono::seconds print_time) {
    // Find layer at specified time
    int target_layer = 1;
    for (const auto& [layer_num, timestamp] : timeline_.layer_timestamps) {
        if (timestamp <= print_time) {
            target_layer = layer_num;
        } else {
            break;
        }
    }
    
    if (set_current_layer(target_layer)) {
        return target_layer;
    }
    return -1;
}

int LayerPreviewSystem::jump_to_height(double z_height) {
    // Find layer at specified height
    int target_layer = 1;
    for (const auto& layer : timeline_.layers) {
        if (layer.z_height <= z_height) {
            target_layer = layer.layer_number;
        } else {
            break;
        }
    }
    
    if (set_current_layer(target_layer)) {
        return target_layer;
    }
    return -1;
}

void LayerPreviewSystem::start_playback(double speed) {
    playback_speed_ = speed;
    is_playing_ = true;
    last_update_time_ = std::chrono::steady_clock::now();
    
    if (playback_state_changed_callback_) {
        playback_state_changed_callback_(true);
    }
    
    LOG_INFO("Started playback at {}x speed", speed);
}

void LayerPreviewSystem::pause_playback() {
    is_playing_ = false;
    
    if (playback_state_changed_callback_) {
        playback_state_changed_callback_(false);
    }
    
    LOG_INFO("Playback paused");
}

void LayerPreviewSystem::stop_playback() {
    is_playing_ = false;
    set_current_layer(1);
    
    if (playback_state_changed_callback_) {
        playback_state_changed_callback_(false);
    }
    
    LOG_INFO("Playback stopped");
}

void LayerPreviewSystem::set_playback_speed(double speed) {
    playback_speed_ = std::max(0.1, std::min(10.0, speed)); // Clamp between 0.1x and 10x
}

LayerPreviewSystem::LayerInfo LayerPreviewSystem::get_layer_info(int layer_number) const {
    for (const auto& layer : timeline_.layers) {
        if (layer.layer_number == layer_number) {
            return layer;
        }
    }
    
    // Return empty layer info if not found
    LayerInfo empty_layer;
    empty_layer.layer_number = layer_number;
    return empty_layer;
}

std::vector<int> LayerPreviewSystem::get_layers_with_macros() const {
    std::vector<int> layers_with_macros;
    
    for (const auto& layer : timeline_.layers) {
        if (!layer.active_macros.empty()) {
            layers_with_macros.push_back(layer.layer_number);
        }
    }
    
    return layers_with_macros;
}

std::vector<int> LayerPreviewSystem::get_layers_with_parameter_changes() const {
    std::vector<int> layers_with_changes;
    
    for (const auto& layer : timeline_.layers) {
        if (!layer.parameter_changes.empty()) {
            layers_with_changes.push_back(layer.layer_number);
        }
    }
    
    return layers_with_changes;
}

LayerPreviewSystem::LayerStatistics LayerPreviewSystem::get_current_statistics() const {
    LayerStatistics stats;
    
    if (timeline_.layer_timestamps.empty()) {
        return stats;
    }
    
    // Calculate elapsed time
    auto current_time_it = timeline_.layer_timestamps.find(current_layer_);
    if (current_time_it != timeline_.layer_timestamps.end()) {
        stats.print_time_elapsed = current_time_it->second;
        stats.print_time_remaining = timeline_.total_print_time - stats.print_time_elapsed;
    }
    
    // Calculate completion percentage
    stats.completion_percentage = static_cast<double>(current_layer_) / timeline_.total_layers * 100.0;
    
    // Calculate material usage (simplified)
    stats.material_used_grams = 0.0;
    stats.material_remaining_grams = 0.0;
    
    for (const auto& layer : timeline_.layers) {
        if (layer.layer_number <= current_layer_) {
            stats.material_used_grams += layer.material_usage_mm3 * 0.00125; // PLA density approximation
        } else {
            stats.material_remaining_grams += layer.material_usage_mm3 * 0.00125;
        }
    }
    
    stats.layers_completed = current_layer_ - 1;
    stats.layers_remaining = timeline_.total_layers - current_layer_ + 1;
    
    return stats;
}

void LayerPreviewSystem::update(std::chrono::milliseconds delta_time) {
    // Update playback
    if (is_playing_) {
        update_playback();
    }
    
    // Update animations
    if (is_animating_) {
        update_animations(delta_time);
    }
    
    last_update_time_ = std::chrono::steady_clock::now();
}

void LayerPreviewSystem::set_layer_changed_callback(LayerChangedCallback callback) {
    layer_changed_callback_ = callback;
}

void LayerPreviewSystem::set_macro_triggered_callback(MacroTriggeredCallback callback) {
    macro_triggered_callback_ = callback;
}

void LayerPreviewSystem::set_parameter_changed_callback(ParameterChangedCallback callback) {
    parameter_changed_callback_ = callback;
}

void LayerPreviewSystem::set_playback_state_changed_callback(PlaybackStateChangedCallback callback) {
    playback_state_changed_callback_ = callback;
}

// Private method implementations

void LayerPreviewSystem::update_layer_display() {
    // Update layer display logic would go here
    // This would typically update the visual representation
}

void LayerPreviewSystem::update_playback() {
    auto now = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - last_update_time_);
    
    // Calculate how many layers to advance based on playback speed
    double layer_advance_rate = playback_speed_ * 0.1; // Adjust as needed
    double layer_advance = layer_advance_rate * elapsed.count() / 1000.0;
    
    if (layer_advance >= 1.0) {
        if (current_layer_ < timeline_.total_layers) {
            next_layer();
        } else {
            // End of timeline reached
            pause_playback();
        }
    }
}

void LayerPreviewSystem::update_animations(std::chrono::milliseconds delta_time) {
    animation_progress_ += delta_time;
    
    if (animation_progress_ >= slider_config_.animation_speed) {
        // Animation complete
        set_current_layer(animation_target_layer_);
        is_animating_ = false;
        animation_progress_ = std::chrono::milliseconds(0);
    } else {
        // Interpolate between current and target layer
        double progress = static_cast<double>(animation_progress_.count()) / slider_config_.animation_speed.count();
        // Apply easing function here if desired
    }
}

void LayerPreviewSystem::notify_layer_changed(int old_layer, int new_layer) {
    if (layer_changed_callback_ && old_layer != new_layer) {
        layer_changed_callback_(old_layer, new_layer);
    }
}

void LayerPreviewSystem::check_macro_triggers(int layer_number) {
    LayerInfo layer_info = get_layer_info(layer_number);
    
    // Check for macro triggers
    for (const auto& macro_name : layer_info.active_macros) {
        if (macro_triggered_callback_) {
            macro_triggered_callback_(layer_number, macro_name);
        }
    }
    
    // Check for parameter changes
    for (const auto& param_change : layer_info.parameter_changes) {
        if (parameter_changed_callback_) {
            // Parse parameter name and value
            size_t colon_pos = param_change.find(": ");
            if (colon_pos != std::string::npos) {
                std::string param_name = param_change.substr(0, colon_pos);
                std::string param_value = param_change.substr(colon_pos + 2);
                parameter_changed_callback_(layer_number, param_name, param_value);
            }
        }
    }
}

// LayerPreviewWidget implementation

LayerPreviewWidget::LayerPreviewWidget(void* parent_window, LayerPreviewSystem& preview_system)
    : parent_window_(parent_window), preview_system_(preview_system) {
}

void LayerPreviewWidget::render() {
    render_main_preview();
    render_slider_controls();
    render_layer_info_panel();
    render_macro_timeline();
}

void LayerPreviewWidget::handle_mouse_event(const std::string& event_type, int x, int y, int button_state) {
    if (event_type == "click") {
        // Handle click events for layer selection, etc.
    } else if (event_type == "drag") {
        // Handle drag events for panning, etc.
    } else if (event_type == "wheel") {
        // Handle zoom events
    }
}

void LayerPreviewWidget::handle_keyboard_event(int key_code, bool is_pressed) {
    if (is_pressed) {
        switch (key_code) {
            case 37: // Left arrow
                preview_system_.previous_layer();
                break;
            case 39: // Right arrow
                preview_system_.next_layer();
                break;
            case 32: // Spacebar
                if (preview_system_.is_playing()) {
                    preview_system_.pause_playback();
                } else {
                    preview_system_.start_playback();
                }
                break;
        }
    }
}

void LayerPreviewWidget::render_main_preview() {
    // Render main layer preview
}

void LayerPreviewWidget::render_slider_controls() {
    // Render timeline slider and controls
}

void LayerPreviewWidget::render_layer_info_panel() {
    // Render layer information panel
}

void LayerPreviewWidget::render_macro_timeline() {
    // Render macro timeline indicators
}

// TimelineSlider implementation

TimelineSlider::TimelineSlider(LayerPreviewSystem& preview_system) 
    : preview_system_(preview_system) {
}

void TimelineSlider::render(void* context, int x, int y, int width, int height) {
    render_track(context, x, y, width, height);
    render_progress_fill(context, x, y, width, height);
    render_layer_markers(context, x, y, width, height);
    render_macro_markers(context, x, y, width, height);
    render_handle(context, x, y, width, height);
}

bool TimelineSlider::handle_click(int x, int y, int slider_x, int slider_y, int slider_width) {
    // Check if click is within slider bounds
    if (x >= slider_x && x <= slider_x + slider_width) {
        // Calculate target layer based on click position
        int target_layer = position_to_layer(x - slider_x, slider_width);
        return preview_system_.set_current_layer(target_layer);
    }
    return false;
}

void TimelineSlider::render_track(void* context, int x, int y, int width, int height) {
    // Render slider track
}

void TimelineSlider::render_progress_fill(void* context, int x, int y, int width, int height) {
    // Render progress fill
}

void TimelineSlider::render_layer_markers(void* context, int x, int y, int width, int height) {
    // Render layer markers
}

void TimelineSlider::render_macro_markers(void* context, int x, int y, int width, int height) {
    // Render macro markers
}

void TimelineSlider::render_handle(void* context, int x, int y, int width, int height) {
    // Render slider handle
}

int TimelineSlider::layer_to_position(int layer_number, int slider_width) const {
    const auto& timeline = preview_system_.get_timeline();
    if (timeline.total_layers <= 1) return 0;
    
    return static_cast<int>((layer_number - 1) * slider_width / (timeline.total_layers - 1));
}

int TimelineSlider::position_to_layer(int position, int slider_width) const {
    const auto& timeline = preview_system_.get_timeline();
    if (slider_width <= 0) return 1;
    
    int layer = 1 + static_cast<int>(position * (timeline.total_layers - 1) / slider_width);
    return std::max(1, std::min(timeline.total_layers, layer));
}

} // namespace ui
} // namespace mako