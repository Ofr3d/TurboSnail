#pragma once

#include <QtWidgets/QMainWindow>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QTabWidget>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QLabel>
#include <QtWidgets/QSlider>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QDoubleSpinBox>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QTextEdit>
#include <QtWidgets/QProgressBar>
#include <QtWidgets/QSplitter>
#include <QtWidgets/QFileDialog>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QStatusBar>
#include <QtWidgets/QMenuBar>
#include <QtWidgets/QGroupBox>
#include <QtCore/QTimer>

#include "model_viewer.h"
#include "layer_preview.h"
#include "settings_panel.h"
#include "../../core/geometry/geometry_types.hpp"

QT_BEGIN_NAMESPACE
class QAction;
QT_END_NAMESPACE

namespace mako {
namespace gui {

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    // File operations
    void openFile();
    void saveGCode();
    void exportSettings();
    void importSettings();
    
    // Slicing operations
    void sliceModel();
    void pauseSlicing();
    void cancelSlicing();
    
    // View operations
    void resetView();
    void showLayerPreview();
    void toggleWireframe();
    
    // Settings
    void onSettingsChanged();
    void loadPreset(const QString& preset_name);
    void savePreset();
    
    // AI features
    void toggleAIOptimization();
    void showAIAnalysis();
    void configureAI();

private:
    void setupUI();
    void setupMenuBar();
    void setupToolBar();
    void setupStatusBar();
    void setupCentralWidget();
    
    void connectSignals();
    void updateUI();
    void updateStatusBar();
    
    // Core widgets
    QWidget* central_widget_;
    QSplitter* main_splitter_;
    QTabWidget* left_panel_;
    QSplitter* right_splitter_;
    
    // Model viewing
    ModelViewer* model_viewer_;
    LayerPreview* layer_preview_;
    
    // Settings and controls
    SettingsPanel* settings_panel_;
    QTextEdit* gcode_preview_;
    QTextEdit* log_output_;
    
    // Controls
    QPushButton* load_button_;
    QPushButton* slice_button_;
    QPushButton* save_button_;
    QProgressBar* slice_progress_;
    
    // Menu actions
    QAction* action_open_;
    QAction* action_save_;
    QAction* action_exit_;
    QAction* action_about_;
    
    // Status
    QLabel* status_model_;
    QLabel* status_slicing_;
    QLabel* status_ai_;
    
    // Current state
    QString current_file_;
    geometry::TriangleMesh current_model_;
    bool model_loaded_;
    bool slicing_active_;
    bool ai_enabled_;
    
    // Timers
    QTimer* update_timer_;
};

} // namespace gui
} // namespace mako