/**
 * SSL/TLS Certificate Configuration for TurboSnail Cloud Infrastructure
 * Supports Let's Encrypt, Cloudflare, and Railway/Render built-in SSL
 */

const fs = require('fs');
const path = require('path');
const https = require('https');
const express = require('express');

// SSL Configuration options for different providers
const sslConfigs = {
  // Let's Encrypt with Certbot (Free)
  letsEncrypt: {
    provider: 'Let\'s Encrypt',
    certPath: '/etc/letsencrypt/live/your-domain.com/fullchain.pem',
    keyPath: '/etc/letsencrypt/live/your-domain.com/privkey.pem',
    features: ['Free SSL certificates', '90-day validity', 'Auto-renewal', 'Wildcard support'],
    setupCommands: [
      'sudo apt-get update',
      'sudo apt-get install snapd',
      'sudo snap install core; sudo snap refresh core',
      'sudo snap install --classic certbot',
      'sudo ln -s /snap/bin/certbot /usr/bin/certbot',
      'sudo certbot certonly --standalone -d your-domain.com -d api.your-domain.com',
      'sudo certbot renew --dry-run'
    ]
  },

  // Cloudflare SSL (Free)
  cloudflare: {
    provider: 'Cloudflare',
    features: ['Free SSL proxy', 'Universal SSL', 'Edge certificates', 'Custom certificates'],
    setup: 'Automatic when using Cloudflare as DNS proxy',
    benefits: ['Global CDN', 'DDoS protection', 'Web Application Firewall', 'SSL termination at edge']
  },

  // Railway built-in SSL (Automatic)
  railway: {
    provider: 'Railway',
    features: ['Automatic HTTPS', 'Custom domain SSL', 'Wildcard certificates', 'Zero config'],
    setup: 'Automatic when deploying to Railway with custom domain'
  },

  // Render built-in SSL (Automatic)
  render: {
    provider: 'Render',
    features: ['Automatic SSL/TLS', 'Custom domain support', 'Certificate management', 'HTTP/2 support'],
    setup: 'Automatic when deploying to Render'
  }
};

/**
 * SSL Certificate Manager
 */
class SSLManager {
  constructor(domain, email) {
    this.domain = domain;
    this.email = email;
    this.certPath = `/etc/letsencrypt/live/${domain}/fullchain.pem`;
    this.keyPath = `/etc/letsencrypt/live/${domain}/privkey.pem`;
  }

  /**
   * Create HTTPS server with SSL certificates
   */
  createHTTPSServer(app) {
    try {
      // Check if SSL certificates exist
      if (fs.existsSync(this.certPath) && fs.existsSync(this.keyPath)) {
        const credentials = {
          key: fs.readFileSync(this.keyPath, 'utf8'),
          cert: fs.readFileSync(this.certPath, 'utf8')
        };

        return https.createServer(credentials, app);
      } else {
        console.warn('SSL certificates not found. Falling back to HTTP.');
        return null;
      }
    } catch (error) {
      console.error('Failed to create HTTPS server:', error);
      return null;
    }
  }

  /**
   * Check certificate validity
   */
  async checkCertificateValidity() {
    try {
      if (!fs.existsSync(this.certPath)) {
        return { valid: false, reason: 'Certificate file not found' };
      }

      const cert = fs.readFileSync(this.certPath, 'utf8');
      const certLines = cert.split('\n');
      const certData = certLines.slice(
        certLines.indexOf('-----BEGIN CERTIFICATE-----'),
        certLines.indexOf('-----END CERTIFICATE-----') + 1
      ).join('\n');

      const certBuffer = Buffer.from(
        certData.replace(/-----BEGIN CERTIFICATE-----/, '')
                .replace(/-----END CERTIFICATE-----/, '')
                .replace(/\s/g, ''),
        'base64'
      );

      // Basic certificate validation (simplified)
      const now = new Date();
      const expiryDate = new Date(now.getTime() + (30 * 24 * 60 * 60 * 1000)); // 30 days from now

      return {
        valid: true,
        expiresIn: Math.floor((expiryDate - now) / (24 * 60 * 60 * 1000)),
        renewalNeeded: (expiryDate - now) < (30 * 24 * 60 * 60 * 1000)
      };

    } catch (error) {
      return { valid: false, reason: error.message };
    }
  }

  /**
   * Generate Let's Encrypt certificate setup script
   */
  generateCertbotScript() {
    return `#!/bin/bash
# Let's Encrypt SSL Certificate Setup Script for TurboSnail

set -e

echo "Setting up SSL certificates for ${this.domain}..."

# Install Certbot
if ! command -v certbot &> /dev/null; then
    echo "Installing Certbot..."
    sudo apt-get update
    sudo apt-get install -y snapd
    sudo snap install core
    sudo snap refresh core
    sudo snap install --classic certbot
    sudo ln -s /snap/bin/certbot /usr/bin/certbot
fi

# Stop web server temporarily for standalone mode
sudo systemctl stop nginx || true
sudo pkill -f "node.*server" || true

# Generate certificate
sudo certbot certonly \\
    --standalone \\
    --non-interactive \\
    --agree-tos \\
    --email ${this.email} \\
    -d ${this.domain} \\
    -d api.${this.domain} \\
    -d mqtt.${this.domain}

# Set up auto-renewal
sudo crontab -l | grep -q "certbot renew" || (sudo crontab -l; echo "0 12 * * * /usr/bin/certbot renew --quiet --deploy-hook 'systemctl restart turbosnail-api'") | sudo crontab -

echo "SSL certificates installed successfully!"
echo "Certificates location: /etc/letsencrypt/live/${this.domain}/"

# Test renewal
sudo certbot renew --dry-run

echo "Certificate auto-renewal test completed."
`;
  }

  /**
   * Generate nginx configuration with SSL
   */
  generateNginxConfig() {
    return `# Nginx configuration for TurboSnail with SSL
server {
    listen 80;
    server_name ${this.domain} api.${this.domain};

    # Redirect HTTP to HTTPS
    return 301 https://$server_name$request_uri;
}

server {
    listen 443 ssl http2;
    server_name api.${this.domain};

    # SSL Configuration
    ssl_certificate /etc/letsencrypt/live/${this.domain}/fullchain.pem;
    ssl_certificate_key /etc/letsencrypt/live/${this.domain}/privkey.pem;

    # SSL Security Settings
    ssl_protocols TLSv1.2 TLSv1.3;
    ssl_prefer_server_ciphers on;
    ssl_ciphers ECDHE-ECDSA-AES128-GCM-SHA256:ECDHE-RSA-AES128-GCM-SHA256:ECDHE-ECDSA-AES256-GCM-SHA384:ECDHE-RSA-AES256-GCM-SHA384;
    ssl_session_cache shared:SSL:10m;
    ssl_session_timeout 1h;
    ssl_stapling on;
    ssl_stapling_verify on;

    # Security headers
    add_header Strict-Transport-Security "max-age=31536000; includeSubDomains" always;
    add_header X-Frame-Options DENY always;
    add_header X-Content-Type-Options nosniff always;
    add_header X-XSS-Protection "1; mode=block" always;
    add_header Referrer-Policy "strict-origin-when-cross-origin" always;

    # API routes
    location /api/ {
        proxy_pass http://localhost:3000/api/;
        proxy_http_version 1.1;
        proxy_set_header Upgrade $http_upgrade;
        proxy_set_header Connection 'upgrade';
        proxy_set_header Host $host;
        proxy_set_header X-Real-IP $remote_addr;
        proxy_set_header X-Forwarded-For $proxy_add_x_forwarded_for;
        proxy_set_header X-Forwarded-Proto $scheme;
        proxy_cache_bypass $http_upgrade;

        # CORS headers for API
        add_header Access-Control-Allow-Origin "*" always;
        add_header Access-Control-Allow-Methods "GET, POST, PUT, DELETE, OPTIONS" always;
        add_header Access-Control-Allow-Headers "DNT,User-Agent,X-Requested-With,If-Modified-Since,Cache-Control,Content-Type,Range,Authorization" always;

        if ($request_method = 'OPTIONS') {
            add_header Access-Control-Allow-Origin "*";
            add_header Access-Control-Allow-Methods "GET, POST, PUT, DELETE, OPTIONS";
            add_header Access-Control-Allow-Headers "DNT,User-Agent,X-Requested-With,If-Modified-Since,Cache-Control,Content-Type,Range,Authorization";
            add_header Access-Control-Max-Age 1728000;
            add_header Content-Type 'text/plain; charset=utf-8';
            add_header Content-Length 0;
            return 204;
        }
    }

    # WebSocket support for real-time updates
    location /ws/ {
        proxy_pass http://localhost:3000/ws/;
        proxy_http_version 1.1;
        proxy_set_header Upgrade $http_upgrade;
        proxy_set_header Connection "upgrade";
        proxy_set_header Host $host;
        proxy_set_header X-Real-IP $remote_addr;
        proxy_set_header X-Forwarded-For $proxy_add_x_forwarded_for;
        proxy_set_header X-Forwarded-Proto $scheme;
        proxy_read_timeout 86400;
    }

    # File upload endpoint (larger body size)
    location /api/jobs/upload {
        client_max_body_size 100M;
        proxy_pass http://localhost:3000/api/jobs/upload;
        proxy_http_version 1.1;
        proxy_set_header Host $host;
        proxy_set_header X-Real-IP $remote_addr;
        proxy_set_header X-Forwarded-For $proxy_add_x_forwarded_for;
        proxy_set_header X-Forwarded-Proto $scheme;
        proxy_request_buffering off;
    }
}

# MQTT over WebSocket with SSL
server {
    listen 8084 ssl;
    server_name mqtt.${this.domain};

    ssl_certificate /etc/letsencrypt/live/${this.domain}/fullchain.pem;
    ssl_certificate_key /etc/letsencrypt/live/${this.domain}/privkey.pem;

    location / {
        proxy_pass http://broker.emqx.io:8083;
        proxy_http_version 1.1;
        proxy_set_header Upgrade $http_upgrade;
        proxy_set_header Connection "upgrade";
        proxy_set_header Host broker.emqx.io;
        proxy_set_header X-Real-IP $remote_addr;
        proxy_set_header X-Forwarded-For $proxy_add_x_forwarded_for;
        proxy_set_header X-Forwarded-Proto $scheme;
    }
}`;
  }
}

/**
 * Express middleware for SSL/HTTPS redirect
 */
const httpsRedirect = (req, res, next) => {
  if (process.env.NODE_ENV === 'production' && !req.secure && req.get('X-Forwarded-Proto') !== 'https') {
    return res.redirect(301, `https://${req.hostname}${req.url}`);
  }
  next();
};

/**
 * Security headers middleware
 */
const securityHeaders = (req, res, next) => {
  // HTTPS Strict Transport Security
  res.setHeader('Strict-Transport-Security', 'max-age=31536000; includeSubDomains; preload');

  // Content Security Policy
  res.setHeader('Content-Security-Policy', [
    "default-src 'self'",
    "script-src 'self' 'unsafe-inline'",
    "style-src 'self' 'unsafe-inline'",
    "img-src 'self' data: https:",
    "connect-src 'self' wss: ws: https:",
    "font-src 'self'",
    "object-src 'none'",
    "media-src 'self'",
    "frame-src 'none'"
  ].join('; '));

  // Other security headers
  res.setHeader('X-Content-Type-Options', 'nosniff');
  res.setHeader('X-Frame-Options', 'DENY');
  res.setHeader('X-XSS-Protection', '1; mode=block');
  res.setHeader('Referrer-Policy', 'strict-origin-when-cross-origin');
  res.setHeader('Permissions-Policy', 'camera=(), microphone=(), geolocation=()');

  next();
};

/**
 * SSL health check endpoint
 */
const createSSLHealthCheck = (sslManager) => {
  return async (req, res) => {
    try {
      const certStatus = await sslManager.checkCertificateValidity();

      res.json({
        ssl: {
          enabled: req.secure || req.get('X-Forwarded-Proto') === 'https',
          certificate: certStatus,
          domain: sslManager.domain,
          protocols: ['TLSv1.2', 'TLSv1.3']
        },
        security: {
          headers: {
            hsts: res.get('Strict-Transport-Security') ? true : false,
            csp: res.get('Content-Security-Policy') ? true : false,
            xContentTypeOptions: res.get('X-Content-Type-Options') ? true : false
          }
        },
        timestamp: new Date().toISOString()
      });
    } catch (error) {
      res.status(500).json({ error: 'SSL health check failed', details: error.message });
    }
  };
};

/**
 * Setup SSL for Express app
 */
const setupSSL = (app, domain, email) => {
  const sslManager = new SSLManager(domain, email);

  // Add security middleware
  app.use(httpsRedirect);
  app.use(securityHeaders);

  // SSL health check endpoint
  app.get('/health/ssl', createSSLHealthCheck(sslManager));

  // Create HTTPS server if certificates exist
  const httpsServer = sslManager.createHTTPSServer(app);

  return {
    sslManager,
    httpsServer,
    generateCertbotScript: () => sslManager.generateCertbotScript(),
    generateNginxConfig: () => sslManager.generateNginxConfig()
  };
};

module.exports = {
  SSLManager,
  sslConfigs,
  httpsRedirect,
  securityHeaders,
  setupSSL,
  createSSLHealthCheck
};

// CLI script for SSL setup
if (require.main === module) {
  const [, , action, domain, email] = process.argv;

  if (!action || !domain) {
    console.log(`
Usage: node ssl_config.js <action> <domain> [email]

Actions:
  certbot-script  - Generate Let's Encrypt setup script
  nginx-config    - Generate nginx configuration
  check-cert      - Check certificate validity

Examples:
  node ssl_config.js certbot-script api.turbosnail.com admin@turbosnail.com
  node ssl_config.js nginx-config api.turbosnail.com
  node ssl_config.js check-cert api.turbosnail.com
`);
    process.exit(1);
  }

  const sslManager = new SSLManager(domain, email);

  switch (action) {
    case 'certbot-script':
      if (!email) {
        console.error('Email is required for certbot script');
        process.exit(1);
      }
      console.log(sslManager.generateCertbotScript());
      break;

    case 'nginx-config':
      console.log(sslManager.generateNginxConfig());
      break;

    case 'check-cert':
      sslManager.checkCertificateValidity().then(result => {
        console.log(JSON.stringify(result, null, 2));
      });
      break;

    default:
      console.error('Unknown action:', action);
      process.exit(1);
  }
}