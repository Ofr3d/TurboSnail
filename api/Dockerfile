# Multi-stage Dockerfile for TurboSnail API Server

# Build stage
FROM node:18-alpine AS builder

LABEL maintainer="TurboSnail Team <team@turbosnail.com>"
LABEL description="Production-grade 3D slicer API server with Bambu Lab integration"
LABEL version="1.0.0"

# Set working directory
WORKDIR /app

# Install build dependencies
RUN apk add --no-cache \
    python3 \
    make \
    g++ \
    libc6-compat

# Copy package files
COPY package*.json ./

# Install dependencies (including dev dependencies for build)
RUN npm ci --only=production && npm cache clean --force

# Production stage
FROM node:18-alpine AS production

# Create non-root user for security
RUN addgroup -g 1001 -S nodejs && \
    adduser -S turbosnail -u 1001

# Install runtime dependencies
RUN apk add --no-cache \
    curl \
    ca-certificates \
    tzdata

# Set timezone
ENV TZ=UTC
RUN ln -snf /usr/share/zoneinfo/$TZ /etc/localtime && echo $TZ > /etc/timezone

# Set working directory
WORKDIR /app

# Copy node_modules from builder stage
COPY --from=builder /app/node_modules ./node_modules

# Copy application files
COPY --chown=turbosnail:nodejs . .

# Create necessary directories
RUN mkdir -p /app/uploads /app/logs && \
    chown -R turbosnail:nodejs /app/uploads /app/logs

# Set environment variables
ENV NODE_ENV=production
ENV PORT=3000
ENV UPLOADS_DIR=/app/uploads
ENV LOGS_DIR=/app/logs

# Expose port
EXPOSE 3000

# Health check
HEALTHCHECK --interval=30s --timeout=10s --start-period=40s --retries=3 \
    CMD curl -f http://localhost:3000/health || exit 1

# Switch to non-root user
USER turbosnail

# Start the application
CMD ["npm", "start"]