# TurboSnail Project Management System

## Overview

The TurboSnail Project Management System provides a comprehensive solution for managing 3D printing projects, including complete session save/restore functionality, project templates, recent projects tracking, and auto-recovery capabilities.

## Architecture

### Core Components

1. **Project (`config/project/project.hpp`)** - Core project data structure
2. **ProjectManager (`config/project/project_manager.hpp`)** - Main project management system
3. **ProjectTemplate (`config/project/project_template.hpp`)** - Template system for project creation
4. **RecentProjects (`config/project/recent_projects.hpp`)** - Recent projects tracking
5. **ProjectSerializer (`config/project/project_serializer.hpp`)** - Serialization/deserialization system

### Integration Points

- **SlicerApp** - Main application integration point
- **UnifiedConfig** - Configuration synchronization
- **MultiFormatLoader** - Model loading integration
- **GUI Components** - ImGui-based interface

## Features

### 1. Complete Project Management

- **Project Creation**: Create new projects with names, descriptions, and metadata
- **Project Loading**: Open existing projects from `.tsproj` files
- **Project Saving**: Save projects with all settings, models, and state
- **Project Templates**: Create projects from predefined templates
- **Project Export/Import**: Share projects across systems

### 2. Session Persistence

- **Complete State Capture**: Save all models, settings, configurations, and metadata
- **Configuration Sync**: Automatically synchronize with unified configuration system
- **Model References**: Handle both embedded and external model files
- **Version Control**: Track project versions and compatibility

### 3. Template System

- **Built-in Templates**: Predefined templates for common use cases:
  - Calibration models
  - Functional parts
  - Artistic models
  - Test prints
- **User Templates**: Create custom templates from existing projects
- **Template Categories**: Organize templates by category and difficulty
- **Template Search**: Find templates by name, category, or keywords

### 4. Recent Projects Tracking

- **MRU List**: Maintain most recently used projects list
- **Project Metadata**: Cache project information for quick access
- **Search & Filter**: Find projects by name, date, or tags
- **Favorites System**: Mark frequently used projects
- **Thumbnail Preview**: Visual previews of recent projects

### 5. Auto-Recovery System

- **Auto-Save**: Automatically save projects at configurable intervals
- **Crash Recovery**: Detect and recover from unexpected crashes
- **Backup Management**: Maintain multiple backup versions
- **Recovery Interface**: User-friendly recovery dialogs

### 6. User Interface

- **Project Browser**: Visual grid-based project browser
- **File Dialogs**: Native file dialogs with project filters
- **Properties Panel**: Detailed project information and statistics
- **Template Selection**: Visual template selection interface
- **Recent Projects Menu**: Quick access to recent projects

## File Format

### Project File Structure (.tsproj)

```json
{
  "metadata": {
    "name": "Project Name",
    "description": "Project Description",
    "author": "Author Name",
    "version": "1.0",
    "format_version": "1.0",
    "created_at": 1704067200,
    "modified_at": 1704067260,
    "auto_save": true,
    "auto_save_interval": 300,
    "backup_enabled": true,
    "backup_count": 5
  },
  "models": [
    {
      "original_path": "/path/to/model.stl",
      "display_name": "Model Name",
      "file_format": "STL",
      "is_embedded": false,
      "transform": {
        "position": [0.0, 0.0, 0.0],
        "rotation": [0.0, 0.0, 0.0],
        "scale": [1.0, 1.0, 1.0]
      },
      "metadata": {
        "triangle_count": 1000,
        "volume": 15000.0,
        "bounding_box": [0.0, 0.0, 0.0, 100.0, 100.0, 50.0],
        "material_type": "PLA",
        "print_temperature": 200.0,
        "bed_temperature": 60.0
      }
    }
  ],
  "config": {
    "quality_preset": "Standard",
    "material_profile": "PLA",
    "printer_profile": "Generic",
    "print_settings": {},
    "support_settings": {},
    "material_settings": {},
    "advanced_settings": {}
  },
  "stats": {
    "total_models": 1,
    "total_triangles": 1000,
    "estimated_print_time": 2.5,
    "estimated_filament_usage": 15000.0,
    "estimated_cost": 1.50
  }
}
```

## API Usage

### Creating a New Project

```cpp
#include "config/project/project_manager.hpp"

// Create project through manager
auto& manager = turbo_snail::project::ProjectManager::instance();
auto project = manager.create_new_project("My Project", "Project description");

if (project) {
    // Add models
    project->add_model("/path/to/model.stl");

    // Save project
    manager.save_project(project.get(), "/path/to/project.tsproj");
}
```

### Opening an Existing Project

```cpp
// Open project
auto project = manager.open_project("/path/to/project.tsproj");

if (project) {
    // Access project data
    const auto& models = project->get_models();
    const auto& config = project->get_config();

    // Apply configuration to system
    project->apply_config_to_unified();
}
```

### Using Templates

```cpp
// Get available templates
auto templates = manager.get_available_templates();

// Create project from template
if (!templates.empty()) {
    auto project = manager.create_project_from_template(templates[0]);

    if (project) {
        // Project is ready with template settings applied
    }
}
```

### Recent Projects Management

```cpp
// Get recent projects
auto recent_projects = manager.get_recent_projects();

// Add project to recent list
manager.add_to_recent_projects("/path/to/project.tsproj");

// Access recent projects manager directly
auto& recent_manager = turbo_snail::project::RecentProjectsManager::instance();
auto detailed_recent = recent_manager.get_recent_projects();
```

### Auto-Recovery

```cpp
// Check for crash recovery candidates
bool has_recovery = manager.check_for_crash_recovery();

if (has_recovery) {
    auto candidates = manager.get_crash_recovery_candidates();

    // Present recovery options to user
    for (const auto& candidate : candidates) {
        if (user_wants_to_recover(candidate)) {
            manager.recover_from_crash(candidate);
        }
    }
}
```

## Integration with SlicerApp

### Project Management Methods

```cpp
class SlicerApp {
public:
    // Project creation
    std::unique_ptr<project::Project> create_new_project(
        const std::string& name,
        const std::string& description = ""
    );

    // Project operations
    std::unique_ptr<project::Project> open_project(
        const std::filesystem::path& project_path
    );
    bool save_project(project::Project* project,
                     const std::filesystem::path& project_path = "");
    bool close_project(project::Project* project);

    // Templates
    std::unique_ptr<project::Project> create_project_from_template(
        const std::string& template_name
    );
    std::vector<std::string> get_available_templates() const;

    // Recent projects
    std::vector<std::filesystem::path> get_recent_projects() const;
    bool add_to_recent_projects(const std::filesystem::path& project_path);
};
```

### Configuration Synchronization

The project management system automatically synchronizes with the unified configuration system:

```cpp
// Capture current configuration into project
project->capture_current_config();

// Apply project configuration to unified system
project->apply_config_to_unified();

// Two-way synchronization
slicer_app->sync_project_with_config(project);
```

## GUI Components

### Project Management UI

```cpp
#include "ui/imgui/project_management.hpp"

// Create project management UI
turbo_snail::ui::ProjectManagementUI project_ui;

// Initialize
project_ui.initialize();

// Set callbacks
project_ui.set_callbacks(
    [](const std::filesystem::path& path) {
        // Project created callback
    },
    [](const std::filesystem::path& path) {
        // Project opened callback
    },
    [](const std::filesystem::path& path) {
        // Project saved callback
    },
    []() {
        // Project closed callback
    }
);

// Render in main loop
project_ui.render();
```

### Menu Integration

```cpp
// Add project menu to menu bar
turbo_snail::ui::ProjectMenuBar::render_project_menu(project_ui);

// Add project toolbar
turbo_snail::ui::ProjectToolbar::render_toolbar(project_ui);
```

## Configuration

### Project Manager Settings

```cpp
// Set default project directory
manager.set_default_project_directory("/path/to/projects");

// Configure auto-save
manager.enable_auto_save(true);
manager.set_auto_save_interval(300); // 5 minutes

// Configure recent projects
manager.set_max_recent_projects(10);
```

### Recent Projects Configuration

```cpp
turbo_snail::project::RecentProjectsConfig config;
config.max_entries = 20;
config.enable_thumbnails = true;
config.thumbnail_size = 256;
config.auto_cleanup = true;
config.cleanup_interval_hours = 24;
```

## Error Handling

### Common Error Cases

```cpp
try {
    auto project = manager.open_project("/path/to/project.tsproj");
    if (!project) {
        // Handle failed project load
        logger_.error("Failed to load project");
        return;
    }

    // Use project
    project->capture_current_config();

} catch (const std::exception& e) {
    // Handle exceptions
    logger_.error("Project management error: {}", e.what());
}
```

### Validation

```cpp
// Validate project structure
project->validate_project();

// Check for warnings
const auto& metadata = project->get_metadata();
if (!metadata.warnings.empty()) {
    for (const auto& warning : metadata.warnings) {
        logger_.warn("Project warning: {}", warning);
    }
}
```

## Performance Considerations

### Large Projects

- Use embedded models for better portability
- Enable compression for large project files
- Configure appropriate auto-save intervals
- Use thumbnail previews for large model libraries

### Memory Management

- Projects use shared pointers for efficient memory management
- Model data can be embedded or referenced externally
- Recent projects metadata is cached for quick access
- Template data is loaded on-demand

## Best Practices

### Project Organization

1. **Use descriptive names** - Make projects easily identifiable
2. **Organize by category** - Use templates and folders for organization
3. **Regular saves** - Enable auto-save for important projects
4. **Version control** - Use project naming conventions for versions
5. **Backup strategy** - Configure appropriate backup settings

### Template Usage

1. **Choose appropriate templates** - Match template to project type
2. **Customize templates** - Modify template settings as needed
3. **Create custom templates** - Save frequently used configurations
4. **Template organization** - Use categories and tags for templates

### Performance Optimization

1. **Limit embedded models** - Use external references for large models
2. **Configure auto-save** - Balance safety with performance
3. **Manage recent projects** - Keep recent projects list manageable
4. **Use thumbnails** - Enable thumbnails for visual project identification

## Testing

### Running Tests

```bash
# Build tests
cmake --build build --target project_management_tests

# Run tests
./build/project_management_tests
```

### Test Coverage

The test suite covers:
- Project creation, loading, and saving
- Template system functionality
- Recent projects tracking
- Auto-recovery system
- Configuration synchronization
- Error handling and edge cases
- Performance with large projects

## Future Enhancements

### Planned Features

1. **Cloud Integration** - Sync projects across devices
2. **Collaboration Features** - Share and collaborate on projects
3. **Advanced Templates** - More sophisticated template system
4. **Project Analytics** - Usage statistics and insights
5. **Import/Export Formats** - Support for more file formats
6. **Version Control Integration** - Git integration for projects

### API Extensions

```cpp
// Future API concepts
class ProjectCloudManager {
    bool sync_to_cloud(const Project* project);
    std::vector<Project> get_cloud_projects();
    bool share_project(const std::string& project_id,
                       const std::string& user_email);
};

class ProjectCollaboration {
    bool invite_collaborator(const std::string& project_id,
                           const std::string& user_email);
    std::vector<Collaborator> get_collaborators(const std::string& project_id);
    ConflictResolution resolve_conflicts(const std::string& project_id);
};
```

## Troubleshooting

### Common Issues

**Project won't load**
- Check file permissions
- Verify file format compatibility
- Look for missing model references

**Auto-save not working**
- Check auto-save configuration
- Verify write permissions
- Check available disk space

**Recent projects not showing**
- Verify recent projects configuration
- Check file paths are accessible
- Clear and rebuild recent projects cache

**Templates not available**
- Verify template installation
- Check template directory permissions
- Reinstall templates if needed

### Debug Logging

```cpp
// Enable debug logging
auto& logger = utils::Logger::instance();
logger.set_level(utils::Logger::Level::DEBUG);

// Project management operations will log detailed information
```

## Conclusion

The TurboSnail Project Management System provides a comprehensive solution for managing 3D printing projects with professional-grade features including complete session persistence, template management, recent projects tracking, and robust auto-recovery capabilities. The system is designed for both individual makers and commercial use, with scalability and performance in mind.

For support and feature requests, please refer to the TurboSnail documentation or community forums.