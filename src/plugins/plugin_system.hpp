#pragma once

#include "../core/geometry/geometry_types.hpp"
#include "../ai/optimization/genetic_optimizer.hpp"
#include "../ai/neural/path_predictor.hpp"
#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <unordered_map>
#include <any>

namespace mako {
namespace plugins {

// Plugin API version for compatibility checking
#define MAKO_PLUGIN_API_VERSION "1.0.0"

// Plugin types and categories
enum class PluginType {
    ALGORITHM_PLUGIN,        // Custom slicing algorithms
    AI_MODEL_PLUGIN,         // Custom AI models and optimizers
    MATERIAL_PLUGIN,         // Material-specific optimizations
    PRINTER_PLUGIN,          // Printer-specific features
    FILE_FORMAT_PLUGIN,      // Support for additional file formats
    UI_EXTENSION_PLUGIN,     // UI customizations and themes
    QUALITY_PLUGIN,          // Print quality assessment
    POST_PROCESSING_PLUGIN,  // G-code post-processing
    VISUALIZATION_PLUGIN,    // Custom visualization modes
    INTEGRATION_PLUGIN       // Third-party software integrations
};

// Plugin execution priority levels
enum class PluginPriority {
    CRITICAL = 0,      // System-critical plugins (loaded first)
    HIGH = 1,          // High-priority plugins  
    NORMAL = 2,        // Standard plugins
    LOW = 3,           // Optional plugins
    BACKGROUND = 4     // Background/utility plugins
};

// Plugin lifecycle states
enum class PluginState {
    UNLOADED,
    LOADING,
    LOADED,
    INITIALIZING,
    ACTIVE,
    SUSPENDED,
    ERROR,
    UNLOADING
};

// Plugin metadata and information
struct PluginInfo {
    std::string name;
    std::string version;
    std::string description;
    std::string author;
    std::string license;
    std::string api_version = MAKO_PLUGIN_API_VERSION;
    
    PluginType type;
    PluginPriority priority = PluginPriority::NORMAL;
    
    // Dependencies and requirements
    std::vector<std::string> required_plugins;
    std::vector<std::string> optional_plugins;
    std::string min_mako_version;
    std::vector<std::string> required_features;
    
    // Plugin capabilities
    std::vector<std::string> supported_file_formats;
    std::vector<std::string> supported_materials;
    std::vector<std::string> supported_printers;
    
    // Resource requirements
    size_t min_memory_mb = 0;
    bool requires_gpu = false;
    bool requires_network = false;
    
    // Security and verification
    std::string digital_signature;
    std::string checksum;
    bool is_signed = false;
    bool is_trusted = false;
};

// Plugin interface - base class for all plugins
class IPlugin {
public:
    virtual ~IPlugin() = default;
    
    // Plugin lifecycle
    virtual bool initialize(const std::unordered_map<std::string, std::any>& parameters) = 0;
    virtual bool activate() = 0;
    virtual void deactivate() = 0;
    virtual void cleanup() = 0;
    
    // Plugin information
    virtual PluginInfo get_plugin_info() const = 0;
    virtual std::string get_status_message() const = 0;
    virtual bool is_compatible(const std::string& mako_version) const = 0;
    
    // Configuration interface
    virtual std::vector<std::string> get_configuration_keys() const = 0;
    virtual bool configure(const std::string& key, const std::any& value) = 0;
    virtual std::any get_configuration(const std::string& key) const = 0;
    
    // Event handling
    virtual void on_model_loaded(const geometry::Mesh& model) {}
    virtual void on_slicing_started() {}
    virtual void on_slicing_completed(const geometry::ToolPath& toolpath) {}
    virtual void on_ai_optimization_started() {}
    virtual void on_ai_optimization_completed() {}
};

// Specialized plugin interfaces for different types

// Algorithm plugin interface
class IAlgorithmPlugin : public IPlugin {
public:
    // Width distribution algorithms
    virtual bool can_optimize_width_distribution() const { return false; }
    virtual geometry::ToolPath optimize_width_distribution(
        const geometry::ToolPath& input,
        const std::unordered_map<std::string, std::any>& parameters) const {
        return input; // Default: no modification
    }
    
    // Pathfinding algorithms
    virtual bool can_optimize_toolpath() const { return false; }
    virtual geometry::ToolPath optimize_toolpath(
        const geometry::ToolPath& input,
        const std::unordered_map<std::string, std::any>& parameters) const {
        return input; // Default: no modification
    }
    
    // Support generation algorithms
    virtual bool can_generate_supports() const { return false; }
    virtual geometry::Mesh generate_supports(
        const geometry::Mesh& model,
        const std::unordered_map<std::string, std::any>& parameters) const {
        return geometry::Mesh{}; // Default: no supports
    }
    
    // Custom slicing algorithms
    virtual bool can_slice_model() const { return false; }
    virtual std::vector<geometry::Layer> slice_model(
        const geometry::Mesh& model,
        double layer_height,
        const std::unordered_map<std::string, std::any>& parameters) const {
        return {}; // Default: no slicing
    }
};

// AI model plugin interface
class IAIModelPlugin : public IPlugin {
public:
    // Neural network models
    virtual bool can_predict_print_quality() const { return false; }
    virtual ai::neural::PredictionResult predict_print_quality(
        const std::vector<ai::neural::PathFeature>& features,
        const std::unordered_map<std::string, std::any>& parameters) const {
        return ai::neural::PredictionResult{}; // Default: empty prediction
    }
    
    // Custom genetic algorithm operators
    virtual bool can_provide_genetic_operators() const { return false; }
    virtual std::vector<ai::Individual> custom_selection(
        const std::vector<ai::Individual>& population,
        const std::unordered_map<std::string, std::any>& parameters) const {
        return population; // Default: no modification
    }
    
    // Reinforcement learning models
    virtual bool can_provide_rl_policy() const { return false; }
    virtual std::any get_rl_action(
        const std::any& state,
        const std::unordered_map<std::string, std::any>& parameters) const {
        return {}; // Default: no action
    }
};

// Material plugin interface
class IMaterialPlugin : public IPlugin {
public:
    // Material property database
    virtual std::vector<std::string> get_supported_materials() const = 0;
    virtual std::unordered_map<std::string, std::any> get_material_properties(
        const std::string& material_name) const = 0;
    
    // Material-specific optimizations
    virtual bool can_optimize_for_material(const std::string& material_name) const = 0;
    virtual std::unordered_map<std::string, std::any> get_optimal_settings(
        const std::string& material_name,
        const geometry::Mesh& model) const = 0;
    
    // Temperature and flow rate optimization
    virtual double get_optimal_temperature(const std::string& material_name, 
                                         double layer_height) const = 0;
    virtual double get_optimal_flow_rate(const std::string& material_name,
                                       double print_speed) const = 0;
};

// Plugin manager - handles loading, unloading, and coordination
class PluginManager {
public:
    struct ManagerConfig {
        std::vector<std::string> plugin_directories;
        bool auto_load_plugins = true;
        bool verify_signatures = true;
        bool sandbox_plugins = true;
        int max_load_time_seconds = 30;
        
        // Security settings
        bool allow_unsigned_plugins = false;
        std::vector<std::string> trusted_authors;
        std::vector<std::string> blocked_plugins;
        
        // Performance settings
        int max_concurrent_plugins = 50;
        size_t max_plugin_memory_mb = 500;
        bool enable_plugin_profiling = false;
    };
    
    PluginManager(const ManagerConfig& config = ManagerConfig{});
    ~PluginManager();
    
    // Plugin discovery and loading
    std::vector<std::string> discover_plugins();
    bool load_plugin(const std::string& plugin_path);
    bool unload_plugin(const std::string& plugin_name);
    void reload_plugin(const std::string& plugin_name);
    
    // Plugin management
    std::vector<PluginInfo> get_available_plugins() const;
    std::vector<PluginInfo> get_loaded_plugins() const;
    std::vector<PluginInfo> get_active_plugins() const;
    
    bool is_plugin_loaded(const std::string& plugin_name) const;
    bool is_plugin_active(const std::string& plugin_name) const;
    PluginState get_plugin_state(const std::string& plugin_name) const;
    
    // Plugin activation/deactivation
    bool activate_plugin(const std::string& plugin_name);
    bool deactivate_plugin(const std::string& plugin_name);
    void activate_all_plugins();
    void deactivate_all_plugins();
    
    // Plugin querying and execution
    template<typename PluginInterface>
    std::vector<std::shared_ptr<PluginInterface>> get_plugins_of_type() const;
    
    template<typename PluginInterface>
    std::shared_ptr<PluginInterface> get_plugin_by_name(const std::string& name) const;
    
    // Plugin communication and events
    void broadcast_event(const std::string& event_name, const std::any& data);
    void register_event_handler(const std::string& plugin_name,
                              const std::string& event_name,
                              std::function<void(const std::any&)> handler);
    
    // Plugin configuration
    bool configure_plugin(const std::string& plugin_name,
                         const std::string& key,
                         const std::any& value);
    std::any get_plugin_configuration(const std::string& plugin_name,
                                    const std::string& key) const;
    
    // Plugin registry and marketplace integration
    std::vector<PluginInfo> search_plugin_marketplace(const std::string& query);
    bool install_plugin_from_marketplace(const std::string& plugin_id);
    bool update_plugin(const std::string& plugin_name);
    void check_for_plugin_updates();
    
    // Security and sandboxing
    bool verify_plugin_signature(const std::string& plugin_path);
    bool is_plugin_trusted(const std::string& plugin_name) const;
    void sandbox_plugin(const std::string& plugin_name);
    
    // Performance monitoring
    std::unordered_map<std::string, double> get_plugin_performance_metrics() const;
    void enable_plugin_profiling(bool enable);
    void generate_plugin_performance_report(const std::string& filename);
    
    // Error handling and diagnostics
    std::vector<std::string> get_plugin_errors() const;
    std::string get_plugin_diagnostic_info(const std::string& plugin_name) const;
    void clear_plugin_errors();
    
private:
    class Impl;
    std::unique_ptr<Impl> pimpl_;
    
    ManagerConfig config_;
    std::unordered_map<std::string, std::shared_ptr<IPlugin>> loaded_plugins_;
    std::unordered_map<std::string, PluginState> plugin_states_;
    std::unordered_map<std::string, std::vector<std::string>> plugin_errors_;
    
    // Internal plugin management
    bool validate_plugin_compatibility(const PluginInfo& info) const;
    bool resolve_plugin_dependencies(const std::string& plugin_name);
    void unload_dependent_plugins(const std::string& plugin_name);
    
    // Security helpers
    bool check_plugin_permissions(const std::string& plugin_name) const;
    void apply_security_restrictions(const std::string& plugin_name);
    
    // Performance monitoring
    void track_plugin_performance(const std::string& plugin_name);
    void monitor_plugin_resource_usage(const std::string& plugin_name);
};

// Plugin development utilities
namespace development {
    
    // Plugin template generator
    class PluginGenerator {
    public:
        static std::string generate_algorithm_plugin_template(const std::string& plugin_name);
        static std::string generate_ai_model_plugin_template(const std::string& plugin_name);
        static std::string generate_material_plugin_template(const std::string& plugin_name);
        
        static std::string generate_plugin_manifest(const PluginInfo& info);
        static std::string generate_cmake_file(const std::string& plugin_name);
        static std::string generate_test_suite(const std::string& plugin_name);
    };
    
    // Plugin testing framework
    class PluginTester {
    public:
        static bool test_plugin_loading(const std::string& plugin_path);
        static bool test_plugin_interface(std::shared_ptr<IPlugin> plugin);
        static bool test_plugin_performance(std::shared_ptr<IPlugin> plugin);
        
        static void generate_plugin_test_report(const std::string& plugin_name,
                                               const std::string& report_file);
    };
    
    // Plugin packaging tools
    class PluginPackager {
    public:
        static bool package_plugin(const std::string& plugin_directory,
                                 const std::string& output_file);
        static bool sign_plugin_package(const std::string& package_file,
                                      const std::string& private_key_file);
        static bool verify_package_integrity(const std::string& package_file);
    };
}

// Community plugin marketplace integration
namespace marketplace {
    
    class PluginMarketplace {
    public:
        struct MarketplaceConfig {
            std::string api_endpoint = "https://plugins.makoslicer.com";
            std::string api_key;
            bool auto_check_updates = true;
            bool allow_beta_plugins = false;
        };
        
        PluginMarketplace(const MarketplaceConfig& config = MarketplaceConfig{});
        
        // Plugin discovery
        std::vector<PluginInfo> browse_plugins(const std::string& category = "");
        std::vector<PluginInfo> search_plugins(const std::string& query);
        std::vector<PluginInfo> get_featured_plugins();
        std::vector<PluginInfo> get_trending_plugins();
        
        // Plugin installation and updates
        bool install_plugin(const std::string& plugin_id);
        bool update_plugin(const std::string& plugin_id);
        std::vector<std::string> check_for_updates();
        
        // Plugin ratings and reviews
        double get_plugin_rating(const std::string& plugin_id);
        std::vector<std::string> get_plugin_reviews(const std::string& plugin_id);
        bool submit_plugin_rating(const std::string& plugin_id, int rating, const std::string& review);
        
        // Plugin publishing (for developers)
        bool publish_plugin(const std::string& package_file, const PluginInfo& info);
        bool update_plugin_listing(const std::string& plugin_id, const PluginInfo& info);
        
    private:
        MarketplaceConfig config_;
        std::string make_api_request(const std::string& endpoint, const std::string& method = "GET");
    };
}

} // namespace plugins
} // namespace mako