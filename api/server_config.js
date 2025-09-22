const express = require('express');
const cors = require('cors');
const helmet = require('helmet');
const rateLimit = require('express-rate-limit');
const multer = require('multer');
const mqtt = require('mqtt');
const mongoose = require('mongoose');
const jwt = require('jsonwebtoken');
const bcrypt = require('bcrypt');
const { body, validationResult } = require('express-validator');

// Environment configuration
const config = {
  port: process.env.PORT || 3000,
  mongoUrl: process.env.MONGODB_URL || 'mongodb://localhost:27017/turbosnail',
  jwtSecret: process.env.JWT_SECRET || 'your-secret-key-change-in-production',
  mqttUrl: process.env.MQTT_URL || 'mqtt://broker.emqx.io:1883',
  maxFileSize: process.env.MAX_FILE_SIZE || '50MB',
  corsOrigin: process.env.CORS_ORIGIN || '*',
  rateLimitWindow: 15 * 60 * 1000, // 15 minutes
  rateLimitMax: 100, // requests per window
};

// Initialize Express app
const app = express();

// Security middleware
app.use(helmet({
  contentSecurityPolicy: {
    directives: {
      defaultSrc: ["'self'"],
      styleSrc: ["'self'", "'unsafe-inline'"],
      scriptSrc: ["'self'"],
      imgSrc: ["'self'", "data:", "https:"],
    },
  },
}));

app.use(cors({
  origin: config.corsOrigin,
  methods: ['GET', 'POST', 'PUT', 'DELETE'],
  allowedHeaders: ['Content-Type', 'Authorization'],
}));

// Rate limiting
const limiter = rateLimit({
  windowMs: config.rateLimitWindow,
  max: config.rateLimitMax,
  message: 'Too many requests from this IP, please try again later.',
});
app.use('/api/', limiter);

// Body parsing middleware
app.use(express.json({ limit: '10mb' }));
app.use(express.urlencoded({ extended: true, limit: '10mb' }));

// File upload configuration
const storage = multer.memoryStorage();
const upload = multer({
  storage: storage,
  limits: {
    fileSize: parseInt(config.maxFileSize.replace('MB', '')) * 1024 * 1024,
  },
  fileFilter: (req, file, cb) => {
    // Allow G-code files and 3D model files
    const allowedTypes = [
      'application/octet-stream', // .gcode files
      'model/stl', // .stl files
      'model/obj', // .obj files
      'model/3mf', // .3mf files
      'model/ply', // .ply files
    ];
    if (allowedTypes.includes(file.mimetype) ||
        file.originalname.match(/\.(gcode|stl|obj|3mf|ply)$/i)) {
      cb(null, true);
    } else {
      cb(new Error('Invalid file type. Only G-code and 3D model files are allowed.'));
    }
  },
});

// MQTT Client
let mqttClient;
const initMQTT = () => {
  mqttClient = mqtt.connect(config.mqttUrl, {
    clientId: `turbosnail-server-${Math.random().toString(16).substr(2, 8)}`,
    clean: true,
    connectTimeout: 30000,
    reconnectPeriod: 5000,
  });

  mqttClient.on('connect', () => {
    console.log('Connected to MQTT broker');
    mqttClient.subscribe('turbosnail/+/status');
    mqttClient.subscribe('turbosnail/+/response');
  });

  mqttClient.on('error', (err) => {
    console.error('MQTT connection error:', err);
  });

  mqttClient.on('message', (topic, message) => {
    console.log(`Received MQTT message on ${topic}:`, message.toString());
    // Handle incoming MQTT messages here
    handleMQTTMessage(topic, message.toString());
  });
};

// Database connection
const connectDB = async () => {
  try {
    await mongoose.connect(config.mongoUrl, {
      useNewUrlParser: true,
      useUnifiedTopology: true,
    });
    console.log('Connected to MongoDB');
  } catch (error) {
    console.error('MongoDB connection error:', error);
    process.exit(1);
  }
};

// User Schema
const userSchema = new mongoose.Schema({
  username: { type: String, required: true, unique: true },
  email: { type: String, required: true, unique: true },
  password: { type: String, required: true },
  createdAt: { type: Date, default: Date.now },
  lastLogin: { type: Date },
});

const User = mongoose.model('User', userSchema);

// Printer Schema
const printerSchema = new mongoose.Schema({
  userId: { type: mongoose.Schema.Types.ObjectId, ref: 'User', required: true },
  deviceId: { type: String, required: true },
  name: { type: String, required: true },
  model: { type: String, required: true },
  ipAddress: { type: String, required: true },
  accessCode: { type: String, required: true },
  isOnline: { type: Boolean, default: false },
  lastSeen: { type: Date, default: Date.now },
  firmwareVersion: { type: String },
  createdAt: { type: Date, default: Date.now },
});

const Printer = mongoose.model('Printer', printerSchema);

// Print Job Schema
const printJobSchema = new mongoose.Schema({
  userId: { type: mongoose.Schema.Types.ObjectId, ref: 'User', required: true },
  printerId: { type: mongoose.Schema.Types.ObjectId, ref: 'Printer', required: true },
  fileName: { type: String, required: true },
  originalName: { type: String, required: true },
  fileSize: { type: Number, required: true },
  status: {
    type: String,
    enum: ['queued', 'uploading', 'printing', 'completed', 'failed', 'cancelled'],
    default: 'queued'
  },
  progress: { type: Number, default: 0 },
  estimatedTime: { type: Number },
  actualTime: { type: Number },
  createdAt: { type: Date, default: Date.now },
  startedAt: { type: Date },
  completedAt: { type: Date },
});

const PrintJob = mongoose.model('PrintJob', printJobSchema);

// Authentication middleware
const authenticateToken = (req, res, next) => {
  const authHeader = req.headers['authorization'];
  const token = authHeader && authHeader.split(' ')[1];

  if (!token) {
    return res.status(401).json({ error: 'Access token required' });
  }

  jwt.verify(token, config.jwtSecret, (err, user) => {
    if (err) {
      return res.status(403).json({ error: 'Invalid or expired token' });
    }
    req.user = user;
    next();
  });
};

// MQTT message handler
const handleMQTTMessage = async (topic, message) => {
  try {
    const topicParts = topic.split('/');
    if (topicParts[0] === 'turbosnail' && topicParts[2] === 'status') {
      const deviceId = topicParts[1];
      const statusData = JSON.parse(message);

      // Update printer status in database
      await Printer.findOneAndUpdate(
        { deviceId: deviceId },
        {
          isOnline: true,
          lastSeen: new Date(),
          firmwareVersion: statusData.firmware_version || undefined
        }
      );
    }
  } catch (error) {
    console.error('Error handling MQTT message:', error);
  }
};

// API Routes

// Health check
app.get('/health', (req, res) => {
  res.json({
    status: 'healthy',
    timestamp: new Date().toISOString(),
    mqtt: mqttClient ? mqttClient.connected : false,
    database: mongoose.connection.readyState === 1
  });
});

// User authentication routes
app.post('/api/auth/register', [
  body('username').isLength({ min: 3 }).trim().escape(),
  body('email').isEmail().normalizeEmail(),
  body('password').isLength({ min: 6 }),
], async (req, res) => {
  try {
    const errors = validationResult(req);
    if (!errors.isEmpty()) {
      return res.status(400).json({ errors: errors.array() });
    }

    const { username, email, password } = req.body;

    // Check if user already exists
    const existingUser = await User.findOne({
      $or: [{ email }, { username }]
    });

    if (existingUser) {
      return res.status(409).json({ error: 'User already exists' });
    }

    // Hash password
    const saltRounds = 12;
    const hashedPassword = await bcrypt.hash(password, saltRounds);

    // Create user
    const user = new User({
      username,
      email,
      password: hashedPassword,
    });

    await user.save();

    // Generate JWT
    const token = jwt.sign(
      { userId: user._id, username: user.username },
      config.jwtSecret,
      { expiresIn: '24h' }
    );

    res.status(201).json({
      message: 'User created successfully',
      token,
      user: { id: user._id, username: user.username, email: user.email }
    });
  } catch (error) {
    console.error('Registration error:', error);
    res.status(500).json({ error: 'Internal server error' });
  }
});

app.post('/api/auth/login', [
  body('username').trim().escape(),
  body('password').exists(),
], async (req, res) => {
  try {
    const errors = validationResult(req);
    if (!errors.isEmpty()) {
      return res.status(400).json({ errors: errors.array() });
    }

    const { username, password } = req.body;

    // Find user
    const user = await User.findOne({
      $or: [{ email: username }, { username: username }]
    });

    if (!user) {
      return res.status(401).json({ error: 'Invalid credentials' });
    }

    // Verify password
    const isValidPassword = await bcrypt.compare(password, user.password);
    if (!isValidPassword) {
      return res.status(401).json({ error: 'Invalid credentials' });
    }

    // Update last login
    user.lastLogin = new Date();
    await user.save();

    // Generate JWT
    const token = jwt.sign(
      { userId: user._id, username: user.username },
      config.jwtSecret,
      { expiresIn: '24h' }
    );

    res.json({
      message: 'Login successful',
      token,
      user: { id: user._id, username: user.username, email: user.email }
    });
  } catch (error) {
    console.error('Login error:', error);
    res.status(500).json({ error: 'Internal server error' });
  }
});

// Printer management routes
app.get('/api/printers', authenticateToken, async (req, res) => {
  try {
    const printers = await Printer.find({ userId: req.user.userId })
      .select('-accessCode')
      .sort({ createdAt: -1 });

    res.json({ printers });
  } catch (error) {
    console.error('Get printers error:', error);
    res.status(500).json({ error: 'Internal server error' });
  }
});

app.post('/api/printers', [
  authenticateToken,
  body('deviceId').isLength({ min: 1 }).trim().escape(),
  body('name').isLength({ min: 1 }).trim().escape(),
  body('model').isLength({ min: 1 }).trim().escape(),
  body('ipAddress').isIP(),
  body('accessCode').isLength({ min: 1 }).trim(),
], async (req, res) => {
  try {
    const errors = validationResult(req);
    if (!errors.isEmpty()) {
      return res.status(400).json({ errors: errors.array() });
    }

    const { deviceId, name, model, ipAddress, accessCode } = req.body;

    // Check if printer already exists for this user
    const existingPrinter = await Printer.findOne({
      userId: req.user.userId,
      deviceId
    });

    if (existingPrinter) {
      return res.status(409).json({ error: 'Printer already registered' });
    }

    const printer = new Printer({
      userId: req.user.userId,
      deviceId,
      name,
      model,
      ipAddress,
      accessCode,
    });

    await printer.save();

    // Send MQTT discovery message
    if (mqttClient && mqttClient.connected) {
      const discoveryMessage = {
        action: 'discover',
        deviceId,
        timestamp: new Date().toISOString()
      };

      mqttClient.publish(
        `turbosnail/${deviceId}/discover`,
        JSON.stringify(discoveryMessage),
        { qos: 1 }
      );
    }

    const savedPrinter = await Printer.findById(printer._id)
      .select('-accessCode');

    res.status(201).json({
      message: 'Printer registered successfully',
      printer: savedPrinter
    });
  } catch (error) {
    console.error('Add printer error:', error);
    res.status(500).json({ error: 'Internal server error' });
  }
});

// Print job routes
app.get('/api/jobs', authenticateToken, async (req, res) => {
  try {
    const jobs = await PrintJob.find({ userId: req.user.userId })
      .populate('printerId', 'name model deviceId')
      .sort({ createdAt: -1 })
      .limit(50);

    res.json({ jobs });
  } catch (error) {
    console.error('Get jobs error:', error);
    res.status(500).json({ error: 'Internal server error' });
  }
});

app.post('/api/jobs/upload', [
  authenticateToken,
  upload.single('file'),
  body('printerId').isMongoId(),
], async (req, res) => {
  try {
    const errors = validationResult(req);
    if (!errors.isEmpty()) {
      return res.status(400).json({ errors: errors.array() });
    }

    if (!req.file) {
      return res.status(400).json({ error: 'No file uploaded' });
    }

    const { printerId } = req.body;

    // Verify printer ownership
    const printer = await Printer.findOne({
      _id: printerId,
      userId: req.user.userId
    });

    if (!printer) {
      return res.status(404).json({ error: 'Printer not found' });
    }

    // Create print job
    const printJob = new PrintJob({
      userId: req.user.userId,
      printerId,
      fileName: `${Date.now()}_${req.file.originalname}`,
      originalName: req.file.originalname,
      fileSize: req.file.size,
      status: 'uploading'
    });

    await printJob.save();

    // Send file via MQTT (in chunks for large files)
    if (mqttClient && mqttClient.connected) {
      const fileData = {
        jobId: printJob._id,
        fileName: printJob.fileName,
        originalName: printJob.originalName,
        fileSize: printJob.fileSize,
        content: req.file.buffer.toString('base64'),
        timestamp: new Date().toISOString()
      };

      // For large files, we'd chunk this, but for demo purposes:
      mqttClient.publish(
        `turbosnail/${printer.deviceId}/upload`,
        JSON.stringify(fileData),
        { qos: 2 }
      );

      // Update job status
      printJob.status = 'queued';
      await printJob.save();
    }

    res.status(201).json({
      message: 'File uploaded successfully',
      job: printJob
    });
  } catch (error) {
    console.error('File upload error:', error);
    res.status(500).json({ error: 'Internal server error' });
  }
});

// Printer control routes
app.post('/api/printers/:id/command', [
  authenticateToken,
  body('command').isIn(['start', 'pause', 'resume', 'cancel', 'home']),
], async (req, res) => {
  try {
    const errors = validationResult(req);
    if (!errors.isEmpty()) {
      return res.status(400).json({ errors: errors.array() });
    }

    const { id } = req.params;
    const { command } = req.body;

    const printer = await Printer.findOne({
      _id: id,
      userId: req.user.userId
    });

    if (!printer) {
      return res.status(404).json({ error: 'Printer not found' });
    }

    // Send MQTT command
    if (mqttClient && mqttClient.connected) {
      const commandMessage = {
        command,
        timestamp: new Date().toISOString(),
        userId: req.user.userId
      };

      mqttClient.publish(
        `turbosnail/${printer.deviceId}/command`,
        JSON.stringify(commandMessage),
        { qos: 2 }
      );

      res.json({
        message: `Command '${command}' sent successfully`,
        success: true
      });
    } else {
      res.status(503).json({ error: 'MQTT broker not available' });
    }
  } catch (error) {
    console.error('Command error:', error);
    res.status(500).json({ error: 'Internal server error' });
  }
});

// Error handling middleware
app.use((error, req, res, next) => {
  console.error('Unhandled error:', error);

  if (error instanceof multer.MulterError) {
    if (error.code === 'LIMIT_FILE_SIZE') {
      return res.status(400).json({ error: 'File too large' });
    }
  }

  res.status(500).json({ error: 'Internal server error' });
});

// 404 handler
app.use((req, res) => {
  res.status(404).json({ error: 'Endpoint not found' });
});

// Start server
const startServer = async () => {
  try {
    await connectDB();
    initMQTT();

    app.listen(config.port, () => {
      console.log(`TurboSnail API Server running on port ${config.port}`);
      console.log(`Environment: ${process.env.NODE_ENV || 'development'}`);
    });
  } catch (error) {
    console.error('Failed to start server:', error);
    process.exit(1);
  }
};

// Graceful shutdown
process.on('SIGTERM', () => {
  console.log('Received SIGTERM, shutting down gracefully');
  if (mqttClient) {
    mqttClient.end();
  }
  mongoose.connection.close();
  process.exit(0);
});

module.exports = { app, startServer };

// Start server if this file is run directly
if (require.main === module) {
  startServer();
}