#pragma once

#include <QtWidgets/QWidget>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QSlider>
#include <QtWidgets/QProgressBar>
#include <QtWidgets/QGroupBox>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QCheckBox>
#include <QtMultimedia/QMediaPlayer>
#include <QtMultimediaWidgets/QVideoWidget>
#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QNetworkReply>
#include <QtCore/QTimer>
#include <QtCore/QUrl>
#include <QtGui/QPixmap>
#include <memory>

namespace mako {
namespace gui {

/**
 * @brief Individual camera feed widget for single printer monitoring
 * 
 * Features:
 * - MJPEG stream support
 * - USB camera support
 * - IP camera integration
 * - Recording capabilities
 * - Snapshot functionality
 * - Overlay information (time, temperature, progress)
 */
class CameraFeedWidget : public QWidget {
    Q_OBJECT

private:
    // Camera info
    QString printer_name_;
    QString camera_url_;
    QString camera_type_;  // "mjpeg", "usb", "ip_camera"
    bool is_connected_ = false;
    
    // UI Components
    QVBoxLayout* main_layout_;
    
    // Header with printer info
    QWidget* header_widget_;
    QHBoxLayout* header_layout_;
    QLabel* printer_name_label_;
    QLabel* connection_status_;
    QPushButton* settings_btn_;
    QPushButton* fullscreen_btn_;
    
    // Video display
    QWidget* video_container_;
    QVBoxLayout* video_layout_;
    QVideoWidget* video_widget_;
    QLabel* stream_label_;  // For MJPEG frames
    
    // Camera controls
    QWidget* controls_widget_;
    QHBoxLayout* controls_layout_;
    QPushButton* snapshot_btn_;
    QPushButton* record_btn_;
    QComboBox* resolution_combo_;
    QSlider* brightness_slider_;
    QSlider* contrast_slider_;
    
    // Overlay information
    QWidget* overlay_widget_;
    QVBoxLayout* overlay_layout_;
    QLabel* print_progress_;
    QLabel* nozzle_temp_;
    QLabel* bed_temp_;
    QLabel* elapsed_time_;
    QLabel* remaining_time_;
    
    // Network components for MJPEG
    QNetworkAccessManager* network_manager_;
    QNetworkReply* stream_reply_;
    QTimer* reconnect_timer_;
    QByteArray stream_buffer_;
    
    // Media player for other formats
    std::unique_ptr<QMediaPlayer> media_player_;
    
    // Settings
    struct CameraSettings {
        int width = 640;
        int height = 480;
        int fps = 15;
        int brightness = 50;
        int contrast = 50;
        bool show_overlay = true;
        bool auto_reconnect = true;
        int reconnect_interval = 5000; // ms
        bool record_timelapses = false;
        QString snapshot_path = "snapshots/";
        QString recording_path = "recordings/";
    } settings_;

public:
    explicit CameraFeedWidget(const QString& printer_name, 
                             const QString& camera_url,
                             const QString& camera_type = "mjpeg",
                             QWidget* parent = nullptr);
    ~CameraFeedWidget();
    
    /**
     * @brief Connect to camera stream
     */
    void connectToCamera();
    
    /**
     * @brief Disconnect from camera stream
     */
    void disconnectFromCamera();
    
    /**
     * @brief Update printer status overlay
     */
    void updatePrinterStatus(double progress, double nozzle_temp, 
                           double bed_temp, const QString& elapsed_time,
                           const QString& remaining_time);
    
    /**
     * @brief Take snapshot of current frame
     */
    void takeSnapshot();
    
    /**
     * @brief Start/stop recording
     */
    void toggleRecording();
    
    /**
     * @brief Show in fullscreen mode
     */
    void showFullscreen();
    
    /**
     * @brief Camera configuration
     */
    void showSettings();
    
    // Getters/Setters
    QString getPrinterName() const { return printer_name_; }
    QString getCameraUrl() const { return camera_url_; }
    bool isConnected() const { return is_connected_; }
    
    void setPrinterName(const QString& name);
    void setCameraUrl(const QString& url);
    void setCameraSettings(const CameraSettings& settings);
    CameraSettings getCameraSettings() const { return settings_; }

signals:
    void connectionStatusChanged(const QString& printer_name, bool connected);
    void snapshotTaken(const QString& printer_name, const QString& file_path);
    void recordingStarted(const QString& printer_name);
    void recordingStopped(const QString& printer_name, const QString& file_path);
    void errorOccurred(const QString& printer_name, const QString& error);

private slots:
    void onNetworkReplyFinished();
    void onNetworkReplyReadyRead();
    void onNetworkError(QNetworkReply::NetworkError error);
    void onReconnectTimer();
    void onBrightnessChanged(int value);
    void onContrastChanged(int value);
    void onResolutionChanged(const QString& resolution);

private:
    void setupUI();
    void setupVideoDisplay();
    void setupControls();
    void setupOverlay();
    void applyDarkTheme();
    
    void startMJPEGStream();
    void processMJPEGData();
    QPixmap extractFrameFromMJPEG(const QByteArray& data);
    
    void updateConnectionStatus(bool connected);
    void showErrorMessage(const QString& error);
    
    void saveSnapshot(const QPixmap& frame);
    void startRecording();
    void stopRecording();
    
    QString formatTime(int seconds) const;
    QString generateSnapshotFilename() const;
    QString generateRecordingFilename() const;
};

/**
 * @brief Camera settings dialog
 */
class CameraSettingsDialog : public QWidget {
    Q_OBJECT
    
private:
    CameraFeedWidget::CameraSettings* settings_;
    
    // UI Components
    QVBoxLayout* main_layout_;
    QGroupBox* stream_group_;
    QGroupBox* display_group_;
    QGroupBox* recording_group_;
    
    QSpinBox* width_spin_;
    QSpinBox* height_spin_;
    QSpinBox* fps_spin_;
    QSlider* brightness_slider_;
    QSlider* contrast_slider_;
    QCheckBox* overlay_check_;
    QCheckBox* auto_reconnect_check_;
    QSpinBox* reconnect_interval_spin_;
    QCheckBox* timelapse_check_;
    
    QPushButton* apply_btn_;
    QPushButton* cancel_btn_;
    QPushButton* defaults_btn_;
    
public:
    explicit CameraSettingsDialog(CameraFeedWidget::CameraSettings* settings, 
                                 QWidget* parent = nullptr);

private slots:
    void onApplyClicked();
    void onCancelClicked();
    void onDefaultsClicked();

private:
    void setupUI();
    void loadSettings();
    void applySettings();
    void resetToDefaults();
};

/**
 * @brief Multi-camera management window
 */
class CameraMonitorWindow : public QWidget {
    Q_OBJECT
    
private:
    QVBoxLayout* main_layout_;
    
    // Toolbar
    QWidget* toolbar_;
    QHBoxLayout* toolbar_layout_;
    QPushButton* add_camera_btn_;
    QPushButton* remove_camera_btn_;
    QPushButton* tile_view_btn_;
    QPushButton* grid_view_btn_;
    QPushButton* fullscreen_btn_;
    QComboBox* layout_combo_;
    
    // Camera feeds container
    QWidget* feeds_container_;
    QVBoxLayout* feeds_layout_;
    
    // Camera feeds
    std::vector<std::unique_ptr<CameraFeedWidget>> camera_feeds_;
    
    // View settings
    enum ViewMode {
        TILE_VIEW,    // Vertical tiles
        GRID_VIEW,    // Grid layout
        SINGLE_VIEW   // Single camera focus
    };
    ViewMode current_view_ = GRID_VIEW;
    int focused_camera_ = -1;
    
public:
    explicit CameraMonitorWindow(QWidget* parent = nullptr);
    
    /**
     * @brief Add camera feed for printer
     */
    void addCamera(const QString& printer_name, const QString& camera_url, 
                  const QString& camera_type = "mjpeg");
    
    /**
     * @brief Remove camera feed
     */
    void removeCamera(const QString& printer_name);
    
    /**
     * @brief Update printer status for specific camera
     */
    void updatePrinterStatus(const QString& printer_name, double progress, 
                           double nozzle_temp, double bed_temp,
                           const QString& elapsed_time, const QString& remaining_time);
    
    /**
     * @brief Switch view mode
     */
    void setViewMode(ViewMode mode);
    
    /**
     * @brief Focus on specific camera
     */
    void focusCamera(const QString& printer_name);
    
    /**
     * @brief Take snapshots from all cameras
     */
    void takeAllSnapshots();

private slots:
    void onAddCameraClicked();
    void onRemoveCameraClicked();
    void onViewModeChanged();
    void onCameraConnectionChanged(const QString& printer_name, bool connected);
    void onCameraError(const QString& printer_name, const QString& error);

private:
    void setupUI();
    void updateLayout();
    void arrangeGridView();
    void arrangeTileView();
    void arrangeSingleView();
    
    CameraFeedWidget* findCameraByName(const QString& printer_name);
    int getCameraIndex(const QString& printer_name);
};

} // namespace gui
} // namespace mako