#include "printer_connectivity_panel.hpp"
#include "../../utils/logging.hpp"
#include "../../utils/config.hpp"

#include <chrono>
#include <thread>
#include <algorithm>

namespace turbo_snail::ui {

PrinterConnectivityPanel::PrinterConnectivityPanel() {
    // Initialize form with defaults
    new_printer_form_.port = 80;
    new_printer_form_.connection_type = "http";
    new_printer_form_.manufacturer = "Bambu Lab";
    new_printer_form_.model = "P1S";

    // Setup callbacks
    setup_callbacks();

    // Load saved printers
    refresh_printer_list();
}

PrinterConnectivityPanel::~PrinterConnectivityPanel() {
    cleanup_callbacks();

    // Stop discovery if running
    if (discovery_running_) {
        discovery_running_ = false;
        if (discovery_thread_.joinable()) {
            discovery_thread_.join();
        }
    }
}

void PrinterConnectivityPanel::render() {
    if (!visible_) return;

    ImGui::SetNextWindowSize(ImVec2(800, 600), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Printer Connectivity", &visible_)) {
        ImGui::End();
        return;
    }

    // Main menu bar
    if (ImGui::BeginMenuBar()) {
        if (ImGui::BeginMenu("Actions")) {
            if (ImGui::MenuItem("Discover Printers", "Ctrl+D")) {
                show_discovery_ = true;
            }
            if (ImGui::MenuItem("Add Printer", "Ctrl+N")) {
                show_add_printer_ = true;
            }
            ImGui::Separator();
            if (ImGui::MenuItem("Refresh", "F5")) {
                refresh_printer_list();
            }
            ImGui::EndMenu();
        }
        ImGui::EndMenuBar();
    }

    // Main layout
    if (ImGui::BeginTable("MainLayout", 2, ImGuiTableFlags_Borders | ImGuiTableFlags_Resizable)) {
        ImGui::TableSetupColumn("Printers", ImGuiTableColumnFlags_WidthFixed, 300);
        ImGui::TableSetupColumn("Details", ImGuiTableColumnFlags_WidthStretch);

        ImGui::TableNextRow();
        ImGui::TableNextColumn();

        // Left panel - Printer list
        render_printer_list();

        ImGui::TableNextColumn();

        // Right panel - Details
        if (!selected_printer_id_.empty()) {
            render_printer_details();
        } else {
            ImGui::Text("Select a printer to view details");
            ImGui::Spacing();
            ImGui::TextWrapped("This panel allows you to manage and control your 3D printers. Use the Actions menu to discover printers on your network or add them manually.");
        }

        ImGui::EndTable();
    }

    // Status bar
    ImGui::Separator();
    ImGui::Text("Connected Printers: %zu | Total Jobs: %zu",
        std::count_if(saved_printers_.begin(), saved_printers_.end(),
            [this](const auto& printer) {
                return turbo_snail::printer::PrinterConnectionManager::instance().is_printer_connected(printer.id);
            }),
        print_jobs_.size());

    // Render dialogs
    if (show_discovery_) {
        render_discovery_panel();
    }

    if (show_add_printer_) {
        render_add_printer_dialog();
    }

    ImGui::End();
}

void PrinterConnectivityPanel::render_printer_list() {
    ImGui::Text("Printers");
    ImGui::Separator();

    // Search/filter
    static char search_filter[256] = "";
    ImGui::InputText("Search", search_filter, sizeof(search_filter));

    // Printer list
    ImGui::BeginChild("PrinterList", ImVec2(0, -ImGui::GetFrameHeightWithSpacing() * 3), true);

    for (const auto& printer : saved_printers_) {
        std::string search_term = search_filter;
        std::transform(search_term.begin(), search_term.end(), search_term.begin(), ::tolower);

        std::string printer_info = printer.name + " " + printer.model + " " + printer.manufacturer + " " + printer.ip_address;
        std::transform(printer_info.begin(), printer_info.end(), printer_info.begin(), ::tolower);

        if (search_term.empty() || printer_info.find(search_term) != std::string::npos) {
            bool is_selected = (selected_printer_id_ == printer.id);
            bool is_connected = turbo_snail::printer::PrinterConnectionManager::instance().is_printer_connected(printer.id);

            ImGui::PushID(printer.id.c_str());

            // Printer item
            if (ImGui::Selectable(("##" + printer.id).c_str(), is_selected, ImGuiSelectableFlags_None, ImVec2(0, 40))) {
                selected_printer_id_ = printer.id;
                show_printer_details_ = true;
            }

            // Draw printer info
            ImGui::SameLine();
            ImGui::BeginGroup();

            // Status indicator
            auto status = is_connected ? turbo_snail::printer::PrinterConnectionStatus::CONNECTED :
                                       turbo_snail::printer::PrinterConnectionStatus::DISCONNECTED;
            render_status_indicator(status);

            ImGui::SameLine();
            ImGui::Text("%s", printer.name.c_str());
            ImGui::Text("%s %s", printer.manufacturer.c_str(), printer.model.c_str());
            ImGui::TextDisabled("%s:%d", printer.ip_address.c_str(), printer.port);

            ImGui::EndGroup();

            ImGui::PopID();
        }
    }

    if (saved_printers_.empty()) {
        ImGui::Text("No printers configured");
        ImGui::TextDisabled("Use 'Discover Printers' or 'Add Printer' to get started");
    }

    ImGui::EndChild();

    // Action buttons
    if (ImGui::Button("Discover")) {
        show_discovery_ = true;
    }
    ImGui::SameLine();
    if (ImGui::Button("Add Printer")) {
        show_add_printer_ = true;
    }
    ImGui::SameLine();
    if (ImGui::Button("Refresh")) {
        refresh_printer_list();
    }
}

void PrinterConnectivityPanel::render_printer_details() {
    auto it = std::find_if(saved_printers_.begin(), saved_printers_.end(),
        [this](const auto& printer) { return printer.id == selected_printer_id_; });

    if (it == saved_printers_.end()) return;

    const auto& printer = *it;
    bool is_connected = turbo_snail::printer::PrinterConnectionManager::instance().is_printer_connected(printer.id);

    // Printer info header
    ImGui::Text("%s", printer.name.c_str());
    ImGui::SameLine();
    render_status_indicator(is_connected ? turbo_snail::printer::PrinterConnectionStatus::CONNECTED :
                                         turbo_snail::printer::PrinterConnectionStatus::DISCONNECTED);
    ImGui::Text("%s %s", printer.manufacturer.c_str(), printer.model.c_str());
    ImGui::TextDisabled("ID: %s", printer.id.c_str());

    ImGui::Separator();

    // Connection details
    ImGui::Text("Connection Details");
    ImGui::BeginTable("ConnectionDetails", 2, ImGuiTableFlags_BordersInner);
    ImGui::TableSetupColumn("Property");
    ImGui::TableSetupColumn("Value");
    ImGui::TableHeadersRow();

    ImGui::TableNextRow();
    ImGui::TableNextColumn();
    ImGui::Text("IP Address");
    ImGui::TableNextColumn();
    ImGui::Text("%s", printer.ip_address.c_str());

    ImGui::TableNextRow();
    ImGui::TableNextColumn();
    ImGui::Text("Port");
    ImGui::TableNextColumn();
    ImGui::Text("%d", printer.port);

    ImGui::TableNextRow();
    ImGui::TableNextColumn();
    ImGui::Text("Connection Type");
    ImGui::TableNextColumn();
    ImGui::Text("%s", printer.connection_type.c_str());

    ImGui::TableNextRow();
    ImGui::TableNextColumn();
    ImGui::Text("Firmware Version");
    ImGui::TableNextColumn();
    ImGui::Text("%s", printer.firmware_version.c_str());

    ImGui::EndTable();

    ImGui::Separator();

    // Control buttons
    if (is_connected) {
        if (ImGui::Button("Disconnect")) {
            disconnect_from_printer(printer.id);
        }
        ImGui::SameLine();
        if (ImGui::Button("Test Connection")) {
            test_printer_connection(printer.id);
        }
    } else {
        if (ImGui::Button("Connect")) {
            connect_to_printer(printer.id);
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Remove Printer")) {
        remove_printer(printer.id);
    }

    // Printer controls (only when connected)
    if (is_connected) {
        ImGui::Separator();
        ImGui::Text("Printer Controls");

        if (ImGui::BeginTabBar("PrinterControls")) {
            if (ImGui::BeginTabItem("Control")) {
                render_control_panel();
                ImGui::EndTabItem();
            }

            if (ImGui::BeginTabItem("Jobs")) {
                render_job_queue();
                ImGui::EndTabItem();
            }

            ImGui::EndTabBar();
        }
    }
}

void PrinterConnectivityPanel::render_control_panel() {
    ImGui::Text("Manual Controls");

    // Movement controls
    if (ImGui::Button("Home Printer")) {
        home_printer();
    }

    // Temperature controls
    ImGui::Text("Temperature Control");

    static float bed_temp = 60.0f;
    static float nozzle_temp = 220.0f;

    ImGui::InputFloat("Bed Temperature", &bed_temp, 5.0f, 10.0f, "%.1f°C");
    ImGui::SameLine();
    if (ImGui::Button("Heat Bed")) {
        heat_bed();
    }

    ImGui::InputFloat("Nozzle Temperature", &nozzle_temp, 5.0f, 10.0f, "%.1f°C");
    ImGui::SameLine();
    if (ImGui::Button("Heat Nozzle")) {
        heat_nozzle();
    }

    // Filament controls
    ImGui::Text("Filament Control");
    if (ImGui::Button("Load Filament")) {
        load_filament();
    }
    ImGui::SameLine();
    if (ImGui::Button("Unload Filament")) {
        unload_filament();
    }

    // Calibration
    ImGui::Text("Calibration");
    if (ImGui::Button("Bed Leveling")) {
        // Start bed leveling
        auto printer = turbo_snail::printer::PrinterConnectionManager::instance().get_printer(selected_printer_id_);
        if (printer) {
            printer->start_bed_leveling();
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Flow Calibration")) {
        // Start flow calibration
        auto printer = turbo_snail::printer::PrinterConnectionManager::instance().get_printer(selected_printer_id_);
        if (printer) {
            printer->start_flow_calibration();
        }
    }
}

void PrinterConnectivityPanel::render_job_queue() {
    ImGui::Text("Print Jobs");

    // Create new job button
    if (ImGui::Button("Create Print Job")) {
        create_print_job();
    }

    ImGui::Separator();

    // Job list
    ImGui::BeginChild("JobList", ImVec2(0, -ImGui::GetFrameHeightWithSpacing()), true);

    auto jobs = turbo_snail::printer::PrintJobManager::instance().get_all_print_jobs();
    for (const auto& job : jobs) {
        ImGui::PushID(job.id.c_str());

        // Job item
        if (ImGui::Selectable(("##job_" + job.id).c_str(), selected_job_id_ == job.id, ImGuiSelectableFlags_None, ImVec2(0, 35))) {
            selected_job_id_ = job.id;
        }

        ImGui::SameLine();
        ImGui::BeginGroup();

        render_job_status_indicator(job.status);
        ImGui::SameLine();
        ImGui::Text("%s", job.name.c_str());
        ImGui::TextDisabled("Progress: %.1f%% | Est. Time: %.1f hrs", job.progress * 100, job.estimated_time);

        ImGui::EndGroup();

        // Job actions
        ImGui::SameLine(ImGui::GetContentRegionAvail().x - 100);

        switch (job.status) {
            case turbo_snail::printer::PrintJobStatus::IDLE:
                if (ImGui::SmallButton("Start")) {
                    start_print_job(job.id);
                }
                break;
            case turbo_snail::printer::PrintJobStatus::PRINTING:
                if (ImGui::SmallButton("Pause")) {
                    pause_print_job(job.id);
                }
                break;
            case turbo_snail::printer::PrintJobStatus::PAUSED:
                if (ImGui::SmallButton("Resume")) {
                    resume_print_job(job.id);
                }
                ImGui::SameLine();
                if (ImGui::SmallButton("Cancel")) {
                    cancel_print_job(job.id);
                }
                break;
            default:
                if (ImGui::SmallButton("Cancel")) {
                    cancel_print_job(job.id);
                }
                break;
        }

        ImGui::PopID();
    }

    if (jobs.empty()) {
        ImGui::Text("No print jobs");
        ImGui::TextDisabled("Create a print job to get started");
    }

    ImGui::EndChild();
}

void PrinterConnectivityPanel::render_discovery_panel() {
    ImGui::SetNextWindowSize(ImVec2(600, 400), ImGuiCond_Appearing);
    if (!ImGui::Begin("Discover Printers", &show_discovery_)) {
        ImGui::End();
        return;
    }

    ImGui::Text("Discovering printers on your network...");

    // Progress
    if (discovering_) {
        ImGui::ProgressBar(discovery_progress_, ImVec2(-1, 0), "Scanning...");
    }

    // Discovered printers list
    ImGui::BeginChild("DiscoveredPrinters", ImVec2(0, -ImGui::GetFrameHeightWithSpacing() * 2), true);

    for (const auto& printer : discovered_printers_) {
        ImGui::PushID(printer.id.c_str());

        if (ImGui::Selectable(("##disc_" + printer.id).c_str(), false, ImGuiSelectableFlags_None, ImVec2(0, 35))) {
            // Select printer for adding
            new_printer_form_ = printer;
            show_add_printer_ = true;
            show_discovery_ = false;
        }

        ImGui::SameLine();
        ImGui::BeginGroup();

        ImGui::Text("%s", printer.name.c_str());
        ImGui::Text("%s %s", printer.manufacturer.c_str(), printer.model.c_str());
        ImGui::TextDisabled("%s:%d", printer.ip_address.c_str(), printer.port);

        ImGui::EndGroup();

        ImGui::SameLine(ImGui::GetContentRegionAvail().x - 60);
        if (ImGui::Button("Add")) {
            new_printer_form_ = printer;
            show_add_printer_ = true;
            show_discovery_ = false;
        }

        ImGui::PopID();
    }

    if (discovered_printers_.empty() && !discovering_) {
        ImGui::Text("No printers discovered");
        ImGui::TextDisabled("Make sure your printer is connected to the network and try again");
    }

    ImGui::EndChild();

    // Action buttons
    if (discovering_) {
        if (ImGui::Button("Stop Discovery")) {
            stop_discovery();
        }
    } else {
        if (ImGui::Button("Start Discovery")) {
            start_discovery();
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Close")) {
        show_discovery_ = false;
    }

    ImGui::End();
}

void PrinterConnectivityPanel::render_add_printer_dialog() {
    ImGui::SetNextWindowSize(ImVec2(500, 400), ImGuiCond_Appearing);
    if (!ImGui::Begin("Add Printer", &show_add_printer_)) {
        ImGui::End();
        return;
    }

    // Form fields
    ImGui::Text("Printer Configuration");

    ImGui::InputText("Name", &new_printer_form_.name);
    ImGui::Combo("Manufacturer", &new_printer_form_.manufacturer,
        [](void* data, int idx, const char** out_text) {
            const char* manufacturers[] = {"Bambu Lab", "Prusa", "Creality", "Generic"};
            *out_text = manufacturers[idx];
            return true;
        }, nullptr, 4);

    ImGui::Combo("Model", &new_printer_form_.model,
        [](void* data, int idx, const char** out_text) {
            if (strcmp(new_printer_form_.manufacturer, "Bambu Lab") == 0) {
                const char* models[] = {"P1S", "P1P", "A1", "A1 mini", "X1C", "X1"};
                *out_text = models[idx];
                return idx < 6;
            } else if (strcmp(new_printer_form_.manufacturer, "Prusa") == 0) {
                const char* models[] = {"i3 MK3S+", "i3 MK4", "MINI+", "XL"};
                *out_text = models[idx];
                return idx < 4;
            } else if (strcmp(new_printer_form_.manufacturer, "Creality") == 0) {
                const char* models[] = {"Ender-3", "Ender-3 S1", "CR-10", "CR-6 SE"};
                *out_text = models[idx];
                return idx < 4;
            }
            *out_text = "Generic";
            return idx == 0;
        }, nullptr, 10);

    ImGui::InputText("IP Address", &new_printer_form_.ip_address);
    ImGui::InputInt("Port", &new_printer_form_.port);
    ImGui::Combo("Connection Type", &new_printer_form_.connection_type, "HTTP\0MQTT\0Serial\0\0");
    ImGui::InputText("Access Code", &new_printer_form_.access_code);
    ImGui::Checkbox("Developer Mode", &new_printer_form_.developer_mode);

    ImGui::Separator();

    // Buttons
    if (ImGui::Button("Add Printer")) {
        add_printer();
        show_add_printer_ = false;
    }
    ImGui::SameLine();
    if (ImGui::Button("Test Connection")) {
        test_printer_connection(new_printer_form_.id);
    }
    ImGui::SameLine();
    if (ImGui::Button("Cancel")) {
        show_add_printer_ = false;
    }

    ImGui::End();
}

void PrinterConnectivityPanel::render_status_indicator(turbo_snail::printer::PrinterConnectionStatus status) {
    ImVec4 color = get_status_color(status);
    ImGui::ColorButton(("##status_" + std::to_string((int)status)).c_str(), color,
        ImGuiColorEditFlags_NoTooltip | ImGuiColorEditFlags_NoInputs, ImVec2(8, 8));
}

void PrinterConnectivityPanel::render_job_status_indicator(turbo_snail::printer::PrintJobStatus status) {
    ImVec4 color = get_job_status_color(status);
    ImGui::ColorButton(("##job_status_" + std::to_string((int)status)).c_str(), color,
        ImGuiColorEditFlags_NoTooltip | ImGuiColorEditFlags_NoInputs, ImVec2(8, 8));
}

const char* PrinterConnectivityPanel::get_status_text(turbo_snail::printer::PrinterConnectionStatus status) {
    switch (status) {
        case turbo_snail::printer::PrinterConnectionStatus::DISCONNECTED: return "Disconnected";
        case turbo_snail::printer::PrinterConnectionStatus::CONNECTING: return "Connecting";
        case turbo_snail::printer::PrinterConnectionStatus::CONNECTED: return "Connected";
        case turbo_snail::printer::PrinterConnectionStatus::AUTHENTICATING: return "Authenticating";
        case turbo_snail::printer::PrinterConnectionStatus::AUTHENTICATED: return "Authenticated";
        case turbo_snail::printer::PrinterConnectionStatus::ERROR_CONNECTION: return "Connection Error";
        case turbo_snail::printer::PrinterConnectionStatus::ERROR_AUTHENTICATION: return "Authentication Error";
        case turbo_snail::printer::PrinterConnectionStatus::ERROR_NETWORK: return "Network Error";
        case turbo_snail::printer::PrinterConnectionStatus::ERROR_TIMEOUT: return "Timeout";
        default: return "Unknown";
    }
}

const char* PrinterConnectivityPanel::get_job_status_text(turbo_snail::printer::PrintJobStatus status) {
    switch (status) {
        case turbo_snail::printer::PrintJobStatus::IDLE: return "Idle";
        case turbo_snail::printer::PrintJobStatus::PREPARING: return "Preparing";
        case turbo_snail::printer::PrintJobStatus::PRINTING: return "Printing";
        case turbo_snail::printer::PrintJobStatus::PAUSED: return "Paused";
        case turbo_snail::printer::PrintJobStatus::COMPLETED: return "Completed";
        case turbo_snail::printer::PrintJobStatus::FAILED: return "Failed";
        case turbo_snail::printer::PrintJobStatus::CANCELLED: return "Cancelled";
        default: return "Unknown";
    }
}

ImVec4 PrinterConnectivityPanel::get_status_color(turbo_snail::printer::PrinterConnectionStatus status) {
    switch (status) {
        case turbo_snail::printer::PrinterConnectionStatus::DISCONNECTED: return ImVec4(0.5f, 0.5f, 0.5f, 1.0f);
        case turbo_snail::printer::PrinterConnectionStatus::CONNECTING: return ImVec4(1.0f, 1.0f, 0.0f, 1.0f);
        case turbo_snail::printer::PrinterConnectionStatus::CONNECTED:
        case turbo_snail::printer::PrinterConnectionStatus::AUTHENTICATED: return ImVec4(0.0f, 1.0f, 0.0f, 1.0f);
        case turbo_snail::printer::PrinterConnectionStatus::AUTHENTICATING: return ImVec4(1.0f, 0.5f, 0.0f, 1.0f);
        case turbo_snail::printer::PrinterConnectionStatus::ERROR_CONNECTION:
        case turbo_snail::printer::PrinterConnectionStatus::ERROR_AUTHENTICATION:
        case turbo_snail::printer::PrinterConnectionStatus::ERROR_NETWORK:
        case turbo_snail::printer::PrinterConnectionStatus::ERROR_TIMEOUT: return ImVec4(1.0f, 0.0f, 0.0f, 1.0f);
        default: return ImVec4(0.5f, 0.5f, 0.5f, 1.0f);
    }
}

ImVec4 PrinterConnectivityPanel::get_job_status_color(turbo_snail::printer::PrintJobStatus status) {
    switch (status) {
        case turbo_snail::printer::PrintJobStatus::IDLE: return ImVec4(0.5f, 0.5f, 0.5f, 1.0f);
        case turbo_snail::printer::PrintJobStatus::PREPARING: return ImVec4(1.0f, 1.0f, 0.0f, 1.0f);
        case turbo_snail::printer::PrintJobStatus::PRINTING: return ImVec4(0.0f, 1.0f, 0.0f, 1.0f);
        case turbo_snail::printer::PrintJobStatus::PAUSED: return ImVec4(1.0f, 0.5f, 0.0f, 1.0f);
        case turbo_snail::printer::PrintJobStatus::COMPLETED: return ImVec4(0.0f, 0.5f, 1.0f, 1.0f);
        case turbo_snail::printer::PrintJobStatus::FAILED:
        case turbo_snail::printer::PrintJobStatus::CANCELLED: return ImVec4(1.0f, 0.0f, 0.0f, 1.0f);
        default: return ImVec4(0.5f, 0.5f, 0.5f, 1.0f);
    }
}

void PrinterConnectivityPanel::refresh_printer_list() {
    saved_printers_ = turbo_snail::printer::PrinterConnectionManager::instance().get_saved_printers();
    print_jobs_ = turbo_snail::printer::PrintJobManager::instance().get_all_print_jobs();
}

void PrinterConnectivityPanel::start_discovery() {
    if (discovery_running_) return;

    discovering_ = true;
    discovery_running_ = true;
    discovery_thread_ = std::thread(&PrinterConnectivityPanel::discovery_thread, this);
}

void PrinterConnectivityPanel::stop_discovery() {
    if (!discovery_running_) return;

    discovery_running_ = false;
    discovering_ = false;
    discovery_progress_ = 0.0f;

    if (discovery_thread_.joinable()) {
        discovery_thread_.join();
    }
}

void PrinterConnectivityPanel::discovery_thread() {
    auto& discovery = turbo_snail::printer::PrinterDiscovery::instance();

    // Set callback to update discovered printers
    discovery.set_discovery_callback([this](const std::vector<turbo_snail::printer::PrinterInfo>& printers) {
        discovered_printers_ = printers;
    });

    // Start discovery
    discovery.start_network_discovery();

    // Monitor progress
    while (discovery_running_) {
        discovery_progress_ = std::min(discovery_progress_ + 0.01f, 1.0f);
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    discovery.stop_network_discovery();
}

void PrinterConnectivityPanel::add_printer() {
    if (new_printer_form_.name.empty()) {
        new_printer_form_.name = new_printer_form_.model + " Printer";
    }

    if (new_printer_form_.id.empty()) {
        new_printer_form_.id = new_printer_form_.manufacturer + "_" + new_printer_form_.model + "_" +
                             std::to_string(std::hash<std::string>{}(new_printer_form_.ip_address));
    }

    auto& manager = turbo_snail::printer::PrinterConnectionManager::instance();
    if (manager.add_printer(new_printer_form_)) {
        refresh_printer_list();
        turbo_snail::utils::Logger::instance().info("Printer added: " + new_printer_form_.name);
    }

    // Reset form
    new_printer_form_ = turbo_snail::printer::PrinterInfo();
    new_printer_form_.port = 80;
    new_printer_form_.connection_type = "http";
    new_printer_form_.manufacturer = "Bambu Lab";
    new_printer_form_.model = "P1S";
}

void PrinterConnectivityPanel::remove_printer(const std::string& printer_id) {
    auto& manager = turbo_snail::printer::PrinterConnectionManager::instance();
    if (manager.remove_printer(printer_id)) {
        refresh_printer_list();
        if (selected_printer_id_ == printer_id) {
            selected_printer_id_.clear();
        }
        turbo_snail::utils::Logger::instance().info("Printer removed: " + printer_id);
    }
}

void PrinterConnectivityPanel::connect_to_printer(const std::string& printer_id) {
    auto& manager = turbo_snail::printer::PrinterConnectionManager::instance();
    if (manager.connect_to_printer(printer_id)) {
        refresh_printer_list();
        turbo_snail::utils::Logger::instance().info("Connected to printer: " + printer_id);
    }
}

void PrinterConnectivityPanel::disconnect_from_printer(const std::string& printer_id) {
    auto& manager = turbo_snail::printer::PrinterConnectionManager::instance();
    manager.disconnect_from_printer(printer_id);
    refresh_printer_list();
    turbo_snail::utils::Logger::instance().info("Disconnected from printer: " + printer_id);
}

void PrinterConnectivityPanel::test_printer_connection(const std::string& printer_id) {
    auto printer = turbo_snail::printer::PrinterConnectionManager::instance().get_printer(printer_id);
    if (printer) {
        if (printer->connect()) {
            turbo_snail::utils::Logger::instance().info("Connection test successful for printer: " + printer_id);
            printer->disconnect();
        } else {
            turbo_snail::utils::Logger::instance().error("Connection test failed for printer: " + printer_id);
        }
    }
}

void PrinterConnectivityPanel::create_print_job() {
    // This would open a file dialog and create a print job
    // For now, we'll just create a dummy job
    turbo_snail::printer::PrintJob job;
    job.name = "Test Print";
    job.gcode_file_path = "test.gcode";
    job.filament_type = "PLA";
    job.bed_type = "textured";
    job.nozzle_temp = 220.0f;
    job.bed_temp = 60.0f;
    job.estimated_time = 2.5f;
    job.filament_used = 25.0f;

    auto& job_manager = turbo_snail::printer::PrintJobManager::instance();
    std::string job_id = job_manager.create_print_job(job);

    refresh_printer_list();
    turbo_snail::utils::Logger::instance().info("Created print job: " + job_id);
}

void PrinterConnectivityPanel::start_print_job(const std::string& job_id) {
    auto& job_manager = turbo_snail::printer::PrintJobManager::instance();
    if (job_manager.execute_print_job(job_id, selected_printer_id_)) {
        refresh_printer_list();
        turbo_snail::utils::Logger::instance().info("Started print job: " + job_id);
    }
}

void PrinterConnectivityPanel::pause_print_job(const std::string& job_id) {
    auto& job_manager = turbo_snail::printer::PrintJobManager::instance();
    if (job_manager.pause_print_job(job_id)) {
        refresh_printer_list();
        turbo_snail::utils::Logger::instance().info("Paused print job: " + job_id);
    }
}

void PrinterConnectivityPanel::resume_print_job(const std::string& job_id) {
    auto& job_manager = turbo_snail::printer::PrintJobManager::instance();
    if (job_manager.resume_print_job(job_id)) {
        refresh_printer_list();
        turbo_snail::utils::Logger::instance().info("Resumed print job: " + job_id);
    }
}

void PrinterConnectivityPanel::cancel_print_job(const std::string& job_id) {
    auto& job_manager = turbo_snail::printer::PrintJobManager::instance();
    if (job_manager.cancel_print_job(job_id)) {
        refresh_printer_list();
        turbo_snail::utils::Logger::instance().info("Cancelled print job: " + job_id);
    }
}

void PrinterConnectivityPanel::home_printer() {
    auto printer = turbo_snail::printer::PrinterConnectionManager::instance().get_printer(selected_printer_id_);
    if (printer) {
        printer->home_printer();
        turbo_snail::utils::Logger::instance().info("Homing printer: " + selected_printer_id_);
    }
}

void PrinterConnectivityPanel::heat_bed() {
    auto printer = turbo_snail::printer::PrinterConnectionManager::instance().get_printer(selected_printer_id_);
    if (printer) {
        printer->heat_bed(60.0f); // Default 60°C
        turbo_snail::utils::Logger::instance().info("Heating bed for printer: " + selected_printer_id_);
    }
}

void PrinterConnectivityPanel::heat_nozzle() {
    auto printer = turbo_snail::printer::PrinterConnectionManager::instance().get_printer(selected_printer_id_);
    if (printer) {
        printer->heat_nozzle(220.0f); // Default 220°C
        turbo_snail::utils::Logger::instance().info("Heating nozzle for printer: " + selected_printer_id_);
    }
}

void PrinterConnectivityPanel::load_filament() {
    auto printer = turbo_snail::printer::PrinterConnectionManager::instance().get_printer(selected_printer_id_);
    if (printer) {
        printer->load_filament();
        turbo_snail::utils::Logger::instance().info("Loading filament for printer: " + selected_printer_id_);
    }
}

void PrinterConnectivityPanel::unload_filament() {
    auto printer = turbo_snail::printer::PrinterConnectionManager::instance().get_printer(selected_printer_id_);
    if (printer) {
        printer->unload_filament();
        turbo_snail::utils::Logger::instance().info("Unloading filament for printer: " + selected_printer_id_);
    }
}

void PrinterConnectivityPanel::setup_callbacks() {
    // Setup event callbacks for real-time updates
    // This would be connected to the printer management system
}

void PrinterConnectivityPanel::cleanup_callbacks() {
    // Cleanup any registered callbacks
}

void PrinterConnectivityPanel::on_printer_connected(const std::string& printer_id) {
    refresh_printer_list();
}

void PrinterConnectivityPanel::on_printer_disconnected(const std::string& printer_id) {
    refresh_printer_list();
}

void PrinterConnectivityPanel::on_print_job_status_changed(const std::string& job_id, turbo_snail::printer::PrintJobStatus status) {
    refresh_printer_list();
}

} // namespace turbo_snail::ui