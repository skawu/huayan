# V1.1 TrendService 架构（最小闭环）

> **文档状态**: 架构边界定义  
> **目标版本**: V1.1  
> **核心原则**: 定义最小趋势/历史数据闭环，不引入复杂时序数据库

---

## 1. 文档目的

本文档定义 V1.1 中 TrendService（趋势/历史数据服务）的最小架构边界，明确：

- 趋势服务的核心职责与数据流
- 数据采集与存储策略
- IHistoryService 接口契约
- V1.1 最小闭环范围

---

## 2. 架构位置

```
┌─────────────────────────────────────────────────────────────┐
│                    上层应用（UI 层）                          │
│  ┌──────────────┐  ┌──────────────┐  ┌──────────────────┐  │
│  │ TrendChart   │  │ TrendTable   │  │ TrendConfigPanel │  │
│  │ 趋势曲线控件  │  │ 趋势数据表格  │  │ 趋势配置面板     │  │
│  └──────┬───────┘  └──────┬───────┘  └────────┬─────────┘  │
│         │                 │                    │             │
│         ▼                 ▼                    ▼             │
│  ┌─────────────────────────────────────────────────────┐   │
│  │              IHistoryService 接口                    │   │
│  │  - 历史数据查询（时间范围）                            │   │
│  │  - 数据采样（原始/平均/最大/最小）                     │   │
│  │  - 趋势配置管理                                      │   │
│  └─────────────────────┬───────────────────────────────┘   │
│                        │                                    │
│                        ▼                                    │
│  ┌─────────────────────────────────────────────────────┐   │
│  │              TrendEngine（V1.1 新增）                 │   │
│  │  - 定时采集 tag 值                                    │   │
│  │  - 内存环形缓冲区存储                                  │   │
│  │  - 数据采样与聚合                                      │   │
│  │  - 数据导出（CSV）                                     │   │
│  └──────────┬──────────────────┬────────────────────────┘   │
│             │                  │                            │
│             ▼                  ▼                            │
│  ┌──────────────────┐  ┌──────────────────┐                │
│  │ ITagService      │  │ RingBuffer       │                │
│  │ tagValueChanged  │  │ 内存环形缓冲区    │                │
│  └──────────────────┘  └──────────────────┘                │
│                                                             │
│  ═════════════════════ V1.1 边界 ═══════════════════════    │
│                                                             │
│  不纳入 V1.1：                                               │
│  - 持久化存储（SQLite/时序数据库）                             │
│  - 历史数据归档/压缩                                         │
│  - 长时间范围查询（跨会话）                                    │
│  - 实时数据订阅（WebSocket）                                  │
└─────────────────────────────────────────────────────────────┘
```

---

## 3. 核心数据流

### 3.1 数据采集链路

```
ITagService                    TrendEngine                  RingBuffer
    │                              │                          │
    │  tagValueChanged(tag, value) │                          │
    │─────────────────────────────▶│                          │
    │                              │                          │
    │                              │  检查该 tag 是否被配置    │
    │                              │  为趋势采集点位          │
    │                              │  ┌──────────────────┐   │
    │                              │  │ TrendConfig{     │   │
    │                              │  │   tagName,       │   │
    │                              │  │   sampleInterval,│   │
    │                              │  │   maxSamples     │   │
    │                              │  │ }               │   │
    │                              │  └──────────────────┘   │
    │                              │                          │
    │                              │  判断是否到达采样间隔    │
    │                              │  ┌──────────────────┐   │
    │                              │  │ 上次采样时间 +    │   │
    │                              │  │ sampleInterval   │   │
    │                              │  │ ≤ 当前时间       │   │
    │                              │  │ → 采集样本        │   │
    │                              │  └──────────────────┘   │
    │                              │                          │
    │                              │  写入环形缓冲区          │
    │                              │─────────────────────────▶│
    │                              │  DataPoint{             │
    │                              │    timestamp,            │
    │                              │    tagName,              │
    │                              │    value                 │
    │                              │  }                       │
```

### 3.2 数据查询链路

```
UI 控件                        TrendEngine                  RingBuffer
    │                              │                          │
    │  queryHistory(tagName,       │                          │
    │    startTime, endTime)       │                          │
    │─────────────────────────────▶│                          │
    │                              │                          │
    │                              │  从环形缓冲区查询数据     │
    │                              │─────────────────────────▶│
    │                              │  DataPoint[]             │
    │                              │◄─────────────────────────│
    │                              │                          │
    │                              │  按需执行数据采样        │
    │                              │  ┌──────────────────┐   │
    │                              │  │ sampleMode:      │   │
    │                              │  │ raw / avg /      │   │
    │                              │  │ min / max        │   │
    │                              │  └──────────────────┘   │
    │                              │                          │
    │  DataPoint[]                 │                          │
    │◄─────────────────────────────│                          │
    │                              │                          │
    │  渲染趋势曲线/表格            │                          │
```

---

## 4. 数据模型

### 4.1 核心数据结构

```typescript
interface DataPoint {
  timestamp: string;           // ISO 8601 时间戳
  tagName: string;             // tag 名称
  value: number;               // 采样值
  quality?: "good" | "bad" | "uncertain";  // 数据质量
}

interface TrendConfig {
  id: string;                  // 配置唯一标识
  tagName: string;             // 采集的 tag 名称
  label: string;               // 显示标签
  sampleIntervalMs: number;    // 采样间隔（毫秒），默认 1000
  maxSamples: number;          // 最大样本数（环形缓冲区大小），默认 3600
  color?: string;              // 曲线颜色
  enabled: boolean;            // 是否启用
  unit?: string;               // 单位
  scale?: {                    // 显示缩放
    min?: number;
    max?: number;
  };
}
```

### 4.2 环形缓冲区设计

```
┌─────────────────────────────────────────────────────────┐
│                    RingBuffer<T>                         │
│                                                          │
│  固定大小数组，覆盖旧数据：                                 │
│                                                          │
│  写入方向 →                                              │
│  ┌────┬────┬────┬────┬────┬────┬────┬────┬────┬────┐   │
│  │ D1 │ D2 │ D3 │ D4 │ D5 │ D6 │ D7 │ D8 │ D9 │ D10│   │
│  └────┴────┴────┴────┴────┴────┴────┴────┴────┴────┘   │
│   ↑                       ↑                              │
│   head                  tail                             │
│                                                          │
│  新数据写入 tail 位置，tail 前进                          │
│  当 tail 追上 head 时，head 前进（覆盖最旧数据）           │
│                                                          │
│  查询时返回 [startTime, endTime] 范围内的数据              │
└─────────────────────────────────────────────────────────┘
```

---

## 5. 接口契约

### 5.1 IHistoryService（V1.1 扩展）

```cpp
class IHistoryService : public QObject {
  Q_OBJECT
public:
  // 历史数据查询
  virtual QList<DataPoint> queryHistory(
      const QString &tagName,
      const QDateTime &startTime,
      const QDateTime &endTime,
      SampleMode mode = SampleMode::Raw) = 0;

  // 批量查询多个 tag
  virtual QMap<QString, QList<DataPoint>> queryMultiHistory(
      const QStringList &tagNames,
      const QDateTime &startTime,
      const QDateTime &endTime,
      SampleMode mode = SampleMode::Raw) = 0;

  // 趋势配置管理
  virtual void addTrendConfig(const TrendConfig &config) = 0;
  virtual void removeTrendConfig(const QString &configId) = 0;
  virtual QList<TrendConfig> trendConfigs() const = 0;

  // 数据导出
  virtual bool exportToCsv(const QString &filePath,
                           const QStringList &tagNames,
                           const QDateTime &startTime,
                           const QDateTime &endTime) = 0;

  // 数据操作
  virtual void clearHistory(const QString &tagName) = 0;
  virtual void clearAll() = 0;

signals:
  void newDataPoint(const DataPoint &point);           // 新数据点
  void historyCleared(const QString &tagName);         // 数据已清除
  void trendConfigChanged();                           // 趋势配置变化
};

enum class SampleMode {
  Raw,       // 原始数据
  Average,   // 平均值
  Min,       // 最小值
  Max,       // 最大值
  Last,      // 最后一个值
};
```

### 5.2 TrendEngine 核心逻辑

```cpp
class TrendEngine : public QObject {
  Q_OBJECT
public:
  TrendEngine(ITagService *tagService, QObject *parent = nullptr);

  // 配置管理
  void loadConfigs(const QList<TrendConfig> &configs);
  void addConfig(const TrendConfig &config);
  void removeConfig(const QString &configId);

  // 数据查询
  QList<DataPoint> query(const QString &tagName,
                         const QDateTime &start,
                         const QDateTime &end,
                         SampleMode mode);

  // 数据导出
  bool exportCsv(const QString &filePath,
                 const QStringList &tagNames,
                 const QDateTime &start,
                 const QDateTime &end);

private slots:
  void onTagValueChanged(const QString &tagName, const QVariant &value);

private:
  QMap<QString, RingBuffer<DataPoint>> m_buffers;  // 每个 tag 一个环形缓冲区
  QMap<QString, TrendConfig> m_configs;             // 趋势配置
  QMap<QString, QDateTime> m_lastSampleTime;        // 上次采样时间
};
```

---

## 6. 采样策略

### 6.1 时间驱动采样

```
策略：基于固定时间间隔采集数据

配置：sampleIntervalMs = 1000（每秒采集一次）

执行逻辑：
  onTagValueChanged(tagName, value):
    1. 检查 tagName 是否在 trendConfigs 中
    2. 若不在，跳过
    3. 若在，检查当前时间 - lastSampleTime >= sampleIntervalMs
    4. 若满足，采集数据点，更新 lastSampleTime
    5. 若不满足，跳过（不采集）
```

### 6.2 数据采样模式

```
原始模式（Raw）：
  返回查询时间范围内的所有数据点

平均模式（Average）：
  将时间范围按指定间隔分组，每组计算平均值
  适用于长时间范围的数据概览

最小/最大模式（Min/Max）：
  将时间范围按指定间隔分组，每组取最小/最大值
  适用于极值监控

最后值模式（Last）：
  将时间范围按指定间隔分组，每组取最后一个值
  适用于变化不频繁的数据
```

---

## 7. 趋势配置在工程模型中的位置

### 7.1 ProjectModel 扩展

```typescript
interface ProjectModel {
  // ... 现有字段

  // V1.1 新增：趋势配置
  trendConfigs?: TrendConfig[];
}
```

### 7.2 存储位置

```json
{
  "documentVersion": "1.1",
  "project": {
    "projectId": "...",
    "name": "...",
    "tags": [...],
    "pages": [...],
    "alarmRules": [...],
    "trendConfigs": [
      {
        "id": "trend-001",
        "tagName": "boiler_temperature",
        "label": "锅炉温度",
        "sampleIntervalMs": 1000,
        "maxSamples": 3600,
        "color": "#FF0000",
        "enabled": true,
        "unit": "°C",
        "scale": {
          "min": 0,
          "max": 200
        }
      },
      {
        "id": "trend-002",
        "tagName": "tank_pressure",
        "label": "罐体压力",
        "sampleIntervalMs": 2000,
        "maxSamples": 1800,
        "color": "#00FF00",
        "enabled": true,
        "unit": "bar",
        "scale": {
          "min": 0,
          "max": 20
        }
      }
    ]
  }
}
```

---

## 8. V1.1 最小闭环范围

### 8.1 纳入范围

| 能力 | 说明 | 优先级 |
|------|------|--------|
| IHistoryService 接口扩展 | 增加趋势配置管理、数据查询接口 | P0 |
| TrendEngine 实现 | 定时采集、环形缓冲区管理 | P0 |
| RingBuffer 内存存储 | 固定大小环形缓冲区 | P0 |
| 趋势配置加载 | 从 ProjectModel.trendConfigs 加载 | P0 |
| 时间驱动采样 | 基于间隔的定时采集 | P0 |
| 数据查询（时间范围） | 按 startTime/endTime 查询 | P0 |
| 数据采样模式 | Raw / Average / Min / Max / Last | P1 |
| CSV 导出 | 将历史数据导出为 CSV 文件 | P1 |
| TrendChart UI 控件 | 趋势曲线显示 | P1 |

### 8.2 明确不纳入 V1.1

| 能力 | 原因 | 规划版本 |
|------|------|----------|
| 持久化存储（SQLite/文件） | 需要数据库集成 | V1.2+ |
| 时序数据库集成（InfluxDB） | 需要外部依赖 | V2.0+ |
| 长时间范围查询（跨会话） | 需要持久化 | V1.2+ |
| 数据归档/压缩 | 需要存储管理 | V1.2+ |
| 实时数据订阅（WebSocket） | 需要网络层 | V2.0+ |
| 多 Y 轴/多曲线叠加 | 属于 UI 增强 | V1.2+ |
| 数据标注/事件标记 | 需要事件系统 | V1.2+ |
| 趋势报表生成 | 需要报表引擎 | V2.0+ |

---

## 9. 与现有 IHistoryService 的关系

### 9.1 当前状态（V1.0）

```cpp
// V1.0 仅接口占位
class IHistoryService : public QObject {
  Q_OBJECT
  // 无任何方法定义
};
```

### 9.2 V1.1 扩展

```cpp
// V1.1 扩展为完整接口
class IHistoryService : public QObject {
  Q_OBJECT
public:
  virtual QList<DataPoint> queryHistory(
      const QString &tagName,
      const QDateTime &startTime,
      const QDateTime &endTime,
      SampleMode mode = SampleMode::Raw) = 0;

  virtual QMap<QString, QList<DataPoint>> queryMultiHistory(
      const QStringList &tagNames,
      const QDateTime &startTime,
      const QDateTime &endTime,
      SampleMode mode = SampleMode::Raw) = 0;

  virtual void addTrendConfig(const TrendConfig &config) = 0;
  virtual void removeTrendConfig(const QString &configId) = 0;
  virtual QList<TrendConfig> trendConfigs() const = 0;

  virtual bool exportToCsv(const QString &filePath,
                           const QStringList &tagNames,
                           const QDateTime &startTime,
                           const QDateTime &endTime) = 0;

  virtual void clearHistory(const QString &tagName) = 0;
  virtual void clearAll() = 0;

signals:
  void newDataPoint(const DataPoint &point);
  void historyCleared(const QString &tagName);
  void trendConfigChanged();
};
```

---

## 10. 执行示例

### 场景：锅炉温度趋势监控

```
1. 工程配置趋势：
   {
     "id": "trend-boiler-001",
     "tagName": "boiler_temperature",
     "label": "锅炉温度",
     "sampleIntervalMs": 1000,
     "maxSamples": 3600,
     "color": "#FF0000",
     "enabled": true,
     "unit": "°C"
   }

2. Runtime 启动：
   - 加载 ProjectModel.trendConfigs[]
   - TrendEngine 注册趋势配置
   - 开始监听 boiler_temperature 变化

3. 数据采集（运行 10 秒）：
   时间    tag                    值
   T+1s   boiler_temperature     120.0
   T+2s   boiler_temperature     121.5
   T+3s   boiler_temperature     122.3
   T+4s   boiler_temperature     123.8
   T+5s   boiler_temperature     125.0
   T+6s   boiler_temperature     126.2
   T+7s   boiler_temperature     127.1
   T+8s   boiler_temperature     128.5
   T+9s   boiler_temperature     129.0
   T+10s  boiler_temperature     130.2

4. 用户查询趋势（T+3s ~ T+8s）：
   queryHistory("boiler_temperature", T+3s, T+8s, Raw)
   → 返回 6 个数据点

5. 用户查询平均值（T+0s ~ T+10s，按 5s 分组）：
   queryHistory("boiler_temperature", T+0s, T+10s, Average)
   → 分组 1 (T+0s~T+5s): avg = (120.0+121.5+122.3+123.8+125.0)/5 = 122.52
   → 分组 2 (T+5s~T+10s): avg = (126.2+127.1+128.5+129.0+130.2)/5 = 128.20

6. 用户导出 CSV：
   exportToCsv("boiler_trend.csv", ["boiler_temperature"], T+0s, T+10s)
   → 生成 CSV 文件：
     timestamp,tagName,value
     2026-05-05T09:30:01,boiler_temperature,120.0
     2026-05-05T09:30:02,boiler_temperature,121.5
     ...
```

---

## 11. 与 AlarmService 的关系

```
AlarmService 和 TrendService 都依赖 ITagService，但职责不同：

ITagService
    │
    ├──▶ AlarmService
    │     监听 tag 值变化 → 阈值比较 → 告警触发
    │     关注：瞬时值是否超限
    │
    └──▶ TrendService
          监听 tag 值变化 → 定时采样 → 历史存储
          关注：值的变化趋势和历史模式

两者可以协同工作：
- AlarmService 触发告警时，TrendService 提供告警前后的历史数据
- TrendService 的趋势数据可用于告警阈值分析和预测
```

---

## 12. 相关文档

- [Core Services](../core-services.md) — 核心服务层（IHistoryService 占位）
- [Project Model V1](../project-model-v1.md) — 工程模型定义
- [Tag Service Backends](../tag-service-backends.md) — Tag 服务后端
- [System Architecture V1](../system-architecture-v1.md) — 系统架构
- [V1.1 AlarmService 架构](./alarm-service-architecture.md) — 告警服务架构
