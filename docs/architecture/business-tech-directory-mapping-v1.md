# 华颜 V1 业务 / 技术 / 目录映射

## 1. 目的

这份文档把三层信息对齐到同一张表：

1. 业务域要解决什么问题
2. 技术层由谁承载
3. 仓库目录最终落在哪

它直接服务于 V1 交付，不再按“原型页面”思路组织。

## 2. 业务域到技术层

| 业务域 | 核心对象 | 技术承载主线 |
| --- | --- | --- |
| 工程配置域 | Project、Page、WidgetInstance、Template、Preset | Designer、ProjectDocument、Metadata Registry |
| 运行监控域 | 总览页、视频页、详情页、告警、状态、摘要 | Runtime、`runtime/templates/`、`runtime/qml/components/` |
| 组件与页面域 | 基础组件、页面块、P0 界面 | 设计令牌、组件库、overview/video/common/base |
| 数据绑定与动作域 | `bindingModels`、`actionModels`、标签值、写回动作 | `shared/core/binding/`、`shared/core/action/`、Runtime 场景执行链 |
| 项目交付与部署域 | install、smoke、regression、package、正式样例 | `tools/product/`、`tools/validation/`、`examples/projects/` |

## 3. 技术层到目录

### 3.1 Designer

| 技术层 | 正式路径 | 当前定位 |
| --- | --- | --- |
| Designer C++ 入口 | `designer/src/` | 正式入口 |
| Designer QML App Root | `designer/qml/app/` | 正式活跃 root |
| Designer 活跃组件 | `designer/qml/components/` | 正式活跃实现 |
| Designer 兼容壳 | `src/DesignerShell.qml` | 兼容层，继续缩薄 |

### 3.2 Runtime

| 技术层 | 正式路径 | 当前定位 |
| --- | --- | --- |
| Runtime C++ 入口 | `runtime/src/` | 正式入口 |
| Runtime QML App Root | `runtime/qml/app/` | 正式活跃 root |
| Runtime 基础组件 | `runtime/qml/components/base/` | 产品化基础组件 |
| Runtime 公共组件 | `runtime/qml/components/common/` | 总览/视频/旧模板共用正式组件 |
| Runtime 总览组件 | `runtime/qml/components/overview/` | 总览页正式组件 |
| Runtime 视频组件 | `runtime/qml/components/video/` | 视频页正式组件 |
| Runtime 兼容迁移层 | `runtime/qml/components/legacy/` | 只减不增 |
| Runtime 旧路径 | `runtime/components/` | 待退役 |

### 3.3 Shared / Tools / Examples

| 技术层 | 正式路径 | 当前定位 |
| --- | --- | --- |
| ProjectDocument | `shared/core/document/` | 工程文件主链 |
| Binding / Action | `shared/core/binding/`、`shared/core/action/` | 执行链主线 |
| Metadata | `shared/core/metadata/` | 组件元数据主线 |
| 产品流水线 | `tools/product/` | 构建、安装、打包主链 |
| 验证链 | `tools/validation/` | smoke / regression / encoding |
| 正式回归样例 | `examples/projects/regression/` | 回归基线 |
| 正式 V1 样例 | `examples/projects/v1/` | 交付样例 |

## 4. 本轮 PR-BQ 映射更新

### 4.1 Designer 迁移

- `DesignerWorkspacePane.qml` 已进入 `designer/qml/components/`
- `src/DesignerShell.qml` 不再直接承载三栏工作区大段实现
- `src/` 继续回到“兼容壳 + 编排桥接”的定位

### 4.2 Runtime 迁移

- `IndustrialPageHeader`：迁入 `runtime/qml/components/common/`
- `IndustrialAlarmTable`：迁入 `runtime/qml/components/common/`
- `IndustrialVideoTile`：迁入 `runtime/qml/components/video/`
- overview / video 活跃链路直接开始消费正式路径

### 4.3 导入链稳定化

- `common/qmldir` 已建立
- `video/qmldir` 已扩充
- 活跃 overview / video 组件对 `legacy` 的依赖范围继续缩小

### 4.4 正式 V1 样例工程

- `examples/projects/v1/huayan-v1-baseline.huayan.json`
  - 继续明确 3 张 P0 页角色
  - 持续增加正式工业场景 tags / binding / action
  - 保持 Runtime 可直接加载

## 5. 当前正式主路径

- `designer/qml/components/`
- `designer/qml/app/`
- `runtime/qml/components/base/`
- `runtime/qml/components/common/`
- `runtime/qml/components/overview/`
- `runtime/qml/components/video/`
- `shared/core/`
- `examples/projects/v1/`
- `examples/projects/regression/`
- `tools/product/`
- `tools/validation/`

## 6. 当前仍在拖慢 V1 的兼容 / legacy 路径

- `src/DesignerShell.qml`
- `runtime/components/`
- `runtime/qml/components/legacy/`

## 7. 下一轮优先级

1. 继续清空 `src/` 活跃实现
2. 继续退役 `runtime/qml/components/legacy/`
3. 继续让 overview / video 链路更多走正式模块目录
4. 继续提升 `examples/projects/v1/` 的交付质量
