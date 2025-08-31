#include "parameters/print_parameters.hpp"

namespace mako {
namespace parameters {

PrintParameterManager::PrintParameterManager() {
    initializeParameters();
}

void PrintParameterManager::initializeParameters() {
    // Initialize basic parameter definitions for demo
    
    ParameterDef layer_height;
    layer_height.key = "layer_height";
    layer_height.display_name = "Layer Height";
    layer_height.description = "The height of each printed layer in millimeters";
    layer_height.tooltip = "Smaller values = higher quality, longer print time";
    layer_height.type = ParameterType::DISTANCE;
    layer_height.default_value = 0.2;
    layer_height.min_value = 0.05;
    layer_height.max_value = 0.4;
    layer_height.unit = "mm";
    layer_height.decimal_places = 2;
    
    parameter_definitions_[layer_height.key] = layer_height;
    parameter_groups_["layers"] = {"layer_height"};
}

const ParameterDef* PrintParameterManager::getParameterDefinition(const std::string& key) const {
    auto it = parameter_definitions_.find(key);
    return (it != parameter_definitions_.end()) ? &it->second : nullptr;
}

bool PrintParameterManager::setParameter(const std::string& key, const ParameterValue& value) {
    return true; // Stub implementation
}

ParameterValue PrintParameterManager::getParameter(const std::string& key) const {
    auto it = parameter_definitions_.find(key);
    if (it != parameter_definitions_.end()) {
        return it->second.default_value;
    }
    return ParameterValue{};
}

std::vector<std::string> PrintParameterManager::getParametersInSection(const std::string& section) const {
    auto it = parameter_groups_.find(section);
    return (it != parameter_groups_.end()) ? it->second : std::vector<std::string>{};
}

} // namespace parameters
} // namespace mako