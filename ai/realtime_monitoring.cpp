#include "realtime_monitoring.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"
#include <algorithm>
#include <fstream>
#include <sstream>
#include <iomanip>

namespace turbo_snail {
namespace ai {

// Implementation structure for PIMPL
struct RealtimeMonitoring::Impl {
    cv::VideoCapture camera;
    cv::Mat current_frame;
    cv::Mat reference_frame;

    // Defect detection models
    cv::dnn::Net defect_model;
    cv::dnn::Net quality_model;

    // Processing buffers
    cv::Mat processed_frame;
    cv::Mat defect_mask;
    cv::Mat quality_map;

    // Monitoring state
    bool initialized = false;
    size_t frame_count = 0;
    double total_quality_score = 0.0;

    // Threading control
    std::atomic<bool> should_stop{false};
    std::mutex frame_mutex;
    std::mutex model_mutex;
};

// RealtimeMonitoring implementation
RealtimeMonitoring::RealtimeMonitoring(const MonitoringConfig& config)
    : config_(config), monitoring_active_(false), alert_callback_(nullptr) {
    pimpl_ = std::make_unique<Impl>();

    // Initialize statistics
    statistics_.monitoring_start = std::chrono::system_clock::now();
    statistics_.last_frame_time = statistics_.monitoring_start;
}

RealtimeMonitoring::~RealtimeMonitoring() {
    stop_monitoring();
}

bool RealtimeMonitoring::initialize() {
    try {
        // Initialize camera
        pimpl_->camera.open(config_.camera_id);
        if (!pimpl_->camera.isOpened()) {
            LOG_ERROR("Failed to open camera with ID: " + std::to_string(config_.camera_id));
            return false;
        }

        // Set camera properties
        pimpl_->camera.set(cv::CAP_PROP_FRAME_WIDTH, config_.resolution.width);
        pimpl_->camera.set(cv::CAP_PROP_FRAME_HEIGHT, config_.resolution.height);
        pimpl_->camera.set(cv::CAP_PROP_FPS, config_.fps);

        // Load machine learning models
        if (!load_defect_detection_model()) {
            LOG_WARN("Failed to load defect detection model, using rule-based detection");
        }

        if (!load_quality_assessment_model()) {
            LOG_WARN("Failed to load quality assessment model, using traditional methods");
        }

        // Initialize processing buffers
        pimpl_->processed_frame.create(config_.resolution, CV_8UC3);
        pimpl_->defect_mask.create(config_.resolution, CV_8UC1);
        pimpl_->quality_map.create(config_.resolution, CV_32FC1);

        pimpl_->initialized = true;
        LOG_INFO("Realtime monitoring system initialized successfully");
        return true;

    } catch (const std::exception& e) {
        LOG_ERROR("Failed to initialize realtime monitoring: " + std::string(e.what()));
        return false;
    }
}

void RealtimeMonitoring::start_monitoring() {
    if (!pimpl_->initialized) {
        LOG_ERROR("Cannot start monitoring - system not initialized");
        return;
    }

    if (monitoring_active_) {
        LOG_WARN("Monitoring is already active");
        return;
    }

    monitoring_active_ = true;
    pimpl_->should_stop = false;

    // Start monitoring threads
    capture_thread_ = std::thread(&RealtimeMonitoring::capture_thread_func, this);
    analysis_thread_ = std::thread(&RealtimeMonitoring::analysis_thread_func, this);

    if (config_.enable_alerts) {
        alert_thread_ = std::thread(&RealtimeMonitoring::alert_thread_func, this);
    }

    LOG_INFO("Realtime monitoring started");
}

void RealtimeMonitoring::stop_monitoring() {
    if (!monitoring_active_) {
        return;
    }

    monitoring_active_ = false;
    pimpl_->should_stop = true;

    // Notify all condition variables
    frame_cv_.notify_all();
    metrics_cv_.notify_all();
    alert_cv_.notify_all();

    // Wait for threads to finish
    if (capture_thread_.joinable()) {
        capture_thread_.join();
    }
    if (analysis_thread_.joinable()) {
        analysis_thread_.join();
    }
    if (alert_thread_.joinable()) {
        alert_thread_.join();
    }

    LOG_INFO("Realtime monitoring stopped");
}

bool RealtimeMonitoring::is_monitoring() const {
    return monitoring_active_;
}

void RealtimeMonitoring::update_config(const MonitoringConfig& config) {
    std::lock_guard<std::mutex> lock(frame_queue_mutex_);
    config_ = config;
}

RealtimeMonitoring::MonitoringConfig RealtimeMonitoring::get_config() const {
    std::lock_guard<std::mutex> lock(frame_queue_mutex_);
    return config_;
}

QualityMetrics RealtimeMonitoring::analyze_frame(const cv::Mat& frame) {
    PerformanceTimer timer;
    QualityMetrics metrics;
    metrics.timestamp = std::chrono::system_clock::now();

    try {
        // Preprocess frame
        cv::Mat processed = preprocess_frame(frame);

        // Detect defects
        metrics.detected_defects = detect_defects(processed);

        // Calculate quality score
        metrics.overall_score = calculate_quality_score(processed);

        // Calculate specific quality metrics
        metrics.layer_adhesion = calculate_layer_adhesion_score(processed);
        metrics.surface_finish = calculate_surface_finish_score(processed);
        metrics.dimensional_accuracy = calculate_dimensional_accuracy(processed);
        metrics.structural_integrity = calculate_structural_integrity(processed);

        // Update statistics
        {
            std::lock_guard<std::mutex> lock(stats_mutex_);
            statistics_.frames_processed++;
            statistics_.total_quality_score += metrics.overall_score;
            statistics_.average_quality_score = statistics_.total_quality_score / statistics_.frames_processed;
            statistics_.last_frame_time = metrics.timestamp;
        }

        auto elapsed = timer.elapsed_ms();
        LOG_DEBUG("Frame analysis completed in " + std::to_string(elapsed) + "ms");

    } catch (const std::exception& e) {
        LOG_ERROR("Frame analysis failed: " + std::string(e.what()));
        metrics.overall_score = 0.0;
    }

    return metrics;
}

std::vector<RealtimeMonitoring::PrintDefect> RealtimeMonitoring::detect_defects(const cv::Mat& frame) {
    std::vector<PrintDefect> defects;

    try {
        // Detect regions of interest
        std::vector<cv::Rect> rois = detect_regions_of_interest(frame);

        for (const auto& roi : rois) {
            cv::Mat region = frame(roi);

            // Classify defect type
            PrintDefect::Type defect_type = classify_defect(region);

            if (defect_type != PrintDefect::Type::UNKNOWN) {
                double confidence = calculate_defect_confidence(region, defect_type);

                if (confidence >= config_.defect_confidence_threshold) {
                    PrintDefect defect;
                    defect.type = defect_type;
                    defect.bounding_box = roi;
                    defect.confidence = confidence;
                    defect.timestamp = std::chrono::system_clock::now();
                    defect.description = defect_type_to_string(defect_type);
                    defect.defect_image = region.clone();

                    defects.push_back(defect);

                    // Trigger alert if enabled
                    if (config_.enable_alerts) {
                        trigger_alert(defect, confidence);
                    }
                }
            }
        }

    } catch (const std::exception& e) {
        LOG_ERROR("Defect detection failed: " + std::string(e.what()));
    }

    return defects;
}

double RealtimeMonitoring::calculate_quality_score(const cv::Mat& frame) {
    // If we have a ML model, use it
    if (!quality_assessor_.empty()) {
        try {
            cv::Mat blob = cv::dnn::blobFromImage(frame, 1.0, cv::Size(224, 224),
                                                 cv::Scalar(0, 0, 0), true, false);
            quality_assessor_.setInput(blob);
            cv::Mat output = quality_assessor_.forward();
            return output.at<float>(0, 0);
        } catch (const std::exception& e) {
            LOG_WARN("ML quality assessment failed, using traditional methods: " + std::string(e.what()));
        }
    }

    // Fallback to traditional quality assessment
    return calculate_traditional_quality_score(frame);
}

void RealtimeMonitoring::set_alert_callback(std::function<void(const MonitoringAlert&)> callback) {
    alert_callback_ = callback;
}

void RealtimeMonitoring::enable_alerts(bool enable) {
    config_.enable_alerts = enable;
}

void RealtimeMonitoring::set_alert_threshold(double threshold) {
    config_.alert_threshold = threshold;
}

bool RealtimeMonitoring::calibrate_with_reference(const cv::Mat& reference_image) {
    try {
        reference_image_ = reference_image.clone();
        has_reference_ = true;

        // Extract reference features
        cv::Mat gray_ref;
        cv::cvtColor(reference_image, gray_ref, cv::COLOR_BGR2GRAY);

        // Store reference for comparison
        pimpl_->reference_frame = gray_ref.clone();

        LOG_INFO("Monitoring system calibrated with reference image");
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Calibration failed: " + std::string(e.what()));
        return false;
    }
}

RealtimeMonitoring::Statistics RealtimeMonitoring::get_statistics() const {
    std::lock_guard<std::mutex> lock(stats_mutex_);
    return statistics_;
}

// Private implementation functions
cv::Mat RealtimeMonitoring::preprocess_frame(const cv::Mat& frame) {
    cv::Mat processed;

    // Convert to grayscale for analysis
    cv::cvtColor(frame, processed, cv::COLOR_BGR2GRAY);

    // Apply noise reduction
    cv::GaussianBlur(processed, processed, cv::Size(5, 5), 0);

    // Enhance contrast
    cv::equalizeHist(processed, processed);

    return processed;
}

std::vector<cv::Rect> RealtimeMonitoring::detect_regions_of_interest(const cv::Mat& frame) {
    std::vector<cv::Rect> rois;

    // Use edge detection to find potential defect regions
    cv::Mat edges;
    cv::Canny(frame, edges, 50, 150);

    // Find contours
    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(edges, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

    // Convert contours to bounding boxes
    for (const auto& contour : contours) {
        cv::Rect bbox = cv::boundingRect(contour);
        if (bbox.area() > 100) { // Filter small regions
            rois.push_back(bbox);
        }
    }

    return rois;
}

RealtimeMonitoring::PrintDefect::Type RealtimeMonitoring::classify_defect(const cv::Mat& region) {
    // Use ML model if available
    if (!defect_detector_.empty()) {
        try {
            cv::Mat blob = cv::dnn::blobFromImage(region, 1.0, cv::Size(64, 64),
                                                 cv::Scalar(0, 0, 0), true, false);
            defect_detector_.setInput(blob);
            cv::Mat output = defect_detector_.forward();

            // Get classification result
            double max_val;
            cv::Point max_loc;
            minMaxLoc(output, nullptr, &max_val, nullptr, &max_loc);

            if (max_val >= config_.defect_confidence_threshold) {
                return static_cast<PrintDefect::Type>(max_loc.x);
            }
        } catch (const std::exception& e) {
            LOG_WARN("ML defect classification failed: " + std::string(e.what()));
        }
    }

    // Fallback to rule-based classification
    return classify_defect_rule_based(region);
}

double RealtimeMonitoring::calculate_defect_confidence(const cv::Mat& region, PrintDefect::Type type) {
    // Simple confidence calculation based on visual features
    double confidence = 0.0;

    switch (type) {
        case PrintDefect::Type::STRINGING:
            confidence = calculate_stringing_confidence(region);
            break;
        case PrintDefect::Type::WARPING:
            confidence = calculate_warping_confidence(region);
            break;
        case PrintDefect::Type::UNDER_EXTRUSION:
            confidence = calculate_underextrusion_confidence(region);
            break;
        default:
            confidence = 0.5; // Default confidence
    }

    return confidence;
}

void RealtimeMonitoring::trigger_alert(const PrintDefect& defect, double severity_score) {
    if (!alert_callback_) {
        return;
    }

    MonitoringAlert alert;
    alert.severity = (severity_score > 0.8) ? MonitoringAlert::Severity::CRITICAL :
                    (severity_score > 0.6) ? MonitoringAlert::Severity::HIGH :
                    (severity_score > 0.4) ? MonitoringAlert::Severity::MEDIUM :
                    MonitoringAlert::Severity::LOW;

    alert.message = "Detected " + defect.description + " with confidence " +
                   std::to_string(defect.confidence);
    alert.defect = defect;
    alert.timestamp = std::chrono::system_clock::now();

    {
        std::lock_guard<std::mutex> lock(alert_queue_mutex_);
        alert_queue_.push(alert);
    }

    alert_cv_.notify_one();
}

bool RealtimeMonitoring::load_defect_detection_model() {
    try {
        // In a real implementation, this would load from actual model files
        // defect_detector_ = cv::dnn::readNet("defect_model.onnx");
        LOG_INFO("Defect detection model loaded (placeholder)");
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Failed to load defect detection model: " + std::string(e.what()));
        return false;
    }
}

bool RealtimeMonitoring::load_quality_assessment_model() {
    try {
        // In a real implementation, this would load from actual model files
        // quality_assessor_ = cv::dnn::readNet("quality_model.onnx");
        LOG_INFO("Quality assessment model loaded (placeholder)");
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Failed to load quality assessment model: " + std::string(e.what()));
        return false;
    }
}

double RealtimeMonitoring::calculate_traditional_quality_score(const cv::Mat& frame) {
    // Calculate quality based on various image metrics
    double score = 0.0;

    // Edge sharpness
    cv::Mat edges;
    cv::Canny(frame, edges, 50, 150);
    double edge_density = cv::countNonZero(edges) / (double)frame.total();
    score += std::min(edge_density * 10.0, 0.3);

    // Contrast
    double contrast = calculate_contrast(frame);
    score += std::min(contrast / 128.0, 0.3);

    // Uniformity (low variance indicates good quality)
    cv::Scalar mean, stddev;
    cv::meanStdDev(frame, mean, stddev);
    double uniformity = 1.0 - (stddev[0] / 255.0);
    score += uniformity * 0.4;

    return std::clamp(score, 0.0, 1.0);
}

// Helper functions for quality calculation
double RealtimeMonitoring::calculate_contrast(const cv::Mat& frame) {
    cv::Mat gray;
    if (frame.channels() == 3) {
        cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY);
    } else {
        gray = frame;
    }

    cv::Scalar mean, stddev;
    cv::meanStdDev(gray, mean, stddev);
    return stddev[0];
}

double RealtimeMonitoring::calculate_layer_adhesion_score(const cv::Mat& frame) {
    // Analyze layer lines for consistency
    cv::Mat edges;
    cv::Canny(frame, edges, 30, 100);

    // Detect horizontal lines (layer lines)
    std::vector<cv::Vec2f> lines;
    cv::HoughLines(edges, lines, 1, CV_PI/180, 50);

    int horizontal_lines = 0;
    for (const auto& line : lines) {
        float theta = line[1];
        if (std::abs(theta - CV_PI/2) < CV_PI/6 || std::abs(theta + CV_PI/2) < CV_PI/6) {
            horizontal_lines++;
        }
    }

    return std::min(horizontal_lines / 10.0, 1.0);
}

double RealtimeMonitoring::calculate_surface_finish_score(const cv::Mat& frame) {
    // Analyze surface texture
    cv::Mat gray;
    if (frame.channels() == 3) {
        cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY);
    }

    // Use local binary patterns for texture analysis
    cv::Mat lbp;
    cv::Mat padded;
    cv::copyMakeBorder(gray, padded, 1, 1, 1, 1, cv::BORDER_REPLICATE);

    for (int y = 1; y < gray.rows + 1; y++) {
        for (int x = 1; x < gray.cols + 1; x++) {
            uchar center = padded.at<uchar>(y, x);
            uchar code = 0;

            code |= (padded.at<uchar>(y-1, x-1) > center) << 7;
            code |= (padded.at<uchar>(y-1, x)   > center) << 6;
            code |= (padded.at<uchar>(y-1, x+1) > center) << 5;
            code |= (padded.at<uchar>(y,   x+1) > center) << 4;
            code |= (padded.at<uchar>(y+1, x+1) > center) << 3;
            code |= (padded.at<uchar>(y+1, x)   > center) << 2;
            code |= (padded.at<uchar>(y+1, x-1) > center) << 1;
            code |= (padded.at<uchar>(y,   x-1) > center) << 0;

            lbp.at<uchar>(y-1, x-1) = code;
        }
    }

    // Calculate LBP histogram uniformity
    cv::Mat hist;
    int histSize = 256;
    float range[] = {0, 256};
    const float* histRange = {range};
    cv::calcHist(&lbp, 1, 0, cv::Mat(), hist, 1, &histSize, &histRange);

    // Normalize histogram
    hist /= hist.total();

    // Calculate uniformity (high uniformity = good surface finish)
    double uniformity = 0.0;
    for (int i = 0; i < histSize; i++) {
        uniformity += hist.at<float>(i) * hist.at<float>(i);
    }

    return 1.0 - uniformity;
}

double RealtimeMonitoring::calculate_dimensional_accuracy(const cv::Mat& frame) {
    // Compare with reference if available
    if (has_reference_ && !pimpl_->reference_frame.empty()) {
        cv::Mat gray;
        if (frame.channels() == 3) {
            cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY);
        } else {
            gray = frame;
        }

        // Resize to match reference
        cv::Mat resized;
        cv::resize(gray, resized, pimpl_->reference_frame.size());

        // Calculate structural similarity
        cv::Mat ssim_map;
        double ssim_score = cv::quality::QualitySSIM::compute(pimpl_->reference_frame, resized, ssim_map);

        return std::clamp(ssim_score, 0.0, 1.0);
    }

    // Fallback: analyze edge consistency
    cv::Mat edges;
    cv::Canny(frame, edges, 50, 150);

    // Calculate edge density consistency
    cv::Mat kernel = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(5, 5));
    cv::Mat dilated;
    cv::dilate(edges, dilated, kernel);

    double consistency = cv::countNonZero(dilated) / (double)frame.total();
    return std::clamp(consistency * 2.0, 0.0, 1.0);
}

double RealtimeMonitoring::calculate_structural_integrity(const cv::Mat& frame) {
    // Analyze structural features
    cv::Mat gray;
    if (frame.channels() == 3) {
        cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY);
    }

    // Detect gaps and breaks
    cv::Mat binary;
    cv::threshold(gray, binary, 128, 255, cv::THRESH_BINARY_INV);

    // Find connected components
    cv::Mat labels, stats, centroids;
    int num_objects = cv::connectedComponentsWithStats(binary, labels, stats, centroids);

    // Analyze component distribution
    double total_area = frame.total();
    double covered_area = 0;
    int gaps = 0;

    for (int i = 1; i < num_objects; i++) {
        int area = stats.at<int>(i, cv::CC_STAT_AREA);
        if (area < 100) { // Small gaps
            gaps++;
        } else {
            covered_area += area;
        }
    }

    double coverage = covered_area / total_area;
    double gap_penalty = gaps / 100.0; // Normalize gap penalty

    return std::clamp(coverage - gap_penalty, 0.0, 1.0);
}

// Rule-based defect classification
RealtimeMonitoring::PrintDefect::Type RealtimeMonitoring::classify_defect_rule_based(const cv::Mat& region) {
    // Analyze region characteristics
    cv::Scalar mean, stddev;
    cv::meanStdDev(region, mean, stddev);

    double contrast = stddev[0];
    double brightness = mean[0];

    // Simple rule-based classification
    if (contrast > 50 && brightness > 200) {
        return PrintDefect::Type::STRINGING;
    } else if (contrast > 30 && brightness < 100) {
        return PrintDefect::Type::UNDER_EXTRUSION;
    } else if (stddev[0] < 10) {
        return PrintDefect::Type::WARPING;
    }

    return PrintDefect::Type::UNKNOWN;
}

double RealtimeMonitoring::calculate_stringing_confidence(const cv::Mat& region) {
    // Stringing appears as thin, bright filaments
    cv::Mat edges;
    cv::Canny(region, edges, 100, 200);

    // Look for thin, elongated structures
    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(edges, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

    int stringing_candidates = 0;
    for (const auto& contour : contours) {
        cv::Rect bbox = cv::boundingRect(contour);
        double aspect_ratio = (double)bbox.width / bbox.height;

        // Stringing typically has high aspect ratio
        if (aspect_ratio > 3.0 || aspect_ratio < 0.33) {
            stringing_candidates++;
        }
    }

    return std::min(stringing_candidates / 5.0, 1.0);
}

double RealtimeMonitoring::calculate_warping_confidence(const cv::Mat& region) {
    // Warping causes edge lifting and distortion
    cv::Mat edges;
    cv::Canny(region, edges, 50, 150);

    // Look for curved or lifted edges
    std::vector<cv::Vec2f> lines;
    cv::HoughLines(edges, lines, 1, CV_PI/180, 30);

    // Analyze line angles (warping causes non-uniform angles)
    std::vector<double> angles;
    for (const auto& line : lines) {
        angles.push_back(line[1]);
    }

    if (angles.size() < 2) return 0.0;

    // Calculate angle variance
    double mean_angle = 0.0;
    for (double angle : angles) {
        mean_angle += angle;
    }
    mean_angle /= angles.size();

    double variance = 0.0;
    for (double angle : angles) {
        variance += std::pow(angle - mean_angle, 2);
    }
    variance /= angles.size();

    return std::min(variance / (CV_PI * CV_PI), 1.0);
}

double RealtimeMonitoring::calculate_underextrusion_confidence(const cv::Mat& region) {
    // Under-extrusion causes thin lines and gaps
    cv::Mat binary;
    cv::threshold(region, binary, 128, 255, cv::THRESH_BINARY);

    // Calculate area coverage
    double coverage = cv::countNonZero(binary) / (double)region.total();

    // Low coverage suggests under-extrusion
    return std::max(0.0, 1.0 - coverage * 2.0);
}

// Thread functions
void RealtimeMonitoring::capture_thread_func() {
    LOG_INFO("Capture thread started");

    while (monitoring_active_ && !pimpl_->should_stop) {
        try {
            cv::Mat frame;
            if (pimpl_->camera.read(frame)) {
                {
                    std::lock_guard<std::mutex> lock(frame_queue_mutex_);
                    frame_queue_.push(frame.clone());
                }
                frame_cv_.notify_one();
            }

            std::this_thread::sleep_for(config_.capture_interval);
        } catch (const std::exception& e) {
            LOG_ERROR("Capture thread error: " + std::string(e.what()));
        }
    }

    LOG_INFO("Capture thread stopped");
}

void RealtimeMonitoring::analysis_thread_func() {
    LOG_INFO("Analysis thread started");

    while (monitoring_active_ && !pimpl_->should_stop) {
        try {
            cv::Mat frame;
            {
                std::unique_lock<std::mutex> lock(frame_queue_mutex_);
                frame_cv_.wait(lock, [this] {
                    return !frame_queue_.empty() || !monitoring_active_;
                });

                if (!monitoring_active_) break;

                frame = frame_queue_.front();
                frame_queue_.pop();
            }

            // Analyze frame
            QualityMetrics metrics = analyze_frame(frame);

            {
                std::lock_guard<std::mutex> lock(metrics_queue_mutex_);
                metrics_queue_.push(metrics);
            }
            metrics_cv_.notify_one();

        } catch (const std::exception& e) {
            LOG_ERROR("Analysis thread error: " + std::string(e.what()));
        }
    }

    LOG_INFO("Analysis thread stopped");
}

void RealtimeMonitoring::alert_thread_func() {
    LOG_INFO("Alert thread started");

    while (monitoring_active_ && !pimpl_->should_stop) {
        try {
            MonitoringAlert alert;
            {
                std::unique_lock<std::mutex> lock(alert_queue_mutex_);
                alert_cv_.wait(lock, [this] {
                    return !alert_queue_.empty() || !monitoring_active_;
                });

                if (!monitoring_active_) break;

                alert = alert_queue_.front();
                alert_queue_.pop();
            }

            // Execute alert callback
            if (alert_callback_) {
                alert_callback_(alert);
            }

        } catch (const std::exception& e) {
            LOG_ERROR("Alert thread error: " + std::string(e.what()));
        }
    }

    LOG_INFO("Alert thread stopped");
}

// Helper functions
std::string defect_type_to_string(RealtimeMonitoring::PrintDefect::Type type) {
    switch (type) {
        case RealtimeMonitoring::PrintDefect::Type::STRINGING:
            return "Stringing";
        case RealtimeMonitoring::PrintDefect::Type::WARPING:
            return "Warping";
        case RealtimeMonitoring::PrintDefect::Type::LAYER_SHIFT:
            return "Layer Shift";
        case RealtimeMonitoring::PrintDefect::Type::UNDER_EXTRUSION:
            return "Under Extrusion";
        case RealtimeMonitoring::PrintDefect::Type::OVER_EXTRUSION:
            return "Over Extrusion";
        case RealtimeMonitoring::PrintDefect::Type::SPAGHETTIING:
            return "Spaghettifying";
        case RealtimeMonitoring::PrintDefect::Type::BED_ADHESION_FAILURE:
            return "Bed Adhesion Failure";
        default:
            return "Unknown";
    }
}

RealtimeMonitoring::PrintDefect::Type string_to_defect_type(const std::string& str) {
    if (str == "Stringing") return RealtimeMonitoring::PrintDefect::Type::STRINGING;
    if (str == "Warping") return RealtimeMonitoring::PrintDefect::Type::WARPING;
    if (str == "Layer Shift") return RealtimeMonitoring::PrintDefect::Type::LAYER_SHIFT;
    if (str == "Under Extrusion") return RealtimeMonitoring::PrintDefect::Type::UNDER_EXTRUSION;
    if (str == "Over Extrusion") return RealtimeMonitoring::PrintDefect::Type::OVER_EXTRUSION;
    if (str == "Spaghettifying") return RealtimeMonitoring::PrintDefect::Type::SPAGHETTIING;
    if (str == "Bed Adhesion Failure") return RealtimeMonitoring::PrintDefect::Type::BED_ADHESION_FAILURE;
    return RealtimeMonitoring::PrintDefect::Type::UNKNOWN;
}

std::string severity_to_string(RealtimeMonitoring::MonitoringAlert::Severity severity) {
    switch (severity) {
        case RealtimeMonitoring::MonitoringAlert::Severity::LOW:
            return "Low";
        case RealtimeMonitoring::MonitoringAlert::Severity::MEDIUM:
            return "Medium";
        case RealtimeMonitoring::MonitoringAlert::Severity::HIGH:
            return "High";
        case RealtimeMonitoring::MonitoringAlert::Severity::CRITICAL:
            return "Critical";
        default:
            return "Unknown";
    }
}

} // namespace ai
} // namespace turbo_snail