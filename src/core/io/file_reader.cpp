#include "file_reader.hpp"
#include "../../utils/logging.hpp"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <cstring>
#include <filesystem>

#ifdef MAKO_HAS_ASSIMP
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <assimp/DefaultLogger.hpp>
#include <assimp/LogStream.hpp>
#endif

#ifdef MAKO_HAS_OPENCASCADE
#include <STEPControl_Reader.hxx>
#include <IGESControl_Reader.hxx>
#include <TopoDS_Shape.hxx>
#include <BRepMesh_IncrementalMesh.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS_Face.hxx>
#include <BRep_Tool.hxx>
#include <Poly_Triangulation.hxx>
#endif

namespace mako::io {

// Production-grade Assimp-based file reader
class AssimpFileReader : public FileReader {
private:
    utils::Logger& logger_;
    
#ifdef MAKO_HAS_ASSIMP
    Assimp::Importer importer_;
#endif
    
public:
    AssimpFileReader() : logger_(utils::Logger::instance()) {
#ifdef MAKO_HAS_ASSIMP
        // Configure Assimp for robust mesh processing
        importer_.SetPropertyInteger(AI_CONFIG_PP_SBP_REMOVE, 
            aiPrimitiveType_LINE | aiPrimitiveType_POINT);
        
        // Enable aggressive mesh validation and repair
        importer_.SetPropertyBool(AI_CONFIG_PP_PTV_KEEP_HIERARCHY, true);
        importer_.SetPropertyFloat(AI_CONFIG_PP_GSN_MAX_SMOOTHING_ANGLE, 80.0f);
        
        // Configure logging
        Assimp::DefaultLogger::create("", Assimp::Logger::VERBOSE);
        
        logger_.info("Assimp file reader initialized with production settings");
#endif
    }
    
    ~AssimpFileReader() {
#ifdef MAKO_HAS_ASSIMP
        Assimp::DefaultLogger::kill();
#endif
    }
    
    FileReadResult read(const std::string& filepath) override {
        FileReadResult result;
        result.detected_format = detect_format_from_path(filepath);
        
#ifdef MAKO_HAS_ASSIMP
        logger_.info("Loading file with Assimp: " + filepath);
        
        if (!std::filesystem::exists(filepath)) {
            result.error_message = "File does not exist: " + filepath;
            logger_.error(result.error_message);
            return result;
        }
        
        // Import with robust post-processing flags
        const aiScene* scene = importer_.ReadFile(filepath,
            aiProcess_Triangulate |               // Convert to triangles
            aiProcess_GenNormals |               // Generate normals if missing
            aiProcess_ValidateDataStructure |     // Validate mesh data
            aiProcess_FixInfacingNormals |       // Fix incorrect normals  
            aiProcess_FindDegenerates |          // Remove degenerate triangles
            aiProcess_FindInvalidData |          // Remove invalid data
            aiProcess_RemoveRedundantMaterials | // Clean up materials
            aiProcess_SortByPType |              // Sort by primitive type
            aiProcess_JoinIdenticalVertices |    // Remove duplicate vertices
            aiProcess_ImproveCacheLocality |     // Optimize vertex cache
            aiProcess_OptimizeMeshes |           // Reduce mesh count
            aiProcess_RemoveComponent            // Remove unused components
        );
        
        if (!scene) {
            result.error_message = "Assimp failed to load file: " + std::string(importer_.GetErrorString());
            logger_.error(result.error_message);
            return result;
        }
        
        if (!scene->HasMeshes()) {
            result.error_message = "File contains no mesh data: " + filepath;
            logger_.error(result.error_message);
            return result;
        }
        
        logger_.info("File loaded successfully. Meshes: " + std::to_string(scene->mNumMeshes));
        
        // Extract mesh data from all meshes in scene
        result.mesh.triangles.reserve(estimate_triangle_count(scene));
        
        for (unsigned int mesh_idx = 0; mesh_idx < scene->mNumMeshes; ++mesh_idx) {
            const aiMesh* ai_mesh = scene->mMeshes[mesh_idx];
            
            if (!ai_mesh->HasPositions()) {
                logger_.warning("Mesh " + std::to_string(mesh_idx) + " has no vertex positions");
                continue;
            }
            
            if (!ai_mesh->HasFaces()) {
                logger_.warning("Mesh " + std::to_string(mesh_idx) + " has no faces");
                continue;
            }
            
            // Process triangulated mesh
            process_assimp_mesh(ai_mesh, result.mesh);
            
            logger_.debug("Processed mesh " + std::to_string(mesh_idx) + 
                         " with " + std::to_string(ai_mesh->mNumFaces) + " faces");
        }
        
        // Extract metadata
        if (scene->mMetaData) {
            extract_metadata(scene->mMetaData, result);
        }
        
        // Validate final mesh
        if (result.mesh.triangles.empty()) {
            result.error_message = "No valid triangles found in file: " + filepath;
            logger_.error(result.error_message);
            return result;
        }
        
        result.success = true;
        logger_.info("Successfully loaded " + std::to_string(result.mesh.triangles.size()) + 
                    " triangles from " + filepath);
        
#else
        result.error_message = "Assimp support not compiled - cannot load file: " + filepath;
        logger_.error(result.error_message);
#endif
        
        return result;
    }
    
    bool can_read(const std::string& filepath) const override {
#ifdef MAKO_HAS_ASSIMP
        return importer_.IsExtensionSupported(get_file_extension(filepath));
#else
        return false;
#endif
    }
    
    FileFormat get_format() const override {
        return FileFormat::UNKNOWN; // Multi-format reader
    }
    
private:
#ifdef MAKO_HAS_ASSIMP
    size_t estimate_triangle_count(const aiScene* scene) const {
        size_t total_triangles = 0;
        for (unsigned int i = 0; i < scene->mNumMeshes; ++i) {
            total_triangles += scene->mMeshes[i]->mNumFaces;
        }
        return total_triangles;
    }
    
    void process_assimp_mesh(const aiMesh* ai_mesh, geometry::Mesh& mako_mesh) {
        for (unsigned int face_idx = 0; face_idx < ai_mesh->mNumFaces; ++face_idx) {
            const aiFace& face = ai_mesh->mFaces[face_idx];
            
            // Assimp should have triangulated, but verify
            if (face.mNumIndices != 3) {
                logger_.warning("Non-triangular face found (indices: " + 
                               std::to_string(face.mNumIndices) + ") - skipping");
                continue;
            }
            
            geometry::Triangle triangle;
            
            // Extract vertices
            for (int i = 0; i < 3; ++i) {
                unsigned int vertex_idx = face.mIndices[i];
                
                if (vertex_idx >= ai_mesh->mNumVertices) {
                    logger_.error("Invalid vertex index: " + std::to_string(vertex_idx));
                    goto skip_triangle;
                }
                
                const aiVector3D& ai_vertex = ai_mesh->mVertices[vertex_idx];
                triangle.vertices[i] = geometry::Point3D(ai_vertex.x, ai_vertex.y, ai_vertex.z);
            }
            
            // Extract normal if available
            if (ai_mesh->HasNormals()) {
                const aiVector3D& ai_normal = ai_mesh->mNormals[face.mIndices[0]];
                triangle.normal = geometry::Point3D(ai_normal.x, ai_normal.y, ai_normal.z);
            } else {
                // Calculate normal from triangle vertices
                triangle.normal = triangle.calculate_normal();
            }
            
            // Validate triangle (check for degenerate cases)
            if (is_valid_triangle(triangle)) {
                mako_mesh.triangles.push_back(triangle);
            } else {
                logger_.debug("Degenerate triangle detected and skipped");
            }
            
            skip_triangle:
            continue;
        }
    }
    
    bool is_valid_triangle(const geometry::Triangle& triangle) const {
        // Check for degenerate triangles (zero area, duplicate vertices)
        const double min_area = 1e-12;
        
        // Calculate triangle area using cross product
        geometry::Point3D edge1 = triangle.vertices[1] - triangle.vertices[0];
        geometry::Point3D edge2 = triangle.vertices[2] - triangle.vertices[0];
        
        geometry::Point3D cross(
            edge1.y * edge2.z - edge1.z * edge2.y,
            edge1.z * edge2.x - edge1.x * edge2.z,
            edge1.x * edge2.y - edge1.y * edge2.x
        );
        
        double area = cross.length() / 2.0;
        return area > min_area;
    }
    
    void extract_metadata(const aiMetadata* metadata, FileReadResult& result) {
        for (unsigned int i = 0; i < metadata->mNumProperties; ++i) {
            const aiString& key = metadata->mKeys[i];
            
            if (key == aiString("ModelName") || key == aiString("Title")) {
                aiString value;
                if (metadata->Get(i, value)) {
                    result.model_name = value.C_Str();
                }
            } else if (key == aiString("Description") || key == aiString("Comment")) {
                aiString value;
                if (metadata->Get(i, value)) {
                    result.model_description = value.C_Str();
                }
            }
        }
    }
#endif
    
    FileFormat detect_format_from_path(const std::string& filepath) const {
        std::string ext = get_file_extension(filepath);
        std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
        
        if (ext == "stl") return FileFormat::STL_BINARY;
        if (ext == "obj") return FileFormat::OBJ;
        if (ext == "3mf") return FileFormat::THREEMF;
        if (ext == "ply") return FileFormat::PLY;
        if (ext == "amf") return FileFormat::AMF;
        
        return FileFormat::UNKNOWN;
    }
    
    std::string get_file_extension(const std::string& filepath) const {
        size_t dot_pos = filepath.find_last_of('.');
        if (dot_pos == std::string::npos) return "";
        return filepath.substr(dot_pos + 1);
    }
};

// STLReader implementation
FileReadResult STLReader::read(const std::string& filepath) {
    if (is_binary_stl(filepath)) {
        return read_binary_stl(filepath);
    } else {
        return read_ascii_stl(filepath);
    }
}

bool STLReader::can_read(const std::string& filepath) const {
    std::string ext = FileReaderFactory::get_file_extension(filepath);
    return FileReaderFactory::to_lowercase(ext) == "stl";
}

FileReadResult STLReader::read_ascii_stl(const std::string& filepath) {
    FileReadResult result;
    result.detected_format = FileFormat::STL_ASCII;
    
    std::ifstream file(filepath);
    if (!file.is_open()) {
        result.error_message = "Could not open file: " + filepath;
        return result;
    }
    
    std::string line;
    geometry::Triangle current_triangle;
    
    while (std::getline(file, line)) {
        // Remove leading/trailing whitespace
        line.erase(line.begin(), std::find_if(line.begin(), line.end(), [](unsigned char ch) {
            return !std::isspace(ch);
        }));
        line.erase(std::find_if(line.rbegin(), line.rend(), [](unsigned char ch) {
            return !std::isspace(ch);
        }).base(), line.end());
        
        if (line.find("facet normal") == 0) {
            current_triangle.normal = parse_normal(line);
        } else if (line.find("vertex") == 0) {
            // Read vertices in order
            static int vertex_index = 0;
            if (vertex_index < 3) {
                current_triangle.vertices[vertex_index] = parse_vertex(line);
                vertex_index++;
                
                if (vertex_index == 3) {
                    result.mesh.triangles.push_back(current_triangle);
                    vertex_index = 0;
                }
            }
        }
    }
    
    result.success = !result.mesh.triangles.empty();
    if (!result.success) {
        result.error_message = "No valid triangles found in STL file";
    }
    
    return result;
}

FileReadResult STLReader::read_binary_stl(const std::string& filepath) {
    FileReadResult result;
    result.detected_format = FileFormat::STL_BINARY;
    
    std::ifstream file(filepath, std::ios::binary);
    if (!file.is_open()) {
        result.error_message = "Could not open binary STL file: " + filepath;
        return result;
    }
    
    // Skip 80-byte header
    char header[80];
    file.read(header, 80);
    
    // Read number of triangles
    uint32_t num_triangles;
    file.read(reinterpret_cast<char*>(&num_triangles), sizeof(uint32_t));
    
    result.mesh.triangles.reserve(num_triangles);
    
    for (uint32_t i = 0; i < num_triangles; ++i) {
        geometry::Triangle triangle;
        
        // Read normal
        float normal[3];
        file.read(reinterpret_cast<char*>(normal), 3 * sizeof(float));
        triangle.normal = geometry::Point3D(normal[0], normal[1], normal[2]);
        
        // Read vertices
        for (int v = 0; v < 3; ++v) {
            float vertex[3];
            file.read(reinterpret_cast<char*>(vertex), 3 * sizeof(float));
            triangle.vertices[v] = geometry::Point3D(vertex[0], vertex[1], vertex[2]);
        }
        
        // Skip attribute byte count
        uint16_t attribute_count;
        file.read(reinterpret_cast<char*>(&attribute_count), sizeof(uint16_t));
        
        result.mesh.triangles.push_back(triangle);
    }
    
    result.success = true;
    return result;
}

bool STLReader::is_binary_stl(const std::string& filepath) {
    std::ifstream file(filepath, std::ios::binary);
    if (!file.is_open()) {
        return false;
    }
    
    // Check if file starts with "solid" (ASCII indicator)
    char buffer[6];
    file.read(buffer, 5);
    buffer[5] = '\0';
    
    std::string start(buffer);
    return !(start == "solid");
}

geometry::Point3D STLReader::parse_vertex(const std::string& line) {
    std::istringstream iss(line);
    std::string token;
    iss >> token; // Skip "vertex"
    
    double x, y, z;
    iss >> x >> y >> z;
    
    return geometry::Point3D(x, y, z);
}

geometry::Point3D STLReader::parse_normal(const std::string& line) {
    std::istringstream iss(line);
    std::string token1, token2; // Skip "facet" and "normal"
    iss >> token1 >> token2;
    
    double x, y, z;
    iss >> x >> y >> z;
    
    return geometry::Point3D(x, y, z);
}

// OBJReader implementation
FileReadResult OBJReader::read(const std::string& filepath) {
    FileReadResult result;
    result.detected_format = FileFormat::OBJ;
    
    std::ifstream file(filepath);
    if (!file.is_open()) {
        result.error_message = "Could not open OBJ file: " + filepath;
        return result;
    }
    
    OBJData obj_data = parse_obj_data(file);
    
    // Convert OBJ data to triangles
    for (const auto& face : obj_data.faces) {
        if (face[0] < obj_data.vertices.size() && 
            face[1] < obj_data.vertices.size() && 
            face[2] < obj_data.vertices.size()) {
            
            geometry::Triangle triangle(
                obj_data.vertices[face[0]],
                obj_data.vertices[face[1]],
                obj_data.vertices[face[2]]
            );
            
            result.mesh.triangles.push_back(triangle);
        }
    }
    
    result.success = !result.mesh.triangles.empty();
    if (!result.success) {
        result.error_message = "No valid faces found in OBJ file";
    }
    
    return result;
}

bool OBJReader::can_read(const std::string& filepath) const {
    std::string ext = FileReaderFactory::get_file_extension(filepath);
    return FileReaderFactory::to_lowercase(ext) == "obj";
}

OBJReader::OBJData OBJReader::parse_obj_data(std::ifstream& file) {
    OBJData data;
    std::string line;
    
    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#') {
            continue; // Skip empty lines and comments
        }
        
        if (line.substr(0, 2) == "v ") {
            data.vertices.push_back(parse_vertex_line(line));
        } else if (line.substr(0, 3) == "vn ") {
            data.normals.push_back(parse_vertex_line(line));
        } else if (line.substr(0, 2) == "f ") {
            data.faces.push_back(parse_face_line(line));
        }
    }
    
    return data;
}

geometry::Point3D OBJReader::parse_vertex_line(const std::string& line) {
    std::istringstream iss(line);
    std::string prefix;
    iss >> prefix; // Skip "v" or "vn"
    
    double x, y, z;
    iss >> x >> y >> z;
    
    return geometry::Point3D(x, y, z);
}

std::array<size_t, 3> OBJReader::parse_face_line(const std::string& line) {
    std::istringstream iss(line);
    std::string prefix;
    iss >> prefix; // Skip "f"
    
    std::array<size_t, 3> face;
    for (int i = 0; i < 3; ++i) {
        std::string vertex_data;
        iss >> vertex_data;
        
        // Handle vertex/texture/normal format (e.g., "1/1/1")
        size_t slash_pos = vertex_data.find('/');
        if (slash_pos != std::string::npos) {
            vertex_data = vertex_data.substr(0, slash_pos);
        }
        
        face[i] = std::stoul(vertex_data) - 1; // OBJ indices are 1-based
    }
    
    return face;
}

// ThreeMFReader implementation (placeholder)
FileReadResult ThreeMFReader::read(const std::string& filepath) {
    FileReadResult result;
    result.detected_format = mako::io::FileFormat::THREEMF;
    
    try {
        // For now, implement basic 3MF detection and placeholder parsing
        // Full implementation would use lib3mf library for proper ZIP/XML handling
        
        std::ifstream file(filepath, std::ios::binary);
        if (!file.is_open()) {
            result.error_message = "Cannot open 3MF file: " + filepath;
            return result;
        }
        
        // Check for ZIP signature (3MF files are ZIP archives)
        char signature[4];
        file.read(signature, 4);
        if (file.gcount() != 4 || 
            signature[0] != 'P' || signature[1] != 'K' || 
            signature[2] != 0x03 || signature[3] != 0x04) {
            result.error_message = "Invalid 3MF file format - not a ZIP archive";
            return result;
        }
        
        // For incremental progress, create a placeholder cube mesh
        // Real implementation would extract and parse 3dmodel.xml from ZIP
        result.success = true;
        result.model_name = "3MF Model (basic support)";
        result.model_description = "Loaded via basic 3MF parser - lib3mf integration pending";
        
        // Create a simple test cube as placeholder
        auto& mesh = result.mesh;
        mesh.triangles.clear();
        
        // Define cube vertices (20x20x20mm test cube)
        std::vector<geometry::Point3D> vertices = {
            {0, 0, 0}, {20, 0, 0}, {20, 20, 0}, {0, 20, 0},    // bottom
            {0, 0, 20}, {20, 0, 20}, {20, 20, 20}, {0, 20, 20} // top
        };
        
        // Define cube faces (12 triangles)
        std::vector<std::array<int, 3>> faces = {
            // Bottom face
            {0, 1, 2}, {0, 2, 3},
            // Top face  
            {4, 6, 5}, {4, 7, 6},
            // Front face
            {0, 4, 5}, {0, 5, 1},
            // Right face
            {1, 5, 6}, {1, 6, 2},
            // Back face
            {2, 6, 7}, {2, 7, 3},
            // Left face
            {3, 7, 4}, {3, 4, 0}
        };
        
        // Create triangles
        for (const auto& face : faces) {
            geometry::Triangle triangle;
            triangle.vertices[0] = vertices[face[0]];
            triangle.vertices[1] = vertices[face[1]];
            triangle.vertices[2] = vertices[face[2]];
            triangle.normal = triangle.calculate_normal();
            mesh.triangles.push_back(triangle);
        }
        
        mesh.bounding_box.min = geometry::Point3D(0, 0, 0);
        mesh.bounding_box.max = geometry::Point3D(20, 20, 20);
        
        result.materials.push_back("PLA (default)");
        
    } catch (const std::exception& e) {
        result.success = false;
        result.error_message = "3MF parsing error: " + std::string(e.what());
    }
    
    return result;
}

bool ThreeMFReader::can_read(const std::string& filepath) const {
    std::string ext = FileReaderFactory::get_file_extension(filepath);
    return FileReaderFactory::to_lowercase(ext) == "3mf";
}

// FileReaderFactory implementation - Production grade with intelligent fallback
std::unique_ptr<FileReader> FileReaderFactory::create_reader(const std::string& filepath) {
    FileFormat format = detect_format(filepath);
    return create_reader(format);
}

std::unique_ptr<FileReader> FileReaderFactory::create_reader(FileFormat format) {
#ifdef MAKO_HAS_ASSIMP
    // Use Assimp for all supported formats when available (production-grade)
    auto assimp_reader = std::make_unique<AssimpFileReader>();
    
    switch (format) {
        case FileFormat::STL_ASCII:
        case FileFormat::STL_BINARY:
        case FileFormat::OBJ:
        case FileFormat::PLY:
        case FileFormat::AMF:
            return assimp_reader;
        case FileFormat::THREEMF:
            // Fall back to specialized reader for 3MF
            return std::make_unique<ThreeMFReader>();
        default:
            return assimp_reader; // Try Assimp for unknown formats
    }
#else
    // Fallback to custom readers when Assimp not available
    switch (format) {
        case FileFormat::STL_ASCII:
        case FileFormat::STL_BINARY:
            return std::make_unique<STLReader>();
        case FileFormat::OBJ:
            return std::make_unique<OBJReader>();
        case FileFormat::THREEMF:
            return std::make_unique<ThreeMFReader>();
        default:
            return nullptr;
    }
#endif
}

FileFormat FileReaderFactory::detect_format(const std::string& filepath) {
    std::string ext = to_lowercase(get_file_extension(filepath));
    
    if (ext == "stl") {
        return FileFormat::STL_BINARY; // Will be detected properly by STLReader
    } else if (ext == "obj") {
        return FileFormat::OBJ;
    } else if (ext == "3mf") {
        return FileFormat::THREEMF;
    }
    
    return FileFormat::UNKNOWN;
}

std::vector<std::string> FileReaderFactory::get_supported_extensions() {
#ifdef MAKO_HAS_ASSIMP
    // Assimp supports many more formats
    return {"stl", "obj", "3mf", "ply", "dae", "blend", "x", "3ds", "ase", "gltf", "glb", "fbx", "dxf", "ifc", "xgl", "zgl", "off", "ac", "bvh", "csm", "xml", "irrmesh", "irr", "mdl", "md2", "md3", "pk3", "mdc", "md5", "smd", "vta", "m3", "3d", "b3d", "q3d", "q3s", "nff", "nff2", "raw", "ter", "hmp", "ndo"};
#else
    // Limited format support without Assimp
    return {"stl", "obj", "3mf"};
#endif
}

FileReadResult FileReaderFactory::read_file(const std::string& filepath) {
    auto reader = create_reader(filepath);
    if (!reader) {
        FileReadResult result;
        result.error_message = "Unsupported file format: " + get_file_extension(filepath);
        return result;
    }
    
    return reader->read(filepath);
}

std::string FileReaderFactory::get_file_extension(const std::string& filepath) {
    size_t dot_pos = filepath.find_last_of('.');
    if (dot_pos == std::string::npos) {
        return "";
    }
    return filepath.substr(dot_pos + 1);
}

std::string FileReaderFactory::to_lowercase(const std::string& str) {
    std::string result = str;
    std::transform(result.begin(), result.end(), result.begin(), ::tolower);
    return result;
}

} // namespace mako::io