/**
 * @file parameter_registry.cpp
 * @brief Implementation of the scalable parameter registry
 */

#include "parameter_registry.hpp"
#include "../../utils/logging.hpp"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cmath>
#include <limits>
#include <nlohmann/json.hpp>

namespace turbo_snail {
namespace core {

// Singleton instance
ParameterRegistry& ParameterRegistry::instance() {
    static ParameterRegistry instance;
    return instance;
}

ParameterRegistry::ParameterRegistry() {
    initialize_physics_calculators();
    apply_default_values();
}

void ParameterRegistry::register_parameter(const ParameterDefinition& definition) {
    if (!validate_parameter_definition(definition)) {
        LOG_ERROR("Invalid parameter definition for: " + definition.key);
        return;
    }

    parameters_[definition.key] = definition;
    build_indexes();
    build_dependency_graph();

    // Apply default value
    parameter_values_[definition.key] = definition.default_value;

    LOG_INFO("Registered parameter: " + definition.key + " in category: " + definition.category);
}

void ParameterRegistry::register_parameters(const std::vector<ParameterDefinition>& definitions) {
    for (const auto& def : definitions) {
        register_parameter(def);
    }
}

void ParameterRegistry::unregister_parameter(const std::string& key) {
    auto it = parameters_.find(key);
    if (it != parameters_.end()) {
        parameters_.erase(it);
        parameter_values_.erase(key);
        build_indexes();
        build_dependency_graph();
        LOG_INFO("Unregistered parameter: " + key);
    }
}

const ParameterDefinition* ParameterRegistry::get_parameter(const std::string& key) const {
    auto it = parameters_.find(key);
    return it != parameters_.end() ? &it->second : nullptr;
}

std::vector<const ParameterDefinition*> ParameterRegistry::get_parameters_by_category(const std::string& category) const {
    std::vector<const ParameterDefinition*> result;

    auto it = category_index_.find(category);
    if (it != category_index_.end()) {
        for (const auto& key : it->second) {
            const auto* def = get_parameter(key);
            if (def && !def->hidden) {
                result.push_back(def);
            }
        }
    }

    // Sort by display order
    std::sort(result.begin(), result.end(), [](const auto* a, const auto* b) {
        return a->display_order < b->display_order;
    });

    return result;
}

std::vector<const ParameterDefinition*> ParameterRegistry::get_parameters_by_group(const std::string& category, const std::string& group) const {
    std::vector<const ParameterDefinition*> result;

    std::string group_key = category + ":" + group;
    auto it = group_index_.find(group_key);
    if (it != group_index_.end()) {
        for (const auto& key : it->second) {
            const auto* def = get_parameter(key);
            if (def && !def->hidden) {
                result.push_back(def);
            }
        }
    }

    std::sort(result.begin(), result.end(), [](const auto* a, const auto* b) {
        return a->display_order < b->display_order;
    });

    return result;
}

std::vector<std::string> ParameterRegistry::get_all_categories() const {
    std::vector<std::string> categories;
    for (const auto& [category, keys] : category_index_) {
        categories.push_back(category);
    }
    std::sort(categories.begin(), categories.end());
    return categories;
}

std::vector<std::string> ParameterRegistry::get_all_groups(const std::string& category) const {
    std::vector<std::string> groups;
    for (const auto& [group_key, keys] : group_index_) {
        if (group_key.starts_with(category + ":")) {
            std::string group = group_key.substr(category.length() + 1);
            groups.push_back(group);
        }
    }
    std::sort(groups.begin(), groups.end());
    return groups;
}

ParameterValue ParameterRegistry::get_raw_value(const std::string& key) const {
    auto it = parameter_values_.find(key);
    if (it != parameter_values_.end()) {
        return it->second;
    }

    const auto* def = get_parameter(key);
    return def ? def->default_value : ParameterValue(false);
}

bool ParameterRegistry::set_raw_value(const std::string& key, const ParameterValue& value, const std::string& source) {
    const auto* def = get_parameter(key);
    if (!def) {
        return false;
    }

    // Validate the value
    ValidationResult validation = validate_parameter(key, value);
    if (!validation.is_valid) {
        LOG_WARNING("Parameter validation failed for " + key + ": " + validation.error_message);
        return false;
    }

    // Get old value for event
    ParameterValue old_value = get_raw_value(key);

    // Set the value
    parameter_values_[key] = value;

    // Notify callbacks
    ParameterChangeEvent event{key, old_value, value, source};
    notify_parameter_changed(event);

    // Update dependent parameters
    update_dependent_parameters(key);

    return true;
}

ValidationResult ParameterRegistry::validate_parameter(const std::string& key, const ParameterValue& value) const {
    ValidationResult result;

    const auto* def = get_parameter(key);
    if (!def) {
        result.is_valid = false;
        result.error_message = "Parameter not found: " + key;
        return result;
    }

    // Type checking
    if (value.index() != def->default_value.index()) {
        result.is_valid = false;
        result.error_message = "Type mismatch for parameter: " + key;
        return result;
    }

    // Range checking
    if (!ParameterValidator::check_range(*def, value)) {
        result.is_valid = false;
        result.error_message = "Value out of range for parameter: " + key;
        return result;
    }

    // Allowed values checking
    if (!ParameterValidator::check_allowed_values(*def, value)) {
        result.is_valid = false;
        result.error_message = "Value not in allowed values for parameter: " + key;
        return result;
    }

    // Dependencies checking
    if (!ParameterValidator::check_dependencies(*def, *this)) {
        result.warnings.push_back("Dependencies not satisfied for parameter: " + key);
    }

    // Custom validator
    if (def->validator && !def->validator(value)) {
        result.is_valid = false;
        result.error_message = "Custom validation failed for parameter: " + key;
        return result;
    }

    // Additional warnings
    auto warnings = ParameterValidator::get_validation_warnings(*def, value);
    result.warnings.insert(result.warnings.end(), warnings.begin(), warnings.end());

    return result;
}

ValidationResult ParameterRegistry::validate_all_parameters() const {
    ValidationResult overall_result;
    overall_result.is_valid = true;

    for (const auto& [key, value] : parameter_values_) {
        ValidationResult param_result = validate_parameter(key, value);
        if (!param_result.is_valid) {
            overall_result.is_valid = false;
            overall_result.error_message += key + ": " + param_result.error_message + "; ";
        }
        overall_result.warnings.insert(overall_result.warnings.end(),
                                    param_result.warnings.begin(), param_result.warnings.end());
    }

    return overall_result;
}

std::vector<std::string> ParameterRegistry::get_parameter_dependencies(const std::string& key) const {
    const auto* def = get_parameter(key);
    return def ? def->dependencies : std::vector<std::string>();
}

std::vector<std::string> ParameterRegistry::get_dependent_parameters(const std::string& key) const {
    auto it = reverse_dependency_graph_.find(key);
    return it != reverse_dependency_graph_.end() ? it->second : std::vector<std::string>();
}

bool ParameterRegistry::check_dependencies(const std::string& key) const {
    const auto* def = get_parameter(key);
    if (!def) return false;

    for (const auto& dep_key : def->dependencies) {
        auto dep_it = parameter_values_.find(dep_key);
        if (dep_it == parameter_values_.end()) {
            return false;
        }

        // Check if dependency value meets requirements
        const auto* dep_def = get_parameter(dep_key);
        if (dep_def && std::holds_alternative<bool>(dep_it->second)) {
            if (!std::get<bool>(dep_it->second)) {
                return false;
            }
        }
    }

    return true;
}

void ParameterRegistry::update_dependent_parameters(const std::string& key) {
    auto it = reverse_dependency_graph_.find(key);
    if (it == reverse_dependency_graph_.end()) {
        return;
    }

    for (const auto& dependent_key : it->second) {
        const auto* def = get_parameter(dependent_key);
        if (def && def->calculator) {
            try {
                ParameterValue calculated_value = def->calculator(get_raw_value(dependent_key));
                set_raw_value(dependent_key, calculated_value, "dependency");
            } catch (const std::exception& e) {
                LOG_WARNING("Failed to calculate dependent parameter " + dependent_key + ": " + e.what());
            }
        }
    }
}

void ParameterRegistry::resolve_dependency_conflicts() {
    // Simple conflict resolution: prioritize user-set values over calculated ones
    // More sophisticated conflict resolution can be added here
    for (auto& [key, value] : parameter_values_) {
        const auto* def = get_parameter(key);
        if (def && def->calculator) {
            try {
                ParameterValue calculated_value = def->calculator(value);
                if (calculated_value != value) {
                    LOG_WARNING("Dependency conflict detected for " + key + ", keeping user value");
                }
            } catch (const std::exception& e) {
                LOG_WARNING("Dependency calculation error for " + key + ": " + e.what());
            }
        }
    }
}

ParameterValue ParameterRegistry::calculate_physics_based_value(const std::string& key) const {
    const auto* def = get_parameter(key);
    if (!def || !def->calculator) {
        return def ? def->default_value : ParameterValue(false);
    }

    try {
        return def->calculator(def->default_value);
    } catch (const std::exception& e) {
        LOG_WARNING("Physics calculation failed for " + key + ": " + e.what());
        return def->default_value;
    }
}

void ParameterRegistry::apply_physics_based_corrections() {
    for (const auto& [key, def] : parameters_) {
        if (def.calculator) {
            try {
                ParameterValue current_value = get_raw_value(key);
                ParameterValue corrected_value = def.calculator(current_value);

                if (corrected_value != current_value) {
                    set_raw_value(key, corrected_value, "physics_correction");
                    LOG_INFO("Applied physics correction to " + key);
                }
            } catch (const std::exception& e) {
                LOG_WARNING("Physics correction failed for " + key + ": " + e.what());
            }
        }
    }
}

void ParameterRegistry::add_parameter_callback(const std::string& key, ParameterCallback callback) {
    parameter_callbacks_[key].push_back(callback);
}

void ParameterRegistry::remove_parameter_callback(const std::string& key) {
    parameter_callbacks_.erase(key);
}

void ParameterRegistry::notify_parameter_changed(const ParameterChangeEvent& event) {
    auto it = parameter_callbacks_.find(event.key);
    if (it != parameter_callbacks_.end()) {
        for (const auto& callback : it->second) {
            try {
                callback(event);
            } catch (const std::exception& e) {
                LOG_WARNING("Parameter callback error for " + event.key + ": " + e.what());
            }
        }
    }
}

void ParameterRegistry::save_to_file(const std::string& filepath) const {
    std::ofstream file(filepath);
    if (!file.is_open()) {
        LOG_ERROR("Cannot open file for writing: " + filepath);
        return;
    }

    nlohmann::json j;
    for (const auto& [key, value] : parameter_values_) {
        j[key] = value_to_string(value);
    }

    file << j.dump(4);
    LOG_INFO("Saved parameters to: " + filepath);
}

void ParameterRegistry::load_from_file(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        LOG_ERROR("Cannot open file for reading: " + filepath);
        return;
    }

    nlohmann::json j;
    file >> j;

    for (const auto& [key, value_str] : j.items()) {
        const auto* def = get_parameter(key);
        if (def) {
            ParameterValue value = string_to_value(value_str.get<std::string>(), *def);
            set_raw_value(key, value, "file");
        }
    }

    LOG_INFO("Loaded parameters from: " + filepath);
}

void ParameterRegistry::export_to_json(std::string& json) const {
    nlohmann::json j;

    // Export parameter definitions
    nlohmann::json defs = nlohmann::json::array();
    for (const auto& [key, def] : parameters_) {
        nlohmann::json def_json;
        def_json["key"] = def.key;
        def_json["category"] = def.category;
        def_json["display_name"] = def.display_name;
        def_json["description"] = def.description;
        def_json["unit"] = def.unit;
        def_json["default_value"] = value_to_string(def.default_value);
        def_json["expert_mode"] = def.expert_mode;
        def_json["group"] = def.group;
        def_json["display_order"] = def.display_order;

        defs.push_back(def_json);
    }
    j["parameter_definitions"] = defs;

    // Export current values
    nlohmann::json values;
    for (const auto& [key, value] : parameter_values_) {
        values[key] = value_to_string(value);
    }
    j["parameter_values"] = values;

    json = j.dump(4);
}

bool ParameterRegistry::import_from_json(const std::string& json) {
    try {
        nlohmann::json j = nlohmann::json::parse(json);

        // Import parameter definitions if present
        if (j.contains("parameter_definitions")) {
            for (const auto& def_json : j["parameter_definitions"]) {
                ParameterDefinition def;
                def.key = def_json["key"].get<std::string>();
                def.category = def_json["category"].get<std::string>();
                def.display_name = def_json["display_name"].get<std::string>();
                def.description = def_json["description"].get<std::string>();
                def.unit = def_json["unit"].get<std::string>();
                def.default_value = string_to_value(def_json["default_value"].get<std::string>(), def);
                def.expert_mode = def_json["expert_mode"].get<bool>();
                def.group = def_json["group"].get<std::string>();
                def.display_order = def_json["display_order"].get<int>();

                register_parameter(def);
            }
        }

        // Import values if present
        if (j.contains("parameter_values")) {
            for (const auto& [key, value_str] : j["parameter_values"].items()) {
                const auto* def = get_parameter(key);
                if (def) {
                    ParameterValue value = string_to_value(value_str.get<std::string>(), *def);
                    set_raw_value(key, value, "json_import");
                }
            }
        }

        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Failed to import JSON: " + std::string(e.what()));
        return false;
    }
}

std::vector<const ParameterDefinition*> ParameterRegistry::search_parameters(const std::string& query) const {
    std::vector<const ParameterDefinition*> results;
    std::string lower_query = query;
    std::transform(lower_query.begin(), lower_query.end(), lower_query.begin(), ::tolower);

    for (const auto& [key, def] : parameters_) {
        if (def.hidden) continue;

        // Search in key, display name, description, and tags
        std::string search_text = def.key + " " + def.display_name + " " + def.description;
        for (const auto& tag : def.tags) {
            search_text += " " + tag;
        }

        std::transform(search_text.begin(), search_text.end(), search_text.begin(), ::tolower);

        if (search_text.find(lower_query) != std::string::npos) {
            results.push_back(&def);
        }
    }

    return results;
}

std::vector<const ParameterDefinition*> ParameterRegistry::get_parameters_by_tag(const std::string& tag) const {
    std::vector<const ParameterDefinition*> results;

    auto it = tag_index_.find(tag);
    if (it != tag_index_.end()) {
        for (const auto& key : it->second) {
            const auto* def = get_parameter(key);
            if (def && !def->hidden) {
                results.push_back(def);
            }
        }
    }

    return results;
}

size_t ParameterRegistry::get_parameter_count() const {
    return parameters_.size();
}

size_t ParameterRegistry::get_category_count() const {
    return category_index_.size();
}

std::unordered_map<std::string, size_t> ParameterRegistry::get_category_statistics() const {
    std::unordered_map<std::string, size_t> stats;

    for (const auto& [category, keys] : category_index_) {
        stats[category] = keys.size();
    }

    return stats;
}

void ParameterRegistry::dump_parameter_registry() const {
    LOG_INFO("=== Parameter Registry Dump ===");
    LOG_INFO("Total parameters: " + std::to_string(parameters_.size()));
    LOG_INFO("Categories: " + std::to_string(category_index_.size()));

    for (const auto& [category, keys] : category_index_) {
        LOG_INFO("Category '" + category + "': " + std::to_string(keys.size()) + " parameters");
        for (const auto& key : keys) {
            const auto* def = get_parameter(key);
            if (def) {
                LOG_INFO("  - " + key + " (" + def->display_name + ")");
            }
        }
    }
}

void ParameterRegistry::validate_registry_integrity() const {
    LOG_INFO("Validating parameter registry integrity...");

    // Check for orphaned dependencies
    auto orphans = get_orphaned_dependencies();
    if (!orphans.empty()) {
        LOG_WARNING("Found " + std::to_string(orphans.size()) + " orphaned dependencies:");
        for (const auto& orphan : orphans) {
            LOG_WARNING("  - " + orphan);
        }
    }

    // Check for circular dependencies
    // (Implementation would require cycle detection in dependency graph)

    // Check for duplicate keys
    if (parameters_.size() != parameter_values_.size()) {
        LOG_WARNING("Parameter count mismatch between definitions and values");
    }

    LOG_INFO("Registry integrity validation complete");
}

std::vector<std::string> ParameterRegistry::get_orphaned_dependencies() const {
    std::vector<std::string> orphans;

    for (const auto& [key, def] : parameters_) {
        for (const auto& dep_key : def.dependencies) {
            if (parameters_.find(dep_key) == parameters_.end()) {
                orphans.push_back(key + " -> " + dep_key);
            }
        }
    }

    return orphans;
}

// Private helper methods
void ParameterRegistry::build_indexes() {
    category_index_.clear();
    group_index_.clear();
    tag_index_.clear();

    for (const auto& [key, def] : parameters_) {
        // Category index
        category_index_[def.category].push_back(key);

        // Group index
        if (!def.group.empty()) {
            std::string group_key = def.category + ":" + def.group;
            group_index_[group_key].push_back(key);
        }

        // Tag index
        for (const auto& tag : def.tags) {
            tag_index_[tag].push_back(key);
        }
    }
}

void ParameterRegistry::build_dependency_graph() {
    dependency_graph_.clear();
    reverse_dependency_graph_.clear();

    for (const auto& [key, def] : parameters_) {
        dependency_graph_[key] = def.dependencies;

        // Build reverse dependency graph
        for (const auto& dep_key : def.dependencies) {
            reverse_dependency_graph_[dep_key].push_back(key);
        }
    }
}

bool ParameterRegistry::validate_parameter_definition(const ParameterDefinition& def) const {
    if (def.key.empty()) {
        LOG_ERROR("Parameter key cannot be empty");
        return false;
    }

    if (def.category.empty()) {
        LOG_ERROR("Parameter category cannot be empty for: " + def.key);
        return false;
    }

    if (def.display_name.empty()) {
        LOG_ERROR("Parameter display name cannot be empty for: " + def.key);
        return false;
    }

    // Check for duplicate keys
    if (parameters_.find(def.key) != parameters_.end()) {
        LOG_ERROR("Duplicate parameter key: " + def.key);
        return false;
    }

    return true;
}

std::string ParameterRegistry::value_to_string(const ParameterValue& value) const {
    if (std::holds_alternative<bool>(value)) {
        return std::get<bool>(value) ? "true" : "false";
    } else if (std::holds_alternative<int>(value)) {
        return std::to_string(std::get<int>(value));
    } else if (std::holds_alternative<double>(value)) {
        return std::to_string(std::get<double>(value));
    } else if (std::holds_alternative<std::string>(value)) {
        return std::get<std::string>(value);
    }
    return "unknown";
}

ParameterValue ParameterRegistry::string_to_value(const std::string& str, const ParameterDefinition& def) const {
    try {
        if (std::holds_alternative<bool>(def.default_value)) {
            return str == "true" || str == "1";
        } else if (std::holds_alternative<int>(def.default_value)) {
            return std::stoi(str);
        } else if (std::holds_alternative<double>(def.default_value)) {
            return std::stod(str);
        } else if (std::holds_alternative<std::string>(def.default_value)) {
            return str;
        }
    } catch (const std::exception& e) {
        LOG_WARNING("Failed to convert string '" + str + "' for parameter " + def.key + ": " + e.what());
    }

    return def.default_value;
}

void ParameterRegistry::apply_default_values() {
    for (const auto& [key, def] : parameters_) {
        parameter_values_[key] = def.default_value;
    }
}

void ParameterRegistry::initialize_physics_calculators() {
    // Physics calculators will be initialized here
    // This is where we'd set up the calculator functions for various parameters
}

// Physics calculation implementations
ParameterValue ParameterRegistry::calculate_print_speed_default(const ParameterDefinition& def) const {
    if (!std::holds_alternative<double>(def.default_value)) {
        return def.default_value;
    }

    double nozzle_diameter = get_value<double>("nozzle_diameter").value_or(0.4);
    return PhysicsCalculator::calculate_optimal_print_speed(nozzle_diameter);
}

ParameterValue ParameterRegistry::calculate_layer_height_default(const ParameterDefinition& def) const {
    if (!std::holds_alternative<double>(def.default_value)) {
        return def.default_value;
    }

    double nozzle_diameter = get_value<double>("nozzle_diameter").value_or(0.4);
    return PhysicsCalculator::calculate_optimal_layer_height(nozzle_diameter);
}

ParameterValue ParameterRegistry::calculate_fan_speed_default(const ParameterDefinition& def) const {
    if (!std::holds_alternative<double>(def.default_value)) {
        return def.default_value;
    }

    double layer_time = get_value<double>("min_layer_time").value_or(10.0);
    return PhysicsCalculator::calculate_cooling_fan_speed(layer_time);
}

ParameterValue ParameterRegistry::calculate_acceleration_default(const ParameterDefinition& def) const {
    if (!std::holds_alternative<double>(def.default_value)) {
        return def.default_value;
    }

    double nozzle_diameter = get_value<double>("nozzle_diameter").value_or(0.4);
    return PhysicsCalculator::calculate_acceleration_limit(nozzle_diameter);
}

ParameterValue ParameterRegistry::calculate_temperature_default(const ParameterDefinition& def) const {
    if (!std::holds_alternative<double>(def.default_value)) {
        return def.default_value;
    }

    std::string material_type = get_value<std::string>("selected_material_type").value_or("PLA");
    double layer_height = get_value<double>("layer_height").value_or(0.2);
    return PhysicsCalculator::calculate_optimal_nozzle_temp(material_type, layer_height);
}

// ParameterValidator implementation
ValidationResult ParameterValidator::validate_value(const ParameterDefinition& def, const ParameterValue& value) {
    ValidationResult result;

    if (!check_range(def, value)) {
        result.is_valid = false;
        result.error_message = "Value out of range for parameter: " + def.key;
        return result;
    }

    if (!check_allowed_values(def, value)) {
        result.is_valid = false;
        result.error_message = "Value not in allowed values for parameter: " + def.key;
        return result;
    }

    result.is_valid = true;
    return result;
}

bool ParameterValidator::check_range(const ParameterDefinition& def, const ParameterValue& value) {
    if (!def.min_value && !def.max_value) {
        return true;
    }

    if (std::holds_alternative<int>(value)) {
        int val = std::get<int>(value);
        if (def.min_value && std::holds_alternative<int>(*def.min_value)) {
            if (val < std::get<int>(*def.min_value)) return false;
        }
        if (def.max_value && std::holds_alternative<int>(*def.max_value)) {
            if (val > std::get<int>(*def.max_value)) return false;
        }
    } else if (std::holds_alternative<double>(value)) {
        double val = std::get<double>(value);
        if (def.min_value && std::holds_alternative<double>(*def.min_value)) {
            if (val < std::get<double>(*def.min_value)) return false;
        }
        if (def.max_value && std::holds_alternative<double>(*def.max_value)) {
            if (val > std::get<double>(*def.max_value)) return false;
        }
    }

    return true;
}

bool ParameterValidator::check_allowed_values(const ParameterDefinition& def, const ParameterValue& value) {
    if (def.allowed_values.empty()) {
        return true;
    }

    return std::find(def.allowed_values.begin(), def.allowed_values.end(), value) != def.allowed_values.end();
}

bool ParameterValidator::check_dependencies(const ParameterDefinition& def, const ParameterRegistry& registry) {
    for (const auto& dep_key : def.dependencies) {
        if (!registry.check_dependencies(dep_key)) {
            return false;
        }
    }
    return true;
}

std::vector<std::string> ParameterValidator::get_validation_warnings(const ParameterDefinition& def, const ParameterValue& value) {
    std::vector<std::string> warnings;

    // Add warnings for extreme values
    if (std::holds_alternative<double>(value)) {
        double val = std::get<double>(value);
        if (def.min_value && std::holds_alternative<double>(*def.min_value)) {
            double min_val = std::get<double>(*def.min_value);
            if (val < min_val * 1.1) { // Within 10% of minimum
                warnings.push_back("Value close to minimum limit");
            }
        }
        if (def.max_value && std::holds_alternative<double>(*def.max_value)) {
            double max_val = std::get<double>(*def.max_value);
            if (val > max_val * 0.9) { // Within 90% of maximum
                warnings.push_back("Value close to maximum limit");
            }
        }
    }

    return warnings;
}

// PhysicsCalculator implementation
double PhysicsCalculator::calculate_optimal_print_speed(double nozzle_diameter, double material_viscosity) {
    // Basic physics: larger nozzle = higher speed capability
    // Material viscosity affects maximum speed
    return 50.0 * (nozzle_diameter / 0.4) / material_viscosity;
}

double PhysicsCalculator::calculate_safe_travel_speed(double machine_weight) {
    // Lighter machines can travel faster
    return 150.0 / std::sqrt(machine_weight);
}

double PhysicsCalculator::calculate_bridge_speed(double overhang_angle, double material_stiffness) {
    // Steeper overhangs and stiffer materials require slower speeds
    return 25.0 * (1.0 - overhang_angle / 90.0) * material_stiffness;
}

double PhysicsCalculator::calculate_optimal_nozzle_temp(const std::string& material_type, double layer_height) {
    // Material-specific temperature calculations
    if (material_type == "PLA") return 200.0 + layer_height * 50.0;
    if (material_type == "ABS") return 240.0 + layer_height * 40.0;
    if (material_type == "PETG") return 230.0 + layer_height * 45.0;
    if (material_type == "TPU") return 220.0 + layer_height * 30.0;
    return 210.0; // Default fallback
}

double PhysicsCalculator::calculate_bed_temperature(const std::string& material_type, double bed_area) {
    // Larger beds may need higher temperatures for consistency
    double base_temp = 60.0; // Default

    if (material_type == "PLA") base_temp = 60.0;
    else if (material_type == "ABS") base_temp = 110.0;
    else if (material_type == "PETG") base_temp = 85.0;
    else if (material_type == "TPU") base_temp = 50.0;

    // Larger beds get slight temperature increase
    return base_temp + std::log10(bed_area / 1000.0) * 5.0;
}

double PhysicsCalculator::calculate_cooling_fan_speed(double layer_time, double material_cooling_rate) {
    // Adaptive fan speed based on layer time
    if (layer_time > 30.0) return 0.0; // No cooling needed for long layers
    if (layer_time > 15.0) return 50.0;
    if (layer_time > 10.0) return 75.0;
    return 100.0 * material_cooling_rate;
}

double PhysicsCalculator::calculate_acceleration_limit(double nozzle_diameter, double material_density) {
    // Larger nozzles and denser materials require lower acceleration
    return 3000.0 / (nozzle_diameter * material_density);
}

double PhysicsCalculator::calculate_jerk_limit(double machine_mass, double acceleration) {
    // Jerk limit based on machine mass and acceleration
    return 10.0 * std::sqrt(acceleration / machine_mass);
}

double PhysicsCalculator::calculate_volumetric_flow_limit(double nozzle_diameter, double nozzle_length) {
    // Volumetric flow limit based on nozzle geometry
    double nozzle_area = 3.14159 * (nozzle_diameter / 2.0) * (nozzle_diameter / 2.0);
    return 15.0 * nozzle_area / (nozzle_length / 10.0);
}

double PhysicsCalculator::calculate_optimal_layer_height(double nozzle_diameter, double feature_size) {
    // Optimal layer height based on nozzle diameter and required feature resolution
    return std::min(0.75 * nozzle_diameter, feature_size * 2.0);
}

double PhysicsCalculator::calculate_line_width_compensation(double nozzle_diameter, double material_shrinkage) {
    // Line width compensation for material shrinkage
    return nozzle_diameter * (1.0 + material_shrinkage);
}

double PhysicsCalculator::calculate_infill_density_optimization(double part_strength_requirement, double weight_saving_factor) {
    // Optimize infill density based on strength requirements vs weight savings
    return 0.2 * part_strength_requirement + 0.05 * (1.0 - weight_saving_factor);
}

double PhysicsCalculator::calculate_support_overhang_angle(double material_overhang_ability) {
    // Support overhang angle based on material capabilities
    return std::min(45.0 + material_overhang_ability * 5.0, 70.0);
}

double PhysicsCalculator::calculate_support_density(double model_weight, double support_strength_requirement) {
    // Support density based on model weight and strength requirements
    return std::min(0.15 + model_weight * 0.001 * support_strength_requirement, 0.4);
}

double PhysicsCalculator::calculate_support_interface_thickness(double nozzle_diameter, double interface_quality_requirement) {
    // Support interface thickness based on nozzle size and quality requirements
    return nozzle_diameter * 0.5 * interface_quality_requirement;
}

} // namespace core
} // namespace turbo_snail