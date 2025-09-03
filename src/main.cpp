#include <iostream>
#include <string>
#include <vector>
#include "core/turbo_snail_slicer.hpp"
#include "utils/logging.hpp"

using namespace turbo_snail;

void print_usage() {
    std::cout << "Turbo Snail Intelligent Production Slicer v1.0.0\n";
    std::cout << "Usage: turbo-snail [options] input_file\n\n";
    std::cout << "Options:\n";
    std::cout << "  -o, --output <file>     Output G-code file\n";
    std::cout << "  -p, --profile <file>    Printer profile\n";
    std::cout << "  --ai-optimize          Enable AI optimization\n";
    std::cout << "  -l, --layer-height <h> Layer height in mm\n";
    std::cout << "  --validate-only        Validate parameters without slicing\n";
    std::cout << "  -v, --verbose          Verbose output\n";
    std::cout << "  -h, --help             Show this help\n";
    std::cout << "\nSupported formats: STL, 3MF, OBJ\n";
}

struct CommandLineParameters {
    std::string input_file;
    std::string output_file;
    std::string printer_profile;
    double layer_height = 0.2;
    bool ai_optimize = false;
    bool verbose = false;
    bool validate_only = false;
};

bool parse_arguments(int argc, char* argv[], CommandLineParameters& params) {
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        
        if (arg == "-h" || arg == "--help") {
            print_usage();
            return false;
        }
        else if (arg == "-v" || arg == "--verbose") {
            params.verbose = true;
        }
        else if (arg == "--ai-optimize") {
            params.ai_optimize = true;
        }
        else if (arg == "--validate-only") {
            params.validate_only = true;
        }
        else if (arg == "-o" || arg == "--output") {
            if (i + 1 < argc) {
                params.output_file = argv[++i];
            } else {
                std::cerr << "Error: " << arg << " requires a filename\n";
                return false;
            }
        }
        else if (arg == "-p" || arg == "--profile") {
            if (i + 1 < argc) {
                params.printer_profile = argv[++i];
            } else {
                std::cerr << "Error: " << arg << " requires a profile file\n";
                return false;
            }
        }
        else if (arg == "-l" || arg == "--layer-height") {
            if (i + 1 < argc) {
                try {
                    params.layer_height = std::stod(argv[++i]);
                    if (params.layer_height <= 0) {
                        std::cerr << "Error: Layer height must be positive\n";
                        return false;
                    }
                } catch (...) {
                    std::cerr << "Error: Invalid layer height value\n";
                    return false;
                }
            } else {
                std::cerr << "Error: " << arg << " requires a value\n";
                return false;
            }
        }
        else if (arg.front() == '-') {
            std::cerr << "Error: Unknown option " << arg << "\n";
            return false;
        }
        else {
            if (params.input_file.empty()) {
                params.input_file = arg;
            } else {
                std::cerr << "Error: Multiple input files specified\n";
                return false;
            }
        }
    }
    
    if (params.input_file.empty()) {
        std::cerr << "Error: No input file specified\n";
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

// Optional progress callback for real-time updates
void show_progress(const std::string& stage, double progress, const std::string& message) {
    int percentage = static_cast<int>(progress * 100);
    std::cout << "[" << percentage << "%] " << stage << ": " << message << std::endl;
}

int main(int argc, char* argv[]) {
    CommandLineParameters cmd_params;
    
    if (!parse_arguments(argc, argv, cmd_params)) {
        return 1;
    }
    
    // Create MakoSlicer instance
    MakoSlicer slicer;
    
    // Configure slicer based on command line options
    slicer.set_verbose(cmd_params.verbose);
    slicer.enable_ai_optimization(cmd_params.ai_optimize);
    
    // Show version info in verbose mode
    if (cmd_params.verbose) {
        std::cout << slicer.get_version_info() << std::endl;
    }
    
    // Validation-only mode
    if (cmd_params.validate_only) {
        std::cout << "🔍 Validating file: " << cmd_params.input_file << std::endl;
        
        auto result = slicer.validate_file(cmd_params.input_file);
        
        if (result.success) {
            std::cout << "✅ File validation successful!" << std::endl;
            std::cout << "   Format: " << format_to_string(result.input_format) << std::endl;
            std::cout << "   Triangles: " << result.triangle_count << std::endl;
            if (!result.model_name.empty()) {
                std::cout << "   Model: " << result.model_name << std::endl;
            }
            return 0;
        } else {
            std::cout << "❌ Validation failed: " << result.error_message << std::endl;
            return 1;
        }
    }
    
    // Full slicing mode
    std::cout << "🚀 Starting MakoSlicer..." << std::endl;
    
    // Convert command line parameters to slicing parameters
    SlicingParameters slice_params;
    slice_params.layer_height = cmd_params.layer_height;
    slice_params.output_file = cmd_params.output_file;
    slice_params.ai_optimize = cmd_params.ai_optimize;
    slice_params.verbose_output = cmd_params.verbose;
    slice_params.printer_profile = cmd_params.printer_profile;
    
    // Set default output file if not specified
    if (slice_params.output_file.empty()) {
        std::string input_without_ext = cmd_params.input_file;
        size_t dot_pos = input_without_ext.find_last_of('.');
        if (dot_pos != std::string::npos) {
            input_without_ext = input_without_ext.substr(0, dot_pos);
        }
        slice_params.output_file = input_without_ext + ".gcode";
    }
    
    // Show progress callback in non-verbose mode
    ProgressCallback progress_cb = nullptr;
    if (!cmd_params.verbose) {
        progress_cb = show_progress;
    }
    
    // Perform slicing
    auto result = slicer.slice_file(cmd_params.input_file, slice_params, progress_cb);
    
    // Report results
    if (result.success) {
        std::cout << "✅ Slicing completed successfully!" << std::endl;
        std::cout << std::endl;
        std::cout << "📊 Results:" << std::endl;
        std::cout << "   Input format: " << format_to_string(result.input_format) << std::endl;
        std::cout << "   Triangles processed: " << result.triangle_count << std::endl;
        std::cout << "   Layers generated: " << result.layer_count << std::endl;
        std::cout << "   Total height: " << std::to_string(result.total_height) << "mm" << std::endl;
        std::cout << "   Estimated print time: " << std::to_string(result.estimated_print_time) << " minutes" << std::endl;
        std::cout << "   Filament used: " << std::to_string(result.filament_used) << " meters" << std::endl;
        std::cout << "   Output file: " << result.gcode_file << std::endl;
        std::cout << "   G-code lines: " << result.gcode_lines << std::endl;
        
        if (!result.model_name.empty()) {
            std::cout << "   Model name: " << result.model_name << std::endl;
        }
        
        std::cout << std::endl;
        std::cout << "🎯 Quality:" << std::endl;
        std::cout << "   Manifold mesh: " << (result.mesh_is_manifold ? "Yes" : "No") << std::endl;
        std::cout << "   Watertight: " << (result.mesh_is_watertight ? "Yes" : "No") << std::endl;
        
        if (result.mesh_issues_fixed > 0) {
            std::cout << "   Issues fixed: " << result.mesh_issues_fixed << std::endl;
        }
        
        return 0;
    } else {
        std::cout << "❌ Slicing failed: " << result.error_message << std::endl;
        return 1;
    }
}