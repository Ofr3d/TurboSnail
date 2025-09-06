#pragma once

#ifdef _WIN32
#ifdef TURBO_SNAIL_EXPORTS
#define TURBO_SNAIL_API __declspec(dllexport)
#else
#define TURBO_SNAIL_API __declspec(dllimport)
#endif
#else
#define TURBO_SNAIL_API
#endif

#ifdef __cplusplus
extern "C" {
#endif

// C-compatible structures for interop with C#
typedef struct {
    float LayerHeight;
    float LineWidth;
    int WallLoops;
    float InfillDensity;        // Percentage 0-100
    int InfillPattern;          // Enum: 0=Honeycomb, 1=Grid, 2=Triangular, 3=Gyroid, 4=Lightning
    int TopLayers;
    int BottomLayers;
    float PrintSpeed;           // mm/s
    float TravelSpeed;          // mm/s
    float FirstLayerSpeed;      // mm/s
    int EnableSupports;         // Boolean: 0=false, 1=true
    int SupportType;            // Enum: 0=Tree, 1=Grid, 2=Lines
    float OverhangAngle;        // Degrees
    float SupportDensity;       // Percentage 0-100
    float NozzleTemp;           // Celsius
    float BedTemp;              // Celsius
    int EnableRetractions;      // Boolean: 0=false, 1=true
    int EnableGPU;              // Boolean: 0=false, 1=true
    int EnableAI;               // Boolean: 0=false, 1=true
} SlicingParametersC;

typedef struct {
    int TriangleCount;
    float Width;                // mm
    float Height;               // mm (Z dimension)
    float Depth;                // mm (Y dimension)
    float Volume;               // mm³
    char FileName[256];         // Null-terminated string
} ModelInfoC;

// Function declarations
TURBO_SNAIL_API int InitializeTurboSnail();
TURBO_SNAIL_API int LoadModel(const char* filePath);
TURBO_SNAIL_API int SliceModel(const char* outputPath, const SlicingParametersC* parameters);
TURBO_SNAIL_API void GetModelInfo(ModelInfoC* modelInfo);
TURBO_SNAIL_API void Cleanup();

#ifdef __cplusplus
}
#endif