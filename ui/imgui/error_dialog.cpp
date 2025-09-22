/**
 * @file error_dialog.cpp
 * @brief Implementation of User-Friendly Error Dialog System
 */

#include "error_dialog.hpp"
#include <algorithm>
#include <sstream>
#include <iomanip>

namespace turbo_snail {
namespace gui {

// Global error dialog manager instance
static ErrorDialogManager* g_error_dialog_manager = nullptr;

ErrorDialogManager::ErrorDialogManager(const ErrorDialogStyle& style) 
    : style_(style) {}

void ErrorDialogManager::show_error_dialog(const utils::ErrorInfo& error_info, 
                                          const utils::RecoveryStrategy& recovery_strategy) {
    // Check if we already have a dialog for this exact error (prevent duplicates)
    for (const auto& dialog : active_dialogs_) {
        if (dialog.error_info.error_code == error_info.error_code &&
            dialog.error_info.context == error_info.context) {
            return; // Skip duplicate
        }
    }
    
    // Add new dialog
    active_dialogs_.emplace_back(error_info, recovery_strategy);
}

bool ErrorDialogManager::render_dialogs() {
    bool any_active = false;
    
    for (auto it = active_dialogs_.begin(); it != active_dialogs_.end(); ) {
        if (render_dialog(*it)) {
            ++it;
            any_active = true;
        } else {
            // Dialog was closed, remove it
            it = active_dialogs_.erase(it);
        }
    }
    
    return any_active;
}

void ErrorDialogManager::close_all_dialogs() {
    active_dialogs_.clear();
}

bool ErrorDialogManager::render_dialog(DialogState& dialog) {
    // Update animation
    if (style_.animate_appearance) {
        float delta_time = ImGui::GetIO().DeltaTime;
        update_dialog_animation(dialog, delta_time);
    } else {
        dialog.animation_alpha = 1.0f;
    }
    
    // Set dialog transparency based on animation
    if (dialog.animation_alpha < 0.01f) {
        return true; // Still animating in
    }
    
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, dialog.animation_alpha);
    
    // Dialog window setup
    ImGui::SetNextWindowSize(style_.min_size, ImGuiCond_Appearing);
    ImGui::SetNextWindowSizeConstraints(style_.min_size, style_.max_size);
    
    bool dialog_open = true;
    std::string window_title = get_severity_icon(dialog.error_info.severity);
    window_title += " ";
    window_title += (dialog.error_info.user_message.length() > 40) ? 
        dialog.error_info.user_message.substr(0, 37) + "..." : 
        dialog.error_info.user_message;
    
    if (ImGui::Begin(window_title.c_str(), &dialog_open, 
                     ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_AlwaysAutoResize)) {
        
        render_dialog_header(dialog);
        ImGui::Separator();
        render_dialog_content(dialog);
        
        if (!dialog.recovery_strategy.actions.empty()) {
            ImGui::Separator();
            render_recovery_options(dialog);
        }
        
        // Technical details section (expandable)
        if (!dialog.error_info.error_message.empty() || !dialog.error_info.stack_trace.empty()) {
            ImGui::Separator();
            if (ImGui::CollapsingHeader("Technical Details")) {
                render_technical_details(dialog);
            }
        }
        
        // Close button
        ImGui::Separator();
        if (ImGui::Button("Close", ImVec2(100, 0))) {
            dialog_open = false;
        }
    }
    ImGui::End();
    
    ImGui::PopStyleVar(); // Alpha
    
    return dialog_open;
}

void ErrorDialogManager::render_dialog_header(const DialogState& dialog) {
    // Severity icon and color
    ImVec4 severity_color = get_severity_color(dialog.error_info.severity);
    ImGui::PushStyleColor(ImGuiCol_Text, severity_color);
    
    // Category icon
    ImGui::Text("%s", get_category_icon(dialog.error_info.category));
    ImGui::SameLine();
    
    // Title with severity indicator
    if (style_.title_font) ImGui::PushFont(style_.title_font);
    ImGui::Text("%s %s", 
                get_severity_icon(dialog.error_info.severity),
                dialog.error_info.user_message.c_str());
    if (style_.title_font) ImGui::PopFont();
    
    ImGui::PopStyleColor();
    
    // Timestamp (small text)
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.6f, 0.6f, 0.6f, 1.0f));
    ImGui::Text("Occurred: %s", format_timestamp(dialog.error_info.timestamp).c_str());
    ImGui::PopStyleColor();
}

void ErrorDialogManager::render_dialog_content(DialogState& dialog) {
    if (style_.body_font) ImGui::PushFont(style_.body_font);
    
    // Main user message
    ImGui::TextWrapped("%s", dialog.error_info.user_message.c_str());
    
    // Suggested action
    if (!dialog.error_info.suggested_action.empty()) {
        ImGui::Spacing();
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.7f, 0.9f, 0.7f, 1.0f));
        ImGui::Text("💡 Suggestion:");
        ImGui::SameLine();
        ImGui::TextWrapped("%s", dialog.error_info.suggested_action.c_str());
        ImGui::PopStyleColor();
    }
    
    // Context information
    if (!dialog.error_info.context.empty()) {
        ImGui::Spacing();
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.8f, 0.8f, 0.6f, 1.0f));
        ImGui::Text("📍 Context: %s", dialog.error_info.context.c_str());
        ImGui::PopStyleColor();
    }
    
    if (style_.body_font) ImGui::PopFont();
}

void ErrorDialogManager::render_recovery_options(DialogState& dialog) {
    ImGui::Text("🔧 Recovery Options:");
    
    for (size_t i = 0; i < dialog.recovery_strategy.actions.size(); ++i) {
        const auto& [description, action] = dialog.recovery_strategy.actions[i];
        
        ImGui::PushID(static_cast<int>(i));
        
        if (ImGui::Button(description.c_str(), ImVec2(200, 0))) {
            // Execute recovery action
            if (action) {
                bool success = action();
                if (recovery_callback_) {
                    recovery_callback_(success ? "Recovery successful: " + description : 
                                                "Recovery failed: " + description);
                }
                if (success) {
                    // Close dialog on successful recovery
                    dialog.animation_alpha = 0.0f;
                }
            }
        }
        
        ImGui::PopID();
        
        if (i < dialog.recovery_strategy.actions.size() - 1) {
            ImGui::SameLine();
        }
    }
}

void ErrorDialogManager::render_technical_details(const DialogState& dialog) {
    if (style_.technical_font) ImGui::PushFont(style_.technical_font);
    
    // Error code and category
    ImGui::Text("Error Code: %d", dialog.error_info.error_code);
    ImGui::Text("Category: %s", turbo_snail::utils::category_to_string(dialog.error_info.category).c_str());
    ImGui::Text("Severity: %s", turbo_snail::utils::severity_to_string(dialog.error_info.severity).c_str());
    
    // Technical message
    if (!dialog.error_info.error_message.empty()) {
        ImGui::Separator();
        ImGui::Text("Technical Message:");
        ImGui::TextWrapped("%s", dialog.error_info.error_message.c_str());
    }
    
    // Metadata
    if (!dialog.error_info.metadata.empty()) {
        ImGui::Separator();
        ImGui::Text("Additional Information:");
        for (const auto& [key, value] : dialog.error_info.metadata) {
            ImGui::Text("%s: %s", key.c_str(), value.c_str());
        }
    }
    
    // Stack trace (if available)
    if (!dialog.error_info.stack_trace.empty()) {
        ImGui::Separator();
        ImGui::Text("Stack Trace:");
        ImGui::TextWrapped("%s", dialog.error_info.stack_trace.c_str());
    }
    
    if (style_.technical_font) ImGui::PopFont();
}

ImVec4 ErrorDialogManager::get_severity_color(utils::ErrorSeverity severity) {
    switch (severity) {
        case utils::ErrorSeverity::ERROR_FATAL:
        case utils::ErrorSeverity::CRASH:
        case utils::ErrorSeverity::ERROR_RECOVERABLE:
            return style_.error_color;
        case utils::ErrorSeverity::WARNING:
            return style_.warning_color;
        case utils::ErrorSeverity::INFO:
        default:
            return style_.info_color;
    }
}

const char* ErrorDialogManager::get_severity_icon(utils::ErrorSeverity severity) {
    switch (severity) {
        case utils::ErrorSeverity::CRASH:
            return "💥";
        case utils::ErrorSeverity::ERROR_FATAL:
            return "❌";
        case utils::ErrorSeverity::ERROR_RECOVERABLE:
            return "⚠️";
        case utils::ErrorSeverity::WARNING:
            return "⚡";
        case utils::ErrorSeverity::INFO:
        default:
            return "ℹ️";
    }
}

const char* ErrorDialogManager::get_category_icon(utils::ErrorCategory category) {
    switch (category) {
        case utils::ErrorCategory::FILE_IO:
            return "📁";
        case utils::ErrorCategory::GRAPHICS_GPU:
            return "🎮";
        case utils::ErrorCategory::SLICING_ENGINE:
            return "🔪";
        case utils::ErrorCategory::PRINTER_COMMUNICATION:
            return "🖨️";
        case utils::ErrorCategory::MEMORY_SYSTEM:
            return "💾";
        case utils::ErrorCategory::CONFIGURATION:
            return "⚙️";
        case utils::ErrorCategory::USER_INPUT:
            return "⌨️";
        case utils::ErrorCategory::SYSTEM_RESOURCE:
            return "🖥️";
        case utils::ErrorCategory::NETWORK:
            return "🌐";
        case utils::ErrorCategory::UNKNOWN:
        default:
            return "❓";
    }
}

std::string ErrorDialogManager::format_timestamp(const std::chrono::system_clock::time_point& timestamp) {
    auto time_t = std::chrono::system_clock::to_time_t(timestamp);
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time_t), "%H:%M:%S");
    return ss.str();
}

void ErrorDialogManager::update_dialog_animation(DialogState& dialog, float delta_time) {
    // Simple fade-in animation
    if (dialog.animation_alpha < 1.0f) {
        dialog.animation_alpha += delta_time * style_.animation_speed;
        if (dialog.animation_alpha > 1.0f) {
            dialog.animation_alpha = 1.0f;
        }
    }
}

// Global integration functions
void initialize_error_dialog_system() {
    if (!g_error_dialog_manager) {
        g_error_dialog_manager = new ErrorDialogManager();
        
        // Set up error handler callback
        utils::ErrorHandler::instance().set_error_dialog_callback(
            [](const utils::ErrorInfo& error, const utils::RecoveryStrategy& recovery) {
                if (g_error_dialog_manager) {
                    g_error_dialog_manager->show_error_dialog(error, recovery);
                }
            }
        );
    }
}

// Render dialogs (call from main render loop)
bool render_error_dialogs() {
    if (g_error_dialog_manager) {
        return g_error_dialog_manager->render_dialogs();
    }
    return false;
}

void show_quick_error(const std::string& title, const std::string& message, 
                     utils::ErrorSeverity severity) {
    if (g_error_dialog_manager) {
        utils::ErrorInfo error;
        error.category = utils::ErrorCategory::UNKNOWN;
        error.severity = severity;
        error.user_message = title;
        error.error_message = message;
        error.suggested_action = "Please try again or contact support if problem persists";
        
        g_error_dialog_manager->show_error_dialog(error, utils::RecoveryStrategy{});
    }
}

void show_quick_warning(const std::string& title, const std::string& message) {
    show_quick_error(title, message, utils::ErrorSeverity::WARNING);
}

void show_quick_info(const std::string& title, const std::string& message) {
    show_quick_error(title, message, utils::ErrorSeverity::INFO);
}

void show_confirmation_dialog(const std::string& title, const std::string& message,
                             std::function<void()> callback) {
    if (g_error_dialog_manager) {
        utils::ErrorInfo info;
        info.category = utils::ErrorCategory::USER_INPUT;
        info.severity = utils::ErrorSeverity::WARNING;
        info.user_message = title;
        info.error_message = message;
        info.suggested_action = "Please confirm your action";
        
        utils::RecoveryStrategy strategy;
        strategy.description = "Confirmation options";
        strategy.actions.push_back({
            "Confirm",
            [callback]() -> bool {
                if (callback) callback();
                return true;
            }
        });
        strategy.actions.push_back({
            "Cancel",
            []() -> bool { return true; }
        });
        
        g_error_dialog_manager->show_error_dialog(info, strategy);
    }
}

} // namespace gui
} // namespace turbo_snail