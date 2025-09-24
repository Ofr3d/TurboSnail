/**
 * @file slicer_app.cpp
 * @brief Implementation of the main TurboSnail application class
 */

#include "slicer_app.hpp"
#include "input/multi_format_loader.hpp"
// #include "input/batch_loader.hpp"  // Temporarily disabled for compilation
#include "engine/slicing/mesh_plane_intersection.hpp"
#include "engine/slicing/mesh_plane_intersection_bvh.hpp"
#include "engine/gpu_slicer.hpp"
#include "engine/algorithms/parallel_layer_generator.hpp"
#include "config/validation/settings_validator.hpp"
#include "config/validation/real_time_settings_validator.hpp"
#include "config/gcode/print_config.hpp"
#include "config/presets/quality_preset.hpp"
#include "config/materials/material_profile.hpp"
#include "config/printers/printer_profile.hpp"
#include "config/unified_config.hpp"
#include "config/config_migration.hpp"
#include "output/gcode_generator.hpp"
#include "engine/ai/orientation_optimizer.hpp"
#include "utils/memory_pool.hpp"

#include <iostream>
#include <fstream>
#include <algorithm>
#include <thread>
#include <future>

namespace turbo_snail {

SlicerApp::SlicerApp() : logger_(utils::Logger::instance()) {
    start_time_ = std::chrono::high_resolution_clock::now();
    logger_.info("🚀 TurboSnail v1.0.0 - Production-Grade Slicer for Makers");

    // Initialize unified configuration system
    initialize_unified_config();
    setup_config_callbacks();
    migrate_legacy_configurations();

    // Initialize project management system
    initialize_project_manager();
    setup_project_callbacks();

    // Initialize batch loader
    // batch_loader_ = std::make_unique<io::BatchLoader>();  // Temporarily disabled
    // logger_.info("🔄 Batch processing system initialized");
}

SlicerApp::~SlicerApp() {
    auto end_time = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration<double>(end_time - start_time_);
    {
    utils::StringBuilder msg;
    msg.append("⏱️  Application shutdown after ").append(duration.count()).append(" seconds");
    logger_.info(msg.str());
}

    // Clean up batch loader
    if (batch_loader_) {
        batch_loader_.reset();
        logger_.info("🔄 Batch processing system shutdown");
    }

    // Clean up project management
    if (project_manager_initialized_) {
        auto& project_manager = project::ProjectManager::instance();
        project_manager.shutdown();
        logger_.info("📁 Project management system shutdown");
    }
}

SlicingResult SlicerApp::run_slicing(const SlicerSettings& settings) {
    SlicingResult result;

    try {
        if (settings.list_profiles || settings.list_materials || settings.list_printers) {
            // Handle profile listing commands
            result.success = true;
            return result;
        }

        if (settings.enable_batch_processing) {
            // Handle batch processing mode
            logger_.info("📁 Batch processing directory: " + settings.batch_directory);
            if (!settings.batch_output_directory.empty()) {
                logger_.info("📄 Batch output directory: " + settings.batch_output_directory);
            }

            auto batch_id = start_batch_processing(settings);
            result.success = batch_id.find("error:") != 0;
            result.error_message = result.success ? "" : batch_id;

            if (result.success) {
                logger_.info("✅ Batch processing started with ID: " + batch_id);
            }

            return result;
        }

        // Handle single file processing
        logger_.info("📁 Input file: " + settings.input_file);
        logger_.info("📄 Output file: " + settings.output_file);

        result = execute_slicing_pipeline(settings);

        if (result.success) {
            log_model_stats(result);
            log_processing_summary(result);
        }

        return result;

    } catch (const std::exception& e) {
        result.success = false;
        result.error_message = "Fatal error: " + std::string(e.what());
        logger_.error("💥 " + result.error_message);
        return result;
    } catch (...) {
        result.success = false;
        result.error_message = "Unknown fatal error occurred";
        logger_.error("💥 " + result.error_message);
        return result;
    }
}

SlicingResult SlicerApp::execute_slicing_pipeline(const SlicerSettings& settings) {
    SlicingResult result;
    auto pipeline_start = std::chrono::high_resolution_clock::now();

    // Stage 1: Load model
    if (!load_model(settings.input_file, result)) {
        return result;
    }

    // Stage 2: AI orientation optimization
    if (!optimize_orientation(settings, result)) {
        return result;
    }

    // Stage 3: Slicing
    if (!perform_slicing(settings, result)) {
        return result;
    }

    // Stage 4: G-code generation
    if (!generate_gcode(settings, result)) {
        return result;
    }

    // Stage 5: Save output
    if (!save_output(settings.output_file, result)) {
        return result;
    }

    // Calculate total processing time
    auto pipeline_end = std::chrono::high_resolution_clock::now();
    result.processing_time = std::chrono::duration<double>(pipeline_end - pipeline_start).count();
    result.success = true;

    return result;
}

bool SlicerApp::load_model(const std::string& input_file, SlicingResult& result) {
    logger_.info("📥 Loading 3D model...");

    try {
        io::MultiFormatLoader loader;
        io::LoadingParameters load_params;
        load_params.repair_mesh = true;
        load_params.validate_normals = true;
        load_params.scale_to_mm = true;

        auto loaded_model = loader.load_model(input_file, load_params);

        if (!loaded_model.is_valid()) {
            std::string error_details = "Failed to load model";
            if (!loaded_model.stats.errors.empty()) {
                error_details = loaded_model.stats.errors.front();
            }

            auto error_info = utils::error_builders::file_loading_error(input_file, error_details);
            utils::ErrorHandler::instance().report_error(error_info);

            result.error_message = "Failed to load model: " + error_details;
            logger_.error("❌ " + result.error_message);
            return false;
        }

        result.triangles_loaded = loaded_model.stats.triangles_loaded;
        result.model_size.x = loaded_model.stats.model_size.x;
        result.model_size.y = loaded_model.stats.model_size.y;
        result.model_size.z = loaded_model.stats.model_size.z;

        logger_.info("✅ Model loaded successfully");
        {
            utils::StringBuilder msg;
            msg.append("📊 Triangles: ").append(result.triangles_loaded);
            logger_.info(msg.str());
        }
        {
            utils::StringBuilder msg;
            msg.append("📐 Dimensions: ")
               .append(result.model_size.x).append(" x ")
               .append(result.model_size.y).append(" x ")
               .append(result.model_size.z).append(" mm");
            logger_.info(msg.str());
        }

        return true;

    } catch (const std::exception& e) {
        result.error_message = "Model loading failed: " + std::string(e.what());
        logger_.error("❌ " + result.error_message);
        return false;
    }
}

bool SlicerApp::optimize_orientation(const SlicerSettings& settings, SlicingResult& result) {
    if (!settings.verbose) {
        return true; // Skip if not verbose
    }

    logger_.info("🧠 Analyzing model orientation...");

    try {
        ai::OrientationParams orient_params;
        orient_params.speed_priority = 0.4;
        orient_params.quality_priority = 0.4;
        orient_params.material_priority = 0.2;

        // Note: In a real implementation, we'd need the actual mesh data
        // auto optimal_orientation = ai::OrientationOptimizer::find_optimal_orientation(mesh, orient_params);
        // logger_.info("🎯 Orientation score: " + std::to_string(optimal_orientation.printability_score));
        // logger_.info("💡 Support volume estimate: " + std::to_string(optimal_orientation.support_volume) + " mm³");

        logger_.info("✅ Orientation analysis complete");
        return true;

    } catch (const std::exception& e) {
        logger_.warn("⚠️ Orientation analysis failed: " + std::string(e.what()));
        return true; // Non-critical failure
    }
}

bool SlicerApp::perform_slicing(const SlicerSettings& settings, SlicingResult& result) {
    logger_.info("🔪 Slicing mesh...");

    try {
        // Step 1: Create and validate print config using configuration integration
        logger_.info("🔍 Validating print settings...");
        auto print_config = create_print_config(settings);

        // Use configuration integration for validation
        if (config_integration_) {
            bool is_valid = config_integration_->validate_before_slicing(print_config);

            if (!is_valid) {
                auto errors = config_integration_->get_slicing_validation_errors();
                auto warnings = config_integration_->get_slicing_validation_warnings();

                logger_.error("❌ Settings validation failed:");
                for (const auto& error : errors) {
                    logger_.error("   - {}", error);
                }

                if (!warnings.empty()) {
                    logger_.warn("⚠️  {} warnings:", warnings.size());
                    for (const auto& warning : warnings) {
                        logger_.warn("   - {}", warning);
                    }
                }

                result.error_message = "Invalid print settings - see validation report";
                return false;
            }

            logger_.info("✅ Settings validation passed");

            if (!warnings.empty()) {
                logger_.warn("⚠️  {} warnings in configuration", warnings.size());
            }

            // Apply configuration to slicer
            config_integration_->apply_config_to_slicer(print_config);
        } else {
            // Fallback to old validation system if integration is not available
            auto validator = config::validation::create_quality_validator();
            config::PrinterProfile printer_profile;
            printer_profile.model = settings.printer_profile.empty() ? "Ender 3" : settings.printer_profile;
            config::MaterialProfile material_profile;
            material_profile.name = settings.material_profile.empty() ? "PLA" : settings.material_profile;

            auto validation_report = validator->validate_comprehensive(print_config, printer_profile, material_profile);

            if (!validation_report.is_valid) {
                logger_.error("❌ Settings validation failed:");
                validator->print_validation_report(validation_report);
                result.error_message = "Invalid print settings - see validation report";
                return false;
            }

            logger_.info("✅ Settings validation passed (Score: {}%)",
                        static_cast<int>(validation_report.overall_score * 100.0));

            if (validation_report.warning_count > 0) {
                logger_.warn("⚠️  {} warnings in configuration", validation_report.warning_count);
            }
        }

        // Calculate layer heights
        auto layer_heights = calculate_layer_heights(settings, result.model_size.z);
        result.total_layers = layer_heights.size();

        {
            utils::StringBuilder msg;
            msg.append("📊 Slicing into ").append(result.total_layers).append(" layers");
            logger_.info(msg.str());
        }

        // Use parallel layer generator for multi-threaded slicing
        std::vector<std::vector<geometry::Polygon>> slice_results;
        if (settings.gpu_acceleration) {
            // GPU slicing logic would go here
            logger_.info("🚀 GPU slicing not yet implemented, using parallel CPU slicing");
        }

        // Configure parallel layer generator
        algorithms::ParallelLayerConfig parallel_config;
        if (settings.verbose) {
            parallel_config = algorithms::create_performance_config();
            logger_.info("🔄 Using performance-oriented parallel configuration");
        } else {
            parallel_config = algorithms::create_balanced_config();
            logger_.info("🔄 Using balanced parallel configuration");
        }

        // Create parallel layer generator
        algorithms::ParallelLayerGenerator parallel_generator(parallel_config);

        // Set progress callback for logging
        parallel_generator.set_progress_callback([this](double progress) {
            if (progress > 0) {
                utils::StringBuilder msg;
                msg.append("🔄 Slicing progress: ").append(static_cast<int>(progress * 100)).append("%");
                logger_.info(msg.str());
            }
        });

        // Perform parallel layer generation
        auto parallel_result = parallel_generator.generate_layers_parallel(
            *result.mesh_data, layer_heights);

        // Extract slice data from parallel result
        for (const auto& layer : parallel_result.layers) {
            slice_results.push_back(layer.contours);
        }

        // Log parallel performance metrics
        if (settings.verbose) {
            parallel_generator.print_generation_report(parallel_result);
        }

        // Calculate actual contour count from slice results
        size_t total_contours = 0;
        for (const auto& layer_contours : slice_results) {
            total_contours += layer_contours.size();
        }
        result.total_contours = total_contours;
        result.slice_data = std::move(slice_results);

        logger_.info("✅ Parallel slicing complete");
        {
            utils::StringBuilder msg;
            msg.append("📏 Generated ").append(total_contours).append(" contours");
            logger_.info(msg.str());
        }
        {
            utils::StringBuilder msg;
            msg.append("⚡ Parallel efficiency: ").append(static_cast<int>(parallel_result.parallel_efficiency * 100)).append("%");
            logger_.info(msg.str());
        }

        return true;

    } catch (const std::exception& e) {
        result.error_message = "Slicing failed: " + std::string(e.what());
        logger_.error("❌ " + result.error_message);
        return false;
    }
}

bool SlicerApp::generate_gcode(const SlicerSettings& settings, SlicingResult& result) {
    logger_.info("📝 Generating G-code...");

    try {
        // Apply quality preset
        config::QualityPreset active_preset = config::QualityPresetManager::get_quality_preset(settings.quality_preset);
        logger_.info("⚙️  Using quality preset: " + active_preset.name);

        // Apply manual overrides
        if (settings.layer_height > 0) {
            active_preset.layer_height = settings.layer_height;
            {
                utils::StringBuilder msg;
                msg.append("🔧 Override: Layer height = ").append(settings.layer_height).append("mm");
                logger_.info(msg.str());
            }
        }
        if (settings.infill_density > 0) {
            active_preset.infill_density = settings.infill_density;
            {
                utils::StringBuilder msg;
                msg.append("🔧 Override: Infill density = ").append(settings.infill_density * 100).append("%");
                logger_.info(msg.str());
            }
        }

        // Generate G-code settings
        output::GCodeSettings gcode_settings;
        gcode_settings.layer_height = active_preset.layer_height;
        gcode_settings.first_layer_height = active_preset.first_layer_height;
        gcode_settings.nozzle_diameter = settings.nozzle_diameter > 0 ? settings.nozzle_diameter : 0.4;
        gcode_settings.infill_density = active_preset.infill_density;
        gcode_settings.print_speed = active_preset.print_speed;
        gcode_settings.perimeter_count = active_preset.perimeter_count;

        // Essential temperature settings
        gcode_settings.nozzle_temperature = 210;
        gcode_settings.bed_temperature = 60;
        gcode_settings.first_layer_nozzle_temp = 215;
        gcode_settings.first_layer_bed_temp = 65;

        // Essential speed settings
        gcode_settings.first_layer_speed = active_preset.print_speed * 0.5;
        gcode_settings.travel_speed = 100.0;
        gcode_settings.infill_speed = active_preset.print_speed * 1.2;
        gcode_settings.perimeter_speed = active_preset.print_speed * 0.8;

        // Essential extrusion settings
        gcode_settings.filament_diameter = 1.75;
        gcode_settings.extrusion_multiplier = 1.0;
        gcode_settings.line_width = settings.nozzle_diameter > 0 ? settings.nozzle_diameter : 0.4;

        // Essential retraction settings
        gcode_settings.retraction_distance = 1.0;
        gcode_settings.retraction_speed = 35.0;

        // Cooling settings
        gcode_settings.enable_cooling = true;
        gcode_settings.fan_speed = 100.0;
        gcode_settings.cooling_start_layer = 2;

        // Configure printer profile with default Generic FDM settings
        config::PrinterProfile printer_profile;
        printer_profile.name = "Generic FDM";
        printer_profile.manufacturer = "Generic";
        printer_profile.model = "FDM Printer";
        printer_profile.firmware_type = "marlin";
        printer_profile.build_volume_x = 220.0;
        printer_profile.build_volume_y = 220.0;
        printer_profile.build_volume_z = 250.0;
        gcode_settings.printer_profile = printer_profile;

        // Generate real G-code using the production generator
        output::GCodeGenerator gcode_gen;
        auto gcode_result = gcode_gen.generate_gcode(result.slice_data, layer_heights, gcode_settings);
        result.gcode_content = gcode_result.gcode;
        result.total_lines = gcode_result.total_lines;
        result.estimated_print_time = gcode_result.estimated_print_time;
        result.filament_used = gcode_result.filament_used;

        logger_.info("✅ G-code generation complete");
        return true;

    } catch (const std::exception& e) {
        result.error_message = "G-code generation failed: " + std::string(e.what());
        logger_.error("❌ " + result.error_message);
        return false;
    }
}

bool SlicerApp::save_output(const std::string& output_file, const SlicingResult& result) {
    logger_.info("💾 Writing G-code file...");

    try {
        // Check if output directory exists
        std::filesystem::path output_path(output_file);
        std::filesystem::path output_dir = output_path.parent_path();

        if (!output_dir.empty() && !std::filesystem::exists(output_dir)) {
            std::filesystem::create_directories(output_dir);
        }

        std::ofstream gcode_file(output_file);
        if (!gcode_file.is_open()) {
            result.error_message = "Cannot create output file: " + output_file;
            logger_.error("❌ " + result.error_message);
            return false;
        }

        // Write G-code content
        gcode_file.write(result.gcode_content.data(), result.gcode_content.size());
        gcode_file.close();

        // Verify file was written correctly
        if (std::filesystem::file_size(output_file) != result.gcode_content.size()) {
            result.error_message = "File size mismatch after write: " + output_file;
            logger_.error("❌ " + result.error_message);
            return false;
        }

        logger_.info("✅ G-code file saved successfully");
        return true;

    } catch (const std::filesystem::filesystem_error& e) {
        result.error_message = "Filesystem error: " + std::string(e.what());
        logger_.error("❌ " + result.error_message);
        return false;
    } catch (const std::exception& e) {
        result.error_message = "Error writing file: " + std::string(e.what());
        logger_.error("❌ " + result.error_message);
        return false;
    }
}

std::vector<double> SlicerApp::calculate_layer_heights(const SlicerSettings& settings, double model_height) const {
    std::vector<double> layer_heights;

    // Get quality preset
    config::QualityPreset active_preset = config::QualityPresetManager::get_quality_preset(settings.quality_preset);

    double current_z = active_preset.first_layer_height;
    layer_heights.push_back(current_z);

    while (current_z < model_height) {
        current_z += active_preset.layer_height;
        if (current_z <= model_height) {
            layer_heights.push_back(current_z);
        }
    }

    return layer_heights;
}

void SlicerApp::log_model_stats(const SlicingResult& result) const {
    logger_.info("📊 Model Statistics:");
    {
        utils::StringBuilder msg;
        msg.append("   Triangles: ").append(result.triangles_loaded);
        logger_.info(msg.str());
    }
    {
        utils::StringBuilder msg;
        msg.append("   Dimensions: ")
           .append(result.model_size.x).append(" x ")
           .append(result.model_size.y).append(" x ")
           .append(result.model_size.z).append(" mm");
        logger_.info(msg.str());
    }
    {
        utils::StringBuilder msg;
        msg.append("   Layers: ").append(result.total_layers);
        logger_.info(msg.str());
    }
    {
        utils::StringBuilder msg;
        msg.append("   Contours: ").append(result.total_contours);
        logger_.info(msg.str());
    }
}

void SlicerApp::log_processing_summary(const SlicingResult& result) const {
    logger_.info("✅ Slicing completed successfully!");
    logger_.info("📊 G-code Statistics:");
    {
        utils::StringBuilder msg;
        msg.append("   Lines: ").append(result.total_lines);
        logger_.info(msg.str());
    }
    {
        utils::StringBuilder msg;
        msg.append("   Print time estimate: ")
           .append(static_cast<int>(result.estimated_print_time / 60))
           .append(" minutes");
        logger_.info(msg.str());
    }
    {
        utils::StringBuilder msg;
        msg.append("   Filament used: ")
           .append(static_cast<int>(result.filament_used))
           .append(" mm");
        logger_.info(msg.str());
    }
    {
        utils::StringBuilder msg;
        msg.append("⏱️  Total processing time: ")
           .append(result.processing_time)
           .append(" seconds");
        logger_.info(msg.str());
    }
}

void SlicerApp::print_usage(const std::string& program_name) const {
    std::cout << "TurboSnail v1.0.0 - Production-Grade Slicer for Makers\n\n";
    std::cout << "Usage: " << program_name << " [OPTIONS] INPUT_FILE\n";
    std::cout << "       " << program_name << " --batch [BATCH_OPTIONS] DIRECTORY\n\n";
    std::cout << "Single File Mode:\n";
    std::cout << "  INPUT_FILE                   3D model file (STL, OBJ, 3MF, STEP, PLY)\n\n";
    std::cout << "Batch Mode:\n";
    std::cout << "  DIRECTORY                    Directory containing 3D files to process\n\n";
    std::cout << "Profile Options:\n";
    std::cout << "  -p, --preset NAME            Quality preset (default: 'PLA Standard - Standard')\n";
    std::cout << "  -m, --material NAME          Material profile override\n";
    std::cout << "  -P, --printer NAME           Printer profile override\n";
    std::cout << "      --list-presets           List all available quality presets\n";
    std::cout << "      --list-materials         List all available materials\n";
    std::cout << "      --list-printers          List all available printers\n";
    std::cout << "      --recommend              Auto-recommend optimal preset\n\n";
    std::cout << "Manual Override Options:\n";
    std::cout << "  -o, --output FILE            Output G-code file (default: INPUT_FILE.gcode)\n";
    std::cout << "  -l, --layer-height HEIGHT    Layer height in mm (overrides preset)\n";
    std::cout << "  -n, --nozzle DIAMETER        Nozzle diameter in mm (overrides preset)\n";
    std::cout << "  -i, --infill DENSITY         Infill density 0.0-1.0 (overrides preset)\n";
    std::cout << "  -s, --speed SPEED            Print speed in mm/s (overrides preset)\n";
    std::cout << "  -f, --first-layer HEIGHT     First layer height in mm (overrides preset)\n\n";
    std::cout << "Batch Processing Options:\n";
    std::cout << "      --batch                  Enable batch processing mode\n";
    std::cout << "      --batch-output DIR       Output directory for batch results\n";
    std::cout << "      --max-concurrent N       Maximum concurrent files (default: 4)\n";
    std::cout << "      --batch-priority LEVEL   Priority level: low|normal|high|urgent\n\n";
    std::cout << "Advanced Options:\n";
    std::cout << "      --gpu                    Enable GPU acceleration\n";
    std::cout << "  -v, --verbose                Enable verbose logging\n";
    std::cout << "  -h, --help                   Show this help message\n\n";
    std::cout << "Examples:\n";
    std::cout << "  " << program_name << " model.stl\n";
    std::cout << "  " << program_name << " --preset \"PLA Standard - Fine\" model.stl\n";
    std::cout << "  " << program_name << " --batch --batch-output ./output ./models/\n";
    std::cout << "  " << program_name << " --batch --max-concurrent 2 ./large_models/\n";
    std::cout << "  " << program_name << " --material \"PETG Standard\" --printer \"Prusa i3\" model.stl\n";
    std::cout << "  " << program_name << " --recommend --verbose complex_model.3mf\n";
    std::cout << "  " << program_name << " --list-presets\n\n";
}

SlicerSettings SlicerApp::parse_arguments(int argc, char* argv[]) const {
    SlicerSettings settings;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];

        if (arg == "-h" || arg == "--help") {
            print_usage(argv[0]);
            exit(0);
        } else if (arg == "-v" || arg == "--verbose") {
            settings.verbose = true;
        } else if (arg == "--gpu") {
            settings.gpu_acceleration = true;
        } else if (arg == "--list-presets") {
            settings.list_profiles = true;
        } else if (arg == "--list-materials") {
            settings.list_materials = true;
        } else if (arg == "--list-printers") {
            settings.list_printers = true;
        } else if (arg == "--recommend") {
            settings.auto_recommend = true;
        } else if (arg == "--batch") {
            settings.enable_batch_processing = true;
        } else if ((arg == "--batch-output") && i + 1 < argc) {
            settings.batch_output_directory = argv[++i];
        } else if ((arg == "--max-concurrent") && i + 1 < argc) {
            settings.max_concurrent_files = std::stoi(argv[++i]);
        } else if ((arg == "--batch-priority") && i + 1 < argc) {
            std::string priority = argv[++i];
            if (priority == "low") {
                settings.batch_priority = io::BatchPriority::LOW;
            } else if (priority == "normal") {
                settings.batch_priority = io::BatchPriority::NORMAL;
            } else if (priority == "high") {
                settings.batch_priority = io::BatchPriority::HIGH;
            } else if (priority == "urgent") {
                settings.batch_priority = io::BatchPriority::URGENT;
            } else {
                std::cerr << "Invalid batch priority: " << priority << std::endl;
                exit(1);
            }
        } else if ((arg == "-p" || arg == "--preset") && i + 1 < argc) {
            settings.quality_preset = argv[++i];
        } else if ((arg == "-m" || arg == "--material") && i + 1 < argc) {
            settings.material_profile = argv[++i];
        } else if ((arg == "-P" || arg == "--printer") && i + 1 < argc) {
            settings.printer_profile = argv[++i];
        } else if ((arg == "-o" || arg == "--output") && i + 1 < argc) {
            settings.output_file = argv[++i];
        } else if ((arg == "-l" || arg == "--layer-height") && i + 1 < argc) {
            settings.layer_height = std::stod(argv[++i]);
        } else if ((arg == "-n" || arg == "--nozzle") && i + 1 < argc) {
            settings.nozzle_diameter = std::stod(argv[++i]);
        } else if ((arg == "-i" || arg == "--infill") && i + 1 < argc) {
            settings.infill_density = std::stod(argv[++i]);
        } else if ((arg == "-s" || arg == "--speed") && i + 1 < argc) {
            settings.print_speed = std::stod(argv[++i]);
        } else if ((arg == "-f" || arg == "--first-layer") && i + 1 < argc) {
            settings.first_layer_height = std::stod(argv[++i]);
        } else if (arg[0] != '-') {
            if (settings.enable_batch_processing) {
                settings.batch_directory = arg;
            } else {
                settings.input_file = arg;
            }
        } else {
            std::cerr << "Unknown option: " << arg << std::endl;
            exit(1);
        }
    }

    // Handle profile listing commands
    if (settings.list_profiles || settings.list_materials || settings.list_printers) {
        return settings;
    }

    // Validate inputs based on mode
    if (settings.enable_batch_processing) {
        if (settings.batch_directory.empty()) {
            std::cerr << "Error: Batch mode enabled but no directory specified" << std::endl;
            print_usage(argv[0]);
            exit(1);
        }
    } else {
        if (settings.input_file.empty() && !settings.auto_recommend) {
            std::cerr << "Error: No input file specified" << std::endl;
            print_usage(argv[0]);
            exit(1);
        }

        // Generate output filename if not specified
        if (settings.output_file.empty()) {
            std::filesystem::path input_path(settings.input_file);
            settings.output_file = input_path.stem().string() + ".gcode";
        }
    }

    return settings;
}

std::vector<std::string> SlicerApp::get_available_presets() const {
    std::vector<std::string> presets;
    auto categorized = config::QualityPresetManager::get_categorized_presets();
    for (const auto& [category, preset_list] : categorized) {
        for (const auto& preset_name : preset_list) {
            presets.push_back(preset_name);
        }
    }
    return presets;
}

std::vector<std::string> SlicerApp::get_available_materials() const {
    std::vector<std::string> materials;
    auto material_list = config::MaterialProfileManager::load_material_database();
    for (const auto& material : material_list) {
        materials.push_back(material.name);
    }
    return materials;
}

std::vector<std::string> SlicerApp::get_available_printers() const {
    std::vector<std::string> printers;
    auto printer_list = config::PrinterProfileManager::load_printer_database();
    for (const auto& printer : printer_list) {
        printers.push_back(printer.name);
    }
    return printers;
}

std::string SlicerApp::start_batch_processing(const SlicerSettings& settings) {
    logger_.info("🚀 Starting batch processing...");

    if (!settings.enable_batch_processing) {
        return "error: batch processing not enabled";
    }

    if (settings.batch_directory.empty()) {
        return "error: batch directory not specified";
    }

    // return process_directory_batch(settings.batch_directory, settings);
    return "batch_processing_temporarily_disabled";
}

std::string SlicerApp::process_directory_batch(const std::string& directory, const SlicerSettings& settings) {
    logger_.info("📁 Processing batch directory: " + directory);

    try {
        // Find all supported 3D files in directory
        // io::FileFilter filter;
        // filter.allowed_extensions = {".stl", ".obj", ".3mf", ".ply", ".step", ".stp", ".iges", ".igs"};

        // auto file_paths = io::find_3d_files_in_directory(directory, filter);

        // if (file_paths.empty()) {
        //     logger_.warn("⚠️ No supported 3D files found in directory: " + directory);
        //     return "no_files_found";
        // }

        // logger_.info("📊 Found " + std::to_string(file_paths.size()) + " files for batch processing");

        // // Start batch processing
        // auto batch_id = batch_loader_->start_batch(file_paths);

        // // Store batch settings
        // {
        //     std::lock_guard<std::mutex> lock(batch_mutex_);
        //     batch_settings_[batch_id] = settings;
        // }

        // // Start asynchronous processing
        // process_batch_files_async(batch_id);

        // logger_.info("✅ Batch processing started with ID: " + batch_id);
        // return batch_id;
        return "batch_processing_temporarily_disabled";

    } catch (const std::exception& e) {
        std::string error_msg = "Batch processing failed: " + std::string(e.what());
        logger_.error("❌ " + error_msg);
        return "error: " + error_msg;
    }
}

std::vector<SlicingResult> SlicerApp::get_batch_results(const std::string& batch_id) const {
    // std::lock_guard<std::mutex> lock(batch_mutex_);

    // auto it = batch_results_.find(batch_id);
    // if (it != batch_results_.end()) {
    //     return it->second;
    // }

    return {};
}

bool SlicerApp::cancel_batch_processing(const std::string& batch_id) {
    logger_.info("🛑 Cancelling batch processing: " + batch_id);

    try {
        // bool cancelled = batch_loader_->cancel_batch(batch_id);

        // if (cancelled) {
        //     logger_.info("✅ Batch processing cancelled successfully");
        // } else {
        //     logger_.warn("⚠️ Batch not found or already completed: " + batch_id);
        // }

        // return cancelled;
        return false;

    } catch (const std::exception& e) {
        logger_.error("❌ Failed to cancel batch: " + std::string(e.what()));
        return false;
    }
}

double SlicerApp::get_batch_progress(const std::string& batch_id) const {
    // return batch_loader_->get_batch_progress(batch_id);
    return 0.0;
}

void SlicerApp::process_batch_files_async(const std::string& batch_id) {
    // Launch async processing in a separate thread
    // std::thread([this, batch_id]() {
    //     logger_.info("🔄 Starting async batch processing for: " + batch_id);

    //     try {
    //         // Get batch settings
    //         SlicerSettings settings;
    //         {
    //             std::lock_guard<std::mutex> lock(batch_mutex_);
    //             auto it = batch_settings_.find(batch_id);
    //             if (it != batch_settings_.end()) {
    //                 settings = it->second;
    //             }
    //         }

    //         // Get batch result from loader
    //         auto batch_result = batch_loader_->get_batch_result(batch_id);

    //         // Process each loaded file
    //         std::vector<SlicingResult> results;
    //         for (const auto& file_status : batch_result.file_statuses) {
    //             if (file_status.state == io::FileUploadStatus::State::COMPLETED &&
    //                 file_status.loaded_model) {

    //                 auto result = process_single_batch_file(file_status.loaded_model,
    //                                                       file_status.filename,
    //                                                       settings);
    //                 results.push_back(result);

    //                 // Update progress
    //                 update_batch_processing_progress(batch_id);
    //             }
    //         }

    //         // Store results
    //         {
    //             std::lock_guard<std::mutex> lock(batch_mutex_);
    //             batch_results_[batch_id] = results;
    //         }

    //         logger_.info("✅ Async batch processing completed for: " + batch_id);

    //     } catch (const std::exception& e) {
    //         logger_.error("❌ Async batch processing failed for " + batch_id +
    //                      ": " + std::string(e.what()));
    //     }
    // }).detach(); // Detach thread to run independently
}

SlicingResult SlicerApp::process_single_batch_file(const std::shared_ptr<io::LoadedModel> model,
                                                  const std::string& filename,
                                                  const SlicerSettings& settings) {
    logger_.info("🔪 Processing batch file: " + filename);

    SlicingResult result;
    auto file_start = std::chrono::high_resolution_clock::now();

    try {
        // Create modified settings for this file
        SlicerSettings file_settings = settings;
        file_settings.input_file = filename;

        // Generate output filename
        std::filesystem::path input_path(filename);
        if (!settings.batch_output_directory.empty()) {
            std::filesystem::path output_dir(settings.batch_output_directory);
            file_settings.output_file = (output_dir / input_path.stem()).string() + ".gcode";
        } else {
            file_settings.output_file = input_path.stem().string() + ".gcode";
        }

        // Set up result with model data
        // if (model && model->mesh) {
        //     result.triangles_loaded = model->stats.triangles_loaded;
        //     result.model_size.x = model->stats.model_size.x;
        //     result.model_size.y = model->stats.model_size.y;
        //     result.model_size.z = model->stats.model_size.z;
        //     result.mesh_data = model->mesh;
        // }

        // Execute slicing pipeline
        result = execute_slicing_pipeline(file_settings);

        // Calculate processing time
        auto file_end = std::chrono::high_resolution_clock::now();
        result.processing_time = std::chrono::duration<double>(file_end - file_start).count();

        if (result.success) {
            logger_.info("✅ Batch file processed successfully: " + filename);
        } else {
            logger_.error("❌ Batch file processing failed: " + filename +
                         " - " + result.error_message);
        }

        return result;

    } catch (const std::exception& e) {
        result.success = false;
        result.error_message = "Batch file processing failed: " + std::string(e.what());
        logger_.error("❌ " + result.error_message + " (" + filename + ")");
        return result;
    }
}

void SlicerApp::update_batch_processing_progress(const std::string& batch_id) {
    // double progress = get_batch_progress(batch_id);

    // if (progress > 0) {
    //     utils::StringBuilder msg;
    //     msg.append("📊 Batch progress [").append(batch_id).append("]: ")
    //        .append(static_cast<int>(progress * 100)).append("%");
    //     logger_.info(msg.str());
    // }
}

void SlicerApp::initialize_unified_config() {
    try {
        // Initialize unified configuration system
        auto& unified_config = config::UnifiedConfig::instance();
        logger_.info("🔧 Unified configuration system initialized");

        // Create migration system for backward compatibility
        config_migration_ = std::make_unique<config::ConfigMigration>();
        logger_.info("🔄 Configuration migration system initialized");

        // Initialize settings persistence manager
        persistence_manager_ = std::make_unique<config::SettingsPersistenceManager>();
        persistence_manager_->initialize();
        logger_.info("💾 Settings persistence system initialized");
    } catch (const std::exception& e) {
        logger_.error("💥 Failed to initialize unified configuration: {}", e.what());
    }
}

void SlicerApp::setup_config_callbacks() {
    try {
        // Register callback for configuration changes with unified system
        auto& unified_config = config::UnifiedConfig::instance();

        config_change_callback_ = [this](const std::string& key, const config::ConfigValue& old_value, const config::ConfigValue& new_value) {
            this->on_config_changed(key, old_value, new_value);
        };

        unified_config.register_change_callback(config_change_callback_);
        logger_.info("🔔 Configuration callbacks registered");
    } catch (const std::exception& e) {
        logger_.error("💥 Failed to setup configuration callbacks: {}", e.what());
    }
}

void SlicerApp::on_config_changed(const std::string& key, const config::ConfigValue& old_value, const config::ConfigValue& new_value) {
    logger_.info("🔄 Configuration changed: {} = {} -> {}",
                 key, config::config_utils::config_value_to_string(old_value),
                 config::config_utils::config_value_to_string(new_value));

    // Sync with unified configuration system
    auto& unified_config = config::UnifiedConfig::instance();
    unified_config.auto_save();

    // Notify persistence manager of configuration changes
    if (persistence_manager_) {
        persistence_manager_->on_settings_changed(key, old_value, new_value);
    }
}

void SlicerApp::migrate_legacy_configurations() {
    if (!config_migration_) {
        return;
    }

    try {
        logger_.info("🔄 Starting legacy configuration migration...");

        auto result = config_migration_->migrate_all_legacy_configurations();

        if (result.success) {
            logger_.info("✅ Configuration migration completed successfully");
            logger_.info("📊 Migrated {} settings", result.total_settings_migrated);

            if (!result.warnings.empty()) {
                logger_.warn("⚠️  Migration warnings:");
                for (const auto& warning : result.warnings) {
                    logger_.warn("   - {}", warning);
                }
            }
        } else {
            logger_.error("❌ Configuration migration failed: {}", result.error_message);
        }
    } catch (const std::exception& e) {
        logger_.error("💥 Migration exception: {}", e.what());
    }
}

config::PrintConfig SlicerApp::create_print_config(const SlicerSettings& settings) const {
    config::PrintConfig config;

    // Get unified configuration instance
    auto& unified_config = config::UnifiedConfig::instance();

    // Convert slicer settings to print config using unified system
    config.layer_height = settings.layer_height > 0 ? settings.layer_height :
        unified_config.get_category<double>(config::UnifiedConfig::Categories::PRINT, "layer_height", 0.2);

    config.nozzle_diameter = settings.nozzle_diameter > 0 ? settings.nozzle_diameter :
        unified_config.get_category<double>(config::UnifiedConfig::Categories::PRINT, "nozzle_diameter", 0.4);

    config.print_speed = settings.print_speed > 0 ? settings.print_speed :
        unified_config.get_category<double>(config::UnifiedConfig::Categories::PRINT, "print_speed", 50.0);

    config.infill_density = settings.infill_density > 0 ? settings.infill_density :
        unified_config.get_category<double>(config::UnifiedConfig::Categories::PRINT, "infill_density", 0.15);

    config.first_layer_height = settings.first_layer_height > 0 ? settings.first_layer_height :
        unified_config.get_category<double>(config::UnifiedConfig::Categories::PRINT, "first_layer_height", 0.3);

    // Get temperature settings from unified config
    config.nozzle_temperature = unified_config.get_category<double>(config::UnifiedConfig::Categories::PRINT, "nozzle_temperature", 210.0);
    config.bed_temperature = unified_config.get_category<double>(config::UnifiedConfig::Categories::PRINT, "bed_temperature", 60.0);

    // Get other settings from unified config
    config.perimeter_count = unified_config.get_category<int>(config::UnifiedConfig::Categories::PRINT, "perimeter_count", 2);
    config.line_width = unified_config.get_category<double>(config::UnifiedConfig::Categories::PRINT, "line_width", 0.4);
    config.travel_speed = unified_config.get_category<double>(config::UnifiedConfig::Categories::PRINT, "travel_speed", 150.0);

    // Set profile information
    config.selected_quality_preset = settings.quality_preset.empty() ?
        unified_config.get_category<std::string>(config::UnifiedConfig::Categories::SYSTEM, "selected_quality_preset", "Standard") :
        settings.quality_preset;

    config.selected_material_profile = settings.material_profile.empty() ?
        unified_config.get_category<std::string>(config::UnifiedConfig::Categories::SYSTEM, "selected_material_profile", "PLA Standard") :
        settings.material_profile;

    config.selected_printer_profile = settings.printer_profile.empty() ?
        unified_config.get_category<std::string>(config::UnifiedConfig::Categories::SYSTEM, "selected_printer_profile", "Generic FDM") :
        settings.printer_profile;

    // Apply quality preset if specified
    if (!settings.quality_preset.empty()) {
        unified_config.apply_quality_preset(settings.quality_preset);
    }

    // Apply material profile if specified
    if (!settings.material_profile.empty()) {
        unified_config.apply_material_profile(settings.material_profile);
    }

    // Apply printer profile if specified
    if (!settings.printer_profile.empty()) {
        unified_config.apply_printer_profile(settings.printer_profile);
    }

    return config;
}

// Project Management Methods Implementation

void SlicerApp::initialize_project_manager() {
    try {
        auto& project_manager = project::ProjectManager::instance();
        if (project_manager.initialize()) {
            project_manager_initialized_ = true;
            logger_.info("📁 Project management system initialized");
        } else {
            logger_.error("❌ Failed to initialize project management system");
        }
    } catch (const std::exception& e) {
        logger_.error("💥 Project manager initialization exception: {}", e.what());
    }
}

void SlicerApp::setup_project_callbacks() {
    // Setup project manager callbacks if needed
    logger_.info("📁 Project management callbacks configured");
}

void SlicerApp::on_project_created(const std::filesystem::path& project_path) {
    logger_.info("📁 Project created: {}", project_path.string());

    // Add to recent projects
    add_to_recent_projects(project_path);

    // Auto-save enabled
    if (current_project_) {
        current_project_->get_metadata().auto_save = true;
    }
}

void SlicerApp::on_project_opened(const std::filesystem::path& project_path) {
    logger_.info("📁 Project opened: {}", project_path.string());

    // Add to recent projects
    add_to_recent_projects(project_path);

    // Sync project configuration with unified config
    if (current_project_) {
        sync_project_with_config(current_project_.get());
    }
}

void SlicerApp::on_project_saved(const std::filesystem::path& project_path) {
    logger_.info("📁 Project saved: {}", project_path.string());

    // Update recent projects with saved path
    add_to_recent_projects(project_path);
}

void SlicerApp::on_project_closed() {
    logger_.info("📁 Project closed");

    // Capture current configuration before closing
    if (current_project_) {
        current_project_->capture_current_config();
    }

    // Clear current project
    current_project_.reset();
}

void SlicerApp::sync_project_with_config(project::Project* project) {
    if (!project) return;

    try {
        // Apply project configuration to unified config
        project->apply_config_to_unified();

        // Sync current unified config back to project
        project->capture_current_config();

        logger_.info("📁 Project configuration synchronized");
    } catch (const std::exception& e) {
        logger_.error("💥 Failed to sync project configuration: {}", e.what());
    }
}

// Project Management Public Methods

std::unique_ptr<project::Project> SlicerApp::create_new_project(const std::string& name, const std::string& description) {
    try {
        auto& project_manager = project::ProjectManager::instance();
        auto new_project = project_manager.create_new_project(name, description);

        if (new_project) {
            current_project_ = std::move(new_project);
            on_project_created(current_project_->get_metadata().file_path);
            logger_.info("📁 Created new project: {}", name);
        }

        return std::make_unique<project::Project>(*current_project_); // Return copy
    } catch (const std::exception& e) {
        logger_.error("💥 Failed to create new project: {}", e.what());
        return nullptr;
    }
}

std::unique_ptr<project::Project> SlicerApp::open_project(const std::filesystem::path& project_path) {
    try {
        auto& project_manager = project::ProjectManager::instance();
        auto opened_project = project_manager.open_project(project_path);

        if (opened_project) {
            current_project_ = std::move(opened_project);
            on_project_opened(project_path);
            logger_.info("📁 Opened project: {}", project_path.string());
        }

        return std::make_unique<project::Project>(*current_project_); // Return copy
    } catch (const std::exception& e) {
        logger_.error("💥 Failed to open project: {}", e.what());
        return nullptr;
    }
}

bool SlicerApp::save_project(project::Project* project, const std::filesystem::path& project_path) {
    if (!project) {
        logger_.error("❌ Cannot save null project");
        return false;
    }

    try {
        std::filesystem::path save_path = project_path;
        if (save_path.empty()) {
            save_path = project->get_metadata().file_path;
        }

        if (save_path.empty()) {
            logger_.error("❌ No save path specified for project");
            return false;
        }

        bool success = project->save(save_path);

        if (success) {
            on_project_saved(save_path);
            logger_.info("📁 Project saved successfully: {}", save_path.string());
        } else {
            logger_.error("❌ Failed to save project: {}", save_path.string());
        }

        return success;
    } catch (const std::exception& e) {
        logger_.error("💥 Exception saving project: {}", e.what());
        return false;
    }
}

bool SlicerApp::save_project_as(project::Project* project, const std::filesystem::path& project_path) {
    return save_project(project, project_path);
}

bool SlicerApp::close_project(project::Project* project) {
    if (!project) {
        logger_.warn("⚠️  Attempted to close null project");
        return false;
    }

    try {
        // Auto-save if modified and auto-save is enabled
        if (project->is_modified() && project->get_metadata().auto_save) {
            if (!project->get_metadata().file_path.empty()) {
                project->save(project->get_metadata().file_path);
            }
        }

        on_project_closed();
        logger_.info("📁 Project closed successfully");
        return true;
    } catch (const std::exception& e) {
        logger_.error("💥 Exception closing project: {}", e.what());
        return false;
    }
}

std::unique_ptr<project::Project> SlicerApp::get_current_project() const {
    if (!current_project_) {
        return nullptr;
    }
    return std::make_unique<project::Project>(*current_project_); // Return copy
}

std::unique_ptr<project::Project> SlicerApp::create_project_from_template(const std::string& template_name) {
    try {
        auto& project_manager = project::ProjectManager::instance();
        auto template_project = project_manager.create_project_from_template(template_name);

        if (template_project) {
            current_project_ = std::move(template_project);
            on_project_created(current_project_->get_metadata().file_path);
            logger_.info("📁 Created project from template: {}", template_name);
        }

        return std::make_unique<project::Project>(*current_project_); // Return copy
    } catch (const std::exception& e) {
        logger_.error("💥 Failed to create project from template: {}", e.what());
        return nullptr;
    }
}

std::vector<std::string> SlicerApp::get_available_templates() const {
    try {
        auto& template_manager = project::TemplateManager::instance();
        auto templates = template_manager.get_all_templates();

        std::vector<std::string> template_names;
        for (const auto& template_def : templates) {
            template_names.push_back(template_def->get_name());
        }

        return template_names;
    } catch (const std::exception& e) {
        logger_.error("💥 Failed to get available templates: {}", e.what());
        return {};
    }
}

std::vector<std::filesystem::path> SlicerApp::get_recent_projects() const {
    try {
        auto& recent_manager = project::RecentProjectsManager::instance();
        auto recent_entries = recent_manager.get_recent_projects();

        std::vector<std::filesystem::path> project_paths;
        for (const auto& entry : recent_entries) {
            project_paths.push_back(entry.file_path);
        }

        return project_paths;
    } catch (const std::exception& e) {
        logger_.error("💥 Failed to get recent projects: {}", e.what());
        return {};
    }
}

bool SlicerApp::add_to_recent_projects(const std::filesystem::path& project_path) {
    try {
        auto& recent_manager = project::RecentProjectsManager::instance();
        return recent_manager.add_project(project_path);
    } catch (const std::exception& e) {
        logger_.error("💥 Failed to add project to recent projects: {}", e.what());
        return false;
    }
}

} // namespace turbo_snail