# TurboSnail Enterprise Deployment Guide

## Overview

This comprehensive guide provides detailed instructions for deploying TurboSnail Enterprise Edition in production environments. The Enterprise Edition is designed to scale to thousands of printers across multiple locations with enterprise-grade reliability, security, and performance.

## Table of Contents

1. [Architecture Overview](#architecture-overview)
2. [Prerequisites](#prerequisites)
3. [Deployment Options](#deployment-options)
4. [Quick Start](#quick-start)
5. [Configuration Management](#configuration-management)
6. [Security Setup](#security-setup)
7. [Monitoring and Alerting](#monitoring-and-alerting)
8. [Scaling and Performance](#scaling-and-performance)
9. [Disaster Recovery](#disaster-recovery)
10. [Troubleshooting](#troubleshooting)
11. [Best Practices](#best-practices)
12. [Support and Maintenance](#support-and-maintenance)

## Architecture Overview

### Enterprise Components

```
┌─────────────────────────────────────────────────────────────────┐
│                    TurboSnail Enterprise                      │
├─────────────────────────────────────────────────────────────────┤
│  ┌─────────────────┐  ┌─────────────────┐  ┌─────────────────┐  │
│  │ Enterprise      │  │ Remote          │  │ Container       │  │
│  │ Management     │  │ Monitoring      │  │ Deployment      │  │
│  │ System          │  │ System          │  │ System          │  │
│  └─────────────────┘  └─────────────────┘  └─────────────────┘  │
│                                                                 │
│  ┌─────────────────┐  ┌─────────────────┐  ┌─────────────────┐  │
│  │ Fleet           │  │ Enterprise API  │  │ Cloud           │  │
│  │ Management      │  │ System          │  │ Deployment      │  │
│  │ System          │  │                 │  │ Manager         │  │
│  └─────────────────┘  └─────────────────┘  └─────────────────┘  │
│                                                                 │
│  ┌─────────────────┐  ┌─────────────────┐  ┌─────────────────┐  │
│  │ Multi-tenant    │  │ Security &      │  │ Deployment      │  │
│  │ Architecture   │  │ Compliance      │  │ Tools           │  │
│  └─────────────────┘  └─────────────────┘  └─────────────────┘  │
└─────────────────────────────────────────────────────────────────┘
```

### Key Features

- **Centralized Fleet Management**: Manage thousands of printers from a single dashboard
- **Real-time Monitoring**: WebSocket-based real-time printer status and telemetry
- **Multi-tenant Architecture**: Isolated environments for different organizations
- **Enterprise API**: RESTful API with OAuth2 authentication and webhooks
- **Container Deployment**: Docker and Kubernetes support with auto-scaling
- **Cloud Deployment**: Multi-cloud support (AWS, Azure, GCP)
- **Security & Compliance**: SOC2, ISO27001, GDPR, HIPAA compliance ready
- **Cost Optimization**: Automated cost analysis and optimization recommendations

## Prerequisites

### System Requirements

#### Minimum Requirements
- **CPU**: 8 cores
- **Memory**: 16 GB RAM
- **Storage**: 500 GB SSD
- **Network**: 1 Gbps
- **Operating System**: Linux (Ubuntu 20.04+, RHEL 8+) or Windows Server 2019+

#### Recommended Requirements
- **CPU**: 16+ cores
- **Memory**: 32+ GB RAM
- **Storage**: 1+ TB SSD
- **Network**: 10+ Gbps
- **Load Balancer**: Hardware or software load balancer
- **Database**: PostgreSQL 15+ with replication
- **Cache**: Redis 7+ cluster

### Software Dependencies

- **Docker**: 20.10+
- **Kubernetes**: 1.25+ (for containerized deployment)
- **Helm**: 3.8+ (for Kubernetes package management)
- **Terraform**: 1.3+ (for infrastructure as code)
- **kubectl**: 1.25+ (for Kubernetes management)
- **Git**: 2.30+ (for version control)
- **OpenSSL**: 1.1.1+ (for SSL/TLS)

### Network Requirements

#### Port Requirements
- **80/443**: HTTP/HTTPS access
- **3000**: API service
- **8080**: Main application
- **9000**: WebSocket service
- **9090**: Metrics endpoint
- **6379**: Redis (if using local Redis)
- **5432**: PostgreSQL (if using local database)

#### Firewall Configuration
```bash
# Allow HTTP/HTTPS
sudo ufw allow 80/tcp
sudo ufw allow 443/tcp

# Allow API and WebSocket
sudo ufw allow 3000/tcp
sudo ufw allow 8080/tcp
sudo ufw allow 9000/tcp

# Allow metrics
sudo ufw allow 9090/tcp
```

## Deployment Options

### Option 1: Docker Compose (Quick Start)

#### Step 1: Clone the Repository
```bash
git clone https://github.com/turbosnail/turbosnail-enterprise.git
cd turbosnail-enterprise
```

#### Step 2: Configure Environment Variables
```bash
cp .env.enterprise.example .env.enterprise
```

Edit `.env.enterprise`:
```env
# Database Configuration
DB_PASSWORD=your-secure-database-password
POSTGRES_DB=turbosnail
POSTGRES_USER=turbosnail

# Redis Configuration
REDIS_PASSWORD=your-secure-redis-password

# Application Configuration
JWT_SECRET=your-secure-jwt-secret
API_KEY=your-secure-api-key
GRAFANA_PASSWORD=your-secure-grafana-password

# Cloud Configuration (if applicable)
AWS_ACCESS_KEY_ID=your-aws-access-key
AWS_SECRET_ACCESS_KEY=your-aws-secret-key
AWS_REGION=us-east-1
```

#### Step 3: Deploy with Docker Compose
```bash
# Start all services
docker-compose -f docker-compose.enterprise.yml up -d

# Check status
docker-compose -f docker-compose.enterprise.yml ps
```

#### Step 4: Verify Deployment
```bash
# Check application health
curl http://localhost:8080/health

# Check API health
curl http://localhost:3000/health

# Access the web interface
open http://localhost:8080
```

### Option 2: Kubernetes Deployment

#### Step 1: Prepare Kubernetes Cluster
```bash
# Set up kubectl context
kubectl config use-context your-cluster

# Create namespace
kubectl create namespace turbosnail-enterprise
```

#### Step 2: Configure Secrets
```bash
# Create secrets from environment file
kubectl create secret generic turbosnail-secrets \
  --from-env-file=.env.enterprise \
  --namespace=turbosnail-enterprise
```

#### Step 3: Deploy Infrastructure
```bash
# Deploy PostgreSQL
kubectl apply -f kubernetes/postgres.yaml

# Deploy Redis
kubectl apply -f kubernetes/redis.yaml

# Deploy RabbitMQ
kubectl apply -f kubernetes/rabbitmq.yaml

# Deploy monitoring stack
kubectl apply -f kubernetes/monitoring.yaml
```

#### Step 4: Deploy Application
```bash
# Apply the main deployment
kubectl apply -f enterprise/kubernetes_deployment.yaml

# Check deployment status
kubectl get pods -n turbosnail-enterprise
```

#### Step 5: Configure Ingress
```bash
# Set up ingress for external access
kubectl apply -f kubernetes/ingress.yaml

# Get ingress URL
kubectl get ingress -n turbosnail-enterprise
```

### Option 3: Cloud Deployment (AWS)

#### Step 1: Configure AWS Credentials
```bash
aws configure
```

#### Step 2: Deploy with Terraform
```bash
cd terraform/aws

# Initialize Terraform
terraform init

# Plan deployment
terraform plan

# Apply deployment
terraform apply
```

#### Step 3: Configure Application
```bash
# Get outputs from Terraform
terraform output -json

# Update configuration with AWS-specific values
```

### Option 4: On-Premise Deployment

#### Step 1: Prepare Servers
- **Application Servers**: 3+ servers for high availability
- **Database Servers**: PostgreSQL cluster with replication
- **Cache Servers**: Redis cluster
- **Load Balancer**: HAProxy or Nginx
- **Monitoring**: Prometheus, Grafana, ELK stack

#### Step 2: Install Dependencies
```bash
# On all application servers
sudo apt update
sudo apt install -y docker.io docker-compose
sudo systemctl enable docker
sudo systemctl start docker
```

#### Step 3: Deploy Application Stack
```bash
# Use Docker Compose for on-premise
docker-compose -f docker-compose.enterprise.yml up -d
```

## Configuration Management

### Environment Configuration

#### Development Environment
```yaml
# config/development.yaml
environment: development
log_level: DEBUG
debug: true
database:
  host: localhost
  port: 5432
  name: turbosnail_dev
redis:
  host: localhost
  port: 6379
security:
  enable_ssl: false
  require_auth: false
```

#### Production Environment
```yaml
# config/production.yaml
environment: production
log_level: INFO
debug: false
database:
  host: turbosnail-postgres
  port: 5432
  name: turbosnail
  ssl_mode: require
redis:
  host: turbosnail-redis
  port: 6379
  password: ${REDIS_PASSWORD}
security:
  enable_ssl: true
  require_auth: true
  jwt_secret: ${JWT_SECRET}
```

### Database Configuration

#### PostgreSQL Configuration
```sql
-- Initialize database
CREATE DATABASE turbosnail;
CREATE USER turbosnail WITH PASSWORD 'your-secure-password';
GRANT ALL PRIVILEGES ON DATABASE turbosnail TO turbosnail;

-- Create tables (example)
CREATE TABLE printers (
    id SERIAL PRIMARY KEY,
    name VARCHAR(255) NOT NULL,
    tenant_id VARCHAR(255) NOT NULL,
    status VARCHAR(50) DEFAULT 'offline',
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

-- Create indexes
CREATE INDEX idx_printers_tenant ON printers(tenant_id);
CREATE INDEX idx_printers_status ON printers(status);
```

### Redis Configuration

#### Redis Configuration
```conf
# redis.conf
port 6379
bind 127.0.0.1
requirepass your-secure-redis-password
maxmemory 2gb
maxmemory-policy allkeys-lru
save 900 1
save 300 10
save 60 10000
```

## Security Setup

### SSL/TLS Configuration

#### Generate SSL Certificates
```bash
# Generate private key
openssl genrsa -out turbosnail.key 2048

# Generate CSR
openssl req -new -key turbosnail.key -out turbosnail.csr

# Generate self-signed certificate (for development)
openssl x509 -req -days 365 -in turbosnail.csr -signkey turbosnail.key -out turbosnail.crt

# Or use Let's Encrypt for production
certbot certonly --standalone -d enterprise.yourdomain.com
```

#### Configure Nginx with SSL
```nginx
server {
    listen 443 ssl http2;
    server_name enterprise.yourdomain.com;

    ssl_certificate /etc/letsencrypt/live/enterprise.yourdomain.com/fullchain.pem;
    ssl_certificate_key /etc/letsencrypt/live/enterprise.yourdomain.com/privkey.pem;

    ssl_protocols TLSv1.2 TLSv1.3;
    ssl_ciphers HIGH:!aNULL:!MD5;
    ssl_prefer_server_ciphers on;

    location / {
        proxy_pass http://turbosnail-enterprise:8080;
        proxy_set_header Host $host;
        proxy_set_header X-Real-IP $remote_addr;
        proxy_set_header X-Forwarded-For $proxy_add_x_forwarded_for;
        proxy_set_header X-Forwarded-Proto $scheme;
    }
}
```

### Authentication and Authorization

#### OAuth2 Configuration
```yaml
# config/oauth2.yaml
oauth2:
  providers:
    google:
      client_id: your-google-client-id
      client_secret: your-google-client-secret
      redirect_uri: https://enterprise.yourdomain.com/auth/google/callback
    microsoft:
      client_id: your-microsoft-client-id
      client_secret: your-microsoft-client-secret
      redirect_uri: https://enterprise.yourdomain.com/auth/microsoft/callback
```

#### API Keys Management
```bash
# Generate API key
curl -X POST https://enterprise.yourdomain.com/api/v1/api-keys \
  -H "Authorization: Bearer your-jwt-token" \
  -H "Content-Type: application/json" \
  -d '{
    "name": "Production API Key",
    "permissions": ["read", "write"],
    "expires_at": "2024-12-31T23:59:59Z"
  }'
```

### Network Security

#### Firewall Configuration
```bash
# Configure UFW
sudo ufw enable
sudo ufw default deny incoming
sudo ufw default allow outgoing

# Allow specific services
sudo ufw allow ssh
sudo ufw allow http
sudo ufw allow https
sudo ufw allow from 10.0.0.0/8 to any port 5432  # Internal database
sudo ufw allow from 10.0.0.0/8 to any port 6379  # Internal Redis
```

#### Network Policies (Kubernetes)
```yaml
apiVersion: networking.k8s.io/v1
kind: NetworkPolicy
metadata:
  name: turbosnail-network-policy
  namespace: turbosnail-enterprise
spec:
  podSelector: {}
  policyTypes:
  - Ingress
  - Egress
  ingress:
  - from:
    - namespaceSelector:
        matchLabels:
          name: turbosnail-enterprise
  egress:
  - to:
    - namespaceSelector:
        matchLabels:
          name: turbosnail-enterprise
```

## Monitoring and Alerting

### Prometheus Configuration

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

#### Alert Rules
```yaml
# alert_rules.yml
groups:
  - name: turbosnail
    rules:
    - alert: HighCPUUsage
      expr: 100 - (avg by(instance) (irate(node_cpu_seconds_total{mode="idle"}[5m])) * 100) > 80
      for: 5m
      labels:
        severity: warning
      annotations:
        summary: "High CPU usage detected"
        description: "CPU usage is above 80% for 5 minutes"

    - alert: HighMemoryUsage
      expr: (1 - (node_memory_MemAvailable_bytes / node_memory_MemTotal_bytes)) * 100 > 90
      for: 5m
      labels:
        status: critical
      annotations:
        summary: "High memory usage detected"
        description: "Memory usage is above 90% for 5 minutes"
```

### Grafana Dashboards

#### Import Pre-built Dashboards
```bash
# Import dashboards
kubectl create configmap grafana-dashboards \
  --from-file=monitoring/grafana/dashboards/ \
  --namespace=turbosnail-enterprise
```

### ELK Stack for Logging

#### Logstash Configuration
```conf
# logstash.conf
input {
  beats {
    port => 5044
  }
}

filter {
  if [type] == "turbosnail" {
    grok {
      match => { "message" => "%{TIMESTAMP_ISO8601:timestamp} %{LOGLEVEL:level} %{GREEDYDATA:message}" }
    }
    date {
      match => [ "timestamp", "ISO8601" ]
    }
  }
}

output {
  elasticsearch {
    hosts => ["elasticsearch:9200"]
    index => "turbosnail-%{+YYYY.MM.dd}"
  }
}
```

## Scaling and Performance

### Horizontal Scaling

#### Kubernetes Horizontal Pod Autoscaler
```yaml
apiVersion: autoscaling/v2
kind: HorizontalPodAutoscaler
metadata:
  name: turbosnail-enterprise-hpa
spec:
  scaleTargetRef:
    apiVersion: apps/v1
    kind: Deployment
    name: turbosnail-enterprise
  minReplicas: 3
  maxReplicas: 10
  metrics:
  - type: Resource
    resource:
      name: cpu
      target:
        type: Utilization
        averageUtilization: 70
  - type: Resource
    resource:
      name: memory
      target:
        type: Utilization
        averageUtilization: 80
```

### Database Scaling

#### PostgreSQL Read Replicas
```sql
-- Configure read replicas
ALTER SYSTEM SET hot_standby = on;
ALTER SYSTEM SET max_wal_senders = 5;
ALTER SYSTEM SET wal_level = replica;

-- Create replication user
CREATE ROLE replicator WITH REPLICATION LOGIN PASSWORD 'replication-password';
```

#### Redis Cluster
```bash
# Create Redis cluster
redis-cli --cluster create \
  127.0.0.1:7000 127.0.0.1:7001 127.0.0.1:7002 \
  127.0.0.1:7003 127.0.0.1:7004 127.0.0.1:7005 \
  --cluster-replicas 1
```

### Load Balancing

#### Nginx Load Balancer Configuration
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
  server_name enterprise.yourdomain.com;

  location / {
    proxy_pass http://turbosnail_backend;
    proxy_set_header Host $host;
    proxy_set_header X-Real-IP $remote_addr;
    proxy_set_header X-Forwarded-For $proxy_add_x_forwarded_for;
    proxy_set_header X-Forwarded-Proto $scheme;

    # Health check
    proxy_connect_timeout 5s;
    proxy_read_timeout 30s;
    proxy_send_timeout 30s;
  }
}
```

## Disaster Recovery

### Backup Strategy

#### Database Backups
```bash
# Create backup script
cat > backup-database.sh << 'EOF'
#!/bin/bash
BACKUP_DIR="/backups/database"
DATE=$(date +%Y%m%d_%H%M%S)
BACKUP_FILE="$BACKUP_DIR/turbosnail_$DATE.sql"

mkdir -p $BACKUP_DIR

# Create backup
pg_dump -h turbosnail-postgres -U turbosnail -d turbosnail > $BACKUP_FILE

# Compress backup
gzip $BACKUP_FILE

# Keep last 7 days of backups
find $BACKUP_DIR -name "*.sql.gz" -mtime +7 -delete
EOF

chmod +x backup-database.sh
```

#### Application Backups
```bash
# Create application backup
cat > backup-application.sh << 'EOF'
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

# Keep last 7 days of backups
find $BACKUP_DIR -name "*.tar.gz" -mtime +7 -delete
EOF

chmod +x backup-application.sh
```

#### Automated Backups with Cron
```bash
# Add to crontab
echo "0 2 * * * /path/to/backup-database.sh" | crontab -
echo "0 3 * * * /path/to/backup-application.sh" | crontab -
```

### Disaster Recovery Plan

#### Recovery Procedures
```bash
# Restore database
gunzip /backups/database/turbosnail_20231201_020000.sql.gz
psql -h turbosnail-postgres -U turbosnail -d turbosnail < /backups/database/turbosnail_20231201_020000.sql

# Restore application
tar -xzf /backups/application/turbosnail_app_20231201_030000.tar.gz -C /
```

## Troubleshooting

### Common Issues

#### Application Won't Start
```bash
# Check logs
docker-compose -f docker-compose.enterprise.yml logs turbosnail-enterprise

# Check health endpoint
curl http://localhost:8080/health

# Check resource usage
docker stats
```

#### Database Connection Issues
```bash
# Test database connection
pg_isready -h turbosnail-postgres -U turbosnail -d turbosnail

# Check database logs
docker-compose -f docker-compose.enterprise.yml logs turbosnail-postgres
```

#### Performance Issues
```bash
# Check CPU and memory usage
top
htop

# Check database performance
psql -h turbosnail-postgres -U turbosnail -d turbosnail -c "SELECT * FROM pg_stat_activity;"

# Check Redis performance
redis-cli info memory
```

### Debug Commands

#### Application Debugging
```bash
# Enable debug logging
export TURBOSNAIL_LOG_LEVEL=DEBUG

# View real-time logs
docker-compose -f docker-compose.enterprise.yml logs -f turbosnail-enterprise

# Check application metrics
curl http://localhost:9090/metrics
```

#### Network Debugging
```bash
# Test network connectivity
ping turbosnail-postgres
ping turbosnail-redis

# Check port availability
netstat -tulpn | grep :8080
netstat -tulpn | grep :3000

# Test API endpoint
curl -v http://localhost:3000/api/v1/health
```

## Best Practices

### Security Best Practices

1. **Use Strong Passwords**: All passwords should be at least 16 characters with mixed case, numbers, and symbols
2. **Enable SSL/TLS**: Always use HTTPS for all communications
3. **Regular Updates**: Keep all dependencies and systems updated
4. **Access Control**: Implement role-based access control (RBAC)
5. **Audit Logging**: Enable comprehensive audit logging
6. **Network Segmentation**: Isolate different components in separate network segments
7. **Regular Backups**: Implement automated, tested backup procedures
8. **Security Scanning**: Regular security vulnerability scanning

### Performance Best Practices

1. **Monitor Resource Usage**: Keep CPU, memory, and disk usage below 80%
2. **Use Caching**: Implement Redis caching for frequently accessed data
3. **Database Optimization**: Regular database maintenance and optimization
4. **Load Balancing**: Use multiple instances with load balancing
5. **Content Delivery**: Use CDN for static assets
6. **Connection Pooling**: Use connection pooling for database connections
7. **Asynchronous Processing**: Use message queues for background tasks
8. **Performance Testing**: Regular performance testing and optimization

### Operational Best Practices

1. **Documentation**: Maintain comprehensive documentation
2. **Monitoring**: Implement comprehensive monitoring and alerting
3. **Version Control**: Use Git for all configuration files
4. **Infrastructure as Code**: Use Terraform for infrastructure management
5. **CI/CD Pipeline**: Implement automated deployment pipelines
6. **Testing**: Automated testing at all levels
7. **Disaster Recovery**: Regular disaster recovery testing
8. **Capacity Planning**: Regular capacity planning and scaling

## Support and Maintenance

### Maintenance Schedule

#### Daily Tasks
- Review system health and performance metrics
- Check for security updates and patches
- Review alert logs and respond to critical alerts
- Verify backup completion

#### Weekly Tasks
- Database maintenance and optimization
- Review storage usage and cleanup
- Update security patches
- Test disaster recovery procedures

#### Monthly Tasks
- Performance tuning and optimization
- Security audit and compliance review
- Capacity planning review
- Documentation updates

### Support Resources

#### Documentation
- [API Documentation](./API_DOCUMENTATION.md)
- [User Manual](./USER_MANUAL.md)
- [Troubleshooting Guide](./TROUBLESHOOTING_GUIDE.md)

#### Community Support
- GitHub Issues: https://github.com/turbosnail/turbosnail-enterprise/issues
- Community Forum: https://community.turbosnail.com
- Documentation: https://docs.turbosnail.com

#### Enterprise Support
- Email: enterprise-support@turbosnail.com
- Phone: +1-555-TURBOSNAIL
- Support Portal: https://support.turbosnail.com

### Update Management

#### Update Process
1. **Backup Current System**: Create full backup before updates
2. **Review Release Notes**: Understand changes and potential impacts
3. **Test in Staging**: Deploy to staging environment first
4. **Schedule Maintenance**: Plan during maintenance window
5. **Deploy Update**: Use rolling update or blue-green deployment
6. **Monitor System**: Watch for issues after deployment
7. **Rollback if Needed**: Have rollback procedure ready

#### Rollback Procedure
```bash
# Stop current deployment
docker-compose -f docker-compose.enterprise.yml down

# Restore previous version
docker tag turbosnail/enterprise:previous turbosnail/enterprise:latest

# Restart services
docker-compose -f docker-compose.enterprise.yml up -d

# Verify rollback
curl http://localhost:8080/health
```

---

## Conclusion

This deployment guide provides comprehensive instructions for deploying TurboSnail Enterprise Edition in production environments. Following these guidelines will ensure a secure, scalable, and reliable deployment that can handle enterprise-scale 3D printing operations.

For additional support or questions, please refer to the support resources listed above or contact the TurboSnail Enterprise support team.

*Last Updated: December 2023*