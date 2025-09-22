#pragma once

#include <string>
#include <vector>
#include <map>
#include <memory>
#include <functional>
#include "../engine/multimat/multi_material_mesh.hpp"
#include "../engine/multimat/tool_change_optimizer.hpp"
#include "../engine/config/material_profile.hpp"

namespace turbo_snail {
namespace output {

// Printer multi-material capabilities
enum class MultiMaterialCapability {
    NONE,               // Single material only
    BASIC_MULTI_TOOL,    // Multiple tools but no advanced features
    AMS_COMPATIBLE,      // Bambu Lab AMS compatible
    MMU_COMPATIBLE,      // Prusa MMU compatible
    ADVANCED_MULTI_MAT   // Full multi-material support with advanced features
};

// Printer-specific multi-material configuration
struct PrinterMMConfig {
    std::string printer_name;
    std::string manufacturer;
    MultiMaterialCapability capability;
    int max_tools;
    std::vector<std::string> supported_materials;
    std::map<std::string, double> material_temperature_limits;

    // Tool-specific configuration
    struct ToolConfig {
        int tool_index;
        double nozzle_diameter;
        double max_temperature;
        std::string nozzle_material;  // brass, steel, hardened_steel, ruby
        bool is_active;
        double bowden_length;         // For MMU systems
        double filament_diameter;
    };

    std::vector<ToolConfig> tool_configs;

    // AMS/MMU specific settings
    struct AMSSpecific {
        int ams_slots;
        bool supports_filament_runout;
        bool supports_automatic_reloading;
        bool supports_humidity_monitoring;
        std::string ams_firmware_version;
        std::vector<std::string> supported_ams_commands;
    };

    struct MMUSpecific {
        int mmu_tools;
        bool supports_bowden_compensation;
        bool supports_selector_sensor;
        bool supports_idler_sensor;
        std::string mmu_firmware_version;
        std::vector<std::string> supported_mmu_commands;
    };

    std::unique_ptr<AMSSpecific> ams_config;
    std::unique_ptr<MMUSpecific> mmu_config;

    // Communication settings
    std::string connection_protocol;      // "usb", "network", "bluetooth"
    std::string connection_address;
    int connection_port;
    std::string api_key;
    bool requires_authentication;

    // Validation
    bool validate() const;
    std::vector<std::string> get_validation_errors() const;
};

// Multi-material printer status
struct PrinterMMStatus {
    bool is_connected;
    bool is_printing;
    bool has_error;
    std::string error_message;

    // Tool status
    std::map<int, bool> tool_ready;          // Tool is heated and ready
    std::map<int, double> tool_temperature; // Current temperature
    std::map<int, double> tool_target_temp;  // Target temperature
    std::map<int, bool> tool_loaded;         // Tool has filament loaded
    std::map<int, double> tool_filament_remaining; // Remaining filament in mm

    // AMS/MMU status
    struct AMSStatus {
        bool ams_detected;
        int active_slot;
        std::map<int, bool> slot_loaded;     // Filament loaded in slot
        std::map<int, double> slot_humidity;  // Humidity per slot
        std::map<int, std::string> slot_material; // Material in slot
        bool ams_error;
        std::string ams_error_message;
    };

    struct MMUStatus {
        bool mmu_detected;
        int active_tool;
        std::map<int, bool> tool_ready;      // Tool is ready for use
        bool selector_error;
        bool idler_error;
        bool filament_runout;
        std::string mmu_error_message;
    };

    std::unique_ptr<AMSStatus> ams_status;
    std::unique_ptr<MMUStatus> mmu_status;

    // Print job status
    int current_layer;
    int total_layers;
    double print_progress;                   // 0.0-1.0
    double estimated_time_remaining;
    std::string current_tool_name;

    // System status
    double bed_temperature;
    double bed_target_temperature;
    double chamber_temperature;
    bool door_open;
    bool filament_runout_detected;
};

// Multi-material command interface
struct MMCommand {
    std::string command_type;               // "tool_change", "load", "unload", "temperature", "query"
    std::string command;                    // Raw G-code command
    std::vector<std::string> parameters;    // Command parameters
    bool requires_response;                 // Wait for printer response
    int timeout_seconds;                    // Command timeout
    std::string expected_response;         // Expected response pattern

    // Callback for async execution
    std::function<void(bool, const std::string&)> completion_callback;
};

// Multi-material printer interface
class MultiMaterialPrinterInterface {
public:
    virtual ~MultiMaterialPrinterInterface() = default;

    // Connection management
    virtual bool connect(const PrinterMMConfig& config) = 0;
    virtual bool disconnect() = 0;
    virtual bool is_connected() const = 0;
    virtual PrinterMMStatus get_status() const = 0;

    // Tool management
    virtual bool change_tool(int from_tool, int to_tool) = 0;
    virtual bool load_filament(int tool_index) = 0;
    virtual bool unload_filament(int tool_index) = 0;
    virtual bool purge_tool(int tool_index, double purge_volume) = 0;

    // Temperature management
    virtual bool set_tool_temperature(int tool_index, double temperature) = 0;
    virtual bool set_bed_temperature(double temperature) = 0;
    virtual bool wait_for_temperature(int tool_index, double temperature) = 0;

    // AMS/MMU specific operations
    virtual bool select_ams_slot(int slot_index) = 0;
    virtual bool get_ams_status() = 0;
    virtual bool calibrate_ams() = 0;

    virtual bool select_mmu_tool(int tool_index) = 0;
    virtual bool get_mmu_status() = 0;
    virtual bool reset_mmu() = 0;

    // Print control
    virtual bool start_print(const std::string& gcode_file) = 0;
    virtual bool pause_print() = 0;
    virtual bool resume_print() = 0;
    virtual bool stop_print() = 0;

    // Monitoring and status
    virtual bool update_status() = 0;
    virtual std::vector<std::string> get_errors() const = 0;
    virtual bool has_capability(MultiMaterialCapability capability) const = 0;

    // Configuration
    virtual PrinterMMConfig get_config() const = 0;
    virtual bool update_config(const PrinterMMConfig& new_config) = 0;

    // Event callbacks
    virtual void set_status_callback(std::function<void(const PrinterMMStatus&)> callback) = 0;
    virtual void set_error_callback(std::function<void(const std::string&)> callback) = 0;
    virtual void set_progress_callback(std::function<void(double)> callback) = 0;
};

// Bambu Lab AMS interface
class BambuAMSInterface : public MultiMaterialPrinterInterface {
public:
    BambuAMSInterface();
    ~BambuAMSInterface() = default;

    // Connection management
    bool connect(const PrinterMMConfig& config) override;
    bool disconnect() override;
    bool is_connected() const override;
    PrinterMMStatus get_status() const override;

    // Tool management
    bool change_tool(int from_tool, int to_tool) override;
    bool load_filament(int tool_index) override;
    bool unload_filament(int tool_index) override;
    bool purge_tool(int tool_index, double purge_volume) override;

    // Temperature management
    bool set_tool_temperature(int tool_index, double temperature) override;
    bool set_bed_temperature(double temperature) override;
    bool wait_for_temperature(int tool_index, double temperature) override;

    // AMS specific operations
    bool select_ams_slot(int slot_index) override;
    bool get_ams_status() override;
    bool calibrate_ams() override;

    // MMU operations (not applicable for AMS)
    bool select_mmu_tool(int tool_index) override;
    bool get_mmu_status() override;
    bool reset_mmu() override;

    // Print control
    bool start_print(const std::string& gcode_file) override;
    bool pause_print() override;
    bool resume_print() override;
    bool stop_print() override;

    // Monitoring
    bool update_status() override;
    std::vector<std::string> get_errors() const override;
    bool has_capability(MultiMaterialCapability capability) const override;

    // Configuration
    PrinterMMConfig get_config() const override;
    bool update_config(const PrinterMMConfig& new_config) override;

    // Event callbacks
    void set_status_callback(std::function<void(const PrinterMMStatus&)> callback) override;
    void set_error_callback(std::function<void(const std::string&)> callback) override;
    void set_progress_callback(std::function<void(double)> callback) override;

private:
    PrinterMMConfig config_;
    PrinterMMStatus current_status_;
    bool is_connected_;

    // Event callbacks
    std::function<void(const PrinterMMStatus&)> status_callback_;
    std::function<void(const std::string&)> error_callback_;
    std::function<void(double)> progress_callback_;

    // Communication
    bool send_command(const MMCommand& command);
    std::string send_query(const std::string& query);
    bool process_response(const std::string& response);

    // AMS-specific helpers
    std::string format_ams_command(const std::string& command, int slot = -1);
    bool parse_ams_status(const std::string& response);
    void initialize_ams_status();

    // Connection handling
    bool establish_connection();
    bool authenticate_connection();
    void disconnect_internal();
};

// Prusa MMU interface
class PrusaMMUInterface : public MultiMaterialPrinterInterface {
public:
    PrusaMMUInterface();
    ~PrusaMMUInterface() = default;

    // Connection management
    bool connect(const PrinterMMConfig& config) override;
    bool disconnect() override;
    bool is_connected() const override;
    PrinterMMStatus get_status() const override;

    // Tool management
    bool change_tool(int from_tool, int to_tool) override;
    bool load_filament(int tool_index) override;
    bool unload_filament(int tool_index) override;
    bool purge_tool(int tool_index, double purge_volume) override;

    // Temperature management
    bool set_tool_temperature(int tool_index, double temperature) override;
    bool set_bed_temperature(double temperature) override;
    bool wait_for_temperature(int tool_index, double temperature) override;

    // AMS operations (not applicable for MMU)
    bool select_ams_slot(int slot_index) override;
    bool get_ams_status() override;
    bool calibrate_ams() override;

    // MMU specific operations
    bool select_mmu_tool(int tool_index) override;
    bool get_mmu_status() override;
    bool reset_mmu() override;

    // Print control
    bool start_print(const std::string& gcode_file) override;
    bool pause_print() override;
    bool resume_print() override;
    bool stop_print() override;

    // Monitoring
    bool update_status() override;
    std::vector<std::string> get_errors() const override;
    bool has_capability(MultiMaterialCapability capability) const override;

    // Configuration
    PrinterMMConfig get_config() const override;
    bool update_config(const PrinterMMConfig& new_config) override;

    // Event callbacks
    void set_status_callback(std::function<void(const PrinterMMStatus&)> callback) override;
    void set_error_callback(std::function<void(const std::string&)> callback) override;
    void set_progress_callback(std::function<void(double)> callback) override;

private:
    PrinterMMConfig config_;
    PrinterMMStatus current_status_;
    bool is_connected_;

    // Event callbacks
    std::function<void(const PrinterMMStatus&)> status_callback_;
    std::function<void(const std::string&)> error_callback_;
    std::function<void(double)> progress_callback_;

    // Communication
    bool send_mmu_command(const std::string& command);
    std::string send_mmu_query(const std::string& query);
    bool parse_mmu_response(const std::string& response);

    // MMU-specific helpers
    std::string format_mmu_command(const std::string& command, int tool = -1);
    bool parse_mmu_status(const std::string& response);
    void initialize_mmu_status();

    // Bowden compensation
    double calculate_bowden_compensation(int tool_index, double extrusion_length);
    bool apply_bowden_compensation(int tool_index, double& extrusion_length);

    // Error handling
    bool handle_mmu_error(const std::string& error_message);
    bool reset_mmu_internal();
};

// Generic multi-tool interface
class GenericMultiToolInterface : public MultiMaterialPrinterInterface {
public:
    GenericMultiToolInterface();
    ~GenericMultiToolInterface() = default;

    // Connection management
    bool connect(const PrinterMMConfig& config) override;
    bool disconnect() override;
    bool is_connected() const override;
    PrinterMMStatus get_status() const override;

    // Tool management
    bool change_tool(int from_tool, int to_tool) override;
    bool load_filament(int tool_index) override;
    bool unload_filament(int tool_index) override;
    bool purge_tool(int tool_index, double purge_volume) override;

    // Temperature management
    bool set_tool_temperature(int tool_index, double temperature) override;
    bool set_bed_temperature(double temperature) override;
    bool wait_for_temperature(int tool_index, double temperature) override;

    // AMS/MMU operations (basic support)
    bool select_ams_slot(int slot_index) override;
    bool get_ams_status() override;
    bool calibrate_ams() override;

    bool select_mmu_tool(int tool_index) override;
    bool get_mmu_status() override;
    bool reset_mmu() override;

    // Print control
    bool start_print(const std::string& gcode_file) override;
    bool pause_print() override;
    bool resume_print() override;
    bool stop_print() override;

    // Monitoring
    bool update_status() override;
    std::vector<std::string> get_errors() const override;
    bool has_capability(MultiMaterialCapability capability) const override;

    // Configuration
    PrinterMMConfig get_config() const override;
    bool update_config(const PrinterMMConfig& new_config) override;

    // Event callbacks
    void set_status_callback(std::function<void(const PrinterMMStatus&)> callback) override;
    void set_error_callback(std::function<void(const std::string&)> callback) override;
    void set_progress_callback(std::function<void(double)> callback) override;

private:
    PrinterMMConfig config_;
    PrinterMMStatus current_status_;
    bool is_connected_;

    // Event callbacks
    std::function<void(const PrinterMMStatus&)> status_callback_;
    std::function<void(const std::string&)> error_callback_;
    std::function<void(double)> progress_callback_;

    // Generic G-code communication
    bool send_gcode(const std::string& gcode);
    std::string send_gcode_query(const std::string& gcode);

    // Tool state management
    std::map<int, bool> tool_ready_cache_;
    std::map<int, double> tool_temperature_cache_;

    // Simple status parsing
    bool parse_temperature_response(const std::string& response, int tool_index, double& temperature);
    void initialize_generic_status();
};

// Multi-material printer manager
class MultiMaterialPrinterManager {
public:
    static MultiMaterialPrinterManager& instance();

    // Printer discovery and management
    std::vector<PrinterMMConfig> discover_printers();
    bool add_printer(const PrinterMMConfig& config);
    bool remove_printer(const std::string& printer_name);
    PrinterMMConfig get_printer_config(const std::string& printer_name) const;

    // Connection management
    bool connect_to_printer(const std::string& printer_name);
    bool disconnect_from_printer(const std::string& printer_name);
    bool is_printer_connected(const std::string& printer_name) const;

    // Printer interface access
    MultiMaterialPrinterInterface* get_printer_interface(const std::string& printer_name);
    PrinterMMStatus get_printer_status(const std::string& printer_name) const;

    // Multi-material operations
    bool prepare_for_multi_material_print(const std::string& printer_name,
                                         const multimat::MultiMaterialMesh& mesh,
                                         const std::vector<config::MaterialProfile>& materials);
    bool validate_multi_material_setup(const std::string& printer_name,
                                       const multimat::MultiMaterialMesh& mesh,
                                       std::vector<std::string>& errors);

    // Print job management
    bool start_multi_material_print(const std::string& printer_name,
                                    const std::string& gcode_file);
    bool monitor_print_progress(const std::string& printer_name,
                               std::function<void(double)> progress_callback);

    // Printer capability queries
    std::vector<std::string> get_compatible_printers(const multimat::MultiMaterialMesh& mesh) const;
    std::vector<PrinterMMConfig> get_printers_with_capability(MultiMaterialCapability capability) const;

    // Configuration management
    bool save_printer_configs(const std::string& filepath) const;
    bool load_printer_configs(const std::string& filepath);
    void reset_to_defaults();

    // Event handling
    void set_global_error_callback(std::function<void(const std::string&, const std::string&)> callback);
    void set_global_status_callback(std::function<void(const std::string&, const PrinterMMStatus&)> callback);

private:
    MultiMaterialPrinterManager();
    ~MultiMaterialPrinterManager() = default;

    std::map<std::string, PrinterMMConfig> printer_configs_;
    std::map<std::string, std::unique_ptr<MultiMaterialPrinterInterface>> printer_interfaces_;
    std::map<std::string, PrinterMMStatus> printer_statuses_;

    // Global event callbacks
    std::function<void(const std::string&, const std::string&)> global_error_callback_;
    std::function<void(const std::string&, const PrinterMMStatus&)> global_status_callback_;

    // Factory methods
    std::unique_ptr<MultiMaterialPrinterInterface> create_printer_interface(const PrinterMMConfig& config);

    // Internal helpers
    void initialize_default_printers();
    bool validate_printer_config(const PrinterMMConfig& config, std::vector<std::string>& errors);
    void update_printer_status(const std::string& printer_name, const PrinterMMStatus& status);
    void notify_error(const std::string& printer_name, const std::string& error);
    void notify_status(const std::string& printer_name, const PrinterMMStatus& status);
};

// Multi-material printer database
class MultiMaterialPrinterDatabase {
public:
    static MultiMaterialPrinterDatabase& instance();

    // Printer profile management
    bool add_printer_profile(const PrinterMMConfig& profile);
    bool update_printer_profile(const std::string& printer_name, const PrinterMMConfig& profile);
    bool remove_printer_profile(const std::string& printer_name);
    PrinterMMConfig get_printer_profile(const std::string& printer_name) const;

    // Printer discovery
    std::vector<PrinterMMConfig> get_all_printer_profiles() const;
    std::vector<PrinterMMConfig> get_printers_by_manufacturer(const std::string& manufacturer) const;
    std::vector<PrinterMMConfig> get_printers_by_capability(MultiMaterialCapability capability) const;

    // Material compatibility
    std::vector<std::string> get_compatible_materials(const std::string& printer_name) const;
    bool is_material_compatible(const std::string& printer_name, const std::string& material_type) const;

    // Database persistence
    bool save_database(const std::string& filepath) const;
    bool load_database(const std::string& filepath);
    void reset_database();

    // Pre-configured printers
    void initialize_preconfigured_printers();
    PrinterMMConfig create_bambu_p1s_profile() const;
    PrinterMMConfig create_bambu_x1c_profile() const;
    PrinterMMConfig create_prusa_mk4_mmu_profile() const;
    PrinterMMConfig create_generic_multi_tool_profile() const;

private:
    MultiMaterialPrinterDatabase();
    ~MultiMaterialPrinterDatabase() = default;

    std::map<std::string, PrinterMMConfig> printer_profiles_;
    std::map<std::string, std::vector<std::string>> material_compatibility_cache_;

    void build_material_compatibility_database();
    bool update_compatibility_cache();
};

} // namespace output
} // namespace turbo_snail