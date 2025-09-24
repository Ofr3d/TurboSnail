#pragma once

#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <map>
#include <chrono>

namespace TurboSnail {
namespace Cloud {

/**
 * Cloud Synchronization System
 *
 * Provides cross-device synchronization for settings, models, and print history
 * with enterprise-grade security and collaboration features.
 */
class CloudSyncSystem {
public:
    struct UserAccount {
        std::string userId;
        std::string email;
        std::string displayName;
        std::string avatarUrl;
        std::string subscriptionType;
        std::chrono::system_clock::time_point createdDate;
        std::chrono::system_clock::time_point lastLogin;
        bool isActive = true;
        bool emailVerified = false;
    };

    struct SyncSettings {
        bool syncSettings = true;
        bool syncModels = true;
        bool syncPrintHistory = true;
        bool syncPresets = true;
        bool syncMaterials = true;
        bool syncPlugins = false;
        autoSyncInterval = 30; // minutes
        bool syncOnStartup = true;
        bool syncOnShutdown = true;
        bool syncOnModelChange = true;
        bool useCompression = true;
        bool encryptData = true;
    };

    struct CloudFile {
        std::string fileId;
        std::string fileName;
        std::string filePath;
        int64_t fileSize;
        std::string mimeType;
        std::string checksum;
        std::chrono::system_clock::time_point uploadDate;
        std::chrono::system_clock::time_point lastModified;
        bool isShared = false;
        std::vector<std::string> sharedWith;
        std::map<std::string, std::string> metadata;
    };

    struct PrintJob {
        std::string jobId;
        std::string modelId;
        std::string modelName;
        std::string settingsProfile;
        std::string printerProfile;
        double printTime;
        double materialUsed;
        std::chrono::system_clock::time_point startTime;
        std::chrono::system_clock::time_point endTime;
        bool completed = false;
        bool failed = false;
        std::string failureReason;
        std::map<std::string, std::string> metrics;
    };

    using ProgressCallback = std::function<void(int, const std::string&)>;
    using CompletionCallback = std::function<void(bool, const std::string&)>;
    using SyncCallback = std::function<void(const std::string&, int)>;

    CloudSyncSystem();
    ~CloudSyncSystem();

    // User Management
    bool createUser(const std::string& email, const std::string& password, const std::string& displayName);
    bool login(const std::string& email, const std::string& password);
    bool logout();
    bool isLoggedIn() const;
    UserAccount getCurrentUser() const;
    bool updateUserProfile(const UserAccount& user);
    bool changePassword(const std::string& oldPassword, const std::string& newPassword);
    bool requestPasswordReset(const std::string& email);
    bool verifyEmail(const std::string& verificationCode);

    // Cloud Storage
    std::vector<CloudFile> listFiles(const std::string& folder = "") const;
    bool uploadFile(const std::string& localPath, const std::string& cloudPath = "", ProgressCallback progress = nullptr);
    bool downloadFile(const std::string& fileId, const std::string& localPath, ProgressCallback progress = nullptr);
    bool deleteFile(const std::string& fileId);
    bool shareFile(const std::string& fileId, const std::string& userEmail, bool canEdit = false);
    bool unshareFile(const std::string& fileId, const std::string& userEmail);
    std::vector<CloudFile> getSharedFiles() const;
    std::string getFilePublicUrl(const std::string& fileId) const;

    // Settings Synchronization
    bool syncSettings();
    bool uploadSettings(const std::string& settingsPath);
    bool downloadSettings(const std::string& localPath);
    bool resolveSettingsConflicts(const std::string& conflictId, const std::string& resolution);

    // Model Library
    std::vector<CloudFile> getModelLibrary() const;
    bool addToModelLibrary(const std::string& modelPath, const std::map<std::string, std::string>& metadata = {});
    bool removeFromModelLibrary(const std::string& modelId);
    bool organizeModels(const std::map<std::string, std::string>& folderStructure);
    std::vector<CloudFile> searchModels(const std::string& query) const;

    // Print History
    std::vector<PrintJob> getPrintHistory() const;
    bool uploadPrintJob(const PrintJob& job);
    bool deletePrintJob(const std::string& jobId);
    std::map<std::string, double> getPrintStatistics() const;
    std::vector<PrintJob> getPrintJobsByModel(const std::string& modelId) const;

    // Collaboration
    std::vector<UserAccount> getTeamMembers() const;
    bool inviteTeamMember(const std::string& email, const std::string& role = "member");
    bool removeTeamMember(const std::string& userId);
    bool updateTeamMemberRole(const std::string& userId, const std::string& role);
    std::vector<CloudFile> getTeamFiles() const;
    bool createTeamFolder(const std::string& folderName, const std::vector<std::string>& memberIds = {});

    // Backup and Recovery
    bool createBackup(const std::string& backupName = "", ProgressCallback progress = nullptr);
    bool restoreBackup(const std::string& backupId, ProgressCallback progress = nullptr);
    std::vector<std::string> listBackups() const;
    bool deleteBackup(const std::string& backupId);
    bool scheduleAutoBackup(const std::string& schedule, bool enabled = true);

    // Sync Management
    void startAutoSync();
    void stopAutoSync();
    void syncNow();
    void setSyncSettings(const SyncSettings& settings);
    SyncSettings getSyncSettings() const;
    void setSyncCallback(SyncCallback callback);
    bool isSyncInProgress() const;
    std::string getLastSyncTime() const;

    // Enterprise Features
    bool enableEnterpriseMode(const std::string& organizationId);
    bool configureTeamStorage(int64_t storageGB);
    bool setAccessControl(const std::map<std::string, std::vector<std::string>>& permissions);
    bool auditActivity(const std::string& action, const std::string& details);
    std::vector<std::map<std::string, std::string>> getActivityLog(const std::string& userId = "") const;

    // Offline Mode
    void enableOfflineMode(bool enabled);
    bool isOfflineMode() const;
    std::vector<std::string> getPendingSyncs() const;
    bool retryPendingSyncs();

    // Security
    bool enableTwoFactor(const std::string& secret);
    bool verifyTwoFactor(const std::string& code);
    bool regenerateApiKey();
    std::string getApiKey() const;
    bool revokeApiKey();
    std::vector<std::map<std::string, std::string>> getActiveSessions() const;
    bool terminateSession(const std::string& sessionId);

    // Analytics
    std::map<std::string, double> getStorageUsage() const;
    std::map<std::string, int> getSyncStatistics() const;
    std::vector<std::map<std::string, std::string>> getRecentActivity() const;

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;

    // Internal operations
    bool authenticate(const std::string& token);
    bool refreshToken();
    std::string generateChecksum(const std::string& filePath) const;
    bool compressFile(const std::string& inputPath, const std::string& outputPath) const;
    bool decompressFile(const std::string& inputPath, const std::string& outputPath) const;
    bool encryptData(const std::string& inputPath, const std::string& outputPath) const;
    bool decryptData(const std::string& inputPath, const std::string& outputPath) const;
};

// Cloud API Client
class CloudApiClient {
public:
    CloudApiClient(const std::string& apiBaseUrl = "https://api.turbosnail.com");
    ~CloudApiClient();

    void setAuthToken(const std::string& token);
    void setRefreshToken(const std::string& token);

    // Authentication endpoints
    bool registerUser(const std::string& email, const std::string& password, const std::string& displayName);
    std::string login(const std::string& email, const std::string& password);
    bool logout();
    bool refreshToken();
    bool requestPasswordReset(const std::string& email);
    bool verifyEmail(const std::string& code);

    // File operations
    std::string uploadFile(const std::string& filePath, const std::string& cloudPath, ProgressCallback progress = nullptr);
    bool downloadFile(const std::string& fileId, const std::string& localPath, ProgressCallback progress = nullptr);
    std::vector<std::map<std::string, std::string>> listFiles(const std::string& folder = "");
    bool deleteFile(const std::string& fileId);

    // Settings sync
    bool uploadSettings(const std::string& settingsData);
    std::string downloadSettings();
    std::vector<std::map<std::string, std::string>> getSettingsConflicts();

    // Print history
    bool logPrintJob(const std::map<std::string, std::string>& jobData);
    std::vector<std::map<std::string, std::string>> getPrintHistory();

    // User management
    std::map<std::string, std::string> getUserProfile();
    bool updateUserProfile(const std::map<std::string, std::string>& profile);
    std::vector<std::map<std::string, std::string>> getTeamMembers();
    bool inviteTeamMember(const std::string& email, const std::string& role);

    // Storage
    std::map<std::string, int64_t> getStorageQuota();
    bool createBackup(const std::string& backupName);
    std::vector<std::map<std::string, std::string>> listBackups();

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;

    std::string makeApiRequest(const std::string& endpoint, const std::string& method = "GET", const std::string& data = "");
    bool handleApiError(int statusCode, const std::string& response);
};

// Offline Sync Manager
class OfflineSyncManager {
public:
    OfflineSyncManager();
    ~OfflineSyncManager();

    void queueSync(const std::string& operation, const std::map<std::string, std::string>& data);
    void processQueue(CloudApiClient& apiClient);
    std::vector<std::map<std::string, std::string>> getPendingOperations();
    void clearQueue();
    void persistQueue();
    void loadQueue();

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};

// Conflict Resolution System
class ConflictResolver {
public:
    enum ResolutionStrategy {
        USE_LOCAL,
        USE_REMOTE,
        MERGE,
        MANUAL,
        NEWEST,
        LARGEST
    };

    struct Conflict {
        std::string conflictId;
        std::string itemType; // settings, file, etc.
        std::string itemId;
        std::map<std::string, std::string> localVersion;
        std::map<std::string, std::string> remoteVersion;
        std::string conflictReason;
        std::chrono::system_clock::time_point detectedAt;
    };

    ConflictResolver();
    ~ConflictResolver();

    std::vector<Conflict> detectConflicts();
    bool resolveConflict(const std::string& conflictId, ResolutionStrategy strategy);
    bool resolveConflictManually(const std::string& conflictId, const std::map<std::string, std::string>& resolution);
    void setDefaultStrategy(ResolutionStrategy strategy);
    ResolutionStrategy getDefaultStrategy() const;

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};

} // namespace Cloud
} // namespace TurboSnail