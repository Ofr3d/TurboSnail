#include "multi_material_mesh.hpp"
#include "../../utils/logging.hpp"
#include <algorithm>
#include <sstream>
#include <fstream>
#include <stdexcept>

namespace turbo_snail {
namespace multimat {

// MultiMaterialMesh implementation
bool MultiMaterialMesh::validate() const {
    if (triangles.empty()) {
        return false;
    }

    // Validate face assignments
    if (face_materials.size() != triangles.size()) {
        return false;
    }

    // Validate tool assignments
    for (const auto& assignment : face_materials) {
        if (assignment.material_id < 0) {
            return false;
        }
        if (assignment.assigned_tool == nullptr) {
            return false;
        }
        if (!assignment.assigned_tool->is_active) {
            return false;
        }
    }

    // Validate tool-material mapping
    for (const auto& [material_id, tool] : material_to_tool_map) {
        if (tool == nullptr || !tool->is_active) {
            return false;
        }
    }

    return true;
}

std::vector<std::string> MultiMaterialMesh::get_validation_errors() const {
    std::vector<std::string> errors;

    if (triangles.empty()) {
        errors.push_back("Mesh contains no triangles");
    }

    if (face_materials.size() != triangles.size()) {
        errors.push_back("Face materials count (" + std::to_string(face_materials.size()) +
                        ") does not match triangle count (" + std::to_string(triangles.size()) + ")");
    }

    for (size_t i = 0; i < face_materials.size(); ++i) {
        const auto& assignment = face_materials[i];
        if (assignment.material_id < 0) {
            errors.push_back("Face " + std::to_string(i) + " has invalid material ID");
        }
        if (assignment.assigned_tool == nullptr) {
            errors.push_back("Face " + std::to_string(i) + " has no assigned tool");
        } else if (!assignment.assigned_tool->is_active) {
            errors.push_back("Face " + std::to_string(i) + " uses inactive tool");
        }
    }

    for (const auto& [material_id, tool] : material_to_tool_map) {
        if (tool == nullptr) {
            errors.push_back("Material " + std::to_string(material_id) + " has null tool assignment");
        } else if (!tool->is_active) {
            errors.push_back("Material " + std::to_string(material_id) + " uses inactive tool");
        }
    }

    return errors;
}

std::vector<MaterialAssignment> MultiMaterialMesh::get_materials_for_face(int face_index) const {
    std::vector<MaterialAssignment> materials;

    if (face_index >= 0 && face_index < static_cast<int>(face_materials.size())) {
        materials.push_back(face_materials[face_index]);
    }

    // Check for layer assignments
    for (const auto& [layer_idx, layer_materials] : layer_materials) {
        if (layer_idx == face_index) {  // Assuming face_index corresponds to layer for now
            materials.insert(materials.end(), layer_materials.begin(), layer_materials.end());
        }
    }

    return materials;
}

ToolIdentifier* MultiMaterialMesh::get_tool_for_material(int material_id) const {
    auto it = material_to_tool_map.find(material_id);
    return (it != material_to_tool_map.end()) ? it->second : nullptr;
}

std::vector<int> MultiMaterialMesh::get_material_ids_for_layer(int layer_index) const {
    std::vector<int> material_ids;

    auto it = layer_materials.find(layer_index);
    if (it != layer_materials.end()) {
        for (const auto& assignment : it->second) {
            material_ids.push_back(assignment.material_id);
        }
    }

    return material_ids;
}

// MaterialSpool implementation
bool MaterialSpool::is_compatible_with_nozzle(double nozzle_diameter) const {
    // Basic compatibility check - can be enhanced with material-specific rules
    if (material_type == "TPU") {
        return nozzle_diameter >= 0.4;  // TPU typically requires larger nozzles
    }
    if (material_type.find("Carbon") != std::string::npos) {
        // Carbon fiber materials require hardened nozzles
        // This check would need to be enhanced with nozzle material information
        return true;  // For now, just check diameter
    }

    return true;  // Most materials are compatible with standard nozzles
}

bool MaterialSpool::needs_drying() const {
    if (material_type.empty()) return false;

    // Materials that typically need drying
    if (material_type == "ABS" || material_type == "ASA" || material_type == "PC") {
        return moisture_level > 0.2 || remaining_length < filament_length * 0.1;
    }
    if (material_type == "PETG" || material_type == "Nylon") {
        return moisture_level > 0.3 || remaining_length < filament_length * 0.2;
    }
    if (material_type == "PLA") {
        return moisture_level > 0.4;  // PLA is less sensitive but still benefits from drying
    }

    return false;
}

double MaterialSpool::get_drying_temperature() const {
    if (material_type.empty()) return 50.0;

    // Recommended drying temperatures
    if (material_type == "ABS" || material_type == "ASA") return 80.0;
    if (material_type == "PETG") return 65.0;
    if (material_type == "PC") return 100.0;
    if (material_type == "Nylon") return 80.0;
    if (material_type == "TPU") return 60.0;

    return 50.0;  // Default for PLA and other materials
}

double MaterialSpool::get_drying_time() const {
    if (material_type.empty()) return 4.0;

    // Recommended drying times in hours
    if (material_type == "ABS" || material_type == "ASA") return 6.0;
    if (material_type == "PETG") return 4.0;
    if (material_type == "PC") return 8.0;
    if (material_type == "Nylon") return 12.0;
    if (material_type == "TPU") return 4.0;

    return 4.0;  // Default for PLA and other materials
}

// MaterialPaletteManager implementation
MaterialPaletteManager::MaterialPaletteManager() {
    initialize_default_tools();
    build_compatibility_database();
}

bool MaterialPaletteManager::add_spool(const MaterialSpool& spool) {
    if (spool.spool_id.empty()) {
        utils::Logger::instance().error("Cannot add spool with empty ID");
        return false;
    }

    if (spools_.find(spool.spool_id) != spools_.end()) {
        utils::Logger::instance().warn("Spool with ID " + spool.spool_id + " already exists, updating");
    }

    spools_[spool.spool_id] = spool;
    utils::Logger::instance().info("Added spool: " + spool.spool_id + " (" + spool.material_name + ")");
    return true;
}

bool MaterialPaletteManager::remove_spool(const std::string& spool_id) {
    auto it = spools_.find(spool_id);
    if (it == spools_.end()) {
        utils::Logger::instance().warn("Cannot remove spool " + spool_id + ": not found");
        return false;
    }

    // Remove from tool assignments if assigned
    for (auto& [tool_idx, tool] : tool_configurations_) {
        if (tool.material_name == it->second.material_name) {
            remove_tool_assignment(tool_idx);
        }
    }

    spools_.erase(it);
    utils::Logger::instance().info("Removed spool: " + spool_id);
    return true;
}

bool MaterialPaletteManager::update_spool(const std::string& spool_id, const MaterialSpool& updated_spool) {
    auto it = spools_.find(spool_id);
    if (it == spools_.end()) {
        utils::Logger::instance().error("Cannot update spool " + spool_id + ": not found");
        return false;
    }

    // Check if material type changed and update tool assignments accordingly
    if (it->second.material_type != updated_spool.material_type) {
        for (auto& [tool_idx, tool] : tool_configurations_) {
            if (tool.material_name == it->second.material_name) {
                tool.material_name = updated_spool.material_name;
                tool.material_type = updated_spool.material_type;
            }
        }
    }

    it->second = updated_spool;
    utils::Logger::instance().info("Updated spool: " + spool_id);
    return true;
}

MaterialSpool* MaterialPaletteManager::get_spool(const std::string& spool_id) {
    auto it = spools_.find(spool_id);
    return (it != spools_.end()) ? &it->second : nullptr;
}

std::vector<MaterialSpool*> MaterialPaletteManager::get_available_spools() {
    std::vector<MaterialSpool*> available;
    for (auto& [id, spool] : spools_) {
        if (spool.remaining_length > 100.0) {  // At least 100mm remaining
            available.push_back(&spool);
        }
    }
    return available;
}

std::vector<MaterialSpool*> MaterialPaletteManager::get_spools_by_material(const std::string& material_type) {
    std::vector<MaterialSpool*> matching;
    for (auto& [id, spool] : spools_) {
        if (spool.material_type == material_type && spool.remaining_length > 100.0) {
            matching.push_back(&spool);
        }
    }
    return matching;
}

std::vector<MaterialSpool*> MaterialPaletteManager::get_spools_by_tool(int tool_index) {
    std::vector<MaterialSpool*> assigned;
    auto it = tool_configurations_.find(tool_index);
    if (it != tool_configurations_.end()) {
        const auto& tool = it->second;
        for (auto& [id, spool] : spools_) {
            if (spool.material_name == tool.material_name && spool.remaining_length > 100.0) {
                assigned.push_back(&spool);
            }
        }
    }
    return assigned;
}

bool MaterialPaletteManager::assign_spool_to_tool(const std::string& spool_id, int tool_index) {
    auto spool_it = spools_.find(spool_id);
    if (spool_it == spools_.end()) {
        utils::Logger::instance().error("Cannot assign spool " + spool_id + ": not found");
        return false;
    }

    auto& spool = spool_it->second;
    if (spool.remaining_length < 100.0) {
        utils::Logger::instance().error("Cannot assign spool " + spool_id + ": insufficient filament");
        return false;
    }

    // Update tool configuration
    if (tool_configurations_.find(tool_index) == tool_configurations_.end()) {
        tool_configurations_[tool_index] = ToolIdentifier{};
    }

    auto& tool = tool_configurations_[tool_index];
    tool.tool_index = tool_index;
    tool.material_name = spool.material_name;
    tool.material_type = spool.material_type;
    tool.filament_diameter = spool.filament_diameter;
    tool.color_hex = spool.color_hex;
    tool.is_active = true;
    tool.filament_remaining = spool.remaining_length;

    // Update material-to-tool mapping
    material_to_tool_map_[spool.material_name] = &tool;

    utils::Logger::instance().info("Assigned spool " + spool_id + " to tool " + std::to_string(tool_index));
    return true;
}

bool MaterialPaletteManager::remove_tool_assignment(int tool_index) {
    auto it = tool_configurations_.find(tool_index);
    if (it == tool_configurations_.end()) {
        return false;
    }

    const std::string material_name = it->second.material_name;
    tool_configurations_.erase(it);

    // Remove from material-to-tool mapping
    auto map_it = material_to_tool_map_.find(material_name);
    if (map_it != material_to_tool_map_.end() && map_it->second->tool_index == tool_index) {
        material_to_tool_map_.erase(map_it);
    }

    utils::Logger::instance().info("Removed assignment for tool " + std::to_string(tool_index));
    return true;
}

ToolIdentifier* MaterialPaletteManager::get_tool_configuration(int tool_index) {
    auto it = tool_configurations_.find(tool_index);
    return (it != tool_configurations_.end()) ? &it->second : nullptr;
}

std::vector<ToolIdentifier> MaterialPaletteManager::get_all_tool_configurations() {
    std::vector<ToolIdentifier> tools;
    for (auto& [index, tool] : tool_configurations_) {
        if (tool.is_active) {
            tools.push_back(tool);
        }
    }
    return tools;
}

bool MaterialPaletteManager::are_materials_compatible(const std::string& material1, const std::string& material2) const {
    if (material1 == material2) return true;

    auto key = std::make_pair(material1, material2);
    auto it = material_compatibility_cache_.find(key);

    if (it != material_compatibility_cache_.end()) {
        return it->second;
    }

    // Default compatibility check
    // This would be enhanced with actual material property checking
    bool compatible = true;

    // Some known incompatibilities
    std::vector<std::pair<std::string, std::string>> incompatibilities = {
        {"TPU", "PLA"},      // TPU and PLA have very different temperatures
        {"PC", "PLA"},       // PC requires much higher temperatures
        {"Nylon", "PLA"}    // Nylon requires much higher temperatures
    };

    for (const auto& incompat : incompatibilities) {
        if ((material1 == incompat.first && material2 == incompat.second) ||
            (material1 == incompat.second && material2 == incompat.first)) {
            compatible = false;
            break;
        }
    }

    // Cache the result
    material_compatibility_cache_[key] = compatible;
    return compatible;
}

bool MaterialPaletteManager::can_print_together(const std::vector<std::string>& materials) const {
    if (materials.size() <= 1) return true;

    for (size_t i = 0; i < materials.size(); ++i) {
        for (size_t j = i + 1; j < materials.size(); ++j) {
            if (!are_materials_compatible(materials[i], materials[j])) {
                return false;
            }
        }
    }
    return true;
}

std::vector<std::string> MaterialPaletteManager::get_compatibility_warnings(const std::vector<std::string>& materials) const {
    std::vector<std::string> warnings;

    for (size_t i = 0; i < materials.size(); ++i) {
        for (size_t j = i + 1; j < materials.size(); ++j) {
            if (!are_materials_compatible(materials[i], materials[j])) {
                warnings.push_back("Materials " + materials[i] + " and " + materials[j] + " may not be compatible");
            }
        }
    }

    return warnings;
}

std::vector<std::string> MaterialPaletteManager::optimize_material_usage(const std::map<std::string, double>& required_filament) {
    std::vector<std::string> optimal_spools;

    for (const auto& [material, required] : required_filament) {
        // Find the best spool for this material
        MaterialSpool* best_spool = nullptr;
        double best_score = -1.0;

        for (auto& [id, spool] : spools_) {
            if (spool.material_type == material && spool.has_sufficient_filament(required)) {
                // Score based on remaining filament and age
                double score = spool.remaining_length - required;  // Prefer spools with just enough filament
                if (spool.requires_drying) score *= 0.8;          // Penalize spools that need drying
                if (spool.purchase_date.empty()) score *= 1.1;   // Prefer new spools

                if (score > best_score) {
                    best_score = score;
                    best_spool = &spool;
                }
            }
        }

        if (best_spool) {
            optimal_spools.push_back(best_spool->spool_id);
        } else {
            utils::Logger::instance().warn("No suitable spool found for material " + material);
        }
    }

    return optimal_spools;
}

double MaterialPaletteManager::estimate_total_filament_usage(const MultiMaterialMesh& mesh) const {
    // This is a simplified estimation - would need more sophisticated calculation
    double total_usage = 0.0;

    // Count materials used
    std::map<int, double> material_usage;
    for (const auto& assignment : mesh.face_materials) {
        material_usage[assignment.material_id] += 1.0;  // Simplified: count faces per material
    }

    // Convert to filament length (rough estimate)
    const double mm_per_face = 10.0;  // Rough estimate
    for (const auto& [material_id, face_count] : material_usage) {
        total_usage += face_count * mm_per_face;
    }

    return total_usage;
}

std::map<std::string, double> MaterialPaletteManager::calculate_material_requirements(const MultiMaterialMesh& mesh) const {
    std::map<std::string, double> requirements;

    // Calculate requirements per material
    std::map<int, double> material_usage;
    for (const auto& assignment : mesh.face_materials) {
        material_usage[assignment.material_id] += 1.0;
    }

    // Convert to material names and lengths
    const double mm_per_face = 10.0;  // Rough estimate
    for (const auto& [material_id, face_count] : material_usage) {
        // Find material name for this ID
        for (const auto& material_name : mesh.material_names) {
            // This is simplified - would need proper material ID mapping
            requirements[material_name] = face_count * mm_per_face;
            break;
        }
    }

    return requirements;
}

void MaterialPaletteManager::update_spool_usage(const std::string& spool_id, double used_length) {
    auto it = spools_.find(spool_id);
    if (it != spools_.end()) {
        it->second.remaining_length = std::max(0.0, it->second.remaining_length - used_length);
        it->second.remaining_weight = (it->second.remaining_length / it->second.filament_length) * it->second.filament_weight;
        it->second.print_hours += used_length / 1000.0;  // Rough estimate of print time
    }
}

void MaterialPaletteManager::check_low_filament_warnings(std::vector<std::string>& warnings) const {
    const double low_threshold = 1000.0;  // 1 meter warning threshold
    const double critical_threshold = 500.0;  // 0.5 meter critical threshold

    for (const auto& [id, spool] : spools_) {
        if (spool.remaining_length < critical_threshold) {
            warnings.push_back("CRITICAL: Spool " + id + " has only " + std::to_string(spool.remaining_length) + "mm remaining");
        } else if (spool.remaining_length < low_threshold) {
            warnings.push_back("WARNING: Spool " + id + " has low filament (" + std::to_string(spool.remaining_length) + "mm)");
        }
    }
}

std::vector<std::string> MaterialPaletteManager::get_recommended_replacements() const {
    std::vector<std::string> recommendations;

    for (const auto& [id, spool] : spools_) {
        if (spool.remaining_length < 500.0) {
            recommendations.push_back("Replace " + spool.material_name + " (" + spool.material_type + ") - ID: " + id);
        }
    }

    return recommendations;
}

bool MaterialPaletteManager::save_palette(const std::string& filepath) const {
    try {
        std::ofstream file(filepath);
        if (!file.is_open()) {
            utils::Logger::instance().error("Cannot save palette to " + filepath);
            return false;
        }

        // Save spools
        file << "[SPOOLS]\n";
        for (const auto& [id, spool] : spools_) {
            file << id << "|" << spool.material_name << "|" << spool.material_type << "|"
                 << spool.filament_diameter << "|" << spool.filament_length << "|"
                 << spool.remaining_length << "|" << spool.color_hex << "\n";
        }

        // Save tool assignments
        file << "\n[TOOLS]\n";
        for (const auto& [index, tool] : tool_configurations_) {
            file << index << "|" << tool.material_name << "|" << tool.material_type << "|"
                 << tool.nozzle_diameter << "|" << tool.color_hex << "\n";
        }

        file.close();
        utils::Logger::instance().info("Saved palette to " + filepath);
        return true;
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Error saving palette: " + std::string(e.what()));
        return false;
    }
}

bool MaterialPaletteManager::load_palette(const std::string& filepath) {
    try {
        std::ifstream file(filepath);
        if (!file.is_open()) {
            utils::Logger::instance().error("Cannot load palette from " + filepath);
            return false;
        }

        spools_.clear();
        tool_configurations_.clear();
        material_to_tool_map_.clear();

        std::string line;
        bool reading_spools = false;
        bool reading_tools = false;

        while (std::getline(file, line)) {
            if (line == "[SPOOLS]") {
                reading_spools = true;
                reading_tools = false;
                continue;
            } else if (line == "[TOOLS]") {
                reading_tools = true;
                reading_spools = false;
                continue;
            }

            if (reading_spools && !line.empty()) {
                std::stringstream ss(line);
                std::string id, material_name, material_type, color_hex;
                double diameter, length, remaining;

                std::getline(ss, id, '|');
                std::getline(ss, material_name, '|');
                std::getline(ss, material_type, '|');
                ss >> diameter;
                ss.ignore();
                ss >> length;
                ss.ignore();
                ss >> remaining;
                ss.ignore();
                std::getline(ss, color_hex);

                MaterialSpool spool;
                spool.spool_id = id;
                spool.material_name = material_name;
                spool.material_type = material_type;
                spool.filament_diameter = diameter;
                spool.filament_length = length;
                spool.remaining_length = remaining;
                spool.color_hex = color_hex;
                spool.filament_weight = length * 0.0012;  // Rough estimate

                spools_[id] = spool;
            } else if (reading_tools && !line.empty()) {
                std::stringstream ss(line);
                int index;
                std::string material_name, material_type, color_hex;
                double nozzle_diameter;

                std::getline(ss, id, '|');
                index = std::stoi(id);
                std::getline(ss, material_name, '|');
                std::getline(ss, material_type, '|');
                ss >> nozzle_diameter;
                ss.ignore();
                std::getline(ss, color_hex);

                ToolIdentifier tool;
                tool.tool_index = index;
                tool.material_name = material_name;
                tool.material_type = material_type;
                tool.nozzle_diameter = nozzle_diameter;
                tool.color_hex = color_hex;
                tool.is_active = true;

                tool_configurations_[index] = tool;
                material_to_tool_map_[material_name] = &tool_configurations_[index];
            }
        }

        file.close();
        utils::Logger::instance().info("Loaded palette from " + filepath);
        return true;
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Error loading palette: " + std::string(e.what()));
        return false;
    }
}

void MaterialPaletteManager::reset_to_defaults() {
    spools_.clear();
    tool_configurations_.clear();
    material_to_tool_map_.clear();
    initialize_default_tools();
}

bool MaterialPaletteManager::validate_palette() const {
    // Check for duplicate tool assignments
    std::set<std::string> assigned_materials;
    for (const auto& [index, tool] : tool_configurations_) {
        if (tool.is_active) {
            if (assigned_materials.find(tool.material_name) != assigned_materials.end()) {
                return false;  // Duplicate material assignment
            }
            assigned_materials.insert(tool.material_name);
        }
    }

    return true;
}

std::vector<std::string> MaterialPaletteManager::get_validation_errors() const {
    std::vector<std::string> errors;

    // Check for duplicate tool assignments
    std::set<std::string> assigned_materials;
    for (const auto& [index, tool] : tool_configurations_) {
        if (tool.is_active) {
            if (assigned_materials.find(tool.material_name) != assigned_materials.end()) {
                errors.push_back("Material " + tool.material_name + " is assigned to multiple tools");
            }
            assigned_materials.insert(tool.material_name);
        }
    }

    // Check for low filament
    for (const auto& [id, spool] : spools_) {
        if (spool.remaining_length < 100.0) {
            errors.push_back("Spool " + id + " has insufficient filament (" + std::to_string(spool.remaining_length) + "mm)");
        }
    }

    return errors;
}

void MaterialPaletteManager::initialize_default_tools() {
    // Initialize 4 default tools (typical for AMS/MMU systems)
    for (int i = 0; i < 4; ++i) {
        ToolIdentifier tool;
        tool.tool_index = i;
        tool.material_name = "Tool " + std::to_string(i);
        tool.material_type = "PLA";
        tool.nozzle_diameter = 0.4;
        tool.max_temperature = 250.0;
        tool.is_active = false;  // Not active until assigned
        tool.filament_diameter = 1.75;
        tool.color_hex = "#FFFFFF";
        tool.requires_purge = true;

        tool_configurations_[i] = tool;
    }
}

void MaterialPaletteManager::build_compatibility_database() {
    // Initialize with basic compatibility data
    // This would be expanded with actual material property testing data
    material_compatibility_cache_[std::make_pair("PLA", "PETG")] = true;
    material_compatibility_cache_[std::make_pair("PETG", "PLA")] = true;
    material_compatibility_cache_[std::make_pair("PLA", "ABS")] = false;
    material_compatibility_cache_[std::make_pair("ABS", "PLA")] = false;
    material_compatibility_cache_[std::make_pair("PETG", "ABS")] = false;
    material_compatibility_cache_[std::make_pair("ABS", "PETG")] = false;
    material_compatibility_cache_[std::make_pair("TPU", "PLA")] = false;
    material_compatibility_cache_[std::make_pair("PLA", "TPU")] = false;
}

// MaterialAssignmentManager implementation
MaterialAssignmentManager::MaterialAssignmentManager() {
    paint_state_.current_material = "PLA";
    paint_state_.brush_size = 1.0;
    paint_state_.is_painting = false;
}

bool MaterialAssignmentManager::assign_material_to_object(const std::string& object_id, const std::string& material_name) {
    MaterialAssignment assignment;
    assignment.material_id = static_cast<int>(object_assignments_.size());
    assignment.material_name = material_name;
    assignment.assignment_type = MaterialAssignmentType::PER_OBJECT;
    assignment.is_valid = true;
    assignment.priority = 1.0;
    assignment.blend_ratio = 1.0;

    object_assignments_[object_id] = assignment;
    return true;
}

bool MaterialAssignmentManager::assign_material_to_face(int face_index, const std::string& material_name) {
    if (face_index < 0) return false;

    MaterialAssignment assignment;
    assignment.material_id = static_cast<int>(face_assignments_.size());
    assignment.material_name = material_name;
    assignment.assignment_type = MaterialAssignmentType::PER_FACE;
    assignment.is_valid = true;
    assignment.priority = 1.0;
    assignment.blend_ratio = 1.0;

    face_assignments_[face_index] = assignment;
    return true;
}

bool MaterialAssignmentManager::assign_material_to_layer(int layer_index, const std::string& material_name) {
    MaterialAssignment assignment;
    assignment.material_id = static_cast<int>(layer_assignments_.size());
    assignment.material_name = material_name;
    assignment.assignment_type = MaterialAssignmentType::PER_LAYER;
    assignment.is_valid = true;
    assignment.priority = 1.0;
    assignment.blend_ratio = 1.0;

    layer_assignments_[layer_index].push_back(assignment);
    return true;
}

bool MaterialAssignmentManager::create_gradient_assignment(int start_face, int end_face, const std::string& material1, const std::string& material2) {
    if (start_face < 0 || end_face < start_face) return false;

    // Create gradient assignment for the face range
    for (int face = start_face; face <= end_face; ++face) {
        MaterialAssignment assignment;
        assignment.material_id = static_cast<int>(face_assignments_.size());
        assignment.material_name = material1;
        assignment.assignment_type = MaterialAssignmentType::GRADIENT;
        assignment.is_valid = true;
        assignment.priority = 1.0;

        // Calculate blend ratio based on position in range
        double ratio = static_cast<double>(face - start_face) / static_cast<double>(end_face - start_face);
        assignment.blend_ratio = 1.0 - ratio;

        // Create gradient info
        assignment.gradient_info = std::make_unique<MaterialAssignment::GradientInfo>();
        assignment.gradient_info->target_material_id = static_cast<int>(face_assignments_.size()) + 1;
        assignment.gradient_info->transition_distance = static_cast<double>(end_face - start_face);
        // Would need actual geometry for transition center

        face_assignments_[face] = assignment;
    }

    return true;
}

bool MaterialAssignmentManager::paint_material_region(const std::vector<int>& face_indices, const std::string& material_name, double brush_size) {
    if (face_indices.empty()) return false;

    paint_state_.current_material = material_name;
    paint_state_.brush_size = brush_size;
    paint_state_.is_painting = true;

    // Apply material to selected faces
    for (int face_index : face_indices) {
        assign_material_to_face(face_index, material_name);
    }

    paint_state_.selected_faces = face_indices;
    return true;
}

bool MaterialAssignmentManager::erase_material_assignment(const std::vector<int>& face_indices) {
    if (face_indices.empty()) return false;

    for (int face_index : face_indices) {
        auto it = face_assignments_.find(face_index);
        if (it != face_assignments_.end()) {
            face_assignments_.erase(it);
        }
    }

    return true;
}

bool MaterialAssignmentManager::clear_all_assignments() {
    face_assignments_.clear();
    object_assignments_.clear();
    layer_assignments_.clear();
    return true;
}

std::vector<std::string> MaterialAssignmentManager::get_used_materials() const {
    std::set<std::string> materials;

    for (const auto& [face, assignment] : face_assignments_) {
        materials.insert(assignment.material_name);
    }

    for (const auto& [object, assignment] : object_assignments_) {
        materials.insert(assignment.material_name);
    }

    for (const auto& [layer, assignments] : layer_assignments_) {
        for (const auto& assignment : assignments) {
            materials.insert(assignment.material_name);
        }
    }

    return std::vector<std::string>(materials.begin(), materials.end());
}

std::map<std::string, std::vector<int>> MaterialAssignmentManager::get_material_to_faces_map() const {
    std::map<std::string, std::vector<int>> material_faces;

    for (const auto& [face, assignment] : face_assignments_) {
        material_faces[assignment.material_name].push_back(face);
    }

    return material_faces;
}

std::vector<int> MaterialAssignmentManager::get_faces_for_material(const std::string& material_name) const {
    std::vector<int> faces;

    for (const auto& [face, assignment] : face_assignments_) {
        if (assignment.material_name == material_name) {
            faces.push_back(face);
        }
    }

    return faces;
}

bool MaterialAssignmentManager::validate_assignments() const {
    // Check for overlapping assignments that might conflict
    // This is a simplified validation - would need more sophisticated checking
    return true;
}

std::vector<std::string> MaterialAssignmentManager::get_validation_warnings() const {
    std::vector<std::string> warnings;

    // Check for unassigned faces
    if (face_assignments_.empty() && object_assignments_.empty() && layer_assignments_.empty()) {
        warnings.push_back("No material assignments found");
    }

    // Check for gradient assignments without proper setup
    for (const auto& [face, assignment] : face_assignments_) {
        if (assignment.assignment_type == MaterialAssignmentType::GRADIENT && !assignment.gradient_info) {
            warnings.push_back("Face " + std::to_string(face) + " has gradient type but no gradient info");
        }
    }

    return warnings;
}

bool MaterialAssignmentManager::optimize_tool_changes() {
    // Optimize face order to minimize tool changes
    std::vector<int> optimized_faces = optimize_face_order(get_faces_for_material(paint_state_.current_material));

    // Reorder assignments based on optimization
    // This is simplified - would need more sophisticated reordering
    return true;
}

bool MaterialAssignmentManager::minimize_material_transitions() {
    // Optimize material order to minimize transitions
    std::vector<std::string> materials = get_used_materials();
    std::vector<std::string> optimized_materials = optimize_material_order(materials);

    // Reassign based on optimized order
    // This is simplified - would need more sophisticated reassignment
    return true;
}

void MaterialAssignmentManager::apply_to_mesh(MultiMaterialMesh& mesh) const {
    // Apply all assignments to the mesh
    mesh.face_materials.clear();

    // Apply face assignments
    for (const auto& [face_index, assignment] : face_assignments_) {
        if (face_index < static_cast<int>(mesh.triangles.size())) {
            mesh.face_materials.push_back(assignment);
        }
    }

    // Ensure all faces have assignments
    while (mesh.face_materials.size() < mesh.triangles.size()) {
        MaterialAssignment default_assignment;
        default_assignment.material_id = 0;
        default_assignment.material_name = "PLA";
        default_assignment.assignment_type = MaterialAssignmentType::PER_FACE;
        default_assignment.is_valid = true;
        default_assignment.priority = 0.0;
        default_assignment.blend_ratio = 1.0;
        mesh.face_materials.push_back(default_assignment);
    }

    // Update mesh metadata
    std::set<std::string> used_materials;
    for (const auto& assignment : mesh.face_materials) {
        used_materials.insert(assignment.material_name);
    }
    mesh.material_names = std::vector<std::string>(used_materials.begin(), used_materials.end());
    mesh.total_materials = static_cast<int>(mesh.material_names.size());
    mesh.is_multi_material = mesh.total_materials > 1;
}

void MaterialAssignmentManager::load_from_mesh(const MultiMaterialMesh& mesh) {
    // Load assignments from mesh
    face_assignments_.clear();

    for (size_t i = 0; i < mesh.face_materials.size(); ++i) {
        face_assignments_[static_cast<int>(i)] = mesh.face_materials[i];
    }
}

bool MaterialAssignmentManager::save_assignments(const std::string& filepath) const {
    try {
        std::ofstream file(filepath);
        if (!file.is_open()) return false;

        file << "[FACE_ASSIGNMENTS]\n";
        for (const auto& [face, assignment] : face_assignments_) {
            file << face << "|" << assignment.material_name << "|"
                 << static_cast<int>(assignment.assignment_type) << "|"
                 << assignment.blend_ratio << "\n";
        }

        file << "\n[OBJECT_ASSIGNMENTS]\n";
        for (const auto& [object, assignment] : object_assignments_) {
            file << object << "|" << assignment.material_name << "\n";
        }

        file.close();
        return true;
    } catch (...) {
        return false;
    }
}

bool MaterialAssignmentManager::load_assignments(const std::string& filepath) {
    try {
        std::ifstream file(filepath);
        if (!file.is_open()) return false;

        clear_all_assignments();

        std::string line;
        bool reading_faces = false;
        bool reading_objects = false;

        while (std::getline(file, line)) {
            if (line == "[FACE_ASSIGNMENTS]") {
                reading_faces = true;
                reading_objects = false;
                continue;
            } else if (line == "[OBJECT_ASSIGNMENTS]") {
                reading_objects = true;
                reading_faces = false;
                continue;
            }

            if (reading_faces && !line.empty()) {
                std::stringstream ss(line);
                int face;
                std::string material_name;
                int assignment_type;
                double blend_ratio;

                std::getline(ss, line, '|');
                face = std::stoi(line);
                std::getline(ss, material_name, '|');
                std::getline(ss, line, '|');
                assignment_type = std::stoi(line);
                std::getline(ss, line, '|');
                blend_ratio = std::stod(line);

                MaterialAssignment assignment;
                assignment.material_id = static_cast<int>(face_assignments_.size());
                assignment.material_name = material_name;
                assignment.assignment_type = static_cast<MaterialAssignmentType>(assignment_type);
                assignment.blend_ratio = blend_ratio;
                assignment.is_valid = true;
                assignment.priority = 1.0;

                face_assignments_[face] = assignment;
            } else if (reading_objects && !line.empty()) {
                std::stringstream ss(line);
                std::string object_id, material_name;

                std::getline(ss, object_id, '|');
                std::getline(ss, material_name, '|');

                assign_material_to_object(object_id, material_name);
            }
        }

        file.close();
        return true;
    } catch (...) {
        return false;
    }
}

std::vector<int> MaterialAssignmentManager::optimize_face_order(const std::vector<int>& faces) const {
    // Simple optimization - sort faces spatially if we had geometry data
    // For now, just return the faces as-is
    return faces;
}

std::vector<std::string> MaterialAssignmentManager::optimize_material_order(const std::vector<std::string>& materials) const {
    // Simple optimization - group by material type
    std::map<std::string, std::vector<std::string>> type_groups;
    for (const auto& material : materials) {
        // Extract material type (simplified)
        std::string type = material;
        if (material.find("PLA") != std::string::npos) type = "PLA";
        else if (material.find("ABS") != std::string::npos) type = "ABS";
        else if (material.find("PETG") != std::string::npos) type = "PETG";

        type_groups[type].push_back(material);
    }

    std::vector<std::string> optimized;
    for (const auto& [type, materials_in_type] : type_groups) {
        optimized.insert(optimized.end(), materials_in_type.begin(), materials_in_type.end());
    }

    return optimized;
}

double MaterialAssignmentManager::calculate_transition_cost(const std::string& from_material, const std::string& to_material) const {
    if (from_material == to_material) return 0.0;

    // Basic cost calculation based on material type differences
    double cost = 1.0;  // Base cost for any material change

    // Higher cost for very different materials
    if ((from_material.find("PLA") != std::string::npos && to_material.find("ABS") != std::string::npos) ||
        (from_material.find("ABS") != std::string::npos && to_material.find("PLA") != std::string::npos)) {
        cost = 3.0;  // High cost for PLA-ABS transitions
    } else if ((from_material.find("TPU") != std::string::npos) || (to_material.find("TPU") != std::string::npos)) {
        cost = 2.5;  // High cost for TPU transitions (temperature differences)
    }

    return cost;
}

} // namespace multimat
} // namespace turbo_snail