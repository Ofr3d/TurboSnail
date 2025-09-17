# TurboSnail Data Collection System

## 🔒 Maximum Privacy-Focused Data Collection

A comprehensive, privacy-first data collection system for 3D printing that gives users complete control over what data they share while ensuring compliance with global privacy regulations.

## 🎯 Core Principles

### Privacy by Design
- **User Control**: Granular control over each data profile
- **Explicit Consent**: Clear opt-in mechanism for all data collection
- **Data Minimization**: Only collect parameters that directly influence print quality
- **Anonymization**: All shared data is anonymized before transmission
- **Transparency**: Clear reporting of what data is collected and how it's used

### Compliance Ready
- **GDPR Compliant**: Full compliance with General Data Protection Regulation
- **CCPA Compliant**: Compliant with California Consumer Privacy Act
- **Right to Deletion**: Users can request complete data deletion at any time
- **Data Portability**: Easy export of all user data
- **Audit Trail**: Complete logging of all consent changes and data activities

## 📊 Data Profiles

### 1. Machine Profile 🖨️
**Parameters that directly influence print quality:**
- Build volume dimensions (X, Y, Z)
- Nozzle diameter and maximum temperature
- Bed specifications (type, max temperature, auto-leveling)
- Extruder count and capabilities
- Motion system specifications
- Cooling capabilities
- Firmware retraction and advance settings

**Privacy Levels:**
- **None**: No data collected
- **Minimal**: Only essential technical specs (build volume, nozzle size)
- **Standard**: Technical specifications with anonymized identifiers
- **Detailed**: Complete technical specifications with anonymized identifiers

### 2. Filament Profile 🧵
**Parameters that directly influence print quality:**
- Material type and physical properties (diameter, density)
- Temperature requirements and ranges
- Cooling requirements and capabilities
- Material behavior (shrinkage, retraction, flexibility)
- Moisture sensitivity and drying requirements

**Privacy Levels:**
- **None**: No data collected
- **Minimal**: Material type, diameter, and temperature range only
- **Standard**: Complete material properties with anonymized brand info
- **Detailed**: Full material profile with anonymized identifiers

### 3. Print Settings Profile ⚙️
**Parameters that directly influence print quality:**
- Quality settings (layer height, line width, wall thickness)
- Speed settings and temperature profiles
- Cooling and fan speed settings
- Support structure parameters
- Retraction and advanced settings

**Privacy Levels:**
- **None**: No data collected
- **Minimal**: Basic quality and speed settings
- **Standard**: Complete settings with anonymized patterns
- **Detailed**: Full settings profile with anonymized values

## 🛡️ Privacy Controls

### User Dashboard
- **Real-time Status**: See what data is being collected and when
- **Profile Management**: Enable/disable individual data profiles
- **Privacy Levels**: Choose how much detail to share for each profile
- **Consent Management**: Grant or revoke consent at any time
- **Data Viewing**: Preview collected data before sharing
- **Export Tools**: Download your data in JSON format

### Consent Management
- **Granular Control**: Separate consent for each data profile
- **Informed Choices**: Clear explanations of what data is collected and why
- **Easy Opt-out**: Simple toggles to disable data collection
- **Consent History**: Complete log of all consent changes
- **One-click Deletion**: Delete all collected data instantly

### Data Protection
- **Anonymization**: All shared data is stripped of personal identifiers
- **Encryption**: Data is encrypted both in transit and at rest
- **Retention Policies**: Automatic deletion after user-defined periods
- **Access Controls**: Strict access controls for all collected data
- **Audit Logging**: Complete audit trail of all data activities

## 🚀 Integration Guide

### Basic Setup
```cpp
#include "data_collection/data_collection_integration.hpp"

// Create the data collection integration
auto data_integration = create_data_collection_integration();
if (!data_integration) {
    // Handle initialization failure
}

// Get access to components
auto collector = data_integration->get_data_collector();
auto privacy_controls = data_integration->get_privacy_controls();

// Enable data collection with user consent
data_integration->check_consent_status();
```

### Collecting Data
```cpp
// When a printer connects
data_integration->on_printer_connected("printer_123");

// When a print starts
data_integration->on_print_started("print_456");

// When a print completes successfully
data_integration->on_print_completed("print_456", true);

// Manual data collection
data_integration->collect_printer_data("Ender 3", "Marlin 1.1.9",
                                     220.0, 220.0, 250.0, 0.4, 260.0, true);

data_integration->collect_filament_data("PLA", "Generic", 1.75, 1.24,
                                       180.0, 220.0, "White", 0.2);

data_integration->collect_print_settings_data(0.2, 0.4, 20.0, 50.0,
                                            200.0, 60.0, false, true);
```

### Privacy Controls
```cpp
// Show privacy dashboard
privacy_controls->show_privacy_dashboard();

// Request consent for a specific profile
ConsentDialogOptions options;
options.title = "Enable Machine Profile Data Collection";
options.message = "Help improve printer compatibility by sharing your printer specifications";
options.benefits = {"Better printer support", "Improved compatibility", "Community insights"};
options.risks = {"Anonymous data sharing", "No personal information"};
privacy_controls->show_consent_dialog(DataProfile::MACHINE_PROFILE, options);

// Enable/disable specific profiles
privacy_controls->enable_profile(DataProfile::FILAMENT_PROFILE, true);
privacy_controls->update_privacy_level_ui(DataProfile::PRINT_SETTINGS, PrivacyLevel::STANDARD);

// Export user data
privacy_controls->show_data_export_dialog(DataProfile::MACHINE_PROFILE);

// Delete all data
privacy_controls->show_data_deletion_dialog();
```

## 📈 Compliance Features

### GDPR Compliance
- **Lawful Basis**: Explicit consent for all data processing
- **Data Minimization**: Only collect what's necessary
- **Purpose Limitation**: Clear scope for data usage
- **Storage Limitation**: Automatic deletion policies
- **Rights Management**: Full user control over data

### CCPA Compliance
- **Opt-out Mechanism**: Easy way to disable data collection
- **Right to Deletion**: Complete data removal on request
- **Right to Know**: Transparent data usage reporting
- **Non-discrimination**: Same service regardless of data sharing choice

### Audit Trail
```cpp
// Generate comprehensive privacy report
std::string privacy_report = collector->generate_privacy_report();

// Check compliance status
bool is_gdpr_compliant = collector->is_gdpr_compliant();
bool is_ccpa_compliant = collector->is_ccpa_compliant();

// Get data collection statistics
auto stats = collector->get_statistics();
std::string summary = generate_data_summary(stats);
```

## 🔧 Configuration

### Privacy Settings
```cpp
PrivacyPreferences preferences;
preferences.data_collection_enabled = true;
preferences.share_anonymously = true;
preferences.allow_research_use = false;
preferences.allow_commercial_use = false;
preferences.retention_period = std::chrono::days(365);
preferences.auto_delete_expired = true;

// Set profile-specific settings
preferences.profile_enabled[DataProfile::MACHINE_PROFILE] = true;
preferences.profile_enabled[DataProfile::FILAMENT_PROFILE] = false;
preferences.profile_enabled[DataProfile::PRINT_SETTINGS] = true;

preferences.privacy_levels[DataProfile::MACHINE_PROFILE] = PrivacyLevel::STANDARD;
preferences.privacy_levels[DataProfile::PRINT_SETTINGS] = PrivacyLevel::MINIMAL;

collector->set_privacy_preferences(preferences);
```

### UI Configuration
```cpp
PrivacyUIConfig ui_config;
ui_config.show_detailed_explanations = true;
ui_config.show_data_previews = true;
ui_config.show_compliance_info = true;
ui_config.show_usage_statistics = true;
ui_config.language = "en";
ui_config.theme = "system";

privacy_controls->update_ui_config(ui_config);
```

## 📊 Data Flow

1. **User Action**: Printer connects, print starts, or manual data entry
2. **Consent Check**: Verify user has granted permission for the data type
3. **Data Collection**: Gather only parameters that directly influence print quality
4. **Privacy Filtering**: Apply user-selected privacy level filters
5. **Validation**: Ensure data quality and completeness
6. **Storage**: Store encrypted data with user identifier hash
7. **Anonymization**: Prepare data for sharing by removing identifiers
8. **Sharing**: Optional anonymous data sharing for research/improvement
9. **Retention**: Automatic deletion based on user preferences

## 🔍 Data Examples

### Machine Profile (Minimal Privacy Level)
```json
{
  "data_id": "data_abc123",
  "build_volume_x_mm": 220.5,
  "build_volume_y_mm": 220.3,
  "build_volume_z_mm": 249.8,
  "nozzle_diameter_mm": 0.41,
  "max_extruder_temp_celsius": 248.5,
  "has_heated_bed": true,
  "collected_at": "2024-01-15T10:30:00Z"
}
```

### Filament Profile (Standard Privacy Level)
```json
{
  "data_id": "data_def456",
  "material_type": "anon_1a2b3c",
  "diameter_mm": 1.76,
  "density_g_cm3": 1.23,
  "min_temp_celsius": 182.1,
  "max_temp_celsius": 218.9,
  "requires_enclosure": false,
  "is_flexible": false,
  "collected_at": "2024-01-15T11:45:00Z"
}
```

### Print Settings (Minimal Privacy Level)
```json
{
  "data_id": "data_ghi789",
  "layer_height_mm": 0.21,
  "line_width_mm": 0.39,
  "infill_density_percent": 19.8,
  "print_speed_mm_s": 48.5,
  "nozzle_temp_celsius": 202.3,
  "bed_temp_celsius": 58.7,
  "generate_support": false,
  "collected_at": "2024-01-15T12:00:00Z"
}
```

## 🛡️ Security Features

### Data Protection
- **Encryption**: AES-256 encryption for all stored data
- **Secure Transmission**: HTTPS/TLS for all data sharing
- **Hashing**: SHA-256 hashing for user identifiers
- **Secure Deletion**: Overwriting of deleted data
- **Access Controls**: Role-based access control system

### Network Security
- **API Authentication**: Token-based authentication
- **Rate Limiting**: Protection against abuse
- **Input Validation**: Strict validation of all inputs
- **Error Handling**: Secure error messages without data leakage
- **Logging**: Security event logging without sensitive data

## 📋 Testing

### Unit Tests
```bash
# Run data collector tests
./test_data_collector

# Run privacy controls tests
./test_privacy_controls

# Run integration tests
./test_data_collection_integration

# Run compliance tests
./test_compliance
```

### Integration Tests
```cpp
// Test data collection workflow
TEST(DataCollectionIntegration, CollectMachineData) {
    auto integration = create_data_collection_integration();

    // Enable machine profile collection
    integration->get_privacy_controls()->enable_profile(DataProfile::MACHINE_PROFILE, true);
    integration->get_data_collector()->set_consent(DataProfile::MACHINE_PROFILE, ConsentStatus::GRANTED);

    // Collect data
    bool success = integration->collect_printer_data("Test Printer", "1.0.0", 200, 200, 200, 0.4, 250, true);

    EXPECT_TRUE(success);

    // Verify data was collected
    auto profiles = integration->get_data_collector()->get_machine_profiles();
    EXPECT_EQ(profiles.size(), 1);
}
```

## 🔄 Migration Guide

### From Previous Versions
1. **Backup existing data**: Export any existing data before migration
2. **Update dependencies**: Ensure new headers are included
3. **Initialize new system**: Use the new integration API
4. **Migrate preferences**: Transfer user preferences to new format
5. **Test thoroughly**: Verify all data collection works correctly

### Configuration Migration
```cpp
// Old approach (deprecated)
// DataCollector_old collector;
// collector.collectEverything();

// New approach
auto integration = create_data_collection_integration();
auto privacy_controls = integration->get_privacy_controls();

// Show consent dialog
privacy_controls->show_consent_dialog(DataProfile::MACHINE_PROFILE, options);

// User enables specific profiles
privacy_controls->enable_profile(DataProfile::MACHINE_PROFILE, true);
```

## 🤝 Contributing

### Development Guidelines
- **Privacy First**: Always consider privacy implications
- **User Control**: Ensure users maintain control over their data
- **Transparency**: Clear documentation of data usage
- **Testing**: Comprehensive test coverage for privacy features
- **Compliance**: Regular review of regulatory requirements

### Code Review Checklist
- [ ] Privacy impact assessment completed
- [ ] User consent mechanism implemented
- [ ] Data minimization principles followed
- [ ] Anonymization properly implemented
- [ ] Compliance requirements met
- [ ] Security review completed
- [ ] Documentation updated
- [ ] Tests written and passing

## 📚 Documentation

### API Documentation
- **DataCollector**: Core data collection functionality
- **PrivacyControls**: User interface for privacy management
- **DataCollectionIntegration**: Application integration layer
- **Data Structures**: Profile definitions and data types

### Privacy Documentation
- **Privacy Policy**: Complete privacy policy documentation
- **Data Usage**: How collected data is used and protected
- **User Rights**: Explanation of user privacy rights
- **Compliance**: Regulatory compliance information

## 🐛 Troubleshooting

### Common Issues

**Data Collection Not Working**
- Verify user consent is granted
- Check if specific profiles are enabled
- Ensure data collector is initialized
- Review privacy settings

**Privacy Dashboard Not Showing**
- Check UI configuration
- Verify privacy controls are initialized
- Ensure dashboard visibility is enabled
- Review theme settings

**Consent Dialog Not Appearing**
- Check if consent was already granted
- Verify dialog options are properly configured
- Ensure user interaction is enabled
- Review consent history

### Debug Logging
```cpp
// Enable debug logging
integration->log_data_collection_event("DEBUG", "Testing data collection");

// Check consent status
auto consent = collector->get_consent(DataProfile::MACHINE_PROFILE);
std::cout << "Consent status: " << static_cast<int>(consent) << std::endl;

// Verify profile settings
auto enabled = collector->is_profile_enabled(DataProfile::MACHINE_PROFILE);
std::cout << "Profile enabled: " << (enabled ? "true" : "false") << std::endl;
```

## 📄 License

This data collection system is released under the MIT License. See the LICENSE file for details.

## 🤝 Support

For questions, issues, or contributions:
- **Documentation**: Complete API and usage documentation
- **Issues**: Report bugs or request features
- **Discussions**: Community discussions about privacy features
- **Support**: Privacy and compliance support

---

**Remember**: Privacy is not optional - it's fundamental. This system ensures that user data is collected responsibly, transparently, and with maximum user control.