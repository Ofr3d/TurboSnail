/**
 * @file retraction_manager.hpp
 * @brief Industrial-grade retraction and wipe management system
 *
 * Provides advanced retraction strategies, wipe patterns, and oozing prevention
 * for high-quality 3D printing with minimal stringing and artifacts.
 */

#pragma once

#include "../engine/geometry/geometry_types.hpp"
#include "../config/printers/printer_profile.hpp"
#include <vector>
#include <string>
#include <functional>

namespace turbo_snail {
namespace output {

/**
 * @brief Retraction strategies for different materials and scenarios
 */
enum class RetractionStrategy {
    BASIC,              // Simple distance-based retraction
    ADVANCED,           // Speed-optimized retraction
    PRESSURE_ADVANCE,    // Pressure advance compensation
    LINEAR_ADVANCE,     // Linear advance (Klipper)
    SMART,              // Context-aware retraction
    FILAMENT_SPECIFIC   // Material-specific optimization
};

/**
 * @brief Wipe patterns for nozzle cleaning
 */
enum class WipePattern {
    NONE,               // No wiping
    LINEAR,             // Straight line wipe
    CIRCULAR,           // Circular wipe pattern
    SPIRAL,             // Spiral wipe
    CUSTOM,             // User-defined pattern
    ADAPTIVE            // Adaptive to geometry
};

/**
 * @brief Coasting settings for end-of-extrusion optimization
 */
struct CoastingSettings {
    bool enabled = false;
    double coasting_distance = 0.2;        // Distance before end to stop extrusion
    double coasting_speed_factor = 1.2;    // Speed multiplier during coasting
    bool adaptive_coasting = true;          // Adjust based on extrusion length
    double min_coast_distance = 0.1;       // Minimum coasting distance
    double max_coast_distance = 2.0;       // Maximum coasting distance
};

/**
 * @brief Advanced retraction parameters
 */
struct RetractionParams {
    // Basic retraction settings
    double retraction_distance = 1.0;       // mm
    double retraction_speed = 35.0;         // mm/s
    double deretraction_speed = 40.0;       // mm/s (unretraction)
    double extra_prime_amount = 0.0;       // Extra material on deretraction

    // Advanced settings
    double minimum_extrusion = 0.1;          // Minimum extrusion before retraction
    double travel_threshold = 2.0;          // Minimum travel distance for retraction
    bool z_hop_enabled = true;              // Z-hop during retraction
    double z_hop_height = 0.4;              // Z-hop height
    double z_hop_speed = 5.0;               // Z-hop speed

    // Pressure advance settings
    double pressure_advance_factor = 0.05;   // Pressure advance factor (K)
    double pressure_advance_smooth_time = 0.04; // Smoothing time (seconds)

    // Linear advance settings
    double linear_advance_factor = 0.04;     // Linear advance factor
    bool linear_advance_enabled = false;

    // Coasting settings
    CoastingSettings coasting;

    // Wipe settings
    WipePattern wipe_pattern = WipePattern::LINEAR;
    double wipe_distance = 1.0;             // mm
    double wipe_speed = 25.0;               // mm/s
    int wipe_count = 1;                      // Number of wipe passes

    // Smart retraction settings
    bool smart_retraction = true;            // Enable smart retraction logic
    double overhang_threshold = 45.0;        // Degrees for overhang detection
    double bridge_threshold = 2.0;           // mm for bridge detection
};

/**
 * @brief Retraction event data
 */
struct RetractionEvent {
    double position_x = 0.0;
    double position_y = 0.0;
    double position_z = 0.0;
    double extruder_position = 0.0;
    double retraction_amount = 0.0;
    double retraction_speed = 0.0;
    bool is_z_hop = false;
    double z_hop_height = 0.0;
    std::string reason;
    double timestamp = 0.0;
};

/**
 * @brief Wipe pattern data
 */
struct WipePatternData {
    std::vector<geometry::Point2D> wipe_points;
    double wipe_distance = 0.0;
    double wipe_speed = 0.0;
    WipePattern pattern_type = WipePattern::LINEAR;
    std::string description;
};

/**
 * @brief Retraction statistics
 */
struct RetractionStats {
    size_t total_retractions = 0;
    size_t smart_retractions = 0;
    size_t z_hop_operations = 0;
    size_t coasting_operations = 0;
    size_t wipe_operations = 0;
    double total_retraction_distance = 0.0;
    double total_travel_distance_saved = 0.0;
    double total_time_saved = 0.0;
    double average_retraction_distance = 0.0;
    double retraction_efficiency = 0.0;
    size_t stringing_prevention_events = 0;
    size_t ooze_control_events = 0;
};

/**
 * @brief Industrial-grade retraction and wipe manager
 */
class RetractionManager {
public:
    RetractionManager();
    ~RetractionManager() = default;

    // Main interface
    std::string generate_retraction_gcode(const geometry::Point3D& position,
                                         const RetractionParams& params,
                                         const std::string& reason = "Travel move");

    std::string generate_deretraction_gcode(const geometry::Point3D& position,
                                           const RetractionParams& params);

    std::string generate_wipe_gcode(const geometry::Point3D& start_position,
                                   const geometry::Point3D& target_position,
                                   const RetractionParams& params);

    std::string generate_coasting_gcode(const geometry::Point3D& position,
                                       double distance_to_end,
                                       const RetractionParams& params);

    // Configuration
    void set_retraction_params(const RetractionParams& params);
    void set_retraction_strategy(RetractionStrategy strategy);
    void enable_pressure_advance(bool enable, double factor = 0.05);
    void enable_linear_advance(bool enable, double factor = 0.04);
    void enable_smart_retraction(bool enable);

    // Pattern management
    void set_wipe_pattern(WipePattern pattern);
    void set_custom_wipe_pattern(const std::vector<geometry::Point2D>& custom_pattern);
    void enable_adaptive_wiping(bool enable);

    // Decision making
    bool should_retract(const geometry::Point3D& current_pos,
                       const geometry::Point3D& target_pos,
                       const RetractionParams& params) const;

    bool should_apply_coasting(const geometry::Point3D& position,
                               double remaining_extrusion_length,
                               const RetractionParams& params) const;

    bool should_wipe(const geometry::Point3D& position,
                    const RetractionParams& params) const;

    // Statistics and analysis
    const RetractionStats& get_retraction_stats() const;
    std::string generate_retraction_report() const;
    double calculate_retraction_efficiency() const;
    std::vector<std::string> get_optimization_recommendations() const;

    // Advanced features
    void enable_real_time_adaptation(bool enable);
    void set_material_profile(const std::string& material_type);
    void enable_predictive_retraction(bool enable);
    void enable_machine_learning_optimization(bool enable);

    // Validation and testing
    bool validate_retraction_params(const RetractionParams& params, std::string& error_message) const;
    bool validate_wipe_pattern(const WipePatternData& pattern, std::string& error_message) const;

    // Event tracking
    void log_retraction_event(const RetractionEvent& event);
    std::vector<RetractionEvent> get_retraction_history() const;
    void clear_retraction_history();

private:
    // Configuration
    RetractionParams params_;
    RetractionStrategy strategy_ = RetractionStrategy::SMART;
    std::string material_type_ = "PLA";
    bool real_time_adaptation_enabled_ = false;
    bool predictive_retraction_enabled_ = false;
    bool ml_optimization_enabled_ = false;

    // State tracking
    bool is_retracted_ = false;
    double current_extruder_position_ = 0.0;
    geometry::Point3D last_position_;
    RetractionStats stats_;
    std::vector<RetractionEvent> retraction_history_;

    // Pattern generators
    WipePatternData generate_linear_wipe(const geometry::Point3D& position, const RetractionParams& params);
    WipePatternData generate_circular_wipe(const geometry::Point3D& position, const RetractionParams& params);
    WipePatternData generate_spiral_wipe(const geometry::Point3D& position, const RetractionParams& params);
    WipePatternData generate_adaptive_wipe(const geometry::Point3D& position, const RetractionParams& params);

    // Strategy implementations
    std::string apply_basic_retraction(const geometry::Point3D& position, const RetractionParams& params);
    std::string apply_advanced_retraction(const geometry::Point3D& position, const RetractionParams& params);
    std::string apply_pressure_advance_retraction(const geometry::Point3D& position, const RetractionParams& params);
    std::string apply_linear_advance_retraction(const geometry::Point3D& position, const RetractionParams& params);
    std::string apply_smart_retraction(const geometry::Point3D& position, const RetractionParams& params);
    std::string apply_filament_specific_retraction(const geometry::Point3D& position, const RetractionParams& params);

    // Smart decision logic
    bool detect_overhang(const geometry::Point3D& position, const RetractionParams& params) const;
    bool detect_bridge(const geometry::Point3D& position, const RetractionParams& params) const;
    bool detect_high_speed_move(const geometry::Point3D& from, const geometry::Point3D& to) const;
    bool detect_long_travel(const geometry::Point3D& from, const geometry::Point3D& to) const;

    // Optimization algorithms
    double calculate_optimal_retraction_distance(const geometry::Point3D& position,
                                                const RetractionParams& params) const;

    double calculate_optimal_retraction_speed(const geometry::Point3D& position,
                                             const RetractionParams& params) const;

    double calculate_adaptive_coasting_distance(double extrusion_length,
                                               const RetractionParams& params) const;

    // Material-specific optimization
    void optimize_for_material(const std::string& material_type);
    RetractionParams get_material_optimized_params(const std::string& material_type) const;

    // Helper methods
    void update_statistics(const RetractionEvent& event);
    void reset_statistics();
    std::string format_gcode_command(const std::string& command, const geometry::Point3D& position, double value = 0.0) const;

    // Advanced features
    void apply_machine_learning_optimization(RetractionParams& params) const;
    void apply_predictive_retraction_logic(const geometry::Point3D& current_pos,
                                          const geometry::Point3D& target_pos,
                                          RetractionParams& params) const;

    // Utility methods
    double calculate_travel_distance(const geometry::Point3D& from, const geometry::Point3D& to) const;
    bool is_overhang_geometry(const geometry::Point3D& position) const;
    bool is_bridge_geometry(const geometry::Point3D& position) const;
};

/**
 * @brief Utility functions for retraction management
 */
namespace retraction_utils {
    std::string strategy_to_string(RetractionStrategy strategy);
    std::string wipe_pattern_to_string(WipePattern pattern);
    std::string material_default_settings(const std::string& material_type);

    double estimate_stringing_reduction(const RetractionParams& params);
    double estimate_time_savings(const RetractionParams& params);
    double estimate_material_savings(const RetractionParams& params);

    bool validate_retraction_distance(double distance, const std::string& material_type);
    bool validate_retraction_speed(double speed, const std::string& material_type);
    bool validate_wipe_distance(double distance, const std::string& printer_type);

    std::vector<std::string> get_material_compatibility_list();
    std::vector<std::string> get_printer_compatibility_list();
}

} // namespace output
} // namespace turbo_snail