#include "model_viewer.h"
#include <QtOpenGL/QOpenGLFunctions>
#include <QtGui/QMouseEvent>
#include <QtGui/QWheelEvent>

namespace mako {
namespace gui {

ModelViewer::ModelViewer(QWidget* parent)
    : QOpenGLWidget(parent)
    , wireframe_mode_(false)
    , rotation_x_(0.0f)
    , rotation_y_(0.0f)
    , zoom_(1.0f)
{
    setStyleSheet("border: 1px solid #ccc; background-color: #f5f5f5;");
}

void ModelViewer::loadModel(const QString& file_path) {
    model_file_ = file_path;
    update(); // Trigger repaint
}

void ModelViewer::resetView() {
    rotation_x_ = 0.0f;
    rotation_y_ = 0.0f;
    zoom_ = 1.0f;
    update();
}

void ModelViewer::toggleWireframe() {
    wireframe_mode_ = !wireframe_mode_;
    update();
}

void ModelViewer::initializeGL() {
    initializeOpenGLFunctions();
    glClearColor(0.95f, 0.95f, 0.95f, 1.0f);
    glEnable(GL_DEPTH_TEST);
}

void ModelViewer::resizeGL(int w, int h) {
    glViewport(0, 0, w, h);
}

void ModelViewer::paintGL() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    // Simple 3D visualization placeholder
    if (!model_file_.isEmpty()) {
        // Draw a simple cube to represent the 3D model
        glLoadIdentity();
        glTranslatef(0.0f, 0.0f, -5.0f);
        glRotatef(rotation_x_, 1.0f, 0.0f, 0.0f);
        glRotatef(rotation_y_, 0.0f, 1.0f, 0.0f);
        glScalef(zoom_, zoom_, zoom_);
        
        if (wireframe_mode_) {
            glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        } else {
            glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        }
        
        glColor3f(0.2f, 0.6f, 0.9f); // Blue color
        
        // Draw a simple cube representing the 3D model
        glBegin(GL_QUADS);
        // Front face
        glVertex3f(-1.0f, -1.0f,  1.0f);
        glVertex3f( 1.0f, -1.0f,  1.0f);
        glVertex3f( 1.0f,  1.0f,  1.0f);
        glVertex3f(-1.0f,  1.0f,  1.0f);
        // Back face
        glVertex3f(-1.0f, -1.0f, -1.0f);
        glVertex3f(-1.0f,  1.0f, -1.0f);
        glVertex3f( 1.0f,  1.0f, -1.0f);
        glVertex3f( 1.0f, -1.0f, -1.0f);
        // Other faces...
        glEnd();
    } else {
        // Show "No model loaded" message
        glColor3f(0.7f, 0.7f, 0.7f);
        // Text rendering would need additional setup
    }
}

void ModelViewer::mousePressEvent(QMouseEvent* event) {
    last_mouse_pos_ = event->pos();
}

void ModelViewer::mouseMoveEvent(QMouseEvent* event) {
    int dx = event->x() - last_mouse_pos_.x();
    int dy = event->y() - last_mouse_pos_.y();
    
    if (event->buttons() & Qt::LeftButton) {
        rotation_x_ += dy * 0.5f;
        rotation_y_ += dx * 0.5f;
        update();
    }
    
    last_mouse_pos_ = event->pos();
}

void ModelViewer::wheelEvent(QWheelEvent* event) {
    float delta = event->angleDelta().y() / 120.0f;
    zoom_ *= (1.0f + delta * 0.1f);
    zoom_ = qBound(0.1f, zoom_, 10.0f);
    update();
}

} // namespace gui
} // namespace mako

#include "model_viewer.moc"