#include "layer_preview.h"
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QSlider>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtGui/QPainter>
#include <QtGui/QMouseEvent>
#include <QtGui/QWheelEvent>
#include <QtCore/QTimer>
#include <QtCore/QTextStream>
#include <QtCore/QRegularExpression>
#include <QtCore/QDir>

namespace mako {
namespace gui {

LayerPreview::LayerPreview(QWidget* parent)
    : QWidget(parent)
    , current_layer_(0)
    , total_layers_(0)
    , zoom_factor_(1.0f)
    , view_offset_(0, 0)
    , dragging_(false)
    , playing_(false)
    , animation_speed_(500)
    , color_mode_(ByType)
    , show_travels_(false)
    , show_retractions_(true)
{
    setupUI();
    connectSignals();
    
    // Initialize colors
    perimeter_color_ = QColor(255, 0, 0);      // Red
    infill_color_ = QColor(0, 255, 0);         // Green
    support_color_ = QColor(0, 0, 255);        // Blue
    travel_color_ = QColor(128, 128, 128);     // Gray
    background_color_ = QColor(240, 240, 240); // Light gray
    
    // Setup animation timer
    animation_timer_ = new QTimer(this);
    connect(animation_timer_, &QTimer::timeout, [this]() {
        if (current_layer_ < total_layers_ - 1) {
            setCurrentLayer(current_layer_ + 1);
        } else {
            stopAnimation();
        }
    });
}

void LayerPreview::setupUI() {
    auto* main_layout = new QVBoxLayout(this);
    main_layout->setContentsMargins(0, 0, 0, 0);
    
    // Main viewer area
    viewer_widget_ = new QWidget();
    viewer_widget_->setMinimumSize(400, 300);
    viewer_widget_->setStyleSheet("border: 1px solid #ccc; background-color: #f0f0f0;");
    main_layout->addWidget(viewer_widget_, 1);
    
    setupControls();
    main_layout->addWidget(controls_widget_);
}

void LayerPreview::setupControls() {
    controls_widget_ = new QWidget();
    auto* controls_layout = new QVBoxLayout(controls_widget_);
    
    // Layer selection
    auto* layer_layout = new QHBoxLayout();
    layer_layout->addWidget(new QLabel("Layer:"));
    
    layer_slider_ = new QSlider(Qt::Horizontal);
    layer_slider_->setMinimum(0);
    layer_slider_->setMaximum(0);
    layer_layout->addWidget(layer_slider_, 1);
    
    layer_label_ = new QLabel("0 / 0");
    layer_label_->setMinimumWidth(60);
    layer_layout->addWidget(layer_label_);
    
    controls_layout->addLayout(layer_layout);
    
    // Layer info
    layer_info_ = new QLabel("No model loaded");
    layer_info_->setStyleSheet("font-size: 11px; color: #666;");
    controls_layout->addWidget(layer_info_);
    
    // Animation controls
    auto* anim_layout = new QHBoxLayout();
    
    play_pause_btn_ = new QPushButton("▶");
    play_pause_btn_->setFixedSize(30, 30);
    play_pause_btn_->setToolTip("Play/Pause animation");
    anim_layout->addWidget(play_pause_btn_);
    
    reset_btn_ = new QPushButton("⏹");
    reset_btn_->setFixedSize(30, 30);
    reset_btn_->setToolTip("Reset to layer 0");
    anim_layout->addWidget(reset_btn_);
    
    anim_layout->addWidget(new QLabel("Speed:"));
    speed_slider_ = new QSlider(Qt::Horizontal);
    speed_slider_->setRange(100, 2000);
    speed_slider_->setValue(500);
    anim_layout->addWidget(speed_slider_);
    
    speed_label_ = new QLabel("0.5x");
    speed_label_->setMinimumWidth(40);
    anim_layout->addWidget(speed_label_);
    
    anim_layout->addStretch();
    
    color_mode_btn_ = new QPushButton("Color: Type");
    color_mode_btn_->setToolTip("Toggle color mode");
    anim_layout->addWidget(color_mode_btn_);
    
    controls_layout->addLayout(anim_layout);
}

void LayerPreview::connectSignals() {
    connect(layer_slider_, &QSlider::valueChanged, this, &LayerPreview::onLayerChanged);
    connect(play_pause_btn_, &QPushButton::clicked, this, &LayerPreview::onPlayPause);
    connect(reset_btn_, &QPushButton::clicked, [this]() { setCurrentLayer(0); });
    connect(speed_slider_, &QSlider::valueChanged, this, &LayerPreview::onSpeedChanged);
    connect(color_mode_btn_, &QPushButton::clicked, this, &LayerPreview::toggleColorMode);
}

void LayerPreview::loadGCode(const QString& file_path) {
    gcode_file_ = file_path;
    layers_.clear();
    
    if (file_path.isEmpty() || !QFile::exists(file_path)) {
        layer_info_->setText("G-code file not found");
        return;
    }
    
    parseGCodeFile();
    
    total_layers_ = layers_.size();
    layer_slider_->setMaximum(total_layers_ - 1);
    setCurrentLayer(0);
    
    if (total_layers_ > 0) {
        layer_info_->setText(QString("Loaded %1 layers from G-code").arg(total_layers_));
    } else {
        layer_info_->setText("No layers found in G-code");
    }
    
    updateView();
}

void LayerPreview::parseGCodeFile() {
    QFile file(gcode_file_);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return;
    }
    
    QTextStream stream(&file);
    LayerData current_layer;
    LayerPath current_path;
    QPointF current_pos(0, 0);
    float current_z = 0;
    int layer_count = 0;
    bool in_layer = false;
    
    // Simple G-code parser - this is a basic implementation
    while (!stream.atEnd()) {
        QString line = stream.readLine().trimmed();
        
        // Skip comments and empty lines
        if (line.isEmpty() || line.startsWith(';')) {
            // Check for layer change comments
            if (line.contains("LAYER:", Qt::CaseInsensitive) || 
                line.contains("layer", Qt::CaseInsensitive)) {
                
                // Save previous layer if it has paths
                if (in_layer && !current_layer.paths.empty()) {
                    layers_.push_back(current_layer);
                }
                
                // Start new layer
                current_layer = LayerData();
                current_layer.layer_number = layer_count++;
                current_layer.z_height = current_z;
                current_layer.info_text = line;
                in_layer = true;
            }
            continue;
        }
        
        // Parse G-code commands
        QStringList parts = line.split(' ', Qt::SkipEmptyParts);
        if (parts.isEmpty()) continue;
        
        QString command = parts[0].toUpper();
        
        if (command == "G1" || command == "G0") {
            // Movement command
            QPointF new_pos = current_pos;
            float new_z = current_z;
            bool has_e = false;
            
            for (int i = 1; i < parts.size(); ++i) {
                const QString& part = parts[i];
                if (part.startsWith('X')) {
                    new_pos.setX(part.mid(1).toFloat());
                } else if (part.startsWith('Y')) {
                    new_pos.setY(part.mid(1).toFloat());
                } else if (part.startsWith('Z')) {
                    new_z = part.mid(1).toFloat();
                } else if (part.startsWith('E')) {
                    has_e = true;
                }
            }
            
            // If Z changed, we might be starting a new layer
            if (new_z != current_z) {
                current_z = new_z;
                if (in_layer && !current_layer.paths.empty()) {
                    layers_.push_back(current_layer);
                    current_layer = LayerData();
                    current_layer.layer_number = layer_count++;
                    current_layer.z_height = current_z;
                }
            }
            
            if (in_layer) {
                // Create path segment
                LayerPath path;
                if (has_e && command == "G1") {
                    // Extrusion move - determine type based on context
                    path.type = LayerPath::Perimeter; // Default to perimeter
                    path.color = perimeter_color_;
                } else {
                    // Travel move
                    path.type = LayerPath::Travel;
                    path.color = travel_color_;
                }
                
                path.points.push_back(current_pos);
                path.points.push_back(new_pos);
                path.width = 0.4f; // Default line width
                
                current_layer.paths.push_back(path);
                
                // Update layer bounds
                if (current_layer.bounds.isEmpty()) {
                    current_layer.bounds = QRectF(new_pos, QSizeF(0, 0));
                } else {
                    current_layer.bounds = current_layer.bounds.united(QRectF(new_pos, QSizeF(0, 0)));
                }
            }
            
            current_pos = new_pos;
        }
    }
    
    // Add final layer if it has paths
    if (in_layer && !current_layer.paths.empty()) {
        layers_.push_back(current_layer);
    }
}

void LayerPreview::setLayerCount(int count) {
    total_layers_ = count;
    layer_slider_->setMaximum(count - 1);
    updateView();
}

void LayerPreview::setCurrentLayer(int layer) {
    if (layer < 0 || layer >= total_layers_) return;
    
    current_layer_ = layer;
    layer_slider_->setValue(layer);
    layer_label_->setText(QString("%1 / %2").arg(layer + 1).arg(total_layers_));
    
    if (layer < layers_.size()) {
        const LayerData& layer_data = layers_[layer];
        layer_info_->setText(QString("Layer %1 - Z: %2mm - %3 paths")
            .arg(layer_data.layer_number)
            .arg(layer_data.z_height, 0, 'f', 2)
            .arg(layer_data.paths.size()));
    }
    
    updateView();
    emit layerChanged(layer);
}

void LayerPreview::onLayerChanged(int layer) {
    setCurrentLayer(layer);
}

void LayerPreview::onPlayPause() {
    if (playing_) {
        stopAnimation();
    } else {
        startAnimation();
    }
}

void LayerPreview::onSpeedChanged(int speed) {
    animation_speed_ = speed;
    speed_label_->setText(QString("%1x").arg(speed / 1000.0, 0, 'f', 1));
    if (playing_) {
        animation_timer_->setInterval(2000 - speed);
    }
}

void LayerPreview::startAnimation() {
    playing_ = true;
    play_pause_btn_->setText("⏸");
    animation_timer_->setInterval(2000 - animation_speed_);
    animation_timer_->start();
    emit animationStateChanged(true);
}

void LayerPreview::stopAnimation() {
    playing_ = false;
    play_pause_btn_->setText("▶");
    animation_timer_->stop();
    emit animationStateChanged(false);
}

void LayerPreview::toggleColorMode() {
    switch (color_mode_) {
        case ByType:
            color_mode_ = BySpeed;
            color_mode_btn_->setText("Color: Speed");
            break;
        case BySpeed:
            color_mode_ = ByTemperature;
            color_mode_btn_->setText("Color: Temp");
            break;
        case ByTemperature:
            color_mode_ = ByType;
            color_mode_btn_->setText("Color: Type");
            break;
    }
    updateView();
}

void LayerPreview::resetView() {
    zoom_factor_ = 1.0f;
    view_offset_ = QPointF(0, 0);
    updateView();
}

void LayerPreview::updateView() {
    viewer_widget_->update();
}

void LayerPreview::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    
    // Fill background
    painter.fillRect(viewer_widget_->geometry(), background_color_);
    
    // Draw current layer if available
    if (current_layer_ < layers_.size()) {
        painter.save();
        
        // Set up transformation
        QRect view_rect = viewer_widget_->geometry();
        painter.setClipRect(view_rect);
        painter.translate(view_rect.center());
        painter.translate(view_offset_);
        painter.scale(zoom_factor_, zoom_factor_);
        
        drawLayer(painter, current_layer_);
        
        painter.restore();
    }
}

void LayerPreview::drawLayer(QPainter& painter, int layer_num) {
    if (layer_num >= layers_.size()) return;
    
    const LayerData& layer = layers_[layer_num];
    
    for (const LayerPath& path : layer.paths) {
        // Skip travel moves if not shown
        if (path.type == LayerPath::Travel && !show_travels_) {
            continue;
        }
        
        // Set pen based on path type and color mode
        QPen pen;
        switch (color_mode_) {
            case ByType:
                pen.setColor(path.color);
                break;
            case BySpeed:
                // Color by speed (placeholder)
                pen.setColor(QColor::fromHsv((int)(path.width * 100) % 360, 255, 255));
                break;
            case ByTemperature:
                // Color by temperature (placeholder)
                pen.setColor(QColor::fromHsv(0, 200, 255));
                break;
        }
        
        pen.setWidthF(path.width * zoom_factor_);
        pen.setCapStyle(Qt::RoundCap);
        painter.setPen(pen);
        
        // Draw path
        if (path.points.size() >= 2) {
            for (size_t i = 1; i < path.points.size(); ++i) {
                painter.drawLine(path.points[i-1], path.points[i]);
            }
        }
    }
}

void LayerPreview::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        last_mouse_pos_ = event->pos();
        dragging_ = true;
    }
}

void LayerPreview::mouseMoveEvent(QMouseEvent* event) {
    if (dragging_) {
        QPoint delta = event->pos() - last_mouse_pos_;
        view_offset_ += QPointF(delta.x(), delta.y());
        last_mouse_pos_ = event->pos();
        updateView();
    }
}

void LayerPreview::wheelEvent(QWheelEvent* event) {
    float delta = event->angleDelta().y() / 120.0f;
    zoom_factor_ *= (1.0f + delta * 0.1f);
    zoom_factor_ = qBound(0.1f, zoom_factor_, 10.0f);
    updateView();
}

void LayerPreview::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    updateView();
}

// LayerPreviewGL implementation (basic stub)
LayerPreviewGL::LayerPreviewGL(QWidget* parent)
    : QOpenGLWidget(parent)
    , zoom_(1.0f)
    , pan_offset_(0, 0)
    , current_layer_(0)
{
    setStyleSheet("border: 1px solid #ccc;");
}

void LayerPreviewGL::loadGCode(const QString& file_path) {
    Q_UNUSED(file_path);
    // Implementation would load and parse G-code for OpenGL rendering
}

void LayerPreviewGL::setCurrentLayer(int layer) {
    current_layer_ = layer;
    update();
}

void LayerPreviewGL::initializeGL() {
    initializeOpenGLFunctions();
    glClearColor(0.95f, 0.95f, 0.95f, 1.0f);
    glEnable(GL_DEPTH_TEST);
}

void LayerPreviewGL::resizeGL(int w, int h) {
    glViewport(0, 0, w, h);
}

void LayerPreviewGL::paintGL() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    // Placeholder: draw simple layer preview
    glColor3f(0.2f, 0.6f, 0.9f);
    glBegin(GL_LINES);
    glVertex2f(-0.5f, -0.5f);
    glVertex2f(0.5f, 0.5f);
    glEnd();
}

void LayerPreviewGL::mousePressEvent(QMouseEvent* event) {
    last_mouse_ = event->pos();
}

void LayerPreviewGL::mouseMoveEvent(QMouseEvent* event) {
    QPoint delta = event->pos() - last_mouse_;
    pan_offset_ += QVector2D(delta.x() / 100.0f, -delta.y() / 100.0f);
    last_mouse_ = event->pos();
    update();
}

void LayerPreviewGL::wheelEvent(QWheelEvent* event) {
    float delta = event->angleDelta().y() / 120.0f;
    zoom_ *= (1.0f + delta * 0.1f);
    zoom_ = qBound(0.1f, zoom_, 10.0f);
    update();
}

void LayerPreviewGL::setupBuffers() {
    // OpenGL buffer setup would go here
}

void LayerPreviewGL::updateBuffers() {
    // Buffer updates would go here
}

void LayerPreviewGL::renderLayer(int layer_num) {
    Q_UNUSED(layer_num);
    // Layer rendering would go here
}

} // namespace gui
} // namespace mako

#include "layer_preview.moc"