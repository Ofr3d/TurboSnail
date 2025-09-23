// TurboSnail Update Manager
// Handles automatic updates and version checking

#pragma once

#include <string>
#include <vector>
#include <functional>
#include <memory>
#include <chrono>

namespace TurboSnail {

struct UpdateInfo {
    std::string version;
    std::string download_url;
    std::string release_notes;
    uint64_t size_bytes;
    std::string checksum;
    std::string release_date;
    bool is_critical;
    std::vector<std::string> changes;
};

struct UpdateConfig {
    std::string update_server = "https://api.turbosnail.com";
    std::string update_channel = "stable";
    bool auto_check = true;
    bool auto_download = false;
    bool auto_install = false;
    std::chrono::hours check_interval = std::chrono::hours(24);
    std::string beta_key;
};

class UpdateManager {
public:
    using UpdateCallback = std::function<void(const UpdateInfo&)>;
    using ProgressCallback = std::function<void(double, const std::string&)>;

    UpdateManager(const UpdateConfig& config = UpdateConfig());
    ~UpdateManager();

    // Version checking
    std::string GetCurrentVersion() const;
    bool IsUpdateAvailable();
    UpdateInfo GetLatestVersion();

    // Update operations
    bool CheckForUpdates(bool force = false);
    bool DownloadUpdate(const UpdateInfo& update, ProgressCallback progress = nullptr);
    bool InstallUpdate(const std::string& installer_path);
    bool VerifyUpdate(const std::string& file_path, const std::string& expected_checksum);

    // Configuration
    void SetConfig(const UpdateConfig& config);
    UpdateConfig GetConfig() const;
    void SetUpdateChannel(const std::string& channel);
    void SetAutoCheck(bool enabled);
    void SetAutoDownload(bool enabled);

    // Callbacks
    void SetUpdateCallback(UpdateCallback callback);
    void SetProgressCallback(ProgressCallback callback);

    // Update state
    bool IsUpdateDownloaded() const;
    std::string GetDownloadedUpdatePath() const;
    void CancelDownload();
    bool IsDownloading() const;

    // Manual update
    bool InstallFromLocalFile(const std::string& file_path);

    // Statistics
    struct UpdateStats {
        size_t total_checks = 0;
        size_t successful_checks = 0;
        size_t failed_checks = 0;
        size_t total_downloads = 0;
        size_t failed_downloads = 0;
        uint64_t total_bytes_downloaded = 0;
        std::string last_check;
        std::string last_update;
    };

    UpdateStats GetStats() const;

private:
    struct Impl;
    std::unique_ptr<Impl> pImpl;

    // Private methods
    bool PerformVersionCheck();
    bool DownloadWithProgress(const std::string& url, const std::string& path, ProgressCallback progress);
    bool ValidateChecksum(const std::string& file_path, const std::string& expected_checksum);
    void ScheduleNextCheck();
    void SaveConfig();
    void LoadConfig();
};

// Utility functions
std::string VersionToString(int major, int minor, int patch, int build = 0);
bool ParseVersion(const std::string& version_str, int& major, int& minor, int& patch, int& build);
bool CompareVersions(const std::string& current, const std::string& available);

} // namespace TurboSnail