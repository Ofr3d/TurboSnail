#pragma once

#include <QtWidgets/QMainWindow>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QSplitter>
#include <QtWidgets/QTabWidget>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QLabel>
#include <QtWidgets/QProgressBar>
#include <QtWidgets/QSlider>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QDoubleSpinBox>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QGroupBox>
#include <QtWidgets/QScrollArea>
#include <QtWidgets/QTextEdit>
#include <QtWidgets/QListWidget>
#include <QtWidgets/QTreeWidget>
#include <QtOpenGLWidgets/QOpenGLWidget>
#include <QtGui/QPixmap>
#include <QtCore/QTimer>
#include <QtCore/QPropertyAnimation>
#include <memory>

// Forward declare camera classes
class CameraMonitorWindow;

namespace mako {
namespace gui {

/**
 * @brief Modern, intuitive main window for MakoSlicer
 * 
 * Design Philosophy:
 * - Clean, minimal interface with smart defaults
 * - Progressive disclosure - simple → advanced
 * - Visual feedback and animations
 * - Context-sensitive help
 * - Beautiful, welcoming aesthetic
 */
class MakoMainWindow : public QMainWindow {
    Q_OBJECT

private:
    // === MAIN LAYOUT COMPONENTS ===
    
    // Central splitter for 3-panel layout
    QSplitter* main_splitter_;
    
    // Left panel - Model management & quick settings
    QWidget* left_panel_;
    QVBoxLayout* left_layout_;
    
    // Center panel - 3D viewport
    QWidget* center_panel_;
    QVBoxLayout* center_layout_;
    
    // Right panel - Settings & controls
    QWidget* right_panel_;
    QVBoxLayout* right_layout_;
    
    // === LEFT PANEL: MODEL & PROJECT ===
    
    // Hero section with drag-drop
    QWidget* hero_section_;
    QVBoxLayout* hero_layout_;
    QLabel* hero_icon_;
    QLabel* hero_title_;
    QLabel* hero_subtitle_;
    QPushButton* load_model_btn_;
    QLabel* drag_drop_hint_;
    
    // Recent projects
    QGroupBox* recent_projects_group_;
    QListWidget* recent_projects_list_;
    
    // Quick start templates
    QGroupBox* quick_start_group_;
    QGridLayout* quick_start_grid_;
    QPushButton* quality_preset_btn_;
    QPushButton* speed_preset_btn_;
    QPushButton* strength_preset_btn_;
    QPushButton* detailed_preset_btn_;
    
    // Model info panel
    QGroupBox* model_info_group_;
    QVBoxLayout* model_info_layout_;
    QLabel* model_name_label_;
    QLabel* model_size_label_;
    QLabel* model_triangles_label_;
    QLabel* model_volume_label_;
    
    // === CENTER PANEL: 3D VIEWPORT ===
    
    // Viewport toolbar
    QWidget* viewport_toolbar_;
    QHBoxLayout* viewport_toolbar_layout_;
    QPushButton* view_home_btn_;
    QPushButton* view_top_btn_;
    QPushButton* view_front_btn_;
    QPushButton* view_right_btn_;
    QComboBox* view_mode_combo_;
    QSlider* layer_slider_;
    QLabel* layer_info_label_;
    
    // 3D OpenGL viewport
    QOpenGLWidget* viewport_3d_;
    
    // Viewport status bar
    QWidget* viewport_status_;
    QHBoxLayout* viewport_status_layout_;
    QLabel* print_time_label_;
    QLabel* material_usage_label_;
    QLabel* cost_estimate_label_;
    QPushButton* slice_preview_btn_;
    
    // === RIGHT PANEL: SETTINGS ===
    
    // Smart settings tabs
    QTabWidget* settings_tabs_;
    
    // Print tab - essential settings
    QScrollArea* print_scroll_;
    QWidget* print_widget_;
    QVBoxLayout* print_layout_;
    
    // Material tab - material-specific settings  
    QScrollArea* material_scroll_;
    QWidget* material_widget_;
    QVBoxLayout* material_layout_;
    
    // Support tab - support generation
    QScrollArea* support_scroll_;
    QWidget* support_widget_;
    QVBoxLayout* support_layout_;
    
    // Advanced tab - expert settings
    QScrollArea* advanced_scroll_;
    QWidget* advanced_widget_;
    QVBoxLayout* advanced_layout_;
    
    // === SMART SETTING GROUPS ===
    
    // Print Quality group
    QGroupBox* quality_group_;
    QGridLayout* quality_grid_;
    QSlider* quality_slider_;
    QLabel* quality_label_;
    QLabel* quality_description_;
    QDoubleSpinBox* layer_height_spin_;
    QCheckBox* adaptive_layers_check_;
    
    // Speed vs Quality balance
    QGroupBox* speed_group_;
    QGridLayout* speed_grid_;
    QSlider* speed_balance_slider_;
    QLabel* speed_label_;
    QSpinBox* print_speed_spin_;
    QCheckBox* vfa_elimination_check_;
    
    // Material selection
    QGroupBox* material_group_;
    QVBoxLayout* material_layout_inner_;
    QComboBox* material_preset_combo_;
    QDoubleSpinBox* nozzle_temp_spin_;
    QDoubleSpinBox* bed_temp_spin_;
    QPushButton* material_settings_btn_;
    
    // Support settings
    QGroupBox* support_settings_group_;
    QVBoxLayout* support_settings_layout_;
    QCheckBox* enable_supports_check_;
    QComboBox* support_type_combo_;
    QSlider* support_density_slider_;
    QCheckBox* tree_supports_check_;
    QCheckBox* intelligent_supports_check_;
    
    // === BOTTOM PANEL: SLICE & PRINT ===
    
    QWidget* bottom_panel_;
    QHBoxLayout* bottom_layout_;
    
    // Progress section
    QWidget* progress_section_;
    QVBoxLayout* progress_layout_;
    QProgressBar* slice_progress_;
    QLabel* slice_status_;
    
    // Action buttons
    QWidget* action_section_;
    QHBoxLayout* action_layout_;
    QPushButton* slice_btn_;
    QPushButton* preview_btn_;
    QPushButton* save_gcode_btn_;
    QPushButton* print_btn_;
    QPushButton* camera_monitor_btn_;
    
    // Quick stats
    QWidget* stats_section_;
    QVBoxLayout* stats_layout_;
    QLabel* estimated_time_;
    QLabel* material_weight_;
    QLabel* print_cost_;
    
    // === ANIMATIONS & EFFECTS ===
    
    QPropertyAnimation* slice_animation_;
    QTimer* ui_update_timer_;
    
    // === CAMERA MONITORING ===
    
    CameraMonitorWindow* camera_monitor_window_;
    
    // === VISUAL THEMES ===
    
    enum class Theme {
        LIGHT,
        DARK, 
        AUTO
    };
    
    Theme current_theme_ = Theme::DARK;
    
public:
    explicit MakoMainWindow(QWidget* parent = nullptr);
    ~MakoMainWindow();
    
    /**
     * @brief Initialize the beautiful, intuitive UI
     */
    void setupUI();
    
    /**
     * @brief Apply modern styling and theme
     */
    void applyModernStyling();
    
    /**
     * @brief Switch between light/dark themes
     */
    void setTheme(Theme theme);

private slots:
    /**
     * @brief Handle file drag and drop
     */
    void handleFileDrop(const QString& filename);
    
    /**
     * @brief Quick preset selection
     */
    void onQualityPresetClicked();
    void onSpeedPresetClicked();
    void onStrengthPresetClicked();
    void onDetailedPresetClicked();
    
    /**
     * @brief Smart setting updates
     */
    void onQualitySliderChanged(int value);
    void onSpeedBalanceChanged(int value);
    void onMaterialChanged(const QString& material);
    void onSupportSettingsChanged();
    
    /**
     * @brief Main actions
     */
    void onSliceClicked();
    void onPreviewClicked();
    void onPrintClicked();
    void onCameraMonitorClicked();
    
    /**
     * @brief UI updates
     */
    void updatePrintEstimates();
    void updateModelInfo();
    void animateSliceProgress();

private:
    /**
     * @brief Setup individual UI sections
     */
    void setupHeroSection();
    void setupModelManagement();
    void setupQuickPresets();
    void setup3DViewport();
    void setupSmartSettings();
    void setupActionPanel();
    
    /**
     * @brief Create beautiful setting controls
     */
    QWidget* createQualitySlider();
    QWidget* createSpeedBalance();
    QWidget* createMaterialSelector();
    QWidget* createSupportControls();
    QWidget* createSettingGroup(const QString& title, const QString& description, 
                               QWidget* content);
    
    /**
     * @brief Visual helpers
     */
    void addGlowEffect(QWidget* widget);
    void animateButtonPress(QPushButton* button);
    void showTooltip(const QString& text, const QPoint& position);
    
    /**
     * @brief Progressive disclosure
     */
    void showBeginnerMode();
    void showAdvancedMode();
    void showExpertMode();
    
    /**
     * @brief Camera monitoring
     */
    void setupCameraMonitoring();
    void addPrinterCamera(const QString& printer_name, const QString& camera_url);
    void updateCameraStatus(const QString& printer_name, bool connected);
    
    /**
     * @brief Smart defaults and intelligence
     */
    void applyIntelligentDefaults();
    void suggestOptimalSettings();
    void showContextHelp();
};

/**
 * @brief Custom widgets for beautiful UI
 */
class ModernSlider : public QSlider {
    Q_OBJECT
    
public:
    explicit ModernSlider(Qt::Orientation orientation, QWidget* parent = nullptr);
    
protected:
    void paintEvent(QPaintEvent* event) override;
    
private:
    QColor accent_color_;
    QColor track_color_;
    bool is_hovering_;
};

class GlowButton : public QPushButton {
    Q_OBJECT
    
public:
    explicit GlowButton(const QString& text, QWidget* parent = nullptr);
    
    void setGlowColor(const QColor& color);
    void setGlowRadius(int radius);
    
protected:
    void paintEvent(QPaintEvent* event) override;
    void enterEvent(QEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;
    
private:
    QColor glow_color_;
    int glow_radius_;
    bool is_glowing_;
    QPropertyAnimation* glow_animation_;
};

class SmartProgressBar : public QProgressBar {
    Q_OBJECT
    
public:
    explicit SmartProgressBar(QWidget* parent = nullptr);
    
    void setProgress(int value, const QString& status_text);
    void setEstimatedTime(const QString& time_remaining);
    
protected:
    void paintEvent(QPaintEvent* event) override;
    
private:
    QString status_text_;
    QString time_remaining_;
    QTimer* pulse_timer_;
    int pulse_phase_;
};

class DragDropArea : public QWidget {
    Q_OBJECT
    
public:
    explicit DragDropArea(QWidget* parent = nullptr);
    
signals:
    void fileDropped(const QString& filename);
    
protected:
    void paintEvent(QPaintEvent* event) override;
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dragLeaveEvent(QDragLeaveEvent* event) override;
    void dropEvent(QDropEvent* event) override;
    
private:
    bool is_dragging_;
    QPropertyAnimation* highlight_animation_;
};

} // namespace gui
} // namespace mako