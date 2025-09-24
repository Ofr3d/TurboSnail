/**
 * @file marketplace_web_interface.hpp
 * @brief Web interface for TurboSnail plugin marketplace
 *
 * This file implements the web interface for the plugin marketplace,
 * providing RESTful APIs for plugin browsing, downloading, and management.
 */

#ifndef TURBOSNAIL_MARKETPLACE_WEB_INTERFACE_HPP
#define TURBOSNAIL_MARKETPLACE_WEB_INTERFACE_HPP

#include <string>
#include <vector>
#include <memory>
#include <unordered_map>
#include <functional>
#include <thread>
#include <mutex>
#include <filesystem>

namespace turbo_snail {
namespace marketplace {

/**
 * @brief Plugin listing information for marketplace
 */
struct MarketplacePlugin {
    std::string id;
    std::string name;
    std::string description;
    std::string author;
    std::string version;
    std::string category;
    double price;
    std::string currency;
    int download_count;
    double rating;
    int review_count;
    std::string thumbnail_url;
    std::string download_url;
    std::vector<std::string> tags;
    std::vector<std::string> screenshots;
    std::string created_at;
    std::string updated_at;
    bool is_featured;
    bool is_premium;
    std::string license_type;
    std::vector<std::string> compatible_versions;
    size_t file_size;
    std::string checksum;
};

/**
 * @brief Plugin review and rating
 */
struct PluginReview {
    std::string id;
    std::string plugin_id;
    std::string user_id;
    std::string username;
    int rating;
    std::string title;
    std::string comment;
    std::string created_at;
    bool is_verified_purchase;
};

/**
 * @brief Developer information
 */
struct DeveloperInfo {
    std::string id;
    std::string name;
    std::string email;
    std::string company;
    std::string website;
    std::string description;
    std::string avatar_url;
    std::string joined_date;
    int plugin_count;
    double total_revenue;
    bool is_verified;
    bool is_partner;
};

/**
 * @brief Marketplace statistics
 */
struct MarketplaceStats {
    int total_plugins;
    int total_developers;
    int total_downloads;
    double total_revenue;
    std::vector<std::pair<std::string, int>> top_categories;
    std::vector<std::pair<std::string, int>> top_developers;
    std::vector<MarketplacePlugin> trending_plugins;
    std::vector<MarketplacePlugin> new_plugins;
};

/**
 * @brief Search and filter parameters
 */
struct SearchParams {
    std::string query;
    std::string category;
    std::string author;
    double min_price = 0.0;
    double max_price = -1.0;
    double min_rating = 0.0;
    std::vector<std::string> tags;
    std::string sort_by = "relevance"; // relevance, rating, downloads, price, date
    std::string sort_order = "desc";   // asc, desc
    int page = 1;
    int per_page = 20;
    bool featured_only = false;
    bool premium_only = false;
    bool free_only = false;
};

/**
 * @brief Search results
 */
struct SearchResult {
    std::vector<MarketplacePlugin> plugins;
    int total_results;
    int page;
    int per_page;
    int total_pages;
    std::unordered_map<std::string, int> facet_counts;
};

/**
 * @brief Web interface for plugin marketplace
 */
class MarketplaceWebInterface {
public:
    static MarketplaceWebInterface& getInstance();

    // Interface lifecycle
    bool initialize(int port = 8080);
    void shutdown();
    bool isRunning() const;

    // Plugin operations
    bool publishPlugin(const MarketplacePlugin& plugin, const std::string& plugin_file_path);
    bool updatePlugin(const std::string& plugin_id, const MarketplacePlugin& updated_plugin);
    bool deletePlugin(const std::string& plugin_id);
    MarketplacePlugin getPlugin(const std::string& plugin_id);

    // Plugin discovery
    SearchResult searchPlugins(const SearchParams& params);
    std::vector<MarketplacePlugin> getFeaturedPlugins();
    std::vector<MarketplacePlugin> getTrendingPlugins();
    std::vector<MarketplacePlugin> getNewPlugins(int limit = 10);
    std::vector<MarketplacePlugin> getPluginsByCategory(const std::string& category);
    std::vector<MarketplacePlugin> getPluginsByAuthor(const std::string& author_id);

    // Plugin downloads
    std::string getPluginDownloadUrl(const std::string& plugin_id);
    std::vector<uint8_t> downloadPlugin(const std::string& plugin_id);
    bool incrementDownloadCount(const std::string& plugin_id);

    // Reviews and ratings
    bool addReview(const PluginReview& review);
    bool updateReview(const std::string& review_id, const PluginReview& updated_review);
    bool deleteReview(const std::string& review_id);
    std::vector<PluginReview> getPluginReviews(const std::string& plugin_id);
    double calculatePluginRating(const std::string& plugin_id);

    // Developer management
    bool registerDeveloper(const DeveloperInfo& developer);
    bool updateDeveloper(const std::string& developer_id, const DeveloperInfo& updated_info);
    DeveloperInfo getDeveloper(const std::string& developer_id);
    std::vector<MarketplacePlugin> getDeveloperPlugins(const std::string& developer_id);

    // Statistics and analytics
    MarketplaceStats getMarketplaceStats();
    std::unordered_map<std::string, int> getDownloadStats(const std::string& plugin_id);
    std::unordered_map<std::string, double> getRevenueStats(const std::string& developer_id);

    // Categories and tags
    std::vector<std::string> getCategories();
    std::vector<std::string> getTags();
    std::vector<std::string> getPopularTags(int limit = 50);

    // User management
    bool authenticateUser(const std::string& username, const std::string& password);
    bool registerUser(const std::string& username, const std::string& email, const std::string& password);
    std::string generateApiKey(const std::string& user_id);
    bool validateApiKey(const std::string& api_key);

    // Admin operations
    bool approvePlugin(const std::string& plugin_id);
    bool rejectPlugin(const std::string& plugin_id, const std::string& reason);
    bool featurePlugin(const std::string& plugin_id);
    bool unfeaturePlugin(const std::string& plugin_id);
    bool banDeveloper(const std::string& developer_id);
    bool unbanDeveloper(const std::string& developer_id);

    // Configuration
    void setUploadDirectory(const std::string& path);
    void setDatabasePath(const std::string& path);
    void setEnableHttps(bool enable);
    void setApiKeyRequired(bool required);

    // Event callbacks
    void setPluginPublishedCallback(std::function<void(const MarketplacePlugin&)> callback);
    void setPluginDownloadedCallback(std::function<void(const std::string&, const std::string&)> callback);
    void setReviewAddedCallback(std::function<void(const PluginReview&)> callback);

private:
    MarketplaceWebInterface();
    ~MarketplaceWebInterface();
    MarketplaceWebInterface(const MarketplaceWebInterface&) = delete;
    MarketplaceWebInterface& operator=(const MarketplaceWebInterface&) = delete;

    // Server management
    bool startServer();
    void stopServer();
    void handleRequest(const std::string& method, const std::string& path,
                      const std::unordered_map<std::string, std::string>& headers,
                      const std::string& body, std::string& response);

    // Route handlers
    void handleGetPlugins(const std::unordered_map<std::string, std::string>& params, std::string& response);
    void handleGetPlugin(const std::unordered_map<std::string, std::string>& params, std::string& response);
    void handlePostPlugin(const std::unordered_map<std::string, std::string>& params,
                         const std::string& body, std::string& response);
    void handlePutPlugin(const std::unordered_map<std::string, std::string>& params,
                        const std::string& body, std::string& response);
    void handleDeletePlugin(const std::unordered_map<std::string, std::string>& params, std::string& response);
    void handleDownloadPlugin(const std::unordered_map<std::string, std::string>& params, std::string& response);
    void handleSearch(const std::unordered_map<std::string, std::string>& params, std::string& response);
    void handleReviews(const std::unordered_map<std::string, std::string>& params, std::string& response);
    void handleDeveloper(const std::unordered_map<std::string, std::string>& params, std::string& response);
    void handleStats(const std::unordered_map<std::string, std::string>& params, std::string& response);

    // Utility functions
    std::string generatePluginId();
    std::string generateReviewId();
    std::string generateDeveloperId();
    bool validatePluginData(const MarketplacePlugin& plugin);
    bool validateReviewData(const PluginReview& review);
    bool validateDeveloperData(const DeveloperInfo& developer);
    std::string sanitizeString(const std::string& input);
    std::string escapeJson(const std::string& input);
    std::string jsonResponse(bool success, const std::string& message, const std::string& data = "");

    // File operations
    bool savePluginFile(const std::string& plugin_id, const std::vector<uint8_t>& file_data);
    std::vector<uint8_t> loadPluginFile(const std::string& plugin_id);
    bool deletePluginFile(const std::string& plugin_id);
    std::string calculateChecksum(const std::vector<uint8_t>& data);

    // Database operations (simplified - in production use a real database)
    bool loadDatabase();
    bool saveDatabase();
    bool createTables();

    // Threading
    std::unique_ptr<std::thread> m_server_thread;
    mutable std::mutex m_mutex;
    mutable std::mutex m_database_mutex;

    // Server state
    bool m_running = false;
    int m_port = 8080;
    bool m_enable_https = false;
    bool m_api_key_required = false;

    // Paths
    std::filesystem::path m_upload_directory;
    std::filesystem::path m_database_path;

    // Data storage
    std::unordered_map<std::string, MarketplacePlugin> m_plugins;
    std::unordered_map<std::string, PluginReview> m_reviews;
    std::unordered_map<std::string, DeveloperInfo> m_developers;
    std::unordered_map<std::string, std::string> m_users;
    std::unordered_map<std::string, std::string> m_api_keys;

    // Callbacks
    std::function<void(const MarketplacePlugin&)> m_plugin_published_callback;
    std::function<void(const std::string&, const std::string&)> m_plugin_downloaded_callback;
    std::function<void(const PluginReview&)> m_review_added_callback;

    // Constants
    static constexpr int MAX_PLUGIN_SIZE = 100 * 1024 * 1024; // 100MB
    static constexpr int MAX_REVIEW_LENGTH = 1000;
    static constexpr int MAX_PLUGINS_PER_PAGE = 100;
    static constexpr int DEFAULT_PLUGINS_PER_PAGE = 20;
};

} // namespace marketplace
} // namespace turbo_snail

#endif // TURBOSNAIL_MARKETPLACE_WEB_INTERFACE_HPP