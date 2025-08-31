#pragma once

#include "geometry/geometry_types.hpp"
#include "config/print_config.hpp"
#include "slicing/slicer.hpp"
#include "../algorithms/width_distribution/adaptive_width.hpp"
#include "../algorithms/toolpath/tsinghua_pathfinder.hpp"
#include "../algorithms/critical_zones/zone_detector.hpp"
#include "../algorithms/orientation/orientation_optimizer.hpp"
#include "../ai/genetic_optimizer/genetic_optimizer.hpp"
#include "../ai/models/path_predictor.hpp"
#include "../ai/learning/reinforcement_optimizer.hpp"
#include "../utils/performance_timer.hpp"
#include "../utils/logging.hpp"
#include <memory>
#include <vector>
#include <string>
#include <unordered_map>

namespace mako {
namespace core {

// Comprehensive slicing result with all metrics and optimizations
struct SlicingResult {
    // Core output
    std::vector<geometry::ToolPath> toolpaths;
    std::string gcode;
    
    // Performance metrics
    double estimated_print_time = 0.0;      // minutes
    double estimated_material_usage = 0.0;   // grams
    double estimated_energy_usage = 0.0;     // kWh
    
    // Quality predictions
    double predicted_surface_quality = 0.0;  // 0-1
    double predicted_adhesion_quality = 0.0; // 0-1
    double predicted_dimensional_accuracy = 0.0; // 0-1
    double predicted_strength = 0.0;         // 0-1
    
    // Optimization improvements
    double speed_improvement = 0.0;          // % vs baseline
    double quality_improvement = 0.0;        // % vs baseline
    double strength_improvement = 0.0;       // % vs baseline
    double material_savings = 0.0;           // % vs baseline
    
    // Risk assessments
    std::vector<algorithms::CriticalZone> critical_zones;
    double overall_failure_risk = 0.0;      // 0-1
    
    // AI optimization details
    struct AIOptimizations {
        bool genetic_optimization_applied = false;
        double genetic_fitness_score = 0.0;
        
        bool neural_prediction_used = false;
        double neural_confidence = 0.0;
        
        bool rl_adaptation_enabled = false;
        int rl_policy_adjustments = 0;
        
        // Optimization contributions
        double width_distribution_impact = 0.0;  // % improvement
        double pathfinding_impact = 0.0;         // % improvement
        double critical_zone_impact = 0.0;       // % improvement
    } ai_optimizations;
    
    // Timing breakdown
    struct ProcessingTimes {
        double geometry_analysis_ms = 0.0;
        double orientation_optimization_ms = 0.0;
        double slicing_ms = 0.0;
        double width_distribution_ms = 0.0;
        double pathfinding_ms = 0.0;
        double critical_zone_analysis_ms = 0.0;
        double ai_optimization_ms = 0.0;
        double gcode_generation_ms = 0.0;
        double total_processing_ms = 0.0;
    } processing_times;
};

// Advanced slicing configuration
struct MakoSlicingConfig {
    // Basic settings
    config::PrintConfig base_config;
    
    // AI optimization preferences
    struct AIPreferences {
        bool enable_genetic_optimization = true;
        bool enable_neural_prediction = true;
        bool enable_rl_adaptation = true;
        
        // Optimization priorities (0-1, sum should be 1.0)
        double speed_priority = 0.3;
        double quality_priority = 0.4;
        double strength_priority = 0.2;
        double material_priority = 0.1;
        
        // Risk tolerance
        double failure_risk_tolerance = 0.1;  // 0-1, lower = more conservative
        double quality_threshold = 0.7;       // Minimum acceptable quality
        
        // Performance vs quality tradeoff
        double performance_vs_quality_balance = 0.6; // 0=pure quality, 1=pure speed
    } ai_preferences;
    
    // Advanced features
    bool enable_multi_material = false;
    bool enable_adaptive_slicing = true;
    bool enable_real_time_monitoring = false;
    bool enable_cloud_ai = false;
    
    // Expert mode settings
    bool expert_mode = false;
    std::unordered_map<std::string, double> custom_parameters;
};

// Main MakoSlicer pipeline orchestrating all systems
class MakoPipeline {
public:
    explicit MakoPipeline(const MakoSlicingConfig& config = MakoSlicingConfig{});
    ~MakoPipeline();
    
    // Primary slicing interface
    SlicingResult process_mesh(
        const geometry::TriangleMesh& mesh,
        const std::string& output_path = "",
        bool save_intermediate_files = false) const;
    
    SlicingResult process_file(
        const std::string& input_file,
        const std::string& output_path = "",
        bool save_intermediate_files = false) const;
    
    // Batch processing
    std::vector<SlicingResult> process_batch(
        const std::vector<std::string>& input_files,
        const std::string& output_directory = "",
        int max_parallel = 4) const;
    
    // Advanced optimization
    SlicingResult optimize_for_printer(
        const geometry::TriangleMesh& mesh,
        const std::string& printer_profile,
        const std::string& material_type = "PLA") const;
    
    SlicingResult optimize_multi_objective(
        const geometry::TriangleMesh& mesh,
        const std::vector<std::string>& objectives,
        const std::vector<double>& weights) const;
    
    // Real-time adaptation interface
    void start_real_time_session(const std::string& session_id);
    SlicingResult adapt_during_print(
        const std::string& session_id,
        const std::vector<double>& sensor_feedback,
        const std::vector<double>& quality_metrics);
    void end_real_time_session(const std::string& session_id);
    
    // AI model management
    bool train_models_on_data(
        const std::vector<geometry::TriangleMesh>& training_meshes,
        const std::vector<double>& quality_scores,
        const std::string& material_type = "PLA");
    
    bool load_pretrained_models(const std::string& model_directory);
    bool save_trained_models(const std::string& output_directory) const;
    
    // Performance analysis
    struct PerformanceBenchmark {
        double average_processing_time_ms = 0.0;
        double average_memory_usage_mb = 0.0;
        double quality_score = 0.0;
        double success_rate = 0.0;
        std::vector<double> individual_times;
        std::vector<double> quality_scores;
    };
    
    PerformanceBenchmark benchmark_performance(
        const std::vector<geometry::TriangleMesh>& test_meshes,
        int iterations = 3) const;
    
    // Configuration and introspection
    void update_config(const MakoSlicingConfig& new_config);
    MakoSlicingConfig get_config() const { return config_; }
    
    std::vector<std::string> get_supported_formats() const;
    std::vector<std::string> get_available_printer_profiles() const;
    std::vector<std::string> get_available_materials() const;
    
    // System status
    struct SystemStatus {
        bool geometry_engine_ready = false;
        bool ai_models_loaded = false;
        bool gpu_acceleration_available = false;
        double available_memory_gb = 0.0;
        int active_threads = 0;
        std::string version_info;
    };
    
    SystemStatus get_system_status() const;
    
    // Diagnostics and debugging
    void enable_debug_mode(bool enabled, const std::string& debug_output_dir = "");
    void set_log_level(const std::string& level); // "error", "warning", "info", "debug"
    
    std::vector<std::string> validate_mesh(const geometry::TriangleMesh& mesh) const;
    std::vector<std::string> validate_config(const MakoSlicingConfig& config) const;

private:
    class Impl; // PIMPL for complex implementation
    std::unique_ptr<Impl> pimpl_;
    
    MakoSlicingConfig config_;
    
    // Core system components
    std::unique_ptr<slicing::Slicer> slicer_;
    std::unique_ptr<algorithms::AdaptiveWidthOptimizer> width_optimizer_;
    std::unique_ptr<algorithms::TsinghuaPathfinder> pathfinder_;
    std::unique_ptr<algorithms::CriticalZoneDetector> zone_detector_;
    std::unique_ptr<algorithms::OrientationOptimizer> orientation_optimizer_;
    
    // AI systems
    std::unique_ptr<ai::GeneticOptimizer> genetic_optimizer_;
    std::unique_ptr<ai::neural::PathPredictor> neural_predictor_;
    std::unique_ptr<ai::learning::ReinforcementOptimizer> rl_optimizer_;
    
    // Internal pipeline methods
    SlicingResult execute_pipeline(
        const geometry::TriangleMesh& mesh,
        const std::string& material_type,
        const std::string& output_path,
        bool save_intermediates) const;
    
    geometry::TriangleMesh optimize_orientation(
        const geometry::TriangleMesh& mesh) const;
    
    std::vector<geometry::Layer> perform_slicing(
        const geometry::TriangleMesh& mesh) const;
    
    std::vector<geometry::ToolPath> optimize_toolpaths(
        const std::vector<geometry::Layer>& layers,
        const std::string& material_type) const;
    
    std::vector<algorithms::CriticalZone> analyze_critical_zones(
        const std::vector<geometry::ToolPath>& toolpaths) const;
    
    std::vector<geometry::ToolPath> apply_ai_optimizations(
        const std::vector<geometry::ToolPath>& toolpaths,
        const std::vector<algorithms::CriticalZone>& zones,
        const std::string& material_type,
        SlicingResult::AIOptimizations& ai_stats) const;
    
    std::string generate_gcode(
        const std::vector<geometry::ToolPath>& optimized_toolpaths,
        const std::vector<algorithms::CriticalZone>& zones) const;
    
    // Quality and performance prediction
    void predict_quality_metrics(
        const std::vector<geometry::ToolPath>& toolpaths,
        SlicingResult& result) const;
    
    void calculate_performance_metrics(
        const std::vector<geometry::ToolPath>& toolpaths,
        SlicingResult& result) const;
    
    // Validation and error handling
    void validate_input_mesh(const geometry::TriangleMesh& mesh) const;
    void validate_toolpaths(const std::vector<geometry::ToolPath>& toolpaths) const;
    
    // Utility functions
    void log_pipeline_progress(const std::string& stage, double progress) const;
    void save_debug_output(const std::string& stage, const std::string& data) const;
    
    // Real-time session management
    mutable std::unordered_map<std::string, std::unique_ptr<ai::learning::ReinforcementOptimizer>> 
        active_sessions_;
    
    // Performance tracking
    mutable utils::PerformanceTimer pipeline_timer_;
    mutable std::vector<double> processing_history_;
};

// Factory functions for common configurations
namespace pipeline_factory {
    // Preset configurations
    MakoPipeline create_speed_optimized(const config::PrintConfig& base_config);
    MakoPipeline create_quality_optimized(const config::PrintConfig& base_config);
    MakoPipeline create_strength_optimized(const config::PrintConfig& base_config);
    MakoPipeline create_balanced(const config::PrintConfig& base_config);
    
    // Material-specific optimizations
    MakoPipeline create_for_material(
        const std::string& material_type,
        const config::PrintConfig& base_config);
    
    // Printer-specific optimizations
    MakoPipeline create_for_printer(
        const std::string& printer_model,
        const config::PrintConfig& base_config);
    
    // Expert configurations
    MakoPipeline create_research_config(const config::PrintConfig& base_config);
    MakoPipeline create_production_config(const config::PrintConfig& base_config);
}

// Convenience functions for common use cases
SlicingResult slice_file_fast(const std::string& input_file, const std::string& output_file);
SlicingResult slice_file_quality(const std::string& input_file, const std::string& output_file);
SlicingResult slice_file_auto(const std::string& input_file, const std::string& output_file);

// Performance comparison utilities
struct ComparisonResult {
    std::string configuration_name;
    double processing_time_ms;
    double estimated_print_time_min;
    double quality_score;
    double strength_score;
    double material_usage_g;
};

std::vector<ComparisonResult> compare_configurations(
    const std::string& input_file,
    const std::vector<std::string>& config_names);

} // namespace core
} // namespace mako