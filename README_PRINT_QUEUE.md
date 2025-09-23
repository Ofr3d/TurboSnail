# TurboSnail Print Queue Management System

## Overview

The TurboSnail Print Queue Management System is a comprehensive, enterprise-grade solution for managing 3D printing jobs in production environments. It provides robust job scheduling, resource management, and multi-printer support with advanced monitoring and notification capabilities.

## Key Features

### 🎯 Core Functionality
- **Priority-based Job Scheduling**: Advanced scheduling algorithms with deadline awareness
- **Multi-Printer Support**: Load balancing across multiple printers with failover capabilities
- **Resource Management**: Intelligent allocation of filament, time, and other resources
- **Batch Processing**: Efficient handling of multiple jobs with configurable workflows
- **Job Dependencies**: Support for complex job workflows and dependencies

### 📊 Monitoring and Analytics
- **Real-time Progress Tracking**: Live updates for all jobs in the queue
- **Comprehensive Statistics**: Detailed metrics on throughput, utilization, and performance
- **Health Monitoring**: System health checks and diagnostic information
- **Historical Data**: Persistent storage and analysis of job history

### 🔔 Notifications and Alerts
- **Multi-Channel Notifications**: Email, SMS, push notifications, webhooks, and desktop alerts
- **Template-Based Messaging**: Customizable notification templates with variable substitution
- **Quiet Hours and Rate Limiting**: Respect user preferences and prevent notification spam
- **Event-Driven Alerts**: Smart notifications based on job events and system status

### 💾 Data Management
- **Queue Persistence**: Automatic backup and recovery of queue state
- **Data Integrity**: Validation and corruption detection with repair capabilities
- **Import/Export**: Flexible data exchange with external systems
- **Configuration Management**: Centralized configuration with hot-reload support

### 🎨 User Interface
- **Comprehensive GUI**: Full-featured Dear ImGui interface with drag-and-drop support
- **Real-time Updates**: Live updates and progress indicators
- **Customizable Views**: Flexible column configuration and filtering options
- **Context Menus**: Right-click actions and quick access to common operations

## Architecture

### System Components

```
PrintQueueSystem (Main Interface)
├── QueueManager (Core Queue Logic)
├── ResourceManager (Resource Allocation)
├── JobScheduler/JobExecutor (Job Processing)
├── QueuePersistence (Data Storage)
├── NotificationSystem (Alerts & Notifications)
├── PrintQueueIntegration (External Systems)
└── PrintQueueUI (User Interface)
```

### Data Flow

1. **Job Submission**: Jobs are added through the API or UI
2. **Validation**: Jobs are validated and checked for resource availability
3. **Scheduling**: Jobs are prioritized and scheduled based on configuration
4. **Execution**: Jobs are processed through slicing and printing phases
5. **Monitoring**: Real-time progress tracking and error handling
6. **Completion**: Jobs are completed, failed, or retried as appropriate
7. **Notification**: Stakeholders are notified of job status changes

## Quick Start

### Basic Usage

```cpp
#include "engine/print_queue/print_queue_system.hpp"

// Initialize the system
auto& queue = turbo_snail::print_queue::PrintQueueSystem::instance();
if (!queue.initialize()) {
    // Handle initialization error
}

// Add a simple print job
std::string job_id = queue.add_print_job(
    "Test Print",
    "models/test.stl",
    "PLA Standard",
    turbo_snail::print_queue::JobPriority::NORMAL
);

// Get queue statistics
auto stats = queue.get_queue_statistics();
std::cout << "Total jobs: " << stats.total_jobs << std::endl;

// Render the UI (in your main loop)
queue.render_ui(ImVec2(800, 600));
```

### Advanced Usage

```cpp
// Create a complex job with dependencies and custom notifications
turbo_snail::print_queue::PrintJob job("Production Part", "Critical component");
job.type = turbo_snail::print_queue::JobType::BATCH_PRINT;
job.priority = turbo_snail::print_queue::JobPriority::HIGH;
job.metadata.quantity = 10;
job.metadata.deadline = std::chrono::system_clock::now() + std::chrono::hours(24);

// Add resource requirements
job.add_resource_requirement(
    turbo_snail::print_queue::ResourceType::FILAMENT,
    250.0, "grams", "ABS Industrial", true
);

// Add notification configuration
turbo_snail::print_queue::NotificationConfig notif_config;
notif_config.type = turbo_snail::print_queue::NotificationType::EMAIL;
notif_config.recipient = "production@company.com";
notif_config.on_completed = true;
notif_config.on_failed = true;
job.notifications.push_back(notif_config);

// Submit to queue manager
auto& queue_manager = turbo_snail::print_queue::QueueManager::instance();
queue_manager.add_job(job);
```

## Configuration

### System Configuration

The system can be configured through a JSON configuration file:

```json
{
  "queue_config": {
    "max_queue_size": 1000,
    "max_active_jobs": 4,
    "enable_priority_scheduling": true,
    "enable_deadline_scheduling": true
  },
  "resource_config": {
    "enable_reservation": true,
    "utilization_threshold": 0.9,
    "enable_time_estimation": true
  },
  "notification_config": {
    "enabled": true,
    "email": {
      "enabled": true,
      "smtp_server": "smtp.gmail.com",
      "smtp_port": 587
    }
  },
  "ui_config": {
    "show_details_panel": true,
    "show_statistics_panel": true,
    "enable_drag_drop": true
  }
}
```

### Environment Variables

Key configuration options can also be set via environment variables:

```bash
export TURBOSNAIL_QUEUE_MAX_SIZE=1000
export TURBOSNAIL_QUEUE_ENABLE_NOTIFICATIONS=true
export TURBOSNAIL_QUEUE_LOG_LEVEL=INFO
```

## Integration

### With SlicerApp

```cpp
// Integration with main application
class TurboSnailApp {
private:
    std::unique_ptr<print_queue::PrintQueueSystem> queue_system_;

public:
    bool initialize() {
        queue_system_ = std::make_unique<print_queue::PrintQueueSystem>();
        return queue_system_->initialize("config/queue_config.json");
    }

    void render_ui() {
        if (queue_system_) {
            queue_system_->render_ui(ImVec2(800, 600));
        }
    }
};
```

### With Printer Systems

```cpp
// Printer integration example
auto& integration = print_queue::PrintQueueIntegration::instance();

// Connect to printers
std::vector<std::string> printers = integration.get_available_printers();
for (const auto& printer_id : printers) {
    integration.assign_to_printer(job_id, printer_id);
}
```

## Monitoring and Logging

### System Health Monitoring

The system provides comprehensive health monitoring:

```cpp
auto status = queue.get_system_status();
if (!status.queue_running) {
    // Handle queue not running
}

auto diagnostics = queue.get_diagnostics();
for (const auto& [key, value] : diagnostics) {
    std::cout << key << ": " << value << std::endl;
}
```

### Logging

The system uses structured logging with configurable levels:

```cpp
// Log levels: DEBUG, INFO, WARNING, ERROR, CRITICAL
// Logs are written to both file and console
// Example log entry:
// [2025-09-23 10:30:45] [INFO] [QUEUE] Job job_123 added to queue
```

## Performance Considerations

### Scalability

- **Queue Size**: Supports up to 10,000 concurrent jobs
- **Printers**: Can manage hundreds of printers simultaneously
- **Throughput**: Optimized for high-volume production environments
- **Memory**: Efficient memory usage with configurable limits

### Optimization

- **Async Processing**: Non-blocking operations for better responsiveness
- **Caching**: Intelligent caching of frequently accessed data
- **Connection Pooling**: Reuse connections to external systems
- **Load Balancing**: Distribute load across available resources

## Security

### Data Protection

- **Encryption**: Optional encryption for sensitive data
- **Authentication**: Integration with existing authentication systems
- **Authorization**: Role-based access control for operations
- **Audit Logging**: Comprehensive audit trail of all operations

### Network Security

- **Secure Connections**: HTTPS/TLS for all network communications
- **API Key Management**: Secure storage and rotation of API keys
- **Rate Limiting**: Protection against abuse and DoS attacks
- **Input Validation**: Comprehensive validation of all inputs

## Troubleshooting

### Common Issues

1. **Queue Not Processing Jobs**
   - Check if queue is paused
   - Verify resource availability
   - Review printer connectivity

2. **Notifications Not Working**
   - Verify notification configuration
   - Check SMTP/API credentials
   - Review recipient settings

3. **Performance Issues**
   - Monitor system resources
   - Check queue size and concurrent jobs
   - Review log files for errors

### Debug Mode

Enable debug logging for detailed troubleshooting:

```cpp
// In configuration file
{
  "log_level": "DEBUG",
  "enable_diagnostics": true
}
```

## API Reference

### Core Classes

- `PrintQueueSystem`: Main system interface
- `QueueManager`: Core queue operations
- `ResourceManager`: Resource allocation and monitoring
- `NotificationSystem`: Alert and notification management
- `PrintQueueIntegration`: External system integration

### Key Enums

- `PrintJobStatus`: Job status states
- `JobPriority`: Priority levels
- `ResourceType`: Resource types
- `NotificationType`: Notification channels

### Data Structures

- `PrintJob`: Complete job information
- `QueueStatistics`: Queue performance metrics
- `ResourceInfo`: Resource availability data
- `NotificationConfig`: Notification settings

## License

This software is part of the TurboSnail project and is subject to the project's license terms.

## Support

For support, please:
1. Check the troubleshooting section
2. Review the log files for error messages
3. Enable debug logging for detailed information
4. Contact the TurboSnail development team

## Contributing

Contributions are welcome! Please ensure:
1. Follow the project coding standards
2. Add comprehensive tests for new features
3. Update documentation as needed
4. Submit pull requests with clear descriptions

---

**Version**: 1.0.0
**Last Updated**: September 2025
**Authors**: TurboSnail Production Team