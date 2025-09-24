# TurboSnail Enterprise API Documentation

## Overview

The TurboSnail Enterprise API provides comprehensive RESTful endpoints for managing enterprise-scale 3D printing operations. This document details the available endpoints, authentication methods, and usage examples.

## Authentication

### OAuth2 Authentication
```bash
# Get access token
curl -X POST https://enterprise.turbosnail.com/oauth2/token \
  -H "Content-Type: application/json" \
  -d '{
    "grant_type": "password",
    "client_id": "your-client-id",
    "client_secret": "your-client-secret",
    "username": "your-username",
    "password": "your-password"
  }'
```

### API Key Authentication
```bash
# Using API key in headers
curl -X GET https://enterprise.turbosnail.com/api/v1/printers \
  -H "Authorization: Bearer your-api-key" \
  -H "Content-Type: application/json"
```

## Base URL

```
Production: https://enterprise.turbosnail.com/api/v1
Staging: https://staging.turbosnail.com/api/v1
Development: http://localhost:3000/api/v1
```

## Rate Limiting

- **Standard requests**: 1000 requests per hour
- **WebSocket connections**: 100 concurrent connections
- **File uploads**: 100 MB per file, 500 MB total per hour

## Endpoints

### Fleet Management

#### Get All Printers
```http
GET /api/v1/printers
```

**Response:**
```json
{
  "printers": [
    {
      "id": "printer-001",
      "name": "Bambu Lab X1C-001",
      "tenant_id": "tenant-001",
      "status": "online",
      "current_job": null,
      "location": "Building A, Floor 1",
      "capabilities": {
        "max_bed_temp": 120,
        "max_extruder_temp": 300,
        "build_volume": "256x256x256",
        "multi_material": true
      },
      "last_seen": "2023-12-01T10:30:00Z",
      "created_at": "2023-12-01T09:00:00Z",
      "updated_at": "2023-12-01T10:30:00Z"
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

#### Get Printer by ID
```http
GET /api/v1/printers/{printer_id}
```

#### Update Printer Configuration
```http
PUT /api/v1/printers/{printer_id}
```

**Request Body:**
```json
{
  "name": "Bambu Lab X1C-001",
  "location": "Building A, Floor 2",
  "capabilities": {
    "max_bed_temp": 120,
    "max_extruder_temp": 300,
    "build_volume": "256x256x256",
    "multi_material": true
  }
}
```

#### Delete Printer
```http
DELETE /api/v1/printers/{printer_id}
```

### Print Job Management

#### Create Print Job
```http
POST /api/v1/print-jobs
```

**Request Body:**
```json
{
  "printer_id": "printer-001",
  "file_id": "file-001",
  "priority": "normal",
  "material": "PLA",
  "quality": "standard",
  "estimated_duration": 3600,
  "parameters": {
    "layer_height": 0.2,
    "infill_density": 20,
    "print_speed": 60,
    "bed_temp": 60,
    "nozzle_temp": 200
  }
}
```

**Response:**
```json
{
  "job_id": "job-001",
  "printer_id": "printer-001",
  "status": "queued",
  "progress": 0,
  "file_id": "file-001",
  "estimated_duration": 3600,
  "created_at": "2023-12-01T10:30:00Z",
  "started_at": null,
  "completed_at": null
}
```

#### Get Print Jobs
```http
GET /api/v1/print-jobs
```

**Query Parameters:**
- `status`: Filter by status (queued, printing, completed, failed)
- `printer_id`: Filter by printer ID
- `tenant_id`: Filter by tenant ID
- `start_date`: Filter by start date
- `end_date`: Filter by end date

#### Get Print Job by ID
```http
GET /api/v1/print-jobs/{job_id}
```

#### Cancel Print Job
```http
POST /api/v1/print-jobs/{job_id}/cancel
```

#### Pause Print Job
```http
POST /api/v1/print-jobs/{job_id}/pause
```

#### Resume Print Job
```http
POST /api/v1/print-jobs/{job_id}/resume
```

### File Management

#### Upload File
```http
POST /api/v1/files/upload
```

**Request Body (multipart/form-data):**
```http
Content-Type: multipart/form-data; boundary=----WebKitFormBoundary7MA4YWxkTrZu0gW

------WebKitFormBoundary7MA4YWxkTrZu0gW
Content-Disposition: form-data; name="file"; filename="model.stl"
Content-Type: application/octet-stream

(file contents)
------WebKitFormBoundary7MA4YWxkTrZu0gW
Content-Disposition: form-data; name="metadata"

{"tenant_id": "tenant-001", "tags": ["prototype", "test"]}
------WebKitFormBoundary7MA4YWxkTrZu0gW--
```

#### Get Files
```http
GET /api/v1/files
```

**Response:**
```json
{
  "files": [
    {
      "id": "file-001",
      "name": "model.stl",
      "size": 1024000,
      "type": "stl",
      "tenant_id": "tenant-001",
      "tags": ["prototype", "test"],
      "created_at": "2023-12-01T09:00:00Z",
      "updated_at": "2023-12-01T09:00:00Z"
    }
  ]
}
```

#### Get File by ID
```http
GET /api/v1/files/{file_id}
```

#### Delete File
```http
DELETE /api/v1/files/{file_id}
```

### Monitoring and Telemetry

#### Get Printer Status
```http
GET /api/v1/printers/{printer_id}/status
```

**Response:**
```json
{
  "printer_id": "printer-001",
  "status": "printing",
  "current_job": "job-001",
  "temperature": {
    "bed": 60.5,
    "nozzle": 199.8,
    "chamber": 25.2
  },
  "position": {
    "x": 120.5,
    "y": 85.2,
    "z": 12.3
  },
  "progress": {
    "current_layer": 25,
    "total_layers": 100,
    "percentage": 25.0,
    "time_elapsed": 1800,
    "time_remaining": 5400
  },
  "material": {
    "current": "PLA",
    "remaining": 85.0,
    "total": 100.0
  },
  "errors": [],
  "warnings": [],
  "last_updated": "2023-12-01T10:30:00Z"
}
```

#### Get Printer Telemetry
```http
GET /api/v1/printers/{printer_id}/telemetry
```

**Query Parameters:**
- `start_time`: Start time for telemetry data
- `end_time`: End time for telemetry data
- `metrics`: Comma-separated list of metrics (temperature,position,progress)

#### Get Printer Logs
```http
GET /api/v1/printers/{printer_id}/logs
```

### Tenant Management

#### Create Tenant
```http
POST /api/v1/tenants
```

**Request Body:**
```json
{
  "name": "Acme Corporation",
  "domain": "acme",
  "admin_email": "admin@acme.com",
  "settings": {
    "max_printers": 10,
    "max_users": 50,
    "storage_quota": 10737418240
  }
}
```

#### Get Tenants
```http
GET /api/v1/tenants
```

#### Update Tenant
```http
PUT /api/v1/tenants/{tenant_id}
```

#### Delete Tenant
```http
DELETE /api/v1/tenants/{tenant_id}
```

### User Management

#### Create User
```http
POST /api/v1/users
```

**Request Body:**
```json
{
  "tenant_id": "tenant-001",
  "email": "user@acme.com",
  "name": "John Doe",
  "role": "operator",
  "permissions": ["read", "print"]
}
```

#### Get Users
```http
GET /api/v1/users
```

#### Update User
```http
PUT /api/v1/users/{user_id}
```

#### Delete User
```http
DELETE /api/v1/users/{user_id}
```

### Analytics and Reporting

#### Get Analytics
```http
GET /api/v1/analytics
```

**Query Parameters:**
- `start_date`: Start date for analytics
- `end_date`: End date for analytics
- `metrics`: Comma-separated list of metrics
- `group_by`: Group results by (day, week, month)

**Response:**
```json
{
  "analytics": {
    "total_prints": 150,
    "successful_prints": 145,
    "failed_prints": 5,
    "average_print_time": 7200,
    "material_used": 15000,
    "uptime": 99.5,
    "printer_utilization": 85.2
  },
  "time_series": [
    {
      "date": "2023-12-01",
      "prints": 25,
      "success_rate": 96.7,
      "material_used": 2500
    }
  ]
}
```

#### Generate Report
```http
POST /api/v1/reports/generate
```

**Request Body:**
```json
{
  "type": "usage",
  "format": "pdf",
  "start_date": "2023-12-01",
  "end_date": "2023-12-31",
  "tenant_id": "tenant-001",
  "include_charts": true
}
```

### Webhooks

#### Create Webhook
```http
POST /api/v1/webhooks
```

**Request Body:**
```json
{
  "url": "https://your-webhook-url.com/endpoint",
  "events": ["print_job_completed", "printer_offline", "error"],
  "secret": "your-webhook-secret"
}
```

#### Get Webhooks
```http
GET /api/v1/webhooks
```

#### Update Webhook
```http
PUT /api/v1/webhooks/{webhook_id}
```

#### Delete Webhook
```http
DELETE /api/v1/webhooks/{webhook_id}
```

### WebSocket API

#### Connect to WebSocket
```javascript
const socket = new WebSocket('wss://enterprise.turbosnail.com/ws');

socket.onopen = function() {
  console.log('WebSocket connected');

  // Subscribe to printer updates
  socket.send(JSON.stringify({
    action: 'subscribe',
    channel: 'printer-status',
    printer_id: 'printer-001'
  }));
};

socket.onmessage = function(event) {
  const data = JSON.parse(event.data);
  console.log('Received:', data);
};

socket.onclose = function() {
  console.log('WebSocket disconnected');
};
```

#### WebSocket Events

**Printer Status Update**
```json
{
  "event": "printer_status_updated",
  "printer_id": "printer-001",
  "data": {
    "status": "printing",
    "progress": 25.0,
    "temperature": {
      "bed": 60.5,
      "nozzle": 199.8
    }
  },
  "timestamp": "2023-12-01T10:30:00Z"
}
```

**Print Job Completed**
```json
{
  "event": "print_job_completed",
  "job_id": "job-001",
  "printer_id": "printer-001",
  "data": {
    "status": "completed",
    "duration": 3600,
    "material_used": 100.0,
    "success": true
  },
  "timestamp": "2023-12-01T11:30:00Z"
}
```

**Error Event**
```json
{
  "event": "error",
  "printer_id": "printer-001",
  "data": {
    "code": "PRINTER_OFFLINE",
    "message": "Printer connection lost",
    "severity": "high"
  },
  "timestamp": "2023-12-01T10:35:00Z"
}
```

## Error Handling

### Error Response Format
```json
{
  "error": {
    "code": "VALIDATION_ERROR",
    "message": "Invalid request parameters",
    "details": {
      "field": "email",
      "reason": "Invalid email format"
    },
    "timestamp": "2023-12-01T10:30:00Z",
    "request_id": "req-001"
  }
}
```

### Common Error Codes

| Code | HTTP Status | Description |
|------|-------------|-------------|
| `UNAUTHORIZED` | 401 | Authentication failed |
| `FORBIDDEN` | 403 | Access denied |
| `NOT_FOUND` | 404 | Resource not found |
| `VALIDATION_ERROR` | 400 | Invalid request parameters |
| `RATE_LIMIT_EXCEEDED` | 429 | Too many requests |
| `INTERNAL_ERROR` | 500 | Internal server error |

## Code Examples

### Python Example
```python
import requests
import json

class TurboSnailAPI:
    def __init__(self, base_url, api_key):
        self.base_url = base_url
        self.api_key = api_key
        self.headers = {
            'Authorization': f'Bearer {api_key}',
            'Content-Type': 'application/json'
        }

    def get_printers(self):
        response = requests.get(
            f'{self.base_url}/printers',
            headers=self.headers
        )
        return response.json()

    def create_print_job(self, printer_id, file_id, parameters):
        data = {
            'printer_id': printer_id,
            'file_id': file_id,
            'parameters': parameters
        }
        response = requests.post(
            f'{self.base_url}/print-jobs',
            headers=self.headers,
            json=data
        )
        return response.json()

# Usage
api = TurboSnailAPI('https://enterprise.turbosnail.com/api/v1', 'your-api-key')
printers = api.get_printers()
print(printers)
```

### JavaScript Example
```javascript
class TurboSnailAPI {
    constructor(baseUrl, apiKey) {
        this.baseUrl = baseUrl;
        this.apiKey = apiKey;
        this.headers = {
            'Authorization': `Bearer ${apiKey}`,
            'Content-Type': 'application/json'
        };
    }

    async getPrinters() {
        const response = await fetch(`${this.baseUrl}/printers`, {
            headers: this.headers
        });
        return await response.json();
    }

    async createPrintJob(printerId, fileId, parameters) {
        const data = {
            printer_id: printerId,
            file_id: fileId,
            parameters: parameters
        };
        const response = await fetch(`${this.baseUrl}/print-jobs`, {
            method: 'POST',
            headers: this.headers,
            body: JSON.stringify(data)
        });
        return await response.json();
    }
}

// Usage
const api = new TurboSnailAPI('https://enterprise.turbosnail.com/api/v1', 'your-api-key');
api.getPrinters().then(printers => console.log(printers));
```

## SDKs

### Official SDKs
- **Python SDK**: `pip install turbosnail-enterprise`
- **JavaScript SDK**: `npm install turbosnail-enterprise`
- **Java SDK**: Available on Maven Central
- **C# SDK**: Available on NuGet

### SDK Installation

**Python SDK**
```bash
pip install turbosnail-enterprise
```

**Usage:**
```python
from turbosnail import TurboSnailEnterprise

client = TurboSnailEnterprise(api_key='your-api-key')
printers = client.get_printers()
```

## Versioning

The API follows semantic versioning: `MAJOR.MINOR.PATCH`

- **MAJOR**: Breaking changes
- **MINOR**: New features (backward compatible)
- **PATCH**: Bug fixes (backward compatible)

Current version: **v1.0.0**

## Changelog

### v1.0.0 (2023-12-01)
- Initial release
- Fleet management endpoints
- Print job management
- File upload and management
- Real-time monitoring
- WebSocket API
- Analytics and reporting

---

*Last Updated: December 2023*