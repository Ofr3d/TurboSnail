// TurboSnail Update Manager Implementation

#include "update_manager.hpp"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <mutex>
#include <thread>
#include <condition_variable>
#include <atomic>
#include <curl/curl.h>
#include <nlohmann/json.hpp>
#include <spdlog/spdlog.h>
#include <filesystem>

namespace TurboSnail {

using json = nlohmann::json;

struct UpdateManager::Impl {
    UpdateConfig config;
    UpdateCallback update_callback;
    ProgressCallback progress_callback;
    UpdateStats stats;

    std::mutex mutex;
    std::thread check_thread;
    std::thread download_thread;
    std::atomic<bool> running{false};
    std::atomic<bool> downloading{false};
    std::atomic<bool> cancel_download{false};

    std::string current_version;
    std::string downloaded_update_path;
    UpdateInfo latest_update;
    std::chrono::steady_clock::time_point last_check_time;

    // CURL handle
    CURL* curl_handle = nullptr;

    Impl() {
        // Initialize CURL
        curl_global_init(CURL_GLOBAL_DEFAULT);
        curl_handle = curl_easy_init();

        if (!curl_handle) {
            spdlog::error("Failed to initialize CURL");
        }

        LoadConfig();
        current_version = GetCurrentVersion();
    }

    ~Impl() {
        running = false;

        if (check_thread.joinable()) {
            check_thread.join();
        }

        if (download_thread.joinable()) {
            download_thread.join();
        }

        if (curl_handle) {
            curl_easy_cleanup(curl_handle);
        }

        curl_global_cleanup();
    }

    void LoadConfig() {
        try {
            std::ifstream config_file("update_config.json");
            if (config_file.is_open()) {
                json config_json;
                config_file >> config_json;

                config.update_server = config_json.value("update_server", config.update_server);
                config.update_channel = config_json.value("update_channel", config.update_channel);
                config.auto_check = config_json.value("auto_check", config.auto_check);
                config.auto_download = config_json.value("auto_download", config.auto_download);
                config.auto_install = config_json.value("auto_install", config.auto_install);
                config.beta_key = config_json.value("beta_key", config.beta_key);

                // Load stats
                if (config_json.contains("stats")) {
                    auto stats_json = config_json["stats"];
                    stats.total_checks = stats_json.value("total_checks", 0);
                    stats.successful_checks = stats_json.value("successful_checks", 0);
                    stats.failed_checks = stats_json.value("failed_checks", 0);
                    stats.total_downloads = stats_json.value("total_downloads", 0);
                    stats.failed_downloads = stats_json.value("failed_downloads", 0);
                    stats.total_bytes_downloaded = stats_json.value("total_bytes_downloaded", 0);
                    stats.last_check = stats_json.value("last_check", "");
                    stats.last_update = stats_json.value("last_update", "");
                }
            }
        } catch (const std::exception& e) {
            spdlog::warn("Failed to load update config: {}", e.what());
        }
    }

    void SaveConfig() {
        try {
            json config_json;
            config_json["update_server"] = config.update_server;
            config_json["update_channel"] = config.update_channel;
            config_json["auto_check"] = config.auto_check;
            config_json["auto_download"] = config.auto_download;
            config_json["auto_install"] = config.auto_install;
            config_json["beta_key"] = config.beta_key;

            // Save stats
            json stats_json;
            stats_json["total_checks"] = stats.total_checks;
            stats_json["successful_checks"] = stats.successful_checks;
            stats_json["failed_checks"] = stats.failed_checks;
            stats_json["total_downloads"] = stats.total_downloads;
            stats_json["failed_downloads"] = stats.failed_downloads;
            stats_json["total_bytes_downloaded"] = stats.total_bytes_downloaded;
            stats_json["last_check"] = stats.last_check;
            stats_json["last_update"] = stats.last_update;
            config_json["stats"] = stats_json;

            std::ofstream config_file("update_config.json");
            if (config_file.is_open()) {
                config_file << config_json.dump(2);
            }
        } catch (const std::exception& e) {
            spdlog::warn("Failed to save update config: {}", e.what());
        }
    }

    static size_t WriteCallback(void* contents, size_t size, size_t nmemb, std::string* userp) {
        userp->append((char*)contents, size * nmemb);
        return size * nmemb;
    }

    static size_t WriteFileCallback(void* contents, size_t size, size_t nmemb, FILE* userp) {
        return fwrite(contents, size, nmemb, userp);
    }

    static int ProgressCallback(void* clientp, curl_off_t dltotal, curl_off_t dlnow, curl_off_t ultotal, curl_off_t ulnow) {
        auto* callback = static_cast<ProgressCallback*>(clientp);
        if (callback && *callback && dltotal > 0) {
            double progress = static_cast<double>(dlnow) / static_cast<double>(dltotal);
            (*callback)(progress, "Downloading update...");
        }
        return 0;
    }

    bool HttpGet(const std::string& url, std::string& response) {
        if (!curl_handle) return false;

        curl_easy_reset(curl_handle);
        curl_easy_setopt(curl_handle, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl_handle, CURLOPT_WRITEFUNCTION, WriteCallback);
        curl_easy_setopt(curl_handle, CURLOPT_WRITEDATA, &response);
        curl_easy_setopt(curl_handle, CURLOPT_TIMEOUT, 30L);
        curl_easy_setopt(curl_handle, CURLOPT_FOLLOWLOCATION, 1L);
        curl_easy_setopt(curl_handle, CURLOPT_USERAGENT, "TurboSnail-Updater/1.0");

        CURLcode res = curl_easy_perform(curl_handle);

        if (res != CURLE_OK) {
            spdlog::error("HTTP GET failed: {}", curl_easy_strerror(res));
            return false;
        }

        long http_code = 0;
        curl_easy_getinfo(curl_handle, CURLINFO_RESPONSE_CODE, &http_code);

        return http_code == 200;
    }

    bool DownloadFile(const std::string& url, const std::string& path, ProgressCallback progress) {
        if (!curl_handle) return false;

        FILE* file = fopen(path.c_str(), "wb");
        if (!file) {
            spdlog::error("Failed to create file: {}", path);
            return false;
        }

        curl_easy_reset(curl_handle);
        curl_easy_setopt(curl_handle, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl_handle, CURLOPT_WRITEFUNCTION, WriteFileCallback);
        curl_easy_setopt(curl_handle, CURLOPT_WRITEDATA, file);
        curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
        curl_easy_setopt(curl_handle, CURLOPT_USERAGENT, "TurboSnail-Updater/1.0");

        if (progress) {
            curl_easy_setopt(curl_handle, CURLOPT_XFERINFOFUNCTION, ProgressCallback);
            curl_easy_setopt(curl_handle, CURLOPT_XFERINFODATA, &progress);
            curl_easy_setopt(curl_handle, CURLOPT_NOPROGRESS, 0L);
        }

        CURLcode res = curl_easy_perform(curl_handle);
        fclose(file);

        if (res != CURLE_OK) {
            spdlog::error("Download failed: {}", curl_easy_strerror(res));
            std::filesystem::remove(path);
            return false;
        }

        long http_code = 0;
        curl_easy_getinfo(curl_handle, CURLINFO_RESPONSE_CODE, &http_code);

        if (http_code != 200) {
            std::filesystem::remove(path);
            return false;
        }

        return true;
    }

    UpdateInfo ParseUpdateInfo(const json& update_json) {
        UpdateInfo info;
        info.version = update_json.value("version", "");
        info.download_url = update_json.value("download_url", "");
        info.release_notes = update_json.value("release_notes", "");
        info.size_bytes = update_json.value("size_bytes", 0);
        info.checksum = update_json.value("checksum", "");
        info.release_date = update_json.value("release_date", "");
        info.is_critical = update_json.value("is_critical", false);

        if (update_json.contains("changes")) {
            for (const auto& change : update_json["changes"]) {
                info.changes.push_back(change.get<std::string>());
            }
        }

        return info;
    }

    bool CheckForUpdatesInternal(bool force) {
        std::lock_guard<std::mutex> lock(mutex);

        if (!force && !config.auto_check) {
            return false;
        }

        auto now = std::chrono::steady_clock::now();
        auto time_since_last_check = std::chrono::duration_cast<std::chrono::hours>(now - last_check_time);

        if (!force && time_since_last_check < config.check_interval) {
            return false;
        }

        stats.total_checks++;
        last_check_time = now;

        // Build request URL
        std::string url = config.update_server + "/api/v1/updates/latest";
        url += "?channel=" + config.update_channel;
        url += "&current=" + current_version;

        if (!config.beta_key.empty()) {
            url += "&beta_key=" + config.beta_key;
        }

        std::string response;
        if (!HttpGet(url, response)) {
            stats.failed_checks++;
            SaveConfig();
            return false;
        }

        try {
            json response_json = json::parse(response);

            if (response_json.contains("update_available") && response_json["update_available"].get<bool>()) {
                latest_update = ParseUpdateInfo(response_json["update_info"]);
                stats.successful_checks++;
                stats.last_check = std::to_string(std::chrono::system_clock::now().time_since_epoch().count());

                if (update_callback) {
                    update_callback(latest_update);
                }

                if (config.auto_download) {
                    std::thread download_thread([this]() {
                        DownloadUpdate(latest_update);
                    });
                    download_thread.detach();
                }

                SaveConfig();
                return true;
            } else {
                stats.successful_checks++;
                SaveConfig();
                return false;
            }
        } catch (const std::exception& e) {
            spdlog::error("Failed to parse update response: {}", e.what());
            stats.failed_checks++;
            SaveConfig();
            return false;
        }
    }

    bool DownloadUpdateInternal(const UpdateInfo& update, ProgressCallback progress) {
        std::lock_guard<std::mutex> lock(mutex);

        if (downloading) {
            return false;
        }

        downloading = true;
        cancel_download = false;

        std::string filename = "TurboSnail_Update_" + update.version + ".exe";
        std::string temp_path = std::filesystem::temp_directory_path().string() + "/" + filename;

        stats.total_downloads++;

        if (DownloadFile(update.download_url, temp_path, progress)) {
            if (VerifyUpdate(temp_path, update.checksum)) {
                downloaded_update_path = temp_path;
                downloading = false;
                stats.total_bytes_downloaded += update.size_bytes;
                stats.last_update = std::to_string(std::chrono::system_clock::now().time_since_epoch().count());
                SaveConfig();

                if (config.auto_install) {
                    std::thread install_thread([this, temp_path]() {
                        InstallUpdate(temp_path);
                    });
                    install_thread.detach();
                }

                return true;
            } else {
                spdlog::error("Update verification failed");
                std::filesystem::remove(temp_path);
            }
        } else {
            stats.failed_downloads++;
        }

        downloading = false;
        SaveConfig();
        return false;
    }

    bool VerifyUpdateInternal(const std::string& file_path, const std::string& expected_checksum) {
        if (expected_checksum.empty()) {
            return true; // Skip verification if no checksum provided
        }

        // Simple file size check
        try {
            auto file_size = std::filesystem::file_size(file_path);
            if (file_size == 0) {
                return false;
            }
        } catch (const std::exception& e) {
            spdlog::error("Failed to check file size: {}", e.what());
            return false;
        }

        // For now, we'll just check if the file exists and has content
        // In a production version, you'd want to implement proper checksum verification
        return true;
    }

    bool InstallUpdateInternal(const std::string& installer_path) {
        // Launch installer and exit current application
        std::string command = "start \"\" \"" + installer_path + "\" /SILENT /NORESTART";

        // Give the process time to start
        std::thread([command]() {
            std::this_thread::sleep_for(std::chrono::seconds(2));
            std::system(command.c_str());
        }).detach();

        return true;
    }
};

// UpdateManager implementation
UpdateManager::UpdateManager(const UpdateConfig& config) : pImpl(std::make_unique<Impl>()) {
    pImpl->config = config;
    pImpl->current_version = GetCurrentVersion();

    if (pImpl->config.auto_check) {
        pImpl->running = true;
        pImpl->check_thread = std::thread([this]() {
            while (pImpl->running) {
                pImpl->CheckForUpdatesInternal(false);

                // Sleep for check interval
                for (int i = 0; i < 60 && pImpl->running; i++) {
                    std::this_thread::sleep_for(std::chrono::minutes(1));
                }
            }
        });
    }
}

UpdateManager::~UpdateManager() {
    pImpl->running = false;
}

std::string UpdateManager::GetCurrentVersion() const {
    // This would typically be defined in version.h
    return "1.0.0"; // Placeholder
}

bool UpdateManager::IsUpdateAvailable() {
    return !pImpl->latest_update.version.empty() &&
           CompareVersions(pImpl->current_version, pImpl->latest_update.version);
}

UpdateInfo UpdateManager::GetLatestVersion() {
    return pImpl->latest_update;
}

bool UpdateManager::CheckForUpdates(bool force) {
    return pImpl->CheckForUpdatesInternal(force);
}

bool UpdateManager::DownloadUpdate(const UpdateInfo& update, ProgressCallback progress) {
    return pImpl->DownloadUpdateInternal(update, progress);
}

bool UpdateManager::InstallUpdate(const std::string& installer_path) {
    return pImpl->InstallUpdateInternal(installer_path);
}

bool UpdateManager::VerifyUpdate(const std::string& file_path, const std::string& expected_checksum) {
    return pImpl->VerifyUpdateInternal(file_path, expected_checksum);
}

void UpdateManager::SetConfig(const UpdateConfig& config) {
    pImpl->config = config;
    pImpl->SaveConfig();
}

UpdateConfig UpdateManager::GetConfig() const {
    return pImpl->config;
}

void UpdateManager::SetUpdateChannel(const std::string& channel) {
    pImpl->config.update_channel = channel;
    pImpl->SaveConfig();
}

void UpdateManager::SetAutoCheck(bool enabled) {
    pImpl->config.auto_check = enabled;
    pImpl->SaveConfig();
}

void UpdateManager::SetAutoDownload(bool enabled) {
    pImpl->config.auto_download = enabled;
    pImpl->SaveConfig();
}

void UpdateManager::SetUpdateCallback(UpdateCallback callback) {
    pImpl->update_callback = callback;
}

void UpdateManager::SetProgressCallback(ProgressCallback callback) {
    pImpl->progress_callback = callback;
}

bool UpdateManager::IsUpdateDownloaded() const {
    return !pImpl->downloaded_update_path.empty();
}

std::string UpdateManager::GetDownloadedUpdatePath() const {
    return pImpl->downloaded_update_path;
}

void UpdateManager::CancelDownload() {
    pImpl->cancel_download = true;
}

bool UpdateManager::IsDownloading() const {
    return pImpl->downloading;
}

bool UpdateManager::InstallFromLocalFile(const std::string& file_path) {
    return pImpl->InstallUpdateInternal(file_path);
}

UpdateManager::UpdateStats UpdateManager::GetStats() const {
    return pImpl->stats;
}

// Utility functions
std::string VersionToString(int major, int minor, int patch, int build) {
    std::ostringstream oss;
    oss << major << "." << minor << "." << patch;
    if (build > 0) {
        oss << "." << build;
    }
    return oss.str();
}

bool ParseVersion(const std::string& version_str, int& major, int& minor, int& patch, int& build) {
    std::istringstream iss(version_str);
    char dot;

    if (!(iss >> major >> dot >> minor >> dot >> patch)) {
        return false;
    }

    build = 0;
    if (iss >> dot >> build) {
        return true;
    }

    return true;
}

bool CompareVersions(const std::string& current, const std::string& available) {
    int curr_major, curr_minor, curr_patch, curr_build;
    int avail_major, avail_minor, avail_patch, avail_build;

    if (!ParseVersion(current, curr_major, curr_minor, curr_patch, curr_build) ||
        !ParseVersion(available, avail_major, avail_minor, avail_patch, avail_build)) {
        return false;
    }

    if (avail_major > curr_major) return true;
    if (avail_major < curr_major) return false;

    if (avail_minor > curr_minor) return true;
    if (avail_minor < curr_minor) return false;

    if (avail_patch > curr_patch) return true;
    if (avail_patch < curr_patch) return false;

    return avail_build > curr_build;
}

} // namespace TurboSnail