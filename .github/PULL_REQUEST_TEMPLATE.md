## PR 描述

<!-- AI Agent / Worker 创建 PR 时必须填写以下所有字段。缺少字段的 PR 将被 Governance Check 拦截。 -->

### 关联 Issue

Refs #<number>

### 执行角色

<!-- 例如：Huayan AI Development Worker (DeepSeek TUI) -->

### 变更范围

<!-- 列出具体变更的文件和内容 -->

### 不做范围

<!-- 明确哪些不在本次变更范围内 -->

### DoD Gate

- [ ] PR 关联 GitHub Issue。
- [ ] 变更范围与 Issue 一致。
- [ ] 不做范围未被违反。
- [ ] 未修改 Qt / QML / C++ / CMake 业务代码（如适用）。
- [ ] 所有变更文件通过文本编码检查。

### Owner Review Gate

- [ ] 是否需要 Project Owner 裁决：是 / 否
- [ ] 如需要，Owner Gate 是否已获裁决：是 / 否
- [ ] 是否修改业务代码：是 / 否
- [ ] 是否影响 V1.0.0.0：是 / 否

### 验证

- **验证命令**：
<!-- 例如：git diff --check / python tools/ai-governance/check_text_encoding.py / pwsh tools/product/Invoke-V1Build.ps1 -->

- **验证结果**：
<!-- 粘贴验证命令的实际输出 -->

- **CI 状态**：
<!-- CI run 链接及状态 -->

### 完成定义

- **merged-main 完成口径**：`Issue completed = PR merged-main + source branch deleted or keep reason written`

### 源分支收口计划

<!-- merge 后删除源分支 / 保留理由与保留期限 -->

### 额外说明

<!-- 任何 Reviewer 或 Project Owner 需要注意的事项 -->
