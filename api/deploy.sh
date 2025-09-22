#!/bin/bash

# TurboSnail API Server Deployment Script
# Supports Railway, Render, and self-hosted Docker deployment

set -e

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Configuration
DOMAIN=${DOMAIN:-"api.turbosnail.com"}
EMAIL=${EMAIL:-"admin@turbosnail.com"}
DEPLOYMENT_TYPE=${1:-"railway"}

echo -e "${BLUE}🐌 TurboSnail API Server Deployment Script${NC}"
echo "======================================================"

# Function to print colored output
log_info() {
    echo -e "${BLUE}[INFO]${NC} $1"
}

log_success() {
    echo -e "${GREEN}[SUCCESS]${NC} $1"
}

log_warning() {
    echo -e "${YELLOW}[WARNING]${NC} $1"
}

log_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

# Check prerequisites
check_prerequisites() {
    log_info "Checking prerequisites..."

    # Check Node.js version
    if command -v node &> /dev/null; then
        NODE_VERSION=$(node -v)
        log_success "Node.js version: $NODE_VERSION"
    else
        log_error "Node.js is not installed. Please install Node.js 18+ first."
        exit 1
    fi

    # Check npm
    if command -v npm &> /dev/null; then
        NPM_VERSION=$(npm -v)
        log_success "npm version: $NPM_VERSION"
    else
        log_error "npm is not installed."
        exit 1
    fi

    # Install dependencies
    log_info "Installing dependencies..."
    npm ci

    log_success "Prerequisites check completed"
}

# Railway deployment
deploy_railway() {
    log_info "Deploying to Railway..."

    # Check if Railway CLI is installed
    if ! command -v railway &> /dev/null; then
        log_warning "Railway CLI not found. Installing..."
        npm install -g @railway/cli
    fi

    # Login to Railway (if not already logged in)
    if ! railway whoami &> /dev/null; then
        log_info "Please login to Railway:"
        railway login
    fi

    # Initialize Railway project if not exists
    if [ ! -f "railway.toml" ]; then
        log_error "railway.toml not found. Please ensure you're in the correct directory."
        exit 1
    fi

    # Deploy to Railway
    log_info "Deploying to Railway..."
    railway up

    # Get the deployment URL
    RAILWAY_URL=$(railway status --json | jq -r '.deployments[0].url' 2>/dev/null || echo "Unable to get URL")

    log_success "Railway deployment completed!"
    log_info "Service URL: $RAILWAY_URL"

    # Set up environment variables
    log_info "Setting up environment variables..."
    railway variables set MONGODB_ATLAS_URL="$MONGODB_ATLAS_URL" || log_warning "Please set MONGODB_ATLAS_URL in Railway dashboard"
    railway variables set JWT_SECRET="$(openssl rand -base64 32)" || log_warning "Please set JWT_SECRET in Railway dashboard"
    railway variables set MQTT_PASSWORD="$(openssl rand -base64 16)" || log_warning "Please set MQTT_PASSWORD in Railway dashboard"
}

# Render deployment
deploy_render() {
    log_info "Deploying to Render..."

    if [ ! -f "render.yaml" ]; then
        log_error "render.yaml not found. Please ensure you're in the correct directory."
        exit 1
    fi

    log_info "Render deployment configuration found."
    log_info "Please follow these steps to deploy to Render:"
    echo ""
    echo "1. Push your code to GitHub"
    echo "2. Go to https://dashboard.render.com"
    echo "3. Click 'New' -> 'Blueprint'"
    echo "4. Connect your GitHub repository"
    echo "5. Render will automatically deploy using render.yaml"
    echo ""
    echo "Environment variables to set in Render dashboard:"
    echo "- MONGODB_ATLAS_URL: Your MongoDB Atlas connection string"
    echo "- JWT_SECRET: $(openssl rand -base64 32)"
    echo "- MQTT_PASSWORD: $(openssl rand -base64 16)"
    echo ""
    log_warning "Note: Render's free tier PostgreSQL database is deleted after 90 days!"
}

# Docker self-hosted deployment
deploy_docker() {
    log_info "Setting up Docker deployment..."

    # Check if Docker is installed
    if ! command -v docker &> /dev/null; then
        log_error "Docker is not installed. Please install Docker first."
        exit 1
    fi

    # Check if Docker Compose is available
    if ! command -v docker-compose &> /dev/null && ! docker compose version &> /dev/null 2>&1; then
        log_error "Docker Compose is not installed. Please install Docker Compose first."
        exit 1
    fi

    # Use docker-compose or docker compose based on availability
    DOCKER_COMPOSE_CMD="docker-compose"
    if docker compose version &> /dev/null 2>&1; then
        DOCKER_COMPOSE_CMD="docker compose"
    fi

    # Create necessary directories
    log_info "Creating necessary directories..."
    mkdir -p mosquitto/config mosquitto/data mosquitto/log
    mkdir -p ssl nginx/config
    mkdir -p monitoring

    # Create Mosquitto configuration
    log_info "Creating Mosquitto configuration..."
    cat > mosquitto/config/mosquitto.conf << 'EOF'
# Mosquitto configuration for TurboSnail
listener 1883
allow_anonymous true
max_keepalive 300
max_connections 1000

# WebSocket listener
listener 9001
protocol websockets
allow_anonymous true

# Logging
log_dest file /mosquitto/log/mosquitto.log
log_type error
log_type warning
log_type notice
log_type information

# Persistence
persistence true
persistence_location /mosquitto/data/
EOF

    # Create Nginx configuration
    log_info "Creating Nginx configuration..."
    cat > nginx/nginx.conf << 'EOF'
events {
    worker_connections 1024;
}

http {
    upstream turbosnail_api {
        server turbosnail-api:3000;
    }

    server {
        listen 80;
        server_name localhost;

        location / {
            proxy_pass http://turbosnail_api;
            proxy_set_header Host $host;
            proxy_set_header X-Real-IP $remote_addr;
            proxy_set_header X-Forwarded-For $proxy_add_x_forwarded_for;
            proxy_set_header X-Forwarded-Proto $scheme;
        }

        location /health {
            proxy_pass http://turbosnail_api/health;
        }
    }
}
EOF

    # Create Prometheus configuration
    log_info "Creating Prometheus configuration..."
    cat > monitoring/prometheus.yml << 'EOF'
global:
  scrape_interval: 15s

scrape_configs:
  - job_name: 'turbosnail-api'
    static_configs:
      - targets: ['turbosnail-api:3000']
EOF

    # Create MongoDB initialization script
    log_info "Creating MongoDB initialization script..."
    cat > mongo-init.js << 'EOF'
// MongoDB initialization script for TurboSnail
db = db.getSiblingDB('turbosnail');

// Create collections with validation
db.createCollection('users', {
   validator: {
      $jsonSchema: {
         bsonType: "object",
         required: ["username", "email", "password"],
         properties: {
            username: { bsonType: "string" },
            email: { bsonType: "string" },
            password: { bsonType: "string" }
         }
      }
   }
});

db.createCollection('printers');
db.createCollection('printjobs');

// Create indexes
db.users.createIndex({ "username": 1 }, { unique: true });
db.users.createIndex({ "email": 1 }, { unique: true });
db.printers.createIndex({ "userId": 1, "deviceId": 1 });
db.printjobs.createIndex({ "userId": 1, "status": 1 });

print("MongoDB initialization completed for TurboSnail");
EOF

    # Build and start services
    log_info "Building Docker images..."
    $DOCKER_COMPOSE_CMD build

    log_info "Starting services..."
    $DOCKER_COMPOSE_CMD up -d

    # Wait for services to be ready
    log_info "Waiting for services to be ready..."
    sleep 10

    # Check service health
    check_docker_health

    log_success "Docker deployment completed!"
    log_info "Services running at:"
    echo "- API Server: http://localhost:3000"
    echo "- MongoDB: localhost:27017"
    echo "- MQTT: localhost:1883"
    echo "- Redis: localhost:6379"
    echo "- MinIO: http://localhost:9000"
    echo "- Prometheus: http://localhost:9090"
    echo "- Grafana: http://localhost:3001"
}

# Check Docker service health
check_docker_health() {
    log_info "Checking service health..."

    # Check API server
    for i in {1..30}; do
        if curl -f http://localhost:3000/health &> /dev/null; then
            log_success "API server is healthy"
            break
        fi
        if [ $i -eq 30 ]; then
            log_warning "API server health check timeout"
        fi
        sleep 2
    done

    # Check MongoDB
    if docker exec turbosnail-mongo mongosh --eval "db.adminCommand('ismaster')" &> /dev/null; then
        log_success "MongoDB is healthy"
    else
        log_warning "MongoDB health check failed"
    fi

    # Check MQTT
    if nc -z localhost 1883 &> /dev/null; then
        log_success "MQTT broker is healthy"
    else
        log_warning "MQTT broker health check failed"
    fi
}

# Setup SSL certificates
setup_ssl() {
    log_info "Setting up SSL certificates for $DOMAIN..."

    if [ "$DEPLOYMENT_TYPE" = "docker" ]; then
        log_info "Generating SSL setup script..."
        node ssl_config.js certbot-script $DOMAIN $EMAIL > setup-ssl.sh
        chmod +x setup-ssl.sh
        log_success "SSL setup script created: ./setup-ssl.sh"
        log_info "Run './setup-ssl.sh' to set up SSL certificates"
    else
        log_info "SSL is automatically managed by $DEPLOYMENT_TYPE"
    fi
}

# Database initialization
init_database() {
    log_info "Initializing database..."

    if [ "$DEPLOYMENT_TYPE" = "docker" ]; then
        # Wait for MongoDB to be ready
        sleep 5
        node database_setup.js mongo
    else
        log_info "Please run 'node database_setup.js' after deployment to initialize the database"
    fi
}

# Main deployment function
main() {
    echo "Deployment type: $DEPLOYMENT_TYPE"
    echo "Domain: $DOMAIN"
    echo "Email: $EMAIL"
    echo ""

    check_prerequisites

    case $DEPLOYMENT_TYPE in
        "railway")
            deploy_railway
            ;;
        "render")
            deploy_render
            ;;
        "docker")
            deploy_docker
            init_database
            ;;
        *)
            log_error "Unknown deployment type: $DEPLOYMENT_TYPE"
            echo "Supported types: railway, render, docker"
            exit 1
            ;;
    esac

    setup_ssl

    echo ""
    log_success "Deployment process completed!"
    echo ""
    echo "Next steps:"
    case $DEPLOYMENT_TYPE in
        "railway")
            echo "1. Set up custom domain in Railway dashboard"
            echo "2. Configure environment variables"
            echo "3. Test API endpoints"
            ;;
        "render")
            echo "1. Complete Render setup via dashboard"
            echo "2. Set up custom domain"
            echo "3. Configure environment variables"
            ;;
        "docker")
            echo "1. Run './setup-ssl.sh' for SSL certificates"
            echo "2. Configure domain DNS to point to your server"
            echo "3. Test all service endpoints"
            ;;
    esac
    echo ""
    echo "Documentation: https://docs.turbosnail.com"
    echo "Support: https://github.com/turbosnail/turbosnail-api/issues"
}

# Show usage if no arguments
if [ $# -eq 0 ]; then
    echo "Usage: $0 [railway|render|docker] [domain] [email]"
    echo ""
    echo "Examples:"
    echo "  $0 railway"
    echo "  $0 render api.turbosnail.com admin@turbosnail.com"
    echo "  $0 docker api.mycompany.com support@mycompany.com"
    echo ""
    echo "Environment variables:"
    echo "  DOMAIN: Domain name for SSL certificates"
    echo "  EMAIL: Email for SSL certificate registration"
    echo "  MONGODB_ATLAS_URL: MongoDB Atlas connection string"
    echo ""
    exit 1
fi

# Parse command line arguments
if [ -n "$2" ]; then
    DOMAIN="$2"
fi

if [ -n "$3" ]; then
    EMAIL="$3"
fi

# Run main deployment
main