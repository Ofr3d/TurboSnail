#include "wipe_tower.hpp"
#include <algorithm>
#include <cmath>
#include <sstream>
#include <iomanip>

namespace mako {
namespace sequencing {

WipeTowerOptimizer::WipeTowerOptimizer(const WipeTowerConfig& config)
    : config_(config), material_db_(nullptr), total_waste_volume_(0.0) {
}

void WipeTowerOptimizer::setMaterialDatabase(mako::materials::FilamentDatabase* db) {
    material_db_ = db;
}

MaterialTransition WipeTowerOptimizer::calculateTransition(
    const std::string& from_material,
    const std::string& to_material,
    int from_extruder,
    int to_extruder
) {
    // Check cache first
    std::string cache_key = from_material + "->" + to_material;
    if (transition_cache_.find(cache_key) != transition_cache_.end()) {
        return transition_cache_[cache_key];
    }
    
    MaterialTransition transition;
    transition.from_material = from_material;
    transition.to_material = to_material;
    transition.from_extruder = from_extruder;
    transition.to_extruder = to_extruder;
    
    // Get material specifications if database is available
    const mako::materials::FilamentSpec* from_spec = nullptr;
    const mako::materials::FilamentSpec* to_spec = nullptr;
    
    if (material_db_) {
        from_spec = material_db_->getFilament(from_material);
        to_spec = material_db_->getFilament(to_material);
    }
    
    if (from_spec && to_spec) {
        // Calculate intelligent purge volume based on material properties
        transition.purge_volume = calculateSmartPurgeVolume(*from_spec, *to_spec, 0.4, 0.2);
        transition.compatible_materials = areMaterialsCompatible(*from_spec, *to_spec);
        transition.color_contamination_risk = calculateColorContaminationRisk(
            from_spec->color, to_spec->color);
        
        // Temperature compatibility
        double temp_overlap = std::min(from_spec->nozzle_temp_max, to_spec->nozzle_temp_max) -
                             std::max(from_spec->nozzle_temp_min, to_spec->nozzle_temp_min);
        transition.temperature_compatible = temp_overlap > 0;
        transition.transition_temperature = (from_spec->nozzle_temp_optimal + 
                                           to_spec->nozzle_temp_optimal) / 2.0;
    } else {
        // Default values when no database available
        transition.purge_volume = 50.0; // mm³
        transition.compatible_materials = true;
        transition.temperature_compatible = true;
        transition.color_contamination_risk = 0.3;
        transition.transition_temperature = 210.0;
    }
    
    // Calculate purge layers needed
    transition.purge_layers = std::max(1, static_cast<int>(transition.purge_volume / 20.0));
    transition.transition_method = "purge";
    
    // Apply global purge multiplier
    transition.purge_volume *= config_.purge_multiplier;
    
    // Cache the result
    transition_cache_[cache_key] = transition;
    
    return transition;
}

std::vector<WipeTowerLayer> WipeTowerOptimizer::generateWipeTower(
    const std::vector<std::vector<std::string>>& layer_materials,
    int total_layers,
    double layer_height
) {
    tower_layers_.clear();
    total_waste_volume_ = 0.0;
    
    for (int layer_idx = 0; layer_idx < total_layers; ++layer_idx) {
        WipeTowerLayer tower_layer;
        tower_layer.layer_index = layer_idx;
        tower_layer.z_height = layer_idx * layer_height;
        tower_layer.total_purge_volume = 0.0;
        
        // Determine material transitions for this layer
        if (layer_idx < static_cast<int>(layer_materials.size())) {
            const auto& current_materials = layer_materials[layer_idx];
            
            // Check for material changes from previous layer
            if (layer_idx > 0 && layer_idx - 1 < static_cast<int>(layer_materials.size())) {
                const auto& prev_materials = layer_materials[layer_idx - 1];
                
                for (size_t ext = 0; ext < current_materials.size() && ext < prev_materials.size(); ++ext) {
                    if (current_materials[ext] != prev_materials[ext] && 
                        !current_materials[ext].empty() && !prev_materials[ext].empty()) {
                        
                        // Material change detected
                        MaterialTransition transition = calculateTransition(
                            prev_materials[ext], current_materials[ext], 
                            static_cast<int>(ext), static_cast<int>(ext));
                        
                        tower_layer.transitions.push_back(transition);
                        tower_layer.total_purge_volume += transition.purge_volume;
                    }
                }
            }
        }
        
        // Generate purge patterns for required volume
        if (tower_layer.total_purge_volume > 0) {
            double available_area = config_.width * config_.depth;
            PurgePattern pattern = optimizePurgePattern(
                tower_layer.total_purge_volume, available_area, "zigzag");
            tower_layer.purge_patterns.push_back(pattern);
            
            tower_layer.is_sparse_layer = false;
        } else {
            tower_layer.is_sparse_layer = true;
        }
        
        // Generate tower geometry
        tower_layer.perimeters = generateTowerPerimeters(layer_height, tower_layer.is_sparse_layer);
        tower_layer.infill_regions = generateTowerInfill(
            layer_height, 
            tower_layer.is_sparse_layer ? 5.0 : config_.infill_density,
            config_.infill_pattern);
        
        // Estimate layer print time
        tower_layer.layer_print_time = tower_layer.total_purge_volume / 10.0 + 30.0; // seconds
        
        total_waste_volume_ += tower_layer.total_purge_volume;
        tower_layers_.push_back(tower_layer);
    }
    
    return tower_layers_;
}

mako::geometry::Point WipeTowerOptimizer::optimizeTowerPosition(
    const std::vector<mako::geometry::Polygon>& print_objects,
    double bed_width,
    double bed_height
) {
    if (!config_.auto_position) {
        return config_.position;
    }
    
    // Find valid positions away from print objects
    auto valid_positions = findValidTowerPositions(print_objects, bed_width, bed_height);
    
    if (valid_positions.empty()) {
        // Fallback to configured position
        return config_.position;
    }
    
    // Score positions and select best
    double best_score = -1.0;
    mako::geometry::Point best_position = valid_positions[0];
    
    for (const auto& pos : valid_positions) {
        double score = scoreTowerPosition(pos, print_objects);
        if (score > best_score) {
            best_score = score;
            best_position = pos;
        }
    }
    
    return best_position;
}

std::string WipeTowerOptimizer::generateLayerGCode(
    const WipeTowerLayer& layer,
    const std::vector<std::string>& active_materials
) {
    std::stringstream gcode;
    
    gcode << "; Wipe Tower Layer " << layer.layer_index << " (Z=" 
          << std::fixed << std::setprecision(2) << layer.z_height << ")\n";
    
    // Move to tower position
    gcode << "G1 X" << config_.position.x << " Y" << config_.position.y 
          << " F" << static_cast<int>(config_.purge_speed * 60) << "\n";
    
    // Set layer height
    gcode << "G1 Z" << layer.z_height << " F3000\n";
    
    // Process material transitions
    for (const auto& transition : layer.transitions) {
        gcode << "; Material transition: " << transition.from_material 
              << " -> " << transition.to_material << "\n";
        
        // Tool change if different extruders
        if (transition.from_extruder != transition.to_extruder) {
            gcode << generateToolChange(transition.from_extruder, transition.to_extruder);
        }
        
        // Temperature adjustment
        gcode << generateTemperatureControl(transition.transition_temperature, 
                                          transition.to_extruder);
        
        // Generate ramming sequence if enabled
        if (config_.ramming_enabled) {
            auto ramming = generateRammingSequence(transition.to_material, 
                                                 transition.transition_temperature);
            gcode << ramming.gcode_sequence;
        }
    }
    
    // Generate purge patterns
    for (const auto& pattern : layer.purge_patterns) {
        gcode << generatePurgeGCode(pattern, 0); // Use extruder 0 as default
    }
    
    // Print tower structure
    if (!layer.is_sparse_layer) {
        gcode << "; Tower perimeters\n";
        // Generate perimeter printing code
        for (const auto& perimeter : layer.perimeters) {
            for (const auto& point : perimeter.points) {
                gcode << "G1 X" << std::fixed << std::setprecision(2) << point.x 
                      << " Y" << point.y << " E0.1 F" 
                      << static_cast<int>(config_.purge_speed * 60) << "\n";
            }
        }
        
        gcode << "; Tower infill\n";
        // Generate infill printing code
        // Simplified infill generation
        double infill_spacing = 2.0;
        for (double x = config_.position.x; x < config_.position.x + config_.width; x += infill_spacing) {
            gcode << "G1 X" << x << " Y" << config_.position.y << " F" 
                  << static_cast<int>(config_.purge_speed * 60) << "\n";
            gcode << "G1 X" << x << " Y" << config_.position.y + config_.depth 
                  << " E0.2 F" << static_cast<int>(config_.purge_speed * 60) << "\n";
        }
    }
    
    gcode << "; End wipe tower layer\n\n";
    
    return gcode.str();
}

PurgePattern WipeTowerOptimizer::optimizePurgePattern(
    double required_volume,
    double available_area,
    const std::string& pattern_type
) {
    PurgePattern pattern;
    
    if (pattern_type == "auto" || pattern_type == "zigzag") {
        pattern = generateZigzagPattern(required_volume, available_area);
    } else if (pattern_type == "spiral") {
        pattern = generateSpiralPattern(required_volume, available_area);
    } else if (pattern_type == "cross") {
        pattern = generateCrossPattern(required_volume, available_area);
    } else {
        pattern = generateSolidPattern(required_volume, available_area);
    }
    
    return pattern;
}

double WipeTowerOptimizer::calculateSmartPurgeVolume(
    const mako::materials::FilamentSpec& from_material,
    const mako::materials::FilamentSpec& to_material,
    double nozzle_diameter,
    double layer_height
) {
    double base_volume = 30.0; // mm³ base purge volume
    
    // Adjust based on color contamination risk
    double color_risk = calculateColorContaminationRisk(from_material.color, to_material.color);
    base_volume *= (1.0 + color_risk);
    
    // Adjust based on material compatibility
    if (!areMaterialsCompatible(from_material, to_material)) {
        base_volume *= 1.5; // More purging needed for incompatible materials
    }
    
    // Adjust based on temperature difference
    double temp_diff = std::abs(from_material.nozzle_temp_optimal - to_material.nozzle_temp_optimal);
    if (temp_diff > 20.0) {
        base_volume *= 1.3;
    }
    
    // Adjust for nozzle diameter
    double nozzle_factor = (nozzle_diameter / 0.4) * (nozzle_diameter / 0.4);
    base_volume *= nozzle_factor;
    
    return base_volume;
}

// Helper method implementations
std::vector<mako::geometry::Polygon> WipeTowerOptimizer::generateTowerPerimeters(
    double layer_height,
    bool is_sparse_layer
) {
    std::vector<mako::geometry::Polygon> perimeters;
    
    if (is_sparse_layer && config_.sparse_layers) {
        // Generate minimal perimeter for sparse layers
        mako::geometry::Polygon perimeter;
        perimeter.points = {
            {config_.position.x, config_.position.y},
            {config_.position.x + config_.width, config_.position.y},
            {config_.position.x + config_.width, config_.position.y + config_.depth},
            {config_.position.x, config_.position.y + config_.depth}
        };
        perimeters.push_back(perimeter);
    } else {
        // Generate full perimeters
        double wall_count = std::max(1, static_cast<int>(config_.wall_thickness / (0.4 * layer_height)));
        
        for (int wall = 0; wall < static_cast<int>(wall_count); ++wall) {
            double offset = wall * 0.4; // 0.4mm line width
            mako::geometry::Polygon perimeter;
            perimeter.points = {
                {config_.position.x + offset, config_.position.y + offset},
                {config_.position.x + config_.width - offset, config_.position.y + offset},
                {config_.position.x + config_.width - offset, config_.position.y + config_.depth - offset},
                {config_.position.x + offset, config_.position.y + config_.depth - offset}
            };
            perimeters.push_back(perimeter);
        }
    }
    
    return perimeters;
}

PurgePattern WipeTowerOptimizer::generateZigzagPattern(double volume, double area) {
    PurgePattern pattern;
    pattern.pattern_name = "zigzag";
    pattern.volume_per_mm = 0.08; // mm³/mm
    pattern.pattern_efficiency = 0.90;
    
    // Calculate required path length
    double path_length = volume / pattern.volume_per_mm;
    double line_spacing = 0.8; // mm
    
    // Generate zigzag toolpath
    double y = config_.position.y + 1.0;
    bool direction_right = true;
    
    while (pattern.toolpath.size() * line_spacing < path_length) {
        if (direction_right) {
            pattern.toolpath.push_back({config_.position.x + 1.0, y});
            pattern.toolpath.push_back({config_.position.x + config_.width - 1.0, y});
        } else {
            pattern.toolpath.push_back({config_.position.x + config_.width - 1.0, y});
            pattern.toolpath.push_back({config_.position.x + 1.0, y});
        }
        
        y += line_spacing;
        direction_right = !direction_right;
        
        if (y > config_.position.y + config_.depth - 1.0) break;
    }
    
    return pattern;
}

PurgePattern WipeTowerOptimizer::generateSpiralPattern(double volume, double area) {
    PurgePattern pattern;
    pattern.pattern_name = "spiral";
    pattern.volume_per_mm = 0.1;
    pattern.pattern_efficiency = 0.95;
    
    // Generate spiral from outside to inside
    double center_x = config_.position.x + config_.width / 2.0;
    double center_y = config_.position.y + config_.depth / 2.0;
    double max_radius = std::min(config_.width, config_.depth) / 2.0 - 1.0;
    
    double angle = 0.0;
    double radius = max_radius;
    double spiral_step = 0.5; // mm per revolution
    
    while (radius > 1.0) {
        double x = center_x + radius * std::cos(angle);
        double y = center_y + radius * std::sin(angle);
        pattern.toolpath.push_back({x, y});
        
        angle += 0.1; // Increment angle
        radius -= spiral_step * 0.1 / (2.0 * M_PI); // Decrease radius
    }
    
    return pattern;
}

std::string WipeTowerOptimizer::generatePurgeGCode(const PurgePattern& pattern, int extruder) {
    std::stringstream gcode;
    
    gcode << "; Purge pattern: " << pattern.pattern_name << "\n";
    gcode << "T" << extruder << " ; select extruder\n";
    
    bool first_move = true;
    for (const auto& point : pattern.toolpath) {
        if (first_move) {
            gcode << "G1 X" << std::fixed << std::setprecision(2) << point.x 
                  << " Y" << point.y << " F3000 ; move to start\n";
            first_move = false;
        } else {
            gcode << "G1 X" << point.x << " Y" << point.y 
                  << " E" << pattern.volume_per_mm << " F" 
                  << static_cast<int>(config_.purge_speed * 60) << "\n";
        }
    }
    
    return gcode.str();
}

std::string WipeTowerOptimizer::generateToolChange(int from_extruder, int to_extruder) {
    std::stringstream gcode;
    gcode << "; Tool change: T" << from_extruder << " -> T" << to_extruder << "\n";
    gcode << "T" << to_extruder << "\n";
    return gcode.str();
}

std::string WipeTowerOptimizer::generateTemperatureControl(double temperature, int extruder) {
    std::stringstream gcode;
    gcode << "M104 S" << static_cast<int>(temperature) << " T" << extruder << "\n";
    gcode << "M109 S" << static_cast<int>(temperature) << " T" << extruder << "\n";
    return gcode.str();
}

WipeTowerOptimizer::RammingSequence WipeTowerOptimizer::generateRammingSequence(
    const std::string& material_type,
    double temperature
) {
    RammingSequence sequence;
    sequence.total_ramming_time = 0.0;
    
    // Generate ramming speeds and volumes based on material
    if (material_type.find("PLA") != std::string::npos) {
        sequence.speeds = {20.0, 40.0, 60.0, 40.0, 20.0}; // mm/s
        sequence.volumes = {2.0, 3.0, 5.0, 3.0, 2.0};     // mm³
    } else {
        // Default ramming for other materials
        sequence.speeds = {15.0, 30.0, 45.0, 30.0, 15.0};
        sequence.volumes = {3.0, 4.0, 6.0, 4.0, 3.0};
    }
    
    // Calculate total time
    for (size_t i = 0; i < sequence.speeds.size(); ++i) {
        sequence.total_ramming_time += sequence.volumes[i] / sequence.speeds[i];
    }
    
    // Generate G-code
    std::stringstream gcode;
    gcode << "; Ramming sequence for " << material_type << "\n";
    for (size_t i = 0; i < sequence.speeds.size(); ++i) {
        gcode << "G1 E" << sequence.volumes[i] << " F" 
              << static_cast<int>(sequence.speeds[i] * 60) << "\n";
    }
    sequence.gcode_sequence = gcode.str();
    
    return sequence;
}

bool WipeTowerOptimizer::areMaterialsCompatible(
    const mako::materials::FilamentSpec& mat1,
    const mako::materials::FilamentSpec& mat2
) {
    // Check temperature compatibility
    double temp_overlap = std::min(mat1.nozzle_temp_max, mat2.nozzle_temp_max) -
                         std::max(mat1.nozzle_temp_min, mat2.nozzle_temp_min);
    
    if (temp_overlap <= 0) {
        return false;
    }
    
    // Check material type compatibility
    if (mat1.material_type == mat2.material_type) {
        return true;
    }
    
    // Some known compatible combinations
    if ((mat1.material_type == "PLA" && mat2.material_type == "PLA+") ||
        (mat1.material_type == "PLA+" && mat2.material_type == "PLA")) {
        return true;
    }
    
    return false; // Conservative default
}

double WipeTowerOptimizer::calculateColorContaminationRisk(
    const mako::materials::FilamentColor& from_color,
    const mako::materials::FilamentColor& to_color
) {
    // Calculate color distance in RGB space
    double dr = from_color.red - to_color.red;
    double dg = from_color.green - to_color.green;
    double db = from_color.blue - to_color.blue;
    
    double color_distance = std::sqrt(dr * dr + dg * dg + db * db);
    double max_distance = std::sqrt(255 * 255 * 3); // Maximum possible distance
    
    double risk = color_distance / max_distance;
    
    // Special handling for light to dark transitions
    double from_brightness = (from_color.red + from_color.green + from_color.blue) / 3.0;
    double to_brightness = (to_color.red + to_color.green + to_color.blue) / 3.0;
    
    if (from_brightness > to_brightness + 50) {
        risk *= 1.5; // Light to dark needs more purging
    }
    
    return std::clamp(risk, 0.0, 1.0);
}

std::vector<mako::geometry::Point> WipeTowerOptimizer::findValidTowerPositions(
    const std::vector<mako::geometry::Polygon>& obstacles,
    double bed_width,
    double bed_height
) {
    std::vector<mako::geometry::Point> valid_positions;
    
    double margin = 10.0; // mm margin from obstacles and bed edges
    
    // Try positions around bed edges
    std::vector<mako::geometry::Point> candidate_positions = {
        {margin, margin}, // Bottom-left
        {bed_width - config_.width - margin, margin}, // Bottom-right
        {margin, bed_height - config_.depth - margin}, // Top-left
        {bed_width - config_.width - margin, bed_height - config_.depth - margin}, // Top-right
        {bed_width / 2.0 - config_.width / 2.0, margin}, // Bottom-center
        {bed_width / 2.0 - config_.width / 2.0, bed_height - config_.depth - margin} // Top-center
    };
    
    for (const auto& pos : candidate_positions) {
        // Check if position is within bed bounds
        if (pos.x >= 0 && pos.y >= 0 && 
            pos.x + config_.width <= bed_width && 
            pos.y + config_.depth <= bed_height) {
            
            // Check for collisions with obstacles (simplified)
            bool collision = false;
            for (const auto& obstacle : obstacles) {
                // Simplified bounding box collision check
                // In real implementation, would use proper polygon intersection
                collision = true; // Placeholder - assume collision for safety
                break;
            }
            
            if (!collision) {
                valid_positions.push_back(pos);
            }
        }
    }
    
    return valid_positions;
}

double WipeTowerOptimizer::scoreTowerPosition(
    const mako::geometry::Point& position,
    const std::vector<mako::geometry::Polygon>& print_objects
) {
    double score = 1.0;
    
    // Prefer corner positions
    double corner_distance = std::min({position.x, position.y});
    score += (1.0 - corner_distance / 50.0) * 0.3;
    
    // Penalize positions close to print objects
    for (const auto& obj : print_objects) {
        for (const auto& point : obj.points) {
            double distance = std::sqrt(
                (point.x - position.x) * (point.x - position.x) + 
                (point.y - position.y) * (point.y - position.y));
            
            if (distance < 20.0) {
                score -= 0.5;
            }
        }
    }
    
    return std::max(0.0, score);
}

} // namespace sequencing
} // namespace mako