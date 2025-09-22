/**
 * @file error_dialog.hpp  
 * @brief User-Friendly Error Dialog System for ImGui Interface
 * 
 * Professional error dialogs with:
 * - Clear error messages and recovery options
 * - Visual indicators based on severity
 * - Action buttons for user recovery
 * - Expandable technical details
 * - Integration with error handling system
 */

#pragma once

#include "../../utils/error_handling.hpp"
#include <imgui.h>
#include <string>
#include <vector>
#include <functional>

namespace turbo_snail {
namespace gui {

/**
 * @brief Error dialog appearance configuration
 */
struct ErrorDialogStyle {
    // Colors based on severity
    ImVec4 error_color = ImVec4(0.9f, 0.3f, 0.3f, 1.0f);      // Red for errors
    ImVec4 warning_color = ImVec4(0.9f, 0.7f, 0.3f, 1.0f);    // Orange for warnings
    ImVec4 info_color = ImVec4(0.3f, 0.7f, 0.9f, 1.0f);       // Blue for info
    
    // Dialog sizing
    ImVec2 min_size = ImVec2(400, 200);
    ImVec2 max_size = ImVec2(600, 400);
    
    // Fonts (if nullptr, uses default)
    ImFont* title_font = nullptr;
    ImFont* body_font = nullptr;
    ImFont* technical_font = nullptr;
    
    // Animation settings
    bool animate_appearance = true;
    float animation_speed = 5.0f;
};

/**
 * @brief Error Dialog Manager for ImGui
 */
class ErrorDialogManager {
public:
    /**
     * @brief Constructor with optional style customization
     */
    explicit ErrorDialogManager(const ErrorDialogStyle& style = ErrorDialogStyle{});
    
    /**
     * @brief Show error dialog (call this from main render loop)
     * @param error_info Error information to display
     * @param recovery_strategy Recovery options for user
     */
    void show_error_dialog(const utils::ErrorInfo& error_info, 
                          const utils::RecoveryStrategy& recovery_strategy);
    
    /**
     * @brief Render all active dialogs (call from main render loop)
     * @return True if any dialogs are active
     */
    bool render_dialogs();
    
    /**
     * @brief Check if any dialogs are currently active
     */
    bool has_active_dialogs() const { return !active_dialogs_.empty(); }
    
    /**
     * @brief Close all active dialogs
     */
    void close_all_dialogs();
    
    /**
     * @brief Set style configuration
     */
    void set_style(const ErrorDialogStyle& style) { style_ = style; }
    
    /**
     * @brief Set callback for when user performs recovery action
     */
    void set_recovery_callback(std::function<void(const std::string&)> callback) {
        recovery_callback_ = callback;
    }

private:
    struct DialogState {
        utils::ErrorInfo error_info;
        utils::RecoveryStrategy recovery_strategy;
        bool show_technical_details = false;
        float animation_alpha = 0.0f;
        int selected_recovery_action = -1;
        std::string dialog_id;
        
        DialogState(const utils::ErrorInfo& error, const utils::RecoveryStrategy& recovery)
            : error_info(error), recovery_strategy(recovery) {
            // Generate unique dialog ID
            dialog_id = "Error_" + std::to_string(error.error_code) + "_" + 
                       std::to_string(std::chrono::duration_cast<std::chrono::milliseconds>(
                           error.timestamp.time_since_epoch()).count());
        }
    };
    
    ErrorDialogStyle style_;
    std::vector<DialogState> active_dialogs_;
    std::function<void(const std::string&)> recovery_callback_;
    
    // Dialog rendering methods
    bool render_dialog(DialogState& dialog);
    void render_dialog_header(const DialogState& dialog);
    void render_dialog_content(DialogState& dialog);
    void render_recovery_options(DialogState& dialog);
    void render_technical_details(const DialogState& dialog);
    
    // Utility methods
    ImVec4 get_severity_color(utils::ErrorSeverity severity);
    const char* get_severity_icon(utils::ErrorSeverity severity);
    const char* get_category_icon(utils::ErrorCategory category);
    std::string format_timestamp(const std::chrono::system_clock::time_point& timestamp);
    void update_dialog_animation(DialogState& dialog, float delta_time);
};

/**
 * @brief Global error dialog integration
 * Call this once during application initialization to set up error dialog integration
 */
void initialize_error_dialog_system();

/**
 * @brief Render error dialogs
 * Call this from the main render loop to display error dialogs
 * @return True if any dialogs are active
 */
bool render_error_dialogs();

/**
 * @brief Quick error display function
 * @param title Dialog title
 * @param message Error message
 * @param severity Error severity level
 */
void show_quick_error(const std::string& title, const std::string& message, 
                     utils::ErrorSeverity severity = utils::ErrorSeverity::ERROR_RECOVERABLE);

/**
 * @brief Quick warning display function  
 * @param title Dialog title
 * @param message Warning message
 */
void show_quick_warning(const std::string& title, const std::string& message);

/**
 * @brief Quick info display function
 * @param title Dialog title  
 * @param message Info message
 */
void show_quick_info(const std::string& title, const std::string& message);

/**
 * @brief Confirmation dialog for destructive actions
 * @param title Dialog title
 * @param message Confirmation message
 * @param callback Function to call if user confirms
 */
void show_confirmation_dialog(const std::string& title, const std::string& message,
                             std::function<void()> callback);

} // namespace gui
} // namespace turbo_snail