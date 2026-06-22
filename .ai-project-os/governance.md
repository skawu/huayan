# Huayan Project Brain：治理规则

## 1. Main 稳定原则

`main` 是稳定主线，任何变更必须通过 PR 审查后合并。

默认规则：

- 不直接推 `main`。
- PR 必须基于最新 `main`。
- PR 合并前 compare main 不应 behind。
- 已合并 PR 不再追加变更，必须使用 follow-up PR。
- 一个分支只服务一个明确目标。

## 2. PR 类型

| 类型 | 示例 | 验证要求 |
|---|---|---|
| docs | PRD、Roadmap、治理文档 | docs-check / 内容审查 |
| design | 高保真设计、交互说明 | docs-check / 设计审查 |
| qml-only | QML 视觉和交互 | QML 轻量构建 + 必要 GUI 验收 |
| shared-core | C++ core / shared 服务 | 双平台 CI |
| runtime | Runtime、release、package | 全流水线 + 宿主机验收 |
| release | 发布收口、release-gates | CI + 宿主机发布验证 |

## 3. CI 与宿主机分工

CI 负责：

- 自动构建。
- 文档检查。
- 路径分类。
- 基础 smoke test。
- 代码和配置是否破坏构建。

宿主机负责：

- Designer 可视化启动。
- Runtime 可视化启动。
- install/package 真实运行。
- Windows Qt/QML 资源验证。
- 截图或录屏证据。

## 4. PASS / FAIL / SKIP

| 状态 | 含义 |
|---|---|
| PASS | 已执行且满足标准 |
| FAIL | 已执行但不满足标准 |
| SKIP | 当前环境不具备执行条件，必须说明原因 |

禁止：

- 把 SKIP 写成 PASS。
- CI 未完成时声明 CI success。
- headless 挂起。
- 用 headless 代替 GUI 真实验收。

## 5. 合并顺序

推荐顺序：

```text
产品定位 / PRD
  → UI/UX 高保真设计
  → 架构骨架
  → 最小代码闭环
  → 样例工程
  → 验证脚本
  → 发布说明 / Known Limitations
```

V1.1.0.0 推荐顺序：

```text
1. 模型驱动 Roadmap / Vision
2. DataFlow / EventFlow / ProtocolAdapter / AlarmState / TrendService PRD
3. UI/UX 高保真设计
4. BindingEngine / ActionExecutor / RuntimeDataBridge 骨架
5. ProtocolAdapter 最小节点
6. AlarmState / TrendService 最小服务
7. Designer UI 编辑入口
8. 样例工程与验证脚本
```

## 6. 分支生命周期

```text
create branch from latest main
  → commit scoped changes
  → create PR
  → CI
  → host verification if needed
  → review
  → merge / revise / close
  → delete or archive branch
```

## 7. 文件污染禁止规则

不允许提交：

- 临时脚本。
- 本地日志。
- 构建产物。
- 大量截图。
- 字体文件。
- 设计源文件。
- IDE 缓存。
- 未说明用途的工具脚本。

如果确需提交验证脚本，必须放在明确目录并说明用途、执行方式和清理规则。

## 8. AI GitHub 写操作治理

Huayan 默认采用：

```text
先审查、后方案、再集中确认、最后批量执行
```

GitHub 写操作必须遵守集中确认机制：

- AI 默认先读取、审查、分析和整理方案。
- 涉及创建/修改/关闭 Issue、PR、文件、分支、评论、标签、合并等写操作时，必须先形成拟执行 GitHub 操作清单。
- 用户一次性确认后，再集中执行。
- 禁止在分析过程中零散触发多个 GitHub 写入确认。
- 执行完成后必须输出 PR / Issue / commit / CI / git status 等追踪信息。

## 9. 角色对话记录与 AI Traceability

Huayan 是 AI 工程项目。为了追溯项目跑偏原因、分析角色效率和复盘多 AI 协同质量，关键角色对话和执行结果必须按规则记录。

规则文档：

```text
docs/05-ai-project-os/role-conversation-record-policy.md
```

记录目录：

```text
docs/records/
```

适用角色：

- Project Owner / 项目负责人
- Product Manager / 产品经理
- UI/UX Designer / UI/UX 设计师
- Architect / 架构师
- Developer / 开发者
- Reviewer / 评审者
- Release Manager / 发布负责人

记录用途：

- 追溯项目跑偏原因。
- 判断哪个角色或执行者导致偏差。
- 分析任务响应质量和效率。
- 复盘 PR / Issue / Batch 的执行过程。
- 保留长期 AI 工程记忆。

注意：角色记录不是项目事实源。项目状态判断优先级仍为 GitHub open PR / Issue、origin/main、current-state.md、new-chat-handoff.md。角色记录用于解释过程和责任。