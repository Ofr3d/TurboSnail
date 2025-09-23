/**
 * @file project_serializer.hpp
 * @brief Project serialization and deserialization system
 *
 * Handles saving and loading projects in JSON format with embedded resources,
 * including compression, encryption, and version compatibility.
 */

#pragma once

#include "project.hpp"
#include "../config/unified_config.hpp"
#include <string>
#include <vector>
#include <memory>
#include <filesystem>
#include <fstream>
#include <optional>

// JSON library
#include <nlohmann/json.hpp>

namespace turbo_snail {
namespace project {

/**
 * @brief Serialization options
 */
struct SerializationOptions {
    bool compress_output = true;         // Compress project files
    bool encrypt_data = false;          // Encrypt sensitive data
    bool embed_models = true;           // Embed model data in project file
    bool include_thumbnails = true;     // Include preview thumbnails
    bool minify_json = true;           // Minify JSON output
    int compression_level = 6;         // Compression level (0-9)
    std::string encryption_key = "";    // Encryption key (if enabled)
    bool validate_on_save = true;       // Validate project before saving
    bool backup_on_save = true;         // Create backup before overwriting
};

/**
 * @brief Deserialization options
 */
struct DeserializationOptions {
    bool strict_validation = true;      // Strict validation mode
    bool allow_partial_recovery = true; // Allow partial recovery from corrupted files
    bool auto_upgrade_format = true;    // Auto-upgrade old format versions
    bool load_external_models = true;   // Load external model references
    bool repair_on_load = true;         // Attempt to repair corrupted projects
    std::string encryption_key = "";    // Decryption key (if needed)
    bool skip_missing_resources = false; // Skip missing external resources
};

/**
 * @brief Serialization result
 */
struct SerializationResult {
    bool success = false;
    std::string error_message;
    size_t file_size = 0;
    double compression_ratio = 1.0;
    std::vector<std::string> warnings;
    std::chrono::milliseconds processing_time{0};

    // Output information
    std::filesystem::path output_path;
    std::string format_version;
    bool has_backup = false;
    std::filesystem::path backup_path;
};

/**
 * @brief Deserialization result
 */
struct DeserializationResult {
    bool success = false;
    std::string error_message;
    std::unique_ptr<Project> project;
    std::vector<std::string> warnings;
    std::vector<std::string> errors;
    std::chrono::milliseconds processing_time{0};

    // Recovery information
    bool was_recovered = false;
    bool was_upgraded = false;
    std::string original_version;
    std::string upgraded_version;
    int repairs_performed = 0;
    int missing_resources = 0;
    int corrupted_resources = 0;
};

/**
 * @brief Project format version information
 */
struct FormatVersion {
    std::string version = "1.0";
    std::string compatibility = "1.0+";
    std::string release_date = "2024-01-01";
    std::vector<std::string> features;
    std::vector<std::string> breaking_changes;
    bool is_current = true;
};

/**
 * @brief Main project serializer class
 */
class ProjectSerializer {
public:
    ProjectSerializer();
    ~ProjectSerializer() = default;

    // Serialization
    SerializationResult serialize(const Project* project,
                                const std::filesystem::path& output_path,
                                const SerializationOptions& options = SerializationOptions{});

    DeserializationResult deserialize(const std::filesystem::path& input_path,
                                    const DeserializationOptions& options = DeserializationOptions{});

    // Format management
    std::vector<FormatVersion> get_supported_versions() const;
    FormatVersion get_current_version() const;
    bool is_version_supported(const std::string& version) const;
    std::string get_latest_compatible_version(const std::string& version) const;

    // Validation
    bool validate_project_file(const std::filesystem::path& file_path) const;
    std::vector<std::string> get_validation_issues(const std::filesystem::path& file_path) const;
    bool repair_project_file(const std::filesystem::path& file_path) const;

    // Conversion
    bool convert_project_format(const std::filesystem::path& input_path,
                               const std::filesystem::path& output_path,
                               const std::string& target_version);

    // Compression and encryption
    std::string compress_data(const std::string& data, int level = 6) const;
    std::string decompress_data(const std::string& compressed_data) const;
    std::string encrypt_data(const std::string& data, const std::string& key) const;
    std::string decrypt_data(const std::string& encrypted_data, const std::string& key) const;

    // Utility methods
    std::string get_project_metadata(const std::filesystem::path& file_path) const;
    std::string get_project_summary(const std::filesystem::path& file_path) const;
    bool is_project_file(const std::filesystem::path& file_path) const;
    std::string detect_format_version(const std::filesystem::path& file_path) const;

    // Advanced features
    bool create_project_archive(const Project* project, const std::filesystem::path& archive_path);
    bool extract_project_archive(const std::filesystem::path& archive_path, const std::filesystem::path& output_dir);
    bool optimize_project_file(const std::filesystem::path& file_path);

private:
    // JSON serialization helpers
    nlohmann::json serialize_project(const Project* project, const SerializationOptions& options);
    std::unique_ptr<Project> deserialize_project(const nlohmann::json& json_data, const DeserializationOptions& options);

    // Component serialization
    nlohmann::json serialize_metadata(const ProjectMetadata& metadata);
    nlohmann::json serialize_models(const std::vector<ProjectModel>& models, const SerializationOptions& options);
    nlohmann::json serialize_config(const ProjectConfig& config);
    void deserialize_metadata(const nlohmann::json& json, ProjectMetadata& metadata);
    void deserialize_models(const nlohmann::json& json, std::vector<ProjectModel>& models, const DeserializationOptions& options);
    void deserialize_config(const nlohmann::json& json, ProjectConfig& config);

    // Model data handling
    std::string serialize_model_data(const ProjectModel& model, const SerializationOptions& options);
    bool deserialize_model_data(const nlohmann::json& json, ProjectModel& model, const DeserializationOptions& options);
    std::string embed_model_file(const std::string& file_path) const;
    bool extract_model_file(const std::string& embedded_data, const std::filesystem::path& output_path) const;

    // File I/O
    bool write_project_file(const nlohmann::json& json_data, const std::filesystem::path& file_path, const SerializationOptions& options);
    nlohmann::json read_project_file(const std::filesystem::path& file_path, const DeserializationOptions& options);

    // Validation and repair
    bool validate_json_structure(const nlohmann::json& json_data) const;
    std::vector<std::string> get_json_validation_issues(const nlohmann::json& json_data) const;
    bool repair_json_structure(nlohmann::json& json_data) const;

    // Version management
    bool upgrade_project_format(nlohmann::json& json_data, const std::string& target_version);
    std::vector<std::string> get_format_upgrade_warnings(const std::string& from_version, const std::string& to_version) const;

    // Compression helpers
    std::vector<uint8_t> compress_binary(const std::vector<uint8_t>& data, int level = 6) const;
    std::vector<uint8_t> decompress_binary(const std::vector<uint8_t>& compressed_data) const;

    // Error handling
    void log_serialization_error(const std::string& context, const std::string& error) const;
    void log_deserialization_warning(const std::string& context, const std::string& warning) const;

    // Constants
    static constexpr const char* PROJECT_FILE_SIGNATURE = "TURBOSNAIL_PROJECT";
    static constexpr const char* CURRENT_FORMAT_VERSION = "1.0";
    static constexpr int MAX_FILE_SIZE_MB = 100; // Maximum project file size in MB
    static constexpr int MAX_EMBEDDED_MODEL_SIZE_MB = 50; // Maximum embedded model size in MB

    // Version registry
    std::vector<FormatVersion> supported_versions_;
    void initialize_version_registry();

    // Utility methods
    std::string generate_file_checksum(const std::filesystem::path& file_path) const;
    bool is_file_too_large(const std::filesystem::path& file_path, size_t max_size_mb) const;
    std::string sanitize_filename(const std::string& filename) const;
    std::filesystem::path create_backup_path(const std::filesystem::path& original_path) const;
};

/**
 * @brief Project serializer factory
 */
class ProjectSerializerFactory {
public:
    static std::unique_ptr<ProjectSerializer> create_serializer();
    static std::unique_ptr<ProjectSerializer> create_serializer_with_options(const SerializationOptions& options);
    static std::vector<std::string> get_available_formats();
    static bool supports_format(const std::string& format);
};

/**
 * @brief Streaming serializer for large projects
 */
class StreamingProjectSerializer {
public:
    StreamingProjectSerializer(const std::filesystem::path& output_path, const SerializationOptions& options = SerializationOptions{});
    ~StreamingProjectSerializer();

    bool begin_serialization(const Project* project);
    bool serialize_metadata(const ProjectMetadata& metadata);
    bool serialize_models(const std::vector<ProjectModel>& models);
    bool serialize_config(const ProjectConfig& config);
    bool end_serialization();

    // Progress reporting
    double get_progress() const;
    bool is_cancelled() const;
    void cancel();

private:
    std::filesystem::path output_path_;
    SerializationOptions options_;
    std::ofstream output_file_;
    double progress_ = 0.0;
    bool cancelled_ = false;
    bool started_ = false;

    bool write_stream_header();
    bool write_stream_footer();
    bool write_compressed_chunk(const std::string& data);
    std::string get_progress_message() const;
};

} // namespace project
} // namespace turbo_snail