/**
 * @file realtime_monitoring.hpp
 * @brief Real-time monitoring system for 3D print quality assessment
 *
 * Uses computer vision and machine learning to detect print defects
 */

#pragma once

#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <chrono>

// OpenCV dependencies - conditionally included
#ifdef HAVE_OPENCV
#include <opencv2/opencv.hpp>
#include <opencv2/dnn.hpp>
#endif

namespace turbo_snail {
namespace ai {

#ifdef HAVE_OPENCV

/**
 * Full OpenCV implementation of RealtimeMonitoring
 * This would contain the complete computer vision-based monitoring system
 */
class RealtimeMonitoring {
public:
    struct MonitoringConfig {
        // Camera configuration
        int camera_id = 0;
        cv::Size resolution = cv::Size(1920, 1080);
        double fps = 30.0;

        // Detection thresholds
        double defect_confidence_threshold = 0.7;
        double quality_score_threshold = 0.8;

        // Monitoring intervals
        std::chrono::milliseconds capture_interval = std::chrono::milliseconds(100);
        std::chrono::milliseconds analysis_interval = std::chrono::milliseconds(1000);

        // Alert configuration
        bool enable_alerts = true;
        double alert_threshold = 0.5;
    };

    struct PrintDefect {
        enum class Type {
            STRINGING,
            WARPING,
            LAYER_SHIFT,
            UNDER_EXTRUSION,
            OVER_EXTRUSION,
            SPAGHETTIING,
            BED_ADHESION_FAILURE,
            UNKNOWN
        };

        Type type;
        cv::Rect bounding_box;
        double confidence;
        std::chrono::system_clock::time_point timestamp;
        std::string description;
        cv::Mat defect_image;
    };

    struct QualityMetrics {
        double overall_score; // 0.0 to 1.0
        double layer_adhesion;
        double surface_finish;
        double dimensional_accuracy;
        double structural_integrity;
        std::vector<PrintDefect> detected_defects;
        std::chrono::system_clock::time_point timestamp;
    };

    struct MonitoringAlert {
        enum class Severity {
            LOW,
            MEDIUM,
            HIGH,
            CRITICAL
        };

        Severity severity;
        std::string message;
        PrintDefect defect;
        std::chrono::system_clock::time_point timestamp;
        std::function<void()> action_callback;
    };

    RealtimeMonitoring(const MonitoringConfig& config = MonitoringConfig());
    ~RealtimeMonitoring();

    // Core monitoring functions
    bool initialize();
    void start_monitoring();
    void stop_monitoring();
    bool is_monitoring() const;

    // Configuration
    void update_config(const MonitoringConfig& config);
    MonitoringConfig get_config() const;

    // Analysis functions
    QualityMetrics analyze_frame(const cv::Mat& frame);
    std::vector<PrintDefect> detect_defects(const cv::Mat& frame);
    double calculate_quality_score(const cv::Mat& frame);

    // Alert system
    void set_alert_callback(std::function<void(const MonitoringAlert&)> callback);
    void enable_alerts(bool enable);
    void set_alert_threshold(double threshold);

    // Calibration and training
    bool calibrate_with_reference(const cv::Mat& reference_image);
    bool train_defect_detector(const std::vector<std::pair<cv::Mat, PrintDefect::Type>>& training_data);

    // Data export
    bool save_monitoring_data(const std::string& filepath) const;
    bool load_monitoring_data(const std::string& filepath);

    // Statistics
    struct Statistics {
        size_t frames_processed = 0;
        size_t defects_detected = 0;
        double average_quality_score = 0.0;
        std::chrono::system_clock::time_point monitoring_start;
        std::chrono::system_clock::time_point monitoring_end;
    };

    Statistics get_statistics() const;

private:
    MonitoringConfig config_;
    Statistics stats_;
    std::function<void(const MonitoringAlert&)> alert_callback_;

    // OpenCV-specific members would go here
    // cv::VideoCapture capture_;
    // cv::dnn::Net defect_detector_;
    // etc.
};

#else

// Stub implementation for systems without OpenCV
#include "realtime_monitoring_stubs.hpp"

#endif // HAVE_OPENCV

} // namespace ai
} // namespace turbo_snail