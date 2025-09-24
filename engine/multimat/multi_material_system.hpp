/**
 * @file multi_material_system.hpp
 * @brief Central multi-material system coordinator for TurboSnail
 *
 * This module integrates all multi-material components into a unified system:
 * - AMS/MMU hardware integration
 * - Material transition optimization
 * - Purge tower generation
 * - Color management and sequencing
 * - Tool change coordination
 */

#pragma once

#include "advanced_ams_system.hpp"
#include "enhanced_mmu_system.hpp"
#include "seam_painting.hpp"
#include "multi_material_mesh.hpp"
#include "../config/print_config.hpp"
#include "../output/multi_material_gcode_generator.hpp"
#include "../geometry/geometry_types.hpp"
#include "../utils/logging.hpp"
#include <vector>
#include <memory>
#include <functional>
#include <map>
#include <string>

namespace turbo_snail {
namespace engine {
namespace multimat {

/**
 * @brief Multi-material system modes
 */
enum class MultiMaterialMode {
    SINGLE_MATERIAL,       // Single material mode (fallback)
    BASIC_MULTI_MATERIAL,  // Basic multi-material without optimization
    ADVANCED_MULTI_MATERIAL, // Advanced with AMS/MMU integration
    PROFESSIONAL_MULTI_MATERIAL, // Professional with full optimization
    CUSTOM                 // Custom configuration
};

/**
 * @brief Material transition strategies
 */
enum class TransitionStrategy {
    MINIMAL_PURGE,         // Minimal purge for cost savings
    BALANCED_PURGE,        // Balance between quality and cost
    QUALITY_PRIORITY,      // Priority on print quality
    ADAPTIVE_PURGE,        // Adaptive based on material compatibility
    OPTIMIZED_PURGE        // Fully optimized purge strategy
};

/**
 * @brief Tool change optimization levels
 */
enum class ToolChangeOptimization {
    BASIC,                 // Basic tool change handling
    SEQUENTIAL,            // Sequential tool optimization
    PARALLEL,              // Parallel tool preparation
    PREDICTIVE,            // Predictive tool changes
    ADAPTIVE               // Adaptive to print conditions
};

/**
 * @brief Multi-material system configuration
 */
struct MultiMaterialConfig {
    // System mode and capabilities
    MultiMaterialMode mode = MultiMaterialMode::ADVANCED_MULTI_MATERIAL;
    bool enable_ams_integration = true;
    bool enable_mmu_integration = true;
    bool enable_predictive_loading = true;

    // Material settings
    int max_materials = 4;                     // Maximum number of materials
    std::vector<std::string> material_order;   // Preferred material order
    TransitionStrategy transition_strategy = TransitionStrategy::BALANCED_PURGE;
    ToolChangeOptimization tool_change_optimization = ToolChangeOptimization::PARALLEL;

    // Purge tower settings
    bool enable_purge_tower = true;            // Enable purge tower generation
    double purge_tower_size = 15.0;           // Purge tower size (mm)
    double purge_multiplier = 1.2;            // Purge volume multiplier
    bool enable_purge_optimization = true;     // Optimize purge volumes
    double min_purge_volume = 50.0;           // Minimum purge volume (mm³)

    // Tool change settings
    double tool_change_time = 5.0;            // Tool change time (seconds)
    bool enable_prime_pillar = false;          // Enable prime pillar
    double prime_pillar_distance = 20.0;       // Distance from print (mm)
    bool enable_wipe_tower = false;            // Enable wipe tower
    double wipe_tower_size = 10.0;            // Wipe tower size (mm)

    // Quality optimization
    bool enable_seam_optimization = true;      // Optimize seam placement
    bool enable_color_bleeding_prevention = true; // Prevent color bleeding
    double material_compatibility_threshold = 0.7; // Compatibility threshold
    bool enable_temperature_optimization = true; // Optimize transition temperatures

    // Performance settings
    bool use_gpu_acceleration = false;         // GPU acceleration for optimization
    bool use_parallel_processing = true;       // Multi-threaded processing
    int max_processing_threads = 4;           // Maximum processing threads
    bool enable_caching = true;                // Cache optimization results

    // Advanced features
    bool enable_real_time_monitoring = true;   // Real-time system monitoring
    bool enable_predictive_maintenance = true; // Predictive maintenance
    bool enable_cloud_sync = false;            // Cloud synchronization
    bool enable_analytics = true;              // Usage analytics

    MultiMaterialConfig() = default;
};

/**
 * @brief Material assignment for multi-material printing
 */
struct MaterialAssignment {
    int material_index;                         // Material slot index
    std::string material_name;                 // Material name/identifier
    config::MaterialProfile material_profile;  // Material properties
    geometry::Color color;                     // Material color
    double purge_volume;                       // Required purge volume
    double transition_temperature;              // Transition temperature
    bool is_support_material;                  // Is this a support material
    bool is_dissolvable;                       // Is this a dissolvable material

    // Usage statistics
    double estimated_usage;                    // Estimated material usage
    double actual_usage;                        // Actual material usage
    int tool_changes;                          // Number of tool changes
    double purge_used;                         // Purge material used

    MaterialAssignment() : material_index(-1), purge_volume(0.0), transition_temperature(0.0),
                          is_support_material(false), is_dissolvable(false), estimated_usage(0.0),
                          actual_usage(0.0), tool_changes(0), purge_used(0.0) {}
};

/**
 * @brief Multi-material job configuration
 */
struct MultiMaterialJob {
    std::string job_id;                         // Unique job identifier
    std::vector<MaterialAssignment> materials; // Material assignments
    geometry::Mesh mesh;                        // 3D model to print
    config::printers::PrinterProfile printer;   // Printer configuration

    // Job parameters
    double layer_height;                        // Layer height
    double infill_density;                      // Infill density
    double print_speed;                         // Print speed
    std::string quality_preset;                // Quality preset

    // Multi-material specific
    std::map<int, std::vector<int>> layer_assignments; // Layer to material assignments
    std::vector<std::string> tool_change_sequence; // Tool change sequence
    double estimated_print_time;                // Estimated print time
    double estimated_material_usage;            // Estimated total material usage

    // Quality requirements
    double quality_threshold;                   // Minimum quality threshold
    bool enable_post_processing;               // Enable post-processing optimization

    MultiMaterialJob() : layer_height(0.2), infill_density(0.2), print_speed(50.0),
                        estimated_print_time(0.0), estimated_material_usage(0.0),
                        quality_threshold(0.8), enable_post_processing(false) {}
};

/**
 * @brief Multi-material optimization result
 */
struct MultiMaterialResult {
    std::string job_id;                         // Job identifier
    bool optimization_successful;               // Was optimization successful
    std::vector<MaterialAssignment> optimized_materials; // Optimized material assignments
    std::vector<std::string> optimized_sequence; // Optimized tool sequence

    // Performance improvements
    double material_savings_percentage;        // Material savings percentage
    double time_savings_percentage;             // Time savings percentage
    double quality_improvement_percentage;     // Quality improvement percentage

    // Detailed metrics
    double total_purge_volume;                  // Total purge volume used
    int total_tool_changes;                     // Total number of tool changes
    double estimated_print_time;                // Final estimated print time
    double total_material_usage;                // Total material usage

    // System performance
    AMSHealthMetrics ams_health;                // AMS system health
    double optimization_time_ms;                // Optimization time in milliseconds
    std::vector<std::string> optimization_notes; // Optimization notes

    // Validation results
    bool job_valid;                             // Is job valid for printing
    std::vector<std::string> validation_errors; // Validation errors
    std::vector<std::string> warnings;         // Job warnings

    MultiMaterialResult() : optimization_successful(false), material_savings_percentage(0.0),
                            time_savings_percentage(0.0), quality_improvement_percentage(0.0),
                            total_purge_volume(0.0), total_tool_changes(0), estimated_print_time(0.0),
                            total_material_usage(0.0), optimization_time_ms(0.0), job_valid(false) {}
};

/**
 * @brief Central multi-material system coordinator
 */
class MultiMaterialSystem {
public:
    explicit MultiMaterialSystem(const MultiMaterialConfig& config = MultiMaterialConfig());
    ~MultiMaterialSystem();

    // System initialization and management
    bool initialize();
    bool shutdown();
    bool is_initialized() const;
    bool is_ready() const;

    // Job management
    MultiMaterialResult optimize_job(const MultiMaterialJob& job);
    bool validate_job(const MultiMaterialJob& job) const;
    bool start_job(const MultiMaterialJob& job);
    bool cancel_job(const std::string& job_id);
    bool is_job_running(const std::string& job_id) const;

    // Material management
    bool load_material(int slot_index, const MaterialAssignment& material);
    bool unload_material(int slot_index);
    bool swap_materials(int from_slot, int to_slot);
    std::vector<MaterialAssignment> get_material_status() const;
    std::vector<int> get_available_slots() const;

    // Tool change optimization
    std::vector<std::string> optimize_tool_sequence(
        const std::vector<MaterialAssignment>& materials,
        const MultiMaterialJob& job
    );

    double calculate_optimal_purge_volume(
        const MaterialAssignment& from_material,
        const MaterialAssignment& to_material
    );

    // Purge tower optimization
    geometry::Mesh generate_optimized_purge_tower(
        const std::vector<MaterialAssignment>& materials,
        const MultiMaterialJob& job
    );

    // Seam optimization for multi-material
    std::vector<SeamPlacement> optimize_multi_material_seams(
        const MultiMaterialJob& job,
        const MultiMaterialMesh& mesh
    );

    // Real-time monitoring and control
    void start_real_time_monitoring();
    void stop_real_time_monitoring();
    bool is_monitoring_active() const;
    MultiMaterialResult get_current_job_status() const;

    // AMS/MMU integration
    AdvancedAMSSystem& get_ams_system();
    EnhancedMMUSystem& get_mmu_system();
    bool test_hardware_compatibility() const;

    // Quality optimization
    MultiMaterialResult optimize_for_quality(
        const MultiMaterialJob& job,
        double quality_target
    );

    MultiMaterialResult optimize_for_speed(
        const MultiMaterialJob& job,
        double speed_target
    );

    MultiMaterialResult optimize_for_cost(
        const MultiMaterialJob& job,
        double cost_target
    );

    // Analytics and reporting
    std::map<std::string, double> get_usage_statistics() const;
    std::map<std::string, double> get_performance_metrics() const;
    std::vector<std::string> get_system_recommendations() const;

    // Configuration management
    void set_config(const MultiMaterialConfig& config);
    const MultiMaterialConfig& get_config() const;
    bool save_config(const std::string& filepath) const;
    bool load_config(const std::string& filepath);

    // Progress and callbacks
    void set_progress_callback(std::function<void(double)> callback);
    void set_status_callback(std::function<void(const std::string&)> callback);
    void set_error_callback(std::function<void(const std::string&)> callback);

    // System health and diagnostics
    bool run_diagnostics();
    std::vector<std::string> get_diagnostics_report() const;
    double get_system_health_score() const;
    bool requires_maintenance() const;

    // Export and integration
    bool export_job_config(const std::string& filepath, const MultiMaterialJob& job) const;
    bool import_job_config(const std::string& filepath, MultiMaterialJob& job) const;
    std::string generate_job_report(const MultiMaterialResult& result) const;

private:
    // Core optimization algorithms
    MultiMaterialResult optimize_material_sequence(
        const MultiMaterialJob& job,
        const std::vector<MaterialAssignment>& materials
    );

    MultiMaterialResult optimize_transition_parameters(
        const MultiMaterialJob& job,
        const std::vector<MaterialAssignment>& materials
    );

    // Material compatibility analysis
    double calculate_material_compatibility(
        const MaterialAssignment& material1,
        const MaterialAssignment& material2
    ) const;

    std::map<std::string, double> analyze_compatibility_matrix(
        const std::vector<MaterialAssignment>& materials
    ) const;

    // Purge optimization
    double calculate_minimal_purge_volume(
        const MaterialAssignment& from_material,
        const MaterialAssignment& to_material
    ) const;

    std::vector<double> calculate_optimal_purge_schedule(
        const std::vector<std::string>& tool_sequence,
        const std::vector<MaterialAssignment>& materials
    ) const;

    // Tool change optimization
    std::vector<std::string> optimize_tool_change_sequence(
        const std::vector<MaterialAssignment>& materials,
        const MultiMaterialJob& job
    ) const;

    double calculate_tool_change_penalty(
        const std::string& from_material,
        const std::string& to_material,
        const std::vector<MaterialAssignment>& materials
    ) const;

    // Quality prediction
    double predict_print_quality(
        const MultiMaterialJob& job,
        const std::vector<MaterialAssignment>& optimized_materials
    ) const;

    std::vector<std::string> identify_quality_issues(
        const MultiMaterialJob& job,
        const std::vector<MaterialAssignment>& materials
    ) const;

    // Performance estimation
    double estimate_print_time(
        const MultiMaterialJob& job,
        const std::vector<std::string>& tool_sequence
    ) const;

    double estimate_material_usage(
        const MultiMaterialJob& job,
        const std::vector<MaterialAssignment>& materials
    ) const;

    // Real-time monitoring
    void monitor_system_health();
    void update_job_status(const MultiMaterialJob& job);
    void handle_material_errors(int slot_index, const std::string& error);

    // Background processing
    void start_background_tasks();
    void stop_background_tasks();
    void optimization_worker();
    void monitoring_worker();

    // Validation and error handling
    bool validate_material_compatibility(const MultiMaterialJob& job) const;
    bool validate_printer_capabilities(const MultiMaterialJob& job) const;
    bool validate_material_availability(const MultiMaterialJob& job) const;
    void handle_optimization_error(const std::string& error);

    // Member variables
    MultiMaterialConfig config_;
    std::unique_ptr<AdvancedAMSSystem> ams_system_;
    std::unique_ptr<EnhancedMMUSystem> mmu_system_;
    std::unique_ptr<SeamPaintingEngine> seam_painter_;

    // Job management
    std::map<std::string, MultiMaterialJob> active_jobs_;
    std::map<std::string, MultiMaterialResult> job_results_;
    std::string current_job_id_;

    // System state
    bool initialized_;
    bool ready_;
    bool monitoring_active_;
    std::atomic<bool> shutdown_requested_;

    // Background threads
    std::thread optimization_thread_;
    std::thread monitoring_thread_;

    // Callbacks
    std::function<void(double)> progress_callback_;
    std::function<void(const std::string&)> status_callback_;
    std::function<void(const std::string&)> error_callback_;

    // Statistics and analytics
    mutable struct {
        size_t jobs_processed = 0;
        size_t jobs_successful = 0;
        size_t jobs_failed = 0;
        double total_optimization_time = 0.0;
        double total_material_saved = 0.0;
        double total_time_saved = 0.0;
        std::map<std::string, double> material_usage_stats;
        std::map<std::string, double> performance_stats;
    } stats_;

    // Thread safety
    mutable std::mutex state_mutex_;
    mutable std::mutex job_mutex_;
    mutable std::mutex stats_mutex_;
};

// Factory functions for common configurations
MultiMaterialConfig create_basic_multi_material_config();
MultiMaterialConfig create_advanced_multi_material_config();
MultiMaterialConfig create_professional_multi_material_config();
MultiMaterialConfig create_ams_optimized_config();
MultiMaterialConfig create_mmu_optimized_config();

// Utility functions
bool validate_multi_material_config(const MultiMaterialConfig& config);
double estimate_multi_material_complexity(const MultiMaterialJob& job);
std::vector<std::string> get_compatible_materials(const config::printers::PrinterProfile& printer);
bool is_material_combination_supported(const std::vector<std::string>& materials);

} // namespace multimat
} // namespace engine
} // namespace turbo_snail