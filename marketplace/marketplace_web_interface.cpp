/**
 * @file marketplace_web_interface.cpp
 * @brief Implementation of marketplace web interface
 */

#include "marketplace_web_interface.hpp"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <random>
#include <chrono>
#include <ctime>
#include <cpprest/http_listener.h>
#include <cpprest/json.h>
#include <cpprest/uri.h>
#include <cpprest/filestream.h>

using namespace web;
using namespace web::http;
using namespace web::http::experimental::listener;

namespace turbo_snail {
namespace marketplace {

MarketplaceWebInterface& MarketplaceWebInterface::getInstance() {
    static MarketplaceWebInterface instance;
    return instance;
}

MarketplaceWebInterface::MarketplaceWebInterface() {
    // Set default paths
    m_upload_directory = "marketplace/uploads";
    m_database_path = "marketplace/marketplace.db";
}

MarketplaceWebInterface::~MarketplaceWebInterface() {
    shutdown();
}

bool MarketplaceWebInterface::initialize(int port) {
    std::lock_guard<std::mutex> lock(m_mutex);

    if (m_running) {
        return true;
    }

    m_port = port;

    // Create directories
    try {
        std::filesystem::create_directories(m_upload_directory);
        std::filesystem::create_directories(m_database_path.parent_path());
    } catch (const std::exception& e) {
        return false;
    }

    // Load database
    if (!loadDatabase()) {
        if (!createTables()) {
            return false;
        }
    }

    // Start server
    if (!startServer()) {
        return false;
    }

    m_running = true;
    return true;
}

void MarketplaceWebInterface::shutdown() {
    std::lock_guard<std::mutex> lock(m_mutex);

    if (!m_running) {
        return;
    }

    stopServer();
    saveDatabase();
    m_running = false;
}

bool MarketplaceWebInterface::isRunning() const {
    return m_running;
}

bool MarketplaceWebInterface::startServer() {
    try {
        uri_builder builder;
        builder.set_scheme(m_enable_https ? L"https" : L"http");
        builder.set_host(L"localhost");
        builder.set_port(m_port);
        builder.set_path(L"/api");

        auto listener = http_listener(builder.to_uri());

        listener.support(methods::GET, [this](http_request request) {
            handleHttpRequest(request, methods::GET);
        });

        listener.support(methods::POST, [this](http_request request) {
            handleHttpRequest(request, methods::POST);
        });

        listener.support(methods::PUT, [this](http_request request) {
            handleHttpRequest(request, methods::PUT);
        });

        listener.support(methods::DEL, [this](http_request request) {
            handleHttpRequest(request, methods::DEL);
        });

        listener.open().wait();
        return true;
    } catch (const std::exception& e) {
        return false;
    }
}

void MarketplaceWebInterface::stopServer() {
    // Stop server implementation
}

void MarketplaceWebInterface::handleHttpRequest(http_request request, http_method method) {
    std::string path = request.relative_uri().path();
    std::string method_str = method;

    // Extract query parameters
    auto query = request.relative_uri().query();
    std::unordered_map<std::string, std::string> params;
    if (!query.empty()) {
        std::vector<std::string> param_pairs;
        std::stringstream ss(query);
        std::string pair;

        while (std::getline(ss, pair, '&')) {
            size_t eq_pos = pair.find('=');
            if (eq_pos != std::string::npos) {
                std::string key = pair.substr(0, eq_pos);
                std::string value = pair.substr(eq_pos + 1);
                params[key] = value;
            }
        }
    }

    // Read request body
    std::string body;
    if (method == methods::POST || method == methods::PUT) {
        request.extract_string().then([&body](utility::string_t b) {
            body = utility::conversions::to_utf8string(b);
        }).wait();
    }

    std::string response;
    handleRequest(method_str, path, {}, body, response);

    // Send response
    http_response response_code(status_codes::OK);
    response_code.set_body(utility::conversions::to_string_t(response));
    response_code.headers().add(L"Content-Type", L"application/json");
    request.reply(response_code);
}

void MarketplaceWebInterface::handleRequest(const std::string& method, const std::string& path,
                                         const std::unordered_map<std::string, std::string>& headers,
                                         const std::string& body, std::string& response) {
    if (path == "/api/plugins") {
        if (method == "GET") {
            handleGetPlugins(headers, response);
        } else if (method == "POST") {
            handlePostPlugin(headers, body, response);
        }
    } else if (path.find("/api/plugins/") == 0) {
        std::string plugin_id = path.substr(13); // Remove "/api/plugins/"
        if (method == "GET") {
            handleGetPlugin(headers, response);
        } else if (method == "PUT") {
            handlePutPlugin(headers, body, response);
        } else if (method == "DELETE") {
            handleDeletePlugin(headers, response);
        }
    } else if (path == "/api/plugins/search") {
        if (method == "GET") {
            handleSearch(headers, response);
        }
    } else if (path.find("/api/plugins/") == 0 && path.find("/download") != std::string::npos) {
        handleDownloadPlugin(headers, response);
    } else if (path.find("/api/reviews") != std::string::npos) {
        handleReviews(headers, response);
    } else if (path.find("/api/developers") != std::string::npos) {
        handleDeveloper(headers, response);
    } else if (path == "/api/stats") {
        handleStats(headers, response);
    } else {
        response = jsonResponse(false, "Endpoint not found", "");
    }
}

void MarketplaceWebInterface::handleGetPlugins(const std::unordered_map<std::string, std::string>& params, std::string& response) {
    std::lock_guard<std::mutex> lock(m_mutex);

    SearchParams search_params;
    search_params.page = std::stoi(params.count("page") ? params.at("page") : "1");
    search_params.per_page = std::stoi(params.count("per_page") ? params.at("per_page") : "20");

    if (params.count("category")) search_params.category = params.at("category");
    if (params.count("author")) search_params.author = params.at("author");
    if (params.count("sort_by")) search_params.sort_by = params.at("sort_by");
    if (params.count("sort_order")) search_params.sort_order = params.at("sort_order");

    SearchResult result = searchPlugins(search_params);

    json::value json_result;
    json_result[U("success")] = json::value::boolean(true);
    json_result[U("data")] = json::value::object();

    json::value plugins_array = json::value::array();
    for (const auto& plugin : result.plugins) {
        json::value plugin_obj;
        plugin_obj[U("id")] = json::value::string(utility::conversions::to_string_t(plugin.id));
        plugin_obj[U("name")] = json::value::string(utility::conversions::to_string_t(plugin.name));
        plugin_obj[U("description")] = json::value::string(utility::conversions::to_string_t(plugin.description));
        plugin_obj[U("author")] = json::value::string(utility::conversions::to_string_t(plugin.author));
        plugin_obj[U("version")] = json::value::string(utility::conversions::to_string_t(plugin.version));
        plugin_obj[U("category")] = json::value::string(utility::conversions::to_string_t(plugin.category));
        plugin_obj[U("price")] = json::value::number(plugin.price);
        plugin_obj[U("rating")] = json::value::number(plugin.rating);
        plugin_obj[U("download_count")] = json::value::number(plugin.download_count);
        plugin_obj[U("thumbnail_url")] = json::value::string(utility::conversions::to_string_t(plugin.thumbnail_url));

        json::value tags_array = json::value::array();
        for (size_t i = 0; i < plugin.tags.size(); ++i) {
            tags_array[i] = json::value::string(utility::conversions::to_string_t(plugin.tags[i]));
        }
        plugin_obj[U("tags")] = tags_array;

        plugins_array[plugins_array.size()] = plugin_obj;
    }

    json_result[U("data")][U("plugins")] = plugins_array;
    json_result[U("data")][U("total_results")] = json::value::number(result.total_results);
    json_result[U("data")][U("page")] = json::value::number(result.page);
    json_result[U("data")][U("per_page")] = json::value::number(result.per_page);
    json_result[U("data")][U("total_pages")] = json::value::number(result.total_pages);

    response = utility::conversions::to_utf8string(json_result.serialize());
}

void MarketplaceWebInterface::handleGetPlugin(const std::unordered_map<std::string, std::string>& params, std::string& response) {
    std::lock_guard<std::mutex> lock(m_mutex);

    if (!params.count("id")) {
        response = jsonResponse(false, "Plugin ID required", "");
        return;
    }

    std::string plugin_id = params.at("id");
    auto it = m_plugins.find(plugin_id);

    if (it == m_plugins.end()) {
        response = jsonResponse(false, "Plugin not found", "");
        return;
    }

    const auto& plugin = it->second;
    json::value plugin_obj;
    plugin_obj[U("id")] = json::value::string(utility::conversions::to_string_t(plugin.id));
    plugin_obj[U("name")] = json::value::string(utility::conversions::to_string_t(plugin.name));
    plugin_obj[U("description")] = json::value::string(utility::conversions::to_string_t(plugin.description));
    plugin_obj[U("author")] = json::value::string(utility::conversions::to_string_t(plugin.author));
    plugin_obj[U("version")] = json::value::string(utility::conversions::to_string_t(plugin.version));
    plugin_obj[U("category")] = json::value::string(utility::conversions::to_string_t(plugin.category));
    plugin_obj[U("price")] = json::value::number(plugin.price);
    plugin_obj[U("rating")] = json::value::number(plugin.rating);
    plugin_obj[U("download_count")] = json::value::number(plugin.download_count);
    plugin_obj[U("thumbnail_url")] = json::value::string(utility::conversions::to_string_t(plugin.thumbnail_url));
    plugin_obj[U("created_at")] = json::value::string(utility::conversions::to_string_t(plugin.created_at));
    plugin_obj[U("updated_at")] = json::value::string(utility::conversions::to_string_t(plugin.updated_at));
    plugin_obj[U("is_featured")] = json::value::boolean(plugin.is_featured);
    plugin_obj[U("is_premium")] = json::value::boolean(plugin.is_premium);
    plugin_obj[U("license_type")] = json::value::string(utility::conversions::to_string_t(plugin.license_type));
    plugin_obj[U("file_size")] = json::value::number(plugin.file_size);
    plugin_obj[U("checksum")] = json::value::string(utility::conversions::to_string_t(plugin.checksum));

    json::value tags_array = json::value::array();
    for (size_t i = 0; i < plugin.tags.size(); ++i) {
        tags_array[i] = json::value::string(utility::conversions::to_string_t(plugin.tags[i]));
    }
    plugin_obj[U("tags")] = tags_array;

    response = utility::conversions::to_utf8string(json_obj.serialize());
}

void MarketplaceWebInterface::handlePostPlugin(const std::unordered_map<std::string, std::string>& params,
                                              const std::string& body, std::string& response) {
    // Implementation for plugin publishing
    response = jsonResponse(false, "Not implemented", "");
}

void MarketplaceWebInterface::handlePutPlugin(const std::unordered_map<std::string, std::string>& params,
                                             const std::string& body, std::string& response) {
    // Implementation for plugin updating
    response = jsonResponse(false, "Not implemented", "");
}

void MarketplaceWebInterface::handleDeletePlugin(const std::unordered_map<std::string, std::string>& params, std::string& response) {
    // Implementation for plugin deletion
    response = jsonResponse(false, "Not implemented", "");
}

void MarketplaceWebInterface::handleDownloadPlugin(const std::unordered_map<std::string, std::string>& params, std::string& response) {
    // Implementation for plugin downloading
    response = jsonResponse(false, "Not implemented", "");
}

void MarketplaceWebInterface::handleSearch(const std::unordered_map<std::string, std::string>& params, std::string& response) {
    std::lock_guard<std::mutex> lock(m_mutex);

    SearchParams search_params;
    if (params.count("q")) search_params.query = params.at("q");
    if (params.count("category")) search_params.category = params.at("category");
    if (params.count("author")) search_params.author = params.at("author");
    if (params.count("min_price")) search_params.min_price = std::stod(params.at("min_price"));
    if (params.count("max_price")) search_params.max_price = std::stod(params.at("max_price"));
    if (params.count("min_rating")) search_params.min_rating = std::stod(params.at("min_rating"));
    if (params.count("sort_by")) search_params.sort_by = params.at("sort_by");
    if (params.count("sort_order")) search_params.sort_order = params.at("sort_order");
    if (params.count("page")) search_params.page = std::stoi(params.at("page"));
    if (params.count("per_page")) search_params.per_page = std::stoi(params.at("per_page"));

    SearchResult result = searchPlugins(search_params);

    json::value json_result;
    json_result[U("success")] = json::value::boolean(true);
    json_result[U("data")] = json::value::object();

    json::value plugins_array = json::value::array();
    for (const auto& plugin : result.plugins) {
        json::value plugin_obj;
        plugin_obj[U("id")] = json::value::string(utility::conversions::to_string_t(plugin.id));
        plugin_obj[U("name")] = json::value::string(utility::conversions::to_string_t(plugin.name));
        plugin_obj[U("description")] = json::value::string(utility::conversions::to_string_t(plugin.description));
        plugin_obj[U("author")] = json::value::string(utility::conversions::to_string_t(plugin.author));
        plugin_obj[U("version")] = json::value::string(utility::conversions::to_string_t(plugin.version));
        plugin_obj[U("category")] = json::value::string(utility::conversions::to_string_t(plugin.category));
        plugin_obj[U("price")] = json::value::number(plugin.price);
        plugin_obj[U("rating")] = json::value::number(plugin.rating);
        plugin_obj[U("download_count")] = json::value::number(plugin.download_count);
        plugin_obj[U("thumbnail_url")] = json::value::string(utility::conversions::to_string_t(plugin.thumbnail_url));

        plugins_array[plugins_array.size()] = plugin_obj;
    }

    json_result[U("data")][U("plugins")] = plugins_array;
    json_result[U("data")][U("total_results")] = json::value::number(result.total_results);
    json_result[U("data")][U("page")] = json::value::number(result.page);
    json_result[U("data")][U("per_page")] = json::value::number(result.per_page);
    json_result[U("data")][U("total_pages")] = json::value::number(result.total_pages);

    response = utility::conversions::to_utf8string(json_result.serialize());
}

void MarketplaceWebInterface::handleReviews(const std::unordered_map<std::string, std::string>& params, std::string& response) {
    response = jsonResponse(false, "Not implemented", "");
}

void MarketplaceWebInterface::handleDeveloper(const std::unordered_map<std::string, std::string>& params, std::string& response) {
    response = jsonResponse(false, "Not implemented", "");
}

void MarketplaceWebInterface::handleStats(const std::unordered_map<std::string, std::string>& params, std::string& response) {
    std::lock_guard<std::mutex> lock(m_mutex);

    MarketplaceStats stats = getMarketplaceStats();

    json::value json_result;
    json_result[U("success")] = json::value::boolean(true);
    json_result[U("data")] = json::value::object();

    json_result[U("data")][U("total_plugins")] = json::value::number(stats.total_plugins);
    json_result[U("data")][U("total_developers")] = json::value::number(stats.total_developers);
    json_result[U("data")][U("total_downloads")] = json::value::number(stats.total_downloads);
    json_result[U("data")][U("total_revenue")] = json::value::number(stats.total_revenue);

    response = utility::conversions::to_utf8string(json_result.serialize());
}

SearchResult MarketplaceWebInterface::searchPlugins(const SearchParams& params) {
    SearchResult result;
    std::vector<MarketplacePlugin> matching_plugins;

    {
        std::lock_guard<std::mutex> lock(m_mutex);

        // Filter plugins
        for (const auto& pair : m_plugins) {
            const auto& plugin = pair.second;

            // Apply filters
            if (!params.category.empty() && plugin.category != params.category) continue;
            if (!params.author.empty() && plugin.author != params.author) continue;
            if (params.min_price > 0 && plugin.price < params.min_price) continue;
            if (params.max_price >= 0 && plugin.price > params.max_price) continue;
            if (params.min_rating > 0 && plugin.rating < params.min_rating) continue;
            if (params.featured_only && !plugin.is_featured) continue;
            if (params.premium_only && !plugin.is_premium) continue;
            if (params.free_only && plugin.price > 0) continue;

            // Search in name and description
            if (!params.query.empty()) {
                std::string query_lower = params.query;
                std::transform(query_lower.begin(), query_lower.end(), query_lower.begin(), ::tolower);

                std::string name_lower = plugin.name;
                std::transform(name_lower.begin(), name_lower.end(), name_lower.begin(), ::tolower);

                std::string desc_lower = plugin.description;
                std::transform(desc_lower.begin(), desc_lower.end(), desc_lower.begin(), ::tolower);

                if (name_lower.find(query_lower) == std::string::npos &&
                    desc_lower.find(query_lower) == std::string::npos) {
                    continue;
                }
            }

            matching_plugins.push_back(plugin);
        }
    }

    // Sort results
    if (params.sort_by == "rating") {
        std::sort(matching_plugins.begin(), matching_plugins.end(),
                 [params](const MarketplacePlugin& a, const MarketplacePlugin& b) {
                     return params.sort_order == "desc" ? a.rating > b.rating : a.rating < b.rating;
                 });
    } else if (params.sort_by == "downloads") {
        std::sort(matching_plugins.begin(), matching_plugins.end(),
                 [params](const MarketplacePlugin& a, const MarketplacePlugin& b) {
                     return params.sort_order == "desc" ? a.download_count > b.download_count : a.download_count < b.download_count;
                 });
    } else if (params.sort_by == "price") {
        std::sort(matching_plugins.begin(), matching_plugins.end(),
                 [params](const MarketplacePlugin& a, const MarketplacePlugin& b) {
                     return params.sort_order == "desc" ? a.price > b.price : a.price < b.price;
                 });
    } else if (params.sort_by == "date") {
        std::sort(matching_plugins.begin(), matching_plugins.end(),
                 [params](const MarketplacePlugin& a, const MarketplacePlugin& b) {
                     return params.sort_order == "desc" ? a.created_at > b.created_at : a.created_at < b.created_at;
                 });
    }

    // Paginate
    int start = (params.page - 1) * params.per_page;
    int end = std::min(start + params.per_page, (int)matching_plugins.size());

    if (start < (int)matching_plugins.size()) {
        result.plugins.assign(matching_plugins.begin() + start, matching_plugins.begin() + end);
    }

    result.total_results = matching_plugins.size();
    result.page = params.page;
    result.per_page = params.per_page;
    result.total_pages = (matching_plugins.size() + params.per_page - 1) / params.per_page;

    return result;
}

MarketplaceStats MarketplaceWebInterface::getMarketplaceStats() {
    std::lock_guard<std::mutex> lock(m_mutex);

    MarketplaceStats stats;
    stats.total_plugins = m_plugins.size();
    stats.total_developers = m_developers.size();

    // Calculate totals
    int total_downloads = 0;
    double total_revenue = 0.0;
    std::unordered_map<std::string, int> category_counts;
    std::unordered_map<std::string, int> developer_counts;

    for (const auto& pair : m_plugins) {
        const auto& plugin = pair.second;
        total_downloads += plugin.download_count;
        total_revenue += plugin.price * plugin.download_count;
        category_counts[plugin.category]++;
        developer_counts[plugin.author]++;
    }

    stats.total_downloads = total_downloads;
    stats.total_revenue = total_revenue;

    // Get top categories
    for (const auto& pair : category_counts) {
        stats.top_categories.emplace_back(pair.first, pair.second);
    }
    std::sort(stats.top_categories.begin(), stats.top_categories.end(),
             [](const auto& a, const auto& b) { return a.second > b.second; });

    // Get top developers
    for (const auto& pair : developer_counts) {
        stats.top_developers.emplace_back(pair.first, pair.second);
    }
    std::sort(stats.top_developers.begin(), stats.top_developers.end(),
             [](const auto& a, const auto& b) { return a.second > b.second; });

    return stats;
}

std::vector<MarketplacePlugin> MarketplaceWebInterface::getFeaturedPlugins() {
    std::vector<MarketplacePlugin> featured;

    std::lock_guard<std::mutex> lock(m_mutex);
    for (const auto& pair : m_plugins) {
        if (pair.second.is_featured) {
            featured.push_back(pair.second);
        }
    }

    return featured;
}

std::vector<MarketplacePlugin> MarketplaceWebInterface::getTrendingPlugins() {
    // Simple trending algorithm - plugins with high downloads and rating
    std::vector<MarketplacePlugin> trending;

    std::lock_guard<std::mutex> lock(m_mutex);
    for (const auto& pair : m_plugins) {
        const auto& plugin = pair.second;
        if (plugin.download_count > 100 && plugin.rating >= 4.0) {
            trending.push_back(plugin);
        }
    }

    // Sort by trending score (downloads * rating)
    std::sort(trending.begin(), trending.end(),
             [](const MarketplacePlugin& a, const MarketplacePlugin& b) {
                 return (a.download_count * a.rating) > (b.download_count * b.rating);
             });

    return trending;
}

std::vector<MarketplacePlugin> MarketplaceWebInterface::getNewPlugins(int limit) {
    std::vector<MarketplacePlugin> new_plugins;

    std::lock_guard<std::mutex> lock(m_mutex);
    for (const auto& pair : m_plugins) {
        new_plugins.push_back(pair.second);
    }

    // Sort by creation date
    std::sort(new_plugins.begin(), new_plugins.end(),
             [](const MarketplacePlugin& a, const MarketplacePlugin& b) {
                 return a.created_at > b.created_at;
             });

    if (limit > 0 && new_plugins.size() > (size_t)limit) {
        new_plugins.resize(limit);
    }

    return new_plugins;
}

std::vector<MarketplacePlugin> MarketplaceWebInterface::getPluginsByCategory(const std::string& category) {
    std::vector<MarketplacePlugin> category_plugins;

    std::lock_guard<std::mutex> lock(m_mutex);
    for (const auto& pair : m_plugins) {
        if (pair.second.category == category) {
            category_plugins.push_back(pair.second);
        }
    }

    return category_plugins;
}

std::vector<MarketplacePlugin> MarketplaceWebInterface::getPluginsByAuthor(const std::string& author_id) {
    std::vector<MarketplacePlugin> author_plugins;

    std::lock_guard<std::mutex> lock(m_mutex);
    for (const auto& pair : m_plugins) {
        if (pair.second.author == author_id) {
            author_plugins.push_back(pair.second);
        }
    }

    return author_plugins;
}

std::string MarketplaceWebInterface::generatePluginId() {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<> dis(0, 15);
    static const char* hex_chars = "0123456789abcdef";

    std::string id = "plugin_";
    for (int i = 0; i < 16; ++i) {
        id += hex_chars[dis(gen)];
    }
    return id;
}

std::string MarketplaceWebInterface::generateReviewId() {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<> dis(0, 15);
    static const char* hex_chars = "0123456789abcdef";

    std::string id = "review_";
    for (int i = 0; i < 16; ++i) {
        id += hex_chars[dis(gen)];
    }
    return id;
}

std::string MarketplaceWebInterface::generateDeveloperId() {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<> dis(0, 15);
    static const char* hex_chars = "0123456789abcdef";

    std::string id = "dev_";
    for (int i = 0; i < 16; ++i) {
        id += hex_chars[dis(gen)];
    }
    return id;
}

bool MarketplaceWebInterface::loadDatabase() {
    std::lock_guard<std::mutex> lock(m_database_mutex);

    try {
        std::ifstream file(m_database_path);
        if (!file.is_open()) {
            return false;
        }

        // Load database (simplified - in production use SQLite or similar)
        // For now, we'll create some sample data
        createSampleData();
        return true;
    } catch (const std::exception& e) {
        return false;
    }
}

bool MarketplaceWebInterface::saveDatabase() {
    std::lock_guard<std::mutex> lock(m_database_mutex);

    try {
        // Save database (simplified)
        return true;
    } catch (const std::exception& e) {
        return false;
    }
}

bool MarketplaceWebInterface::createTables() {
    // Create database tables (simplified)
    return true;
}

void MarketplaceWebInterface::createSampleData() {
    // Create sample plugins
    MarketplacePlugin plugin1;
    plugin1.id = "plugin_001";
    plugin1.name = "Advanced Mesh Repair";
    plugin1.description = "Advanced mesh repair and optimization tools for 3D models";
    plugin1.author = "dev_001";
    plugin1.version = "1.0.0";
    plugin1.category = "Tools";
    plugin1.price = 9.99;
    plugin1.currency = "USD";
    plugin1.download_count = 1250;
    plugin1.rating = 4.5;
    plugin1.review_count = 45;
    plugin1.thumbnail_url = "/thumbnails/plugin_001.jpg";
    plugin1.download_url = "/downloads/plugin_001.zip";
    plugin1.tags = {"mesh", "repair", "optimization", "3d"};
    plugin1.created_at = "2024-01-15T10:30:00Z";
    plugin1.updated_at = "2024-01-20T15:45:00Z";
    plugin1.is_featured = true;
    plugin1.is_premium = true;
    plugin1.license_type = "Commercial";
    plugin1.compatible_versions = {"1.0.0", "1.1.0", "1.2.0"};
    plugin1.file_size = 2048576; // 2MB
    plugin1.checksum = "sha256:abc123...";

    m_plugins[plugin1.id] = plugin1;

    MarketplacePlugin plugin2;
    plugin2.id = "plugin_002";
    plugin2.name = "STL Optimizer Pro";
    plugin2.description = "Professional STL file optimization and compression";
    plugin2.author = "dev_002";
    plugin2.version = "2.1.0";
    plugin2.category = "File Format";
    plugin2.price = 0.0; // Free
    plugin2.currency = "USD";
    plugin2.download_count = 3200;
    plugin2.rating = 4.2;
    plugin2.review_count = 78;
    plugin2.thumbnail_url = "/thumbnails/plugin_002.jpg";
    plugin2.download_url = "/downloads/plugin_002.zip";
    plugin2.tags = {"stl", "optimization", "compression", "free"};
    plugin2.created_at = "2024-02-01T09:15:00Z";
    plugin2.updated_at = "2024-02-10T14:20:00Z";
    plugin2.is_featured = false;
    plugin2.is_premium = false;
    plugin2.license_type = "MIT";
    plugin2.compatible_versions = {"1.0.0", "1.1.0", "1.2.0", "1.3.0"};
    plugin2.file_size = 1024000; // 1MB
    plugin2.checksum = "sha256:def456...";

    m_plugins[plugin2.id] = plugin2;

    // Create sample developers
    DeveloperInfo dev1;
    dev1.id = "dev_001";
    dev1.name = "MeshMaster Studio";
    dev1.email = "contact@meshmaster.com";
    dev1.company = "MeshMaster Studio";
    dev1.website = "https://meshmaster.com";
    dev1.description = "Specialized in 3D mesh processing and optimization tools";
    dev1.avatar_url = "/avatars/dev_001.jpg";
    dev1.joined_date = "2023-10-01T00:00:00Z";
    dev1.plugin_count = 3;
    dev1.total_revenue = 12500.0;
    dev1.is_verified = true;
    dev1.is_partner = true;

    m_developers[dev1.id] = dev1;

    DeveloperInfo dev2;
    dev2.id = "dev_002";
    dev2.name = "FileFormat Experts";
    dev2.email = "info@fileformat.experts";
    dev2.company = "FileFormat Experts";
    dev2.website = "https://fileformat.experts";
    dev2.description = "Open-source file format utilities and converters";
    dev2.avatar_url = "/avatars/dev_002.jpg";
    dev2.joined_date = "2023-11-15T00:00:00Z";
    dev2.plugin_count = 5;
    dev2.total_revenue = 0.0;
    dev2.is_verified = true;
    dev2.is_partner = false;

    m_developers[dev2.id] = dev2;
}

std::string MarketplaceWebInterface::jsonResponse(bool success, const std::string& message, const std::string& data) {
    json::value response;
    response[U("success")] = json::value::boolean(success);
    response[U("message")] = json::value::string(utility::conversions::to_string_t(message));

    if (!data.empty()) {
        response[U("data")] = json::value::parse(utility::conversions::to_string_t(data));
    }

    return utility::conversions::to_utf8string(response.serialize());
}

} // namespace marketplace
} // namespace turbo_snail