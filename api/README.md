# 🐌 TurboSnail Cloud Infrastructure Setup

Production-grade cloud server infrastructure for TurboSnail's Bambu Lab integration with free tier options.

## 📋 Overview

This repository contains complete cloud infrastructure setup for TurboSnail's Bambu Lab printer integration, including:

- **MQTT Broker**: Real-time communication with Bambu printers
- **Web API Server**: RESTful API for printer management and control
- **Database**: User accounts, printer profiles, and print job tracking
- **SSL/TLS**: Secure connections with automatic certificate management
- **File Storage**: G-code and 3D model file handling
- **Monitoring**: System health and performance tracking

## 🚀 Quick Start

### Option 1: Railway (Recommended for beginners)

Railway offers $5 free credit and automatic SSL. Perfect for getting started quickly.

```bash
# Install Railway CLI
npm install -g @railway/cli

# Deploy to Railway
./deploy.sh railway

# Or manually:
railway login
railway up
```

**Free Tier Limits:**
- $5 credit (approximately 1 month of usage)
- Automatic HTTPS/SSL
- Custom domains supported
- No time limits

### Option 2: Render (Free with limitations)

Render provides a free tier with automatic SSL but has strict limitations.

```bash
# Deploy to Render
./deploy.sh render your-domain.com your-email@example.com

# Note: Manual setup required via Render dashboard
```

**Free Tier Limits:**
- Free PostgreSQL for 90 days (then deleted!)
- Services sleep after 15 minutes of inactivity
- 750 hours/month compute time
- Custom domains on paid plans only

### Option 3: Self-Hosted Docker (Full control)

Complete Docker setup with all services included.

```bash
# Deploy with Docker
./deploy.sh docker api.yourdomain.com admin@yourdomain.com

# Services will be available at:
# - API: http://localhost:3000
# - MQTT: localhost:1883
# - Database: localhost:27017
```

## 🔧 Service Recommendations

### MQTT Broker Services

| Service | Free Tier | Pros | Cons | Best For |
|---------|-----------|------|------|----------|
| **EMQX Cloud** | 1M session minutes/month | Reliable, MQTT 5.0 support | Limited free quota | Production testing |
| **HiveMQ Cloud** | Free trial | Excellent documentation | Trial expires | Learning/Development |
| **MyQttHub** | Free plan available | Web management panel | Limited features | Small projects |
| **Self-hosted Mosquitto** | Unlimited | Full control, no limits | Requires server management | Production use |

**Recommendation**: Start with **EMQX Cloud** for development, move to **self-hosted Mosquitto** for production.

### Database Services

| Service | Free Tier | Pros | Cons | Best For |
|---------|-----------|------|------|----------|
| **MongoDB Atlas** | 512MB storage | NoSQL, built-in sharding | Storage limit | Document-based apps |
| **Railway PostgreSQL** | $5 credit | Automatic backups | Pay-as-you-go | Development |
| **Supabase** | 500MB database | Real-time features | PostgreSQL only | Modern web apps |
| **Self-hosted MongoDB** | Unlimited | No limits, full control | Requires maintenance | Production |

**Recommendation**: **MongoDB Atlas** for development, **self-hosted** for production.

### Hosting Platforms

| Platform | Free Tier | SSL | Custom Domain | Best For |
|----------|-----------|-----|---------------|----------|
| **Railway** | $5 credit | ✅ Automatic | ✅ Free | Quick deployment |
| **Render** | Limited free | ✅ Automatic | ❌ Paid only | Static sites |
| **Vercel** | Generous free | ✅ Automatic | ✅ Free | Frontend apps |
| **AWS/Azure/GCP** | 12-month trials | Manual setup | Manual setup | Enterprise |
| **DigitalOcean** | $200 credit | Manual setup | Manual setup | Full control |

**Recommendation**: **Railway** for beginners, **DigitalOcean** for production.

## 📁 Project Structure

```
api/
├── server_config.js          # Main Express server with MQTT integration
├── database_setup.js         # Multi-database setup (MongoDB/PostgreSQL)
├── ssl_config.js             # SSL/TLS certificate management
├── mqtt_config.json          # MQTT broker configurations
├── package.json              # Dependencies and scripts
├──
├── deploy.sh                 # Automated deployment script
├── Dockerfile                # Docker container configuration
├── docker-compose.yml        # Multi-service Docker setup
├── railway.toml              # Railway platform configuration
├── render.yaml               # Render platform configuration
└── README.md                 # This file
```

## ⚙️ Configuration

### Environment Variables

Create a `.env` file or set these environment variables:

```bash
# Server Configuration
NODE_ENV=production
PORT=3000

# Database (choose one)
MONGODB_ATLAS_URL=mongodb+srv://user:pass@cluster.mongodb.net/turbosnail
RAILWAY_POSTGRES_URL=postgresql://user:pass@host:port/database

# Authentication
JWT_SECRET=your-super-secret-jwt-key-change-this-in-production

# MQTT Configuration
MQTT_URL=mqtt://broker.emqx.io:1883
MQTT_PASSWORD=your-mqtt-password

# File Upload
MAX_FILE_SIZE=100MB
UPLOADS_DIR=./uploads

# Security
CORS_ORIGIN=https://turbosnail.com
FORCE_HTTPS=true

# SSL/TLS (for self-hosted)
SSL_CERT_PATH=/etc/letsencrypt/live/your-domain.com/fullchain.pem
SSL_KEY_PATH=/etc/letsencrypt/live/your-domain.com/privkey.pem
```

### MQTT Topic Structure

```
turbosnail/
├── printer/{device_id}/
│   ├── status              # Printer status updates (QoS 1)
│   ├── command             # Control commands (QoS 2)
│   ├── upload              # File transfer (QoS 2)
│   └── response            # Command responses (QoS 1)
├── heartbeat               # System heartbeat (QoS 0)
└── system/status           # System-wide status (QoS 1)
```

## 🔐 Security Features

### Authentication & Authorization
- JWT-based authentication
- Bcrypt password hashing (12 rounds)
- Rate limiting (100 requests/15 minutes)
- Input validation and sanitization

### Network Security
- HTTPS enforcement in production
- CORS protection with configurable origins
- Security headers (HSTS, CSP, XSS protection)
- Request body size limits

### MQTT Security
- Client ID authentication
- Topic-based access control
- Connection timeout and keepalive
- Retry logic with exponential backoff

## 📊 API Endpoints

### Authentication
- `POST /api/auth/register` - Register new user
- `POST /api/auth/login` - User login

### Printer Management
- `GET /api/printers` - List user's printers
- `POST /api/printers` - Register new printer
- `DELETE /api/printers/:id` - Remove printer

### Print Jobs
- `GET /api/jobs` - List print jobs
- `POST /api/jobs/upload` - Upload G-code file
- `GET /api/jobs/:id` - Get job details
- `DELETE /api/jobs/:id` - Cancel job

### Printer Control
- `POST /api/printers/:id/command` - Send control command
  - Commands: `start`, `pause`, `resume`, `cancel`, `home`

### System Health
- `GET /health` - System health check
- `GET /health/ssl` - SSL certificate status
- `GET /api/stats` - System statistics

## 🚀 Deployment Guide

### 1. Railway Deployment (Easiest)

```bash
# 1. Install Railway CLI
npm install -g @railway/cli

# 2. Login to Railway
railway login

# 3. Initialize project
railway init

# 4. Deploy
railway up

# 5. Set environment variables
railway variables set MONGODB_ATLAS_URL="your-mongodb-url"
railway variables set JWT_SECRET="$(openssl rand -base64 32)"
```

**Cost**: $5 free credit, then pay-as-you-go (~$5-20/month)

### 2. Render Deployment

```bash
# 1. Push code to GitHub
git add .
git commit -m "Initial commit"
git push origin main

# 2. Go to https://dashboard.render.com
# 3. Create new "Blueprint"
# 4. Connect GitHub repository
# 5. Render auto-deploys using render.yaml
```

**Cost**: Free tier available (with limitations)

### 3. Self-Hosted Docker

```bash
# 1. Set up server (Ubuntu 20.04+ recommended)
sudo apt update && sudo apt install docker.io docker-compose

# 2. Clone repository
git clone <your-repo> && cd turbosnail-api

# 3. Configure environment
cp .env.example .env
nano .env  # Edit configuration

# 4. Deploy with Docker
./deploy.sh docker your-domain.com admin@your-domain.com

# 5. Set up SSL certificates
./setup-ssl.sh
```

**Cost**: Server costs only (~$5-50/month depending on server)

### 4. AWS/Azure/GCP (Advanced)

For enterprise deployment, use the provided Terraform scripts:

```bash
# AWS deployment
cd terraform/aws
terraform init
terraform plan -var="domain=api.turbosnail.com"
terraform apply

# Includes:
# - ECS Fargate for API server
# - RDS for database
# - ALB with SSL termination
# - CloudWatch monitoring
```

## 🔍 Monitoring & Debugging

### Health Checks

```bash
# Check API server
curl https://api.turbosnail.com/health

# Check SSL certificate
curl https://api.turbosnail.com/health/ssl

# Check MQTT broker
mosquitto_pub -h broker.emqx.io -t "test" -m "hello"
```

### Logs and Monitoring

**Railway**: Built-in logs and metrics dashboard
**Render**: Application logs in dashboard
**Docker**: Use included Prometheus + Grafana setup

```bash
# View Docker logs
docker-compose logs -f turbosnail-api

# Monitor system metrics
open http://localhost:3001  # Grafana dashboard
```

## 🐛 Troubleshooting

### Common Issues

**MQTT Connection Failed**
```bash
# Test MQTT broker connectivity
telnet broker.emqx.io 1883

# Check firewall rules
sudo ufw status
```

**Database Connection Failed**
```bash
# Test MongoDB connection
mongosh "mongodb+srv://your-connection-string"

# Check PostgreSQL connection
psql "postgresql://your-connection-string"
```

**SSL Certificate Issues**
```bash
# Check certificate validity
openssl x509 -in /etc/letsencrypt/live/your-domain.com/fullchain.pem -text -noout

# Renew certificates
sudo certbot renew --dry-run
```

**File Upload Issues**
- Check `MAX_FILE_SIZE` environment variable
- Verify disk space: `df -h`
- Check file permissions: `ls -la uploads/`

### Performance Optimization

1. **Database Indexing**: Ensure proper indexes on frequently queried fields
2. **MQTT QoS**: Use appropriate QoS levels (0 for heartbeat, 2 for critical commands)
3. **File Compression**: Enable gzip compression for large file transfers
4. **Caching**: Implement Redis caching for frequently accessed data

## 📞 Support

- **Documentation**: [https://docs.turbosnail.com](https://docs.turbosnail.com)
- **GitHub Issues**: [https://github.com/turbosnail/cloud-infrastructure/issues](https://github.com/turbosnail/cloud-infrastructure/issues)
- **Discord Community**: [https://discord.gg/turbosnail](https://discord.gg/turbosnail)
- **Email Support**: [support@turbosnail.com](mailto:support@turbosnail.com)

## 📄 License

MIT License - see [LICENSE](LICENSE) file for details.

---

**Made with ❤️ by the TurboSnail Team**

*Production-grade 3D slicer for makers and commercial use*