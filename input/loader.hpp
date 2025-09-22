#pragma once

#include "../engine/mesh.hpp"
#include <string>

// MINIMAL LOADER INTERFACE - Single responsibility: load files into meshes
namespace turbo_snail {
namespace io {

class Loader {
public:
    // CLEAR: One function, one purpose
    static Mesh load_file(const std::string& filepath);
    
    // LOGICAL: Check before loading
    static bool can_load(const std::string& filepath);
    
private:
    // MODULAR: Each format handled separately
    static Mesh load_stl(const std::string& filepath);
    static Mesh load_obj(const std::string& filepath); 
    static Mesh load_3mf(const std::string& filepath);
};

} // namespace io
} // namespace turbo_snail