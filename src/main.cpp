/**
 * @file main.cpp
 * @brief Main entry point for MakoSlicer command-line interface
 */

#include <iostream>
#include <string>
#include <vector>
#include <filesystem>
#include <chrono>

// Core includes
#include "utils/logging.hpp"
#include "io/multi_format_loader.hpp"
#include "core/slicing/mesh_plane_intersection.hpp"
#include "core/config/print_config.hpp"
#include "core/config/quality_preset.hpp"
#include "core/config/material_profile.hpp"
#include "core/config/printer_profile.hpp"
#include "output/gcode_generator.hpp"
#include "core/ai/orientation_optimizer.hpp"

using namespace turbo_snail;

struct SlicerSettings {
    std::string input_file;
    std::string output_file;
    
    // Profile-based settings
    std::string quality_preset = "PLA Standard - Standard";
    std::string material_profile = "";
    std::string printer_profile = "";
    
    // Manual override settings (0 = use profile defaults)
    double layer_height = 0.0;
    double nozzle_diameter = 0.0;
    double infill_density = 0.0;
    int infill_pattern = -1;
    double print_speed = 0.0;
    double first_layer_height = 0.0;
    
    // Control flags
    bool verbose = false;
    bool gpu_acceleration = false;
    bool list_profiles = false;
    bool list_materials = false;
    bool list_printers = false;
    bool auto_recommend = false;
};

void print_usage(const std::string& program_name) {
    std::cout << "MakoSlicer v1.0.0 - Production-Grade Slicer for Makers\n\n";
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

SlicerSettings parse_arguments(int argc, char* argv[]) {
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
            // Input file
            settings.input_file = arg;
        } else {
            std::cerr << "Unknown option: " << arg << std::endl;
            exit(1);
        }
    }
    
    // Handle profile listing commands
    if (settings.list_profiles || settings.list_materials || settings.list_printers) {
        return settings; // Will be handled in main()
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

int main(int argc, char* argv[]) {
    try {
        // Parse command line arguments
        auto settings = parse_arguments(argc, argv);
        
        // Initialize logging
        auto& logger = utils::Logger::instance();
        if (settings.verbose) {
            logger.set_level(utils::LogLevel::DEBUG);
            logger.debug("Verbose logging enabled");
        }
        
        // Handle profile listing commands
        if (settings.list_profiles) {
            std::cout << "📋 Available Quality Presets:\n\n";
            auto categorized = config::QualityPresetManager::get_categorized_presets();
            for (const auto& [category, presets] : categorized) {
                std::cout << "  " << category << ":\n";
                for (const auto& preset_name : presets) {
                    auto preset = config::QualityPresetManager::get_quality_preset(preset_name);
                    std::cout << "    • " << preset_name << "\n";
                    std::cout << "      " << preset.description << "\n";
                    std::cout << "      Layer: " << preset.layer_height << "mm, Speed: " << preset.print_speed << "mm/s\n\n";
                }
            }
            return 0;
        }
        
        if (settings.list_materials) {
            std::cout << "🧪 Available Materials:\n\n";
            auto materials = config::MaterialProfileManager::load_material_database();
            std::string current_type = "";
            for (const auto& material : materials) {
                if (material.material_type != current_type) {
                    current_type = material.material_type;
                    std::cout << "  " << current_type << ":\n";
                }
                std::cout << "    • " << material.name << " (" << material.manufacturer << ")\n";
                std::cout << "      Temp: " << material.thermal.nozzle_temperature << "°C / " 
                         << material.thermal.bed_temperature << "°C\n";
            }
            return 0;
        }
        
        if (settings.list_printers) {
            std::cout << "🖨️  Available Printers:\n\n";
            auto printers = config::PrinterProfileManager::load_printer_database();
            for (const auto& printer : printers) {
                std::cout << "  • " << printer.name << " (" << printer.manufacturer << ")\n";
                std::cout << "    Build Volume: " << printer.build_volume_x << " x " 
                         << printer.build_volume_y << " x " << printer.build_volume_z << " mm\n";
                std::cout << "    Firmware: " << printer.firmware_type << "\n\n";
            }
            return 0;
        }
        
        logger.info("🚀 MakoSlicer v1.0.0 - Production-Grade Slicer for Makers");
        logger.info("📁 Input file: " + settings.input_file);
        logger.info("📄 Output file: " + settings.output_file);
        
        // Apply quality preset and resolve final settings
        config::QualityPreset active_preset = config::QualityPresetManager::get_quality_preset(settings.quality_preset);
        logger.info("⚙️  Using quality preset: " + active_preset.name);
        
        // Apply manual overrides if specified
        if (settings.layer_height > 0) {
            active_preset.layer_height = settings.layer_height;
            logger.info("🔧 Override: Layer height = " + std::to_string(settings.layer_height) + "mm");
        }
        if (settings.infill_density > 0) {
            active_preset.infill_density = settings.infill_density;
            logger.info("🔧 Override: Infill density = " + std::to_string(settings.infill_density * 100) + "%");
        }
        if (settings.print_speed > 0) {
            active_preset.print_speed = settings.print_speed;
            logger.info("🔧 Override: Print speed = " + std::to_string(settings.print_speed) + "mm/s");
        }
        if (settings.first_layer_height > 0) {
            active_preset.first_layer_height = settings.first_layer_height;
            logger.info("🔧 Override: First layer height = " + std::to_string(settings.first_layer_height) + "mm");
        }
        
        auto start_time = std::chrono::high_resolution_clock::now();
        
        // Load 3D model
        logger.info("📥 Loading 3D model...");
        io::MultiFormatLoader loader;
        io::LoadingParameters load_params;
        load_params.repair_mesh = true;
        load_params.validate_normals = true;
        load_params.scale_to_mm = true;
        
        auto loaded_model = loader.load_model(settings.input_file, load_params);
        
        if (!loaded_model.is_valid()) {
            logger.error("❌ Failed to load model: " + loaded_model.stats.errors.front());
            return 1;
        }
        
        logger.info("✅ Model loaded successfully");
        logger.info("📊 Triangles: " + std::to_string(loaded_model.stats.triangles_loaded));
        logger.info("📐 Dimensions: " + 
                   std::to_string(loaded_model.stats.model_size.x) + " x " +
                   std::to_string(loaded_model.stats.model_size.y) + " x " +
                   std::to_string(loaded_model.stats.model_size.z) + " mm");
        
        // Apply AI-based orientation optimization
        if (settings.verbose) {
            logger.info("🧠 Analyzing model orientation...");
            ai::OrientationParams orient_params;
            orient_params.speed_priority = 0.4;
            orient_params.quality_priority = 0.4; 
            orient_params.material_priority = 0.2;
            
            auto optimal_orientation = ai::OrientationOptimizer::find_optimal_orientation(loaded_model.mesh, orient_params);
            
            logger.info("🎯 Orientation score: " + std::to_string(optimal_orientation.printability_score));
            logger.info("💡 Support volume estimate: " + std::to_string(optimal_orientation.support_volume) + " mm³");
        }
        
        // Calculate layer heights
        auto bbox = loaded_model.mesh.get_bounding_box();
        double model_height = bbox.max_point.z - bbox.min_point.z;
        
        std::vector<double> layer_heights;
        double current_z = bbox.min_point.z + active_preset.first_layer_height;
        layer_heights.push_back(current_z);
        
        while (current_z < bbox.max_point.z) {
            current_z += active_preset.layer_height;
            if (current_z <= bbox.max_point.z) {
                layer_heights.push_back(current_z);
            }
        }
        
        logger.info("🔪 Slicing into " + std::to_string(layer_heights.size()) + " layers");
        
        // Slice the mesh
        logger.info("⚡ Slicing mesh...");
        
        geometry::MeshPlaneIntersector intersector;
        geometry::IntersectionParameters slice_params;
        slice_params.use_spatial_acceleration = true;
        slice_params.parallel_processing = settings.gpu_acceleration;
        slice_params.tolerance = 1e-6;
        slice_params.merge_collinear = true;
        slice_params.fix_intersection_gaps = true;
        
        auto slice_results = geometry::slice_mesh_at_heights(loaded_model.mesh, layer_heights);
        
        logger.info("✅ Slicing complete");
        
        // Count total contours and segments
        size_t total_contours = 0;
        for (const auto& layer_contours : slice_results) {
            total_contours += layer_contours.size();
        }
        logger.info("📏 Generated " + std::to_string(total_contours) + " contours");
        
        // Generate G-code
        logger.info("📝 Generating G-code...");
        
        output::GCodeGenerator gcode_gen;
        output::GCodeSettings gcode_settings;
        
        // Apply preset settings to G-code generation
        gcode_settings.layer_height = active_preset.layer_height;
        gcode_settings.first_layer_height = active_preset.first_layer_height;
        gcode_settings.nozzle_diameter = settings.nozzle_diameter > 0 ? settings.nozzle_diameter : 0.4;
        gcode_settings.infill_density = active_preset.infill_density;
        gcode_settings.print_speed = active_preset.print_speed;
        gcode_settings.first_layer_speed = active_preset.first_layer_speed;
        gcode_settings.travel_speed = active_preset.travel_speed;
        gcode_settings.infill_speed = active_preset.infill_speed;
        gcode_settings.perimeter_speed = active_preset.perimeter_speed;
        
        // Apply temperature overrides if specified in preset
        if (active_preset.nozzle_temperature_override > 0) {
            gcode_settings.nozzle_temperature = active_preset.nozzle_temperature_override;
        }
        if (active_preset.bed_temperature_override > 0) {
            gcode_settings.bed_temperature = active_preset.bed_temperature_override;
        }
        
        gcode_settings.perimeter_count = active_preset.perimeter_count;
        gcode_settings.line_width = gcode_settings.nozzle_diameter;
        gcode_settings.extrusion_multiplier = 1.0;
        gcode_settings.retraction_distance = 1.0;
        gcode_settings.retraction_speed = 35.0;
        
        // Support settings from preset
        gcode_settings.generate_supports = active_preset.generate_supports;
        gcode_settings.support_density = active_preset.support_density;
        gcode_settings.support_overhang_threshold = active_preset.support_overhang_threshold;
        
        // Log final settings
        if (settings.verbose) {
            logger.debug("📊 Final Settings:");
            logger.debug("   Layer height: " + std::to_string(gcode_settings.layer_height) + "mm");
            logger.debug("   Print speed: " + std::to_string(gcode_settings.print_speed) + "mm/s");
            logger.debug("   Infill density: " + std::to_string(gcode_settings.infill_density * 100) + "%");
            logger.debug("   Perimeters: " + std::to_string(gcode_settings.perimeter_count));
            logger.debug("   Nozzle temp: " + std::to_string(gcode_settings.nozzle_temperature) + "°C");
            logger.debug("   Bed temp: " + std::to_string(gcode_settings.bed_temperature) + "°C");
        }
        
        auto gcode_result = gcode_gen.generate_gcode(slice_results, layer_heights, gcode_settings);
        
        if (!gcode_result.success) {
            logger.error("❌ G-code generation failed: " + gcode_result.error_message);
            return 1;
        }
        
        // Write G-code file
        logger.info("💾 Writing G-code file...");
        std::ofstream gcode_file(settings.output_file);
        if (!gcode_file.is_open()) {
            logger.error("❌ Failed to create output file: " + settings.output_file);
            return 1;
        }
        
        gcode_file << gcode_result.gcode;
        gcode_file.close();
        
        // Calculate timing
        auto end_time = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration<double>(end_time - start_time);
        
        // Print summary
        logger.info("✅ Slicing completed successfully!");
        logger.info("📊 G-code Statistics:");
        logger.info("   Lines: " + std::to_string(gcode_result.total_lines));
        logger.info("   Layers: " + std::to_string(layer_heights.size()));
        logger.info("   Print time estimate: " + 
                   std::to_string(static_cast<int>(gcode_result.estimated_print_time / 60)) + 
                   " minutes");
        logger.info("   Filament used: " + 
                   std::to_string(static_cast<int>(gcode_result.filament_used)) + " mm");
        logger.info("⏱️  Total slicing time: " + 
                   std::to_string(duration.count()) + " seconds");
        logger.info("📄 Output saved to: " + settings.output_file);
        
        return 0;
        
    } catch (const std::exception& e) {
        auto& logger = utils::Logger::instance();
        logger.error("💥 Fatal error: " + std::string(e.what()));
        return 1;
    } catch (...) {
        auto& logger = utils::Logger::instance();
        logger.error("💥 Unknown fatal error occurred");
        return 1;
    }
}