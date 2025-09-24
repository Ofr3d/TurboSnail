#pragma once

#include <string>
#include <vector>
#include <memory>
#include <map>
#include <chrono>
#include <functional>
#include <variant>

namespace TurboSnail::Infrastructure {

/**
 * @enum ReleaseType
 * @brief Types of releases
 */
enum class ReleaseType {
    MAJOR,
    MINOR,
    PATCH,
    HOTFIX,
    BETA,
    RC,  // Release Candidate
    ALPHA
};

/**
 * @enum ReleaseChannel
 * @brief Release distribution channels
 */
enum class ReleaseChannel {
    STABLE,
    BETA,
    DEVELOPMENT,
    ENTERPRISE,
    EDUCATION
};

/**
 * @enum ArtifactType
 * @brief Types of release artifacts
 */
enum class ArtifactType {
    INSTALLER,
    PORTABLE,
    DOCKER_IMAGE,
    SOURCE_CODE,
    DOCUMENTATION,
    TEST_REPORTS,
    DEBUG_SYMBOLS
};

/**
 * @struct Version
 * @brief Semantic versioning structure
 */
struct Version {
    int major = 1;
    int minor = 0;
    int patch = 0;
    std::string prerelease;
    std::string build_metadata;

    std::string toString() const;
    static Version fromString(const std::string& version_string);
    bool operator<(const Version& other) const;
    bool operator==(const Version& other) const;
};

/**
 * @struct ReleaseArtifact
 * @brief Release artifact configuration
 */
struct ReleaseArtifact {
    std::string name;
    ArtifactType type;
    std::string file_path;
    std::string checksum;
    std::string signature;
    long file_size_bytes = 0;
    std::map<std::string, std::string> metadata;
    std::vector<std::string> supported_platforms;
    std::vector<std::string> required_components;
};

/**
 * @struct ReleaseNotes
 * @brief Release notes and changelog
 */
struct ReleaseNotes {
    std::string title;
    std::string summary;
    std::vector<std::string> features;
    std::vector<std::string> improvements;
    std::vector<std::string> bug_fixes;
    std::vector<std::string> known_issues;
    std::vector<std::string> breaking_changes;
    std::map<std::string, std::string> upgrade_instructions;
    std::vector<std::string> dependencies;
    std::string system_requirements;
};

/**
 * @struct ReleaseConfig
 * @brief Complete release configuration
 */
struct ReleaseConfig {
    Version version;
    ReleaseType type = ReleaseType::PATCH;
    ReleaseChannel channel = ReleaseChannel::STABLE;
    std::string codename;
    std::chrono::system_clock::time_point release_date;
    std::chrono::system_clock::time_point support_until;
    bool auto_generate_notes = true;
    bool sign_artifacts = true;
    bool run_security_scan = true;
    bool create_backups = true;
    std::vector<ReleaseArtifact> artifacts;
    ReleaseNotes release_notes;
    std::map<std::string, std::string> distribution_channels;
    std::vector<std::string> notification_channels;
    std::vector<std::string> approval_required;
};

/**
 * @struct ReleaseResult
 * @brief Results from release operations
 */
struct ReleaseResult {
    bool success = false;
    std::string release_id;
    std::string release_url;
    std::vector<std::string> published_artifacts;
    std::map<std::string, std::string> deployment_urls;
    double total_time_seconds = 0.0;
    std::vector<std::string> warnings;
    std::vector<std::string> errors;
    std::map<std::string, std::string> metrics;
};

/**
 * @struct RollbackResult
 * @brief Results from rollback operations
 */
struct RollbackResult {
    bool success = false;
    std::string rollback_id;
    Version rollback_to_version;
    std::chrono::system_clock::time_point rollback_time;
    std::vector<std::string> rolled_back_components;
    std::map<std::string, std::string> status;
    std::vector<std::string> warnings;
};

/**
 * @class ReleaseAutomationSystem
 * @brief Complete release automation and version management system
 */
class ReleaseAutomationSystem {
public:
    /**
     * @brief Constructor for release automation system
     * @param config_path Path to configuration file
     */
    explicit ReleaseAutomationSystem(const std::string& config_path = "");

    /**
     * @brief Destructor
     */
    virtual ~ReleaseAutomationSystem() = default;

    /**
     * @brief Create new release
     * @param config Release configuration
     * @return Release result
     */
    virtual ReleaseResult createRelease(const ReleaseConfig& config);

    /**
     * @brief Rollback to previous version
     * @param target_version Target version to rollback to
     * @return Rollback result
     */
    virtual RollbackResult rollbackRelease(const Version& target_version);

    /**
     * @brief Get next version number
     * @param release_type Type of release
     * @param current_version Current version
     * @return Next version
     */
    virtual Version getNextVersion(
        ReleaseType release_type,
        const Version& current_version = Version{}
    );

    /**
     * @brief Generate release notes
     * @param from_version Starting version
     * @param to_version Ending version
     * @return Generated release notes
     */
    virtual ReleaseNotes generateReleaseNotes(
        const Version& from_version,
        const Version& to_version
    );

    /**
     * @brief Create release artifacts
     * @param config Release configuration
     * @return List of created artifacts
     */
    virtual std::vector<ReleaseArtifact> createArtifacts(
        const ReleaseConfig& config
    );

    /**
     * @brief Sign artifacts
     * @param artifacts List of artifacts to sign
     * @return Signing success status
     */
    virtual bool signArtifacts(std::vector<ReleaseArtifact>& artifacts);

    /**
     * @brief Publish release to distribution channels
     * @param release_id Release identifier
     * @param channels Distribution channels
     * @return Publishing result
     */
    virtual ReleaseResult publishRelease(
        const std::string& release_id,
        const std::vector<std::string>& channels = {}
    );

    /**
     * @brief Get release status
     * @param release_id Release identifier
     * @return Release status information
     */
    virtual std::map<std::string, std::variant<std::string, int, bool>> getReleaseStatus(
        const std::string& release_id
    );

    /**
     * @brief List all releases
     * @param channel Release channel filter
     * @param limit Result limit
     * @return List of releases
     */
    virtual std::vector<std::map<std::string, std::variant<std::string, int, bool>>> listReleases(
        ReleaseChannel channel = ReleaseChannel::STABLE,
        int limit = 50
    );

    /**
     * @brief Download release artifact
     * @param release_id Release identifier
     * @param artifact_name Artifact name
     * @param download_path Download path
     * @return Download success status
     */
    virtual bool downloadArtifact(
        const std::string& release_id,
        const std::string& artifact_name,
        const std::string& download_path
    );

    /**
     * @brief Verify artifact integrity
     * @param artifact Artifact to verify
     * @return Verification result
     */
    virtual std::pair<bool, std::string> verifyArtifact(const ReleaseArtifact& artifact);

    /**
     * @brief Schedule automatic release
     * @param config Release configuration
     * @param schedule_time Scheduled release time
     * @return Schedule success status
     */
    virtual bool scheduleRelease(
        const ReleaseConfig& config,
        const std::chrono::system_clock::time_point& schedule_time
    );

    /**
     * @brief Get release statistics
     * @param period_days Time period in days
     * @return Release statistics
     */
    virtual std::map<std::string, std::variant<int, double>> getReleaseStatistics(
        int period_days = 30
    );

    /**
     * @brief Set progress callback
     * @param callback Progress reporting function
     */
    void setProgressCallback(std::function<void(const std::string&, int)> callback);

    /**
     * @brief Set notification callback
     * @param callback Notification function
     */
    void setNotificationCallback(std::function<void(const std::string&, const std::string&)> callback);

protected:
    std::string config_path_;
    std::function<void(const std::string&, int)> progress_callback_;
    std::function<void(const std::string&, const std::string&)> notification_callback_;
    std::map<std::string, ReleaseConfig> release_history_;
    std::map<std::string, ReleaseResult> active_releases_;

    /**
     * @brief Initialize release system
     */
    virtual void initialize();

    /**
     * @brief Load configuration from file
     * @param config_path Path to configuration file
     */
    virtual void loadConfiguration(const std::string& config_path);

    /**
     * @brief Validate release configuration
     * @param config Release configuration
     * @return Validation result and errors
     */
    virtual std::pair<bool, std::vector<std::string>> validateReleaseConfig(
        const ReleaseConfig& config
    );

    /**
     * @brief Get current version from repository
     * @return Current version
     */
    virtual Version getCurrentVersion();

    /**
     * @brief Update version in repository
     * @param version New version
     * @return Update success status
     */
    virtual bool updateVersion(const Version& version);

    /**
     * @brief Create release branch
     * @param version Release version
     * @return Branch creation result
     */
    virtual std::pair<bool, std::string> createReleaseBranch(const Version& version);

    /**
     * @brief Tag release in repository
     * @param version Release version
     * @return Tag creation result
     */
    virtual std::pair<bool, std::string> createReleaseTag(const Version& version);

    /**
     * @brief Build application for release
     * @param config Release configuration
     * @return Build result
     */
    virtual std::pair<bool, std::string> buildRelease(const ReleaseConfig& config);

    /**
     * @brief Run tests for release
     * @param config Release configuration
     * @return Test result
     */
    virtual std::pair<bool, std::string> runReleaseTests(const ReleaseConfig& config);

    /**
     * @brief Generate changelog
     * @param from_version Starting version
     * @param to_version Ending version
     * @return Changelog content
     */
    virtual std::string generateChangelog(
        const Version& from_version,
        const Version& to_version
    );

    /**
     * @brief Create installer package
     * @param config Release configuration
     * @return Installer artifact
     */
    virtual ReleaseArtifact createInstaller(const ReleaseConfig& config);

    /**
     * @brief Create portable package
     * @param config Release configuration
     * @return Portable artifact
     */
    virtual ReleaseArtifact createPortablePackage(const ReleaseConfig& config);

    /**
     * @brief Create Docker image
     * @param config Release configuration
     * @return Docker artifact
     */
    virtual ReleaseArtifact createDockerImage(const ReleaseConfig& config);

    /**
     * @brief Publish to GitHub Releases
     * @param release_id Release identifier
     * @return Publishing result
     */
    virtual ReleaseResult publishToGitHub(const std::string& release_id);

    /**
     * @brief Publish to Docker Hub
     * @param release_id Release identifier
     * @return Publishing result
     */
    virtual ReleaseResult publishToDockerHub(const std::string& release_id);

    /**
     * @brief Publish to package managers
     * @param release_id Release identifier
     * @return Publishing result
     */
    virtual ReleaseResult publishToPackageManagers(const std::string& release_id);

    /**
     * @brief Send release notifications
     * @param release_id Release identifier
     * @param channels Notification channels
     */
    virtual void sendNotifications(
        const std::string& release_id,
        const std::vector<std::string>& channels
    );

private:
    std::map<std::string, std::string> release_cache_;
    std::vector<std::pair<std::chrono::system_clock::time_point, ReleaseConfig>> scheduled_releases_;

    /**
     * @brief Calculate artifact checksum
     * @param file_path File path
     * @return Checksum string
     */
    std::string calculateChecksum(const std::string& file_path);

    /**
     * @brief Sign artifact with GPG
     * @param artifact Artifact to sign
     * @return Signature string
     */
    std::string signArtifact(const ReleaseArtifact& artifact);

    /**
     * @brief Verify artifact signature
     * @param artifact Artifact to verify
     * @param signature Signature to verify against
     * @return Verification result
     */
    bool verifySignature(const ReleaseArtifact& artifact, const std::string& signature);

    /**
     * @brief Create release backup
     * @param release_id Release identifier
     * @return Backup path
     */
    std::string createReleaseBackup(const std::string& release_id);

    /**
     * @brief Restore from release backup
     * @param backup_path Backup path
     * @return Restore success status
     */
    bool restoreReleaseBackup(const std::string& backup_path);

    /**
     * @brief Generate release metrics
     * @param release_result Release result
     * @return Release metrics
     */
    std::map<std::string, std::string> generateReleaseMetrics(
        const ReleaseResult& release_result
    );

    /**
     * @brief Cleanup temporary files
     * @param temp_files List of temporary files
     */
    void cleanupTempFiles(const std::vector<std::string>& temp_files);
};

} // namespace TurboSnail::Infrastructure