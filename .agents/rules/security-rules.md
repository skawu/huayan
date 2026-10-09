# 安全、Git、测试与依赖规则

本规则适用于全部任务 route。根 `AGENTS.md` 规定全局红线，`.agents/registry.json` 规定任务需要加载的安全检查和 Owner Gate。

## 凭据与数据

- 禁止提交或输出 API 密钥、Token、证书、密码、生产配置、客户数据和现场专有拓扑。
- 禁止在日志、截图、录屏、测试制品、PR 正文或评论中泄露凭据和敏感路径。
- 测试占位符必须明确标记，不得使用看似真实的生产凭据。

## 代码安全

- 传入 shell、数据库、路径或协议命令的外部输入必须验证、规范化或参数化，防止命令注入、SQL 注入和路径遍历。
- 文件读写必须限制在批准范围，不得信任用户提供的相对路径或符号链接结果。
- 不得删除日志、断言、测试、校验或错误处理来掩盖失败。

## Git 操作红线

> 本节是项目级制度事实。工具运行期护栏只能补充，不能放宽。

- **禁止强制推送**：`git push --force`、`git push -f` 及等价历史覆盖操作一律禁止。
- **禁止直推受保护分支**：禁止直接向 `main`、`master`、release、stable 或其他受保护分支推送；变更必须走独立任务分支和 PR。
- **禁止自动清理工作区**：`git clean` 不得由 Agent 自动执行。
- **破坏性重置需明确批准**：`git reset --hard` 默认停止；仅在任务明确授权、已确认无未保存改动且目标为已核验远端跟踪分支时才可执行。
- **丢弃改动需确认**：`git checkout -- <文件>`、`git checkout .`、`git restore` 的丢弃形式以及从提交覆盖文件会不可逆丢失改动，必须先确认；合并/变基冲突中已明确选择 ours/theirs 的单文件裁决除外。
- **普通分支切换可执行**：创建或切换独立任务分支可以自动执行；存在未提交冲突、共享分支风险或远端历史歧义时必须停止。
- **PR 合并命令不等于合并权限**：即使工具支持 `gh pr merge` 或 API merge，也只有持有该任务 merge Authority 的 canonical Owner 才可执行；Executor、Reviewer 或运行实例不会因工具能力自动获得 merge Authority。

## 测试与验证红线

- 不得为让构建或测试通过而删除、跳过、忽略、禁用测试，或删除/弱化断言、错误处理和日志。
- 不得修改被测代码使其“恰好通过”而不解决真实缺陷，例如吞异常、扩大容差或取消失败关闭。
- 构建/测试失败必须修复根因；若测试本身过时或错误，应建立明确任务并获得相应裁决后调整。
- 失败必须分类为本次回归、既存缺陷、环境问题或基础设施问题，并附证据；不得含混写“与本次无关”。
- 无法运行的验证必须标记 `NOT-RUN`，不能伪造 PASS 或 Ready。
- **治理 Checker 副作用红线**：`tools/ai-governance/` 下承担强制门禁的 deterministic checker 必须只读；不得写入工作树，不得生成 `__pycache__` / `.pyc`，并必须由测试对完整 fixture tree 的相对路径与 SHA256 前后快照进行零写入验证。
- 当前 development-phase Human 决策允许把构建/测试/运行验证后置到统一本地验证阶段；这只改变时序，不允许伪造 PASS、削弱测试或在 release/tag/Freeze 前遗留未结清验证债务。

## 外部访问与权限

以下事项必须经过 Owner Gate，并在 GitHub Issue/PR 中留下明确批准记录：

- MCP、Webhook、hooks、外部 Skill/Plugin；
- 新网络权限、第三方 API、云端上下文或遥测；
- 自托管 Runner、生产访问或客户环境访问；
- 凭据配置、Secret 使用范围和自动执行策略；
- 自动合并、自动关闭 Issue、自动发布或可改写共享历史的操作。

未获批准时只能审计、提出方案或记录阻断，不得默认启用。

## 依赖与许可证

- 禁止引入 GPL-only 或 Commercial-only 依赖。
- 新依赖必须记录来源、版本、许可证、离线可用性、供应链风险和引入方式。
- 第三方内容通过受控 wrapper、submodule、vendored source 或显式离线制品进入；不得在正常构建中默认联网下载。
- 许可证不清晰、无 LICENSE、需要凭据或会上传代码上下文的外部工具必须阻断并提交 Owner Gate。

## 验证与回写

- 安全检查结果必须关联当前 Issue/PR 和实际 diff。
- 发现真实凭据时不得在评论中复述，应立即停止、最小化暴露并请求人工处置。
- 安全失败不得被降级为普通警告或“与本次无关”。

## 附录 A：`EXECUTOR.DEVELOPER` 明确禁止能力

除非 Human/Project Owner 对不可逆/外部文件系统动作作出明确裁决，且对应 bounded mechanical action 已由 canonical Assignment 明确授权，`EXECUTOR.DEVELOPER` 禁止：

- 修改 Owner-owned Work Control、Disposition、Acceptance、Completion；
- 发布 Owner decision / Review / Acceptance；
- 新建、关闭、重开 Issue，除非 Assignment 明确把纯机械 lifecycle mutation 作为有界动作且不包含 Owner 语义裁决；
- 新建/替换 PR 或决定 merge，除非 Assignment 明确授权纯机械 PR creation，merge 决策仍归 Owner；
- 改任务优先级、依赖、Owner Gate、scope、round、dispatch；
- 绕过 canonical Task Pool / Claim / Assignment 自行扫描并消费工作；
- 代替 Owner 做 package 归属、产品/架构/交付/工程/质量/体验决策；
- 创建 worktree、secondary clone、repo copy、temp repo、recovery/forensic/validation/task-specific repository，除非上位 Human physical-root policy 明确允许；
- 在 Human-authorized workspace 外创建 ADS evidence/log/report/diagnostic/recovery 文件；
- 用 stash/local patch 作为普通任务隔离机制；
- force-push、rebase 他人 active carrier、替换 canonical branch；
- 自行生成第二套 queue / scheduler / Claim DB / Result Store / Owner FSM；
- 在 workspace 损坏时自行“修复”成新 clone、新目录或备份副本；
- 根据运行位置、客户端、模型、供应商、工具能力或 runtime instance ID 自我改变角色。

即使 Assignment 错误包含超出 Executor Profile 的 Authority 或文件系统授权，`EXECUTOR.DEVELOPER` 也必须以根契约、Role Catalog/Manifest 与 Human allow-set 为上位 Authority fail-closed；Assignment 不能扩大 Human 未授予的 semantic Role Authority 或 physical-root Authority。

若执行中发现超出 Assignment 的问题：

- 能在原范围内完成的 bounded mechanical correction：继续完成；
- 超出范围或需要 Owner Authority：停止该部分，返回**事实 + 最小建议**给 Owner；
- 不得自己扩 scope、另领任务或创建新的本地执行环境。

`runtime_instance_id` / `agent_id` 只标识运行实例；它们不得替代 `executor_profile`，也不能被解释成新的角色。
