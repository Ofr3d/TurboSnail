#pragma once

#include <QtOpenGL/QOpenGLWidget>
#include <QtCore/QString>
#include <QtCore/QTimer>
#include <QtWidgets/QSlider>
#include <QtWidgets/QLabel>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QPushButton>
#include <vector>

namespace mako {
namespace gui {

class LayerPreview : public QWidget {
    Q_OBJECT

public:
    explicit LayerPreview(QWidget* parent = nullptr);
    
    void loadGCode(const QString& file_path);
    void setLayerCount(int count);
    void setCurrentLayer(int layer);
    void startAnimation();
    void stopAnimation();
    void resetView();
    
public slots:
    void onLayerChanged(int layer);
    void onPlayPause();
    void onSpeedChanged(int speed);
    void toggleColorMode();
    
signals:
    void layerChanged(int layer);
    void animationStateChanged(bool playing);
    
protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    
private:
    void setupUI();
    void setupControls();
    void connectSignals();
    void updateView();
    void drawLayer(QPainter& painter, int layer_num);
    void drawToolpath(QPainter& painter, int layer_num);
    void drawInfill(QPainter& painter, int layer_num);
    void drawPerimeters(QPainter& painter, int layer_num);
    void parseGCodeFile();
    
    // UI Components
    QWidget* viewer_widget_;
    QWidget* controls_widget_;
    QSlider* layer_slider_;
    QLabel* layer_label_;
    QLabel* layer_info_;
    QPushButton* play_pause_btn_;
    QPushButton* reset_btn_;
    QSlider* speed_slider_;
    QLabel* speed_label_;
    QPushButton* color_mode_btn_;
    
    // Layer data
    struct LayerPath {
        enum Type { Perimeter, Infill, Support, Travel };
        Type type;
        std::vector<QPointF> points;
        QColor color;
        float width;
    };
    
    struct LayerData {
        int layer_number;
        float z_height;
        std::vector<LayerPath> paths;
        QRectF bounds;
        QString info_text;
    };
    
    std::vector<LayerData> layers_;
    QString gcode_file_;
    
    // View state
    int current_layer_;
    int total_layers_;
    float zoom_factor_;
    QPointF view_offset_;
    QPoint last_mouse_pos_;
    bool dragging_;
    
    // Animation
    QTimer* animation_timer_;
    bool playing_;
    int animation_speed_;
    
    // Display options
    enum ColorMode { ByType, BySpeed, ByTemperature };
    ColorMode color_mode_;
    bool show_travels_;
    bool show_retractions_;
    
    // Colors for different path types
    QColor perimeter_color_;
    QColor infill_color_;
    QColor support_color_;
    QColor travel_color_;
    QColor background_color_;
};

// Specialized OpenGL layer preview for advanced visualization
class LayerPreviewGL : public QOpenGLWidget {
    Q_OBJECT
    
public:
    explicit LayerPreviewGL(QWidget* parent = nullptr);
    
    void loadGCode(const QString& file_path);
    void setCurrentLayer(int layer);
    
protected:
    void initializeGL() override;
    void resizeGL(int w, int h) override;
    void paintGL() override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    
private:
    void setupBuffers();
    void updateBuffers();
    void renderLayer(int layer_num);
    
    // OpenGL rendering data
    std::vector<float> vertex_data_;
    std::vector<float> color_data_;
    unsigned int vbo_vertices_;
    unsigned int vbo_colors_;
    unsigned int vao_;
    
    // View parameters
    float zoom_;
    QVector2D pan_offset_;
    QPoint last_mouse_;
    int current_layer_;
};

} // namespace gui
} // namespace mako