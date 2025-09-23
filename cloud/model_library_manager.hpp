/**
 * @file model_library_manager.hpp
 * @brief Cloud-based Model Library with Advanced Search and Categorization
 *
 * Provides comprehensive model library management including:
 * - Intelligent search and filtering
 * - Advanced categorization and tagging
 * - Model rating and review system
 * - 3D preview and rendering
 * - Model analysis and validation
 * - Community features and sharing
 * - License management and attribution
 * - AI-powered model recommendations
 *
 * @author TurboSnail Cloud Integration Team
 */

#pragma once

#include "cloud_integration_framework.hpp"
#include <unordered_map>
#include <unordered_set>
#include <atomic>
#include <mutex>
#include <vector>
#include <functional>

namespace TurboSnail {
namespace Cloud {

// Forward declarations
class ModelSearchEngine;
class ModelAnalyzer;
class ModelRenderer;
class CommunityManager;

/**
 * @brief Model categories and types
 */
enum class ModelCategory {
    FUNCTIONAL,      // Functional parts and tools
    ARTISTIC,        // Artistic and decorative models
    MECHANICAL,      // Mechanical parts and assemblies
    ARCHITECTURAL,   // Architectural models
    ORGANIC,         // Organic shapes and characters
    PROTOTYPE,       // Prototypes and test models
    EDUCATIONAL,     // Educational models
    ACCESSORY,       // Accessories and add-ons
    CUSTOM           // Custom/uncategorized
};

/**
 * @brief Model license types
 */
enum class ModelLicense {
    PUBLIC_DOMAIN,   // Public domain, no restrictions
    CC_BY,          // Creative Commons Attribution
    CC_BY_SA,       // Creative Commons Attribution-ShareAlike
    CC_BY_NC,       // Creative Commons Attribution-NonCommercial
    CC_BY_NC_SA,    // Creative Commons Attribution-NonCommercial-ShareAlike
    PROPRIETARY,    // Proprietary license
    CUSTOM          // Custom license terms
};

/**
 * @brief Model quality rating
 */
enum class ModelQuality {
    EXCELLENT,      // 5 stars - Excellent quality
    VERY_GOOD,      // 4 stars - Very good quality
    GOOD,           // 3 stars - Good quality
    FAIR,           // 2 stars - Fair quality
    POOR            // 1 star - Poor quality
};

/**
 * @brief Model file format support
 */
enum class ModelFormat {
    STL,            // Standard STL format
    OBJ,            // Wavefront OBJ
    THREE_MF,       // 3D Manufacturing Format
    STEP,           // STEP format
    IGES,           // IGES format
    PLY,            // PLY format
    AMF,            // Additive Manufacturing Format
    GLTF,           // glTF format
    FBX             // FBX format
};

/**
 * @brief Comprehensive model metadata
 */
struct ModelMetadata {
    std::string model_id;
    std::string name;
    std::string description;
    std::string creator_id;
    std::string creator_name;

    // Model classification
    ModelCategory primary_category = ModelCategory::CUSTOM;
    std::vector<ModelCategory> secondary_categories;
    std::vector<std::string> tags;
    std::vector<std::string> keywords;

    // Technical specifications
    std::vector<ModelFormat> supported_formats;
    size_t file_size = 0;
    size_t triangle_count = 0;
    size_t vertex_count = 0;
    double bounding_box_volume = 0.0;
    std::vector<double> dimensions; // [width, height, depth]

    // Printing requirements
    struct PrintRequirements {
        bool support_needed = false;
        bool raft_needed = false;
        double min_wall_thickness = 0.0;
        double overhang_angle = 0.0;
        std::vector<std::string> recommended_materials;
        std::vector<std::string> recommended_printers;
        double estimated_print_time = 0.0;
        double estimated_filament_usage = 0.0;
    } print_requirements;

    // Quality and validation
    ModelQuality quality_rating = ModelQuality::GOOD;
    bool is_validated = false;
    bool is_manifold = true;
    bool is_waterproof = false;
    bool has_intersections = false;
    std::vector<std::string> validation_issues;

    // License and attribution
    ModelLicense license_type = ModelLicense::CC_BY;
    std::string license_url;
    std::string attribution_text;
    std::vector<std::string> attributions;

    // Community data
    size_t download_count = 0;
    size_t view_count = 0;
    size_t like_count = 0;
    size_t collection_count = 0;
    double average_rating = 0.0;
    size_t rating_count = 0;

    // Preview and rendering
    std::string preview_image_url;
    std::vector<std::string> additional_image_urls;
    std::string model_viewer_url;
    bool has_3d_preview = true;

    // Version information
    std::string version_id;
    std::string parent_version_id;
    std::string version_number;
    std::string version_description;
    std::chrono::system_clock::time_point version_created_at;

    // Cloud metadata
    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point modified_at;
    std::chrono::system_clock::time_point published_at;
    bool is_public = true;
    bool is_featured = false;
    std::string collection_id;
    std::map<std::string, std::string> custom_metadata;
};

/**
 * @brief Model version history
 */
struct ModelVersion {
    std::string version_id;
    std::string model_id;
    std::string version_number;
    std::string version_name;
    std::string version_description;

    // Version changes
    std::vector<std::string> changelog;
    std::vector<std::string> file_changes;
    double version_quality_score = 0.0;

    // File information
    std::map<ModelFormat, std::string> file_urls;
    size_t file_size = 0;
    std::string file_checksum;

    // Version metadata
    std::string creator_id;
    std::chrono::system_clock::time_point created_at;
    bool is_current = false;
    bool is_stable = true;
};

/**
 * @brief Model collection for organizing models
 */
struct ModelCollection {
    std::string collection_id;
    std::string name;
    std::string description;
    std::string creator_id;

    // Collection content
    std::vector<std::string> model_ids;
    std::vector<std::string> subcollection_ids;
    std::map<std::string, int> model_order;

    // Collection settings
    bool is_public = false;
    bool is_collaborative = false;
    std::vector<std::string> collaborators;
    std::string cover_image_url;

    // Collection metrics
    size_t follower_count = 0;
    size_t model_count = 0;
    std::chrono::system_clock::time_point last_updated;

    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point modified_at;
};

/**
 * @brief Model review and rating
 */
struct ModelReview {
    std::string review_id;
    std::string model_id;
    std::string user_id;
    std::string username;

    // Rating
    int rating = 0; // 1-5 stars
    ModelQuality quality_assessment = ModelQuality::GOOD;

    // Review content
    std::string review_title;
    std::string review_content;
    std::vector<std::string> pros;
    std::vector<std::string> cons;
    std::vector<std::string> tags;

    // Printing experience
    struct PrintExperience {
        std::string printer_used;
        std::string material_used;
        double print_time_hours = 0.0;
        bool print_successful = false;
        std::vector<std::string> print_issues;
        std::string print_settings;
    } print_experience;

    // Validation status
    bool is_verified = false;
    std::string verified_by;
    std::chrono::system_clock::time_point verified_at;

    // Engagement
    size_t helpful_count = 0;
    bool user_found_helpful = false;
    std::vector<std::string> comments;

    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point modified_at;
};

/**
 * @brief Search query parameters
 */
struct ModelSearchQuery {
    // Basic search
    std::string search_query;
    std::vector<ModelCategory> categories;
    std::vector<std::string> tags;
    std::vector<ModelLicense> licenses;

    // Technical filters
    std::vector<ModelFormat> formats;
    ModelQuality min_quality = ModelQuality::FAIR;
    size_t max_file_size = 0;
    size_t max_triangle_count = 0;

    // Printing requirements
    bool supports_only = true;
    std::vector<std::string> materials;
    std::vector<std::string> printers;

    // Sorting and pagination
    enum class SortBy {
        RELEVANCE,
        DATE_CREATED,
        DATE_MODIFIED,
        DOWNLOAD_COUNT,
        RATING,
        NAME
    } sort_by = SortBy::RELEVANCE;

    enum class SortOrder {
        ASCENDING,
        DESCENDING
    } sort_order = SortOrder::DESCENDING;

    int page = 1;
    int page_size = 20;

    // Search context
    std::string user_id;
    std::string collection_id;
    std::chrono::system_clock::time_point date_after;
    std::chrono::system_clock::time_point date_before;
};

/**
 * @brief Search result with relevance scoring
 */
struct ModelSearchResult {
    ModelMetadata model;
    double relevance_score = 0.0;
    std::vector<std::string> matched_terms;
    std::vector<std::string> matched_categories;
    std::vector<std::string> matched_tags;

    // Preview data
    std::string snippet;
    std::string preview_url;
    bool has_preview = true;
};

/**
 * @brief Model Library Manager
 *
 * Manages cloud-based model library with advanced search, categorization,
 * and community features.
 */
class ModelLibraryManager {
public:
    struct ModelLibraryConfig {
        // Search settings
        bool enable_ai_search = true;
        double relevance_threshold = 0.5;
        int max_search_results = 1000;
        std::chrono::seconds search_timeout{10};

        // Categorization settings
        bool enable_auto_categorization = true;
        bool enable_auto_tagging = true;
        std::vector<std::string> forbidden_tags;
        int max_tags_per_model = 20;

        // Preview and rendering
        bool enable_3d_previews = true;
        int preview_quality = 75; // 1-100
        std::chrono::seconds preview_generation_timeout{60};
        bool enable_webgl_viewer = true;

        // Community features
        bool enable_reviews = true;
        bool enable_ratings = true;
        bool enable_collections = true;
        bool enable_social_sharing = true;

        // Analytics and recommendations
        bool enable_analytics = true;
        bool enable_recommendations = true;
        int recommendation_count = 10;
        bool track_user_behavior = true;

        // Validation and quality
        bool enable_auto_validation = true;
        bool enable_quality_scoring = true;
        std::chrono::hours validation_queue_timeout{24};
    };

    explicit ModelLibraryManager(const ModelLibraryConfig& config);
    ~ModelLibraryManager();

    bool initialize();
    bool shutdown();
    bool is_initialized() const { return initialized_; }

    // Model management
    std::string upload_model(const std::string& file_path, const ModelMetadata& metadata);
    bool update_model(const std::string& model_id, const ModelMetadata& updates);
    bool delete_model(const std::string& model_id);

    std::optional<ModelMetadata> get_model(const std::string& model_id);
    std::vector<ModelMetadata> get_user_models(const std::string& user_id);
    std::vector<ModelMetadata> get_featured_models(int limit = 20);

    // Model versions
    std::string create_model_version(const std::string& model_id, const ModelVersion& version);
    bool update_model_version(const std::string& version_id, const ModelVersion& updates);
    bool delete_model_version(const std::string& version_id);

    std::vector<ModelVersion> get_model_versions(const std::string& model_id);
    bool set_current_version(const std::string& model_id, const std::string& version_id);

    // Search and discovery
    std::vector<ModelSearchResult> search_models(const ModelSearchQuery& query);
    std::vector<ModelMetadata> get_similar_models(const std::string& model_id, int limit = 10);
    std::vector<ModelMetadata> get_trending_models(int limit = 20);
    std::vector<ModelMetadata> get_recommended_models(const std::string& user_id, int limit = 10);

    // Categories and tags
    std::vector<ModelMetadata> get_models_by_category(ModelCategory category, int limit = 50);
    std::vector<ModelMetadata> get_models_by_tag(const std::string& tag, int limit = 50);
    std::vector<std::string> get_popular_tags(int limit = 50);
    std::vector<std::string> get_suggested_tags(const std::string& model_id);

    // Collections
    std::string create_collection(const ModelCollection& collection);
    bool update_collection(const std::string& collection_id, const ModelCollection& updates);
    bool delete_collection(const std::string& collection_id);

    bool add_model_to_collection(const std::string& collection_id, const std::string& model_id);
    bool remove_model_from_collection(const std::string& collection_id, const std::string& model_id);
    bool reorder_collection_models(const std::string& collection_id, const std::map<std::string, int>& new_order);

    std::optional<ModelCollection> get_collection(const std::string& collection_id);
    std::vector<ModelCollection> get_user_collections(const std::string& user_id);
    std::vector<ModelCollection> get_public_collections(int limit = 50);

    // Reviews and ratings
    std::string submit_review(const ModelReview& review);
    bool update_review(const std::string& review_id, const ModelReview& updates);
    bool delete_review(const std::string& review_id);

    std::optional<ModelReview> get_review(const std::string& review_id);
    std::vector<ModelReview> get_model_reviews(const std::string& model_id);
    std::vector<ModelReview> get_user_reviews(const std::string& user_id);

    bool rate_model(const std::string& model_id, int rating, const std::string& user_id);
    bool mark_review_helpful(const std::string& review_id, const std::string& user_id, bool helpful);

    // Model analysis and validation
    struct ModelAnalysisResult {
        bool is_manifold = true;
        bool has_intersections = false;
        bool is_waterproof = false;
        std::vector<std::string> issues;
        std::vector<std::string> warnings;
        std::vector<std::string> suggestions;
        double quality_score = 0.0;
        double printability_score = 0.0;
    };

    ModelAnalysisResult analyze_model(const std::string& model_id);
    bool validate_model(const std::string& model_id);
    bool optimize_model(const std::string& model_id, const std::map<std::string, std::string>& optimization_params);

    // Preview and rendering
    std::string generate_model_preview(const std::string& model_id, const std::string& format = "png");
    std::string generate_3d_viewer(const std::string& model_id, const std::string& viewer_type = "webgl");
    std::vector<std::string> get_model_previews(const std::string& model_id);

    // Downloads and access
    std::string get_model_download_url(const std::string& model_id, ModelFormat format);
    bool increment_download_count(const std::string& model_id);
    std::vector<std::string> get_user_download_history(const std::string& user_id);

    // Community features
    bool like_model(const std::string& model_id, const std::string& user_id);
    bool unlike_model(const std::string& model_id, const std::string& user_id);
    bool follow_model(const std::string& model_id, const std::string& user_id);
    bool unfollow_model(const std::string& model_id, const std::string& user_id);

    std::vector<std::string> get_model_likers(const std::string& model_id);
    std::vector<std::string> get_model_followers(const std::string& model_id);

    // Social sharing
    std::string share_model(const std::string& model_id, const std::vector<std::string>& platforms);
    std::string get_share_link(const std::string& model_id);
    std::map<std::string, std::string> get_embed_code(const std::string& model_id);

    // License management
    bool update_model_license(const std::string& model_id, ModelLicense license, const std::string& license_url);
    std::string generate_license_text(const std::string& model_id);
    bool validate_license_compliance(const std::string& model_id, const std::string& usage_context);

    // Analytics and reporting
    struct ModelAnalytics {
        size_t total_views = 0;
        size_t total_downloads = 0;
        size_t total_likes = 0;
        double average_rating = 0.0;
        std::map<std::string, size_t> downloads_by_format;
        std::map<std::string, size_t> views_by_country;
        std::map<std::string, double> ratings_distribution;
        std::chrono::system_clock::time_point period_start;
        std::chrono::system_clock::time_point period_end;
    };

    ModelAnalytics get_model_analytics(const std::string& model_id,
                                       const std::chrono::system_clock::time_point& start_time,
                                       const std::chrono::system_clock::time_point& end_time);

    // Recommendation engine
    std::vector<ModelMetadata> get_personalized_recommendations(const std::string& user_id);
    std::vector<ModelMetadata> get_collaborative_recommendations(const std::string& user_id);
    std::vector<ModelMetadata> get_content_based_recommendations(const std::string& model_id);

    // Moderation and reporting
    bool report_model(const std::string& model_id, const std::string& reason, const std::string& description);
    bool report_review(const std::string& review_id, const std::string& reason, const std::string& description);
    std::vector<std::map<std::string, std::string>> get_pending_reports();

    // Callback system
    using ModelUpdateCallback = std::function<void(const ModelMetadata&)>;
    using ReviewCallback = std::function<void(const ModelReview&)>;
    using SearchCallback = std::function<void(const std::vector<ModelSearchResult>&)>;

    void set_model_update_callback(const ModelUpdateCallback& callback);
    void set_review_callback(const ReviewCallback& callback);
    void set_search_callback(const SearchCallback& callback);

private:
    ModelLibraryConfig config_;
    std::atomic<bool> initialized_{false};

    // Core components
    std::unique_ptr<ModelSearchEngine> search_engine_;
    std::unique_ptr<ModelAnalyzer> model_analyzer_;
    std::unique_ptr<ModelRenderer> model_renderer_;
    std::unique_ptr<CommunityManager> community_manager_;

    // Data storage
    std::unordered_map<std::string, ModelMetadata> models_;
    std::unordered_map<std::string, ModelVersion> model_versions_;
    std::unordered_map<std::string, ModelCollection> collections_;
    std::unordered_map<std::string, ModelReview> reviews_;

    // Search index
    std::unordered_map<std::string, std::vector<std::string>> category_index_;
    std::unordered_map<std::string, std::vector<std::string>> tag_index_;
    std::unordered_map<std::string, double> model_quality_scores_;

    // User interactions
    std::unordered_map<std::string, std::unordered_set<std::string>> user_likes_;
    std::unordered_map<std::string, std::unordered_set<std::string>> user_follows_;
    std::unordered_map<std::string, std::vector<std::string>> user_download_history_;

    // Callbacks
    ModelUpdateCallback model_update_callback_;
    ReviewCallback review_callback_;
    SearchCallback search_callback_;

    // Thread management
    std::thread analysis_queue_thread_;
    std::thread recommendation_engine_thread_;
    std::thread analytics_processor_thread_;
    std::atomic<bool> running_{false};

    // Synchronization
    mutable std::mutex models_mutex_;
    mutable std::mutex versions_mutex_;
    mutable std::mutex collections_mutex_;
    mutable std::mutex reviews_mutex_;
    mutable std::mutex index_mutex_;
    mutable std::mutex user_interactions_mutex_;

    // Private methods
    void start_background_threads();
    void stop_background_threads();
    void analysis_queue_worker();
    void recommendation_engine_worker();
    void analytics_processor_worker();

    // Search and indexing
    void update_search_index(const std::string& model_id, const ModelMetadata& metadata);
    void remove_from_search_index(const std::string& model_id);
    std::vector<std::string> extract_search_terms(const std::string& text);
    double calculate_relevance_score(const ModelMetadata& model, const ModelSearchQuery& query);

    // Model analysis
    ModelAnalysisResult analyze_model_file(const std::string& file_path);
    bool validate_model_integrity(const std::string& model_id);
    std::vector<std::string> extract_model_tags(const std::string& file_path);

    // Recommendation engine
    void update_user_preferences(const std::string& user_id, const std::string& model_id, const std::string& action);
    std::vector<ModelMetadata> generate_content_based_recommendations(const std::string& model_id);
    std::vector<ModelMetadata> generate_collaborative_recommendations(const std::string& user_id);

    // Community features
    void update_model_metrics(const std::string& model_id, const std::string& metric_type, double value);
    bool check_content_compliance(const ModelMetadata& model);
    void notify_model_subscribers(const std::string& model_id, const std::string& event_type);

    // License handling
    std::string generate_license_attribution(const ModelMetadata& model);
    bool validate_license_requirements(const ModelMetadata& model, const std::string& usage_context);

    // Validation
    bool validate_model_metadata(const ModelMetadata& metadata);
    bool validate_model_file(const std::string& file_path);
    bool validate_review_content(const ModelReview& review);
};

/**
 * @brief Model Search Engine with AI capabilities
 */
class ModelSearchEngine {
public:
    explicit ModelSearchEngine(const ModelLibraryConfig& config);
    ~ModelSearchEngine();

    bool initialize();
    bool shutdown();

    std::vector<ModelSearchResult> search(const ModelSearchQuery& query,
                                          const std::unordered_map<std::string, ModelMetadata>& models);
    void index_model(const std::string& model_id, const ModelMetadata& metadata);
    void remove_from_index(const std::string& model_id);

private:
    ModelLibraryConfig config_;
    std::unordered_map<std::string, std::vector<std::string>> search_index_;
    std::unordered_map<std::string, double> tf_idf_scores_;
    mutable std::mutex index_mutex_;

    std::vector<std::string> tokenize_text(const std::string& text);
    std::vector<std::string> expand_query_terms(const std::string& query);
    double calculate_tf_idf_score(const std::string& term, const std::string& model_id);
};

} // namespace Cloud
} // namespace TurboSnail