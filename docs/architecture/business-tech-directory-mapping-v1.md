# 业务-技术-目录映射 V1

## 1. 目的

这份文档用于把三层信息对齐：

1. 业务架构中的核心业务域与用户角色
2. 技术架构中的系统分层与依赖边界
3. 仓库里的正式路径、兼容路径与待退役路径

目标不是做概念说明，而是给后续目录迁移、模块落位和版本冲刺提供直接依据。

## 2. 业务域到技术层的映射

### 2.1 工程配置域

| 业务对象 | 技术层 | 当前主路径 |
| --- | --- | --- |
| 工程创建/保存/加载 | Designer + ProjectDocument | `designer/src/`、`src/DesignerShell.qml`、`shared/core/project/` |
| 页面编辑与画布操作 | Designer QML Shell / Components | `designer/qml/app/`、`designer/qml/components/` |
| 组件插入 | Metadata Registry + Designer | `shared/core/metadata/`、`designer/qml/components/` |
| 绑定配置 | BindingModel | `shared/core/project/bindingmodel.*`、`src/DesignerShell.qml` |
| 动作配置 | ActionModel | `shared/core/project/actionmodel.*`、`src/DesignerShell.qml` |

### 2.2 运行监控域

| 业务对象 | 技术层 | 当前主路径 |
| --- | --- | --- |
| 工程加载 | Runtime + ProjectDocument | `runtime/src/`、`runtime/RuntimeProjectScene.qml` |
| 运行时组件渲染 | Runtime QML Components + Templates | `runtime/qml/components/`、`runtime/templates/` |
| 绑定执行 | Runtime binding 执行链 | `runtime/RuntimeProjectScene.qml` |
| 动作执行 | Runtime action 执行链 | `runtime/RuntimeProjectScene.qml` |
| 页面切换与项目入口 | Runtime App Root | `runtime/qml/app/RuntimeApp.qml` |

### 2.3 组件与页面域

| 业务对象 | 技术层 | 当前主路径 |
| --- | --- | --- |
| 基础产品组件 | 基础组件层 | `runtime/qml/components/base/` |
| P0 总览页组件 | Overview 组件层 | `runtime/qml/components/overview/` |
| P0 视频页组件 | Video 组件层 | `runtime/qml/components/video/` |
| 旧工业组件 | Legacy 兼容层 | `runtime/qml/components/legacy/`、`runtime/components/` |
| 设计令牌 | Runtime / Shared Tokens | `runtime/qml/theme/`、`shared/designtokens/` |

### 2.4 数据绑定与动作域

| 业务对象 | 技术层 | 当前主路径 |
| --- | --- | --- |
| 结构化绑定 | BindingModel | `shared/core/project/bindingmodel.*` |
| 结构化动作 | ActionModel | `shared/core/project/actionmodel.*` |
| 实例属性与实例结构 | WidgetInstanceModel | `shared/core/project/widgetinstancemodel.*` |
| 组件元数据 | ComponentMetadataRegistry | `shared/core/metadata/` |

### 2.5 项目交付与部署域

| 业务对象 | 技术层 | 当前主路径 |
| --- | --- | --- |
| 本地构建与 install | Product Scripts | `tools/product/` |
| smoke / regression / encoding | Validation Scripts | `tools/validation/` |
| 正式回归样例 | Regression Samples | `examples/projects/regression/` |
| 正式 V1 样例 | V1 Samples | `examples/projects/v1/` |
| 打包产物 | ZIP / Installer Skeleton | `build/*`、`tools/product/`、`CMakeLists.txt` |

## 3. 技术层到目录的映射

### 3.1 Designer

- 正式入口：`designer/src/` + `designer/qml/app/`
- 正式组件路径：`designer/qml/components/`
- 兼容壳：`src/DesignerShell.qml`
- 当前状态：兼容壳仍然承载大量活跃逻辑，但头部栏、侧边导航、状态栏已经拆到正式路径

### 3.2 Runtime

- 正式入口：`runtime/src/` + `runtime/qml/app/`
- 正式组件路径：
  - `runtime/qml/components/base/`
  - `runtime/qml/components/overview/`
  - `runtime/qml/components/video/`
  - `runtime/qml/components/phase2/`
- 兼容层：
  - `runtime/qml/components/legacy/`
  - `runtime/RuntimeShell.qml`
- 待压缩路径：`runtime/components/`

### 3.3 Shared / Core

- 工程文件模型：`shared/core/project/`
- 组件元数据：`shared/core/metadata/`
- 共享设计令牌：`shared/designtokens/`

### 3.4 Validation / Product Pipeline

- 产品构建/打包/流水线：`tools/product/`
- smoke / regression / encoding：`tools/validation/`
- 共享验证脚本：`tools/validation/core/`

## 4. 本轮 PR-BM 的真实映射推进

### 4.1 Designer 迁移

- `DesignerHeaderToolBar`
- `DesignerSideNavPanel`
- `DesignerStatusBar`

以上三个活跃区块已从 `src/DesignerShell.qml` 内联实现拆出并落到 `designer/qml/components/`。

### 4.2 Runtime 迁移

- `IndustrialMetricCard.qml` 已迁到 `runtime/qml/components/legacy/`
- `IndustrialSummaryStrip.qml` 已迁到 `runtime/qml/components/legacy/`
- `IndustrialOverviewTemplate.qml` 不再直接依赖这两个旧 `runtime/components/` 路径

### 4.3 导入链稳定化

- overview / video 活跃组件继续统一走 `runtime/qml/components/legacy/` 的 `qmldir`
- `IndustrialOverviewSummaryRail.qml` 改为统一消费 `LegacyComponents`
- 活跃链路中的 `runtime/components/` 直接依赖继续下降

### 4.4 V1 正式样例

- 正式样例路径：`examples/projects/v1/huayan-v1-baseline.huayan.json`
- 角色明确：
  - `P0-01 集控总览`
  - `P0-02 联合视频监控`
  - `P0-03 设备详情控制`
- 保留结构化 `bindingModels` 与 `actionModels`

## 5. 当前拖慢 V1 交付的兼容/legacy 路径

1. `src/DesignerShell.qml` 仍然过大，壳层和业务逻辑尚未彻底分离。
2. `runtime/components/` 仍残留一批活跃旧组件，尚未全部迁到正式 QML 组件路径。
3. Runtime 模板层仍有部分路径依赖 legacy 组件，正式模块边界还需继续收紧。

## 6. 下一轮迁移优先级

1. 继续从 `src/DesignerShell.qml` 拆 Inspector 与左侧面板活跃区块。
2. 继续迁移 `runtime/components/` 中仍被活跃模板直接使用的组件。
3. 继续把正式 V1 样例纳入更稳定的验证链，减少“只在 regression 样例里验证”的情况。
