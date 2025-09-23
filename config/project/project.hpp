/**
 * @file project.hpp
 * @brief Project data structure for TurboSnail project management
 *
 * Defines the core Project structure that encapsulates all project state
 * including loaded models, settings, configurations, and metadata.
 */

#pragma once

#include <string>
#include <vector>
#include <memory>
#include <chrono>
#include <filesystem>
#include <unordered_map>

#include "../config/unified_config.hpp"
#include "../input/multi_format_loader.hpp"

namespace turbo_snail {
namespace project {

/**
 * @brief Project model reference
 */
struct ProjectModel {
    std::string original_path;          // Path to original model file
    std::string display_name;           // User-friendly name
    std::string embedded_data;          // Base64 encoded model data (optional)
    std::string file_format;            // STL, OBJ, 3MF, etc.
    bool is_embedded = false;          // Whether model is embedded or external

    // Transform data
    struct {
        double position[3] = {0.0, 0.0, 0.0};
        double rotation[3] = {0.0, 0.0, 0.0};
        double scale[3] = {1.0, 1.0, 1.0};
    } transform;

    // Model metadata
    struct {
        size_t triangle_count = 0;
        double volume = 0.0;
        double bounding_box[6] = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0}; // min_x, min_y, min_z, max_x, max_y, max_z
        std::string material_type = "PLA";
        double print_temperature = 200.0;
        double bed_temperature = 60.0;
    } metadata;
};

/**
 * @brief Project configuration snapshot
 */
struct ProjectConfig {
    std::string quality_preset;
    std::string material_profile;
    std::string printer_profile;

    // Print settings overrides
    std::unordered_map<std::string, config::ConfigValue> print_settings;

    // Support settings
    std::unordered_map<std::string, config::ConfigValue> support_settings;

    // Material settings
    std::unordered_map<std::string, config::ConfigValue> material_settings;

    // Advanced settings
    std::unordered_map<std::string, config::ConfigValue> advanced_settings;
};

/**
 * @brief Project metadata and properties
 */
struct ProjectMetadata {
    std::string name;                  // Project name
    std::string description;           // Project description
    std::string author;                // Project author
    std::string version = "1.0";       // Project version

    // File information
    std::filesystem::path file_path;   // Path to project file
    std::string file_format = "tsproj"; // Project file format
    std::string compatibility_version = "1.0"; // Format compatibility version

    // Timestamps
    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point modified_at;
    std::chrono::system_clock::time_point last_accessed;

    // Project statistics
    size_t total_models = 0;
    size_t total_triangles = 0;
    double estimated_print_time = 0.0;
    double estimated_filament_usage = 0.0;
    double estimated_cost = 0.0;

    // Project settings
    bool auto_save = true;
    int auto_save_interval = 300;      // seconds
    bool backup_enabled = true;
    int backup_count = 5;
    bool crash_recovery_enabled = true;

    // Template information
    std::string template_name;
    std::string template_description;
    bool is_template = false;
};

/**
 * @brief Main Project structure
 */
class Project {
public:
    Project();
    ~Project() = default;

    // Project lifecycle
    bool create_new(const std::string& name, const std::string& description = "");
    bool save(const std::filesystem::path& file_path);
    bool load(const std::filesystem::path& file_path);
    bool save_as(const std::filesystem::path& file_path);

    // Model management
    bool add_model(const std::string& model_path, bool embed = false);
    bool remove_model(size_t index);
    bool add_embedded_model(const io::LoadedModel& model_data, const std::string& display_name);
    const std::vector<ProjectModel>& get_models() const;
    ProjectModel* get_model(size_t index);

    // Configuration management
    void capture_current_config();
    void apply_config_to_unified() const;
    const ProjectConfig& get_config() const;
    void set_config(const ProjectConfig& config);

    // Metadata management
    ProjectMetadata& get_metadata();
    const ProjectMetadata& get_metadata() const;
    void update_metadata();

    // Project state
    bool is_modified() const;
    void set_modified(bool modified);
    bool is_empty() const;

    // Utility methods
    void calculate_statistics();
    void validate_project();
    std::string get_summary() const;

    // Project file operations
    bool export_model(size_t index, const std::filesystem::path& output_path) const;
    bool import_settings(const std::filesystem::path& settings_file);
    bool export_settings(const std::filesystem::path& settings_file) const;

    // Template operations
    bool save_as_template(const std::string& template_name, const std::string& description = "");

    // Serialization helpers
    std::string to_json() const;
    bool from_json(const std::string& json_data);

private:
    // Core project data
    std::vector<ProjectModel> models_;
    ProjectConfig config_;
    ProjectMetadata metadata_;

    // Project state
    bool is_modified_ = false;
    bool is_loaded_ = false;

    // File handling
    bool save_models_to_directory(const std::filesystem::path& directory) const;
    bool load_models_from_directory(const std::filesystem::path& directory);
    std::string embed_model_data(const std::string& model_path) const;
    bool extract_embedded_model(const std::string& embedded_data, const std::filesystem::path& output_path) const;

    // Validation
    bool validate_model_path(const std::string& path) const;
    bool validate_project_file(const std::filesystem::path& file_path) const;

    // Configuration
    void apply_quality_preset(const std::string& preset_name);
    void apply_material_profile(const std::string& profile_name);
    void apply_printer_profile(const std::string& profile_name);

    // Statistics calculation
    void calculate_print_statistics();
    double calculate_total_volume() const;
    size_t calculate_total_triangles() const;
};

/**
 * @brief Project comparison result
 */
struct ProjectComparison {
    bool is_compatible = true;
    std::vector<std::string> differences;
    std::vector<std::string> warnings;
    double similarity_score = 1.0;
};

/**
 * @brief Project comparison utilities
 */
namespace project_utils {
    ProjectComparison compare_projects(const Project& project1, const Project& project2);
    bool are_projects_compatible(const Project& project1, const Project& project2);
    std::vector<std::string> get_project_differences(const Project& project1, const Project& project2);
    std::string format_project_summary(const Project& project);
}

} // namespace project
} // namespace turbo_snail