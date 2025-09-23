/**
 * @file project_management.cpp
 * @brief Implementation of project management UI components
 */

#include "project_management.hpp"
#include "../../config/project/project_manager.hpp"
#include "../../config/project/recent_projects.hpp"
#include "../../utils/logging.hpp"
#include <algorithm>
#include <sstream>

// ImGui headers
#include <imgui.h>
#include <imgui_internal.h>

namespace turbo_snail {
namespace ui {

ProjectManagementUI::ProjectManagementUI() : current_project_(nullptr), initialized_(false) {
    // Initialize UI state with defaults
    ui_state_.show_thumbnails = true;
    ui_state_.show_project_stats = true;
    ui_state_.show_preview_panel = true;
    ui_state_.thumbnail_size = 128.0f;
    ui_state_.sort_option = 0;
}

ProjectManagementUI::~ProjectManagementUI() {
    shutdown();
}

void ProjectManagementUI::initialize() {
    if (initialized_) {
        return;
    }

    // Initialize project manager
    auto& project_manager = project::ProjectManager::instance();
    if (!project_manager.initialize()) {
        utils::Logger::instance().error("Failed to initialize project manager");
        return;
    }

    // Initialize recent projects manager
    auto& recent_manager = project::RecentProjectsManager::instance();
    if (!recent_manager.initialize()) {
        utils::Logger::instance().error("Failed to initialize recent projects manager");
        return;
    }

    // Load UI preferences
    ProjectPreferences::load_preferences(ui_state_);

    // Register drag drop types
    ProjectDragDrop::setup_drag_drop_types();

    initialized_ = true;
    utils::Logger::instance().info("Project management UI initialized");
}

void ProjectManagementUI::shutdown() {
    if (!initialized_) {
        return;
    }

    // Save UI preferences
    ProjectPreferences::save_preferences(ui_state_);

    // Shutdown project manager
    auto& project_manager = project::ProjectManager::instance();
    project_manager.shutdown();

    // Shutdown recent projects manager
    auto& recent_manager = project::RecentProjectsManager::instance();
    recent_manager.shutdown();

    initialized_ = false;
    utils::Logger::instance().info("Project management UI shutdown");
}

void ProjectManagementUI::render() {
    if (!initialized_) {
        return;
    }

    // Handle keyboard shortcuts
    ProjectShortcuts::handle_shortcuts(*this);

    // Handle drag and drop
    ProjectDragDrop::handle_drag_drop(*this);

    // Render dialogs
    render_dialogs();

    // Render panels
    render_panels();
}

void ProjectManagementUI::render_menu_bar() {
    ProjectMenuBar::render_project_menu(*this);
}

void ProjectManagementUI::render_dialogs() {
    if (ui_state_.show_new_project_dialog) {
        render_new_project_dialog();
    }

    if (ui_state_.show_open_project_dialog) {
        render_open_project_dialog();
    }

    if (ui_state_.show_save_project_dialog) {
        render_save_project_dialog();
    }

    if (ui_state_.show_save_as_project_dialog) {
        render_save_as_project_dialog();
    }

    if (ui_state_.show_project_properties_dialog) {
        render_project_properties_dialog();
    }

    if (ui_state_.show_template_selection_dialog) {
        render_template_selection_dialog_internal();
    }

    if (ui_state_.show_recovery_dialog) {
        render_recovery_dialog_internal();
    }

    if (file_dialog_active_) {
        render_file_dialog();
    }
}

void ProjectManagementUI::render_panels() {
    if (ui_state_.show_recent_projects_panel) {
        render_recent_projects_panel();
    }

    if (ui_state_.show_project_browser) {
        render_project_browser();
    }
}

ProjectDialogResult ProjectManagementUI::show_new_project_dialog() {
    ProjectDialogResult result;

    ui_state_.show_new_project_dialog = true;
    ui_state_.new_project_name.clear();
    ui_state_.new_project_description.clear();
    ui_state_.selected_template.clear();

    return result;
}

ProjectDialogResult ProjectManagementUI::show_open_project_dialog() {
    ProjectDialogResult result;

    ui_state_.show_open_project_dialog = true;
    ui_state_.current_path = std::filesystem::current_path();
    ui_state_.file_filter = "Project Files (*.tsproj)";

    return result;
}

ProjectDialogResult ProjectManagementUI::show_save_project_dialog() {
    ProjectDialogResult result;

    if (current_project_ && !current_project_->get_metadata().file_path.empty()) {
        // Save to existing path
        if (current_project_->save(current_project_->get_metadata().file_path)) {
            result.success = true;
            result.file_path = current_project_->get_metadata().file_path;
            if (on_project_saved_) {
                on_project_saved_(result.file_path);
            }
        }
    } else {
        // Show save as dialog
        return show_save_as_project_dialog();
    }

    return result;
}

ProjectDialogResult ProjectManagementUI::show_save_as_project_dialog() {
    ProjectDialogResult result;

    ui_state_.show_save_as_project_dialog = true;
    if (current_project_) {
        ui_state_.current_path = current_project_->get_metadata().file_path.parent_path();
        ui_state_.file_filter = "Project Files (*.tsproj)";
    } else {
        ui_state_.current_path = std::filesystem::current_path();
        ui_state_.file_filter = "Project Files (*.tsproj)";
    }

    return result;
}

void ProjectManagementUI::show_project_properties_dialog() {
    ui_state_.show_project_properties_dialog = true;
}

void ProjectManagementUI::show_template_selection_dialog() {
    ui_state_.show_template_selection_dialog = true;
    ui_state_.template_search.clear();
    ui_state_.template_category_filter = -1;
    ui_state_.template_difficulty_filter = -1;
}

void ProjectManagementUI::show_recovery_dialog() {
    ui_state_.show_recovery_dialog = true;
}

void ProjectManagementUI::render_recent_projects_panel() {
    if (!ImGui::Begin("Recent Projects", &ui_state_.show_recent_projects_panel)) {
        ImGui::End();
        return;
    }

    // Search and filter controls
    if (ImGui::InputText("Search", &ui_state_.recent_projects_search, ImGuiInputTextFlags_CharsUppercase)) {
        // Search logic would be implemented here
    }

    ImGui::SameLine();
    if (ImGui::Button("Refresh")) {
        refresh_project_list();
    }

    ImGui::SameLine();
    ImGui::Checkbox("Favorites", &ui_state_.recent_projects_show_favorites);

    // Recent projects list
    render_recent_projects_list();

    ImGui::End();
}

void ProjectManagementUI::render_project_browser() {
    if (!ImGui::Begin("Project Browser", &ui_state_.show_project_browser)) {
        ImGui::End();
        return;
    }

    // Search and view options
    ImGui::PushItemWidth(200);
    if (ImGui::InputText("Search", &ui_state_.search_query, ImGuiInputTextFlags_CharsUppercase)) {
        update_project_list();
    }
    ImGui::PopItemWidth();

    ImGui::SameLine();
    if (ImGui::Button("New Project")) {
        show_new_project_dialog();
    }

    ImGui::SameLine();
    if (ImGui::Button("Open Project")) {
        show_open_project_dialog();
    }

    // View options
    ImGui::Separator();
    ImGui::Text("View Options:");
    ImGui::Checkbox("Show Thumbnails", &ui_state_.show_thumbnails);
    ImGui::SameLine();
    ImGui::Checkbox("Show Stats", &ui_state_.show_project_stats);
    ImGui::SameLine();
    ImGui::Checkbox("Compact View", &ui_state_.compact_view);

    ImGui::SliderFloat("Thumbnail Size", &ui_state_.thumbnail_size, 64.0f, 256.0f);

    // Sort options
    const char* sort_options[] = {"Name", "Date Modified", "Size", "Print Time"};
    ImGui::Combo("Sort By", &ui_state_.sort_option, sort_options, IM_ARRAYSIZE(sort_options));

    // Project grid
    render_project_grid();

    ImGui::End();
}

void ProjectManagementUI::render_project_properties_panel() {
    if (!current_project_) {
        return;
    }

    if (!ImGui::Begin("Project Properties", &ui_state_.show_project_properties_dialog)) {
        ImGui::End();
        return;
    }

    render_project_details(current_project_);

    ImGui::End();
}

void ProjectManagementUI::render_template_panel() {
    if (!ImGui::Begin("Project Templates", &ui_state_.show_template_selection_dialog)) {
        ImGui::End();
        return;
    }

    render_template_grid();

    ImGui::End();
}

void ProjectManagementUI::render_project_stats_panel() {
    if (!current_project_) {
        return;
    }

    if (!ImGui::Begin("Project Statistics", &ui_state_.show_project_stats)) {
        ImGui::End();
        return;
    }

    render_project_statistics(current_project_);

    ImGui::End();
}

void ProjectManagementUI::render_new_project_dialog() {
    if (!ImGui::Begin("New Project", &ui_state_.show_new_project_dialog, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::End();
        return;
    }

    center_dialog_on_screen();
    add_dialog_padding();

    // Project name input
    ImGui::Text("Project Name:");
    ImGui::SameLine();
    ImGui::HelpMarker("Enter a name for your new project");
    ImGui::PushItemWidth(300);
    if (ImGui::InputText("##project_name", &ui_state_.new_project_name, MAX_PROJECT_NAME_LENGTH)) {
        // Validate project name
        if (ui_state_.new_project_name.length() > MAX_PROJECT_NAME_LENGTH) {
            ui_state_.new_project_name.resize(MAX_PROJECT_NAME_LENGTH);
        }
    }
    ImGui::PopItemWidth();

    // Project description
    ImGui::Text("Description:");
    ImGui::SameLine();
    ImGui::HelpMarker("Optional description for your project");
    ImGui::PushItemWidth(300);
    ImGui::InputTextMultiline("##project_description", &ui_state_.new_project_description,
                             ImVec2(300, 60), ImGuiInputTextFlags_CtrlEnterForNewLine);
    ImGui::PopItemWidth();

    // Template selection
    ImGui::Text("Template:");
    ImGui::SameLine();
    if (ImGui::Button("Choose Template")) {
        show_template_selection_dialog();
    }
    ImGui::SameLine();
    ImGui::Text("%s", ui_state_.selected_template.empty() ? "No template selected" : ui_state_.selected_template.c_str());

    // Dialog buttons
    ImGui::Separator();
    ImGui::SetCursorPosX(ImGui::GetWindowWidth() - 150);

    if (ImGui::Button("Cancel")) {
        ui_state_.show_new_project_dialog = false;
    }
    ImGui::SameLine();

    if (ImGui::Button("Create") && !ui_state_.new_project_name.empty()) {
        // Create new project
        auto& project_manager = project::ProjectManager::instance();
        auto new_project = project_manager.create_new_project(ui_state_.new_project_name, ui_state_.new_project_description);

        if (new_project) {
            // Apply template if selected
            if (!ui_state_.selected_template.empty()) {
                auto template_project = project_manager.create_project_from_template(ui_state_.selected_template);
                if (template_project) {
                    // Copy template settings to new project
                    new_project->set_config(template_project->get_config());
                }
            }

            set_current_project(new_project);
            ui_state_.show_new_project_dialog = false;

            if (on_project_created_) {
                on_project_created_(new_project->get_metadata().file_path);
            }
        }
    }

    ImGui::End();
}

void ProjectManagementUI::render_open_project_dialog() {
    if (!ImGui::Begin("Open Project", &ui_state_.show_open_project_dialog, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::End();
        return;
    }

    center_dialog_on_screen();
    add_dialog_padding();

    // File browser
    render_file_browser(ui_state_.current_path);

    // Dialog buttons
    ImGui::Separator();
    ImGui::SetCursorPosX(ImGui::GetWindowWidth() - 150);

    if (ImGui::Button("Cancel")) {
        ui_state_.show_open_project_dialog = false;
    }
    ImGui::SameLine();

    if (ImGui::Button("Open") && !selected_file_path_.empty()) {
        // Open project
        auto& project_manager = project::ProjectManager::instance();
        auto opened_project = project_manager.open_project(selected_file_path_);

        if (opened_project) {
            set_current_project(opened_project);
            ui_state_.show_open_project_dialog = false;

            if (on_project_opened_) {
                on_project_opened_(selected_file_path_);
            }
        }
    }

    ImGui::End();
}

void ProjectManagementUI::render_save_project_dialog() {
    // This dialog is typically handled by show_save_project_dialog()
    // which may show a confirmation dialog if needed
}

void ProjectManagementUI::render_save_as_project_dialog() {
    if (!ImGui::Begin("Save Project As", &ui_state_.show_save_as_project_dialog, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::End();
        return;
    }

    center_dialog_on_screen();
    add_dialog_padding();

    // File browser for save location
    render_file_browser(ui_state_.current_path);

    // File name input
    ImGui::Text("File Name:");
    ImGui::SameLine();
    ImGui::HelpMarker("Enter the project file name");
    ImGui::PushItemWidth(300);
    std::string file_name = selected_file_path_.filename().string();
    if (ImGui::InputText("##file_name", &file_name, MAX_PATH_LENGTH)) {
        selected_file_path_ = selected_file_path_.parent_path() / file_name;
    }
    ImGui::PopItemWidth();

    // Dialog buttons
    ImGui::Separator();
    ImGui::SetCursorPosX(ImGui::GetWindowWidth() - 150);

    if (ImGui::Button("Cancel")) {
        ui_state_.show_save_as_project_dialog = false;
    }
    ImGui::SameLine();

    if (ImGui::Button("Save") && !selected_file_path_.empty()) {
        // Save project
        if (current_project_) {
            if (current_project_->save_as(selected_file_path_)) {
                ui_state_.show_save_as_project_dialog = false;

                if (on_project_saved_) {
                    on_project_saved_(selected_file_path_);
                }
            }
        }
    }

    ImGui::End();
}

void ProjectManagementUI::render_project_properties_dialog() {
    if (!current_project_ || !ImGui::Begin("Project Properties", &ui_state_.show_project_properties_dialog, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::End();
        return;
    }

    center_dialog_on_screen();
    add_dialog_padding();

    render_project_details(current_project_);

    // Dialog buttons
    ImGui::Separator();
    ImGui::SetCursorPosX(ImGui::GetWindowWidth() - 100);

    if (ImGui::Button("Close")) {
        ui_state_.show_project_properties_dialog = false;
    }

    ImGui::End();
}

void ProjectManagementUI::render_template_selection_dialog_internal() {
    if (!ImGui::Begin("Select Template", &ui_state_.show_template_selection_dialog, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::End();
        return;
    }

    center_dialog_on_screen();
    add_dialog_padding();

    // Template filters and search
    render_template_filters();

    // Template grid
    render_template_grid();

    // Dialog buttons
    ImGui::Separator();
    ImGui::SetCursorPosX(ImGui::GetWindowWidth() - 150);

    if (ImGui::Button("Cancel")) {
        ui_state_.show_template_selection_dialog = false;
    }
    ImGui::SameLine();

    if (ImGui::Button("Select") && !ui_state_.selected_template.empty()) {
        ui_state_.show_template_selection_dialog = false;
    }

    ImGui::End();
}

void ProjectManagementUI::render_recovery_dialog_internal() {
    if (!ImGui::Begin("Crash Recovery", &ui_state_.show_recovery_dialog, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::End();
        return;
    }

    center_dialog_on_screen();
    add_dialog_padding();

    auto& project_manager = project::ProjectManager::instance();
    auto recovery_candidates = project_manager.get_crash_recovery_candidates();

    if (recovery_candidates.empty()) {
        ImGui::Text("No crash recovery candidates found.");
        ImGui::Text("Your projects are safe!");
    } else {
        ImGui::Text("Found %zu project(s) that may need recovery:", recovery_candidates.size());
        ImGui::Separator();

        for (const auto& candidate : recovery_candidates) {
            ImGui::Text("Project: %s", candidate.project_name.c_str());
            ImGui::Text("Last saved: %s", format_date(candidate.timestamp).c_str());
            ImGui::SameLine();
            if (ImGui::Button(("Recover##" + candidate.project_name).c_str())) {
                if (project_manager.recover_from_crash(candidate)) {
                    ImGui::Text("Project recovered successfully!");
                }
            }
            ImGui::Separator();
        }
    }

    // Dialog buttons
    ImGui::Separator();
    ImGui::SetCursorPosX(ImGui::GetWindowWidth() - 100);

    if (ImGui::Button("Close")) {
        ui_state_.show_recovery_dialog = false;
    }

    ImGui::End();
}

void ProjectManagementUI::render_file_dialog() {
    std::string title = file_dialog_save_mode_ ? "Save File" : "Open File";
    if (!ImGui::Begin(title.c_str(), &file_dialog_active_, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::End();
        return;
    }

    center_dialog_on_screen();
    add_dialog_padding();

    // File browser
    render_file_browser(ui_state_.current_path);

    // File filter combo
    render_file_filter_combo();

    // Dialog buttons
    ImGui::Separator();
    ImGui::SetCursorPosX(ImGui::GetWindowWidth() - 150);

    if (ImGui::Button("Cancel")) {
        file_dialog_active_ = false;
    }
    ImGui::SameLine();

    std::string button_text = file_dialog_save_mode_ ? "Save" : "Open";
    if (ImGui::Button(button_text.c_str()) && !selected_file_path_.empty()) {
        file_dialog_active_ = false;
    }

    ImGui::End();
}

void ProjectManagementUI::render_file_browser(const std::filesystem::path& current_path) {
    // Path navigation
    render_path_navigation();

    // File list
    render_file_list(current_path);
}

void ProjectManagementUI::render_file_list(const std::filesystem::path& directory) {
    if (!std::filesystem::exists(directory)) {
        ImGui::Text("Directory does not exist: %s", directory.string().c_str());
        return;
    }

    ImGui::BeginChild("file_list", ImVec2(400, 300), true);

    try {
        // Directories first
        for (const auto& entry : std::filesystem::directory_iterator(directory)) {
            if (entry.is_directory()) {
                std::string dir_name = entry.path().filename().string();
                if (ImGui::Selectable((dir_name + "/").c_str(), false)) {
                    ui_state_.current_path = entry.path();
                }
            }
        }

        // Files
        for (const auto& entry : std::filesystem::directory_iterator(directory)) {
            if (entry.is_regular_file()) {
                std::string file_name = entry.path().filename().string();
                bool is_selected = (selected_file_path_ == entry.path());

                if (ImGui::Selectable(file_name.c_str(), is_selected)) {
                    selected_file_path_ = entry.path();
                }
            }
        }
    } catch (const std::exception& e) {
        ImGui::Text("Error reading directory: %s", e.what());
    }

    ImGui::EndChild();
}

void ProjectManagementUI::render_file_filter_combo() {
    ImGui::Text("File Filter:");
    ImGui::SameLine();
    ImGui::PushItemWidth(200);
    ImGui::Combo("##file_filter", &ui_state_.file_filter,
                 "Project Files (*.tsproj)\0All Files (*.*)\0");
    ImGui::PopItemWidth();
}

void ProjectManagementUI::render_path_navigation() {
    ImGui::Text("Location: %s", ui_state_.current_path.string().c_str());

    // Navigation buttons
    if (ImGui::Button("Up")) {
        if (ui_state_.current_path.has_parent_path()) {
            ui_state_.current_path = ui_state_.current_path.parent_path();
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Home")) {
        ui_state_.current_path = std::filesystem::current_path();
    }
    ImGui::SameLine();
    if (ImGui::Button("Desktop")) {
        ui_state_.current_path = std::filesystem::path(getenv("USERPROFILE")) / "Desktop";
    }
}

void ProjectManagementUI::render_recent_projects_list() {
    auto& recent_manager = project::RecentProjectsManager::instance();
    auto recent_projects = recent_manager.get_recent_projects(RECENT_PROJECTS_MAX_ITEMS);

    ImGui::BeginChild("recent_projects_list", ImVec2(0, 300), true);

    for (const auto& project_entry : recent_projects) {
        ImGui::PushID(project_entry.file_path.string().c_str());

        // Project name
        ImGui::Text("%s", project_entry.project_name.c_str());
        ImGui::SameLine();
        if (project_entry.is_favorite) {
            ImGui::Text("★");
        }

        // Project path
        ImGui::TextDisabled("%s", project_entry.file_path.string().c_str());

        // Project stats
        ImGui::SameLine();
        ImGui::TextDisabled("(%d models, %zu triangles)",
                           (int)project_entry.model_count,
                           project_entry.total_triangles);

        // Last accessed
        ImGui::TextDisabled("Last accessed: %s",
                           format_date(project_entry.last_accessed).c_str());

        // Open button
        ImGui::SameLine();
        if (ImGui::SmallButton(("Open##" + project_entry.file_path.string()).c_str())) {
            auto& project_manager = project::ProjectManager::instance();
            auto opened_project = project_manager.open_project(project_entry.file_path);
            if (opened_project) {
                set_current_project(opened_project);
                if (on_project_opened_) {
                    on_project_opened_(project_entry.file_path);
                }
            }
        }

        ImGui::Separator();
        ImGui::PopID();
    }

    if (recent_projects.empty()) {
        ImGui::Text("No recent projects found.");
        ImGui::Text("Open a project to see it here.");
    }

    ImGui::EndChild();
}

void ProjectManagementUI::render_project_grid() {
    // Implementation would render project cards in a grid layout
    ImGui::Text("Project grid rendering would go here");
}

void ProjectManagementUI::render_template_grid() {
    auto& template_manager = project::TemplateManager::instance();
    auto templates = template_manager.get_all_templates();

    ImGui::BeginChild("template_grid", ImVec2(600, 400), true);

    int grid_size = (int)(ImGui::GetContentRegionAvail().x / (ui_state_.thumbnail_size + CARD_SPACING));
    grid_size = std::max(1, grid_size);

    for (size_t i = 0; i < templates.size(); ++i) {
        ImGui::PushID((int)i);

        if (i % grid_size != 0) {
            ImGui::SameLine();
        }

        render_template_card(templates[i]);

        ImGui::PopID();
    }

    ImGui::EndChild();
}

void ProjectManagementUI::render_project_details(const std::shared_ptr<project::Project>& project) {
    if (!project) {
        return;
    }

    const auto& metadata = project->get_metadata();

    // Basic information
    ImGui::Text("Name: %s", metadata.name.c_str());
    ImGui::Text("Description: %s", metadata.description.c_str());
    ImGui::Text("Author: %s", metadata.author.c_str());
    ImGui::Text("Version: %s", metadata.version.c_str());

    // File information
    ImGui::Separator();
    ImGui::Text("File Information:");
    ImGui::Text("Path: %s", metadata.file_path.string().c_str());
    ImGui::Text("Format: %s", metadata.file_format.c_str());
    ImGui::Text("Compatibility: %s", metadata.compatibility_version.c_str());

    // Timestamps
    ImGui::Separator();
    ImGui::Text("Timestamps:");
    ImGui::Text("Created: %s", format_date(metadata.created_at).c_str());
    ImGui::Text("Modified: %s", format_date(metadata.modified_at).c_str());
    ImGui::Text("Last Accessed: %s", format_date(metadata.last_accessed).c_str());

    // Project statistics
    ImGui::Separator();
    ImGui::Text("Statistics:");
    ImGui::Text("Models: %zu", metadata.total_models);
    ImGui::Text("Total Triangles: %zu", metadata.total_triangles);
    ImGui::Text("Estimated Print Time: %.2f hours", metadata.estimated_print_time);
    ImGui::Text("Estimated Filament Usage: %.2f mm³", metadata.estimated_filament_usage);
    ImGui::Text("Estimated Cost: $%.2f", metadata.estimated_cost);

    // Configuration
    ImGui::Separator();
    ImGui::Text("Configuration:");
    const auto& config = project->get_config();
    ImGui::Text("Quality Preset: %s", config.quality_preset.c_str());
    ImGui::Text("Material Profile: %s", config.material_profile.c_str());
    ImGui::Text("Printer Profile: %s", config.printer_profile.c_str());
}

void ProjectManagementUI::render_template_details(const std::shared_ptr<project::ProjectTemplate>& template_def) {
    if (!template_def) {
        return;
    }

    ImGui::Text("Name: %s", template_def->get_name().c_str());
    ImGui::Text("Description: %s", template_def->get_description().c_str());
    ImGui::Text("Category: %s", template_utils::category_to_string(template_def->get_category()).c_str());
    ImGui::Text("Difficulty: %s", template_utils::difficulty_to_string(template_def->get_difficulty()).c_str());

    // Template statistics
    ImGui::Text("Models: %zu", template_def->get_models().size());
    ImGui::Text("Est. Print Time: %.2f hours", template_def->get_estimated_print_time());
    ImGui::Text("Est. Filament Usage: %.2f mm³", template_def->get_estimated_filament_usage());
}

void ProjectManagementUI::render_template_card(const std::shared_ptr<project::ProjectTemplate>& template_def) {
    if (!template_def) {
        return;
    }

    ImGui::BeginGroup();

    // Thumbnail
    if (ui_state_.show_thumbnails) {
        render_thumbnail_placeholder(ui_state_.thumbnail_size);
        if (ImGui::IsItemClicked()) {
            ui_state_.selected_template = template_def->get_name();
        }
    }

    // Template name
    ImGui::Text("%s", truncate_string(template_def->get_name(), 20).c_str());

    // Category and difficulty
    ImGui::TextDisabled("%s • %s",
                       template_utils::category_to_string(template_def->get_category()).c_str(),
                       template_utils::difficulty_to_string(template_def->get_difficulty()).c_str());

    // Stats
    if (ui_state_.show_project_stats) {
        ImGui::TextDisabled("%d models • %.1fh",
                           (int)template_def->get_models().size(),
                           template_def->get_estimated_print_time());
    }

    ImGui::EndGroup();

    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("%s", template_def->get_description().c_str());
    }
}

void ProjectManagementUI::render_template_filters() {
    // Search box
    ImGui::PushItemWidth(200);
    if (ImGui::InputText("Search Templates", &ui_state_.template_search, MAX_SEARCH_LENGTH)) {
        // Filter templates based on search
    }
    ImGui::PopItemWidth();

    // Category filter
    ImGui::SameLine();
    const char* categories[] = {"All", "Functional", "Artistic", "Mechanical", "Architectural", "Educational", "Calibration"};
    ImGui::Combo("Category", &ui_state_.template_category_filter, categories, IM_ARRAYSIZE(categories));

    // Difficulty filter
    ImGui::SameLine();
    const char* difficulties[] = {"All", "Beginner", "Intermediate", "Advanced", "Expert"};
    ImGui::Combo("Difficulty", &ui_state_.template_difficulty_filter, difficulties, IM_ARRAYSIZE(difficulties));
}

void ProjectManagementUI::render_template_search() {
    // Implementation for template search
}

void ProjectManagementUI::render_template_categories() {
    // Implementation for template categories
}

void ProjectManagementUI::render_project_statistics(const std::shared_ptr<project::Project>& project) {
    if (!project) {
        return;
    }

    const auto& metadata = project->get_metadata();

    ImGui::Text("Project Statistics");
    ImGui::Separator();

    // Basic stats
    ImGui::Text("Total Models: %zu", metadata.total_models);
    ImGui::Text("Total Triangles: %zu", metadata.total_triangles);
    ImGui::Text("Total Volume: %.2f mm³", metadata.total_triangles * 0.1); // Rough estimate

    ImGui::Separator();

    // Print estimates
    ImGui::Text("Estimated Print Time: %.2f hours", metadata.estimated_print_time);
    ImGui::Text("Estimated Filament Usage: %.2f mm³", metadata.estimated_filament_usage);
    ImGui::Text("Estimated Cost: $%.2f", metadata.estimated_cost);

    ImGui::Separator();

    // Timeline
    ImGui::Text("Project Timeline");
    render_project_timeline(project);

    ImGui::Separator();

    // Recent activity
    ImGui::Text("Recent Activity");
    render_project_activity(project);
}

void ProjectManagementUI::render_project_timeline(const std::shared_ptr<project::Project>& project) {
    if (!project) {
        return;
    }

    const auto& metadata = project->get_metadata();

    ImGui::Text("Created: %s", format_date(metadata.created_at).c_str());
    ImGui::Text("Last Modified: %s", format_date(metadata.modified_at).c_str());
    ImGui::Text("Last Accessed: %s", format_date(metadata.last_accessed).c_str());
}

void ProjectManagementUI::render_project_activity(const std::shared_ptr<project::Project>& project) {
    ImGui::Text("Project loaded and ready for slicing");
    ImGui::Text("Models: %zu loaded", project->get_models().size());
}

void ProjectManagementUI::render_thumbnail_placeholder(float size) {
    ImGui::BeginGroup();

    // Draw a placeholder rectangle
    ImVec2 pos = ImGui::GetCursorScreenPos();
    ImVec2 size_vec = ImVec2(size, size);

    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    draw_list->AddRect(pos, ImVec2(pos.x + size, pos.y + size), IM_COL32(100, 100, 100, 255));

    // Add some placeholder text
    const char* text = "No Image";
    ImVec2 text_size = ImGui::CalcTextSize(text);
    ImVec2 text_pos = ImVec2(pos.x + (size - text_size.x) / 2, pos.y + (size - text_size.y) / 2);
    draw_list->AddText(text_pos, IM_COL32(200, 200, 200, 255), text);

    ImGui::Dummy(size_vec);
    ImGui::EndGroup();
}

void ProjectManagementUI::render_loading_spinner(const std::string& text) {
    ImGui::Text("%s", text.c_str());
    // Implementation would show a loading spinner
}

void ProjectManagementUI::render_error_message(const std::string& message) {
    ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(255, 100, 100, 255));
    ImGui::Text("Error: %s", message.c_str());
    ImGui::PopStyleColor();
}

void ProjectManagementUI::render_success_message(const std::string& message) {
    ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(100, 255, 100, 255));
    ImGui::Text("Success: %s", message.c_str());
    ImGui::PopStyleColor();
}

void ProjectManagementUI::render_help_text(const std::string& text) {
    ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(200, 200, 200, 255));
    ImGui::TextWrapped("%s", text.c_str());
    ImGui::PopStyleColor();
}

void ProjectManagementUI::render_progress_bar(float progress, const std::string& label) {
    ImGui::Text("%s", label.c_str());
    ImGui::ProgressBar(progress, ImVec2(-1, 0), "");
}

// MenuBar implementations
void ProjectMenuBar::render_project_menu(ProjectManagementUI& project_ui) {
    if (ImGui::BeginMenu("Project")) {
        if (ImGui::MenuItem("New Project", "Ctrl+N")) {
            project_ui.show_new_project_dialog();
        }
        if (ImGui::MenuItem("Open Project", "Ctrl+O")) {
            project_ui.show_open_project_dialog();
        }
        if (ImGui::MenuItem("Save Project", "Ctrl+S")) {
            project_ui.show_save_project_dialog();
        }
        if (ImGui::MenuItem("Save Project As", "Ctrl+Shift+S")) {
            project_ui.show_save_as_project_dialog();
        }
        ImGui::Separator();
        render_recent_projects_menu(project_ui);
        ImGui::Separator();
        if (ImGui::MenuItem("Project Properties")) {
            project_ui.show_project_properties_dialog();
        }
        if (ImGui::MenuItem("Close Project", "Ctrl+W")) {
            // Close current project
        }
        ImGui::EndMenu();
    }
}

void ProjectMenuBar::render_file_menu(ProjectManagementUI& project_ui) {
    if (ImGui::BeginMenu("File")) {
        if (ImGui::MenuItem("Import Project")) {
            project_ui.show_import_dialog = true;
        }
        if (ImGui::MenuItem("Export Project")) {
            project_ui.show_export_dialog = true;
        }
        ImGui::Separator();
        render_templates_menu(project_ui);
        ImGui::EndMenu();
    }
}

void ProjectMenuBar::render_edit_menu(ProjectManagementUI& project_ui) {
    if (ImGui::BeginMenu("Edit")) {
        if (ImGui::MenuItem("Preferences")) {
            // Show preferences dialog
        }
        ImGui::EndMenu();
    }
}

void ProjectMenuBar::render_view_menu(ProjectManagementUI& project_ui) {
    if (ImGui::BeginMenu("View")) {
        if (ImGui::MenuItem("Recent Projects", nullptr, &project_ui.ui_state_.show_recent_projects_panel)) {
            // Toggle recent projects panel
        }
        if (ImGui::MenuItem("Project Browser", nullptr, &project_ui.ui_state_.show_project_browser)) {
            // Toggle project browser
        }
        if (ImGui::MenuItem("Project Properties", nullptr, &project_ui.ui_state_.show_project_properties_dialog)) {
            // Toggle project properties
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Show Thumbnails", nullptr, &project_ui.ui_state_.show_thumbnails)) {
            // Toggle thumbnails
        }
        if (ImGui::MenuItem("Show Project Stats", nullptr, &project_ui.ui_state_.show_project_stats)) {
            // Toggle project stats
        }
        ImGui::EndMenu();
    }
}

void ProjectMenuBar::render_help_menu(ProjectManagementUI& project_ui) {
    if (ImGui::BeginMenu("Help")) {
        if (ImGui::MenuItem("Project Management Help")) {
            // Show help dialog
        }
        if (ImGui::MenuItem("About")) {
            // Show about dialog
        }
        ImGui::EndMenu();
    }
}

void ProjectMenuBar::render_recent_projects_menu(ProjectManagementUI& project_ui) {
    ImGui::MenuItem("Recent Projects");
    ImGui::Separator();

    auto& recent_manager = project::RecentProjectsManager::instance();
    auto recent_projects = recent_manager.get_recent_projects(10);

    if (recent_projects.empty()) {
        ImGui::MenuItem("No recent projects", nullptr, nullptr, false);
    } else {
        for (const auto& project_entry : recent_projects) {
            if (ImGui::MenuItem(project_entry.project_name.c_str())) {
                auto& project_manager = project::ProjectManager::instance();
                auto opened_project = project_manager.open_project(project_entry.file_path);
                if (opened_project) {
                    project_ui.set_current_project(opened_project);
                    if (project_ui.on_project_opened_) {
                        project_ui.on_project_opened_(project_entry.file_path);
                    }
                }
            }
        }
    }

    ImGui::Separator();
    if (ImGui::MenuItem("Clear Recent Projects")) {
        recent_manager.clear_all_projects();
    }
}

void ProjectMenuBar::render_templates_menu(ProjectManagementUI& project_ui) {
    ImGui::MenuItem("Project Templates");
    ImGui::Separator();

    auto& template_manager = project::TemplateManager::instance();
    auto templates = template_manager.get_all_templates();

    if (templates.empty()) {
        ImGui::MenuItem("No templates available", nullptr, nullptr, false);
    } else {
        for (const auto& template_def : templates) {
            if (ImGui::MenuItem(template_def->get_name().c_str())) {
                auto& project_manager = project::ProjectManager::instance();
                auto new_project = project_manager.create_project_from_template(template_def->get_name());
                if (new_project) {
                    project_ui.set_current_project(new_project);
                    if (project_ui.on_project_created_) {
                        project_ui.on_project_created_(new_project->get_metadata().file_path);
                    }
                }
            }
        }
    }

    ImGui::Separator();
    if (ImGui::MenuItem("Manage Templates")) {
        project_ui.show_template_selection_dialog();
    }
}

void ProjectMenuBar::render_project_actions_menu(ProjectManagementUI& project_ui) {
    if (ImGui::MenuItem("Create from Template")) {
        project_ui.show_template_selection_dialog();
    }
    if (ImGui::MenuItem("Save as Template")) {
        // Save current project as template
    }
    ImGui::Separator();
    if (ImGui::MenuItem("Check for Recovery")) {
        project_ui.show_recovery_dialog();
    }
}

// Toolbar implementations
void ProjectToolbar::render_toolbar(ProjectManagementUI& project_ui) {
    ImGui::BeginGroup();

    render_project_actions(project_ui);
    ImGui::SameLine();
    render_view_options(project_ui);
    ImGui::SameLine();
    render_search_box(project_ui);
    ImGui::SameLine();
    render_status_info(project_ui);

    ImGui::EndGroup();
}

void ProjectToolbar::render_project_actions(ProjectManagementUI& project_ui) {
    render_new_project_button(project_ui);
    ImGui::SameLine();
    render_open_project_button(project_ui);
    ImGui::SameLine();
    render_save_project_button(project_ui);
    ImGui::SameLine();
    render_save_as_project_button(project_ui);
    ImGui::SameLine();
    render_project_properties_button(project_ui);
}

void ProjectToolbar::render_view_options(ProjectManagementUI& project_ui) {
    if (ImGui::Button("Recent")) {
        project_ui.ui_state_.show_recent_projects_panel = !project_ui.ui_state_.show_recent_projects_panel;
    }
    ImGui::SameLine();
    if (ImGui::Button("Browser")) {
        project_ui.ui_state_.show_project_browser = !project_ui.ui_state_.show_project_browser;
    }
}

void ProjectToolbar::render_search_box(ProjectManagementUI& project_ui) {
    ImGui::PushItemWidth(200);
    ImGui::InputText("##search", &project_ui.ui_state_.search_query, ProjectManagementUI::MAX_SEARCH_LENGTH,
                     ImGuiInputTextFlags_CharsUppercase);
    ImGui::PopItemWidth();
}

void ProjectToolbar::render_status_info(ProjectManagementUI& project_ui) {
    if (project_ui.current_project_) {
        ImGui::Text("Project: %s",
                   project_ui.truncate_string(project_ui.current_project_->get_metadata().name, 20).c_str());
    } else {
        ImGui::Text("No project loaded");
    }
}

void ProjectToolbar::render_new_project_button(ProjectManagementUI& project_ui) {
    if (ImGui::Button("New")) {
        project_ui.show_new_project_dialog();
    }
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Create new project (Ctrl+N)");
    }
}

void ProjectToolbar::render_open_project_button(ProjectManagementUI& project_ui) {
    if (ImGui::Button("Open")) {
        project_ui.show_open_project_dialog();
    }
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Open existing project (Ctrl+O)");
    }
}

void ProjectToolbar::render_save_project_button(ProjectManagementUI& project_ui) {
    if (ImGui::Button("Save")) {
        project_ui.show_save_project_dialog();
    }
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Save current project (Ctrl+S)");
    }
}

void ProjectToolbar::render_save_as_project_button(ProjectManagementUI& project_ui) {
    if (ImGui::Button("Save As")) {
        project_ui.show_save_as_project_dialog();
    }
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Save project with new name (Ctrl+Shift+S)");
    }
}

void ProjectToolbar::render_project_properties_button(ProjectManagementUI& project_ui) {
    if (ImGui::Button("Properties")) {
        project_ui.show_project_properties_dialog();
    }
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Show project properties");
    }
}

// Keyboard shortcuts
void ProjectShortcuts::handle_shortcuts(ProjectManagementUI& project_ui) {
    if (ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows)) {
        handle_project_creation_shortcuts(project_ui);
        handle_project_file_shortcuts(project_ui);
        handle_project_view_shortcuts(project_ui);
        handle_project_dialog_shortcuts(project_ui);
    }
}

void ProjectShortcuts::register_default_shortcuts() {
    // Default shortcuts would be registered here
}

bool ProjectShortcuts::is_modifier_pressed() {
    return ImGui::GetIO().KeyCtrl || ImGui::GetIO().KeyShift || ImGui::GetIO().KeyAlt;
}

bool ProjectShortcuts::is_new_project_shortcut() {
    return ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_N);
}

bool ProjectShortcuts::is_open_project_shortcut() {
    return ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_O);
}

bool ProjectShortcuts::is_save_project_shortcut() {
    return ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_S);
}

bool ProjectShortcuts::is_save_as_project_shortcut() {
    return ImGui::GetIO().KeyCtrl && ImGui::GetIO().KeyShift && ImGui::IsKeyPressed(ImGuiKey_S);
}

bool ProjectShortcuts::is_close_project_shortcut() {
    return ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_W);
}

void ProjectShortcuts::handle_project_creation_shortcuts(ProjectManagementUI& project_ui) {
    if (is_new_project_shortcut()) {
        project_ui.show_new_project_dialog();
    }
}

void ProjectShortcuts::handle_project_file_shortcuts(ProjectManagementUI& project_ui) {
    if (is_open_project_shortcut()) {
        project_ui.show_open_project_dialog();
    }
    if (is_save_project_shortcut()) {
        project_ui.show_save_project_dialog();
    }
    if (is_save_as_project_shortcut()) {
        project_ui.show_save_as_project_dialog();
    }
    if (is_close_project_shortcut()) {
        // Close current project
    }
}

void ProjectShortcuts::handle_project_view_shortcuts(ProjectManagementUI& project_ui) {
    // View-related shortcuts would be handled here
}

void ProjectShortcuts::handle_project_dialog_shortcuts(ProjectManagementUI& project_ui) {
    // Dialog-related shortcuts would be handled here
}

// Drag and drop support
void ProjectDragDrop::handle_drag_drop(ProjectManagementUI& project_ui) {
    if (ImGui::BeginDragDropTarget()) {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("PROJECT_FILE")) {
            process_project_file_drop(*static_cast<std::filesystem::path*>(payload->Data));
        }
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("MODEL_FILE")) {
            process_model_file_drop(*static_cast<std::filesystem::path*>(payload->Data));
        }
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("PROJECT_TEMPLATE")) {
            process_template_drop(*static_cast<std::string*>(payload->Data));
        }
        ImGui::EndDragDropTarget();
    }
}

bool ProjectDragDrop::is_project_file_drop(const ImGuiPayload* payload) {
    return payload && payload->IsDataType("PROJECT_FILE");
}

bool ProjectDragDrop::is_model_file_drop(const ImGuiPayload* payload) {
    return payload && payload->IsDataType("MODEL_FILE");
}

bool ProjectDragDrop::is_project_template_drop(const ImGuiPayload* payload) {
    return payload && payload->IsDataType("PROJECT_TEMPLATE");
}

void ProjectDragDrop::process_project_file_drop(const std::filesystem::path& file_path) {
    auto& project_manager = project::ProjectManager::instance();
    auto opened_project = project_manager.open_project(file_path);
    if (opened_project) {
        // Set as current project
    }
}

void ProjectDragDrop::process_model_file_drop(const std::filesystem::path& file_path) {
    // Add model to current project
}

void ProjectDragDrop::process_template_drop(const std::string& template_name) {
    auto& project_manager = project::ProjectManager::instance();
    auto new_project = project_manager.create_project_from_template(template_name);
    if (new_project) {
        // Set as current project
    }
}

void ProjectDragDrop::setup_drag_drop_types() {
    // Setup drag drop types would be implemented here
}

void ProjectDragDrop::render_drop_target_indicators() {
    // Drop target indicators would be rendered here
}

void ProjectDragDrop::render_drag_source_visualization() {
    // Drag source visualization would be rendered here
}

// Utility method implementations
void ProjectManagementUI::set_current_project(std::shared_ptr<project::Project> project) {
    current_project_ = project;
}

std::shared_ptr<project::Project> ProjectManagementUI::get_current_project() const {
    return current_project_;
}

void ProjectManagementUI::refresh_project_list() {
    update_project_list();
}

void ProjectManagementUI::update_ui_state() {
    update_ui_preferences();
}

void ProjectManagementUI::set_callbacks(ProjectCreatedCallback created, ProjectOpenedCallback opened,
                                      ProjectSavedCallback saved, ProjectClosedCallback closed) {
    on_project_created_ = created;
    on_project_opened_ = opened;
    on_project_saved_ = saved;
    on_project_closed_ = closed;
}

void ProjectManagementUI::set_ui_preferences(const ProjectManagementUIState& preferences) {
    ui_state_ = preferences;
}

const ProjectManagementUIState& ProjectManagementUI::get_ui_preferences() const {
    return ui_state_;
}

bool ProjectManagementUI::is_any_dialog_open() const {
    return ui_state_.show_new_project_dialog ||
           ui_state_.show_open_project_dialog ||
           ui_state_.show_save_project_dialog ||
           ui_state_.show_save_as_project_dialog ||
           ui_state_.show_project_properties_dialog ||
           ui_state_.show_template_selection_dialog ||
           ui_state_.show_recovery_dialog ||
           file_dialog_active_;
}

void ProjectManagementUI::close_all_dialogs() {
    ui_state_.show_new_project_dialog = false;
    ui_state_.show_open_project_dialog = false;
    ui_state_.show_save_project_dialog = false;
    ui_state_.show_save_as_project_dialog = false;
    ui_state_.show_project_properties_dialog = false;
    ui_state_.show_template_selection_dialog = false;
    ui_state_.show_recovery_dialog = false;
    file_dialog_active_ = false;
}

void ProjectManagementUI::focus_search_box() {
    // Focus search box implementation
}

void ProjectManagementUI::render_project_thumbnail(const std::shared_ptr<project::Project>& project, float size) {
    render_thumbnail_placeholder(size);
}

void ProjectManagementUI::render_project_stats(const std::shared_ptr<project::Project>& project) {
    render_project_statistics(project);
}

bool ProjectManagementUI::show_file_dialog(const std::string& title, const std::string& filters, bool save_mode) {
    file_dialog_active_ = true;
    file_dialog_title_ = title;
    file_dialog_filters_ = filters;
    file_dialog_save_mode_ = save_mode;
    return true;
}

std::filesystem::path ProjectManagementUI::get_selected_file_path() const {
    return selected_file_path_;
}

std::string ProjectManagementUI::get_selected_template() const {
    return ui_state_.selected_template;
}

void ProjectManagementUI::set_selected_template(const std::string& template_name) {
    ui_state_.selected_template = template_name;
}

// Helper methods
void ProjectManagementUI::handle_keyboard_shortcuts() {
    ProjectShortcuts::handle_shortcuts(*this);
}

void ProjectManagementUI::handle_mouse_input() {
    // Mouse input handling
}

void ProjectManagementUI::handle_drag_drop() {
    ProjectDragDrop::handle_drag_drop(*this);
}

void ProjectManagementUI::update_project_list() {
    // Update project list implementation
}

void ProjectManagementUI::update_template_list() {
    // Update template list implementation
}

void ProjectManagementUI::update_recent_projects_list() {
    // Update recent projects list implementation
}

void ProjectManagementUI::update_ui_preferences() {
    // Update UI preferences implementation
}

std::vector<std::filesystem::path> ProjectManagementUI::get_project_files_in_directory(const std::filesystem::path& directory) {
    std::vector<std::filesystem::path> project_files;

    try {
        for (const auto& entry : std::filesystem::directory_iterator(directory)) {
            if (entry.is_regular_file() && entry.path().extension() == ".tsproj") {
                project_files.push_back(entry.path());
            }
        }
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Error reading project directory: " + std::string(e.what()));
    }

    return project_files;
}

std::vector<std::filesystem::path> ProjectManagementUI::get_project_files_matching_search(const std::string& query) {
    // Search implementation would go here
    return {};
}

bool ProjectManagementUI::is_project_file(const std::filesystem::path& file_path) const {
    return file_path.extension() == ".tsproj";
}

std::vector<std::shared_ptr<project::ProjectTemplate>> ProjectManagementUI::get_filtered_templates() const {
    // Template filtering implementation
    return {};
}

std::string ProjectManagementUI::get_template_category_name(int category) const {
    switch (category) {
        case 0: return "Functional";
        case 1: return "Artistic";
        case 2: return "Mechanical";
        case 3: return "Architectural";
        case 4: return "Educational";
        case 5: return "Calibration";
        default: return "All";
    }
}

std::string ProjectManagementUI::get_template_difficulty_name(int difficulty) const {
    switch (difficulty) {
        case 0: return "Beginner";
        case 1: return "Intermediate";
        case 2: return "Advanced";
        case 3: return "Expert";
        default: return "All";
    }
}

std::string ProjectManagementUI::get_project_status_text(const std::shared_ptr<project::Project>& project) const {
    if (!project) return "No Project";
    if (project->is_modified()) return "Modified";
    return "Saved";
}

std::string ProjectManagementUI::get_project_size_text(const std::shared_ptr<project::Project>& project) const {
    if (!project) return "0 KB";
    const auto& metadata = project->get_metadata();
    return format_file_size(metadata.total_triangles * 100); // Rough estimate
}

std::string ProjectManagementUI::get_project_date_text(const std::shared_ptr<project::Project>& project) const {
    if (!project) return "";
    return format_date(project->get_metadata().modified_at);
}

ImVec4 ProjectManagementUI::get_project_status_color(const std::shared_ptr<project::Project>& project) const {
    if (!project) return ImVec4(0.5f, 0.5f, 0.5f, 1.0f);
    if (project->is_modified()) return ImVec4(1.0f, 0.8f, 0.0f, 1.0f);
    return ImVec4(0.0f, 1.0f, 0.0f, 1.0f);
}

bool ProjectManagementUI::is_hovered_over_thumbnail(const ImVec2& pos, float size) const {
    ImVec2 mouse_pos = ImGui::GetMousePos();
    return mouse_pos.x >= pos.x && mouse_pos.x <= pos.x + size &&
           mouse_pos.y >= pos.y && mouse_pos.y <= pos.y + size;
}

void ProjectManagementUI::center_dialog_on_screen() {
    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
}

void ProjectManagementUI::set_dialog_size(const ImVec2& size) {
    ImGui::SetNextWindowSize(size, ImGuiCond_Appearing);
}

void ProjectManagementUI::add_dialog_padding() {
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(DIALOG_PADDING, DIALOG_PADDING));
    ImGui::PopStyleVar();
}

std::string ProjectManagementUI::format_file_size(size_t bytes) const {
    if (bytes < 1024) return std::to_string(bytes) + " B";
    if (bytes < 1024 * 1024) return std::to_string(bytes / 1024) + " KB";
    if (bytes < 1024 * 1024 * 1024) return std::to_string(bytes / (1024 * 1024)) + " MB";
    return std::to_string(bytes / (1024 * 1024 * 1024)) + " GB";
}

std::string ProjectManagementUI::format_date(const std::chrono::system_clock::time_point& time) const {
    auto time_t = std::chrono::system_clock::to_time_t(time);
    std::tm tm = *std::localtime(&time_t);

    char buffer[100];
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M", &tm);
    return std::string(buffer);
}

std::string ProjectManagementUI::format_duration(double seconds) const {
    if (seconds < 60) return std::to_string((int)seconds) + "s";
    if (seconds < 3600) return std::to_string((int)(seconds / 60)) + "m";
    return std::to_string((int)(seconds / 3600)) + "h " + std::to_string((int)((seconds / 60) % 60)) + "m";
}

std::string ProjectManagementUI::truncate_string(const std::string& str, size_t max_length) const {
    if (str.length() <= max_length) return str;
    return str.substr(0, max_length - 3) + "...";
}

// Preferences implementations
void ProjectPreferences::render_preferences_dialog(ProjectManagementUI& project_ui) {
    // Preferences dialog implementation
}

void ProjectPreferences::save_preferences(const ProjectManagementUIState& state) {
    // Save preferences implementation
}

void ProjectPreferences::load_preferences(ProjectManagementUIState& state) {
    // Load preferences implementation
}

void ProjectPreferences::reset_to_defaults(ProjectManagementUIState& state) {
    // Reset to defaults implementation
}

void ProjectPreferences::render_general_preferences(ProjectManagementUI& project_ui) {
    // General preferences implementation
}

void ProjectPreferences::render_ui_preferences(ProjectManagementUI& project_ui) {
    // UI preferences implementation
}

void ProjectPreferences::render_file_preferences(ProjectManagementUI& project_ui) {
    // File preferences implementation
}

void ProjectPreferences::render_template_preferences(ProjectManagementUI& project_ui) {
    // Template preferences implementation
}

void ProjectPreferences::render_recent_projects_preferences(ProjectManagementUI& project_ui) {
    // Recent projects preferences implementation
}

} // namespace ui
} // namespace turbo_snail