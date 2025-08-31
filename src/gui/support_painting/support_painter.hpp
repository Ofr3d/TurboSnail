#pragma once

#include <QtWidgets/QWidget>
#include <QtOpenGLWidgets/QOpenGLWidget>
#include <QtGui/QMouseEvent>
#include <QtGui/QPaintEvent>
#include <QtCore/QTimer>
#include <vector>
#include <unordered_set>
#include <memory>

namespace mako {
namespace gui {

/**
 * @brief Support painting modes
 */
enum class SupportPaintMode {
    ADD_SUPPORTS,      // Left mouse - paint supports
    REMOVE_SUPPORTS,   // Right mouse - erase supports
    SMART_FILL,        // Fill connected surface with restrictions
    BLOCK_SUPPORTS     // Block/deny supports in area
};

/**
 * @brief Support painting constraints
 */
struct SupportPaintConstraints {
    bool overhang_only = true;        // Only paint on overhangs
    double max_overhang_angle = 45.0;  // Maximum overhang angle (degrees)
    double brush_size = 5.0;          // Brush radius in mm
    bool smart_fill_enabled = true;   // Enable intelligent surface filling
    double fill_max_angle = 60.0;     // Maximum angle for surface fill
    bool respect_islands = true;      // Don't fill across disconnected surfaces
    double min_support_area = 1.0;    // Minimum support area in mm²
    bool auto_remove_unnecessary = true; // Remove supports that aren't needed
};

/**
 * @brief Triangle face information for support painting
 */
struct SupportTriangle {
    int face_id;
    std::array<float, 3> vertices[3];  // Triangle vertices
    std::array<float, 3> normal;       // Face normal
    double overhang_angle = 0.0;       // Angle from vertical (degrees)
    bool needs_support = false;        // Calculated support need
    bool user_painted = false;         // User manually painted
    bool user_blocked = false;         // User blocked supports
    bool is_overhang = false;          // Geometric overhang detection
    double support_priority = 0.0;     // Support importance (0-1)
};

/**
 * @brief 3D point with triangle reference
 */
struct SupportPoint {
    float x, y, z;
    int triangle_id;
    bool is_support_point = false;
    bool is_blocked_point = false;
};

/**
 * @brief Support painting visualization and interaction system
 * 
 * Features:
 * - Interactive mouse-based support painting
 * - Real-time overhang analysis
 * - Smart surface filling with angle constraints
 * - Visual feedback with color-coded overlays
 * - Brush size adjustment
 * - Undo/redo system
 */
class SupportPainter : public QOpenGLWidget {
    Q_OBJECT

private:
    // Model data
    std::vector<SupportTriangle> triangles_;
    std::vector<SupportPoint> support_points_;
    std::unordered_set<int> painted_triangles_;
    std::unordered_set<int> blocked_triangles_;
    
    // Painting state
    SupportPaintMode current_mode_ = SupportPaintMode::ADD_SUPPORTS;
    SupportPaintConstraints constraints_;
    bool is_painting_ = false;
    bool is_overhang_mode_ = true;
    
    // Interaction
    QPoint last_mouse_pos_;
    QPoint current_mouse_pos_;
    bool left_mouse_pressed_ = false;
    bool right_mouse_pressed_ = false;
    
    // Visualization
    bool show_overhangs_ = true;
    bool show_support_areas_ = true;
    bool show_blocked_areas_ = true;
    bool show_brush_preview_ = true;
    float brush_opacity_ = 0.7f;
    
    // Colors for visualization
    struct Colors {
        QColor overhang_color = QColor(255, 100, 100, 180);      // Red for overhangs
        QColor support_paint_color = QColor(0, 255, 0, 180);     // Green for painted supports
        QColor blocked_color = QColor(255, 0, 255, 180);         // Magenta for blocked areas  
        QColor brush_preview_color = QColor(255, 255, 0, 120);   // Yellow for brush preview
        QColor fill_preview_color = QColor(0, 150, 255, 120);    // Blue for fill preview
    } colors_;
    
    // Performance optimization
    std::vector<int> visible_triangles_;
    std::vector<int> overhang_triangles_;
    QTimer* update_timer_;
    bool needs_overhang_recalc_ = true;
    
    // Undo/Redo system
    struct PaintAction {
        SupportPaintMode mode;
        std::vector<int> affected_triangles;
        std::vector<bool> previous_states;
    };
    std::vector<PaintAction> undo_stack_;
    int undo_position_ = -1;
    static const int MAX_UNDO_ACTIONS = 50;

public:
    explicit SupportPainter(QWidget* parent = nullptr);
    ~SupportPainter();
    
    /**
     * @brief Load 3D model for support painting
     * @param vertices Model vertices
     * @param indices Triangle indices
     */
    void loadModel(const std::vector<float>& vertices, const std::vector<int>& indices);
    
    /**
     * @brief Set support painting constraints
     */
    void setConstraints(const SupportPaintConstraints& constraints);
    SupportPaintConstraints getConstraints() const { return constraints_; }
    
    /**
     * @brief Set painting mode
     */
    void setPaintMode(SupportPaintMode mode);
    SupportPaintMode getPaintMode() const { return current_mode_; }
    
    /**
     * @brief Toggle overhang-only painting mode
     */
    void setOverhangOnlyMode(bool enabled);
    bool isOverhangOnlyMode() const { return is_overhang_mode_; }
    
    /**
     * @brief Set brush size in mm
     */
    void setBrushSize(double size);
    double getBrushSize() const { return constraints_.brush_size; }
    
    /**
     * @brief Set maximum overhang angle
     */
    void setMaxOverhangAngle(double angle_degrees);
    double getMaxOverhangAngle() const { return constraints_.max_overhang_angle; }
    
    /**
     * @brief Get painted support areas
     * @return List of triangle IDs that need supports
     */
    std::vector<int> getPaintedSupportTriangles() const;
    
    /**
     * @brief Get blocked support areas
     * @return List of triangle IDs where supports are blocked
     */
    std::vector<int> getBlockedSupportTriangles() const;
    
    /**
     * @brief Clear all painted supports
     */
    void clearAllSupports();
    
    /**
     * @brief Auto-generate supports based on overhang analysis
     */
    void autoGenerateSupports();
    
    /**
     * @brief Undo/Redo operations
     */
    void undo();
    void redo();
    bool canUndo() const { return undo_position_ >= 0; }
    bool canRedo() const { return undo_position_ < static_cast<int>(undo_stack_.size()) - 1; }
    
    /**
     * @brief Visualization controls
     */
    void setShowOverhangs(bool show) { show_overhangs_ = show; update(); }
    void setShowSupportAreas(bool show) { show_support_areas_ = show; update(); }
    void setShowBlockedAreas(bool show) { show_blocked_areas_ = show; update(); }
    void setShowBrushPreview(bool show) { show_brush_preview_ = show; update(); }

signals:
    void supportAreasChanged();
    void paintModeChanged(SupportPaintMode mode);
    void brushSizeChanged(double size);
    void overhangModeChanged(bool overhang_only);

protected:
    // Qt OpenGL overrides
    void initializeGL() override;
    void resizeGL(int width, int height) override;
    void paintGL() override;
    
    // Mouse interaction
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    
    // Keyboard shortcuts
    void keyPressEvent(QKeyEvent* event) override;

private slots:
    void onUpdateTimer();

private:
    /**
     * @brief Calculate overhang angles for all triangles
     */
    void calculateOverhangs();
    
    /**
     * @brief Ray-casting for mouse picking
     * @param mouse_pos Screen coordinates
     * @return Triangle ID under mouse, -1 if none
     */
    int pickTriangle(const QPoint& mouse_pos);
    
    /**
     * @brief Paint support on triangle and surrounding area
     * @param triangle_id Central triangle
     * @param mode Paint or erase mode
     * @param brush_radius Brush size in mm
     */
    void paintSupportArea(int triangle_id, SupportPaintMode mode, double brush_radius);
    
    /**
     * @brief Intelligent surface fill with constraints
     * @param start_triangle Starting triangle
     * @param max_angle Maximum surface angle deviation
     * @param overhang_only Only fill overhang surfaces
     */
    std::vector<int> smartFillSurface(int start_triangle, double max_angle, bool overhang_only);
    
    /**
     * @brief Find triangles within radius of a point
     * @param center_triangle Central triangle
     * @param radius Search radius in mm
     * @return List of triangle IDs within radius
     */
    std::vector<int> getTrianglesInRadius(int center_triangle, double radius);
    
    /**
     * @brief Calculate distance between triangle centers
     */
    double getTriangleDistance(int triangle1, int triangle2);
    
    /**
     * @brief Get triangle center point
     */
    std::array<float, 3> getTriangleCenter(int triangle_id);
    
    /**
     * @brief Check if triangle needs support based on angle
     */
    bool isOverhangTriangle(int triangle_id);
    
    /**
     * @brief Filter triangles based on painting constraints
     */
    std::vector<int> filterTrianglesByConstraints(const std::vector<int>& triangles, SupportPaintMode mode);
    
    /**
     * @brief Add action to undo stack
     */
    void addUndoAction(SupportPaintMode mode, const std::vector<int>& triangles, const std::vector<bool>& previous_states);
    
    /**
     * @brief Apply paint action to triangles
     */
    void applyPaintAction(const std::vector<int>& triangles, SupportPaintMode mode, bool state);
    
    /**
     * @brief Render support visualization overlays
     */
    void renderSupportOverlays();
    void renderOverhangHighlight();
    void renderSupportPaint();
    void renderBlockedAreas();
    void renderBrushPreview();
    
    /**
     * @brief 3D math utilities
     */
    std::array<float, 3> calculateTriangleNormal(const std::array<float, 3> vertices[3]);
    double calculateOverhangAngle(const std::array<float, 3>& normal);
    bool isPointInTriangle(const std::array<float, 3>& point, const std::array<float, 3> vertices[3]);
    
    /**
     * @brief Performance optimization
     */
    void updateVisibleTriangles();
    void updateOverhangCache();
    
    /**
     * @brief Initialize OpenGL resources
     */
    void setupShaders();
    void setupBuffers();
    void updateBuffers();
};

/**
 * @brief Support painting control panel
 */
class SupportPaintingPanel : public QWidget {
    Q_OBJECT
    
private:
    SupportPainter* support_painter_;
    
    // UI controls
    QWidget* mode_buttons_widget_;
    QPushButton* add_supports_btn_;
    QPushButton* remove_supports_btn_;
    QPushButton* block_supports_btn_;
    QPushButton* smart_fill_btn_;
    
    QWidget* constraints_widget_;
    QCheckBox* overhang_only_check_;
    QSlider* brush_size_slider_;
    QLabel* brush_size_label_;
    QSlider* overhang_angle_slider_;
    QLabel* overhang_angle_label_;
    QSlider* fill_angle_slider_;
    QLabel* fill_angle_label_;
    
    QWidget* visualization_widget_;
    QCheckBox* show_overhangs_check_;
    QCheckBox* show_supports_check_;
    QCheckBox* show_blocked_check_;
    QCheckBox* show_brush_check_;
    
    QWidget* actions_widget_;
    QPushButton* auto_supports_btn_;
    QPushButton* clear_all_btn_;
    QPushButton* undo_btn_;
    QPushButton* redo_btn_;
    
public:
    explicit SupportPaintingPanel(SupportPainter* painter, QWidget* parent = nullptr);
    
private slots:
    void onModeButtonClicked();
    void onConstraintsChanged();
    void onVisualizationChanged();
    void onActionsTriggered();
    void updateUI();
    
private:
    void setupUI();
    void connectSignals();
    void updateModeButtons();
    void updateConstraintLabels();
};

} // namespace gui
} // namespace mako