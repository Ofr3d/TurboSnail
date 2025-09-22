#pragma once

#include "../enterprise_core.hpp"
#include <vector>
#include <map>
#include <set>
#include <memory>
#include <chrono>
#include <filesystem>
#include <fstream>

namespace turbo_snail {
namespace enterprise {

// Compliance standards and frameworks
enum class ComplianceStandard {
    ISO_9001,        // Quality Management
    ISO_13485,       // Medical Devices
    ISO_27001,       // Information Security Management
    ISO 14001,       // Environmental Management
    GDPR,            // General Data Protection Regulation
    HIPAA,           // Health Insurance Portability and Accountability Act
    SOC_2,           // Service Organization Control 2
    PCI_DSS,         // Payment Card Industry Data Security Standard
    FERPA,           // Family Educational Rights and Privacy Act
    CCPA,            // California Consumer Privacy Act
    SOX,             // Sarbanes-Oxley Act
    NIST_SP_800_53,  // NIST Special Publication 800-53
    NIST_CSF,        // NIST Cybersecurity Framework
    FDA_21_CFR_11,   // FDA 21 CFR Part 11
    GxP,             // Good Practice (GMP, GLP, etc.)
    AS9100,          // Aerospace Quality Management
    IATF_16949,      // Automotive Quality Management
    ITAR,            // International Traffic in Arms Regulations
    CMMC,            // Cybersecurity Maturity Model Certification
    GDPR_UK,         // UK GDPR
    LGPD,            // Lei Geral de Proteção de Dados (Brazil)
    POPIA,           // Protection of Personal Information Act (South Africa)
    PDPA,            // Personal Data Protection Act (Singapore)
    APPI,            // Act on the Protection of Personal Information (Japan)
    PIPEDA           // Personal Information Protection and Electronic Documents Act (Canada)
};

// Compliance control types
enum class ComplianceControlType {
    ADMINISTRATIVE,
    TECHNICAL,
    PHYSICAL,
    LEGAL,
    ORGANIZATIONAL,
    OPERATIONAL
};

// Compliance status levels
enum class ComplianceStatus {
    COMPLIANT,
    NON_COMPLIANT,
    PARTIALLY_COMPLIANT,
    NOT_APPLICABLE,
    PENDING_REVIEW,
    EXEMPTED,
    UNDER_REMEDIATION
};

// Risk assessment levels
enum class RiskLevel {
    LOW,
    MEDIUM,
    HIGH,
    CRITICAL,
    EXTREME
};

// Audit types
enum class AuditType {
    INTERNAL,
    EXTERNAL,
    REGULATORY,
    CERTIFICATION,
    SURVEILLANCE,
    FOLLOW_UP,
    SPECIAL_INVESTIGATION
};

// Document control types
enum class DocumentType {
    POLICY,
    PROCEDURE,
    WORK_INSTRUCTION,
    FORM,
    RECORD,
    REPORT,
    CERTIFICATE,
    TRAINING_MATERIAL,
    CONTRACT,
    AGREEMENT,
    REGULATION,
    STANDARD,
    GUIDELINE
};

// Training status
enum class TrainingStatus {
    REQUIRED,
    ASSIGNED,
    IN_PROGRESS,
    COMPLETED,
    EXPIRED,
    EXEMPTED
};

// Compliance requirement
struct ComplianceRequirement {
    std::string requirement_id;
    std::string title;
    std::string description;
    ComplianceStandard standard;
    std::string standard_section;
    std::string category;
    bool mandatory;
    std::vector<std::string> controls;
    std::chrono::system_clock::time_point effective_date;
    std::chrono::system_clock::time_point review_date;
    std::string owner;
    std::map<std::string, std::string> metadata;
};

// Compliance control
struct ComplianceControl {
    std::string control_id;
    std::string title;
    std::string description;
    ComplianceControlType type;
    std::vector<std::string> requirements;
    std::string implementation_status;
    std::string evidence_location;
    std::string owner;
    std::chrono::system_clock::time_point last_review;
    std::chrono::system_clock::time_point next_review;
    bool automated;
    std::map<std::string, std::string> parameters;
};

// Compliance assessment
struct ComplianceAssessment {
    std::string assessment_id;
    std::string title;
    std::string description;
    ComplianceStandard standard;
    std::chrono::system_clock::time_point assessment_date;
    std::chrono::system_clock::time_point review_period_start;
    std::chrono::system_clock::time_point review_period_end;
    std::string assessor;
    ComplianceStatus overall_status;
    std::map<std::string, ComplianceStatus> requirement_status;
    std::vector<std::string> findings;
    std::vector<std::string> recommendations;
    std::string evidence_location;
    bool certified;
    std::chrono::system_clock::time_point certification_expiry;
};

// Compliance finding
struct ComplianceFinding {
    std::string finding_id;
    std::string title;
    std::string description;
    ComplianceStatus status;
    RiskLevel risk_level;
    std::string requirement_id;
    std::string control_id;
    std::string assignee;
    std::chrono::system_clock::time_point identified_date;
    std::chrono::system_clock::time_point due_date;
    std::chrono::system_clock::time_point resolved_date;
    std::string resolution;
    std::vector<std::string> evidence;
    std::vector<std::string> corrective_actions;
    bool recurring;
};

// Risk assessment
struct RiskAssessment {
    std::string risk_id;
    std::string title;
    std::string description;
    RiskLevel inherent_risk;
    RiskLevel residual_risk;
    std::string category;
    std::vector<std::string> affected_requirements;
    std::vector<std::string> controls;
    std::string likelihood;
    std::string impact;
    std::string owner;
    std::chrono::system_clock::time_point assessment_date;
    std::chrono::system_clock::time_point review_date;
    bool accepted;
    std::map<std::string, std::string> mitigation_strategy;
};

// Compliance document
struct ComplianceDocument {
    std::string document_id;
    std::string title;
    std::string version;
    DocumentType type;
    std::string author;
    std::string approver;
    std::chrono::system_clock::time_point created_date;
    std::chrono::system_clock::time_point approved_date;
    std::chrono::system_clock::time_point effective_date;
    std::chrono::system_clock::time_point review_date;
    std::chrono::system_clock::time_point expiry_date;
    std::string file_path;
    std::string checksum;
    std::vector<std::string> related_documents;
    std::vector<std::string> applicable_requirements;
    std::string status;
    bool is_obsolete;
    std::map<std::string, std::string> metadata;
};

// Training record
struct TrainingRecord {
    std::string training_id;
    std::string title;
    std::string description;
    std::string provider;
    TrainingStatus status;
    std::string trainee;
    std::chrono::system_clock::time_point assigned_date;
    std::chrono::system_clock::time_point completion_date;
    std::chrono::system_clock::time_point expiry_date;
    std::string certificate_path;
    std::vector<std::string> related_requirements;
    int duration_minutes;
    std::string delivery_method;
    std::string score;
    bool is_mandatory;
};

// Audit record
struct AuditRecord {
    std::string audit_id;
    std::string title;
    AuditType type;
    std::string auditor;
    std::string auditee;
    std::chrono::system_clock::time_point scheduled_date;
    std::chrono::system_clock::time_point start_date;
    std::chrono::system_clock::time_point end_date;
    std::string scope;
    std::vector<ComplianceStandard> standards;
    std::vector<std::string> findings;
    std::vector<std::string> recommendations;
    std::string report_path;
    ComplianceStatus overall_status;
    bool is_closed;
    std::chrono::system_clock::time_point closure_date;
    std::string follow_up_actions;
};

// Compliance manager interface
class ComplianceManager {
public:
    virtual ~ComplianceManager() = default;

    // Initialization
    virtual bool initialize(const EnterpriseConfig& config) = 0;
    virtual void shutdown() = 0;

    // Compliance standards management
    virtual bool add_compliance_standard(ComplianceStandard standard, const std::string& config_path = "") = 0;
    virtual bool remove_compliance_standard(ComplianceStandard standard) = 0;
    virtual std::vector<ComplianceStandard> get_enabled_standards() const = 0;
    virtual std::optional<std::string> get_standard_requirements(ComplianceStandard standard) const = 0;

    // Requirements management
    virtual bool add_requirement(const ComplianceRequirement& requirement) = 0;
    virtual bool update_requirement(const std::string& requirement_id, const ComplianceRequirement& requirement) = 0;
    virtual bool remove_requirement(const std::string& requirement_id) = 0;
    virtual std::optional<ComplianceRequirement> get_requirement(const std::string& requirement_id) const = 0;
    virtual std::vector<ComplianceRequirement> get_requirements_by_standard(ComplianceStandard standard) const = 0;
    virtual std::vector<ComplianceRequirement> get_requirements_by_category(const std::string& category) const = 0;

    // Controls management
    virtual bool add_control(const ComplianceControl& control) = 0;
    virtual bool update_control(const std::string& control_id, const ComplianceControl& control) = 0;
    virtual bool remove_control(const std::string& control_id) = 0;
    virtual std::optional<ComplianceControl> get_control(const std::string& control_id) const = 0;
    virtual std::vector<ComplianceControl> get_controls_by_requirement(const std::string& requirement_id) const = 0;
    virtual std::vector<ComplianceControl> get_controls_by_type(ComplianceControlType type) const = 0;

    // Compliance assessments
    virtual std::string create_assessment(const ComplianceAssessment& assessment) = 0;
    virtual bool update_assessment(const std::string& assessment_id, const ComplianceAssessment& assessment) = 0;
    virtual bool delete_assessment(const std::string& assessment_id) = 0;
    virtual std::optional<ComplianceAssessment> get_assessment(const std::string& assessment_id) const = 0;
    virtual std::vector<ComplianceAssessment> get_assessments_by_standard(ComplianceStandard standard) const = 0;
    virtual std::vector<ComplianceAssessment> get_recent_assessments(int limit = 10) const = 0;

    // Findings management
    virtual std::string create_finding(const ComplianceFinding& finding) = 0;
    virtual bool update_finding(const std::string& finding_id, const ComplianceFinding& finding) = 0;
    virtual bool delete_finding(const std::string& finding_id) = 0;
    virtual std::optional<ComplianceFinding> get_finding(const std::string& finding_id) const = 0;
    virtual std::vector<ComplianceFinding> get_findings_by_status(ComplianceStatus status) const = 0;
    virtual std::vector<ComplianceFinding> get_findings_by_requirement(const std::string& requirement_id) const = 0;
    virtual std::vector<ComplianceFinding> get_overdue_findings() const = 0;

    // Risk management
    virtual std::string create_risk_assessment(const RiskAssessment& risk) = 0;
    virtual bool update_risk_assessment(const std::string& risk_id, const RiskAssessment& risk) = 0;
    virtual bool delete_risk_assessment(const std::string& risk_id) = 0;
    virtual std::optional<RiskAssessment> get_risk_assessment(const std::string& risk_id) const = 0;
    virtual std::vector<RiskAssessment> get_risk_assessments_by_level(RiskLevel level) const = 0;
    virtual std::vector<RiskAssessment> get_risk_assessments_by_category(const std::string& category) const = 0;
    virtual bool accept_risk(const std::string& risk_id, const std::string& justification) = 0;

    // Document control
    virtual std::string create_document(const ComplianceDocument& document) = 0;
    virtual bool update_document(const std::string& document_id, const ComplianceDocument& document) = 0;
    virtual bool delete_document(const std::string& document_id) = 0;
    virtual std::optional<ComplianceDocument> get_document(const std::string& document_id) const = 0;
    virtual std::vector<ComplianceDocument> get_documents_by_type(DocumentType type) const = 0;
    virtual std::vector<ComplianceDocument> get_documents_by_requirement(const std::string& requirement_id) const = 0;
    virtual bool approve_document(const std::string& document_id, const std::string& approver, const std::string& comments = "") = 0;
    virtual bool obsolete_document(const std::string& document_id, const std::string& replacement_id = "") = 0;

    // Training management
    virtual std::string create_training(const TrainingRecord& training) = 0;
    virtual bool update_training(const std::string& training_id, const TrainingRecord& training) = 0;
    virtual bool delete_training(const std::string& training_id) = 0;
    virtual std::optional<TrainingRecord> get_training(const std::string& training_id) const = 0;
    virtual std::vector<TrainingRecord> get_training_by_user(const std::string& user_id) const = 0;
    virtual std::vector<TrainingRecord> get_training_by_status(TrainingStatus status) const = 0;
    virtual std::vector<TrainingRecord> get_expired_training() const = 0;
    virtual std::vector<TrainingRecord> get_required_training(const std::string& user_id) const = 0;

    // Audit management
    virtual std::string create_audit(const AuditRecord& audit) = 0;
    virtual bool update_audit(const std::string& audit_id, const AuditRecord& audit) = 0;
    virtual bool delete_audit(const std::string& audit_id) = 0;
    virtual std::optional<AuditRecord> get_audit(const std::string& audit_id) const = 0;
    virtual std::vector<AuditRecord> get_audits_by_type(AuditType type) const = 0;
    virtual std::vector<AuditRecord> get_upcoming_audits() const = 0;
    virtual std::vector<AuditRecord> get_audits_by_standard(ComplianceStandard standard) const = 0;

    // Compliance monitoring
    virtual bool perform_compliance_check(const std::string& requirement_id) = 0;
    virtual std::map<std::string, ComplianceStatus> get_compliance_status() const = 0;
    virtual std::vector<std::string> get_compliance_gaps() const = 0;
    virtual bool generate_compliance_report(const std::string& report_type, const std::string& output_path) = 0;
    virtual bool export_compliance_data(const std::string& output_path, ComplianceStandard standard = ComplianceStandard::ISO_9001) const = 0;

    // Certification management
    virtual bool track_certification(const std::string& certification_id, ComplianceStandard standard,
                                   const std::chrono::system_clock::time_point& issue_date,
                                   const std::chrono::system_clock::time_point& expiry_date) = 0;
    virtual std::vector<std::string> get_expiring_certifications(int days_ahead = 30) const = 0;
    virtual bool schedule_renewal(const std::string& certification_id) = 0;

    // Compliance automation
    virtual bool automate_control_testing(const std::string& control_id) = 0;
    virtual bool schedule_compliance_assessment(const std::string& assessment_id,
                                             const std::chrono::system_clock::time_point& scheduled_date) = 0;
    virtual bool integrate_with_security_manager() = 0;
    virtual bool integrate_with_quality_management() = 0;

    // Analytics and reporting
    virtual std::map<std::string, int> get_compliance_metrics() const = 0;
    virtual std::map<RiskLevel, int> get_risk_distribution() const = 0;
    virtual std::map<ComplianceStatus, int> get_requirement_status_distribution() const = 0;
    virtual bool generate_executive_dashboard(const std::string& output_path) const = 0;
    virtual bool generate_regulatory_report(const std::string& standard, const std::string& output_path) const = 0;

    // Workflow management
    virtual bool initiate_corrective_action(const std::string& finding_id) = 0;
    virtual bool track_corrective_action(const std::string& action_id, const std::string& status) = 0;
    virtual bool escalate_finding(const std::string& finding_id, RiskLevel new_level) = 0;

    // Configuration management
    virtual bool configure_compliance_rules(const std::string& config_path) = 0;
    virtual bool set_compliance_thresholds(const std::map<std::string, int>& thresholds) = 0;
    virtual bool configure_notification_rules(const std::map<std::string, std::vector<std::string>>& rules) = 0;

    // Integration capabilities
    virtual bool integrate_with_external_system(const std::string& system_name, const std::string& config) = 0;
    virtual bool sync_with_external_compliance_system(const std::string& system_name) = 0;
    virtual std::string generate_api_key_for_integration() const = 0;

    // Data privacy and protection
    virtual bool implement_data_retention_policy(const std::string& policy_config) = 0;
    virtual bool perform_data_subject_request(const std::string& request_type, const std::string& subject_id) = 0;
    virtual bool generate_privacy_impact_assessment(const std::string& assessment_scope) = 0;

    // Continuous compliance
    virtual bool setup_continuous_monitoring(const std::vector<std::string>& monitored_controls) = 0;
    virtual bool receive_compliance_alert(const std::string& alert_type, const std::map<std::string, std::string>& alert_data) = 0;
    virtual bool perform_compliance_trend_analysis() const = 0;
};

// Compliance manager factory
std::unique_ptr<ComplianceManager> create_compliance_manager();

} // namespace enterprise
} // namespace turbo_snail