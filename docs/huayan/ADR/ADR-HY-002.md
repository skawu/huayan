# ADR-HY-002: 复用通用渲染分发器，不新建渲染框架

- 状态：已采纳（2026-07-25）

## 背景

开发计划 G2 认为"QML 硬编码渲染"是缺口，需新建渲染框架。代码探查表明渲染分发**已是通用机制**：

- `apps/runtime/qml/components/RuntimeComponentHost.qml`：`componentMeta = catalog.componentMetadata(itemData.type)`，再 `Qt.createComponent("qrc:/" + componentMeta.runtimeEntry)` 动态加载；
- `apps/designer/qml/components/DesignerComponentHost.qml`：同样按 `runtimeEntry` 用 `Loader` 分发。

两者均不硬编码组件类型，完全由 `runtimeEntry` 这一 uri 驱动。

## 决策

- 复用现有通用渲染分发器，**不新建渲染框架**。
- G2 的真正阻断点是 `runtimeEntry` 这一 uri 的真源原为 C++ 硬编码；该问题由 ADR-HY-001（JSON 提供 `runtimeEntryUri`，加载时去除 `qrc:/` 前缀映射为 `runtimeEntry`）解决。
- 渲染层职责边界保持不变：渲染只读 `runtimeEntry`；组件定义（属性/动作/绑定）由 `ComponentMetadataRegistry` 提供。

## 后果

- 渲染层代码零改动即可支持 JSON 驱动的新组件。
- 流程中"新增组件类型需改 QML"仅指提供该类型的 QML 实现文件，不涉及分发逻辑。
