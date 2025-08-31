#pragma once

#include "../core/geometry/geometry_types.hpp"
#include "../ai/optimization/genetic_optimizer.hpp"
#include "../ai/neural/path_predictor.hpp"
#include "../hardware/printer_communication.hpp"
#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <chrono>
#include <unordered_map>
#include <future>

namespace mako {
namespace cloud {

// Cloud service types and capabilities
enum class CloudService {
    MODEL_REPOSITORY,       // 3D model sharing and storage
    AI_TRAINING_CLUSTER,    // Distributed AI model training
    PRINT_ANALYTICS,        // Print success analytics
    COLLABORATION_HUB,      // Team collaboration features
    MARKETPLACE,            // Plugin and model marketplace
    COMPUTE_CLUSTER,        // High-performance computing
    BACKUP_STORAGE,         // Data backup and synchronization
    REAL_TIME_MONITORING    // Live printer monitoring
};

// User authentication and authorization
struct UserCredentials {
    std::string user_id;
    std::string username;
    std::string email;
    std::string access_token;
    std::string refresh_token;
    std::chrono::system_clock::time_point token_expiry;
    
    // User subscription and permissions
    std::string subscription_tier = "free"; // free, pro, enterprise
    std::vector<std::string> permissions;
    size_t storage_quota_gb = 5;
    size_t compute_quota_hours = 10;
    bool has_ai_access = false;
    bool has_collaboration_access = false;
};

// Cloud-stored 3D model metadata
struct CloudModel {
    std::string model_id;
    std::string name;
    std::string description;
    std::vector<std::string> tags;
    
    // File information
    std::string original_filename;
    size_t file_size_bytes = 0;
    std::string file_format = "STL";
    std::string download_url;
    std::string thumbnail_url;
    
    // Model properties
    geometry::Point3D dimensions;
    double volume_cm3 = 0.0;
    int triangle_count = 0;
    bool is_manifold = true;
    
    // Ownership and sharing
    std::string owner_id;
    bool is_public = false;
    bool is_commercial = false;
    std::string license = "CC BY-SA 4.0";
    std::vector<std::string> shared_with;
    
    // Analytics and usage
    int download_count = 0;
    int print_count = 0;
    double average_rating = 0.0;
    std::vector<std::string> print_success_stories;
    
    // AI optimization data
    bool has_ai_optimizations = false;
    std::vector<std::string> optimal_orientations;
    std::unordered_map<std::string, std::string> material_settings;
    
    // Timestamps
    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point updated_at;
    std::chrono::system_clock::time_point last_accessed;
};

// Distributed AI training job
struct CloudTrainingJob {
    std::string job_id;
    std::string job_name;
    std::string model_type = "neural_path_predictor"; // neural, genetic, reinforcement
    
    // Training configuration
    std::string training_dataset_id;
    int training_epochs = 100;
    double learning_rate = 0.001;
    int batch_size = 32;
    std::string optimization_algorithm = "adam";
    
    // Resource allocation
    int requested_gpu_count = 1;
    int requested_cpu_cores = 8;
    size_t requested_memory_gb = 16;
    double max_training_hours = 24.0;
    
    // Job status and progress
    enum class Status {
        QUEUED,
        ALLOCATING_RESOURCES,
        INITIALIZING,
        TRAINING,
        VALIDATING,
        COMPLETED,
        FAILED,
        CANCELLED
    } status = Status::QUEUED;
    
    double progress_percentage = 0.0;
    std::chrono::seconds elapsed_time{0};
    std::chrono::seconds estimated_remaining_time{0};
    
    // Training metrics
    double current_loss = 0.0;
    double best_validation_accuracy = 0.0;
    std::vector<double> loss_history;
    std::vector<double> accuracy_history;
    
    // Results
    std::string trained_model_url;
    std::string training_log_url;
    std::string performance_report_url;
    
    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point started_at;
    std::chrono::system_clock::time_point completed_at;
};

// Team collaboration workspace
struct CollaborationWorkspace {
    std::string workspace_id;
    std::string workspace_name;
    std::string description;
    
    // Member management
    std::string owner_id;
    std::vector<std::string> admin_ids;
    std::vector<std::string> member_ids;
    std::vector<std::string> viewer_ids;
    
    // Shared resources
    std::vector<std::string> shared_model_ids;
    std::vector<std::string> shared_print_profiles;
    std::vector<std::string> shared_ai_models;
    
    // Collaboration features
    std::vector<std::string> active_discussions;
    std::vector<std::string> shared_print_queues;
    bool enable_real_time_chat = true;
    bool enable_version_control = true;
    
    // Analytics
    int total_prints_completed = 0;
    double total_material_saved_percent = 0.0;
    double average_print_success_rate = 0.0;
    
    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point last_activity;
};

// Main cloud infrastructure interface
class MakoCloudService {
public:
    // Cloud service configuration
    struct CloudConfig {
        std::string api_endpoint = "https://api.makoslicer.com";
        std::string cdn_endpoint = "https://cdn.makoslicer.com";
        std::string websocket_endpoint = "wss://ws.makoslicer.com";
        
        // Authentication
        std::string client_id;
        std::string client_secret;
        bool auto_refresh_tokens = true;
        
        // Regional settings
        std::string preferred_region = "us-east-1";
        std::vector<std::string> fallback_regions = {"us-west-2", "eu-west-1"};
        
        // Performance and reliability
        double request_timeout_seconds = 30.0;
        int max_retry_attempts = 3;
        bool enable_compression = true;
        bool enable_caching = true;
        
        // Privacy and security
        bool encrypt_uploads = true;
        bool enable_analytics = true;
        bool share_anonymous_usage_data = false;
        
        // Sync settings
        bool enable_auto_sync = true;
        double sync_interval_minutes = 15.0;
        bool sync_on_wifi_only = false;
    };
    
    // Constructor and lifecycle
    MakoCloudService(const CloudConfig& config = CloudConfig{});
    ~MakoCloudService();
    
    // Authentication and user management
    std::future<bool> authenticate(const std::string& username, const std::string& password);
    std::future<bool> register_user(const std::string& username, 
                                   const std::string& email, 
                                   const std::string& password);
    bool is_authenticated() const;
    UserCredentials get_current_user() const;
    void logout();
    
    // Model repository services
    std::future<std::string> upload_model(const geometry::Mesh& model, 
                                         const CloudModel& metadata);
    std::future<geometry::Mesh> download_model(const std::string& model_id);
    std::future<std::vector<CloudModel>> search_models(const std::string& query, 
                                                      const std::vector<std::string>& filters = {});
    std::future<std::vector<CloudModel>> get_user_models();
    std::future<std::vector<CloudModel>> get_trending_models();
    std::future<bool> delete_model(const std::string& model_id);
    std::future<bool> share_model(const std::string& model_id, 
                                const std::vector<std::string>& user_ids);
    
    // AI training cluster services
    std::future<std::string> submit_training_job(const CloudTrainingJob& job_config);
    std::future<CloudTrainingJob> get_training_job_status(const std::string& job_id);
    std::future<std::vector<CloudTrainingJob>> get_user_training_jobs();
    std::future<bool> cancel_training_job(const std::string& job_id);
    std::future<ai::neural::PathPredictor> download_trained_model(const std::string& model_url);
    
    // Distributed computing services
    std::future<ai::GeneticOptimizer::OptimizationResult> request_cloud_optimization(
        const geometry::Mesh& model,
        const ai::GeneticOptimizer::OptimizationConfig& config);
    
    std::future<ai::neural::PredictionResult> request_cloud_prediction(
        const std::vector<ai::neural::PathFeature>& features);
    
    std::future<std::vector<algorithms::CriticalZone>> request_cloud_zone_analysis(
        const geometry::ToolPath& toolpath);
    
    // Collaboration services
    std::future<std::string> create_workspace(const std::string& name, 
                                             const std::string& description);
    std::future<CollaborationWorkspace> get_workspace(const std::string& workspace_id);
    std::future<std::vector<CollaborationWorkspace>> get_user_workspaces();
    std::future<bool> invite_to_workspace(const std::string& workspace_id, 
                                        const std::string& user_email);
    std::future<bool> share_model_to_workspace(const std::string& model_id, 
                                             const std::string& workspace_id);
    
    // Real-time printer monitoring
    std::future<bool> register_printer(const std::string& printer_name, 
                                     const hardware::PrinterStatus& initial_status);
    std::future<bool> update_printer_status(const std::string& printer_id, 
                                          const hardware::PrinterStatus& status);
    std::future<std::vector<hardware::PrinterStatus>> get_monitored_printers();
    void enable_real_time_printer_updates(bool enable);
    
    // Analytics and insights
    struct PrintAnalytics {
        int total_prints = 0;
        int successful_prints = 0;
        double success_rate = 0.0;
        double total_print_time_hours = 0.0;
        double total_material_used_kg = 0.0;
        double material_savings_percent = 0.0;
        std::unordered_map<std::string, int> material_usage_by_type;
        std::vector<std::string> most_printed_models;
        std::vector<std::string> optimization_recommendations;
    };
    
    std::future<PrintAnalytics> get_print_analytics();
    std::future<std::vector<std::string>> get_personalized_recommendations();
    
    // Backup and synchronization
    std::future<bool> backup_user_data();
    std::future<bool> restore_user_data(const std::string& backup_id);
    std::future<std::vector<std::string>> list_available_backups();
    void enable_auto_backup(bool enable, double interval_hours = 24.0);
    
    // Subscription and billing
    std::future<std::string> upgrade_subscription(const std::string& tier);
    std::future<double> get_current_usage();
    std::future<std::string> get_billing_information();
    
    // Event handling for real-time updates
    using ModelUpdateCallback = std::function<void(const CloudModel&)>;
    using TrainingProgressCallback = std::function<void(const CloudTrainingJob&)>;
    using PrinterStatusCallback = std::function<void(const hardware::PrinterStatus&)>;
    using CollaborationEventCallback = std::function<void(const std::string&)>;
    
    void set_model_update_callback(ModelUpdateCallback callback);
    void set_training_progress_callback(TrainingProgressCallback callback);
    void set_printer_status_callback(PrinterStatusCallback callback);
    void set_collaboration_event_callback(CollaborationEventCallback callback);
    
private:
    class Impl;
    std::unique_ptr<Impl> pimpl_;
    
    CloudConfig config_;
    UserCredentials current_user_;
    
    // Internal API helpers
    std::future<std::string> make_api_request(const std::string& endpoint, 
                                            const std::string& method = "GET",
                                            const std::string& data = "");
    std::future<std::vector<uint8_t>> download_binary_data(const std::string& url);
    std::future<bool> upload_binary_data(const std::string& url, 
                                       const std::vector<uint8_t>& data);
    
    // WebSocket connection for real-time updates
    void establish_websocket_connection();
    void handle_websocket_message(const std::string& message);
    
    // Token management
    std::future<bool> refresh_access_token();
    bool is_token_expired() const;
    
    // Error handling and retry logic
    std::future<std::string> retry_request_with_backoff(
        std::function<std::future<std::string>()> request_function);
};

// Cloud deployment and infrastructure management
namespace deployment {
    
    class CloudDeployment {
    public:
        enum class CloudProvider {
            AWS,
            GOOGLE_CLOUD,
            AZURE,
            DIGITAL_OCEAN
        };
        
        struct DeploymentConfig {
            CloudProvider provider = CloudProvider::AWS;
            std::string region = "us-east-1";
            
            // Scaling configuration
            bool enable_auto_scaling = true;
            int min_instances = 2;
            int max_instances = 50;
            double cpu_target_utilization = 70.0;
            
            // Database configuration
            std::string database_instance_type = "db.r5.large";
            bool enable_database_backup = true;
            int backup_retention_days = 7;
            
            // Storage configuration
            std::string storage_class = "STANDARD";
            bool enable_cdn = true;
            int cdn_cache_ttl_seconds = 3600;
            
            // Security configuration
            bool enable_waf = true;
            bool enable_ddos_protection = true;
            std::vector<std::string> allowed_ip_ranges;
        };
        
        CloudDeployment(const DeploymentConfig& config);
        
        // Infrastructure management
        std::future<bool> deploy_infrastructure();
        std::future<bool> update_infrastructure();
        std::future<bool> scale_infrastructure(int target_instances);
        std::future<std::string> get_deployment_status();
        
        // Monitoring and alerts
        void setup_monitoring_dashboards();
        void configure_alerting_rules();
        std::vector<std::string> get_active_alerts();
        
        // Cost optimization
        std::future<double> get_monthly_cost_estimate();
        std::vector<std::string> get_cost_optimization_recommendations();
        
    private:
        DeploymentConfig config_;
        std::string generate_terraform_config();
        std::string generate_kubernetes_manifests();
    };
    
    // Load balancing and traffic management
    class TrafficManager {
    public:
        void configure_load_balancer();
        void setup_cdn_distribution();
        void enable_geographic_routing();
        
        std::unordered_map<std::string, int> get_traffic_statistics();
        void apply_traffic_shaping_rules();
        
    private:
        void setup_health_checks();
        void configure_failover_rules();
    };
}

// Enterprise cloud features
namespace enterprise {
    
    class EnterpriseCloud {
    public:
        // Single sign-on integration
        bool configure_sso(const std::string& identity_provider);
        bool setup_active_directory_sync();
        
        // Advanced security
        void enable_private_cloud_deployment();
        void configure_vpc_networking();
        void setup_encryption_at_rest();
        void setup_encryption_in_transit();
        
        // Compliance and auditing
        void enable_audit_logging();
        void generate_compliance_reports();
        std::vector<std::string> get_gdpr_data_export();
        
        // Advanced analytics
        void setup_custom_dashboards();
        void configure_usage_analytics();
        void enable_predictive_capacity_planning();
        
    private:
        void setup_enterprise_security_policies();
        void configure_data_retention_policies();
    };
}

} // namespace cloud
} // namespace mako