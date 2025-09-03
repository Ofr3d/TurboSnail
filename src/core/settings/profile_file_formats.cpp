#include "profile_manager.hpp"
#include "../../utils/logging.hpp"
#include <fstream>
#include <regex>
#include <sstream>
#include <iomanip>
#include <chrono>
#include <iterator>

namespace mako::settings {

bool ProfileManager::parse_ini_format(const std::filesystem::path& file_path, 
                                     std::map<std::string, SettingValue>& settings) {
    std::ifstream file(file_path);
    if (!file.is_open()) {
        utils::Logger::instance().error("Cannot open INI file: " + file_path.string());
        return false;
    }
    
    std::string line;
    std::string current_section;
    int line_number = 0;
    
    // Regular expressions for parsing
    std::regex section_regex("^\\s*\\[([^\\]]+)\\]\\s*$");
    std::regex setting_regex("^\\s*([^=]+?)\\s*=\\s*(.*?)\\s*$");
    std::regex comment_regex("^\\s*[#;]");
    
    while (std::getline(file, line)) {
        line_number++;
        
        // Skip empty lines and comments
        if (line.empty() || std::regex_match(line, comment_regex)) {
            continue;
        }
        
        std::smatch match;
        
        // Check for section header
        if (std::regex_match(line, match, section_regex)) {
            current_section = match[1].str();
            continue;
        }
        
        // Check for key=value pair
        if (std::regex_match(line, match, setting_regex)) {
            std::string key = match[1].str();
            std::string value_str = match[2].str();
            
            // Add section prefix if we're in a section
            if (!current_section.empty()) {
                key = current_section + "." + key;
            }
            
            // Parse the value based on its format
            SettingValue value = parse_setting_value(value_str);
            settings[key] = value;
            
            utils::Logger::instance().debug("Parsed INI setting: " + key + " = " + value_str);
            continue;
        }
        
        // If we reach here, the line couldn't be parsed
        utils::Logger::instance().warn("Invalid INI syntax at line " + std::to_string(line_number) + ": " + line);
    }
    
    utils::Logger::instance().info("Loaded " + std::to_string(settings.size()) + " settings from INI file");
    return true;
}

bool ProfileManager::write_ini_format(const std::map<std::string, SettingValue>& settings, 
                                     const std::filesystem::path& file_path) {
    std::ofstream file(file_path);
    if (!file.is_open()) {
        utils::Logger::instance().error("Cannot write INI file: " + file_path.string());
        return false;
    }
    
    // Write header
    file << "# MakoSlicer Configuration File\n";
    file << "# Generated on " << get_current_timestamp() << "\n\n";
    
    // Group settings by section
    std::map<std::string, std::map<std::string, SettingValue>> sections;
    
    for (const auto& [full_key, value] : settings) {
        size_t dot_pos = full_key.find('.');
        if (dot_pos != std::string::npos) {
            std::string section = full_key.substr(0, dot_pos);
            std::string key = full_key.substr(dot_pos + 1);
            sections[section][key] = value;
        } else {
            sections["main"][full_key] = value;
        }
    }
    
    // Write sections
    for (const auto& [section_name, section_settings] : sections) {
        if (section_name != "main") {
            file << "[" << section_name << "]\n";
        }
        
        for (const auto& [key, value] : section_settings) {
            file << key << " = " << format_setting_value(value) << "\n";
        }
        
        file << "\n";
    }
    
    utils::Logger::instance().info("Wrote " + std::to_string(settings.size()) + " settings to INI file");
    return true;
}

bool ProfileManager::parse_json_format(const std::filesystem::path& file_path,
                                      std::map<std::string, SettingValue>& settings) {
    std::ifstream file(file_path);
    if (!file.is_open()) {
        utils::Logger::instance().error("Cannot open JSON file: " + file_path.string());
        return false;
    }
    
    // Read entire file into string
    std::string json_content((std::istreambuf_iterator<char>(file)),
                            std::istreambuf_iterator<char>());
    
    // Basic JSON parsing (simplified - for production use a proper JSON library)
    return parse_json_object(json_content, settings, "");
}

bool ProfileManager::write_json_format(const std::map<std::string, SettingValue>& settings,
                                      const std::filesystem::path& file_path) {
    std::ofstream file(file_path);
    if (!file.is_open()) {
        utils::Logger::instance().error("Cannot write JSON file: " + file_path.string());
        return false;
    }
    
    file << "{\n";
    file << "  \"_metadata\": {\n";
    file << "    \"generator\": \"MakoSlicer\",\n";
    file << "    \"version\": \"1.0\",\n";
    file << "    \"timestamp\": \"" << get_current_timestamp() << "\"\n";
    file << "  },\n";
    file << "  \"settings\": {\n";
    
    bool first = true;
    for (const auto& [key, value] : settings) {
        if (!first) {
            file << ",\n";
        }
        first = false;
        
        file << "    \"" << escape_json_string(key) << "\": " << format_setting_value_json(value);
    }
    
    file << "\n  }\n";
    file << "}\n";
    
    utils::Logger::instance().info("Wrote " + std::to_string(settings.size()) + " settings to JSON file");
    return true;
}

SettingValue ProfileManager::parse_setting_value(const std::string& value_str) {
    // Try to determine the type and parse accordingly
    std::string trimmed = trim_string(value_str);
    
    // Boolean values
    if (trimmed == "true" || trimmed == "True" || trimmed == "TRUE" || trimmed == "1") {
        return true;
    }
    if (trimmed == "false" || trimmed == "False" || trimmed == "FALSE" || trimmed == "0") {
        return false;
    }
    
    // Numeric values
    if (std::regex_match(trimmed, std::regex("^-?\\d+$"))) {
        return std::stoi(trimmed);
    }
    if (std::regex_match(trimmed, std::regex("^-?\\d+\\.\\d+$"))) {
        return std::stod(trimmed);
    }
    
    // Array values (semicolon-separated)
    if (trimmed.find(';') != std::string::npos) {
        std::vector<double> array_values;
        std::stringstream ss(trimmed);
        std::string item;
        
        while (std::getline(ss, item, ';')) {
            item = trim_string(item);
            try {
                array_values.push_back(std::stod(item));
            } catch (const std::exception&) {
                // If parsing fails, treat as string
                return trimmed;
            }
        }
        
        if (!array_values.empty()) {
            return array_values;
        }
    }
    
    // Default to string
    return trimmed;
}

std::string ProfileManager::format_setting_value(const SettingValue& value) {
    if (std::holds_alternative<bool>(value)) {
        return std::get<bool>(value) ? "true" : "false";
    }
    if (std::holds_alternative<int>(value)) {
        return std::to_string(std::get<int>(value));
    }
    if (std::holds_alternative<double>(value)) {
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(6) << std::get<double>(value);
        return oss.str();
    }
    if (std::holds_alternative<std::string>(value)) {
        return std::get<std::string>(value);
    }
    if (std::holds_alternative<std::vector<double>>(value)) {
        const auto& vec = std::get<std::vector<double>>(value);
        std::ostringstream oss;
        for (size_t i = 0; i < vec.size(); ++i) {
            if (i > 0) oss << ";";
            oss << std::fixed << std::setprecision(6) << vec[i];
        }
        return oss.str();
    }
    
    return "";
}

std::string ProfileManager::format_setting_value_json(const SettingValue& value) {
    if (std::holds_alternative<bool>(value)) {
        return std::get<bool>(value) ? "true" : "false";
    }
    if (std::holds_alternative<int>(value)) {
        return std::to_string(std::get<int>(value));
    }
    if (std::holds_alternative<double>(value)) {
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(6) << std::get<double>(value);
        return oss.str();
    }
    if (std::holds_alternative<std::string>(value)) {
        return "\"" + escape_json_string(std::get<std::string>(value)) + "\"";
    }
    if (std::holds_alternative<std::vector<double>>(value)) {
        const auto& vec = std::get<std::vector<double>>(value);
        std::ostringstream oss;
        oss << "[";
        for (size_t i = 0; i < vec.size(); ++i) {
            if (i > 0) oss << ", ";
            oss << std::fixed << std::setprecision(6) << vec[i];
        }
        oss << "]";
        return oss.str();
    }
    
    return "null";
}

bool ProfileManager::parse_json_object(const std::string& json_str, 
                                      std::map<std::string, SettingValue>& settings,
                                      const std::string& prefix) {
    // Simplified JSON parser - in production, use a proper library like nlohmann/json
    // This is a basic implementation for demonstration
    
    // Remove whitespace and find the settings object
    std::string content = json_str;
    size_t settings_pos = content.find("\"settings\"");
    if (settings_pos == std::string::npos) {
        return false;
    }
    
    // Find the opening brace of the settings object
    size_t brace_pos = content.find('{', settings_pos);
    if (brace_pos == std::string::npos) {
        return false;
    }
    
    // Extract key-value pairs (simplified parsing)
    std::regex setting_regex("\"([^\"]+)\"\\s*:\\s*([^,}\\n]+)");
    std::sregex_iterator iter(content.begin() + brace_pos, content.end(), setting_regex);
    std::sregex_iterator end;
    
    for (; iter != end; ++iter) {
        std::string key = iter->str(1);
        std::string value_str = trim_string(iter->str(2));
        
        // Remove quotes from string values
        if (value_str.front() == '"' && value_str.back() == '"') {
            value_str = value_str.substr(1, value_str.length() - 2);
        }
        
        settings[prefix + key] = parse_setting_value(value_str);
    }
    
    return true;
}

std::string ProfileManager::escape_json_string(const std::string& str) {
    std::string escaped;
    for (char c : str) {
        switch (c) {
            case '"': escaped += "\\\""; break;
            case '\\': escaped += "\\\\"; break;
            case '\n': escaped += "\\n"; break;
            case '\r': escaped += "\\r"; break;
            case '\t': escaped += "\\t"; break;
            default: escaped += c; break;
        }
    }
    return escaped;
}

std::string ProfileManager::trim_string(const std::string& str) {
    size_t start = str.find_first_not_of(" \t\n\r");
    if (start == std::string::npos) return "";
    size_t end = str.find_last_not_of(" \t\n\r");
    return str.substr(start, end - start + 1);
}

std::string ProfileManager::get_current_timestamp() {
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    std::ostringstream oss;
    oss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

} // namespace mako::settings