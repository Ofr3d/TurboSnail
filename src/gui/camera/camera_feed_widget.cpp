#include "camera_feed_widget.hpp"
#include <QtWidgets/QApplication>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QFileDialog>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QFormLayout>
#include <QtGui/QPixmap>
#include <QtGui/QImage>
#include <QtCore/QDir>
#include <QtCore/QDateTime>
#include <QtCore/QStandardPaths>
#include <QtNetwork/QNetworkRequest>

namespace mako {
namespace gui {

CameraFeedWidget::CameraFeedWidget(const QString& printer_name, 
                                 const QString& camera_url,
                                 const QString& camera_type,
                                 QWidget* parent)
    : QWidget(parent)
    , printer_name_(printer_name)
    , camera_url_(camera_url)
    , camera_type_(camera_type)
    , network_manager_(new QNetworkAccessManager(this))
    , stream_reply_(nullptr)
    , reconnect_timer_(new QTimer(this)) {
    
    setupUI();
    applyDarkTheme();
    
    // Setup reconnect timer
    reconnect_timer_->setSingleShot(true);
    connect(reconnect_timer_, &QTimer::timeout, this, &CameraFeedWidget::onReconnectTimer);
    
    // Initialize media player for non-MJPEG streams
    if (camera_type_ != "mjpeg") {
        media_player_ = std::make_unique<QMediaPlayer>(this);
        media_player_->setVideoOutput(video_widget_);
    }
}

CameraFeedWidget::~CameraFeedWidget() {
    disconnectFromCamera();
}

void CameraFeedWidget::setupUI() {
    main_layout_ = new QVBoxLayout(this);
    main_layout_->setContentsMargins(8, 8, 8, 8);
    main_layout_->setSpacing(4);
    
    setupVideoDisplay();
    setupControls();
    setupOverlay();
    
    // Initially disconnected state
    updateConnectionStatus(false);
}

void CameraFeedWidget::setupVideoDisplay() {
    // Header
    header_widget_ = new QWidget();
    header_layout_ = new QHBoxLayout(header_widget_);
    header_layout_->setContentsMargins(4, 4, 4, 4);
    
    printer_name_label_ = new QLabel(printer_name_);
    printer_name_label_->setStyleSheet("font-weight: bold; color: #ffffff;");
    
    connection_status_ = new QLabel("⚫ Disconnected");
    connection_status_->setStyleSheet("color: #ff6b6b;");
    
    settings_btn_ = new QPushButton("⚙");
    settings_btn_->setFixedSize(24, 24);
    settings_btn_->setToolTip("Camera Settings");
    connect(settings_btn_, &QPushButton::clicked, this, &CameraFeedWidget::showSettings);
    
    fullscreen_btn_ = new QPushButton("⛶");
    fullscreen_btn_->setFixedSize(24, 24);
    fullscreen_btn_->setToolTip("Fullscreen");
    connect(fullscreen_btn_, &QPushButton::clicked, this, &CameraFeedWidget::showFullscreen);
    
    header_layout_->addWidget(printer_name_label_);
    header_layout_->addWidget(connection_status_);
    header_layout_->addStretch();
    header_layout_->addWidget(settings_btn_);
    header_layout_->addWidget(fullscreen_btn_);
    
    // Video container
    video_container_ = new QWidget();
    video_container_->setMinimumSize(320, 240);
    video_container_->setStyleSheet("background-color: #1e1e1e; border: 1px solid #404040;");
    
    video_layout_ = new QVBoxLayout(video_container_);
    video_layout_->setContentsMargins(0, 0, 0, 0);
    
    // Video widget for media player streams
    video_widget_ = new QVideoWidget();
    video_widget_->setStyleSheet("background-color: #000000;");
    
    // Label for MJPEG frames
    stream_label_ = new QLabel();
    stream_label_->setAlignment(Qt::AlignCenter);
    stream_label_->setScaledContents(true);
    stream_label_->setStyleSheet("background-color: #000000; color: #666666;");
    stream_label_->setText("Camera feed will appear here");
    
    // Choose display method based on camera type
    if (camera_type_ == "mjpeg") {
        video_layout_->addWidget(stream_label_);
        video_widget_->hide();
    } else {
        video_layout_->addWidget(video_widget_);
        stream_label_->hide();
    }
    
    main_layout_->addWidget(header_widget_);
    main_layout_->addWidget(video_container_, 1);
}

void CameraFeedWidget::setupControls() {
    controls_widget_ = new QWidget();
    controls_layout_ = new QHBoxLayout(controls_widget_);
    controls_layout_->setContentsMargins(4, 4, 4, 4);
    
    snapshot_btn_ = new QPushButton("📷");
    snapshot_btn_->setFixedSize(32, 32);
    snapshot_btn_->setToolTip("Take Snapshot");
    connect(snapshot_btn_, &QPushButton::clicked, this, &CameraFeedWidget::takeSnapshot);
    
    record_btn_ = new QPushButton("⏺");
    record_btn_->setFixedSize(32, 32);
    record_btn_->setToolTip("Start Recording");
    connect(record_btn_, &QPushButton::clicked, this, &CameraFeedWidget::toggleRecording);
    
    resolution_combo_ = new QComboBox();
    resolution_combo_->addItems({"640x480", "800x600", "1024x768", "1280x720", "1920x1080"});
    resolution_combo_->setCurrentText("640x480");
    connect(resolution_combo_, &QComboBox::currentTextChanged, 
            this, &CameraFeedWidget::onResolutionChanged);
    
    brightness_slider_ = new QSlider(Qt::Horizontal);
    brightness_slider_->setRange(0, 100);
    brightness_slider_->setValue(50);
    brightness_slider_->setToolTip("Brightness");
    connect(brightness_slider_, &QSlider::valueChanged, 
            this, &CameraFeedWidget::onBrightnessChanged);
    
    contrast_slider_ = new QSlider(Qt::Horizontal);
    contrast_slider_->setRange(0, 100);
    contrast_slider_->setValue(50);
    contrast_slider_->setToolTip("Contrast");
    connect(contrast_slider_, &QSlider::valueChanged, 
            this, &CameraFeedWidget::onContrastChanged);
    
    controls_layout_->addWidget(snapshot_btn_);
    controls_layout_->addWidget(record_btn_);
    controls_layout_->addWidget(new QLabel("Res:"));
    controls_layout_->addWidget(resolution_combo_);
    controls_layout_->addWidget(new QLabel("Bright:"));
    controls_layout_->addWidget(brightness_slider_);
    controls_layout_->addWidget(new QLabel("Contrast:"));
    controls_layout_->addWidget(contrast_slider_);
    controls_layout_->addStretch();
    
    main_layout_->addWidget(controls_widget_);
}

void CameraFeedWidget::setupOverlay() {
    overlay_widget_ = new QWidget();
    overlay_layout_ = new QVBoxLayout(overlay_widget_);
    overlay_layout_->setContentsMargins(4, 4, 4, 4);
    overlay_layout_->setSpacing(2);
    
    print_progress_ = new QLabel("Progress: ---%");
    nozzle_temp_ = new QLabel("Nozzle: ---°C");
    bed_temp_ = new QLabel("Bed: ---°C");
    elapsed_time_ = new QLabel("Elapsed: --:--:--");
    remaining_time_ = new QLabel("Remaining: --:--:--");
    
    // Style overlay labels
    QString overlay_style = "color: #cccccc; font-size: 11px; background: rgba(0,0,0,0.7); padding: 2px; border-radius: 3px;";
    print_progress_->setStyleSheet(overlay_style);
    nozzle_temp_->setStyleSheet(overlay_style);
    bed_temp_->setStyleSheet(overlay_style);
    elapsed_time_->setStyleSheet(overlay_style);
    remaining_time_->setStyleSheet(overlay_style);
    
    overlay_layout_->addWidget(print_progress_);
    overlay_layout_->addWidget(nozzle_temp_);
    overlay_layout_->addWidget(bed_temp_);
    overlay_layout_->addWidget(elapsed_time_);
    overlay_layout_->addWidget(remaining_time_);
    overlay_layout_->addStretch();
    
    main_layout_->addWidget(overlay_widget_);
}

void CameraFeedWidget::applyDarkTheme() {
    setStyleSheet(R"(
        CameraFeedWidget {
            background-color: #2d2d2d;
            border: 1px solid #404040;
            border-radius: 8px;
        }
        QPushButton {
            background-color: #404040;
            color: #ffffff;
            border: 1px solid #555555;
            border-radius: 4px;
            padding: 4px;
        }
        QPushButton:hover {
            background-color: #4a9eff;
            border-color: #4a9eff;
        }
        QPushButton:pressed {
            background-color: #357abd;
        }
        QComboBox, QSlider {
            background-color: #404040;
            color: #ffffff;
            border: 1px solid #555555;
            border-radius: 3px;
        }
        QComboBox::drop-down {
            border: none;
            background: #555555;
        }
        QComboBox::down-arrow {
            border: 2px solid #ffffff;
            border-top-color: transparent;
            border-left-color: transparent;
            border-right-color: transparent;
        }
        QLabel {
            color: #ffffff;
        }
    )");
}

void CameraFeedWidget::connectToCamera() {
    if (is_connected_) {
        return;
    }
    
    updateConnectionStatus(false);
    
    if (camera_type_ == "mjpeg") {
        startMJPEGStream();
    } else {
        // Use media player for other types
        if (media_player_) {
            media_player_->setSource(QUrl(camera_url_));
            media_player_->play();
            updateConnectionStatus(true);
        }
    }
}

void CameraFeedWidget::startMJPEGStream() {
    if (stream_reply_) {
        stream_reply_->abort();
        stream_reply_->deleteLater();
        stream_reply_ = nullptr;
    }
    
    QNetworkRequest request(QUrl(camera_url_));
    request.setRawHeader("User-Agent", "MakoSlicer/1.0");
    
    stream_reply_ = network_manager_->get(request);
    connect(stream_reply_, &QNetworkReply::readyRead, this, &CameraFeedWidget::onNetworkReplyReadyRead);
    connect(stream_reply_, &QNetworkReply::finished, this, &CameraFeedWidget::onNetworkReplyFinished);
    connect(stream_reply_, QOverload<QNetworkReply::NetworkError>::of(&QNetworkReply::errorOccurred),
            this, &CameraFeedWidget::onNetworkError);
}

void CameraFeedWidget::onNetworkReplyReadyRead() {
    if (!stream_reply_) return;
    
    QByteArray data = stream_reply_->readAll();
    stream_buffer_.append(data);
    processMJPEGData();
}

void CameraFeedWidget::processMJPEGData() {
    // Look for JPEG markers in the stream
    int jpeg_start = stream_buffer_.indexOf("\xFF\xD8"); // JPEG start marker
    int jpeg_end = stream_buffer_.indexOf("\xFF\xD9");   // JPEG end marker
    
    if (jpeg_start != -1 && jpeg_end != -1 && jpeg_end > jpeg_start) {
        // Extract complete JPEG frame
        QByteArray jpeg_data = stream_buffer_.mid(jpeg_start, jpeg_end - jpeg_start + 2);
        
        // Convert to QPixmap and display
        QPixmap frame;
        if (frame.loadFromData(jpeg_data, "JPEG")) {
            stream_label_->setPixmap(frame.scaled(stream_label_->size(), 
                                                 Qt::KeepAspectRatio, 
                                                 Qt::SmoothTransformation));
            
            if (!is_connected_) {
                updateConnectionStatus(true);
            }
        }
        
        // Remove processed data from buffer
        stream_buffer_.remove(0, jpeg_end + 2);
    }
    
    // Prevent buffer from growing too large
    if (stream_buffer_.size() > 1024 * 1024) { // 1MB limit
        stream_buffer_.clear();
    }
}

void CameraFeedWidget::onNetworkReplyFinished() {
    if (stream_reply_) {
        stream_reply_->deleteLater();
        stream_reply_ = nullptr;
    }
    
    updateConnectionStatus(false);
    
    // Auto-reconnect if enabled
    if (settings_.auto_reconnect) {
        reconnect_timer_->start(settings_.reconnect_interval);
    }
}

void CameraFeedWidget::onNetworkError(QNetworkReply::NetworkError error) {
    QString error_msg = QString("Network error: %1").arg(static_cast<int>(error));
    showErrorMessage(error_msg);
    emit errorOccurred(printer_name_, error_msg);
}

void CameraFeedWidget::onReconnectTimer() {
    if (!is_connected_) {
        connectToCamera();
    }
}

void CameraFeedWidget::disconnectFromCamera() {
    if (stream_reply_) {
        stream_reply_->abort();
        stream_reply_->deleteLater();
        stream_reply_ = nullptr;
    }
    
    if (media_player_) {
        media_player_->stop();
    }
    
    reconnect_timer_->stop();
    updateConnectionStatus(false);
}

void CameraFeedWidget::updateConnectionStatus(bool connected) {
    is_connected_ = connected;
    
    if (connected) {
        connection_status_->setText("🟢 Connected");
        connection_status_->setStyleSheet("color: #4ade80;");
        stream_label_->setText("");
    } else {
        connection_status_->setText("🔴 Disconnected");
        connection_status_->setStyleSheet("color: #ff6b6b;");
        if (camera_type_ == "mjpeg") {
            stream_label_->setText("Connecting to camera...");
        }
    }
    
    emit connectionStatusChanged(printer_name_, connected);
}

void CameraFeedWidget::updatePrinterStatus(double progress, double nozzle_temp, 
                                         double bed_temp, const QString& elapsed_time,
                                         const QString& remaining_time) {
    print_progress_->setText(QString("Progress: %1%").arg(progress, 0, 'f', 1));
    nozzle_temp_->setText(QString("Nozzle: %1°C").arg(nozzle_temp, 0, 'f', 1));
    bed_temp_->setText(QString("Bed: %1°C").arg(bed_temp, 0, 'f', 1));
    elapsed_time_->setText(QString("Elapsed: %1").arg(elapsed_time));
    remaining_time_->setText(QString("Remaining: %1").arg(remaining_time));
}

void CameraFeedWidget::takeSnapshot() {
    QPixmap current_frame;
    
    if (camera_type_ == "mjpeg" && stream_label_->pixmap()) {
        current_frame = *stream_label_->pixmap();
    } else if (video_widget_) {
        // Capture from video widget (more complex, may need platform-specific code)
        current_frame = video_widget_->grab();
    }
    
    if (!current_frame.isNull()) {
        saveSnapshot(current_frame);
    } else {
        showErrorMessage("No frame available for snapshot");
    }
}

void CameraFeedWidget::saveSnapshot(const QPixmap& frame) {
    QString filename = generateSnapshotFilename();
    QDir().mkpath(QFileInfo(filename).path());
    
    if (frame.save(filename, "PNG")) {
        emit snapshotTaken(printer_name_, filename);
    } else {
        showErrorMessage("Failed to save snapshot");
    }
}

QString CameraFeedWidget::generateSnapshotFilename() const {
    QString timestamp = QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss");
    QString safe_printer_name = printer_name_.simplified().replace(" ", "_");
    return QString("%1/%2_%3.png").arg(settings_.snapshot_path, safe_printer_name, timestamp);
}

void CameraFeedWidget::showErrorMessage(const QString& error) {
    // Could show as status bar message or tooltip
    setToolTip(error);
}

// Slot implementations
void CameraFeedWidget::onBrightnessChanged(int value) {
    settings_.brightness = value;
    // Apply brightness adjustment to display
}

void CameraFeedWidget::onContrastChanged(int value) {
    settings_.contrast = value;
    // Apply contrast adjustment to display
}

void CameraFeedWidget::onResolutionChanged(const QString& resolution) {
    QStringList parts = resolution.split('x');
    if (parts.size() == 2) {
        settings_.width = parts[0].toInt();
        settings_.height = parts[1].toInt();
        
        // Reconnect with new resolution if supported by camera
        if (is_connected_) {
            disconnectFromCamera();
            connectToCamera();
        }
    }
}

// CameraMonitorWindow implementation
CameraMonitorWindow::CameraMonitorWindow(QWidget* parent) : QWidget(parent) {
    setupUI();
    setWindowTitle("Camera Monitor - MakoSlicer");
    resize(1200, 800);
}

void CameraMonitorWindow::setupUI() {
    main_layout_ = new QVBoxLayout(this);
    
    // Toolbar
    toolbar_ = new QWidget();
    toolbar_layout_ = new QHBoxLayout(toolbar_);
    
    add_camera_btn_ = new QPushButton("➕ Add Camera");
    remove_camera_btn_ = new QPushButton("➖ Remove Camera");
    tile_view_btn_ = new QPushButton("📋 Tile View");
    grid_view_btn_ = new QPushButton("▦ Grid View");
    
    connect(add_camera_btn_, &QPushButton::clicked, this, &CameraMonitorWindow::onAddCameraClicked);
    connect(remove_camera_btn_, &QPushButton::clicked, this, &CameraMonitorWindow::onRemoveCameraClicked);
    connect(tile_view_btn_, &QPushButton::clicked, [this]() { setViewMode(TILE_VIEW); });
    connect(grid_view_btn_, &QPushButton::clicked, [this]() { setViewMode(GRID_VIEW); });
    
    toolbar_layout_->addWidget(add_camera_btn_);
    toolbar_layout_->addWidget(remove_camera_btn_);
    toolbar_layout_->addStretch();
    toolbar_layout_->addWidget(tile_view_btn_);
    toolbar_layout_->addWidget(grid_view_btn_);
    
    // Feeds container
    feeds_container_ = new QWidget();
    feeds_layout_ = new QVBoxLayout(feeds_container_);
    
    main_layout_->addWidget(toolbar_);
    main_layout_->addWidget(feeds_container_, 1);
    
    // Apply dark theme
    setStyleSheet(R"(
        CameraMonitorWindow {
            background-color: #1e1e1e;
            color: #ffffff;
        }
        QPushButton {
            background-color: #404040;
            color: #ffffff;
            border: 1px solid #555555;
            border-radius: 4px;
            padding: 8px 16px;
        }
        QPushButton:hover {
            background-color: #4a9eff;
        }
    )");
}

void CameraMonitorWindow::addCamera(const QString& printer_name, const QString& camera_url, 
                                  const QString& camera_type) {
    auto camera_widget = std::make_unique<CameraFeedWidget>(printer_name, camera_url, camera_type);
    
    connect(camera_widget.get(), &CameraFeedWidget::connectionStatusChanged,
            this, &CameraMonitorWindow::onCameraConnectionChanged);
    connect(camera_widget.get(), &CameraFeedWidget::errorOccurred,
            this, &CameraMonitorWindow::onCameraError);
    
    camera_feeds_.push_back(std::move(camera_widget));
    updateLayout();
    
    // Auto-connect to camera
    camera_feeds_.back()->connectToCamera();
}

void CameraMonitorWindow::updateLayout() {
    // Clear existing layout
    while (QLayoutItem* item = feeds_layout_->takeAt(0)) {
        delete item;
    }
    
    if (camera_feeds_.empty()) {
        QLabel* empty_label = new QLabel("No cameras configured.\nClick 'Add Camera' to get started.");
        empty_label->setAlignment(Qt::AlignCenter);
        empty_label->setStyleSheet("color: #666666; font-size: 18px;");
        feeds_layout_->addWidget(empty_label);
        return;
    }
    
    switch (current_view_) {
        case TILE_VIEW:
            arrangeTileView();
            break;
        case GRID_VIEW:
            arrangeGridView();
            break;
        case SINGLE_VIEW:
            arrangeSingleView();
            break;
    }
}

void CameraMonitorWindow::arrangeGridView() {
    delete feeds_layout_;
    feeds_layout_ = new QVBoxLayout(feeds_container_);
    
    QGridLayout* grid_layout = new QGridLayout();
    feeds_layout_->addLayout(grid_layout);
    
    int cameras_per_row = 2;
    if (camera_feeds_.size() > 4) cameras_per_row = 3;
    if (camera_feeds_.size() > 9) cameras_per_row = 4;
    
    for (size_t i = 0; i < camera_feeds_.size(); ++i) {
        int row = i / cameras_per_row;
        int col = i % cameras_per_row;
        grid_layout->addWidget(camera_feeds_[i].get(), row, col);
    }
}

void CameraMonitorWindow::arrangeTileView() {
    delete feeds_layout_;
    feeds_layout_ = new QVBoxLayout(feeds_container_);
    
    for (auto& camera : camera_feeds_) {
        feeds_layout_->addWidget(camera.get());
    }
    feeds_layout_->addStretch();
}

void CameraMonitorWindow::onAddCameraClicked() {
    // For now, add a demo camera - in real implementation, show add camera dialog
    QString printer_name = QString("Printer %1").arg(camera_feeds_.size() + 1);
    QString camera_url = "http://192.168.1.100:8080/stream"; // Example MJPEG URL
    addCamera(printer_name, camera_url, "mjpeg");
}

void CameraMonitorWindow::setViewMode(ViewMode mode) {
    current_view_ = mode;
    updateLayout();
}

} // namespace gui
} // namespace mako