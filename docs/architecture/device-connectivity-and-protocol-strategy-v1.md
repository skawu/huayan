# 华颜 V1 设备连接与协议策略

## 1. V1 范围边界
V1.0.0.0 不实现真实设备协议驱动。  
当前阶段重点是把运行态数据入口边界稳定下来。

## 2. 当前数据入口策略
1. `ProjectDocument.tags` 作为样例与工程的 tag 来源。
2. Runtime 启动后由 `ITagService` 承载 tag 生命周期。
3. `RuntimeDataBridge` 对外提供统一读写入口。
4. QML 仅通过 `runtimeDataBridge` 读写数据。

## 3. RuntimeDataBridge 当前能力
1. 支持 `string/number/bool/array/object` 类型 tag。
2. 支持 `readTagValue(name, sourcePath, fallback)` 路径读取。
3. 支持 `updateTagValue(name, value)` 回写。
4. 支持变更信号回调，驱动绑定更新。

## 4. V1 样例对齐策略
正式样例 `examples/projects/v1/huayan-v1-baseline.huayan.json` 中：
1. `bindingModels.sourceRef` 对齐 bridge 管理的 tags。
2. `bindingModels.sourcePath` 覆盖 `value` 与对象路径（如 `value.title`）。
3. `actionModels` 中 `writeTag` 走统一回写路径。

## 5. 未来协议层位置（后续版本）
1. 协议适配器放在 `ITagService` 的具体实现层。
2. `RuntimeDataBridge` 保持稳定对上接口，不把协议细节暴露给 QML。
3. QML 侧模型与页面配置保持不变，减少协议替换成本。
