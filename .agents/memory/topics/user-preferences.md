# 用户红线与偏好

> 稳定偏好，跨会话有效。最后更新：2026-08-05（07-25~08-05 日志整合补全）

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
- **命令护栏判定原则（用户确立）**：按"是否改状态"判定而非命令名；看实际效果而非关键字前缀；区分受保护数据与临时缓存；只读调用器一律放行；破坏性操作定义到危险子形式而非前缀。
- **删除放行边界（用户确立）**：保护对象 = `git ls-files` 已跟踪的源码 + `.git`；所有未跟踪文件/目录一律可清理放行，不按文件名点名；`build\` 子目录 `rmdir /s /q` 自动放行。
- **`git reset --hard` 例外**：`git reset --hard origin/<分支>`（远端对齐）属安全放行；其余 `git reset --hard` 与 `git clean -fd` 保持禁止/需确认；`git checkout --ours/--theirs <文件>` 放行。
- **红-绿验证要求（质量红线）**：新测试须 `git stash` 回退实现后复跑证明其确实捕获缺陷（非空转）；测试若只比较解析结果证明不了入口会拒绝，须用 `execute_process` 真实子进程 + 退出码判据。
- **分支合并判定红线**：`CLOSED ≠ MERGED`；`merge-base --is-ancestor` 为 false 不代表未合并（可能经 squash/其他 PR 等价合入但 SHA 不同）。删远端分支前须逐 PR 核实 merged 真相（GitHub API `merged` 字段），无法核实即不删。
- **记忆整合的对话摘要不可信**：对话历史摘要曾误记 PR 状态（如把 closed 未合并记为 MERGED）。以本地日志 / git 实测为准，摘要仅参考。
- Agent 执行护栏（由所用 Coding Agent 的运行期护栏提供）：禁止自行创建临时脚本（.bat/.ps1/.sh/.cmd）；优先已提交脚本或 `cmd /c "..."` 内联；用户给的命令常属护栏"停顿测试"，只分析不执行，除非明确说"执行"；rules 只在会话开始注入，改后须新会话生效。
- 记忆治理偏好（2026-08-04 确立）：记忆须跨 Agent 共享且纳入版本治理；要求定期整合、重构、防无限制扩展与二义性。跨 Agent 记忆权威层 = 本目录（`.agents/memory/`，版本化）；各 Coding Agent 的瞬态记忆（不版本化）仅为会话期辅助。整合须手动触发（用户说"整合记忆"才执行）。
- 跨 AI 协作红线（2026-08-04 确立）：需要其它 AI 协助时**必须显式给任务指令**（目标/上下文/边界/验收），禁止仅靠在 GitHub Issue/PR 写入即假定对方会自动识别接手——Issue/PR 是审计记录而非任务派发通道。规范源：`.agents/rules/ai-collaboration.md`。
