/**
 * @file print_time_validator.cpp
 * @brief Print Time Estimation Accuracy Validator for MakoSlicer
 * 
 * Validates the accuracy of our print time estimates by comparing predicted
 * times with actual G-code analysis and industry benchmarks.
 */

#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <chrono>
#include <filesystem>
#include <iomanip>
#include <algorithm>
#include <cmath>
#include <map>
#include <process.h>
#include <regex>

namespace fs = std::filesystem;

struct GCodeAnalysis {
    double total_print_time = 0.0;          // Total estimated print time (minutes)
    double extrusion_time = 0.0;            // Time spent extruding (minutes)
    double travel_time = 0.0;               // Time spent traveling (minutes)
    double retraction_time = 0.0;           // Time spent on retractions (minutes)
    
    int total_layers = 0;                   // Number of layers
    double total_filament = 0.0;            // Total filament used (mm)
    double total_extrusion_distance = 0.0;  // Total extrusion distance (mm)
    double total_travel_distance = 0.0;     // Total travel distance (mm)
    
    int retraction_count = 0;               // Number of retractions
    double layer_height = 0.0;              // Average layer height (mm)
    
    // Speed analysis
    double avg_print_speed = 0.0;           // Average printing speed (mm/s)
    double avg_travel_speed = 0.0;          // Average travel speed (mm/s)
    
    std::string model_name;
    std::string config_name;
    bool analysis_success = false;
};

struct TimeEstimateComparison {
    std::string model_name;
    std::string config_name;
    
    double mako_estimate = 0.0;             // MakoSlicer estimate (minutes)
    double gcode_analysis = 0.0;            // G-code analysis result (minutes)
    double accuracy_percent = 0.0;          // Accuracy percentage
    double error_minutes = 0.0;             // Absolute error in minutes
    
    bool within_5_percent = false;          // Industry standard: ±5%
    bool within_10_percent = false;         // Acceptable range: ±10%
    
    std::string accuracy_grade;             // A, B, C, D, F rating
};

class PrintTimeValidator {
public:
    PrintTimeValidator() {
        setup_test_models();
        setup_validation_configs();
    }
    
    void run_comprehensive_validation() {
        std::cout << "⏱️  MAKOSLICER PRINT TIME ESTIMATION VALIDATOR v1.0\n";
        std::cout << "===================================================\n";
        std::cout << "🎯 GOAL: Validate print time estimation accuracy\n";
        std::cout << "📏 STANDARD: Industry ±5% accuracy target\n";
        std::cout << "📊 METHOD: G-code analysis vs predicted times\n\n";
        
        auto start_time = std::chrono::high_resolution_clock::now();
        
        for (const auto& model : test_models_) {
            if (!fs::exists(model)) {
                std::cout << "⚠️  Model not found: " << model << " (skipping)\n";
                continue;
            }
            
            std::cout << "📁 Validating model: " << fs::path(model).filename().string() << "\n";
            
            for (const auto& config : validation_configs_) {
                validate_single_estimate(model, config);
            }
            
            std::cout << "\n";
        }
        
        auto end_time = std::chrono::high_resolution_clock::now();
        double total_time = std::chrono::duration<double>(end_time - start_time).count();
        
        generate_accuracy_report(total_time);
        export_validation_to_csv();
    }
    
private:
    std::vector<std::string> test_models_;
    std::vector<std::string> validation_configs_;
    std::vector<TimeEstimateComparison> comparisons_;
    
    void setup_test_models() {
        std::vector<std::string> potential_models = {
            "tests/3dbenchy.stl",           // Complex benchmark
            "tests/trophy-blank.stl",       // Simple model
            "tests/404010 Fan.stl",         // Mechanical part
            "tests/trophy-blank.obj"        // OBJ format
        };
        
        for (const auto& model : potential_models) {
            if (fs::exists(model)) {
                test_models_.push_back(model);
            }
        }
        
        std::cout << "📋 Found " << test_models_.size() << " test models for validation\n";
    }
    
    void setup_validation_configs() {
        validation_configs_ = {
            "Default",
            "Draft", 
            "High Quality",
            "Speed Optimized"
        };
        
        std::cout << "⚙️  Configured " << validation_configs_.size() << " validation configurations\n\n";
    }
    
    void validate_single_estimate(const std::string& model_path, const std::string& config_name) {
        TimeEstimateComparison comparison;
        comparison.model_name = fs::path(model_path).stem().string();
        comparison.config_name = config_name;
        
        std::string output_file = "validation_" + comparison.model_name + "_" + 
                                 config_name + "_output.gcode";
        std::replace(output_file.begin(), output_file.end(), ' ', '_');
        
        std::cout << "  🔧 " << std::setw(15) << std::left << config_name << ": ";
        
        // Generate G-code with time estimation
        if (!generate_gcode_with_timing(model_path, config_name, output_file, comparison)) {
            std::cout << "❌ FAILED\n";
            return;
        }
        
        // Analyze generated G-code for actual time
        GCodeAnalysis analysis = analyze_gcode_timing(output_file);
        if (!analysis.analysis_success) {
            std::cout << "❌ ANALYSIS FAILED\n";
            return;
        }
        
        comparison.gcode_analysis = analysis.total_print_time;
        
        // Calculate accuracy metrics
        calculate_accuracy_metrics(comparison);
        
        // Clean up output file
        try {
            fs::remove(output_file);
        } catch (...) {}
        
        comparisons_.push_back(comparison);
        
        std::cout << "📊 " << std::fixed << std::setprecision(1) 
                  << comparison.accuracy_percent << "% accurate "
                  << "(" << comparison.accuracy_grade << " grade, "
                  << std::setprecision(1) << comparison.error_minutes << "min error)\n";
    }
    
    bool generate_gcode_with_timing(const std::string& model_path, 
                                   const std::string& config_name,
                                   const std::string& output_file,
                                   TimeEstimateComparison& comparison) {
        
        std::string slicer_exe = "\"./build/Release/advanced-toolpath-slicer.exe\"";
        std::string command = slicer_exe + " \"" + model_path + "\" \"" + output_file + "\"";
        
        // Add configuration-specific parameters
        if (config_name == "Draft") {
            command += " --preset draft";
        } else if (config_name == "High Quality") {
            command += " --preset high";
        } else if (config_name == "Speed Optimized") {
            command += " --speed 120 --layer-height 0.3";
        }
        
        std::string full_command = "cmd /c \"" + command + " 2>&1\"";
        
        FILE* pipe = _popen(full_command.c_str(), "r");
        if (!pipe) return false;
        
        std::string output;
        char buffer[256];
        while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
            output += buffer;
        }
        int return_code = _pclose(pipe);
        
        if (return_code != 0 || !fs::exists(output_file)) {
            return false;
        }
        
        // Extract MakoSlicer's time estimate from output
        auto time_pos = output.find("Estimated print time: ");
        if (time_pos != std::string::npos) {
            std::string time_str = output.substr(time_pos + 22);
            auto end_pos = time_str.find(" minutes");
            if (end_pos != std::string::npos) {
                time_str = time_str.substr(0, end_pos);
                try {
                    comparison.mako_estimate = std::stod(time_str);
                } catch (...) {
                    // Fallback: use G-code analysis only
                    comparison.mako_estimate = 0.0;
                }
            }
        }
        
        return true;
    }
    
    GCodeAnalysis analyze_gcode_timing(const std::string& filename) {
        GCodeAnalysis analysis;
        analysis.model_name = fs::path(filename).stem().string();
        
        if (!fs::exists(filename)) {
            return analysis;
        }
        
        std::ifstream file(filename);
        std::string line;
        
        double current_x = 0.0, current_y = 0.0, current_z = 0.0;
        double current_e = 0.0;
        double current_feed_rate = 1500.0; // Default feed rate mm/min
        
        bool is_extruding = false;
        int layer_count = 0;
        double total_time_minutes = 0.0;
        
        std::regex move_regex(R"(G[01]\s*)");
        std::regex coord_regex(R"([XYZE](-?\d*\.?\d+))");
        std::regex feed_regex(R"(F(\d*\.?\d+))");
        
        while (std::getline(file, line)) {
            // Skip comments and empty lines
            if (line.empty() || line[0] == ';') {
                // Check for layer changes in comments
                if (line.find(";LAYER:") != std::string::npos ||
                    line.find("; layer ") != std::string::npos) {
                    layer_count++;
                }
                continue;
            }
            
            // Check if this is a movement command
            if (!std::regex_search(line, move_regex)) {
                continue;
            }
            
            // Parse coordinates and feed rate
            double new_x = current_x, new_y = current_y, new_z = current_z, new_e = current_e;
            double feed_rate = current_feed_rate;
            
            std::sregex_iterator coord_iter(line.begin(), line.end(), coord_regex);
            std::sregex_iterator coord_end;
            
            for (; coord_iter != coord_end; ++coord_iter) {
                char axis = (*coord_iter)[0].str()[0];
                double value = std::stod((*coord_iter)[1].str());
                
                switch (axis) {
                    case 'X': new_x = value; break;
                    case 'Y': new_y = value; break;
                    case 'Z': new_z = value; break;
                    case 'E': new_e = value; break;
                }
            }
            
            std::smatch feed_match;
            if (std::regex_search(line, feed_match, feed_regex)) {
                feed_rate = std::stod(feed_match[1].str());
            }
            
            // Calculate distance and time
            double dx = new_x - current_x;
            double dy = new_y - current_y;
            double dz = new_z - current_z;
            double de = new_e - current_e;
            
            double distance = std::sqrt(dx*dx + dy*dy + dz*dz);
            
            if (distance > 0.001) { // Ignore tiny movements
                double move_time = distance / (feed_rate / 60.0); // Convert mm/min to mm/s
                total_time_minutes += move_time / 60.0;
                
                if (de > 0.001) {
                    // Extrusion move
                    analysis.extrusion_time += move_time / 60.0;
                    analysis.total_extrusion_distance += distance;
                    analysis.total_filament += de;
                } else if (de < -0.001) {
                    // Retraction
                    analysis.retraction_count++;
                    analysis.retraction_time += move_time / 60.0;
                } else {
                    // Travel move
                    analysis.travel_time += move_time / 60.0;
                    analysis.total_travel_distance += distance;
                }
            }
            
            // Update current position
            current_x = new_x;
            current_y = new_y;
            current_z = new_z;
            current_e = new_e;
            current_feed_rate = feed_rate;
        }
        
        analysis.total_print_time = total_time_minutes;
        analysis.total_layers = std::max(layer_count, 1);
        
        if (analysis.total_extrusion_distance > 0) {
            analysis.avg_print_speed = analysis.total_extrusion_distance / (analysis.extrusion_time * 60.0);
        }
        
        if (analysis.total_travel_distance > 0) {
            analysis.avg_travel_speed = analysis.total_travel_distance / (analysis.travel_time * 60.0);
        }
        
        analysis.analysis_success = (total_time_minutes > 0);
        
        return analysis;
    }
    
    void calculate_accuracy_metrics(TimeEstimateComparison& comparison) {
        if (comparison.gcode_analysis <= 0.0) {
            comparison.accuracy_percent = 0.0;
            comparison.accuracy_grade = "F";
            return;
        }
        
        comparison.error_minutes = std::abs(comparison.mako_estimate - comparison.gcode_analysis);
        comparison.accuracy_percent = 100.0 - (comparison.error_minutes / comparison.gcode_analysis * 100.0);
        
        // Ensure accuracy doesn't go negative
        comparison.accuracy_percent = std::max(0.0, comparison.accuracy_percent);
        
        double error_percent = comparison.error_minutes / comparison.gcode_analysis * 100.0;
        
        comparison.within_5_percent = (error_percent <= 5.0);
        comparison.within_10_percent = (error_percent <= 10.0);
        
        // Assign letter grade
        if (error_percent <= 2.0) {
            comparison.accuracy_grade = "A+";
        } else if (error_percent <= 5.0) {
            comparison.accuracy_grade = "A";
        } else if (error_percent <= 10.0) {
            comparison.accuracy_grade = "B";
        } else if (error_percent <= 20.0) {
            comparison.accuracy_grade = "C";
        } else if (error_percent <= 35.0) {
            comparison.accuracy_grade = "D";
        } else {
            comparison.accuracy_grade = "F";
        }
    }
    
    void generate_accuracy_report(double total_validation_time) {
        std::cout << "\n📊 PRINT TIME ESTIMATION ACCURACY REPORT\n";
        std::cout << "=========================================\n\n";
        
        if (comparisons_.empty()) {
            std::cout << "❌ No validation data available\n";
            return;
        }
        
        // Calculate statistics
        double avg_accuracy = 0.0;
        double max_accuracy = 0.0;
        double min_accuracy = 100.0;
        double avg_error = 0.0;
        
        int a_grades = 0, b_grades = 0, c_grades = 0, d_grades = 0, f_grades = 0;
        int within_5_percent = 0, within_10_percent = 0;
        
        for (const auto& comp : comparisons_) {
            avg_accuracy += comp.accuracy_percent;
            max_accuracy = std::max(max_accuracy, comp.accuracy_percent);
            min_accuracy = std::min(min_accuracy, comp.accuracy_percent);
            avg_error += comp.error_minutes;
            
            if (comp.within_5_percent) within_5_percent++;
            if (comp.within_10_percent) within_10_percent++;
            
            if (comp.accuracy_grade == "A+" || comp.accuracy_grade == "A") a_grades++;
            else if (comp.accuracy_grade == "B") b_grades++;
            else if (comp.accuracy_grade == "C") c_grades++;
            else if (comp.accuracy_grade == "D") d_grades++;
            else f_grades++;
        }
        
        avg_accuracy /= comparisons_.size();
        avg_error /= comparisons_.size();
        
        std::cout << "🎯 OVERALL ACCURACY METRICS:\n";
        std::cout << "   Total validations: " << comparisons_.size() << "\n";
        std::cout << "   Average accuracy: " << std::fixed << std::setprecision(1) << avg_accuracy << "%\n";
        std::cout << "   Best accuracy: " << max_accuracy << "%\n";
        std::cout << "   Worst accuracy: " << min_accuracy << "%\n";
        std::cout << "   Average error: " << std::setprecision(2) << avg_error << " minutes\n\n";
        
        std::cout << "📏 INDUSTRY STANDARDS:\n";
        std::cout << "   Within ±5% (Industry target): " << within_5_percent << "/" << comparisons_.size()
                  << " (" << std::setprecision(1) << (100.0 * within_5_percent / comparisons_.size()) << "%)\n";
        std::cout << "   Within ±10% (Acceptable): " << within_10_percent << "/" << comparisons_.size()
                  << " (" << (100.0 * within_10_percent / comparisons_.size()) << "%)\n\n";
        
        std::cout << "📊 GRADE DISTRIBUTION:\n";
        std::cout << "   A grades (≤5% error): " << a_grades << "\n";
        std::cout << "   B grades (≤10% error): " << b_grades << "\n";
        std::cout << "   C grades (≤20% error): " << c_grades << "\n";
        std::cout << "   D grades (≤35% error): " << d_grades << "\n";
        std::cout << "   F grades (>35% error): " << f_grades << "\n\n";
        
        // Overall assessment
        bool meets_industry_standard = (within_5_percent >= comparisons_.size() * 0.8);
        std::cout << "✅ INDUSTRY COMPLIANCE: " << (meets_industry_standard ? "EXCELLENT" : "NEEDS IMPROVEMENT") << "\n";
        
        if (meets_industry_standard) {
            std::cout << "   MakoSlicer meets industry ±5% accuracy standard\n";
        } else {
            std::cout << "   " << (comparisons_.size() * 0.8 - within_5_percent) 
                      << " more accurate estimates needed for full compliance\n";
        }
        
        std::cout << "\n📈 DETAILED RESULTS BY MODEL:\n";
        std::cout << std::string(80, '-') << "\n";
        
        // Group results by model
        std::map<std::string, std::vector<TimeEstimateComparison>> model_results;
        for (const auto& comp : comparisons_) {
            model_results[comp.model_name].push_back(comp);
        }
        
        for (const auto& [model_name, model_tests] : model_results) {
            std::cout << "\n🔷 " << model_name << ":\n";
            
            for (const auto& comp : model_tests) {
                std::cout << "  " << std::setw(15) << std::left << comp.config_name 
                         << ": " << std::setw(5) << std::right << std::fixed << std::setprecision(1)
                         << comp.accuracy_percent << "% (" << comp.accuracy_grade << " grade, "
                         << std::setprecision(2) << comp.error_minutes << "min error)\n";
            }
        }
        
        std::cout << "\n⏱️  Total validation time: " << std::fixed << std::setprecision(2) 
                  << total_validation_time << " seconds\n";
        std::cout << "📊 Results exported to: time_validation_results.csv\n";
    }
    
    void export_validation_to_csv() {
        std::ofstream csv("time_validation_results.csv");
        
        csv << "Model,Configuration,MakoEstimate_min,GCodeAnalysis_min,Accuracy_%,Error_min,"
            << "Within5%,Within10%,Grade\n";
        
        for (const auto& comp : comparisons_) {
            csv << comp.model_name << ","
                << comp.config_name << ","
                << std::fixed << std::setprecision(2) << comp.mako_estimate << ","
                << comp.gcode_analysis << ","
                << std::setprecision(1) << comp.accuracy_percent << ","
                << std::setprecision(2) << comp.error_minutes << ","
                << (comp.within_5_percent ? "TRUE" : "FALSE") << ","
                << (comp.within_10_percent ? "TRUE" : "FALSE") << ","
                << comp.accuracy_grade << "\n";
        }
        
        csv.close();
    }
};

int main() {
    try {
        PrintTimeValidator validator;
        validator.run_comprehensive_validation();
        
        std::cout << "\n🎉 PRINT TIME VALIDATION COMPLETE!\n";
        std::cout << "Review the accuracy report above and check time_validation_results.csv for detailed analysis.\n";
        
        return 0;
    } catch (const std::exception& e) {
        std::cout << "❌ Validation failed: " << e.what() << std::endl;
        return 1;
    }
}