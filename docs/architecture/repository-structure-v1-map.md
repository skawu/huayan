# 华颜 V1 仓库结构地图

## 1. 当前正式路径
- `designer/src/`：Designer C++ 入口与桥接控制器。
- `designer/qml/app/`：Designer 正式活跃 QML root。
- `designer/qml/components/`：Designer 活跃组件与面板区块。
- `runtime/src/`：Runtime C++ 入口。
- `runtime/qml/app/`：Runtime 正式活跃 QML root 与场景分发辅助。
- `runtime/qml/components/`：Runtime 正式活跃组件目录（含 base/、phase2/、overview/、video/、legacy/）。
- `runtime/qml/theme/`：Runtime 令牌入口。
- `shared/`：Designer / Runtime 共用核心代码、元数据、共享令牌、公共资源。
- `examples/projects/regression/`：正式回归样例。
- `examples/projects/v1/`：**PR-BL 新增** V1 基线样例工程目录。
- `tools/product/`：本地构建、产品流水线、package 入口。
- `tools/validation/`：smoke、regression、encoding check。

## 2. 兼容保留路径（只减不增）
- `src/DesignerShell.qml`：Designer 兼容壳，仍承载历史实现，但不再视为正式活跃 root。
- `runtime/RuntimeShell.qml`：Runtime 兼容壳，仍保留入口兼容价值。

## 3. 待退役路径（legacy only，DEPRECATED）

### runtime/components/ - DEPRECATED， 只减不增

**重要约束**：`runtime/components/` 目录从 PR-BL 起正式标记为 DEPRECATED，**只减不增**。

- 不再向此目录新增任何活跃组件。
- 残留组件按活跃度逐步迁移到 `runtime/qml/components/legacy/` 或对应的功能子目录。
- PR-BL 已将 `IndustrialStatusCard` 迁移到 `runtime/qml/components/legacy/`。
- `IndustrialRegionPanel` 已在更早阶段迁移到 `runtime/qml/components/legacy/`。

### src/ - 持续压缩

- `src/` 下历史 QML / 旧结构继续压缩，逐步归入 `designer/qml/` 正式路径。

## 4. 本轮 PR-BL 真实迁移

1. `runtime/components/IndustrialStatusCard.qml` → `runtime/qml/components/legacy/IndustrialStatusCard.qml`
2. `IndustrialOverviewMainRegion.qml` import 路径更新：从 `../../../components` 改为 `../../../qml/components/legacy`
3. `examples/projects/v1/huayan-v1-baseline.huayan.json` **新增**：包含 3 张 P0 页面（总览、视频监控、详情控制）的正式 V1 样例工程

## 5. 下一轮迁移优先级

1. 继续把 `runtime/components/` 中活跃组件迁移到 `runtime/qml/components/{subdir}/` 或 `runtime/qml/components/legacy/`
2. 创建 qmldir 模块化导入，减少 `../../../` 深层相对路径
3. 继续压缩 `src/DesignerShell.qml` 历史实现，把活跃区块迁到 `designer/qml/components/`
4. 继续扩充 `examples/projects/v1/` V1 样例工程内容

## 6. examples/projects 边界
- `examples/projects/regression/`：正式回归样例，服务 smoke/regression/pipeline。
- `examples/projects/v1/`：**正式 V1 交付样例目录**，PR-BL 已落正式文件。
- `examples/projects/experimental/`：临时或实验性样例目录。

## 7. tools 边界
- `tools/product/`：负责 configure/build/install/package/pipeline 编排。
- `tools/validation/`：负责 smoke、regression、encoding 等验证动作。
- `tools/validation/core/`：验证脚本共用函数与内部辅助。
- `tools/validation/regression/`：正式回归实现。
- `tools/validation/smoke/`：Designer / Runtime 短时验证（含 offscreen 平台支持）。

## 8. legacy 只减不增约束

### runtime/components/ DEPRECATED

| 约束 | 说明 |
|------|------|
| 不新增 | 禁止向 `runtime/components/` 添加任何新组件 |
| 只迁移 | 残留组件只迁移出，不原地修改 |
| 最终目标 | 此目录在 V2 前清空或仅保留极少量已退役组件占位 |

### src/ 只减不增

| 约束 | 说明 |
|------|------|
| 不新增 | 禁止向 `src/` 添加任何新文件 |
| 持续压缩 | 活跃区块继续迁移到 `designer/qml/` |
| 最终目标 | `src/` 仅保留最小兼容层，不承载活跃业务逻辑 |

## 9. PR-BL 架构文档更新

- **新增** `business-tech-directory-mapping-v1.md`：业务架构 / 技术架构 / 目录结构三者映射闭环文档，明确了每个业务域对应的技术层和目录
- **更新** `repository-structure-v1-map.md`：新增 legacy 只减不增约束节、本轮迁移清单、下一轮优先级
