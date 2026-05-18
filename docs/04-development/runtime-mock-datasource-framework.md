# Runtime 模拟数据源测试框架

> Status: canonical
> Maintainer: Project Owner
> Last updated: 2026-05-18
> 关联：#274、#245、#244、#271

## 概述

模拟数据源用于在无真实设备时验证 Runtime value + quality 链路。
基于 `MockTagService` 和模拟数据点配置，支持固定值、周期变化值和 quality 状态变化。

## 配置格式

`assets/data/simulated_points.json` 定义模拟数据点：

```json
{
  "name": "temperature",
  "dataType": "double",
  "value": 23.5,
  "simulation": "periodic",
  "description": "温度模拟值（周期变化）"
}
```

### 字段说明

| 字段 | 必需 | 说明 |
|------|------|------|
| name | ✅ | 标签名称，与 .hy 工程中的 sourceRef 对应 |
| dataType | ✅ | `double` / `int` / `string` / `bool` |
| value | | 初始值 |
| simulation | | 模拟模式：`fixed` 固定值 / `periodic` 周期变化（规划字段，当前作为参考） / `quality-change` 质量变化 |
| description | | 标签描述 |

## 与 RuntimeDataBridge 验证链路

当前可验证路径：

```text
MockTagService → updateTagValue / updateTagValueWithQuality
  → tagValueChanged signal
    → RuntimeDataBridge → snapshot / getTagInfo
```

quality 信号链路（`tagQualityReceived`）已在 #244 的 ModbusAdapter 中实现并通过 `emitTagValueWithQuality` 发出。
RuntimeDataBridge 的 `connectProtocolQuality()` 方法可在上层对接后消费该信号。当前测试通过 ctest 覆盖 quality 保存与读取。

### Quality 验证场景

| 场景 | 方法 | 预期 quality |
|------|------|-------------|
| 正常更新 | `updateTagValue(name, value)` | Good |
| 带质量更新 | `updateTagValueWithQuality(name, value, TagQuality::Bad)` | Bad |
| 直接质量变化 | `updateTagQuality(name, TagQuality::Stale)` | Stale |

## 测试命令

```bash
# 运行 quality 链路测试
ctest --test-dir build --output-on-failure -R "test_tagquality|test_statictagservice|test_runtimedatabridge"

# schema 校验
python tools/validation/validate_json.py --schema schemas/tag-service-config.schema.json --data assets/data/simulated_points.json || echo "schema validation optional for this config format"
```

## 当前能力说明

- `fixed` 模拟：MockTagService 按 tag 定义提供恒定值
- `periodic` 模拟：当前为规划占位字段，后续可通过框架扩展
- `quality-change` 模拟：通过 `updateTagValueWithQuality()` 手动触发 quality 变化，已在测试中覆盖
- quality 信号消费（`tagQualityReceived` → RuntimeDataBridge）：接口已在 #244/#245 实现，上层对接后可用
