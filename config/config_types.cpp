/**
 * @file config_types.cpp
 * @brief Implementation of configuration types and utilities
 */

#include "config_types.hpp"
#include <sstream>
#include <iomanip>
#include <regex>
#include <algorithm>
#include <cctype>

namespace turbo_snail {
namespace config {

// ConfigVersion implementation
std::string ConfigVersion::to_string() const {
    std::ostringstream oss;
    oss << major << "." << minor << "." << patch;
    return oss.str();
}

bool ConfigVersion::is_compatible_with(const ConfigVersion& other) const {
    // Simple compatibility check - major version must match
    return major == other.major;
}

// ConfigValue conversion implementations
namespace config_utils {

template<>
bool config_value_to<bool>(const ConfigValue& value) {
    if (std::holds_alternative<bool>(value)) {
        return std::get<bool>(value);
    }
    if (std::holds_alternative<int>(value)) {
        return std::get<int>(value) != 0;
    }
    if (std::holds_alternative<double>(value)) {
        return std::get<double>(value) != 0.0;
    }
    if (std::holds_alternative<std::string>(value)) {
        std::string str = std::get<std::string>(value);
        std::transform(str.begin(), str.end(), str.begin(), ::tolower);
        return str == "true" || str == "yes" || str == "1" || str == "on";
    }
    throw std::bad_variant_access();
}

template<>
int config_value_to<int>(const ConfigValue& value) {
    if (std::holds_alternative<int>(value)) {
        return std::get<int>(value);
    }
    if (std::holds_alternative<double>(value)) {
        return static_cast<int>(std::get<double>(value));
    }
    if (std::holds_alternative<bool>(value)) {
        return std::get<bool>(value) ? 1 : 0;
    }
    if (std::holds_alternative<std::string>(value)) {
        try {
            return std::stoi(std::get<std::string>(value));
        } catch (const std::exception&) {
            throw std::bad_variant_access();
        }
    }
    throw std::bad_variant_access();
}

template<>
double config_value_to<double>(const ConfigValue& value) {
    if (std::holds_alternative<double>(value)) {
        return std::get<double>(value);
    }
    if (std::holds_alternative<int>(value)) {
        return static_cast<double>(std::get<int>(value));
    }
    if (std::holds_alternative<bool>(value)) {
        return std::get<bool>(value) ? 1.0 : 0.0;
    }
    if (std::holds_alternative<std::string>(value)) {
        try {
            return std::stod(std::get<std::string>(value));
        } catch (const std::exception&) {
            throw std::bad_variant_access();
        }
    }
    throw std::bad_variant_access();
}

template<>
std::string config_value_to<std::string>(const ConfigValue& value) {
    return config_value_to_string(value);
}

template<>
ConfigValue config_value_from<bool>(const bool& value) {
    return value;
}

template<>
ConfigValue config_value_from<int>(const int& value) {
    return value;
}

template<>
ConfigValue config_value_from<double>(const double& value) {
    return value;
}

template<>
ConfigValue config_value_from<std::string>(const std::string& value) {
    return value;
}

template<>
bool can_convert_config_value<bool>(const ConfigValue& value) {
    try {
        config_value_to<bool>(value);
        return true;
    } catch (const std::bad_variant_access&) {
        return false;
    }
}

template<>
bool can_convert_config_value<int>(const ConfigValue& value) {
    try {
        config_value_to<int>(value);
        return true;
    } catch (const std::bad_variant_access&) {
        return false;
    }
}

template<>
bool can_convert_config_value<double>(const ConfigValue& value) {
    try {
        config_value_to<double>(value);
        return true;
    } catch (const std::bad_variant_access&) {
        return false;
    }
}

template<>
bool can_convert_config_value<std::string>(const ConfigValue& value) {
    try {
        config_value_to_string(value);
        return true;
    } catch (const std::bad_variant_access&) {
        return false;
    }
}

std::string config_value_to_string(const ConfigValue& value) {
    std::ostringstream oss;

    std::visit([&oss](const auto& arg) {
        if constexpr (std::is_same_v<std::decay_t<decltype(arg)>, bool>) {
            oss << (arg ? "true" : "false");
        } else if constexpr (std::is_same_v<std::decay_t<decltype(arg)>, std::string>) {
            oss << arg;
        } else if constexpr (std::is_same_v<std::decay_t<decltype(arg)>, std::vector<bool>> ||
                           std::is_same_v<std::decay_t<decltype(arg)>, std::vector<int>> ||
                           std::is_same_v<std::decay_t<decltype(arg)>, std::vector<double>> ||
                           std::is_same_v<std::decay_t<decltype(arg)>, std::vector<std::string>>) {
            oss << "[";
            bool first = true;
            for (const auto& item : arg) {
                if (!first) oss << ", ";
                if constexpr (std::is_same_v<std::decay_t<decltype(item)>, bool>) {
                    oss << (item ? "true" : "false");
                } else {
                    oss << item;
                }
                first = false;
            }
            oss << "]";
        } else {
            oss << arg;
        }
    }, value);

    return oss.str();
}

std::optional<ConfigValue> config_value_from_string(const std::string& str, const std::string& type_hint) {
    try {
        // Try to parse as boolean
        if (type_hint == "bool" || type_hint.empty()) {
            std::string lower_str = str;
            std::transform(lower_str.begin(), lower_str.end(), lower_str.begin(), ::tolower);
            if (lower_str == "true" || lower_str == "false" || lower_str == "yes" || lower_str == "no" ||
                lower_str == "on" || lower_str == "off" || lower_str == "1" || lower_str == "0") {
                return config_value_from<bool>(lower_str == "true" || lower_str == "yes" || lower_str == "on" || lower_str == "1");
            }
        }

        // Try to parse as integer
        if (type_hint == "int" || type_hint.empty()) {
            try {
                return config_value_from<int>(std::stoi(str));
            } catch (const std::exception&) {
                // Not an integer, continue
            }
        }

        // Try to parse as double
        if (type_hint == "double" || type_hint.empty()) {
            try {
                return config_value_from<double>(std::stod(str));
            } catch (const std::exception&) {
                // Not a double, continue
            }
        }

        // Try to parse as array
        if (str.size() >= 2 && str.front() == '[' && str.back() == ']') {
            std::string content = str.substr(1, str.size() - 2);
            std::vector<std::string> items;
            std::stringstream ss(content);
            std::string item;

            while (std::getline(ss, item, ',')) {
                // Trim whitespace
                item.erase(0, item.find_first_not_of(" \t\n\r\f\v"));
                item.erase(item.find_last_not_of(" \t\n\r\f\v") + 1);
                items.push_back(item);
            }

            if (!items.empty()) {
                // Try to determine array type
                bool all_bools = true;
                bool all_ints = true;
                bool all_doubles = true;

                for (const auto& array_item : items) {
                    if (!can_convert_config_value<bool>(ConfigValue(array_item))) {
                        all_bools = false;
                    }
                    if (!can_convert_config_value<int>(ConfigValue(array_item))) {
                        all_ints = false;
                    }
                    if (!can_convert_config_value<double>(ConfigValue(array_item))) {
                        all_doubles = false;
                    }
                }

                if (all_bools) {
                    std::vector<bool> bool_array;
                    for (const auto& array_item : items) {
                        bool_array.push_back(config_value_to<bool>(ConfigValue(array_item)));
                    }
                    return bool_array;
                } else if (all_ints) {
                    std::vector<int> int_array;
                    for (const auto& array_item : items) {
                        int_array.push_back(config_value_to<int>(ConfigValue(array_item)));
                    }
                    return int_array;
                } else if (all_doubles) {
                    std::vector<double> double_array;
                    for (const auto& array_item : items) {
                        double_array.push_back(config_value_to<double>(ConfigValue(array_item)));
                    }
                    return double_array;
                }
            }

            // Default to string array
            return items;
        }

        // Default to string
        return str;

    } catch (const std::exception&) {
        return std::nullopt;
    }
}

bool config_values_equal(const ConfigValue& a, const ConfigValue& b) {
    if (a.index() != b.index()) {
        // Try to convert for comparison
        try {
            if (std::holds_alternative<double>(a) && std::holds_alternative<int>(b)) {
                return std::get<double>(a) == static_cast<double>(std::get<int>(b));
            }
            if (std::holds_alternative<int>(a) && std::holds_alternative<double>(b)) {
                return static_cast<double>(std::get<int>(a)) == std::get<double>(b);
            }
            if (std::holds_alternative<bool>(a) && std::holds_alternative<int>(b)) {
                return std::get<bool>(a) == (std::get<int>(b) != 0);
            }
            if (std::holds_alternative<int>(a) && std::holds_alternative<bool>(b)) {
                return (std::get<int>(a) != 0) == std::get<bool>(b);
            }
        } catch (const std::bad_variant_access&) {
            return false;
        }
        return false;
    }

    // Same type, compare directly
    return std::visit([&b](const auto& arg) {
        using T = std::decay_t<decltype(arg)>;
        if constexpr (std::is_same_v<T, bool>) {
            return arg == std::get<bool>(b);
        } else if constexpr (std::is_same_v<T, int>) {
            return arg == std::get<int>(b);
        } else if constexpr (std::is_same_v<T, double>) {
            return arg == std::get<double>(b);
        } else if constexpr (std::is_same_v<T, std::string>) {
            return arg == std::get<std::string>(b);
        } else {
            // For vector types, compare element-wise
            return arg == std::get<T>(b);
        }
    }, a);
}

bool is_config_value_in_range(const ConfigValue& value, const ConfigValue& min, const ConfigValue& max) {
    try {
        if (std::holds_alternative<double>(value)) {
            double val = std::get<double>(value);
            double min_val = config_value_to<double>(min);
            double max_val = config_value_to<double>(max);
            return val >= min_val && val <= max_val;
        } else if (std::holds_alternative<int>(value)) {
            int val = std::get<int>(value);
            int min_val = config_value_to<int>(min);
            int max_val = config_value_to<int>(max);
            return val >= min_val && val <= max_val;
        }
    } catch (const std::bad_variant_access&) {
        return false;
    }
    return false;
}

bool is_config_value_allowed(const ConfigValue& value, const std::vector<ConfigValue>& allowed_values) {
    for (const auto& allowed : allowed_values) {
        if (config_values_equal(value, allowed)) {
            return true;
        }
    }
    return false;
}

} // namespace config_utils

// Stream operators
std::ostream& operator<<(std::ostream& os, const ConfigValue& value) {
    os << config_utils::config_value_to_string(value);
    return os;
}

std::istream& operator>>(std::istream& is, ConfigValue& value) {
    std::string str;
    is >> str;
    auto parsed = config_utils::config_value_from_string(str, "");
    if (parsed) {
        value = *parsed;
    } else {
        is.setstate(std::ios::failbit);
    }
    return is;
}

// Hash function
size_t ConfigValueHash::operator()(const ConfigValue& value) const {
    return std::hash<std::string>{}(config_utils::config_value_to_string(value));
}

// Equality operators
bool operator==(const ConfigValue& a, const ConfigValue& b) {
    return config_utils::config_values_equal(a, b);
}

bool operator!=(const ConfigValue& a, const ConfigValue& b) {
    return !config_utils::config_values_equal(a, b);
}

} // namespace config
} // namespace turbo_snail