#include "file_reader.hpp"
#include "../../utils/logging.hpp"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <cstring>

namespace mako::io {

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
    result.detected_format = FileFormat::THREEMF;
    result.error_message = "3MF support not yet implemented";
    return result;
}

bool ThreeMFReader::can_read(const std::string& filepath) const {
    std::string ext = FileReaderFactory::get_file_extension(filepath);
    return FileReaderFactory::to_lowercase(ext) == "3mf";
}

// FileReaderFactory implementation
std::unique_ptr<FileReader> FileReaderFactory::create_reader(const std::string& filepath) {
    FileFormat format = detect_format(filepath);
    return create_reader(format);
}

std::unique_ptr<FileReader> FileReaderFactory::create_reader(FileFormat format) {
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
    return {"stl", "obj", "3mf"};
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