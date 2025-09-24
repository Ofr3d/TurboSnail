# TurboSnail Enterprise Administration Guide

## Overview

This guide provides comprehensive information for system administrators managing TurboSnail Enterprise deployments. It covers configuration, monitoring, security, and operational best practices.

## Administrator Dashboard

### Accessing the Dashboard

The administrator dashboard is accessible at:
```
https://enterprise.turbosnail.com/admin
```

### Dashboard Overview

The dashboard provides:

1. **System Health**: Real-time system status and health metrics
2. **Fleet Overview**: Printer status and utilization statistics
3. **Tenant Management**: Multi-tenant administration
4. **User Management**: User administration and permissions
5. **Monitoring**: System performance and resource usage
6. **Alerts**: Active alerts and notifications
7. **Analytics**: Usage statistics and trends

## System Configuration

### Environment Variables

#### Required Environment Variables
```bash
# Database Configuration
DB_HOST=localhost
DB_PORT=5432
DB_NAME=turbosnail
DB_USER=turbosnail
DB_PASSWORD=your-secure-password

# Redis Configuration
REDIS_HOST=localhost
REDIS_PORT=6379
REDIS_PASSWORD=your-secure-password

# Application Configuration
JWT_SECRET=your-secure-jwt-secret
API_KEY=your-secure-api-key
ENCRYPTION_KEY=your-encryption-key

# Enterprise Features
ENABLE_ENTERPRISE=true
ENABLE_MULTI_TENANT=true
ENABLE_FLEET_MANAGEMENT=true
ENABLE_REMOTE_MONITORING=true
```

#### Optional Environment Variables
```bash
# Performance Configuration
WORKER_THREADS=8
MAX_CONNECTIONS=1000
CACHE_SIZE=10000
ENABLE_COMPRESSION=true
ENABLE_CACHING=true

# Security Configuration
ENABLE_SSL=true
SSL_CERT_PATH=/etc/ssl/certs/turbosnail.crt
SSL_KEY_PATH=/etc/ssl/private/turbosnail.key

# Monitoring Configuration
ENABLE_METRICS=true
METRICS_PORT=9090
LOG_LEVEL=INFO
```

### Configuration Files

#### Application Configuration (config.yaml)
```yaml
# Application Settings
application:
  name: "TurboSnail Enterprise"
  version: "1.0.0"
  environment: "production"
  debug: false

# Database Settings
database:
  host: "${DB_HOST}"
  port: "${DB_PORT}"
  name: "${DB_NAME}"
  user: "${DB_USER}"
  password: "${DB_PASSWORD}"
  ssl_mode: "require"
  pool_size: 20
  max_connections: 100

# Redis Settings
redis:
  host: "${REDIS_HOST}"
  port: "${REDIS_PORT}"
  password: "${REDIS_PASSWORD}"
  db: 0
  pool_size: 10

# Enterprise Features
enterprise:
  multi_tenant: true
  fleet_management: true
  remote_monitoring: true
  api_gateway: true
  webhooks: true

# Security Settings
security:
  enable_ssl: true
  jwt_secret: "${JWT_SECRET}"
  session_timeout: 3600
  max_login_attempts: 5
  lockout_duration: 900

# Performance Settings
performance:
  worker_threads: 8
  max_connections: 1000
  cache_size: 10000
  compression: true
  caching: true

# Monitoring Settings
monitoring:
  enable_metrics: true
  metrics_port: 9090
  log_level: "INFO"
  enable_tracing: true
  tracing_sample_rate: 0.1
```

## User Management

### User Roles and Permissions

#### Administrator Role
- Full system access
- Tenant management
- User management
- System configuration
- Monitoring and analytics
- Security management

#### Manager Role
- Tenant administration
- User management within tenant
- Print job management
- Fleet monitoring
- Basic analytics

#### Operator Role
- Print job creation and management
- File upload and management
- Printer monitoring
- Basic analytics access

#### Viewer Role
- Read-only access
- Print job monitoring
- File viewing
- Basic analytics

### Creating Users

#### Through Dashboard
1. Navigate to **Users** → **Create User**
2. Fill in user details:
   - Email address
   - Name
   - Role
   - Tenant assignment
   - Permissions
3. Click **Create User**

#### Through API
```bash
curl -X POST https://enterprise.turbosnail.com/api/v1/users \
  -H "Authorization: Bearer your-admin-token" \
  -H "Content-Type: application/json" \
  -d '{
    "email": "user@company.com",
    "name": "John Doe",
    "role": "operator",
    "tenant_id": "tenant-001",
    "permissions": ["read", "print", "upload"]
  }'
```

### Managing User Sessions

#### View Active Sessions
```bash
curl -X GET https://enterprise.turbosnail.com/api/v1/sessions \
  -H "Authorization: Bearer your-admin-token"
```

#### Terminate User Session
```bash
curl -X DELETE https://enterprise.turbosnail.com/api/v1/sessions/{session_id} \
  -H "Authorization: Bearer your-admin-token"
```

## Tenant Management

### Creating Tenants

#### Through Dashboard
1. Navigate to **Tenants** → **Create Tenant**
2. Fill in tenant details:
   - Company name
   - Domain
   - Admin email
   - Resource limits
   - Custom settings
3. Click **Create Tenant**

#### Through API
```bash
curl -X POST https://enterprise.turbosnail.com/api/v1/tenants \
  -H "Authorization: Bearer your-admin-token" \
  -H "Content-Type: application/json" \
  -d '{
    "name": "Acme Corporation",
    "domain": "acme",
    "admin_email": "admin@acme.com",
    "settings": {
      "max_printers": 10,
      "max_users": 50,
      "storage_quota": 10737418240
    }
  }'
```

### Tenant Configuration

#### Resource Limits
```yaml
tenant_settings:
  max_printers: 10
  max_users: 50
  storage_quota: 10737418240  # 10GB
  monthly_print_hours: 720
  concurrent_prints: 5
  api_rate_limit: 1000
```

#### Custom Settings
```yaml
tenant_customization:
  branding:
    logo_url: "https://acme.com/logo.png"
    primary_color: "#0066cc"
    secondary_color: "#ffffff"

  features:
    enable_advanced_slicing: true
    enable_multi_material: true
    enable_remote_control: true
    enable_analytics: true

  notifications:
    email_notifications: true
    webhook_notifications: true
    alert_thresholds:
      printer_offline: 300  # seconds
      print_failure: true
      low_material: true
```

## Printer Management

### Adding Printers

#### Through Dashboard
1. Navigate to **Fleet** → **Add Printer**
2. Configure printer:
   - Name and location
   - Printer model
   - Connection details
   - Capabilities
   - Assignment to tenant
3. Click **Add Printer**

#### Through API
```bash
curl -X POST https://enterprise.turbosnail.com/api/v1/printers \
  -H "Authorization: Bearer your-admin-token" \
  -H "Content-Type: application/json" \
  -d '{
    "name": "Bambu Lab X1C-001",
    "tenant_id": "tenant-001",
    "model": "bambu_x1c",
    "location": "Building A, Floor 1",
    "connection": {
      "type": "network",
      "host": "192.168.1.100",
      "port": 8888
    },
    "capabilities": {
      "max_bed_temp": 120,
      "max_extruder_temp": 300,
      "build_volume": "256x256x256",
      "multi_material": true
    }
  }'
```

### Printer Groups

#### Creating Printer Groups
```bash
curl -X POST https://enterprise.turbosnail.com/api/v1/printer-groups \
  -H "Authorization: Bearer your-admin-token" \
  -H "Content-Type: application/json" \
  -d '{
    "name": "Production Printers",
    "tenant_id": "tenant-001",
    "printer_ids": ["printer-001", "printer-002", "printer-003"],
    "description": "High-volume production printers"
  }'
```

### Printer Maintenance

#### Scheduling Maintenance
```bash
curl -X POST https://enterprise.turbosnail.com/api/v1/printers/{printer_id}/maintenance \
  -H "Authorization: Bearer your-admin-token" \
  -H "Content-Type: application/json" \
  -d '{
    "type": "scheduled",
    "description": "Nozzle replacement and calibration",
    "scheduled_at": "2023-12-15T09:00:00Z",
    "estimated_duration": 3600,
    "technician": "John Doe"
  }'
```

## Security Management

### Security Settings

#### Password Policy
```yaml
security:
  password_policy:
    min_length: 12
    require_uppercase: true
    require_lowercase: true
    require_numbers: true
    require_special_chars: true
    password_history: 12
    expiration_days: 90
```

#### Session Security
```yaml
security:
  session:
    timeout: 3600  # 1 hour
    concurrent_sessions: 3
    remember_me_duration: 604800  # 7 days
    ip_whitelist: ["192.168.1.0/24"]
    mfa_enabled: true
```

### SSL/TLS Configuration

#### Generating SSL Certificates
```bash
# Generate private key
openssl genrsa -out turbosnail.key 2048

# Generate CSR
openssl req -new -key turbosnail.key -out turbosnail.csr

# Get certificate from CA
# Or use Let's Encrypt
certbot certonly --standalone -d enterprise.turbosnail.com
```

#### Configure Nginx with SSL
```nginx
server {
    listen 443 ssl http2;
    server_name enterprise.turbosnail.com;

    ssl_certificate /etc/letsencrypt/live/enterprise.turbosnail.com/fullchain.pem;
    ssl_certificate_key /etc/letsencrypt/live/enterprise.turbosnail.com/privkey.pem;

    ssl_protocols TLSv1.2 TLSv1.3;
    ssl_ciphers HIGH:!aNULL:!MD5;
    ssl_prefer_server_ciphers on;

    # Security headers
    add_header Strict-Transport-Security "max-age=31536000; includeSubDomains" always;
    add_header X-Frame-Options DENY always;
    add_header X-Content-Type-Options nosniff always;
    add_header X-XSS-Protection "1; mode=block" always;
    add_header Referrer-Policy "strict-origin-when-cross-origin" always;
}
```

### Network Security

#### Firewall Configuration
```bash
# Configure UFW
sudo ufw enable
sudo ufw default deny incoming
sudo ufw default allow outgoing

# Allow essential services
sudo ufw allow ssh
sudo ufw allow http
sudo ufw allow https

# Allow internal communications
sudo ufw allow from 10.0.0.0/8 to any port 5432
sudo ufw allow from 10.0.0.0/8 to any port 6379
sudo ufw allow from 10.0.0.0/8 to any port 5672
```

## Monitoring and Alerting

### System Monitoring

#### Key Metrics to Monitor
- **CPU Usage**: Keep below 80%
- **Memory Usage**: Keep below 80%
- **Disk Usage**: Keep below 80%
- **Database Connections**: Monitor active connections
- **Response Times**: Keep API response times under 500ms
- **Error Rates**: Monitor HTTP 5xx errors

#### Prometheus Configuration
```yaml
# prometheus.yml
global:
  scrape_interval: 15s
  evaluation_interval: 15s

rule_files:
  - "alert_rules.yml"

scrape_configs:
  - job_name: 'turbosnail-enterprise'
    static_configs:
      - targets: ['turbosnail-enterprise:9090']
    metrics_path: '/metrics'
    scrape_interval: 15s

  - job_name: 'postgres'
    static_configs:
      - targets: ['turbosnail-postgres:5432']

  - job_name: 'redis'
    static_configs:
      - targets: ['turbosnail-redis:6379']
```

### Alert Configuration

#### Critical Alerts
```yaml
# alert_rules.yml
groups:
  - name: turbosnail-critical
    rules:
    - alert: ServiceDown
      expr: up{job="turbosnail-enterprise"} == 0
      for: 1m
      labels:
        severity: critical
      annotations:
        summary: "TurboSnail Enterprise service is down"
        description: "Service has been down for more than 1 minute"

    - alert: HighCPUUsage
      expr: 100 - (avg by(instance) (irate(node_cpu_seconds_total{mode="idle"}[5m])) * 100) > 90
      for: 5m
      labels:
        severity: critical
      annotations:
        summary: "High CPU usage detected"
        description: "CPU usage is above 90% for 5 minutes"

    - alert: HighMemoryUsage
      expr: (1 - (node_memory_MemAvailable_bytes / node_memory_MemTotal_bytes)) * 100 > 90
      for: 5m
      labels:
        severity: critical
      annotations:
        summary: "High memory usage detected"
        description: "Memory usage is above 90% for 5 minutes"
```

#### Warning Alerts
```yaml
groups:
  - name: turbosnail-warnings
    rules:
    - alert: DiskSpaceLow
      expr: (1 - (node_filesystem_avail_bytes / node_filesystem_size_bytes)) * 100 > 80
      for: 5m
      labels:
        severity: warning
      annotations:
        summary: "Disk space is running low"
        description: "Disk usage is above 80%"

    - alert: DatabaseConnectionsHigh
      expr: pg_stat_database_numbackends / pg_settings_max_connections * 100 > 80
      for: 5m
      labels:
        severity: warning
      annotations:
        summary: "Database connections are high"
        description: "Database connection usage is above 80%"
```

### Log Management

#### Log Levels
- **DEBUG**: Detailed debugging information
- **INFO**: General information about system operation
- **WARNING**: Warning conditions that should be investigated
- **ERROR**: Error conditions that should be addressed
- **CRITICAL**: Critical errors that require immediate attention

#### Log Rotation
```bash
# /etc/logrotate.d/turbosnail
/opt/turbosnail/logs/*.log {
    daily
    missingok
    rotate 30
    compress
    delaycompress
    notifempty
    create 644 turbosnail turbosnail
    postrotate
        systemctl reload turbosnail-enterprise
    endscript
}
```

## Backup and Recovery

### Backup Strategy

#### Database Backups
```bash
# Automated backup script
#!/bin/bash
BACKUP_DIR="/backups/database"
DATE=$(date +%Y%m%d_%H%M%S)
BACKUP_FILE="$BACKUP_DIR/turbosnail_$DATE.sql"

mkdir -p $BACKUP_DIR

# Create backup
pg_dump -h turbosnail-postgres -U turbosnail -d turbosnail > $BACKUP_FILE

# Compress backup
gzip $BACKUP_FILE

# Upload to cloud storage
aws s3 cp $BACKUP_FILE.gz s3://turbosnail-backups/database/

# Keep last 30 days of backups
find $BACKUP_DIR -name "*.sql.gz" -mtime +30 -delete
```

#### Application Backups
```bash
# Application backup script
#!/bin/bash
BACKUP_DIR="/backups/application"
DATE=$(date +%Y%m%d_%H%M%S)
BACKUP_FILE="$BACKUP_DIR/turbosnail_app_$DATE.tar.gz"

mkdir -p $BACKUP_DIR

# Backup application files
tar -czf $BACKUP_FILE \
  /opt/turbosnail/data \
  /opt/turbosnail/config \
  /opt/turbosnail/logs

# Upload to cloud storage
aws s3 cp $BACKUP_FILE s3://turbosnail-backups/application/

# Keep last 7 days of backups
find $BACKUP_DIR -name "*.tar.gz" -mtime +7 -delete
```

### Recovery Procedures

#### Database Recovery
```bash
# Download backup from cloud storage
aws s3 cp s3://turbosnail-backups/database/turbosnail_20231201_020000.sql.gz .

# Decompress backup
gunzip turbosnail_20231201_020000.sql.gz

# Restore database
psql -h turbosnail-postgres -U turbosnail -d turbosnail < turbosnail_20231201_020000.sql
```

#### Application Recovery
```bash
# Download application backup
aws s3 cp s3://turbosnail-backups/application/turbosnail_app_20231201_030000.tar.gz .

# Restore application files
tar -xzf turbosnail_app_20231201_030000.tar.gz -C /

# Restart services
systemctl restart turbosnail-enterprise
```

## Performance Optimization

### Application Performance

#### Caching Strategy
```yaml
cache:
  redis:
    host: "turbosnail-redis"
    port: 6379
    password: "${REDIS_PASSWORD}"
    db: 0
    pool_size: 10

  settings:
    default_ttl: 3600
    cache_queries: true
    cache_sessions: true
    cache_static_files: true
```

#### Database Optimization
```sql
-- Create indexes for frequently queried fields
CREATE INDEX idx_printers_tenant ON printers(tenant_id);
CREATE INDEX idx_printers_status ON printers(status);
CREATE INDEX idx_print_jobs_status ON print_jobs(status);
CREATE INDEX idx_print_jobs_printer ON print_jobs(printer_id);

-- Optimize database settings
ALTER SYSTEM SET shared_buffers = '256MB';
ALTER SYSTEM SET effective_cache_size = '1GB';
ALTER SYSTEM SET maintenance_work_mem = '64MB';
ALTER SYSTEM SET checkpoint_completion_target = 0.9;
```

### Network Optimization

#### Load Balancing
```nginx
upstream turbosnail_backend {
    least_conn;
    server turbosnail-1:8080 weight=3;
    server turbosnail-2:8080 weight=3;
    server turbosnail-3:8080 weight=3;
    keepalive 32;
}

server {
    listen 80;
    server_name enterprise.turbosnail.com;

    location / {
        proxy_pass http://turbosnail_backend;
        proxy_set_header Host $host;
        proxy_set_header X-Real-IP $remote_addr;
        proxy_set_header X-Forwarded-For $proxy_add_x_forwarded_for;
        proxy_set_header X-Forwarded-Proto $scheme;

        # Connection pooling
        proxy_connect_timeout 5s;
        proxy_read_timeout 30s;
        proxy_send_timeout 30s;

        # Load balancing
        proxy_next_upstream error timeout invalid_header http_500 http_502 http_503 http_504;
    }
}
```

## Troubleshooting

### Common Issues

#### Service Won't Start
```bash
# Check service status
systemctl status turbosnail-enterprise

# Check logs
journalctl -u turbosnail-enterprise -f

# Check configuration
turbosnail-enterprise --config-test

# Check dependencies
systemctl status postgresql
systemctl status redis
```

#### Database Connection Issues
```bash
# Test database connection
pg_isready -h turbosnail-postgres -U turbosnail -d turbosnail

# Check database logs
tail -f /var/log/postgresql/postgresql-15-main.log

# Check connection pool
psql -h turbosnail-postgres -U turbosnail -d turbosnail -c "SELECT * FROM pg_stat_activity;"
```

#### Performance Issues
```bash
# Check system resources
htop
df -h
free -h

# Check application performance
curl -w "@curl-format.txt" -o /dev/null -s https://enterprise.turbosnail.com/health

# Check database performance
psql -h turbosnail-postgres -U turbosnail -d turbosnail -c "SELECT * FROM pg_stat_database;"
```

### Debug Mode

#### Enable Debug Logging
```bash
# Set debug level
export TURBOSNAIL_LOG_LEVEL=DEBUG

# Enable debug mode
export TURBOSNAIL_DEBUG=true

# Restart service
systemctl restart turbosnail-enterprise
```

#### Generate Debug Bundle
```bash
# Generate debug information
turbosnail-enterprise --debug-bundle

# This creates a zip file with:
# - Configuration files
# - Log files
# - System information
# - Performance metrics
# - Database statistics
```

## Best Practices

### Security Best Practices
1. **Regular Updates**: Keep all systems and dependencies updated
2. **Strong Passwords**: Use complex passwords and change them regularly
3. **Two-Factor Authentication**: Enable 2FA for all administrator accounts
4. **Network Segmentation**: Isolate different components in separate network segments
5. **Regular Audits**: Conduct regular security audits and penetration testing
6. **Backup Testing**: Regularly test backup and recovery procedures
7. **Monitoring**: Implement comprehensive monitoring and alerting
8. **Incident Response**: Have a documented incident response plan

### Performance Best Practices
1. **Resource Monitoring**: Monitor CPU, memory, and disk usage continuously
2. **Database Optimization**: Regular database maintenance and optimization
3. **Caching**: Use Redis caching for frequently accessed data
4. **Load Balancing**: Use multiple instances with load balancing
5. **Connection Pooling**: Use connection pooling for database connections
6. **Asynchronous Processing**: Use message queues for background tasks
7. **Performance Testing**: Regular performance testing and optimization
8. **Capacity Planning**: Plan for future growth and scaling

### Operational Best Practices
1. **Documentation**: Maintain comprehensive documentation
2. **Change Management**: Implement formal change management processes
3. **Monitoring**: Comprehensive monitoring and alerting
4. **Backup Strategy**: Regular, tested backup procedures
5. **Disaster Recovery**: Test disaster recovery procedures regularly
6. **Training**: Regular training for administrators and users
7. **Automation**: Automate routine tasks where possible
8. **Review Processes**: Regular review of processes and procedures

---

*Last Updated: December 2023*