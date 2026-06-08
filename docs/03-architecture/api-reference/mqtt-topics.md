> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-06-06
> Pair: docs/03-architecture/api-reference/mqtt-topics_EN.md
> History: 2026-06-06 created for V0.8.1.0 documentation supplementation

# Huayan MQTT 主题参考

Huayan 使用 MQTT 作为实时数据传输的骨干协议。以下文档描述所有已知主题树、消息负载格式和 QoS 等级。

---

## 1. Tag 数据主题

### 主题模式

```
huayan/v1/tags/{area}/{device}/{tag}
```

- 用途: 发送实时 tag 数据（从数据采集层到订阅者）
- QoS: 2（确保数据不丢失）
- Retain: 否

### 负载格式

```json
{
  "value": 23.5,
  "quality": 0,
  "timestamp": "2026-06-01T12:00:00.000Z"
}
```

### 字段说明

| 字段 | 类型 | 说明 |
|------|------|------|
| value | double | 当前数值 |
| quality | int | 质量戳: 0=Good（正常）, 1=Bad（异常）, 2=Uncertain（不确定） |
| timestamp | string (ISO 8601) | 数据生成时间戳 |

### 示例

```
主题: huayan/v1/tags/gas/zone_a/methane
负载: {"value": 12.8, "quality": 0, "timestamp": "2026-06-01T12:00:00.000Z"}

主题: huayan/v1/tags/ventilation/main_fan/speed
负载: {"value": 1450.0, "quality": 0, "timestamp": "2026-06-01T12:00:00.000Z"}

主题: huayan/v1/tags/drainage/pump_a/flow
负载: {"value": 320.5, "quality": 1, "timestamp": "2026-06-01T11:59:30.000Z"}
```

### 常用 routing key 约定

| 字段 | 说明 |
|------|------|
| area | 区域标识，如 `gas`（气体区）、`ventilation`（通风区）、`drainage`（排水区） |
| device | 设备标识，如 `zone_a`、`main_fan`、`pump_a` |
| tag | 测点标识，如 `methane`、`speed`、`flow`、`pressure`、`temperature` |

---

## 2. 操作/命令主题

### 主题模式

```
huayan/v1/action/{area}/{device}/{tag}
```

- 用途: 发送控制命令（从 Runtime / 操作员到设备层）
- QoS: 2
- Retain: 否

### 负载格式

```json
{
  "value": 50.0,
  "action_type": "setpoint",
  "source": "operator",
  "timestamp": "2026-06-01T12:00:00.000Z"
}
```

### action_type 说明

| 类型 | 说明 |
|------|------|
| setpoint | 写入设定值 |
| toggle | 切换状态（0/1） |
| pulse | 发送脉冲 |
| ramp | 斜坡控制（到达目标值停止） |

---

## 3. 事件主题

### 主题模式

```
huayan/v1/events/{type}/{source}
```

- 用途: 发布系统事件、报警事件、设备事件
- QoS: 2（重要事件）或 1（通知类事件）
- Retain: 否

### 事件类型

| type | 说明 |
|------|------|
| alarm | 报警触发/确认/清除事件 |
| device | 设备连接/断开事件 |
| system | 系统级事件（服务启停等） |

### 示例

```
主题: huayan/v1/events/alarm/gas_monitoring
负载: {
  "event_id": "alarm-001",
  "type": "raised",
  "tag": "gas/zone_a/methane",
  "severity": "critical",
  "value": 98.5,
  "threshold": 90.0,
  "description": "甲烷浓度超标",
  "timestamp": "2026-06-01T12:00:00.000Z"
}
```

---

## 4. 服务发现主题

### 心跳发布

```
_sys/discovery/{service_name}
```

- 用途: 服务心跳，发布服务元数据
- QoS: 1
- Retain: 是（MQTT 自动清除过期消息）

### 负载格式

```json
{
  "service": "ai-service",
  "host": "192.168.1.10",
  "port": 5000,
  "status": "running",
  "version": "0.1.0",
  "uptime_seconds": 3600,
  "last_seen": "2026-06-01T12:00:00.000Z"
}
```

### 健康请求/响应

请求:
```
_sys/health/{service_name}/request
```

响应:
```
_sys/health/{service_name}
```

- 用途: 按需健康检查，订阅端发送请求，服务端返回响应
- QoS: 1
- Retain: 否

#### 请求负载

```json
{
  "request_id": "req-001",
  "timestamp": "2026-06-01T12:00:00.000Z"
}
```

#### 响应负载

```json
{
  "request_id": "req-001",
  "service": "project-mgmt",
  "status": "healthy",
  "checks": {
    "database": "connected",
    "memory": "ok"
  },
  "timestamp": "2026-06-01T12:00:00.000Z"
}
```

---

## 5. 主题摘要

| 主题模式 | 方向 | QoS | 用途 |
|----------|------|-----|------|
| `huayan/v1/tags/{area}/{device}/{tag}` | 设备 → Runtime | 2 | 实时 tag 数据 |
| `huayan/v1/action/{area}/{device}/{tag}` | Runtime → 设备 | 2 | 控制命令 |
| `huayan/v1/events/{type}/{source}` | 系统 → 订阅者 | 1-2 | 事件通知 |
| `_sys/discovery/{service}` | 服务 → 发现层 | 1 | 心跳/元数据 |
| `_sys/health/{service}/request` | 检查者 → 服务 | 1 | 健康检查请求 |
| `_sys/health/{service}` | 服务 → 检查者 | 1 | 健康检查响应 |

---

## 6. MQTT 连接信息

| 参数 | 默认值 |
|------|--------|
| Broker 地址 | tcp://localhost:1883 |
| 客户端 ID | huayan-{service_name}-{随机Suffix} |
| CleanSession | false（持久会话） |
| KeepAlive | 60 秒 |
| AutoReconnect | true（指数退避重连） |
