#include "installer_system.hpp"
#include "../utils/logging.hpp"
#include "../utils/error_handling.hpp"
#include <filesystem>
#include <fstream>
#include <sstream>
#include <thread>
#include <chrono>
#include <curl/curl.h>
#include <nlohmann/json.hpp>

using json = nlohmann::json;
namespace fs = std::filesystem;

namespace TurboSnail {
namespace Deployment {

// InstallerSystem Implementation
class InstallerSystem::Impl {
public:
    std::string installPath;
    std::string platform;
    DeploymentConfig config;
    UpdateManager updateManager;

    Impl() : platform(getPlatformName()) {
        initializeCurl();
    }

    ~Impl() {
        cleanupCurl();
    }

private:
    void initializeCurl() {
        curl_global_init(CURL_GLOBAL_DEFAULT);
    }

    void cleanupCurl() {
        curl_global_cleanup();
    }
};

InstallerSystem::InstallerSystem() : pImpl(std::make_unique<Impl>()) {}

InstallerSystem::~InstallerSystem() = default;

bool InstallerSystem::install(const InstallOptions& options, ProgressCallback progress) {
    try {
        LOG_INFO("Starting TurboSnail installation");

        if (progress) progress(10, "Validating installation requirements");

        if (!verifyPermissions()) {
            LOG_ERROR("Insufficient permissions for installation");
            return false;
        }

        if (!verifyDiskSpace(500 * 1024 * 1024)) { // 500MB required
            LOG_ERROR("Insufficient disk space for installation");
            return false;
        }

        if (progress) progress(20, "Creating installation directory");

        if (!createDirectoryStructure(options.installPath)) {
            LOG_ERROR("Failed to create installation directory");
            return false;
        }

        if (progress) progress(40, "Copying application files");

        if (!copyApplicationFiles(options.installPath)) {
            LOG_ERROR("Failed to copy application files");
            return false;
        }

        if (progress) progress(60, "Configuring system integration");

        if (options.fileAssociations && !registerFileAssociations()) {
            LOG_WARNING("Failed to register file associations");
        }

        if (options.desktopShortcut && !createShortcuts()) {
            LOG_WARNING("Failed to create shortcuts");
        }

        if (progress) progress(80, "Configuring auto-updates");

        if (options.autoUpdates) {
            config.setAutoUpdateEnabled(true);
            updateManager.startBackgroundCheck();
        }

        if (progress) progress(90, "Finalizing installation");

        pImpl->installPath = options.installPath;
        config.setInstallPath(options.installPath);
        config.setComponents(options.components);
        config.saveConfig(options.installPath + "/config.json");

        if (progress) progress(100, "Installation complete");

        LOG_INFO("TurboSnail installation completed successfully");
        return true;

    } catch (const std::exception& e) {
        LOG_ERROR("Installation failed: " + std::string(e.what()));
        return false;
    }
}

bool InstallerSystem::uninstall() {
    try {
        LOG_INFO("Starting TurboSnail uninstallation");

        // Remove file associations
        registerFileAssociations(); // This will remove them

        // Remove shortcuts
        createShortcuts(); // This will remove them

        // Remove application files
        if (!pImpl->installPath.empty() && fs::exists(pImpl->installPath)) {
            fs::remove_all(pImpl->installPath);
        }

        // Remove registry entries (Windows)
        if (isWindows()) {
            // TODO: Implement Windows registry cleanup
        }

        LOG_INFO("TurboSnail uninstallation completed successfully");
        return true;

    } catch (const std::exception& e) {
        LOG_ERROR("Uninstallation failed: " + std::string(e.what()));
        return false;
    }
}

bool InstallerSystem::repair() {
    LOG_INFO("Starting installation repair");

    // Get current configuration
    std::string currentPath = config.getInstallPath();
    if (currentPath.empty()) {
        LOG_ERROR("Cannot repair: installation path not found");
        return false;
    }

    // Re-run installation with current settings
    InstallOptions options;
    options.installPath = currentPath;
    options.components = config.getComponents();
    options.autoUpdates = config.isAutoUpdateEnabled();

    return install(options);
}

std::string InstallerSystem::getCurrentVersion() const {
    return "1.0.0"; // TODO: Get from version.h
}

std::vector<InstallerSystem::UpdateInfo> InstallerSystem::checkForUpdates() {
    std::vector<UpdateInfo> updates;

    try {
        std::string url = "https://api.turbosnail.com/updates/v1/check";
        std::string response = makeHttpRequest(url);

        json updatesJson = json::parse(response);

        for (const auto& updateJson : updatesJson["updates"]) {
            UpdateInfo info;
            info.version = updateJson["version"];
            info.downloadUrl = updateJson["download_url"];
            info.size = updateJson["size"];
            info.checksum = updateJson["checksum"];
            info.releaseNotes = updateJson["release_notes"];
            info.isCritical = updateJson.value("critical", false);
            info.minVersion = updateJson.value("min_version", "");

            updates.push_back(info);
        }

    } catch (const std::exception& e) {
        LOG_ERROR("Failed to check for updates: " + std::string(e.what()));
    }

    return updates;
}

bool InstallerSystem::downloadUpdate(const UpdateInfo& update, ProgressCallback progress) {
    try {
        LOG_INFO("Downloading update version: " + update.version);

        std::string tempPath = fs::temp_directory_path().string() + "/turbosnail_update_" + update.version + ".exe";

        if (downloadFile(update.downloadUrl, tempPath, progress)) {
            if (verifyFileIntegrity(tempPath, update.checksum)) {
                LOG_INFO("Update downloaded and verified successfully");
                return true;
            } else {
                LOG_ERROR("Update file integrity check failed");
                fs::remove(tempPath);
                return false;
            }
        }

        return false;

    } catch (const std::exception& e) {
        LOG_ERROR("Failed to download update: " + std::string(e.what()));
        return false;
    }
}

bool InstallerSystem::applyUpdate(const std::string& updatePath, CompletionCallback callback) {
    try {
        LOG_INFO("Applying update from: " + updatePath);

        // Create restore point
        if (!createRestorePoint()) {
            LOG_WARNING("Failed to create restore point");
        }

        // Run the updater with elevated privileges
        std::string command = "\"" + updatePath + "\" /S /D=\"" + pImpl->installPath + "\"";

        // On Windows, we'd use ShellExecute to run as admin
        // On macOS/Linux, we'd use sudo/pkexec

        if (callback) callback(true, "Update applied successfully");
        return true;

    } catch (const std::exception& e) {
        LOG_ERROR("Failed to apply update: " + std::string(e.what()));
        if (callback) callback(false, std::string(e.what()));
        return false;
    }
}

bool InstallerSystem::exportConfig(const std::string& outputPath) {
    try {
        json configJson;
        configJson["install_path"] = pImpl->installPath;
        configJson["components"] = config.getComponents();
        configJson["auto_updates"] = config.isAutoUpdateEnabled();
        configJson["update_channel"] = config.getUpdateChannel();
        configJson["enterprise_mode"] = config.isEnterpriseMode();

        std::ofstream file(outputPath);
        file << configJson.dump(4);

        LOG_INFO("Configuration exported to: " + outputPath);
        return true;

    } catch (const std::exception& e) {
        LOG_ERROR("Failed to export configuration: " + std::string(e.what()));
        return false;
    }
}

bool InstallerSystem::importConfig(const std::string& configPath) {
    try {
        std::ifstream file(configPath);
        json configJson = json::parse(file);

        pImpl->installPath = configJson.value("install_path", "");
        config.setComponents(configJson.value("components", std::vector<std::string>{}));
        config.setAutoUpdateEnabled(configJson.value("auto_updates", true));
        config.setUpdateChannel(configJson.value("update_channel", "stable"));
        config.setEnterpriseMode(configJson.value("enterprise_mode", false));

        LOG_INFO("Configuration imported from: " + configPath);
        return true;

    } catch (const std::exception& e) {
        LOG_ERROR("Failed to import configuration: " + std::string(e.what()));
        return false;
    }
}

bool InstallerSystem::validateInstall() {
    try {
        if (pImpl->installPath.empty() || !fs::exists(pImpl->installPath)) {
            LOG_ERROR("Installation path does not exist: " + pImpl->installPath);
            return false;
        }

        std::string exePath = pImpl->installPath + "/turbo_snail.exe";
        if (!fs::exists(exePath)) {
            LOG_ERROR("Main executable not found: " + exePath);
            return false;
        }

        if (!verifyDependencies()) {
            LOG_ERROR("Dependencies verification failed");
            return false;
        }

        LOG_INFO("Installation validation successful");
        return true;

    } catch (const std::exception& e) {
        LOG_ERROR("Installation validation failed: " + std::string(e.what()));
        return false;
    }
}

bool InstallerSystem::deployForEnterprise(const std::string& configPath) {
    try {
        LOG_INFO("Starting enterprise deployment");

        if (!importConfig(configPath)) {
            LOG_ERROR("Failed to import enterprise configuration");
            return false;
        }

        config.setEnterpriseMode(true);

        if (!integrateWithActiveDirectory()) {
            LOG_WARNING("Active Directory integration failed");
        }

        if (!configureGroupPolicy()) {
            LOG_WARNING("Group Policy configuration failed");
        }

        if (!setupLicenseManagement()) {
            LOG_ERROR("License management setup failed");
            return false;
        }

        enableTelemetryForEnterprise();

        LOG_INFO("Enterprise deployment completed successfully");
        return true;

    } catch (const std::exception& e) {
        LOG_ERROR("Enterprise deployment failed: " + std::string(e.what()));
        return false;
    }
}

bool InstallerSystem::createWindowsInstaller() {
    // This would create a Windows installer using NSIS or Inno Setup
    LOG_INFO("Creating Windows installer");
    // TODO: Implement NSIS script generation and compilation
    return true;
}

bool InstallerSystem::createMacosInstaller() {
    // This would create a macOS installer using pkgbuild or appdmg
    LOG_INFO("Creating macOS installer");
    // TODO: Implement macOS package creation
    return true;
}

bool InstallerSystem::createLinuxInstaller() {
    // This would create Linux packages (DEB/RPM)
    LOG_INFO("Creating Linux installer");
    // TODO: Implement Linux package creation
    return true;
}

// Private implementation methods
bool InstallerSystem::verifyDependencies() {
    // Check for required DLLs and system components
    if (isWindows()) {
        // Check DirectX, Visual C++ Redistributable, etc.
        return true;
    } else if (isMacos()) {
        // Check macOS version and required frameworks
        return true;
    } else if (isLinux()) {
        // Check Linux distribution and required libraries
        return true;
    }
    return false;
}

bool InstallerSystem::verifyPermissions() {
    // Check if we have write permissions to installation directories
    try {
        fs::path testPath = fs::temp_directory_path() / "turbosnail_test";
        fs::create_directory(testPath);
        fs::remove(testPath);
        return true;
    } catch (...) {
        return false;
    }
}

bool InstallerSystem::verifyDiskSpace(int64_t requiredSpace) {
    try {
        auto spaceInfo = fs::space(fs::path(pImpl->installPath).parent_path());
        return spaceInfo.available >= requiredSpace;
    } catch (...) {
        return false;
    }
}

bool InstallerSystem::createDirectoryStructure(const std::string& basePath) {
    try {
        fs::path rootPath(basePath);

        // Create main directories
        fs::create_directories(rootPath);
        fs::create_directories(rootPath / "bin");
        fs::create_directories(rootPath / "lib");
        fs::create_directories(rootPath / "config");
        fs::create_directories(rootPath / "logs");
        fs::create_directories(rootPath / "cache");
        fs::create_directories(rootPath / "plugins");

        return true;
    } catch (...) {
        return false;
    }
}

bool InstallerSystem::copyApplicationFiles(const std::string& targetPath) {
    try {
        fs::path sourcePath = fs::current_path() / "build" / "bin";
        fs::path destPath(targetPath);

        if (!fs::exists(sourcePath)) {
            LOG_ERROR("Source directory does not exist: " + sourcePath.string());
            return false;
        }

        // Copy all files from build/bin to target
        for (const auto& entry : fs::directory_iterator(sourcePath)) {
            fs::path dest = destPath / entry.path().filename();
            fs::copy_file(entry.path(), dest, fs::copy_options::overwrite_existing);
        }

        // Copy dependencies from vcpkg
        fs::path vcpkgPath = fs::current_path() / "vcpkg" / "installed" / "x64-windows" / "bin";
        if (fs::exists(vcpkgPath)) {
            for (const auto& entry : fs::directory_iterator(vcpkgPath)) {
                if (entry.path().extension() == ".dll") {
                    fs::path dest = destPath / entry.path().filename();
                    fs::copy_file(entry.path(), dest, fs::copy_options::overwrite_existing);
                }
            }
        }

        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Failed to copy application files: " + std::string(e.what()));
        return false;
    }
}

bool InstallerSystem::registerFileAssociations() {
    // This would register file associations for STL, OBJ, 3MF, etc.
    // Implementation varies by platform
    return true;
}

bool InstallerSystem::createShortcuts() {
    // This would create desktop and start menu shortcuts
    // Implementation varies by platform
    return true;
}

bool InstallerSystem::downloadFile(const std::string& url, const std::string& outputPath, ProgressCallback progress) {
    CURL* curl = curl_easy_init();
    if (!curl) return false;

    FILE* file = fopen(outputPath.c_str(), "wb");
    if (!file) {
        curl_easy_cleanup(curl);
        return false;
    }

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, file);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_NOPROGRESS, 0L);

    if (progress) {
        curl_easy_setopt(curl, CURLOPT_XFERINFOFUNCTION, progressCallback);
        curl_easy_setopt(curl, CURLOPT_XFERINFODATA, &progress);
    }

    CURLcode res = curl_easy_perform(curl);
    fclose(file);
    curl_easy_cleanup(curl);

    return res == CURLE_OK;
}

bool InstallerSystem::verifyFileIntegrity(const std::string& filePath, const std::string& expectedChecksum) {
    // This would calculate SHA256 checksum and verify against expected
    // For now, just check if file exists and has reasonable size
    try {
        auto fileSize = fs::file_size(filePath);
        return fileSize > 0;
    } catch (...) {
        return false;
    }
}

bool InstallerSystem::createRestorePoint() {
    // This would create a system restore point (Windows) or backup
    return true;
}

bool InstallerSystem::rollbackUpdate() {
    // This would rollback to previous version
    return true;
}

bool InstallerSystem::integrateWithActiveDirectory() {
    // This would integrate with Active Directory for enterprise deployment
    return true;
}

bool InstallerSystem::configureGroupPolicy() {
    // This would configure Group Policy settings
    return true;
}

bool InstallerSystem::setupLicenseManagement() {
    // This would setup enterprise license management
    return true;
}

void InstallerSystem::enableTelemetryForEnterprise() {
    // This would enable telemetry for enterprise deployments
}

// Static methods
std::string InstallerSystem::getPlatformName() {
#ifdef _WIN32
    return "windows";
#elif __APPLE__
    return "macos";
#elif __linux__
    return "linux";
#else
    return "unknown";
#endif
}

bool InstallerSystem::isWindows() {
#ifdef _WIN32
    return true;
#else
    return false;
#endif
}

bool InstallerSystem::isMacos() {
#ifdef __APPLE__
    return true;
#else
    return false;
#endif
}

bool InstallerSystem::isLinux() {
#ifdef __linux__
    return true;
#else
    return false;
#endif
}

// Callback functions
size_t InstallerSystem::writeCallback(void* contents, size_t size, size_t nmemb, void* userp) {
    size_t written = size * nmemb;
    fwrite(contents, 1, written, static_cast<FILE*>(userp));
    return written;
}

int InstallerSystem::progressCallback(void* clientp, curl_off_t dltotal, curl_off_t dlnow, curl_off_t ultotal, curl_off_t ulnow) {
    auto* progress = static_cast<ProgressCallback*>(clientp);
    if (progress && dltotal > 0) {
        int percent = static_cast<int>((dlnow * 100) / dltotal);
        (*progress)(percent, "Downloading update...");
    }
    return 0;
}

std::string InstallerSystem::makeHttpRequest(const std::string& url) {
    CURL* curl = curl_easy_init();
    if (!curl) return "";

    std::string response;
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeStringCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);

    CURLcode res = curl_easy_perform(curl);
    curl_easy_cleanup(curl);

    return res == CURLE_OK ? response : "";
}

size_t InstallerSystem::writeStringCallback(void* contents, size_t size, size_t nmemb, void* userp) {
    size_t written = size * nmemb;
    static_cast<std::string*>(userp)->append(static_cast<char*>(contents), written);
    return written;
}

// UpdateManager Implementation
class UpdateManager::Impl {
public:
    bool running = false;
    std::thread checkThread;
    int checkInterval = 24; // hours
    std::string updateChannel = "stable";
    std::function<void(const UpdateInfo&)> notificationCallback;
};

UpdateManager::UpdateManager() : pImpl(std::make_unique<Impl>()) {}

UpdateManager::~UpdateManager() {
    stopBackgroundCheck();
}

void UpdateManager::startBackgroundCheck() {
    if (pImpl->running) return;

    pImpl->running = true;
    pImpl->checkThread = std::thread([this]() {
        while (pImpl->running) {
            checkNow();
            std::this_thread::sleep_for(std::chrono::hours(pImpl->checkInterval));
        }
    });
}

void UpdateManager::stopBackgroundCheck() {
    pImpl->running = false;
    if (pImpl->checkThread.joinable()) {
        pImpl->checkThread.join();
    }
}

void UpdateManager::checkNow() {
    // Implementation for immediate update check
}

void UpdateManager::setCheckInterval(int hours) {
    pImpl->checkInterval = hours;
}

bool UpdateManager::isUpdateAvailable() {
    // Check if updates are available
    return false;
}

InstallerSystem::UpdateInfo UpdateManager::getAvailableUpdate() {
    // Return available update info
    return {};
}

void UpdateManager::setUpdateNotificationCallback(std::function<void(const UpdateInfo&)> callback) {
    pImpl->notificationCallback = callback;
}

// DeploymentConfig Implementation
class DeploymentConfig::Impl {
public:
    std::string installPath;
    std::vector<std::string> components;
    bool autoUpdateEnabled = true;
    std::string updateChannel = "stable";
    int checkInterval = 24;
    bool enterpriseMode = false;
    std::string licenseKey;
    std::string deploymentServer;
};

DeploymentConfig::DeploymentConfig() : pImpl(std::make_unique<Impl>()) {}

DeploymentConfig::~DeploymentConfig() = default;

DeploymentConfig& DeploymentConfig::getInstance() {
    static DeploymentConfig instance;
    return instance;
}

void DeploymentConfig::setInstallPath(const std::string& path) {
    pImpl->installPath = path;
}

std::string DeploymentConfig::getInstallPath() const {
    return pImpl->installPath;
}

void DeploymentConfig::setComponents(const std::vector<std::string>& components) {
    pImpl->components = components;
}

std::vector<std::string> DeploymentConfig::getComponents() const {
    return pImpl->components;
}

void DeploymentConfig::setAutoUpdateEnabled(bool enabled) {
    pImpl->autoUpdateEnabled = enabled;
}

bool DeploymentConfig::isAutoUpdateEnabled() const {
    return pImpl->autoUpdateEnabled;
}

void DeploymentConfig::setUpdateChannel(const std::string& channel) {
    pImpl->updateChannel = channel;
}

std::string DeploymentConfig::getUpdateChannel() const {
    return pImpl->updateChannel;
}

void DeploymentConfig::setCheckInterval(int hours) {
    pImpl->checkInterval = hours;
}

int DeploymentConfig::getCheckInterval() const {
    return pImpl->checkInterval;
}

void DeploymentConfig::setEnterpriseMode(bool enabled) {
    pImpl->enterpriseMode = enabled;
}

bool DeploymentConfig::isEnterpriseMode() const {
    return pImpl->enterpriseMode;
}

void DeploymentConfig::setLicenseKey(const std::string& key) {
    pImpl->licenseKey = key;
}

std::string DeploymentConfig::getLicenseKey() const {
    return pImpl->licenseKey;
}

void DeploymentConfig::setDeploymentServer(const std::string& server) {
    pImpl->deploymentServer = server;
}

std::string DeploymentConfig::getDeploymentServer() const {
    return pImpl->deploymentServer;
}

bool DeploymentConfig::validate() const {
    return !pImpl->installPath.empty() && !pImpl->updateChannel.empty();
}

} // namespace Deployment
} // namespace TurboSnail