#include <QtWidgets/QApplication>
#include <QtCore/QDir>
#include <QtCore/QStandardPaths>
#include <QtWidgets/QMessageBox>
#include "main_window.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    
    // Set application properties
    app.setApplicationName("MakoSlicer");
    app.setApplicationDisplayName("Mako Intelligent Slicer");
    app.setApplicationVersion("1.0.0");
    app.setOrganizationName("Mako3D");
    app.setOrganizationDomain("mako3d.com");
    
    // Set application icon (if available)
    // app.setWindowIcon(QIcon(":/icons/mako-icon.png"));
    
    try {
        // Create main window
        mako::gui::MainWindow window;
        
        // Show the main window
        window.show();
        
        // Center the window on screen
        window.resize(1200, 800);
        QRect screen_geometry = app.primaryScreen()->geometry();
        int x = (screen_geometry.width() - window.width()) / 2;
        int y = (screen_geometry.height() - window.height()) / 2;
        window.move(x, y);
        
        // Start event loop
        return app.exec();
        
    } catch (const std::exception& e) {
        QMessageBox::critical(nullptr, "Error", 
            QString("Failed to start MakoSlicer: %1").arg(e.what()));
        return -1;
    }
}