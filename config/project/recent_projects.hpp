/**
 * @file recent_projects.hpp
 * @brief Recent projects tracking and management system
 *
 * Provides comprehensive recent projects management including:
 * - MRU (Most Recently Used) list management
 * - Project metadata caching
 * - Quick access and search functionality
 * - Project preview thumbnails
 * - Cross-session persistence
 */

#pragma once

#include "project.hpp"
#include "../config/unified_config.hpp"
#include <string>
#include <vector>
#include <memory>
#include <filesystem>
#include <chrono>
#include <unordered_map>
#include <functional>

namespace turbo_snail {
namespace project {

/**
 * @brief Recent project entry with enhanced metadata
 */
struct RecentProjectEntry {
    std::filesystem::path file_path;        // Path to project file
    std::string project_name;              // Project display name
    std::string description;               // Project description
    std::string author;                    // Project author
    std::chrono::system_clock::time_point last_accessed;  // Last access time
    std::chrono::system_clock::time_point last_modified;  // Last modified time
    std::chrono::system_clock::time_point created_at;     // Creation time

    // Project statistics
    size_t model_count = 0;               // Number of models in project
    size_t total_triangles = 0;            // Total triangle count
    double estimated_print_time = 0.0;    // Estimated print time in hours
    double estimated_filament_usage = 0.0; // Estimated filament usage in mm³
    double estimated_cost = 0.0;          // Estimated cost in currency

    // Visual information
    std::filesystem::path thumbnail_path;  // Path to thumbnail image
    std::string thumbnail_hash;           // Hash of thumbnail for change detection
    std::string project_color;             // Project color/visual theme

    // Project settings
    std::string quality_preset;           // Quality preset used
    std::string material_profile;         // Material profile used
    std::string printer_profile;          // Printer profile used

    // File information
    size_t file_size = 0;                 // Project file size in bytes
    std::string format_version;           // Project format version
    std::string compatibility_version;    // Compatibility version
    bool is_compatible = true;            // Whether project is compatible with current version
    bool is_valid = true;                 // Whether project file is valid
    std::vector<std::string> warnings;     // Project warnings
    std::vector<std::string> errors;       // Project errors

    // User preferences
    bool is_favorite = false;              // Whether user marked as favorite
    int user_rating = 0;                  // User rating (0-5 stars)
    std::string user_notes;               // User notes/comments
    std::vector<std::string> tags;        // User-assigned tags
    int access_count = 0;                 // Number of times accessed
    std::chrono::system_clock::time_point first_accessed; // First time accessed

    // Caching information
    std::chrono::system_clock::time_point metadata_updated; // When metadata was last updated
    bool metadata_cache_valid = true;      // Whether cached metadata is valid
    std::string cache_version;             // Cache format version
};

/**
 * @brief Recent projects configuration
 */
struct RecentProjectsConfig {
    size_t max_entries = 20;              // Maximum number of recent projects to track
    bool enable_thumbnails = true;         // Whether to generate and store thumbnails
    size_t thumbnail_size = 256;           // Thumbnail size in pixels
    std::filesystem::path cache_directory; // Directory for caching thumbnails and metadata
    bool auto_cleanup = true;              // Whether to automatically clean invalid entries
    int cleanup_interval_hours = 24;      // How often to clean up (in hours)
    bool persist_metadata = true;          // Whether to persist project metadata
    bool enable_search = true;             // Whether to enable search functionality
    bool enable_statistics = true;         // Whether to track usage statistics
    bool validate_on_access = true;        // Whether to validate projects when accessed
    bool enable_favorites = true;         // Whether to enable favorites feature
    bool enable_rating = true;             // Whether to enable rating feature
    bool enable_tags = true;               // Whether to enable tagging feature
};

/**
 * @brief Search and filter criteria
 */
struct ProjectSearchCriteria {
    std::string query;                     // Search query string
    std::vector<std::string> tags;         // Tags to filter by
    std::string author;                    // Author to filter by
    std::string quality_preset;            // Quality preset filter
    std::string material_profile;          // Material profile filter
    std::string printer_profile;           // Printer profile filter
    std::chrono::system_clock::time_point date_from; // Date range start
    std::chrono::system_clock::time_point date_to;   // Date range end
    bool favorites_only = false;           // Only favorite projects
    int min_rating = 0;                   // Minimum rating
    int max_rating = 5;                   // Maximum rating
    size_t min_triangles = 0;             // Minimum triangle count
    size_t max_triangles = 0;             // Maximum triangle count
    double min_print_time = 0.0;          // Minimum print time
    double max_print_time = 0.0;          // Maximum print time
    bool compatible_only = true;          // Only compatible projects
    bool valid_only = true;                // Only valid projects
};

/**
 * @brief Sort options for recent projects
 */
enum class ProjectSortOption {
    LAST_ACCESSED,                         // Sort by last access time (most recent first)
    LAST_MODIFIED,                         // Sort by last modified time
    PROJECT_NAME,                          // Sort by project name
    FILE_SIZE,                             // Sort by file size
    TRIANGLE_COUNT,                        // Sort by triangle count
    PRINT_TIME,                            // Sort by estimated print time
    RATING,                                // Sort by user rating
    ACCESS_COUNT,                          // Sort by access count
    CREATION_DATE,                         // Sort by creation date
    COST                                   // Sort by estimated cost
};

/**
 * @brief Recent projects manager
 */
class RecentProjectsManager {
public:
    static RecentProjectsManager& instance();

    // Lifecycle
    bool initialize(const RecentProjectsConfig& config = RecentProjectsConfig{});
    bool shutdown();
    bool is_initialized() const;

    // Project tracking
    bool add_project(const std::filesystem::path& project_path, const Project* project = nullptr);
    bool remove_project(const std::filesystem::path& project_path);
    bool update_project_access(const std::filesystem::path& project_path);
    bool update_project_metadata(const std::filesystem::path& project_path, const Project* project);
    bool clear_all_projects();
    bool clear_invalid_projects();
    bool clear_projects_older_than(std::chrono::system_clock::time_point cutoff);

    // Project access
    std::vector<RecentProjectEntry> get_recent_projects(size_t max_count = 0) const;
    std::shared_ptr<RecentProjectEntry> get_project_entry(const std::filesystem::path& project_path) const;
    std::vector<std::filesystem::path> get_recent_project_paths(size_t max_count = 0) const;
    std::filesystem::path get_most_recent_project() const;

    // Search and filtering
    std::vector<RecentProjectEntry> search_projects(const ProjectSearchCriteria& criteria) const;
    std::vector<RecentProjectEntry> filter_by_tags(const std::vector<std::string>& tags) const;
    std::vector<RecentProjectEntry> filter_by_author(const std::string& author) const;
    std::vector<RecentProjectEntry> get_favorite_projects() const;
    std::vector<RecentProjectEntry> get_highly_rated_projects(int min_rating = 4) const;

    // Sorting
    std::vector<RecentProjectEntry> sort_projects(const std::vector<RecentProjectEntry>& projects, ProjectSortOption sort_option) const;
    std::vector<RecentProjectEntry> get_projects_sorted(ProjectSortOption sort_option, size_t max_count = 0) const;

    // Favorites and rating
    bool set_favorite(const std::filesystem::path& project_path, bool favorite);
    bool set_rating(const std::filesystem::path& project_path, int rating);
    bool add_tag(const std::filesystem::path& project_path, const std::string& tag);
    bool remove_tag(const std::filesystem::path& project_path, const std::string& tag);
    bool set_user_notes(const std::filesystem::path& project_path, const std::string& notes);

    // Thumbnails
    bool generate_thumbnail(const std::filesystem::path& project_path, const Project* project = nullptr);
    std::filesystem::path get_thumbnail_path(const std::filesystem::path& project_path) const;
    bool has_thumbnail(const std::filesystem::path& project_path) const;
    bool clear_thumbnails();

    // Statistics and analytics
    size_t get_total_projects() const;
    size_t get_favorite_count() const;
    double get_average_rating() const;
    std::vector<std::string> get_most_used_tags(size_t count = 10) const;
    std::vector<std::string> get_most_accessed_projects(size_t count = 10) const;
    std::chrono::system_clock::time_point get_oldest_access() const;
    std::chrono::system_clock::time_point get_newest_access() const;

    // Persistence
    bool save_to_file();
    bool load_from_file();
    bool export_to_csv(const std::filesystem::path& output_path) const;
    bool import_from_csv(const std::filesystem::path& input_path);

    // Configuration
    void set_config(const RecentProjectsConfig& config);
    const RecentProjectsConfig& get_config() const;
    void set_max_entries(size_t max_entries);
    size_t get_max_entries() const;

    // Validation and maintenance
    bool validate_all_projects();
    bool update_metadata_cache();
    bool cleanup_cache();
    bool rebuild_index();

    // Event callbacks
    using ProjectAddedCallback = std::function<void(const RecentProjectEntry&)>;
    using ProjectRemovedCallback = std::function<void(const std::filesystem::path&)>;
    using ProjectUpdatedCallback = std::function<void(const RecentProjectEntry&)>;
    using MetadataUpdatedCallback = std::function<void(const std::filesystem::path&)>;

    void set_callbacks(ProjectAddedCallback added, ProjectRemovedCallback removed,
                     ProjectUpdatedCallback updated, MetadataUpdatedCallback metadata_updated);

private:
    RecentProjectsManager();
    ~RecentProjectsManager();

    // Core data
    std::unordered_map<std::filesystem::path, RecentProjectEntry> projects_;
    std::vector<std::filesystem::path> access_order_; // For maintaining MRU order
    RecentProjectsConfig config_;
    bool initialized_ = false;

    // Callbacks
    ProjectAddedCallback on_project_added_;
    ProjectRemovedCallback on_project_removed_;
    ProjectUpdatedCallback on_project_updated_;
    MetadataUpdatedCallback on_metadata_updated_;

    // Internal methods
    bool load_project_metadata(const std::filesystem::path& project_path, RecentProjectEntry& entry);
    bool validate_project_file(const std::filesystem::path& project_path) const;
    bool update_entry_timestamps(RecentProjectEntry& entry);
    void maintain_size_limit();
    bool create_thumbnail_cache_directory();
    std::filesystem::path get_cache_file_path() const;
    std::filesystem::path get_thumbnail_cache_path(const std::filesystem::path& project_path) const;

    // Metadata extraction
    bool extract_project_metadata(const std::filesystem::path& project_path, RecentProjectEntry& entry);
    bool extract_thumbnail_from_project(const std::filesystem::path& project_path, const std::filesystem::path& thumbnail_path);
    std::string calculate_file_hash(const std::filesystem::path& file_path) const;
    bool is_thumbnail_cache_valid(const RecentProjectEntry& entry) const;

    // Search and filtering helpers
    bool matches_search_criteria(const RecentProjectEntry& entry, const ProjectSearchCriteria& criteria) const;
    bool matches_query(const std::string& text, const std::string& query) const;
    bool has_matching_tags(const RecentProjectEntry& entry, const std::vector<std::string>& tags) const;
    bool is_in_date_range(const RecentProjectEntry& entry,
                         const std::chrono::system_clock::time_point& from,
                         const std::chrono::system_clock::time_point& to) const;

    // Sorting helpers
    bool compare_entries(const RecentProjectEntry& a, const RecentProjectEntry& b, ProjectSortOption sort_option) const;

    // Event notification
    void notify_project_added(const RecentProjectEntry& entry);
    void notify_project_removed(const std::filesystem::path& project_path);
    void notify_project_updated(const RecentProjectEntry& entry);
    void notify_metadata_updated(const std::filesystem::path& project_path);

    // Maintenance
    bool perform_cleanup();
    bool is_cleanup_needed() const;
    void schedule_cleanup();

    // File I/O
    bool save_cache_to_file();
    bool load_cache_from_file();
    bool save_thumbnails_manifest();
    bool load_thumbnails_manifest();

    // Constants
    static constexpr size_t DEFAULT_MAX_ENTRIES = 20;
    static constexpr size_t DEFAULT_THUMBNAIL_SIZE = 256;
    static constexpr int DEFAULT_CLEANUP_INTERVAL_HOURS = 24;
    static constexpr const char* CACHE_FILENAME = "recent_projects.json";
    static constexpr const char* THUMBNAILS_MANIFEST_FILENAME = "thumbnails_manifest.json";
    static constexpr const char* CACHE_VERSION = "1.0";
};

/**
 * @brief Recent projects utilities
 */
namespace recent_projects_utils {
    std::string format_file_size(size_t bytes);
    std::string format_duration(double hours);
    std::string format_date(const std::chrono::system_clock::time_point& time);
    std::string format_time_ago(const std::chrono::system_clock::time_point& time);
    std::string get_project_summary(const RecentProjectEntry& entry);
    std::vector<std::string> get_all_tags(const std::vector<RecentProjectEntry>& projects);
    std::vector<std::string> get_all_authors(const std::vector<RecentProjectEntry>& projects);
    std::string generate_project_color(const std::string& project_name);
    bool is_project_path_valid(const std::filesystem::path& path);
    std::filesystem::path get_project_display_path(const std::filesystem::path& path);
}

} // namespace project
} // namespace turbo_snail