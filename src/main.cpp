#include <iostream>
#include <string>
#include <vector>
#include "core/geometry/geometry_types.hpp"
#include "utils/logging.hpp"

using namespace mako;

void print_usage() {
    std::cout << "Mako Intelligent Slicer v1.0.0\n";
    std::cout << "Usage: mako-slicer [options] input_file\n\n";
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

struct SliceParameters {
    std::string input_file;
    std::string output_file;
    std::string printer_profile;
    double layer_height = 0.2;
    bool ai_optimize = false;
    bool verbose = false;
    bool validate_only = false;
};

bool parse_arguments(int argc, char* argv[], SliceParameters& params) {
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

int main(int argc, char* argv[]) {
    SliceParameters params;
    
    if (!parse_arguments(argc, argv, params)) {
        return 1;
    }
    
    // Initialize logging
    utils::Logger& logger = utils::Logger::instance();
    logger.set_level(params.verbose ? utils::LogLevel::DEBUG : utils::LogLevel::INFO);
    
    logger.info("Mako Slicer starting...");
    logger.info("Input file: " + params.input_file);
    logger.info("Output file: " + params.output_file);
    logger.info("Layer height: " + std::to_string(params.layer_height) + "mm");
    
    if (params.ai_optimize) {
        logger.info("AI optimization enabled");
    }
    
    if (!params.printer_profile.empty()) {
        logger.info("Using printer profile: " + params.printer_profile);
    }
    
    if (params.validate_only) {
        logger.info("Validation mode - checking parameters only");
        
        // Basic parameter validation
        if (params.layer_height < 0.05 || params.layer_height > 1.0) {
            logger.error("Invalid layer height: " + std::to_string(params.layer_height));
            return 1;
        }
        
        // Check if input file exists (simulate)
        logger.info("Parameters validated successfully");
        return 0;
    }
    
    // TODO: Implement actual slicing pipeline
    logger.info("Slicing pipeline not yet implemented");
    logger.info("This is a foundational build - core components ready");
    
    // Test basic geometry types
    geometry::Point3D p1(1.0, 2.0, 3.0);
    geometry::Point3D p2(4.0, 5.0, 6.0);
    double dist = p1.distance_to(p2);
    logger.debug("Test geometry distance calculation: " + std::to_string(dist));
    
    logger.info("Mako Slicer completed successfully");
    return 0;
}