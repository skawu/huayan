# 华颜 V1 业务 / 技术 / 目录映射

## 1. 目的

这份文档把业务域、技术层和目录主路径对齐到同一张表，用来约束 V1 的实现边界，而不是继续按页面原型思维扩散。

## 2. 业务域到技术层

| 业务域 | 核心对象 | 技术承载主线 |
| --- | --- | --- |
| 工程配置域 | Project、Page、WidgetInstance、Template、Preset | Designer、ProjectDocument、Metadata Registry |
| 运行监控域 | 总览页、视频页、详情页、告警、状态、摘要 | Runtime、`runtime/templates/`、`runtime/qml/components/` |
| 组件与页面域 | 基础组件、页面块、P0 界面 | 设计令牌、组件库、`designer/qml/components`、`runtime/qml/components/common` |
| 数据绑定与动作域 | BindingModel、ActionModel、tags、写回动作 | `shared/core/`、Runtime 执行链 |
| 项目交付与部署域 | install、smoke、regression、package、正式样例 | `tools/product/`、`tools/validation/`、`examples/projects/v1`、`examples/projects/regression` |

## 3. 技术层到目录主路径

| 技术层 | 正式路径 | 当前定位 |
| --- | --- | --- |
| Designer QML App Root | `designer/qml/app/` | 正式活跃 root |
| Designer 活跃组件 | `designer/qml/components/` | 正式活跃实现 |
| Designer 兼容壳 | `src/DesignerShell.qml` | 只保留编排 / 连接 / 桥接 |
| Runtime 公共组件 | `runtime/qml/components/common/` | 总览、视频、详情、流程共用主路径 |
| Runtime 流程组件 | `runtime/qml/components/process/` | 流程类正式主路径 |
| Runtime 总览组件 | `runtime/qml/components/overview/` | 总览页正式主路径 |
| Runtime 视频组件 | `runtime/qml/components/video/` | 视频页正式主路径 |
| Runtime 兼容迁移层 | `runtime/qml/components/legacy/` | 已退役，不再承载主实现 |
| Runtime 旧路径 | `runtime/components/` | 已退役，不再承载主实现 |
| 工程模型 | `shared/core/` | ProjectDocument / BindingModel / ActionModel / Metadata Registry |

## 4. 本轮结构映射更新

### 4.1 Designer

- `designer/qml/components/DesignerWorkspacePane.qml`
  - 现在承载三栏工作区主实现。
- `src/DesignerShell.qml`
  - 继续缩回到兼容壳，不再直接承载大块 UI 实现。

### 4.2 Runtime

- 已进入正式主路径的公共组件：
  - `IndustrialPageHeader`
  - `IndustrialAlarmTable`
  - `IndustrialMetricCard`
  - `IndustrialPanelSurface`
  - `IndustrialRegionPanel`
  - `IndustrialEventList`
  - `IndustrialStatusCard`
  - `IndustrialStatusLight`
  - `IndustrialSummaryStrip`
  - `IndustrialSideStatusPanel`
  - `IndustrialTrendPanel`
- 已进入正式流程主路径的组件：
  - `IndustrialConveyorSegment`
  - `IndustrialEquipmentBlock`
  - `IndustrialFlowConnector`
  - `IndustrialSiloUnit`
- 已进入正式视频主路径的组件：
  - `IndustrialVideoTile`
  - `IndustrialVideoP0JointBand`

### 4.3 导入链稳定化

- overview / video / detail / process 活跃模板已优先走 `common / process / video`。
- `runtime/qml/components/legacy/` 已不再承担活跃主链导入。

### 4.4 正式 V1 样例

- `examples/projects/v1/huayan-v1-baseline.huayan.json`
  - 定位为正式交付样例，不再是占位工程。
- 继续保留：
  - 3 张 P0 页角色
  - 结构化 `bindingModels`
  - 结构化 `actionModels`

## 5. 当前正式主路径

- `designer/qml/components`
- `runtime/qml/components/common`
- `runtime/qml/components/process`
- `runtime/qml/components/overview`
- `runtime/qml/components/video`
- `shared/core/`
- `examples/projects/v1`
- `examples/projects/regression`
- `tools/product`
- `tools/validation`

## 6. 当前仍拖慢 V1 的残留点

1. `src/DesignerShell.qml` 仍需继续缩薄
2. 历史文档里仍有 `runtime/components/`、`runtime/qml/components/legacy/` 表述
3. deploy 告警链仍需补齐

## 7. 最后一批遗留项说明

- `src/`
  - 仍保留一个兼容壳入口，不再是大块实现主路径。
- `runtime/components/`
  - 仓库代码主线已不再依赖，现仅属于待从文档侧彻底清理的历史路径。
- `runtime/qml/components/legacy/`
  - 活跃主实现已迁出，剩余问题只在历史说明与认知层，不在当前执行链。

## 8. 下一步优先级

1. 继续缩薄 `src/DesignerShell.qml`
2. 继续修订文档中对旧路径的残留描述
3. 继续提升正式 V1 样例工程的交付质量
