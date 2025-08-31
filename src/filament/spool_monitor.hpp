#pragma once

#include "../core/geometry/geometry_types.hpp"
#include "../core/config/print_config.hpp"
#include "../communication/printer_interface.hpp"
#include "../prediction/material_predictor.hpp"
#include <vector>
#include <string>
#include <unordered_map>
#include <memory>
#include <chrono>
#include <functional>
#include <atomic>
#include <mutex>

namespace mako {
namespace filament {

// Comprehensive spool and filament tracking
struct SpoolProfile {
    std::string spool_id;
    std::string material_type;               // "PLA", "ABS", "PETG", etc.
    std::string brand;                       // "Hatchbox", "eSUN", "Prusament", etc.
    std::string color;
    
    // Physical properties
    double spool_diameter_mm = 200.0;        // Outer spool diameter
    double spool_core_diameter_mm = 55.0;    // Inner core diameter
    double spool_width_mm = 65.0;            // Spool width
    double filament_diameter_mm = 1.75;      // 1.75mm or 3.0mm
    
    // Weight tracking
    double initial_total_weight_g = 1000.0;  // Spool + filament weight when full
    double empty_spool_weight_g = 250.0;     // Empty spool weight
    double initial_filament_weight_g = 750.0; // Just the filament weight
    double current_weight_g = 1000.0;        // Current total weight
    
    // Usage tracking
    double filament_used_mm = 0.0;           // Total filament extruded from this spool
    double remaining_filament_mm = 0.0;      // Estimated remaining filament length
    double remaining_filament_g = 750.0;     // Estimated remaining filament weight
    
    // Quality tracking
    std::chrono::system_clock::time_point manufactured_date;
    std::chrono::system_clock::time_point opened_date;
    double humidity_exposure = 45.0;         // Average humidity exposure %
    double temperature_exposure = 22.0;      // Average temperature exposure °C
    int print_hours_used = 0;               // Hours of actual printing
    
    // Degradation tracking
    double brittleness_factor = 0.0;        // 0-1, 1 = completely brittle
    double color_fade_factor = 0.0;         // 0-1, 1 = completely faded
    bool has_tangles = false;
    bool has_moisture_absorption = false;
    std::vector<std::string> quality_issues;
    
    // Storage conditions
    std::string storage_location = "room_temperature";
    bool stored_in_drybox = false;
    double drybox_humidity = 20.0;          // % if in drybox
    std::chrono::system_clock::time_point last_dried;
    
    // Purchase and cost tracking
    double purchase_price_usd = 25.0;
    std::string purchase_date;
    std::string supplier;
    double cost_per_gram = 0.033;           // USD per gram
    
    // User notes and settings
    std::string user_notes;
    std::vector<std::string> compatible_printers;
    std::vector<std::string> recommended_settings;
    
    // Advanced tracking
    double density_g_per_cm3 = 1.25;        // Material density
    double linear_density_g_per_m = 3.0;    // Weight per meter of filament
    bool is_composite_material = false;     // Carbon fiber, wood fill, etc.
    std::string composite_ratio;            // "20% carbon fiber"
};

// Real-time filament consumption tracking
struct FilamentUsage {
    std::string session_id;
    std::chrono::system_clock::time_point session_start;
    
    // Consumption during current session
    double session_filament_used_mm = 0.0;
    double session_filament_used_g = 0.0;
    double session_print_time_hours = 0.0;
    
    // Flow rate analysis
    double average_flow_rate_mm_per_min = 0.0;
    double peak_flow_rate_mm_per_min = 0.0;
    double current_flow_rate_mm_per_min = 0.0;
    std::vector<std::pair<std::chrono::system_clock::time_point, double>> flow_rate_history;
    
    // Extrusion consistency
    double extrusion_consistency_score = 1.0; // 0-1, 1 = perfectly consistent
    std::vector<double> recent_extrusion_rates;
    bool inconsistent_extrusion_detected = false;
    
    // Estimated consumption for current print
    double estimated_total_consumption_mm = 0.0;
    double estimated_total_consumption_g = 0.0;
    double estimated_print_completion_time_hours = 0.0;
    
    // Real-time calculations
    double completion_percentage = 0.0;
    double remaining_print_time_hours = 0.0;
    bool sufficient_filament_for_completion = true;
};

// Spool termination prediction and warnings
struct SpoolTerminationPrediction {
    std::string prediction_id;
    std::string spool_id;
    std::chrono::system_clock::time_point prediction_timestamp;
    
    // Primary predictions
    double remaining_filament_percentage = 100.0; // 0-100%
    std::chrono::minutes estimated_time_to_empty{0}; // Time until spool empty
    std::chrono::system_clock::time_point estimated_empty_time;
    
    // Current print analysis
    bool current_print_will_complete = true;
    double completion_confidence = 0.95;     // 0-1 confidence in completion
    std::chrono::minutes shortage_time{0};   // When during print shortage will occur
    double shortage_percentage = 0.0;        // How much of print will be incomplete
    
    // Multiple scenario analysis
    struct ScenarioAnalysis {
        std::string scenario_name;           // "current_flow", "increased_flow", "reduced_flow"
        double flow_rate_multiplier = 1.0;   // Relative to current flow
        std::chrono::minutes time_to_empty{0};
        bool current_print_completes = true;
        int additional_prints_possible = 0;
        std::string scenario_description;
    };
    std::vector<ScenarioAnalysis> scenarios;
    
    // Warning levels and thresholds
    enum class WarningLevel {
        NORMAL,          // >25% remaining
        LOW,             // 10-25% remaining
        CRITICAL,        // 5-10% remaining
        EMERGENCY,       // <5% remaining or current print at risk
        IMMINENT        // <1% remaining or failure within 30 minutes
    } warning_level = WarningLevel::NORMAL;
    
    std::string warning_message;
    std::vector<std::string> recommended_actions;
    
    // Advanced predictions
    double runout_probability_next_hour = 0.0;    // 0-1 probability
    double runout_probability_next_print = 0.0;   // 0-1 probability
    int estimated_prints_remaining = 0;           // Based on average print size
    
    // Quality degradation impact
    bool quality_degradation_detected = false;
    std::vector<std::string> quality_issues;
    bool recommend_replacement_for_quality = false;
    
    // Cost and efficiency analysis
    double remaining_material_value_usd = 0.0;
    double waste_if_replaced_now_usd = 0.0;
    bool economically_efficient_to_continue = true;
    
    // Recommendation engine
    std::string primary_recommendation;
    std::vector<std::string> alternative_recommendations;
    bool recommend_immediate_replacement = false;
    bool recommend_pause_and_replace = false;
    bool can_continue_safely = true;
    
    // Integration with print planning
    std::vector<std::string> compatible_replacement_spools;
    std::string recommended_replacement_spool;
    bool replacement_available_locally = false;
};

// Smart filament change and pause management
struct FilamentChangeEvent {
    std::string event_id;
    std::chrono::system_clock::time_point event_timestamp;
    
    enum class ChangeReason {
        SPOOL_EMPTY,
        PREDICTIVE_REPLACEMENT,
        QUALITY_DEGRADATION,
        USER_INITIATED,
        MATERIAL_SWITCH,
        MAINTENANCE
    } reason = ChangeReason::SPOOL_EMPTY;
    
    // Change location and timing
    int change_layer = 0;                    // Which layer to perform change
    double change_height_mm = 0.0;           // Z height for change
    std::chrono::minutes optimal_change_time{0}; // When to pause print
    
    // Change parameters
    std::string old_spool_id;
    std::string new_spool_id;
    bool requires_temperature_change = false;
    double new_temperature = 210.0;
    bool requires_bed_temp_change = false;
    double new_bed_temperature = 60.0;
    
    // Purging and transition
    double purge_length_mm = 100.0;          // Amount to purge during change
    int purge_layers = 2;                    // Layers to print after change
    bool use_purge_tower = false;
    std::string purge_pattern = "line";      // "line", "circle", "tower"
    
    // User guidance
    std::vector<std::string> preparation_steps;
    std::vector<std::string> change_procedure;
    std::vector<std::string> verification_steps;
    std::chrono::minutes estimated_change_time{5}; // Time for user to complete change
    
    // Success tracking
    bool change_completed = false;
    bool change_successful = false;
    std::string change_notes;
    std::chrono::system_clock::time_point actual_change_time;
};

// Advanced spool monitoring and prediction engine
class SpoolMonitor {
public:
    struct MonitorConfig {
        // Monitoring settings
        bool enable_continuous_monitoring = true;
        bool enable_predictive_warnings = true;
        std::chrono::seconds monitoring_interval{10}; // How often to check
        
        // Warning thresholds
        double low_filament_threshold = 0.25;       // 25% remaining
        double critical_threshold = 0.10;           // 10% remaining
        double emergency_threshold = 0.05;          // 5% remaining
        std::chrono::minutes early_warning_time{60}; // Warn 1 hour before empty
        
        // Measurement methods
        bool use_scale_integration = false;         // Connect to digital scale
        bool use_optical_measurement = false;      // Use camera for spool diameter
        bool use_hall_sensor = false;             // Magnetic filament sensor
        bool use_flow_estimation = true;          // Calculate from extrusion commands
        
        // Accuracy and calibration
        double flow_estimation_accuracy = 0.95;    // How accurate flow estimation is
        double scale_measurement_accuracy = 0.99;  // How accurate scale is
        std::chrono::minutes calibration_interval{720}; // Recalibrate every 12 hours
        
        // Smart features
        bool enable_automatic_pause = false;       // Auto-pause when filament low
        bool enable_smart_layer_selection = true;  // Choose optimal pause layers
        bool learn_from_user_corrections = true;   // Improve accuracy over time
        
        // Integration settings
        bool integrate_with_printer_interface = true;
        bool integrate_with_slicer = true;
        bool send_mobile_notifications = false;
        bool integrate_with_home_automation = false;
        
        // Advanced prediction
        bool predict_quality_degradation = true;
        bool monitor_storage_conditions = true;
        bool track_material_aging = true;
        int prediction_history_days = 30;
    };
    
    explicit SpoolMonitor(const MonitorConfig& config = MonitorConfig{});
    ~SpoolMonitor();
    
    // Spool management
    std::string register_spool(const SpoolProfile& spool_profile);
    void update_spool_profile(const std::string& spool_id, const SpoolProfile& updated_profile);
    void remove_spool(const std::string& spool_id);
    
    SpoolProfile get_spool_profile(const std::string& spool_id) const;
    std::vector<SpoolProfile> get_all_spools() const;
    std::vector<std::string> get_active_spools() const; // Currently loaded spools
    
    // Active spool tracking
    void set_active_spool(const std::string& printer_id, const std::string& spool_id);
    std::string get_active_spool(const std::string& printer_id) const;
    void calibrate_spool_weight(const std::string& spool_id, double actual_weight_g);
    
    // Real-time monitoring
    void start_monitoring_session(const std::string& session_id, 
                                 const std::string& spool_id,
                                 const std::string& printer_id);
    
    void end_monitoring_session(const std::string& session_id);
    
    void update_filament_usage(const std::string& session_id,
                              double filament_used_mm,
                              double current_flow_rate = 0.0);
    
    FilamentUsage get_current_usage(const std::string& session_id) const;
    
    // Weight-based tracking (for users with scales)
    void update_spool_weight(const std::string& spool_id, double current_weight_g);
    void calibrate_empty_weight(const std::string& spool_id, double empty_weight_g);
    
    // Optical measurement (for camera-based systems)
    void update_spool_diameter_measurement(const std::string& spool_id, double measured_diameter_mm);
    
    // Termination prediction
    SpoolTerminationPrediction predict_spool_termination(const std::string& spool_id) const;
    SpoolTerminationPrediction predict_termination_for_print(
        const std::string& spool_id,
        double estimated_print_length_mm,
        std::chrono::minutes estimated_print_time = std::chrono::minutes{0}) const;
    
    // Real-time warnings
    std::vector<SpoolTerminationPrediction> get_active_warnings() const;
    SpoolTerminationPrediction get_latest_warning(const std::string& spool_id) const;
    
    // Smart filament change management
    FilamentChangeEvent plan_filament_change(const std::string& spool_id,
                                            const std::string& new_spool_id = "",
                                            const std::string& current_gcode_file = "") const;
    
    std::vector<int> suggest_optimal_change_layers(const std::string& gcode_file,
                                                  int estimated_runout_layer) const;
    
    void execute_filament_change(const FilamentChangeEvent& change_event);
    
    // Advanced analysis
    struct SpoolAnalytics {
        std::string spool_id;
        
        // Usage statistics
        double total_prints_completed = 0;
        double average_print_length_mm = 0.0;
        double total_print_time_hours = 0.0;
        double efficiency_score = 1.0;          // 0-1, how well spool was utilized
        
        // Quality trends
        std::vector<double> quality_scores_over_time;
        double quality_trend = 0.0;             // Positive = improving, negative = degrading
        std::vector<std::string> quality_issues_history;
        
        // Cost analysis
        double cost_per_gram_actual = 0.0;      // Including waste
        double cost_per_print = 0.0;
        double cost_efficiency_vs_new_spool = 1.0;
        
        // Environmental impact
        double co2_footprint_kg = 0.0;
        double waste_percentage = 0.0;
        bool sustainable_usage = true;
        
        // Predictive insights
        std::chrono::days estimated_shelf_life_remaining{365};
        std::vector<std::string> optimization_recommendations;
        std::string replacement_timing_recommendation;
    };
    
    SpoolAnalytics analyze_spool_performance(const std::string& spool_id) const;
    
    // Inventory management
    struct InventoryStatus {
        int total_spools = 0;
        int active_spools = 0;
        int low_spools = 0;                     // Below low threshold
        int critical_spools = 0;                // Below critical threshold
        int expired_spools = 0;                 // Past recommended use date
        
        std::unordered_map<std::string, int> spools_by_material; // material -> count
        std::unordered_map<std::string, int> spools_by_color;    // color -> count
        std::unordered_map<std::string, double> remaining_weight_by_material; // material -> grams
        
        double total_inventory_value_usd = 0.0;
        double total_remaining_filament_kg = 0.0;
        std::chrono::days estimated_inventory_duration{30}; // Based on usage patterns
        
        std::vector<std::string> reorder_recommendations;
        std::vector<std::string> disposal_recommendations;
    };
    
    InventoryStatus get_inventory_status() const;
    
    // Predictive ordering
    struct OrderingRecommendation {
        std::string material_type;
        std::string recommended_brand;
        int recommended_quantity = 1;
        std::string urgency_level;              // "low", "medium", "high", "critical"
        std::chrono::system_clock::time_point recommended_order_date;
        std::string reasoning;
        
        double estimated_cost_usd = 0.0;
        std::vector<std::string> supplier_recommendations;
        bool seasonal_pricing_consideration = false;
    };
    
    std::vector<OrderingRecommendation> generate_ordering_recommendations() const;
    
    // Quality and degradation tracking
    void report_quality_issue(const std::string& spool_id,
                             const std::string& issue_type,
                             const std::string& description = "");
    
    void update_storage_conditions(const std::string& spool_id,
                                  double temperature_c,
                                  double humidity_percent);
    
    struct QualityAssessment {
        std::string spool_id;
        std::chrono::system_clock::time_point assessment_date;
        
        double overall_quality_score = 1.0;     // 0-1, 1 = perfect
        double printability_score = 1.0;        // 0-1, how well it prints
        double consistency_score = 1.0;         // 0-1, diameter/color consistency
        double freshness_score = 1.0;           // 0-1, age-related quality
        
        std::vector<std::string> detected_issues;
        std::vector<std::string> quality_recommendations;
        bool requires_drying = false;
        bool requires_replacement = false;
        
        // Specific measurements
        double diameter_variance_mm = 0.0;      // Variation in filament diameter
        double moisture_content_percent = 2.0;  // Moisture absorption
        double brittleness_factor = 0.0;        // 0-1 brittleness
        std::string color_consistency = "excellent"; // "excellent", "good", "fair", "poor"
    };
    
    QualityAssessment assess_spool_quality(const std::string& spool_id) const;
    
    // Event handling and notifications
    enum class SpoolEvent {
        SPOOL_REGISTERED,
        SPOOL_ACTIVATED,
        LOW_FILAMENT_WARNING,
        CRITICAL_FILAMENT_WARNING,
        SPOOL_EMPTY_PREDICTED,
        FILAMENT_CHANGE_RECOMMENDED,
        QUALITY_DEGRADATION_DETECTED,
        CALIBRATION_REQUIRED,
        INVENTORY_LOW,
        REORDER_RECOMMENDED
    };
    
    using EventCallback = std::function<void(SpoolEvent, const std::string&, const std::string&)>;
    void register_event_callback(SpoolEvent event, EventCallback callback);
    
    // Integration with other systems
    void integrate_printer_interface(std::shared_ptr<communication::RealTimePrinterInterface> printer_interface);
    void integrate_material_predictor(std::shared_ptr<prediction::MaterialPredictor> material_predictor);
    
    // External hardware integration
    void connect_digital_scale(const std::string& scale_device_path);
    void connect_optical_sensor(const std::string& camera_device_path);
    void connect_hall_sensor(const std::string& sensor_device_path);
    
    // Data export and backup
    void export_spool_database(const std::string& filename, const std::string& format = "json") const;
    void import_spool_database(const std::string& filename);
    void backup_usage_history(const std::string& backup_path) const;
    
    // Configuration and calibration
    void update_config(const MonitorConfig& new_config);
    MonitorConfig get_config() const { return config_; }
    
    void calibrate_flow_estimation(const std::string& printer_id, double actual_vs_estimated_ratio);
    void reset_spool_calibration(const std::string& spool_id);
    
    // Statistics and reporting
    struct UsageStatistics {
        std::chrono::system_clock::time_point report_period_start;
        std::chrono::system_clock::time_point report_period_end;
        
        double total_filament_used_kg = 0.0;
        int total_prints_completed = 0;
        double total_print_time_hours = 0.0;
        
        std::unordered_map<std::string, double> usage_by_material; // material -> kg
        std::unordered_map<std::string, int> prints_by_material;    // material -> count
        
        double total_cost_spent_usd = 0.0;
        double average_cost_per_print_usd = 0.0;
        double cost_per_kg_actual = 0.0;
        
        int successful_predictions = 0;
        int failed_predictions = 0;
        double prediction_accuracy = 0.0;
        
        std::vector<std::string> insights;
        std::vector<std::string> optimization_opportunities;
    };
    
    UsageStatistics generate_usage_report(
        std::chrono::system_clock::time_point start_date = {},
        std::chrono::system_clock::time_point end_date = {}) const;
    
private:
    class Impl;
    std::unique_ptr<Impl> pimpl_;
    
    MonitorConfig config_;
    std::unordered_map<std::string, SpoolProfile> spool_database_;
    std::unordered_map<std::string, FilamentUsage> active_sessions_;
    std::unordered_map<std::string, std::string> printer_active_spools_; // printer_id -> spool_id
    
    // Integration systems
    std::shared_ptr<communication::RealTimePrinterInterface> printer_interface_;
    std::shared_ptr<prediction::MaterialPredictor> material_predictor_;
    
    // Monitoring threads
    std::vector<std::thread> monitoring_threads_;
    std::atomic<bool> shutdown_requested_{false};
    mutable std::mutex data_mutex_;
    
    // Event system
    std::unordered_map<SpoolEvent, EventCallback> event_callbacks_;
    
    // Internal prediction methods
    double calculate_remaining_filament_by_weight(const SpoolProfile& spool) const;
    double calculate_remaining_filament_by_flow(const SpoolProfile& spool, const FilamentUsage& usage) const;
    double calculate_remaining_filament_by_diameter(const SpoolProfile& spool) const;
    
    std::chrono::minutes estimate_time_to_empty(const SpoolProfile& spool, const FilamentUsage& usage) const;
    
    SpoolTerminationPrediction::WarningLevel classify_warning_level(double remaining_percentage,
                                                                   std::chrono::minutes time_to_empty) const;
    
    std::vector<int> find_optimal_pause_layers(const std::string& gcode_content, int target_layer) const;
    
    // Utility methods
    void trigger_event(SpoolEvent event, const std::string& spool_id, const std::string& data);
    void update_spool_usage_statistics(const std::string& spool_id, const FilamentUsage& usage);
    
    double calculate_filament_length_from_weight(double weight_g, const SpoolProfile& spool) const;
    double calculate_weight_from_filament_length(double length_mm, const SpoolProfile& spool) const;
    
    void start_monitoring_thread();
    void monitoring_thread_function();
    
    void check_for_warnings();
    void update_predictions();
    void analyze_usage_patterns();
};

// Utility functions for spool and filament management
namespace spool_utils {
    // Filament calculations
    double calculate_filament_volume_cm3(double length_mm, double diameter_mm);
    double calculate_filament_weight_g(double volume_cm3, double density_g_per_cm3);
    double calculate_filament_length_from_volume(double volume_cm3, double diameter_mm);
    
    // Spool calculations
    double estimate_remaining_diameter_from_weight(const SpoolProfile& spool, double current_weight_g);
    double calculate_spool_capacity_mm(double spool_diameter_mm, double core_diameter_mm, 
                                      double spool_width_mm, double filament_diameter_mm);
    double calculate_filament_length_by_layer_counting(const SpoolProfile& spool, int visible_layers, int horizontal_wraps_per_layer);
    double calculate_filament_length_hybrid_method(const SpoolProfile& spool, bool fresh_spool = true, int visible_layers = 0, int horizontal_wraps_per_layer = 0);
    
    // Empty spool weight learning system
    void learn_empty_spool_weight(const std::string& spool_model, double empty_weight_g);
    double get_learned_empty_weight(const std::string& spool_model);
    
    // Quality assessment helpers
    bool is_filament_too_old(const SpoolProfile& spool, int max_age_months = 24);
    bool requires_drying(const SpoolProfile& spool, double humidity_threshold = 20.0);
    double calculate_brittleness_factor(const SpoolProfile& spool);
    
    // Usage optimization
    std::vector<std::string> suggest_print_order_for_efficiency(
        const std::vector<std::string>& pending_prints,
        const std::vector<SpoolProfile>& available_spools);
    
    double calculate_material_waste_percentage(const SpoolProfile& spool);
    
    // Cost analysis
    double calculate_actual_cost_per_gram(const SpoolProfile& spool);
    double calculate_waste_cost(const SpoolProfile& spool);
    bool is_economical_to_continue(const SpoolProfile& spool, double remaining_percentage);
    
    // Inventory management
    int calculate_days_until_reorder(const std::vector<SpoolProfile>& spools, 
                                    double daily_usage_g);
    
    std::string classify_urgency_level(double remaining_percentage, int estimated_days_remaining);
    
    // Data validation and correction
    bool validate_spool_profile(const SpoolProfile& spool);
    SpoolProfile correct_spool_measurements(const SpoolProfile& spool);
    
    // Prediction utilities
    double interpolate_usage_trend(const std::vector<std::pair<std::chrono::system_clock::time_point, double>>& usage_history);
    std::chrono::minutes estimate_print_time_from_filament_length(double length_mm, double average_speed_mm_per_min);
    
    // Export utilities
    std::string export_spool_to_json(const SpoolProfile& spool);
    SpoolProfile import_spool_from_json(const std::string& json_data);
    
    std::string generate_spool_qr_code_data(const SpoolProfile& spool);
    SpoolProfile parse_spool_qr_code_data(const std::string& qr_data);
}

} // namespace filament
} // namespace mako