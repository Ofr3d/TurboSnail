#pragma once

#include "../engine/mesh.hpp"
#include "../engine/types.hpp"
#include <string>

// MINIMAL APPLICATION STATE - Single source of truth
namespace turbo_snail {
namespace app {

class TurboSnailApp {
public:
    // CLEAR: Essential app operations only
    bool initialize();
    void run();
    void shutdown();
    
    // LOGICAL: User actions
    bool load_model(const std::string& filepath);
    void set_filament(int preset_index);
    void set_view_mode(ViewConfig::Mode mode);
    
    // SMART: Read-only access to state
    const Mesh& get_current_mesh() const { return current_mesh; }
    const ViewConfig& get_view_config() const { return view_config; }
    bool has_model() const { return model_loaded; }
    
private:
    // MINIMAL STATE: Only what's absolutely necessary
    Mesh current_mesh;
    ViewConfig view_config;
    bool model_loaded = false;
    bool app_running = true;
    
    // MODULAR: UI separated from logic
    void render_ui();
    void handle_file_dialog();
};

} // namespace app
} // namespace turbo_snail