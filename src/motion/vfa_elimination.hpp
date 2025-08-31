#pragma once

#include <vector>
#include <unordered_map>
#include <complex>
#include <memory>

namespace mako {
namespace motion {

/**
 * @brief VFA (Vertical Fine Artifacts) frequency analysis result
 */
struct VFAFrequency {
    double frequency_hz;        // Problematic frequency
    double amplitude;           // Artifact amplitude 
    double phase_angle;         // Phase relationship
    double confidence;          // Detection confidence (0-1)
    std::string source;         // "X-axis", "Y-axis", "Z-axis", "extruder"
};

/**
 * @brief Speed range that should be avoided due to resonance
 */
struct ProblematicSpeedRange {
    double min_speed;          // mm/s
    double max_speed;          // mm/s
    double resonance_frequency; // Hz
    double severity;           // 0-1, how bad the artifacts are
    std::string axis;          // Which axis causes the problem
};

/**
 * @brief Motion segment with VFA-optimized parameters
 */
struct MotionSegment {
    double start_x, start_y, start_z;
    double end_x, end_y, end_z;
    double optimized_speed;     // VFA-safe speed
    double original_speed;      // Speed before optimization
    double acceleration;        // Recommended acceleration
    double jerk;               // Recommended jerk
    bool speed_modified;        // Whether speed was changed
    std::string modification_reason; // Why speed was changed
};

/**
 * @brief Revolutionary VFA elimination system
 * 
 * Features:
 * - Real-time resonance frequency detection
 * - Speed optimization to avoid VFA frequencies  
 * - Acceleration and jerk tuning
 * - Multi-axis vibration analysis
 * - Dynamic speed adaptation during printing
 */
class VFAEliminationSystem {
private:
    // Detected problematic frequencies
    std::vector<VFAFrequency> detected_frequencies_;
    
    // Speed ranges to avoid
    std::vector<ProblematicSpeedRange> problematic_speeds_;
    
    // Configuration
    struct Config {
        double frequency_resolution = 0.5;      // Hz resolution for analysis
        double min_frequency = 5.0;             // Hz minimum frequency to analyze
        double max_frequency = 200.0;           // Hz maximum frequency to analyze  
        double artifact_threshold = 0.1;        // Minimum amplitude to consider artifact
        double confidence_threshold = 0.7;      // Minimum confidence for frequency detection
        double speed_tolerance = 0.1;           // Speed change tolerance (10%)
        bool enable_dynamic_adaptation = true;   // Real-time adaptation
        bool enable_acceleration_tuning = true; // Tune acceleration/jerk
    } config_;
    
    // Printer mechanical characteristics
    struct MechanicalProfile {
        double belt_pitch = 2.0;                // mm belt pitch (GT2)
        double pulley_teeth = 20;               // Pulley tooth count
        double steps_per_mm_x = 80.0;           // X-axis steps per mm
        double steps_per_mm_y = 80.0;           // Y-axis steps per mm  
        double frame_resonance_freq = 25.0;     // Hz typical frame resonance
        double hotend_resonance_freq = 45.0;    // Hz hotend assembly resonance
        double bed_resonance_freq = 15.0;       // Hz bed resonance
        double max_acceleration = 3000.0;       // mm/s² maximum acceleration
        double max_jerk = 20.0;                 // mm/s maximum jerk
    } mechanical_profile_;
    
public:
    VFAEliminationSystem();
    
    /**
     * @brief Initialize with printer mechanical profile
     * @param profile Mechanical characteristics of the printer
     */
    void initialize(const MechanicalProfile& profile);
    
    /**
     * @brief Perform VFA frequency analysis on test data
     * @param acceleration_data Time-series acceleration measurements  
     * @param sampling_rate_hz Sampling rate of the data
     * @return Detected problematic frequencies
     */
    std::vector<VFAFrequency> analyze_frequencies(const std::vector<double>& acceleration_data,
                                                 double sampling_rate_hz);
    
    /**
     * @brief Generate calibration test G-code for VFA detection
     * @param test_speeds Vector of speeds to test
     * @param test_distance_mm Distance to travel at each speed
     * @return G-code string for VFA calibration test
     */
    std::string generate_vfa_calibration_gcode(const std::vector<double>& test_speeds,
                                              double test_distance_mm = 100.0);
    
    /**
     * @brief Analyze motion path and optimize speeds to avoid VFA
     * @param motion_segments Input motion segments
     * @return VFA-optimized motion segments
     */
    std::vector<MotionSegment> optimize_motion_path(const std::vector<MotionSegment>& motion_segments);
    
    /**
     * @brief Real-time speed adjustment based on current motion
     * @param current_speed Current printing speed
     * @param direction_x Motion direction X component  
     * @param direction_y Motion direction Y component
     * @param segment_length Length of current segment
     * @return Optimized speed and motion parameters
     */
    std::tuple<double, double, double> get_realtime_speed_adjustment(double current_speed,
                                                                   double direction_x,
                                                                   double direction_y,
                                                                   double segment_length);
    
    /**
     * @brief Update problematic frequency database from calibration results
     * @param frequencies Detected frequencies from calibration
     */
    void update_frequency_database(const std::vector<VFAFrequency>& frequencies);
    
    /**
     * @brief Get current list of problematic speed ranges
     */
    std::vector<ProblematicSpeedRange> get_problematic_speeds() const { return problematic_speeds_; }
    
    /**
     * @brief Configure VFA elimination parameters
     */
    void set_config(const Config& config) { config_ = config; }
    Config& get_config() { return config_; }
    
    void set_mechanical_profile(const MechanicalProfile& profile) { mechanical_profile_ = profile; }
    MechanicalProfile& get_mechanical_profile() { return mechanical_profile_; }

private:
    /**
     * @brief Perform Fast Fourier Transform on acceleration data
     * @param data Time-series data
     * @return Frequency domain representation
     */
    std::vector<std::complex<double>> perform_fft(const std::vector<double>& data);
    
    /**
     * @brief Calculate resonance frequencies based on mechanical parameters
     * @return Predicted resonance frequencies
     */
    std::vector<double> calculate_predicted_resonances();
    
    /**
     * @brief Convert speed to frequency for given axis
     * @param speed_mm_s Speed in mm/s
     * @param axis "X" or "Y"
     * @return Frequency in Hz
     */
    double speed_to_frequency(double speed_mm_s, const std::string& axis);
    
    /**
     * @brief Convert frequency back to speed for given axis
     * @param frequency_hz Frequency in Hz
     * @param axis "X" or "Y"  
     * @return Speed in mm/s
     */
    double frequency_to_speed(double frequency_hz, const std::string& axis);
    
    /**
     * @brief Check if speed causes resonance on any axis
     * @param speed Speed to check
     * @param direction_x X motion component
     * @param direction_y Y motion component
     * @return Resonance severity (0 = no resonance, 1 = max resonance)
     */
    double check_resonance_severity(double speed, double direction_x, double direction_y);
    
    /**
     * @brief Find alternative speed that avoids resonance
     * @param target_speed Desired speed
     * @param direction_x X motion component
     * @param direction_y Y motion component  
     * @return Safe alternative speed
     */
    double find_safe_alternative_speed(double target_speed, double direction_x, double direction_y);
    
    /**
     * @brief Optimize acceleration and jerk to minimize vibrations
     * @param speed Printing speed
     * @param segment_length Segment length
     * @return Optimized acceleration and jerk
     */
    std::pair<double, double> optimize_acceleration_jerk(double speed, double segment_length);
    
    /**
     * @brief Apply window function to data before FFT
     * @param data Input data
     * @param window_type "hamming", "hanning", "blackman"
     * @return Windowed data
     */
    std::vector<double> apply_window_function(const std::vector<double>& data,
                                            const std::string& window_type = "hamming");
    
    /**
     * @brief Calculate confidence in frequency detection
     * @param fft_magnitude FFT magnitude data
     * @param frequency_index Index of detected frequency
     * @return Confidence score 0-1
     */
    double calculate_frequency_confidence(const std::vector<double>& fft_magnitude, 
                                        int frequency_index);
};

/**
 * @brief Adaptive Pressure Advance system
 * 
 * Dynamically adjusts pressure advance based on:
 * - Print speed changes
 * - Direction changes  
 * - Acceleration patterns
 * - Extruder characteristics
 */
class AdaptivePressureAdvance {
private:
    // Pressure advance lookup table
    struct PAEntry {
        double speed_range_min;
        double speed_range_max;  
        double acceleration_range_min;
        double acceleration_range_max;
        double pa_value;
        double confidence;
    };
    
    std::vector<PAEntry> pa_lookup_table_;
    
    // Configuration
    struct Config {
        double base_pa_value = 0.05;           // Base pressure advance value
        double max_pa_adjustment = 0.02;       // Maximum PA adjustment
        double speed_sensitivity = 0.001;      // PA change per mm/s speed change
        double accel_sensitivity = 0.00001;    // PA change per mm/s² acceleration
        double direction_change_bonus = 0.01;  // Extra PA for direction changes
        bool enable_dynamic_adjustment = true; // Real-time PA updates
        double update_frequency_hz = 100.0;    // Update rate
    } config_;
    
    // Extruder characteristics
    struct ExtruderProfile {
        double filament_diameter = 1.75;       // mm
        double nozzle_diameter = 0.4;          // mm  
        double hotend_length = 25.0;           // mm from drive gear to nozzle
        double bowden_length = 0.0;            // mm (0 for direct drive)
        double max_flow_rate = 15.0;           // mm³/s
        double pressure_response_time = 0.05;  // seconds
    } extruder_profile_;
    
    // Current state
    double current_pa_value_;
    double last_speed_;
    double last_acceleration_;
    std::chrono::high_resolution_clock::time_point last_update_time_;
    
public:
    AdaptivePressureAdvance();
    
    /**
     * @brief Initialize with extruder profile
     * @param profile Extruder mechanical characteristics
     */
    void initialize(const ExtruderProfile& profile);
    
    /**
     * @brief Calibrate pressure advance using test patterns
     * @param test_speeds Vector of speeds to test
     * @param test_accelerations Vector of accelerations to test
     * @return Calibration G-code
     */
    std::string generate_pa_calibration_gcode(const std::vector<double>& test_speeds,
                                             const std::vector<double>& test_accelerations);
    
    /**
     * @brief Update PA lookup table from calibration results
     * @param speed Speed during test
     * @param acceleration Acceleration during test
     * @param optimal_pa_value Best PA value found
     * @param quality_score Quality score (0-1)
     */
    void update_calibration_data(double speed, double acceleration, 
                               double optimal_pa_value, double quality_score);
    
    /**
     * @brief Get adaptive PA value for current motion conditions
     * @param speed Current print speed
     * @param acceleration Current acceleration
     * @param direction_change_angle Angle change in degrees (0-180)
     * @param extrusion_rate Current extrusion rate mm³/s
     * @return Optimized pressure advance value
     */
    double get_adaptive_pa_value(double speed, double acceleration,
                               double direction_change_angle, double extrusion_rate);
    
    /**
     * @brief Real-time PA update based on motion state
     * @param current_speed Current printing speed
     * @param current_acceleration Current acceleration
     * @param time_delta_s Time since last update
     * @return Updated PA value
     */
    double update_realtime_pa(double current_speed, double current_acceleration, double time_delta_s);
    
    /**
     * @brief Generate G-code command to set new PA value
     * @param pa_value New pressure advance value
     * @param firmware_type "marlin", "klipper", "reprapfirmware"
     * @return G-code command string
     */
    std::string generate_pa_gcode(double pa_value, const std::string& firmware_type = "marlin");
    
    /**
     * @brief Get current PA value
     */
    double get_current_pa_value() const { return current_pa_value_; }
    
    /**
     * @brief Configuration setters
     */
    void set_config(const Config& config) { config_ = config; }
    Config& get_config() { return config_; }
    
    void set_extruder_profile(const ExtruderProfile& profile) { extruder_profile_ = profile; }
    ExtruderProfile& get_extruder_profile() { return extruder_profile_; }

private:
    /**
     * @brief Interpolate PA value from lookup table
     * @param speed Current speed
     * @param acceleration Current acceleration
     * @return Interpolated PA value
     */
    double interpolate_pa_value(double speed, double acceleration);
    
    /**
     * @brief Calculate PA adjustment for speed changes
     * @param speed_change Change in speed mm/s
     * @return PA adjustment
     */
    double calculate_speed_pa_adjustment(double speed_change);
    
    /**
     * @brief Calculate PA adjustment for acceleration changes  
     * @param acceleration_change Change in acceleration mm/s²
     * @return PA adjustment
     */
    double calculate_acceleration_pa_adjustment(double acceleration_change);
    
    /**
     * @brief Calculate PA adjustment for direction changes
     * @param angle_change Direction change in degrees
     * @return PA adjustment
     */
    double calculate_direction_pa_adjustment(double angle_change);
    
    /**
     * @brief Smooth PA value changes to prevent abrupt transitions
     * @param target_pa Target PA value
     * @param current_pa Current PA value
     * @param time_delta Time since last update
     * @return Smoothed PA value
     */
    double smooth_pa_transition(double target_pa, double current_pa, double time_delta);
};

/**
 * @brief Motion optimization presets
 */
namespace motion_presets {
    
    /**
     * @brief High-quality preset with maximum VFA elimination
     */
    std::pair<VFAEliminationSystem::Config, AdaptivePressureAdvance::Config> quality_preset();
    
    /**
     * @brief Balanced preset for general use
     */
    std::pair<VFAEliminationSystem::Config, AdaptivePressureAdvance::Config> balanced_preset();
    
    /**
     * @brief Speed-focused preset with minimal motion constraints
     */  
    std::pair<VFAEliminationSystem::Config, AdaptivePressureAdvance::Config> speed_preset();
    
    /**
     * @brief Preset for high-precision applications
     */
    std::pair<VFAEliminationSystem::Config, AdaptivePressureAdvance::Config> precision_preset();
}

} // namespace motion
} // namespace mako