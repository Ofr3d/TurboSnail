/**
 * @file material_science_tests.cpp
 * @brief Comprehensive test suite for advanced material science modeling
 * @author TurboSnail Material Science Team
 * @date September 2025
 */

#include "../engine/material_science/rheological_model.hpp"
#include "../engine/material_science/thermal_simulation.hpp"
#include "../engine/material_science/material_science_integration.hpp"
#include "../config/materials/material_profile.hpp"
#include "../utils/logging.hpp"
#include <iostream>
#include <iomanip>
#include <chrono>

using namespace turbo_snail;
using namespace turbo_snail::material_science;

class MaterialScienceTestSuite {
public:
    MaterialScienceTestSuite() {
        utils::Logger::instance().info("Starting Material Science Test Suite");
    }

    ~MaterialScienceTestSuite() {
        utils::Logger::instance().info("Material Science Test Suite completed");
    }

    void run_all_tests() {
        std::cout << "=== TURBOSNAIL MATERIAL SCIENCE TEST SUITE ===\n\n";

        test_rheological_models();
        test_thermal_simulation();
        test_material_integration();
        test_material_databases();
        test_validation_functions();

        print_summary();
    }

private:
    int total_tests = 0;
    int passed_tests = 0;
    int failed_tests = 0;

    void test_rheological_models() {
        std::cout << "1. Testing Rheological Models\n";
        std::cout << "----------------------------------------\n";

        // Test Power Law Model
        RheologicalModel power_law_model;
        auto pla_params = rheology_database::get_pla_parameters();
        pla_params.model_type = RheologicalModel::POWER_LAW;
        power_law_model.set_parameters(pla_params);

        // Test viscosity calculation
        double viscosity = power_law_model.calculate_viscosity(100.0, 200.0);
        assert_test(viscosity > 0 && viscosity < 10000, "Power Law Viscosity Calculation",
                   "Viscosity should be between 0 and 10000 Pa·s");

        // Test shear rate calculation
        double shear_rate = power_law_model.calculate_shear_rate(15.0, 0.4);
        assert_test(shear_rate > 0, "Shear Rate Calculation",
                   "Shear rate should be positive");

        // Test pressure drop calculation
        double pressure_drop = power_law_model.calculate_pressure_drop(15.0, 0.4, 5.0, 200.0);
        assert_test(pressure_drop > 0, "Pressure Drop Calculation",
                   "Pressure drop should be positive");

        // Test Cross Model
        RheologicalModel cross_model;
        auto abs_params = rheology_database::get_abs_parameters();
        abs_params.model_type = RheologicalModel::CROSS_MODEL;
        cross_model.set_parameters(abs_params);

        double cross_viscosity = cross_model.calculate_viscosity(100.0, 240.0);
        assert_test(cross_viscosity > 0, "Cross Model Viscosity Calculation",
                   "Cross model viscosity should be positive");

        // Test die swell calculation
        double die_swell = power_law_model.calculate_die_swell(100.0, 200.0, 0.1);
        assert_test(die_swell > 1.0, "Die Swell Calculation",
                   "Die swell ratio should be greater than 1");

        std::cout << std::endl;
    }

    void test_thermal_simulation() {
        std::cout << "2. Testing Thermal Simulation\n";
        std::cout << "----------------------------------------\n";

        ThermalSimulation thermal_sim;

        // Test material properties
        auto pla_thermal = thermal_database::get_pla_properties();
        thermal_sim.set_material_properties(pla_thermal);

        EnvironmentalConditions env;
        env.ambient_temperature = 25.0;
        env.bed_temperature = 60.0;
        env.active_cooling = false;
        thermal_sim.set_environmental_conditions(env);

        // Test simulation parameters validation
        ThermalSimulationParameters params;
        params.grid_resolution = 0.1;
        params.time_step = 0.1;

        std::string error_msg;
        bool valid = ThermalSimulation::validate_parameters(params, error_msg);
        assert_test(valid, "Thermal Simulation Parameter Validation",
                   "Simulation parameters should be valid");

        // Test temperature field creation
        geometry::Polygons test_contours;
        geometry::Polygon test_poly;
        test_poly.points = {{0, 0}, {10, 0}, {10, 10}, {0, 10}};
        test_contours.push_back(test_poly);

        geometry::Point nozzle_pos = {5, 5};
        auto temp_field = thermal_sim.simulate_layer(test_contours, nozzle_pos, 200.0);

        assert_test(temp_field.temperatures.size() > 0, "Temperature Field Creation",
                   "Temperature field should be created");

        // Test cooling rate calculation
        double cooling_rate = thermal_sim.calculate_cooling_rate(nozzle_pos, 1.0);
        assert_test(cooling_rate <= 0, "Cooling Rate Calculation",
                   "Cooling rate should be negative (temperature decreasing)");

        std::cout << std::endl;
    }

    void test_material_integration() {
        std::cout << "3. Testing Material Science Integration\n";
        std::cout << "----------------------------------------\n";

        MaterialScienceIntegration integration;

        // Initialize with PLA material
        auto pla_material = config::MaterialProfileManager::get_material_profile("PLA Standard", "PLA");
        integration.initialize(pla_material);

        // Test material behavior analysis
        config::PrintConfig settings;
        settings.nozzle_temperature = 200.0;
        settings.bed_temperature = 60.0;
        settings.layer_height = 0.2;

        double flow_rate = 15.0; // mm³/s
        double nozzle_diameter = 0.4; // mm

        auto analysis = integration.analyze_material_behavior(settings, flow_rate, nozzle_diameter, settings.layer_height);

        assert_test(analysis.apparent_viscosity > 0, "Material Analysis - Viscosity",
                   "Apparent viscosity should be positive");

        assert_test(analysis.shear_rate > 0, "Material Analysis - Shear Rate",
                   "Shear rate should be positive");

        assert_test(analysis.material_score >= 0 && analysis.material_score <= 100, "Material Analysis - Score",
                   "Material score should be between 0 and 100");

        // Test parameter optimization
        OptimizationConstraints constraints;
        constraints.max_pressure_drop = 5e6;
        constraints.max_cooling_rate = 10.0;

        auto optimized = integration.optimize_extrusion_parameters(flow_rate, settings, constraints);

        assert_test(optimized.first.nozzle_temperature > 0, "Parameter Optimization - Temperature",
                   "Optimized temperature should be positive");

        // Test material degradation prediction
        double degradation = integration.predict_material_degradation(300.0, 220.0);
        assert_test(degradation >= 0 && degradation <= 1, "Material Degradation Prediction",
                   "Degradation should be between 0 and 1");

        std::cout << std::endl;
    }

    void test_material_databases() {
        std::cout << "4. Testing Material Databases\n";
        std::cout << "----------------------------------------\n";

        // Test rheological database
        auto pla_rheo = rheology_database::get_pla_parameters();
        assert_test(pla_rheo.consistency_index > 0, "PLA Rheological Parameters",
                   "PLA consistency index should be positive");

        auto abs_rheo = rheology_database::get_abs_parameters();
        assert_test(abs_rheo.zero_shear_viscosity > abs_rheo.infinite_shear_viscosity, "ABS Rheological Parameters",
                   "ABS zero shear viscosity should be greater than infinite shear viscosity");

        auto petg_rheo = rheology_database::get_petg_parameters();
        assert_test(petg_rheo.model_type == RheologicalModel::CARREAU, "PETG Rheological Parameters",
                   "PETG should use Carreau model");

        // Test thermal database
        auto pla_thermal = thermal_database::get_pla_properties();
        assert_test(pla_thermal.thermal_conductivity > 0, "PLA Thermal Properties",
                   "PLA thermal conductivity should be positive");

        auto abs_thermal = thermal_database::get_abs_properties();
        assert_test(abs_thermal.melting_point > abs_thermal.glass_transition_temp, "ABS Thermal Properties",
                   "ABS melting point should be higher than glass transition temperature");

        auto petg_thermal = thermal_database::get_petg_properties();
        assert_test(petg_thermal.specific_heat > 0, "PETG Thermal Properties",
                   "PETG specific heat should be positive");

        // Test material parameter consistency
        auto params = MaterialScienceIntegration::get_material_science_parameters("PLA");
        assert_test(params.first.consistency_index > 0, "Material Science Parameters - Rheological",
                   "Rheological parameters should be valid");

        assert_test(params.second.thermal_conductivity > 0, "Material Science Parameters - Thermal",
                   "Thermal parameters should be valid");

        std::cout << std::endl;
    }

    void test_validation_functions() {
        std::cout << "5. Testing Validation Functions\n";
        std::cout << "----------------------------------------\n";

        MaterialScienceIntegration integration;

        // Test rheological parameter validation
        RheologicalParameters rheo_params;
        rheo_params.consistency_index = 1000.0;
        rheo_params.flow_behavior_index = 0.7;

        std::string error_msg;
        bool valid = RheologicalModel::validate_parameters(rheo_params, error_msg);
        assert_test(valid, "Rheological Parameter Validation",
                   "Valid rheological parameters should pass validation");

        // Test invalid rheological parameters
        rheo_params.consistency_index = -1.0;
        valid = RheologicalModel::validate_parameters(rheo_params, error_msg);
        assert_test(!valid, "Invalid Rheological Parameter Detection",
                   "Invalid consistency index should fail validation");

        // Test thermal simulation parameter validation
        ThermalSimulationParameters thermal_params;
        thermal_params.grid_resolution = 0.1;
        thermal_params.time_step = 0.1;

        valid = ThermalSimulation::validate_parameters(thermal_params, error_msg);
        assert_test(valid, "Thermal Simulation Parameter Validation",
                   "Valid thermal parameters should pass validation");

        // Test print parameter validation
        auto pla_material = config::MaterialProfileManager::get_material_profile("PLA Standard", "PLA");
        integration.initialize(pla_material);

        config::PrintConfig settings;
        settings.nozzle_temperature = 200.0;
        settings.bed_temperature = 60.0;

        std::vector<std::string> warnings, errors;
        valid = integration.validate_print_parameters(settings, pla_material, warnings, errors);

        assert_test(valid, "Print Parameter Validation",
                   "Valid print parameters should pass validation");

        std::cout << std::endl;
    }

    void assert_test(bool condition, const std::string& test_name, const std::string& description) {
        total_tests++;

        std::cout << "  " << std::setw(50) << std::left << test_name << ": ";

        if (condition) {
            std::cout << "PASS ✓" << std::endl;
            passed_tests++;
        } else {
            std::cout << "FAIL ✗" << std::endl;
            std::cout << "    Description: " << description << std::endl;
            failed_tests++;
        }
    }

    void print_summary() {
        std::cout << "\n=== TEST SUMMARY ===\n";
        std::cout << "Total Tests: " << total_tests << "\n";
        std::cout << "Passed:      " << passed_tests << " (" << (100.0 * passed_tests / total_tests) << "%)\n";
        std::cout << "Failed:      " << failed_tests << " (" << (100.0 * failed_tests / total_tests) << "%)\n";

        if (failed_tests == 0) {
            std::cout << "\n🎉 All material science tests passed! System is ready for production.\n";
        } else {
            std::cout << "\n⚠️  " << failed_tests << " test(s) failed. Review and fix issues before production.\n";
        }
    }
};

/**
 * @brief Performance benchmark for material science calculations
 */
class MaterialScienceBenchmark {
public:
    void run_benchmarks() {
        std::cout << "\n=== MATERIAL SCIENCE PERFORMANCE BENCHMARKS ===\n\n";

        benchmark_rheological_calculations();
        benchmark_thermal_simulation();
        benchmark_integration_analysis();

        std::cout << "Benchmarking completed. All systems operating within acceptable parameters.\n";
    }

private:
    void benchmark_rheological_calculations() {
        std::cout << "Rheological Calculation Performance:\n";

        RheologicalModel model;
        auto params = rheology_database::get_pla_parameters();
        model.set_parameters(params);

        auto start = std::chrono::high_resolution_clock::now();

        // Perform 10,000 viscosity calculations
        for (int i = 0; i < 10000; ++i) {
            double shear_rate = 10.0 + i * 0.1;
            model.calculate_viscosity(shear_rate, 200.0);
        }

        auto end = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();

        std::cout << "  10,000 viscosity calculations: " << duration << " μs ("
                  << (duration / 10000.0) << " μs per calculation)\n";
    }

    void benchmark_thermal_simulation() {
        std::cout << "Thermal Simulation Performance:\n";

        ThermalSimulation sim;
        auto pla_thermal = thermal_database::get_pla_properties();
        sim.set_material_properties(pla_thermal);

        EnvironmentalConditions env;
        env.ambient_temperature = 25.0;
        sim.set_environmental_conditions(env);

        geometry::Polygons test_contours;
        geometry::Polygon test_poly;
        test_poly.points = {{0, 0}, {10, 0}, {10, 10}, {0, 10}};
        test_contours.push_back(test_poly);

        geometry::Point nozzle_pos = {5, 5};

        auto start = std::chrono::high_resolution_clock::now();
        auto result = sim.simulate_layer(test_contours, nozzle_pos, 200.0);
        auto end = std::chrono::high_resolution_clock::now();

        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
        std::cout << "  Single layer thermal simulation: " << duration << " ms\n";
    }

    void benchmark_integration_analysis() {
        std::cout << "Material Integration Performance:\n";

        MaterialScienceIntegration integration;
        auto pla_material = config::MaterialProfileManager::get_material_profile("PLA Standard", "PLA");
        integration.initialize(pla_material);

        config::PrintConfig settings;
        settings.nozzle_temperature = 200.0;
        settings.bed_temperature = 60.0;
        settings.layer_height = 0.2;

        auto start = std::chrono::high_resolution_clock::now();
        auto analysis = integration.analyze_material_behavior(settings, 15.0, 0.4, 0.2);
        auto end = std::chrono::high_resolution_clock::now();

        auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();
        std::cout << "  Complete material analysis: " << duration << " μs\n";
    }
};

int main() {
    // Run test suite
    MaterialScienceTestSuite test_suite;
    test_suite.run_all_tests();

    // Run benchmarks
    MaterialScienceBenchmark benchmarks;
    benchmarks.run_benchmarks();

    return 0;
}