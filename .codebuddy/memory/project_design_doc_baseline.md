---
name: Huayan 正式设计文档基线
description: 对照 Downloads 中签署/正式设计文档得到的产品、Designer 布局、生命周期、模板与发布边界基线
type: project
---

来源：用户目录 `C:\Users\maoxu\Downloads` 中的签署稿/正式稿，主要是 `HY-OD-001 V1.6`、`HY-OD-002 V2.1`、`Huayan_Designer_D1_G1_产品设计基线评审稿`、`Huayan_Designer_总体设计说明书 V1.0`、`Huayan_V1.0_原型设计说明书`、`Huayan_V1.0_产品需求规格说明书_正式详版`。它们是外部设计证据；当前仓库 canonical docs、当前 Human 指令和真机事实仍优先。

稳定事实：

- Huayan 是模型驱动工业应用平台；Designer 是工程 IDE / 组态设计器，不是画布工具、监控 Dashboard 或 Runtime 前端。
- Designer 典型布局为：顶部稳定工具栏、左侧工程模型树、中央工作区、右侧配置/检查器、底部运行反馈/问题。与当前 Shell 单元契约和桌面 IDE 门禁一致。
- P01–P23 在正式文档中是稳定页面身份；Human 后续决策要求代码、导航和任务组织以领域意图为主，Pxx 只作兼容路由/追溯锚点。两者不冲突。
- 生命周期身份必须分层：用户工程 / ProjectDocument 工作副本 / 固定工程修订 / Release Baseline / RuntimeSnapshot / RuntimePackage / Runtime Instance。运行事实不得静默写回工程事实。
- 模板是参数化工程骨架，创建新工程身份；另存模板必须清除原 projectId、运行数据、凭据、机器路径、发布证据和现场数据。AssetPackage、Kit、Template、ProjectDocument、RuntimePackage 不可混同。
- 预览/仿真不得形成生产发布事实或执行生产写入。正式发布来自有效工程基线，经 Release Candidate → Release Baseline → RuntimeSnapshot → RuntimePackage；Runtime 只加载已接纳包。
- 组件发布阻断包括 Schema 无效、资产缺失/版本不兼容、运行型组件处于模拟/失效且未显式排除、Action 缺权限/互锁/参数、Binding 类型冲突、目标环境不兼容、秘密值进入工程或包。
- 验收以工程→设备模型→点位→画面绑定→校验→发布→Runtime 运行的用户闭环为准，构建/CTest 不是 UX 或产品验收。

**How to apply:** 发现当前 memory/rules 与上述正式文档冲突时，先检查是否有更晚的 Human 决策；没有则以正式文档和当前仓库事实修正资源。不要把 Downloads 中的旧评审稿自动覆盖当前正式稿。
