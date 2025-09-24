/**
 * @file material_property_validation_tests.cpp
 * @brief Comprehensive material property validation tests for all supported materials
 *
 * This file implements thorough validation tests for all 3D printing materials supported by TurboSnail,
 * including PLA, ABS, PETG, TPU, Nylon, PC, ASA, PVA, HIPS, and composite materials.
 * Tests validate temperature ranges, speed constraints, mechanical properties, and compatibility.
 */

#include "parameter_validation_test_framework.hpp"
#include <gtest/gtest.h>
#include <cmath>
#include <algorithm>
#include <random>

using namespace turbo_snail::testing;

namespace {

/**
 * @brief Test fixture for material property validation
 */
class MaterialPropertyValidationTest : public ::testing::Test {
protected:
    void SetUp() override {
        validation_framework_ = std::make_unique<ParameterValidationFramework>();
        setup_test_materials();
        setup_test_printers();
    }

    void TearDown() override {
        validation_framework_.reset();
    }

    void setup_test_materials() {
        // PLA properties
        MaterialProperties pla;
        pla.name = "PLA";
        pla.type = "Thermoplastic";
        pla.min_temp = 180.0;
        pla.max_temp = 220.0;
        pla.glass_transition_temp = 60.0;
        pla.bed_temp_min = 20.0;
        pla.bed_temp_max = 60.0;
        pla.density = 1.24; // g/cm³
        pla.tensile_strength = 50.0; // MPa
        pla.flexural_strength = 80.0; // MPa
        pla.impact_strength = 3.0; // kJ/m²
        pla.thermal_expansion = 68e-6; // 1/K
        pla.thermal_conductivity = 0.13; // W/m·K
        pla.max_speed = 100.0; // mm/s
        pla.min_speed = 20.0; // mm/s
        pla.max_retraction_distance = 6.0; // mm
        pla.max_volumetric_flow = 15.0; // mm³/s
        pla.cooling_rate = 0.8; // relative cooling rate
        pla.shrinkage_rate = 0.3; // %
        validation_framework_->register_material(pla);

        // ABS properties
        MaterialProperties abs;
        abs.name = "ABS";
        abs.type = "Thermoplastic";
        abs.min_temp = 220.0;
        abs.max_temp = 260.0;
        abs.glass_transition_temp = 105.0;
        abs.bed_temp_min = 80.0;
        abs.bed_temp_max = 110.0;
        abs.density = 1.04; // g/cm³
        abs.tensile_strength = 40.0; // MPa
        abs.flexural_strength = 65.0; // MPa
        abs.impact_strength = 5.0; // kJ/m²
        abs.thermal_expansion = 95e-6; // 1/K
        abs.thermal_conductivity = 0.17; // W/m·K
        abs.max_speed = 80.0; // mm/s
        abs.min_speed = 25.0; // mm/s
        abs.max_retraction_distance = 5.0; // mm
        abs.max_volumetric_flow = 12.0; // mm³/s
        abs.cooling_rate = 0.3; // relative cooling rate
        abs.shrinkage_rate = 0.8; // %
        validation_framework_->register_material(abs);

        // PETG properties
        MaterialProperties petg;
        petg.name = "PETG";
        petg.type = "Thermoplastic";
        petg.min_temp = 220.0;
        petg.max_temp = 250.0;
        petg.glass_transition_temp = 88.0;
        petg.bed_temp_min = 70.0;
        petg.bed_temp_max = 90.0;
        petg.density = 1.27; // g/cm³
        petg.tensile_strength = 50.0; // MPa
        petg.flexural_strength = 85.0; // MPa
        petg.impact_strength = 4.0; // kJ/m²
        petg.thermal_expansion = 70e-6; // 1/K
        petg.thermal_conductivity = 0.15; // W/m·K
        petg.max_speed = 90.0; // mm/s
        petg.min_speed = 20.0; // mm/s
        petg.max_retraction_distance = 6.0; // mm
        petg.max_volumetric_flow = 14.0; // mm³/s
        petg.cooling_rate = 0.5; // relative cooling rate
        petg.shrinkage_rate = 0.5; // %
        validation_framework_->register_material(petg);

        // TPU properties
        MaterialProperties tpu;
        tpu.name = "TPU";
        tpu.type = "Elastomer";
        tpu.min_temp = 210.0;
        tpu.max_temp = 240.0;
        tpu.glass_transition_temp = -50.0;
        tpu.bed_temp_min = 30.0;
        tpu.bed_temp_max = 60.0;
        tpu.density = 1.20; // g/cm³
        tpu.tensile_strength = 35.0; // MPa
        tpu.flexural_strength = 15.0; // MPa
        tpu.impact_strength = 50.0; // kJ/m²
        tpu.thermal_expansion = 150e-6; // 1/K
        tpu.thermal_conductivity = 0.25; // W/m·K
        tpu.max_speed = 30.0; // mm/s
        tpu.min_speed = 10.0; // mm/s
        tpu.max_retraction_distance = 2.0; // mm (flexible, less retraction)
        tpu.max_volumetric_flow = 8.0; // mm³/s
        tpu.cooling_rate = 0.2; // relative cooling rate
        tpu.shrinkage_rate = 1.2; // %
        validation_framework_->register_material(tpu);

        // Nylon properties
        MaterialProperties nylon;
        nylon.name = "Nylon";
        nylon.type = "Polyamide";
        nylon.min_temp = 240.0;
        nylon.max_temp = 280.0;
        nylon.glass_transition_temp = 70.0;
        nylon.bed_temp_min = 70.0;
        nylon.bed_temp_max = 100.0;
        nylon.density = 1.08; // g/cm³
        nylon.tensile_strength = 70.0; // MPa
        nylon.flexural_strength = 100.0; // MPa
        nylon.impact_strength = 6.0; // kJ/m²
        nylon.thermal_expansion = 80e-6; // 1/K
        nylon.thermal_conductivity = 0.25; // W/m·K
        nylon.max_speed = 60.0; // mm/s
        nylon.min_speed = 20.0; // mm/s
        nylon.max_retraction_distance = 4.0; // mm
        nylon.max_volumetric_flow = 10.0; // mm³/s
        nylon.cooling_rate = 0.4; // relative cooling rate
        nylon.shrinkage_rate = 1.5; // %
        validation_framework_->register_material(nylon);

        // PC (Polycarbonate) properties
        MaterialProperties pc;
        pc.name = "PC";
        pc.type = "Engineering Plastic";
        pc.min_temp = 260.0;
        pc.max_temp = 310.0;
        pc.glass_transition_temp = 147.0;
        pc.bed_temp_min = 90.0;
        pc.bed_temp_max = 120.0;
        pc.density = 1.20; // g/cm³
        pc.tensile_strength = 65.0; // MPa
        pc.flexural_strength = 95.0; // MPa
        pc.impact_strength = 8.0; // kJ/m²
        pc.thermal_expansion = 68e-6; // 1/K
        pc.thermal_conductivity = 0.20; // W/m·K
        pc.max_speed = 40.0; // mm/s
        pc.min_speed = 15.0; // mm/s
        pc.max_retraction_distance = 3.0; // mm
        pc.max_volumetric_flow = 8.0; // mm³/s
        pc.cooling_rate = 0.1; // relative cooling rate
        pc.shrinkage_rate = 0.7; // %
        validation_framework_->register_material(pc);

        // ASA properties
        MaterialProperties asa;
        asa.name = "ASA";
        asa.type = "Engineering Plastic";
        asa.min_temp = 230.0;
        asa.max_temp = 260.0;
        asa.glass_transition_temp = 110.0;
        asa.bed_temp_min = 90.0;
        asa.bed_temp_max = 110.0;
        asa.density = 1.07; // g/cm³
        asa.tensile_strength = 40.0; // MPa
        asa.flexural_strength = 65.0; // MPa
        asa.impact_strength = 6.0; // kJ/m²
        asa.thermal_expansion = 90e-6; // 1/K
        asa.thermal_conductivity = 0.16; // W/m·K
        asa.max_speed = 70.0; // mm/s
        asa.min_speed = 25.0; // mm/s
        asa.max_retraction_distance = 5.0; // mm
        asa.max_volumetric_flow = 12.0; // mm³/s
        asa.cooling_rate = 0.3; // relative cooling rate
        asa.shrinkage_rate = 0.7; // %
        validation_framework_->register_material(asa);

        // PVA (Support material) properties
        MaterialProperties pva;
        pva.name = "PVA";
        pva.type = "Water Soluble";
        pva.min_temp = 180.0;
        pva.max_temp = 220.0;
        pva.glass_transition_temp = 60.0;
        pva.bed_temp_min = 40.0;
        pva.bed_temp_max = 60.0;
        pva.density = 1.23; // g/cm³
        pva.tensile_strength = 25.0; // MPa
        pva.flexural_strength = 40.0; // MPa
        pva.impact_strength = 2.0; // kJ/m²
        pva.thermal_expansion = 100e-6; // 1/K
        pva.thermal_conductivity = 0.12; // W/m·K
        pva.max_speed = 40.0; // mm/s
        pva.min_speed = 15.0; // mm/s
        pva.max_retraction_distance = 3.0; // mm
        pva.max_volumetric_flow = 8.0; // mm³/s
        pva.cooling_rate = 0.6; // relative cooling rate
        pva.shrinkage_rate = 0.5; // %
        validation_framework_->register_material(pva);

        // HIPS (Support material) properties
        MaterialProperties hips;
        hips.name = "HIPS";
        hips.type = "Petroleum Soluble";
        hips.min_temp = 220.0;
        hips.max_temp = 250.0;
        hips.glass_transition_temp = 100.0;
        hips.bed_temp_min = 90.0;
        hips.bed_temp_max = 110.0;
        hips.density = 1.04; // g/cm³
        hips.tensile_strength = 30.0; // MPa
        hips.flexural_strength = 50.0; // MPa
        hips.impact_strength = 4.0; // kJ/m²
        hips.thermal_expansion = 90e-6; // 1/K
        hips.thermal_conductivity = 0.14; // W/m·K
        hips.max_speed = 60.0; // mm/s
        hips.min_speed = 20.0; // mm/s
        hips.max_retraction_distance = 4.0; // mm
        hips.max_volumetric_flow = 10.0; // mm³/s
        hips.cooling_rate = 0.4; // relative cooling rate
        hips.shrinkage_rate = 0.6; // %
        validation_framework_->register_material(hips);

        // Carbon Fiber Reinforced PLA properties
        MaterialProperties cf_pla;
        cf_pla.name = "Carbon Fiber PLA";
        cf_pla.type = "Composite";
        cf_pla.min_temp = 200.0;
        cf_pla.max_temp = 240.0;
        cf_pla.glass_transition_temp = 65.0;
        cf_pla.bed_temp_min = 40.0;
        cf_pla.bed_temp_max = 70.0;
        cf_pla.density = 1.30; // g/cm³
        cf_pla.tensile_strength = 80.0; // MPa
        cf_pla.flexural_strength = 120.0; // MPa
        cf_pla.impact_strength = 4.0; // kJ/m²
        cf_pla.thermal_expansion = 30e-6; // 1/K
        cf_pla.thermal_conductivity = 0.35; // W/m·K
        cf_pla.max_speed = 50.0; // mm/s
        cf_pla.min_speed = 15.0; // mm/s
        cf_pla.max_retraction_distance = 1.0; // mm (abrasive, less retraction)
        cf_pla.max_volumetric_flow = 10.0; // mm³/s
        cf_pla.cooling_rate = 0.7; // relative cooling rate
        cf_pla.shrinkage_rate = 0.2; // %
        validation_framework_->register_material(cf_pla);
    }

    void setup_test_printers() {
        // Bambu A1 mini capabilities
        PrinterCapabilities bambu_a1;
        bambu_a1.name = "Bambu A1 mini";
        bambu_a1.max_nozzle_temp = 300.0;
        bambu_a1.max_bed_temp = 100.0;
        bambu_a1.max_print_speed = 500.0;
        bambu_a1.max_acceleration = 20000.0;
        bambu_a1.max_jerk = 8.0;
        bambu_a1.max_volumetric_flow = 25.0;
        bambu_a1.min_layer_height = 0.05;
        bambu_a1.max_layer_height = 0.40;
        bambu_a1.build_volume_x = 180.0;
        bambu_a1.build_volume_y = 180.0;
        bambu_a1.build_volume_z = 180.0;
        bambu_a1.supported_nozzle_diameters = {0.2, 0.4, 0.6, 0.8};
        bambu_a1.support_multi_material = true;
        bambu_a1.support_direct_drive = true;
        bambu_a1.support_bowden_tube = false;
        bambu_a1.support_ibeam = false;
        bambu_a1.support_pressure_advance = true;
        validation_framework_->register_printer(bambu_a1);

        // Ender 3 capabilities
        PrinterCapabilities ender_3;
        ender_3.name = "Ender 3";
        ender_3.max_nozzle_temp = 260.0;
        ender_3.max_bed_temp = 110.0;
        ender_3.max_print_speed = 180.0;
        ender_3.max_acceleration = 1500.0;
        ender_3.max_jerk = 10.0;
        ender_3.max_volumetric_flow = 15.0;
        ender_3.min_layer_height = 0.1;
        ender_3.max_layer_height = 0.4;
        ender_3.build_volume_x = 220.0;
        ender_3.build_volume_y = 220.0;
        ender_3.build_volume_z = 250.0;
        ender_3.supported_nozzle_diameters = {0.2, 0.4, 0.6, 0.8};
        ender_3.support_multi_material = false;
        ender_3.support_direct_drive = false;
        ender_3.support_bowden_tube = true;
        ender_3.support_ibeam = false;
        ender_3.support_pressure_advance = false;
        validation_framework_->register_printer(ender_3);

        // Prusa i3 MK4 capabilities
        PrinterCapabilities prusa_mk4;
        prusa_mk4.name = "Prusa i3 MK4";
        prusa_mk4.max_nozzle_temp = 300.0;
        prusa_mk4.max_bed_temp = 120.0;
        prusa_mk4.max_print_speed = 250.0;
        prusa_mk4.max_acceleration = 5000.0;
        prusa_mk4.max_jerk = 12.0;
        prusa_mk4.max_volumetric_flow = 20.0;
        prusa_mk4.min_layer_height = 0.05;
        prusa_mk4.max_layer_height = 0.35;
        prusa_mk4.build_volume_x = 250.0;
        prusa_mk4.build_volume_y = 210.0;
        prusa_mk4.build_volume_z = 210.0;
        prusa_mk4.supported_nozzle_diameters = {0.25, 0.4, 0.6, 0.8};
        prusa_mk4.support_multi_material = true;
        prusa_mk4.support_direct_drive = true;
        prusa_mk4.support_bowden_tube = false;
        prusa_mk4.support_ibeam = true;
        prusa_mk4.support_pressure_advance = true;
        validation_framework_->register_printer(prusa_mk4);
    }

    std::unique_ptr<ParameterValidationFramework> validation_framework_;
};

// Basic material property validation tests
TURBOSNAIL_MATERIAL_COMPATIBILITY_TEST(MaterialTemperatureRangesValid) {
    auto materials = validation_framework_->get_available_materials();

    for (const auto& material_name : materials) {
        auto props = validation_framework_->get_material_properties(material_name);

        // Validate temperature ranges
        EXPECT_GT(props.max_temp, props.min_temp)
            << "Material " << material_name << " max temp should be greater than min temp";
        EXPECT_GT(props.min_temp, 0.0)
            << "Material " << material_name << " min temp should be positive";
        EXPECT_LT(props.max_temp, 400.0)
            << "Material " << material_name << " max temp should be reasonable";

        // Validate bed temperature ranges
        EXPECT_GE(props.bed_temp_max, props.bed_temp_min)
            << "Material " << material_name << " bed temp range should be valid";
        EXPECT_GT(props.bed_temp_min, 0.0)
            << "Material " << material_name << " min bed temp should be positive";
        EXPECT_LE(props.bed_temp_max, 150.0)
            << "Material " << material_name << " max bed temp should be reasonable";
    }
}

TURBOSNAIL_MATERIAL_COMPATIBILITY_TEST(MaterialSpeedConstraintsValid) {
    auto materials = validation_framework_->get_available_materials();

    for (const auto& material_name : materials) {
        auto props = validation_framework_->get_material_properties(material_name);

        // Validate speed ranges
        EXPECT_GT(props.max_speed, props.min_speed)
            << "Material " << material_name << " max speed should be greater than min speed";
        EXPECT_GT(props.min_speed, 0.0)
            << "Material " << material_name << " min speed should be positive";
        EXPECT_LE(props.max_speed, 500.0)
            << "Material " << material_name << " max speed should be reasonable";
    }
}

TURBOSNAIL_MATERIAL_COMPATIBILITY_TEST(MaterialMechanicalPropertiesValid) {
    auto materials = validation_framework_->get_available_materials();

    for (const auto& material_name : materials) {
        auto props = validation_framework_->get_material_properties(material_name);

        // Validate mechanical properties
        EXPECT_GT(props.density, 0.5)
            << "Material " << material_name << " density should be reasonable";
        EXPECT_LT(props.density, 2.0)
            << "Material " << material_name << " density should be reasonable";

        EXPECT_GT(props.tensile_strength, 10.0)
            << "Material " << material_name << " tensile strength should be reasonable";
        EXPECT_LT(props.tensile_strength, 200.0)
            << "Material " << material_name << " tensile strength should be reasonable";

        EXPECT_GT(props.thermal_conductivity, 0.05)
            << "Material " << material_name << " thermal conductivity should be reasonable";
        EXPECT_LT(props.thermal_conductivity, 1.0)
            << "Material " << material_name << " thermal conductivity should be reasonable";
    }
}

// Material-printer compatibility tests
TURBOSNAIL_MATERIAL_COMPATIBILITY_TEST(MaterialPrinterCompatibility) {
    auto materials = validation_framework_->get_available_materials();
    auto printers = validation_framework_->get_available_printers();

    for (const auto& material_name : materials) {
        for (const auto& printer_name : printers) {
            auto material = validation_framework_->get_material_properties(material_name);
            auto printer = validation_framework_->get_printer_capabilities(printer_name);

            // Check temperature compatibility
            bool temp_compatible = material.max_temp <= printer.max_nozzle_temp;

            // Special cases where compatibility should be known
            if (material_name == "PC" && printer_name == "Ender 3") {
                EXPECT_FALSE(temp_compatible)
                    << "PC should not be compatible with Ender 3 due to temperature limitations";
            }

            if (material_name == "PLA" && printer_name == "Bambu A1 mini") {
                EXPECT_TRUE(temp_compatible)
                    << "PLA should be compatible with Bambu A1 mini";
            }

            // Check volumetric flow compatibility
            bool flow_compatible = material.max_volumetric_flow <= printer.max_volumetric_flow;

            if (flow_compatible) {
                EXPECT_TRUE(validation_framework_->check_material_printer_compatibility(material_name, printer_name))
                    << "Material " << material_name << " should be compatible with printer " << printer_name;
            }
        }
    }
}

// Parameter validation tests for each material
TURBOSNAIL_MATERIAL_COMPATIBILITY_TEST(PLAParameterValidation) {
    config::PrintConfig config;
    config.set("nozzle_temperature", 200.0);
    config.set("bed_temperature", 60.0);
    config.set("print_speed", 60.0);
    config.set("layer_height", 0.2);
    config.set("nozzle_diameter", 0.4);

    auto results = validation_framework_->validate_config(config, "PLA", "Bambu A1 mini");

    // Check that all parameters are valid
    for (const auto& result : results) {
        EXPECT_TRUE(result.is_valid)
            << "PLA parameter " << result.parameter_name << " should be valid: " << result.error_message;
    }
}

TURBOSNAIL_MATERIAL_COMPATIBILITY_TEST(ABSParameterValidation) {
    config::PrintConfig config;
    config.set("nozzle_temperature", 240.0);
    config.set("bed_temperature", 100.0);
    config.set("print_speed", 50.0);
    config.set("layer_height", 0.2);
    config.set("nozzle_diameter", 0.4);

    auto results = validation_framework_->validate_config(config, "ABS", "Prusa i3 MK4");

    // Check that all parameters are valid
    for (const auto& result : results) {
        EXPECT_TRUE(result.is_valid)
            << "ABS parameter " << result.parameter_name << " should be valid: " << result.error_message;
    }
}

TURBOSNAIL_MATERIAL_COMPATIBILITY_TEST(TPUParameterValidation) {
    config::PrintConfig config;
    config.set("nozzle_temperature", 220.0);
    config.set("bed_temperature", 50.0);
    config.set("print_speed", 25.0);
    config.set("layer_height", 0.2);
    config.set("nozzle_diameter", 0.4);
    config.set("retraction_distance", 1.5);

    auto results = validation_framework_->validate_config(config, "TPU", "Bambu A1 mini");

    // Check that all parameters are valid
    for (const auto& result : results) {
        EXPECT_TRUE(result.is_valid)
            << "TPU parameter " << result.parameter_name << " should be valid: " << result.error_message;
    }
}

TURBOSNAIL_MATERIAL_COMPATIBILITY_TEST(PCParameterValidation) {
    config::PrintConfig config;
    config.set("nozzle_temperature", 290.0);
    config.set("bed_temperature", 110.0);
    config.set("print_speed", 30.0);
    config.set("layer_height", 0.2);
    config.set("nozzle_diameter", 0.4);

    auto results = validation_framework_->validate_config(config, "PC", "Prusa i3 MK4");

    // Check that all parameters are valid
    for (const auto& result : results) {
        EXPECT_TRUE(result.is_valid)
            << "PC parameter " << result.parameter_name << " should be valid: " << result.error_message;
    }
}

// Physics constraint validation tests
TURBOSNAIL_MATERIAL_COMPATIBILITY_TEST(MaterialVolumetricFlowConstraints) {
    config::PrintConfig config;
    config.set("nozzle_diameter", 0.4);
    config.set("layer_height", 0.2);
    config.set("print_speed", 60.0);

    auto materials = validation_framework_->get_available_materials();

    for (const auto& material_name : materials) {
        auto constraint_result = validation_framework_->validate_physics_constraint(
            "volumetric_flow", config, material_name);

        EXPECT_TRUE(constraint_result.is_satisfied)
            << "Volumetric flow constraint should be satisfied for " << material_name
            << ": " << constraint_result.description;
    }
}

TURBOSNAIL_MATERIAL_COMPATIBILITY_TEST(MaterialCoolingConstraints) {
    config::PrintConfig config;
    config.set("layer_height", 0.3);
    config.set("print_speed", 100.0);
    config.set("extrusion_width", 0.4);

    auto materials = validation_framework_->get_available_materials();

    for (const auto& material_name : materials) {
        auto constraint_result = validation_framework_->validate_physics_constraint(
            "cooling_time", config, material_name);

        // Some materials may need cooling optimization
        if (!constraint_result.is_satisfied) {
            EXPECT_FALSE(constraint_result.recommendation.empty())
                << "Cooling constraint violation for " << material_name
                << " should have recommendation: " << constraint_result.description;
        }
    }
}

TURBOSNAIL_MATERIAL_COMPATIBILITY_TEST(MaterialSafetyConstraints) {
    config::PrintConfig config;
    config.set("nozzle_temperature", 300.0);
    config.set("bed_temperature", 120.0);
    config.set("print_speed", 200.0);
    config.set("layer_height", 0.05);

    auto materials = validation_framework_->get_available_materials();

    for (const auto& material_name : materials) {
        auto warnings = validation_framework_->get_safety_warnings(config);

        // Check if there are any safety warnings
        if (!warnings.empty()) {
            for (const auto& warning : warnings) {
                EXPECT_FALSE(warning.empty())
                    << "Safety warning for " << material_name << " should not be empty";
            }
        }
    }
}

// Material optimization tests
TURBOSNAIL_MATERIAL_COMPATIBILITY_TEST(MaterialQualityOptimization) {
    config::PrintConfig base_config;
    base_config.set("nozzle_temperature", 200.0);
    base_config.set("bed_temperature", 60.0);
    base_config.set("print_speed", 80.0);
    base_config.set("layer_height", 0.2);
    base_config.set("nozzle_diameter", 0.4);

    auto materials = validation_framework_->get_available_materials();

    for (const auto& material_name : materials) {
        auto quality_config = validation_framework_->optimize_for_quality(base_config, material_name);

        // Verify optimization occurred
        auto quality_speed = quality_config.get_opt<double>("print_speed").value_or(0);
        auto base_speed = base_config.get_opt<double>("print_speed").value_or(0);

        EXPECT_LE(quality_speed, base_speed)
            << "Quality optimization for " << material_name << " should reduce speed";
    }
}

TURBOSNAIL_MATERIAL_COMPATIBILITY_TEST(MaterialSpeedOptimization) {
    config::PrintConfig base_config;
    base_config.set("nozzle_temperature", 200.0);
    base_config.set("bed_temperature", 60.0);
    base_config.set("print_speed", 50.0);
    base_config.set("layer_height", 0.2);
    base_config.set("nozzle_diameter", 0.4);

    auto materials = validation_framework_->get_available_materials();

    for (const auto& material_name : materials) {
        auto speed_config = validation_framework_->optimize_for_speed(base_config, material_name);

        // Verify optimization occurred
        auto speed_speed = speed_config.get_opt<double>("print_speed").value_or(0);
        auto base_speed = base_config.get_opt<double>("print_speed").value_or(0);

        EXPECT_GE(speed_speed, base_speed)
            << "Speed optimization for " << material_name << " should increase speed";
    }
}

TURBOSNAIL_MATERIAL_COMPATIBILITY_TEST(MaterialStrengthOptimization) {
    config::PrintConfig base_config;
    base_config.set("nozzle_temperature", 200.0);
    base_config.set("bed_temperature", 60.0);
    base_config.set("print_speed", 60.0);
    base_config.set("layer_height", 0.3);
    base_config.set("nozzle_diameter", 0.4);

    auto materials = validation_framework_->get_available_materials();

    for (const auto& material_name : materials) {
        auto strength_config = validation_framework_->optimize_for_strength(base_config, material_name);

        // Verify optimization occurred
        auto strength_layer_height = strength_config.get_opt<double>("layer_height").value_or(0);
        auto base_layer_height = base_config.get_opt<double>("layer_height").value_or(0);

        EXPECT_LE(strength_layer_height, base_layer_height)
            << "Strength optimization for " << material_name << " should reduce layer height";
    }
}

// Specialized material tests
TURBOSNAIL_MATERIAL_COMPATIBILITY_TEST(FlexibleMaterialHandling) {
    // Test flexible materials (TPU)
    config::PrintConfig config;
    config.set("nozzle_temperature", 220.0);
    config.set("bed_temperature", 50.0);
    config.set("print_speed", 20.0);
    config.set("retraction_distance", 1.0);
    config.set("retraction_speed", 20.0);

    auto results = validation_framework_->validate_config(config, "TPU", "Bambu A1 mini");

    // Check that retraction distance is appropriate for flexible materials
    bool retraction_valid = false;
    for (const auto& result : results) {
        if (result.parameter_name == "retraction_distance") {
            retraction_valid = result.is_valid;
            break;
        }
    }

    EXPECT_TRUE(retraction_valid)
        << "TPU retraction distance should be validated for flexible material handling";
}

TURBOSNAIL_MATERIAL_COMPATIBILITY_TEST(HighTemperatureMaterialHandling) {
    // Test high temperature materials (PC, Nylon)
    config::PrintConfig config;
    config.set("nozzle_temperature", 280.0);
    config.set("bed_temperature", 110.0);
    config.set("print_speed", 30.0);
    config.set("layer_height", 0.2);
    config.set("cooling", 0);

    auto results = validation_framework_->validate_config(config, "PC", "Prusa i3 MK4");

    // Check that high temperature settings are valid
    bool temp_valid = false;
    for (const auto& result : results) {
        if (result.parameter_name == "nozzle_temperature") {
            temp_valid = result.is_valid;
            break;
        }
    }

    EXPECT_TRUE(temp_valid)
        << "PC nozzle temperature should be validated for high temperature material";
}

TURBOSNAIL_MATERIAL_COMPATIBILITY_TEST(CompositeMaterialHandling) {
    // Test composite materials (Carbon Fiber PLA)
    config::PrintConfig config;
    config.set("nozzle_temperature", 220.0);
    config.set("bed_temperature", 60.0);
    config.set("print_speed", 40.0);
    config.set("retraction_distance", 0.8);
    config.set("nozzle_diameter", 0.6); // Hardened nozzle

    auto results = validation_framework_->validate_config(config, "Carbon Fiber PLA", "Prusa i3 MK4");

    // Check that retraction distance is appropriate for abrasive materials
    bool retraction_valid = false;
    for (const auto& result : results) {
        if (result.parameter_name == "retraction_distance") {
            retraction_valid = result.is_valid;
            break;
        }
    }

    EXPECT_TRUE(retraction_valid)
        << "Carbon Fiber PLA retraction distance should be validated for abrasive material";
}

} // anonymous namespace