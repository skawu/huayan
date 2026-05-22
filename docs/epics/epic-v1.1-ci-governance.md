# Epic：V1.1.0.0 CI 与项目治理

## 1. Epic 目标

建立 Huayan V1.1.0.0 的 CI / GUI 验收和项目治理机制，降低聊天调度成本，让新执行者可以按统一规则推进任务。

## 2. 产品价值

- docs-only PR 不再触发完整 Qt build。
- 代码 PR 仍保持必要构建质量门禁。
- GUI 验收从 CI 中明确拆分出来。
- 新聊天可通过 Project Brain 和 New Chat Handoff 快速接手。

## 3. 范围

P0：

- 路径感知 CI。
- docs-only 文档检查。
- PR 类型和验证要求。
- clean workspace 规则。
- rebase / force push 规则。
- CI success 规则。
- GUI 宿主机验收规则。

P1：

- 执行者 Owner 制。
- Epic 批处理机制。
- 标准交付格式模板。
- 新聊天接手流程。

不做：

- 自动发布。
- 绕过 PR 直接合并。
- 用 SKIP 伪装 PASS。

## 4. 依赖

- GitHub Actions 路径感知 CI。
- Project Brain 文档。
- Project Operating System 文档。

## 5. Owner 建议

- PM Owner：治理规则、合并顺序和交付模板。
- DeepSeek Owner：CI/headless 策略审查。
- Trae Owner：如涉及脚本和 workflow，实现并验证。

## 6. 验收标准

- docs-only PR 只跑文档检查。
- qml-only / shared-core / runtime PR 按路径分类进入对应流水线。
- AI 执行规则明确包含 clean workspace、CI success、rebase、GUI 验收。
- 新聊天读取 `docs/05-ai-project-os/new-chat-handoff.md` 后可接手负责人职责。
- CI success。
