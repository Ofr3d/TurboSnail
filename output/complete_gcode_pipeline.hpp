/**
 * @file complete_gcode_pipeline.hpp
 * @brief Complete G-code Generation Pipeline for TurboSnail
 *
 * Complete end-to-end G-code generation pipeline that integrates all components
 * from SliceLayers to printer-ready G-code with advanced features and validation.
 */

#pragma once

#include "gcode_generator.hpp"
#include "printer/printer_communication.hpp"
#include "advanced_gcode/advanced_features.hpp"
#include "printer/printer_profile_integration.hpp"
#include "validation/gcode_validator.hpp"
#include "../geometry/geometry_types.hpp"
#include "../engine/slice_engine.hpp"
#include <memory>
#include <functional>
#include <chrono>

namespace turbo_snail {
namespace output {

/**
 * @brief Pipeline execution modes
 */
enum class PipelineMode {
    BASIC,             // Basic G-code generation only
    OPTIMIZED,         // With optimization features
    PRODUCTION,        // Full production pipeline
    VALIDATION_ONLY,   // Only validation
    ANALYSIS_ONLY      // Only analysis
};

/**
 * @brief Quality optimization targets
 */
enum class QualityTarget {
    SPEED,             // Optimized for speed
    QUALITY,           // Optimized for quality
    BALANCED,          // Balanced speed and quality
    DETAIL,            // Optimized for fine details
    STRENGTH,          // Optimized for strength
    PRECISION          // Optimized for dimensional accuracy
};

/**
 * @brief Complete pipeline configuration
 */
struct PipelineConfig {
    // Pipeline settings
    PipelineMode mode = PipelineMode::PRODUCTION;
    QualityTarget quality_target = QualityTarget::BALANCED;
    bool enable_parallel_processing = true;
    int max_threads = 4;
    bool enable_caching = true;
    bool enable_detailed_logging = false;

    // Input settings
    std::string input_filename;
    std::string output_filename;
    std::string output_format = "gcode";

    // Printer profile settings
    std::string printer_profile_name;
    bool auto_detect_printer = true;
    bool validate_printer_compatibility = true;

    // Advanced features settings
    bool enable_arc_welding = true;
    bool enable_pressure_advance = true;
    bool enable_linear_advance = false;
    bool enable_variable_extrusion = true;
    bool enable_custom_macros = true;
    bool enable_surface_finishing = true;
    bool enable_vibration_compensation = true;
    bool enable_coasting = true;
    bool enable_wipe = true;
    bool enable_retraction_optimization = true;
    bool enable_z_hop = true;

    // Validation settings
    bool enable_validation = true;
    bool enable_auto_fix = true;
    bool generate_validation_report = true;
    bool strict_syntax_validation = false;
    bool enable_collision_detection = true;
    bool enable_printability_analysis = true;

    // Communication settings
    bool enable_direct_printing = false;
    bool enable_network_upload = false;
    std::string network_host;
    std::string network_api_key;
    int network_port = 80;

    // Performance settings
    bool enable_performance_monitoring = true;
    bool generate_performance_report = true;
    bool optimize_memory_usage = true;
    size_t max_memory_usage_mb = 2048;

    PipelineConfig() = default;
};

/**
 * @brief Pipeline execution result
 */
struct PipelineResult {
    bool success = false;
    std::string error_message;
    std::string warning_message;

    // Output data
    std::string generated_gcode;
    std::string validation_report;
    std::string performance_report;
    std::string analysis_report;

    // Statistics
    size_t total_lines = 0;
    size_t file_size_bytes = 0;
    double generation_time_ms = 0.0;
    double validation_time_ms = 0.0;
    double optimization_time_ms = 0.0;
    double total_processing_time_ms = 0.0;

    // Quality metrics
    double quality_score = 0.0;          // 0.0 to 1.0
    double efficiency_score = 0.0;        // 0.0 to 1.0
    double printability_score = 0.0;      // 0.0 to 1.0
    double compatibility_score = 0.0;    // 0.0 to 1.0

    // Advanced feature statistics
    size_t arcs_generated = 0;
    size_t pressure_advance_commands = 0;
    size_t linear_advance_commands = 0;
    size_t variable_extrusion_adjustments = 0;
    size_t optimization_operations = 0;

    // Validation results
    bool validation_passed = false;
    size_t validation_errors = 0;
    size_t validation_warnings = 0;
    size_t validation_recommendations = 0;

    // Print estimates
    double estimated_print_time = 0.0;    // seconds
    double estimated_filament_usage = 0.0; // mm
    double estimated_material_cost = 0.0;   // currency

    PipelineResult() = default;
};

/**
 * @brief Progress tracking for pipeline execution
 */
struct PipelineProgress {
    double overall_progress = 0.0;          // 0.0 to 1.0
    std::string current_stage;               // Current stage name
    std::string status_message;              // Status message
    double stage_progress = 0.0;            // 0.0 to 1.0

    // Stage progress
    double slicing_progress = 0.0;
    double toolpath_planning_progress = 0.0;
    double gcode_generation_progress = 0.0;
    double optimization_progress = 0.0;
    double validation_progress = 0.0;

    // Performance metrics
    double elapsed_time = 0.0;              // seconds
    double estimated_remaining_time = 0.0;  // seconds
    size_t memory_usage_mb = 0;              // MB
    double cpu_usage_percent = 0.0;         // 0.0 to 100.0

    PipelineProgress() : current_stage("Initializing"), status_message("Starting pipeline...") {}
};

/**
 * @brief Progress callback function type
 */
using ProgressCallback = std::function<void(const PipelineProgress&)>;

/**
 * @brief Complete G-code Generation Pipeline
 *
 * End-to-end pipeline that takes SliceLayers and produces printer-ready G-code
 * with advanced optimization, validation, and analysis features.
 */
class CompleteGCodePipeline {
public:
    /**
     * @brief Constructor
     */
    CompleteGCodePipeline();

    /**
     * @brief Destructor
     */
    ~CompleteGCodePipeline();

    // Main pipeline interface
    PipelineResult execute_pipeline(const std::vector<engine::SliceLayer>& slice_layers,
                                   const PipelineConfig& config = PipelineConfig());

    PipelineResult execute_from_file(const std::string& input_file,
                                   const PipelineConfig& config = PipelineConfig());

    PipelineResult execute_from_mesh(const geometry::Mesh& mesh,
                                   const PipelineConfig& config = PipelineConfig());

    // Configuration management
    void set_config(const PipelineConfig& config);
    const PipelineConfig& get_config() const;
    void load_default_config();
    void load_quality_config(QualityTarget target);

    // Progress tracking
    void set_progress_callback(ProgressCallback callback);
    void update_progress(double overall_progress, const std::string& stage, double stage_progress, const std::string& message = "");

    // Component access
    GCodeGenerator* get_gcode_generator();
    AdvancedGCodeFeatures* get_advanced_features();
    PrinterProfileIntegration* get_profile_integration();
    validation::GCodeValidator* get_validator();
    PrinterCommunication* get_communication();

    // Pipeline stages
    PipelineResult run_slicing_stage(const geometry::Mesh& mesh);
    PipelineResult run_toolpath_stage(const std::vector<engine::SliceLayer>& slice_layers);
    PipelineResult run_gcode_generation_stage(const std::vector<engine::SliceLayer>& slice_layers);
    PipelineResult run_optimization_stage(const std::string& base_gcode);
    PipelineResult run_validation_stage(const std::string& optimized_gcode);
    PipelineResult run_output_stage(const std::string& final_gcode);

    // Quality optimization
    PipelineResult optimize_for_quality(const std::string& gcode, QualityTarget target);
    PipelineResult optimize_for_printer(const std::string& gcode, const std::string& printer_profile);
    PipelineResult optimize_for_material(const std::string& gcode, const std::string& material);

    // Validation and analysis
    validation::GCodeValidationResult validate_gcode(const std::string& gcode);
    PrintabilityAnalysis analyze_printability(const std::string& gcode);
    CollisionResult detect_collisions(const std::string& gcode);
    TimeEstimationAnalysis analyze_time_estimation(const std::string& gcode);

    // Direct printing and communication
    bool print_directly(const std::string& gcode);
    bool upload_to_printer(const std::string& gcode, const std::string& printer_address);
    bool send_to_network(const std::string& gcode, const std::string& host, int port);

    // Batch processing
    std::vector<PipelineResult> process_multiple_files(const std::vector<std::string>& filenames);
    std::vector<PipelineResult> process_multiple_meshes(const std::vector<geometry::Mesh>& meshes);

    // Export and reporting
    bool save_gcode_to_file(const std::string& gcode, const std::string& filename);
    bool save_validation_report(const std::string& report, const std::string& filename);
    bool save_performance_report(const std::string& report, const std::string& filename);
    std::string generate_complete_report(const PipelineResult& result) const;

    // Performance monitoring
    struct PerformanceMetrics {
        double average_generation_time = 0.0;
        double average_validation_time = 0.0;
        size_t total_files_processed = 0;
        size_t total_lines_generated = 0;
        double success_rate = 0.0;
        std::vector<double> quality_scores;
        std::vector<double> processing_times;
    };

    PerformanceMetrics get_performance_metrics() const;
    void reset_performance_metrics();

    // Error handling and recovery
    bool has_errors() const;
    std::string get_last_error() const;
    void clear_errors();
    bool attempt_error_recovery(const std::string& error_context);

private:
    // Pipeline stage implementations
    std::string generate_base_gcode(const std::vector<engine::SliceLayer>& slice_layers);
    std::string apply_advanced_optimizations(const std::string& base_gcode);
    std::string apply_printer_profile_integration(const std::string& optimized_gcode);
    std::string perform_final_validation(const std::string& final_gcode);

    // Quality optimization implementations
    std::string optimize_for_speed_target(const std::string& gcode);
    std::string optimize_for_quality_target(const std::string& gcode);
    std::string optimize_for_balanced_target(const std::string& gcode);
    std::string optimize_for_detail_target(const std::string& gcode);
    std::string optimize_for_strength_target(const std::string& gcode);
    std::string optimize_for_precision_target(const std::string& gcode);

    // Analysis implementations
    void analyze_gcode_structure(const std::string& gcode, PipelineResult& result);
    void analyze_quality_metrics(const std::string& gcode, PipelineResult& result);
    void analyze_efficiency_metrics(const std::string& gcode, PipelineResult& result);
    void calculate_print_estimates(const std::string& gcode, PipelineResult& result);

    // Integration helpers
    std::string integrate_all_features(const std::string& base_gcode);
    bool validate_pipeline_configuration(const PipelineConfig& config, std::string& error_message);
    void prepare_pipeline_environment(const PipelineConfig& config);
    void cleanup_pipeline_resources();

    // Component initialization
    void initialize_components();
    void configure_components_for_quality(QualityTarget target);
    void configure_components_for_printer(const std::string& printer_profile);

    // Thread management
    void setup_parallel_processing();
    void cleanup_parallel_processing();
    bool execute_stage_parallel(const std::string& stage_name, std::function<void()> stage_function);

    // Memory management
    void monitor_memory_usage();
    void optimize_memory_usage();
    bool check_memory_limits(size_t required_memory_mb);

    // Error handling
    void handle_pipeline_error(const std::string& error, const std::string& context);
    void log_error(const std::string& error);
    void log_warning(const std::string& warning);
    void log_info(const std::string& info);

    // Progress tracking
    void start_stage(const std::string& stage_name);
    void update_stage_progress(double progress, const std::string& message = "");
    void complete_stage(const std::string& stage_name);
    PipelineProgress get_current_progress() const;

    // Utility functions
    std::string generate_unique_id() const;
    std::string format_timestamp() const;
    std::string format_file_size(size_t size_bytes) const;
    std::string format_duration(double seconds) const;
    bool create_output_directory(const std::string& filename) const;
    bool validate_output_path(const std::string& filename) const;

    // Configuration management
    PipelineConfig config_;
    PipelineProgress current_progress_;
    PerformanceMetrics performance_metrics_;

    // Pipeline components
    std::unique_ptr<GCodeGenerator> gcode_generator_;
    std::unique_ptr<AdvancedGCodeFeatures> advanced_features_;
    std::unique_ptr<PrinterProfileIntegration> profile_integration_;
    std::unique_ptr<validation::GCodeValidator> validator_;
    std::unique_ptr<PrinterCommunication> communication_;

    // Callback functions
    ProgressCallback progress_callback_;

    // Error state
    std::string last_error_;
    bool has_errors_ = false;

    // Threading
    std::vector<std::thread> worker_threads_;
    std::atomic<bool> stop_workers_{false};
    std::mutex progress_mutex_;
    std::mutex error_mutex_;
    std::mutex metrics_mutex_;

    // Cache management
    struct CacheEntry {
        std::string key;
        std::string value;
        std::chrono::steady_clock::time_point timestamp;
        size_t access_count;
    };

    std::vector<CacheEntry> cache_;
    size_t max_cache_size_ = 100;

    // Performance tracking
    struct StageTiming {
        std::chrono::steady_clock::time_point start_time;
        double elapsed_ms = 0.0;
        std::string name;
    };

    std::unordered_map<std::string, StageTiming> stage_timings_;

    // Pipeline state
    enum class PipelineState {
        IDLE,
        INITIALIZING,
        SLICING,
        TOOLPATH_PLANNING,
        GCODE_GENERATION,
        OPTIMIZATION,
        VALIDATION,
        OUTPUT,
        COMPLETED,
        ERROR
    };

    PipelineState current_state_ = PipelineState::IDLE;
};

/**
 * @brief Factory functions for common pipeline configurations
 */
PipelineConfig create_speed_pipeline_config();
PipelineConfig create_quality_pipeline_config();
PipelineConfig create_balanced_pipeline_config();
PipelineConfig create_production_pipeline_config();
PipelineConfig create_validation_pipeline_config();

/**
 * @brief Convenience functions
 */
PipelineResult quick_slice_and_generate(const std::string& input_file, const std::string& output_file);
PipelineResult slice_with_optimization(const std::string& input_file, QualityTarget target);
bool validate_and_print(const std::string& gcode_file, const std::string& printer_address);

/**
 * @brief Utility functions
 */
std::string quality_target_to_string(QualityTarget target);
QualityTarget string_to_quality_target(const std::string& target_str);
std::string pipeline_mode_to_string(PipelineMode mode);
PipelineMode string_to_pipeline_mode(const std::string& mode_str);
double calculate_pipeline_efficiency_score(const PipelineResult& result);

/**
 * @brief Analysis functions
 */
std::vector<std::string> analyze_pipeline_bottlenecks(const CompleteGCodePipeline& pipeline);
std::vector<std::string> suggest_pipeline_improvements(const CompleteGCodePipeline& pipeline);
double estimate_pipeline_processing_time(const std::string& input_file, const PipelineConfig& config);

} // namespace output
} // namespace turbo_snail