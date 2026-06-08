> Status: canonical-draft
> History: 2026-06-06 created for V0.8.1.0 documentation supplementation
> Language: CN
> Pair: docs/03-architecture/deployment/production-deployment_EN.md

# 生产部署指南

本文档介绍华颜平台的生产环境部署最佳实践，涵盖 MQTT 集群、高可用、安全加固和监控方案。

## 1. 部署架构概览

华颜支持三种生产部署拓扑：

| 部署模式 | 适用场景 | 组件分离 | 水平扩展 |
|----------|----------|----------|----------|
| 分离模式 | 小型产线（单站） | Runtime + MQTT 分离 | 不支持 |
| Docker Compose | 中型产线（多站） | 服务容器化 | 半自动 |
| Kubernetes (k3s) | 大型产线（集群） | 完全微服务 | 自动 |

## 2. MQTT 生产配置

生产环境 MQTT 必须启用安全配置。

### 2.1 Mosquitto 安全配置

```ini
# /etc/mosquitto/mosquitto.conf
listener 8883
cafile /etc/mosquitto/certs/ca.crt
certfile /etc/mosquitto/certs/server.crt
keyfile /etc/mosquitto/certs/server.key
tls_version tlsv1.2

listener 1883 localhost
allow_anonymous false
password_file /etc/mosquitto/passwd
acl_file /etc/mosquitto/acl

# 会话持久化
persistence true
persistence_location /var/lib/mosquitto/
autosave_interval 300
```

### 2.2 创建用户和 ACL

```bash
# 创建 MQTT 用户
mosquitto_passwd -c /etc/mosquitto/passwd huayan_runtime
mosquitto_passwd /etc/mosquitto/passwd huayan_service
mosquitto_passwd /etc/mosquitto/passwd huayan_admin
```

```ini
# /etc/mosquitto/acl
# 华颜服务发现
topic read _sys/discovery/#

# 华颜健康检查
topic read _sys/health/#

# Runtime 读写数据
topic readwrite huayan/v1/tags/#

# 用户应用通知
topic readwrite huayan/v1/notifications/#

# 管理端全部权限
user huayan_admin
topic readwrite #

# 拒绝默认
topic readwrite $SYS/#
```

### 2.3 使用认证客户端连接

```cpp
// C++ Runtime MQTT 客户端示例
QMqttClient *client = new QMqttClient(this);
client->setHostname("mqtt.production.example.com");
client->setPort(8883);
client->setUsername("huayan_runtime");
client->setPassword("secure-password");
client->connectToHost();
```

## 3. PostgreSQL 生产配置

项目服务需要 PostgreSQL，生产环境应使用高可用配置。

```bash
# 生产部署建议
docker run -d \
  --name huayan-pg \
  --network huayan-prod \
  -e POSTGRES_USER=huayan \
  -e POSTGRES_PASSWORD=<strong-password> \
  -e POSTGRES_DB=huayan_projects \
  -v pgdata:/var/lib/postgresql/data \
  -p 5432:5432 \
  --restart=always \
  postgres:16-alpine
```

数据库备份：

```bash
pg_dump -h localhost -U huayan -d huayan_projects > huayan_backup_$(date +%Y%m%d).sql
```

## 4. 日志和监控

### 4.1 日志架构

```
服务 → 标准输出 → Docker 日志收集器 → 集中式日志系统
```

容器日志配置（Docker Compose）：

```yaml
logging:
  driver: "json-file"
  options:
    max-size: "10m"
    max-file: "3"
```

### 4.2 健康检查端点

每个微服务应提供：

| 端点 | 方法 | 预期响应 | 说明 |
|------|------|----------|------|
| `/health` | GET | `{"status": "ok"}` | 存活检查 |
| `/metrics` | GET | Prometheus 格式 | 性能指标 |

### 4.3 MQTT 健康探测

Runtime 和微服务通过 MQTT 发布心跳：

```
话题: _sys/health/{service_name}
载荷: {"status": "healthy", "uptime": 12345, "version": "0.8.1.0"}
频率: 每 30 秒
```

## 5. 安全加固清单

| 项目 | 要求 | 说明 |
|------|------|------|
| MQTT TLS | 必需 | 使用 TLS 1.2+ 加密流量 |
| MQTT 认证 | 必需 | 每服务独立凭据 |
| MQTT ACL | 必需 | 最小权限原则 |
| API 认证 | 推荐 | REST API 令牌认证 |
| 日志审计 | 推荐 | 记录关键操作 |
| 网络隔离 | 推荐 | 独立 Docker 网络 / VPC |
| 容器只读 | 推荐 | 文件系统只读（除数据卷） |
| 定期备份 | 必需 | PostgreSQL + MQTT 持久数据 |
| 漏洞扫描 | 推荐 | 定期容器镜像扫描 |

## 6. 水平扩展

### 6.1 MQTT 集群

```bash
# 每个节点配置
listener 1883
connection bridge-node-1
address node1.example.com:1883
topic # both 2
try_private false
```

### 6.2 服务副本

Docker Compose 中通过 `--scale` 扩展无状态服务：

```bash
docker compose up -d --scale huayan-realtime=3
```

Kubernetes 中通过 `replicas` 字段控制：

```yaml
apiVersion: apps/v1
kind: Deployment
spec:
  replicas: 3
```

## 7. 故障恢复

### 7.1 服务重启策略

```yaml
# Docker Compose
restart: unless-stopped

# 容器退出策略
restart_policy:
  condition: on-failure
  max_attempts: 3
```

### 7.2 MQTT 消息保证

- 发布端使用 QoS 1（至少一次）
- 订阅端使用 QoS 1
- MQTT 持久会话 + Clean Session=false

### 7.3 跨区域部署

MQTT 桥接：

```ini
# node-1
connection remote-node
address node2.example.com:1883
topic huayan/v1/tags/# both 2
try_private false
start_type automatic
```

## 8. 性能基准参考

| 部署模式 | 最大 tag 数 | 采集频率 | 单进程内存 |
|----------|------------|----------|-----------|
| 单进程 | 5,000 | 1s | ~200 MB |
| Docker Compose | 20,000 | 100ms | ~1 GB |
| k3s 集群 | 100,000+ | 10ms | 按副本 |

（基准数据来自 V0.8.1.0 内测，实际性能取决于硬件配置和项目复杂度。）

## 9. 部署前检查清单

- [ ] MQTT 代理 TLS 证书已配置
- [ ] MQTT 用户凭据已创建（最低权限）
- [ ] PostgreSQL 连接凭据已配置
- [ ] 数据持久化卷已挂载
- [ ] 日志收集配置完成
- [ ] 健康检查端点正常工作
- [ ] 网络防火墙规则已设置
- [ ] 容器重启策略已配置
- [ ] 备份策略已制定
- [ ] 部署验证脚本已执行
