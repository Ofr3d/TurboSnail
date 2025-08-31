#pragma once

#include <QtWidgets/QWidget>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QGroupBox>
#include <QtWidgets/QTabWidget>
#include <QtWidgets/QListWidget>
#include <QtWidgets/QListWidgetItem>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QProgressBar>
#include <QtWidgets/QTextEdit>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QSlider>
#include <QtWidgets/QDial>
#include <QtCore/QTimer>
#include <QtCore/QThread>
#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QNetworkReply>
#include <memory>

namespace mako {
namespace gui {

/**
 * @brief Individual printer connection and status
 */
struct PrinterConnection {
    std::string printer_id;
    std::string name;
    std::string type;                  // "Marlin", "Klipper", "Bambu", "Prusa", etc.
    std::string connection_type;       // "USB", "WiFi", "Ethernet"
    std::string ip_address;
    int port = 80;
    std::string api_key;
    
    // Connection status
    bool is_connected = false;
    bool is_printing = false;
    bool is_paused = false;
    std::string current_status = "Disconnected";
    
    // Printer state
    double hotend_temp = 0.0;
    double hotend_target = 0.0;
    double bed_temp = 0.0;
    double bed_target = 0.0;
    double chamber_temp = 0.0;
    int fan_speed = 0;                 // 0-100%
    
    // Print job info
    std::string current_file = "";
    double print_progress = 0.0;       // 0-100%
    int estimated_time_remaining = 0;   // seconds
    int elapsed_time = 0;              // seconds
    
    // Position
    double x_pos = 0.0;
    double y_pos = 0.0;
    double z_pos = 0.0;
    
    // Multi-extruder support
    std::vector<double> extruder_temps;
    std::vector<double> extruder_targets;
    int active_extruder = 0;
    
    // Camera info
    std::string camera_url = "";
    bool has_camera = false;
    
    // Last update
    std::chrono::system_clock::time_point last_update;
};

/**
 * @brief Individual printer widget showing status and controls
 */
class PrinterWidget : public QWidget {
    Q_OBJECT

private:
    PrinterConnection printer_info_;
    
    // Layout
    QVBoxLayout* main_layout_;
    
    // Header
    QWidget* header_widget_;
    QHBoxLayout* header_layout_;
    QLabel* printer_name_label_;
    QLabel* connection_status_label_;
    QPushButton* connect_button_;
    QPushButton* camera_button_;
    QPushButton* settings_button_;
    
    // Status display
    QGroupBox* status_group_;
    QGridLayout* status_layout_;
    QLabel* print_status_label_;
    QProgressBar* print_progress_bar_;
    QLabel* time_remaining_label_;
    QLabel* current_file_label_;
    
    // Temperature controls
    QGroupBox* temperature_group_;
    QGridLayout* temp_layout_;
    
    // Hotend
    QLabel* hotend_temp_label_;
    QSpinBox* hotend_target_spin_;
    QPushButton* hotend_set_button_;
    
    // Bed  
    QLabel* bed_temp_label_;
    QSpinBox* bed_target_spin_;
    QPushButton* bed_set_button_;
    
    // Chamber (if available)
    QLabel* chamber_temp_label_;
    
    // Controls
    QGroupBox* controls_group_;
    QGridLayout* controls_layout_;
    
    // Movement controls
    QPushButton* home_all_button_;
    QPushButton* home_x_button_;
    QPushButton* home_y_button_;
    QPushButton* home_z_button_;
    
    // Jog controls
    QWidget* jog_widget_;
    QGridLayout* jog_layout_;
    QPushButton* jog_buttons_[3][3];    // X-/X0/X+, Y-/Y0/Y+, Z-/Z0/Z+
    QComboBox* jog_distance_combo_;
    
    // Print controls
    QPushButton* start_print_button_;
    QPushButton* pause_button_;
    QPushButton* stop_button_;
    QPushButton* emergency_stop_button_;
    
    // Fan control
    QLabel* fan_speed_label_;
    QSlider* fan_speed_slider_;
    
    // Advanced controls (collapsible)
    QGroupBox* advanced_group_;
    QVBoxLayout* advanced_layout_;
    QTextEdit* gcode_input_;
    QPushButton* send_gcode_button_;
    QCheckBox* auto_update_checkbox_;
    QSpinBox* update_interval_spin_;

public:
    explicit PrinterWidget(const PrinterConnection& printer_info, QWidget* parent = nullptr);
    
    void updatePrinterInfo(const PrinterConnection& printer_info);
    const PrinterConnection& getPrinterInfo() const { return printer_info_; }
    
    void setConnectionStatus(bool connected);
    void setPrintProgress(double progress, const QString& filename, int time_remaining);
    void setTemperatures(double hotend, double hotend_target, double bed, double bed_target);

signals:
    void connectRequested(const QString& printer_id);
    void disconnectRequested(const QString& printer_id);
    void temperatureChangeRequested(const QString& printer_id, const QString& heater, int temperature);
    void homeRequested(const QString& printer_id, const QString& axes);
    void jogRequested(const QString& printer_id, const QString& axis, double distance);
    void printControlRequested(const QString& printer_id, const QString& action);
    void gcodeCommandRequested(const QString& printer_id, const QString& command);
    void cameraRequested(const QString& printer_id);
    void settingsRequested(const QString& printer_id);

private slots:
    void onConnectClicked();
    void onCameraClicked();
    void onSettingsClicked();
    void onHotendSetClicked();
    void onBedSetClicked();
    void onHomeAllClicked();
    void onHomeAxisClicked();
    void onJogClicked();
    void onPrintControlClicked();
    void onSendGcodeClicked();
    void onFanSpeedChanged(int value);

private:
    void setupUI();
    void setupTemperatureControls();
    void setupMovementControls();
    void setupJogControls();
    void setupAdvancedControls();
    void updateControlsEnabled();
    void applyPrinterWidgetStyling();
};

/**
 * @brief Comprehensive printer connection and management panel
 */
class PrinterConnectionPanel : public QWidget {
    Q_OBJECT

private:
    QVBoxLayout* main_layout_;
    
    // Toolbar
    QWidget* toolbar_;
    QHBoxLayout* toolbar_layout_;
    QPushButton* add_printer_button_;
    QPushButton* auto_discover_button_;
    QPushButton* refresh_all_button_;
    QComboBox* view_mode_combo_;
    QLineEdit* search_edit_;
    
    // Main content area
    QTabWidget* main_tabs_;
    
    // Printer grid/list view
    QWidget* printers_tab_;
    QVBoxLayout* printers_layout_;
    QWidget* printers_scroll_content_;
    QGridLayout* printers_grid_;
    std::vector<std::unique_ptr<PrinterWidget>> printer_widgets_;
    
    // Connection logs tab
    QWidget* logs_tab_;
    QVBoxLayout* logs_layout_;
    QTextEdit* logs_text_;
    QPushButton* clear_logs_button_;
    QPushButton* export_logs_button_;
    
    // Network discovery tab  
    QWidget* discovery_tab_;
    QVBoxLayout* discovery_layout_;
    QListWidget* discovered_printers_list_;
    QPushButton* scan_network_button_;
    QPushButton* add_discovered_button_;
    QProgressBar* scan_progress_;
    
    // Printer database
    std::vector<PrinterConnection> printers_;
    
    // Network management
    QNetworkAccessManager* network_manager_;
    std::unordered_map<QString, QNetworkReply*> active_requests_;
    
    // Update timers
    QTimer* status_update_timer_;
    QTimer* discovery_timer_;
    
    // Auto-discovery
    QThread* discovery_thread_;
    bool is_discovering_ = false;

public:
    explicit PrinterConnectionPanel(QWidget* parent = nullptr);
    ~PrinterConnectionPanel();
    
    /**
     * @brief Add a new printer connection
     */
    void addPrinter(const PrinterConnection& printer_info);
    
    /**
     * @brief Remove printer by ID
     */
    void removePrinter(const QString& printer_id);
    
    /**
     * @brief Get all configured printers
     */
    const std::vector<PrinterConnection>& getPrinters() const { return printers_; }
    
    /**
     * @brief Find printer by ID
     */
    PrinterConnection* findPrinter(const QString& printer_id);
    
    /**
     * @brief Update printer status
     */
    void updatePrinterStatus(const QString& printer_id, const PrinterConnection& updated_info);
    
    /**
     * @brief Auto-discover printers on network
     */
    void startAutoDiscovery();
    void stopAutoDiscovery();
    
    /**
     * @brief Save/Load printer configurations
     */
    void savePrinterConfigurations(const QString& config_file);
    void loadPrinterConfigurations(const QString& config_file);

signals:
    void printerAdded(const QString& printer_id);
    void printerRemoved(const QString& printer_id);
    void printerStatusChanged(const QString& printer_id, const PrinterConnection& status);
    void printerConnectionChanged(const QString& printer_id, bool connected);
    void printJobStatusChanged(const QString& printer_id, double progress, const QString& filename);

private slots:
    void onAddPrinterClicked();
    void onAutoDiscoverClicked();
    void onRefreshAllClicked();
    void onViewModeChanged(const QString& mode);
    void onSearchTextChanged(const QString& text);
    
    // Printer widget signals
    void onPrinterConnectRequested(const QString& printer_id);
    void onPrinterDisconnectRequested(const QString& printer_id);
    void onTemperatureChangeRequested(const QString& printer_id, const QString& heater, int temperature);
    void onHomeRequested(const QString& printer_id, const QString& axes);
    void onJogRequested(const QString& printer_id, const QString& axis, double distance);
    void onPrintControlRequested(const QString& printer_id, const QString& action);
    void onGcodeCommandRequested(const QString& printer_id, const QString& command);
    void onCameraRequested(const QString& printer_id);
    void onPrinterSettingsRequested(const QString& printer_id);
    
    // Network and updates
    void onStatusUpdateTimer();
    void onNetworkReplyFinished();
    void onDiscoveryFinished();
    
    // Log management
    void onClearLogsClicked();
    void onExportLogsClicked();
    
    // Discovery
    void onScanNetworkClicked();
    void onAddDiscoveredClicked();

private:
    /**
     * @brief UI setup methods
     */
    void setupUI();
    void setupToolbar();
    void setupPrintersTab();
    void setupLogsTab();
    void setupDiscoveryTab();
    
    /**
     * @brief Printer management
     */
    void refreshPrinterWidgets();
    void updatePrinterWidget(const QString& printer_id);
    void connectToPrinter(const QString& printer_id);
    void disconnectFromPrinter(const QString& printer_id);
    
    /**
     * @brief Network operations
     */
    void sendGcodeCommand(const QString& printer_id, const QString& command);
    void requestPrinterStatus(const QString& printer_id);
    void setTemperature(const QString& printer_id, const QString& heater, int temperature);
    void controlPrint(const QString& printer_id, const QString& action);
    
    /**
     * @brief Discovery helpers
     */
    void scanForPrinters();
    void pingAddress(const QString& ip_address);
    void checkPrinterAPI(const QString& ip_address, int port);
    
    /**
     * @brief Utility methods
     */
    void addLogEntry(const QString& message, const QString& level = "INFO");
    void showAddPrinterDialog();
    void showPrinterSettingsDialog(const QString& printer_id);
    void applyPrinterFilter(const QString& search_text);
    
    /**
     * @brief Configuration
     */
    void loadDefaultPrinters();
    void saveSettings();
    void loadSettings();
};

/**
 * @brief Add printer dialog
 */
class AddPrinterDialog : public QDialog {
    Q_OBJECT

private:
    QVBoxLayout* layout_;
    
    // Basic info
    QGroupBox* basic_group_;
    QGridLayout* basic_layout_;
    QLineEdit* name_edit_;
    QComboBox* type_combo_;
    QComboBox* connection_combo_;
    
    // Network settings
    QGroupBox* network_group_;
    QGridLayout* network_layout_;
    QLineEdit* ip_edit_;
    QSpinBox* port_spin_;
    QLineEdit* api_key_edit_;
    QPushButton* test_connection_button_;
    
    // Camera settings
    QGroupBox* camera_group_;
    QGridLayout* camera_layout_;
    QCheckBox* has_camera_check_;
    QLineEdit* camera_url_edit_;
    QPushButton* test_camera_button_;
    
    // Buttons
    QWidget* buttons_widget_;
    QHBoxLayout* buttons_layout_;
    QPushButton* ok_button_;
    QPushButton* cancel_button_;

public:
    explicit AddPrinterDialog(QWidget* parent = nullptr);
    
    PrinterConnection getPrinterConnection() const;
    void setPrinterConnection(const PrinterConnection& printer);

private slots:
    void onTestConnectionClicked();
    void onTestCameraClicked();
    void onConnectionTypeChanged(const QString& type);

private:
    void setupUI();
    void updateNetworkGroupVisibility();
};

} // namespace gui
} // namespace mako