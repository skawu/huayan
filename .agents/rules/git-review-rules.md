# Git 与 Pull Request 治理规则

本规则细化根 `AGENTS.md` 的 GitHub 红线。任务路由、Skill 生命周期和验证 profile 以 `.agents/registry.json` 为机器事实源；破坏性 Git 操作的安全边界以 `.agents/rules/security-rules.md` 为准。

## 分支

- 每个 Atomic Task 使用独立分支和独立 PR。
- 禁止直接修改或推送 `main`、release、stable 或受保护分支。
- 分支必须关联当前 Issue，建议格式：`<前缀>/<简短描述>-<Issue编号>`。

| 类型 | 前缀 |
|---|---|
| 新功能 | `feature/` |
| 修复 | `fix/` |
| 文档 | `docs/` |
| 测试 | `test/` |
| 构建 | `build/` |
| 普通维护 | `chore/` |

涉及 rebase、非快进更新、force-push、冲突或共享分支时，按 `branch-lifecycle` Skill 和安全 Rule 停止并回写风险；不得自行覆盖远端历史。

## 仓库根目录硬门禁

- `tools/ai-governance/root-directory-manifest.json` 是 repository top-level directory 的唯一机器分类事实源；目录当前已经存在，不代表未来自动获准新增同级目录。
- 所有 Agent 默认**禁止新增 repository top-level directory**。确需新增时，当前 GitHub Issue 必须先有 Project Owner 对 **exact directory name + purpose** 的明确 Owner Gate，且同一变更必须同步更新 manifest；Agent、Reviewer、PO Proxy 或工具不得自行批准。
- 临时、生成、测试、缓存和构建目录必须进入 manifest 已允许的既定位置或仓库工作区外；不得落到 repository root。不得通过脚本、CMake、Git 操作、工具 Adapter、`git add` 或其它间接方式绕过。
- manifest 外的 top-level directory 一律 hard fail；例如 `domain/`、`tmp-dir/` 不因局部实现方便、名称合理或已有相似代码而获得例外。
- `legacy-exception` 不是通用写入口：`architecture-blueprint/` 仅历史引用且不得新增 active content；`archive/` 仅 legacy quarantine，不得成为 active Authority；`logo/` 只允许迁出到 `assets/` 的收敛操作，不得新增内容。需要违反该限制时必须有当前 Owner Gate 的明确证据。
- PR Review 必须检查 changed files 的首路径段；发现 manifest 外新增 root 或 legacy-exception 新增 active content 时，在修正前不得 Ready/merge。

## Pull Request

- PR 必须引用真实 GitHub Issue，并明确范围、非范围、变更文件、验证证据、风险和 Owner Gate 状态。
- 实现任务默认先创建 Draft PR；验证和复核证据完整后再由授权角色判断是否转 Ready。
- PR 不得自动合并；Coding Agent、Review Agent 和普通 Worker 均无合并裁决权。
- 即使工具允许调用 merge API，也必须先有 PO Agent、PO Proxy 或 Owner 的明确裁决。
- 不得以聊天、工具草稿、本地日志路径或 memory 替代 GitHub 正式回写。

## 审查

PR 审查使用 Registry 的 `review.pr` route。审查至少覆盖：

- Issue 与 diff 的范围映射；
- 无关变更和范围漂移；
- 验收标准与测试覆盖；
- 验证证据及失败分类；
- 文档、Schema、代码和 CMake 一致性；
- 安全、凭据、许可证和依赖边界；
- Qt/QML/CMake 合规；
- workflow 权限、Secret、Runner 和触发器（如有修改）。

审查者只能给出 finding、严重度和建议，不得借审查扩大实现范围、直接修改代码或自行合并。

## 合并后

- 只有授权角色可以裁决合并。
- 合并后源分支必须安全删除；无法删除时创建 branch-cleanup Atomic Task。
- Issue 完成记录必须包含 PR、验证结论、合并状态和分支清理结果。

## CI 与验证

- 当前 route 的 validation profile 和任务验收标准决定最小充分验证。
- CI 状态不能替代本地验证，也不能被笼统归类为“与本次无关”。
- 失败必须分类为本次回归、既存缺陷、环境问题或基础设施问题，并附可复核证据。
- 未完成要求验证时不得声明 ready-for-merge。
