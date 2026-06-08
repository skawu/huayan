> Status: canonical-draft
> Language: EN
> Maintainer: Project Owner
> Last updated: 2026-06-06
> Pair: docs/03-architecture/api-reference/rest-api.md
> History: 2026-06-06 created for V0.8.1.0 documentation supplementation

# Huayan REST API Reference

Huayan consists of multiple microservices, each exposing its own REST API. All known endpoints are documented below per service.

---

## 1. Project Management Service (port 8081)

Framework: C++ (Qt Core + custom routing)

### Project CRUD

```
GET    /api/v1/projects                — List all projects
GET    /api/v1/projects/{id}           — Get project details
POST   /api/v1/projects                — Create a new project
PUT    /api/v1/projects/{id}           — Update a project
DELETE /api/v1/projects/{id}           — Delete a project
```

#### POST /api/v1/projects Request Body

```json
{
  "name": "my-project",
  "description": "A sample SCADA project",
  "version": "0.1.0"
}
```

#### Response

```json
{
  "id": "proj-001",
  "name": "my-project",
  "description": "A sample SCADA project",
  "version": "0.1.0",
  "createdAt": "2026-06-01T00:00:00Z",
  "updatedAt": "2026-06-01T00:00:00Z"
}
```

### Version Management

```
GET    /api/v1/projects/{id}/versions          — List all versions
POST   /api/v1/projects/{id}/versions          — Create a new version
GET    /api/v1/projects/{id}/versions/{ver}    — Get version details
```

### Health Check

```
GET    /api/v1/health                          — Returns {"status": "ok"}
```

---

## 2. User Service (port 8082)

Framework: Go (net/http + gorilla/mux)

### Authentication

```
POST   /api/v1/auth/login          — User login
POST   /api/v1/auth/register       — User registration
POST   /api/v1/auth/logout         — User logout
```

### User Management

```
GET    /api/v1/users               — List users (admin required)
GET    /api/v1/users/{id}          — Get user details
PUT    /api/v1/users/{id}          — Update user info
DELETE /api/v1/users/{id}          — Delete user (admin required)
```

### Roles and Permissions

```
GET    /api/v1/roles               — List roles
POST   /api/v1/roles               — Create role (admin required)
PUT    /api/v1/roles/{id}          — Update role
```

### Health Check

```
GET    /api/v1/health              — Returns {"status": "ok", "service": "user-service"}
```

---

## 3. AI Service (port 5000)

Framework: Python (Flask)

### Health Check

```
GET    /health                     — Returns {"status": "healthy"}
```

### Prediction

```
POST   /api/v1/predict             — Submit a prediction request
```

#### Request Body

```json
{
  "model_id": "anomaly-detection-v1",
  "input": {
    "tag_id": "gas/zone_a/methane",
    "values": [12.3, 12.8, 13.1, 13.5],
    "timestamps": ["2026-06-01T00:00:00Z", "2026-06-01T00:01:00Z", "2026-06-01T00:02:00Z", "2026-06-01T00:03:00Z"]
  }
}
```

#### Response

```json
{
  "prediction_id": "pred-abc123",
  "result": {
    "anomaly_score": 0.87,
    "threshold": 0.75,
    "is_anomaly": true,
    "predicted_value": 14.2
  }
}
```

---

## 4. History Data Service (port 5001 / 8086)

Framework: Python (Flask)

### History Data Query

```
POST   /api/history/query          — Query historical tag data
GET    /api/history/tags           — List tags with history records
```

#### POST /api/history/query Request Body

```json
{
  "tag_id": "gas/zone_a/methane",
  "start_time": "2026-06-01T00:00:00Z",
  "end_time": "2026-06-01T06:00:00Z",
  "aggregation": "avg",
  "interval": "5m"
}
```

#### Response

```json
{
  "tag_id": "gas/zone_a/methane",
  "points": [
    {"timestamp": "2026-06-01T00:05:00Z", "value": 12.5, "quality": 0},
    {"timestamp": "2026-06-01T00:10:00Z", "value": 13.1, "quality": 0}
  ],
  "count": 72
}
```

### Trend Data

```
POST   /api/v1/history/trend       — Get trend data (multi-tag query)
```

#### Request Body

```json
{
  "tag_ids": ["gas/zone_a/methane", "gas/zone_a/co2"],
  "start_time": "2026-06-01T00:00:00Z",
  "end_time": "2026-06-01T01:00:00Z"
}
```

#### Response

```json
{
  "series": [
    {"tag_id": "gas/zone_a/methane", "points": [...]},
    {"tag_id": "gas/zone_a/co2", "points": [...]}
  ]
}
```

### Health Check

```
GET    /api/history/health         — Returns {"status": "ok"}
```

---

## 5. Model Marketplace Service (port 5002)

Framework: Python (Flask)

### Model Management

```
GET    /api/models                 — List all models
POST   /api/models                 — Register a new model
GET    /api/models/{id}            — Get model details
PUT    /api/models/{id}            — Update model info
DELETE /api/models/{id}            — Delete a model
```

#### POST /api/models Request Body

```json
{
  "name": "anomaly-detection-v1",
  "description": "Anomaly detection for gas sensors",
  "version": "1.0.0",
  "type": "anomaly_detection",
  "endpoint": "http://ai-service:5000/api/v1/predict"
}
```

#### Response

```json
{
  "id": "model-001",
  "name": "anomaly-detection-v1",
  "version": "1.0.0",
  "status": "active",
  "createdAt": "2026-06-01T00:00:00Z"
}
```

### Health Check

```
GET    /api/health                 — Returns {"status": "healthy"}
```

---

## 6. MES Integration Service (port 5003)

Framework: Python (Flask)

### Work Orders

```
GET    /api/v1/work-orders               — List work orders
POST   /api/v1/work-orders               — Create a work order
GET    /api/v1/work-orders/{id}          — Get work order details
PUT    /api/v1/work-orders/{id}/status   — Update work order status
```

#### POST /api/v1/work-orders Request Body

```json
{
  "order_id": "WO-2026-001",
  "product": "widget-a",
  "quantity": 100,
  "due_date": "2026-06-15T00:00:00Z",
  "priority": "high"
}
```

### Device Diagnostics

```
POST   /api/v1/diagnostics/check         — Submit a device diagnostics request
```

### Health Check

```
GET    /api/v1/health                     — Returns {"status": "ok"}
```

---

## Common Error Response

All services use a uniform error format:

```json
{
  "code": "NOT_FOUND",
  "message": "Project with id 'proj-999' not found",
  "timestamp": "2026-06-01T00:00:00Z"
}
```

| HTTP Status | Meaning |
|-------------|---------|
| 200 | Success |
| 201 | Created |
| 400 | Bad request |
| 404 | Not found |
| 409 | Conflict (e.g. duplicate name) |
| 500 | Internal server error |
