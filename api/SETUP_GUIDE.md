# 🚀 TurboSnail Cloud Setup Guide

Complete step-by-step guide to set up TurboSnail's cloud infrastructure for Bambu Lab integration.

## 📋 Prerequisites

Before starting, ensure you have:

- Node.js 18+ installed
- Git installed
- A Bambu Lab printer (P1P, P1S, A1, X1C, etc.)
- Basic command line knowledge

## 🎯 Setup Options

Choose the option that best fits your needs:

| Option | Difficulty | Cost | Time | Best For |
|--------|------------|------|------|----------|
| **Railway** | ⭐ Easy | $5 credit free | 5 min | Beginners |
| **Render** | ⭐⭐ Medium | Free (limited) | 10 min | Testing |
| **Self-hosted** | ⭐⭐⭐ Advanced | Server cost only | 30 min | Production |

---

## 🚄 Option 1: Railway (Recommended)

Railway is the easiest option with $5 free credit and automatic SSL.

### Step 1: Create Accounts

1. **Railway Account**: [Sign up at railway.app](https://railway.app)
2. **MongoDB Atlas**: [Sign up at mongodb.com](https://www.mongodb.com/cloud/atlas)
3. **GitHub Account**: For code deployment

### Step 2: Set Up MongoDB Atlas

1. Create a new cluster (free M0 tier)
2. Create database user:
   - Username: `turbosnail`
   - Password: Generate secure password
3. Add IP addresses to whitelist: `0.0.0.0/0` (all IPs)
4. Get connection string:
   ```
   mongodb+srv://turbosnail:<password>@cluster0.mongodb.net/turbosnail?retryWrites=true&w=majority
   ```

### Step 3: Deploy to Railway

```bash
# 1. Install Railway CLI
npm install -g @railway/cli

# 2. Clone the project
git clone <project-url>
cd turbosnail-api

# 3. Login to Railway
railway login

# 4. Create new project
railway init

# 5. Deploy
railway up
```

### Step 4: Configure Environment Variables

In Railway dashboard, set these variables:

```bash
NODE_ENV=production
MONGODB_ATLAS_URL=<your-mongodb-connection-string>
JWT_SECRET=<generate-with: openssl rand -base64 32>
MQTT_URL=mqtt://broker.emqx.io:1883
MQTT_PASSWORD=<generate-random-password>
MAX_FILE_SIZE=100MB
CORS_ORIGIN=https://your-domain.com
```

### Step 5: Set Up Custom Domain (Optional)

1. Go to Railway project settings
2. Add custom domain: `api.yourdomain.com`
3. Update DNS: Add CNAME record pointing to Railway URL
4. SSL certificate will be automatically generated

### ✅ Railway Setup Complete!

Your API will be available at: `https://your-project.railway.app`

**Next Steps:**
- Test API endpoints
- Connect your Bambu printer
- Start printing!

---

## 🎨 Option 2: Render

Free tier with automatic SSL, but with usage limitations.

### Step 1: Create Accounts

1. **Render Account**: [Sign up at render.com](https://render.com)
2. **GitHub Account**: Required for deployment
3. **MongoDB Atlas**: Same as Railway setup above

### Step 2: Prepare Repository

1. Fork/clone the project to your GitHub
2. Ensure `render.yaml` is in the root directory
3. Push code to GitHub

### Step 3: Deploy to Render

1. Go to [Render Dashboard](https://dashboard.render.com)
2. Click "New" → "Blueprint"
3. Connect your GitHub repository
4. Render will automatically deploy using `render.yaml`

### Step 4: Configure Environment Variables

In Render dashboard, add these secrets:

```bash
MONGODB_ATLAS_URL=<your-mongodb-connection-string>
JWT_SECRET=<generate-with: openssl rand -base64 32>
MQTT_PASSWORD=<generate-random-password>
```

### ⚠️ Render Limitations

- **Database**: Free PostgreSQL deleted after 90 days
- **Sleep**: Services sleep after 15 minutes inactivity
- **Custom Domain**: Only on paid plans
- **Cold Start**: Slow wake-up from sleep

### ✅ Render Setup Complete!

Your API will be available at: `https://your-service.onrender.com`

---

## 🐳 Option 3: Self-Hosted (Advanced)

Full control with Docker deployment on your own server.

### Step 1: Get a Server

**Recommended Providers:**
- **DigitalOcean**: $200 credit, good documentation
- **Linode**: $100 credit, excellent support
- **Vultr**: $100 credit, global locations
- **AWS/GCP/Azure**: Free tier available

**Server Requirements:**
- Ubuntu 20.04+ or similar
- 2GB RAM minimum
- 20GB storage minimum
- Public IP address

### Step 2: Domain and DNS Setup

1. Purchase domain (or use existing)
2. Point these subdomains to your server IP:
   - `api.yourdomain.com`
   - `mqtt.yourdomain.com`
3. Wait for DNS propagation (up to 24 hours)

### Step 3: Server Preparation

```bash
# Connect to your server
ssh root@your-server-ip

# Update system
sudo apt update && sudo apt upgrade -y

# Install Docker
curl -fsSL https://get.docker.com -o get-docker.sh
sudo sh get-docker.sh

# Install Docker Compose
sudo curl -L "https://github.com/docker/compose/releases/latest/download/docker-compose-$(uname -s)-$(uname -m)" -o /usr/local/bin/docker-compose
sudo chmod +x /usr/local/bin/docker-compose

# Install Git
sudo apt install git -y
```

### Step 4: Deploy Application

```bash
# Clone project
git clone <project-url>
cd turbosnail-api

# Configure environment
cp .env.example .env
nano .env  # Edit with your settings

# Deploy with Docker
./deploy.sh docker api.yourdomain.com admin@yourdomain.com
```

### Step 5: Set Up SSL Certificates

```bash
# Run SSL setup script (generated by deployment)
sudo ./setup-ssl.sh

# Or manually with certbot:
sudo apt install certbot
sudo certbot certonly --standalone -d api.yourdomain.com -d mqtt.yourdomain.com
```

### Step 6: Configure Firewall

```bash
# Allow necessary ports
sudo ufw allow 22    # SSH
sudo ufw allow 80    # HTTP
sudo ufw allow 443   # HTTPS
sudo ufw allow 1883  # MQTT
sudo ufw enable
```

### ✅ Self-Hosted Setup Complete!

Your services will be available at:
- **API**: `https://api.yourdomain.com`
- **MQTT**: `mqtt://mqtt.yourdomain.com:1883`
- **Monitoring**: `http://your-server-ip:3001`

---

## 🔧 Post-Setup Configuration

### Test API Endpoints

```bash
# Health check
curl https://your-api-url/health

# Register test user
curl -X POST https://your-api-url/api/auth/register \
  -H "Content-Type: application/json" \
  -d '{"username":"test","email":"test@example.com","password":"test123"}'
```

### Connect Bambu Printer

1. Enable Developer Mode on your printer
2. Note the IP address and access code
3. Use TurboSnail app to add printer:
   ```json
   {
     "deviceId": "01P00A123456789",
     "name": "My Bambu P1S",
     "model": "P1S",
     "ipAddress": "192.168.1.100",
     "accessCode": "12345678"
   }
   ```

### Monitor System Health

**Railway/Render**: Use built-in dashboards

**Self-hosted**: Access monitoring at:
- Grafana: `http://your-server-ip:3001` (admin/admin123)
- Prometheus: `http://your-server-ip:9090`

---

## 🐛 Troubleshooting

### Common Issues

**1. MQTT Connection Failed**
```bash
# Test MQTT broker
mosquitto_pub -h broker.emqx.io -t "test" -m "hello world"

# Check firewall
sudo ufw status
```

**2. Database Connection Error**
- Verify connection string in environment variables
- Check MongoDB Atlas IP whitelist (use 0.0.0.0/0 for testing)
- Ensure database user has correct permissions

**3. SSL Certificate Issues**
```bash
# Check certificate validity
curl -I https://your-api-url

# Renew certificates
sudo certbot renew
```

**4. File Upload Fails**
- Check `MAX_FILE_SIZE` environment variable
- Verify disk space: `df -h`
- Ensure uploads directory exists and is writable

### Performance Issues

**High Memory Usage:**
```bash
# Check container memory usage
docker stats

# Restart services
docker-compose restart turbosnail-api
```

**Slow API Response:**
- Enable database indexing
- Add Redis caching layer
- Optimize MQTT QoS settings

### Log Analysis

**Railway/Render:** Use platform dashboards

**Self-hosted:**
```bash
# View API logs
docker-compose logs -f turbosnail-api

# View all services
docker-compose logs
```

---

## 📈 Scaling and Production

### Performance Optimization

1. **Database Indexing**: Ensure proper indexes on frequently queried fields
2. **Caching**: Implement Redis for session storage and caching
3. **Load Balancing**: Use nginx for multiple API instances
4. **CDN**: Use Cloudflare for static assets

### Security Hardening

1. **Environment Variables**: Never commit secrets to version control
2. **Firewall**: Only allow necessary ports
3. **Updates**: Keep Docker images and packages updated
4. **Monitoring**: Set up alerts for unusual activity

### Backup Strategy

1. **Database**: Regular MongoDB/PostgreSQL backups
2. **Files**: Backup uploads directory
3. **Configuration**: Version control all config files
4. **SSL Certificates**: Backup certificate files

### High Availability

1. **Multiple Regions**: Deploy in multiple geographical regions
2. **Load Balancing**: Distribute traffic across instances
3. **Database Replication**: Set up read replicas
4. **Monitoring**: 24/7 uptime monitoring

---

## 📞 Getting Help

- **Documentation**: [docs.turbosnail.com](https://docs.turbosnail.com)
- **GitHub Issues**: [Report bugs and request features](https://github.com/turbosnail/issues)
- **Discord**: [Join our community](https://discord.gg/turbosnail)
- **Email**: [support@turbosnail.com](mailto:support@turbosnail.com)

---

**🎉 Congratulations!** Your TurboSnail cloud infrastructure is now ready for production use with Bambu Lab printers.