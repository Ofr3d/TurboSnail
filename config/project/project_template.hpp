/**
 * @file project_template.hpp
 * @brief Project template system for TurboSnail
 *
 * Provides a comprehensive template system for creating projects with
 * predefined settings, models, and configurations for common use cases.
 */

#pragma once

#include "project.hpp"
#include "../config/unified_config.hpp"
#include <string>
#include <vector>
#include <memory>
#include <filesystem>
#include <unordered_map>

namespace turbo_snail {
namespace project {

/**
 * @brief Template category classification
 */
enum class TemplateCategory {
    FUNCTIONAL,     // Functional parts, tools, mechanical components
    ARTISTIC,       // Artistic models, sculptures, decorative items
    MECHANICAL,     // Mechanical assemblies, moving parts
    ARCHITECTURAL,  // Architectural models, buildings, structures
    EDUCATIONAL,    // Educational models, demonstrations
    PROTOTYPING,    // Prototyping templates, test prints
    CALIBRATION,    // Calibration models, test patterns
    CUSTOM          // User-defined custom templates
};

/**
 * @brief Template difficulty level
 */
enum class TemplateDifficulty {
    BEGINNER,       // Simple, quick prints
    INTERMEDIATE,   // Moderate complexity
    ADVANCED,       // Complex prints requiring expertise
    EXPERT          // Professional-grade complexity
};

/**
 * @brief Template model reference
 */
struct TemplateModel {
    std::string name;
    std::string description;
    std::string file_path;             // Path to model file (relative to template)
    bool is_required = true;          // Whether model is required for template
    bool is_editable = true;           // Whether user can modify/replace model
    std::string default_material = "PLA";

    // Position and orientation
    struct {
        double x = 0.0, y = 0.0, z = 0.0;
        double rx = 0.0, ry = 0.0, rz = 0.0;
        double sx = 1.0, sy = 1.0, sz = 1.0;
    } transform;

    // Model metadata
    struct {
        size_t triangle_count = 0;
        double volume = 0.0;
        double print_time = 0.0;
        std::string support_type = "none";
    } metadata;
};

/**
 * @brief Template settings profile
 */
struct TemplateSettings {
    std::string quality_preset = "Standard";
    std::string material_profile = "PLA";
    std::string printer_profile = "Generic";

    // Print settings
    struct {
        double layer_height = 0.2;
        double nozzle_diameter = 0.4;
        double infill_density = 20.0;
        std::string infill_pattern = "grid";
        double print_speed = 50.0;
        double travel_speed = 150.0;
        double first_layer_speed = 30.0;
    } print;

    // Support settings
    struct {
        bool enable_supports = false;
        double support_overhang_angle = 45.0;
        double support_density = 15.0;
        std::string support_pattern = "grid";
        bool support_buildplate_only = true;
    } support;

    // Adhesion settings
    struct {
        std::string adhesion_type = "skirt";
        double skirt_distance = 6.0;
        int skirt_loops = 1;
        bool brim_enabled = false;
        double brim_width = 5.0;
        bool raft_enabled = false;
    } adhesion;

    // Advanced settings
    struct {
        bool enable_retraction = true;
        double retraction_distance = 1.0;
        double retraction_speed = 40.0;
        bool enable_wipe = true;
        double wipe_distance = 2.0;
    } advanced;
};

/**
 * @brief Complete project template definition
 */
class ProjectTemplate {
public:
    ProjectTemplate();
    ~ProjectTemplate() = default;

    // Template creation
    bool create(const std::string& name, const std::string& description, TemplateCategory category);
    bool from_project(const Project* project, const std::string& template_name);
    bool load(const std::filesystem::path& template_file);
    bool save(const std::filesystem::path& template_file) const;

    // Template information
    const std::string& get_name() const;
    const std::string& get_description() const;
    TemplateCategory get_category() const;
    TemplateDifficulty get_difficulty() const;
    const std::vector<std::string>& get_tags() const;
    const std::vector<std::string>& get_keywords() const;

    // Template content
    const std::vector<TemplateModel>& get_models() const;
    const TemplateSettings& get_settings() const;
    const std::unordered_map<std::string, std::string>& get_metadata() const;

    // Template operations
    std::unique_ptr<Project> create_project() const;
    bool validate_template() const;
    std::string get_summary() const;
    std::string get_requirements() const;
    double get_estimated_print_time() const;
    double get_estimated_filament_usage() const;
    size_t get_total_triangles() const;

    // Template modification
    void set_name(const std::string& name);
    void set_description(const std::string& description);
    void set_category(TemplateCategory category);
    void set_difficulty(TemplateDifficulty difficulty);
    void add_tag(const std::string& tag);
    void remove_tag(const std::string& tag);
    void set_keywords(const std::vector<std::string>& keywords);

    // Model management
    bool add_model(const TemplateModel& model);
    bool remove_model(size_t index);
    bool update_model(size_t index, const TemplateModel& model);
    TemplateModel* get_model(size_t index);

    // Settings management
    void set_settings(const TemplateSettings& settings);
    TemplateSettings& get_settings();
    void apply_settings_to_project(Project* project) const;

    // Metadata
    void set_metadata(const std::string& key, const std::string& value);
    std::string get_metadata(const std::string& key) const;
    bool has_metadata(const std::string& key) const;

    // Template evaluation
    bool is_compatible_with_printer(const std::string& printer_profile) const;
    bool is_compatible_with_material(const std::string& material_profile) const;
    std::vector<std::string> get_compatibility_issues(const std::string& printer_profile, const std::string& material_profile) const;

    // Serialization
    std::string to_json() const;
    bool from_json(const std::string& json_data);

private:
    // Template identification
    std::string name_;
    std::string description_;
    TemplateCategory category_ = TemplateCategory::FUNCTIONAL;
    TemplateDifficulty difficulty_ = TemplateDifficulty::BEGINNER;
    std::vector<std::string> tags_;
    std::vector<std::string> keywords_;

    // Template content
    std::vector<TemplateModel> models_;
    TemplateSettings settings_;
    std::unordered_map<std::string, std::string> metadata_;

    // Template metadata
    std::string author_ = "TurboSnail";
    std::string version_ = "1.0";
    std::string template_id_;           // Unique template identifier
    std::chrono::system_clock::time_point created_at_;
    std::chrono::system_clock::time_point modified_at_;
    int usage_count_ = 0;
    bool is_builtin_ = true;
    bool is_active_ = true;

    // File information
    std::filesystem::path template_file_;
    std::filesystem::path resource_directory_;

    // Internal methods
    void generate_template_id();
    void update_timestamp();
    bool validate_models() const;
    bool validate_settings() const;
    void calculate_template_statistics();
    void apply_template_to_project(Project* project) const;

    // Resource management
    bool ensure_resource_directory() const;
    std::filesystem::path get_resource_path(const std::string& filename) const;
    bool copy_template_resources(const std::filesystem::path& destination) const;

    // Validation helpers
    bool validate_model_file(const std::string& file_path) const;
    bool validate_settings_compatibility() const;
    std::vector<std::string> get_validation_warnings() const;
};

/**
 * @brief Template manager for handling multiple templates
 */
class TemplateManager {
public:
    static TemplateManager& instance();

    // Lifecycle
    bool initialize();
    bool shutdown();

    // Template operations
    bool register_template(const ProjectTemplate& template_def);
    bool unregister_template(const std::string& template_name);
    std::shared_ptr<ProjectTemplate> get_template(const std::string& template_name);
    std::vector<std::shared_ptr<ProjectTemplate>> get_all_templates() const;
    std::vector<std::shared_ptr<ProjectTemplate>> get_templates_by_category(TemplateCategory category) const;

    // Template discovery
    bool scan_templates_directory(const std::filesystem::path& directory);
    bool load_builtin_templates();
    bool load_user_templates();
    bool save_user_templates();

    // Template search and filtering
    std::vector<std::shared_ptr<ProjectTemplate>> search_templates(const std::string& query) const;
    std::vector<std::shared_ptr<ProjectTemplate>> filter_by_difficulty(TemplateDifficulty difficulty) const;
    std::vector<std::shared_ptr<ProjectTemplate>> filter_by_tags(const std::vector<std::string>& tags) const;
    std::vector<std::shared_ptr<ProjectTemplate>> get_recommended_templates() const;

    // Template usage statistics
    void record_template_usage(const std::string& template_name);
    std::vector<std::string> get_most_used_templates(size_t count = 10) const;
    std::vector<std::string> get_recently_used_templates(size_t count = 10) const;

    // Template creation and management
    std::shared_ptr<ProjectTemplate> create_template_from_project(const Project* project, const std::string& template_name);
    bool export_template(const std::string& template_name, const std::filesystem::path& output_path);
    bool import_template(const std::filesystem::path& template_file);
    bool delete_template(const std::string& template_name);

    // Configuration
    void set_templates_directory(const std::filesystem::path& directory);
    std::filesystem::path get_templates_directory() const;
    void set_builtin_templates_directory(const std::filesystem::path& directory);
    std::filesystem::path get_builtin_templates_directory() const;

    // Validation and maintenance
    bool validate_all_templates();
    bool cleanup_unused_templates();
    bool update_template_statistics();

private:
    TemplateManager();
    ~TemplateManager();

    // Template storage
    std::unordered_map<std::string, std::shared_ptr<ProjectTemplate>> templates_;
    std::unordered_map<std::string, std::shared_ptr<ProjectTemplate>> builtin_templates_;
    std::unordered_map<std::string, std::shared_ptr<ProjectTemplate>> user_templates_;

    // Directories
    std::filesystem::path builtin_templates_dir_;
    std::filesystem::path user_templates_dir_;
    std::filesystem::path templates_config_file_;

    // Usage tracking
    std::unordered_map<std::string, int> template_usage_count_;
    std::vector<std::pair<std::string, std::chrono::system_clock::time_point>> recent_templates_;

    // Internal methods
    bool load_template_from_file(const std::filesystem::path& file_path);
    bool save_template_to_file(const std::shared_ptr<ProjectTemplate>& template_def, const std::filesystem::path& file_path);
    bool initialize_directories();
    bool load_usage_statistics();
    bool save_usage_statistics();

    // Template discovery
    bool discover_templates_in_directory(const std::filesystem::path& directory, bool is_builtin = false);
    bool is_template_file(const std::filesystem::path& file_path) const;

    // Built-in template creation
    bool create_builtin_templates();
    std::shared_ptr<ProjectTemplate> create_calibration_template();
    std::shared_ptr<ProjectTemplate> create_benchy_template();
    std::shared_ptr<ProjectTemplate> create_functional_parts_template();
    std::shared_ptr<ProjectTemplate> create_artistic_template();
};

/**
 * @brief Template utilities
 */
namespace template_utils {
    std::string category_to_string(TemplateCategory category);
    TemplateCategory string_to_category(const std::string& category_str);
    std::string difficulty_to_string(TemplateDifficulty difficulty);
    TemplateDifficulty string_to_difficulty(const std::string& difficulty_str);
    std::vector<std::string> get_available_categories();
    std::vector<std::string> get_available_difficulties();
    bool is_template_compatible_with_system(const ProjectTemplate& template_def);
    std::string generate_template_description(const ProjectTemplate& template_def);
    std::vector<std::string> get_template_recommendations(const std::string& current_template);
}

} // namespace project
} // namespace turbo_snail