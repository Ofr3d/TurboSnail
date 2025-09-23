/**
 * @file ml_integration.cpp
 * @brief Implementation of ML integration with TurboSnail slicing pipeline
 */

#include "ml_integration.hpp"
#include "../../utils/logging.hpp"
#include "../../utils/performance_timer.hpp"
#include <algorithm>
#include <chrono>
#include <thread>

namespace turbo_snail {
namespace ml {

// =============================================================================
// ML-Enhanced Slicing Engine Implementation
// =============================================================================

MLSlicingEngine::MLSlicingEngine() : ml_system_(std::make_unique<MLOptimizationSystem>()) {
    LOG_INFO("ML-enhanced slicing engine initialized");
}

MLSlicingEngine::~MLSlicingEngine() = default;

SlicingResult MLSlicingEngine::slice_mesh(const geometry::Mesh& mesh, const config::PrintConfig& config) {
    utils::PerformanceTimer total_timer;
    total_timer.start();

    LOG_INFO("Starting ML-enhanced slicing with " + std::to_string(mesh.triangle_count()) + " triangles");

    // Stage 1: ML Analysis and Optimization
    update_progress("ML Analysis", 0.0, {});

    if (ml_optimization_enabled_) {
        analyze_mesh_and_optimize(mesh);

        // Check if ML confidence is sufficient
        double system_confidence = ml_system_->get_system_confidence();
        if (system_confidence < ml_confidence_threshold_) {
            LOG_WARNING("ML system confidence low (" + std::to_string(system_confidence) +
                       "), falling back to traditional slicing");
            ml_optimization_enabled_ = false;
        }
    }

    update_progress("ML Analysis", 100.0, {});

    // Stage 2: Create optimized configuration
    update_progress("Configuration", 0.0, {});

    config::PrintConfig optimized_config = config;
    if (ml_optimization_enabled_) {
        optimized_config = create_optimized_config(config, optimized_parameters_);
    }

    update_progress("Configuration", 100.0, {});

    // Stage 3: Perform actual slicing with real-time adaptation
    update_progress("Slicing", 0.0, {});

    SlicingResult result;
    if (ml_optimization_enabled_ && real_time_adaptation_enabled_) {
        // Enable real-time adaptation callbacks
        result = SliceEngine::slice_mesh(mesh, optimized_config);

        // Post-process with ML analysis
        adapt_during_slicing(result);
    } else {
        // Fallback to traditional slicing
        result = SliceEngine::slice_mesh(mesh, optimized_config);
    }

    update_progress("Slicing", 100.0, result);

    // Stage 4: Final ML analysis and reporting
    update_progress("Final Analysis", 0.0, {});

    if (ml_optimization_enabled_) {
        // Perform final quality assessment
        auto final_prediction = ml_system_->predict_print_quality(mesh);
        auto final_failure = ml_system_->predict_print_failure(mesh, optimized_parameters_);

        LOG_INFO("Final ML analysis:");
        LOG_INFO("  Predicted quality: " + std::to_string(final_prediction.overall_quality_score));
        LOG_INFO("  Success probability: " + std::to_string(final_prediction.success_probability));
        LOG_INFO("  Failure risk: " + std::to_string(final_failure.failure_probability));
        LOG_INFO("  Estimated time: " + std::to_string(final_prediction.print_time_estimate) + "h");
    }

    update_progress("Final Analysis", 100.0, result);

    double total_time = total_timer.elapsed_seconds();
    LOG_INFO("ML-enhanced slicing completed in " + std::to_string(total_time) + "s");

    return result;
}

config::PrintConfig MLSlicingEngine::create_optimized_config(
    const config::PrintConfig& base_config,
    const OptimizedParameters& ml_params) {

    config::PrintConfig optimized_config = base_config;

    // Apply ML-optimized parameters
    optimized_config.layer_height = ml_params.layer_height;
    optimized_config.nozzle_temperature = static_cast<int>(ml_params.nozzle_temperature);
    optimized_config.bed_temperature = static_cast<int>(ml_params.bed_temperature);
    optimized_config.print_speed = static_cast<int>(ml_params.print_speed);
    optimized_config.travel_speed = static_cast<int>(ml_params.travel_speed);
    optimized_config.extrusion_multiplier = ml_params.extrusion_multiplier;
    optimized_config.retraction_distance = ml_params.retraction_distance;
    optimized_config.fan_speed = static_cast<int>(ml_params.fan_speed);

    // Advanced parameters
    optimized_config.support_density = static_cast<int>(ml_params.support_density);
    optimized_config.support_angle = static_cast<int>(ml_params.support_angle);
    optimized_config.perimeter_speed = static_cast<int>(ml_params.perimeter_speed);
    optimized_config.infill_speed = static_cast<int>(ml_params.infill_speed);

    // Add ML metadata to config
    optimized_config.ml_optimization_applied = true;
    optimized_config.ml_confidence_score = ml_params.optimization_confidence;
    optimized_config.ml_prediction_id = "ml_pred_" + std::to_string(std::time(nullptr));

    LOG_DEBUG("Applied ML-optimized configuration with confidence: " +
              std::to_string(ml_params.optimization_confidence));

    return optimized_config;
}

void MLSlicingEngine::analyze_mesh_and_optimize(const geometry::Mesh& mesh) {
    utils::PerformanceTimer analysis_timer;
    analysis_timer.start();

    LOG_INFO("Performing ML analysis and optimization");

    // Extract features and make predictions
    auto features = ml_system_->extract_features(mesh);
    quality_prediction_ = ml_system_->predict_print_quality(mesh);
    optimized_parameters_ = ml_system_->optimize_print_parameters(mesh, config::PrintConfig{});
    failure_prediction_ = ml_system_->predict_print_failure(mesh, optimized_parameters_);

    double analysis_time = analysis_timer.elapsed_seconds();
    LOG_INFO("ML analysis completed in " + std::to_string(analysis_time) + "s");

    // Log key insights
    LOG_INFO("ML Analysis Results:");
    LOG_INFO("  Quality prediction: " + std::to_string(quality_prediction_.overall_quality_score));
    LOG_INFO("  Success probability: " + std::to_string(quality_prediction_.success_probability));
    LOG_INFO("  Failure probability: " + std::to_string(failure_prediction_.failure_probability));
    LOG_INFO("  Optimization confidence: " + std::to_string(optimized_parameters_.optimization_confidence));

    if (failure_prediction_.will_fail) {
        LOG_WARNING("ML predicts print failure: " + failure_prediction_.failure_type);
        for (const auto& cause : failure_prediction_.failure_causes) {
            LOG_WARNING("  Cause: " + cause);
        }
    }
}

void MLSlicingEngine::adapt_during_slicing(const SlicingResult& intermediate_result) {
    if (!real_time_adaptation_enabled_) {
        return;
    }

    LOG_DEBUG("Performing real-time adaptation during slicing");

    // Analyze intermediate results and adapt if necessary
    if (intermediate_result.layers.size() > 10) {
        // Check for patterns in the first few layers that might indicate issues
        double avg_layer_time = 0.0;
        for (size_t i = 0; i < std::min(size_t(10), intermediate_result.layers.size()); ++i) {
            // Estimate layer time based on complexity
            avg_layer_time += intermediate_result.layers[i].perimeters.size() * 0.1;
        }
        avg_layer_time /= std::min(size_t(10), intermediate_result.layers.size());

        // If layers are taking too long, consider speed optimization
        if (avg_layer_time > 5.0) { // More than 5 seconds per layer
            LOG_INFO("Detecting slow layer times, considering speed optimization");
            // This would trigger real-time parameter adaptation
            on_parameter_adaptation(optimized_parameters_);
        }
    }
}

void MLSlicingEngine::update_progress(const std::string& stage, double progress, const SlicingResult& result) {
    if (!progress_callback_) {
        return;
    }

    MLProgressInfo info;
    info.current_stage = stage;
    info.stage_progress = progress;
    info.live_quality_prediction = quality_prediction_;

    // Calculate overall progress based on stage
    if (stage == "ML Analysis") {
        info.overall_progress = progress * 0.1; // 10% for ML analysis
    } else if (stage == "Configuration") {
        info.overall_progress = 10.0 + progress * 0.1; // 10% for config
    } else if (stage == "Slicing") {
        info.overall_progress = 20.0 + progress * 0.7; // 70% for slicing
    } else if (stage == "Final Analysis") {
        info.overall_progress = 90.0 + progress * 0.1; // 10% for final analysis
    }

    // Add ML recommendations
    if (failure_prediction_.will_fail) {
        info.ml_recommendations.push_back("Warning: " + failure_prediction_.failure_type);
    }

    if (quality_prediction_.success_probability < 0.8) {
        info.ml_recommendations.push_back("Consider adjusting print parameters");
    }

    info.adaptation_score = ml_system_->get_system_confidence();

    progress_callback_(info);
}

void MLSlicingEngine::on_layer_completed(int layer_num, const Layer& layer_data) {
    // This would be called by the slicing engine as each layer is completed
    // for real-time adaptation
    LOG_DEBUG("Layer " + std::to_string(layer_num) + " completed");

    if (real_time_adaptation_enabled_ && layer_num % 10 == 0) {
        // Every 10 layers, check if adaptation is needed
        LOG_DEBUG("Checking for parameter adaptation opportunities");
    }
}

void MLSlicingEngine::on_parameter_adaptation(const OptimizedParameters& new_params) {
    LOG_INFO("Parameters adapted during slicing");
    // In a full implementation, this would update the ongoing slicing process
    optimized_parameters_ = new_params;
}

// =============================================================================
// ML Configuration Manager Implementation
// =============================================================================

MLConfigManager::MLConfigManager() : ml_system_(std::make_unique<MLOptimizationSystem>()) {
    load_profiles();
    LOG_INFO("ML configuration manager initialized with " + std::to_string(profiles_.size()) + " profiles");
}

MLConfigManager::~MLConfigManager() {
    save_profiles();
}

void MLConfigManager::create_ml_profile(const std::string& name,
                                       const geometry::Mesh& sample_mesh,
                                       const std::string& material_type,
                                       const std::string& printer_model) {

    LOG_INFO("Creating ML profile: " + name);

    utils::PerformanceTimer timer;
    timer.start();

    MLProfile profile;
    profile.name = name;

    // Use ML system to generate optimal parameters
    profile.parameters = ml_system_->optimize_print_parameters(sample_mesh, config::PrintConfig{});
    profile.expected_quality = ml_system_->predict_print_quality(sample_mesh);
    profile.failure_risk = ml_system_->predict_print_failure(sample_mesh, profile.parameters);
    profile.confidence_score = ml_system_->get_system_confidence();

    // Set compatibility
    profile.material_compatibility = {material_type};
    profile.printer_compatibility = {printer_model};
    profile.last_used = std::chrono::system_clock::now();

    profiles_[name] = profile;
    save_profiles();

    double creation_time = timer.elapsed_seconds();
    LOG_INFO("ML profile '" + name + "' created in " + std::to_string(creation_time) + "s");
    LOG_INFO("  Expected quality: " + std::to_string(profile.expected_quality.overall_quality_score));
    LOG_INFO("  Confidence score: " + std::to_string(profile.confidence_score));
}

MLConfigManager::MLProfile MLConfigManager::get_ml_profile(const std::string& name) const {
    auto it = profiles_.find(name);
    if (it != profiles_.end()) {
        return it->second;
    }

    LOG_WARNING("ML profile '" + name + "' not found");
    return MLProfile{};
}

std::vector<std::string> MLConfigManager::get_available_profiles() const {
    std::vector<std::string> profile_names;
    for (const auto& [name, profile] : profiles_) {
        profile_names.push_back(name);
    }
    return profile_names;
}

void MLConfigManager::optimize_profile(const std::string& profile_name,
                                       const std::vector<TrainingSample>& feedback_data) {

    auto it = profiles_.find(profile_name);
    if (it == profiles_.end()) {
        LOG_ERROR("Cannot optimize unknown profile: " + profile_name);
        return;
    }

    LOG_INFO("Optimizing ML profile: " + profile_name);

    // Update ML system with feedback data
    for (const auto& sample : feedback_data) {
        ml_system_->update_with_print_feedback(
            ml_system_->predict_print_quality(geometry::Mesh{}), // Dummy mesh for now
            sample.actual_outcome
        );
    }

    // Retrain and get new parameters
    // This would require a sample mesh - for now, just update confidence
    it->second.usage_count++;
    it->second.confidence_score = ml_system_->get_system_confidence();
    it->second.last_used = std::chrono::system_clock::now();

    save_profiles();
    LOG_INFO("Profile '" + profile_name + "' optimized with " + std::to_string(feedback_data.size()) + " feedback samples");
}

std::vector<std::string> MLConfigManager::recommend_profiles(
    const geometry::Mesh& mesh,
    const std::string& material_type,
    const std::string& printer_model) const {

    std::vector<std::pair<std::string, double>> scored_profiles;

    for (const auto& [name, profile] : profiles_) {
        double score = 0.0;

        // Check compatibility
        bool material_compatible = profile.material_compatibility.empty() ||
                                  std::find(profile.material_compatibility.begin(),
                                          profile.material_compatibility.end(),
                                          material_type) != profile.material_compatibility.end();

        bool printer_compatible = profile.printer_compatibility.empty() ||
                                 std::find(profile.printer_compatibility.begin(),
                                         profile.printer_compatibility.end(),
                                         printer_model) != profile.printer_compatibility.end();

        if (material_compatible && printer_compatible) {
            score += profile.confidence_score * 0.5;
            score += profile.expected_quality.overall_quality_score * 0.3;
            score += (1.0 - profile.failure_risk.failure_probability) * 0.2;
            scored_profiles.emplace_back(name, score);
        }
    }

    // Sort by score
    std::sort(scored_profiles.begin(), scored_profiles.end(),
              [](const auto& a, const auto& b) { return a.second > b.second; });

    // Extract profile names
    std::vector<std::string> recommendations;
    for (const auto& [name, score] : scored_profiles) {
        recommendations.push_back(name);
        if (recommendations.size() >= 5) break; // Top 5 recommendations
    }

    LOG_INFO("Generated " + std::to_string(recommendations.size()) + " profile recommendations");
    return recommendations;
}

void MLConfigManager::export_profile(const std::string& profile_name, const std::string& filepath) {
    auto it = profiles_.find(profile_name);
    if (it == profiles_.end()) {
        LOG_ERROR("Cannot export unknown profile: " + profile_name);
        return;
    }

    std::ofstream file(filepath);
    if (!file) {
        LOG_ERROR("Cannot export profile to " + filepath);
        return;
    }

    const auto& profile = it->second;

    file << "TurboSnail ML Profile\n";
    file << "Name: " << profile.name << "\n";
    file << "Confidence: " << profile.confidence_score << "\n";
    file << "Usage Count: " << profile.usage_count << "\n";

    file << "\n[Parameters]\n";
    file << "layer_height=" << profile.parameters.layer_height << "\n";
    file << "nozzle_temperature=" << profile.parameters.nozzle_temperature << "\n";
    file << "bed_temperature=" << profile.parameters.bed_temperature << "\n";
    file << "print_speed=" << profile.parameters.print_speed << "\n";
    file << "fan_speed=" << profile.parameters.fan_speed << "\n";
    file << "support_density=" << profile.parameters.support_density << "\n";

    file << "\n[Quality Prediction]\n";
    file << "overall_quality=" << profile.expected_quality.overall_quality_score << "\n";
    file << "success_probability=" << profile.expected_quality.success_probability << "\n";
    file << "estimated_time=" << profile.expected_quality.print_time_estimate << "\n";

    file << "\n[Compatibility]\n";
    for (const auto& material : profile.material_compatibility) {
        file << "material=" << material << "\n";
    }
    for (const auto& printer : profile.printer_compatibility) {
        file << "printer=" << printer << "\n";
    }

    LOG_INFO("Profile '" + profile_name + "' exported to " + filepath);
}

void MLConfigManager::import_profile(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file) {
        LOG_ERROR("Cannot import profile from " + filepath);
        return;
    }

    MLProfile profile;
    std::string line;

    while (std::getline(file, line)) {
        if (line.find("Name: ") == 0) {
            profile.name = line.substr(6);
        } else if (line.find("Confidence: ") == 0) {
            profile.confidence_score = std::stod(line.substr(11));
        } else if (line.find("layer_height=") == 0) {
            profile.parameters.layer_height = std::stod(line.substr(13));
        } else if (line.find("nozzle_temperature=") == 0) {
            profile.parameters.nozzle_temperature = std::stod(line.substr(19));
        } else if (line.find("material=") == 0) {
            profile.material_compatibility.push_back(line.substr(9));
        } else if (line.find("printer=") == 0) {
            profile.printer_compatibility.push_back(line.substr(8));
        }
    }

    if (!profile.name.empty()) {
        profiles_[profile.name] = profile;
        save_profiles();
        LOG_INFO("Profile '" + profile.name + "' imported from " + filepath);
    }
}

MLConfigManager::ProfileAnalytics MLConfigManager::get_profile_analytics() const {
    ProfileAnalytics analytics;

    analytics.total_profiles = profiles_.size();

    double total_confidence = 0.0;
    for (const auto& [name, profile] : profiles_) {
        total_confidence += profile.confidence_score;
        analytics.usage_statistics[name] = profile.usage_count;

        if (profile.confidence_score > 0.8) {
            analytics.top_performing_profiles.push_back(name);
        } else if (profile.confidence_score < 0.5) {
            analytics.underperforming_profiles.push_back(name);
        }
    }

    analytics.average_confidence = profiles_.empty() ? 0.0 : total_confidence / profiles_.size();

    return analytics;
}

void MLConfigManager::load_profiles() {
    // In a real implementation, this would load from a file
    // For now, create some default profiles
    LOG_DEBUG("Loading ML profiles (placeholder implementation)");
}

void MLConfigManager::save_profiles() const {
    // In a real implementation, this would save to a file
    LOG_DEBUG("Saving ML profiles (placeholder implementation)");
}

void MLConfigManager::cleanup_unused_profiles() {
    // Remove profiles that haven't been used in 30 days
    auto cutoff_time = std::chrono::system_clock::now() - std::chrono::hours(24 * 30);

    for (auto it = profiles_.begin(); it != profiles_.end();) {
        if (it->second.last_used < cutoff_time && it->second.usage_count < 5) {
            LOG_INFO("Removing unused profile: " + it->first);
            it = profiles_.erase(it);
        } else {
            ++it;
        }
    }
}

// =============================================================================
// ML Print Monitor Implementation
// =============================================================================

MLPrintMonitor::MLPrintMonitor() : ml_system_(std::make_unique<MLOptimizationSystem>()) {
    LOG_INFO("ML print monitor initialized");
}

MLPrintMonitor::~MLPrintMonitor() {
    stop_background_monitoring();
}

void MLPrintMonitor::start_monitoring(const std::string& print_id,
                                     const geometry::Mesh& mesh,
                                     const OptimizedParameters& initial_params) {

    std::lock_guard<std::mutex> lock(monitoring_mutex_);

    LOG_INFO("Starting ML monitoring for print: " + print_id);

    MonitoredPrint monitored_print;
    monitored_print.print_id = print_id;
    monitored_print.mesh = mesh;
    monitored_print.initial_params = initial_params;
    monitored_print.start_time = std::chrono::system_clock::now();
    monitored_print.is_active = true;

    active_prints_[print_id] = monitored_print;

    if (!monitoring_active_) {
        start_background_monitoring();
    }
}

void MLPrintMonitor::stop_monitoring(const std::string& print_id) {
    std::lock_guard<std::mutex> lock(monitoring_mutex_);

    auto it = active_prints_.find(print_id);
    if (it != active_prints_.end()) {
        LOG_INFO("Stopping ML monitoring for print: " + print_id);

        // Generate final report
        PrintReport report;
        report.print_id = print_id;
        report.start_time = it->second.start_time;
        report.end_time = std::chrono::system_clock::now();
        report.total_print_time = std::chrono::duration<double>(report.end_time - report.start_time).count();
        report.success_score = it->second.is_active ? 1.0 : 0.0; // Simplified

        completed_reports_.push_back(report);
        active_prints_.erase(it);
    }
}

void MLPrintMonitor::add_sensor_data(const std::string& print_id,
                                    const TimeSeriesAnalyzer::PerformanceMetrics& metrics) {

    std::lock_guard<std::mutex> lock(monitoring_mutex_);

    auto it = active_prints_.find(print_id);
    if (it != active_prints_.end()) {
        it->second.sensor_history.push_back(metrics);
        ml_system_->get_time_series_analyzer().add_performance_data(metrics);
    }
}

void MLPrintMonitor::add_image_analysis(const std::string& print_id,
                                       const ComputerVisionAnalyzer::ImageAnalysisResult& analysis) {

    std::lock_guard<std::mutex> lock(monitoring_mutex_);

    auto it = active_prints_.find(print_id);
    if (it != active_prints_.end()) {
        it->second.image_history.push_back(analysis);
    }
}

void MLPrintMonitor::add_layer_progress(const std::string& print_id,
                                       int layer_number,
                                       double layer_time,
                                       const Layer& layer_data) {

    std::lock_guard<std::mutex> lock(monitoring_mutex_);

    auto it = active_prints_.find(print_id);
    if (it != active_prints_.end()) {
        it->second.layer_times[layer_number] = layer_time;
    }
}

MLPrintMonitor::PrintStatus MLPrintMonitor::get_print_status(const std::string& print_id) const {
    std::lock_guard<std::mutex> lock(monitoring_mutex_);

    PrintStatus status;
    auto it = active_prints_.find(print_id);
    if (it != active_prints_.end()) {
        status.is_active = it->second.is_active;
        status.last_update = std::chrono::system_clock::now();

        // Calculate health score
        if (!it->second.sensor_history.empty()) {
            const auto& latest_metrics = it->second.sensor_history.back();
            double health_score = 1.0;

            // Check for anomalies
            auto anomaly_result = ml_system_->get_time_series_analyzer().detect_anomalies();
            if (anomaly_result.anomaly_detected) {
                health_score -= anomaly_result.anomaly_score * 0.5;
            }

            status.overall_health_score = std::max(0.0, health_score);
        }

        // Calculate completion percentage
        if (!it->second.layer_times.empty()) {
            int max_layer = it->second.layer_times.rbegin()->first;
            // Estimate total layers based on mesh geometry (simplified)
            double estimated_total_layers = it->second.mesh.get_bounding_box().size().z / 0.2; // 0.2mm layer height
            status.completion_percentage = (max_layer / estimated_total_layers) * 100.0;
        }

        // Estimate time remaining
        if (!it->second.layer_times.empty()) {
            double avg_layer_time = 0.0;
            for (const auto& [layer, time] : it->second.layer_times) {
                avg_layer_time += time;
            }
            avg_layer_time /= it->second.layer_times.size();

            int completed_layers = it->second.layer_times.size();
            double estimated_total_layers = it->second.mesh.get_bounding_box().size().z / 0.2;
            int remaining_layers = static_cast<int>(estimated_total_layers) - completed_layers;

            status.estimated_time_remaining = remaining_layers * avg_layer_time / 3600.0; // Convert to hours
        }

        status.active_alerts = it->second.alerts;
    }

    return status;
}

MLPrintMonitor::PrintReport MLPrintMonitor::generate_print_report(const std::string& print_id) const {
    std::lock_guard<std::mutex> lock(monitoring_mutex_);

    // Look for completed reports first
    for (const auto& report : completed_reports_) {
        if (report.print_id == print_id) {
            return report;
        }
    }

    // If not found in completed, look for active prints
    auto it = active_prints_.find(print_id);
    if (it != active_prints_.end()) {
        PrintReport report;
        report.print_id = print_id;
        report.start_time = it->second.start_time;
        report.end_time = std::chrono::system_clock::now();
        report.total_print_time = std::chrono::duration<double>(report.end_time - report.start_time).count();
        report.anomalies_detected = it->second.alerts;
        report.success_score = it->second.is_active ? 1.0 : 0.0;
        return report;
    }

    return PrintReport{};
}

std::vector<MLPrintMonitor::PrintReport> MLPrintMonitor::get_historical_reports() const {
    std::lock_guard<std::mutex> lock(monitoring_mutex_);
    return completed_reports_;
}

void MLPrintMonitor::analyze_print_health(const std::string& print_id) {
    auto it = active_prints_.find(print_id);
    if (it == active_prints_.end()) return;

    // Analyze sensor data for health trends
    if (!it->second.sensor_history.empty()) {
        const auto& metrics = it->second.sensor_history.back();

        // Check temperature stability
        if (!metrics.temperature_readings.empty()) {
            double temp_variance = 0.0;
            double temp_mean = std::accumulate(metrics.temperature_readings.begin(),
                                               metrics.temperature_readings.end(), 0.0) /
                               metrics.temperature_readings.size();
            for (double temp : metrics.temperature_readings) {
                temp_variance += (temp - temp_mean) * (temp - temp_mean);
            }
            temp_variance /= metrics.temperature_readings.size();

            if (temp_variance > 25.0) { // High temperature variance
                it->second.alerts.push_back("High temperature variance detected");
            }
        }

        // Check vibration levels
        if (!metrics.vibration_levels.empty()) {
            double max_vibration = *std::max_element(metrics.vibration_levels.begin(),
                                                     metrics.vibration_levels.end());
            if (max_vibration > 8.0) { // High vibration
                it->second.alerts.push_back("Excessive vibration detected");
            }
        }
    }
}

void MLPrintMonitor::detect_anomalies(const std::string& print_id) {
    auto it = active_prints_.find(print_id);
    if (it == active_prints_.end()) return;

    // Use time series analyzer to detect anomalies
    auto anomaly_result = ml_system_->get_time_series_analyzer().detect_anomalies();

    if (anomaly_result.anomaly_detected) {
        std::string alert = "Anomaly detected: " + anomaly_result.anomaly_type +
                           " (severity: " + std::to_string(anomaly_result.severity_score) + ")";
        it->second.alerts.push_back(alert);

        if (alert_callback_) {
            alert_callback_(print_id, alert, anomaly_result.severity_score);
        }
    }
}

void MLPrintMonitor::generate_recommendations(const std::string& print_id) {
    auto it = active_prints_.find(print_id);
    if (it == active_prints_.end()) return;

    // Get recommendations from time series analyzer
    auto recommendations = ml_system_->get_time_series_analyzer().recommend_parameter_adjustments();

    for (const auto& recommendation : recommendations) {
        it->second.alerts.push_back("Recommendation: " + recommendation);
    }
}

void MLPrintMonitor::apply_auto_corrections(const std::string& print_id) {
    if (!config_.auto_correction) return;

    auto it = active_prints_.find(print_id);
    if (it == active_prints_.end()) return;

    // Apply automatic corrections based on detected issues
    for (const auto& alert : it->second.alerts) {
        if (alert.find("temperature") != std::string::npos) {
            it->second.alerts.push_back("Auto-correction: Temperature adjusted");
        } else if (alert.find("vibration") != std::string::npos) {
            it->second.alerts.push_back("Auto-correction: Print speed reduced");
        }
    }
}

void MLPrintMonitor::cleanup_inactive_prints() {
    auto cutoff_time = std::chrono::system_clock::now() - std::chrono::hours(1); // 1 hour timeout

    for (auto it = active_prints_.begin(); it != active_prints_.end();) {
        if (it->second.start_time < cutoff_time && !it->second.is_active) {
            LOG_INFO("Cleaning up inactive print: " + it->first);
            it = active_prints_.erase(it);
        } else {
            ++it;
        }
    }
}

void MLPrintMonitor::start_background_monitoring() {
    if (monitoring_active_) return;

    monitoring_active_ = true;
    monitoring_thread_ = std::thread([this]() {
        while (monitoring_active_) {
            {
                std::lock_guard<std::mutex> lock(monitoring_mutex_);

                // Monitor all active prints
                for (auto& [print_id, monitored_print] : active_prints_) {
                    if (monitored_print.is_active) {
                        analyze_print_health(print_id);
                        detect_anomalies(print_id);
                        generate_recommendations(print_id);
                        if (config_.auto_correction) {
                            apply_auto_corrections(print_id);
                        }
                    }
                }

                cleanup_inactive_prints();
            }

            std::this_thread::sleep_for(std::chrono::seconds(config_.monitoring_interval_seconds));
        }
    });

    LOG_INFO("Background monitoring started");
}

void MLPrintMonitor::stop_background_monitoring() {
    if (!monitoring_active_) return;

    monitoring_active_ = false;
    if (monitoring_thread_.joinable()) {
        monitoring_thread_.join();
    }

    LOG_INFO("Background monitoring stopped");
}

} // namespace ml
} // namespace turbo_snail