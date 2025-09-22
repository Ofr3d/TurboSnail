/**
 * @file test_filaments.cpp
 * @brief Unit tests for filament management
 */

#include <gtest/gtest.h>
#include "test_helpers.hpp"
#include "input/filaments.hpp"

using namespace turbo_snail::testing;

class FilamentsTest : public ::testing::Test {
protected:
    void SetUp() override {
        temp_dir_ = std::make_unique<TemporaryDirectory>("filaments_test");
        manager_ = std::make_unique<input::FilamentManager>();
    }

    void TearDown() override {
        manager_.reset();
        temp_dir_.reset();
    }

    std::unique_ptr<TemporaryDirectory> temp_dir_;
    std::unique_ptr<input::FilamentManager> manager_;
};

// Test FilamentManager initialization
TURBOSNAIL_TEST_F(FilamentsTest, FilamentManager_Initialization) {
    EXPECT_TRUE(manager_->is_initialized());
    EXPECT_EQ(manager_->get_filament_count(), 0);
    EXPECT_TRUE(manager_->get_all_filaments().empty());
}

// Test Filament type creation
TURBOSNAIL_TEST_F(FilamentsTest, Filament_Creation) {
    input::Filament filament;

    // Test basic filament properties
    filament.name = "PLA";
    filament.type = input::FilamentType::PLA;
    filament.diameter = 1.75; // mm
    filament.density = 1.24; // g/cm³
    filament.color = input::Color{255, 128, 64, 255};

    EXPECT_EQ(filament.name, "PLA");
    EXPECT_EQ(filament.type, input::FilamentType::PLA);
    EXPECT_NEAR(filament.diameter, 1.75, 1e-6);
    EXPECT_NEAR(filament.density, 1.24, 1e-6);
    EXPECT_EQ(filament.color.r, 255);
    EXPECT_EQ(filament.color.g, 128);
    EXPECT_EQ(filament.color.b, 64);
    EXPECT_EQ(filament.color.a, 255);

    // Test filament validation
    EXPECT_TRUE(filament.is_valid());

    // Test invalid filament
    input::Filament invalid;
    invalid.name = "";
    EXPECT_FALSE(invalid.is_valid());
}

// Test Temperature ranges
TURBOSNAIL_TEST_F(FilamentsTest, Filament_TemperatureRanges) {
    input::Filament filament;

    // Test temperature range settings
    filament.nozzle_temperature_range = {180.0, 220.0};
    filament.bed_temperature_range = {50.0, 70.0};
    filament.chamber_temperature_range = {20.0, 40.0};

    EXPECT_EQ(filament.nozzle_temperature_range.min, 180.0);
    EXPECT_EQ(filament.nozzle_temperature_range.max, 220.0);
    EXPECT_EQ(filament.bed_temperature_range.min, 50.0);
    EXPECT_EQ(filament.bed_temperature_range.max, 70.0);
    EXPECT_EQ(filament.chamber_temperature_range.min, 20.0);
    EXPECT_EQ(filament.chamber_temperature_range.max, 40.0);

    // Test temperature validation
    EXPECT_TRUE(filament.validate_temperature_range(filament.nozzle_temperature_range));

    // Test invalid temperature range
    input::TemperatureRange invalid_range{220.0, 180.0}; // min > max
    EXPECT_FALSE(filament.validate_temperature_range(invalid_range));
}

// Test Flow and speed settings
TURBOSNAIL_TEST_F(FilamentsTest, Filament_FlowAndSpeed) {
    input::Filament filament;

    // Test flow settings
    filament.flow_rate = 1.0;
    filament.retraction_speed = 40.0; // mm/s
    filament.retraction_distance = 0.8; // mm
    filament.extrusion_multiplier = 1.0;

    EXPECT_NEAR(filament.flow_rate, 1.0, 1e-6);
    EXPECT_NEAR(filament.retraction_speed, 40.0, 1e-6);
    EXPECT_NEAR(filament.retraction_distance, 0.8, 1e-6);
    EXPECT_NEAR(filament.extrusion_multiplier, 1.0, 1e-6);

    // Test speed settings
    filament.print_speed_range = {30.0, 80.0}; // mm/s
    filament.travel_speed = 150.0; // mm/s
    filament.first_layer_speed = 20.0; // mm/s

    EXPECT_EQ(filament.print_speed_range.min, 30.0);
    EXPECT_EQ(filament.print_speed_range.max, 80.0);
    EXPECT_NEAR(filament.travel_speed, 150.0, 1e-6);
    EXPECT_NEAR(filament.first_layer_speed, 20.0, 1e-6);
}

// Test Cooling settings
TURBOSNAIL_TEST_F(FilamentsTest, Filament_Cooling) {
    input::Filament filament;

    // Test cooling settings
    filament.cooling_enabled = true;
    filament.min_fan_speed = 20; // %
    filament.max_fan_speed = 100; // %
    filament.fan_speed_at_time = {{0.0, 0.0}, {30.0, 100.0}}; // Fan speed curve
    filament.min_print_speed = 15.0; // mm/s

    EXPECT_TRUE(filament.cooling_enabled);
    EXPECT_EQ(filament.min_fan_speed, 20);
    EXPECT_EQ(filament.max_fan_speed, 100);
    EXPECT_EQ(filament.fan_speed_at_time.size(), 2);
    EXPECT_NEAR(filament.min_print_speed, 15.0, 1e-6);

    // Test fan speed curve
    EXPECT_EQ(filament.fan_speed_at_time[0].first, 0.0); // time
    EXPECT_EQ(filament.fan_speed_at_time[0].second, 0.0); // speed %
    EXPECT_EQ(filament.fan_speed_at_time[1].first, 30.0); // time
    EXPECT_EQ(filament.fan_speed_at_time[1].second, 100.0); // speed %
}

// Test Mechanical properties
TURBOSNAIL_TEST_F(FilamentsTest, Filament_MechanicalProperties) {
    input::Filament filament;

    // Test mechanical properties
    filament.tensile_strength = 60.0; // MPa
    filament.elastic_modulus = 3500.0; // MPa
    filament.impact_strength = 5.0; // kJ/m²
    filament.flexural_strength = 90.0; // MPa
    filament.hdt = 60.0; // °C

    EXPECT_NEAR(filament.tensile_strength, 60.0, 1e-6);
    EXPECT_NEAR(filament.elastic_modulus, 3500.0, 1e-6);
    EXPECT_NEAR(filament.impact_strength, 5.0, 1e-6);
    EXPECT_NEAR(filament.flexural_strength, 90.0, 1e-6);
    EXPECT_NEAR(filament.hdt, 60.0, 1e-6);
}

// Test Filament manager operations
TURBOSNAIL_TEST_F(FilamentsTest, FilamentManager_AddRemove) {
    input::Filament pla;
    pla.name = "PLA";
    pla.type = input::FilamentType::PLA;
    pla.diameter = 1.75;
    pla.density = 1.24;

    // Add filament
    EXPECT_TRUE(manager_->add_filament(pla));
    EXPECT_EQ(manager_->get_filament_count(), 1);

    // Get filament
    auto retrieved = manager_->get_filament("PLA");
    EXPECT_TRUE(retrieved.has_value());
    EXPECT_EQ(retrieved->name, "PLA");

    // Check if filament exists
    EXPECT_TRUE(manager_->has_filament("PLA"));
    EXPECT_FALSE(manager_->has_filament("ABS"));

    // Remove filament
    EXPECT_TRUE(manager_->remove_filament("PLA"));
    EXPECT_EQ(manager_->get_filament_count(), 0);
    EXPECT_FALSE(manager_->has_filament("PLA"));
}

// Test Multiple filaments
TURBOSNAIL_TEST_F(FilamentsTest, FilamentManager_MultipleFilaments) {
    input::Filament pla;
    pla.name = "PLA";
    pla.type = input::FilamentType::PLA;
    pla.diameter = 1.75;
    pla.density = 1.24;

    input::Filament abs;
    abs.name = "ABS";
    abs.type = input::FilamentType::ABS;
    abs.diameter = 1.75;
    abs.density = 1.04;

    input::Filament petg;
    petg.name = "PETG";
    petg.type = input::FilamentType::PETG;
    petg.diameter = 1.75;
    petg.density = 1.27;

    // Add multiple filaments
    EXPECT_TRUE(manager_->add_filament(pla));
    EXPECT_TRUE(manager_->add_filament(abs));
    EXPECT_TRUE(manager_->add_filament(petg));

    EXPECT_EQ(manager_->get_filament_count(), 3);

    // Get all filaments
    auto all_filaments = manager_->get_all_filaments();
    EXPECT_EQ(all_filaments.size(), 3);

    // Check that all filaments are present
    EXPECT_TRUE(manager_->has_filament("PLA"));
    EXPECT_TRUE(manager_->has_filament("ABS"));
    EXPECT_TRUE(manager_->has_filament("PETG"));

    // Get filament names
    auto names = manager_->get_filament_names();
    EXPECT_EQ(names.size(), 3);
    EXPECT_TRUE(std::find(names.begin(), names.end(), "PLA") != names.end());
    EXPECT_TRUE(std::find(names.begin(), names.end(), "ABS") != names.end());
    EXPECT_TRUE(std::find(names.begin(), names.end(), "PETG") != names.end());
}

// Test Filament by type
TURBOSNAIL_TEST_F(FilamentsTest, FilamentManager_GetByType) {
    input::Filament pla1;
    pla1.name = "PLA Basic";
    pla1.type = input::FilamentType::PLA;
    pla1.diameter = 1.75;

    input::Filament pla2;
    pla2.name = "PLA Tough";
    pla2.type = input::FilamentType::PLA;
    pla2.diameter = 1.75;

    input::Filament abs;
    abs.name = "ABS";
    abs.type = input::FilamentType::ABS;
    abs.diameter = 1.75;

    EXPECT_TRUE(manager_->add_filament(pla1));
    EXPECT_TRUE(manager_->add_filament(pla2));
    EXPECT_TRUE(manager_->add_filament(abs));

    // Get filaments by type
    auto pla_filaments = manager_->get_filaments_by_type(input::FilamentType::PLA);
    EXPECT_EQ(pla_filaments.size(), 2);

    auto abs_filaments = manager_->get_filaments_by_type(input::FilamentType::ABS);
    EXPECT_EQ(abs_filaments.size(), 1);

    auto tpu_filaments = manager_->get_filaments_by_type(input::FilamentType::TPU);
    EXPECT_TRUE(tpu_filaments.empty());
}

// Test Filament presets
TURBOSNAIL_TEST_F(FilamentsTest, FilamentManager_Presets) {
    // Load default presets
    EXPECT_TRUE(manager_->load_default_presets());

    // Should have some default filaments
    EXPECT_GT(manager_->get_filament_count(), 0);

    // Check for common filament types
    EXPECT_TRUE(manager_->has_filament("PLA") ||
                manager_->has_filament("ABS") ||
                manager_->has_filament("PETG"));

    // Create custom preset
    input::Filament custom_pla;
    custom_pla.name = "Custom PLA";
    custom_pla.type = input::FilamentType::PLA;
    custom_pla.diameter = 1.75;
    custom_pla.density = 1.24;
    custom_pla.nozzle_temperature_range = {190.0, 210.0};
    custom_pla.bed_temperature_range = {50.0, 60.0};

    EXPECT_TRUE(manager_->add_filament(custom_pla));
    EXPECT_TRUE(manager_->has_filament("Custom PLA"));
}

// Test Filament validation
TURBOSNAIL_TEST_F(FilamentsTest, FilamentManager_Validation) {
    // Test adding invalid filament
    input::Filament invalid;
    invalid.name = "";
    invalid.type = input::FilamentType::PLA;
    invalid.diameter = -1.0; // Invalid diameter

    EXPECT_FALSE(manager_->add_filament(invalid));
    EXPECT_EQ(manager_->get_filament_count(), 0);

    // Test duplicate filament
    input::Filament pla;
    pla.name = "PLA";
    pla.type = input::FilamentType::PLA;
    pla.diameter = 1.75;

    EXPECT_TRUE(manager_->add_filament(pla));
    EXPECT_FALSE(manager_->add_filament(pla)); // Duplicate
    EXPECT_EQ(manager_->get_filament_count(), 1);
}

// Test Filament properties calculation
TURBOSNAIL_TEST_F(FilamentsTest, Filament_PropertyCalculations) {
    input::Filament filament;
    filament.name = "Test PLA";
    filament.type = input::FilamentType::PLA;
    filament.diameter = 1.75;
    filament.density = 1.24;

    // Test filament volume calculation
    double length_mm = 1000.0; // 1 meter
    double volume_cm3 = filament.calculate_volume(length_mm);
    double expected_volume = M_PI * (filament.diameter / 2.0) * (filament.diameter / 2.0) * length_mm / 1000.0;
    EXPECT_NEAR(volume_cm3, expected_volume, 1e-3);

    // Test filament mass calculation
    double mass_g = filament.calculate_mass(length_mm);
    double expected_mass = volume_cm3 * filament.density;
    EXPECT_NEAR(mass_g, expected_mass, 1e-3);

    // Test filament cost calculation (if cost per kg is set)
    filament.cost_per_kg = 25.0;
    double cost = filament.calculate_cost(length_mm);
    double expected_cost = (mass_g / 1000.0) * filament.cost_per_kg;
    EXPECT_NEAR(cost, expected_cost, 1e-3);
}

// Test Filament comparison
TURBOSNAIL_TEST_F(FilamentsTest, Filament_Comparison) {
    input::Filament pla1;
    pla1.name = "PLA";
    pla1.type = input::FilamentType::PLA;
    pla1.diameter = 1.75;
    pla1.density = 1.24;

    input::Filament pla2;
    pla2.name = "PLA";
    pla2.type = input::FilamentType::PLA;
    pla2.diameter = 1.75;
    pla2.density = 1.24;

    input::Filament abs;
    abs.name = "ABS";
    abs.type = input::FilamentType::ABS;
    abs.diameter = 1.75;
    abs.density = 1.04;

    // Test filament equality
    EXPECT_TRUE(pla1.is_compatible_with(pla2));
    EXPECT_FALSE(pla1.is_compatible_with(abs));

    // Test diameter compatibility
    input::Filament pla_different_diameter;
    pla_different_diameter.name = "PLA";
    pla_different_diameter.type = input::FilamentType::PLA;
    pla_different_diameter.diameter = 2.85;
    pla_different_diameter.density = 1.24;

    EXPECT_FALSE(pla1.is_compatible_with(pla_different_diameter));
}

// Test Filament serialization
TURBOSNAIL_TEST_F(FilamentsTest, Filament_Serialization) {
    input::Filament filament;
    filament.name = "PLA";
    filament.type = input::FilamentType::PLA;
    filament.diameter = 1.75;
    filament.density = 1.24;
    filament.color = input::Color{255, 128, 64, 255};
    filament.nozzle_temperature_range = {180.0, 220.0};
    filament.bed_temperature_range = {50.0, 70.0};

    // Test JSON serialization
    auto json = filament.to_json();
    EXPECT_TRUE(json.is_object());
    EXPECT_EQ(json["name"], "PLA");
    EXPECT_EQ(json["type"], "PLA");
    EXPECT_NEAR(json["diameter"], 1.75, 1e-6);
    EXPECT_NEAR(json["density"], 1.24, 1e-6);

    // Test JSON deserialization
    auto deserialized = input::Filament::from_json(json);
    EXPECT_TRUE(deserialized.is_valid());
    EXPECT_EQ(deserialized.name, filament.name);
    EXPECT_EQ(deserialized.type, filament.type);
    EXPECT_NEAR(deserialized.diameter, filament.diameter, 1e-6);
    EXPECT_NEAR(deserialized.density, filament.density, 1e-6);
}

// Test Filament manager persistence
TURBOSNAIL_TEST_F(FilamentsTest, FilamentManager_SaveLoad) {
    input::Filament pla;
    pla.name = "PLA";
    pla.type = input::FilamentType::PLA;
    pla.diameter = 1.75;
    pla.density = 1.24;

    input::Filament abs;
    abs.name = "ABS";
    abs.type = input::FilamentType::ABS;
    abs.diameter = 1.75;
    abs.density = 1.04;

    EXPECT_TRUE(manager_->add_filament(pla));
    EXPECT_TRUE(manager_->add_filament(abs));

    // Save to file
    std::string save_file = temp_dir_->get_path("filaments.json");
    EXPECT_TRUE(manager_->save_to_file(save_file));

    // Create new manager and load
    auto new_manager = std::make_unique<input::FilamentManager>();
    EXPECT_TRUE(new_manager->load_from_file(save_file));

    // Check that filaments were loaded
    EXPECT_EQ(new_manager->get_filament_count(), 2);
    EXPECT_TRUE(new_manager->has_filament("PLA"));
    EXPECT_TRUE(new_manager->has_filament("ABS"));

    // Check filament properties
    auto loaded_pla = new_manager->get_filament("PLA");
    EXPECT_TRUE(loaded_pla.has_value());
    EXPECT_EQ(loaded_pla->name, "PLA");
    EXPECT_EQ(loaded_pla->type, input::FilamentType::PLA);
    EXPECT_NEAR(loaded_pla->diameter, 1.75, 1e-6);
    EXPECT_NEAR(loaded_pla->density, 1.24, 1e-6);
}

// Test Error handling
TURBOSNAIL_TEST_F(FilamentsTest, FilamentManager_ErrorHandling) {
    // Test getting non-existent filament
    auto non_existent = manager_->get_filament("NonExistent");
    EXPECT_FALSE(non_existent.has_value());

    // Test removing non-existent filament
    EXPECT_FALSE(manager_->remove_filament("NonExistent"));

    // Test loading from non-existent file
    std::string non_existent_file = "nonexistent.json";
    EXPECT_FALSE(manager_->load_from_file(non_existent_file));

    // Test saving to invalid path
    std::string invalid_path = "/invalid/path/filaments.json";
    EXPECT_FALSE(manager_->save_to_file(invalid_path));
}

// Test Filament statistics
TURBOSNAIL_TEST_F(FilamentsTest, FilamentManager_Statistics) {
    input::Filament pla;
    pla.name = "PLA";
    pla.type = input::FilamentType::PLA;
    pla.diameter = 1.75;
    pla.density = 1.24;

    input::Filament abs;
    abs.name = "ABS";
    abs.type = input::FilamentType::ABS;
    abs.diameter = 1.75;
    abs.density = 1.04;

    EXPECT_TRUE(manager_->add_filament(pla));
    EXPECT_TRUE(manager_->add_filament(abs));

    auto stats = manager_->get_statistics();
    EXPECT_EQ(stats.total_filaments, 2);
    EXPECT_EQ(stats.by_type.size(), 2);
    EXPECT_EQ(stats.by_type[input::FilamentType::PLA], 1);
    EXPECT_EQ(stats.by_type[input::FilamentType::ABS], 1);

    // Check diameter distribution
    EXPECT_EQ(stats.by_diameter.size(), 1);
    EXPECT_NEAR(stats.by_diameter[1.75], 2, 1e-6);
}

// Test Performance
TURBOSNAIL_PERFORMANCE_TEST_F(FilamentsTest, FilamentOperationsPerformance, 10.0) {
    // Add many filaments
    std::vector<input::Filament> filaments;
    for (int i = 0; i < 100; ++i) {
        input::Filament filament;
        filament.name = "Filament_" + std::to_string(i);
        filament.type = input::FilamentType::PLA;
        filament.diameter = 1.75;
        filament.density = 1.24;
        filaments.push_back(filament);
    }

    PerformanceTimer timer;

    // Add all filaments
    for (const auto& filament : filaments) {
        manager_->add_filament(filament);
    }

    // Get all filaments
    auto all_filaments = manager_->get_all_filaments();

    // Get statistics
    auto stats = manager_->get_statistics();

    double elapsed = timer.elapsed_ms();
    TURBOSNAIL_ASSERT_PERFORMANCE_LE("FilamentOperationsPerformance", elapsed, 10.0);

    EXPECT_EQ(manager_->get_filament_count(), 100);
    EXPECT_EQ(all_filaments.size(), 100);
    EXPECT_EQ(stats.total_filaments, 100);
}