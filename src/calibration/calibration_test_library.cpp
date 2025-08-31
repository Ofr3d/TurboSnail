#include "calibration_test_library.hpp"
#include "../core/geometry/mesh_generator.hpp"
#include "../core/config/print_config.hpp"
#include "../core/utilities/logging.hpp"
#include <sstream>
#include <fstream>
#include <cmath>

namespace mako {
namespace calibration {

CalibrationTestLibrary::CalibrationTestLibrary() {
    // Constructor implementation
}

bool CalibrationTestLibrary::initialize() {
    try {
        load_standard_tests();
        load_advanced_tests();
        
        // Initialize AI analyzer if available
        result_analyzer_ = std::make_unique<ai::neural::PathPredictor>();
        
        LOG_INFO("CalibrationTestLibrary initialized with {} tests", available_tests_.size());
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Failed to initialize CalibrationTestLibrary: {}", e.what());
        return false;
    }
}

std::vector<CalibrationTest> CalibrationTestLibrary::get_available_tests(
    CalibrationCategory category) const {
    std::vector<CalibrationTest> tests;
    
    for (const auto& [id, test] : available_tests_) {
        if (category == static_cast<CalibrationCategory>(-1) || test.category == category) {
            tests.push_back(test);
        }
    }
    
    return tests;
}

std::vector<CalibrationTest> CalibrationTestLibrary::get_recommended_tests(
    const std::string& printer_model,
    const std::string& material_type,
    const std::string& user_experience,
    std::chrono::hours available_time) const {
    
    std::vector<CalibrationTest> recommended;
    
    // Basic flow: First Layer -> Flow Rate -> Temperature -> Retraction
    if (user_experience == "beginner" || available_time >= std::chrono::hours(1)) {
        if (auto test = available_tests_.find("first_layer_calibration"); test != available_tests_.end()) {
            recommended.push_back(test->second);
        }
    }
    
    if (available_time >= std::chrono::hours(2)) {
        if (auto test = available_tests_.find("flow_rate_calibration"); test != available_tests_.end()) {
            recommended.push_back(test->second);
        }
        if (auto test = available_tests_.find("temperature_calibration"); test != available_tests_.end()) {
            recommended.push_back(test->second);
        }
    }
    
    if (user_experience == "advanced" && available_time >= std::chrono::hours(3)) {
        if (auto test = available_tests_.find("retraction_calibration"); test != available_tests_.end()) {
            recommended.push_back(test->second);
        }
        if (auto test = available_tests_.find("pressure_advance"); test != available_tests_.end()) {
            recommended.push_back(test->second);
        }
    }
    
    return recommended;
}

CalibrationWorkflow CalibrationTestLibrary::generate_ai_workflow(
    const std::string& optimization_goal,
    const std::unordered_map<std::string, std::string>& current_setup) const {
    
    CalibrationWorkflow workflow;
    workflow.id = "ai_generated_" + optimization_goal;
    workflow.name = "AI-Optimized " + optimization_goal + " Workflow";
    workflow.description = "AI-generated calibration sequence optimized for " + optimization_goal;
    workflow.is_ai_guided = true;
    workflow.supports_automation = true;
    
    // Build test sequence based on optimization goal
    if (optimization_goal == "quality") {
        workflow.test_sequence = {
            "first_layer_calibration",
            "flow_rate_calibration", 
            "temperature_calibration",
            "dimensional_accuracy",
            "surface_finish_optimization"
        };
        workflow.total_estimated_time = std::chrono::hours(4);
    } else if (optimization_goal == "speed") {
        workflow.test_sequence = {
            "first_layer_calibration",
            "speed_calibration",
            "acceleration_tuning",
            "jerk_calibration"
        };
        workflow.total_estimated_time = std::chrono::hours(2);
    } else if (optimization_goal == "reliability") {
        workflow.test_sequence = {
            "first_layer_calibration",
            "flow_rate_calibration",
            "adhesion_tests",
            "failure_mode_analysis"
        };
        workflow.total_estimated_time = std::chrono::hours(3);
    }
    
    workflow.target_outcome = "Optimized printer settings for " + optimization_goal;
    return workflow;
}

std::vector<geometry::Mesh> CalibrationTestLibrary::generate_test_models(
    const std::string& test_id,
    const std::unordered_map<std::string, std::vector<double>>& parameter_variations) const {
    
    std::vector<geometry::Mesh> models;
    
    if (test_id == "temperature_calibration") {
        if (auto temp_it = parameter_variations.find("temperature"); temp_it != parameter_variations.end()) {
            models.push_back(generate_temperature_tower_model(
                std::vector<int>(temp_it->second.begin(), temp_it->second.end())));
        }
    } else if (test_id == "flow_rate_calibration") {
        if (auto flow_it = parameter_variations.find("flow_rate"); flow_it != parameter_variations.end()) {
            models.push_back(generate_flow_rate_test_model(flow_it->second));
        }
    } else if (test_id == "retraction_calibration") {
        if (auto ret_it = parameter_variations.find("retraction_distance"); ret_it != parameter_variations.end()) {
            models.push_back(generate_retraction_test_model(ret_it->second));
        }
    } else if (test_id == "dimensional_accuracy") {
        if (auto dim_it = parameter_variations.find("scale_factor"); dim_it != parameter_variations.end()) {
            models.push_back(generate_dimensional_test_model(dim_it->second));
        }
    }
    
    return models;
}

std::string CalibrationTestLibrary::generate_calibration_gcode(
    const std::string& test_id,
    const presets::PresetManager::PresetContent& base_preset,
    const std::unordered_map<std::string, double>& parameter_values) const {
    
    std::stringstream gcode;
    
    // Standard G-code header
    gcode << "; MakoSlicer Calibration Test: " << test_id << "\n";
    gcode << "; Generated at: " << std::chrono::system_clock::now().time_since_epoch().count() << "\n\n";
    
    // Start G-code from preset
    gcode << base_preset.start_gcode << "\n\n";
    
    // Test-specific G-code generation
    if (test_id == "temperature_calibration") {
        generate_temperature_tower_gcode(gcode, parameter_values);
    } else if (test_id == "flow_rate_calibration") {
        generate_flow_rate_gcode(gcode, parameter_values);
    } else if (test_id == "retraction_calibration") {
        generate_retraction_gcode(gcode, parameter_values);
    }
    
    // End G-code from preset
    gcode << "\n" << base_preset.end_gcode << "\n";
    
    return gcode.str();
}

void CalibrationTestLibrary::load_standard_tests() {
    // First Layer Calibration Test
    available_tests_["first_layer_calibration"] = create_first_layer_test();
    
    // Flow Rate Calibration Test
    available_tests_["flow_rate_calibration"] = create_flow_rate_test();
    
    // Temperature Calibration Test
    available_tests_["temperature_calibration"] = create_temperature_tower_test();
    
    // Retraction Calibration Test  
    available_tests_["retraction_calibration"] = create_retraction_test();
    
    // Dimensional Accuracy Test
    available_tests_["dimensional_accuracy"] = create_dimensional_accuracy_test();
    
    LOG_INFO("Loaded {} standard calibration tests", available_tests_.size());
}

void CalibrationTestLibrary::load_advanced_tests() {
    // AI-Guided Optimization
    available_tests_["ai_guided_optimization"] = create_ai_guided_optimization_test();
    
    // Pressure Advance Calibration
    CalibrationTest pressure_advance_test;
    pressure_advance_test.id = "pressure_advance";
    pressure_advance_test.name = "Pressure Advance Calibration";
    pressure_advance_test.description = "Calibrate linear advance for better corners and overhangs";
    pressure_advance_test.category = CalibrationCategory::PRESSURE_ADVANCE;
    pressure_advance_test.difficulty_level = "advanced";
    pressure_advance_test.estimated_time = std::chrono::minutes(45);
    pressure_advance_test.supports_auto_analysis = true;
    pressure_advance_test.ai_analysis_model = "pressure_advance_analyzer";
    available_tests_["pressure_advance"] = pressure_advance_test;
    
    // Multi-material Calibration
    CalibrationTest multi_material_test;
    multi_material_test.id = "multi_material_calibration";
    multi_material_test.name = "Multi-Material Interface Calibration";
    multi_material_test.description = "Optimize tool change and interface parameters for multi-color printing";
    multi_material_test.category = CalibrationCategory::MULTI_MATERIAL_CALIBRATION;
    multi_material_test.difficulty_level = "expert";
    multi_material_test.estimated_time = std::chrono::minutes(90);
    multi_material_test.supports_multi_material = true;
    multi_material_test.requires_camera = true;
    available_tests_["multi_material_calibration"] = multi_material_test;
    
    LOG_INFO("Loaded {} advanced calibration tests", 3);
}

CalibrationTest CalibrationTestLibrary::create_first_layer_test() {
    CalibrationTest test;
    test.id = "first_layer_calibration";
    test.name = "First Layer & Bed Leveling";
    test.description = "Calibrate bed leveling, nozzle height, and first layer adhesion for perfect foundation";
    test.category = CalibrationCategory::FIRST_LAYER_CALIBRATION;
    test.difficulty_level = "beginner";
    test.estimated_time = std::chrono::minutes(15);
    
    // Parameters to test
    CalibrationTest::ParameterRange z_offset_range;
    z_offset_range.parameter_name = "z_offset";
    z_offset_range.min_value = -0.3;
    z_offset_range.max_value = 0.1;
    z_offset_range.step_size = 0.05;
    z_offset_range.total_variations = 9;
    test.parameter_ranges.push_back(z_offset_range);
    
    // Test characteristics
    test.model_dimensions = {100.0, 100.0, 0.2}; // 100x100mm single layer
    test.material_usage_grams = 2.5;
    test.requires_manual_measurement = true;
    test.supports_auto_analysis = false;
    test.generates_gcode_variations = true;
    
    // Instructions
    test.preparation_instructions = "Ensure bed is clean and heated to target temperature. Load filament and preheat nozzle.";
    test.execution_guide = "Print the test square and observe first layer quality. Stop print after first layer completes.";
    test.result_interpretation = "Perfect first layer should be smooth, well-adhered, with no gaps or over-squish.";
    test.troubleshooting_tips = {
        "Too high: gaps between lines, poor adhesion",
        "Too low: over-squished, elephant's foot, hard to remove",
        "Uneven: bed leveling issues, check corner heights"
    };
    
    return test;
}

CalibrationTest CalibrationTestLibrary::create_flow_rate_test() {
    CalibrationTest test;
    test.id = "flow_rate_calibration";
    test.name = "Flow Rate & Extrusion Multiplier";
    test.description = "Calibrate extrusion multiplier for accurate material flow and wall thickness";
    test.category = CalibrationCategory::FLOW_RATE_CALIBRATION;
    test.difficulty_level = "intermediate";
    test.estimated_time = std::chrono::minutes(35);
    
    // Flow rate parameter range
    CalibrationTest::ParameterRange flow_range;
    flow_range.parameter_name = "flow_rate";
    flow_range.min_value = 0.85;
    flow_range.max_value = 1.15;
    flow_range.step_size = 0.05;
    flow_range.total_variations = 7;
    test.parameter_ranges.push_back(flow_range);
    
    test.model_dimensions = {40.0, 40.0, 20.0}; // 40x40x20mm hollow cube
    test.material_usage_grams = 15.0;
    test.requires_manual_measurement = true;
    test.supports_auto_analysis = true;
    test.generates_gcode_variations = true;
    test.ai_analysis_model = "flow_rate_analyzer";
    
    test.expected_outcome = {
        .success_criteria = "Single wall thickness matches nozzle diameter within ±0.02mm",
        .measurement_points = {"Top wall thickness", "Side wall thickness", "Bottom wall thickness"},
        .analysis_method = "measurement"
    };
    
    test.preparation_instructions = "Print single-wall test cubes with different flow rates. Use calipers for measurement.";
    test.execution_guide = "Measure wall thickness at marked points. Optimal flow rate produces target wall thickness.";
    test.result_interpretation = "Choose flow rate that produces wall thickness closest to your nozzle diameter.";
    
    return test;
}

CalibrationTest CalibrationTestLibrary::create_temperature_tower_test() {
    CalibrationTest test;
    test.id = "temperature_calibration";
    test.name = "Temperature Tower Optimization";
    test.description = "Find optimal printing temperature for best quality, strength, and bridging";
    test.category = CalibrationCategory::TEMPERATURE_CALIBRATION;
    test.difficulty_level = "beginner";
    test.estimated_time = std::chrono::minutes(25);
    
    // Temperature parameter range
    CalibrationTest::ParameterRange temp_range;
    temp_range.parameter_name = "temperature";
    temp_range.min_value = 190.0;
    temp_range.max_value = 220.0;
    temp_range.step_size = 5.0;
    temp_range.total_variations = 7;
    test.parameter_ranges.push_back(temp_range);
    
    test.model_dimensions = {25.0, 25.0, 35.0}; // Temperature tower
    test.material_usage_grams = 8.0;
    test.requires_manual_measurement = false;
    test.supports_auto_analysis = true;
    test.generates_gcode_variations = false; // Single model with temp changes
    test.ai_analysis_model = "temperature_analyzer";
    
    test.expected_outcome = {
        .success_criteria = "Best balance of layer adhesion, surface quality, and bridging performance",
        .measurement_points = {"Layer adhesion strength", "Surface finish quality", "Bridging capability", "Stringing amount"},
        .analysis_method = "ai_analysis"
    };
    
    test.preparation_instructions = "Load temperature tower model and set temperature change commands in G-code.";
    test.execution_guide = "Print completes automatically. Each level prints at different temperature.";
    test.result_interpretation = "Examine each level for quality. Choose temperature with best overall performance.";
    test.troubleshooting_tips = {
        "Lower temps: better bridging, more stringing, poor layer adhesion",
        "Higher temps: better layer adhesion, worse bridging, less stringing",
        "Optimal temp: best balance of all characteristics"
    };
    
    return test;
}

CalibrationTest CalibrationTestLibrary::create_retraction_test() {
    CalibrationTest test;
    test.id = "retraction_calibration";
    test.name = "Retraction Distance & Speed";
    test.description = "Eliminate stringing by calibrating retraction distance and speed settings";
    test.category = CalibrationCategory::RETRACTION_CALIBRATION;
    test.difficulty_level = "intermediate";
    test.estimated_time = std::chrono::minutes(40);
    
    // Retraction distance parameter
    CalibrationTest::ParameterRange distance_range;
    distance_range.parameter_name = "retraction_distance";
    distance_range.min_value = 0.5;
    distance_range.max_value = 4.0;
    distance_range.step_size = 0.5;
    distance_range.total_variations = 8;
    test.parameter_ranges.push_back(distance_range);
    
    // Retraction speed parameter
    CalibrationTest::ParameterRange speed_range;
    speed_range.parameter_name = "retraction_speed";
    speed_range.min_value = 25.0;
    speed_range.max_value = 60.0;
    speed_range.step_size = 5.0;
    speed_range.total_variations = 8;
    test.parameter_ranges.push_back(speed_range);
    
    test.model_dimensions = {60.0, 60.0, 50.0}; // Retraction torture test
    test.material_usage_grams = 12.0;
    test.requires_manual_measurement = false;
    test.supports_auto_analysis = true;
    test.generates_gcode_variations = true;
    test.ai_analysis_model = "retraction_analyzer";
    
    test.expected_outcome = {
        .success_criteria = "Minimal stringing with no under-extrusion after retractions",
        .measurement_points = {"String count", "String thickness", "Gap presence after retraction"},
        .analysis_method = "ai_analysis"
    };
    
    return test;
}

CalibrationTest CalibrationTestLibrary::create_dimensional_accuracy_test() {
    CalibrationTest test;
    test.id = "dimensional_accuracy";
    test.name = "Dimensional Accuracy & Tolerance";
    test.description = "Verify dimensional accuracy and calibrate for precise mechanical parts";
    test.category = CalibrationCategory::DIMENSIONAL_ACCURACY;
    test.difficulty_level = "intermediate";
    test.estimated_time = std::chrono::minutes(50);
    
    test.model_dimensions = {50.0, 50.0, 10.0}; // Precision test part
    test.material_usage_grams = 20.0;
    test.requires_manual_measurement = true;
    test.supports_auto_analysis = false;
    test.generates_gcode_variations = false;
    
    test.expected_outcome = {
        .success_criteria = "All dimensions within ±0.1mm of target values",
        .measurement_points = {"External dimensions", "Internal dimensions", "Hole diameters", "Thread pitch"},
        .analysis_method = "measurement"
    };
    
    test.preparation_instructions = "Print calibration part with holes, threads, and precise dimensions.";
    test.execution_guide = "Use calipers and thread gauges to measure all marked features.";
    test.result_interpretation = "Adjust scaling factors or flow rates if dimensions are consistently off.";
    
    return test;
}

CalibrationTest CalibrationTestLibrary::create_ai_guided_optimization_test() {
    CalibrationTest test;
    test.id = "ai_guided_optimization";
    test.name = "AI-Guided Full Optimization";
    test.description = "Comprehensive AI-driven parameter optimization for maximum print quality";
    test.category = CalibrationCategory::AI_GUIDED_OPTIMIZATION;
    test.difficulty_level = "expert";
    test.estimated_time = std::chrono::minutes(120);
    
    test.model_dimensions = {80.0, 80.0, 30.0}; // Complex test geometry
    test.material_usage_grams = 35.0;
    test.requires_manual_measurement = false;
    test.supports_auto_analysis = true;
    test.generates_gcode_variations = true;
    test.ai_analysis_model = "full_optimization_ai";
    test.supports_real_time_monitoring = true;
    
    test.expected_outcome = {
        .success_criteria = "AI determines optimal parameters across all quality metrics",
        .measurement_points = {"Overall quality score", "Dimensional accuracy", "Surface finish", "Print reliability"},
        .analysis_method = "ai_analysis"
    };
    
    test.preparation_instructions = "AI will automatically generate test parameters and models.";
    test.execution_guide = "AI monitors print quality in real-time and adjusts parameters automatically.";
    test.result_interpretation = "AI provides optimized parameter set based on comprehensive analysis.";
    
    return test;
}

// Test model generators
geometry::Mesh CalibrationTestLibrary::generate_temperature_tower_model(const std::vector<int>& temperatures) {
    geometry::Mesh tower_mesh;
    
    // Generate tower with 7 levels, each 5mm high
    double level_height = 5.0;
    double base_size = 25.0;
    
    for (size_t i = 0; i < temperatures.size(); ++i) {
        double z_offset = i * level_height;
        
        // Create cube for this level
        auto level_cube = geometry::MeshGenerator::create_cube(
            {base_size, base_size, level_height},
            {0.0, 0.0, z_offset}
        );
        
        // Add temperature marking (embossed text)
        auto temp_text = geometry::MeshGenerator::create_text(
            std::to_string(temperatures[i]) + "C",
            {base_size * 0.6, 2.0, 1.0},
            {base_size * 0.2, base_size * 0.8, z_offset + level_height - 0.5}
        );
        
        // Union operations to combine meshes
        tower_mesh = geometry::MeshOperations::union_meshes(tower_mesh, level_cube);
        tower_mesh = geometry::MeshOperations::union_meshes(tower_mesh, temp_text);
    }
    
    return tower_mesh;
}

geometry::Mesh CalibrationTestLibrary::generate_flow_rate_test_model(const std::vector<double>& flow_rates) {
    geometry::Mesh test_mesh;
    
    double cube_size = 20.0;
    double spacing = 25.0;
    
    for (size_t i = 0; i < flow_rates.size(); ++i) {
        double x_offset = (i % 3) * spacing;
        double y_offset = (i / 3) * spacing;
        
        // Create hollow cube (single wall thickness test)
        auto outer_cube = geometry::MeshGenerator::create_cube(
            {cube_size, cube_size, cube_size},
            {x_offset, y_offset, 0.0}
        );
        
        auto inner_cube = geometry::MeshGenerator::create_cube(
            {cube_size - 2.0, cube_size - 2.0, cube_size},
            {x_offset + 1.0, y_offset + 1.0, -0.1}
        );
        
        auto hollow_cube = geometry::MeshOperations::subtract_meshes(outer_cube, inner_cube);
        
        // Add flow rate marking
        auto flow_text = geometry::MeshGenerator::create_text(
            std::to_string(static_cast<int>(flow_rates[i] * 100)) + "%",
            {cube_size * 0.8, 2.0, 1.0},
            {x_offset + cube_size * 0.1, y_offset + cube_size * 0.5, cube_size - 0.5}
        );
        
        test_mesh = geometry::MeshOperations::union_meshes(test_mesh, hollow_cube);
        test_mesh = geometry::MeshOperations::union_meshes(test_mesh, flow_text);
    }
    
    return test_mesh;
}

geometry::Mesh CalibrationTestLibrary::generate_retraction_test_model(const std::vector<double>& distances) {
    // Generate retraction tower with pillars and bridges to test stringing
    geometry::Mesh retraction_mesh;
    
    double pillar_diameter = 8.0;
    double pillar_height = 50.0;
    double pillar_spacing = 30.0;
    
    // Create 4 pillars arranged in a square
    for (int i = 0; i < 4; ++i) {
        double angle = i * M_PI / 2.0;
        double x = pillar_spacing * cos(angle);
        double y = pillar_spacing * sin(angle);
        
        auto pillar = geometry::MeshGenerator::create_cylinder(
            pillar_diameter / 2.0, pillar_height,
            {x, y, 0.0}
        );
        
        retraction_mesh = geometry::MeshOperations::union_meshes(retraction_mesh, pillar);
    }
    
    // Add bridges between pillars at different heights
    for (size_t level = 0; level < distances.size() && level < 10; ++level) {
        double z_height = 5.0 + level * 4.0;
        
        auto bridge = geometry::MeshGenerator::create_cube(
            {pillar_spacing * 1.4, 2.0, 0.6},
            {-pillar_spacing * 0.7, -1.0, z_height}
        );
        
        retraction_mesh = geometry::MeshOperations::union_meshes(retraction_mesh, bridge);
        
        // Add distance marking
        auto distance_text = geometry::MeshGenerator::create_text(
            std::to_string(distances[level]) + "mm",
            {15.0, 1.5, 0.4},
            {-7.5, pillar_spacing + 2.0, z_height + 0.1}
        );
        
        retraction_mesh = geometry::MeshOperations::union_meshes(retraction_mesh, distance_text);
    }
    
    return retraction_mesh;
}

geometry::Mesh CalibrationTestLibrary::generate_dimensional_test_model(const std::vector<double>& scales) {
    // Generate precision test part with various features
    geometry::Mesh precision_mesh;
    
    // Main body
    auto main_body = geometry::MeshGenerator::create_cube(
        {50.0, 50.0, 10.0},
        {0.0, 0.0, 0.0}
    );
    
    // Create holes of different sizes
    std::vector<double> hole_diameters = {3.0, 4.0, 5.0, 6.0, 8.0, 10.0};
    for (size_t i = 0; i < hole_diameters.size(); ++i) {
        double x = 8.0 + (i % 3) * 17.0;
        double y = 12.0 + (i / 3) * 26.0;
        
        auto hole = geometry::MeshGenerator::create_cylinder(
            hole_diameters[i] / 2.0, 12.0,
            {x, y, -1.0}
        );
        
        main_body = geometry::MeshOperations::subtract_meshes(main_body, hole);
        
        // Add diameter marking
        auto diameter_text = geometry::MeshGenerator::create_text(
            "Ø" + std::to_string(static_cast<int>(hole_diameters[i])),
            {6.0, 1.0, 0.3},
            {x - 3.0, y + hole_diameters[i] / 2.0 + 2.0, 9.5}
        );
        
        precision_mesh = geometry::MeshOperations::union_meshes(precision_mesh, diameter_text);
    }
    
    // Add measurement features (raised blocks of known dimensions)
    auto measurement_block = geometry::MeshGenerator::create_cube(
        {20.0, 10.0, 2.0},
        {15.0, 5.0, 10.0}
    );
    
    main_body = geometry::MeshOperations::union_meshes(main_body, measurement_block);
    precision_mesh = geometry::MeshOperations::union_meshes(precision_mesh, main_body);
    
    return precision_mesh;
}

void CalibrationTestLibrary::generate_temperature_tower_gcode(
    std::stringstream& gcode,
    const std::unordered_map<std::string, double>& parameter_values) const {
    
    if (auto temp_it = parameter_values.find("temperatures"); temp_it != parameter_values.end()) {
        // Temperature changes every 5mm
        gcode << "; Temperature tower with changes every 5mm\n";
        gcode << "M104 S" << static_cast<int>(temp_it->second) << " ; Set initial temperature\n";
        
        for (int layer = 1; layer <= 35; ++layer) {  // 7 levels × 5 layers each
            if (layer % 5 == 1 && layer > 1) {
                int new_temp = static_cast<int>(temp_it->second) - ((layer / 5) * 5);
                gcode << "M104 S" << new_temp << " ; Change temperature at layer " << layer << "\n";
            }
        }
    }
}

void CalibrationTestLibrary::generate_flow_rate_gcode(
    std::stringstream& gcode,
    const std::unordered_map<std::string, double>& parameter_values) const {
    
    if (auto flow_it = parameter_values.find("flow_rates"); flow_it != parameter_values.end()) {
        gcode << "; Flow rate test cubes\n";
        gcode << "M221 S" << static_cast<int>(flow_it->second * 100) << " ; Set flow rate percentage\n";
    }
}

void CalibrationTestLibrary::generate_retraction_gcode(
    std::stringstream& gcode,
    const std::unordered_map<std::string, double>& parameter_values) const {
    
    auto distance_it = parameter_values.find("retraction_distance");
    auto speed_it = parameter_values.find("retraction_speed");
    
    if (distance_it != parameter_values.end() && speed_it != parameter_values.end()) {
        gcode << "; Retraction calibration settings\n";
        gcode << "M207 S" << distance_it->second << " F" << (speed_it->second * 60) 
              << " ; Set retraction distance and speed\n";
    }
}

} // namespace calibration
} // namespace mako