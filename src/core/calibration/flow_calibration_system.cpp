#define _USE_MATH_DEFINES
#include "flow_calibration_system.hpp"
#include "../../utils/logging.hpp"
#include <cmath>
#include <map>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <thread>
#include <atomic>

namespace mako::calibration {

ExtrusionMonitor FlowCalibrationSystem::monitor_instance_;
std::thread FlowCalibrationSystem::monitoring_thread_;
std::atomic<bool> FlowCalibrationSystem::monitoring_active_{false};
std::map<std::string, double> FlowCalibrationSystem::material_densities_;

FlowCalibrationResults FlowCalibrationSystem::manual_calibration_workflow(
    double current_steps_per_mm,
    const std::string& material_type,
    double nozzle_diameter) {
    
    utils::Logger::instance().info("Starting manual flow calibration workflow");
    utils::Logger::instance().info("Current E-steps: " + std::to_string(current_steps_per_mm) + 
                                 " steps/mm for " + material_type);
    
    if (material_densities_.empty()) {
        initialize_material_densities();
    }
    
    // Create standard calibration test
    FlowCalibrationTest test;
    test.test_name = "Manual E-steps Calibration";
    test.extruder_steps_per_mm = current_steps_per_mm;
    test.test_length_mm = 100.0; // Extrude 100mm of filament
    test.extrusion_speed = 5.0;  // Slow speed for accuracy
    test.nozzle_temperature = (material_type == "PLA") ? 210.0 : 
                             (material_type == "ABS") ? 240.0 : 230.0;
    
    // Calculate expected weight
    test.target_weight_grams = calculate_expected_weight(
        test.test_length_mm, 1.75, material_type
    );
    
    utils::Logger::instance().info("Test parameters:");
    utils::Logger::instance().info("  Extrude length: " + std::to_string(test.test_length_mm) + "mm");
    utils::Logger::instance().info("  Expected weight: " + std::to_string(test.target_weight_grams) + "g");
    utils::Logger::instance().info("  Temperature: " + std::to_string(test.nozzle_temperature) + "°C");
    
    // Generate G-code for the test
    std::string gcode = generate_calibration_gcode(test, nozzle_diameter);
    utils::Logger::instance().info("Generated calibration G-code (" + std::to_string(gcode.length()) + " chars)");
    
    // Return results structure for user to complete manually
    FlowCalibrationResults results;
    results.test_name = test.test_name;
    results.original_steps_per_mm = current_steps_per_mm;
    results.target_weight = test.target_weight_grams;
    results.material_type = material_type;
    results.nozzle_diameter = nozzle_diameter;
    
    // Instructions for user
    results.recommendation = "1. Heat nozzle to " + std::to_string(test.nozzle_temperature) + "°C\n" +
                           "2. Load " + material_type + " filament\n" +
                           "3. Run calibration G-code\n" +
                           "4. Weigh extruded filament\n" +
                           "5. Enter measured weight to complete calibration";
    
    return results;
}

FlowCalibrationResults FlowCalibrationSystem::quick_calibration(
    double measured_weight,
    double expected_weight,
    double current_steps_per_mm) {
    
    utils::Logger::instance().info("Quick calibration: measured=" + std::to_string(measured_weight) + 
                                 "g, expected=" + std::to_string(expected_weight) + "g");
    
    FlowCalibrationResults results;
    
    // Calculate correction factor
    results.correction_factor = calculate_correction_factor(measured_weight, expected_weight);
    results.original_steps_per_mm = current_steps_per_mm;
    results.corrected_steps_per_mm = calculate_new_steps_per_mm(current_steps_per_mm, results.correction_factor);
    
    // Error analysis
    results.measured_weight = measured_weight;
    results.target_weight = expected_weight;
    results.weight_error_percentage = ((measured_weight - expected_weight) / expected_weight) * 100.0;
    
    // Quality assessment
    double abs_error = std::abs(results.weight_error_percentage);
    if (abs_error < 2.0) {
        results.quality_rating = "Excellent";
        results.calibration_needed = false;
    } else if (abs_error < 5.0) {
        results.quality_rating = "Good";
        results.calibration_needed = true;
    } else {
        results.quality_rating = "Needs Improvement";
        results.calibration_needed = true;
    }
    
    // Generate recommendations
    if (results.calibration_needed) {
        std::ostringstream recommendation;
        recommendation << "Update E-steps from " << std::fixed << std::setprecision(1) 
                      << current_steps_per_mm << " to " << results.corrected_steps_per_mm
                      << " (correction factor: " << std::setprecision(3) << results.correction_factor << ")";
        results.recommendation = recommendation.str();
    } else {
        results.recommendation = "Current calibration is accurate - no changes needed";
    }
    
    utils::Logger::instance().info("Calibration complete: " + results.quality_rating + 
                                 " (" + std::to_string(results.weight_error_percentage) + "% error)");
    
    return results;
}

std::string FlowCalibrationSystem::generate_calibration_gcode(
    const FlowCalibrationTest& test,
    double nozzle_diameter) {
    
    std::ostringstream gcode;
    
    // Header comments
    gcode << "; MakoSlicer Flow Calibration Test\n";
    gcode << "; Test: " << test.test_name << "\n";
    gcode << "; Extrusion length: " << test.test_length_mm << "mm\n";
    gcode << "; Expected weight: " << test.target_weight_grams << "g\n\n";
    
    // Setup commands
    gcode << "G28 ; Home all axes\n";
    gcode << "M104 S" << static_cast<int>(test.nozzle_temperature) << " ; Set nozzle temperature\n";
    gcode << "M109 S" << static_cast<int>(test.nozzle_temperature) << " ; Wait for temperature\n";
    gcode << "G92 E0 ; Reset extruder\n\n";
    
    // Position nozzle for safe extrusion (mid-air)
    gcode << "G1 Z50 F3000 ; Raise nozzle\n";
    gcode << "G1 X110 Y110 F3000 ; Move to center\n\n";
    
    // Calibration extrusion
    gcode << "; Begin calibration extrusion\n";
    gcode << "M83 ; Relative extrusion\n";
    gcode << "G1 E" << test.test_length_mm << " F" << static_cast<int>(test.extrusion_speed * 60) << " ; Extrude test length\n";
    gcode << "G4 P2000 ; Wait 2 seconds\n\n";
    
    // Cleanup
    gcode << "; End calibration test\n";
    gcode << "M104 S0 ; Turn off nozzle heater\n";
    gcode << "G92 E0 ; Reset extruder\n";
    gcode << "M84 ; Disable motors\n\n";
    
    // Instructions
    gcode << "; INSTRUCTIONS:\n";
    gcode << "; 1. Remove and weigh the extruded filament\n";
    gcode << "; 2. Compare with expected weight: " << test.target_weight_grams << "g\n";
    gcode << "; 3. Use MakoSlicer calibration tool to calculate new E-steps\n";
    
    return gcode.str();
}

double FlowCalibrationSystem::calculate_expected_weight(
    double filament_length_mm,
    double filament_diameter_mm,
    const std::string& material_type) {
    
    if (material_densities_.empty()) {
        initialize_material_densities();
    }
    
    // Calculate filament volume (cylinder)
    double radius_mm = filament_diameter_mm / 2.0;
    double volume_mm3 = M_PI * radius_mm * radius_mm * filament_length_mm;
    
    // Convert to cm³ and multiply by density
    double volume_cm3 = volume_mm3 / 1000.0;
    double density = get_material_density(material_type);
    double weight_grams = volume_cm3 * density;
    
    utils::Logger::instance().debug("Weight calculation: " + std::to_string(filament_length_mm) + 
                                  "mm × " + std::to_string(density) + "g/cm³ = " + 
                                  std::to_string(weight_grams) + "g");
    
    return weight_grams;
}

double FlowCalibrationSystem::get_material_density(const std::string& material_type) {
    if (material_densities_.empty()) {
        initialize_material_densities();
    }
    
    auto it = material_densities_.find(material_type);
    if (it != material_densities_.end()) {
        return it->second;
    }
    
    // Default to PLA density
    utils::Logger::instance().warn("Material density not found for " + material_type + ", using PLA default");
    return 1.24; // PLA density in g/cm³
}

std::string FlowCalibrationSystem::analyze_calibration_quality(const FlowCalibrationResults& results) {
    std::ostringstream analysis;
    
    double abs_error = std::abs(results.weight_error_percentage);
    
    analysis << "Flow Calibration Analysis:\n";
    analysis << "Weight Error: " << std::fixed << std::setprecision(2) << results.weight_error_percentage << "%\n";
    analysis << "Quality Rating: " << results.quality_rating << "\n\n";
    
    if (abs_error < 1.0) {
        analysis << "Excellent calibration! Your extruder is very well tuned.\n";
    } else if (abs_error < 3.0) {
        analysis << "Good calibration. Minor adjustment recommended for optimal results.\n";
    } else if (abs_error < 8.0) {
        analysis << "Moderate calibration issue. Adjustment needed for consistent results.\n";
    } else {
        analysis << "Significant calibration issue. Check for mechanical problems.\n";
    }
    
    if (results.calibration_needed) {
        analysis << "\nRecommended Action:\n" << results.recommendation;
    }
    
    return analysis.str();
}

// Private helper methods
double FlowCalibrationSystem::calculate_correction_factor(double measured_weight, double expected_weight) {
    if (expected_weight == 0.0) {
        utils::Logger::instance().error("Expected weight is zero - cannot calculate correction factor");
        return 1.0;
    }
    
    // Correction factor = expected / measured
    // If we extruded too much, factor < 1.0 (reduce steps)
    // If we extruded too little, factor > 1.0 (increase steps)
    double factor = expected_weight / measured_weight;
    
    // Sanity check - prevent extreme corrections
    factor = std::max(0.5, std::min(2.0, factor));
    
    return factor;
}

double FlowCalibrationSystem::calculate_new_steps_per_mm(double current_steps, double correction_factor) {
    return current_steps * correction_factor;
}

void FlowCalibrationSystem::initialize_material_densities() {
    utils::Logger::instance().info("Initializing material density database");
    
    // Common 3D printing material densities (g/cm³)
    material_densities_["PLA"] = 1.24;
    material_densities_["ABS"] = 1.04;
    material_densities_["PETG"] = 1.27;
    material_densities_["TPU"] = 1.20;
    material_densities_["ASA"] = 1.05;
    material_densities_["PC"] = 1.20;
    material_densities_["NYLON"] = 1.08;
    material_densities_["PVA"] = 1.23;
    
    utils::Logger::instance().info("Loaded " + std::to_string(material_densities_.size()) + " material densities");
}

// Placeholder implementations for remaining methods
FlowCalibrationResults FlowCalibrationSystem::calibrate_e_steps(const FlowCalibrationTest& test_params, const WeighingModule& weighing_setup) {
    return manual_calibration_workflow(test_params.extruder_steps_per_mm, "PLA", 0.4);
}

FlowCalibrationResults FlowCalibrationSystem::automatic_calibration_workflow(const WeighingModule& scale, double current_steps_per_mm, const std::string& material_type) {
    return manual_calibration_workflow(current_steps_per_mm, material_type, 0.4);
}

FlowCalibrationResults FlowCalibrationSystem::multi_point_calibration(const std::vector<FlowCalibrationTest>& test_series, const WeighingModule& weighing_setup) {
    return FlowCalibrationResults();
}

ExtrusionMonitor& FlowCalibrationSystem::get_extrusion_monitor() {
    return monitor_instance_;
}

void FlowCalibrationSystem::start_flow_monitoring(std::function<void(const std::string&)> alert_callback) {
    monitoring_active_ = true;
}

void FlowCalibrationSystem::stop_flow_monitoring() {
    monitoring_active_ = false;
}

std::vector<WeighingModule> FlowCalibrationSystem::detect_available_scales() {
    return std::vector<WeighingModule>();
}

bool FlowCalibrationSystem::test_scale_connection(const WeighingModule& scale) {
    return false;
}

bool FlowCalibrationSystem::calibrate_scale(WeighingModule& scale, double known_weight) {
    return false;
}

std::vector<std::string> FlowCalibrationSystem::generate_troubleshooting_tips(const FlowCalibrationResults& results) {
    return std::vector<std::string>();
}

void FlowCalibrationSystem::save_calibration_result(const FlowCalibrationResults& results) {
}

std::vector<FlowCalibrationResults> FlowCalibrationSystem::get_calibration_history(const std::string& material_type, int max_results) {
    return std::vector<FlowCalibrationResults>();
}

bool FlowCalibrationSystem::validate_calibration_setup(const FlowCalibrationTest& test, const WeighingModule& weighing, std::string& error_message) {
    return true;
}

std::string FlowCalibrationSystem::format_calibration_instructions(const FlowCalibrationTest& test) {
    return "";
}

std::string FlowCalibrationSystem::format_results_summary(const FlowCalibrationResults& results) {
    return "";
}

double FlowCalibrationSystem::calculate_repeatability(const std::vector<double>& measurements) {
    return 0.0;
}

double FlowCalibrationSystem::read_scale_weight(const WeighingModule& scale) {
    return 0.0;
}

bool FlowCalibrationSystem::send_scale_command(const WeighingModule& scale, const std::string& command) {
    return false;
}

void FlowCalibrationSystem::save_results_to_file(const FlowCalibrationResults& results) {
}

std::vector<FlowCalibrationResults> FlowCalibrationSystem::load_results_from_file() {
    return std::vector<FlowCalibrationResults>();
}

void FlowCalibrationSystem::log_calibration_event(const std::string& event, const std::string& details) {
    utils::Logger::instance().info("Calibration event: " + event + " - " + details);
}

bool FlowCalibrationSystem::handle_scale_error(const WeighingModule& scale, const std::string& error) {
    return false;
}

} // namespace mako::calibration