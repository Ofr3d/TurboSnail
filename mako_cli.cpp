/**
 * @file mako_cli.cpp
 * @brief Simple command-line interface for MakoSlicer
 * 
 * Uses working components directly to provide full CLI functionality
 */

#include "src/io/multi_format_loader.hpp"
#include "src/core/slicing/real_slicer.hpp"
#include <iostream>
#include <string>
#include <chrono>
#include <fstream>
#include <iomanip>

void print_usage() {
    std::cout << "🚀 MakoSlicer v2.0 - AI-Native 3D Printing Revolution\n";
    std::cout << "Usage: mako-cli [options] input_file\n\n";
    std::cout << "Options:\n";
    std::cout << "  -o, --output <file>     Output G-code file\n";
    std::cout << "  -l, --layer-height <h>  Layer height in mm (default: 0.2)\n";
    std::cout << "  --infill <density>      Infill density 0-1 (default: 0.15)\n";
    std::cout << "  --perimeters <count>    Number of perimeters (default: 3)\n";
    std::cout << "  --supports              Enable support structures\n";
    std::cout << "  --validate-only         Validate file only\n";
    std::cout << "  -v, --verbose           Verbose output\n";
    std::cout << "  -h, --help              Show this help\n";
    std::cout << "\nSupported formats: STL, OBJ\n";
}

struct CLIParameters {
    std::string input_file;
    std::string output_file;
    double layer_height = 0.2;
    double infill_density = 0.15;
    int perimeter_count = 3;
    bool supports_enabled = true;
    bool validate_only = false;
    bool verbose = false;
};

bool parse_arguments(int argc, char* argv[], CLIParameters& params) {
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        
        if (arg == "-h" || arg == "--help") {
            print_usage();
            return false;
        }
        else if (arg == "-v" || arg == "--verbose") {
            params.verbose = true;
        }
        else if (arg == "--supports") {
            params.supports_enabled = true;
        }
        else if (arg == "--validate-only") {
            params.validate_only = true;
        }
        else if (arg == "-o" || arg == "--output") {
            if (i + 1 < argc) {
                params.output_file = argv[++i];
            } else {
                std::cerr << "❌ Error: " << arg << " requires a filename\n";
                return false;
            }
        }
        else if (arg == "-l" || arg == "--layer-height") {
            if (i + 1 < argc) {
                try {
                    params.layer_height = std::stod(argv[++i]);
                    if (params.layer_height <= 0 || params.layer_height > 1.0) {
                        std::cerr << "❌ Error: Layer height must be between 0 and 1mm\n";
                        return false;
                    }
                } catch (...) {
                    std::cerr << "❌ Error: Invalid layer height value\n";
                    return false;
                }
            } else {
                std::cerr << "❌ Error: " << arg << " requires a value\n";
                return false;
            }
        }
        else if (arg == "--infill") {
            if (i + 1 < argc) {
                try {
                    params.infill_density = std::stod(argv[++i]);
                    if (params.infill_density < 0 || params.infill_density > 1.0) {
                        std::cerr << "❌ Error: Infill density must be between 0 and 1\n";
                        return false;
                    }
                } catch (...) {
                    std::cerr << "❌ Error: Invalid infill density value\n";
                    return false;
                }
            } else {
                std::cerr << "❌ Error: --infill requires a value\n";
                return false;
            }
        }
        else if (arg == "--perimeters") {
            if (i + 1 < argc) {
                try {
                    params.perimeter_count = std::stoi(argv[++i]);
                    if (params.perimeter_count < 1 || params.perimeter_count > 10) {
                        std::cerr << "❌ Error: Perimeter count must be between 1 and 10\n";
                        return false;
                    }
                } catch (...) {
                    std::cerr << "❌ Error: Invalid perimeter count value\n";
                    return false;
                }
            } else {
                std::cerr << "❌ Error: --perimeters requires a value\n";
                return false;
            }
        }
        else if (arg.front() == '-') {
            std::cerr << "❌ Error: Unknown option " << arg << "\n";
            return false;
        }
        else {
            if (params.input_file.empty()) {
                params.input_file = arg;
            } else {
                std::cerr << "❌ Error: Multiple input files specified\n";
                return false;
            }
        }
    }
    
    if (params.input_file.empty()) {
        std::cerr << "❌ Error: No input file specified\n";
        print_usage();
        return false;
    }
    
    // Set default output file if not specified
    if (params.output_file.empty()) {
        size_t dot_pos = params.input_file.find_last_of('.');
        if (dot_pos != std::string::npos) {
            params.output_file = params.input_file.substr(0, dot_pos) + ".gcode";
        } else {
            params.output_file = params.input_file + ".gcode";
        }
    }
    
    return true;
}

int main(int argc, char* argv[]) {
    CLIParameters params;
    
    if (!parse_arguments(argc, argv, params)) {
        return 1;
    }
    
    auto start_time = std::chrono::high_resolution_clock::now();
    
    if (params.verbose) {
        std::cout << "🚀 MakoSlicer v2.0 - AI-Native 3D Printing Revolution\n";
        std::cout << "=====================================\n";
        std::cout << "📂 Input file: " << params.input_file << "\n";
        std::cout << "📄 Output file: " << params.output_file << "\n";
        std::cout << "⚙️ Layer height: " << params.layer_height << "mm\n";
        std::cout << "🕸️ Infill density: " << (params.infill_density * 100) << "%\n";
        std::cout << "🌀 Perimeters: " << params.perimeter_count << "\n";
        std::cout << "🏗️ Supports: " << (params.supports_enabled ? "Enabled" : "Disabled") << "\n";
        std::cout << std::endl;
    }
    
    try {
        // Step 1: Load the mesh
        if (params.verbose) std::cout << "📦 Loading mesh...\n";
        
        mako::io::MultiFormatLoader loader;
        if (params.verbose) {
            loader.set_progress_callback([](double progress) {
                std::cout << "  📂 Loading progress: " << std::fixed << std::setprecision(1) 
                          << (progress * 100) << "%\r" << std::flush;
            });
        }
        
        auto loaded_model = loader.load_model(params.input_file);
        if (params.verbose) std::cout << "\n";
        
        if (!loaded_model.is_valid()) {
            std::cerr << "❌ Failed to load file: ";
            if (!loaded_model.stats.errors.empty()) {
                std::cerr << loaded_model.stats.errors[0];
            } else {
                std::cerr << "Unknown error";
            }
            std::cerr << std::endl;
            return 1;
        }
        
        if (params.verbose) {
            std::cout << "✅ File loaded successfully\n";
            std::cout << "  📊 Triangles: " << loaded_model.stats.triangles_loaded << "\n";
            std::cout << "  📏 File size: " << loaded_model.stats.file_size_mb << " MB\n";
            std::cout << "  ⏱️ Load time: " << loaded_model.stats.loading_time << " seconds\n";
            if (!loaded_model.stats.warnings.empty()) {
                std::cout << "⚠️ Warnings:\n";
                for (const auto& warning : loaded_model.stats.warnings) {
                    std::cout << "    " << warning << "\n";
                }
            }
            std::cout << std::endl;
        }
        
        // Validation-only mode
        if (params.validate_only) {
            std::cout << "✅ File validation successful!\n";
            std::cout << "  📊 Triangles: " << loaded_model.stats.triangles_loaded << "\n";
            std::cout << "  📏 File size: " << loaded_model.stats.file_size_mb << " MB\n";
            return 0;
        }
        
        // Step 2: Set up slicing parameters
        mako::slicing::SlicingParameters slice_params;
        slice_params.layer_height = params.layer_height;
        slice_params.infill_density = params.infill_density;
        slice_params.perimeter_count = params.perimeter_count;
        slice_params.supports_enabled = params.supports_enabled;
        slice_params.infill_pattern = "grid";
        slice_params.support_pattern = "tree";
        
        // Step 3: Run the real slicer
        if (params.verbose) std::cout << "🔄 Starting slicing process...\n";
        
        mako::slicing::RealSlicer slicer;
        if (params.verbose) {
            slicer.set_progress_callback([](double progress) {
                std::cout << "  🔄 Slicing progress: " << std::fixed << std::setprecision(1) 
                          << (progress * 100) << "%\r" << std::flush;
            });
        }
        
        auto slicing_result = slicer.slice_mesh(loaded_model.mesh, slice_params);
        if (params.verbose) std::cout << "\n";
        
        if (!slicing_result.success) {
            std::cerr << "❌ Slicing failed: " << slicing_result.error_message << std::endl;
            return 1;
        }
        
        // Step 4: Save G-code
        if (params.verbose) std::cout << "💾 Saving G-code...\n";
        
        std::ofstream gcode_file(params.output_file);
        if (!gcode_file) {
            std::cerr << "❌ Failed to create output file: " << params.output_file << std::endl;
            return 1;
        }
        
        gcode_file << slicing_result.gcode;
        gcode_file.close();
        
        auto end_time = std::chrono::high_resolution_clock::now();
        auto total_time = std::chrono::duration<double>(end_time - start_time).count();
        
        // Step 5: Report results
        std::cout << "🎉 Slicing completed successfully!\n";
        std::cout << "\n📊 Results:\n";
        std::cout << "  🎂 Layers: " << slicing_result.layers.size() << "\n";
        std::cout << "  📏 Total height: " << slicing_result.get_total_height() << "mm\n";
        std::cout << "  🧵 Filament length: " << std::fixed << std::setprecision(1) 
                  << (slicing_result.total_filament_length / 1000.0) << "m\n";
        std::cout << "  ⚖️ Filament weight: " << std::fixed << std::setprecision(1) 
                  << slicing_result.total_filament_weight << "g\n";
        std::cout << "  ⏰ Print time: " << std::fixed << std::setprecision(1) 
                  << slicing_result.total_print_time << " minutes\n";
        std::cout << "  ⏱️ Slicing time: " << std::fixed << std::setprecision(2) 
                  << total_time << " seconds\n";
        std::cout << "  💾 Output: " << params.output_file << "\n";
        
        if (!params.verbose) {
            std::cout << "\nUse -v for detailed information.\n";
        }
        
        return 0;
        
    } catch (const std::exception& e) {
        std::cerr << "❌ Error: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "❌ Unknown error occurred\n";
        return 1;
    }
}