#pragma once

#include "../enterprise_core.hpp"
#include <string>
#include <vector>
#include <map>
#include <memory>
#include <chrono>
#include <functional>

namespace turbo_snail {
namespace enterprise {

// Integration types
enum class IntegrationType {
    ERP_SYSTEM,
    MES_SYSTEM,
    PLM_SYSTEM,
    CRM_SYSTEM,
    SCM_SYSTEM,
    WMS_SYSTEM,
    QMS_SYSTEM,
    HRM_SYSTEM,
    BI_SYSTEM,
    ACCOUNTING_SYSTEM,
    INVENTORY_SYSTEM,
    PROCUREMENT_SYSTEM,
    PRODUCTION_SYSTEM,
    MAINTENANCE_SYSTEM,
    DOCUMENT_MANAGEMENT,
    PROJECT_MANAGEMENT,
    TIME_TRACKING,
    CUSTOM_SYSTEM
};

// Integration protocols
enum class IntegrationProtocol {
    REST_API,
    SOAP_API,
    WEBHOOK,
    MESSAGE_QUEUE,
    DATABASE_DIRECT,
    FILE_TRANSFER,
    EDI,
    XML_RPC,
    GraphQL,
    GRPC,
    WEBSOCKET,
    MQTT,
    AMQP,
    KAFKA,
    CUSTOM_PROTOCOL
};

// Data formats
enum class DataFormat {
    JSON,
    XML,
    CSV,
    XLSX,
    PDF,
    EDI,
    FIXED_WIDTH,
    PROTOBUF,
    AVRO,
    PARQUET,
    CUSTOM_FORMAT
};

// Integration status
enum class IntegrationStatus {
    CONNECTED,
    DISCONNECTED,
    ERROR,
    AUTHENTICATION_FAILED,
    CONFIGURATION_ERROR,
    RATE_LIMITED,
    MAINTENANCE,
    TESTING,
    DEPRECATED
};

// Sync modes
enum class SyncMode {
    ONE_WAY_PUSH,
    ONE_WAY_PULL,
    TWO_WAY_SYNC,
    EVENT_DRIVEN,
    SCHEDULED,
    REAL_TIME,
    BATCH,
    MANUAL
};

// ERP system types
enum class ERPType {
    SAP,
    ORACLE,
    MICROSOFT_DYNAMICS,
    INFOR,
    EPICOR,
    SAGE,
    NETSUITE,
    ODOR,
    QAD,
    SYSPRO,
    CUSTOM_ERP
};

// MES system types
enum class MESType {
    SIEMENS,
    ROCKWELL,
    WONDERWARE,
    GE_DIGITAL,
    AVEVA,
    PTC,
    SAP_ME,
    ORACLE_MES,
    CUSTOM_MES
};

// Integration connection
struct IntegrationConnection {
    std::string connection_id;
    std::string name;
    IntegrationType type;
    IntegrationProtocol protocol;
    std::string endpoint_url;
    std::string api_key;
    std::string username;
    std::string password;
    std::map<std::string, std::string> headers;
    std::map<std::string, std::string> parameters;
    int timeout_seconds = 30;
    bool ssl_enabled = true;
    std::string certificate_path;
    std::string private_key_path;
    IntegrationStatus status;
    std::chrono::system_clock::time_point last_connected;
    std::chrono::system_clock::time_point last_error;
    std::string error_message;
    bool is_active = true;
};

// Data mapping
struct DataMapping {
    std::string source_field;
    std::string target_field;
    std::string transformation_function;
    std::map<std::string, std::string> transformation_params;
    bool is_required = false;
    std::string default_value;
    std::string validation_rule;
};

// Integration endpoint
struct IntegrationEndpoint {
    std::string endpoint_id;
    std::string name;
    std::string url_path;
    std::string method;
    DataFormat request_format;
    DataFormat response_format;
    std::vector<DataMapping> field_mappings;
    std::map<std::string, std::string> required_parameters;
    std::map<std::string, std::string> optional_parameters;
    int rate_limit_per_minute = 60;
    bool requires_authentication = true;
    std::string description;
};

// Sync schedule
struct SyncSchedule {
    std::string schedule_id;
    std::string name;
    SyncMode mode;
    std::chrono::system_clock::time_point start_time;
    std::chrono::system_clock::time_point end_time;
    std::chrono::seconds interval;
    bool is_active = true;
    std::string cron_expression;
    std::map<std::string, std::string> parameters;
};

// Integration event
struct IntegrationEvent {
    std::string event_id;
    std::string event_type;
    std::string source_system;
    std::string target_system;
    std::chrono::system_clock::time_point timestamp;
    json payload;
    std::map<std::string, std::string> metadata;
    bool is_processed = false;
    std::string processing_result;
    std::chrono::system_clock::time_point processed_at;
};

// Integration log
struct IntegrationLog {
    std::string log_id;
    std::string integration_id;
    std::string endpoint_id;
    std::chrono::system_clock::time_point timestamp;
    std::string request_data;
    std::string response_data;
    int http_status_code = 0;
    long response_time_ms = 0;
    bool success = false;
    std::string error_message;
    std::string correlation_id;
};

// Integration manager interface
class IntegrationManager {
public:
    virtual ~IntegrationManager() = default;

    // Initialization
    virtual bool initialize(const EnterpriseConfig& config) = 0;
    virtual void shutdown() = 0;

    // Connection management
    virtual std::string create_connection(const IntegrationConnection& connection) = 0;
    virtual bool update_connection(const std::string& connection_id, const IntegrationConnection& connection) = 0;
    virtual bool delete_connection(const std::string& connection_id) = 0;
    virtual std::optional<IntegrationConnection> get_connection(const std::string& connection_id) const = 0;
    virtual std::vector<IntegrationConnection> get_connections_by_type(IntegrationType type) const = 0;
    virtual bool test_connection(const std::string& connection_id) = 0;
    virtual std::vector<IntegrationConnection> get_active_connections() const = 0;

    // ERP-specific integration
    virtual std::string configure_erp_system(ERPType erp_type, const std::map<std::string, std::string>& config) = 0;
    virtual bool sync_with_erp(const std::string& erp_connection_id, const std::vector<std::string>& data_types) = 0;
    virtual bool pull_erp_data(const std::string& erp_connection_id, const std::string& data_type,
                            const std::chrono::system_clock::time_point& start_date,
                            const std::chrono::system_clock::time_point& end_date) = 0;
    virtual bool push_to_erp(const std::string& erp_connection_id, const std::string& data_type, const json& data) = 0;
    virtual std::vector<std::string> get_available_erp_endpoints(ERPType erp_type) const = 0;

    // MES-specific integration
    virtual std::string configure_mes_system(MESType mes_type, const std::map<std::string, std::string>& config) = 0;
    virtual bool sync_with_mes(const std::string& mes_connection_id, const std::vector<std::string>& data_types) = 0;
    virtual bool send_production_order_to_mes(const std::string& mes_connection_id, const json& order_data) = 0;
    virtual bool receive_production_status_from_mes(const std::string& mes_connection_id,
                                                   std::vector<json>& status_updates) = 0;
    virtual bool get_equipment_status(const std::string& mes_connection_id,
                                   std::map<std::string, json>& equipment_status) = 0;

    // Endpoint management
    virtual std::string create_endpoint(const IntegrationEndpoint& endpoint) = 0;
    virtual bool update_endpoint(const std::string& endpoint_id, const IntegrationEndpoint& endpoint) = 0;
    virtual bool delete_endpoint(const std::string& endpoint_id) = 0;
    virtual std::optional<IntegrationEndpoint> get_endpoint(const std::string& endpoint_id) const = 0;
    virtual std::vector<IntegrationEndpoint> get_endpoints_by_connection(const std::string& connection_id) const = 0;

    // Data synchronization
    virtual std::string create_sync_schedule(const SyncSchedule& schedule) = 0;
    virtual bool update_sync_schedule(const std::string& schedule_id, const SyncSchedule& schedule) = 0;
    virtual bool delete_sync_schedule(const std::string& schedule_id) = 0;
    virtual bool execute_sync(const std::string& schedule_id) = 0;
    virtual std::vector<SyncSchedule> get_active_schedules() const = 0;
    virtual std::vector<SyncSchedule> get_schedules_by_connection(const std::string& connection_id) const = 0;

    // Data transformation and mapping
    virtual std::string create_data_mapping(const std::vector<DataMapping>& mappings,
                                          const std::string& source_system,
                                          const std::string& target_system) = 0;
    virtual bool transform_data(const std::string& mapping_id, const json& source_data, json& target_data) = 0;
    virtual bool validate_transformed_data(const std::string& mapping_id, const json& data) = 0;

    // Event handling
    virtual bool publish_event(const IntegrationEvent& event) = 0;
    virtual bool subscribe_to_events(const std::string& event_type,
                                   std::function<void(const IntegrationEvent&)> handler) = 0;
    virtual bool process_event_queue() = 0;
    virtual std::vector<IntegrationEvent> get_events_by_system(const std::string& system_name) const = 0;

    // Monitoring and logging
    virtual std::vector<IntegrationLog> get_integration_logs(const std::string& connection_id,
                                                           int limit = 100) const = 0;
    virtual std::map<std::string, int> get_integration_metrics() const = 0;
    virtual bool generate_integration_report(const std::string& output_path) const = 0;
    virtual bool alert_on_integration_failure(const std::string& connection_id, const std::string& error_message) = 0;

    // Error handling and recovery
    virtual bool handle_integration_error(const std::string& connection_id, const std::string& error) = 0;
    virtual bool retry_failed_integration(const std::string& log_id) = 0;
    virtual std::vector<IntegrationLog> get_failed_integrations() const = 0;

    // Configuration management
    virtual bool save_integration_config(const std::string& config_path) const = 0;
    virtual bool load_integration_config(const std::string& config_path) = 0;
    virtual bool validate_integration_config(const std::map<std::string, std::string>& config) const = 0;

    // Performance optimization
    virtual bool optimize_integration_performance() = 0;
    virtual bool enable_caching(const std::string& endpoint_id, const std::chrono::seconds& cache_duration) = 0;
    virtual bool enable_batch_processing(const std::string& connection_id, int batch_size) = 0;

    // Security and compliance
    virtual bool encrypt_integration_data(const std::string& connection_id, const std::string& data) const = 0;
    virtual bool decrypt_integration_data(const std::string& connection_id, const std::string& encrypted_data) const = 0;
    virtual bool log_integration_for_compliance(const std::string& connection_id, const std::string& action) = 0;

    // Advanced features
    virtual bool setup_webhook(const std::string& endpoint_id, const std::string& webhook_url) = 0;
    virtual bool configure_event_driven_integration(const std::string& source_system,
                                                   const std::string& target_system) = 0;
    virtual bool implement_fallback_mechanism(const std::string& connection_id,
                                            const std::string& fallback_strategy) = 0;
};

// Integration manager factory
std::unique_ptr<IntegrationManager> create_integration_manager();

} // namespace enterprise
} // namespace turbo_snail