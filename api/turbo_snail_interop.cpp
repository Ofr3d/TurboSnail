#include "turbo_snail_interop.h"
#include "../utils/logging.hpp"
#include "../io/multi_format_loader.hpp"
#include "../engine/slicing/mesh_plane_intersection.hpp"
#include "../output/gcode_generator.hpp"
#include <memory>

using namespace turbo_snail;
using namespace turbo_snail::core;
using namespace turbo_snail::io;
using namespace turbo_snail::output;
using namespace turbo_snail::geometry;

// Global state
static std::unique_ptr<MultiFormatLoader> g_loader = nullptr;
static std::unique_ptr<MeshPlaneIntersector> g_intersector = nullptr;
static std::unique_ptr<GCodeGenerator> g_generator = nullptr;
static Mesh g_current_mesh;

extern "C" {

TURBO_SNAIL_API int InitializeTurboSnail()
{
    try {
        Logger::getInstance().setLevel(Logger::Level::INFO);
        Logger::getInstance().log(Logger::Level::INFO, "Initializing TurboSnail backend for WinUI");
        
        g_loader = std::make_unique<MultiFormatLoader>();
        g_intersector = std::make_unique<MeshPlaneIntersector>();
        g_generator = std::make_unique<GCodeGenerator>();
        
        Logger::getInstance().log(Logger::Level::INFO, "TurboSnail backend initialized successfully");
        return 0; // Success
    }
    catch (const std::exception& e) {
        Logger::getInstance().log(Logger::Level::ERROR, "Failed to initialize TurboSnail: " + std::string(e.what()));
        return -1; // Error
    }
}

TURBO_SNAIL_API int LoadModel(const char* filePath)
{
    try {
        if (!g_loader) {
            Logger::getInstance().log(Logger::Level::ERROR, "TurboSnail not initialized");
            return -2; // Not initialized
        }
        
        Logger::getInstance().log(Logger::Level::INFO, "Loading model: " + std::string(filePath));
        
        bool success = g_loader->load_model(std::string(filePath), g_current_mesh);
        
        if (success) {
            Logger::getInstance().log(Logger::Level::INFO, 
                "Model loaded successfully: " + std::to_string(g_current_mesh.triangles.size()) + " triangles");
            return 0; // Success
        } else {
            Logger::getInstance().log(Logger::Level::ERROR, "Failed to load model");
            return -3; // Load failed
        }
    }
    catch (const std::exception& e) {
        Logger::getInstance().log(Logger::Level::ERROR, "Error loading model: " + std::string(e.what()));
        return -1; // Error
    }
}

TURBO_SNAIL_API int SliceModel(const char* outputPath, const SlicingParametersC* parameters)
{
    try {
        if (!g_intersector || !g_generator) {
            Logger::getInstance().log(Logger::Level::ERROR, "TurboSnail not initialized");
            return -2; // Not initialized
        }
        
        if (g_current_mesh.triangles.empty()) {
            Logger::getInstance().log(Logger::Level::ERROR, "No model loaded");
            return -4; // No model
        }
        
        Logger::getInstance().log(Logger::Level::INFO, "Starting slicing process");
        
        // Convert C parameters to C++ parameters
        IntersectionParameters params;
        params.layer_height = parameters->LayerHeight;
        params.num_threads = 8; // Use multithreading
        params.print_debug = true;
        
        // Create simple G-code generation parameters
        GCodeParameters gcode_params;
        gcode_params.layer_height = parameters->LayerHeight;
        gcode_params.line_width = parameters->LineWidth;
        gcode_params.print_speed = parameters->PrintSpeed;
        gcode_params.travel_speed = parameters->TravelSpeed;
        gcode_params.nozzle_temp = parameters->NozzleTemp;
        gcode_params.bed_temp = parameters->BedTemp;
        gcode_params.infill_density = parameters->InfillDensity / 100.0f; // Convert percentage to ratio
        
        // Basic slicing - this is a simplified version for the demo
        Logger::getInstance().log(Logger::Level::INFO, "Generating layers...");
        
        // Calculate number of layers
        float model_height = g_current_mesh.get_bounding_box().max_z - g_current_mesh.get_bounding_box().min_z;
        int num_layers = static_cast<int>(std::ceil(model_height / parameters->LayerHeight));
        
        Logger::getInstance().log(Logger::Level::INFO, 
            "Model height: " + std::to_string(model_height) + "mm, Layers: " + std::to_string(num_layers));
        
        // Generate G-code (simplified for demo)
        bool success = g_generator->generate_gcode(g_current_mesh, gcode_params, std::string(outputPath));
        
        if (success) {
            Logger::getInstance().log(Logger::Level::INFO, "Slicing completed successfully");
            return 0; // Success
        } else {
            Logger::getInstance().log(Logger::Level::ERROR, "Failed to generate G-code");
            return -5; // Slicing failed
        }
    }
    catch (const std::exception& e) {
        Logger::getInstance().log(Logger::Level::ERROR, "Error during slicing: " + std::string(e.what()));
        return -1; // Error
    }
}

TURBO_SNAIL_API void GetModelInfo(ModelInfoC* modelInfo)
{
    try {
        if (g_current_mesh.triangles.empty()) {
            modelInfo->TriangleCount = 0;
            modelInfo->Width = 0.0f;
            modelInfo->Height = 0.0f;
            modelInfo->Depth = 0.0f;
            modelInfo->Volume = 0.0f;
            strcpy_s(modelInfo->FileName, sizeof(modelInfo->FileName), "No model loaded");
            return;
        }
        
        auto bbox = g_current_mesh.get_bounding_box();
        
        modelInfo->TriangleCount = static_cast<int>(g_current_mesh.triangles.size());
        modelInfo->Width = bbox.max_x - bbox.min_x;
        modelInfo->Height = bbox.max_z - bbox.min_z; // Z is height in 3D printing
        modelInfo->Depth = bbox.max_y - bbox.min_y;
        modelInfo->Volume = g_current_mesh.calculate_volume();
        
        // For demo, use a placeholder filename
        strcpy_s(modelInfo->FileName, sizeof(modelInfo->FileName), "loaded_model.stl");
        
        Logger::getInstance().log(Logger::Level::INFO, 
            "Model info - Triangles: " + std::to_string(modelInfo->TriangleCount) + 
            ", Dimensions: " + std::to_string(modelInfo->Width) + "x" + 
            std::to_string(modelInfo->Depth) + "x" + std::to_string(modelInfo->Height) + "mm");
    }
    catch (const std::exception& e) {
        Logger::getInstance().log(Logger::Level::ERROR, "Error getting model info: " + std::string(e.what()));
        modelInfo->TriangleCount = 0;
        strcpy_s(modelInfo->FileName, sizeof(modelInfo->FileName), "Error");
    }
}

TURBO_SNAIL_API void Cleanup()
{
    try {
        Logger::getInstance().log(Logger::Level::INFO, "Cleaning up TurboSnail backend");
        
        g_loader.reset();
        g_intersector.reset();
        g_generator.reset();
        g_current_mesh = Mesh(); // Clear mesh
        
        Logger::getInstance().log(Logger::Level::INFO, "TurboSnail backend cleanup completed");
    }
    catch (const std::exception& e) {
        Logger::getInstance().log(Logger::Level::ERROR, "Error during cleanup: " + std::string(e.what()));
    }
}

} // extern "C"