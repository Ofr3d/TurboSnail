# TurboSnail Mobile API Documentation

## Overview

The TurboSnail Mobile API provides comprehensive REST endpoints and WebSocket events for seamless integration between mobile applications and the TurboSnail 3D slicing ecosystem. This document covers all available endpoints, data structures, authentication methods, and real-time communication protocols.

## Base URL

```
Production: https://api.turbosnail.com/v1
Development: http://localhost:8080/api
```

## Authentication

### Bearer Token Authentication
All API requests require authentication using Bearer tokens:

```http
Authorization: Bearer <your-access-token>
```

### Token Types
- **Access Token**: Short-lived (1 hour) token for API requests
- **Refresh Token**: Long-lived (30 days) token for obtaining new access tokens
- **Device Token**: Unique identifier for mobile devices

### Authentication Endpoints

#### POST /auth/login
Authenticate user and obtain access token.

**Request:**
```json
{
  "email": "user@example.com",
  "password": "password123",
  "device_id": "mobile_ios_12345",
  "device_type": "ios",
  "push_token": "eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9..."
}
```

**Response:**
```json
{
  "success": true,
  "data": {
    "access_token": "eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9...",
    "refresh_token": "eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9...",
    "expires_in": 3600,
    "user": {
      "id": "usr_12345",
      "email": "user@example.com",
      "name": "John Doe",
      "preferences": {
        "theme": "dark",
        "language": "en",
        "notifications": true
      }
    }
  }
}
```

#### POST /auth/refresh
Refresh access token using refresh token.

**Request:**
```json
{
  "refresh_token": "eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9..."
}
```

**Response:**
```json
{
  "success": true,
  "data": {
    "access_token": "eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9...",
    "expires_in": 3600
  }
}
```

#### POST /auth/logout
Invalidate current access token.

**Request:**
```json
{
  "device_id": "mobile_ios_12345"
}
```

**Response:**
```json
{
  "success": true,
  "message": "Successfully logged out"
}
```

## Printer Management

### Data Structures

#### PrinterStatus
```json
{
  "id": "prt_12345",
  "name": "Bambu Lab A1",
  "type": "bambu_a1",
  "status": "printing",
  "progress": 45.5,
  "temperature_bed": 60.0,
  "temperature_extruder": 220.0,
  "time_remaining": 5420,
  "current_file": "benchy.gcode",
  "error_message": null,
  "capabilities": {
    "heated_bed": true,
    "dual_extrusion": false,
    "camera": true,
    "filament_sensor": true
  },
  "firmware_version": "01.07.00.00",
  "connection_status": "connected",
  "last_activity": "2024-01-15T10:30:00Z"
}
```

### Endpoints

#### GET /printers
Get list of user's printers.

**Response:**
```json
{
  "success": true,
  "data": [
    {
      "id": "prt_12345",
      "name": "Bambu Lab A1",
      "type": "bambu_a1",
      "status": "printing",
      "progress": 45.5,
      "last_activity": "2024-01-15T10:30:00Z"
    }
  ],
  "pagination": {
    "page": 1,
    "per_page": 20,
    "total": 1
  }
}
```

#### GET /printers/{printer_id}
Get detailed printer information.

**Response:**
```json
{
  "success": true,
  "data": {
    "id": "prt_12345",
    "name": "Bambu Lab A1",
    "type": "bambu_a1",
    "status": "printing",
    "progress": 45.5,
    "temperature_bed": 60.0,
    "temperature_extruder": 220.0,
    "time_remaining": 5420,
    "current_file": "benchy.gcode",
    "error_message": null,
    "capabilities": {
      "heated_bed": true,
      "dual_extrusion": false,
      "camera": true,
      "filament_sensor": true
    },
    "firmware_version": "01.07.00.00",
    "connection_status": "connected",
    "last_activity": "2024-01-15T10:30:00Z",
    "camera_url": "https://camera.turbosnail.com/prt_12345/stream",
    "settings": {
      "nozzle_diameter": 0.4,
      "bed_size": [220, 220],
      "max_height": 250
    }
  }
}
```

#### POST /printers/{printer_id}/command
Send command to printer.

**Request:**
```json
{
  "command": "pause",
  "parameters": {}
}
```

**Available Commands:**
- `start` - Start print job
- `pause` - Pause current print
- `resume` - Resume paused print
- `cancel` - Cancel current print
- `home` - Home all axes
- `set_temperature` - Set nozzle/bed temperature
- `extrude` - Extrude filament
- `load_filament` - Load filament
- `unload_filament` - Unload filament

**Response:**
```json
{
  "success": true,
  "message": "Command sent successfully"
}
```

## Model Management

### Data Structures

#### ModelInfo
```json
{
  "id": "mdl_12345",
  "filename": "benchy.stl",
  "file_path": "/models/user_12345/benchy.stl",
  "file_size": 2540000,
  "triangle_count": 12543,
  "volume": 15.2,
  "bounding_box": {
    "min": [-60, -31, 0],
    "max": [60, 31, 48]
  },
  "material_type": "pla",
  "estimated_print_time": 7200,
  "estimated_filament_usage": 8.5,
  "tags": ["boat", "test", "benchmark"],
  "created_at": "2024-01-15T09:00:00Z",
  "modified_at": "2024-01-15T09:15:00Z"
}
```

### Endpoints

#### POST /models/upload
Upload 3D model file.

**Request:**
```http
POST /models/upload
Content-Type: multipart/form-data
Authorization: Bearer <token>

------WebKitFormBoundary7MA4YWxkTrZu0gW
Content-Disposition: form-data; name="file"; filename="benchy.stl"
Content-Type: application/sla

[model file data]
------WebKitFormBoundary7MA4YWxkTrZu0gW
Content-Disposition: form-data; name="name"

Benchy Test Model
------WebKitFormBoundary7MA4YWxkTrZu0gW
Content-Disposition: form-data; name="tags"

boat,test,benchmark
------WebKitFormBoundary7MA4YWxkTrZu0gW--
```

**Response:**
```json
{
  "success": true,
  "data": {
    "id": "mdl_12345",
    "filename": "benchy.stl",
    "file_size": 2540000,
    "triangle_count": 12543,
    "volume": 15.2,
    "bounding_box": {
      "min": [-60, -31, 0],
      "max": [60, 31, 48]
    },
    "thumbnail_url": "https://storage.turbosnail.com/thumbnails/mdl_12345.jpg",
    "download_url": "https://storage.turbosnail.com/models/mdl_12345.stl",
    "created_at": "2024-01-15T09:00:00Z"
  }
}
```

#### GET /models
Get list of user's models.

**Query Parameters:**
- `page` - Page number (default: 1)
- `per_page` - Items per page (default: 20, max: 100)
- `search` - Search term
- `tag` - Filter by tag
- `sort` - Sort field (created_at, modified_at, name, size)
- `order` - Sort order (asc, desc)

**Response:**
```json
{
  "success": true,
  "data": [
    {
      "id": "mdl_12345",
      "filename": "benchy.stl",
      "file_size": 2540000,
      "triangle_count": 12543,
      "thumbnail_url": "https://storage.turbosnail.com/thumbnails/mdl_12345.jpg",
      "created_at": "2024-01-15T09:00:00Z"
    }
  ],
  "pagination": {
    "page": 1,
    "per_page": 20,
    "total": 1,
    "total_pages": 1
  }
}
```

#### GET /models/{model_id}/preview
Get model preview data.

**Response:**
```json
{
  "success": true,
  "data": {
    "id": "mdl_12345",
    "filename": "benchy.stl",
    "preview_url": "https://storage.turbosnail.com/previews/mdl_12345.glb",
    "thumbnail_url": "https://storage.turbosnail.com/thumbnails/mdl_12345.jpg",
    "triangle_count": 12543,
    "bounding_box": {
      "min": [-60, -31, 0],
      "max": [60, 31, 48]
    },
    "slices": [
      {
        "layer": 0,
        "polygons": [[0, 0], [10, 0], [10, 10], [0, 10]]
      }
    ]
  }
}
```

## Print Jobs

### Data Structures

#### PrintJob
```json
{
  "id": "job_12345",
  "user_id": "usr_12345",
  "printer_id": "prt_12345",
  "model_id": "mdl_12345",
  "name": "Benchy Test Print",
  "status": "printing",
  "progress": 45.5,
  "current_layer": 45,
  "total_layers": 100,
  "time_elapsed": 3240,
  "time_remaining": 3960,
  "estimated_time": 7200,
  "settings": {
    "layer_height": 0.2,
    "infill_density": 20,
    "print_speed": 60,
    "material_type": "pla",
    "supports": true,
    "raft": false
  },
  "created_at": "2024-01-15T10:00:00Z",
  "started_at": "2024-01-15T10:05:00Z",
  "completed_at": null,
  "error_message": null
}
```

### Endpoints

#### POST /print-jobs
Create new print job.

**Request:**
```json
{
  "model_id": "mdl_12345",
  "printer_id": "prt_12345",
  "name": "Benchy Test Print",
  "settings": {
    "layer_height": 0.2,
    "infill_density": 20,
    "print_speed": 60,
    "material_type": "pla",
    "supports": true,
    "raft": false
  }
}
```

**Response:**
```json
{
  "success": true,
  "data": {
    "id": "job_12345",
    "status": "queued",
    "estimated_time": 7200,
    "created_at": "2024-01-15T10:00:00Z"
  }
}
```

#### GET /print-jobs
Get list of user's print jobs.

**Query Parameters:**
- `status` - Filter by status (queued, printing, completed, failed, cancelled)
- `printer_id` - Filter by printer
- `page` - Page number
- `per_page` - Items per page

**Response:**
```json
{
  "success": true,
  "data": [
    {
      "id": "job_12345",
      "name": "Benchy Test Print",
      "status": "printing",
      "progress": 45.5,
      "time_remaining": 3960,
      "created_at": "2024-01-15T10:00:00Z"
    }
  ],
  "pagination": {
    "page": 1,
    "per_page": 20,
    "total": 1
  }
}
```

#### PUT /print-jobs/{job_id}
Update print job.

**Request:**
```json
{
  "status": "paused",
  "priority": "high"
}
```

**Response:**
```json
{
  "success": true,
  "data": {
    "id": "job_12345",
    "status": "paused",
    "updated_at": "2024-01-15T10:30:00Z"
  }
}
```

#### DELETE /print-jobs/{job_id}
Cancel print job.

**Response:**
```json
{
  "success": true,
  "message": "Print job cancelled successfully"
}
```

## Settings Management

### Data Structures

#### PrintSettings
```json
{
  "layer_height": 0.2,
  "infill_density": 20,
  "print_speed": 60,
  "material_type": "pla",
  "nozzle_temperature": 220,
  "bed_temperature": 60,
  "supports": true,
  "raft": false,
  "brim": false,
  "retraction": {
    "enabled": true,
    "distance": 6.0,
    "speed": 40
  },
  "cooling": {
    "enabled": true,
    "fan_speed": 100
  },
  "quality": "standard"
}
```

### Endpoints

#### GET /settings/presets
Get available print setting presets.

**Response:**
```json
{
  "success": true,
  "data": [
    {
      "id": "preset_fine",
      "name": "Fine Quality",
      "description": "High detail prints",
      "settings": {
        "layer_height": 0.1,
        "infill_density": 25,
        "print_speed": 40
      }
    },
    {
      "id": "preset_standard",
      "name": "Standard Quality",
      "description": "Balanced quality and speed",
      "settings": {
        "layer_height": 0.2,
        "infill_density": 20,
        "print_speed": 60
      }
    }
  ]
}
```

#### GET /settings/materials
Get available material profiles.

**Response:**
```json
{
  "success": true,
  "data": [
    {
      "id": "material_pla",
      "name": "PLA",
      "description": "Polylactic Acid",
      "settings": {
        "nozzle_temperature": 220,
        "bed_temperature": 60,
        "cooling": true
      }
    },
    {
      "id": "material_petg",
      "name": "PETG",
      "description": "Polyethylene Terephthalate Glycol",
      "settings": {
        "nozzle_temperature": 240,
        "bed_temperature": 80,
        "cooling": false
      }
    }
  ]
}
```

#### GET /settings/printers
Get available printer profiles.

**Response:**
```json
{
  "success": true,
  "data": [
    {
      "id": "printer_bambu_a1",
      "name": "Bambu Lab A1",
      "manufacturer": "Bambu Lab",
      "settings": {
        "bed_size": [220, 220],
        "max_height": 250,
        "nozzle_diameter": 0.4,
        "heated_bed": true
      }
    }
  ]
}
```

## WebSocket Events

### Connection

```javascript
const ws = new WebSocket('wss://api.turbosnail.com/ws');
ws.onopen = () => {
  // Authenticate
  ws.send(JSON.stringify({
    type: 'auth',
    token: 'your-access-token'
  }));
};
```

### Event Types

#### Printer Events
```json
{
  "type": "printer_status_changed",
  "printer_id": "prt_12345",
  "status": "printing",
  "progress": 45.5,
  "temperature_bed": 60.0,
  "temperature_extruder": 220.0,
  "time_remaining": 5420,
  "timestamp": "2024-01-15T10:30:00Z"
}
```

#### Print Job Events
```json
{
  "type": "print_job_started",
  "job_id": "job_12345",
  "printer_id": "prt_12345",
  "model_id": "mdl_12345",
  "estimated_time": 7200,
  "timestamp": "2024-01-15T10:00:00Z"
}
```

```json
{
  "type": "print_job_progress",
  "job_id": "job_12345",
  "progress": 45.5,
  "current_layer": 45,
  "total_layers": 100,
  "time_elapsed": 3240,
  "time_remaining": 3960,
  "timestamp": "2024-01-15T10:30:00Z"
}
```

```json
{
  "type": "print_job_completed",
  "job_id": "job_12345",
  "success": true,
  "time_taken": 7180,
  "material_used": 8.5,
  "timestamp": "2024-01-15T12:00:00Z"
}
```

#### System Events
```json
{
  "type": "notification",
  "id": "notif_12345",
  "type": "info",
  "title": "Print Job Completed",
  "message": "Your Benchy print has completed successfully",
  "data": {
    "job_id": "job_12345",
    "success": true
  },
  "timestamp": "2024-01-15T12:00:00Z"
}
```

#### Error Events
```json
{
  "type": "error",
  "code": "printer_offline",
  "message": "Printer has gone offline",
  "printer_id": "prt_12345",
  "timestamp": "2024-01-15T10:45:00Z"
}
```

## Mobile-Specific Endpoints

### Device Registration

#### POST /mobile/devices/register
Register mobile device for push notifications.

**Request:**
```json
{
  "device_id": "mobile_ios_12345",
  "device_type": "ios",
  "device_model": "iPhone 14 Pro",
  "os_version": "17.0",
  "app_version": "1.0.0",
  "push_token": "eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9...",
  "locale": "en",
  "timezone": "America/New_York"
}
```

**Response:**
```json
{
  "success": true,
  "data": {
    "device_id": "mobile_ios_12345",
    "status": "registered",
    "registered_at": "2024-01-15T10:00:00Z"
  }
}
```

### Network Optimization

#### PUT /mobile/devices/{device_id}/network
Update device network conditions.

**Request:**
```json
{
  "network_type": "wifi",
  "signal_strength": 85,
  "bandwidth_mbps": 50.0,
  "latency_ms": 25,
  "is_metered": false,
  "is_roaming": false
}
```

**Response:**
```json
{
  "success": true,
  "data": {
    "optimization_settings": {
      "image_quality": "high",
      "refresh_rate": 30,
      "compression_enabled": false
    }
  }
}
```

### Battery Optimization

#### PUT /mobile/devices/{device_id}/battery
Update device battery status.

**Request:**
```json
{
  "battery_level": 75,
  "is_charging": false,
  "battery_saver": false
}
```

**Response:**
```json
{
  "success": true,
  "data": {
    "battery_optimization": {
      "background_sync": true,
      "high_frequency_updates": true,
      "video_quality": "high"
    }
  }
}
```

## File Management

### Endpoints

#### GET /files
List user files.

**Query Parameters:**
- `type` - File type (models, gcode, images)
- `folder` - Folder path
- `page` - Page number
- `per_page` - Items per page

**Response:**
```json
{
  "success": true,
  "data": [
    {
      "name": "benchy.stl",
      "type": "model",
      "size": 2540000,
      "modified_at": "2024-01-15T09:00:00Z",
      "url": "https://storage.turbosnail.com/models/usr_12345/benchy.stl"
    }
  ]
}
```

#### POST /files/upload
Upload file.

**Request:**
```http
POST /files/upload
Content-Type: multipart/form-data

------WebKitFormBoundary7MA4YWxkTrZu0gW
Content-Disposition: form-data; name="file"; filename="benchy.stl"
Content-Type: application/sla

[model file data]
------WebKitFormBoundary7MA4YWxkTrZu0gW
Content-Disposition: form-data; name="folder"

models
------WebKitFormBoundary7MA4YWxkTrZu0gW--
```

#### DELETE /files/{filename}
Delete file.

**Response:**
```json
{
  "success": true,
  "message": "File deleted successfully"
}
```

## Error Handling

### Error Response Format

```json
{
  "success": false,
  "error": {
    "code": "validation_error",
    "message": "Invalid request parameters",
    "details": {
      "field": "email",
      "issue": "Invalid email format"
    }
  },
  "timestamp": "2024-01-15T10:00:00Z"
}
```

### Common Error Codes

| Code | HTTP Status | Description |
|------|-------------|-------------|
| `unauthorized` | 401 | Invalid or expired token |
| `forbidden` | 403 | Insufficient permissions |
| `not_found` | 404 | Resource not found |
| `validation_error` | 400 | Invalid request parameters |
| `rate_limit_exceeded` | 429 | Too many requests |
| `server_error` | 500 | Internal server error |
| `service_unavailable` | 503 | Service temporarily unavailable |

## Rate Limiting

### Limits
- **API Requests**: 1000 requests per hour per user
- **File Uploads**: 100 MB per file, 10 files per hour
- **WebSocket Messages**: 100 messages per minute per connection

### Headers
```http
X-RateLimit-Limit: 1000
X-RateLimit-Remaining: 999
X-RateLimit-Reset: 1642249200
```

## Webhooks

### Configuration

Webhooks can be configured to receive notifications about print events:

```json
{
  "url": "https://your-app.com/webhooks/turbosnail",
  "events": ["print_job_started", "print_job_completed", "print_job_failed"],
  "secret": "your-webhook-secret"
}
```

### Payload Format

```json
{
  "event": "print_job_completed",
  "data": {
    "job_id": "job_12345",
    "success": true,
    "time_taken": 7180,
    "material_used": 8.5
  },
  "timestamp": "2024-01-15T12:00:00Z",
  "signature": "sha256=..."
}
```

## SDK and Libraries

### Official SDKs

#### JavaScript/TypeScript
```bash
npm install @turbosnail/mobile-sdk
```

```typescript
import { TurboSnailClient } from '@turbosnail/mobile-sdk';

const client = new TurboSnailClient({
  apiKey: 'your-api-key',
  baseUrl: 'https://api.turbosnail.com/v1'
});

// Get printers
const printers = await client.printers.list();

// Start print job
const job = await client.printJobs.create({
  modelId: 'mdl_12345',
  printerId: 'prt_12345'
});

// Listen for real-time updates
client.on('printJobProgress', (data) => {
  console.log(`Progress: ${data.progress}%`);
});
```

#### Swift (iOS)
```swift
import TurboSnailSDK

let client = TurboSnailClient(apiKey: "your-api-key")

client.printers.list { result in
    switch result {
    case .success(let printers):
        print("Found \(printers.count) printers")
    case .failure(let error):
        print("Error: \(error)")
    }
}
```

#### Kotlin (Android)
```kotlin
import com.turbosnail.sdk.TurboSnailClient

val client = TurboSnailClient("your-api-key")

client.printers.list().enqueue(object : Callback<List<Printer>> {
    override fun onResponse(call: Call<List<Printer>>, response: Response<List<Printer>>) {
        val printers = response.body()
        println("Found ${printers?.size} printers")
    }

    override fun onFailure(call: Call<List<Printer>>, t: Throwable) {
        println("Error: ${t.message}")
    }
})
```

## Testing

### Test Environment

Base URL: `https://api-test.turbosnail.com/v1`

### Test Credentials
- **Email**: test@example.com
- **Password**: test123
- **API Key**: test-api-key-12345

### Test Data

#### Test Printer
```json
{
  "id": "prt_test_12345",
  "name": "Test Printer",
  "type": "generic",
  "status": "idle"
}
```

#### Test Model
Download URL: `https://api-test.turbosnail.com/files/test-model.stl`

## Support

### Documentation
- [API Reference](https://docs.turbosnail.com/api)
- [Mobile SDK Guide](https://docs.turbosnail.com/mobile-sdk)
- [WebSocket Documentation](https://docs.turbosnail.com/websockets)

### Contact
- **Email**: api-support@turbosnail.com
- **Slack**: #api-support on TurboSnail Community
- **Status Page**: https://status.turbosnail.com

### Changelog

#### Version 1.0.0 (2024-01-15)
- Initial API release
- Basic printer management
- Print job creation and monitoring
- Model upload and management
- WebSocket real-time updates
- Mobile-specific optimizations

---

*This documentation covers the complete TurboSnail Mobile API. For additional information, please refer to our developer portal or contact our support team.*