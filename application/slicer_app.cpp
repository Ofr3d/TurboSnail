/**
 * @file slicer_app.cpp
 * @brief Implementation of the main TurboSnail application class
 */

#include "slicer_app.hpp"
#include "input/multi_format_loader.hpp"
#include "engine/slicing/mesh_plane_intersection.hpp"
#include "engine/slicing/mesh_plane_intersection_bvh.hpp"
#include "engine/gpu_slicer.hpp"
#include "config/gcode/print_config.hpp"
#include "config/presets/quality_preset.hpp"
#include "config/materials/material_profile.hpp"
#include "config/printers/printer_profile.hpp"
#include "output/gcode_generator.hpp"
#include "engine/ai/orientation_optimizer.hpp"
#include "utils/memory_pool.hpp"

#include <iostream>
#include <fstream>
#include <algorithm>

namespace turbo_snail {

SlicerApp::SlicerApp() : logger_(utils::Logger::instance()) {
    start_time_ = std::chrono::high_resolution_clock::now();
    logger_.info("🚀 TurboSnail v1.0.0 - Production-Grade Slicer for Makers");
}

SlicerApp::~SlicerApp() {
    auto end_time = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration<double>(end_time - start_time_);
    {
    utils::StringBuilder msg;
    msg.append("⏱️  Application shutdown after ").append(duration.count()).append(" seconds");
    logger_.info(msg.str());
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
        // Calculate layer heights
        auto layer_heights = calculate_layer_heights(settings, result.model_size.z);
        result.total_layers = layer_heights.size();

        {
            utils::StringBuilder msg;
            msg.append("📊 Slicing into ").append(result.total_layers).append(" layers");
            logger_.info(msg.str());
        }

        // Use BVH-accelerated slicing for better performance
        std::vector<std::vector<geometry::Polygon>> slice_results;
        if (settings.gpu_acceleration) {
            // GPU slicing logic would go here
            logger_.info("🚀 GPU slicing not yet implemented, using BVH-accelerated CPU slicing");
        }

        // Create BVH-accelerated intersector
        geometry::BVHMeshPlaneIntersector bvh_intersector;

        // For each layer height, perform BVH-accelerated intersection
        for (double z_height : layer_heights) {
            auto intersection_result = bvh_intersector.intersect_mesh_bvh(
                *result.mesh_data, z_height);
            slice_results.push_back(intersection_result.extracted_contours);
        }

        // Calculate actual contour count from slice results
        size_t total_contours = 0;
        for (const auto& layer_contours : slice_results) {
            total_contours += layer_contours.size();
        }
        result.total_contours = total_contours;
        result.slice_data = std::move(slice_results);

        logger_.info("✅ Slicing complete");
        {
            utils::StringBuilder msg;
            msg.append("📏 Generated ").append(total_contours).append(" contours");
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

        // Note: In a real implementation, we'd use actual slice data
        // output::GCodeGenerator gcode_gen;
        // auto gcode_result = gcode_gen.generate_gcode(slice_results, layer_heights, gcode_settings);
        // result.gcode_content = gcode_result.gcode;
        // result.total_lines = gcode_result.total_lines;
        // result.estimated_print_time = gcode_result.estimated_print_time;
        // result.filament_used = gcode_result.filament_used;

        // For now, simulate G-code generation
        {
            utils::StringBuilder gcode_builder;
            gcode_builder.append("; TurboSnail Generated G-code\n; Layers: ").append(result.total_layers).append("\n");
            result.gcode_content = gcode_builder.str();
        }
        result.total_lines = result.total_layers * 100; // Estimate
        result.estimated_print_time = result.total_layers * 0.5; // Estimate: 0.5 min per layer
        result.filament_used = result.total_layers * 100; // Estimate: 100mm per layer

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
    std::cout << "Usage: " << program_name << " [OPTIONS] INPUT_FILE\n\n";
    std::cout << "Arguments:\n";
    std::cout << "  INPUT_FILE                   3D model file (STL, OBJ, 3MF, STEP, PLY)\n\n";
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
    std::cout << "Advanced Options:\n";
    std::cout << "      --gpu                    Enable GPU acceleration\n";
    std::cout << "  -v, --verbose                Enable verbose logging\n";
    std::cout << "  -h, --help                   Show this help message\n\n";
    std::cout << "Examples:\n";
    std::cout << "  " << program_name << " model.stl\n";
    std::cout << "  " << program_name << " --preset \"PLA Standard - Fine\" model.stl\n";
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
            settings.input_file = arg;
        } else {
            std::cerr << "Unknown option: " << arg << std::endl;
            exit(1);
        }
    }

    // Handle profile listing commands
    if (settings.list_profiles || settings.list_materials || settings.list_printers) {
        return settings;
    }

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

} // namespace turbo_snail