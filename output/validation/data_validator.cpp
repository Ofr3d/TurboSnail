#include "validation/data_validator.hpp"
#include <boost/regex.hpp>
#include <nlohmann/json.hpp>
#include <algorithm>
#include <random>
#include <sstream>
#include <iomanip>
#include <cctype>
#include <regex>

namespace turbo_snail::validation {

// ValidationRules implementation
ValidationRules& ValidationRules::instance() {
    static ValidationRules instance;
    return instance;
}

void ValidationRules::add_string_rule(const StringRule& rule) {
    std::lock_guard<std::mutex> lock(rules_mutex_);
    string_rules_[rule.name] = rule;
}

void ValidationRules::add_numeric_rule(const NumericRule& rule) {
    std::lock_guard<std::mutex> lock(rules_mutex_);
    numeric_rules_[rule.name] = rule;
}

void ValidationRules::add_file_rule(const FileRule& rule) {
    std::lock_guard<std::mutex> lock(rules_mutex_);
    file_rules_[rule.name] = rule;
}

void ValidationRules::add_network_rule(const NetworkRule& rule) {
    std::lock_guard<std::mutex> lock(rules_mutex_);
    network_rules_[rule.name] = rule;
}

const ValidationRules::StringRule* ValidationRules::get_string_rule(const std::string& name) const {
    std::lock_guard<std::mutex> lock(rules_mutex_);
    auto it = string_rules_.find(name);
    return it != string_rules_.end() ? &it->second : nullptr;
}

const ValidationRules::NumericRule* ValidationRules::get_numeric_rule(const std::string& name) const {
    std::lock_guard<std::mutex> lock(rules_mutex_);
    auto it = numeric_rules_.find(name);
    return it != numeric_rules_.end() ? &it->second : nullptr;
}

const ValidationRules::FileRule* ValidationRules::get_file_rule(const std::string& name) const {
    std::lock_guard<std::mutex> lock(rules_mutex_);
    auto it = file_rules_.find(name);
    return it != file_rules_.end() ? &it->second : nullptr;
}

const ValidationRules::NetworkRule* ValidationRules::get_network_rule(const std::string& name) const {
    std::lock_guard<std::mutex> lock(rules_mutex_);
    auto it = network_rules_.find(name);
    return it != network_rules_.end() ? &it->second : nullptr;
}

void ValidationRules::load_predefined_rules() {
    // Load common validation rules
    StringRule username_rule;
    username_rule.name = "username";
    username_rule.min_length = 3;
    username_rule.max_length = 50;
    username_rule.pattern = "^[a-zA-Z0-9_]+$";
    username_rule.trim_whitespace = true;
    add_string_rule(username_rule);

    StringRule email_rule;
    email_rule.name = "email";
    email_rule.min_length = 5;
    email_rule.max_length = 254;
    email_rule.pattern = "^[a-zA-Z0-9._%+-]+@[a-zA-Z0-9.-]+\\.[a-zA-Z]{2,}$";
    email_rule.trim_whitespace = true;
    add_string_rule(email_rule);

    StringRule password_rule;
    password_rule.name = "password";
    password_rule.min_length = 8;
    password_rule.max_length = 128;
    password_rule.trim_whitespace = false;
    add_string_rule(password_rule);

    NumericRule port_rule;
    port_rule.name = "port";
    port_rule.min_value = 1;
    port_rule.max_value = 65535;
    port_rule.allow_decimal = false;
    port_rule.allow_negative = false;
    add_numeric_rule(port_rule);

    NumericRule temperature_rule;
    temperature_rule.name = "temperature";
    temperature_rule.min_value = -273.15;
    temperature_rule.max_value = 1000.0;
    temperature_rule.allow_decimal = true;
    temperature_rule.allow_negative = true;
    add_numeric_rule(temperature_rule);

    load_security_rules();
}

void ValidationRules::load_security_rules() {
    // Security-related validation rules
    StringRule api_key_rule;
    api_key_rule.name = "api_key";
    api_key_rule.min_length = 16;
    api_key_rule.max_length = 256;
    api_key_rule.pattern = "^[a-zA-Z0-9_-]+$";
    api_key_rule.trim_whitespace = true;
    add_string_rule(api_key_rule);

    StringRule session_token_rule;
    session_token_rule.name = "session_token";
    session_token_rule.min_length = 32;
    session_token_rule.max_length = 512;
    session_token_rule.pattern = "^[a-zA-Z0-9+/=]+$";
    session_token_rule.trim_whitespace = false;
    add_string_rule(session_token_rule);

    NetworkRule url_rule;
    url_rule.name = "url";
    url_rule.allowed_protocols = {"http", "https"};
    url_rule.forbidden_protocols = {"file", "javascript", "data", "ftp"};
    url_rule.allow_localhost = false;
    url_rule.allow_private_ips = false;
    add_network_rule(url_rule);
}

// InputSanitizer implementation
InputSanitizer& InputSanitizer::instance() {
    static InputSanitizer instance;
    return instance;
}

SanitizationResult InputSanitizer::sanitize_string(const std::string& input, const std::string& rule_name) {
    SanitizationResult result;
    result.sanitized_value = input;
    result.was_modified = false;

    // Get validation rule
    const auto* rules = ValidationRules::instance().get_string_rule(rule_name);
    if (!rules) {
        // Apply basic sanitization if no rule found
        result.sanitized_value = apply_xss_sanitization(input);
        result.was_modified = (result.sanitized_value != input);
        return result;
    }

    // Apply rule-specific sanitization
    if (rules->trim_whitespace) {
        result.sanitized_value = trim_string(result.sanitized_value);
        result.was_modified = true;
    }

    if (sanitization_level_ >= 2) {
        result.sanitized_value = apply_xss_sanitization(result.sanitized_value);
        result.was_modified = true;
    }

    if (sanitization_level_ >= 3) {
        result.sanitized_value = apply_sql_sanitization(result.sanitized_value);
        result.was_modified = true;
    }

    if (sanitization_level_ >= 4) {
        result.sanitized_value = apply_path_sanitization(result.sanitized_value);
        result.was_modified = true;
    }

    return result;
}

std::string InputSanitizer::sanitize_html(const std::string& input) {
    std::string sanitized = input;

    // Remove dangerous HTML tags and attributes
    static const std::vector<std::string> dangerous_tags = {
        "<script", "</script", "<iframe", "</iframe", "<object", "</object",
        "<embed", "</embed", "<applet", "</applet", "<meta", "</meta"
    };

    static const std::vector<std::string> dangerous_attributes = {
        "onclick", "onload", "onerror", "onmouseover", "onmouseout",
        "onfocus", "onblur", "onchange", "onsubmit", "onreset",
        "javascript:", "data:", "vbscript:", "eval("
    };

    // Remove dangerous tags
    for (const auto& tag : dangerous_tags) {
        size_t pos = 0;
        while ((pos = sanitized.find(tag, pos)) != std::string::npos) {
            sanitized.erase(pos, tag.length());
        }
    }

    // Remove dangerous attributes
    for (const auto& attr : dangerous_attributes) {
        size_t pos = 0;
        while ((pos = sanitized.find(attr, pos)) != std::string::npos) {
            sanitized.erase(pos, attr.length());
        }
    }

    return sanitized;
}

std::string InputSanitizer::sanitize_sql(const std::string& input) {
    std::string sanitized = input;

    // Remove SQL injection patterns
    static const std::vector<std::string> sql_patterns = {
        "'", "\"", ";", "--", "/*", "*/", "xp_", "sp_",
        "union", "select", "insert", "update", "delete", "drop",
        "create", "alter", "exec(", "execute(", "eval("
    };

    for (const auto& pattern : sql_patterns) {
        size_t pos = 0;
        while ((pos = find_case_insensitive(sanitized, pattern, pos)) != std::string::npos) {
            sanitized.erase(pos, pattern.length());
        }
    }

    return sanitized;
}

std::string InputSanitizer::sanitize_filename(const std::string& filename) {
    std::string sanitized = filename;

    // Remove dangerous characters from filenames
    static const std::string dangerous_chars = "\\/:*?\"<>|";
    for (char c : dangerous_chars) {
        sanitized.erase(std::remove(sanitized.begin(), sanitized.end(), c), sanitized.end());
    }

    // Remove path traversal attempts
    static const std::vector<std::string> traversal_patterns = {
        "../", "..\\", "./", ".\\", "/", "\\"
    };

    for (const auto& pattern : traversal_patterns) {
        size_t pos = 0;
        while ((pos = sanitized.find(pattern, pos)) != std::string::npos) {
            sanitized.erase(pos, pattern.length());
        }
    }

    return sanitized;
}

std::string InputSanitizer::sanitize_path(const std::string& path) {
    std::string sanitized = path;

    // Remove path traversal attempts
    static const std::vector<std::string> traversal_patterns = {
        "../", "..\\", "./", ".\\"
    };

    for (const auto& pattern : traversal_patterns) {
        size_t pos = 0;
        while ((pos = sanitized.find(pattern, pos)) != std::string::npos) {
            sanitized.erase(pos, pattern.length());
        }
    }

    return sanitized;
}

std::string InputSanitizer::sanitize_url(const std::string& url) {
    std::string sanitized = url;

    // Basic URL sanitization
    if (sanitized.find("javascript:") != std::string::npos) {
        sanitized = "about:blank";
    }

    if (sanitized.find("data:") != std::string::npos) {
        sanitized = "about:blank";
    }

    return sanitized;
}

std::string InputSanitizer::sanitize_email(const std::string& email) {
    std::string sanitized = trim_string(email);

    // Basic email sanitization
    std::transform(sanitized.begin(), sanitized.end(), sanitized.begin(), ::tolower);

    // Remove extra characters
    sanitized.erase(std::remove(sanitized.begin(), sanitized.end(), ' '), sanitized.end());

    return sanitized;
}

std::string InputSanitizer::remove_control_characters(const std::string& input) {
    std::string sanitized;
    for (char c : input) {
        if (isprint(c) || isspace(c)) {
            sanitized += c;
        }
    }
    return sanitized;
}

std::string InputSanitizer::normalize_unicode(const std::string& input) {
    // Simple Unicode normalization - remove combining characters
    std::string normalized;
    for (size_t i = 0; i < input.size(); ) {
        unsigned char c = input[i];
        if (c >= 0x80) {
            // Skip multi-byte Unicode characters for simplicity
            i++;
            while (i < input.size() && (input[i] & 0xC0) == 0x80) {
                i++;
            }
        } else {
            normalized += c;
            i++;
        }
    }
    return normalized;
}

std::string InputSanitizer::remove_zero_width_chars(const std::string& input) {
    std::string sanitized;
    for (char c : input) {
        // Remove zero-width characters
        if (c != '\u200B' && c != '\u200C' && c != '\u200D' && c != '\uFEFF') {
            sanitized += c;
        }
    }
    return sanitized;
}

std::string InputSanitizer::escape_html_entities(const std::string& input) {
    std::string escaped;
    for (char c : input) {
        switch (c) {
            case '&':  escaped += "&amp;"; break;
            case '<':  escaped += "&lt;"; break;
            case '>':  escaped += "&gt;"; break;
            case '"':  escaped += "&quot;"; break;
            case '\'': escaped += "&#39;"; break;
            default:   escaped += c; break;
        }
    }
    return escaped;
}

std::string InputSanitizer::encode_base64(const std::string& input) {
    static const std::string base64_chars =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

    std::string result;
    for (size_t i = 0; i < input.size(); i += 3) {
        uint32_t buffer = (input[i] << 16) |
                         (i + 1 < input.size() ? input[i + 1] << 8 : 0) |
                         (i + 2 < input.size() ? input[i + 2] : 0);

        result += base64_chars[(buffer >> 18) & 0x3F];
        result += base64_chars[(buffer >> 12) & 0x3F];
        result += (i + 1 < input.size()) ? base64_chars[(buffer >> 6) & 0x3F] : '=';
        result += (i + 2 < input.size()) ? base64_chars[buffer & 0x3F] : '=';
    }

    return result;
}

std::string InputSanitizer::decode_base64(const std::string& encoded) {
    static const std::string base64_chars =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

    std::string result;
    std::vector<int> buffer(256, -1);

    for (int i = 0; i < 64; i++) {
        buffer[base64_chars[i]] = i;
    }

    for (size_t i = 0; i < encoded.size(); i += 4) {
        uint32_t buffer_value = buffer[static_cast<unsigned char>(encoded[i])] << 18;
        buffer_value |= buffer[static_cast<unsigned char>(encoded[i + 1])] << 12;

        if (encoded[i + 2] != '=') {
            buffer_value |= buffer[static_cast<unsigned char>(encoded[i + 2])] << 6;
        }

        if (encoded[i + 3] != '=') {
            buffer_value |= buffer[static_cast<unsigned char>(encoded[i + 3])];
        }

        result += static_cast<char>((buffer_value >> 16) & 0xFF);

        if (encoded[i + 2] != '=') {
            result += static_cast<char>((buffer_value >> 8) & 0xFF);
        }

        if (encoded[i + 3] != '=') {
            result += static_cast<char>(buffer_value & 0xFF);
        }
    }

    return result;
}

void InputSanitizer::set_sanitization_level(int level) {
    std::lock_guard<std::mutex> lock(config_mutex_);
    sanitization_level_ = std::clamp(level, 0, 5);
}

void InputSanitizer::enable_auto_encoding(bool enable) {
    std::lock_guard<std::mutex> lock(config_mutex_);
    auto_encoding_enabled_ = enable;
}

std::string InputSanitizer::apply_html_sanitization(const std::string& input) {
    return sanitize_html(input);
}

std::string InputSanitizer::apply_sql_sanitization(const std::string& input) {
    return sanitize_sql(input);
}

std::string InputSanitizer::apply_xss_sanitization(const std::string& input) {
    return escape_html_entities(input);
}

std::string InputSanitizer::apply_path_sanitization(const std::string& input) {
    return sanitize_path(input);
}

std::string InputSanitizer::trim_string(const std::string& str) {
    size_t start = str.find_first_not_of(" \t\n\r");
    if (start == std::string::npos) {
        return "";
    }

    size_t end = str.find_last_not_of(" \t\n\r");
    return str.substr(start, end - start + 1);
}

size_t InputSanitizer::find_case_insensitive(const std::string& str, const std::string& substr, size_t pos) {
    std::string lower_str = str;
    std::string lower_substr = substr;

    std::transform(lower_str.begin(), lower_str.end(), lower_str.begin(), ::tolower);
    std::transform(lower_substr.begin(), lower_substr.end(), lower_substr.begin(), ::tolower);

    return lower_str.find(lower_substr, pos);
}

// ThreatDetector implementation
ThreatDetector& ThreatDetector::instance() {
    static ThreatDetector instance;
    return instance;
}

std::vector<SecurityThreat> ThreatDetector::detect_threats(const std::string& input, const std::string& context) {
    std::vector<SecurityThreat> threats;

    // Detect various types of threats
    auto sql_threat = detect_sql_injection(input);
    if (sql_threat.threat_type != SecurityThreat::Type::UNKNOWN_THREAT) {
        threats.push_back(sql_threat);
    }

    auto xss_threat = detect_xss(input);
    if (xss_threat.threat_type != SecurityThreat::Type::UNKNOWN_THREAT) {
        threats.push_back(xss_threat);
    }

    auto cmd_threat = detect_command_injection(input);
    if (cmd_threat.threat_type != SecurityThreat::Type::UNKNOWN_THREAT) {
        threats.push_back(cmd_threat);
    }

    auto path_threat = detect_path_traversal(input);
    if (path_threat.threat_type != SecurityThreat::Type::UNKNOWN_THREAT) {
        threats.push_back(path_threat);
    }

    return threats;
}

bool ThreatDetector::is_malicious(const std::string& input, const std::string& context) {
    auto threats = detect_threats(input, context);
    for (const auto& threat : threats) {
        if (threat.severity_score > sensitivity_) {
            return true;
        }
    }
    return false;
}

SecurityThreat ThreatDetector::detect_sql_injection(const std::string& input) {
    SecurityThreat threat;
    threat.threat_type = SecurityThreat::Type::SQL_INJECTION;
    threat.description = "Potential SQL injection detected";
    threat.location = "input";

    // SQL injection patterns
    static const std::vector<std::pair<std::string, double>> patterns = {
        {"'", 0.9},
        {"\"", 0.8},
        {"--", 0.9},
        {"/*", 0.8},
        {"*/", 0.8},
        {"xp_", 0.9},
        {"sp_", 0.8},
        {"union", 0.9},
        {"select", 0.8},
        {"insert", 0.8},
        {"update", 0.8},
        {"delete", 0.8},
        {"drop", 0.9},
        {"create", 0.7},
        {"alter", 0.8},
        {"exec(", 0.9},
        {"execute(", 0.9},
        {"eval(", 0.9},
        {"waitfor", 0.9},
        {"delay", 0.8},
        {"benchmark", 0.8},
        {"sleep(", 0.9},
        {"dbms_pipe", 0.9},
        {"utl_http", 0.9},
        {"cmdshell", 0.9},
        {"openrowset", 0.9},
        {"bulkinsert", 0.8}
    };

    double max_score = 0.0;
    std::string found_pattern;

    for (const auto& [pattern, score] : patterns) {
        size_t pos = find_case_insensitive(input, pattern);
        if (pos != std::string::npos) {
            if (score > max_score) {
                max_score = score;
                found_pattern = pattern;
            }
        }
    }

    threat.severity_score = max_score;
    threat.pattern_found = found_pattern;
    threat.is_critical = max_score > 0.8;

    // Add remediation steps
    if (threat.is_critical) {
        threat.remediation_steps = {
            "Use parameterized queries",
            "Implement input validation",
            "Apply principle of least privilege",
            "Use stored procedures when possible"
        };
    }

    return threat;
}

SecurityThreat ThreatDetector::detect_xss(const std::string& input) {
    SecurityThreat threat;
    threat.threat_type = SecurityThreat::Type::XSS_ATTACK;
    threat.description = "Potential XSS attack detected";
    threat.location = "input";

    // XSS patterns
    static const std::vector<std::pair<std::string, double>> patterns = {
        {"<script", 0.9},
        {"</script", 0.9},
        {"javascript:", 0.9},
        {"vbscript:", 0.9},
        {"onload=", 0.8},
        {"onerror=", 0.8},
        {"onclick=", 0.7},
        {"onmouseover=", 0.7},
        {"onmouseout=", 0.7},
        {"onfocus=", 0.7},
        {"onblur=", 0.7},
        {"onchange=", 0.7},
        {"onsubmit=", 0.8},
        {"onreset=", 0.7},
        {"eval(", 0.9},
        {"alert(", 0.8},
        {"document.", 0.7},
        {"window.", 0.7},
        {"<iframe", 0.8},
        {"</iframe", 0.8},
        {"<object", 0.8},
        {"</object", 0.8},
        {"<embed", 0.8},
        {"</embed", 0.8},
        {"<applet", 0.8},
        {"</applet", 0.8},
        {"<meta", 0.7},
        {"</meta", 0.7},
        {"data:", 0.9},
        {"<", 0.5},
        {">", 0.5},
        {"\"", 0.4},
        {"'", 0.4}
    };

    double max_score = 0.0;
    std::string found_pattern;

    for (const auto& [pattern, score] : patterns) {
        size_t pos = find_case_insensitive(input, pattern);
        if (pos != std::string::npos) {
            if (score > max_score) {
                max_score = score;
                found_pattern = pattern;
            }
        }
    }

    threat.severity_score = max_score;
    threat.pattern_found = found_pattern;
    threat.is_critical = max_score > 0.8;

    // Add remediation steps
    if (threat.is_critical) {
        threat.remediation_steps = {
            "Sanitize user input",
            "Use Content Security Policy (CSP)",
            "Implement output encoding",
            "Use HTTPOnly cookies",
            "Validate and sanitize all user input"
        };
    }

    return threat;
}

SecurityThreat ThreatDetector::detect_command_injection(const std::string& input) {
    SecurityThreat threat;
    threat.threat_type = SecurityThreat::Type::COMMAND_INJECTION;
    threat.description = "Potential command injection detected";
    threat.location = "input";

    // Command injection patterns
    static const std::vector<std::pair<std::string, double>> patterns = {
        {"|", 0.8},
        {"&", 0.7},
        {";", 0.8},
        {"&&", 0.8},
        {"||", 0.8},
        {">", 0.6},
        {">>", 0.6},
        {"<", 0.6},
        {"`", 0.9},
        {"$(", 0.9},
        {"${", 0.8},
        {"nc ", 0.9},
        {"netcat", 0.9},
        {"telnet", 0.8},
        {"wget", 0.7},
        {"curl", 0.7},
        {"fetch", 0.7},
        {"exec", 0.8},
        {"eval", 0.8},
        {"system(", 0.9},
        {"popen(", 0.9},
        {"shell_exec(", 0.9},
        {"passthru(", 0.9},
        {"proc_open(", 0.9},
        {"backticks", 0.8},
        {"cmd.exe", 0.9},
        {"powershell", 0.9},
        {"bash", 0.8},
        {"sh", 0.7},
        {"python", 0.7},
        {"perl", 0.7},
        {"ruby", 0.7},
        {"php", 0.7}
    };

    double max_score = 0.0;
    std::string found_pattern;

    for (const auto& [pattern, score] : patterns) {
        size_t pos = find_case_insensitive(input, pattern);
        if (pos != std::string::npos) {
            if (score > max_score) {
                max_score = score;
                found_pattern = pattern;
            }
        }
    }

    threat.severity_score = max_score;
    threat.pattern_found = found_pattern;
    threat.is_critical = max_score > 0.8;

    // Add remediation steps
    if (threat.is_critical) {
        threat.remediation_steps = {
            "Avoid executing system commands with user input",
            "Use whitelisting for allowed commands",
            "Implement proper input validation",
            "Use parameterized commands",
            "Apply principle of least privilege"
        };
    }

    return threat;
}

SecurityThreat ThreatDetector::detect_path_traversal(const std::string& input) {
    SecurityThreat threat;
    threat.threat_type = SecurityThreat::Type::PATH_TRAVERSAL;
    threat.description = "Potential path traversal attack detected";
    threat.location = "input";

    // Path traversal patterns
    static const std::vector<std::pair<std::string, double>> patterns = {
        {"../", 0.9},
        {"..\\", 0.9},
        {"./", 0.6},
        {".\\", 0.6},
        {"/", 0.5},
        {"\\", 0.5},
        {"..;/", 0.8},
        {"..%2f", 0.8},
        {"..%5c", 0.8},
        {"%2e%2e%2f", 0.8},
        {"%2e%2e%5c", 0.8},
        {"..\\..", 0.9},
        {".../", 0.7},
        {"....", 0.7},
        {"/etc/passwd", 0.9},
        {"/etc/shadow", 0.9},
        {"c:\\\\", 0.8},
        {"\\\\", 0.8}
    };

    double max_score = 0.0;
    std::string found_pattern;

    for (const auto& [pattern, score] : patterns) {
        size_t pos = find_case_insensitive(input, pattern);
        if (pos != std::string::npos) {
            if (score > max_score) {
                max_score = score;
                found_pattern = pattern;
            }
        }
    }

    threat.severity_score = max_score;
    threat.pattern_found = found_pattern;
    threat.is_critical = max_score > 0.8;

    // Add remediation steps
    if (threat.is_critical) {
        threat.remediation_steps = {
            "Validate file paths",
            "Use chroot jails",
            "Implement proper access controls",
            "Use whitelisting for allowed paths",
            "Avoid user input in file operations"
        };
    }

    return threat;
}

SecurityThreat ThreatDetector::detect_csrf(const std::string& input, const std::string& token) {
    SecurityThreat threat;
    threat.threat_type = SecurityThreat::Type::CSRF_ATTACK;
    threat.description = "Potential CSRF attack detected";
    threat.location = "request";

    // Basic CSRF detection - check if input contains suspicious patterns
    static const std::vector<std::pair<std::string, double>> patterns = {
        {"<form", 0.6},
        {"<input", 0.5},
        {"<button", 0.5},
        {"action=", 0.7},
        {"method=", 0.6},
        {"<script", 0.8},
        {"javascript:", 0.8},
        {"document.", 0.6},
        {"window.", 0.6},
        {"location.", 0.7}
    };

    double max_score = 0.0;
    std::string found_pattern;

    for (const auto& [pattern, score] : patterns) {
        size_t pos = find_case_insensitive(input, pattern);
        if (pos != std::string::npos) {
            if (score > max_score) {
                max_score = score;
                found_pattern = pattern;
            }
        }
    }

    threat.severity_score = max_score;
    threat.pattern_found = found_pattern;
    threat.is_critical = max_score > 0.7;

    // Add remediation steps
    if (threat.is_critical) {
        threat.remediation_steps = {
            "Use CSRF tokens",
            "Implement SameSite cookies",
            "Use CORS headers",
            "Validate origin headers",
            "Use short-lived tokens"
        };
    }

    return threat;
}

SecurityThreat ThreatDetector::detect_ssrf(const std::string& url) {
    SecurityThreat threat;
    threat.threat_type = SecurityThreat::Type::SSRF_ATTACK;
    threat.description = "Potential SSRF attack detected";
    threat.location = "url";

    // SSRF patterns
    static const std::vector<std::pair<std::string, double>> patterns = {
        {"localhost", 0.8},
        {"127.0.0.1", 0.9},
        {"192.168.", 0.7},
        {"10.", 0.7},
        {"172.16.", 0.7},
        {"172.31.", 0.7},
        {"169.254.", 0.6},
        {"::1", 0.8},
        {"0.0.0.0", 0.7},
        {"file://", 0.9},
        {"gopher://", 0.8},
        {"dict://", 0.8},
        {"ftp://", 0.7},
        {"smb://", 0.8},
        {"ldap://", 0.8},
        {"tftp://", 0.8}
    };

    double max_score = 0.0;
    std::string found_pattern;

    for (const auto& [pattern, score] : patterns) {
        size_t pos = find_case_insensitive(url, pattern);
        if (pos != std::string::npos) {
            if (score > max_score) {
                max_score = score;
                found_pattern = pattern;
            }
        }
    }

    threat.severity_score = max_score;
    threat.pattern_found = found_pattern;
    threat.is_critical = max_score > 0.8;

    // Add remediation steps
    if (threat.is_critical) {
        threat.remediation_steps = {
            "Validate and sanitize URLs",
            "Use whitelisting for allowed domains",
            "Implement proper access controls",
            "Use DNS resolution restrictions",
            "Avoid internal network access"
        };
    }

    return threat;
}

void ThreatDetector::add_threat_pattern(const std::string& pattern, SecurityThreat::Type type, double severity) {
    std::lock_guard<std::mutex> lock(stats_mutex_);

    try {
        ThreatPattern threat_pattern;
        threat_pattern.pattern = std::regex(pattern, std::regex_constants::icase);
        threat_pattern.type = type;
        threat_pattern.severity = severity;
        threat_pattern.description = "Custom threat pattern";

        threat_patterns_.push_back(threat_pattern);
    } catch (const std::exception&) {
        // Invalid regex pattern, ignore
    }
}

void ThreatDetector::remove_threat_pattern(const std::string& pattern) {
    std::lock_guard<std::mutex> lock(stats_mutex_);

    threat_patterns_.erase(
        std::remove_if(threat_patterns_.begin(), threat_patterns_.end(),
            [&pattern](const ThreatPattern& tp) {
                return tp.pattern.mark_count() > 0; // Simple check
            }),
        threat_patterns_.end());
}

void ThreatDetector::load_default_patterns() {
    // Load default threat detection patterns
    add_threat_pattern(".*union.*select.*", SecurityThreat::Type::SQL_INJECTION, 0.9);
    add_threat_pattern(".*<script.*>.*</script>.*", SecurityThreat::Type::XSS_ATTACK, 0.9);
    add_threat_pattern(".*\\|.*", SecurityThreat::Type::COMMAND_INJECTION, 0.8);
    add_threat_pattern(".*\\.\\./.*", SecurityThreat::Type::PATH_TRAVERSAL, 0.8);
}

void ThreatDetector::set_sensitivity(double sensitivity) {
    std::lock_guard<std::mutex> lock(stats_mutex_);
    sensitivity_ = std::clamp(sensitivity, 0.0, 1.0);
}

void ThreatDetector::enable_advanced_detection(bool enable) {
    std::lock_guard<std::mutex> lock(stats_mutex_);
    advanced_detection_enabled_ = enable;
}

void ThreatDetector::enable_context_aware_detection(bool enable) {
    std::lock_guard<std::mutex> lock(stats_mutex_);
    context_aware_enabled_ = enable;
}

std::map<SecurityThreat::Type, int> ThreatDetector::get_threat_statistics() const {
    std::lock_guard<std::mutex> lock(stats_mutex_);
    return threat_stats_;
}

std::vector<std::string> ThreatDetector::get_blocked_ips() const {
    std::lock_guard<std::mutex> lock(stats_mutex_);
    return std::vector<std::string>(blocked_ips_.begin(), blocked_ips_.end());
}

void ThreatDetector::add_to_blocklist(const std::string& ip_address) {
    std::lock_guard<std::mutex> lock(stats_mutex_);
    blocked_ips_.insert(ip_address);
}

std::vector<SecurityThreat> ThreatDetector::analyze_with_patterns(const std::string& input) {
    std::vector<SecurityThreat> threats;

    for (const auto& pattern : threat_patterns_) {
        try {
            if (std::regex_search(input, pattern.pattern)) {
                SecurityThreat threat;
                threat.threat_type = pattern.type;
                threat.severity_score = pattern.severity;
                threat.description = pattern.description;
                threat.pattern_found = "Custom pattern";
                threat.remediation_steps = pattern.remediation_steps;

                if (threat.severity_score > sensitivity_) {
                    threats.push_back(threat);
                }
            }
        } catch (const std::exception&) {
            // Regex error, skip this pattern
        }
    }

    return threats;
}

SecurityThreat ThreatDetector::analyze_contextual(const std::string& input, const std::string& context) {
    SecurityThreat threat;
    threat.threat_type = SecurityThreat::Type::UNKNOWN_THREAT;
    threat.severity_score = 0.0;

    // Context-aware threat detection
    if (context == "url_parameter") {
        // More sensitive to URL parameter attacks
        auto xss_threat = detect_xss(input);
        if (xss_threat.severity_score > 0.5) {
            xss_threat.severity_score *= 1.2; // Increase severity for URL context
            return xss_threat;
        }
    } else if (context == "file_upload") {
        // More sensitive to file upload attacks
        auto cmd_threat = detect_command_injection(input);
        if (cmd_threat.severity_score > 0.5) {
            cmd_threat.severity_score *= 1.2; // Increase severity for file context
            return cmd_threat;
        }
    } else if (context == "database_query") {
        // More sensitive to SQL injection
        auto sql_threat = detect_sql_injection(input);
        if (sql_threat.severity_score > 0.5) {
            sql_threat.severity_score *= 1.2; // Increase severity for DB context
            return sql_threat;
        }
    }

    return threat;
}

bool ThreatDetector::is_blocked_ip(const std::string& ip_address) {
    std::lock_guard<std::mutex> lock(stats_mutex_);
    return blocked_ips_.find(ip_address) != blocked_ips_.end();
}

size_t ThreatDetector::find_case_insensitive(const std::string& str, const std::string& substr) const {
    std::string lower_str = str;
    std::string lower_substr = substr;

    std::transform(lower_str.begin(), lower_str.end(), lower_str.begin(), ::tolower);
    std::transform(lower_substr.begin(), lower_substr.end(), lower_substr.begin(), ::tolower);

    return lower_str.find(lower_substr);
}

// Additional implementation classes (JsonSchemaValidator, DataTypeValidator, ValidationPipeline, ValidationMetrics, DataValidator)
// would follow similar patterns but are omitted for brevity in this example

} // namespace turbo_snail::validation