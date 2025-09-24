/**
 * @file comprehensive_integration_tests.cpp
 * @brief Comprehensive integration testing framework for TurboSnail
 */

#include <gtest/gtest.h>
#include <memory>
#include <chrono>
#include <thread>
#include <fstream>
#include <filesystem>
#include <future>
#include <atomic>

#include "../../engine/slice_engine.hpp"
#include "../../input/multi_format_loader.hpp"
#include "../../output/gcode_generator.hpp"
#include "../../output/printer_connectivity.hpp"
#include "../../config/materials/material_profile.hpp"
#include "../../config/printers/printer_profile.hpp"
#include "../../utils/logging.hpp"

using namespace turbo_snail;

namespace {
    class ComprehensiveIntegrationTest : public ::testing::Test {
    protected:
        void SetUp() override {
            // Initialize test environment
            setup_test_directory();
            initialize_components();
            setup_test_profiles();
        }

        void TearDown() override {
            cleanup_test_environment();
        }

        void setup_test_directory() {
            test_dir_ = "integration_test_output";
            std::filesystem::create_directories(test_dir_);
        }

        void initialize_components() {
            engine_ = std::make_unique<SliceEngine>();
            loader_ = std::make_unique<MultiFormatLoader>();
            generator_ = std::make_unique<GCodeGenerator>();
            printer_connectivity_ = std::make_unique<PrinterConnectivity>();
            logger_ = std::make_unique<Logger>();
        }

        void setup_test_profiles() {
            // Setup material profiles
            material_profiles_["PLA"] = create_pla_profile();
            material_profiles_["ABS"] = create_abs_profile();
            material_profiles_["PETG"] = create_petg_profile();

            // Setup printer profiles
            printer_profiles_["Generic"] = create_generic_printer_profile();
            printer_profiles_["Bambu_A1"] = create_bambu_a1_profile();
            printer_profiles_["Prusa_MK4"] = create_prusa_mk4_profile();
        }

        void cleanup_test_environment() {
            // Clean up test files
            if (std::filesystem::exists(test_dir_)) {
                std::filesystem::remove_all(test_dir_);
            }
        }

        // Test data generation
        std::shared_ptr<Mesh> create_comprehensive_test_mesh() {
            auto mesh = std::make_shared<Mesh>();

            // Create a complex multi-part model that exercises all systems
            // Base platform
            create_cube(mesh, 100.0, 100.0, 5.0, 0, 0, 0);

            // Main structure with various geometric features
            create_cylinder(mesh, 20.0, 40.0, 0, 0, 5.0);     // Central pillar
            create_sphere(mesh, 15.0, 0, 0, 50.0);          // Top sphere
            create_torus(mesh, 25.0, 5.0, 0, 0, 25.0);      // Middle torus

            // Overhangs and bridges for support generation testing
            create_overhang_structure(mesh, 30.0, 10.0, 40.0, 0, 5.0);
            create_bridge_structure(mesh, 50.0, 5.0, -20.0, 0, 15.0);

            // Thin walls and fine details
            create_thin_wall(mesh, 1.0, 20.0, -40.0, 0, 5.0);
            create_fine_details(mesh, 5.0, 5.0, 40.0, 0, 15.0);

            mesh->calculate_normals();
            return mesh;
        }

        void create_cube(std::shared_ptr<Mesh> mesh, double width, double depth, double height,
                        double x_offset, double y_offset, double z_offset) {
            size_t start_vertex = mesh->get_vertex_count();

            double w = width / 2.0, d = depth / 2.0, h = height / 2.0;

            // Add vertices
            mesh->add_vertex(Vertex(x_offset - w, y_offset - d, z_offset - h));
            mesh->add_vertex(Vertex(x_offset + w, y_offset - d, z_offset - h));
            mesh->add_vertex(Vertex(x_offset + w, y_offset + d, z_offset - h));
            mesh->add_vertex(Vertex(x_offset - w, y_offset + d, z_offset - h));
            mesh->add_vertex(Vertex(x_offset - w, y_offset - d, z_offset + h));
            mesh->add_vertex(Vertex(x_offset + w, y_offset - d, z_offset + h));
            mesh->add_vertex(Vertex(x_offset + w, y_offset + d, z_offset + h));
            mesh->add_vertex(Vertex(x_offset - w, y_offset + d, z_offset + h));

            // Add faces
            mesh->add_face(Face(start_vertex + 0, start_vertex + 1, start_vertex + 2));
            mesh->add_face(Face(start_vertex + 0, start_vertex + 2, start_vertex + 3));
            mesh->add_face(Face(start_vertex + 4, start_vertex + 7, start_vertex + 6));
            mesh->add_face(Face(start_vertex + 4, start_vertex + 6, start_vertex + 5));
            mesh->add_face(Face(start_vertex + 0, start_vertex + 4, start_vertex + 5));
            mesh->add_face(Face(start_vertex + 0, start_vertex + 5, start_vertex + 1));
            mesh->add_face(Face(start_vertex + 2, start_vertex + 6, start_vertex + 7));
            mesh->add_face(Face(start_vertex + 2, start_vertex + 7, start_vertex + 3));
            mesh->add_face(Face(start_vertex + 0, start_vertex + 3, start_vertex + 7));
            mesh->add_face(Face(start_vertex + 0, start_vertex + 7, start_vertex + 4));
            mesh->add_face(Face(start_vertex + 1, start_vertex + 5, start_vertex + 6));
            mesh->add_face(Face(start_vertex + 1, start_vertex + 6, start_vertex + 2));
        }

        void create_cylinder(std::shared_ptr<Mesh> mesh, double radius, double height,
                            double x_offset, double y_offset, double z_offset, int segments = 32) {
            size_t start_vertex = mesh->get_vertex_count();

            // Create vertices
            for (int i = 0; i <= segments; ++i) {
                double angle = 2 * M_PI * i / segments;
                double x = x_offset + radius * cos(angle);
                double y = y_offset + radius * sin(angle);

                mesh->add_vertex(Vertex(x, y, z_offset));
                mesh->add_vertex(Vertex(x, y, z_offset + height));
            }

            // Create side faces
            for (int i = 0; i < segments; ++i) {
                size_t base = start_vertex + i * 2;
                mesh->add_face(Face(base, base + 1, base + 3));
                mesh->add_face(Face(base, base + 3, base + 2));
            }

            // Create top and bottom caps
            for (int i = 1; i < segments; ++i) {
                size_t base = start_vertex;
                mesh->add_face(Face(base, base + i * 2 + 2, base + i * 2));
                mesh->add_face(Face(base + 1, base + i * 2 + 3, base + i * 2 + 1));
            }
        }

        void create_sphere(std::shared_ptr<Mesh> mesh, double radius,
                          double x_offset, double y_offset, double z_offset, int segments = 16) {
            size_t start_vertex = mesh->get_vertex_count();

            // Generate sphere vertices
            for (int i = 0; i <= segments; ++i) {
                double phi = M_PI * i / segments;
                for (int j = 0; j <= segments; ++j) {
                    double theta = 2 * M_PI * j / segments;

                    double x = x_offset + radius * sin(phi) * cos(theta);
                    double y = y_offset + radius * sin(phi) * sin(theta);
                    double z = z_offset + radius * cos(phi);

                    mesh->add_vertex(Vertex(x, y, z));
                }
            }

            // Generate sphere faces
            for (int i = 0; i < segments; ++i) {
                for (int j = 0; j < segments; ++j) {
                    size_t a = start_vertex + i * (segments + 1) + j;
                    size_t b = a + segments + 1;

                    mesh->add_face(Face(a, b, a + 1));
                    mesh->add_face(Face(b, b + 1, a + 1));
                }
            }
        }

        void create_torus(std::shared_ptr<Mesh> mesh, double major_radius, double minor_radius,
                         double x_offset, double y_offset, double z_offset,
                         int major_segments = 24, int minor_segments = 12) {
            size_t start_vertex = mesh->get_vertex_count();

            // Generate torus vertices
            for (int i = 0; i <= major_segments; ++i) {
                double u = 2 * M_PI * i / major_segments;
                for (int j = 0; j <= minor_segments; ++j) {
                    double v = 2 * M_PI * j / minor_segments;

                    double x = x_offset + (major_radius + minor_radius * cos(v)) * cos(u);
                    double y = y_offset + (major_radius + minor_radius * cos(v)) * sin(u);
                    double z = z_offset + minor_radius * sin(v);

                    mesh->add_vertex(Vertex(x, y, z));
                }
            }

            // Generate torus faces
            for (int i = 0; i < major_segments; ++i) {
                for (int j = 0; j < minor_segments; ++j) {
                    size_t a = start_vertex + i * (minor_segments + 1) + j;
                    size_t b = a + minor_segments + 1;

                    mesh->add_face(Face(a, b, a + 1));
                    mesh->add_face(Face(b, b + 1, a + 1));
                }
            }
        }

        void create_overhang_structure(std::shared_ptr<Mesh> mesh, double length, double overhang,
                                      double x_offset, double y_offset, double z_offset) {
            size_t start_vertex = mesh->get_vertex_count();

            // Base
            mesh->add_vertex(Vertex(x_offset, y_offset, z_offset));
            mesh->add_vertex(Vertex(x_offset + length, y_offset, z_offset));
            mesh->add_vertex(Vertex(x_offset + length, y_offset + 5.0, z_offset));
            mesh->add_vertex(Vertex(x_offset, y_offset + 5.0, z_offset));

            // Overhang section
            mesh->add_vertex(Vertex(x_offset + length, y_offset, z_offset + 10.0));
            mesh->add_vertex(Vertex(x_offset + length + overhang, y_offset, z_offset + 10.0));
            mesh->add_vertex(Vertex(x_offset + length + overhang, y_offset + 5.0, z_offset + 10.0));
            mesh->add_vertex(Vertex(x_offset + length, y_offset + 5.0, z_offset + 10.0));

            // Connect with side faces
            mesh->add_face(Face(start_vertex + 0, start_vertex + 1, start_vertex + 4));
            mesh->add_face(Face(start_vertex + 1, start_vertex + 5, start_vertex + 4));
            mesh->add_face(Face(start_vertex + 1, start_vertex + 2, start_vertex + 6));
            mesh->add_face(Face(start_vertex + 1, start_vertex + 6, start_vertex + 5));
        }

        void create_bridge_structure(std::shared_ptr<Mesh> mesh, double length, double thickness,
                                    double x_offset, double y_offset, double z_offset) {
            size_t start_vertex = mesh->get_vertex_count();

            // Two pillars
            mesh->add_vertex(Vertex(x_offset, y_offset, z_offset));
            mesh->add_vertex(Vertex(x_offset + 5.0, y_offset, z_offset));
            mesh->add_vertex(Vertex(x_offset + 5.0, y_offset + 5.0, z_offset));
            mesh->add_vertex(Vertex(x_offset, y_offset + 5.0, z_offset));

            mesh->add_vertex(Vertex(x_offset + length, y_offset, z_offset));
            mesh->add_vertex(Vertex(x_offset + length + 5.0, y_offset, z_offset));
            mesh->add_vertex(Vertex(x_offset + length + 5.0, y_offset + 5.0, z_offset));
            mesh->add_vertex(Vertex(x_offset + length, y_offset + 5.0, z_offset));

            // Bridge (floating in air)
            mesh->add_vertex(Vertex(x_offset, y_offset, z_offset + 20.0));
            mesh->add_vertex(Vertex(x_offset + length + 5.0, y_offset, z_offset + 20.0));
            mesh->add_vertex(Vertex(x_offset + length + 5.0, y_offset + 5.0, z_offset + 20.0));
            mesh->add_vertex(Vertex(x_offset, y_offset + 5.0, z_offset + 20.0));

            // Create faces for pillars and bridge
            for (int i = 0; i < 2; ++i) {
                size_t base = start_vertex + i * 4;
                mesh->add_face(Face(base + 0, base + 1, base + 2));
                mesh->add_face(Face(base + 0, base + 2, base + 3));
            }

            // Bridge faces
            mesh->add_face(Face(start_vertex + 8, start_vertex + 9, start_vertex + 10));
            mesh->add_face(Face(start_vertex + 8, start_vertex + 10, start_vertex + 11));
        }

        void create_thin_wall(std::shared_ptr<Mesh> mesh, double thickness, double height,
                             double x_offset, double y_offset, double z_offset) {
            size_t start_vertex = mesh->get_vertex_count();

            // Create a very thin wall
            mesh->add_vertex(Vertex(x_offset, y_offset, z_offset));
            mesh->add_vertex(Vertex(x_offset + thickness, y_offset, z_offset));
            mesh->add_vertex(Vertex(x_offset + thickness, y_offset + height, z_offset));
            mesh->add_vertex(Vertex(x_offset, y_offset + height, z_offset));
            mesh->add_vertex(Vertex(x_offset, y_offset, z_offset + thickness));
            mesh->add_vertex(Vertex(x_offset + thickness, y_offset, z_offset + thickness));
            mesh->add_vertex(Vertex(x_offset + thickness, y_offset + height, z_offset + thickness));
            mesh->add_vertex(Vertex(x_offset, y_offset + height, z_offset + thickness));

            // Create thin wall faces
            for (int i = 0; i < 4; ++i) {
                size_t base = start_vertex + (i / 2) * 4 + (i % 2);
                mesh->add_face(Face(base, base + 1, base + 5));
                mesh->add_face(Face(base, base + 5, base + 4));
            }
        }

        void create_fine_details(std::shared_ptr<Mesh> mesh, double size, double height,
                               double x_offset, double y_offset, double z_offset) {
            size_t start_vertex = mesh->get_vertex_count();

            // Create small detailed features
            for (int i = 0; i < 5; ++i) {
                for (int j = 0; j < 5; ++j) {
                    double x = x_offset + i * size * 2;
                    double y = y_offset + j * size * 2;

                    mesh->add_vertex(Vertex(x, y, z_offset));
                    mesh->add_vertex(Vertex(x + size, y, z_offset));
                    mesh->add_vertex(Vertex(x + size, y + size, z_offset));
                    mesh->add_vertex(Vertex(x, y + size, z_offset));
                    mesh->add_vertex(Vertex(x, y, z_offset + height));
                    mesh->add_vertex(Vertex(x + size, y, z_offset + height));
                    mesh->add_vertex(Vertex(x + size, y + size, z_offset + height));
                    mesh->add_vertex(Vertex(x, y + size, z_offset + height));

                    size_t base = start_vertex + (i * 5 + j) * 8;
                    mesh->add_face(Face(base + 0, base + 1, base + 2));
                    mesh->add_face(Face(base + 0, base + 2, base + 3));
                    mesh->add_face(Face(base + 4, base + 7, base + 6));
                    mesh->add_face(Face(base + 4, base + 6, base + 5));
                }
            }
        }

        // Profile creation helpers
        MaterialProfile create_pla_profile() {
            MaterialProfile profile;
            profile.name = "PLA";
            profile.print_temperature = 200.0;
            profile.bed_temperature = 60.0;
            profile.cool_fan_speed = 100;
            profile.retraction_distance = 1.0;
            profile.retraction_speed = 40.0;
            return profile;
        }

        MaterialProfile create_abs_profile() {
            MaterialProfile profile;
            profile.name = "ABS";
            profile.print_temperature = 240.0;
            profile.bed_temperature = 100.0;
            profile.cool_fan_speed = 30;
            profile.retraction_distance = 1.5;
            profile.retraction_speed = 35.0;
            return profile;
        }

        MaterialProfile create_petg_profile() {
            MaterialProfile profile;
            profile.name = "PETG";
            profile.print_temperature = 230.0;
            profile.bed_temperature = 80.0;
            profile.cool_fan_speed = 50;
            profile.retraction_distance = 1.2;
            profile.retraction_speed = 38.0;
            return profile;
        }

        PrinterProfile create_generic_printer_profile() {
            PrinterProfile profile;
            profile.name = "Generic";
            profile.nozzle_diameter = 0.4;
            profile.build_volume_x = 200.0;
            profile.build_volume_y = 200.0;
            profile.build_volume_z = 200.0;
            profile.max_print_speed = 100.0;
            return profile;
        }

        PrinterProfile create_bambu_a1_profile() {
            PrinterProfile profile;
            profile.name = "Bambu A1";
            profile.nozzle_diameter = 0.4;
            profile.build_volume_x = 256.0;
            profile.build_volume_y = 256.0;
            profile.build_volume_z = 256.0;
            profile.max_print_speed = 500.0;
            return profile;
        }

        PrinterProfile create_prusa_mk4_profile() {
            PrinterProfile profile;
            profile.name = "Prusa MK4";
            profile.nozzle_diameter = 0.4;
            profile.build_volume_x = 250.0;
            profile.build_volume_y = 210.0;
            profile.build_volume_z = 220.0;
            profile.max_print_speed = 200.0;
            return profile;
        }

        std::string test_dir_;
        std::unique_ptr<SliceEngine> engine_;
        std::unique_ptr<MultiFormatLoader> loader_;
        std::unique_ptr<GCodeGenerator> generator_;
        std::unique_ptr<PrinterConnectivity> printer_connectivity_;
        std::unique_ptr<Logger> logger_;

        std::map<std::string, MaterialProfile> material_profiles_;
        std::map<std::string, PrinterProfile> printer_profiles_;
    };

    // End-to-end slicing workflow test
    TEST_F(ComprehensiveIntegrationTest, EndToEndSlicingWorkflow) {
        logger_->info("Starting End-to-End Slicing Workflow Test");

        // Step 1: Create comprehensive test mesh
        auto mesh = create_comprehensive_test_mesh();
        ASSERT_NE(mesh, nullptr);
        EXPECT_GT(mesh->get_vertex_count(), 1000);
        EXPECT_GT(mesh->get_face_count(), 1000);

        logger_->info("Created test mesh with %zu vertices and %zu faces",
                     mesh->get_vertex_count(), mesh->get_face_count());

        // Step 2: Configure slicing parameters
        SliceConfig config;
        config.layer_height = 0.2;
        config.nozzle_diameter = 0.4;
        config.print_speed = 60.0;
        config.infill_density = 0.25;
        config.wall_count = 3;
        config.enable_supports = true;
        config.support_angle = 45.0;

        // Step 3: Slice the mesh
        logger_->info("Starting slicing operation");
        auto slice_result = engine_->slice_mesh(mesh, config);
        ASSERT_NE(slice_result, nullptr);
        EXPECT_GT(slice_result->get_layer_count(), 50);

        logger_->info("Slicing completed: %zu layers generated",
                     slice_result->get_layer_count());

        // Step 4: Generate G-code
        logger_->info("Generating G-code");
        std::string gcode = generator_->generate_gcode(mesh, config);
        ASSERT_FALSE(gcode.empty());
        EXPECT_GT(gcode.length(), 10000);

        logger_->info("G-code generated: %zu characters", gcode.length());

        // Step 5: Save G-code to file
        std::string output_file = std::filesystem::path(test_dir_) / "test_output.gcode";
        std::ofstream output(output_file);
        output << gcode;
        output.close();

        EXPECT_TRUE(std::filesystem::exists(output_file));
        EXPECT_GT(std::filesystem::file_size(output_file), 5000);

        logger_->info("G-code saved to: %s", output_file.c_str());

        // Step 6: Validate G-code structure
        validate_gcode_structure(gcode);

        logger_->info("End-to-End Slicing Workflow Test completed successfully");
    }

    // Multi-format processing integration test
    TEST_F(ComprehensiveIntegrationTest, MultiFormatProcessingIntegration) {
        logger_->info("Starting Multi-Format Processing Integration Test");

        std::vector<std::string> formats = {"stl", "obj", "3mf"};
        std::vector<std::shared_ptr<Mesh>> loaded_meshes;

        // Create test files in different formats
        for (const auto& format : formats) {
            std::string test_file = std::filesystem::path(test_dir_) / ("test_model." + format);
            create_test_file(test_file, format);

            logger_->info("Created %s file: %s", format.c_str(), test_file.c_str());

            // Load the file
            auto mesh = loader_->load_file(test_file);
            ASSERT_NE(mesh, nullptr) << "Failed to load " << format << " file";

            loaded_meshes.push_back(mesh);
            logger_->info("Loaded %s file: %zu vertices, %zu faces",
                         format.c_str(), mesh->get_vertex_count(), mesh->get_face_count());
        }

        // Process all loaded meshes with the same configuration
        SliceConfig config;
        config.layer_height = 0.15;
        config.infill_density = 0.2;

        std::vector<std::string> gcodes;
        for (size_t i = 0; i < loaded_meshes.size(); ++i) {
            auto gcode = generator_->generate_gcode(loaded_meshes[i], config);
            ASSERT_FALSE(gcode.empty());

            gcodes.push_back(gcode);

            std::string output_file = std::filesystem::path(test_dir_) /
                                    ("output_" + formats[i] + ".gcode");

            std::ofstream output(output_file);
            output << gcode;
            output.close();

            logger_->info("Generated G-code for %s format: %zu characters",
                         formats[i].c_str(), gcode.length());
        }

        // Validate that all formats produce reasonable results
        EXPECT_EQ(gcodes.size(), formats.size());
        for (const auto& gcode : gcodes) {
            EXPECT_GT(gcode.length(), 1000);
            validate_gcode_structure(gcode);
        }

        logger_->info("Multi-Format Processing Integration Test completed");
    }

    // Material and printer profile integration test
    TEST_F(ComprehensiveIntegrationTest, MaterialPrinterProfileIntegration) {
        logger_->info("Starting Material and Printer Profile Integration Test");

        auto mesh = create_comprehensive_test_mesh();
        ASSERT_NE(mesh, nullptr);

        // Test all material and printer combinations
        for (const auto& [material_name, material] : material_profiles_) {
            for (const auto& [printer_name, printer] : printer_profiles_) {
                logger_->info("Testing %s material on %s printer",
                             material_name.c_str(), printer_name.c_str());

                // Configure slicing with material and printer profiles
                SliceConfig config;
                config.layer_height = printer.nozzle_diameter * 0.5; // 50% of nozzle diameter
                config.nozzle_diameter = printer.nozzle_diameter;
                config.print_temperature = material.print_temperature;
                config.bed_temperature = material.bed_temperature;
                config.max_print_speed = printer.max_print_speed * 0.8; // 80% of max speed

                // Slice the mesh
                auto slice_result = engine_->slice_mesh(mesh, config);
                ASSERT_NE(slice_result, nullptr);

                // Generate G-code with material-specific settings
                std::string gcode = generator_->generate_gcode_with_material(mesh, config, material);
                ASSERT_FALSE(gcode.empty());

                // Validate G-code contains material-specific parameters
                EXPECT_TRUE(gcode.find("M104 S" + std::to_string(static_cast<int>(material.print_temperature))) != std::string::npos ||
                           gcode.find("M140 S" + std::to_string(static_cast<int>(material.bed_temperature))) != std::string::npos);

                // Save output
                std::string output_file = std::filesystem::path(test_dir_) /
                                        ("output_" + material_name + "_" + printer_name + ".gcode");

                std::ofstream output(output_file);
                output << gcode;
                output.close();

                logger_->info("Generated G-code for %s on %s: %zu characters",
                             material_name.c_str(), printer_name.c_str(), gcode.length());
            }
        }

        logger_->info("Material and Printer Profile Integration Test completed");
    }

    // Concurrent processing integration test
    TEST_F(ComprehensiveIntegrationTest, ConcurrentProcessingIntegration) {
        logger_->info("Starting Concurrent Processing Integration Test");

        const int concurrent_jobs = 5;
        std::vector<std::future<std::string>> futures;
        std::atomic<int> successful_jobs{0};

        auto worker = [&](int job_id) -> std::string {
            try {
                logger_->info("Starting job %d", job_id);

                // Each job creates its own mesh and processes it
                auto mesh = create_comprehensive_test_mesh();

                SliceConfig config;
                config.layer_height = 0.1 + (job_id * 0.05); // Vary layer height
                config.infill_density = 0.2 + (job_id * 0.1); // Vary infill density

                auto slice_result = engine_->slice_mesh(mesh, config);
                if (!slice_result) {
                    logger_->error("Job %d failed during slicing", job_id);
                    return "";
                }

                std::string gcode = generator_->generate_gcode(mesh, config);
                if (gcode.empty()) {
                    logger_->error("Job %d failed during G-code generation", job_id);
                    return "";
                }

                // Save individual output
                std::string output_file = std::filesystem::path(test_dir_) /
                                        ("concurrent_output_" + std::to_string(job_id) + ".gcode");

                std::ofstream output(output_file);
                output << gcode;
                output.close();

                successful_jobs++;
                logger_->info("Job %d completed successfully", job_id);

                return output_file;

            } catch (const std::exception& e) {
                logger_->error("Job %d failed with exception: %s", job_id, e.what());
                return "";
            }
        };

        // Start concurrent jobs
        for (int i = 0; i < concurrent_jobs; ++i) {
            futures.push_back(std::async(std::launch::async, worker, i));
        }

        // Wait for all jobs to complete
        std::vector<std::string> results;
        for (auto& future : futures) {
            results.push_back(future.get());
        }

        // Validate results
        EXPECT_EQ(successful_jobs.load(), concurrent_jobs);

        for (size_t i = 0; i < results.size(); ++i) {
            EXPECT_FALSE(results[i].empty()) << "Job " << i << " failed to produce output";
            EXPECT_TRUE(std::filesystem::exists(results[i])) << "Output file missing: " << results[i];
        }

        logger_->info("Concurrent Processing Integration Test completed: %d/%d jobs successful",
                     successful_jobs.load(), concurrent_jobs);
    }

    // Error handling and recovery integration test
    TEST_F(ComprehensiveIntegrationTest, ErrorHandlingAndRecovery) {
        logger_->info("Starting Error Handling and Recovery Integration Test");

        // Test 1: Invalid mesh handling
        {
            auto invalid_mesh = std::make_shared<Mesh>(); // Empty mesh
            auto slice_result = engine_->slice_mesh(invalid_mesh, SliceConfig());
            EXPECT_EQ(slice_result, nullptr);
            logger_->info("Empty mesh handling test passed");
        }

        // Test 2: Corrupted file handling
        {
            std::string corrupted_file = std::filesystem::path(test_dir_) / "corrupted.stl";
            std::ofstream file(corrupted_file);
            file << "This is not a valid STL file content";
            file.close();

            auto mesh = loader_->load_file(corrupted_file);
            EXPECT_EQ(mesh, nullptr);
            logger_->info("Corrupted file handling test passed");
        }

        // Test 3: Invalid configuration handling
        {
            auto mesh = create_comprehensive_test_mesh();
            SliceConfig invalid_config;
            invalid_config.layer_height = -0.1; // Invalid negative layer height

            auto slice_result = engine_->slice_mesh(mesh, invalid_config);
            EXPECT_EQ(slice_result, nullptr);
            logger_->info("Invalid configuration handling test passed");
        }

        // Test 4: File I/O error handling
        {
            auto mesh = create_comprehensive_test_mesh();
            SliceConfig config;
            config.layer_height = 0.2;

            // Try to write to invalid path
            std::string invalid_path = "/invalid/path/that/does/not/exist/output.gcode";
            bool success = generator_->generate_gcode_file(mesh, config, invalid_path);
            EXPECT_FALSE(success);
            logger_->info("File I/O error handling test passed");
        }

        // Test 5: Resource exhaustion recovery
        {
            // Create a very large mesh to test memory handling
            auto large_mesh = std::make_shared<Mesh>();
            for (int i = 0; i < 100000; ++i) {
                double x = (i % 1000) * 0.1;
                double y = ((i / 1000) % 1000) * 0.1;
                double z = (i / 1000000) * 0.1;
                large_mesh->add_vertex(Vertex(x, y, z));
            }

            SliceConfig config;
            config.layer_height = 0.2;

            // This should either succeed or fail gracefully (not crash)
            try {
                auto slice_result = engine_->slice_mesh(large_mesh, config);
                // If it succeeds, that's fine
                // If it fails, that's also acceptable for this test
                logger_->info("Large mesh handling test completed (result: %s)",
                             slice_result ? "success" : "graceful failure");
            } catch (const std::bad_alloc&) {
                logger_->info("Large mesh handling test passed (memory allocation failed gracefully)");
            } catch (const std::exception& e) {
                logger_->info("Large mesh handling test passed (exception handled: %s)", e.what());
            }
        }

        logger_->info("Error Handling and Recovery Integration Test completed");
    }

    // Performance monitoring integration test
    TEST_F(ComprehensiveIntegrationTest, PerformanceMonitoringIntegration) {
        logger_->info("Starting Performance Monitoring Integration Test");

        auto mesh = create_comprehensive_test_mesh();
        SliceConfig config;
        config.layer_height = 0.2;

        // Monitor memory usage throughout the process
        size_t initial_memory = get_current_memory_usage();
        logger_->info("Initial memory usage: %zu MB", initial_memory / (1024 * 1024));

        // Time the slicing operation
        auto start_time = std::chrono::high_resolution_clock::now();

        auto slice_result = engine_->slice_mesh(mesh, config);
        ASSERT_NE(slice_result, nullptr);

        auto slice_end_time = std::chrono::high_resolution_clock::now();
        auto slice_duration = std::chrono::duration_cast<std::chrono::milliseconds>(
            slice_end_time - start_time);

        size_t slice_memory = get_current_memory_usage();
        logger_->info("Slicing completed in %lld ms, memory usage: %zu MB",
                     slice_duration.count(), slice_memory / (1024 * 1024));

        // Time the G-code generation
        auto gcode_start_time = std::chrono::high_resolution_clock::now();

        std::string gcode = generator_->generate_gcode(mesh, config);
        ASSERT_FALSE(gcode.empty());

        auto gcode_end_time = std::chrono::high_resolution_clock::now();
        auto gcode_duration = std::chrono::duration_cast<std::chrono::milliseconds>(
            gcode_end_time - gcode_start_time);

        size_t total_memory = get_current_memory_usage();
        logger_->info("G-code generation completed in %lld ms, memory usage: %zu MB",
                     gcode_duration.count(), total_memory / (1024 * 1024));

        // Performance assertions
        EXPECT_LT(slice_duration, std::chrono::milliseconds(10000)); // Should complete in under 10 seconds
        EXPECT_LT(gcode_duration, std::chrono::milliseconds(5000));    // Should complete in under 5 seconds
        EXPECT_LT(total_memory - initial_memory, 100 * 1024 * 1024); // Should use less than 100MB additional memory

        // Generate performance report
        generate_performance_report(slice_duration, gcode_duration,
                                   initial_memory, slice_memory, total_memory,
                                   mesh->get_vertex_count(), mesh->get_face_count(),
                                   slice_result->get_layer_count(), gcode.length());

        logger_->info("Performance Monitoring Integration Test completed");
    }

    // Validation helper functions
    void validate_gcode_structure(const std::string& gcode) {
        // Check for basic G-code structure
        EXPECT_TRUE(gcode.find("G1") != std::string::npos); // Movement commands
        EXPECT_TRUE(gcode.find("G0") != std::string::npos || // Rapid moves
                   gcode.find("G92") != std::string::npos); // Position reset

        // Check for temperature commands
        bool has_temp_command = gcode.find("M104") != std::string::npos || // Extruder temp
                              gcode.find("M140") != std::string::npos || // Bed temp
                              gcode.find("M109") != std::string::npos || // Wait for extruder temp
                              gcode.find("M190") != std::string::npos;   // Wait for bed temp
        EXPECT_TRUE(has_temp_command);

        // Check for extrusion commands
        bool has_extrusion = gcode.find("E") != std::string::npos;
        EXPECT_TRUE(has_extrusion);

        // Check for layer structure (Z movements)
        bool has_z_movement = gcode.find("Z") != std::string::npos;
        EXPECT_TRUE(has_z_movement);
    }

    void create_test_file(const std::string& filename, const std::string& format) {
        if (format == "stl") {
            create_test_stl_file(filename);
        } else if (format == "obj") {
            create_test_obj_file(filename);
        } else if (format == "3mf") {
            create_test_3mf_file(filename);
        }
    }

    void create_test_stl_file(const std::string& filename) {
        std::ofstream file(filename, std::ios::binary);

        // Binary STL header
        char header[80] = {0};
        file.write(header, 80);

        // Single triangle
        uint32_t triangle_count = 1;
        file.write(reinterpret_cast<const char*>(&triangle_count), sizeof(triangle_count));

        // Triangle data
        float normal[3] = {0.0f, 0.0f, 1.0f};
        float v1[3] = {0.0f, 0.0f, 0.0f};
        float v2[3] = {10.0f, 0.0f, 0.0f};
        float v3[3] = {10.0f, 10.0f, 0.0f};
        uint16_t attribute = 0;

        file.write(reinterpret_cast<const char*>(normal), sizeof(normal));
        file.write(reinterpret_cast<const char*>(v1), sizeof(v1));
        file.write(reinterpret_cast<const char*>(v2), sizeof(v2));
        file.write(reinterpret_cast<const char*>(v3), sizeof(v3));
        file.write(reinterpret_cast<const char*>(&attribute), sizeof(attribute));
    }

    void create_test_obj_file(const std::string& filename) {
        std::ofstream file(filename);
        file << "# Test OBJ file\n";
        file << "v 0.0 0.0 0.0\n";
        file << "v 10.0 0.0 0.0\n";
        file << "v 10.0 10.0 0.0\n";
        file << "v 0.0 10.0 0.0\n";
        file << "f 1 2 3 4\n";
    }

    void create_test_3mf_file(const std::string& filename) {
        // Simplified 3MF creation (would use zip library in production)
        std::filesystem::create_directories(filename + "_temp");
        std::ofstream model(std::filesystem::path(filename + "_temp") / "3D/3dmodel.model");
        model << "<?xml version=\"1.0\"?><model><resources><object id=\"1\"><mesh><vertices><vertex x=\"0\" y=\"0\" z=\"0\"/><vertex x=\"10\" y=\"0\" z=\"0\"/><vertex x=\"10\" y=\"10\" z=\"0\"/></vertices><triangles><triangle v1=\"0\" v2=\"1\" v3=\"2\"/></triangles></mesh></object></resources><build><item objectid=\"1\"/></build></model>";
        model.close();
        std::filesystem::rename(filename + "_temp", filename);
    }

    void generate_performance_report(std::chrono::milliseconds slice_time,
                                    std::chrono::milliseconds gcode_time,
                                    size_t initial_memory, size_t slice_memory,
                                    size_t total_memory, size_t vertices,
                                    size_t faces, size_t layers, size_t gcode_length) {
        std::ofstream report(std::filesystem::path(test_dir_) / "performance_report.txt");
        report << "TurboSnail Integration Test Performance Report\n";
        report << "=============================================\n\n";
        report << "Mesh Statistics:\n";
        report << "  Vertices: " << vertices << "\n";
        report << "  Faces: " << faces << "\n";
        report << "  Generated Layers: " << layers << "\n\n";
        report << "Performance Metrics:\n";
        report << "  Slicing Time: " << slice_time.count() << " ms\n";
        report << "  G-code Generation Time: " << gcode_time.count() << " ms\n";
        report << "  Total Processing Time: " << (slice_time + gcode_time).count() << " ms\n\n";
        report << "Memory Usage:\n";
        report << "  Initial: " << initial_memory / (1024 * 1024) << " MB\n";
        report << "  After Slicing: " << slice_memory / (1024 * 1024) << " MB\n";
        report << "  Final: " << total_memory / (1024 * 1024) << " MB\n";
        report << "  Peak Memory Increase: " << (total_memory - initial_memory) / (1024 * 1024) << " MB\n\n";
        report << "Output Statistics:\n";
        report << "  G-code Length: " << gcode_length << " characters\n";
        report << "  G-code Efficiency: " << static_cast<double>(gcode_length) / faces << " chars/face\n";
        report.close();
    }

    size_t get_current_memory_usage() {
        PROCESS_MEMORY_COUNTERS pmc;
        if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) {
            return pmc.WorkingSetSize;
        }
        return 0;
    }

} // anonymous namespace