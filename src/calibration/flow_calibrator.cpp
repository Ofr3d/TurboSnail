#include "flow_calibrator.hpp"
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <cmath>
#include <numeric>

namespace mako {
namespace calibration {

FlowCalibrator::FlowCalibrator(const mako::parameters::FlowCalibrationParameters& params)
    : params_(params) {
}

std::string FlowCalibrator::generateFlowCalibrationTower(
    const std::string& material_type,
    double nozzle_diameter,
    double layer_height
) {
    std::stringstream gcode;
    
    gcode << generateComment("MakoSlicer Flow Calibration Tower");
    gcode << generateComment("Material: " + material_type);
    gcode << generateComment("Nozzle: " + std::to_string(nozzle_diameter) + "mm");
    gcode << generateComment("Layer Height: " + std::to_string(layer_height) + "mm");
    gcode << "\n";
    
    // Setup
    gcode << "G21 ; millimeter units\n";
    gcode << "G90 ; absolute positioning\n"; 
    gcode << "M83 ; relative extrusion\n";
    gcode << "G28 ; home all axes\n";
    gcode << "G1 Z5 F3000 ; lift nozzle\n\n";
    
    // Calculate tower parameters
    CalibrationTower tower;
    tower.calibration_type = "flow";
    tower.segment_height = 10.0; // mm per flow value
    
    double current_flow = params_.calibration_start_flow;
    int layer = 0;
    double z_height = layer_height;
    
    while (current_flow <= params_.calibration_end_flow) {
        CalibrationSegment segment;
        segment.layer_start = layer;
        segment.parameter_value = current_flow;
        segment.parameter_name = "Flow Multiplier";
        
        // Generate layers for this flow value
        int layers_per_segment = static_cast<int>(tower.segment_height / layer_height);
        
        for (int seg_layer = 0; seg_layer < layers_per_segment; ++seg_layer) {
            gcode << generateComment("Layer " + std::to_string(layer) + 
                                   " - Flow: " + std::to_string(current_flow));
            
            gcode << "G1 Z" << std::fixed << std::setprecision(2) << z_height 
                  << " F3000 ; move to layer height\n";
            
            // Set flow multiplier
            gcode << "M221 S" << static_cast<int>(current_flow * 100) << " ; set flow to " 
                  << current_flow << "\n";
            
            // Generate tower perimeter
            gcode << generateTowerLayer(layer, current_flow, tower);
            
            layer++;
            z_height += layer_height;
        }
        
        current_flow += params_.calibration_flow_step;
    }
    
    // End sequence
    gcode << "\n" << generateComment("Print Complete");
    gcode << "M221 S100 ; reset flow to 100%\n";
    gcode << "G1 Z" << z_height + 10 << " F3000 ; final lift\n";
    gcode << "M104 S0 ; turn off hotend\n";
    gcode << "M140 S0 ; turn off bed\n";
    gcode << "G28 X Y ; home X Y\n";
    
    return gcode.str();
}

std::string FlowCalibrator::generatePressureAdvanceCalibration(
    double start_pa,
    double end_pa,
    double step_pa
) {
    std::stringstream gcode;
    
    gcode << generateComment("Pressure Advance Calibration Pattern");
    gcode << generateComment("Range: " + std::to_string(start_pa) + " to " + std::to_string(end_pa));
    gcode << "\n";
    
    // Setup
    gcode << "G21 ; millimeter units\n";
    gcode << "G90 ; absolute positioning\n";
    gcode << "M83 ; relative extrusion\n";
    gcode << "G28 ; home all axes\n";
    gcode << "G1 Z0.3 F3000 ; first layer height\n\n";
    
    double y_pos = 10.0;
    double current_pa = start_pa;
    
    while (current_pa <= end_pa) {
        gcode << generateComment("PA Value: " + std::to_string(current_pa));
        
        // Set pressure advance value (Marlin)
        gcode << "M900 K" << std::fixed << std::setprecision(3) << current_pa << "\n";
        
        // Print test line with speed changes
        gcode << generateMoveTo(10, y_pos);
        
        // Slow start
        gcode << generateExtrudeTo(50, y_pos, 2.0, 600); // 10mm/s
        
        // Fast middle section
        gcode << generateExtrudeTo(150, y_pos, 8.0, 7200); // 120mm/s
        
        // Slow end
        gcode << generateExtrudeTo(190, y_pos, 2.0, 600); // 10mm/s
        
        // Add retraction and move to next line
        gcode << generateRetract(2.0);
        
        y_pos += 2.0; // 2mm spacing between lines
        current_pa += step_pa;
    }
    
    // Reset pressure advance
    gcode << "M900 K0 ; reset pressure advance\n";
    gcode << "G1 Z10 F3000 ; lift nozzle\n";
    
    return gcode.str();
}

std::string FlowCalibrator::generateTemperatureTower(
    int start_temp,
    int end_temp,
    int temp_step
) {
    std::stringstream gcode;
    
    gcode << generateComment("Temperature Calibration Tower");
    gcode << generateComment("Range: " + std::to_string(start_temp) + "°C to " + std::to_string(end_temp) + "°C");
    
    // Similar structure to flow tower but with temperature changes
    int current_temp = start_temp;
    int layer = 0;
    
    while (current_temp <= end_temp) {
        gcode << generateComment("Temperature: " + std::to_string(current_temp) + "°C");
        gcode << "M104 S" << current_temp << " ; set temperature\n";
        gcode << "M109 S" << current_temp << " ; wait for temperature\n";
        
        // Generate 20 layers at this temperature (2cm segment)
        for (int i = 0; i < 20; ++i) {
            CalibrationTower tower;
            gcode << generateTowerLayer(layer, 1.0, tower);
            layer++;
        }
        
        current_temp += temp_step;
    }
    
    return gcode.str();
}

FlowAnalysis FlowCalibrator::analyzeSingleWallTest(
    const std::vector<double>& measured_widths,
    const std::vector<double>& flow_multipliers,
    double target_width
) {
    FlowAnalysis analysis;
    analysis.analysis_method = "Single Wall Width Measurement";
    
    double best_flow = 1.0;
    double best_accuracy = std::numeric_limits<double>::max();
    
    for (size_t i = 0; i < measured_widths.size() && i < flow_multipliers.size(); ++i) {
        FlowMeasurement measurement;
        measurement.flow_multiplier = flow_multipliers[i];
        measurement.expected_width = target_width;
        measurement.measured_width = measured_widths[i];
        
        double accuracy_error = std::abs(measured_widths[i] - target_width);
        measurement.quality_score = 1.0 - (accuracy_error / target_width);
        
        measurement.under_extruded = measured_widths[i] < target_width * 0.95;
        measurement.over_extruded = measured_widths[i] > target_width * 1.05;
        
        if (accuracy_error < best_accuracy) {
            best_accuracy = accuracy_error;
            best_flow = flow_multipliers[i];
        }
        
        analysis.measurements.push_back(measurement);
    }
    
    analysis.optimal_flow_multiplier = best_flow;
    analysis.dimensional_accuracy = 1.0 - (best_accuracy / target_width);
    analysis.confidence_level = analysis.dimensional_accuracy;
    
    // Generate recommendations
    std::stringstream recommendations;
    recommendations << "Optimal flow multiplier: " << std::fixed << std::setprecision(2) 
                    << best_flow << "\n";
    recommendations << "Dimensional accuracy: " << std::fixed << std::setprecision(1) 
                    << (analysis.dimensional_accuracy * 100) << "%\n";
    
    if (best_flow < 0.9) {
        recommendations << "Consider checking for clogs or increasing temperature.\n";
    } else if (best_flow > 1.1) {
        recommendations << "Consider checking for partial clogs or decreasing temperature.\n";
    }
    
    analysis.recommendations = recommendations.str();
    return analysis;
}

double FlowCalibrator::calculateOptimalFlow(
    const std::vector<mako::geometry::Polygon>& layer_contours,
    double nozzle_diameter,
    double layer_height,
    const std::string& feature_type
) {
    double base_flow = 1.0;
    
    // Analyze geometry complexity
    double total_perimeter = 0.0;
    double total_area = 0.0;
    
    for (const auto& contour : layer_contours) {
        total_perimeter += contour.perimeter();
        total_area += contour.area();
    }
    
    // Calculate complexity ratio
    double complexity = total_perimeter / std::sqrt(total_area);
    
    // Adjust flow based on feature type and complexity
    if (feature_type == "perimeter") {
        if (complexity > 0.5) {
            base_flow *= 0.98; // Slightly reduce flow for complex perimeters
        }
    } else if (feature_type == "infill") {
        base_flow *= 1.02; // Slightly increase flow for infill
    } else if (feature_type == "bridge") {
        base_flow *= 0.95; // Reduce flow for bridges
    }
    
    return base_flow;
}

FlowCalibrator::CalibrationSuite FlowCalibrator::generateCalibrationSuite(
    const std::string& material_type,
    const std::string& printer_profile
) {
    CalibrationSuite suite;
    
    suite.flow_tower_gcode = generateFlowCalibrationTower(material_type, 0.4, 0.2);
    suite.temp_tower_gcode = generateTemperatureTower(180, 220, 5);
    suite.pa_test_gcode = generatePressureAdvanceCalibration(0.0, 0.1, 0.005);
    
    // Generate retraction test
    std::stringstream retraction_test;
    retraction_test << generateComment("Retraction Test Pattern");
    // ... implement retraction test pattern
    suite.retraction_test_gcode = retraction_test.str();
    
    // Generate instructions
    std::stringstream instructions;
    instructions << "MakoSlicer Calibration Suite Instructions\n";
    instructions << "========================================\n\n";
    instructions << "1. Flow Tower: Print and measure single wall width\n";
    instructions << "2. Temperature Tower: Check for optimal layer adhesion\n";
    instructions << "3. Pressure Advance: Look for cleanest corners and lines\n";
    instructions << "4. Retraction Test: Minimize stringing and blobs\n";
    
    suite.instructions = instructions.str();
    
    return suite;
}

// Helper method implementations
std::string FlowCalibrator::generateTowerLayer(
    int layer_number,
    double flow_multiplier,
    const CalibrationTower& tower_config
) {
    std::stringstream gcode;
    
    double x_center = 100.0; // Center X position
    double y_center = 100.0; // Center Y position
    double half_width = tower_config.tower_width / 2.0;
    double half_depth = tower_config.tower_depth / 2.0;
    
    // Move to start position
    gcode << generateMoveTo(x_center - half_width, y_center - half_depth);
    
    // Draw rectangle perimeter
    gcode << generateExtrudeTo(x_center + half_width, y_center - half_depth, half_width * 0.1, 1800);
    gcode << generateExtrudeTo(x_center + half_width, y_center + half_depth, half_depth * 0.1, 1800);
    gcode << generateExtrudeTo(x_center - half_width, y_center + half_depth, half_width * 0.1, 1800);
    gcode << generateExtrudeTo(x_center - half_width, y_center - half_depth, half_depth * 0.1, 1800);
    
    // Add infill if configured
    if (tower_config.infill_density > 0) {
        double infill_spacing = 2.0; // 2mm infill spacing
        for (double y = y_center - half_depth + infill_spacing; 
             y < y_center + half_depth; 
             y += infill_spacing) {
            gcode << generateMoveTo(x_center - half_width + 1, y);
            gcode << generateExtrudeTo(x_center + half_width - 1, y, (tower_config.tower_width - 2) * 0.05, 3000);
        }
    }
    
    return gcode.str();
}

std::string FlowCalibrator::generateMoveTo(double x, double y, double z, double f) {
    std::stringstream gcode;
    gcode << "G1 X" << std::fixed << std::setprecision(2) << x 
          << " Y" << y;
    if (z >= 0) gcode << " Z" << z;
    if (f >= 0) gcode << " F" << static_cast<int>(f);
    gcode << "\n";
    return gcode.str();
}

std::string FlowCalibrator::generateExtrudeTo(double x, double y, double e, double f) {
    std::stringstream gcode;
    gcode << "G1 X" << std::fixed << std::setprecision(2) << x 
          << " Y" << y << " E" << std::setprecision(3) << e;
    if (f >= 0) gcode << " F" << static_cast<int>(f);
    gcode << "\n";
    return gcode.str();
}

std::string FlowCalibrator::generateRetract(double distance) {
    return "G1 E-" + std::to_string(distance) + " F2400 ; retract\n";
}

std::string FlowCalibrator::generateUnretract(double distance) {
    return "G1 E" + std::to_string(distance) + " F2400 ; unretract\n";
}

std::string FlowCalibrator::generateComment(const std::string& comment) {
    return "; " + comment + "\n";
}

double FlowCalibrator::calculateVolumetricFlow(
    double speed,
    double width,
    double height,
    double flow_multiplier
) {
    return speed * width * height * flow_multiplier; // mm³/s
}

// Linear Advance Calibrator Implementation
LinearAdvanceCalibrator::LinearAdvanceCalibrator(double start_k, double end_k, double step)
    : start_k_factor_(start_k), end_k_factor_(end_k), step_size_(step) {
}

std::string LinearAdvanceCalibrator::generateCalibrationPattern() {
    std::stringstream gcode;
    
    gcode << "; Linear Advance K-Factor Calibration\n";
    gcode << "; Generated by MakoSlicer\n\n";
    
    double k_value = start_k_factor_;
    double y_position = 20.0;
    
    while (k_value <= end_k_factor_) {
        gcode << "; K-Factor: " << std::fixed << std::setprecision(3) << k_value << "\n";
        gcode << "M900 K" << k_value << "\n";
        
        // Print calibration line with varying speeds
        gcode << "G1 X20 Y" << y_position << " F1800\n";
        gcode << "G1 X40 Y" << y_position << " E1.5 F600\n";   // Slow section
        gcode << "G1 X160 Y" << y_position << " E9.0 F7200\n"; // Fast section
        gcode << "G1 X180 Y" << y_position << " E1.5 F600\n";  // Slow section
        gcode << "G1 E-2 F2400\n"; // Retract
        
        y_position += 5.0;
        k_value += step_size_;
    }
    
    gcode << "M900 K0 ; Reset K-factor\n";
    
    return gcode.str();
}

double LinearAdvanceCalibrator::analyzeResults(const std::vector<double>& quality_scores) {
    if (quality_scores.empty()) return 0.0;
    
    // Find the K-factor with the best quality score
    auto max_it = std::max_element(quality_scores.begin(), quality_scores.end());
    size_t best_index = std::distance(quality_scores.begin(), max_it);
    
    return start_k_factor_ + best_index * step_size_;
}

} // namespace calibration
} // namespace mako