#include "../calibration/calibration_system.hpp"
#include "../calibration/modules/bed_leveling_calibration.hpp"
#include "../calibration/modules/extruder_calibration.hpp"
#include "../calibration/integration/system_integration.hpp"
#include "../calibration/templates/calibration_templates.hpp"

#include <iostream>
#include <chrono>
#include <thread>

using namespace turbo_snail::calibration;
using namespace turbo_snail::calibration::integration;
using namespace turbo_snail::calibration::templates;

// Example callback functions
void on_progress(int progress, const std::string& description) {
    std::cout << "Progress: " << progress << "% - " << description << std::endl;
}

void on_status(CalibrationStatus status, const std::string& message) {
    std::cout << "Status: " << calibration_status_to_string(status) << " - " << message << std::endl;
}

void on_result(const CalibrationResult& result) {
    std::cout << "\n=== Calibration Result ===" << std::endl;
    std::cout << "ID: " << result.calibration_id << std::endl;
    std::cout << "Type: " << calibration_type_to_string(result.type) << std::endl;
    std::cout << "Quality: " << calibration_quality_to_string(result.quality) << std::endl;
    std::cout << "Duration: " << result.duration_seconds << " seconds" << std::endl;
    std::cout << "Status: " << calibration_status_to_string(result.status) << std::endl;

    if (!result.measurements.empty()) {
        std::cout << "\nMeasurements:" << std::endl;
        for (const auto& [key, value] : result.measurements) {
            std::cout << "  " << key << ": " << value << std::endl;
        }
    }

    if (!result.settings.empty()) {
        std::cout << "\nRecommended Settings:" << std::endl;
        for (const auto& [key, value] : result.settings) {
            std::cout << "  " << key << ": " << value << std::endl;
        }
    }

    std::cout << "\nValidation:" << std::endl;
    std::cout << "  Valid: " << (result.validation.is_valid ? "Yes" : "No") << std::endl;
    std::cout << "  Confidence: " << result.validation.confidence_score << "%" << std::endl;
    std::cout << "  Method: " << result.validation.validation_method << std::endl;
}

void on_error(const std::string& error_code, const std::string& error_message) {
    std::cerr << "Error [" << error_code << "]: " << error_message << std::endl;
}

// Example 1: Simple bed leveling calibration
void example_bed_leveling_calibration() {
    std::cout << "\n=== Example 1: Bed Leveling Calibration ===" << std::endl;

    // Create and initialize the integration manager
    auto integration = create_calibration_system_integration();
    if (!integration->initialize()) {
        std::cerr << "Failed to initialize calibration system" << std::endl;
        return;
    }

    // Connect to a printer (simulated)
    std::string printer_id = "example_printer_001";
    if (!integration->connect_to_printer(printer_id)) {
        std::cerr << "Failed to connect to printer" << std::endl;
        return;
    }

    std::cout << "Connected to printer: " << printer_id << std::endl;

    // Start bed leveling calibration
    std::map<std::string, std::string> parameters = {
        {"method", "manual_5_point"},
        {"safety_height", "5.0"},
        {"measurement_speed", "30.0"},
        {"bed_temperature", "60.0"},
        {"nozzle_temperature", "200.0"}
    };

    std::string workflow_id = integration->start_calibration_workflow(
        CalibrationType::BED_LEVELING, parameters);

    if (!workflow_id.empty()) {
        std::cout << "Started bed leveling calibration with ID: " << workflow_id << std::endl;

        // Monitor progress (in a real application, this would be event-driven)
        for (int i = 0; i < 30; ++i) {
            CalibrationStatus status = integration->get_workflow_status(workflow_id);
            int progress = integration->get_workflow_progress(workflow_id);
            std::string description = integration->get_workflow_description(workflow_id);

            std::cout << "\rStatus: " << calibration_status_to_string(status)
                      << " | Progress: " << progress << "%"
                      << " | " << description << std::flush;

            if (status == CalibrationStatus::COMPLETED || status == CalibrationStatus::FAILED) {
                break;
            }

            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }

        std::cout << std::endl;

        // Get the result
        CalibrationResult result = integration->get_workflow_result(workflow_id);
        if (!result.calibration_id.empty()) {
            on_result(result);
        }
    } else {
        std::cerr << "Failed to start calibration" << std::endl;
    }

    integration->shutdown();
}

// Example 2: Using calibration wizards
void example_calibration_wizard() {
    std::cout << "\n=== Example 2: Calibration Wizard ===" << std::endl;

    auto integration = create_calibration_system_integration();
    if (!integration->initialize()) {
        std::cerr << "Failed to initialize calibration system" << std::endl;
        return;
    }

    // Start extruder calibration wizard
    std::string wizard_id = integration->start_calibration_wizard(CalibrationType::EXTRUDER);
    if (!wizard_id.empty()) {
        std::cout << "Started extruder calibration wizard with ID: " << wizard_id << std::endl;

        // Simulate wizard navigation
        std::vector<std::pair<std::string, std::string>> wizard_steps = {
            {"material_type", "PLA"},
            {"filament_diameter", "1.75"},
            {"nozzle_diameter", "0.4"},
            {"test_pattern", "calibration_cube"},
            {"calibration_type", "comprehensive"}
        };

        for (const auto& [param, value] : wizard_steps) {
            integration->set_wizard_parameter(wizard_id, param, value);
            std::cout << "Set wizard parameter: " << param << " = " << value << std::endl;

            // Navigate to next step
            integration->navigate_wizard(wizard_id, "next");
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
        }

        // Get final parameters and start calibration
        CalibrationParameters params = integration->get_wizard_parameters(wizard_id);
        std::cout << "Wizard completed, starting calibration with parameters:" << std::endl;

        for (const auto& [key, value] : params.settings) {
            std::cout << "  " << key << ": " << value << std::endl;
        }
    }

    integration->shutdown();
}

// Example 3: Using calibration templates
void example_calibration_templates() {
    std::cout << "\n=== Example 3: Calibration Templates ===" << std::endl;

    auto& template_manager = TemplateManager::instance();

    // Get available templates
    auto templates = template_manager.get_all_templates();
    std::cout << "Available templates (" << templates.size() << "):" << std::endl;

    for (const auto& template_ptr : templates) {
        const auto& metadata = template_ptr->get_metadata();
        std::cout << "  - " << metadata.name << " (" << template_manager.get_template_id(template_ptr.get()) << ")" << std::endl;
        std::cout << "    Category: " << static_cast<int>(metadata.category) << std::endl;
        std::cout << "    Difficulty: " << static_cast<int>(metadata.difficulty) << std::endl;
        std::cout << "    Time: " << metadata.time_estimate.typical_minutes << " minutes" << std::endl;
    }

    // Use a specific template
    auto quick_bed_template = template_manager.get_template("quick_bed_leveling");
    if (quick_bed_template) {
        std::cout << "\nUsing Quick Bed Leveling Template:" << std::endl;

        // Generate parameters from template
        CalibrationParameters params = quick_bed_template->generate_parameters();
        std::cout << "Generated parameters:" << std::endl;
        for (const auto& [key, value] : params.settings) {
            std::cout << "  " << key << ": " << value << std::endl;
        }

        // Get preparation instructions
        auto instructions = quick_bed_template->get_preparation_instructions();
        std::cout << "\nPreparation instructions:" << std::endl;
        for (const auto& instruction : instructions) {
            std::cout << "  - " << instruction << std::endl;
        }
    }
}

// Example 4: Machine learning optimization
void example_ml_optimization() {
    std::cout << "\n=== Example 4: Machine Learning Optimization ===" << std::endl;

    // Create ML optimizer
    auto optimizer = std::make_unique<MLCalibrationOptimizer>();

    // Simulate historical calibration data
    std::vector<CalibrationResult> historical_data;

    // Add some sample historical results
    for (int i = 0; i < 10; ++i) {
        CalibrationResult result;
        result.type = CalibrationType::BED_LEVELING;
        result.quality = CalibrationQuality::GOOD;
        result.quality_metrics.accuracy_score = 85.0 + (i * 1.5);
        result.quality_metrics.precision_score = 88.0 + (i * 1.0);
        result.quality_metrics.consistency_score = 90.0 + (i * 0.8);
        result.duration_seconds = 120 + (i * 10);
        historical_data.push_back(result);
    }

    // Train the model
    std::cout << "Training ML optimization model..." << std::endl;
    if (optimizer->train_model(historical_data)) {
        std::cout << "Model trained successfully!" << std::endl;
        std::cout << "Model version: " << optimizer->get_model_version() << std::endl;
        std::cout << "Training samples: " << optimizer->get_training_sample_count() << std::endl;
        std::cout << "Model accuracy: " << optimizer->get_model_accuracy() << "%" << std::endl;
    }

    // Optimize parameters
    CalibrationParameters original_params;
    original_params.type = CalibrationType::BED_LEVELING;
    original_params.settings["method"] = "manual_5_point";
    original_params.settings["safety_height"] = "5.0";
    original_params.settings["measurement_speed"] = "30.0";

    std::cout << "\nOptimizing calibration parameters..." << std::endl;
    CalibrationParameters optimized_params = optimizer->optimize_parameters(original_params, historical_data);

    std::cout << "\nOriginal vs Optimized parameters:" << std::endl;
    std::cout << "Original method: " << original_params.settings["method"] << std::endl;
    std::cout << "Optimized method: " << optimized_params.settings["method"] << std::endl;

    for (const auto& [key, value] : optimized_params.settings) {
        auto original_it = original_params.settings.find(key);
        if (original_it != original_params.settings.end() && original_it->second != value) {
            std::cout << key << ": " << original_it->second << " -> " << value << std::endl;
        }
    }

    // Get recommendations
    CalibrationResult sample_result;
    sample_result.type = CalibrationType::BED_LEVELING;
    sample_result.quality = CalibrationQuality::GOOD;

    auto recommendations = optimizer->get_recommendations(sample_result);
    std::cout << "\nML Recommendations:" << std::endl;
    for (const auto& rec : recommendations) {
        std::cout << "  - " << rec << std::endl;
    }
}

// Example 5: Complete calibration workflow
void example_complete_workflow() {
    std::cout << "\n=== Example 5: Complete Calibration Workflow ===" << std::endl;

    auto integration = create_calibration_system_integration();
    if (!integration->initialize()) {
        std::cerr << "Failed to initialize calibration system" << std::endl;
        return;
    }

    // Connect to printer
    std::string printer_id = "printer_001";
    if (!integration->connect_to_printer(printer_id)) {
        std::cerr << "Failed to connect to printer" << std::endl;
        return;
    }

    // Launch GUI
    if (integration->launch_gui("imgui")) {
        std::cout << "GUI launched successfully" << std::endl;

        // In a real application, the GUI would run in its own thread
        // For this example, we'll just simulate some interactions
        std::cout << "Simulating GUI interactions..." << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(2));

        // Start a comprehensive calibration using a template
        auto comprehensive_template = TemplateManager::instance().get_template("comprehensive_system");
        if (comprehensive_template) {
            std::cout << "Starting comprehensive calibration using template..." << std::endl;

            CalibrationParameters params = comprehensive_template->generate_parameters();
            std::string workflow_id = integration->start_calibration_workflow(
                CalibrationType::COMPLETE_SYSTEM, params.settings);

            if (!workflow_id.empty()) {
                std::cout << "Comprehensive calibration started with ID: " << workflow_id << std::endl;

                // Monitor progress
                for (int i = 0; i < 60; ++i) {
                    CalibrationStatus status = integration->get_workflow_status(workflow_id);
                    int progress = integration->get_workflow_progress(workflow_id);

                    std::cout << "\rProgress: " << progress << "% | Status: "
                              << calibration_status_to_string(status) << std::flush;

                    if (status == CalibrationStatus::COMPLETED || status == CalibrationStatus::FAILED) {
                        break;
                    }

                    std::this_thread::sleep_for(std::chrono::milliseconds(200));
                }

                std::cout << std::endl;

                // Get and apply results
                CalibrationResult result = integration->get_workflow_result(workflow_id);
                if (!result.calibration_id.empty()) {
                    on_result(result);

                    // Apply results to print configuration
                    config::PrintConfig print_config;
                    if (integration->apply_calibration_to_config(result, print_config)) {
                        std::cout << "\nCalibration settings applied to print configuration" << std::endl;
                    }
                }
            }
        }
    }

    integration->shutdown();
}

// Example 6: Storage and data management
void example_storage_management() {
    std::cout << "\n=== Example 6: Storage and Data Management ===" << std::endl;

    auto integration = create_calibration_system_integration();
    if (!integration->initialize()) {
        std::cerr << "Failed to initialize calibration system" << std::endl;
        return;
    }

    // Get historical results
    auto all_results = integration->get_all_results();
    std::cout << "Total calibration results in storage: " << all_results.size() << std::endl;

    // Get results by type
    auto bed_results = integration->get_results_by_type(CalibrationType::BED_LEVELING);
    auto extruder_results = integration->get_results_by_type(CalibrationType::EXTRUDER);

    std::cout << "Bed leveling results: " << bed_results.size() << std::endl;
    std::cout << "Extruder results: " << extruder_results.size() << std::endl;

    // Display statistics for bed leveling results
    if (!bed_results.empty()) {
        std::cout << "\nBed Leveling Statistics:" << std::endl;
        double total_quality = 0.0;
        double total_duration = 0.0;
        int success_count = 0;

        for (const auto& result : bed_results) {
            if (result.quality != CalibrationQuality::FAILED) {
                total_quality += result.quality_metrics.mean_value;
                total_duration += result.duration_seconds;
                success_count++;
            }
        }

        if (success_count > 0) {
            std::cout << "  Average quality score: " << (total_quality / success_count) << std::endl;
            std::cout << "  Average duration: " << (total_duration / success_count) << " seconds" << std::endl;
            std::cout << "  Success rate: " << (success_count * 100.0 / bed_results.size()) << "%" << std::endl;
        }
    }

    // Export calibration data
    std::string export_file = "calibration_export.json";
    if (integration->export_calibration_data(export_file)) {
        std::cout << "\nCalibration data exported to: " << export_file << std::endl;
    }

    // Generate system report
    std::string report_file = "calibration_report.txt";
    if (integration->export_calibration_report(report_file)) {
        std::cout << "System report generated: " << report_file << std::endl;
    }

    integration->shutdown();
}

int main() {
    std::cout << "TurboSnail Calibration System Examples" << std::endl;
    std::cout << "======================================" << std::endl;

    try {
        // Run examples
        example_bed_leveling_calibration();
        example_calibration_wizard();
        example_calibration_templates();
        example_ml_optimization();
        example_complete_workflow();
        example_storage_management();

        std::cout << "\n=== All Examples Completed Successfully ===" << std::endl;

    } catch (const std::exception& e) {
        std::cerr << "Example failed with exception: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}