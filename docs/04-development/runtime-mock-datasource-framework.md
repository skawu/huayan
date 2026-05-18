# Runtime 模拟数据源测试框架

> Status: canonical
> Maintainer: Project Owner
> Last updated: 2026-05-18
> 关联：#274、#245、#244、#271

## 概述

模拟数据源用于在无真实设备时验证 Runtime value + quality 链路。
基于 `MockTagService`（`shared/core/services/mocktagservice.h`），支持固定值、周期变化值和 quality 状态变化。

## 配置格式

模拟数据源使用 JSON 格式定义标签列表：

```json
[
  {
    "name": "temperature",
    "dataType": "double",
    "value": 23.5,
    "description": "温度模拟值"
  },
  {
    "name": "motor_status",
    "dataType": "string",
    "value": "运行",
    "description": "电机状态"
  }
]
```

### 字段说明

| 字段 | 类型 | 必需 | 说明 |
|------|------|------|------|
| name | string | ✅ | 标签名称 |
| dataType | string | ✅ | `double` / `int` / `string` / `bool` / `array` / `object` |
| value | any | | 初始值（按 dataType 默认） |
| description | string | | 标签描述 |

## Quality 验证场景

| 场景 | 方法 | 预期 quality |
|------|------|-------------|
| 正常更新 | `updateTagValue(name, value)` | Good |
| 带质量更新 | `updateTagValueWithQuality(name, value, TagQuality::Bad)` | Bad |
| 直接质量变化 | `updateTagQuality(name, TagQuality::Stale)` | Stale |
| 断线模拟 | `updateTagQuality(name, TagQuality::Bad)` + 停止更新 | Bad |

## 测试命令

```bash
# 启动 Runtime 并加载示例工程
build/bin/SCADARuntime --project examples/runtime-minimal/minimal-demo.hy

# 运行单元测试（覆盖 quality 链路）
ctest --test-dir build --output-on-failure -R "test_tagquality|test_statictagservice|test_runtimedatabridge"
```

## 与 RuntimeDataBridge 验证链路

```text
MockTagService
  → updateTagValue (value) / updateTagValueWithQuality (value + quality)
    → tagValueChanged / tagQualityChanged signal
      → RuntimeDataBridge (handleTagQualityReceived)
        → snapshots / getTagInfo 可读 quality
```

## 样例配置

`assets/data/simulated_points.json` 包含当前使用的模拟数据点。
