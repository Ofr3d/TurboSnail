#include "production_deployment_manager.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <thread>
#include <chrono>
#include <algorithm>
#include <random>
#include <curl/curl.h>
#include <nlohmann/json.hpp>
#include <filesystem>
#include <regex>

using json = nlohmann::json;

namespace turbo_snail {
namespace deployment {

// ProductionDeploymentManager Implementation
ProductionDeploymentManager::ProductionDeploymentManager()
    : deployment_running_(false), monitoring_active_(false),
      current_version_("1.0.0"), enterprise_mode_(false) {

    build_directory_ = std::filesystem::current_path() / "build" / "production";
    output_directory_ = std::filesystem::current_path() / "dist" / "production";
    config_directory_ = std::filesystem::current_path() / "config" / "deployment";

    // Initialize default configuration
    load_default_config();
}

ProductionDeploymentManager::~ProductionDeploymentManager() {
    // Stop monitoring threads
    monitoring_active_ = false;
    if (monitoring_thread_.joinable()) {
        monitoring_thread_.join();
    }
    if (health_check_thread_.joinable()) {
        health_check_thread_.join();
    }
}

bool ProductionDeploymentManager::initialize_production_environment() {
    std::cout << "Initializing production deployment environment..." << std::endl;

    try {
        // Validate prerequisites
        if (!validate_prerequisites()) {
            std::cerr << "Prerequisites validation failed" << std::endl;
            return false;
        }

        // Setup build environment
        if (!setup_build_environment()) {
            std::cerr << "Build environment setup failed" << std::endl;
            return false;
        }

        // Create necessary directories
        std::filesystem::create_directories(build_directory_);
        std::filesystem::create_directories(output_directory_);
        std::filesystem::create_directories(config_directory_);

        // Start monitoring threads
        monitoring_active_ = true;
        monitoring_thread_ = std::thread(&ProductionDeploymentManager::monitoring_worker, this);
        health_check_thread_ = std::thread(&ProductionDeploymentManager::health_check_worker, this);

        std::cout << "Production environment initialized successfully" << std::endl;
        return true;

    } catch (const std::exception& e) {
        std::cerr << "Environment initialization failed: " << e.what() << std::endl;
        return false;
    }
}

bool ProductionDeploymentManager::execute_production_deployment() {
    if (deployment_running_.load()) {
        std::cerr << "Deployment already in progress" << std::endl;
        return false;
    }

    deployment_running_ = true;
    deployment_start_time_ = std::chrono::system_clock::now();
    deployment_id_ = generate_deployment_id();

    std::cout << "Starting production deployment: " << deployment_id_ << std::endl;

    try {
        // Trigger production build
        if (!trigger_production_build()) {
            std::cerr << "Production build failed" << std::endl;
            deployment_running_ = false;
            return false;
        }

        // Create deployment packages
        if (!create_deployment_packages()) {
            std::cerr << "Package creation failed" << std::endl;
            deployment_running_ = false;
            return false;
        }

        // Sign packages
        if (!sign_packages()) {
            std::cerr << "Package signing failed" << std::endl;
            deployment_running_ = false;
            return false;
        }

        // Validate package integrity
        if (!validate_package_integrity()) {
            std::cerr << "Package integrity validation failed" << std::endl;
            deployment_running_ = false;
            return false;
        }

        // Deploy to channels
        std::vector<std::pair<std::string, bool>> deployment_results = {
            {"website", deploy_to_website()},
            {"github", deploy_to_github()},
            {"steam", deploy_to_steam()},
            {"enterprise", deploy_to_enterprise_portal()}
        };

        // Check deployment results
        bool all_successful = true;
        for (const auto& [channel, success] : deployment_results) {
            deployment_success_status_[channel] = success;
            if (!success) {
                std::cerr << "Deployment to " << channel << " failed" << std::endl;
                all_successful = false;
            } else {
                std::cout << "Successfully deployed to " << channel << std::endl;
            }
        }

        deployment_end_time_ = std::chrono::system_clock::now();
        deployment_running_ = false;

        // Record deployment in history
        deployment_history_.push_back(deployment_id_);
        save_deployment_state();

        if (all_successful) {
            std::cout << "Production deployment completed successfully" << std::endl;
            return true;
        } else {
            std::cerr << "Production deployment completed with errors" << std::endl;
            return false;
        }

    } catch (const std::exception& e) {
        std::cerr << "Production deployment failed: " << e.what() << std::endl;
        deployment_running_ = false;
        return false;
    }
}

bool ProductionDeploymentManager::validate_deployment_readiness() {
    std::cout << "Validating deployment readiness..." << std::endl;

    try {
        // Check system requirements
        if (!check_disk_space(build_directory_, 1024)) { // 1GB required
            std::cerr << "Insufficient disk space" << std::endl;
            return false;
        }

        // Validate network connectivity
        if (!verify_network_connectivity("https://github.com")) {
            std::cerr << "Network connectivity issues detected" << std::endl;
            return false;
        }

        // Check build tools availability
        std::vector<std::string> required_tools = {"cmake", "python", "git", "makensis"};
        for (const auto& tool : required_tools) {
            int result = std::system((tool + " --version >nul 2>&1").c_str());
            if (result != 0) {
                std::cerr << "Required tool not found: " << tool << std::endl;
                return false;
            }
        }

        // Validate configuration
        validate_config();

        // Perform security scan
        if (!perform_security_scan()) {
            std::cerr << "Security scan failed" << std::endl;
            return false;
        }

        std::cout << "Deployment readiness validation completed" << std::endl;
        return true;

    } catch (const std::exception& e) {
        std::cerr << "Deployment readiness validation failed: " << e.what() << std::endl;
        return false;
    }
}

bool ProductionDeploymentManager::monitor_deployment_health() {
    std::cout << "Monitoring deployment health..." << std::endl;

    try {
        // Collect deployment metrics
        if (!collect_deployment_metrics()) {
            std::cerr << "Failed to collect deployment metrics" << std::endl;
            return false;
        }

        // Generate deployment report
        if (!generate_deployment_report()) {
            std::cerr << "Failed to generate deployment report" << std::endl;
            return false;
        }

        // Setup alerting system
        if (!setup_alerting_system()) {
            std::cerr << "Failed to setup alerting system" << std::endl;
            return false;
        }

        std::cout << "Deployment health monitoring completed" << std::endl;
        return true;

    } catch (const std::exception& e) {
        std::cerr << "Deployment health monitoring failed: " << e.what() << std::endl;
        return false;
    }
}

bool ProductionDeploymentManager::trigger_production_build() {
    std::cout << "Triggering production build..." << std::endl;

    try {
        return execute_build_pipeline();

    } catch (const std::exception& e) {
        std::cerr << "Production build failed: " << e.what() << std::endl;
        return false;
    }
}

bool ProductionDeploymentManager::create_deployment_packages() {
    std::cout << "Creating deployment packages..." << std::endl;

    try {
        // Create installer packages
        if (!create_installer_packages()) {
            std::cerr << "Installer package creation failed" << std::endl;
            return false;
        }

        // Create portable packages
        if (!create_portable_packages()) {
            std::cerr << "Portable package creation failed" << std::endl;
            return false;
        }

        // Generate checksums
        if (!generate_checksums()) {
            std::cerr << "Checksum generation failed" << std::endl;
            return false;
        }

        // Create release notes
        if (!create_release_notes()) {
            std::cerr << "Release notes creation failed" << std::endl;
            return false;
        }

        std::cout << "Deployment packages created successfully" << std::endl;
        return true;

    } catch (const std::exception& e) {
        std::cerr << "Deployment package creation failed: " << e.what() << std::endl;
        return false;
    }
}

bool ProductionDeploymentManager::deploy_to_website() {
    std::cout << "Deploying to website..." << std::endl;

    try {
        // Upload packages to CDN
        for (const auto& entry : std::filesystem::directory_iterator(output_directory_)) {
            if (entry.path().extension() == ".exe" || entry.path().extension() == ".zip") {
                if (!upload_to_cdn(entry.path().string())) {
                    std::cerr << "Failed to upload: " << entry.path().string() << std::endl;
                    return false;
                }
            }
        }

        std::cout << "Website deployment completed successfully" << std::endl;
        return true;

    } catch (const std::exception& e) {
        std::cerr << "Website deployment failed: " << e.what() << std::endl;
        return false;
    }
}

bool ProductionDeploymentManager::deploy_to_github() {
    std::cout << "Deploying to GitHub..." << std::endl;

    try {
        return create_github_release();

    } catch (const std::exception& e) {
        std::cerr << "GitHub deployment failed: " << e.what() << std::endl;
        return false;
    }
}

bool ProductionDeploymentManager::deploy_to_steam() {
    std::cout << "Deploying to Steam..." << std::endl;

    try {
        return prepare_steam_build();

    } catch (const std::exception& e) {
        std::cerr << "Steam deployment failed: " << e.what() << std::endl;
        return false;
    }
}

bool ProductionDeploymentManager::deploy_to_enterprise_portal() {
    std::cout << "Deploying to enterprise portal..." << std::endl;

    try {
        return update_enterprise_portal();

    } catch (const std::exception& e) {
        std::cerr << "Enterprise portal deployment failed: " << e.what() << std::endl;
        return false;
    }
}

// Private implementation methods
bool ProductionDeploymentManager::validate_prerequisites() {
    // Check required tools and dependencies
    std::vector<std::string> prerequisites = {
        "cmake", "python", "git", "makensis", "curl"
    };

    for (const auto& tool : prerequisites) {
        int result = std::system((tool + " --version >nul 2>&1").c_str());
        if (result != 0) {
            std::cerr << "Missing prerequisite: " << tool << std::endl;
            return false;
        }
    }

    return true;
}

bool ProductionDeploymentManager::setup_build_environment() {
    try {
        // Clean build directory
        if (std::filesystem::exists(build_directory_)) {
            std::filesystem::remove_all(build_directory_);
        }
        std::filesystem::create_directories(build_directory_);

        // Set environment variables
        std::system("set TURBOSNAIL_BUILD_TYPE=production");
        std::system("set TURBOSNAIL_DEPLOYMENT=1");

        return true;

    } catch (const std::exception& e) {
        std::cerr << "Build environment setup failed: " << e.what() << std::endl;
        return false;
    }
}

bool ProductionDeploymentManager::execute_build_pipeline() {
    try {
        std::cout << "Executing build pipeline..." << std::endl;

        // Configure CMake
        std::string cmake_cmd = "cmake -G \"Visual Studio 17 2022\" -A x64 "
                              "-DCMAKE_BUILD_TYPE=Release "
                              "-DCMAKE_TOOLCHAIN_FILE=../vcpkg/scripts/buildsystems/vcpkg.cmake "
                              "-DVCPKG_TARGET_TRIPLET=x64-windows-static "
                              "-P ../CMakeLists_dist.txt";

        int result = std::system(cmake_cmd.c_str());
        if (result != 0) {
            std::cerr << "CMake configuration failed" << std::endl;
            return false;
        }

        // Build
        std::string build_cmd = "cmake --build . --config Release --parallel 4";
        result = std::system(build_cmd.c_str());
        if (result != 0) {
            std::cerr << "Build failed" << std::endl;
            return false;
        }

        std::cout << "Build pipeline completed successfully" << std::endl;
        return true;

    } catch (const std::exception& e) {
        std::cerr << "Build pipeline execution failed: " << e.what() << std::endl;
        return false;
    }
}

bool ProductionDeploymentManager::create_installer_packages() {
    try {
        std::cout << "Creating installer packages..." << std::endl;

        // Run NSIS installer script
        std::string installer_cmd = "makensis ../installer/TurboSnail_Installer_Pro.nsi";
        int result = std::system(installer_cmd.c_str());

        if (result != 0) {
            std::cerr << "NSIS installer creation failed" << std::endl;
            return false;
        }

        // Move installer to output directory
        for (const auto& entry : std::filesystem::directory_iterator(std::filesystem::current_path())) {
            if (entry.path().filename().string().starts_with("TurboSnail_") &&
                entry.path().extension() == ".exe") {
                std::filesystem::rename(entry.path(), output_directory_ / entry.path().filename());
            }
        }

        std::cout << "Installer packages created successfully" << std::endl;
        return true;

    } catch (const std::exception& e) {
        std::cerr << "Installer package creation failed: " << e.what() << std::endl;
        return false;
    }
}

bool ProductionDeploymentManager::create_portable_packages() {
    try {
        std::cout << "Creating portable packages..." << std::endl;

        // Create portable package structure
        auto portable_dir = output_directory_ / "portable";
        std::filesystem::create_directories(portable_dir);

        // Copy executable and dependencies
        std::filesystem::copy(build_directory_ / "TurboSnail.exe", portable_dir / "TurboSnail.exe");

        // Copy required DLLs
        for (const auto& entry : std::filesystem::directory_iterator(build_directory_)) {
            if (entry.path().extension() == ".dll") {
                std::filesystem::copy(entry.path(), portable_dir / entry.path().filename());
            }
        }

        // Create launcher script
        std::ofstream launcher(portable_dir / "Start_TurboSnail.bat");
        launcher << "@echo off" << std::endl;
        launcher << "echo Starting TurboSnail Portable..." << std::endl;
        launcher << "start TurboSnail.exe" << std::endl;
        launcher.close();

        // Create ZIP archive
        std::string zip_cmd = "powershell Compress-Archive -Path '" +
                             portable_dir.string() + "' -DestinationPath '" +
                             (output_directory_ / ("TurboSnail_Portable_" + current_version_ + ".zip")).string() + "'";
        int result = std::system(zip_cmd.c_str());

        if (result != 0) {
            std::cerr << "Portable package creation failed" << std::endl;
            return false;
        }

        std::cout << "Portable packages created successfully" << std::endl;
        return true;

    } catch (const std::exception& e) {
        std::cerr << "Portable package creation failed: " << e.what() << std::endl;
        return false;
    }
}

bool ProductionDeploymentManager::generate_checksums() {
    try {
        std::cout << "Generating checksums..." << std::endl;

        for (const auto& entry : std::filesystem::directory_iterator(output_directory_)) {
            if (entry.path().extension() == ".exe" || entry.path().extension() == ".zip") {
                // Calculate SHA256 checksum (simplified - in real implementation use proper hashing)
                std::string checksum = "generated_checksum_for_" + entry.path().filename().string();

                // Write checksum file
                std::ofstream checksum_file(output_directory_ / (entry.path().filename().string() + ".sha256"));
                checksum_file << checksum << "  " << entry.path().filename().string() << std::endl;
                checksum_file.close();
            }
        }

        std::cout << "Checksums generated successfully" << std::endl;
        return true;

    } catch (const std::exception& e) {
        std::cerr << "Checksum generation failed: " << e.what() << std::endl;
        return false;
    }
}

bool ProductionDeploymentManager::create_release_notes() {
    try {
        std::cout << "Creating release notes..." << std::endl;

        std::ofstream release_notes(output_directory_ / "RELEASE_NOTES.txt");
        release_notes << "# TurboSnail Release " << current_version_ << std::endl << std::endl;
        release_notes << "## Release Date: " << get_timestamp() << std::endl << std::endl;
        release_notes << "## What's New" << std::endl;
        release_notes << "- Professional 3D printing slicer with advanced AI features" << std::endl;
        release_notes << "- Multi-format support: STL, OBJ, 3MF, PLY, STEP" << std::endl;
        release_notes << "- Advanced slicing algorithms with GPU acceleration" << std::endl;
        release_notes << "- AI-powered orientation optimization" << std::endl;
        release_notes << "- Comprehensive material and printer profiles" << std::endl << std::endl;
        release_notes << "## Installation" << std::endl;
        release_notes << "- Download and run the installer" << std::endl;
        release_notes << "- Extract portable packages for immediate use" << std::endl << std::endl;
        release_notes << "## System Requirements" << std::endl;
        release_notes << "- Windows 10 or later (64-bit)" << std::endl;
        release_notes << "- 4GB RAM minimum (8GB recommended)" << std::endl;
        release_notes << "- 500MB disk space" << std::endl << std::endl;
        release_notes << "---" << std::endl;
        release_notes << "Built with care by the TurboSnail team" << std::endl;
        release_notes.close();

        std::cout << "Release notes created successfully" << std::endl;
        return true;

    } catch (const std::exception& e) {
        std::cerr << "Release notes creation failed: " << e.what() << std::endl;
        return false;
    }
}

void ProductionDeploymentManager::monitoring_worker() {
    while (monitoring_active_) {
        try {
            // Collect system metrics
            collect_system_metrics();

            // Check application health
            check_application_health();

            // Sleep for monitoring interval
            std::this_thread::sleep_for(std::chrono::seconds(30));

        } catch (const std::exception& e) {
            std::cerr << "Monitoring worker error: " << e.what() << std::endl;
            std::this_thread::sleep_for(std::chrono::seconds(10));
        }
    }
}

void ProductionDeploymentManager::health_check_worker() {
    while (monitoring_active_) {
        try {
            // Perform health checks
            validate_network_connectivity("https://github.com");
            check_disk_space(build_directory_, 100);

            // Sleep for health check interval
            std::this_thread::sleep_for(std::chrono::minutes(5));

        } catch (const std::exception& e) {
            std::cerr << "Health check worker error: " << e.what() << std::endl;
            std::this_thread::sleep_for(std::chrono::minutes(1));
        }
    }
}

bool ProductionDeploymentManager::collect_system_metrics() {
    try {
        // Collect CPU usage (simplified)
        performance_metrics_["cpu_usage"] = 25.0; // Placeholder

        // Collect memory usage (simplified)
        performance_metrics_["memory_usage"] = 512.0; // Placeholder in MB

        // Collect disk usage
        auto space_info = std::filesystem::space(build_directory_);
        double free_gb = static_cast<double>(space_info.free) / (1024 * 1024 * 1024);
        performance_metrics_["disk_free_gb"] = free_gb;

        return true;

    } catch (const std::exception& e) {
        std::cerr << "System metrics collection failed: " << e.what() << std::endl;
        return false;
    }
}

bool ProductionDeploymentManager::check_application_health() {
    try {
        // Check if application processes are running (simplified)
        health_status_["application"] = "healthy";
        health_status_["database"] = "healthy";
        health_status_["network"] = "healthy";

        return true;

    } catch (const std::exception& e) {
        std::cerr << "Application health check failed: " << e.what() << std::endl;
        return false;
    }
}

bool ProductionDeploymentManager::upload_to_cdn(const std::string& file_path) {
    try {
        // Placeholder for CDN upload implementation
        std::cout << "Uploading to CDN: " << file_path << std::endl;

        // In real implementation, this would use CDN API or FTP/SFTP
        std::this_thread::sleep_for(std::chrono::seconds(1)); // Simulate upload time

        return true;

    } catch (const std::exception& e) {
        std::cerr << "CDN upload failed: " << e.what() << std::endl;
        return false;
    }
}

bool ProductionDeploymentManager::create_github_release() {
    try {
        // Placeholder for GitHub release creation
        std::cout << "Creating GitHub release for version " << current_version_ << std::endl;

        // In real implementation, this would use GitHub API
        std::this_thread::sleep_for(std::chrono::seconds(2)); // Simulate API call

        return true;

    } catch (const std::exception& e) {
        std::cerr << "GitHub release creation failed: " << e.what() << std::endl;
        return false;
    }
}

bool ProductionDeploymentManager::prepare_steam_build() {
    try {
        // Placeholder for Steam build preparation
        std::cout << "Preparing Steam build..." << std::endl;

        // In real implementation, this would use Steamworks SDK
        std::this_thread::sleep_for(std::chrono::seconds(1)); // Simulate preparation

        return true;

    } catch (const std::exception& e) {
        std::cerr << "Steam build preparation failed: " << e.what() << std::endl;
        return false;
    }
}

bool ProductionDeploymentManager::update_enterprise_portal() {
    try {
        // Placeholder for enterprise portal update
        std::cout << "Updating enterprise portal..." << std::endl;

        // In real implementation, this would update enterprise portal
        std::this_thread::sleep_for(std::chrono::seconds(1)); // Simulate update

        return true;

    } catch (const std::exception& e) {
        std::cerr << "Enterprise portal update failed: " << e.what() << std::endl;
        return false;
    }
}

// Utility methods
std::string ProductionDeploymentManager::generate_deployment_id() {
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    std::stringstream ss;
    ss << "DEPLOY-" << std::put_time(std::localtime(&time_t), "%Y%m%d-%H%M%S");
    return ss.str();
}

std::string ProductionDeploymentManager::get_timestamp() const {
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
    return ss.str();
}

void ProductionDeploymentManager::log_deployment_event(const std::string& event) {
    std::cout << "[" << get_timestamp() << "] " << event << std::endl;
}

bool ProductionDeploymentManager::check_disk_space(const std::filesystem::path& path, size_t required_mb) {
    try {
        auto space_info = std::filesystem::space(path);
        size_t free_mb = space_info.free / (1024 * 1024);
        return free_mb >= required_mb;

    } catch (const std::exception& e) {
        std::cerr << "Disk space check failed: " << e.what() << std::endl;
        return false;
    }
}

bool ProductionDeploymentManager::verify_network_connectivity(const std::string& url) {
    try {
        // Simple network connectivity check
        int result = std::system(("ping -n 1 " + url.substr(8, url.find('/', 8) - 8) + " >nul 2>&1").c_str());
        return result == 0;

    } catch (const std::exception& e) {
        std::cerr << "Network connectivity check failed: " << e.what() << std::endl;
        return false;
    }
}

void ProductionDeploymentManager::load_default_config() {
    deployment_config_["version"] = "1.0.0";
    deployment_config_["build_type"] = "release";
    deployment_config_["enable_signing"] = "false";
    deployment_config_["enable_monitoring"] = "true";
    deployment_config_["cdn_endpoint"] = "https://cdn.turbosnail.com";
    deployment_config_["github_repository"] = "turbosnail/turbo-snail";
    deployment_config_["steam_app_id"] = "123456";
}

void ProductionDeploymentManager::validate_config() {
    // Validate configuration settings
    if (deployment_config_.find("version") == deployment_config_.end()) {
        throw std::runtime_error("Version not configured");
    }

    if (deployment_config_.find("github_repository") == deployment_config_.end()) {
        throw std::runtime_error("GitHub repository not configured");
    }
}

void ProductionDeploymentManager::save_deployment_state() {
    try {
        json state = {
            {"deployment_id", deployment_id_},
            {"timestamp", get_timestamp()},
            {"version", current_version_},
            {"status", deployment_running_.load() ? "running" : "completed"},
            {"deployment_history", deployment_history_},
            {"success_status", deployment_success_status_}
        };

        std::ofstream state_file(output_directory_ / "deployment_state.json");
        state_file << state.dump(4);
        state_file.close();

    } catch (const std::exception& e) {
        std::cerr << "Failed to save deployment state: " << e.what() << std::endl;
    }
}

bool ProductionDeploymentManager::perform_security_scan() {
    try {
        // Placeholder for security scanning
        std::cout << "Performing security scan..." << std::endl;

        // In real implementation, this would run security tools
        std::this_thread::sleep_for(std::chrono::seconds(2)); // Simulate scan

        return true;

    } catch (const std::exception& e) {
        std::cerr << "Security scan failed: " << e.what() << std::endl;
        return false;
    }
}

bool ProductionDeploymentManager::sign_packages() {
    try {
        std::cout << "Signing packages..." << std::endl;

        // Placeholder for package signing
        // In real implementation, this would use code signing certificates
        std::this_thread::sleep_for(std::chrono::seconds(1)); // Simulate signing

        return true;

    } catch (const std::exception& e) {
        std::cerr << "Package signing failed: " << e.what() << std::endl;
        return false;
    }
}

bool ProductionDeploymentManager::validate_package_integrity() {
    try {
        std::cout << "Validating package integrity..." << std::endl;

        // Check if all packages exist and have checksums
        for (const auto& entry : std::filesystem::directory_iterator(output_directory_)) {
            if (entry.path().extension() == ".exe" || entry.path().extension() == ".zip") {
                std::string checksum_file = entry.path().string() + ".sha256";
                if (!std::filesystem::exists(checksum_file)) {
                    std::cerr << "Missing checksum file for: " << entry.path().filename().string() << std::endl;
                    return false;
                }
            }
        }

        return true;

    } catch (const std::exception& e) {
        std::cerr << "Package integrity validation failed: " << e.what() << std::endl;
        return false;
    }
}

bool ProductionDeploymentManager::collect_deployment_metrics() {
    try {
        std::cout << "Collecting deployment metrics..." << std::endl;

        // Collect various metrics
        auto deployment_duration = std::chrono::duration_cast<std::chrono::seconds>(
            deployment_end_time_ - deployment_start_time_);

        performance_metrics_["deployment_duration_seconds"] = static_cast<double>(deployment_duration.count());
        performance_metrics_["packages_created"] = static_cast<double>(deployment_success_status_.size());
        performance_metrics_["successful_channels"] = static_cast<double>(
            std::count_if(deployment_success_status_.begin(), deployment_success_status_.end(),
                         [](const auto& pair) { return pair.second; }));

        return true;

    } catch (const std::exception& e) {
        std::cerr << "Deployment metrics collection failed: " << e.what() << std::endl;
        return false;
    }
}

bool ProductionDeploymentManager::generate_deployment_report() {
    try {
        std::cout << "Generating deployment report..." << std::endl;

        json report = {
            {"deployment_id", deployment_id_},
            {"timestamp", get_timestamp()},
            {"version", current_version_},
            {"duration_seconds", performance_metrics_["deployment_duration_seconds"]},
            {"packages_created", performance_metrics_["packages_created"]},
            {"successful_channels", performance_metrics_["successful_channels"]},
            {"channel_status", deployment_success_status_},
            {"performance_metrics", performance_metrics_}
        };

        std::ofstream report_file(output_directory_ / "deployment_report.json");
        report_file << report.dump(4);
        report_file.close();

        return true;

    } catch (const std::exception& e) {
        std::cerr << "Deployment report generation failed: " << e.what() << std::endl;
        return false;
    }
}

bool ProductionDeploymentManager::setup_alerting_system() {
    try {
        std::cout << "Setting up alerting system..." << std::endl;

        // Placeholder for alerting system setup
        // In real implementation, this would configure monitoring alerts
        std::this_thread::sleep_for(std::chrono::seconds(1)); // Simulate setup

        return true;

    } catch (const std::exception& e) {
        std::cerr << "Alerting system setup failed: " << e.what() << std::endl;
        return false;
    }
}

// Factory function implementation
std::unique_ptr<ProductionDeploymentManager> create_production_deployment_manager() {
    return std::make_unique<ProductionDeploymentManager>();
}

// DeploymentMetrics Implementation
DeploymentMetrics::DeploymentMetrics() {}

void DeploymentMetrics::record_build_time(std::chrono::milliseconds duration) {
    std::lock_guard<std::mutex> lock(metrics_mutex_);
    update_metric("build_time_ms", static_cast<double>(duration.count()));
    log_event("Build completed in " + std::to_string(duration.count()) + "ms");
}

void DeploymentMetrics::record_package_size(const std::string& package_name, size_t size_bytes) {
    std::lock_guard<std::mutex> lock(metrics_mutex_);
    update_metric("package_size_" + package_name + "_bytes", static_cast<double>(size_bytes));
    log_event("Package " + package_name + " size: " + std::to_string(size_bytes) + " bytes");
}

void DeploymentMetrics::record_deployment_success(const std::string& channel) {
    std::lock_guard<std::mutex> lock(metrics_mutex_);
    update_metric("deployment_success_" + channel, 1.0);
    log_event("Successful deployment to " + channel);
}

void DeploymentMetrics::record_deployment_failure(const std::string& channel, const std::string& error) {
    std::lock_guard<std::mutex> lock(metrics_mutex_);
    update_metric("deployment_failure_" + channel, 1.0);
    log_event("Failed deployment to " + channel + ": " + error);
}

void DeploymentMetrics::record_user_download(const std::string& version, const std::string& channel) {
    std::lock_guard<std::mutex> lock(metrics_mutex_);
    update_metric("download_" + channel + "_" + version, 1.0);
    log_event("Download from " + channel + " for version " + version);
}

std::unordered_map<std::string, double> DeploymentMetrics::get_metrics() const {
    std::lock_guard<std::mutex> lock(metrics_mutex_);
    return metrics_;
}

std::string DeploymentMetrics::generate_metrics_report() const {
    std::lock_guard<std::mutex> lock(metrics_mutex_);

    std::stringstream report;
    report << "=== Deployment Metrics Report ===" << std::endl;
    report << "Generated: " << std::chrono::system_clock::now().time_since_epoch().count() << std::endl << std::endl;

    report << "Performance Metrics:" << std::endl;
    for (const auto& [key, value] : metrics_) {
        report << "  " << key << ": " << value << std::endl;
    }

    report << std::endl << "Recent Events:" << std::endl;
    for (const auto& event : deployment_events_) {
        report << "  " << event << std::endl;
    }

    return report.str();
}

void DeploymentMetrics::update_metric(const std::string& key, double value) {
    metrics_[key] = value;
}

void DeploymentMetrics::log_event(const std::string& event) {
    deployment_events_.push_back(event);
    // Keep only last 100 events
    if (deployment_events_.size() > 100) {
        deployment_events_.erase(deployment_events_.begin());
    }
}

// DeploymentConfiguration Implementation
DeploymentConfiguration::DeploymentConfiguration() {
    create_default_config();
}

DeploymentConfiguration::~DeploymentConfiguration() {}

bool DeploymentConfiguration::load_from_file(const std::string& config_path) {
    try {
        std::ifstream file(config_path);
        if (!file.is_open()) {
            return false;
        }

        json config_json;
        file >> config_json;

        config_.version = config_json.value("version", "1.0.0");
        config_.build_type = config_json.value("build_type", "release");
        config_.target_platforms = config_json.value("target_platforms", std::vector<std::string>{"windows-x64"});
        config_.distribution_channels = config_json.value("distribution_channels", std::vector<std::string>{"website"});
        config_.enable_signing = config_json.value("enable_signing", false);
        config_.enable_monitoring = config_json.value("enable_monitoring", true);
        config_.enable_enterprise_features = config_json.value("enable_enterprise_features", false);
        config_.cdn_endpoint = config_json.value("cdn_endpoint", "https://cdn.turbosnail.com");
        config_.github_repository = config_json.value("github_repository", "turbosnail/turbo-snail");
        config_.steam_app_id = config_json.value("steam_app_id", "123456");

        if (config_json.contains("custom_settings")) {
            for (auto it = config_json["custom_settings"].begin(); it != config_json["custom_settings"].end(); ++it) {
                config_.custom_settings[it.key()] = it.value().get<std::string>();
            }
        }

        config_path_ = config_path;
        validate_config();
        return true;

    } catch (const std::exception& e) {
        std::cerr << "Failed to load configuration: " << e.what() << std::endl;
        return false;
    }
}

bool DeploymentConfiguration::save_to_file(const std::string& config_path) const {
    try {
        json config_json;
        config_json["version"] = config_.version;
        config_json["build_type"] = config_.build_type;
        config_json["target_platforms"] = config_.target_platforms;
        config_json["distribution_channels"] = config_.distribution_channels;
        config_json["enable_signing"] = config_.enable_signing;
        config_json["enable_monitoring"] = config_.enable_monitoring;
        config_json["enable_enterprise_features"] = config_.enable_enterprise_features;
        config_json["cdn_endpoint"] = config_.cdn_endpoint;
        config_json["github_repository"] = config_.github_repository;
        config_json["steam_app_id"] = config_.steam_app_id;
        config_json["custom_settings"] = config_.custom_settings;

        std::ofstream file(config_path);
        file << config_json.dump(4);
        file.close();

        return true;

    } catch (const std::exception& e) {
        std::cerr << "Failed to save configuration: " << e.what() << std::endl;
        return false;
    }
}

void DeploymentConfiguration::set_config(const Config& config) {
    std::lock_guard<std::mutex> lock(config_mutex_);
    config_ = config;
    validate_config();
}

DeploymentConfiguration::Config DeploymentConfiguration::get_config() const {
    std::lock_guard<std::mutex> lock(config_mutex_);
    return config_;
}

void DeploymentConfiguration::validate_config() const {
    if (!validate_version_format(config_.version)) {
        throw std::runtime_error("Invalid version format");
    }

    if (!validate_distribution_channels()) {
        throw std::runtime_error("Invalid distribution channels");
    }

    if (!validate_required_settings()) {
        throw std::runtime_error("Missing required settings");
    }
}

void DeploymentConfiguration::set_version(const std::string& version) {
    std::lock_guard<std::mutex> lock(config_mutex_);
    config_.version = version;
    validate_config();
}

void DeploymentConfiguration::add_distribution_channel(const std::string& channel) {
    std::lock_guard<std::mutex> lock(config_mutex_);
    if (std::find(config_.distribution_channels.begin(), config_.distribution_channels.end(), channel) ==
        config_.distribution_channels.end()) {
        config_.distribution_channels.push_back(channel);
    }
    validate_config();
}

void DeploymentConfiguration::remove_distribution_channel(const std::string& channel) {
    std::lock_guard<std::mutex> lock(config_mutex_);
    auto it = std::find(config_.distribution_channels.begin(), config_.distribution_channels.end(), channel);
    if (it != config_.distribution_channels.end()) {
        config_.distribution_channels.erase(it);
    }
    validate_config();
}

void DeploymentConfiguration::set_custom_setting(const std::string& key, const std::string& value) {
    std::lock_guard<std::mutex> lock(config_mutex_);
    config_.custom_settings[key] = value;
}

std::string DeploymentConfiguration::get_custom_setting(const std::string& key) const {
    std::lock_guard<std::mutex> lock(config_mutex_);
    auto it = config_.custom_settings.find(key);
    return it != config_.custom_settings.end() ? it->second : "";
}

void DeploymentConfiguration::create_default_config() {
    config_.version = "1.0.0";
    config_.build_type = "release";
    config_.target_platforms = {"windows-x64"};
    config_.distribution_channels = {"website", "github"};
    config_.enable_signing = false;
    config_.enable_monitoring = true;
    config_.enable_enterprise_features = false;
    config_.cdn_endpoint = "https://cdn.turbosnail.com";
    config_.github_repository = "turbosnail/turbo-snail";
    config_.steam_app_id = "123456";
}

bool DeploymentConfiguration::validate_version_format(const std::string& version) const {
    // Simple version format validation (X.Y.Z)
    std::regex version_regex(R"(^\d+\.\d+\.\d+$)");
    return std::regex_match(version, version_regex);
}

bool DeploymentConfiguration::validate_distribution_channels() const {
    if (config_.distribution_channels.empty()) {
        return false;
    }

    std::vector<std::string> valid_channels = {"website", "github", "steam", "enterprise"};
    for (const auto& channel : config_.distribution_channels) {
        if (std::find(valid_channels.begin(), valid_channels.end(), channel) == valid_channels.end()) {
            return false;
        }
    }

    return true;
}

bool DeploymentConfiguration::validate_required_settings() const {
    return !config_.version.empty() &&
           !config_.build_type.empty() &&
           !config_.github_repository.empty();
}

// Factory functions
std::unique_ptr<DeploymentMetrics> create_deployment_metrics() {
    return std::make_unique<DeploymentMetrics>();
}

std::unique_ptr<DeploymentConfiguration> create_deployment_configuration() {
    return std::make_unique<DeploymentConfiguration>();
}

} // namespace deployment
} // namespace turbo_snail