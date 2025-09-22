/**
 * Database Setup Script for TurboSnail Cloud Infrastructure
 * Supports multiple database providers: MongoDB Atlas (Free), Railway PostgreSQL, Supabase
 */

const mongoose = require('mongoose');
const bcrypt = require('bcrypt');

// Database configuration for different providers
const dbConfigs = {
  // MongoDB Atlas - 512MB Free Tier
  mongoAtlas: {
    provider: 'MongoDB Atlas',
    connectionString: process.env.MONGODB_ATLAS_URL || 'mongodb+srv://<username>:<password>@cluster0.mongodb.net/turbosnail?retryWrites=true&w=majority',
    features: ['Free 512MB storage', 'Built-in sharding', 'Atlas Search', 'Realm integration'],
    freeQuotas: {
      storage: '512MB',
      connections: '500 concurrent',
      dataTransfer: 'No limit'
    }
  },

  // Railway PostgreSQL - $5 credit (good for ~1 month)
  railwayPostgres: {
    provider: 'Railway PostgreSQL',
    connectionString: process.env.RAILWAY_POSTGRES_URL || 'postgresql://username:password@containers-us-west-1.railway.app:5432/railway',
    features: ['Automatic backups', 'Connection pooling', 'SSL enabled', 'Metrics dashboard'],
    freeQuotas: {
      storage: '1GB',
      bandwidth: '100GB',
      runtime: '$5 credit (pay-as-you-go)'
    }
  },

  // Supabase - PostgreSQL with 500MB free
  supabase: {
    provider: 'Supabase',
    connectionString: process.env.SUPABASE_DB_URL || 'postgresql://postgres:password@db.project.supabase.co:5432/postgres',
    features: ['Real-time subscriptions', 'Built-in auth', 'Edge functions', 'Storage buckets'],
    freeQuotas: {
      database: '500MB',
      auth: '50k monthly active users',
      storage: '1GB',
      bandwidth: '2GB'
    }
  }
};

// MongoDB Schemas and Models
const mongoSchemas = {
  userSchema: new mongoose.Schema({
    username: { type: String, required: true, unique: true, index: true },
    email: { type: String, required: true, unique: true, index: true },
    password: { type: String, required: true },
    firstName: { type: String },
    lastName: { type: String },
    avatar: { type: String },
    emailVerified: { type: Boolean, default: false },
    isActive: { type: Boolean, default: true },
    lastLogin: { type: Date },
    loginCount: { type: Number, default: 0 },
    preferences: {
      theme: { type: String, enum: ['light', 'dark'], default: 'light' },
      notifications: { type: Boolean, default: true },
      language: { type: String, default: 'en' }
    },
    subscription: {
      tier: { type: String, enum: ['free', 'pro', 'enterprise'], default: 'free' },
      expiresAt: { type: Date },
      features: [{ type: String }]
    },
    createdAt: { type: Date, default: Date.now },
    updatedAt: { type: Date, default: Date.now }
  }, {
    timestamps: true,
    toJSON: {
      transform: (doc, ret) => {
        delete ret.password;
        return ret;
      }
    }
  }),

  printerSchema: new mongoose.Schema({
    userId: { type: mongoose.Schema.Types.ObjectId, ref: 'User', required: true, index: true },
    deviceId: { type: String, required: true, unique: true, index: true },
    name: { type: String, required: true },
    model: {
      type: String,
      required: true,
      enum: ['P1P', 'P1S', 'A1', 'A1 mini', 'X1C', 'X1E', 'X1Plus']
    },
    ipAddress: { type: String, required: true },
    macAddress: { type: String },
    accessCode: { type: String, required: true },
    serialNumber: { type: String },
    firmwareVersion: { type: String },

    // Status tracking
    isOnline: { type: Boolean, default: false, index: true },
    lastSeen: { type: Date, default: Date.now },
    lastPrintJob: { type: Date },

    // Capabilities
    features: {
      ams: { type: Boolean, default: false },
      camera: { type: Boolean, default: false },
      lidar: { type: Boolean, default: false },
      aiInspection: { type: Boolean, default: false }
    },

    // Statistics
    stats: {
      totalPrintTime: { type: Number, default: 0 }, // in minutes
      totalFilamentUsed: { type: Number, default: 0 }, // in grams
      successfulPrints: { type: Number, default: 0 },
      failedPrints: { type: Number, default: 0 },
      maintenanceReminders: { type: Number, default: 0 }
    },

    // Location and organization
    location: { type: String },
    tags: [{ type: String }],
    notes: { type: String },

    createdAt: { type: Date, default: Date.now },
    updatedAt: { type: Date, default: Date.now }
  }, {
    timestamps: true
  }),

  printJobSchema: new mongoose.Schema({
    userId: { type: mongoose.Schema.Types.ObjectId, ref: 'User', required: true, index: true },
    printerId: { type: mongoose.Schema.Types.ObjectId, ref: 'Printer', required: true, index: true },

    // File information
    fileName: { type: String, required: true },
    originalName: { type: String, required: true },
    fileSize: { type: Number, required: true },
    fileHash: { type: String }, // SHA256 for deduplication
    gcodeUrl: { type: String },

    // Print settings
    settings: {
      layerHeight: { type: Number },
      infillDensity: { type: Number },
      printSpeed: { type: Number },
      nozzleTemp: { type: Number },
      bedTemp: { type: Number },
      filamentType: { type: String },
      supportEnabled: { type: Boolean }
    },

    // Status and progress
    status: {
      type: String,
      enum: ['queued', 'uploading', 'uploaded', 'preparing', 'printing', 'paused', 'completed', 'failed', 'cancelled'],
      default: 'queued',
      index: true
    },
    progress: { type: Number, default: 0, min: 0, max: 100 },
    currentLayer: { type: Number, default: 0 },
    totalLayers: { type: Number },

    // Time tracking
    estimatedTime: { type: Number }, // in minutes
    actualTime: { type: Number }, // in minutes
    queuedAt: { type: Date, default: Date.now },
    startedAt: { type: Date },
    completedAt: { type: Date },

    // Resource usage
    filamentUsed: { type: Number }, // in grams
    energyConsumed: { type: Number }, // in kWh

    // Quality and results
    quality: {
      rating: { type: Number, min: 1, max: 5 },
      notes: { type: String },
      photos: [{ type: String }] // URLs to result photos
    },

    // Error tracking
    errors: [{
      timestamp: { type: Date },
      code: { type: String },
      message: { type: String },
      severity: { type: String, enum: ['warning', 'error', 'critical'] }
    }],

    createdAt: { type: Date, default: Date.now },
    updatedAt: { type: Date, default: Date.now }
  }, {
    timestamps: true
  }),

  fileStorageSchema: new mongoose.Schema({
    userId: { type: mongoose.Schema.Types.ObjectId, ref: 'User', required: true, index: true },
    fileName: { type: String, required: true },
    originalName: { type: String, required: true },
    fileType: {
      type: String,
      enum: ['gcode', 'stl', 'obj', '3mf', 'ply', 'step'],
      required: true,
      index: true
    },
    fileSize: { type: Number, required: true },
    fileHash: { type: String, required: true, unique: true },
    storageUrl: { type: String, required: true },
    thumbnailUrl: { type: String },

    // Metadata
    metadata: {
      dimensions: {
        width: { type: Number },
        height: { type: Number },
        depth: { type: Number }
      },
      triangles: { type: Number },
      vertices: { type: Number },
      volume: { type: Number },
      slicingTime: { type: Number },
      complexity: { type: String, enum: ['simple', 'medium', 'complex'] }
    },

    // Access control
    isPublic: { type: Boolean, default: false },
    downloadCount: { type: Number, default: 0 },
    shareUrl: { type: String },

    // Tags and organization
    tags: [{ type: String }],
    category: { type: String },
    description: { type: String },

    createdAt: { type: Date, default: Date.now },
    updatedAt: { type: Date, default: Date.now }
  }, {
    timestamps: true
  }),

  systemStatsSchema: new mongoose.Schema({
    timestamp: { type: Date, default: Date.now, index: true },

    // Server metrics
    server: {
      cpuUsage: { type: Number },
      memoryUsage: { type: Number },
      diskUsage: { type: Number },
      activeConnections: { type: Number },
      requestCount: { type: Number }
    },

    // Database metrics
    database: {
      connections: { type: Number },
      queryTime: { type: Number },
      indexHits: { type: Number },
      documentCount: { type: Number }
    },

    // MQTT metrics
    mqtt: {
      connectedClients: { type: Number },
      messagesPerSecond: { type: Number },
      subscriptions: { type: Number },
      topics: { type: Number }
    },

    // Application metrics
    application: {
      activeUsers: { type: Number },
      onlinePrinters: { type: Number },
      activePrintJobs: { type: Number },
      totalDataTransfer: { type: Number }
    }
  })
};

// PostgreSQL table schemas (for Railway/Supabase)
const postgresSchemas = {
  users: `
    CREATE TABLE IF NOT EXISTS users (
      id UUID PRIMARY KEY DEFAULT gen_random_uuid(),
      username VARCHAR(50) UNIQUE NOT NULL,
      email VARCHAR(255) UNIQUE NOT NULL,
      password_hash VARCHAR(255) NOT NULL,
      first_name VARCHAR(100),
      last_name VARCHAR(100),
      avatar_url TEXT,
      email_verified BOOLEAN DEFAULT FALSE,
      is_active BOOLEAN DEFAULT TRUE,
      last_login TIMESTAMP,
      login_count INTEGER DEFAULT 0,
      preferences JSONB DEFAULT '{}',
      subscription JSONB DEFAULT '{"tier": "free"}',
      created_at TIMESTAMP DEFAULT NOW(),
      updated_at TIMESTAMP DEFAULT NOW()
    );

    CREATE INDEX IF NOT EXISTS idx_users_username ON users(username);
    CREATE INDEX IF NOT EXISTS idx_users_email ON users(email);
    CREATE INDEX IF NOT EXISTS idx_users_active ON users(is_active);
  `,

  printers: `
    CREATE TABLE IF NOT EXISTS printers (
      id UUID PRIMARY KEY DEFAULT gen_random_uuid(),
      user_id UUID REFERENCES users(id) ON DELETE CASCADE,
      device_id VARCHAR(100) UNIQUE NOT NULL,
      name VARCHAR(255) NOT NULL,
      model VARCHAR(50) NOT NULL,
      ip_address INET NOT NULL,
      mac_address MACADDR,
      access_code VARCHAR(255) NOT NULL,
      serial_number VARCHAR(100),
      firmware_version VARCHAR(50),
      is_online BOOLEAN DEFAULT FALSE,
      last_seen TIMESTAMP DEFAULT NOW(),
      last_print_job TIMESTAMP,
      features JSONB DEFAULT '{}',
      stats JSONB DEFAULT '{}',
      location VARCHAR(255),
      tags TEXT[],
      notes TEXT,
      created_at TIMESTAMP DEFAULT NOW(),
      updated_at TIMESTAMP DEFAULT NOW()
    );

    CREATE INDEX IF NOT EXISTS idx_printers_user_id ON printers(user_id);
    CREATE INDEX IF NOT EXISTS idx_printers_device_id ON printers(device_id);
    CREATE INDEX IF NOT EXISTS idx_printers_online ON printers(is_online);
  `,

  print_jobs: `
    CREATE TABLE IF NOT EXISTS print_jobs (
      id UUID PRIMARY KEY DEFAULT gen_random_uuid(),
      user_id UUID REFERENCES users(id) ON DELETE CASCADE,
      printer_id UUID REFERENCES printers(id) ON DELETE CASCADE,
      file_name VARCHAR(255) NOT NULL,
      original_name VARCHAR(255) NOT NULL,
      file_size BIGINT NOT NULL,
      file_hash VARCHAR(64),
      gcode_url TEXT,
      settings JSONB DEFAULT '{}',
      status VARCHAR(20) DEFAULT 'queued',
      progress INTEGER DEFAULT 0 CHECK (progress >= 0 AND progress <= 100),
      current_layer INTEGER DEFAULT 0,
      total_layers INTEGER,
      estimated_time INTEGER,
      actual_time INTEGER,
      queued_at TIMESTAMP DEFAULT NOW(),
      started_at TIMESTAMP,
      completed_at TIMESTAMP,
      filament_used NUMERIC(8,2),
      energy_consumed NUMERIC(8,3),
      quality JSONB DEFAULT '{}',
      errors JSONB DEFAULT '[]',
      created_at TIMESTAMP DEFAULT NOW(),
      updated_at TIMESTAMP DEFAULT NOW()
    );

    CREATE INDEX IF NOT EXISTS idx_print_jobs_user_id ON print_jobs(user_id);
    CREATE INDEX IF NOT EXISTS idx_print_jobs_printer_id ON print_jobs(printer_id);
    CREATE INDEX IF NOT EXISTS idx_print_jobs_status ON print_jobs(status);
    CREATE INDEX IF NOT EXISTS idx_print_jobs_created_at ON print_jobs(created_at DESC);
  `,

  file_storage: `
    CREATE TABLE IF NOT EXISTS file_storage (
      id UUID PRIMARY KEY DEFAULT gen_random_uuid(),
      user_id UUID REFERENCES users(id) ON DELETE CASCADE,
      file_name VARCHAR(255) NOT NULL,
      original_name VARCHAR(255) NOT NULL,
      file_type VARCHAR(10) NOT NULL,
      file_size BIGINT NOT NULL,
      file_hash VARCHAR(64) UNIQUE NOT NULL,
      storage_url TEXT NOT NULL,
      thumbnail_url TEXT,
      metadata JSONB DEFAULT '{}',
      is_public BOOLEAN DEFAULT FALSE,
      download_count INTEGER DEFAULT 0,
      share_url VARCHAR(255),
      tags TEXT[],
      category VARCHAR(100),
      description TEXT,
      created_at TIMESTAMP DEFAULT NOW(),
      updated_at TIMESTAMP DEFAULT NOW()
    );

    CREATE INDEX IF NOT EXISTS idx_file_storage_user_id ON file_storage(user_id);
    CREATE INDEX IF NOT EXISTS idx_file_storage_type ON file_storage(file_type);
    CREATE INDEX IF NOT EXISTS idx_file_storage_hash ON file_storage(file_hash);
  `
};

// Database initialization functions
class DatabaseManager {
  constructor() {
    this.mongoConnection = null;
    this.postgresPool = null;
  }

  // MongoDB Atlas setup
  async setupMongoDB() {
    try {
      console.log('Setting up MongoDB Atlas connection...');

      const mongoUrl = process.env.MONGODB_ATLAS_URL || dbConfigs.mongoAtlas.connectionString;

      // Connection options for production
      const options = {
        useNewUrlParser: true,
        useUnifiedTopology: true,
        maxPoolSize: 10, // Maintain up to 10 socket connections
        serverSelectionTimeoutMS: 5000, // Keep trying to send operations for 5 seconds
        socketTimeoutMS: 45000, // Close sockets after 45 seconds of inactivity
        bufferMaxEntries: 0, // Disable mongoose buffering
        bufferCommands: false, // Disable mongoose buffering
        retryWrites: true,
      };

      this.mongoConnection = await mongoose.connect(mongoUrl, options);

      // Create models
      const User = mongoose.model('User', mongoSchemas.userSchema);
      const Printer = mongoose.model('Printer', mongoSchemas.printerSchema);
      const PrintJob = mongoose.model('PrintJob', mongoSchemas.printJobSchema);
      const FileStorage = mongoose.model('FileStorage', mongoSchemas.fileStorageSchema);
      const SystemStats = mongoose.model('SystemStats', mongoSchemas.systemStatsSchema);

      // Create indexes
      await this.createMongoIndexes();

      console.log('MongoDB Atlas setup completed successfully');
      return { User, Printer, PrintJob, FileStorage, SystemStats };

    } catch (error) {
      console.error('MongoDB setup failed:', error);
      throw error;
    }
  }

  // PostgreSQL setup (Railway/Supabase)
  async setupPostgreSQL() {
    try {
      console.log('Setting up PostgreSQL connection...');

      const { Pool } = require('pg');

      const postgresUrl = process.env.RAILWAY_POSTGRES_URL ||
                         process.env.SUPABASE_DB_URL ||
                         dbConfigs.railwayPostgres.connectionString;

      this.postgresPool = new Pool({
        connectionString: postgresUrl,
        ssl: process.env.NODE_ENV === 'production' ? { rejectUnauthorized: false } : false,
        max: 20, // Maximum number of clients in the pool
        idleTimeoutMillis: 30000,
        connectionTimeoutMillis: 2000,
      });

      // Test connection
      const client = await this.postgresPool.connect();
      await client.query('SELECT NOW()');
      client.release();

      // Create tables
      await this.createPostgresTables();

      console.log('PostgreSQL setup completed successfully');
      return this.postgresPool;

    } catch (error) {
      console.error('PostgreSQL setup failed:', error);
      throw error;
    }
  }

  // Create MongoDB indexes
  async createMongoIndexes() {
    try {
      const db = mongoose.connection.db;

      // Users collection indexes
      await db.collection('users').createIndex({ username: 1 }, { unique: true });
      await db.collection('users').createIndex({ email: 1 }, { unique: true });
      await db.collection('users').createIndex({ 'subscription.tier': 1 });

      // Printers collection indexes
      await db.collection('printers').createIndex({ userId: 1, deviceId: 1 });
      await db.collection('printers').createIndex({ isOnline: 1 });
      await db.collection('printers').createIndex({ lastSeen: -1 });

      // Print jobs collection indexes
      await db.collection('printjobs').createIndex({ userId: 1, status: 1 });
      await db.collection('printjobs').createIndex({ printerId: 1, createdAt: -1 });
      await db.collection('printjobs').createIndex({ status: 1, queuedAt: 1 });

      // File storage collection indexes
      await db.collection('filestorages').createIndex({ userId: 1, fileType: 1 });
      await db.collection('filestorages').createIndex({ fileHash: 1 }, { unique: true });

      console.log('MongoDB indexes created successfully');
    } catch (error) {
      console.error('Failed to create MongoDB indexes:', error);
      throw error;
    }
  }

  // Create PostgreSQL tables
  async createPostgresTables() {
    try {
      const client = await this.postgresPool.connect();

      // Enable required extensions
      await client.query('CREATE EXTENSION IF NOT EXISTS "uuid-ossp"');

      // Create tables
      for (const [tableName, schema] of Object.entries(postgresSchemas)) {
        await client.query(schema);
        console.log(`Created table: ${tableName}`);
      }

      client.release();
      console.log('PostgreSQL tables created successfully');

    } catch (error) {
      console.error('Failed to create PostgreSQL tables:', error);
      throw error;
    }
  }

  // Create admin user
  async createAdminUser(database = 'mongo') {
    try {
      const adminData = {
        username: 'admin',
        email: 'admin@turbosnail.com',
        password: 'admin123!',
        firstName: 'TurboSnail',
        lastName: 'Administrator',
        subscription: { tier: 'enterprise' }
      };

      const hashedPassword = await bcrypt.hash(adminData.password, 12);

      if (database === 'mongo') {
        const User = mongoose.model('User');
        const existingAdmin = await User.findOne({ username: 'admin' });

        if (!existingAdmin) {
          const admin = new User({
            ...adminData,
            password: hashedPassword
          });
          await admin.save();
          console.log('Admin user created for MongoDB');
        }
      } else {
        const client = await this.postgresPool.connect();
        const result = await client.query('SELECT id FROM users WHERE username = $1', ['admin']);

        if (result.rows.length === 0) {
          await client.query(`
            INSERT INTO users (username, email, password_hash, first_name, last_name, subscription)
            VALUES ($1, $2, $3, $4, $5, $6)
          `, [
            adminData.username,
            adminData.email,
            hashedPassword,
            adminData.firstName,
            adminData.lastName,
            JSON.stringify(adminData.subscription)
          ]);
          console.log('Admin user created for PostgreSQL');
        }
        client.release();
      }
    } catch (error) {
      console.error('Failed to create admin user:', error);
    }
  }

  // Health check
  async healthCheck() {
    const health = {
      timestamp: new Date().toISOString(),
      databases: {}
    };

    // Check MongoDB
    if (this.mongoConnection) {
      try {
        const state = mongoose.connection.readyState;
        const stateNames = ['disconnected', 'connected', 'connecting', 'disconnecting'];
        health.databases.mongodb = {
          status: stateNames[state] || 'unknown',
          connected: state === 1
        };
      } catch (error) {
        health.databases.mongodb = { status: 'error', error: error.message };
      }
    }

    // Check PostgreSQL
    if (this.postgresPool) {
      try {
        const client = await this.postgresPool.connect();
        await client.query('SELECT 1');
        client.release();
        health.databases.postgresql = { status: 'connected', connected: true };
      } catch (error) {
        health.databases.postgresql = { status: 'error', error: error.message };
      }
    }

    return health;
  }
}

// Export for use in main application
module.exports = {
  DatabaseManager,
  dbConfigs,
  mongoSchemas,
  postgresSchemas
};

// CLI setup script
if (require.main === module) {
  const dbManager = new DatabaseManager();

  const setupDatabase = async () => {
    try {
      const dbType = process.argv[2] || 'mongo';

      if (dbType === 'mongo') {
        await dbManager.setupMongoDB();
        await dbManager.createAdminUser('mongo');
      } else if (dbType === 'postgres') {
        await dbManager.setupPostgreSQL();
        await dbManager.createAdminUser('postgres');
      }

      console.log(`Database setup completed for ${dbType}`);

      // Run health check
      const health = await dbManager.healthCheck();
      console.log('Health check:', JSON.stringify(health, null, 2));

      process.exit(0);
    } catch (error) {
      console.error('Database setup failed:', error);
      process.exit(1);
    }
  };

  setupDatabase();
}