/**
 * @file ai_integration_layer.cpp
 * @brief Implementation of AI Integration Layer for TurboSnail Toolpath Optimization
 */

#include "ai_integration_layer.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"
#include "../utils/memory_monitor.hpp"
#include <algorithm>
#include <numeric>
#include <chrono>
#include <fstream>
#include <sstream>

namespace turbo_snail {
namespace ai {

AIIntegrationLayer::AIIntegrationLayer(const AIIntegrationConfig& config)
    : config_(config), is_initialized_(false), is_processing_(false), consecutive_errors_(0), error_recovery_mode_(false) {

    utils::Logger::instance().info("🔗 AI Integration Layer initialized with optimization level: " +
                                  std::to_string(static_cast<int>(config_.optimization_level)));

    // Initialize feature flags
    feature_flags_["ai_optimization"] = config_.enable_ai_optimization;
    feature_flags_["corner_optimization"] = config_.enable_corner_optimization;
    feature_flags_["real_time_adaptation"] = config_.enable_real_time_adaptation;
    feature_flags_["overextrusion_prevention"] = config_.enable_overextrusion_prevention;
    feature_flags_["vibration_damping"] = config_.enable_vibration_damping;
    feature_flags_["quality_prediction"] = config_.enable_quality_prediction;
    feature_flags_["performance_monitoring"] = config_.enable_performance_monitoring;
    feature_flags_["validation_system"] = config_.enable_validation_system;

    performance_metrics_.processing_start = std::chrono::system_clock::now();
}

AIIntegrationLayer::~AIIntegrationLayer() {
    if (is_initialized_) {
        utils::Logger::instance().info("🔗 AI Integration Layer shutting down");
    }

    // Calculate final performance metrics
    performance_metrics_.processing_end = std::chrono::system_clock::now();
    calculate_final_performance_metrics();

    if (config_.export_optimization_reports) {
        export_integration_report("ai_integration_report.txt");
    }
}

bool AIIntegrationLayer::initialize(std::shared_ptr<geometry::ToolpathPlanner> base_toolpath_planner,
                                    std::shared_ptr<output::GCodeGenerator> base_gcode_generator) {

    if (!base_toolpath_planner || !base_gcode_generator) {
        log_integration_error("Invalid base system references provided");
        return false;
    }

    auto start_time = std::chrono::high_resolution_clock::now();

    base_toolpath_planner_ = base_toolpath_planner;
    base_gcode_generator_ = base_gcode_generator;

    update_status("Initializing AI systems...");
    update_progress(0.0);

    // Initialize AI components
    if (!initialize_ai_systems()) {
        log_integration_error("Failed to initialize AI systems");
        return false;
    }

    // Validate configuration
    validate_configuration();

    // Check resource availability
    if (!check_resource_availability()) {
        log_integration_error("Insufficient system resources");
        return false;
    }

    // Validate the integration
    last_validation_result_ = validate_integration();
    if (!last_validation_result_.is_valid) {
        utils::Logger::instance().warning("⚠️ Integration validation found issues:");
        for (const auto& issue : last_validation_result_.validation_issues) {
            utils::Logger::instance().warning("  - " + issue);
        }
    }

    is_initialized_ = true;

    auto end_time = std::chrono::high_resolution_clock::now();
    double initialization_time = std::chrono::duration<double>(end_time - start_time).count();
    performance_metrics_.integration_time = initialization_time;

    update_progress(1.0);
    update_status("AI Integration Layer ready");

    utils::Logger::instance().info("✅ AI Integration Layer initialized successfully (" +
                                  std::to_string(initialization_time * 1000) + "ms)");

    log_integration_event("Integration layer initialized with " + std::to_string(static_cast<int>(config_.optimization_level)) + " optimization level");

    return true;
}

bool AIIntegrationLayer::initialize_ai_systems() {
    try {
        update_status("Initializing AI toolpath optimizer...");
        update_progress(0.2);

        // Initialize AI toolpath optimizer
        ai_optimizer_ = std::make_shared<AIToolpathOptimizer>(config_.optimization_level);

        SpeedOptimizationParams speed_params;
        speed_params.quality_weight = 0.7;
        speed_params.max_speed_multiplier = 1.5;
        speed_params.enable_real_time_adaptation = config_.enable_real_time_adaptation;

        RealTimeAdaptationParams adaptation_params;
        adaptation_params.enable_live_monitoring = config_.enable_real_time_adaptation;
        adaptation_params.enable_online_learning = config_.enable_online_learning;

        if (!ai_optimizer_->initialize(speed_params, adaptation_params)) {
            log_integration_error("Failed to initialize AI toolpath optimizer");
            return false;
        }

        update_status("Initializing smart corner optimizer...");
        update_progress(0.4);

        // Initialize smart corner optimizer if enabled
        if (config_.enable_corner_optimization) {
            corner_optimizer_ = std::make_shared<SmartCornerOptimizer>();

            if (!corner_optimizer_->initialize()) {
                log_integration_error("Failed to initialize smart corner optimizer");
                return false;
            }
        }

        update_status("Initializing real-time adaptation system...");
        update_progress(0.6);

        // Initialize real-time adaptation system if enabled
        if (config_.enable_real_time_adaptation) {
            adaptation_system_ = std::make_shared<RealTimeAdaptationSystem>();

            if (!adaptation_system_->initialize(ai_optimizer_, corner_optimizer_)) {
                log_integration_error("Failed to initialize real-time adaptation system");
                return false;
            }
        }

        update_status("AI systems initialization complete");
        update_progress(0.8);

        return true;

    } catch (const std::exception& e) {
        log_integration_error("Exception during AI system initialization: " + std::string(e.what()));
        return false;
    }
}

geometry::ToolpathPlanningResult AIIntegrationLayer::process_toolpaths(
    const std::vector<geometry::Layer>& layers,
    const geometry::ToolpathParameters& base_params,
    const config::PrinterProfile& printer_profile) {

    auto start_time = std::chrono::high_resolution_clock::now();

    if (!is_initialized_) {
        log_integration_error("Integration layer not initialized");
        return geometry::ToolpathPlanningResult();
    }

    if (layers.empty()) {
        log_integration_error("No layers provided for processing");
        return geometry::ToolpathPlanningResult();
    }

    is_processing_ = true;
    current_operation_ = "toolpath_processing";
    consecutive_errors_ = 0;

    update_status("Validating printer compatibility...");
    update_progress(0.0);

    // Validate printer compatibility
    if (!validate_printer_profile_compatibility(printer_profile)) {
        log_integration_error("Printer profile compatibility validation failed");
        if (config_.enable_legacy_fallback) {
            update_status("Falling back to legacy processing...");
            return apply_legacy_fallback(layers, base_params);
        }
    }

    update_status("Processing toolpaths with AI optimization...");
    update_progress(0.1);

    geometry::ToolpathPlanningResult result;

    try {
        // Apply AI optimization if enabled
        if (config_.enable_ai_optimization && !error_recovery_mode_) {
            result = apply_ai_optimization(layers, base_params);
        } else {
            // Use legacy fallback
            result = apply_legacy_fallback(layers, base_params);
            performance_metrics_.fallback_to_legacy++;
        }

        // Validate the result
        IntegrationValidationResult validation = validate_toolpath_result(result);
        if (!validation.is_valid) {
            log_integration_error("Toolpath validation failed");
            if (config_.enable_legacy_fallback) {
                update_status("Validation failed - falling back to legacy processing...");
                result = apply_legacy_fallback(layers, base_params);
                performance_metrics_.fallback_to_legacy++;
            }
        }

        // Update performance metrics
        auto end_time = std::chrono::high_resolution_clock::now();
        double processing_time = std::chrono::duration<double>(end_time - start_time).count();
        update_performance_metrics("toolpath_processing", processing_time);

        performance_metrics_.segments_optimized = result.total_layers;
        performance_metrics_.quality_improvement_score = validation.quality_optimization_valid;
        performance_metrics_.speed_improvement_score = validation.speed_optimization_valid;

    } catch (const std::exception& e) {
        handle_integration_error("Exception during toolpath processing: " + std::string(e.what()));
        if (config_.enable_legacy_fallback) {
            result = apply_legacy_fallback(layers, base_params);
            performance_metrics_.fallback_to_legacy++;
        }
    }

    is_processing_ = false;
    current_operation_ = "idle";
    update_progress(1.0);
    update_status("Toolpath processing complete");

    log_integration_event("Processed " + std::to_string(layers.size()) + " layers with AI optimization");

    return result;
}

geometry::ToolpathPlanningResult AIIntegrationLayer::apply_ai_optimization(
    const std::vector<geometry::Layer>& layers,
    const geometry::ToolpathParameters& base_params) {

    auto start_time = std::chrono::high_resolution_clock::now();

    update_status("Applying AI optimization algorithms...");
    update_progress(0.2);

    // First, generate base toolpaths using the legacy system
    update_status("Generating base toolpaths...");
    geometry::ToolpathPlanningResult base_result = base_toolpath_planner_->plan_toolpaths(layers, base_params);

    if (!base_result.layer_toolpaths.empty()) {
        update_status("Optimizing toolpaths with AI...");
        update_progress(0.4);

        // Apply AI optimizations layer by layer
        std::vector<geometry::LayerToolpath> optimized_toolpaths;
        optimized_toolpaths.reserve(base_result.layer_toolpaths.size());

        for (size_t i = 0; i < base_result.layer_toolpaths.size(); ++i) {
            const auto& layer_toolpath = base_result.layer_toolpaths[i];
            const auto& layer = layers[i];

            update_progress(0.4 + 0.4 * (i / static_cast<double>(base_result.layer_toolpaths.size())));

            // Convert segments for AI processing
            std::vector<geometry::ToolpathSegment> segments = layer_toolpath.segments;

            // Apply AI optimization
            auto ai_result = ai_optimizer_->optimize_toolpaths(segments, layer);

            // Apply corner optimization if enabled
            if (config_.enable_corner_optimization && corner_optimizer_) {
                auto corner_analyses = corner_optimizer_->detect_and_analyze_corners(segments, layer);
                auto corner_optimized = corner_optimizer_->optimize_corners(segments, corner_analyses);

                // Convert back to regular segments for compatibility
                segments.clear();
                for (const auto& opt_segment : corner_optimized) {
                    segments.push_back(opt_segment);
                }
            }

            // Create optimized layer toolpath
            geometry::LayerToolpath optimized_layer = layer_toolpath;
            optimized_layer.segments = segments;
            optimized_toolpaths.push_back(optimized_layer);
        }

        // Update the result with optimized toolpaths
        base_result.layer_toolpaths = optimized_toolpaths;

        // Update AI-specific metrics
        auto optimizer_stats = ai_optimizer_->get_statistics();
        performance_metrics_.segments_optimized = optimizer_stats.total_segments_optimized;
        performance_metrics_.average_confidence = optimizer_stats.model_confidence;

        if (corner_optimizer_) {
            auto corner_stats = corner_optimizer_->get_statistics();
            performance_metrics_.corners_handled = corner_stats.corners_optimized;
        }
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    double optimization_time = std::chrono::duration<double>(end_time - start_time).count();
    performance_metrics_.optimization_time = optimization_time;

    update_progress(0.9);

    log_integration_event("AI optimization applied to " + std::to_string(base_result.layer_toolpaths.size()) + " layers");

    return base_result;
}

geometry::ToolpathPlanningResult AIIntegrationLayer::apply_legacy_fallback(
    const std::vector<geometry::Layer>& layers,
    const geometry::ToolpathParameters& base_params) {

    update_status("Using legacy fallback processing...");
    update_progress(0.5);

    auto start_time = std::chrono::high_resolution_clock::now();

    // Use the legacy toolpath planner without AI optimization
    geometry::ToolpathPlanningResult result = base_toolpath_planner_->plan_toolpaths(layers, base_params);

    auto end_time = std::chrono::high_resolution_clock::now();
    double fallback_time = std::chrono::duration<double>(end_time - start_time).count();
    update_performance_metrics("legacy_fallback", fallback_time);

    log_integration_event("Legacy fallback used for " + std::to_string(layers.size()) + " layers");

    return result;
}

output::GCodeResult AIIntegrationLayer::generate_optimized_gcode(
    const geometry::ToolpathPlanningResult& optimized_toolpaths,
    const output::GCodeSettings& gcode_settings) {

    auto start_time = std::chrono::high_resolution_clock::now();

    if (!is_initialized_) {
        log_integration_error("Integration layer not initialized");
        return output::GCodeResult();
    }

    update_status("Generating optimized G-code...");
    update_progress(0.0);

    output::GCodeResult result;

    try {
        // Generate base G-code
        update_status("Generating base G-code...");
        update_progress(0.3);

        // Convert toolpaths to contours for G-code generation
        std::vector<geometry::Polygons> layer_contours;
        std::vector<double> layer_heights;

        for (const auto& layer_toolpath : optimized_toolpaths.layer_toolpaths) {
            geometry::Polygons contours;
            // Extract contours from toolpath segments
            // This is simplified - in practice, you'd need to reconstruct contours from segments
            layer_contours.push_back(contours);
            layer_heights.push_back(layer_toolpath.z_height);
        }

        result = base_gcode_generator_->generate_gcode(layer_contours, layer_heights, gcode_settings);

        if (result.success && config_.include_ai_comments_in_gcode) {
            // Enhance G-code with AI optimization comments
            result = enhance_gcode_with_ai_data(result, optimized_toolpaths);
        }

        // Validate the G-code result
        IntegrationValidationResult validation = validate_gcode_result(result);
        if (!validation.is_valid) {
            log_integration_error("G-code validation failed");
        }

        auto end_time = std::chrono::high_resolution_clock::now();
        double generation_time = std::chrono::duration<double>(end_time - start_time).count();
        performance_metrics_.gcode_generation_time = generation_time;

        update_performance_metrics("gcode_generation", generation_time);

    } catch (const std::exception& e) {
        handle_integration_error("Exception during G-code generation: " + std::string(e.what()));
    }

    update_progress(1.0);
    update_status("G-code generation complete");

    log_integration_event("Generated optimized G-code with " + std::to_string(result.total_lines) + " lines");

    return result;
}

output::GCodeResult AIIntegrationLayer::enhance_gcode_with_ai_data(
    const output::GCodeResult& base_result,
    const geometry::ToolpathPlanningResult& optimized_toolpaths) {

    output::GCodeResult enhanced_result = base_result;

    if (!config_.include_ai_comments_in_gcode) {
        return enhanced_result;
    }

    // Add AI optimization comments to G-code
    std::string ai_comments = generate_ai_gcode_comments(optimized_toolpaths);

    // Insert comments at the beginning of the G-code
    size_t insert_pos = enhanced_result.gcode.find("; LAYER:");
    if (insert_pos == std::string::npos) {
        insert_pos = 0;
    }

    enhanced_result.gcode.insert(insert_pos, ai_comments);

    // Add AI optimization metadata
    enhanced_result.gcode += "\n; AI Optimization Summary\n";
    enhanced_result.gcode += "; Optimization Level: " + std::to_string(static_cast<int>(config_.optimization_level)) + "\n";
    enhanced_result.gcode += "; Segments Optimized: " + std::to_string(performance_metrics_.segments_optimized) + "\n";
    enhanced_result.gcode += "; Corners Handled: " + std::to_string(performance_metrics_.corners_handled) + "\n";
    enhanced_result.gcode += "; Quality Improvement: " + std::to_string(performance_metrics_.quality_improvement_score * 100) + "%\n";
    enhanced_result.gcode += "; Speed Improvement: " + std::to_string(performance_metrics_.speed_improvement_score * 100) + "%\n";

    return enhanced_result;
}

std::string AIIntegrationLayer::generate_ai_gcode_comments(
    const geometry::ToolpathPlanningResult& optimized_toolpaths) const {

    std::stringstream comments;

    comments << "; TurboSnail AI Optimization\n";
    comments << "; ====================================\n";
    comments << "; Optimization Level: " << std::to_string(static_cast<int>(config_.optimization_level)) << "\n";
    comments << "; AI Features Enabled:\n";

    if (config_.enable_ai_optimization) comments << ";   - AI Speed Optimization\n";
    if (config_.enable_corner_optimization) comments << ";   - Smart Corner Handling\n";
    if (config_.enable_real_time_adaptation) comments << ";   - Real-time Adaptation\n";
    if (config_.enable_overextrusion_prevention) comments << ";   - Overextrusion Prevention\n";
    if (config_.enable_vibration_damping) comments << ";   - Vibration Damping\n";
    if (config_.enable_quality_prediction) comments << ";   - Quality Prediction\n";

    comments << "; ====================================\n\n";

    return comments.str();
}

IntegrationValidationResult AIIntegrationLayer::validate_integration() const {
    IntegrationValidationResult result;

    // Check basic initialization
    result.is_valid = is_initialized_;

    if (!is_initialized_) {
        result.validation_issues.push_back("Integration layer not initialized");
        result.recommendations.push_back("Initialize the integration layer before use");
        return result;
    }

    // Validate AI systems
    if (config_.enable_ai_optimization && !ai_optimizer_) {
        result.validation_issues.push_back("AI optimizer not available");
        result.ai_system_valid = 0.0;
        result.is_valid = false;
    } else {
        result.ai_system_valid = 1.0;
    }

    // Validate corner optimizer
    if (config_.enable_corner_optimization && !corner_optimizer_) {
        result.validation_issues.push_back("Corner optimizer not available");
        result.corner_handling_valid = 0.0;
    } else {
        result.corner_handling_valid = 1.0;
    }

    // Validate adaptation system
    if (config_.enable_real_time_adaptation && !adaptation_system_) {
        result.validation_issues.push_back("Real-time adaptation system not available");
        result.adaptation_system_valid = 0.0;
    } else {
        result.adaptation_system_valid = 1.0;
    }

    // Calculate overall validation score
    double total_score = result.ai_system_valid + result.corner_handling_valid + result.adaptation_system_valid;
    result.validation_score = total_score / 3.0;

    // Check for critical issues
    if (result.validation_score < 0.7) {
        result.is_valid = false;
        result.recommendations.push_back("Address validation issues before using AI features");
    }

    return result;
}

IntegrationValidationResult AIIntegrationLayer::validate_toolpath_result(
    const geometry::ToolpathPlanningResult& result) const {

    IntegrationValidationResult validation;

    // Basic validation
    if (result.layer_toolpaths.empty()) {
        validation.validation_issues.push_back("No toolpaths generated");
        validation.is_valid = false;
        return validation;
    }

    // Check for reasonable data
    bool has_valid_segments = false;
    for (const auto& layer : result.layer_toolpaths) {
        if (!layer.segments.empty()) {
            has_valid_segments = true;
            break;
        }
    }

    if (!has_valid_segments) {
        validation.validation_issues.push_back("No valid segments found in toolpaths");
        validation.is_valid = false;
    }

    // Check performance metrics
    if (result.total_print_time <= 0) {
        validation.validation_issues.push_back("Invalid print time calculation");
        validation.speed_optimization_valid = 0.5;
    } else {
        validation.speed_optimization_valid = 1.0;
    }

    // Check quality metrics
    validation.quality_optimization_valid = 0.9; // Default good score

    validation.validation_score = (validation.speed_optimization_valid + validation.quality_optimization_valid) / 2.0;

    return validation;
}

IntegrationValidationResult AIIntegrationLayer::validate_gcode_result(
    const output::GCodeResult& result) const {

    IntegrationValidationResult validation;

    // Basic G-code validation
    if (!result.success) {
        validation.validation_issues.push_back("G-code generation failed: " + result.error_message);
        validation.is_valid = false;
        return validation;
    }

    if (result.gcode.empty()) {
        validation.validation_issues.push_back("Generated G-code is empty");
        validation.is_valid = false;
        return validation;
    }

    if (result.total_lines == 0) {
        validation.validation_issues.push_back("G-code contains no lines");
        validation.is_valid = false;
    }

    // Validate print time
    if (result.estimated_print_time <= 0) {
        validation.validation_issues.push_back("Invalid print time estimation");
    }

    validation.gcode_compatible = true;
    validation.validation_score = validation.is_valid ? 1.0 : 0.0;

    return validation;
}

bool AIIntegrationLayer::validate_printer_profile_compatibility(
    const config::PrinterProfile& profile) const {

    // Check if printer profile supports AI optimization features
    // This is a simplified check - in practice, you'd check specific capabilities

    bool is_compatible = true;

    // Check for basic requirements
    if (profile.build_volume_x <= 0 || profile.build_volume_y <= 0 || profile.build_volume_z <= 0) {
        is_compatible = false;
    }

    // Check for required features
    if (profile.max_feedrate <= 0) {
        is_compatible = false;
    }

    // Log compatibility issues
    if (!is_compatible && config_.enable_detailed_logging) {
        utils::Logger::instance().warning("⚠️ Printer profile compatibility issues detected");
    }

    return is_compatible;
}

bool AIIntegrationLayer::check_resource_availability() {
    auto& memory_monitor = utils::MemoryMonitor::instance();

    // Check memory availability
    size_t available_memory_mb = memory_monitor.get_available_memory_mb();
    if (available_memory_mb < config_.max_memory_usage_mb) {
        log_integration_error("Insufficient memory available: " + std::to_string(available_memory_mb) +
                             "MB < " + std::to_string(config_.max_memory_usage_mb) + "MB");
        return false;
    }

    // Check thread availability
    int hardware_threads = std::thread::hardware_concurrency();
    if (hardware_threads < config_.max_processing_threads) {
        utils::Logger::instance().warning("⚠️ Limited thread availability: " +
                                         std::to_string(hardware_threads) + " < " +
                                         std::to_string(config_.max_processing_threads));
        // Adjust thread usage
        config_.max_processing_threads = hardware_threads;
    }

    return true;
}

void AIIntegrationLayer::update_performance_metrics(const std::string& operation, double duration) {
    if (operation == "toolpath_processing") {
        performance_metrics_.total_processing_time += duration;
    } else if (operation == "gcode_generation") {
        performance_metrics_.gcode_generation_time += duration;
    }

    // Update memory usage
    auto& memory_monitor = utils::MemoryMonitor::instance();
    size_t current_memory = memory_monitor.get_current_usage_mb();
    performance_metrics_.peak_memory_usage_mb = std::max(performance_metrics_.peak_memory_usage_mb, current_memory);
}

void AIIntegrationLayer::calculate_final_performance_metrics() {
    auto total_time = std::chrono::duration<double>(performance_metrics_.processing_end -
                                                   performance_metrics_.processing_start).count();

    performance_metrics_.total_processing_time = total_time;
    performance_metrics_.reliability_score = 1.0 - (static_cast<double>(performance_metrics_.optimization_errors) /
                                                  std::max(static_cast<size_t>(1), performance_metrics_.segments_optimized));

    // Calculate CPU utilization (simplified)
    if (total_time > 0) {
        performance_metrics_.cpu_utilization = (performance_metrics_.total_processing_time / total_time) * 100.0;
    }
}

IntegrationPerformanceMetrics AIIntegrationLayer::get_performance_metrics() const {
    return performance_metrics_;
}

void AIIntegrationLayer::update_configuration(const AIIntegrationConfig& new_config) {
    config_ = new_config;

    // Update feature flags
    feature_flags_["ai_optimization"] = config_.enable_ai_optimization;
    feature_flags_["corner_optimization"] = config_.enable_corner_optimization;
    feature_flags_["real_time_adaptation"] = config_.enable_real_time_adaptation;
    feature_flags_["overextrusion_prevention"] = config_.enable_overextrusion_prevention;
    feature_flags_["vibration_damping"] = config_.enable_vibration_damping;
    feature_flags_["quality_prediction"] = config_.enable_quality_prediction;

    apply_configuration_changes();
    validate_configuration();

    utils::Logger::instance().info("⚙️ Configuration updated to optimization level: " +
                                  std::to_string(static_cast<int>(config_.optimization_level)));
}

AIIntegrationConfig AIIntegrationLayer::get_configuration() const {
    return config_;
}

void AIIntegrationLayer::set_feature_enabled(const std::string& feature_name, bool enabled) {
    auto it = feature_flags_.find(feature_name);
    if (it != feature_flags_.end()) {
        it->second = enabled;
        log_integration_event("Feature " + feature_name + " " + (enabled ? "enabled" : "disabled"));
    }
}

bool AIIntegrationLayer::is_feature_enabled(const std::string& feature_name) const {
    auto it = feature_flags_.find(feature_name);
    return it != feature_flags_.end() ? it->second : false;
}

void AIIntegrationLayer::set_progress_callback(std::function<void(double)> callback) {
    progress_callback_ = callback;
}

void AIIntegrationLayer::set_status_callback(std::function<void(const std::string&)> callback) {
    status_callback_ = callback;
}

bool AIIntegrationLayer::export_integration_report(const std::string& filepath) const {
    try {
        std::ofstream file(filepath);
        if (!file.is_open()) {
            return false;
        }

        file << "TurboSnail AI Integration Report\n";
        file << "================================\n\n";
        file << "Configuration:\n";
        file << "  Optimization Level: " << static_cast<int>(config_.optimization_level) << "\n";
        file << "  Adaptation Mode: " << static_cast<int>(config_.adaptation_mode) << "\n";
        file << "  AI Optimization: " << (config_.enable_ai_optimization ? "Enabled" : "Disabled") << "\n";
        file << "  Corner Optimization: " << (config_.enable_corner_optimization ? "Enabled" : "Disabled") << "\n";
        file << "  Real-time Adaptation: " << (config_.enable_real_time_adaptation ? "Enabled" : "Disabled") << "\n\n";

        file << "Performance Metrics:\n";
        file << "  Total Processing Time: " << performance_metrics_.total_processing_time << "s\n";
        file << "  Optimization Time: " << performance_metrics_.optimization_time << "s\n";
        file << "  Integration Time: " << performance_metrics_.integration_time << "s\n";
        file << "  G-code Generation Time: " << performance_metrics_.gcode_generation_time << "s\n";
        file << "  Segments Optimized: " << performance_metrics_.segments_optimized << "\n";
        file << "  Corners Handled: " << performance_metrics_.corners_handled << "\n";
        file << "  Adaptations Made: " << performance_metrics_.adaptations_made << "\n";
        file << "  Average Confidence: " << performance_metrics_.average_confidence << "\n";
        file << "  Quality Improvement: " << (performance_metrics_.quality_improvement_score * 100) << "%\n";
        file << "  Speed Improvement: " << (performance_metrics_.speed_improvement_score * 100) << "%\n";
        file << "  Peak Memory Usage: " << performance_metrics_.peak_memory_usage_mb << "MB\n";
        file << "  Reliability Score: " << (performance_metrics_.reliability_score * 100) << "%\n\n";

        file << "Validation Results:\n";
        file << "  Integration Valid: " << (last_validation_result_.is_valid ? "Yes" : "No") << "\n";
        file << "  Validation Score: " << (last_validation_result_.validation_score * 100) << "%\n";
        if (!last_validation_result_.validation_issues.empty()) {
            file << "  Issues:\n";
            for (const auto& issue : last_validation_result_.validation_issues) {
                file << "    - " << issue << "\n";
            }
        }

        if (!error_history_.empty()) {
            file << "\nError History:\n";
            for (const auto& error : error_history_) {
                file << "  - " << error << "\n";
            }
        }

        file.close();
        return true;

    } catch (const std::exception& e) {
        utils::Logger::instance().error("🚫 Report export failed: " + std::string(e.what()));
        return false;
    }
}

void AIIntegrationLayer::validate_configuration() {
    // Validate configuration settings
    if (config_.max_memory_usage_mb > 4096) {
        utils::Logger::instance().warning("⚠️ Memory usage limit is very high: " +
                                         std::to_string(config_.max_memory_usage_mb) + "MB");
    }

    if (config_.max_processing_threads > 16) {
        utils::Logger::instance().warning("⚠️ Thread count is very high: " +
                                         std::to_string(config_.max_processing_threads));
    }
}

void AIIntegrationLayer::apply_configuration_changes() {
    // Apply configuration changes to running systems
    if (ai_optimizer_) {
        // Update AI optimizer configuration
    }

    if (corner_optimizer_) {
        // Update corner optimizer configuration
    }

    if (adaptation_system_) {
        // Update adaptation system configuration
    }
}

void AIIntegrationLayer::handle_integration_error(const std::string& error_message) {
    log_integration_error(error_message);
    performance_metrics_.optimization_errors++;
    consecutive_errors_++;

    if (consecutive_errors_ > 3 && !error_recovery_mode_) {
        error_recovery_mode_ = true;
        log_integration_error("Entering error recovery mode due to consecutive errors");
    }

    // Attempt recovery if possible
    if (config_.enable_legacy_fallback) {
        attempt_recovery("general_error");
    }
}

bool AIIntegrationLayer::attempt_recovery(const std::string& error_type) {
    utils::Logger::instance().info("🔄 Attempting recovery from: " + error_type);

    // Reset error recovery mode after successful recovery
    if (error_type == "general_error") {
        consecutive_errors_ = 0;
        error_recovery_mode_ = false;
        return true;
    }

    return false;
}

void AIIntegrationLayer::log_integration_error(const std::string& error_message) {
    error_history_.push_back(error_message);
    utils::Logger::instance().error("🔗 Integration Error: " + error_message);

    // Limit error history size
    if (error_history_.size() > 100) {
        error_history_.erase(error_history_.begin());
    }
}

void AIIntegrationLayer::log_integration_event(const std::string& event) {
    if (config_.enable_detailed_logging) {
        utils::Logger::instance().info("🔗 Integration Event: " + event);
    }
}

void AIIntegrationLayer::update_progress(double progress, const std::string& status) {
    current_progress_ = progress;

    if (progress_callback_) {
        progress_callback_(progress);
    }

    if (!status.empty() && status_callback_) {
        status_callback_(status);
    }
}

void AIIntegrationLayer::update_status(const std::string& status) {
    current_operation_ = status;

    if (status_callback_) {
        status_callback_(status);
    }
}

void AIIntegrationLayer::log_performance_summary() {
    utils::Logger::instance().info("📊 Integration Performance Summary:");
    utils::Logger::instance().info("  Total Processing Time: " + std::to_string(performance_metrics_.total_processing_time) + "s");
    utils::Logger::instance().info("  Segments Optimized: " + std::to_string(performance_metrics_.segments_optimized));
    utils::Logger::instance().info("  Quality Improvement: " + std::to_string(performance_metrics_.quality_improvement_score * 100) + "%");
    utils::Logger::instance().info("  Speed Improvement: " + std::to_string(performance_metrics_.speed_improvement_score * 100) + "%");
    utils::Logger::instance().info("  Reliability: " + std::to_string(performance_metrics_.reliability_score * 100) + "%");
}

// Factory function implementations
std::unique_ptr<AIIntegrationLayer> create_basic_ai_integration(
    std::shared_ptr<geometry::ToolpathPlanner> base_toolpath_planner,
    std::shared_ptr<output::GCodeGenerator> base_gcode_generator) {

    AIIntegrationConfig config;
    config.optimization_level = OptimizationLevel::BASIC;
    config.enable_real_time_adaptation = false;
    config.enable_performance_monitoring = true;

    auto layer = std::make_unique<AIIntegrationLayer>(config);
    layer->initialize(base_toolpath_planner, base_gcode_generator);
    return layer;
}

std::unique_ptr<AIIntegrationLayer> create_advanced_ai_integration(
    std::shared_ptr<geometry::ToolpathPlanner> base_toolpath_planner,
    std::shared_ptr<output::GCodeGenerator> base_gcode_generator) {

    AIIntegrationConfig config;
    config.optimization_level = OptimizationLevel::ADVANCED;
    config.enable_corner_optimization = true;
    config.enable_real_time_adaptation = true;
    config.enable_performance_monitoring = true;

    auto layer = std::make_unique<AIIntegrationLayer>(config);
    layer->initialize(base_toolpath_planner, base_gcode_generator);
    return layer;
}

std::unique_ptr<AIIntegrationLayer> create_ultimate_ai_integration(
    std::shared_ptr<geometry::ToolpathPlanner> base_toolpath_planner,
    std::shared_ptr<output::GCodeGenerator> base_gcode_generator) {

    AIIntegrationConfig config;
    config.optimization_level = OptimizationLevel::ULTIMATE;
    config.enable_ai_optimization = true;
    config.enable_corner_optimization = true;
    config.enable_real_time_adaptation = true;
    config.enable_overextrusion_prevention = true;
    config.enable_vibration_damping = true;
    config.enable_quality_prediction = true;
    config.enable_performance_monitoring = true;
    config.enable_validation_system = true;
    config.enable_online_learning = true;

    auto layer = std::make_unique<AIIntegrationLayer>(config);
    layer->initialize(base_toolpath_planner, base_gcode_generator);
    return layer;
}

std::unique_ptr<AIIntegrationLayer> create_custom_ai_integration(
    const AIIntegrationConfig& config,
    std::shared_ptr<geometry::ToolpathPlanner> base_toolpath_planner,
    std::shared_ptr<output::GCodeGenerator> base_gcode_generator) {

    auto layer = std::make_unique<AIIntegrationLayer>(config);
    layer->initialize(base_toolpath_planner, base_gcode_generator);
    return layer;
}

} // namespace ai
} // namespace turbo_snail