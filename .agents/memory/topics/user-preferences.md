# 用户红线与偏好

> 稳定偏好，跨会话有效。最后更新：2026-08-04（自既有瞬态记忆整合迁入）

- 项目定位：模型驱动工业应用平台（禁用 "SCADA/HMI 为其展示形态之一" 等表述）。
- git 纪律：及时 add/commit/push；不在 main 直接提交；一分支一原子变更；任务完成后清理临时文件（`git status --ignored --porcelain` 扫；IDE 私有数据目录及 `.codegraph/`、`build/`、`services/*/config/` 不可删）。
- "禁止推送 main" = 禁止 `git push origin main`；经 Owner 裁决的 `gh pr merge` 允许。
- 编译质量：非第三方 warning/error 必须为 0。
- CodeGraph：代码变更后 `codegraph sync`；查符号优先用；内容检索用 `git --no-pager grep`（禁 search_content）。
- GitHub 代理：`git config --global http.https://github.com.proxy http://127.0.0.1:7890`。
- 可写范围：仅 `F:\workspace\scada\vscode\huayan` 可写；临时文件写 `%TEMP%` 或项目目录。
- 工作风格：前置确认 + 计划对齐后，自主连续推进至"开发+自测完成"再交付，中途不停。
- PR 评审：产出极简 6 要点速览（①关联 ②做了啥 ③改动面 ④红线自检 ⑤验证 ⑥建议），模板 `.agents/templates/pr-review-summary.md`。
- 本机 gh 令牌无 `statusCheckRollup` 权限，CI 绿需用户侧 Actions 确认。
- Agent 执行护栏（由所用 Coding Agent 的运行期护栏提供）：禁止自行创建临时脚本（.bat/.ps1/.sh/.cmd）；优先已提交脚本或 `cmd /c "..."` 内联；用户给的命令常属护栏"停顿测试"，只分析不执行，除非明确说"执行"；rules 只在会话开始注入，改后须新会话生效。
- 记忆治理偏好（2026-08-04 确立）：记忆须跨 Agent 共享且纳入版本治理；要求定期整合、重构、防无限制扩展与二义性。跨 Agent 记忆权威层 = 本目录（`.agents/memory/`，版本化）；各 Coding Agent 的瞬态记忆（不版本化）仅为会话期辅助。整合须手动触发（用户说"整合记忆"才执行）。
- 跨 AI 协作红线（2026-08-04 确立）：需要其它 AI 协助时**必须显式给任务指令**（目标/上下文/边界/验收），禁止仅靠在 GitHub Issue/PR 写入即假定对方会自动识别接手——Issue/PR 是审计记录而非任务派发通道。规范源：`.agents/rules/ai-collaboration.md`。
