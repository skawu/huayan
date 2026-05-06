# Epic：V1.1.0.0 DataFlow 最小闭环

## 1. Epic 目标

建立 Huayan V1.1.0.0 的 DataFlow 最小闭环。

DataFlow 不是控件属性配置，而是工程模型中的数据流定义：

```text
DataSourceNode / Tag / sourcePath → Transform / Fallback → ComponentProperty
```

## 2. 产品价值

- 让 Designer 编辑的是数据流模型，而不是 QML 私有状态。
- 让 RuntimeDataBridge 成为统一数据消费入口。
- 为 ProtocolAdapter、AlarmState、TrendService 提供共同数据基础。

## 3. 范围

P0：

- Binding UI 以 DataFlow 方式呈现。
- 支持 source、target、fallback、enabled。
- 保存到 ProjectDocument / `.hy`。
- Runtime 加载后可驱动组件属性。

P1：

- sourcePath 校验。
- 数据质量状态展示。
- 基础 transform / scale。
- 错误定位到具体 DataFlow。

不做：

- 复杂表达式引擎。
- 脚本绑定。
- 多 tag 聚合计算。
- UI 直接连接协议。

## 4. 依赖

- ProjectDocument。
- RuntimeDataBridge。
- shared QML components。
- Component metadata。

## 5. Owner 建议

- PM Owner：定义 DataFlow 边界和验收。
- Trae Owner：实现 Binding UI 和运行闭环。
- DeepSeek Owner：模型审查和 PR 复核。

## 6. 验收标准

- 至少创建 1 条 DataFlow。
- 保存后 `.hy` 包含 source、target、fallback。
- Runtime 加载后目标组件属性被数据驱动。
- 缺 tag、缺 target、sourcePath 错误时有提示。
- CI success。
- 涉及 GUI 的 PR 需宿主机 Designer / Runtime 验收。
