#pragma once

#include "../geometry/geometry_types.hpp"
#include <string>
#include <memory>
#include <vector>

namespace mako::io {

// File format enumeration
enum class FileFormat {
    UNKNOWN,
    STL_ASCII,
    STL_BINARY,
    OBJ,
    PLY,
    AMF,
    THREEMF
};

// File reading result
struct FileReadResult {
    bool success = false;
    std::string error_message;
    geometry::Mesh mesh;
    FileFormat detected_format = FileFormat::UNKNOWN;
    
    // Metadata (for formats that support it)
    std::string model_name;
    std::string model_description;
    std::vector<std::string> materials;
};

// Base file reader interface
class FileReader {
public:
    virtual ~FileReader() = default;
    virtual FileReadResult read(const std::string& filepath) = 0;
    virtual bool can_read(const std::string& filepath) const = 0;
    virtual FileFormat get_format() const = 0;
};

// STL file reader
class STLReader : public FileReader {
public:
    FileReadResult read(const std::string& filepath) override;
    bool can_read(const std::string& filepath) const override;
    FileFormat get_format() const override { return FileFormat::STL_BINARY; }
    
private:
    FileReadResult read_ascii_stl(const std::string& filepath);
    FileReadResult read_binary_stl(const std::string& filepath);
    bool is_binary_stl(const std::string& filepath);
    
    // Helper functions for parsing
    geometry::Point3D parse_vertex(const std::string& line);
    geometry::Point3D parse_normal(const std::string& line);
    bool parse_triangle_block(std::ifstream& file, geometry::Triangle& triangle);
};

// OBJ file reader
class OBJReader : public FileReader {
public:
    FileReadResult read(const std::string& filepath) override;
    bool can_read(const std::string& filepath) const override;
    FileFormat get_format() const override { return FileFormat::OBJ; }
    
private:
    struct OBJData {
        std::vector<geometry::Point3D> vertices;
        std::vector<geometry::Point3D> normals;
        std::vector<std::array<size_t, 3>> faces;
    };
    
    OBJData parse_obj_data(std::ifstream& file);
    geometry::Point3D parse_vertex_line(const std::string& line);
    std::array<size_t, 3> parse_face_line(const std::string& line);
};

// 3MF file reader (basic implementation)
class ThreeMFReader : public FileReader {
public:
    FileReadResult read(const std::string& filepath) override;
    bool can_read(const std::string& filepath) const override;
    FileFormat get_format() const override { return FileFormat::THREEMF; }
    
private:
    // Basic 3MF support - would use lib3mf in full implementation
    FileReadResult read_3mf_archive(const std::string& filepath);
};

// Main file reader factory
class FileReaderFactory {
public:
    static std::unique_ptr<FileReader> create_reader(const std::string& filepath);
    static std::unique_ptr<FileReader> create_reader(FileFormat format);
    static FileFormat detect_format(const std::string& filepath);
    static std::vector<std::string> get_supported_extensions();
    
    // Convenience function to read any supported file
    static FileReadResult read_file(const std::string& filepath);
    
    // Utility functions (made public for access)
    static std::string get_file_extension(const std::string& filepath);
    static std::string to_lowercase(const std::string& str);
};

} // namespace mako::io