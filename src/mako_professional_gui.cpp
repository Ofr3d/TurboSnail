#include <QtWidgets/QApplication>
#include <QtWidgets/QSplashScreen>
#include <QtGui/QPixmap>
#include <QtCore/QDir>
#include <QtCore/QStandardPaths>
#include <memory>

#include "gui/integrated_main_window.hpp"
#include "parameters/print_parameters.hpp"
#include "materials/filament_database.hpp"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    
    // Set application properties
    app.setApplicationName("MakoSlicer Professional");
    app.setApplicationVersion("2.0.0");
    app.setOrganizationName("Mako Development Team");
    app.setOrganizationDomain("makoslicer.com");
    
    // Set application icon
    app.setWindowIcon(QIcon(":/icons/mako_logo.ico"));
    
    // Create splash screen
    QPixmap splash_pixmap(":/images/splash_screen.png");
    if (splash_pixmap.isNull()) {
        // Create a simple splash screen if image is missing
        splash_pixmap = QPixmap(800, 400);
        splash_pixmap.fill(QColor(45, 52, 54));
    }
    
    QSplashScreen splash(splash_pixmap);
    splash.setStyleSheet(R"(
        QSplashScreen {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                stop:0 #2d3436, stop:1 #636e72);
            color: #ddd;
            font-size: 14pt;
            font-weight: bold;
        }
    )");
    
    splash.show();
    app.processEvents();
    
    // Initialize application directories
    splash.showMessage("Initializing MakoSlicer...", Qt::AlignBottom | Qt::AlignCenter, Qt::white);
    app.processEvents();
    
    QString app_data_dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(app_data_dir);
    QDir().mkpath(app_data_dir + "/profiles");
    QDir().mkpath(app_data_dir + "/presets");
    QDir().mkpath(app_data_dir + "/calibration");
    QDir().mkpath(app_data_dir + "/cache");
    
    // Apply modern dark theme
    splash.showMessage("Loading modern interface...", Qt::AlignBottom | Qt::AlignCenter, Qt::white);
    app.processEvents();
    
    app.setStyleSheet(R"(
        QMainWindow {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 #2d3436, stop:1 #636e72);
            color: #ddd;
        }
        
        QTabWidget::pane {
            border: 1px solid #74b9ff;
            border-radius: 8px;
            background: #2d3436;
        }
        
        QTabBar::tab {
            background: #636e72;
            color: #ddd;
            border: 1px solid #74b9ff;
            border-bottom: none;
            border-radius: 4px 4px 0 0;
            padding: 8px 16px;
            margin-right: 2px;
        }
        
        QTabBar::tab:selected {
            background: #74b9ff;
            color: #2d3436;
            font-weight: bold;
        }
        
        QTabBar::tab:hover {
            background: #81ecec;
            color: #2d3436;
        }
        
        QGroupBox {
            font-weight: bold;
            border: 2px solid #74b9ff;
            border-radius: 8px;
            margin-top: 12px;
            padding-top: 8px;
            background: rgba(116, 185, 255, 0.1);
            color: #ddd;
        }
        
        QGroupBox::title {
            subcontrol-origin: margin;
            left: 10px;
            padding: 0 8px 0 8px;
            color: #74b9ff;
            font-size: 12pt;
        }
        
        QPushButton {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 #74b9ff, stop:1 #0984e3);
            color: white;
            border: none;
            padding: 8px 16px;
            border-radius: 6px;
            font-weight: bold;
            min-width: 80px;
        }
        
        QPushButton:hover {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 #81ecec, stop:1 #00cec9);
            transform: translateY(-1px);
        }
        
        QPushButton:pressed {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 #0984e3, stop:1 #74b9ff);
        }
        
        QPushButton:disabled {
            background: #636e72;
            color: #b2bec3;
        }
        
        QLineEdit, QSpinBox, QDoubleSpinBox, QComboBox {
            background: #2d3436;
            border: 2px solid #636e72;
            border-radius: 4px;
            padding: 6px;
            color: #ddd;
            selection-background-color: #74b9ff;
        }
        
        QLineEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus, QComboBox:focus {
            border-color: #74b9ff;
        }
        
        QProgressBar {
            border: 2px solid #636e72;
            border-radius: 8px;
            text-align: center;
            background: #2d3436;
            color: #ddd;
        }
        
        QProgressBar::chunk {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
                stop:0 #74b9ff, stop:1 #00cec9);
            border-radius: 6px;
        }
        
        QSlider::groove:horizontal {
            border: 1px solid #636e72;
            height: 6px;
            background: #2d3436;
            border-radius: 3px;
        }
        
        QSlider::handle:horizontal {
            background: #74b9ff;
            border: 2px solid #ddd;
            width: 18px;
            height: 18px;
            border-radius: 9px;
            margin: -7px 0;
        }
        
        QSlider::handle:horizontal:hover {
            background: #81ecec;
        }
        
        QCheckBox {
            color: #ddd;
            spacing: 8px;
        }
        
        QCheckBox::indicator {
            width: 18px;
            height: 18px;
            border: 2px solid #636e72;
            border-radius: 4px;
            background: #2d3436;
        }
        
        QCheckBox::indicator:checked {
            background: #74b9ff;
            border-color: #74b9ff;
            image: url(:/icons/check.png);
        }
        
        QCheckBox::indicator:hover {
            border-color: #81ecec;
        }
        
        QListWidget, QTreeWidget, QTableWidget {
            background: #2d3436;
            border: 2px solid #636e72;
            border-radius: 6px;
            color: #ddd;
            alternate-background-color: #636e72;
            selection-background-color: #74b9ff;
            selection-color: #2d3436;
        }
        
        QHeaderView::section {
            background: #636e72;
            color: #ddd;
            border: none;
            padding: 8px;
            font-weight: bold;
        }
        
        QScrollBar:vertical {
            background: #2d3436;
            width: 12px;
            border-radius: 6px;
        }
        
        QScrollBar::handle:vertical {
            background: #636e72;
            border-radius: 6px;
            min-height: 20px;
        }
        
        QScrollBar::handle:vertical:hover {
            background: #74b9ff;
        }
        
        QMenuBar {
            background: #2d3436;
            color: #ddd;
            border-bottom: 1px solid #636e72;
        }
        
        QMenuBar::item:selected {
            background: #74b9ff;
            color: #2d3436;
        }
        
        QMenu {
            background: #2d3436;
            color: #ddd;
            border: 1px solid #636e72;
            border-radius: 4px;
        }
        
        QMenu::item:selected {
            background: #74b9ff;
            color: #2d3436;
        }
        
        QToolBar {
            background: #636e72;
            border: none;
            spacing: 4px;
            padding: 4px;
        }
        
        QStatusBar {
            background: #2d3436;
            color: #ddd;
            border-top: 1px solid #636e72;
        }
        
        QDockWidget {
            background: #2d3436;
            color: #ddd;
            border: 1px solid #636e72;
            titlebar-close-icon: url(:/icons/close.png);
            titlebar-normal-icon: url(:/icons/undock.png);
        }
        
        QDockWidget::title {
            background: #636e72;
            color: #ddd;
            text-align: center;
            padding: 8px;
            font-weight: bold;
        }
        
        QSplitter::handle {
            background: #636e72;
            border: 1px solid #74b9ff;
        }
        
        QSplitter::handle:horizontal {
            width: 4px;
        }
        
        QSplitter::handle:vertical {
            height: 4px;
        }
    )");
    
    // Create and initialize main window
    splash.showMessage("Starting MakoSlicer Professional...", Qt::AlignBottom | Qt::AlignCenter, Qt::white);
    app.processEvents();
    
    try {
        auto main_window = std::make_unique<mako::gui::IntegratedMainWindow>();
        
        splash.showMessage("Initializing systems...", Qt::AlignBottom | Qt::AlignCenter, Qt::white);
        app.processEvents();
        
        main_window->initialize();
        
        splash.showMessage("Loading interface...", Qt::AlignBottom | Qt::AlignCenter, Qt::white);
        app.processEvents();
        
        // Show main window
        main_window->show();
        main_window->raise();
        main_window->activateWindow();
        
        // Close splash screen
        splash.finish(main_window.get());
        
        // Show welcome message
        main_window->statusBar()->showMessage("Welcome to MakoSlicer Professional v2.0 - Ready for intelligent 3D printing!", 5000);
        
        // Transfer ownership to app event loop
        auto* window_ptr = main_window.release();
        
        return app.exec();
        
    } catch (const std::exception& e) {
        splash.hide();
        
        QMessageBox::critical(nullptr, "MakoSlicer Error", 
            QString("Failed to initialize MakoSlicer:\n\n%1\n\nPlease check your installation and try again.")
                .arg(e.what()));
        return -1;
    }
}