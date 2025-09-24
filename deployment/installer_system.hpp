#pragma once

#include <string>
#include <vector>
#include <memory>
#include <functional>

namespace TurboSnail {
namespace Deployment {

/**
 * Multi-Platform Installer System
 *
 * Provides professional installation experience across Windows, macOS, and Linux
 * with features like silent installation, auto-updates, and enterprise deployment.
 */
class InstallerSystem {
public:
    struct InstallOptions {
        std::string installPath;
        bool desktopShortcut = true;
        bool startMenuShortcut = true;
        bool fileAssociations = true;
        bool autoUpdates = true;
        bool telemetry = false;
        bool silentInstall = false;
        std::string licenseKey;
        std::vector<std::string> components;
    };

    struct UpdateInfo {
        std::string version;
        std::string downloadUrl;
        int64_t size;
        std::string checksum;
        std::string releaseNotes;
        bool isCritical = false;
        std::string minVersion;
    };

    using ProgressCallback = std::function<void(int, const std::string&)>;
    using CompletionCallback = std::function<void(bool, const std::string&)>;

    InstallerSystem();
    ~InstallerSystem();

    // Installation Management
    bool install(const InstallOptions& options, ProgressCallback progress = nullptr);
    bool uninstall();
    bool repair();

    // Version Management
    std::string getCurrentVersion() const;
    std::vector<UpdateInfo> checkForUpdates();
    bool downloadUpdate(const UpdateInfo& update, ProgressCallback progress = nullptr);
    bool applyUpdate(const std::string& updatePath, CompletionCallback callback = nullptr);

    // Configuration Management
    bool exportConfig(const std::string& outputPath);
    bool importConfig(const std::string& configPath);
    bool validateInstall();

    // Enterprise Features
    bool deployForEnterprise(const std::string& configPath);
    bool setDeploymentPolicy(const std::string& policy);
    std::vector<std::string> getInstalledComponents();

    // Platform-specific implementations
    bool createWindowsInstaller();
    bool createMacosInstaller();
    bool createLinuxInstaller();

    // Auto-update Configuration
    void enableAutoUpdates(bool enabled);
    void setUpdateChannel(const std::string& channel); // stable, beta, nightly
    std::string getUpdateChannel() const;

    // Installation Validation
    bool verifyDependencies();
    bool verifyPermissions();
    bool verifyDiskSpace(int64_t requiredSpace);

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;

    // Platform detection
    static std::string getPlatformName();
    static bool isWindows();
    static bool isMacos();
    static bool isLinux();

    // File operations
    bool createDirectoryStructure(const std::string& basePath);
    bool copyApplicationFiles(const std::string& targetPath);
    bool registerFileAssociations();
    bool createShortcuts();
    bool configureAutoStart();

    // Update management
    bool downloadFile(const std::string& url, const std::string& outputPath, ProgressCallback progress);
    bool verifyFileIntegrity(const std::string& filePath, const std::string& expectedChecksum);
    bool createRestorePoint();
    bool rollbackUpdate();

    // Enterprise deployment
    bool integrateWithActiveDirectory();
    bool configureGroupPolicy();
    bool setupLicenseManagement();
    bool enableTelemetryForEnterprise();
};

// Update Manager for automatic updates
class UpdateManager {
public:
    UpdateManager();
    ~UpdateManager();

    void startBackgroundCheck();
    void stopBackgroundCheck();
    void checkNow();
    void setCheckInterval(int hours);

    bool isUpdateAvailable();
    UpdateInfo getAvailableUpdate();
    void scheduleUpdate(const UpdateInfo& update);
    void cancelScheduledUpdate();

    // Notification system
    void setUpdateNotificationCallback(std::function<void(const UpdateInfo&)> callback);
    void showUpdateNotification(const UpdateInfo& update);
    void hideUpdateNotification();

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};

// Deployment Configuration System
class DeploymentConfig {
public:
    static DeploymentConfig& getInstance();

    void loadConfig(const std::string& configPath);
    void saveConfig(const std::string& configPath) const;

    // Installation settings
    void setInstallPath(const std::string& path);
    std::string getInstallPath() const;

    void setComponents(const std::vector<std::string>& components);
    std::vector<std::string> getComponents() const;

    // Update settings
    void setAutoUpdateEnabled(bool enabled);
    bool isAutoUpdateEnabled() const;

    void setUpdateChannel(const std::string& channel);
    std::string getUpdateChannel() const;

    void setCheckInterval(int hours);
    int getCheckInterval() const;

    // Enterprise settings
    void setEnterpriseMode(bool enabled);
    bool isEnterpriseMode() const;

    void setLicenseKey(const std::string& key);
    std::string getLicenseKey() const;

    void setDeploymentServer(const std::string& server);
    std::string getDeploymentServer() const;

    // Validation
    bool validate() const;
    void resetToDefaults();

private:
    DeploymentConfig();
    ~DeploymentConfig();

    class Impl;
    std::unique_ptr<Impl> pImpl;
};

} // namespace Deployment
} // namespace TurboSnail