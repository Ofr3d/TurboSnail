#pragma once

#include <QtOpenGLWidgets/QOpenGLWidget>
#include <QtOpenGL/QOpenGLFunctions>
#include <QtOpenGL/QOpenGLShaderProgram>
#include <QtOpenGL/QOpenGLBuffer>
#include <QtOpenGL/QOpenGLVertexArrayObject>
#include <QtOpenGL/QOpenGLTexture>
#include <QtGui/QMatrix4x4>
#include <QtGui/QVector3D>
#include <QtGui/QQuaternion>
#include <QtGui/QMouseEvent>
#include <QtGui/QWheelEvent>
#include <QtCore/QTimer>
#include <memory>
#include <vector>

namespace mako {
namespace gui {

/**
 * @brief 3D model representation for viewport
 */
struct Model3D {
    std::vector<float> vertices;        // Vertex data (position, normal, texcoord)
    std::vector<unsigned int> indices;  // Triangle indices
    QMatrix4x4 transform;              // Model transformation matrix
    QVector3D position{0, 0, 0};       // Model position
    QVector3D rotation{0, 0, 0};       // Model rotation (Euler angles)
    QVector3D scale{1, 1, 1};          // Model scale
    QVector3D color{0.7f, 0.7f, 0.8f}; // Model color
    
    // Bounding box
    QVector3D bbox_min;
    QVector3D bbox_max;
    
    // Metadata
    std::string filename;
    int triangle_count = 0;
    float volume = 0.0f;               // mm³
    bool is_selected = false;
    bool is_visible = true;
    bool needs_support = false;
    
    // Rendering state
    QOpenGLBuffer vertex_buffer;
    QOpenGLBuffer index_buffer;
    QOpenGLVertexArrayObject vao;
    bool buffers_initialized = false;
};

/**
 * @brief Print bed representation
 */
struct PrintBed {
    QVector3D size{200, 200, 200};     // Bed dimensions (width, depth, height)
    QVector3D color{0.2f, 0.2f, 0.2f}; // Bed color
    bool show_grid = true;
    bool show_origin = true;
    float grid_spacing = 10.0f;        // mm
    
    // Bed texture/material
    enum class BedType {
        GLASS,
        PEI,
        BUILDTAK,
        MAGNETIC
    } bed_type = BedType::GLASS;
    
    // Rendering
    QOpenGLBuffer vertex_buffer;
    QOpenGLBuffer index_buffer;
    QOpenGLVertexArrayObject vao;
    bool buffers_initialized = false;
};

/**
 * @brief Camera control system for 3D viewport
 */
class ViewportCamera {
public:
    enum class ProjectionType {
        PERSPECTIVE,
        ORTHOGRAPHIC
    };
    
    enum class ViewMode {
        FREE,           // Free camera movement
        ORBIT,          // Orbit around target
        FPS,            // First-person shooter style
        TOP,            // Top-down view
        FRONT,          // Front view
        RIGHT,          // Right side view
        ISOMETRIC       // Isometric view
    };

private:
    QVector3D position_{0, 0, 100};
    QVector3D target_{0, 0, 0};
    QVector3D up_{0, 1, 0};
    
    float fov_ = 45.0f;                // Field of view
    float aspect_ratio_ = 1.0f;
    float near_plane_ = 0.1f;
    float far_plane_ = 1000.0f;
    
    ProjectionType projection_type_ = ProjectionType::PERSPECTIVE;
    ViewMode view_mode_ = ViewMode::ORBIT;
    
    // Orbit controls
    float orbit_distance_ = 100.0f;
    float orbit_angle_h_ = 0.0f;       // Horizontal angle
    float orbit_angle_v_ = 30.0f;      // Vertical angle
    
    // Movement speeds
    float zoom_speed_ = 5.0f;
    float rotate_speed_ = 1.0f;
    float pan_speed_ = 1.0f;

public:
    ViewportCamera();
    
    // Matrix calculations
    QMatrix4x4 getViewMatrix() const;
    QMatrix4x4 getProjectionMatrix() const;
    
    // Camera movement
    void setPosition(const QVector3D& position);
    void setTarget(const QVector3D& target);
    void lookAt(const QVector3D& eye, const QVector3D& center, const QVector3D& up);
    
    // Orbit controls
    void orbitHorizontal(float angle);
    void orbitVertical(float angle);
    void zoom(float delta);
    void pan(float dx, float dy);
    
    // View presets
    void setViewMode(ViewMode mode);
    void frameAll(const QVector3D& bbox_min, const QVector3D& bbox_max);
    void frameSelected(const std::vector<Model3D*>& models);
    
    // Properties
    void setAspectRatio(float aspect) { aspect_ratio_ = aspect; }
    void setProjectionType(ProjectionType type) { projection_type_ = type; }
    void setFOV(float fov) { fov_ = fov; }
    
    QVector3D getPosition() const { return position_; }
    QVector3D getTarget() const { return target_; }
    ViewMode getViewMode() const { return view_mode_; }
    
private:
    void updatePosition();
};

/**
 * @brief Model manipulation and transformation tools
 */
class ModelManipulator {
public:
    enum class Tool {
        SELECT,         // Selection tool
        MOVE,           // Translation gizmo
        ROTATE,         // Rotation gizmo  
        SCALE,          // Scale gizmo
        SUPPORT_PAINT,  // Support painting
        SEAM_PAINT      // Seam positioning paint
    };
    
    enum class TransformSpace {
        WORLD,          // World coordinate space
        LOCAL,          // Object local space
        SCREEN          // Screen space
    };

private:
    Tool current_tool_ = Tool::SELECT;
    TransformSpace transform_space_ = TransformSpace::WORLD;
    
    // Gizmo rendering
    QOpenGLBuffer gizmo_vertex_buffer_;
    QOpenGLVertexArrayObject gizmo_vao_;
    bool show_gizmo_ = false;
    QVector3D gizmo_position_;
    
    // Selection
    std::vector<Model3D*> selected_models_;
    QVector3D selection_bbox_min_;
    QVector3D selection_bbox_max_;
    
    // Transform state
    bool is_transforming_ = false;
    QMatrix4x4 transform_start_matrix_;
    QVector3D transform_start_position_;

public:
    ModelManipulator();
    
    // Tool management
    void setTool(Tool tool);
    Tool getCurrentTool() const { return current_tool_; }
    
    // Selection
    void selectModel(Model3D* model, bool add_to_selection = false);
    void deselectAll();
    const std::vector<Model3D*>& getSelectedModels() const { return selected_models_; }
    bool isModelSelected(const Model3D* model) const;
    
    // Transformations
    void translateSelection(const QVector3D& delta);
    void rotateSelection(const QVector3D& axis, float angle);
    void scaleSelection(const QVector3D& scale_factors);
    
    // Gizmo
    void updateGizmoPosition();
    void renderGizmo(QOpenGLShaderProgram* shader, const QMatrix4x4& view_matrix, 
                    const QMatrix4x4& projection_matrix);
    
    // Ray casting for selection
    Model3D* raycastModels(const QVector3D& ray_origin, const QVector3D& ray_direction,
                          const std::vector<Model3D>& models);
    
    // Bounding box calculations
    void calculateSelectionBounds();
    QVector3D getSelectionCenter() const;
    
    // Smart placement
    void autoArrangeModels(std::vector<Model3D>& models, const PrintBed& bed);
    void centerModelsOnBed(std::vector<Model3D>& models, const PrintBed& bed);
    void dropModelsTobed(std::vector<Model3D>& models);

private:
    void initializeGizmo();
    bool rayIntersectsTriangle(const QVector3D& ray_origin, const QVector3D& ray_direction,
                             const QVector3D& v0, const QVector3D& v1, const QVector3D& v2,
                             float& t);
};

/**
 * @brief Advanced 3D viewport with professional features
 */
class Advanced3DViewport : public QOpenGLWidget, protected QOpenGLFunctions {
    Q_OBJECT

private:
    // Models and scene
    std::vector<Model3D> models_;
    PrintBed print_bed_;
    
    // Camera and manipulation
    ViewportCamera camera_;
    ModelManipulator manipulator_;
    
    // Rendering
    std::unique_ptr<QOpenGLShaderProgram> model_shader_;
    std::unique_ptr<QOpenGLShaderProgram> bed_shader_;
    std::unique_ptr<QOpenGLShaderProgram> grid_shader_;
    
    // Lighting
    QVector3D light_position_{100, 100, 100};
    QVector3D light_color_{1.0f, 1.0f, 1.0f};
    float ambient_strength_ = 0.3f;
    
    // Rendering settings
    enum class RenderMode {
        SOLID,
        WIREFRAME,
        XRAY,
        LAYER_PREVIEW
    } render_mode_ = RenderMode::SOLID;
    
    bool show_bed_ = true;
    bool show_supports_ = false;
    bool show_layer_preview_ = false;
    int current_layer_ = 0;
    int total_layers_ = 0;
    
    // Interaction state
    bool mouse_pressed_ = false;
    QPoint last_mouse_pos_;
    Qt::MouseButton pressed_button_;
    
    // Animation and effects
    QTimer* update_timer_;
    float animation_time_ = 0.0f;
    
    // Performance optimization
    bool use_instancing_ = true;
    bool use_frustum_culling_ = true;
    int frame_rate_limit_ = 60;

public:
    explicit Advanced3DViewport(QWidget* parent = nullptr);
    ~Advanced3DViewport();
    
    // Model management
    void loadModel(const QString& filename);
    void addModel(const Model3D& model);
    void removeModel(int index);
    void clearModels();
    
    // Scene properties
    void setBedSize(const QVector3D& size);
    void setBedType(PrintBed::BedType type);
    void setRenderMode(RenderMode mode);
    void setShowBed(bool show);
    void setShowSupports(bool show);
    
    // Layer preview
    void setLayerPreview(bool enabled);
    void setCurrentLayer(int layer);
    void setTotalLayers(int layers);
    
    // Camera controls
    void setViewMode(ViewportCamera::ViewMode mode);
    void frameAll();
    void frameSelected();
    void resetView();
    
    // Model manipulation
    void setManipulationTool(ModelManipulator::Tool tool);
    void selectAll();
    void deselectAll();
    void duplicateSelected();
    void deleteSelected();
    
    // Export/Import
    void exportScene(const QString& filename);
    void exportScreenshot(const QString& filename, int width = 1920, int height = 1080);

signals:
    void modelLoaded(const QString& filename);
    void modelSelected(int model_index);
    void sceneChanged();
    void layerChanged(int current_layer);

protected:
    // OpenGL functions
    void initializeGL() override;
    void resizeGL(int w, int h) override;
    void paintGL() override;
    
    // Mouse interaction
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    
    // Keyboard interaction
    void keyPressEvent(QKeyEvent* event) override;
    
    // Drag and drop
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;

private slots:
    void updateAnimation();

private:
    // Rendering methods
    void renderModels();
    void renderPrintBed();
    void renderGrid();
    void renderLights();
    void renderGizmos();
    void renderUI();
    
    // Shader management
    void initializeShaders();
    QOpenGLShaderProgram* createShader(const QString& vertex_source, const QString& fragment_source);
    
    // Model processing
    void processModel(Model3D& model);
    void calculateModelBounds(Model3D& model);
    void generateModelBuffers(Model3D& model);
    
    // Utility methods
    QVector3D screenToWorld(const QPoint& screen_pos, float depth = 0.0f);
    QPoint worldToScreen(const QVector3D& world_pos);
    QVector3D getRayFromScreen(const QPoint& screen_pos);
    
    // Performance optimization
    void frustumCull();
    void updateLevelOfDetail();
    void optimizeDrawCalls();
    
    // Visual effects
    void renderShadows();
    void renderReflections();
    void renderAmbientOcclusion();
    
    // Debug rendering
    void renderDebugInfo();
    void renderBoundingBoxes();
    void renderNormals();
};

/**
 * @brief Layer preview and slicing visualization
 */
class LayerPreviewWidget : public QWidget {
    Q_OBJECT

private:
    Advanced3DViewport* viewport_;
    
    // UI components
    QSlider* layer_slider_;
    QLabel* layer_label_;
    QPushButton* play_button_;
    QPushButton* first_layer_button_;
    QPushButton* last_layer_button_;
    
    // Animation
    QTimer* animation_timer_;
    bool is_playing_ = false;
    int animation_speed_ = 100; // ms per layer
    
    // Layer data
    int current_layer_ = 0;
    int total_layers_ = 0;
    std::vector<std::string> layer_descriptions_;

public:
    explicit LayerPreviewWidget(Advanced3DViewport* viewport, QWidget* parent = nullptr);
    
    void setLayerData(int total_layers, const std::vector<std::string>& descriptions);
    void setCurrentLayer(int layer);

signals:
    void layerChanged(int layer);

private slots:
    void onLayerSliderChanged(int layer);
    void onPlayClicked();
    void onFirstLayerClicked();
    void onLastLayerClicked();
    void animateNextLayer();

private:
    void updateUI();
};

} // namespace gui
} // namespace mako