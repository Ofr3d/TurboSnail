#pragma once

#include <string>
#include <vector>
#include <functional>
#include <memory>
#include "../../engine/config/print_config.hpp"

namespace turbo_snail {
namespace gui {

// Forward declarations
struct SettingGroup;
struct Setting;

// Setting data types
enum class SettingType {
    FLOAT,
    INT,
    BOOL,
    STRING,
    COMBO,
    COLOR,
    SECTION_HEADER,
    GROUP_HEADER,
    DIVIDER
};

// Visual divider types for hierarchy
enum class DividerType {
    MAJOR_SECTION,    // ═══════════════════════════════  (double line)
    MAIN_CATEGORY,    // ─────────────────────────────── (long dash)  
    SUB_CATEGORY,     // ─────────────                   (medium dash)
    GROUP_SEPARATOR   // ───────                         (short dash)
};

// Individual setting definition
struct Setting {
    std::string id;
    std::string display_name;
    std::string description;
    SettingType type;
    
    // Value access functions
    std::function<float()> get_float;
    std::function<void(float)> set_float;
    std::function<int()> get_int;
    std::function<void(int)> set_int;
    std::function<bool()> get_bool;
    std::function<void(bool)> set_bool;
    std::function<std::string()> get_string;
    std::function<void(const std::string&)> set_string;
    
    // Combo box options
    std::vector<std::string> combo_options;
    
    // Value constraints
    float min_float = 0.0f;
    float max_float = 100.0f;
    int min_int = 0;
    int max_int = 100;
    std::string unit = "";
    std::string format = "%.2f";
    
    // UI state
    bool visible = true;
    bool enabled = true;
    
    Setting(const std::string& id, const std::string& name, SettingType type)
        : id(id), display_name(name), type(type) {}
};

// Setting group with collapsible functionality
struct SettingGroup {
    std::string id;
    std::string display_name;
    std::string icon;
    bool expanded = false;
    bool default_expanded = false;
    std::vector<std::unique_ptr<Setting>> settings;
    std::vector<std::unique_ptr<SettingGroup>> subgroups;
    
    SettingGroup(const std::string& id, const std::string& name, const std::string& icon = "")
        : id(id), display_name(name), icon(icon) {}
    
    void add_setting(std::unique_ptr<Setting> setting) {
        settings.push_back(std::move(setting));
    }
    
    void add_subgroup(std::unique_ptr<SettingGroup> group) {
        subgroups.push_back(std::move(group));
    }
};

// Main settings manager
class MinimalSettingsManager {
public:
    MinimalSettingsManager(turbo_snail::config::PrintConfig& config);
    
    // Main rendering function
    void render_settings_panel();
    
    // Group management
    void initialize_settings_structure();
    void add_major_section(const std::string& id, const std::string& name);
    SettingGroup* get_section(const std::string& id);
    
    // Setting creation helpers
    std::unique_ptr<Setting> create_float_setting(
        const std::string& id,
        const std::string& name,
        float* value_ptr,
        float min_val, float max_val,
        const std::string& unit = "",
        const std::string& format = "%.2f"
    );
    
    std::unique_ptr<Setting> create_int_setting(
        const std::string& id,
        const std::string& name,
        int* value_ptr,
        int min_val, int max_val
    );
    
    std::unique_ptr<Setting> create_bool_setting(
        const std::string& id,
        const std::string& name,
        bool* value_ptr
    );
    
    std::unique_ptr<Setting> create_combo_setting(
        const std::string& id,
        const std::string& name,
        int* value_ptr,
        const std::vector<std::string>& options
    );
    
    std::unique_ptr<Setting> create_divider(DividerType type);
    std::unique_ptr<Setting> create_section_header(const std::string& name);
    
    // UI state management
    void save_ui_state();
    void load_ui_state();
    
    // Search and filtering
    void set_search_filter(const std::string& filter);
    void reset_search_filter();
    bool is_setting_visible(const Setting& setting);
    
private:
    turbo_snail::config::PrintConfig& config_;
    std::vector<std::unique_ptr<SettingGroup>> main_sections_;
    std::string search_filter_;
    
    // UI state
    float setting_label_width_ = 200.0f;
    float setting_value_width_ = 150.0f;
    
    // Rendering helpers
    void render_setting(Setting& setting);
    void render_setting_group(SettingGroup& group, int depth = 0);
    void render_divider(DividerType type, const std::string& text = "");
    void render_float_setting(Setting& setting);
    void render_int_setting(Setting& setting);
    void render_bool_setting(Setting& setting);
    void render_combo_setting(Setting& setting);
    
    // Visual helpers
    std::string get_divider_string(DividerType type);
    float get_indent_for_depth(int depth);
};

} // namespace gui
} // namespace turbo_snail