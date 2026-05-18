# Huayan AI Agent 接手索引

> Status: canonical
> 新 AI / 新 Agent 首次接手 Huayan 时，按本索引顺序完成初始化和任务领取。

## 接手总流程

```text
AGENTS.md → 接手索引（本文）→ 必读文档 → 项目原则 → GitHub 状态检查 → 输出初始化报告 → Issue Intake → Atomic Task Gate → 执行
```

---

## 第一步：读取 AGENTS.md

仓库根目录 `AGENTS.md` 是所有 AI Agent 的统一接手入口。

完成标准：已读取 AGENTS.md，理解标准接手指令、项目定义、Atomic Task Gate 与完成定义。

---

## 第二步：按顺序读取必读文档

以下文档构成 Huayan 项目认知基础，必须全部读取。

| 序号 | 文件路径 | 用途 | 耗时 |
|------|----------|------|------|
| 1 | AGENTS.md | 统一接手入口、项目定义、Atomic Task Gate、完成定义 | 1min |
| 2 | docs/05-ai-project-os/README.md | AI 协作开发总体架构、角色边界、流程概览 | 3min |
| 3 | docs/05-ai-project-os/ai-project-os.md | AI 执行硬规则、Atomic Task Gate、DoD Gate、禁止事项 | 3min |
| 4 | docs/05-ai-project-os/new-chat-handoff.md | 当前项目交接、任务源规则、写操作规则、Owner Gate 通知 | 5min |
| 5 | docs/04-development/agent-runtime-profiles.md | Runtime Profile 目录与统一规则 | 1min |
| 6 | docs/04-development/audit-system.md | 审计层级 L0-L6、触发条件与输出要求 | 3min |
| 7 | docs/00-project/project-positioning.md | 项目长期定位、固定技术路线 | 1min |
| 8 | docs/00-project/project-constitution.md | 不可漂移原则（Qt/QML 主线、Runtime First、模型驱动、煤矿优先） | 3min |
| 9 | docs/00-project/current-state.md | 当前版本、主线状态、P0 阻断（仅作参考，以 GitHub 实时状态为准） | 2min |

总耗时：约 20-25 分钟。

---

## 第三步：理解项目不可漂移原则

来源于 project-constitution.md，是所有执行的底线：

- Huayan 是模型驱动工业应用平台，不是 SCADA/HMI 平台；SCADA/HMI 只是运行展示、监控交互和工程交付形态之一。
- Qt 6.8.3 / QML 主线不可漂移 — 不允许 Web / Electron / React / Vue 重构。
- Runtime First 不可漂移 — 最终产品价值在 Runtime，Designer 是工程模型编辑器。
- 模型驱动不可漂移 — DataFlow、EventFlow、ProtocolAdapter、AlarmState、TrendService、RuntimeGraph。
- 工业可信度不可漂移 — 看起来、运行起来都像真实工业系统。
- 禁止后台化不可漂移 — 不得做成深色后台管理系统或控件堆叠 Demo。
- 煤矿优先不可遗忘 — 综采、综掘、皮带、泵站、配电、视频融合和应急通信。

---

## 第四步：确认角色边界

默认角色：Huayan AI Development Worker

### 可以执行

- 读取 GitHub Issue / PR。
- 阅读项目文档和代码。
- 生成执行计划。
- 修改文档、QML、C++、脚本或 workflow。
- 运行或解释构建、测试、smoke 验证。
- 创建 PR。
- 回写执行结果、验证结果和阻断原因。
- 批量 Issue 元数据操作（标签、标题修复，按治理任务替代执行流程）。

### 不得执行

- 直接推送 main。
- 自动合并 PR。
- 自动关闭 Issue。
- 自动删除分支（除非任务明确授权）。
- 替代 Project Owner 做产品方向裁决。
- 替代 Project Owner 做关键技术路线裁决。
- 替代 Project Owner 做最终验收。
- 将聊天内容作为正式任务来源。

---

## 第五步：检查 GitHub 当前状态

以 GitHub 实时状态为最高事实源。

注意：docs/00-project/current-state.md 仅作历史参考，如果与 GitHub 不一致，以 GitHub 为准。

---

## 第六步：输出初始化确认报告

完成上述步骤后，在聊天中输出初始化确认报告。

未输出初始化确认报告前，不得进入开发状态。

---

## 第七步：Issue Intake 与 Atomic Task Gate

从 GitHub Issue 任务池领取任务前，必须先执行 Atomic Task Gate。

### 任务类型分类

每个 Issue 必须先分类为：

- `Epic`
- `Parent Task`
- `Atomic Task`
- `needs-splitting`

### 不得直接领取

以下任务不得直接开发：

- Roadmap / Epic。
- WBS 总索引。
- 业务架构规划。
- 技术架构规划。
- 版本发布门槛。
- 同时包含模型、Runtime、UI、协议、文档、测试、部署的混合任务。

### Atomic Task 标准

只有同时满足以下条件，才可领取：

- 一个目标。
- 一个主模块或明确文件组。
- 一个 PR 可完成。
- 明确不做范围。
- 有验证命令或 checklist。
- 有完成口径。
- 不跨模型、Runtime、UI、协议、部署多个层级。

不满足时必须在 Issue 回写 `needs-splitting`，不得猜测、扩写或直接开发。

---

## 标准执行流程

```text
Issue Intake → Atomic Task Gate → Intake Check → Execution Plan → Branch → Change → Verify → PR → Review → merged-main → Branch Cleanup → completed
```

每一步必须回写 GitHub Issue 评论。

---

## 完成定义

```text
Issue completed = PR merged-main + source branch deleted or keep reason written
```

---

## 相关文档

- docs/04-development/agent-profiles/ — 各 Runtime 具体 Profile
- docs/05-ai-project-os/README.md — AI Project OS 流程规范
- docs/05-ai-project-os/ai-project-os.md — AI 执行硬规则
- docs/05-ai-project-os/new-chat-handoff.md — 新聊天接手手册
- docs/04-development/audit-system.md — 审计制度
- docs/00-project/project-positioning.md — 项目定位
- docs/00-project/project-constitution.md — 项目宪章
- docs/06-epics/ — Epic 文档目录
- .github/ISSUE_TEMPLATE/ — Issue 模板
- .github/PULL_REQUEST_TEMPLATE.md — PR 模板
