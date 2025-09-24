# TurboSnail Deployment Infrastructure

Professional-grade deployment infrastructure for TurboSnail 3D Slicer, supporting multi-platform installers, cloud synchronization, container deployment, and enterprise management.

## Overview

This deployment infrastructure provides:

- **Multi-Platform Installers**: Windows (NSIS), macOS (PKG), Linux (DEB/RPM)
- **Auto-Update System**: Intelligent update management with rollback capabilities
- **Cloud Synchronization**: Cross-device sync for settings, models, and print history
- **Container Deployment**: Docker, Kubernetes, and cloud platform support
- **Enterprise Tools**: Mass deployment, license management, compliance scanning
- **Validation System**: Comprehensive testing and validation frameworks

## Quick Start

### 1. Building the Application

```bash
# Clone the repository
git clone https://github.com/turbosnail/turbosnail.git
cd turbosnail

# Install dependencies (Windows)
vcpkg install imgui assimp clipper2 boost-geometry spdlog nlohmann-json

# Build the application
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . --config Release
```

### 2. Windows Installation

```bash
# Build the installer
cd deployment\installers
makensis windows_installer.nsi

# Run the installer
TurboSnail-Installer.exe
```

### 3. Docker Deployment

```bash
# Build Docker image
docker build -t turbosnail/slicer:latest -f deployment/containers/Dockerfile .

# Run with Docker Compose
docker-compose -f deployment/containers/docker-compose.yml up -d
```

### 4. Kubernetes Deployment

```bash
# Apply Kubernetes manifests
kubectl apply -f deployment/containers/k8s/

# Check deployment status
kubectl get pods -n turbosnail
kubectl get services -n turbosnail
```

## Installation Methods

### Windows Installation

#### Standard Installation
1. Download `TurboSnail-Installer.exe`
2. Run the installer with administrative privileges
3. Follow the installation wizard
4. Choose components to install
5. Configure installation path (default: `C:\Program Files\TurboSnail`)

#### Silent Installation
```bash
TurboSnail-Installer.exe /S /D=C:\Program Files\TurboSnail
```

#### Enterprise Deployment
```bash
# Via Group Policy
copy TurboSnail-Installer.exe \\server\share\software
deployViaADGroups "Engineering" "TurboSnail-Installer.exe"

# Via SCCM
createSCCMApplication "TurboSnail" "\\server\share\software\TurboSnail-Installer.exe"
deploySCCMApplication "TurboSnail" "All Engineering Workstations"
```

### macOS Installation

#### Standard Installation
```bash
# Build macOS package
./deployment/scripts/build_macos_package.sh

# Install the package
sudo installer -pkg TurboSnail.pkg -target /
```

#### Command Line Installation
```bash
# Download and install
curl -L https://turbosnail.com/downloads/TurboSnail.pkg -o TurboSnail.pkg
sudo installer -pkg TurboSnail.pkg -target /
```

### Linux Installation

#### Ubuntu/Debian
```bash
# Build DEB package
./deployment/scripts/build_deb_package.sh

# Install
sudo dpkg -i turbosnail_1.0.0_amd64.deb
sudo apt-get install -f  # Install dependencies
```

#### Red Hat/CentOS
```bash
# Build RPM package
./deployment/scripts/build_rpm_package.sh

# Install
sudo rpm -i turbosnail-1.0.0-1.x86_64.rpm
```

## Container Deployment

### Docker Standalone

```bash
# Build image
docker build -t turbosnail/slicer:latest .

# Run container
docker run -d \
  --name turbosnail \
  -p 8080:8080 \
  -v turbosnail_data:/opt/turbosnail/data \
  turbosnail/slicer:latest
```

### Docker Compose

```bash
# Production deployment
docker-compose -f deployment/containers/docker-compose.yml up -d

# Development environment
docker-compose -f deployment/containers/docker-compose.dev.yml up -d
```

### Kubernetes

#### Deployment
```bash
# Create namespace
kubectl create namespace turbosnail

# Apply manifests
kubectl apply -f deployment/containers/k8s/namespace.yaml
kubectl apply -f deployment/containers/k8s/configmap.yaml
kubectl apply -f deployment/containers/k8s/secrets.yaml
kubectl apply -f deployment/containers/k8s/deployment.yaml
kubectl apply -f deployment/containers/k8s/service.yaml
kubectl apply -f deployment/containers/k8s/ingress.yaml
```

#### Scaling
```bash
# Scale deployment
kubectl scale deployment turbosnail-deployment --replicas=5

# Enable autoscaling
kubectl apply -f deployment/containers/k8s/hpa.yaml
```

## Cloud Platform Deployment

### AWS Deployment

#### Using ECS
```bash
# Build and push ECR image
aws ecr create-repository --repository-name turbosnail
docker build -t turbosnail/slicer:latest .
docker tag turbosnail/slicer:latest:latest
aws ecr get-login-password --region us-east-1 | docker login --username AWS --password-stdin .dkr.ecr.us-east-1.amazonaws.com
docker push .dkr.ecr.us-east-1.amazonaws.com/turbosnail:latest

# Deploy using ECS
aws ecs create-cluster --cluster-name turbosnail-cluster
aws ecs register-task-definition --cli-input-json file://deployment/containers/aws/task-definition.json
aws ecs create-service --cluster turbosnail-cluster --service-name turbosnail-service --task-definition turbosnail-task:1 --desired-count 3
```

#### Using EKS
```bash
# Create EKS cluster
eksctl create cluster --name turbosnail --region us-east-1 --node-type t3.large --nodes 3

# Deploy to EKS
kubectl apply -f deployment/containers/k8s/
```

### Azure Deployment

#### Using AKS
```bash
# Create AKS cluster
az group create --name turbosnail-rg --location eastus
az aks create --resource-group turbosnail-rg --name turbosnail-cluster --node-count 3 --node-vm-size Standard_DS2_v2

# Get credentials
az aks get-credentials --resource-group turbosnail-rg --name turbosnail-cluster

# Deploy to AKS
kubectl apply -f deployment/containers/k8s/
```

### Google Cloud Deployment

#### Using GKE
```bash
# Create GKE cluster
gcloud container clusters create turbosnail-cluster --zone us-central1-a --num-nodes 3

# Deploy to GKE
kubectl apply -f deployment/containers/k8s/
```

## Enterprise Deployment

### Mass Deployment

#### Active Directory Integration
```cpp
#include "deployment/enterprise_deployment.hpp"

using namespace TurboSnail::Enterprise;

EnterpriseDeployment deployment;
DeploymentConfig config;
config.organizationName = "My Company";
config.deploymentMode = "silent";
config.installPath = "C:\\Program Files\\TurboSnail";
config.enableTelemetry = false;
config.autoUpdate = true;

// Deploy to AD group
deployment.deployViaADGroups("Engineering", config);
```

#### SCCM Integration
```cpp
// Create SCCM application
deployment.integrateWithSCCM("sccm-server.company.com");
deployment.createSCCMApplication("TurboSnail", "\\\\share\\software\\TurboSnail-Installer.exe");
deployment.deploySCCMApplication("TurboSnail", "Engineering Workstations");
```

#### Intune Integration
```cpp
// Configure Intune
deployment.integrateWithIntune("tenant-id", "client-id", "client-secret");
deployment.createIntuneApplication("TurboSnail", "\\\\share\\software\\TurboSnail-Installer.exe");
deployment.deployIntuneApplication("TurboSnail", "Engineering Group");
```

### License Management

#### License Server
```cpp
#include "deployment/enterprise_deployment.hpp"

LicenseServer licenseServer;
licenseServer.startServer(8080);

// Add licenses
License license;
license.licenseId = "TS-ENT-001";
license.licenseType = "named";
license.maxUsers = 100;
license.expiryDate = std::chrono::system_clock::now() + std::chrono::hours(24*365);
licenseServer.addLicense(license);

// Monitor usage
auto metrics = licenseServer.getLicenseUsage("TS-ENT-001");
```

### Compliance and Security

#### Compliance Scanning
```cpp
DeploymentValidator validator;
ComplianceAuditor auditor;

// Run compliance audit
auto gdprReport = auditor.auditGDPRCompliance();
auto hipaaReport = auditor.auditHIPAACompliance();
auto soc2Report = auditor.auditSOC2Compliance();

// Generate compliance certificate
auditor.generateComplianceCertificate("compliance-certificate.pdf");
```

#### Security Scanning
```cpp
// Perform security scan
auto securityScan = validator.performSecurityScan();
if (!securityScan.passedScan) {
    // Fix vulnerabilities
    validator.fixVulnerabilities(securityScan.vulnerabilities);
}
```

## Auto-Update System

### Configuration
```cpp
#include "deployment/installer_system.hpp"

using namespace TurboSnail::Deployment;

InstallerSystem installer;
installer.setUpdateChannel("stable"); // stable, beta, nightly
installer.enableAutoUpdates(true);
installer.setCheckInterval(24); // hours

// Check for updates
auto updates = installer.checkForUpdates();
if (!updates.empty()) {
    auto update = updates[0];
    installer.downloadUpdate(update, [](int progress, const std::string& status) {
        std::cout << "Download: " << progress << "% - " << status << std::endl;
    });
    installer.applyUpdate(update.path, [](bool success, const std::string& message) {
        if (success) {
            std::cout << "Update applied successfully" << std::endl;
        } else {
            std::cout << "Update failed: " << message << std::endl;
        }
    });
}
```

## Cloud Synchronization

### Setup
```cpp
#include "deployment/cloud_sync_system.hpp"

using namespace TurboSnail::Cloud;

CloudSyncSystem cloudSync;

// Create account
cloudSync.createUser("user@example.com", "password", "User Name");

// Login
cloudSync.login("user@example.com", "password");

// Configure sync
CloudSyncSystem::SyncSettings settings;
settings.syncSettings = true;
settings.syncModels = true;
settings.syncPrintHistory = true;
settings.autoSyncInterval = 30; // minutes
cloudSync.setSyncSettings(settings);

// Start auto-sync
cloudSync.startAutoSync();
```

### File Operations
```cpp
// Upload file to cloud
cloudSync.uploadFile("/path/to/model.stl", "/models/model.stl", [](int progress, const std::string& status) {
    std::cout << "Upload: " << progress << "% - " << status << std::endl;
});

// Download file from cloud
auto cloudFiles = cloudSync.getModelLibrary();
for (const auto& file : cloudFiles) {
    cloudSync.downloadFile(file.fileId, "/local/path/" + file.fileName);
}
```

## Monitoring and Validation

### Deployment Validation
```cpp
DeploymentValidator validator;

// Run comprehensive validation
auto results = validator.runComprehensiveValidation([](int progress, const std::string& status) {
    std::cout << "Validation: " << progress << "% - " << status << std::endl;
});

// Generate validation report
validator.generateValidationReport("validation-report.json");

// Performance benchmarking
PerformanceBenchmark benchmark;
auto benchmarks = benchmark.runCompleteBenchmarkSuite();
benchmark.generateBenchmarkReport("benchmark-report.json");
```

### Monitoring
```cpp
DeploymentMonitor monitor;
monitor.startMonitoring();

// Check health status
auto healthStatus = monitor.getHealthStatus();
for (const auto& status : healthStatus) {
    if (!status.isHealthy) {
        std::cout << "Component " << status.component << " is unhealthy: " << status.status << std::endl;
    }
}

// Configure alerts
monitor.setHealthThresholds({
    {"cpu", 80.0},
    {"memory", 85.0},
    {"disk", 90.0}
});
```

## Backup and Recovery

### Backup Configuration
```cpp
// Create backup
enterpriseDeployment.backupEnterpriseData("/backup/turbosnail-backup-" + date + ".tar.gz", [](int progress, const std::string& status) {
    std::cout << "Backup: " << progress << "% - " << status << std::endl;
});

// Schedule automatic backup
enterpriseDeployment.scheduleBackup("0 2 * * *", "/backup/daily");
```

### Disaster Recovery
```cpp
// Restore from backup
enterpriseDeployment.restoreEnterpriseData("/backup/turbosnail-backup-2023-12-01.tar.gz", [](int progress, const std::string& status) {
    std::cout << "Restore: " << progress << "% - " << status << std::endl;
});

// Verify backup integrity
auto backups = enterpriseDeployment.getAvailableBackups();
for (const auto& backup : backups) {
    if (enterpriseDeployment.verifyBackupIntegrity(backup)) {
        std::cout << "Backup " << backup << " is valid" << std::endl;
    }
}
```

## Troubleshooting

### Common Issues

#### Installation Problems
1. **Permission denied**: Run installer as administrator
2. **Missing dependencies**: Install Visual C++ Redistributable
3. **Firewall blocking**: Add exception for TurboSnail in Windows Firewall

#### Container Issues
1. **Container won't start**: Check Docker logs with `docker logs turbosnail`
2. **Port conflicts**: Change port mappings in docker-compose.yml
3. **Resource limits**: Adjust memory and CPU limits in container configuration

#### Update Problems
1. **Update fails**: Check disk space and internet connection
2. **Rollback needed**: Use `installer.rollbackUpdate()`
3. **License validation**: Verify license key and server connectivity

#### Cloud Sync Issues
1. **Authentication failed**: Verify credentials and account status
2. **Sync conflicts**: Use conflict resolution system
3. **Network timeout**: Check firewall and proxy settings

### Support

#### Logs
- Application logs: `C:\Program Files\TurboSnail\logs\`
- Container logs: `docker logs turbosnail`
- Kubernetes logs: `kubectl logs -n turbosnail deployment/turbosnail-deployment`

#### Diagnostics
- Generate support bundle: `enterpriseDeployment.generateSupportBundle("support-bundle.zip")`
- Run diagnostics: `deploymentValidator.validateSystemRequirements()`

#### Contact Support
- Email: support@turbosnail.com
- Documentation: https://docs.turbosnail.com
- Community: https://community.turbosnail.com

## Best Practices

### Security
1. Use strong authentication and authorization
2. Enable encryption for data at rest and in transit
3. Regular security scanning and compliance audits
4. Keep systems and dependencies updated

### Performance
1. Monitor resource usage and performance metrics
2. Use appropriate instance sizes and scaling configurations
3. Implement caching and optimization strategies
4. Regular performance testing and optimization

### Reliability
1. Implement high availability and failover mechanisms
2. Regular backups and disaster recovery testing
3. Monitoring and alerting for critical issues
4. Incident response and rollback procedures

### Scalability
1. Design for horizontal scaling
2. Use load balancers and auto-scaling
3. Optimize for resource utilization
4. Plan for growth and capacity management

## API Reference

### Deployment System API
- `InstallerSystem`: Multi-platform installation and updates
- `CloudSyncSystem`: Cloud synchronization and storage
- `ContainerSystem`: Docker and Kubernetes deployment
- `EnterpriseDeployment`: Enterprise deployment and management
- `DeploymentValidator`: Validation and testing

### Monitoring API
- `DeploymentMonitor`: Health monitoring and alerting
- `PerformanceBenchmark`: Performance testing and benchmarking
- `ComplianceAuditor`: Compliance scanning and reporting

### Enterprise API
- `LicenseServer`: License management and enforcement
- `EnterpriseMonitoring`: Enterprise monitoring and analytics
- `EnterpriseAudit`: Audit logging and compliance

## Contributing

1. Fork the repository
2. Create a feature branch
3. Make your changes
4. Add tests for new functionality
5. Run the test suite
6. Submit a pull request

## License

TurboSnail is licensed under the MIT License. See the LICENSE file for details.

## Changelog

### Version 1.0.0
- Initial release
- Multi-platform installer system
- Cloud synchronization
- Container deployment support
- Enterprise deployment tools
- Comprehensive validation system

---

*For more information, visit https://turbosnail.com or contact support@turbosnail.com*