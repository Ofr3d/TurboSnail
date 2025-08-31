#include "vfa_elimination.hpp"
#include <algorithm>
#include <cmath>
#include <sstream>
#include <iomanip>
#include <chrono>
#include <numeric>

namespace mako {
namespace motion {

// === VFA ELIMINATION SYSTEM ===

VFAEliminationSystem::VFAEliminationSystem() {
    // Initialize with common problematic frequencies
    update_frequency_database({
        {25.0, 0.8, 0.0, 0.9, "Frame resonance"},
        {45.0, 0.6, 0.0, 0.8, "Hotend resonance"}, 
        {15.0, 0.7, 0.0, 0.7, "Bed resonance"},
        {80.0, 0.5, 0.0, 0.6, "Stepper resonance"}
    });
}

void VFAEliminationSystem::initialize(const MechanicalProfile& profile) {
    mechanical_profile_ = profile;
    
    // Calculate predicted resonance frequencies based on mechanical profile
    auto predicted_freqs = calculate_predicted_resonances();
    
    std::vector<VFAFrequency> initial_frequencies;
    for (double freq : predicted_freqs) {
        VFAFrequency vfa_freq;
        vfa_freq.frequency_hz = freq;
        vfa_freq.amplitude = 0.5; // Default amplitude
        vfa_freq.phase_angle = 0.0;
        vfa_freq.confidence = 0.8; // High confidence for predicted frequencies
        vfa_freq.source = "Predicted mechanical resonance";
        initial_frequencies.push_back(vfa_freq);
    }
    
    update_frequency_database(initial_frequencies);
}

std::vector<VFAFrequency> VFAEliminationSystem::analyze_frequencies(
    const std::vector<double>& acceleration_data, double sampling_rate_hz) {
    
    std::vector<VFAFrequency> detected_frequencies;
    
    if (acceleration_data.size() < 64) {
        return detected_frequencies; // Need minimum data for FFT
    }
    
    // Apply window function to reduce spectral leakage
    auto windowed_data = apply_window_function(acceleration_data, "hamming");
    
    // Perform FFT
    auto fft_result = perform_fft(windowed_data);
    
    // Calculate magnitude spectrum
    std::vector<double> magnitude_spectrum;
    magnitude_spectrum.reserve(fft_result.size() / 2);
    
    for (size_t i = 0; i < fft_result.size() / 2; ++i) {
        double magnitude = std::abs(fft_result[i]);
        magnitude_spectrum.push_back(magnitude);
    }
    
    // Find peaks in magnitude spectrum
    double frequency_resolution = sampling_rate_hz / acceleration_data.size();
    
    for (size_t i = 1; i < magnitude_spectrum.size() - 1; ++i) {
        double frequency = i * frequency_resolution;
        
        // Skip frequencies outside our range of interest
        if (frequency < config_.min_frequency || frequency > config_.max_frequency) {
            continue;
        }
        
        // Check if this is a local maximum
        if (magnitude_spectrum[i] > magnitude_spectrum[i-1] && 
            magnitude_spectrum[i] > magnitude_spectrum[i+1] &&
            magnitude_spectrum[i] > config_.artifact_threshold) {
            
            double confidence = calculate_frequency_confidence(magnitude_spectrum, i);
            
            if (confidence >= config_.confidence_threshold) {
                VFAFrequency freq;
                freq.frequency_hz = frequency;
                freq.amplitude = magnitude_spectrum[i];
                freq.phase_angle = std::arg(fft_result[i]) * 180.0 / M_PI;
                freq.confidence = confidence;
                freq.source = "FFT analysis";
                
                detected_frequencies.push_back(freq);
            }
        }
    }
    
    return detected_frequencies;
}

std::string VFAEliminationSystem::generate_vfa_calibration_gcode(
    const std::vector<double>& test_speeds, double test_distance_mm) {
    
    std::ostringstream gcode;
    gcode << std::fixed << std::setprecision(1);
    
    // G-code header
    gcode << "; MakoSlicer VFA Calibration Test\n";
    gcode << "; Generated: " << std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::system_clock::now().time_since_epoch()).count() << "\n";
    gcode << ";\n";
    gcode << "; Instructions:\n";
    gcode << "; 1. Run this test with accelerometer attached\n";
    gcode << "; 2. Record vibration data during each speed segment\n";
    gcode << "; 3. Analyze results with VFA analysis tools\n";
    gcode << ";\n";
    
    // Initial setup
    gcode << "G28 ; Home all axes\n";
    gcode << "G1 Z10 F3000 ; Raise Z to safe height\n";
    gcode << "G1 X50 Y50 F6000 ; Move to start position\n";
    gcode << "M83 ; Relative extrusion mode\n";
    gcode << "\n";
    
    // Test each speed
    for (size_t i = 0; i < test_speeds.size(); ++i) {
        double speed = test_speeds[i];
        double feedrate = speed * 60.0; // Convert mm/s to mm/min
        
        gcode << "; Test Speed: " << speed << " mm/s (" << feedrate << " mm/min)\n";
        gcode << "M117 Testing " << speed << "mm/s ; Display message\n";
        
        // X-axis test
        gcode << "G1 X50 F" << feedrate << " ; Reset X position\n";
        gcode << "G4 P500 ; Dwell 500ms for stabilization\n";
        gcode << "M400 ; Wait for moves to complete\n";
        gcode << "; BEGIN_X_AXIS_TEST_" << speed << "\n";
        gcode << "G1 X" << (50 + test_distance_mm) << " F" << feedrate << "\n";
        gcode << "G1 X50 F" << feedrate << "\n";
        gcode << "G1 X" << (50 + test_distance_mm) << " F" << feedrate << "\n";
        gcode << "; END_X_AXIS_TEST_" << speed << "\n";
        gcode << "M400 ; Wait for moves to complete\n";
        gcode << "G4 P1000 ; Pause between tests\n";
        
        // Y-axis test  
        gcode << "G1 Y50 F" << feedrate << " ; Reset Y position\n";
        gcode << "G4 P500 ; Dwell 500ms for stabilization\n";
        gcode << "M400 ; Wait for moves to complete\n";
        gcode << "; BEGIN_Y_AXIS_TEST_" << speed << "\n";
        gcode << "G1 Y" << (50 + test_distance_mm) << " F" << feedrate << "\n";
        gcode << "G1 Y50 F" << feedrate << "\n";
        gcode << "G1 Y" << (50 + test_distance_mm) << " F" << feedrate << "\n";
        gcode << "; END_Y_AXIS_TEST_" << speed << "\n";
        gcode << "M400 ; Wait for moves to complete\n";
        gcode << "G4 P2000 ; Long pause between speeds\n";
        gcode << "\n";
    }
    
    // End of test
    gcode << "M117 VFA Test Complete ; Display completion message\n";
    gcode << "G1 Z20 F3000 ; Raise Z\n";
    gcode << "G28 X Y ; Home XY\n";
    gcode << "M84 ; Disable steppers\n";
    
    return gcode.str();
}

std::vector<MotionSegment> VFAEliminationSystem::optimize_motion_path(
    const std::vector<MotionSegment>& motion_segments) {
    
    std::vector<MotionSegment> optimized_segments;
    optimized_segments.reserve(motion_segments.size());
    
    for (const auto& segment : motion_segments) {
        MotionSegment optimized = segment;
        
        // Calculate motion direction
        double dx = segment.end_x - segment.start_x;
        double dy = segment.end_y - segment.start_y;
        double length = std::sqrt(dx * dx + dy * dy);
        
        if (length > 0.0) {
            double direction_x = dx / length;
            double direction_y = dy / length;
            
            // Check for resonance at current speed
            double resonance_severity = check_resonance_severity(
                segment.original_speed, direction_x, direction_y);
            
            if (resonance_severity > 0.3) { // Significant resonance detected
                // Find alternative speed
                double safe_speed = find_safe_alternative_speed(
                    segment.original_speed, direction_x, direction_y);
                
                optimized.optimized_speed = safe_speed;
                optimized.speed_modified = true;
                optimized.modification_reason = "Avoiding resonance at " + 
                    std::to_string(resonance_severity * 100.0) + "% severity";
                
                // Optimize acceleration and jerk for new speed
                auto [accel, jerk] = optimize_acceleration_jerk(safe_speed, length);
                optimized.acceleration = accel;
                optimized.jerk = jerk;
                
            } else {
                // Speed is safe, keep original
                optimized.optimized_speed = segment.original_speed;
                optimized.speed_modified = false;
                optimized.modification_reason = "Speed is VFA-safe";
            }
        }
        
        optimized_segments.push_back(optimized);
    }
    
    return optimized_segments;
}

std::tuple<double, double, double> VFAEliminationSystem::get_realtime_speed_adjustment(
    double current_speed, double direction_x, double direction_y, double segment_length) {
    
    if (!config_.enable_dynamic_adaptation) {
        return std::make_tuple(current_speed, 0.0, 0.0);
    }
    
    double resonance_severity = check_resonance_severity(current_speed, direction_x, direction_y);
    
    if (resonance_severity > 0.2) {
        double optimized_speed = find_safe_alternative_speed(current_speed, direction_x, direction_y);
        auto [accel, jerk] = optimize_acceleration_jerk(optimized_speed, segment_length);
        
        return std::make_tuple(optimized_speed, accel, jerk);
    }
    
    return std::make_tuple(current_speed, 0.0, 0.0);
}

void VFAEliminationSystem::update_frequency_database(const std::vector<VFAFrequency>& frequencies) {
    // Merge new frequencies with existing database
    for (const auto& new_freq : frequencies) {
        bool found_existing = false;
        
        // Check if frequency already exists (within tolerance)
        for (auto& existing_freq : detected_frequencies_) {
            if (std::abs(existing_freq.frequency_hz - new_freq.frequency_hz) < 
                config_.frequency_resolution) {
                
                // Update existing frequency with weighted average
                double weight = new_freq.confidence;
                existing_freq.amplitude = (existing_freq.amplitude + new_freq.amplitude * weight) 
                    / (1.0 + weight);
                existing_freq.confidence = std::max(existing_freq.confidence, new_freq.confidence);
                found_existing = true;
                break;
            }
        }
        
        if (!found_existing) {
            detected_frequencies_.push_back(new_freq);
        }
    }
    
    // Convert frequencies to problematic speed ranges
    problematic_speeds_.clear();
    
    for (const auto& freq : detected_frequencies_) {
        if (freq.confidence >= config_.confidence_threshold) {
            // Convert frequency to speed ranges for X and Y axes
            ProblematicSpeedRange x_range;
            x_range.resonance_frequency = freq.frequency_hz;
            x_range.severity = freq.amplitude;
            x_range.axis = "X";
            
            double center_speed_x = frequency_to_speed(freq.frequency_hz, "X");
            double speed_tolerance = center_speed_x * config_.speed_tolerance;
            x_range.min_speed = std::max(1.0, center_speed_x - speed_tolerance);
            x_range.max_speed = center_speed_x + speed_tolerance;
            
            problematic_speeds_.push_back(x_range);
            
            // Same for Y axis
            ProblematicSpeedRange y_range = x_range;
            y_range.axis = "Y";
            double center_speed_y = frequency_to_speed(freq.frequency_hz, "Y");
            speed_tolerance = center_speed_y * config_.speed_tolerance;
            y_range.min_speed = std::max(1.0, center_speed_y - speed_tolerance);
            y_range.max_speed = center_speed_y + speed_tolerance;
            
            problematic_speeds_.push_back(y_range);
        }
    }
}

// === PRIVATE HELPER FUNCTIONS ===

std::vector<std::complex<double>> VFAEliminationSystem::perform_fft(const std::vector<double>& data) {
    size_t n = data.size();
    
    // Simple DFT implementation (for production, use FFTW or similar optimized library)
    std::vector<std::complex<double>> result(n);
    
    for (size_t k = 0; k < n; ++k) {
        std::complex<double> sum(0.0, 0.0);
        
        for (size_t i = 0; i < n; ++i) {
            double angle = -2.0 * M_PI * k * i / n;
            std::complex<double> w(std::cos(angle), std::sin(angle));
            sum += data[i] * w;
        }
        
        result[k] = sum;
    }
    
    return result;
}

std::vector<double> VFAEliminationSystem::calculate_predicted_resonances() {
    std::vector<double> resonances;
    
    // Frame resonance
    resonances.push_back(mechanical_profile_.frame_resonance_freq);
    
    // Hotend resonance  
    resonances.push_back(mechanical_profile_.hotend_resonance_freq);
    
    // Bed resonance
    resonances.push_back(mechanical_profile_.bed_resonance_freq);
    
    // Stepper motor resonance (typically around steps_per_mm / belt_pitch)
    double x_stepper_freq = mechanical_profile_.steps_per_mm_x * 
        mechanical_profile_.belt_pitch / mechanical_profile_.pulley_teeth;
    double y_stepper_freq = mechanical_profile_.steps_per_mm_y * 
        mechanical_profile_.belt_pitch / mechanical_profile_.pulley_teeth;
    
    resonances.push_back(x_stepper_freq);
    resonances.push_back(y_stepper_freq);
    
    // Belt resonance harmonics
    for (int harmonic = 2; harmonic <= 4; ++harmonic) {
        resonances.push_back(mechanical_profile_.frame_resonance_freq * harmonic);
    }
    
    return resonances;
}

double VFAEliminationSystem::speed_to_frequency(double speed_mm_s, const std::string& axis) {
    double steps_per_mm = (axis == "X") ? mechanical_profile_.steps_per_mm_x : 
                                        mechanical_profile_.steps_per_mm_y;
    
    // Frequency = speed * steps_per_mm / steps_per_revolution
    // For GT2 belt: steps_per_revolution = pulley_teeth
    double frequency_hz = speed_mm_s * steps_per_mm / mechanical_profile_.pulley_teeth;
    
    return frequency_hz;
}

double VFAEliminationSystem::frequency_to_speed(double frequency_hz, const std::string& axis) {
    double steps_per_mm = (axis == "X") ? mechanical_profile_.steps_per_mm_x : 
                                        mechanical_profile_.steps_per_mm_y;
    
    double speed_mm_s = frequency_hz * mechanical_profile_.pulley_teeth / steps_per_mm;
    
    return speed_mm_s;
}

double VFAEliminationSystem::check_resonance_severity(
    double speed, double direction_x, double direction_y) {
    
    double max_severity = 0.0;
    
    for (const auto& problematic_range : problematic_speeds_) {
        // Calculate effective speed for this axis
        double axis_factor = (problematic_range.axis == "X") ? std::abs(direction_x) : 
                                                              std::abs(direction_y);
        double effective_speed = speed * axis_factor;
        
        // Check if effective speed falls within problematic range
        if (effective_speed >= problematic_range.min_speed && 
            effective_speed <= problematic_range.max_speed) {
            
            // Calculate severity based on how close we are to center of range
            double range_center = (problematic_range.min_speed + problematic_range.max_speed) / 2.0;
            double distance_from_center = std::abs(effective_speed - range_center);
            double range_width = problematic_range.max_speed - problematic_range.min_speed;
            
            double proximity_factor = 1.0 - (distance_from_center / (range_width / 2.0));
            double severity = problematic_range.severity * proximity_factor * axis_factor;
            
            max_severity = std::max(max_severity, severity);
        }
    }
    
    return max_severity;
}

double VFAEliminationSystem::find_safe_alternative_speed(
    double target_speed, double direction_x, double direction_y) {
    
    // Try speeds around the target speed
    std::vector<double> candidate_speeds;
    
    // Generate candidates above and below target speed
    for (double factor = 0.7; factor <= 1.4; factor += 0.05) {
        double candidate = target_speed * factor;
        if (candidate >= 5.0 && candidate <= 300.0) { // Reasonable speed limits
            candidate_speeds.push_back(candidate);
        }
    }
    
    // Find the candidate with lowest resonance severity, closest to target
    double best_speed = target_speed;
    double best_score = std::numeric_limits<double>::max();
    
    for (double candidate : candidate_speeds) {
        double resonance_severity = check_resonance_severity(candidate, direction_x, direction_y);
        double speed_deviation = std::abs(candidate - target_speed) / target_speed;
        
        // Score combines resonance avoidance and speed preference
        double score = resonance_severity * 2.0 + speed_deviation;
        
        if (score < best_score) {
            best_score = score;
            best_speed = candidate;
        }
    }
    
    return best_speed;
}

std::pair<double, double> VFAEliminationSystem::optimize_acceleration_jerk(
    double speed, double segment_length) {
    
    if (!config_.enable_acceleration_tuning) {
        return {mechanical_profile_.max_acceleration, mechanical_profile_.max_jerk};
    }
    
    // Calculate optimal acceleration based on segment length and speed
    double time_to_reach_speed = speed / mechanical_profile_.max_acceleration;
    double accel_distance = 0.5 * mechanical_profile_.max_acceleration * 
                           time_to_reach_speed * time_to_reach_speed;
    
    double optimal_acceleration;
    if (segment_length > 2.0 * accel_distance) {
        // Long segment - can use high acceleration
        optimal_acceleration = mechanical_profile_.max_acceleration * 0.9;
    } else {
        // Short segment - reduce acceleration to avoid overshoot
        optimal_acceleration = std::min(mechanical_profile_.max_acceleration,
                                       speed * speed / (segment_length * 0.5));
    }
    
    // Calculate optimal jerk (lower for smoother motion)
    double optimal_jerk = mechanical_profile_.max_jerk * 0.7;
    
    // Further reduce for speeds that might cause resonance
    double resonance_severity = check_resonance_severity(speed, 1.0, 0.0); // Check X-axis
    if (resonance_severity > 0.1) {
        optimal_acceleration *= (1.0 - resonance_severity * 0.5);
        optimal_jerk *= (1.0 - resonance_severity * 0.3);
    }
    
    return {optimal_acceleration, optimal_jerk};
}

std::vector<double> VFAEliminationSystem::apply_window_function(
    const std::vector<double>& data, const std::string& window_type) {
    
    std::vector<double> windowed_data = data;
    size_t n = data.size();
    
    for (size_t i = 0; i < n; ++i) {
        double window_value = 1.0;
        
        if (window_type == "hamming") {
            window_value = 0.54 - 0.46 * std::cos(2.0 * M_PI * i / (n - 1));
        } else if (window_type == "hanning") {
            window_value = 0.5 * (1.0 - std::cos(2.0 * M_PI * i / (n - 1)));
        } else if (window_type == "blackman") {
            window_value = 0.42 - 0.5 * std::cos(2.0 * M_PI * i / (n - 1)) + 
                          0.08 * std::cos(4.0 * M_PI * i / (n - 1));
        }
        
        windowed_data[i] *= window_value;
    }
    
    return windowed_data;
}

double VFAEliminationSystem::calculate_frequency_confidence(
    const std::vector<double>& fft_magnitude, int frequency_index) {
    
    if (frequency_index <= 0 || frequency_index >= static_cast<int>(fft_magnitude.size()) - 1) {
        return 0.0;
    }
    
    double peak_magnitude = fft_magnitude[frequency_index];
    
    // Calculate signal-to-noise ratio around the peak
    double noise_level = 0.0;
    int noise_samples = 0;
    
    // Sample noise from nearby bins (excluding immediate neighbors)
    for (int offset = 3; offset <= 10; ++offset) {
        if (frequency_index - offset >= 0) {
            noise_level += fft_magnitude[frequency_index - offset];
            noise_samples++;
        }
        if (frequency_index + offset < static_cast<int>(fft_magnitude.size())) {
            noise_level += fft_magnitude[frequency_index + offset];
            noise_samples++;
        }
    }
    
    if (noise_samples > 0) {
        noise_level /= noise_samples;
    }
    
    // Confidence is based on signal-to-noise ratio
    double snr = (noise_level > 0) ? peak_magnitude / noise_level : peak_magnitude;
    double confidence = std::min(1.0, (snr - 1.0) / 10.0); // Normalize to 0-1
    
    return std::max(0.0, confidence);
}

// === ADAPTIVE PRESSURE ADVANCE ===

AdaptivePressureAdvance::AdaptivePressureAdvance() 
    : current_pa_value_(0.05), last_speed_(0.0), last_acceleration_(0.0) {
    
    last_update_time_ = std::chrono::high_resolution_clock::now();
    
    // Initialize with default PA lookup table
    pa_lookup_table_ = {
        {0.0,   20.0,  0.0,    500.0,  0.03, 0.8},   // Low speed, low accel
        {20.0,  50.0,  0.0,    1000.0, 0.05, 0.9},   // Medium speed, medium accel
        {50.0,  100.0, 1000.0, 3000.0, 0.07, 0.8},   // High speed, high accel
        {100.0, 200.0, 1500.0, 5000.0, 0.09, 0.7},   // Very high speed/accel
    };
}

void AdaptivePressureAdvance::initialize(const ExtruderProfile& profile) {
    extruder_profile_ = profile;
    
    // Adjust base PA value based on extruder characteristics
    double length_factor = (extruder_profile_.hotend_length + extruder_profile_.bowden_length) / 50.0;
    double diameter_ratio = extruder_profile_.filament_diameter / 1.75;
    
    config_.base_pa_value = 0.03 * length_factor * diameter_ratio;
    current_pa_value_ = config_.base_pa_value;
}

std::string AdaptivePressureAdvance::generate_pa_calibration_gcode(
    const std::vector<double>& test_speeds, const std::vector<double>& test_accelerations) {
    
    std::ostringstream gcode;
    gcode << std::fixed << std::setprecision(3);
    
    // G-code header
    gcode << "; MakoSlicer Adaptive Pressure Advance Calibration\n";
    gcode << "; Generated: " << std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::system_clock::now().time_since_epoch()).count() << "\n";
    gcode << ";\n";
    
    // Setup
    gcode << "G28 ; Home all axes\n";
    gcode << "M104 S210 ; Set hotend temperature\n";
    gcode << "M140 S60 ; Set bed temperature\n";
    gcode << "G1 Z5 F3000 ; Raise nozzle\n";
    gcode << "M109 S210 ; Wait for hotend temperature\n";
    gcode << "M190 S60 ; Wait for bed temperature\n";
    gcode << "G92 E0 ; Reset extruder\n";
    gcode << "M83 ; Relative extrusion mode\n";
    gcode << "\n";
    
    double y_pos = 20.0;
    int test_number = 1;
    
    // Test each speed/acceleration combination
    for (double speed : test_speeds) {
        for (double acceleration : test_accelerations) {
            gcode << "; Test " << test_number << ": Speed=" << speed 
                  << "mm/s, Accel=" << acceleration << "mm/s²\n";
            
            // Test different PA values for this speed/accel combination
            for (double pa_value = 0.0; pa_value <= 0.15; pa_value += 0.01) {
                gcode << "M572 D0 S" << pa_value << " ; Set pressure advance\n";
                gcode << "M204 S" << acceleration << " ; Set acceleration\n";
                
                double feedrate = speed * 60.0; // Convert to mm/min
                
                // Draw test line with direction changes
                gcode << "G1 X10 Y" << y_pos << " F6000 ; Move to start\n";
                gcode << "G1 E2 F300 ; Prime\n";
                gcode << "G1 X50 E2 F" << feedrate << " ; Fast segment\n";
                gcode << "G1 X90 E2 F600 ; Slow segment\n";
                gcode << "G1 X130 E2 F" << feedrate << " ; Fast segment\n";
                gcode << "G1 E-1 F1200 ; Retract\n";
                
                y_pos += 2.0;
            }
            
            y_pos += 5.0; // Extra space between test groups
            test_number++;
        }
    }
    
    // End of calibration
    gcode << "G1 Z10 F3000 ; Raise nozzle\n";
    gcode << "M104 S0 ; Turn off hotend\n";
    gcode << "M140 S0 ; Turn off bed\n";
    gcode << "G28 X Y ; Home XY\n";
    gcode << "M84 ; Disable steppers\n";
    
    return gcode.str();
}

double AdaptivePressureAdvance::get_adaptive_pa_value(double speed, double acceleration,
    double direction_change_angle, double extrusion_rate) {
    
    // Get base PA value from lookup table
    double base_pa = interpolate_pa_value(speed, acceleration);
    
    // Apply adjustments
    double speed_adjustment = calculate_speed_pa_adjustment(speed - last_speed_);
    double accel_adjustment = calculate_acceleration_pa_adjustment(acceleration - last_acceleration_);
    double direction_adjustment = calculate_direction_pa_adjustment(direction_change_angle);
    
    // Flow rate adjustment
    double flow_factor = extrusion_rate / extruder_profile_.max_flow_rate;
    double flow_adjustment = config_.base_pa_value * 0.1 * flow_factor;
    
    double total_pa = base_pa + speed_adjustment + accel_adjustment + 
                     direction_adjustment + flow_adjustment;
    
    // Clamp to reasonable limits
    total_pa = std::max(0.0, std::min(0.2, total_pa));
    
    // Update state
    last_speed_ = speed;
    last_acceleration_ = acceleration;
    
    return total_pa;
}

std::string AdaptivePressureAdvance::generate_pa_gcode(double pa_value, 
    const std::string& firmware_type) {
    
    std::ostringstream gcode;
    gcode << std::fixed << std::setprecision(4);
    
    if (firmware_type == "marlin") {
        gcode << "M572 D0 S" << pa_value;
    } else if (firmware_type == "klipper") {
        gcode << "SET_PRESSURE_ADVANCE ADVANCE=" << pa_value;
    } else if (firmware_type == "reprapfirmware") {
        gcode << "M572 D0 S" << pa_value;
    } else {
        gcode << "M572 D0 S" << pa_value << " ; Unknown firmware, using Marlin syntax";
    }
    
    return gcode.str();
}

// === PRIVATE PA HELPER FUNCTIONS ===

double AdaptivePressureAdvance::interpolate_pa_value(double speed, double acceleration) {
    double best_pa = config_.base_pa_value;
    double best_score = std::numeric_limits<double>::max();
    
    for (const auto& entry : pa_lookup_table_) {
        // Check if speed and acceleration are within this entry's range
        if (speed >= entry.speed_range_min && speed <= entry.speed_range_max &&
            acceleration >= entry.acceleration_range_min && acceleration <= entry.acceleration_range_max) {
            
            // Calculate distance from center of this range
            double speed_center = (entry.speed_range_min + entry.speed_range_max) / 2.0;
            double accel_center = (entry.acceleration_range_min + entry.acceleration_range_max) / 2.0;
            
            double speed_distance = std::abs(speed - speed_center) / 
                                  (entry.speed_range_max - entry.speed_range_min);
            double accel_distance = std::abs(acceleration - accel_center) / 
                                  (entry.acceleration_range_max - entry.acceleration_range_min);
            
            double total_distance = speed_distance + accel_distance;
            double confidence_score = entry.confidence;
            
            double score = total_distance / confidence_score;
            
            if (score < best_score) {
                best_score = score;
                best_pa = entry.pa_value;
            }
        }
    }
    
    return best_pa;
}

double AdaptivePressureAdvance::calculate_speed_pa_adjustment(double speed_change) {
    return speed_change * config_.speed_sensitivity;
}

double AdaptivePressureAdvance::calculate_acceleration_pa_adjustment(double acceleration_change) {
    return acceleration_change * config_.accel_sensitivity;
}

double AdaptivePressureAdvance::calculate_direction_pa_adjustment(double angle_change) {
    // More PA needed for sharp direction changes
    double normalized_angle = angle_change / 180.0; // Normalize to 0-1
    return normalized_angle * config_.direction_change_bonus;
}

// === PRESET CONFIGURATIONS ===

namespace motion_presets {

std::pair<VFAEliminationSystem::Config, AdaptivePressureAdvance::Config> quality_preset() {
    VFAEliminationSystem::Config vfa_config;
    vfa_config.frequency_resolution = 0.2;
    vfa_config.artifact_threshold = 0.05;
    vfa_config.confidence_threshold = 0.8;
    vfa_config.speed_tolerance = 0.05; // 5% tolerance
    vfa_config.enable_dynamic_adaptation = true;
    vfa_config.enable_acceleration_tuning = true;
    
    AdaptivePressureAdvance::Config pa_config;
    pa_config.max_pa_adjustment = 0.03;
    pa_config.speed_sensitivity = 0.002;
    pa_config.accel_sensitivity = 0.00002;
    pa_config.direction_change_bonus = 0.015;
    pa_config.enable_dynamic_adjustment = true;
    pa_config.update_frequency_hz = 200.0;
    
    return {vfa_config, pa_config};
}

std::pair<VFAEliminationSystem::Config, AdaptivePressureAdvance::Config> balanced_preset() {
    VFAEliminationSystem::Config vfa_config;
    vfa_config.frequency_resolution = 0.5;
    vfa_config.artifact_threshold = 0.1;
    vfa_config.confidence_threshold = 0.7;
    vfa_config.speed_tolerance = 0.1; // 10% tolerance
    vfa_config.enable_dynamic_adaptation = true;
    vfa_config.enable_acceleration_tuning = true;
    
    AdaptivePressureAdvance::Config pa_config;
    pa_config.max_pa_adjustment = 0.02;
    pa_config.speed_sensitivity = 0.001;
    pa_config.accel_sensitivity = 0.00001;
    pa_config.direction_change_bonus = 0.01;
    pa_config.enable_dynamic_adjustment = true;
    pa_config.update_frequency_hz = 100.0;
    
    return {vfa_config, pa_config};
}

std::pair<VFAEliminationSystem::Config, AdaptivePressureAdvance::Config> speed_preset() {
    VFAEliminationSystem::Config vfa_config;
    vfa_config.frequency_resolution = 1.0;
    vfa_config.artifact_threshold = 0.2;
    vfa_config.confidence_threshold = 0.6;
    vfa_config.speed_tolerance = 0.15; // 15% tolerance
    vfa_config.enable_dynamic_adaptation = false; // Disabled for speed
    vfa_config.enable_acceleration_tuning = false;
    
    AdaptivePressureAdvance::Config pa_config;
    pa_config.max_pa_adjustment = 0.01;
    pa_config.speed_sensitivity = 0.0005;
    pa_config.accel_sensitivity = 0.000005;
    pa_config.direction_change_bonus = 0.005;
    pa_config.enable_dynamic_adjustment = false;
    pa_config.update_frequency_hz = 50.0;
    
    return {vfa_config, pa_config};
}

std::pair<VFAEliminationSystem::Config, AdaptivePressureAdvance::Config> precision_preset() {
    VFAEliminationSystem::Config vfa_config;
    vfa_config.frequency_resolution = 0.1;
    vfa_config.artifact_threshold = 0.02;
    vfa_config.confidence_threshold = 0.9;
    vfa_config.speed_tolerance = 0.02; // 2% tolerance
    vfa_config.enable_dynamic_adaptation = true;
    vfa_config.enable_acceleration_tuning = true;
    
    AdaptivePressureAdvance::Config pa_config;
    pa_config.max_pa_adjustment = 0.05;
    pa_config.speed_sensitivity = 0.003;
    pa_config.accel_sensitivity = 0.00003;
    pa_config.direction_change_bonus = 0.02;
    pa_config.enable_dynamic_adjustment = true;
    pa_config.update_frequency_hz = 500.0;
    
    return {vfa_config, pa_config};
}

} // namespace motion_presets

} // namespace motion  
} // namespace mako