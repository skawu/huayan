# Local AI Tooling Quickstart

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Issue: #640, #643, #646

本文面向首次 clone Huayan 的开发人员，目标是在本地快速完成 AI 工具部署、项目规范读取、CodeGraph 本地代码图谱初始化、Agent 自初始化，然后按 GitHub Issue / PR 流程开始工作。

本文只定义本地开发者入口和工具初始化流程。CodeGraph 默认启用仅限本地只读索引与代码理解辅助；MCP、hooks、webhook、外部 Skill Pack、自动修复循环仍不默认启用。

---

## 1. 目标效果

开发人员应能按以下路径进入 Huayan：

```text
git clone
  -> 读取 README / README_CN
  -> 运行本地 AI 工具自检
  -> 安装本地 AI 工具
  -> 初始化 CodeGraph 本地索引
  -> 在仓库根目录启动 AI 工具
  -> AI 读取 AGENTS.md 和 docs/05-ai-project-os/
  -> AI 完成 Huayan 项目规范自初始化
  -> 开发人员指定 GitHub Issue
  -> AI 按 Issue / Branch / PR / Validation 流程开始工作
```

完成后，开发人员不需要手工把项目规范复制给 AI，也不需要在聊天中重述 Huayan 规则。

---

## 2. 推荐本地工具组合

### 2.1 最小组合

```text
OpenCode 或 Codex CLI
+ CodeGraph
+ AGENTS.md
+ docs/05-ai-project-os/
```

适合：

- 新开发人员首次接入。
- 小型代码修改。
- 文档修正。
- 本地构建、测试、搜索、补丁执行。
- C++ / CMake / Runtime / Designer 影响面辅助分析。

### 2.2 规格化组合

```text
OpenSpec
+ OpenCode / Codex CLI
+ CodeGraph
+ AGENTS.md
+ docs/05-ai-project-os/
```

适合：

- 中大型需求。
- 新功能闭环。
- 标准 C++ 后台业务、Runtime 核心、协议链路、ProjectDocument 深层模型变更。
- 需要 proposal / design / tasks 的任务。
- 需要先做本地代码图谱影响面初筛的任务。

### 2.3 高自治组合

```text
OpenCode / Codex CLI
+ Oh-My-OpenAgent
+ CodeGraph
+ AGENTS.md
+ docs/05-ai-project-os/
```

适合：

- 长任务拆解。
- 多角色协作。
- PR 自审。
- 架构、标准 C++ 后台业务、Qt/QML 专项 review。

限制：

- Team Mode、Ultrawork、高自治执行、内置 MCP、hooks、自动修复循环默认不启用。
- 启用前必须经过 Owner Gate。

---

## 3. 安装前提

开发人员本地至少应具备：

```bash
git --version
python --version
node --version
npm --version
cmake --version
```

建议：

- Node.js 版本满足 OpenSpec / CodeGraph 相关工具要求。
- 已安装 Qt 6.8.x 开发环境。
- 已配置可用的大模型服务或 CLI 登录方式。
- Windows 开发者建议在 PowerShell、Git Bash 或 WSL 中执行命令。

---

## 4. clone Huayan

```bash
git clone --recursive https://github.com/skawu/huayan.git
cd huayan
```

进入仓库后，先确认核心入口存在：

```bash
ls AGENTS.md docs/05-ai-project-os
```

---

## 5. 运行本地 AI 工具自检

Huayan 提供只读自检脚本，用于确认基础命令、AI CLI 候选项、CodeGraph 和项目 AI 规范入口是否齐备：

```bash
python tools/ai-governance/check_local_ai_tooling.py
```

该脚本只做检查：

- 不安装工具。
- 不访问网络。
- 不修改配置。
- 不写入项目文件。

如果希望缺少本地 AI CLI 候选项时直接失败，可使用严格模式：

```bash
python tools/ai-governance/check_local_ai_tooling.py --strict-ai-cli
```

如果希望缺少 CodeGraph CLI 或 `.codegraph/` 本地索引时直接失败，可使用：

```bash
python tools/ai-governance/check_local_ai_tooling.py --strict-codegraph
```

自检结果含义：

- `status: blocked`：缺少必需命令或项目规范文件，先修复再继续。
- `status: warning`：基础条件具备，但没有发现本地 AI CLI 候选项。
- `codegraph_status: missing_cli`：未发现 CodeGraph CLI。
- `codegraph_status: missing_index`：已发现 CodeGraph CLI，但还没有 `.codegraph/` 本地索引。
- `codegraph_status: ready`：CodeGraph CLI 与本地索引就绪。
- `status: ready`：可以启动本地 AI 工具并执行 Agent 自初始化。

---

## 6. 安装本地 AI 工具

### 6.1 OpenCode

OpenCode 是 Huayan 推荐的本地 AI 执行 Runtime 之一。

可选安装方式：

```bash
# 官方安装脚本
curl -fsSL https://opencode.ai/install | bash

# 或 npm 全局安装
npm i -g opencode-ai@latest
```

安装后验证：

```bash
opencode --version
```

### 6.2 OpenSpec

OpenSpec 是规格化适配器，不是 Huayan 制度本身。中大型需求或架构变更才需要启用。

```bash
npm install -g @fission-ai/openspec@latest
openspec --version
```

如项目尚未初始化 OpenSpec，可在明确 Issue 后再执行：

```bash
openspec init
```

注意：OpenSpec 初始化、profile 变更或命令更新如果会修改仓库文件，必须走独立 Issue / PR。

### 6.3 Oh-My-OpenAgent

Oh-My-OpenAgent 是协作增强层，不是 Huayan 制度本体。

推荐按其官方方式使用 `bunx` 调用安装器，而不是全局安装：

```bash
# OpenCode Ultimate edition
bunx omo install

# Codex CLI Light edition
bunx omo install --platform=codex
```

限制：

- 不得默认开启高自治模式。
- 不得默认启用 MCP、hooks、webhook、自动修复循环。
- 不得把 `.omo/` 输出当作 canonical 规范源。

### 6.4 CodeGraph

CodeGraph 是 Huayan 默认本地 Code Intelligence / Impact Analysis 适配器。

默认用途：

- 本地代码知识图谱。
- 标准 C++ 后台业务、Runtime 核心、CMake、协议适配、数据链路影响面初筛。
- 跨目录引用、调用关系、重构风险辅助分析。

初始化：

```bash
# 安装 CodeGraph CLI 后，在 Huayan 仓库根目录执行
codegraph init -i

# 再次自检
python tools/ai-governance/check_local_ai_tooling.py --strict-codegraph
```

边界：

- `.codegraph/` 是本地索引和缓存，不得提交。
- CodeGraph 输出只是辅助线索，不是验证证据或项目事实源。
- QML import、binding、signal handler、qrc 路径和 Qt runtime 行为不得仅凭 CodeGraph 判断。
- CodeGraph MCP、外部服务、联网、写配置、hooks/webhook 仍需 Owner Gate。

---

## 7. Agent 自初始化 Prompt

在仓库根目录启动 AI 工具后，开发人员粘贴以下 Prompt：

```text
你现在接手 Huayan 项目。

请先不要修改代码。
请按项目规范完成自初始化：

1. 读取 AGENTS.md。
2. 读取 .agents/README.md 和 .agents/rules/。
3. 读取 docs/05-ai-project-os/README.md 或 README_CN.md。
4. 读取 docs/05-ai-project-os/ai-project-os-core.md。
5. 读取 docs/05-ai-project-os/huayan-implementation-profile.md。
6. 读取 docs/05-ai-project-os/standard-cpp-backend-architecture.md。
7. 读取 docs/05-ai-project-os/tool-adapter-policy.md。
8. 读取 docs/05-ai-project-os/tool-adapter-registry.md。
9. 读取 docs/05-ai-project-os/tool-adapter-operation-playbook.md。
10. 读取 docs/05-ai-project-os/agent-handoff-index.md。

完成后，请用中文输出：
- 你理解的 Huayan 项目定位。
- 当前固定技术主线。
- GitHub Issue / PR 工作流。
- Owner Gate 触发条件。
- 标准 C++ 后台业务与 QML / Runtime Shell 的边界。
- CodeGraph 在 Huayan 中的默认用途和禁止边界。
- 你接下来需要我提供哪个 GitHub Issue 号。

在我提供 Issue 号前，不要创建分支，不要修改文件，不要运行高风险命令。
```

---

## 8. 开始一个任务

开发人员提供 Issue 号后，Agent 应执行：

```text
读取 Issue
  -> 判断是否 Atomic Task
  -> 判断是否需要 Owner Gate
  -> 读取相关规范
  -> CodeGraph 本地只读影响面分析（涉及源码影响面时）
  -> 回写执行计划
  -> 创建独立分支
  -> 执行修改
  -> 本地验证
  -> 创建 PR
  -> 回写验证结果
```

推荐开发人员对 AI 说：

```text
请接手 GitHub Issue #<编号>。
先读取 Issue 和相关规范，判断是否可直接开发。
如果涉及源码影响面，请先用 CodeGraph 做本地只读影响面辅助分析，并把结论作为辅助线索回写。
如果可以，回写计划、创建分支并执行；如果需要 Owner Gate，请先说明原因，不要继续修改。
```

---

## 9. 本地验证命令

常规验证：

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
cd build && ctest --output-on-failure
```

编码检查：

```bash
python tools/ai-governance/check_text_encoding.py
```

V0.1 快速验证：

```bash
python tools/validation/validate_v0_1.py --build-dir build
```

---

## 10. 禁止默认启用

本地 AI 工具部署完成后，仍然禁止默认启用：

1. MCP 服务，包括 CodeGraph MCP。
2. hooks / webhook。
3. 外部 Skill Pack。
4. 自动修复循环。
5. 自动提交、自动合并、自动关闭 Issue。
6. 任何包含凭据、令牌、客户数据或生产配置的能力。
7. 将 `.codegraph/`、工具索引、缓存或本地路径状态提交到仓库。

这些能力必须单独走 Owner Gate 和 Issue / PR。

---

## 11. 成功标准

一个新开发人员完成本文后，应达到：

1. 本地 AI 工具自检可以运行。
2. 本地可以启动至少一种 AI coding 工具。
3. CodeGraph CLI 与 `.codegraph/` 本地索引就绪，或已明确记录缺失原因和降级方案。
4. AI 可以根据 Huayan 仓库内规范完成自初始化。
5. AI 能正确说明 Huayan 不是单纯 SCADA/HMI 页面项目。
6. AI 能正确说明 Qt/QML + 标准 C++ 后台业务 / 领域运行时 + CMake 主线。
7. AI 能正确说明 GitHub Issue / PR 是当前事实源。
8. AI 能正确说明 Owner Gate 边界。
9. AI 能正确说明 CodeGraph 是默认本地只读代码理解能力，不是验证证据或事实源。
10. AI 能开始处理一个明确的 GitHub Issue，而不是在聊天中自由发挥。
