# 华颜 V1 业务 / 技术 / 目录映射

## 1. 目的

这份文档把三层信息收成一张表：

1. 业务域要解决什么问题
2. 技术层由谁承载
3. 仓库目录最终落在哪里

它的作用不是重复架构口号，而是为目录迁移、模块边界和 V1 交付节奏提供直接依据。

## 2. 业务域到技术层

| 业务域 | 主要业务对象 | 技术承载主线 |
| --- | --- | --- |
| 工程配置域 | Project、Page、WidgetInstance、Template、Preset | Designer、ProjectDocument、ComponentMetadataRegistry |
| 运行监控域 | 监控页、视频页、告警、状态、摘要、联动动作 | Runtime、runtime/templates、runtime/qml/components |
| 组件与页面域 | 基础组件、页面块、P0 关键页面 | 设计令牌、组件库、overview/video/base/phase2 |
| 数据绑定与动作域 | bindingModels、actionModels、标签值、写回动作 | shared/core/binding、shared/core/action、RuntimeProjectScene |
| 项目交付与部署域 | install、smoke、regression、package、正式样例 | tools/product、tools/validation、examples/projects |

## 3. 技术层到目录

### 3.1 Designer

| 技术层 | 正式路径 | 当前定位 |
| --- | --- | --- |
| Designer C++ 入口 | `designer/src/` | 正式入口 |
| Designer QML App Root | `designer/qml/app/` | 正式活跃 root |
| Designer 活跃组件 | `designer/qml/components/` | 正式活跃实现 |
| Designer 兼容壳 | `src/DesignerShell.qml` | 兼容层，只减不增 |

### 3.2 Runtime

| 技术层 | 正式路径 | 当前定位 |
| --- | --- | --- |
| Runtime C++ 入口 | `runtime/src/` | 正式入口 |
| Runtime QML App Root | `runtime/qml/app/` | 正式活跃 root |
| Runtime 基础组件 | `runtime/qml/components/base/` | 正式基础层 |
| Runtime 总览组件 | `runtime/qml/components/overview/` | 正式业务组件 |
| Runtime 视频组件 | `runtime/qml/components/video/` | 正式业务组件 |
| Runtime 迁移缓冲层 | `runtime/qml/components/legacy/` | 兼容迁移层，继续压缩 |
| Runtime 旧目录 | `runtime/components/` | 待退役 legacy 路径 |

### 3.3 Shared / Core

| 技术层 | 正式路径 | 当前定位 |
| --- | --- | --- |
| ProjectDocument | `shared/core/document/` | 工程文件主链 |
| BindingModel | `shared/core/binding/` | 绑定主链 |
| ActionModel | `shared/core/action/` | 动作主链 |
| ComponentMetadata | `shared/core/metadata/` | 元数据主链 |
| 共享设计令牌 | `shared/designtokens/` | Designer/Runtime 共享 |

### 3.4 交付与验证

| 技术层 | 正式路径 | 当前定位 |
| --- | --- | --- |
| 产品流水线 | `tools/product/` | configure/build/install/package 主链 |
| smoke / regression / encoding | `tools/validation/` | 统一验证主链 |
| 正式回归样例 | `examples/projects/regression/` | 回归基线 |
| 正式 V1 样例 | `examples/projects/v1/` | 交付样例 |
| 实验样例 | `examples/projects/experimental/` | 非正式样例 |

## 4. 本轮 PR-BP-FIX 映射更新

### 4.1 Designer 继续拆壳

本轮新增正式路径：

- `designer/qml/components/DesignerCanvasPanel.qml`

本轮调整结果：

1. `src/DesignerShell.qml` 不再直接承载中央画布区块的大段实现。
2. 页面标签栏、画布工具栏、画布视口、底部输出面板统一下沉到 `DesignerCanvasPanel.qml`。
3. `src/DesignerShell.qml` 继续只保留状态编排、函数连接和兼容入口角色。

### 4.2 Runtime 活跃链路继续减 legacy

本轮明确主路径：

- `runtime/qml/components/video/IndustrialVideoP0JointBand.qml`

本轮调整结果：

1. `IndustrialVideoP0JointBand` 不再保留在 `runtime/qml/components/legacy/`。
2. `resources.qrc` 与 `ComponentMetadata` 的 `runtimeEntry` 已改到 `runtime/qml/components/video/`。
3. overview / video 活跃链路继续以正式目录和 `qmldir` 为主。

### 4.3 导入链稳定化 Phase 2

本轮真实前进点：

1. `DesignerCanvasPanel.qml` 让 Designer 中央工作区不再依赖 `src/` 内联大段区块。
2. 一批活跃 Runtime 组件的图标资源从深层 `../../../assets/...` 相对路径切到 `qrc:/runtime/assets/...`。
3. `runtime/qml/components/video/` 与 `runtime/qml/components/legacy/` 的职责边界更清楚：
   - 视频页正式业务块走 `video/`
   - 迁移缓冲块走 `legacy/`

### 4.4 正式 V1 样例工程提升

正式样例：

- `examples/projects/v1/huayan-v1-baseline.huayan.json`

本轮补强：

1. 统一项目标题、页面标题和标签命名。
2. 明确 3 张 P0 页在正式样例中的角色。
3. 保留并补强结构化 `bindingModels`。
4. 保留并补强结构化 `actionModels`。
5. Runtime install 后目录已验证可真实加载。

## 5. 当前主路径与拖慢点

### 5.1 已成为主路径

- `designer/qml/components/`
- `designer/qml/app/`
- `runtime/qml/components/video/`
- `runtime/qml/components/overview/`
- `runtime/qml/components/base/`
- `shared/core/*`
- `examples/projects/v1/`
- `examples/projects/regression/`
- `tools/product/`
- `tools/validation/`

### 5.2 仍在拖慢 V1 交付的兼容 / legacy 路径

- `src/DesignerShell.qml`
- `runtime/components/`
- `runtime/qml/components/legacy/`

## 6. 下一轮迁移优先级

1. 继续压缩 `src/DesignerShell.qml`，优先迁走画布辅助逻辑和检查器残余连接。
2. 继续从 `runtime/components/` 减项，避免任何活跃组件留在旧目录。
3. 让更多活跃模板直接依赖正式模块目录，而不是间接落到 legacy。
4. 继续提升 `examples/projects/v1/` 的正式交付覆盖度。
