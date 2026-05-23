# Huayan Project Brain：设计语言

## 1. 设计定位

Huayan 的设计语言是：

**Qt 风格的现代工业 HMI/SCADA 设计系统。**

关键词：

- 工业感。
- 深色优先。
- 信息密度可控。
- 状态清晰。
- 数据流可解释。
- 事件链可追踪。
- 告警状态机可理解。
- 适配触控和大屏。

## 2. Industrial Design System

Huayan 需要沉淀自己的 Industrial Design System，而不是零散 QML 页面。

核心组件类别：

- Layout：工业页面布局、卡片容器、面板。
- Status：状态灯、状态徽标、质量标识。
- Data：数值卡、仪表、液位、趋势。
- Control：按钮、动作入口、确认对话框。
- Alarm：告警状态节点、告警条目、告警计数。
- Flow：DataFlow 节点、EventFlow 节点、连线、状态机画布。
- Diagnostic：日志、错误面板、模型校验结果。

## 3. Qt / QML 设计原则

- 坚持 Qt 6.8.3 + QML。
- 组件优先复用 shared QML。
- Designer 与 Runtime 应共用基础视觉语言。
- 不用 Web UI 替代 QML。
- 不以截图模拟真实组件。
- 不提交字体文件。
- 不依赖不可追踪的设计源文件作为唯一验收依据。

## 4. 模型驱动交互语言

### DataFlow

Binding UI 必须表现为数据流，而不是字段表单。

视觉语言：

```text
SOURCE → TRANSFORM / FALLBACK → TARGET
```

必须展示：

- 数据源节点。
- 目标属性节点。
- 连接关系。
- 数据质量状态。
- fallback 行为。

### EventFlow

Action UI 必须表现为事件链，而不是按钮配置。

视觉语言：

```text
TRIGGER → COMMAND → DISPATCHER → RESULT
```

必须展示：

- 触发事件。
- 命令模型。
- payload。
- confirmRequired。
- 执行结果或日志反馈。

### AlarmState

Alarm 必须表现为状态机，而不是告警列表。

视觉语言：

```text
normal → active → acknowledged → cleared
```

必须展示：

- 状态节点。
- 状态迁移。
- 规则条件。
- 当前状态。
- 错误或不可达状态提示。

### RuntimeGraph

RuntimeGraph 应表现为工程加载后的运行模型。

视觉语言：

```text
ProjectDocument → RuntimeGraph → DataFlow / EventFlow / Services → QML View
```

## 5. 视觉风格基线

推荐：

- 深色背景。
- 低饱和工业蓝/青色作为主强调。
- 状态色清晰：normal、warning、alarm、offline、disabled。
- 使用卡片、节点、连线、状态 badge。
- 避免过度装饰。
- 避免纯文字堆砌。

## 6. 正式工业视觉资产入库规则

Huayan 不再笼统禁止图片资源。正式工业视觉资产是 Industrial Design System、Industrial Runtime、Scene Runtime 和 Industrial Credibility 的组成部分。

允许入库：SVG 图标、工业状态图、HUD 叠加元素、告警状态视觉、高保真组件图、煤矿综采场景视觉元素、Runtime 状态表达资产、必要 PNG 正式 UI 资源。

禁止入库：宿主机环境截图、个人敏感信息、桌面 / 任务栏 / 浏览器标签、本机路径 / 用户名、无关图片、临时测试截图、风格混乱且无明确用途的生成图片。

正式资产建议目录：

- `assets/ui/industrial/`
- `assets/ui/icons/`
- `assets/ui/status/`
- `assets/ui/hud/`
- `assets/ui/device/`

格式规则：优先 SVG；PNG 仅用于特殊纹理、背景、HUD 特效或不适合矢量化内容。

任何视觉资产 PR 必须说明：资产用途、资产目录、是否含敏感信息：否、是否含宿主机环境：否、QML 接入建议。

## 7. 评审标准

设计文档或 UI PR 必须回答：

1. 用户看到的模型是什么。
2. 用户如何编辑模型。
3. 模型如何保存到 `.hy`。
4. Runtime 如何消费模型。
5. 错误状态如何显示。
6. 是否符合 Qt/QML 技术路线。
7. 是否能被 Trae 直接实现。
8. 若包含视觉资产，是否满足正式资产入库规则。
