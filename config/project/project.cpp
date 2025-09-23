/**
 * @file project.cpp
 * @brief Implementation of the Project class
 */

#include "project.hpp"
#include "../config/unified_config.hpp"
#include "../../input/multi_format_loader.hpp"
#include "../../utils/logging.hpp"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <filesystem>
#include <regex>

// JSON library
#include <nlohmann/json.hpp>
using json = nlohmann::json;

namespace turbo_snail {
namespace project {

Project::Project() : is_modified_(false), is_loaded_(false) {
    // Initialize metadata with current timestamp
    metadata_.created_at = std::chrono::system_clock::now();
    metadata_.modified_at = metadata_.created_at;
    metadata_.last_accessed = metadata_.created_at;
}

bool Project::create_new(const std::string& name, const std::string& description) {
    if (name.empty()) {
        utils::Logger::instance().error("Project name cannot be empty");
        return false;
    }

    // Clear existing data
    models_.clear();
    config_ = ProjectConfig{};
    metadata_ = ProjectMetadata{};

    // Set basic metadata
    metadata_.name = name;
    metadata_.description = description;
    metadata_.created_at = std::chrono::system_clock::now();
    metadata_.modified_at = metadata_.created_at;
    metadata_.last_accessed = metadata_.created_at;

    // Set default configuration
    config_.quality_preset = "Standard";
    config_.material_profile = "PLA";
    config_.printer_profile = "Generic";

    is_loaded_ = true;
    is_modified_ = true;

    utils::Logger::instance().info("Created new project: " + name);
    return true;
}

bool Project::save(const std::filesystem::path& file_path) {
    if (!is_loaded_ || models_.empty()) {
        utils::Logger::instance().error("Cannot save empty or unloaded project");
        return false;
    }

    try {
        // Update metadata
        metadata_.file_path = file_path;
        metadata_.modified_at = std::chrono::system_clock::now();
        metadata_.last_accessed = metadata_.modified_at;

        // Calculate statistics
        calculate_statistics();

        // Serialize to JSON
        std::string json_data = to_json();

        // Write to file
        std::ofstream file(file_path);
        if (!file.is_open()) {
            utils::Logger::instance().error("Failed to open project file for writing: " + file_path.string());
            return false;
        }

        file << json_data;
        file.close();

        // Save models to directory if embedded
        std::filesystem::path project_dir = file_path.parent_path();
        std::filesystem::path models_dir = project_dir / "models";
        if (!models_.empty() && !std::filesystem::exists(models_dir)) {
            std::filesystem::create_directories(models_dir);
        }

        is_modified_ = false;
        utils::Logger::instance().info("Project saved successfully: " + file_path.string());
        return true;

    } catch (const std::exception& e) {
        utils::Logger::instance().error("Failed to save project: " + std::string(e.what()));
        return false;
    }
}

bool Project::load(const std::filesystem::path& file_path) {
    if (!std::filesystem::exists(file_path)) {
        utils::Logger::instance().error("Project file does not exist: " + file_path.string());
        return false;
    }

    try {
        // Read JSON data
        std::ifstream file(file_path);
        if (!file.is_open()) {
            utils::Logger::instance().error("Failed to open project file: " + file_path.string());
            return false;
        }

        std::string json_data((std::istreambuf_iterator<char>(file)),
                             std::istreambuf_iterator<char>());
        file.close();

        // Deserialize from JSON
        if (!from_json(json_data)) {
            utils::Logger::instance().error("Failed to parse project JSON data");
            return false;
        }

        // Update metadata
        metadata_.file_path = file_path;
        metadata_.last_accessed = std::chrono::system_clock::now();
        is_loaded_ = true;
        is_modified_ = false;

        utils::Logger::instance().info("Project loaded successfully: " + file_path.string());
        return true;

    } catch (const std::exception& e) {
        utils::Logger::instance().error("Failed to load project: " + std::string(e.what()));
        return false;
    }
}

bool Project::save_as(const std::filesystem::path& file_path) {
    return save(file_path);
}

bool Project::add_model(const std::string& model_path, bool embed) {
    if (!validate_model_path(model_path)) {
        utils::Logger::instance().error("Invalid model path: " + model_path);
        return false;
    }

    try {
        // Load model to get metadata
        io::MultiFormatLoader loader;
        auto loaded_model = loader.load_model(model_path);
        if (!loaded_model) {
            utils::Logger::instance().error("Failed to load model: " + model_path);
            return false;
        }

        // Create project model entry
        ProjectModel project_model;
        project_model.original_path = model_path;
        project_model.display_name = std::filesystem::path(model_path).stem().string();
        project_model.file_format = loader.get_format_string(loaded_model->detected_format);
        project_model.is_embedded = embed;

        // Extract metadata
        project_model.metadata.triangle_count = loaded_model->stats.triangles_loaded;
        project_model.metadata.volume = loaded_model->mesh.calculate_volume();
        project_model.metadata.bounding_box[0] = loaded_model->stats.min_bounds.x;
        project_model.metadata.bounding_box[1] = loaded_model->stats.min_bounds.y;
        project_model.metadata.bounding_box[2] = loaded_model->stats.min_bounds.z;
        project_model.metadata.bounding_box[3] = loaded_model->stats.max_bounds.x;
        project_model.metadata.bounding_box[4] = loaded_model->stats.max_bounds.y;
        project_model.metadata.bounding_box[5] = loaded_model->stats.max_bounds.z;

        // Embed model data if requested
        if (embed) {
            project_model.embedded_data = embed_model_data(model_path);
        }

        models_.push_back(project_model);
        is_modified_ = true;

        // Update project statistics
        calculate_statistics();

        utils::Logger::instance().info("Added model to project: " + model_path);
        return true;

    } catch (const std::exception& e) {
        utils::Logger::instance().error("Failed to add model: " + std::string(e.what()));
        return false;
    }
}

bool Project::remove_model(size_t index) {
    if (index >= models_.size()) {
        utils::Logger::instance().error("Invalid model index: " + std::to_string(index));
        return false;
    }

    models_.erase(models_.begin() + index);
    is_modified_ = true;
    calculate_statistics();

    return true;
}

bool Project::add_embedded_model(const io::LoadedModel& model_data, const std::string& display_name) {
    try {
        ProjectModel project_model;
        project_model.display_name = display_name.empty() ? "Embedded Model" : display_name;
        project_model.is_embedded = true;
        project_model.original_path = "embedded://" + display_name;

        // Extract metadata
        project_model.metadata.triangle_count = model_data.stats.triangles_loaded;
        project_model.metadata.volume = model_data.mesh.calculate_volume();
        project_model.metadata.bounding_box[0] = model_data.stats.min_bounds.x;
        project_model.metadata.bounding_box[1] = model_data.stats.min_bounds.y;
        project_model.metadata.bounding_box[2] = model_data.stats.min_bounds.z;
        project_model.metadata.bounding_box[3] = model_data.stats.max_bounds.x;
        project_model.metadata.bounding_box[4] = model_data.stats.max_bounds.y;
        project_model.metadata.bounding_box[5] = model_data.stats.max_bounds.z;

        // Note: In a real implementation, you would serialize the model data here
        // For now, we'll store a placeholder
        project_model.embedded_data = "embedded_model_data_placeholder";

        models_.push_back(project_model);
        is_modified_ = true;
        calculate_statistics();

        utils::Logger::instance().info("Added embedded model to project: " + display_name);
        return true;

    } catch (const std::exception& e) {
        utils::Logger::instance().error("Failed to add embedded model: " + std::string(e.what()));
        return false;
    }
}

const std::vector<ProjectModel>& Project::get_models() const {
    return models_;
}

ProjectModel* Project::get_model(size_t index) {
    if (index >= models_.size()) {
        return nullptr;
    }
    return &models_[index];
}

void Project::capture_current_config() {
    try {
        // Get current configuration from unified config
        auto& unified_config = config::UnifiedConfig::instance();

        // Capture quality preset
        config_.quality_preset = unified_config.get<std::string>("quality.preset", "Standard");

        // Capture material profile
        config_.material_profile = unified_config.get<std::string>("material.profile", "PLA");

        // Capture printer profile
        config_.printer_profile = unified_config.get<std::string>("printer.profile", "Generic");

        // Capture print settings
        config_.print_settings["layer_height"] = unified_config.get<double>("print.layer_height", 0.2);
        config_.print_settings["infill_density"] = unified_config.get<double>("print.infill_density", 20.0);
        config_.print_settings["print_speed"] = unified_config.get<double>("print.speed", 50.0);

        // Capture support settings
        config_.support_settings["enable_supports"] = unified_config.get<bool>("support.enable", false);
        config_.support_settings["support_density"] = unified_config.get<double>("support.density", 15.0);

        // Capture material settings
        config_.material_settings["print_temperature"] = unified_config.get<double>("material.print_temperature", 200.0);
        config_.material_settings["bed_temperature"] = unified_config.get<double>("material.bed_temperature", 60.0);

        // Capture advanced settings
        config_.advanced_settings["enable_retraction"] = unified_config.get<bool>("advanced.enable_retraction", true);
        config_.advanced_settings["retraction_distance"] = unified_config.get<double>("advanced.retraction_distance", 1.0);

        is_modified_ = true;

    } catch (const std::exception& e) {
        utils::Logger::instance().error("Failed to capture current configuration: " + std::string(e.what()));
    }
}

void Project::apply_config_to_unified() const {
    try {
        auto& unified_config = config::UnifiedConfig::instance();

        // Apply quality preset
        if (!config_.quality_preset.empty()) {
            unified_config.set("quality.preset", config_.quality_preset);
        }

        // Apply material profile
        if (!config_.material_profile.empty()) {
            unified_config.set("material.profile", config_.material_profile);
        }

        // Apply printer profile
        if (!config_.printer_profile.empty()) {
            unified_config.set("printer.profile", config_.printer_profile);
        }

        // Apply print settings
        for (const auto& [key, value] : config_.print_settings) {
            unified_config.set("print." + key, value);
        }

        // Apply support settings
        for (const auto& [key, value] : config_.support_settings) {
            unified_config.set("support." + key, value);
        }

        // Apply material settings
        for (const auto& [key, value] : config_.material_settings) {
            unified_config.set("material." + key, value);
        }

        // Apply advanced settings
        for (const auto& [key, value] : config_.advanced_settings) {
            unified_config.set("advanced." + key, value);
        }

    } catch (const std::exception& e) {
        utils::Logger::instance().error("Failed to apply configuration to unified config: " + std::string(e.what()));
    }
}

const ProjectConfig& Project::get_config() const {
    return config_;
}

void Project::set_config(const ProjectConfig& config) {
    config_ = config;
    is_modified_ = true;
}

ProjectMetadata& Project::get_metadata() {
    return metadata_;
}

const ProjectMetadata& Project::get_metadata() const {
    return metadata_;
}

void Project::update_metadata() {
    metadata_.modified_at = std::chrono::system_clock::now();
    metadata_.last_accessed = metadata_.modified_at;
    calculate_statistics();
}

bool Project::is_modified() const {
    return is_modified_;
}

void Project::set_modified(bool modified) {
    is_modified_ = modified;
    if (modified) {
        metadata_.modified_at = std::chrono::system_clock::now();
    }
}

bool Project::is_empty() const {
    return models_.empty();
}

void Project::calculate_statistics() {
    metadata_.total_models = models_.size();
    metadata_.total_triangles = calculate_total_triangles();

    // Calculate estimated print time and material usage
    calculate_print_statistics();
}

void Project::validate_project() {
    // Validate models
    for (auto& model : models_) {
        if (!model.original_path.empty() && !model.is_embedded) {
            model.is_embedded = !std::filesystem::exists(model.original_path);
        }
    }

    // Validate project file
    if (!metadata_.file_path.empty()) {
        validate_project_file(metadata_.file_path);
    }
}

std::string Project::get_summary() const {
    std::ostringstream summary;
    summary << "Project: " << metadata_.name << "\n";
    summary << "Models: " << metadata_.total_models << "\n";
    summary << "Total triangles: " << metadata_.total_triangles << "\n";
    summary << "Estimated print time: " << metadata_.estimated_print_time << " hours\n";
    summary << "Estimated filament usage: " << metadata_.estimated_filament_usage << " mm³\n";
    summary << "Quality preset: " << config_.quality_preset << "\n";
    summary << "Material: " << config_.material_profile << "\n";
    summary << "Printer: " << config_.printer_profile << "\n";
    return summary.str();
}

std::string Project::to_json() const {
    json project_json;

    // Metadata
    project_json["metadata"]["name"] = metadata_.name;
    project_json["metadata"]["description"] = metadata_.description;
    project_json["metadata"]["author"] = metadata_.author;
    project_json["metadata"]["version"] = metadata_.version;
    project_json["metadata"]["format_version"] = metadata_.compatibility_version;
    project_json["metadata"]["created_at"] = std::chrono::system_clock::to_time_t(metadata_.created_at);
    project_json["metadata"]["modified_at"] = std::chrono::system_clock::to_time_t(metadata_.modified_at);
    project_json["metadata"]["auto_save"] = metadata_.auto_save;
    project_json["metadata"]["auto_save_interval"] = metadata_.auto_save_interval;
    project_json["metadata"]["backup_enabled"] = metadata_.backup_enabled;
    project_json["metadata"]["backup_count"] = metadata_.backup_count;

    // Models
    project_json["models"] = json::array();
    for (const auto& model : models_) {
        json model_json;
        model_json["original_path"] = model.original_path;
        model_json["display_name"] = model.display_name;
        model_json["file_format"] = model.file_format;
        model_json["is_embedded"] = model.is_embedded;

        // Transform
        model_json["transform"]["position"] = {model.transform.position[0], model.transform.position[1], model.transform.position[2]};
        model_json["transform"]["rotation"] = {model.transform.rotation[0], model.transform.rotation[1], model.transform.rotation[2]};
        model_json["transform"]["scale"] = {model.transform.scale[0], model.transform.scale[1], model.transform.scale[2]};

        // Metadata
        model_json["metadata"]["triangle_count"] = model.metadata.triangle_count;
        model_json["metadata"]["volume"] = model.metadata.volume;
        model_json["metadata"]["bounding_box"] = {
            model.metadata.bounding_box[0], model.metadata.bounding_box[1], model.metadata.bounding_box[2],
            model.metadata.bounding_box[3], model.metadata.bounding_box[4], model.metadata.bounding_box[5]
        };
        model_json["metadata"]["material_type"] = model.metadata.material_type;
        model_json["metadata"]["print_temperature"] = model.metadata.print_temperature;
        model_json["metadata"]["bed_temperature"] = model.metadata.bed_temperature;

        project_json["models"].push_back(model_json);
    }

    // Configuration
    project_json["config"]["quality_preset"] = config_.quality_preset;
    project_json["config"]["material_profile"] = config_.material_profile;
    project_json["config"]["printer_profile"] = config_.printer_profile;

    // Project stats
    project_json["stats"]["total_models"] = metadata_.total_models;
    project_json["stats"]["total_triangles"] = metadata_.total_triangles;
    project_json["stats"]["estimated_print_time"] = metadata_.estimated_print_time;
    project_json["stats"]["estimated_filament_usage"] = metadata_.estimated_filament_usage;
    project_json["stats"]["estimated_cost"] = metadata_.estimated_cost;

    return project_json.dump(2);
}

bool Project::from_json(const std::string& json_data) {
    try {
        json project_json = json::parse(json_data);

        // Clear existing data
        models_.clear();
        config_ = ProjectConfig{};
        metadata_ = ProjectMetadata{};

        // Parse metadata
        if (project_json.contains("metadata")) {
            const auto& meta = project_json["metadata"];
            metadata_.name = meta.value("name", "");
            metadata_.description = meta.value("description", "");
            metadata_.author = meta.value("author", "");
            metadata_.version = meta.value("version", "1.0");
            metadata_.compatibility_version = meta.value("format_version", "1.0");

            if (meta.contains("created_at")) {
                metadata_.created_at = std::chrono::system_clock::from_time_t(meta["created_at"].get<time_t>());
            }
            if (meta.contains("modified_at")) {
                metadata_.modified_at = std::chrono::system_clock::from_time_t(meta["modified_at"].get<time_t>());
            }

            metadata_.auto_save = meta.value("auto_save", true);
            metadata_.auto_save_interval = meta.value("auto_save_interval", 300);
            metadata_.backup_enabled = meta.value("backup_enabled", true);
            metadata_.backup_count = meta.value("backup_count", 5);
        }

        // Parse models
        if (project_json.contains("models")) {
            for (const auto& model_json : project_json["models"]) {
                ProjectModel model;

                model.original_path = model_json.value("original_path", "");
                model.display_name = model_json.value("display_name", "");
                model.file_format = model_json.value("file_format", "");
                model.is_embedded = model_json.value("is_embedded", false);

                // Parse transform
                if (model_json.contains("transform")) {
                    const auto& transform = model_json["transform"];
                    if (transform.contains("position")) {
                        const auto& pos = transform["position"];
                        model.transform.position[0] = pos[0].get<double>();
                        model.transform.position[1] = pos[1].get<double>();
                        model.transform.position[2] = pos[2].get<double>();
                    }
                    if (transform.contains("rotation")) {
                        const auto& rot = transform["rotation"];
                        model.transform.rotation[0] = rot[0].get<double>();
                        model.transform.rotation[1] = rot[1].get<double>();
                        model.transform.rotation[2] = rot[2].get<double>();
                    }
                    if (transform.contains("scale")) {
                        const auto& scale = transform["scale"];
                        model.transform.scale[0] = scale[0].get<double>();
                        model.transform.scale[1] = scale[1].get<double>();
                        model.transform.scale[2] = scale[2].get<double>();
                    }
                }

                // Parse metadata
                if (model_json.contains("metadata")) {
                    const auto& meta = model_json["metadata"];
                    model.metadata.triangle_count = meta.value("triangle_count", 0);
                    model.metadata.volume = meta.value("volume", 0.0);
                    model.metadata.material_type = meta.value("material_type", "PLA");
                    model.metadata.print_temperature = meta.value("print_temperature", 200.0);
                    model.metadata.bed_temperature = meta.value("bed_temperature", 60.0);

                    if (meta.contains("bounding_box")) {
                        const auto& bbox = meta["bounding_box"];
                        for (size_t i = 0; i < 6 && i < bbox.size(); ++i) {
                            model.metadata.bounding_box[i] = bbox[i].get<double>();
                        }
                    }
                }

                models_.push_back(model);
            }
        }

        // Parse configuration
        if (project_json.contains("config")) {
            const auto& config = project_json["config"];
            config_.quality_preset = config.value("quality_preset", "Standard");
            config_.material_profile = config.value("material_profile", "PLA");
            config_.printer_profile = config.value("printer_profile", "Generic");
        }

        // Parse stats
        if (project_json.contains("stats")) {
            const auto& stats = project_json["stats"];
            metadata_.total_models = stats.value("total_models", 0);
            metadata_.total_triangles = stats.value("total_triangles", 0);
            metadata_.estimated_print_time = stats.value("estimated_print_time", 0.0);
            metadata_.estimated_filament_usage = stats.value("estimated_filament_usage", 0.0);
            metadata_.estimated_cost = stats.value("estimated_cost", 0.0);
        }

        // Validate project
        validate_project();

        return true;

    } catch (const std::exception& e) {
        utils::Logger::instance().error("Failed to parse project JSON: " + std::string(e.what()));
        return false;
    }
}

// Private implementation methods
bool Project::save_models_to_directory(const std::filesystem::path& directory) const {
    std::filesystem::path models_dir = directory / "models";
    if (!std::filesystem::exists(models_dir)) {
        std::filesystem::create_directories(models_dir);
    }

    for (size_t i = 0; i < models_.size(); ++i) {
        const auto& model = models_[i];
        if (!model.is_embedded && !model.original_path.empty()) {
            std::filesystem::path dest_path = models_dir / (std::to_string(i) + "_" + std::filesystem::path(model.original_path).filename().string());
            try {
                std::filesystem::copy_file(model.original_path, dest_path, std::filesystem::copy_options::overwrite_existing);
            } catch (const std::exception& e) {
                utils::Logger::instance().error("Failed to copy model file: " + std::string(e.what()));
                return false;
            }
        }
    }

    return true;
}

bool Project::load_models_from_directory(const std::filesystem::path& directory) {
    std::filesystem::path models_dir = directory / "models";
    if (!std::filesystem::exists(models_dir)) {
        return true; // No models directory is OK
    }

    for (const auto& entry : std::filesystem::directory_iterator(models_dir)) {
        if (entry.is_regular_file()) {
            // Load model from file
            // This would be implemented based on your model loading requirements
        }
    }

    return true;
}

std::string Project::embed_model_data(const std::string& model_path) const {
    // In a real implementation, this would read and encode the model file
    // For now, return a placeholder
    return "embedded_model_data_for_" + model_path;
}

bool Project::extract_embedded_model(const std::string& embedded_data, const std::filesystem::path& output_path) const {
    // In a real implementation, this would decode and write the embedded model data
    // For now, just create a placeholder file
    std::ofstream file(output_path);
    if (!file.is_open()) {
        return false;
    }
    file << "Embedded model data placeholder";
    file.close();
    return true;
}

bool Project::validate_model_path(const std::string& path) const {
    if (path.empty()) {
        return false;
    }

    std::filesystem::path fs_path(path);
    return fs_path.has_filename() &&
           (fs_path.extension() == ".stl" ||
            fs_path.extension() == ".obj" ||
            fs_path.extension() == ".3mf" ||
            fs_path.extension() == ".ply" ||
            fs_path.extension() == ".step");
}

bool Project::validate_project_file(const std::filesystem::path& file_path) const {
    if (!std::filesystem::exists(file_path)) {
        return false;
    }

    // Check file extension
    return file_path.extension() == ".tsproj";
}

void Project::apply_quality_preset(const std::string& preset_name) {
    // Implementation would apply quality preset to unified config
    config_.quality_preset = preset_name;
    is_modified_ = true;
}

void Project::apply_material_profile(const std::string& profile_name) {
    // Implementation would apply material profile to unified config
    config_.material_profile = profile_name;
    is_modified_ = true;
}

void Project::apply_printer_profile(const std::string& profile_name) {
    // Implementation would apply printer profile to unified config
    config_.printer_profile = profile_name;
    is_modified_ = true;
}

void Project::calculate_print_statistics() {
    // Simple estimation based on triangle count and volume
    double total_volume = calculate_total_volume();

    // Estimate filament usage (simplified calculation)
    metadata_.estimated_filament_usage = total_volume * 1.1; // 10% extra for support, etc.

    // Estimate print time (very rough estimate)
    double triangles_per_second = 100.0; // Assumed printing speed
    metadata_.estimated_print_time = metadata_.total_triangles / triangles_per_second / 3600.0; // Convert to hours

    // Estimate cost (simplified)
    double filament_cost_per_mm3 = 0.0001; // $0.0001 per mm³
    metadata_.estimated_cost = metadata_.estimated_filament_usage * filament_cost_per_mm3;
}

double Project::calculate_total_volume() const {
    double total_volume = 0.0;
    for (const auto& model : models_) {
        total_volume += model.metadata.volume;
    }
    return total_volume;
}

size_t Project::calculate_total_triangles() const {
    size_t total_triangles = 0;
    for (const auto& model : models_) {
        total_triangles += model.metadata.triangle_count;
    }
    return total_triangles;
}

} // namespace project
} // namespace turbo_snail