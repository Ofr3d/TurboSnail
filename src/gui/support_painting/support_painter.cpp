#include "support_painter.hpp"
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QGroupBox>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QSlider>
#include <QtGui/QKeyEvent>
#include <QtOpenGL/QOpenGLFunctions>
#include <QtCore/QDebug>
#include <cmath>
#include <algorithm>
#include <queue>

namespace mako {
namespace gui {

SupportPainter::SupportPainter(QWidget* parent)
    : QOpenGLWidget(parent)
    , update_timer_(new QTimer(this)) {
    
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
    
    // Setup update timer for smooth interaction
    connect(update_timer_, &QTimer::timeout, this, &SupportPainter::onUpdateTimer);
    update_timer_->start(16); // ~60 FPS
    
    // Initialize default constraints
    constraints_.overhang_only = true;
    constraints_.max_overhang_angle = 45.0;
    constraints_.brush_size = 5.0;
    constraints_.smart_fill_enabled = true;
    constraints_.fill_max_angle = 60.0;
}

SupportPainter::~SupportPainter() = default;

void SupportPainter::loadModel(const std::vector<float>& vertices, const std::vector<int>& indices) {
    triangles_.clear();
    painted_triangles_.clear();
    blocked_triangles_.clear();
    
    // Convert vertices and indices to triangles
    for (size_t i = 0; i < indices.size(); i += 3) {
        SupportTriangle triangle;
        triangle.face_id = static_cast<int>(i / 3);
        
        // Extract triangle vertices
        for (int j = 0; j < 3; ++j) {
            int vertex_idx = indices[i + j];
            triangle.vertices[j][0] = vertices[vertex_idx * 3];
            triangle.vertices[j][1] = vertices[vertex_idx * 3 + 1];
            triangle.vertices[j][2] = vertices[vertex_idx * 3 + 2];
        }
        
        // Calculate normal and overhang angle
        triangle.normal = calculateTriangleNormal(triangle.vertices);
        triangle.overhang_angle = calculateOverhangAngle(triangle.normal);
        triangle.is_overhang = triangle.overhang_angle > constraints_.max_overhang_angle;
        triangle.support_priority = std::max(0.0, (triangle.overhang_angle - 30.0) / 60.0);
        
        triangles_.push_back(triangle);
    }
    
    needs_overhang_recalc_ = true;
    calculateOverhangs();
    updateVisibleTriangles();
    update();
    
    emit supportAreasChanged();
}

void SupportPainter::calculateOverhangs() {
    overhang_triangles_.clear();
    
    for (size_t i = 0; i < triangles_.size(); ++i) {
        auto& triangle = triangles_[i];
        
        // Recalculate overhang status
        triangle.is_overhang = triangle.overhang_angle > constraints_.max_overhang_angle;
        triangle.needs_support = triangle.is_overhang && !triangle.user_blocked;
        
        if (triangle.is_overhang) {
            overhang_triangles_.push_back(static_cast<int>(i));
        }
    }
    
    needs_overhang_recalc_ = false;
}

void SupportPainter::mousePressEvent(QMouseEvent* event) {
    last_mouse_pos_ = event->pos();
    current_mouse_pos_ = event->pos();
    
    if (event->button() == Qt::LeftButton) {
        left_mouse_pressed_ = true;
        current_mode_ = SupportPaintMode::ADD_SUPPORTS;
        is_painting_ = true;
        
        int triangle_id = pickTriangle(event->pos());
        if (triangle_id >= 0) {
            if (event->modifiers() & Qt::ShiftModifier) {
                // Smart fill mode with Shift+Click
                auto filled_triangles = smartFillSurface(triangle_id, constraints_.fill_max_angle, constraints_.overhang_only);
                if (!filled_triangles.empty()) {
                    std::vector<bool> previous_states;
                    for (int tid : filled_triangles) {
                        previous_states.push_back(triangles_[tid].user_painted);
                    }
                    addUndoAction(SupportPaintMode::SMART_FILL, filled_triangles, previous_states);
                    applyPaintAction(filled_triangles, SupportPaintMode::ADD_SUPPORTS, true);
                }
            } else {
                // Normal brush painting
                paintSupportArea(triangle_id, SupportPaintMode::ADD_SUPPORTS, constraints_.brush_size);
            }
        }
    }
    else if (event->button() == Qt::RightButton) {
        right_mouse_pressed_ = true;
        current_mode_ = SupportPaintMode::REMOVE_SUPPORTS;
        is_painting_ = true;
        
        int triangle_id = pickTriangle(event->pos());
        if (triangle_id >= 0) {
            if (event->modifiers() & Qt::ControlModifier) {
                // Block supports mode with Ctrl+Right-click
                paintSupportArea(triangle_id, SupportPaintMode::BLOCK_SUPPORTS, constraints_.brush_size);
            } else {
                // Normal erase painting
                paintSupportArea(triangle_id, SupportPaintMode::REMOVE_SUPPORTS, constraints_.brush_size);
            }
        }
    }
    
    update();
    QOpenGLWidget::mousePressEvent(event);
}

void SupportPainter::mouseMoveEvent(QMouseEvent* event) {
    current_mouse_pos_ = event->pos();
    
    if (is_painting_ && (left_mouse_pressed_ || right_mouse_pressed_)) {
        int triangle_id = pickTriangle(event->pos());
        if (triangle_id >= 0) {
            SupportPaintMode mode = left_mouse_pressed_ ? SupportPaintMode::ADD_SUPPORTS : SupportPaintMode::REMOVE_SUPPORTS;
            
            if (right_mouse_pressed_ && (event->modifiers() & Qt::ControlModifier)) {
                mode = SupportPaintMode::BLOCK_SUPPORTS;
            }
            
            paintSupportArea(triangle_id, mode, constraints_.brush_size);
        }
    }
    
    update();
    QOpenGLWidget::mouseMoveEvent(event);
}

void SupportPainter::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        left_mouse_pressed_ = false;
    }
    else if (event->button() == Qt::RightButton) {
        right_mouse_pressed_ = false;
    }
    
    is_painting_ = false;
    update();
    
    emit supportAreasChanged();
    QOpenGLWidget::mouseReleaseEvent(event);
}

void SupportPainter::wheelEvent(QWheelEvent* event) {
    // Adjust brush size with mouse wheel
    if (event->modifiers() & Qt::ControlModifier) {
        double delta = event->angleDelta().y() > 0 ? 1.2 : 0.8;
        setBrushSize(constraints_.brush_size * delta);
        event->accept();
        return;
    }
    
    QOpenGLWidget::wheelEvent(event);
}

void SupportPainter::keyPressEvent(QKeyEvent* event) {
    switch (event->key()) {
        case Qt::Key_A:
            setPaintMode(SupportPaintMode::ADD_SUPPORTS);
            break;
        case Qt::Key_R:
        case Qt::Key_E:
            setPaintMode(SupportPaintMode::REMOVE_SUPPORTS);
            break;
        case Qt::Key_B:
            setPaintMode(SupportPaintMode::BLOCK_SUPPORTS);
            break;
        case Qt::Key_F:
            setPaintMode(SupportPaintMode::SMART_FILL);
            break;
        case Qt::Key_O:
            setOverhangOnlyMode(!is_overhang_mode_);
            break;
        case Qt::Key_Z:
            if (event->modifiers() & Qt::ControlModifier) {
                if (event->modifiers() & Qt::ShiftModifier) {
                    redo();
                } else {
                    undo();
                }
            }
            break;
        case Qt::Key_Delete:
        case Qt::Key_C:
            if (event->modifiers() & Qt::ControlModifier) {
                clearAllSupports();
            }
            break;
        default:
            QOpenGLWidget::keyPressEvent(event);
            return;
    }
    
    event->accept();
    update();
}

int SupportPainter::pickTriangle(const QPoint& mouse_pos) {
    // Simplified ray-casting implementation
    // In a real implementation, this would use proper 3D ray-triangle intersection
    
    // For now, return a mock triangle ID based on mouse position
    // This should be replaced with actual 3D picking logic
    if (triangles_.empty()) return -1;
    
    // Map mouse position to triangle ID (placeholder implementation)
    int x = mouse_pos.x();
    int y = mouse_pos.y();
    int triangle_id = ((x * 17 + y * 23) % static_cast<int>(triangles_.size()));
    
    return triangle_id;
}

void SupportPainter::paintSupportArea(int triangle_id, SupportPaintMode mode, double brush_radius) {
    if (triangle_id < 0 || triangle_id >= static_cast<int>(triangles_.size())) {
        return;
    }
    
    // Get triangles within brush radius
    std::vector<int> affected_triangles = getTrianglesInRadius(triangle_id, brush_radius);
    
    // Filter by constraints
    affected_triangles = filterTrianglesByConstraints(affected_triangles, mode);
    
    if (affected_triangles.empty()) return;
    
    // Store previous states for undo
    std::vector<bool> previous_states;
    for (int tid : affected_triangles) {
        switch (mode) {
            case SupportPaintMode::ADD_SUPPORTS:
                previous_states.push_back(triangles_[tid].user_painted);
                break;
            case SupportPaintMode::REMOVE_SUPPORTS:
                previous_states.push_back(triangles_[tid].user_painted);
                break;
            case SupportPaintMode::BLOCK_SUPPORTS:
                previous_states.push_back(triangles_[tid].user_blocked);
                break;
            default:
                previous_states.push_back(false);
                break;
        }
    }
    
    // Add to undo stack
    addUndoAction(mode, affected_triangles, previous_states);
    
    // Apply paint action
    bool new_state = (mode == SupportPaintMode::ADD_SUPPORTS || mode == SupportPaintMode::BLOCK_SUPPORTS);
    applyPaintAction(affected_triangles, mode, new_state);
}

std::vector<int> SupportPainter::smartFillSurface(int start_triangle, double max_angle, bool overhang_only) {
    if (start_triangle < 0 || start_triangle >= static_cast<int>(triangles_.size())) {
        return {};
    }
    
    std::vector<int> filled_triangles;
    std::unordered_set<int> visited;
    std::queue<int> to_process;
    
    to_process.push(start_triangle);
    visited.insert(start_triangle);
    
    const auto& start_normal = triangles_[start_triangle].normal;
    
    while (!to_process.empty()) {
        int current_triangle = to_process.front();
        to_process.pop();
        
        const auto& current = triangles_[current_triangle];
        
        // Check constraints
        if (overhang_only && !current.is_overhang) {
            continue;
        }
        
        // Check angle deviation from start surface
        double dot_product = start_normal[0] * current.normal[0] + 
                           start_normal[1] * current.normal[1] + 
                           start_normal[2] * current.normal[2];
        double angle_deviation = std::acos(std::clamp(dot_product, -1.0, 1.0)) * 180.0 / M_PI;
        
        if (angle_deviation > max_angle) {
            continue;
        }
        
        filled_triangles.push_back(current_triangle);
        
        // Find adjacent triangles (simplified - in real implementation, use mesh topology)
        std::vector<int> adjacent = getTrianglesInRadius(current_triangle, 2.0); // Small radius for adjacency
        
        for (int adj : adjacent) {
            if (visited.find(adj) == visited.end() && adj != current_triangle) {
                visited.insert(adj);
                to_process.push(adj);
            }
        }
    }
    
    return filled_triangles;
}

std::vector<int> SupportPainter::getTrianglesInRadius(int center_triangle, double radius) {
    if (center_triangle < 0 || center_triangle >= static_cast<int>(triangles_.size())) {
        return {};
    }
    
    std::vector<int> result;
    auto center = getTriangleCenter(center_triangle);
    
    for (size_t i = 0; i < triangles_.size(); ++i) {
        if (static_cast<int>(i) == center_triangle) continue;
        
        double distance = getTriangleDistance(center_triangle, static_cast<int>(i));
        if (distance <= radius) {
            result.push_back(static_cast<int>(i));
        }
    }
    
    return result;
}

double SupportPainter::getTriangleDistance(int triangle1, int triangle2) {
    auto center1 = getTriangleCenter(triangle1);
    auto center2 = getTriangleCenter(triangle2);
    
    double dx = center1[0] - center2[0];
    double dy = center1[1] - center2[1];  
    double dz = center1[2] - center2[2];
    
    return std::sqrt(dx*dx + dy*dy + dz*dz);
}

std::array<float, 3> SupportPainter::getTriangleCenter(int triangle_id) {
    if (triangle_id < 0 || triangle_id >= static_cast<int>(triangles_.size())) {
        return {0, 0, 0};
    }
    
    const auto& triangle = triangles_[triangle_id];
    return {
        (triangle.vertices[0][0] + triangle.vertices[1][0] + triangle.vertices[2][0]) / 3.0f,
        (triangle.vertices[0][1] + triangle.vertices[1][1] + triangle.vertices[2][1]) / 3.0f,
        (triangle.vertices[0][2] + triangle.vertices[1][2] + triangle.vertices[2][2]) / 3.0f
    };
}

std::vector<int> SupportPainter::filterTrianglesByConstraints(const std::vector<int>& triangles, SupportPaintMode mode) {
    std::vector<int> filtered;
    
    for (int triangle_id : triangles) {
        if (triangle_id < 0 || triangle_id >= static_cast<int>(triangles_.size())) {
            continue;
        }
        
        const auto& triangle = triangles_[triangle_id];
        
        // Check overhang-only constraint
        if (is_overhang_mode_ && mode == SupportPaintMode::ADD_SUPPORTS && !triangle.is_overhang) {
            continue;
        }
        
        // Don't paint on already blocked areas when adding supports
        if (mode == SupportPaintMode::ADD_SUPPORTS && triangle.user_blocked) {
            continue;
        }
        
        // Don't block already painted areas
        if (mode == SupportPaintMode::BLOCK_SUPPORTS && triangle.user_painted) {
            continue;
        }
        
        filtered.push_back(triangle_id);
    }
    
    return filtered;
}

void SupportPainter::applyPaintAction(const std::vector<int>& triangles, SupportPaintMode mode, bool state) {
    for (int triangle_id : triangles) {
        if (triangle_id < 0 || triangle_id >= static_cast<int>(triangles_.size())) {
            continue;
        }
        
        auto& triangle = triangles_[triangle_id];
        
        switch (mode) {
            case SupportPaintMode::ADD_SUPPORTS:
                triangle.user_painted = state;
                if (state) {
                    painted_triangles_.insert(triangle_id);
                    triangle.user_blocked = false; // Clear any blocking
                    blocked_triangles_.erase(triangle_id);
                } else {
                    painted_triangles_.erase(triangle_id);
                }
                break;
                
            case SupportPaintMode::REMOVE_SUPPORTS:
                triangle.user_painted = false;
                painted_triangles_.erase(triangle_id);
                break;
                
            case SupportPaintMode::BLOCK_SUPPORTS:
                triangle.user_blocked = state;
                if (state) {
                    blocked_triangles_.insert(triangle_id);
                    triangle.user_painted = false; // Clear any painting
                    painted_triangles_.erase(triangle_id);
                } else {
                    blocked_triangles_.erase(triangle_id);
                }
                break;
                
            default:
                break;
        }
        
        // Update support need calculation
        triangle.needs_support = (triangle.is_overhang || triangle.user_painted) && !triangle.user_blocked;
    }
}

void SupportPainter::addUndoAction(SupportPaintMode mode, const std::vector<int>& triangles, const std::vector<bool>& previous_states) {
    // Remove any actions after current position
    if (undo_position_ < static_cast<int>(undo_stack_.size()) - 1) {
        undo_stack_.erase(undo_stack_.begin() + undo_position_ + 1, undo_stack_.end());
    }
    
    // Add new action
    PaintAction action;
    action.mode = mode;
    action.affected_triangles = triangles;
    action.previous_states = previous_states;
    
    undo_stack_.push_back(action);
    undo_position_ = static_cast<int>(undo_stack_.size()) - 1;
    
    // Limit undo stack size
    if (undo_stack_.size() > MAX_UNDO_ACTIONS) {
        undo_stack_.erase(undo_stack_.begin());
        undo_position_--;
    }
}

void SupportPainter::undo() {
    if (!canUndo()) return;
    
    const auto& action = undo_stack_[undo_position_];
    
    // Restore previous states
    for (size_t i = 0; i < action.affected_triangles.size() && i < action.previous_states.size(); ++i) {
        int triangle_id = action.affected_triangles[i];
        bool previous_state = action.previous_states[i];
        
        applyPaintAction({triangle_id}, action.mode, previous_state);
    }
    
    undo_position_--;
    update();
    emit supportAreasChanged();
}

void SupportPainter::redo() {
    if (!canRedo()) return;
    
    undo_position_++;
    const auto& action = undo_stack_[undo_position_];
    
    // Reapply action
    bool new_state = (action.mode == SupportPaintMode::ADD_SUPPORTS || action.mode == SupportPaintMode::BLOCK_SUPPORTS);
    applyPaintAction(action.affected_triangles, action.mode, new_state);
    
    update();
    emit supportAreasChanged();
}

std::array<float, 3> SupportPainter::calculateTriangleNormal(const std::array<float, 3> vertices[3]) {
    // Calculate vectors for two edges of the triangle
    std::array<float, 3> edge1 = {
        vertices[1][0] - vertices[0][0],
        vertices[1][1] - vertices[0][1],
        vertices[1][2] - vertices[0][2]
    };
    
    std::array<float, 3> edge2 = {
        vertices[2][0] - vertices[0][0],
        vertices[2][1] - vertices[0][1],
        vertices[2][2] - vertices[0][2]
    };
    
    // Cross product to get normal
    std::array<float, 3> normal = {
        edge1[1] * edge2[2] - edge1[2] * edge2[1],
        edge1[2] * edge2[0] - edge1[0] * edge2[2],
        edge1[0] * edge2[1] - edge1[1] * edge2[0]
    };
    
    // Normalize
    float length = std::sqrt(normal[0]*normal[0] + normal[1]*normal[1] + normal[2]*normal[2]);
    if (length > 1e-6) {
        normal[0] /= length;
        normal[1] /= length;
        normal[2] /= length;
    }
    
    return normal;
}

double SupportPainter::calculateOverhangAngle(const std::array<float, 3>& normal) {
    // Calculate angle from vertical (Z-up)
    // Overhang angle is 90° - angle from vertical
    double dot_with_up = normal[2]; // Z component is dot product with (0,0,1)
    double angle_from_vertical = std::acos(std::clamp(std::abs(dot_with_up), 0.0, 1.0)) * 180.0 / M_PI;
    
    return angle_from_vertical;
}

// Placeholder OpenGL implementations (would need proper 3D rendering)
void SupportPainter::initializeGL() {
    // Initialize OpenGL context
}

void SupportPainter::resizeGL(int width, int height) {
    glViewport(0, 0, width, height);
}

void SupportPainter::paintGL() {
    // Clear and render the 3D model with support overlays
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    // Render model geometry (placeholder)
    // Render support overlays
    renderSupportOverlays();
}

void SupportPainter::renderSupportOverlays() {
    // Render different support visualization layers
    if (show_overhangs_) renderOverhangHighlight();
    if (show_support_areas_) renderSupportPaint();  
    if (show_blocked_areas_) renderBlockedAreas();
    if (show_brush_preview_) renderBrushPreview();
}

void SupportPainter::renderOverhangHighlight() {
    // Render overhang areas in red overlay
}

void SupportPainter::renderSupportPaint() {
    // Render painted support areas in green overlay
}

void SupportPainter::renderBlockedAreas() {
    // Render blocked support areas in magenta overlay
}

void SupportPainter::renderBrushPreview() {
    // Render brush preview at mouse cursor
}

void SupportPainter::onUpdateTimer() {
    if (needs_overhang_recalc_) {
        calculateOverhangs();
    }
    
    // Update any animated elements
}

// Getters and setters
void SupportPainter::setBrushSize(double size) {
    constraints_.brush_size = std::clamp(size, 0.5, 50.0);
    emit brushSizeChanged(constraints_.brush_size);
    update();
}

void SupportPainter::setMaxOverhangAngle(double angle_degrees) {
    constraints_.max_overhang_angle = std::clamp(angle_degrees, 10.0, 89.0);
    needs_overhang_recalc_ = true;
    update();
}

void SupportPainter::setPaintMode(SupportPaintMode mode) {
    current_mode_ = mode;
    emit paintModeChanged(mode);
    update();
}

void SupportPainter::setOverhangOnlyMode(bool enabled) {
    is_overhang_mode_ = enabled;
    emit overhangModeChanged(enabled);
    update();
}

std::vector<int> SupportPainter::getPaintedSupportTriangles() const {
    std::vector<int> result;
    for (int triangle_id : painted_triangles_) {
        result.push_back(triangle_id);
    }
    return result;
}

std::vector<int> SupportPainter::getBlockedSupportTriangles() const {
    std::vector<int> result;
    for (int triangle_id : blocked_triangles_) {
        result.push_back(triangle_id);
    }
    return result;
}

void SupportPainter::clearAllSupports() {
    if (painted_triangles_.empty() && blocked_triangles_.empty()) {
        return;
    }
    
    std::vector<int> all_painted(painted_triangles_.begin(), painted_triangles_.end());
    std::vector<int> all_blocked(blocked_triangles_.begin(), blocked_triangles_.end());
    
    // Add undo actions
    std::vector<bool> painted_states(all_painted.size(), true);
    std::vector<bool> blocked_states(all_blocked.size(), true);
    
    if (!all_painted.empty()) {
        addUndoAction(SupportPaintMode::REMOVE_SUPPORTS, all_painted, painted_states);
    }
    if (!all_blocked.empty()) {
        addUndoAction(SupportPaintMode::BLOCK_SUPPORTS, all_blocked, blocked_states);
    }
    
    // Clear all
    painted_triangles_.clear();
    blocked_triangles_.clear();
    
    for (auto& triangle : triangles_) {
        triangle.user_painted = false;
        triangle.user_blocked = false;
        triangle.needs_support = triangle.is_overhang;
    }
    
    update();
    emit supportAreasChanged();
}

void SupportPainter::autoGenerateSupports() {
    clearAllSupports();
    
    std::vector<int> auto_support_triangles;
    for (size_t i = 0; i < triangles_.size(); ++i) {
        if (triangles_[i].is_overhang && triangles_[i].support_priority > 0.3) {
            auto_support_triangles.push_back(static_cast<int>(i));
        }
    }
    
    if (!auto_support_triangles.empty()) {
        std::vector<bool> previous_states(auto_support_triangles.size(), false);
        addUndoAction(SupportPaintMode::ADD_SUPPORTS, auto_support_triangles, previous_states);
        applyPaintAction(auto_support_triangles, SupportPaintMode::ADD_SUPPORTS, true);
    }
    
    update();
    emit supportAreasChanged();
}

void SupportPainter::updateVisibleTriangles() {
    // Update list of visible triangles for performance optimization
    visible_triangles_.clear();
    for (size_t i = 0; i < triangles_.size(); ++i) {
        // In real implementation, use frustum culling
        visible_triangles_.push_back(static_cast<int>(i));
    }
}

void SupportPainter::setConstraints(const SupportPaintConstraints& constraints) {
    constraints_ = constraints;
    needs_overhang_recalc_ = true;
    update();
}

} // namespace gui
} // namespace mako

#include "support_painter.moc"