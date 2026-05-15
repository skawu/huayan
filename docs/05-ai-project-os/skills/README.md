# Huayan deepseek-tui Skill Pack

本目录保存 Huayan 项目专用 deepseek-tui Skill 的仓库审查版本。

目标：让 deepseek-tui / 本地 AI Worker 在 Huayan 项目中具备一致的任务来源、执行边界、Owner Gate、构建验证、PR 审查与回写规范。

## 使用原则

1. GitHub Issue / PR 是事实源，聊天不是事实源。
2. Skill 只定义 Huayan 项目行为规则，不允许绕过 GitHub、Owner Gate 或 PR 审查。
3. Skill 必须通过 PR 审查后才能同步到本机 `~/.deepseek/skills/`。
4. 第一阶段禁止 YOLO 模式；Plan 模式允许，Agent 模式必须受审批与工作区边界限制。
5. 不允许 Skill 要求自动 push main、自动 merge PR、自动删除分支、自动关闭大量 Issue、读取或泄露 Secret。
6. 所有执行结果必须回写 GitHub Issue / PR，聊天只同步：状态、对象、下一步。

## 第一批 Skill

- `huayan-ai-project-os`：AI 项目开发总规范。
- `huayan-owner-gate`：Owner Gate 触发与停止规则。
- `huayan-github-task-pool`：GitHub 任务池领取与回写规则。
- `huayan-qt-build-verify`：Qt/QML 构建与验证规则。
- `huayan-qml-cpp-style`：QML / C++ 风格与不可漂移约束。
- `huayan-pr-review`：PR 审查规则。
- `huayan-ci-triage`：CI / 构建失败归因规则。
- `huayan-product-planner`：产品规划与任务拆分辅助规则。

## 本机同步建议

Windows PowerShell 示例：

```powershell
$repoSkills = "F:\workspace\scada\huayan\docs\05-ai-project-os\skills"
$userSkills = "$env:USERPROFILE\.deepseek\skills"
New-Item -ItemType Directory -Force $userSkills | Out-Null
Copy-Item -Recurse -Force "$repoSkills\huayan-*" $userSkills
```

同步后，deepseek-tui 应优先使用这些 Huayan 专用 Skill，不使用未知来源第三方 Skill。
