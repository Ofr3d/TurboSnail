#pragma once

#include <QtWidgets/QWidget>
#include <QtWidgets/QDialog>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QGroupBox>
#include <QtWidgets/QTabWidget>
#include <QtWidgets/QScrollArea>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QLabel>
#include <QtWidgets/QProgressBar>
#include <QtWidgets/QTextEdit>
#include <QtWidgets/QListWidget>
#include <QtWidgets/QTreeWidget>
#include <QtWidgets/QTreeWidgetItem>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QDoubleSpinBox>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QSlider>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QTableWidget>
#include <QtWidgets/QHeaderView>
#include <QtCore/QTimer>
#include <QtCharts/QChartView>
#include <QtCharts/QLineSeries>
#include <QtCharts/QScatterSeries>
#include <QtCharts/QValueAxis>
#include <memory>

#include "../../post_processing/advanced_calibration.hpp"

namespace mako {
namespace gui {

/**
 * @brief Individual calibration test widget with instructions and results
 */
class CalibrationTestWidget : public QWidget {
    Q_OBJECT

private:
    mako::post_processing::CalibrationTest test_info_;
    mako::post_processing::CalibrationResult result_;
    
    // Layout
    QVBoxLayout* main_layout_;
    
    // Test header
    QWidget* header_widget_;
    QHBoxLayout* header_layout_;
    QLabel* test_name_label_;
    QLabel* status_label_;
    QPushButton* start_test_button_;
    QPushButton* view_results_button_;
    
    // Test description
    QGroupBox* description_group_;
    QVBoxLayout* description_layout_;
    QLabel* description_text_;
    
    // Instructions
    QGroupBox* instructions_group_;
    QVBoxLayout* instructions_layout_;
    QTextEdit* instructions_text_;
    
    // G-code preview
    QGroupBox* gcode_group_;
    QVBoxLayout* gcode_layout_;
    QTextEdit* gcode_preview_;
    QPushButton* export_gcode_button_;
    QPushButton* send_to_printer_button_;
    
    // Measurement input (when test is complete)
    QGroupBox* measurement_group_;
    QGridLayout* measurement_layout_;
    std::vector<QDoubleSpinBox*> measurement_inputs_;
    QPushButton* analyze_results_button_;
    
    // Results display
    QGroupBox* results_group_;
    QVBoxLayout* results_layout_;
    QLabel* result_summary_;
    QLabel* accuracy_score_;
    QTextEdit* recommendations_;
    
    // Test state
    enum class TestState {
        NOT_STARTED,
        GENERATING,
        READY_TO_PRINT,
        PRINTING,
        AWAITING_MEASUREMENT,
        ANALYZING,
        COMPLETED,
        FAILED
    } current_state_ = TestState::NOT_STARTED;

public:
    explicit CalibrationTestWidget(const mako::post_processing::CalibrationTest& test_info, 
                                  QWidget* parent = nullptr);
    
    void setTestResult(const mako::post_processing::CalibrationResult& result);
    const mako::post_processing::CalibrationTest& getTestInfo() const { return test_info_; }
    const mako::post_processing::CalibrationResult& getResult() const { return result_; }
    
    bool isCompleted() const { return current_state_ == TestState::COMPLETED; }
    bool isPassed() const { return result_.passed; }

signals:
    void testStartRequested(const QString& test_name);
    void testCompleted(const QString& test_name, const mako::post_processing::CalibrationResult& result);
    void gcodeExportRequested(const QString& test_name, const QString& gcode);
    void sendToPrinterRequested(const QString& test_name, const QString& gcode);

private slots:
    void onStartTestClicked();
    void onViewResultsClicked();
    void onExportGcodeClicked();
    void onSendToPrinterClicked();
    void onAnalyzeResultsClicked();

private:
    void setupUI();
    void updateTestState(TestState new_state);
    void setupMeasurementInputs();
    void updateResultsDisplay();
    void applyTestWidgetStyling();
};

/**
 * @brief Calibration workflow manager with automated test sequencing
 */
class CalibrationWorkflowWidget : public QWidget {
    Q_OBJECT

private:
    std::unique_ptr<mako::post_processing::AdvancedCalibration> calibration_system_;
    std::unique_ptr<mako::post_processing::CalibrationWorkflow> workflow_;
    
    // Layout
    QVBoxLayout* main_layout_;
    
    // Workflow header
    QWidget* header_widget_;
    QHBoxLayout* header_layout_;
    QLabel* workflow_title_;
    QProgressBar* overall_progress_;
    QPushButton* start_workflow_button_;
    QPushButton* pause_workflow_button_;
    QPushButton* reset_workflow_button_;
    
    // Configuration
    QGroupBox* config_group_;
    QGridLayout* config_layout_;
    QComboBox* printer_profile_combo_;
    QComboBox* material_combo_;
    QDoubleSpinBox* nozzle_diameter_spin_;
    QCheckBox* auto_sequence_check_;
    QPushButton* generate_suite_button_;
    
    // Test sequence
    QGroupBox* sequence_group_;
    QVBoxLayout* sequence_layout_;
    QScrollArea* tests_scroll_;
    QWidget* tests_widget_;
    QVBoxLayout* tests_layout_;
    std::vector<std::unique_ptr<CalibrationTestWidget>> test_widgets_;
    
    // Current test indicator
    QLabel* current_test_label_;
    QProgressBar* current_test_progress_;
    
    // Results summary
    QGroupBox* summary_group_;
    QVBoxLayout* summary_layout_;
    QTableWidget* results_table_;
    QLabel* overall_score_label_;
    QPushButton* generate_report_button_;
    QPushButton* save_profile_button_;
    
    // Workflow state
    bool is_workflow_running_ = false;
    int current_test_index_ = 0;
    mako::post_processing::CalibrationReport final_report_;

public:
    explicit CalibrationWorkflowWidget(QWidget* parent = nullptr);
    
    void startWorkflow(const QString& printer_profile, const QString& material_type);
    void pauseWorkflow();
    void resetWorkflow();
    
    bool isWorkflowRunning() const { return is_workflow_running_; }
    const mako::post_processing::CalibrationReport& getFinalReport() const { return final_report_; }

signals:
    void workflowStarted();
    void workflowPaused();
    void workflowCompleted(const mako::post_processing::CalibrationReport& report);
    void testRequested(const QString& test_name);

private slots:
    void onStartWorkflowClicked();
    void onPauseWorkflowClicked();
    void onResetWorkflowClicked();
    void onGenerateSuiteClicked();
    void onTestCompleted(const QString& test_name, const mako::post_processing::CalibrationResult& result);
    void onGenerateReportClicked();
    void onSaveProfileClicked();

private:
    void setupUI();
    void setupConfigurationSection();
    void setupTestSequenceSection();
    void setupResultsSummarySection();
    void generateTestSuite();
    void advanceToNextTest();
    void updateOverallProgress();
    void updateResultsTable();
    void generateFinalReport();
    void applyWorkflowWidgetStyling();
};

/**
 * @brief Individual calibration test dialogs for detailed interaction
 */
class TestDetailDialog : public QDialog {
    Q_OBJECT

private:
    mako::post_processing::CalibrationTest test_info_;
    mako::post_processing::CalibrationResult result_;
    
    QVBoxLayout* main_layout_;
    QTabWidget* tabs_;
    
    // Test info tab
    QWidget* info_tab_;
    QVBoxLayout* info_layout_;
    QTextEdit* detailed_description_;
    QLabel* expected_result_;
    QTableWidget* parameters_table_;
    
    // G-code tab
    QWidget* gcode_tab_;
    QVBoxLayout* gcode_layout_;
    QTextEdit* gcode_viewer_;
    QPushButton* save_gcode_button_;
    QPushButton* print_button_;
    
    // Measurement tab
    QWidget* measurement_tab_;
    QVBoxLayout* measurement_layout_;
    QScrollArea* measurement_scroll_;
    QWidget* measurement_widget_;
    QGridLayout* measurement_grid_;
    std::vector<QDoubleSpinBox*> measurement_inputs_;
    QPushButton* analyze_button_;
    
    // Results tab
    QWidget* results_tab_;
    QVBoxLayout* results_layout_;
    QtCharts::QChartView* results_chart_;
    QTextEdit* analysis_text_;
    QLabel* pass_fail_status_;
    
    // Buttons
    QWidget* button_widget_;
    QHBoxLayout* button_layout_;
    QPushButton* close_button_;
    QPushButton* retry_button_;

public:
    explicit TestDetailDialog(const mako::post_processing::CalibrationTest& test_info, 
                             QWidget* parent = nullptr);
    
    void setTestResult(const mako::post_processing::CalibrationResult& result);

signals:
    void retryRequested();
    void measurementsEntered(const std::vector<double>& measurements);

private slots:
    void onAnalyzeClicked();
    void onRetryClicked();
    void onSaveGcodeClicked();
    void onPrintClicked();

private:
    void setupUI();
    void setupInfoTab();
    void setupGcodeTab();
    void setupMeasurementTab();
    void setupResultsTab();
    void updateResultsVisualization();
};

/**
 * @brief Comprehensive calibration interface with all professional features
 */
class CalibrationInterface : public QWidget {
    Q_OBJECT

private:
    std::unique_ptr<mako::post_processing::AdvancedCalibration> calibration_system_;
    
    // Main layout
    QVBoxLayout* main_layout_;
    
    // Header
    QWidget* header_widget_;
    QHBoxLayout* header_layout_;
    QLabel* title_label_;
    QComboBox* calibration_mode_combo_;
    QPushButton* help_button_;
    
    // Main content tabs
    QTabWidget* main_tabs_;
    
    // Quick calibration tab
    QWidget* quick_tab_;
    QVBoxLayout* quick_layout_;
    QScrollArea* quick_scroll_;
    CalibrationWorkflowWidget* workflow_widget_;
    
    // Advanced calibration tab
    QWidget* advanced_tab_;
    QVBoxLayout* advanced_layout_;
    QSplitter* advanced_splitter_;
    
    // Test selection panel
    QWidget* test_selection_panel_;
    QVBoxLayout* test_selection_layout_;
    QTreeWidget* test_tree_;
    QPushButton* run_selected_button_;
    QPushButton* run_all_button_;
    QCheckBox* auto_sequence_check_;
    
    // Test details panel
    QWidget* test_details_panel_;
    QVBoxLayout* test_details_layout_;
    QScrollArea* test_details_scroll_;
    std::vector<std::unique_ptr<CalibrationTestWidget>> individual_test_widgets_;
    
    // Results and analysis tab
    QWidget* results_tab_;
    QVBoxLayout* results_layout_;
    
    // Results header
    QWidget* results_header_;
    QHBoxLayout* results_header_layout_;
    QLabel* results_title_;
    QComboBox* results_filter_combo_;
    QPushButton* export_results_button_;
    QPushButton* compare_results_button_;
    
    // Results visualization
    QSplitter* results_splitter_;
    
    // Results table
    QTableWidget* results_table_;
    
    // Results charts
    QWidget* charts_widget_;
    QVBoxLayout* charts_layout_;
    QtCharts::QChartView* accuracy_chart_;
    QtCharts::QChartView* trend_chart_;
    
    // Settings and preferences tab
    QWidget* settings_tab_;
    QVBoxLayout* settings_layout_;
    
    // Calibration preferences
    QGroupBox* preferences_group_;
    QGridLayout* preferences_layout_;
    QCheckBox* auto_save_results_check_;
    QCheckBox* show_detailed_instructions_check_;
    QSpinBox* measurement_precision_spin_;
    QDoubleSpinBox* success_threshold_spin_;
    
    // Export/Import settings
    QGroupBox* export_import_group_;
    QHBoxLayout* export_import_layout_;
    QPushButton* export_settings_button_;
    QPushButton* import_settings_button_;
    QPushButton* reset_defaults_button_;
    
    // History and tracking
    std::vector<mako::post_processing::CalibrationResult> calibration_history_;
    
    // Current state
    QString current_printer_profile_;
    QString current_material_type_;

public:
    explicit CalibrationInterface(QWidget* parent = nullptr);
    ~CalibrationInterface();
    
    /**
     * @brief Start calibration workflow for specific printer/material
     */
    void startCalibration(const QString& printer_profile, const QString& material_type);
    
    /**
     * @brief Get calibration results for printer/material combination
     */
    std::vector<mako::post_processing::CalibrationResult> getCalibrationHistory(
        const QString& printer_profile, const QString& material_type) const;
    
    /**
     * @brief Apply optimized parameters to print parameter manager
     */
    void applyOptimizedParameters(const QString& printer_profile, const QString& material_type);

signals:
    void calibrationCompleted(const QString& printer_profile, const QString& material_type,
                             const mako::post_processing::CalibrationReport& report);
    void optimizedParametersAvailable(const std::unordered_map<std::string, double>& parameters);

private slots:
    void onCalibrationModeChanged(const QString& mode);
    void onTestSelectionChanged();
    void onRunSelectedClicked();
    void onRunAllClicked();
    void onWorkflowCompleted(const mako::post_processing::CalibrationReport& report);
    void onExportResultsClicked();
    void onCompareResultsClicked();
    void onExportSettingsClicked();
    void onImportSettingsClicked();
    void onResetDefaultsClicked();
    void onHelpClicked();

private:
    /**
     * @brief UI setup methods
     */
    void setupUI();
    void setupQuickCalibrationTab();
    void setupAdvancedCalibrationTab();
    void setupResultsTab();
    void setupSettingsTab();
    
    /**
     * @brief Test management
     */
    void populateTestTree();
    void createIndividualTestWidgets();
    void updateTestSelectionUI();
    
    /**
     * @brief Results management
     */
    void updateResultsTable();
    void updateResultsCharts();
    void saveCalibrationResults(const mako::post_processing::CalibrationReport& report);
    void loadCalibrationHistory();
    
    /**
     * @brief Settings management
     */
    void loadSettings();
    void saveSettings();
    void resetToDefaults();
    
    /**
     * @brief Export/Import
     */
    void exportResults(const QString& file_path);
    void exportSettings(const QString& file_path);
    void importSettings(const QString& file_path);
    
    /**
     * @brief Analysis and visualization
     */
    void generateAccuracyChart();
    void generateTrendChart();
    void showTestDetailDialog(const QString& test_name);
    
    /**
     * @brief Utility methods
     */
    void applyCalibrationInterfaceStyling();
    void showCalibrationHelp();
    void validateCalibrationSetup();
};

/**
 * @brief Calibration results comparison dialog
 */
class CalibrationComparisonDialog : public QDialog {
    Q_OBJECT

private:
    QVBoxLayout* layout_;
    
    // Selection controls
    QWidget* selection_widget_;
    QGridLayout* selection_layout_;
    QComboBox* profile1_combo_;
    QComboBox* material1_combo_;
    QComboBox* profile2_combo_;
    QComboBox* material2_combo_;
    QPushButton* compare_button_;
    
    // Comparison results
    QTabWidget* comparison_tabs_;
    
    // Summary comparison
    QWidget* summary_tab_;
    QTableWidget* summary_table_;
    
    // Detailed comparison
    QWidget* details_tab_;
    QtCharts::QChartView* comparison_chart_;
    
    // Recommendations
    QWidget* recommendations_tab_;
    QTextEdit* recommendations_text_;

public:
    explicit CalibrationComparisonDialog(QWidget* parent = nullptr);
    
    void setCalibrationResults(
        const mako::post_processing::CalibrationReport& report1,
        const mako::post_processing::CalibrationReport& report2
    );

private slots:
    void onCompareClicked();

private:
    void setupUI();
    void generateComparison();
};

} // namespace gui
} // namespace mako