# Huayan AI 代理入口

> 本文件是 Huayan 项目 AI Agent 的**唯一根入口**与**紧凑规则索引**。
> 完整规范与详细规则请见 `.agents/README.md`、`.agents/rules/` 与 `docs/05-ai-project-os/`。

---

## 项目定义

Huayan 是一个**模型驱动工业应用平台**。SCADA/HMI 只是 Huayan 在工业应用中的运行展示、监控交互和工程交付形态之一，不能作为项目上位定义。

---

## AI Project OS 制度主链

Huayan AI 协作遵循：

```text
先抽象制度，再挂工具适配器。
AGENTS.md → .agents → docs/README → AI Project OS Directory → Core → Huayan Profile → Tool Adapter Policy → Handoff / Worker Profiles / Skills → GitHub Issue / PR
```

含义：

- `AGENTS.md` 是唯一根入口。
- `.agents/` 是 AI 资产目录，不是制度本体。
- `ai-project-os-core.md` 定义工具无关制度内核。
- `huayan-implementation-profile.md` 定义 Huayan 对制度的项目级适配。
- `tool-adapter-policy.md` 定义 OpenSpec、OpenCode、Oh-My-OpenAgent、MCP、hooks、外部 Skill 等工具如何挂载。
- Handoff、Worker Profile、Skill、命令模板和工具输出只能执行或适配制度，不能替代制度。

---

## 本地 AI 工具自初始化

开发人员 clone Huayan 后，可按 `README.md` / `README_CN.md` 中的本地 AI 工具入口部署 OpenCode、Codex CLI、OpenSpec 或 Oh-My-OpenAgent 等本地工具。

无论使用哪个工具，Agent 在 Huayan 仓库根目录启动后，都必须以本文件为唯一根入口完成自初始化，然后再接手 GitHub Issue。

本地 AI 工具不得默认启用 MCP、hooks、webhook、外部 Skill Pack、CodeGraph 索引、自动修复循环、自动合并或自动关闭 Issue。

详细开发者入口见：

- `docs/05-ai-project-os/local-ai-tooling-quickstart.md`

---

## 必读流程

所有 AI Agent 首次接手 Huayan 时，必须按以下顺序读取（第 8 步为条件必读，涉及标准 C++ 后台业务、领域模型、Runtime 核心、协议适配、数据源或 ProjectDocument 深层模型时必读）：

1. `AGENTS.md`（本文件，唯一根入口）
2. `.agents/README.md` — AI 资产主目录索引
3. `.agents/rules/` — 各领域详细规则
4. `docs/README.md` — 文档中心入口
5. `docs/05-ai-project-os/README.md` 或 `docs/05-ai-project-os/README_CN.md` — AI Project OS 目录索引
6. `docs/05-ai-project-os/ai-project-os-core.md` — 通用 AI Project OS Core
7. `docs/05-ai-project-os/huayan-implementation-profile.md` — Huayan Implementation Profile
8. `docs/05-ai-project-os/standard-cpp-backend-architecture.md` — 标准 C++ 后台业务 / 领域运行时分层与边界（涉及标准 C++ 后台业务、领域模型、Runtime 核心、协议适配、数据源或 ProjectDocument 深层模型时必读）
9. `docs/05-ai-project-os/tool-adapter-policy.md` — 工具适配器治理策略
10. `docs/05-ai-project-os/tool-adapter-registry.md` — 工具适配器注册表
11. `docs/05-ai-project-os/tool-adapter-operation-playbook.md` — 工具适配器执行手册
12. `docs/05-ai-project-os/agent-handoff-index.md` — AI Agent 接手索引
13. 当前 GitHub Issue 或 PR

高规任务（L/XL Token Budget）还需读取：
- `docs/05-ai-project-os/ai-development-standard.md`
- `docs/05-ai-project-os/batch-pipeline-self-review-protocol.md`
- `docs/05-ai-project-os/atomic-task-local-validation-branch-cleanup.md`

---

## 紧凑规则索引

### AI Agent 工作规范

- `AGENTS.md` 是唯一根入口；不得新增 `.ai-project` 等第二入口文件。
- `.agents/` 是唯一的 AI 资产主目录。工具专属目录（`.opencode/`、`.claude/` 等）仅为兼容层，不作为事实源。
- `docs/05-ai-project-os/ai-project-os-core.md` 定义可迁移的通用制度内核。
- `docs/05-ai-project-os/huayan-implementation-profile.md` 定义 Huayan 对通用制度的项目级适配。
- `docs/05-ai-project-os/standard-cpp-backend-architecture.md` 定义标准 C++ 后台业务 / 领域运行时分层与边界。
- `docs/05-ai-project-os/tool-adapter-policy.md` 定义 OpenSpec、OpenCode、Oh-My-OpenAgent、外部 Skill / Plugin / MCP / Webhook 等工具边界。
- 工具只是适配器，不是制度本身；工具输出不得自动成为 canonical 规范源。
- 聊天仅承载 GitHub 指针，不承载任务正文。
  - **本地模式例外**：当会话无有效 GitHub Issue/PR 关联时（如本地计划、原型验证、调研），Agent 可直接在 chat 中承载任务正文。
    - 例外范围限定：仅限 `.omo/` 目录内的计划和证据
    - 本地例外结束后如果创建 PR/Issue，必须将 chat 中内容回写至 GitHub
- 完整任务、计划、验证日志、复核证据与结果均属 GitHub。
- 只有 Atomic Task 可直接领取开发。Epic / Parent Task / needs-splitting 不可直接开发。
- OpenGraph 当前不纳入核心研发链路；只有官网、发布页、文档站、链接预览或品牌传播存在真实需求时，才可作为 Publishing / Branding Adapter 单独评估。

### 完成定义

```
Issue completed = PR merged-main + source branch deleted + result written back
```

缺少源分支删除，不得标记 completed。

### 完成定义 — Ready-for-Merge 替代路径

当人类 PO 不可用且无预先授权时，Agent 可将 PR 标记为 `ready-for-merge` 状态。

触发条件：
- PR 已通过 F1-F4 全验证
- 验证证据已写回 GitHub
- 已等待 24h 无人类 PO 响应

此路径**不**适用于涉及安全修复或外部依赖的 PR。

### 构建与测试

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
cd build && ctest --output-on-failure
python tools/ai-governance/check_text_encoding.py
```

### Qt / QML / CMake / 标准 C++ 规则

1. 修改 `.qml` 文件后，必查 `resources.qrc` 是否已包含新文件。
2. 添加新 `.qml` 组件后，确认已在 `resources.qrc` 或 `qmldir` 中注册。
3. 修改启动链路后，验证：QML import paths、`rootObjects()`、fallback error page、startup 日志。
4. 每个 `CMakeLists.txt` 修改须说明变更的 target / source / resource 及原因。
5. 标准 C++ 后台业务 / 领域运行时是一等主线，不得降格为 QML 胶水层或脚本化临时实现。
6. 涉及后台业务、领域模型、Runtime 核心、协议适配、数据源或 ProjectDocument 深层模型时，必须读取 `standard-cpp-backend-architecture.md`。
7. 不可引入 GPL-only 或 Commercial-only 依赖。
8. 不得删除日志、测试、断言或错误处理来掩盖构建或测试失败。

### 安全边界

- 不得提交 API 密钥、令牌、证书、密码、生产配置或客户数据。
- MCP 服务器、凭据、webhook、网络权限须经 Owner Gate 审批。
- 外部 Skill / Plugin 须经 Owner Gate 后方可使用或评估。
- Worker 不得将外部工具加入项目默认配置。

### Owner Gate 超时绕过

当 Owner Gate pending 超过 4h 且无 Owner 响应时，Agent 可在 PR comment 中记录风险声明后继续执行（bypass-with-record）。

风险声明必须包含：
- **绕过决策内容**：明确说明哪些 Owner Gate 审批项被绕过
- **风险等级评估**：按 `high` / `medium` / `low` 标注
- **风险说明**：具体风险分析与影响评估
- **建议**：`await-owner`（建议等待）/ `proceed`（建议立即执行）

Agent 记录风险声明后可继续执行，但必须在后续回写中标明 `bypassed-with-record` 状态。

此机制**仅**适用于 Owner Gate，不适用于 Security Gate / Architecture Gate / Release Gate。

详细格式见 `openspec/specs/ai-project-os/spec.md §5.5`。

### PR / 复核规范

- 每个 PR 必须引用其 Issue。
- PR 不得自动合并。合并须经 PO 代理或 Owner 裁决。
- 合并后立即删除源分支；如无法删除则创建 branch-cleanup Atomic Task。

### GitHub Actions 失败分类

详见 `docs/05-ai-project-os/ai-development-standard.md` §13。

---

## 语言规则

**中文主体，宽松例外。**
- 路径、文件名、命令、API 名、许可证 ID、协议名、代码块内容等允许使用英文。
- 简短确认（如"是"、"好的"→"是"）、技术术语、命令示例可用英文。
- Issue、PR、Review、Worker 结果、PO 复核、新 PO 代理接手均须使用中文。

---

## 技术栈

| 层 | 技术 |
|---|---|
| UI / QML | Qt 6.8.3+ / QML / Qt Quick |
| 后端 / 逻辑 | C++20, Qt 6 Core |
| 构建系统 | CMake 3.27+ |
| 协议 / 数据 | MQTT, ProtocolAdapter 链 |
| 模型 | ProjectDocument (.hy), DataFlow, EventFlow |
