# Huayan AI 代理入口

> 本文件是 Huayan 项目 AI Agent 的**唯一根入口**。
> 详细制度、角色授权、门禁格式、工具适配和执行手册下沉到 `.agents/rules/` 与 `docs/05-ai-project-os/`。

---

## 项目定义

Huayan 是一个**模型驱动工业应用平台**。SCADA/HMI 只是 Huayan 在工业应用中的运行展示、监控交互和工程交付形态之一，不能作为项目上位定义。

---

## 唯一根入口

- `AGENTS.md` 是 AI Agent 接手 Huayan 的唯一根入口。
- `.agents/` 是 AI 资产目录，不是制度本体。
- 工具专属目录、外部 Skill、MCP、hooks、webhook 和自动化脚本只能作为适配器或执行层，不能替代项目制度。
- 详细规则入口：
  - `.agents/README.md`
  - `.agents/rules/`
  - `docs/05-ai-project-os/README_CN.md`
  - `docs/05-ai-project-os/README.md`

---

## 必读顺序

所有 AI Agent 首次接手 Huayan 时，必须按以下顺序读取：

1. `AGENTS.md`
2. `.agents/README.md`
3. `.agents/rules/`
4. `docs/README.md`
5. `docs/05-ai-project-os/README.md` 或 `docs/05-ai-project-os/README_CN.md`
6. `docs/05-ai-project-os/ai-project-os-core.md`
7. `docs/05-ai-project-os/huayan-implementation-profile.md`
8. `docs/05-ai-project-os/standard-cpp-backend-architecture.md`
9. `docs/05-ai-project-os/tool-adapter-policy.md`
10. `docs/05-ai-project-os/agent-handoff-index.md`
11. `architecture-blueprint/ADR-INDEX.md`（架构决策索引，已拍板 ADR 注册表，架构事实来源）
12. `architecture-blueprint/SCALABLE-ARCHITECTURE.md`（可扩展架构蓝图 v0.2）
13. 当前 GitHub Issue 或 PR

高风险或 L/XL Token Budget 任务还需读取：

- `docs/05-ai-project-os/ai-development-standard.md`
- `docs/05-ai-project-os/batch-pipeline-self-review-protocol.md`
- `docs/05-ai-project-os/atomic-task-local-validation-branch-cleanup.md`

---

## 红线规则

- 不得新增 `.ai-project` 等第二入口文件。
- 聊天仅承载 GitHub 指针，不承载完整任务正文、计划、验证日志或复核证据。
- 完整任务、计划、验证日志、复核证据与结果均应写回 GitHub Issue 或 PR。
- 只有 Atomic Task 可直接领取开发；Epic、Parent Task、`needs-splitting` 任务不可直接开发。
- PR 不得自动合并；合并须经 PO 代理、PO Proxy 或 Owner 裁决。
- 合并后必须删除源分支；如无法删除，立即创建或接手 branch-cleanup Atomic Task。
- 不得提交 API 密钥、令牌、证书、密码、生产配置或客户数据。
- MCP 服务器、凭据、webhook、网络权限、外部 Skill / Plugin 须经 Owner Gate 审批后方可加入默认链路或项目配置。
- 不得删除日志、测试、断言或错误处理来掩盖构建或测试失败。
- 不得引入 GPL-only 或 Commercial-only 依赖；所有新依赖在 PR 合并前必须验证许可证。
- GitHub Issue、PR、commit、review、Codex 指令和验证摘要必须中文主体；英文只能作为技术前缀、GitHub 自动化关键字、路径、命令、API、协议名或专有名词。

详细制度入口：

- PO Proxy 授权与边界：`docs/05-ai-project-os/huayan-implementation-profile.md`
- Ready-for-Merge 替代路径：`docs/05-ai-project-os/ai-development-standard.md`
- Owner Gate 与风险记录：`.agents/rules/`、`docs/05-ai-project-os/ai-development-standard.md`
- GitHub Actions 失败分类：`docs/05-ai-project-os/ai-development-standard.md`
- 工具适配器治理：`docs/05-ai-project-os/tool-adapter-policy.md`

---

## 构建与测试最小入口

常规本地验证入口：

```bash
python tools/ai-governance/check_text_encoding.py
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
```

按任务需要补充专项验证：

- 开发与工程规范：`docs/04-development/`
- 发布与验证入口：`docs/07-release/`
- AI 本地工具入口：`docs/05-ai-project-os/local-ai-tooling-quickstart.md`

---

## 技术栈规则

1. 修改 `.qml` 文件后，必查 `resources.qrc` 是否已包含新文件。
2. 添加新 `.qml` 组件后，确认已在 `resources.qrc` 或 `qmldir` 中注册。
3. 修改启动链路后，验证 QML import paths、`rootObjects()`、fallback error page 与 startup 日志。
4. 每个 `CMakeLists.txt` 修改须说明变更的 target、source、resource 及原因。
5. 标准 C++ 后台业务 / 领域运行时是一等主线，不得降格为 QML 胶水层或脚本化临时实现。
6. 涉及后台业务、领域模型、Runtime 核心、协议适配、数据源或 ProjectDocument 深层模型时，必须读取 `docs/05-ai-project-os/standard-cpp-backend-architecture.md`。

---

## 架构边界规则

- 新的 Qt 应用入口放在 `apps/*`；Qt 类型只能停留在应用/UI 层或明确命名的 Qt adapter。
- 新的服务进程入口放在 `services/hy-*`，仅承载启动、配置、API 暴露和生命周期编排。
- 可复用业务逻辑必须放在 `src/domain`、`src/application`、`src/runtime`、`src/gateways`、`src/storage` 等明确层级。
- `src/foundation`、`src/domain`、`src/application` 不得依赖 Qt。
- 跨模块或跨服务契约放在 `schemas/*`，不得用服务内部类型替代正式契约。
- Tag、Project、Runtime、Gateway、Storage、Alarm 等纵切样板必须以 `schemas/*` 契约为入口，并沿 `src/domain`、`src/application`、`src/runtime`、`src/gateways`、`src/storage`、`services/hy-*` 的明确边界演进；不得散落为临时工具类或服务内私有模型。
- 第三方依赖必须通过受控 wrapper、submodule、vendored source 或显式离线 archive 引入；不得默认联网下载或隐式依赖系统安装。
- 技术架构入口：`docs/architecture/technical-architecture.md`。

---

## 语言规则

**中文主体，工程语法例外。**

- GitHub Issue 标题、Issue 正文、PR 标题、PR 正文、review 评论、Codex 指令、验证摘要、合并说明和 commit message 的自然语言说明必须中文主体。
- commit message 可保留 `feat:`、`fix:`、`docs:`、`arch:`、`chore:` 等英文类型前缀，但冒号后的说明必须中文。
- PR 标题可保留英文类型前缀，但主体必须中文，例如 `docs: 重写根目录 README`。
- GitHub 自动化关键字属于工程语法，允许保留英文，例如 `Closes #779`、`Fixes #123`、`Refs #456`。
- 路径、文件名、命令、API 名、许可证 ID、协议名、代码块内容等允许使用英文。
- 若第三方工具自动生成英文自然语言说明，提交前必须改写为中文主体；不要把 GitHub 机制语法强行翻译成中文。