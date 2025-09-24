/**
 * @file test_gui_integration.cpp
 * @brief Integration tests for GUI components and system interaction
 *
 * Test suite covering GUI responsiveness, user interaction validation,
 * integration with core systems, and accessibility compliance.
 */

#include <gtest/gtest.h>
#include <memory>
#include <chrono>
#include <thread>
#include <string>
#include <vector>

// Include GUI and core components
#include "../../ui/imgui/imgui_impl_win32.hpp"
#include "../../ui/imgui/imgui_impl_dx11.hpp"
#include "../../ui/application/gui_application.hpp"
#include "../../ui/imgui/complete_tabbed_settings.hpp"
#include "../../ui/imgui/d3d11_model_viewer.hpp"
#include "../../ui/imgui/advanced_metrics_panel.hpp"
#include "../../engine/slicing_pipeline.hpp"
#include "../../input/multi_format_loader.hpp"

using namespace turbo_snail;
using namespace turbo_snail::ui;
using namespace turbo_snail::engine;

namespace {
    // Test fixture for GUI Integration tests
    class GUIIntegrationTest : public ::testing::Test {
    protected:
        void SetUp() override {
            // Initialize GUI components
            gui_system_ = std::make_unique<SimpleGUI>();
            settings_panel_ = std::make_unique<SettingsPanel>();
            model_viewer_ = std::make_unique<ModelViewer>();

            // Initialize core systems
            slicing_pipeline_ = std::make_unique<SlicingPipeline>();
            file_loader_ = std::make_unique<input::MultiFormatLoader>();

            // Setup test environment
            setup_test_environment();
        }

        void TearDown() override {
            // Cleanup
            if (gui_system_) {
                gui_system_->shutdown();
            }
            gui_system_.reset();
            settings_panel_.reset();
            model_viewer_.reset();
            slicing_pipeline_.reset();
            file_loader_.reset();
            cleanup_test_environment();
        }

        void setup_test_environment() {
            // Create test files directory
            test_dir_ = "gui_test_temp_" + std::to_string(std::time(nullptr));
            std::filesystem::create_directories(test_dir_);

            // Create test model file
            create_test_model_file();

            // Initialize GUI system
            EXPECT_TRUE(gui_system_->initialize());
        }

        void create_test_model_file() {
            test_model_path_ = test_dir_ + "/test_cube.stl";

            // Create a simple STL file for testing
            std::ofstream stl_file(test_model_path_, std::ios::binary);

            // STL header
            char header[80] = "Test Cube for GUI Testing";
            stl_file.write(header, 80);

            // Triangle count
            uint32_t triangle_count = 12;
            stl_file.write(reinterpret_cast<const char*>(&triangle_count), 4);

            // Write 12 triangles (cube)
            for (int i = 0; i < 12; ++i) {
                float normal[3] = {0.0f, 0.0f, 1.0f};
                stl_file.write(reinterpret_cast<const char*>(normal), 12);

                float vertices[9] = {
                    0.0f, 0.0f, 0.0f,
                    10.0f, 0.0f, 0.0f,
                    10.0f, 10.0f, 0.0f
                };
                stl_file.write(reinterpret_cast<const char*>(vertices), 36);

                uint16_t attribute_count = 0;
                stl_file.write(reinterpret_cast<const char*>(&attribute_count), 2);
            }

            stl_file.close();
        }

        void cleanup_test_environment() {
            if (std::filesystem::exists(test_dir_)) {
                std::filesystem::remove_all(test_dir_);
            }
        }

        // Simulate user interactions
        void simulate_file_load() {
            // Simulate file load through GUI
            EXPECT_TRUE(file_loader_->load_file(test_model_path_).success);
            EXPECT_TRUE(gui_system_->load_model(test_model_path_));
        }

        void simulate_settings_change() {
            // Simulate settings panel interaction
            Settings new_settings;
            new_settings.layer_height = 0.2f;
            new_settings.print_speed = 50.0f;
            new_settings.nozzle_temperature = 200.0f;

            EXPECT_TRUE(settings_panel_->apply_settings(new_settings));
        }

        void simulate_model_interaction() {
            // Simulate 3D model viewer interaction
            CameraTransform transform;
            transform.position = {10.0f, 10.0f, 10.0f};
            transform.rotation = {0.0f, 45.0f, 0.0f};
            transform.zoom = 1.5f;

            EXPECT_TRUE(model_viewer_->set_camera_transform(transform));
        }

        void simulate_slicing_workflow() {
            // Complete workflow: load -> configure -> slice
            simulate_file_load();
            simulate_settings_change();

            auto result = slicing_pipeline_->slice_model(test_model_path_);
            EXPECT_TRUE(result.success);
        }

        // Test components
        std::unique_ptr<SimpleGUI> gui_system_;
        std::unique_ptr<SettingsPanel> settings_panel_;
        std::unique_ptr<ModelViewer> model_viewer_;
        std::unique_ptr<SlicingPipeline> slicing_pipeline_;
        std::unique_ptr<input::MultiFormatLoader> file_loader_;

        // Test data
        std::string test_dir_;
        std::string test_model_path_;
    };

    // Test GUI initialization
    TEST_F(GUIIntegrationTest, GUI_Initialization) {
        std::cout << "Testing GUI initialization...\n";

        EXPECT_TRUE(gui_system_->is_initialized());
        EXPECT_TRUE(settings_panel_->is_initialized());
        EXPECT_TRUE(model_viewer_->is_initialized());

        // Check GUI system status
        auto gui_status = gui_system_->get_status();
        EXPECT_EQ(gui_status.state, GUIState::READY);
        EXPECT_GT(gui_status.window_width, 0);
        EXPECT_GT(gui_status.window_height, 0);

        std::cout << "GUI initialized successfully\n";
        std::cout << "Window size: " << gui_status.window_width << "x" << gui_status.window_height << "\n";
    }

    // Test file loading integration
    TEST_F(GUIIntegrationTest, FileLoadingIntegration) {
        std::cout << "Testing file loading integration...\n";

        auto start_time = std::chrono::high_resolution_clock::now();

        simulate_file_load();

        auto end_time = std::chrono::high_resolution_clock::now();
        auto load_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

        // Verify file was loaded in GUI
        auto gui_state = gui_system_->get_current_state();
        EXPECT_TRUE(gui_state.has_loaded_model);
        EXPECT_FALSE(gui_state.current_model_path.empty());

        // Verify model viewer received the model
        auto viewer_state = model_viewer_->get_viewer_state();
        EXPECT_TRUE(viewer_state.has_model);
        EXPECT_GT(viewer_state.triangle_count, 0);

        std::cout << "File loading integration completed\n";
        std::cout << "Load time: " << load_time.count() << " ms\n";
        std::cout << "Triangles loaded: " << viewer_state.triangle_count << "\n";
    }

    // Test settings panel integration
    TEST_F(GUIIntegrationTest, SettingsPanelIntegration) {
        std::cout << "Testing settings panel integration...\n";

        // Get initial settings
        auto initial_settings = settings_panel_->get_current_settings();

        // Simulate settings changes
        simulate_settings_change();

        // Verify settings were applied
        auto updated_settings = settings_panel_->get_current_settings();
        EXPECT_NE(updated_settings.layer_height, initial_settings.layer_height);
        EXPECT_NE(updated_settings.print_speed, initial_settings.print_speed);

        // Verify GUI reflects changes
        auto gui_state = gui_system_->get_current_state();
        EXPECT_FLOAT_EQ(gui_state.current_settings.layer_height, updated_settings.layer_height);
        EXPECT_FLOAT_EQ(gui_state.current_settings.print_speed, updated_settings.print_speed);

        std::cout << "Settings panel integration completed\n";
        std::cout << "Layer height: " << updated_settings.layer_height << " mm\n";
        std::cout << "Print speed: " << updated_settings.print_speed << " mm/s\n";
    }

    // Test model viewer integration
    TEST_F(GUIIntegrationTest, ModelViewerIntegration) {
        std::cout << "Testing model viewer integration...\n";

        // Load a model first
        simulate_file_load();

        // Simulate viewer interactions
        simulate_model_interaction();

        // Verify viewer state
        auto viewer_state = model_viewer_->get_viewer_state();
        EXPECT_TRUE(viewer_state.has_model);
        EXPECT_GT(viewer_state.triangle_count, 0);

        // Verify camera transform was applied
        auto camera_transform = model_viewer_->get_camera_transform();
        EXPECT_FLOAT_EQ(camera_transform.zoom, 1.5f);

        std::cout << "Model viewer integration completed\n";
        std::cout << "Camera zoom: " << camera_transform.zoom << "\n";
        std::cout << "Triangles: " << viewer_state.triangle_count << "\n";
    }

    // Test complete workflow integration
    TEST_F(GUIIntegrationTest, CompleteWorkflowIntegration) {
        std::cout << "Testing complete workflow integration...\n";

        auto start_time = std::chrono::high_resolution_clock::now();

        simulate_slicing_workflow();

        auto end_time = std::chrono::high_resolution_clock::now();
        auto workflow_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

        // Verify all components are synchronized
        auto gui_state = gui_system_->get_current_state();
        EXPECT_TRUE(gui_state.has_loaded_model);
        EXPECT_TRUE(gui_state.has_settings_applied);
        EXPECT_TRUE(gui_state.is_sliced);

        // Verify slicing results
        auto slicing_result = slicing_pipeline_->get_last_result();
        EXPECT_TRUE(slicing_result.success);
        EXPECT_GT(slicing_result.layer_count, 0);

        // Verify viewer is showing sliced model
        auto viewer_state = model_viewer_->get_viewer_state();
        EXPECT_TRUE(viewer_state.showing_slices);

        std::cout << "Complete workflow integration completed\n";
        std::cout << "Workflow time: " << workflow_time.count() << " ms\n";
        std::cout << "Layers generated: " << slicing_result.layer_count << "\n";
    }

    // Test GUI responsiveness
    TEST_F(GUIIntegrationTest, GUIResponsiveness) {
        std::cout << "Testing GUI responsiveness...\n";

        const int num_interactions = 100;
        std::vector<std::chrono::milliseconds> response_times;

        // Test various GUI interactions
        for (int i = 0; i < num_interactions; ++i) {
            auto start_time = std::chrono::high_resolution_clock::now();

            // Simulate different interactions
            switch (i % 4) {
                case 0:
                    gui_system_->handle_mouse_movement(100 + i, 100 + i);
                    break;
                case 1:
                    gui_system_->handle_mouse_click(100 + i, 100 + i);
                    break;
                case 2:
                    gui_system_->handle_key_press(VK_SPACE);
                    break;
                case 3:
                    gui_system_->handle_key_release(VK_SPACE);
                    break;
            }

            auto end_time = std::chrono::high_resolution_clock::now();
            response_times.push_back(std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time));
        }

        // Calculate response time statistics
        auto avg_time = std::accumulate(response_times.begin(), response_times.end(), std::chrono::milliseconds(0)) / response_times.size();
        auto max_time = *std::max_element(response_times.begin(), response_times.end());

        // Verify responsiveness requirements
        EXPECT_LT(avg_time.count(), 16); // Average response time < 16ms (60+ FPS)
        EXPECT_LT(max_time.count(), 50); // Maximum response time < 50ms

        std::cout << "GUI responsiveness test completed\n";
        std::cout << "Average response time: " << avg_time.count() << " ms\n";
        std::cout << "Maximum response time: " << max_time.count() << " ms\n";
    }

    // Test error handling integration
    TEST_F(GUIIntegrationTest, ErrorHandlingIntegration) {
        std::cout << "Testing error handling integration...\n";

        // Test loading invalid file
        std::string invalid_file = test_dir_ + "/invalid.stl";
        std::ofstream invalid_stl(invalid_file);
        invalid_stl << "INVALID FILE";
        invalid_stl.close();

        auto gui_state_before = gui_system_->get_current_state();

        // Attempt to load invalid file
        bool load_result = gui_system_->load_model(invalid_file);

        auto gui_state_after = gui_system_->get_current_state();

        // Verify error was handled gracefully
        EXPECT_FALSE(load_result);
        EXPECT_EQ(gui_state_before.has_loaded_model, gui_state_after.has_loaded_model);

        // Verify error message was shown to user
        auto error_messages = gui_system_->get_error_messages();
        EXPECT_GT(error_messages.size(), 0);

        std::cout << "Error handling integration completed\n";
        std::cout << "Error messages: " << error_messages.size() << "\n";
        if (!error_messages.empty()) {
            std::cout << "Last error: " << error_messages.back() << "\n";
        }
    }

    // Test concurrent operations
    TEST_F(GUIIntegrationTest, ConcurrentOperations) {
        std::cout << "Testing concurrent operations...\n";

        std::vector<std::future<bool>> futures;
        std::vector<bool> results;

        // Launch concurrent operations
        for (int i = 0; i < 5; ++i) {
            futures.push_back(std::async(std::launch::async, [this, i]() {
                switch (i) {
                    case 0:
                        return gui_system_->load_model(test_model_path_);
                    case 1:
                        return settings_panel_->apply_settings(Settings{});
                    case 2:
                        return model_viewer_->set_camera_transform(CameraTransform{});
                    case 3:
                        return slicing_pipeline_->slice_model(test_model_path_).success;
                    case 4:
                        return gui_system_->handle_key_press(VK_F5);
                    default:
                        return true;
                }
            }));
        }

        // Wait for all operations to complete
        for (auto& future : futures) {
            results.push_back(future.get());
        }

        // Verify all operations completed without crashes
        EXPECT_EQ(results.size(), 5);

        int success_count = std::count(results.begin(), results.end(), true);
        std::cout << "Concurrent operations completed: " << success_count << "/" << results.size() << " successful\n";
    }

    // Test memory management integration
    TEST_F(GUIIntegrationTest, MemoryManagementIntegration) {
        std::cout << "Testing memory management integration...\n";

        size_t initial_memory = gui_system_->get_memory_usage();

        // Load and unload multiple models
        for (int i = 0; i < 10; ++i) {
            simulate_file_load();
            gui_system_->unload_model();
        }

        size_t final_memory = gui_system_->get_memory_usage();

        // Verify memory was properly freed
        EXPECT_LE(final_memory, initial_memory + 1024 * 1024); // Allow 1MB tolerance

        std::cout << "Memory management integration completed\n";
        std::cout << "Initial memory: " << initial_memory << " bytes\n";
        std::cout << "Final memory: " << final_memory << " bytes\n";
    }

    // Test keyboard navigation
    TEST_F(GUIIntegrationTest, KeyboardNavigation) {
        std::cout << "Testing keyboard navigation...\n";

        // Test tab navigation through GUI elements
        std::vector<GUIElement> elements = gui_system_->get_focusable_elements();

        // Simulate tab key presses
        for (size_t i = 0; i < elements.size(); ++i) {
            gui_system_->handle_key_press(VK_TAB);
            auto focused_element = gui_system_->get_focused_element();

            if (i < elements.size()) {
                EXPECT_EQ(focused_element.id, elements[i].id);
            }
        }

        // Test arrow key navigation
        gui_system_->handle_key_press(VK_DOWN);
        gui_system_->handle_key_press(VK_UP);
        gui_system_->handle_key_press(VK_LEFT);
        gui_system_->handle_key_press(VK_RIGHT);

        // Verify navigation was handled
        EXPECT_TRUE(gui_system_->is_keyboard_navigation_active());

        std::cout << "Keyboard navigation test completed\n";
        std::cout << "Focusable elements: " << elements.size() << "\n";
    }

    // Test accessibility compliance
    TEST_F(GUIIntegrationTest, AccessibilityCompliance) {
        std::cout << "Testing accessibility compliance...\n";

        // Test color contrast
        auto colors = gui_system_->get_color_scheme();
        EXPECT_GT(gui_system_->calculate_contrast_ratio(colors.background, colors.text), 4.5);

        // Test font size accessibility
        auto fonts = gui_system_->get_font_sizes();
        EXPECT_GE(fonts.main_font_size, 12); // At least 12pt for readability

        // Test screen reader compatibility
        auto accessibility_info = gui_system_->get_accessibility_info();
        EXPECT_GT(accessibility_info.element_descriptions.size(), 0);
        EXPECT_GT(accessibility_info.screen_reader_texts.size(), 0);

        // Test keyboard accessibility
        EXPECT_TRUE(gui_system_->is_fully_keyboard_accessible());

        std::cout << "Accessibility compliance test completed\n";
        std::cout << "Color contrast ratio: " << gui_system_->calculate_contrast_ratio(colors.background, colors.text) << "\n";
        std::cout << "Screen reader elements: " << accessibility_info.element_descriptions.size() << "\n";
    }

    // Test state persistence
    TEST_F(GUIIntegrationTest, StatePersistence) {
        std::cout << "Testing state persistence...\n";

        // Set up initial state
        simulate_file_load();
        simulate_settings_change();

        // Save current state
        auto initial_state = gui_system_->get_current_state();
        std::string state_file = test_dir_ + "/gui_state.json";
        EXPECT_TRUE(gui_system_->save_state(state_file));

        // Modify state
        gui_system_->unload_model();
        gui_system_->handle_key_press(VK_F11); // Toggle fullscreen

        // Restore state
        EXPECT_TRUE(gui_system_->load_state(state_file));

        // Verify state was restored
        auto restored_state = gui_system_->get_current_state();
        EXPECT_EQ(restored_state.has_loaded_model, initial_state.has_loaded_model);
        EXPECT_EQ(restored_state.current_model_path, initial_state.current_model_path);

        std::cout << "State persistence test completed\n";
        std::cout << "State file: " << state_file << "\n";
    }

} // anonymous namespace