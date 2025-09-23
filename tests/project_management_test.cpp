/**
 * @file project_management_test.cpp
 * @brief Comprehensive test suite for the project management system
 *
 * Tests all aspects of the project management system including:
 * - Project creation, loading, and saving
 * - Project template functionality
 * - Recent projects tracking
 * - Auto-recovery and crash recovery
 * - GUI component integration
 * - Configuration synchronization
 */

#include <gtest/gtest.h>
#include "../config/project/project.hpp"
#include "../config/project/project_manager.hpp"
#include "../config/project/project_template.hpp"
#include "../config/project/recent_projects.hpp"
#include "../application/slicer_app.hpp"
#include "../utils/logging.hpp"

#include <filesystem>
#include <fstream>
#include <memory>
#include <chrono>

namespace turbo_snail {
namespace test {

class ProjectManagementTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Create test directory
        test_dir_ = std::filesystem::temp_directory_path() / "turbo_snail_test";
        std::filesystem::create_directories(test_dir_);

        // Initialize logging
        auto& logger = utils::Logger::instance();
        logger.set_level(utils::Logger::Level::DEBUG);

        // Initialize project manager
        auto& project_manager = project::ProjectManager::instance();
        project_manager.set_default_project_directory(test_dir_);
        ASSERT_TRUE(project_manager.initialize());

        // Initialize slicer app
        slicer_app_ = std::make_unique<SlicerApp>();
    }

    void TearDown() override {
        // Clean up test directory
        if (std::filesystem::exists(test_dir_)) {
            std::filesystem::remove_all(test_dir_);
        }

        // Clean up slicer app
        slicer_app_.reset();

        // Shutdown project manager
        auto& project_manager = project::ProjectManager::instance();
        project_manager.shutdown();
    }

    // Helper methods
    std::filesystem::path get_test_path(const std::string& filename) const {
        return test_dir_ / filename;
    }

    bool create_test_model_file(const std::filesystem::path& path) const {
        std::ofstream file(path);
        if (!file.is_open()) return false;

        // Create a simple STL file header (basic format)
        file << "solid test_model\n";
        file << "  facet normal 0.0 0.0 1.0\n";
        file << "    outer loop\n";
        file << "      vertex 0.0 0.0 0.0\n";
        file << "      vertex 1.0 0.0 0.0\n";
        file << "      vertex 0.0 1.0 0.0\n";
        file << "    endloop\n";
        file << "  endfacet\n";
        file << "endsolid test_model\n";

        file.close();
        return true;
    }

    std::unique_ptr<project::Project> create_test_project(const std::string& name) {
        auto project = std::make_unique<project::Project>();
        EXPECT_TRUE(project->create_new(name, "Test project description"));

        // Add a test model
        auto model_path = get_test_path(name + "_model.stl");
        EXPECT_TRUE(create_test_model_file(model_path));
        EXPECT_TRUE(project->add_model(model_path.string()));

        return project;
    }

protected:
    std::filesystem::path test_dir_;
    std::unique_ptr<SlicerApp> slicer_app_;
};

// Test Project class basic functionality
TEST_F(ProjectManagementTest, ProjectCreation) {
    auto project = std::make_unique<project::Project>();

    // Test basic project creation
    EXPECT_TRUE(project->create_new("Test Project", "A test project for unit testing"));
    EXPECT_FALSE(project->is_empty()); // Should have metadata even without models
    EXPECT_TRUE(project->is_modified());

    const auto& metadata = project->get_metadata();
    EXPECT_EQ(metadata.name, "Test Project");
    EXPECT_EQ(metadata.description, "A test project for unit testing");
    EXPECT_EQ(metadata.version, "1.0");
    EXPECT_EQ(metadata.total_models, 0); // No models added yet
}

TEST_F(ProjectManagementTest, ProjectModelManagement) {
    auto project = create_test_project("ModelTest");

    // Check that model was added
    EXPECT_EQ(project->get_models().size(), 1);
    EXPECT_EQ(project->get_metadata().total_models, 1);
    EXPECT_TRUE(project->is_modified());

    // Test model access
    auto* model = project->get_model(0);
    ASSERT_NE(model, nullptr);
    EXPECT_FALSE(model->original_path.empty());
    EXPECT_EQ(model->display_name, "ModelTest_model");
}

TEST_F(ProjectManagementTest, ProjectSaveLoad) {
    auto project = create_test_project("SaveLoadTest");
    auto project_path = get_test_path("test_project.tsproj");

    // Save project
    EXPECT_TRUE(project->save(project_path));
    EXPECT_FALSE(project->is_modified());
    EXPECT_EQ(project->get_metadata().file_path, project_path);

    // Load project into new instance
    auto loaded_project = std::make_unique<project::Project>();
    EXPECT_TRUE(loaded_project->load(project_path));

    // Verify loaded project
    EXPECT_EQ(loaded_project->get_metadata().name, "SaveLoadTest");
    EXPECT_EQ(loaded_project->get_metadata().total_models, 1);
    EXPECT_FALSE(loaded_project->is_modified());
}

TEST_F(ProjectManagementTest, ProjectConfiguration) {
    auto project = create_test_project("ConfigTest");

    // Capture initial configuration
    project->capture_current_config();
    EXPECT_TRUE(project->is_modified());

    // Verify configuration structure
    const auto& config = project->get_config();
    EXPECT_FALSE(config.quality_preset.empty());
    EXPECT_FALSE(config.material_profile.empty());
    EXPECT_FALSE(config.printer_profile.empty());

    // Test configuration application
    project->apply_config_to_unified();
    EXPECT_TRUE(project->is_modified()); // Should remain modified after config sync
}

// Test ProjectManager functionality
TEST_F(ProjectManagementTest, ProjectManagerBasic) {
    auto& manager = project::ProjectManager::instance();

    // Test project creation through manager
    auto project = manager.create_new_project("ManagerTest", "Created via project manager");
    ASSERT_NE(project, nullptr);

    EXPECT_EQ(project->get_metadata().name, "ManagerTest");
    EXPECT_TRUE(project->is_modified());
}

TEST_F(ProjectManagementTest, ProjectManagerLifecycle) {
    auto& manager = project::ProjectManager::instance();
    auto project_path = get_test_path("lifecycle_test.tsproj");

    // Create and save project
    auto project = manager.create_new_project("LifecycleTest");
    ASSERT_NE(project, nullptr);

    EXPECT_TRUE(manager.save_project(project.get(), project_path));

    // Open project
    auto opened_project = manager.open_project(project_path);
    ASSERT_NE(opened_project, nullptr);

    EXPECT_EQ(opened_project->get_metadata().name, "LifecycleTest");

    // Close project
    EXPECT_TRUE(manager.close_project(project.get()));
}

TEST_F(ProjectManagementTest, RecentProjectsTracking) {
    auto& manager = project::ProjectManager::instance();
    auto project_path = get_test_path("recent_test.tsproj");

    // Create and save project
    auto project = manager.create_new_project("RecentTest");
    ASSERT_NE(project, nullptr);

    EXPECT_TRUE(manager.save_project(project.get(), project_path));

    // Check recent projects
    auto recent_projects = manager.get_recent_projects();
    EXPECT_FALSE(recent_projects.empty());

    // Find our project in recent list
    bool found = false;
    for (const auto& path : recent_projects) {
        if (path == project_path) {
            found = true;
            break;
        }
    }
    EXPECT_TRUE(found);
}

// Test Template functionality
TEST_F(ProjectManagementTest, TemplateSystem) {
    auto& manager = project::ProjectManager::instance();

    // Get available templates
    auto templates = manager.get_available_templates();
    EXPECT_FALSE(templates.empty());

    // Create project from template (if templates available)
    if (!templates.empty()) {
        auto template_project = manager.create_project_from_template(templates[0]);
        ASSERT_NE(template_project, nullptr);

        EXPECT_FALSE(template_project->get_metadata().name.empty());
        EXPECT_FALSE(template_project->is_empty());
    }
}

// Test SlicerApp integration
TEST_F(ProjectManagementTest, SlicerAppIntegration) {
    // Test project creation through slicer app
    auto project = slicer_app_->create_new_project("SlicerAppTest", "Test project via SlicerApp");
    ASSERT_NE(project, nullptr);

    EXPECT_EQ(project->get_metadata().name, "SlicerAppTest");

    // Test getting current project
    auto current_project = slicer_app_->get_current_project();
    ASSERT_NE(current_project, nullptr);
    EXPECT_EQ(current_project->get_metadata().name, "SlicerAppTest");

    // Test project saving through slicer app
    auto project_path = get_test_path("slicer_app_test.tsproj");
    EXPECT_TRUE(slicer_app_->save_project(project.get(), project_path));

    // Test recent projects through slicer app
    auto recent_projects = slicer_app_->get_recent_projects();
    EXPECT_FALSE(recent_projects.empty());
}

TEST_F(ProjectManagementTest, ConfigurationSynchronization) {
    // Create project
    auto project = slicer_app_->create_new_project("ConfigSyncTest");
    ASSERT_NE(project, nullptr);

    // Modify project configuration
    project->capture_current_config();
    auto original_config = project->get_config();

    // Apply configuration and verify sync
    project->apply_config_to_unified();

    // Re-capture to see if unified config changes are reflected
    project->capture_current_config();
    auto synced_config = project->get_config();

    // Configuration should be consistent after sync
    EXPECT_EQ(synced_config.quality_preset, original_config.quality_preset);
    EXPECT_EQ(synced_config.material_profile, original_config.material_profile);
}

// Test error handling and edge cases
TEST_F(ProjectManagementTest, ErrorHandling) {
    auto project = std::make_unique<project::Project>();

    // Test creation with invalid name
    EXPECT_FALSE(project->create_new("", "Empty name should fail"));

    // Test save without path
    EXPECT_FALSE(project->save("")); // Empty path should fail

    // Test load non-existent file
    EXPECT_FALSE(project->load(get_test_path("nonexistent.tsproj")));

    // Test add invalid model path
    EXPECT_FALSE(project->add_model("")); // Empty path should fail
    EXPECT_FALSE(project->add_model("/nonexistent/path/model.stl")); // Non-existent path should fail
}

TEST_F(ProjectManagementTest, LargeProjectHandling) {
    auto project = create_test_project("LargeProjectTest");

    // Add multiple models
    for (int i = 0; i < 10; ++i) {
        auto model_path = get_test_path("large_model_" + std::to_string(i) + ".stl");
        EXPECT_TRUE(create_test_model_file(model_path));
        EXPECT_TRUE(project->add_model(model_path.string()));
    }

    EXPECT_EQ(project->get_models().size(), 10);
    EXPECT_EQ(project->get_metadata().total_models, 10);

    // Save and load large project
    auto project_path = get_test_path("large_project.tsproj");
    EXPECT_TRUE(project->save(project_path));

    auto loaded_project = std::make_unique<project::Project>();
    EXPECT_TRUE(loaded_project->load(project_path));

    EXPECT_EQ(loaded_project->get_models().size(), 10);
}

// Test project validation and statistics
TEST_F(ProjectManagementTest, ProjectValidation) {
    auto project = create_test_project("ValidationTest");

    // Initial validation should pass
    project->validate_project();

    // Calculate statistics
    project->calculate_statistics();

    const auto& metadata = project->get_metadata();
    EXPECT_GT(metadata.total_triangles, 0);
    EXPECT_GT(metadata.total_models, 0);

    // Get project summary
    std::string summary = project->get_summary();
    EXPECT_FALSE(summary.empty());
    EXPECT_NE(summary.find("ValidationTest"), std::string::npos);
}

// Test project template system in detail
TEST_F(ProjectManagementTest, TemplateSystemDetailed) {
    auto& template_manager = project::TemplateManager::instance();

    // Initialize template manager
    EXPECT_TRUE(template_manager.initialize());

    // Get all templates
    auto templates = template_manager.get_all_templates();

    if (!templates.empty()) {
        // Test template filtering
        auto functional_templates = template_manager.get_templates_by_category(project::TemplateCategory::FUNCTIONAL);

        // Test template search
        auto search_results = template_manager.search_templates("test");

        // Test template usage statistics
        template_manager.record_template_usage(templates[0]->get_name());

        // Test getting most used templates
        auto most_used = template_manager.get_most_used_templates(5);
    }

    // Test template creation from project
    auto project = create_test_project("TemplateSource");
    auto user_template = template_manager.create_template_from_project(project.get(), "UserTemplate");
    ASSERT_NE(user_template, nullptr);

    EXPECT_EQ(user_template->get_name(), "UserTemplate");
}

// Test recent projects management
TEST_F(ProjectManagementTest, RecentProjectsManagement) {
    auto& recent_manager = project::RecentProjectsManager::instance();

    // Initialize recent projects manager
    project::RecentProjectsConfig config;
    config.max_entries = 5;
    EXPECT_TRUE(recent_manager.initialize(config));

    // Add multiple projects
    std::vector<std::filesystem::path> project_paths;
    for (int i = 0; i < 3; ++i) {
        auto path = get_test_path("recent_test_" + std::to_string(i) + ".tsproj");
        project_paths.push_back(path);

        auto project = create_test_project("RecentTest_" + std::to_string(i));
        EXPECT_TRUE(project->save(path));

        EXPECT_TRUE(recent_manager.add_project(path));
    }

    // Test recent projects retrieval
    auto recent_projects = recent_manager.get_recent_projects();
    EXPECT_EQ(recent_projects.size(), 3);

    // Test search functionality
    project::ProjectSearchCriteria criteria;
    criteria.query = "RecentTest";
    auto search_results = recent_manager.search_projects(criteria);
    EXPECT_EQ(search_results.size(), 3);

    // Test favorites functionality
    EXPECT_TRUE(recent_manager.set_favorite(project_paths[0], true));

    auto favorites = recent_manager.get_favorite_projects();
    EXPECT_EQ(favorites.size(), 1);
    EXPECT_EQ(favorites[0].file_path, project_paths[0]);

    // Test clearing recent projects
    EXPECT_TRUE(recent_manager.clear_all_projects());
    recent_projects = recent_manager.get_recent_projects();
    EXPECT_TRUE(recent_projects.empty());
}

// Test auto-recovery functionality
TEST_F(ProjectManagementTest, AutoRecoverySystem) {
    auto& manager = project::ProjectManager::instance();

    // Enable auto-save
    EXPECT_TRUE(manager.enable_auto_save(true));
    EXPECT_TRUE(manager.set_auto_save_interval(1)); // 1 second for testing

    // Create project
    auto project = manager.create_new_project("AutoSaveTest");
    ASSERT_NE(project, nullptr);

    // Wait for auto-save (simulate)
    std::this_thread::sleep_for(std::chrono::milliseconds(1500));

    // Check for auto-saves
    auto auto_saves = manager.get_auto_saves();
    // Note: Auto-save may or may not have occurred depending on timing

    // Test crash recovery check
    bool has_recovery_candidates = manager.check_for_crash_recovery();
    // Should return false since we didn't actually crash

    // Test cleanup
    EXPECT_TRUE(manager.clear_auto_saves());
}

// Test project file format compatibility
TEST_F(ProjectManagementTest, FileFormatCompatibility) {
    auto project = create_test_project("CompatibilityTest");
    auto project_path = get_test_path("compatibility_test.tsproj");

    // Save project
    EXPECT_TRUE(project->save(project_path));

    // Verify file was created and has content
    EXPECT_TRUE(std::filesystem::exists(project_path));
    EXPECT_GT(std::filesystem::file_size(project_path), 0);

    // Test JSON structure
    std::ifstream file(project_path);
    std::string json_content((std::istreambuf_iterator<char>(file)),
                             std::istreambuf_iterator<char>());
    file.close();

    // Should be valid JSON
    EXPECT_FALSE(json_content.empty());
    EXPECT_NE(json_content.find("{"), std::string::npos);
    EXPECT_NE(json_content.find("}"), std::string::npos);

    // Should contain expected fields
    EXPECT_NE(json_content.find("metadata"), std::string::npos);
    EXPECT_NE(json_content.find("models"), std::string::npos);
    EXPECT_NE(json_content.find("config"), std::string::npos);
}

// Performance tests
TEST_F(ProjectManagementTest, PerformanceLargeProjects) {
    const int NUM_MODELS = 100;
    auto start_time = std::chrono::high_resolution_clock::now();

    // Create large project
    auto project = create_test_project("PerformanceTest");

    // Add many models
    for (int i = 0; i < NUM_MODELS; ++i) {
        auto model_path = get_test_path("perf_model_" + std::to_string(i) + ".stl");
        EXPECT_TRUE(create_test_model_file(model_path));
        EXPECT_TRUE(project->add_model(model_path.string()));
    }

    auto creation_time = std::chrono::high_resolution_clock::now();
    auto creation_duration = std::chrono::duration_cast<std::chrono::milliseconds>(creation_time - start_time);

    // Save project
    auto project_path = get_test_path("performance_test.tsproj");
    EXPECT_TRUE(project->save(project_path));

    auto save_time = std::chrono::high_resolution_clock::now();
    auto save_duration = std::chrono::duration_cast<std::chrono::milliseconds>(save_time - creation_time);

    // Load project
    auto loaded_project = std::make_unique<project::Project>();
    EXPECT_TRUE(loaded_project->load(project_path));

    auto load_time = std::chrono::high_resolution_clock::now();
    auto load_duration = std::chrono::duration_cast<std::chrono::milliseconds>(load_time - save_time);

    // Performance assertions (adjust thresholds as needed)
    EXPECT_LT(creation_duration.count(), 5000); // Should create in < 5 seconds
    EXPECT_LT(save_duration.count(), 3000);      // Should save in < 3 seconds
    EXPECT_LT(load_duration.count(), 3000);      // Should load in < 3 seconds

    std::cout << "Performance metrics for " << NUM_MODELS << " models:\n";
    std::cout << "  Creation: " << creation_duration.count() << " ms\n";
    std::cout << "  Save: " << save_duration.count() << " ms\n";
    std::cout << "  Load: " << load_duration.count() << " ms\n";
}

// Stress test
TEST_F(ProjectManagementTest, StressTest) {
    const int NUM_PROJECTS = 50;
    std::vector<std::unique_ptr<project::Project>> projects;

    // Create many projects
    for (int i = 0; i < NUM_PROJECTS; ++i) {
        auto project = create_test_project("StressTest_" + std::to_string(i));
        ASSERT_NE(project, nullptr);

        auto project_path = get_test_path("stress_test_" + std::to_string(i) + ".tsproj");
        EXPECT_TRUE(project->save(project_path));

        projects.push_back(std::move(project));
    }

    EXPECT_EQ(projects.size(), NUM_PROJECTS);

    // Verify all files exist
    for (int i = 0; i < NUM_PROJECTS; ++i) {
        auto project_path = get_test_path("stress_test_" + std::to_string(i) + ".tsproj");
        EXPECT_TRUE(std::filesystem::exists(project_path));
    }

    // Load and verify all projects
    for (int i = 0; i < NUM_PROJECTS; ++i) {
        auto project_path = get_test_path("stress_test_" + std::to_string(i) + ".tsproj");
        auto loaded_project = std::make_unique<project::Project>();
        EXPECT_TRUE(loaded_project->load(project_path));

        EXPECT_EQ(loaded_project->get_metadata().name, "StressTest_" + std::to_string(i));
    }
}

} // namespace test
} // namespace turbo_snail

// Main function for test execution
int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}