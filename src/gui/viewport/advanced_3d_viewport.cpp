#include "advanced_3d_viewport.hpp"
#include <QtWidgets/QApplication>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QSlider>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtCore/QMimeData>
#include <QtGui/QDragEnterEvent>
#include <QtGui/QDropEvent>
#include <QtCore/QUrl>
#include <QtCore/QFileInfo>
#include <cmath>

namespace mako {
namespace gui {

// ViewportCamera implementation
ViewportCamera::ViewportCamera() {
    updatePosition();
}

QMatrix4x4 ViewportCamera::getViewMatrix() const {
    QMatrix4x4 view;
    view.lookAt(position_, target_, up_);
    return view;
}

QMatrix4x4 ViewportCamera::getProjectionMatrix() const {
    QMatrix4x4 projection;
    
    if (projection_type_ == ProjectionType::PERSPECTIVE) {
        projection.perspective(fov_, aspect_ratio_, near_plane_, far_plane_);
    } else {
        float ortho_size = orbit_distance_ * 0.5f;
        projection.ortho(-ortho_size * aspect_ratio_, ortho_size * aspect_ratio_,
                        -ortho_size, ortho_size, near_plane_, far_plane_);
    }
    
    return projection;
}

void ViewportCamera::orbitHorizontal(float angle) {
    if (view_mode_ != ViewMode::ORBIT) return;
    
    orbit_angle_h_ += angle * rotate_speed_;
    updatePosition();
}

void ViewportCamera::orbitVertical(float angle) {
    if (view_mode_ != ViewMode::ORBIT) return;
    
    orbit_angle_v_ += angle * rotate_speed_;
    orbit_angle_v_ = qBound(-89.0f, orbit_angle_v_, 89.0f); // Prevent gimbal lock
    updatePosition();
}

void ViewportCamera::zoom(float delta) {
    if (view_mode_ == ViewMode::ORBIT) {
        orbit_distance_ *= (1.0f + delta * zoom_speed_ * 0.1f);
        orbit_distance_ = qBound(5.0f, orbit_distance_, 500.0f);
        updatePosition();
    }
}

void ViewportCamera::pan(float dx, float dy) {
    if (view_mode_ != ViewMode::ORBIT) return;
    
    QVector3D right = QVector3D::crossProduct(target_ - position_, up_).normalized();
    QVector3D up = QVector3D::crossProduct(right, target_ - position_).normalized();
    
    target_ += right * dx * pan_speed_ + up * dy * pan_speed_;
    updatePosition();
}

void ViewportCamera::updatePosition() {
    if (view_mode_ == ViewMode::ORBIT) {
        float h_rad = qDegreesToRadians(orbit_angle_h_);
        float v_rad = qDegreesToRadians(orbit_angle_v_);
        
        position_.setX(target_.x() + orbit_distance_ * cos(v_rad) * cos(h_rad));
        position_.setY(target_.y() + orbit_distance_ * sin(v_rad));
        position_.setZ(target_.z() + orbit_distance_ * cos(v_rad) * sin(h_rad));
    }
}

void ViewportCamera::setViewMode(ViewMode mode) {
    view_mode_ = mode;
    
    switch (mode) {
        case ViewMode::TOP:
            orbit_angle_h_ = 0.0f;
            orbit_angle_v_ = 90.0f;
            break;
        case ViewMode::FRONT:
            orbit_angle_h_ = 0.0f;
            orbit_angle_v_ = 0.0f;
            break;
        case ViewMode::RIGHT:
            orbit_angle_h_ = 90.0f;
            orbit_angle_v_ = 0.0f;
            break;
        case ViewMode::ISOMETRIC:
            orbit_angle_h_ = 45.0f;
            orbit_angle_v_ = 35.26f; // arctan(sqrt(2)) for true isometric
            break;
        default:
            break;
    }
    
    updatePosition();
}

void ViewportCamera::frameAll(const QVector3D& bbox_min, const QVector3D& bbox_max) {
    target_ = (bbox_min + bbox_max) * 0.5f;
    
    QVector3D size = bbox_max - bbox_min;
    float max_size = qMax(qMax(size.x(), size.y()), size.z());
    
    orbit_distance_ = max_size * 2.0f;
    updatePosition();
}

// ModelManipulator implementation
ModelManipulator::ModelManipulator() {
    initializeGizmo();
}

void ModelManipulator::setTool(Tool tool) {
    current_tool_ = tool;
    show_gizmo_ = (tool != Tool::SELECT);
}

void ModelManipulator::selectModel(Model3D* model, bool add_to_selection) {
    if (!add_to_selection) {
        deselectAll();
    }
    
    if (model && !isModelSelected(model)) {
        model->is_selected = true;
        selected_models_.push_back(model);
        calculateSelectionBounds();
        updateGizmoPosition();
    }
}

void ModelManipulator::deselectAll() {
    for (auto* model : selected_models_) {
        model->is_selected = false;
    }
    selected_models_.clear();
    show_gizmo_ = false;
}

bool ModelManipulator::isModelSelected(const Model3D* model) const {
    return std::find(selected_models_.begin(), selected_models_.end(), model) != selected_models_.end();
}

void ModelManipulator::translateSelection(const QVector3D& delta) {
    for (auto* model : selected_models_) {
        model->position += delta;
        model->transform.translate(delta);
    }
    updateGizmoPosition();
}

void ModelManipulator::rotateSelection(const QVector3D& axis, float angle) {
    QVector3D center = getSelectionCenter();
    
    for (auto* model : selected_models_) {
        // Rotate around selection center
        QMatrix4x4 rotation_matrix;
        rotation_matrix.translate(center);
        rotation_matrix.rotate(angle, axis);
        rotation_matrix.translate(-center);
        
        model->transform = rotation_matrix * model->transform;
        
        // Update rotation values (simplified)
        if (axis.x() > 0.5f) model->rotation.setX(model->rotation.x() + angle);
        if (axis.y() > 0.5f) model->rotation.setY(model->rotation.y() + angle);
        if (axis.z() > 0.5f) model->rotation.setZ(model->rotation.z() + angle);
    }
}

void ModelManipulator::scaleSelection(const QVector3D& scale_factors) {
    QVector3D center = getSelectionCenter();
    
    for (auto* model : selected_models_) {
        // Scale around selection center
        QMatrix4x4 scale_matrix;
        scale_matrix.translate(center);
        scale_matrix.scale(scale_factors);
        scale_matrix.translate(-center);
        
        model->transform = scale_matrix * model->transform;
        model->scale *= scale_factors;
    }
    calculateSelectionBounds();
}

void ModelManipulator::calculateSelectionBounds() {
    if (selected_models_.empty()) return;
    
    selection_bbox_min_ = selected_models_[0]->bbox_min;
    selection_bbox_max_ = selected_models_[0]->bbox_max;
    
    for (const auto* model : selected_models_) {
        selection_bbox_min_ = QVector3D(
            qMin(selection_bbox_min_.x(), model->bbox_min.x()),
            qMin(selection_bbox_min_.y(), model->bbox_min.y()),
            qMin(selection_bbox_min_.z(), model->bbox_min.z())
        );
        selection_bbox_max_ = QVector3D(
            qMax(selection_bbox_max_.x(), model->bbox_max.x()),
            qMax(selection_bbox_max_.y(), model->bbox_max.y()),
            qMax(selection_bbox_max_.z(), model->bbox_max.z())
        );
    }
}

QVector3D ModelManipulator::getSelectionCenter() const {
    return (selection_bbox_min_ + selection_bbox_max_) * 0.5f;
}

void ModelManipulator::updateGizmoPosition() {
    if (!selected_models_.empty()) {
        gizmo_position_ = getSelectionCenter();
        show_gizmo_ = (current_tool_ != Tool::SELECT);
    }
}

void ModelManipulator::centerModelsOnBed(std::vector<Model3D>& models, const PrintBed& bed) {
    if (models.empty()) return;
    
    // Calculate combined bounding box
    QVector3D combined_min = models[0].bbox_min;
    QVector3D combined_max = models[0].bbox_max;
    
    for (const auto& model : models) {
        combined_min = QVector3D(
            qMin(combined_min.x(), model.bbox_min.x()),
            qMin(combined_min.y(), model.bbox_min.y()),
            qMin(combined_min.z(), model.bbox_min.z())
        );
        combined_max = QVector3D(
            qMax(combined_max.x(), model.bbox_max.x()),
            qMax(combined_max.y(), model.bbox_max.y()),
            qMax(combined_max.z(), model.bbox_max.z())
        );
    }
    
    // Calculate center offset
    QVector3D current_center = (combined_min + combined_max) * 0.5f;
    QVector3D bed_center = QVector3D(bed.size.x() * 0.5f, bed.size.y() * 0.5f, 0);
    QVector3D offset = bed_center - current_center;
    offset.setZ(0); // Don't move in Z
    
    // Apply offset to all models
    for (auto& model : models) {
        model.position += offset;
        model.transform.translate(offset);
        model.bbox_min += offset;
        model.bbox_max += offset;
    }
}

void ModelManipulator::initializeGizmo() {
    // Initialize gizmo rendering buffers
    // This would contain the vertex data for move/rotate/scale gizmos
}

// Advanced3DViewport implementation
Advanced3DViewport::Advanced3DViewport(QWidget* parent)
    : QOpenGLWidget(parent) {
    
    setAcceptDrops(true);
    setFocusPolicy(Qt::StrongFocus);
    
    // Initialize update timer for animations
    update_timer_ = new QTimer(this);
    connect(update_timer_, &QTimer::timeout, this, &Advanced3DViewport::updateAnimation);
    update_timer_->start(1000 / frame_rate_limit_); // 60 FPS
}

Advanced3DViewport::~Advanced3DViewport() {
    makeCurrent();
    // Cleanup OpenGL resources
    models_.clear();
    doneCurrent();
}

void Advanced3DViewport::initializeGL() {
    initializeOpenGLFunctions();
    
    // OpenGL state setup
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glDepthFunc(GL_LESS);
    
    // Enable multisampling for antialiasing
    glEnable(GL_MULTISAMPLE);
    
    // Set clear color (dark background)
    glClearColor(0.15f, 0.15f, 0.2f, 1.0f);
    
    // Initialize shaders
    initializeShaders();
    
    // Initialize print bed
    print_bed_.size = QVector3D(200, 200, 200); // Default bed size
    generateModelBuffers(reinterpret_cast<Model3D&>(print_bed_)); // Hack for demo
}

void Advanced3DViewport::resizeGL(int w, int h) {
    glViewport(0, 0, w, h);
    camera_.setAspectRatio(static_cast<float>(w) / static_cast<float>(h));
}

void Advanced3DViewport::paintGL() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    // Update matrices
    QMatrix4x4 view_matrix = camera_.getViewMatrix();
    QMatrix4x4 projection_matrix = camera_.getProjectionMatrix();
    
    // Render scene
    if (show_bed_) {
        renderPrintBed();
        renderGrid();
    }
    
    renderModels();
    
    // Render gizmos and UI overlays
    renderGizmos();
    
    if (show_layer_preview_) {
        // Render layer preview visualization
    }
    
    // Update animation time
    animation_time_ += 1.0f / frame_rate_limit_;
}

void Advanced3DViewport::renderModels() {
    if (!model_shader_ || models_.empty()) return;
    
    model_shader_->bind();
    
    // Set common uniforms
    model_shader_->setUniformValue("view", camera_.getViewMatrix());
    model_shader_->setUniformValue("projection", camera_.getProjectionMatrix());
    model_shader_->setUniformValue("lightPos", light_position_);
    model_shader_->setUniformValue("lightColor", light_color_);
    model_shader_->setUniformValue("ambientStrength", ambient_strength_);
    
    for (auto& model : models_) {
        if (!model.is_visible) continue;
        
        // Bind model buffers
        if (!model.buffers_initialized) {
            generateModelBuffers(model);
        }
        
        model.vao.bind();
        
        // Set model-specific uniforms
        model_shader_->setUniformValue("model", model.transform);
        model_shader_->setUniformValue("modelColor", model.color);
        model_shader_->setUniformValue("isSelected", model.is_selected);
        
        // Render based on mode
        switch (render_mode_) {
            case RenderMode::SOLID:
                glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
                break;
            case RenderMode::WIREFRAME:
                glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
                break;
            case RenderMode::XRAY:
                glEnable(GL_BLEND);
                glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
                model_shader_->setUniformValue("alpha", 0.3f);
                break;
            default:
                break;
        }
        
        // Draw the model
        if (!model.indices.empty()) {
            glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(model.indices.size()), 
                          GL_UNSIGNED_INT, nullptr);
        }
        
        // Reset render state
        if (render_mode_ == RenderMode::XRAY) {
            glDisable(GL_BLEND);
            model_shader_->setUniformValue("alpha", 1.0f);
        }
        
        model.vao.release();
    }
    
    model_shader_->release();
    
    // Reset polygon mode
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
}

void Advanced3DViewport::renderPrintBed() {
    if (!bed_shader_) return;
    
    bed_shader_->bind();
    
    // Set uniforms for bed rendering
    bed_shader_->setUniformValue("view", camera_.getViewMatrix());
    bed_shader_->setUniformValue("projection", camera_.getProjectionMatrix());
    
    QMatrix4x4 bed_transform;
    bed_shader_->setUniformValue("model", bed_transform);
    bed_shader_->setUniformValue("bedColor", print_bed_.color);
    
    // Render bed geometry (simplified as a plane)
    // This would render the actual bed mesh
    
    bed_shader_->release();
}

void Advanced3DViewport::renderGrid() {
    if (!grid_shader_ || !print_bed_.show_grid) return;
    
    grid_shader_->bind();
    
    // Render grid lines on the print bed
    grid_shader_->setUniformValue("view", camera_.getViewMatrix());
    grid_shader_->setUniformValue("projection", camera_.getProjectionMatrix());
    
    // Generate and render grid lines
    // This would create a grid based on print_bed_.grid_spacing
    
    grid_shader_->release();
}

void Advanced3DViewport::renderGizmos() {
    if (manipulator_.getCurrentTool() == ModelManipulator::Tool::SELECT) return;
    
    // Render transformation gizmos
    auto selected = manipulator_.getSelectedModels();
    if (!selected.empty()) {
        QMatrix4x4 view = camera_.getViewMatrix();
        QMatrix4x4 projection = camera_.getProjectionMatrix();
        
        manipulator_.renderGizmo(model_shader_.get(), view, projection);
    }
}

void Advanced3DViewport::loadModel(const QString& filename) {
    // This would implement actual model loading using assimp or similar
    Model3D model;
    model.filename = filename.toStdString();
    
    // For demonstration, create a simple cube
    model.vertices = {
        // Front face
        -1.0f, -1.0f,  1.0f,  0.0f, 0.0f, 1.0f,  0.0f, 0.0f,
         1.0f, -1.0f,  1.0f,  0.0f, 0.0f, 1.0f,  1.0f, 0.0f,
         1.0f,  1.0f,  1.0f,  0.0f, 0.0f, 1.0f,  1.0f, 1.0f,
        -1.0f,  1.0f,  1.0f,  0.0f, 0.0f, 1.0f,  0.0f, 1.0f,
        // Add more vertices for complete cube...
    };
    
    model.indices = {0, 1, 2, 2, 3, 0}; // Simplified
    
    processModel(model);
    models_.push_back(std::move(model));
    
    // Frame the new model
    frameAll();
    
    emit modelLoaded(filename);
    emit sceneChanged();
    update();
}

void Advanced3DViewport::processModel(Model3D& model) {
    calculateModelBounds(model);
    model.triangle_count = static_cast<int>(model.indices.size() / 3);
    
    // Calculate volume (simplified)
    QVector3D size = model.bbox_max - model.bbox_min;
    model.volume = size.x() * size.y() * size.z();
}

void Advanced3DViewport::calculateModelBounds(Model3D& model) {
    if (model.vertices.empty()) return;
    
    // Assume vertex format: position(3) + normal(3) + texcoord(2) = 8 floats per vertex
    const int stride = 8;
    
    model.bbox_min = QVector3D(model.vertices[0], model.vertices[1], model.vertices[2]);
    model.bbox_max = model.bbox_min;
    
    for (size_t i = 0; i < model.vertices.size(); i += stride) {
        QVector3D pos(model.vertices[i], model.vertices[i + 1], model.vertices[i + 2]);
        
        model.bbox_min = QVector3D(
            qMin(model.bbox_min.x(), pos.x()),
            qMin(model.bbox_min.y(), pos.y()),
            qMin(model.bbox_min.z(), pos.z())
        );
        model.bbox_max = QVector3D(
            qMax(model.bbox_max.x(), pos.x()),
            qMax(model.bbox_max.y(), pos.y()),
            qMax(model.bbox_max.z(), pos.z())
        );
    }
}

void Advanced3DViewport::generateModelBuffers(Model3D& model) {
    if (model.vertices.empty()) return;
    
    makeCurrent();
    
    // Generate VAO
    model.vao.create();
    model.vao.bind();
    
    // Generate and fill vertex buffer
    model.vertex_buffer.create();
    model.vertex_buffer.bind();
    model.vertex_buffer.allocate(model.vertices.data(), 
                                static_cast<int>(model.vertices.size() * sizeof(float)));
    
    // Setup vertex attributes
    // Position attribute
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), nullptr);
    glEnableVertexAttribArray(0);
    
    // Normal attribute
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), 
                         reinterpret_cast<void*>(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    
    // Texture coordinate attribute
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), 
                         reinterpret_cast<void*>(6 * sizeof(float)));
    glEnableVertexAttribArray(2);
    
    // Generate and fill index buffer
    if (!model.indices.empty()) {
        model.index_buffer.create();
        model.index_buffer.bind();
        model.index_buffer.allocate(model.indices.data(), 
                                   static_cast<int>(model.indices.size() * sizeof(unsigned int)));
    }
    
    model.vao.release();
    model.vertex_buffer.release();
    if (model.index_buffer.isCreated()) {
        model.index_buffer.release();
    }
    
    model.buffers_initialized = true;
}

void Advanced3DViewport::mousePressEvent(QMouseEvent* event) {
    mouse_pressed_ = true;
    last_mouse_pos_ = event->pos();
    pressed_button_ = event->button();
    
    if (event->button() == Qt::LeftButton) {
        // Handle selection or manipulation
        QVector3D ray_origin = camera_.getPosition();
        QVector3D ray_direction = getRayFromScreen(event->pos());
        
        Model3D* hit_model = manipulator_.raycastModels(ray_origin, ray_direction, models_);
        
        if (hit_model) {
            bool add_to_selection = event->modifiers() & Qt::ControlModifier;
            manipulator_.selectModel(hit_model, add_to_selection);
            emit modelSelected(static_cast<int>(hit_model - models_.data()));
        } else if (!(event->modifiers() & Qt::ControlModifier)) {
            manipulator_.deselectAll();
        }
        
        update();
    }
}

void Advanced3DViewport::mouseMoveEvent(QMouseEvent* event) {
    if (!mouse_pressed_) return;
    
    QPoint delta = event->pos() - last_mouse_pos_;
    last_mouse_pos_ = event->pos();
    
    if (pressed_button_ == Qt::LeftButton && manipulator_.getCurrentTool() == ModelManipulator::Tool::SELECT) {
        // Camera orbit
        camera_.orbitHorizontal(-delta.x() * 0.5f);
        camera_.orbitVertical(delta.y() * 0.5f);
    } else if (pressed_button_ == Qt::MiddleButton) {
        // Camera pan
        camera_.pan(delta.x() * 0.1f, -delta.y() * 0.1f);
    }
    
    update();
}

void Advanced3DViewport::mouseReleaseEvent(QMouseEvent* event) {
    Q_UNUSED(event)
    mouse_pressed_ = false;
}

void Advanced3DViewport::wheelEvent(QWheelEvent* event) {
    float delta = event->angleDelta().y() / 1200.0f; // Normalize scroll
    camera_.zoom(-delta);
    update();
}

void Advanced3DViewport::dragEnterEvent(QDragEnterEvent* event) {
    if (event->mimeData()->hasUrls()) {
        event->acceptProposedAction();
    }
}

void Advanced3DViewport::dropEvent(QDropEvent* event) {
    const QMimeData* mimeData = event->mimeData();
    if (mimeData->hasUrls()) {
        for (const QUrl& url : mimeData->urls()) {
            if (url.isLocalFile()) {
                QString filename = url.toLocalFile();
                QFileInfo fileInfo(filename);
                
                // Check if file extension is supported
                if (fileInfo.suffix().toLower() == "stl" || 
                    fileInfo.suffix().toLower() == "obj" ||
                    fileInfo.suffix().toLower() == "3mf") {
                    loadModel(filename);
                }
            }
        }
        event->acceptProposedAction();
    }
}

void Advanced3DViewport::frameAll() {
    if (models_.empty()) return;
    
    // Calculate combined bounding box
    QVector3D combined_min = models_[0].bbox_min;
    QVector3D combined_max = models_[0].bbox_max;
    
    for (const auto& model : models_) {
        if (!model.is_visible) continue;
        
        combined_min = QVector3D(
            qMin(combined_min.x(), model.bbox_min.x()),
            qMin(combined_min.y(), model.bbox_min.y()),
            qMin(combined_min.z(), model.bbox_min.z())
        );
        combined_max = QVector3D(
            qMax(combined_max.x(), model.bbox_max.x()),
            qMax(combined_max.y(), model.bbox_max.y()),
            qMax(combined_max.z(), model.bbox_max.z())
        );
    }
    
    camera_.frameAll(combined_min, combined_max);
    update();
}

QVector3D Advanced3DViewport::getRayFromScreen(const QPoint& screen_pos) {
    // Convert screen coordinates to normalized device coordinates
    float x = (2.0f * screen_pos.x()) / width() - 1.0f;
    float y = 1.0f - (2.0f * screen_pos.y()) / height();
    
    // Convert to world coordinates
    QMatrix4x4 projection = camera_.getProjectionMatrix();
    QMatrix4x4 view = camera_.getViewMatrix();
    
    QMatrix4x4 inverse_mvp = (projection * view).inverted();
    QVector4D ray_clip(x, y, -1.0f, 1.0f);
    QVector4D ray_eye = inverse_mvp * ray_clip;
    
    return QVector3D(ray_eye.x(), ray_eye.y(), ray_eye.z()).normalized();
}

void Advanced3DViewport::initializeShaders() {
    // Create basic model shader
    QString vertex_source = R"(
        #version 330 core
        layout (location = 0) in vec3 aPos;
        layout (location = 1) in vec3 aNormal;
        layout (location = 2) in vec2 aTexCoord;
        
        uniform mat4 model;
        uniform mat4 view;
        uniform mat4 projection;
        
        out vec3 FragPos;
        out vec3 Normal;
        out vec2 TexCoord;
        
        void main() {
            FragPos = vec3(model * vec4(aPos, 1.0));
            Normal = mat3(transpose(inverse(model))) * aNormal;
            TexCoord = aTexCoord;
            
            gl_Position = projection * view * vec4(FragPos, 1.0);
        }
    )";
    
    QString fragment_source = R"(
        #version 330 core
        out vec4 FragColor;
        
        in vec3 FragPos;
        in vec3 Normal;
        in vec2 TexCoord;
        
        uniform vec3 lightPos;
        uniform vec3 lightColor;
        uniform vec3 modelColor;
        uniform float ambientStrength;
        uniform bool isSelected;
        uniform float alpha;
        
        void main() {
            // Ambient
            vec3 ambient = ambientStrength * lightColor;
            
            // Diffuse
            vec3 norm = normalize(Normal);
            vec3 lightDir = normalize(lightPos - FragPos);
            float diff = max(dot(norm, lightDir), 0.0);
            vec3 diffuse = diff * lightColor;
            
            vec3 result = (ambient + diffuse) * modelColor;
            
            if (isSelected) {
                result = mix(result, vec3(1.0, 0.5, 0.0), 0.3); // Orange highlight
            }
            
            FragColor = vec4(result, alpha);
        }
    )";
    
    model_shader_ = std::make_unique<QOpenGLShaderProgram>();
    model_shader_->addShaderFromSourceCode(QOpenGLShader::Vertex, vertex_source);
    model_shader_->addShaderFromSourceCode(QOpenGLShader::Fragment, fragment_source);
    model_shader_->link();
    
    // Create similar shaders for bed and grid
    // For brevity, using the same shader
    bed_shader_ = std::make_unique<QOpenGLShaderProgram>();
    bed_shader_->addShaderFromSourceCode(QOpenGLShader::Vertex, vertex_source);
    bed_shader_->addShaderFromSourceCode(QOpenGLShader::Fragment, fragment_source);
    bed_shader_->link();
    
    grid_shader_ = std::make_unique<QOpenGLShaderProgram>();
    grid_shader_->addShaderFromSourceCode(QOpenGLShader::Vertex, vertex_source);
    grid_shader_->addShaderFromSourceCode(QOpenGLShader::Fragment, fragment_source);
    grid_shader_->link();
}

void Advanced3DViewport::updateAnimation() {
    // Update any ongoing animations
    update(); // Trigger repaint
}

void Advanced3DViewport::setViewMode(ViewportCamera::ViewMode mode) {
    camera_.setViewMode(mode);
    update();
}

void Advanced3DViewport::setManipulationTool(ModelManipulator::Tool tool) {
    manipulator_.setTool(tool);
    update();
}

} // namespace gui
} // namespace mako

#include "advanced_3d_viewport.moc"