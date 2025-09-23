/**
 * @file test_quality_presets.cpp
 * @brief Unit tests for quality presets system
 */

#include <gtest/gtest.h>
#include "test_helpers.hpp"
#include "../../config/gcode/print_config.hpp"
#include "../../config/quality_presets.hpp"

using namespace turbo_snail;
using namespace turbo_snail::testing;

class QualityPresetsTest : public ::testing::Test {
protected:
    void SetUp() override {
        temp_dir_ = std::make_unique<TemporaryDirectory>("quality_presets_test");
        presets_ = std::make_unique<config::QualityPresets>();
    }

    void TearDown() override {
        presets_.reset();
        temp_dir_.reset();
    }

    std::unique_ptr<TemporaryDirectory> temp_dir_;
    std::unique_ptr<config::QualityPresets> presets_;
};

// Test QualityPresets initialization
TURBOSNAIL_TEST_F(QualityPresetsTest, QualityPresets_Initialization) {
    EXPECT_TRUE(presets_->is_initialized());
    EXPECT_GT(presets_->get_available_presets().size(), 0);
}

// Test getting available presets
TURBOSNAIL_TEST_F(QualityPresetsTest, Get_Available_Presets) {
    auto available_presets = presets_->get_available_presets();

    EXPECT_GT(available_presets.size(), 0);

    // Check for expected standard presets
    std::vector<std::string> expected_presets = {
        "Draft", "Standard", "Fine", "Ultra Fine", "Custom"
    };

    for (const auto& expected : expected_presets) {
        bool found = false;
        for (const auto& preset : available_presets) {
            if (preset.name == expected) {
                found = true;
                break;
            }
        }
        EXPECT_TRUE(found) << "Preset '" << expected << "' should be available";
    }
}

// Test getting preset details
TURBOSNAIL_TEST_F(QualityPresetsTest, Get_Preset_Details) {
    auto preset = presets_->get_preset("Standard");

    EXPECT_TRUE(preset.is_valid());
    EXPECT_EQ(preset.name, "Standard");
    EXPECT_GT(preset.layer_height, 0.0);
    EXPECT_GT(preset.wall_thickness, 0.0);
    EXPECT_GT(preset.infill_density, 0.0);
    EXPECT_LE(preset.infill_density, 100.0);
    EXPECT_GT(preset.print_speed, 0.0);
}

// Test preset validation
TURBOSNAIL_TEST_F(QualityPresetsTest, Preset_Validation) {
    // Test valid preset
    auto standard_preset = presets_->get_preset("Standard");
    EXPECT_TRUE(presets_->validate_preset(standard_preset));

    // Test invalid preset
    config::QualityPreset invalid_preset;
    invalid_preset.name = "Invalid";
    invalid_preset.layer_height = -0.1;  // Invalid negative value
    EXPECT_FALSE(presets_->validate_preset(invalid_preset));

    // Test out of bounds values
    config::QualityPreset out_of_bounds_preset;
    out_of_bounds_preset.name = "Out of Bounds";
    out_of_bounds_preset.layer_height = 0.2;
    out_of_bounds_preset.infill_density = 150.0;  // > 100%
    EXPECT_FALSE(presets_->validate_preset(out_of_bounds_preset));
}

// Test preset comparison
TURBOSNAIL_TEST_F(QualityPresetsTest, Preset_Comparison) {
    auto draft = presets_->get_preset("Draft");
    auto fine = presets_->get_preset("Fine");
    auto ultra_fine = presets_->get_preset("Ultra Fine");

    // Quality should increase from Draft to Fine to Ultra Fine
    EXPECT_LT(draft.quality_score, fine.quality_score);
    EXPECT_LT(fine.quality_score, ultra_fine.quality_score);

    // Layer height should decrease with higher quality
    EXPECT_GT(draft.layer_height, fine.layer_height);
    EXPECT_GT(fine.layer_height, ultra_fine.layer_height);

    // Print speed should decrease with higher quality
    EXPECT_GT(draft.print_speed, fine.print_speed);
    EXPECT_GT(fine.print_speed, ultra_fine.print_speed);
}

// Test preset application to print config
TURBOSNAIL_TEST_F(QualityPresetsTest, Preset_Application) {
    config::PrintConfig config;
    auto standard_preset = presets_->get_preset("Standard");

    bool applied = presets_->apply_preset(config, standard_preset);
    EXPECT_TRUE(applied);

    // Verify that preset values were applied
    EXPECT_NEAR(config.layer_height, standard_preset.layer_height, 1e-6);
    EXPECT_NEAR(config.wall_thickness, standard_preset.wall_thickness, 1e-6);
    EXPECT_NEAR(config.infill_density, standard_preset.infill_density, 1e-6);
    EXPECT_NEAR(config.print_speed, standard_preset.print_speed, 1e-6);
}

// Test custom preset creation
TURBOSNAIL_TEST_F(QualityPresetsTest, Custom_Preset_Creation) {
    config::QualityPreset custom_preset;
    custom_preset.name = "My Custom Preset";
    custom_preset.description = "Custom preset for testing";
    custom_preset.layer_height = 0.15;
    custom_preset.wall_thickness = 0.8;
    custom_preset.infill_density = 25.0;
    custom_preset.print_speed = 50.0;
    custom_preset.quality_score = 75;

    bool created = presets_->create_custom_preset(custom_preset);
    EXPECT_TRUE(created);

    // Verify the custom preset can be retrieved
    auto retrieved = presets_->get_preset("My Custom Preset");
    EXPECT_TRUE(retrieved.is_valid());
    EXPECT_EQ(retrieved.name, custom_preset.name);
    EXPECT_NEAR(retrieved.layer_height, custom_preset.layer_height, 1e-6);
}

// Test preset deletion
TURBOSNAIL_TEST_F(QualityPresetsTest, Preset_Deletion) {
    // Create a custom preset
    config::QualityPreset temp_preset;
    temp_preset.name = "Temp Preset";
    temp_preset.layer_height = 0.2;
    temp_preset.wall_thickness = 0.4;
    temp_preset.infill_density = 20.0;
    temp_preset.print_speed = 60.0;
    temp_preset.quality_score = 50;

    presets_->create_custom_preset(temp_preset);

    // Verify it exists
    auto retrieved = presets_->get_preset("Temp Preset");
    EXPECT_TRUE(retrieved.is_valid());

    // Delete it
    bool deleted = presets_->delete_preset("Temp Preset");
    EXPECT_TRUE(deleted);

    // Verify it's gone
    auto after_delete = presets_->get_preset("Temp Preset");
    EXPECT_FALSE(after_delete.is_valid());
}

// Test preset export/import
TURBOSNAIL_TEST_F(QualityPresetsTest, Preset_Export_Import) {
    std::string export_file = temp_dir_->get_path("exported_presets.json");

    // Export presets
    bool exported = presets_->export_presets(export_file);
    EXPECT_TRUE(exported);
    EXPECT_TRUE(std::filesystem::exists(export_file));

    // Import presets (this should be a no-op for existing presets)
    bool imported = presets_->import_presets(export_file);
    EXPECT_TRUE(imported);

    // Verify presets are still valid
    auto standard = presets_->get_preset("Standard");
    EXPECT_TRUE(standard.is_valid());
}

// Test preset recommendations
TURBOSNAIL_TEST_F(QualityPresetsTest, Preset_Recommendations) {
    // Test recommendation based on model characteristics
    config::ModelCharacteristics small_model;
    small_model.size = 50.0;  // 50mm model
    small_model.detail_level = 0.8;  // High detail
    small_model.purpose = "visual";

    auto recommendation = presets_->recommend_preset(small_model);
    EXPECT_TRUE(recommendation.is_valid());
    EXPECT_EQ(recommendation.name, "Fine" || recommendation.name == "Ultra Fine");

    // Test large model recommendation
    config::ModelCharacteristics large_model;
    large_model.size = 200.0;  // 200mm model
    large_model.detail_level = 0.3;  // Low detail
    large_model.purpose = "functional";

    auto large_recommendation = presets_->recommend_preset(large_model);
    EXPECT_TRUE(large_recommendation.is_valid());
    EXPECT_EQ(large_recommendation.name, "Draft" || large_recommendation.name == "Standard");
}

// Test preset optimization
TURBOSNAIL_TEST_F(QualityPresetsTest, Preset_Optimization) {
    auto base_preset = presets_->get_preset("Standard");
    EXPECT_TRUE(base_preset.is_valid());

    // Optimize for speed
    auto speed_optimized = presets_->optimize_preset(base_preset, "speed");
    EXPECT_TRUE(speed_optimized.is_valid());
    EXPECT_GE(speed_optimized.print_speed, base_preset.print_speed);
    EXPECT_LE(speed_optimized.layer_height, base_preset.layer_height);

    // Optimize for quality
    auto quality_optimized = presets_->optimize_preset(base_preset, "quality");
    EXPECT_TRUE(quality_optimized.is_valid());
    EXPECT_LE(quality_optimized.print_speed, base_preset.print_speed);
    EXPECT_LE(quality_optimized.layer_height, base_preset.layer_height);

    // Optimize for material usage
    auto material_optimized = presets_->optimize_preset(base_preset, "material");
    EXPECT_TRUE(material_optimized.is_valid());
    EXPECT_LE(material_optimized.infill_density, base_preset.infill_density);
}

// Test preset compatibility
TURBOSNAIL_TEST_F(QualityPresetsTest, Preset_Compatibility) {
    auto preset = presets_->get_preset("Standard");
    EXPECT_TRUE(preset.is_valid());

    // Test compatibility with different materials
    struct MaterialTest {
        std::string material_name;
        bool should_be_compatible;
    };

    std::vector<MaterialTest> material_tests = {
        {"PLA", true},
        {"ABS", true},
        {"PETG", true},
        {"TPU", true},
        {"Carbon Fiber", true},
        {"Wood", true},
        {"Metal", true}
    };

    for (const auto& test : material_tests) {
        bool is_compatible = presets_->is_preset_compatible(preset, test.material_name);
        EXPECT_EQ(is_compatible, test.should_be_compatible)
            << "Preset should be compatible with " << test.material_name;
    }
}

// Test preset performance estimation
TURBOSNAIL_TEST_F(QualityPresetsTest, Preset_Performance_Estimation) {
    auto preset = presets_->get_preset("Standard");
    EXPECT_TRUE(preset.is_valid());

    // Test performance estimation for different model sizes
    std::vector<double> model_sizes = {50.0, 100.0, 150.0, 200.0};

    for (double size : model_sizes) {
        auto performance = presets_->estimate_performance(preset, size);

        EXPECT_GT(performance.estimated_print_time_seconds, 0.0);
        EXPECT_GT(performance.estimated_filament_usage_mm, 0.0);
        EXPECT_GT(performance.estimated_material_usage_grams, 0.0);
        EXPECT_GT(performance.quality_score, 0.0);
        EXPECT_LE(performance.quality_score, 100.0);

        // Larger models should take longer
        if (size > 50.0) {
            EXPECT_GT(performance.estimated_print_time_seconds, 60.0);
        }
    }
}

// Test preset validation with printer constraints
TURBOSNAIL_TEST_F(QualityPresetsTest, Printer_Constraint_Validation) {
    config::PrinterConstraints constraints;
    constraints.min_layer_height = 0.05;
    constraints.max_layer_height = 0.4;
    constraints.min_print_speed = 10.0;
    constraints.max_print_speed = 150.0;
    constraints.max_nozzle_temp = 250.0;

    auto preset = presets_->get_preset("Ultra Fine");
    EXPECT_TRUE(preset.is_valid());

    auto validation_result = presets_->validate_with_constraints(preset, constraints);
    EXPECT_TRUE(validation_result.is_valid);

    // Test with constraints that would fail
    config::PrinterConstraints strict_constraints;
    strict_constraints.min_layer_height = 0.2;  // Higher than ultra-fine layer height
    strict_constraints.max_layer_height = 0.3;

    auto strict_validation = presets_->validate_with_constraints(preset, strict_constraints);
    EXPECT_FALSE(strict_validation.is_valid);
    EXPECT_FALSE(strict_validation.violations.empty());
}

// Test preset categories
TURBOSNAIL_TEST_F(QualityPresetsTest, Preset_Categories) {
    auto categories = presets_->get_preset_categories();

    EXPECT_GT(categories.size(), 0);

    // Check for expected categories
    std::vector<std::string> expected_categories = {
        "Standard", "Fast", "Quality", "Specialty", "Custom"
    };

    for (const auto& expected : expected_categories) {
        bool found = false;
        for (const auto& category : categories) {
            if (category == expected) {
                found = true;
                break;
            }
        }
        EXPECT_TRUE(found) << "Category '" << expected << "' should exist";
    }

    // Test getting presets by category
    auto quality_presets = presets_->get_presets_by_category("Quality");
    EXPECT_GT(quality_presets.size(), 0);

    for (const auto& preset : quality_presets) {
        EXPECT_EQ(preset.category, "Quality");
    }
}

// Test preset search
TURBOSNAIL_TEST_F(QualityPresetsTest, Preset_Search) {
    // Test search by name
    auto results = presets_->search_presets("Standard");
    EXPECT_GT(results.size(), 0);

    bool found_standard = false;
    for (const auto& preset : results) {
        if (preset.name == "Standard") {
            found_standard = true;
            break;
        }
    }
    EXPECT_TRUE(found_standard);

    // Test search by description
    auto description_results = presets_->search_presets("quality");
    EXPECT_GT(description_results.size(), 0);

    // Test search with no results
    auto no_results = presets_->search_presets("nonexistent_preset_name_12345");
    EXPECT_EQ(no_results.size(), 0);
}

// Test preset statistics
TURBOSNAIL_TEST_F(QualityPresetsTest, Preset_Statistics) {
    auto stats = presets_->get_preset_statistics();

    EXPECT_GT(stats.total_presets, 0);
    EXPECT_GT(stats.standard_presets, 0);
    EXPECT_GE(stats.custom_presets, 0);
    EXPECT_GT(stats.average_quality_score, 0.0);
    EXPECT_LE(stats.average_quality_score, 100.0);

    // Most used preset should be one of the standard presets
    EXPECT_FALSE(stats.most_used_preset.empty());
    auto most_used = presets_->get_preset(stats.most_used_preset);
    EXPECT_TRUE(most_used.is_valid());
}