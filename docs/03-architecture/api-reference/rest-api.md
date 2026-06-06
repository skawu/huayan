> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-06-06
> Pair: docs/03-architecture/api-reference/rest-api_EN.md
> History: 2026-06-06 created for V0.8.1.0 documentation supplementation

# Huayan REST API 参考

Huayan 平台由多个微服务组成，每个服务暴露独立的 REST API。以下按服务逐一说明所有已知端点。

---

## 1. 项目管理服务 (port 8081)

微框架: C++ (Qt Core + custom routing)

### 项目 CRUD

```
GET    /api/v1/projects                — 获取所有项目列表
GET    /api/v1/projects/{id}           — 获取项目详情
POST   /api/v1/projects                — 创建新项目
PUT    /api/v1/projects/{id}           — 更新项目
DELETE /api/v1/projects/{id}           — 删除项目
```

#### POST /api/v1/projects 请求体

```json
{
  "name": "my-project",
  "description": "A sample SCADA project",
  "version": "0.1.0"
}
```

#### 响应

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

### 版本管理

```
GET    /api/v1/projects/{id}/versions          — 获取项目所有版本
POST   /api/v1/projects/{id}/versions          — 创建新版本
GET    /api/v1/projects/{id}/versions/{ver}    — 获取版本详情
```

### 健康检查

```
GET    /api/v1/health                          — 返回 {"status": "ok"}
```

---

## 2. 用户服务 (port 8082)

微框架: Go (net/http + gorilla/mux)

### 认证

```
POST   /api/v1/auth/login          — 用户登录
POST   /api/v1/auth/register       — 用户注册
POST   /api/v1/auth/logout         — 用户登出
```

### 用户管理

```
GET    /api/v1/users               — 获取用户列表（需 admin）
GET    /api/v1/users/{id}          — 获取用户详情
PUT    /api/v1/users/{id}          — 更新用户信息
DELETE /api/v1/users/{id}          — 删除用户（需 admin）
```

### 角色权限

```
GET    /api/v1/roles               — 获取角色列表
POST   /api/v1/roles               — 创建角色（需 admin）
PUT    /api/v1/roles/{id}          — 更新角色
```

### 健康检查

```
GET    /api/v1/health              — 返回 {"status": "ok", "service": "user-service"}
```

---

## 3. AI 服务 (port 5000)

微框架: Python (Flask)

### 健康检查

```
GET    /health                     — 返回 {"status": "healthy"}
```

### 预测

```
POST   /api/v1/predict             — 提交预测请求
```

#### 请求体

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

#### 响应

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

## 4. 历史数据服务 (port 5001 / 8086)

微框架: Python (Flask)

### 历史数据查询

```
POST   /api/history/query          — 查询历史 tag 数据
GET    /api/history/tags           — 获取有历史记录的 tag 列表
```

#### POST /api/history/query 请求体

```json
{
  "tag_id": "gas/zone_a/methane",
  "start_time": "2026-06-01T00:00:00Z",
  "end_time": "2026-06-01T06:00:00Z",
  "aggregation": "avg",
  "interval": "5m"
}
```

#### 响应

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

### 趋势数据

```
POST   /api/v1/history/trend       — 获取趋势（多 tag 查询）
```

#### 请求体

```json
{
  "tag_ids": ["gas/zone_a/methane", "gas/zone_a/co2"],
  "start_time": "2026-06-01T00:00:00Z",
  "end_time": "2026-06-01T01:00:00Z"
}
```

#### 响应

```json
{
  "series": [
    {"tag_id": "gas/zone_a/methane", "points": [...]},
    {"tag_id": "gas/zone_a/co2", "points": [...]}
  ]
}
```

### 健康检查

```
GET    /api/history/health         — 返回 {"status": "ok"}
```

---

## 5. 模型市场服务 (port 5002)

微框架: Python (Flask)

### 模型管理

```
GET    /api/models                 — 获取所有可用模型
POST   /api/models                 — 注册新模型
GET    /api/models/{id}            — 获取模型详情
PUT    /api/models/{id}            — 更新模型信息
DELETE /api/models/{id}            — 删除模型
```

#### POST /api/models 请求体

```json
{
  "name": "anomaly-detection-v1",
  "description": "Anomaly detection for gas sensors",
  "version": "1.0.0",
  "type": "anomaly_detection",
  "endpoint": "http://ai-service:5000/api/v1/predict"
}
```

#### 响应

```json
{
  "id": "model-001",
  "name": "anomaly-detection-v1",
  "version": "1.0.0",
  "status": "active",
  "createdAt": "2026-06-01T00:00:00Z"
}
```

### 健康检查

```
GET    /api/health                 — 返回 {"status": "healthy"}
```

---

## 6. MES 集成服务 (port 5003)

微框架: Python (Flask)

### 工单管理

```
GET    /api/v1/work-orders               — 获取工单列表
POST   /api/v1/work-orders               — 创建工单
GET    /api/v1/work-orders/{id}          — 获取工单详情
PUT    /api/v1/work-orders/{id}/status   — 更新工单状态
```

#### POST /api/v1/work-orders 请求体

```json
{
  "order_id": "WO-2026-001",
  "product": "widget-a",
  "quantity": 100,
  "due_date": "2026-06-15T00:00:00Z",
  "priority": "high"
}
```

### 设备诊断

```
POST   /api/v1/diagnostics/check         — 提交设备诊断请求
```

### 健康检查

```
GET    /api/v1/health                     — 返回 {"status": "ok"}
```

---

## 通用错误响应

所有服务使用统一的错误格式：

```json
{
  "code": "NOT_FOUND",
  "message": "Project with id 'proj-999' not found",
  "timestamp": "2026-06-01T00:00:00Z"
}
```

| HTTP 状态码 | 含义 |
|-------------|------|
| 200 | 成功 |
| 201 | 创建成功 |
| 400 | 请求参数错误 |
| 404 | 资源不存在 |
| 409 | 资源冲突（如重名） |
| 500 | 服务器内部错误 |
