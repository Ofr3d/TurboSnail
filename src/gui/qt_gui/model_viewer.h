#pragma once

#include <QtOpenGL/QOpenGLWidget>
#include <QtCore/QString>

namespace mako {
namespace gui {

class ModelViewer : public QOpenGLWidget {
    Q_OBJECT

public:
    explicit ModelViewer(QWidget* parent = nullptr);
    
public slots:
    void loadModel(const QString& file_path);
    void resetView();
    void toggleWireframe();
    
protected:
    void initializeGL() override;
    void resizeGL(int w, int h) override;
    void paintGL() override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;

private:
    QString model_file_;
    bool wireframe_mode_;
    float rotation_x_, rotation_y_;
    float zoom_;
    QPoint last_mouse_pos_;
};

} // namespace gui
} // namespace mako