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

## Git Flow 双层事实与完成 Authority

Huayan 的 Git Flow 采用两级事实，不得把 `develop` 降格为普通临时候选，也不得把 `main` 当作日常 feature 集成分支。

### Level 1 — Development Truth / 开发事实

- **`develop` 是常态开发集成基线，是下一版本开发中的当前真实状态。** 普通 feature、修复、文档、测试和工程改动在 Git Flow 激活后都以 fresh current `develop` 作为开发 diff / integration baseline。
- `feature/*` 从 fresh `develop` 创建，PR 目标为 `develop`。只有精确 delivery 已通过要求的 Review / Acceptance、PR 已 merged，且 merge result 是 current `develop` 的可证明 ancestor，才形成 `DEVELOPMENT_ACCEPTED`；ordinary development Work Goal / Issue 才允许形成 `DEVELOPMENT_COMPLETE`。
- feature/PR head、尚未合入 develop 的 review head 都只是候选，不能替代 Development Truth。
- `DEVELOPMENT_COMPLETE` 只说明该开发任务已经进入当前开发基线；它**不等于版本已发布**，也不解除其所属 release / milestone / version projection。
- 后续普通开发必须 fresh-read current `develop`；不得以 stale feature base 或 `main` 的旧发布快照替代当前开发事实。

### Level 2 — Release Truth / 发布事实

- **`main` 是最稳定发布基线和 release history。** 普通 feature PR 不得直接进入 `main`；`main` 只接收合法 `release/*` 和 approved `hotfix/*` 路径。
- `release/*` 从经过验收的 `develop` milestone/version candidate 创建并 PR 到 `main`；`hotfix/*` 从 fresh current `main` 创建并 PR 到 `main`。
- release/hotfix 的精确 accepted delivery 已 merge 且 merge result 是 current `main` 的可证明 ancestor后，只形成 `RELEASE_ACCEPTED`。
- 对于声明需要发布 Tag 的版本/发布里程碑，只有在 current `main` 的 exact accepted release commit 上创建并 readback **immutable annotated Tag** 后，才能形成 `RELEASED`。
- Tag 不能替代 main inclusion；未进入 main 的 release head 不能打 completion/release Tag；Tag 也不能反向把未发布内容变成发布事实。
- release/hotfix 进入 `main` 后必须执行受控 `main -> develop` 同步，使 Development Truth 包含最新 Release Truth。

### Completion level 不得混淆

- `DEVELOPMENT_COMPLETE != RELEASED`。
- 普通 Atomic Task / feature Work Goal 可以在 develop 层闭环；版本、Release、要求发布 Tag 的 Milestone 必须在 main + Tag 层闭环。
- PR Review PASS / HR-05 Acceptance PASS 本身都不是 merge 事实。开发完成必须证明 develop inclusion；发布完成必须证明 main inclusion + required Tag readback。
- 如果无法判断当前工作要求的是 development-level 还是 release-level completion，必须 fail-closed 并由其 Primary Responsible Role 明确 Work/Milestone 类型，不能默认升级或降级。

### ADS control-plane

- ADS 规则开发同样遵循双层事实：未合入 `develop` 的 feature/PR head 永远不是 Authority；已经 development-accepted 的 ADS 可作为开发期事实；V4.0 Freeze / release Authority 最终必须来自 `main` + `ads-v4.0` annotated Tag。
- 在 F28 #2812 完成 Git Flow activation 前，仓库尚未建立完整 develop 运行面，因此现行运行时继续使用已接受的 `origin/main` 控制面；F28 必须建立**一个** maintained stage-aware selector 后，才能启用 development control-plane projection。不得从任意 repository default branch、workspace 或模型推断 Authority level。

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
- feature/ordinary task 合入 `develop` 后，只有在 Review/Acceptance binding 与 develop ancestry 都可证明时，才允许记录 `DEVELOPMENT_COMPLETE`。
- release/hotfix 合入 `main` 后只能记录 `RELEASE_ACCEPTED`；若对应版本/里程碑要求发布 Tag，只有 immutable annotated Tag 在 exact main release commit 上创建并 readback 后，才允许记录 `RELEASED`。
- `main -> develop` 同步是发布闭环的一部分；同步失败必须保持 release follow-up/blocker，不得把 develop 长期留在不含最新发布事实的状态。
- 合并后源分支必须安全删除；无法删除时创建 branch-cleanup Atomic Task。
- Issue 完成记录必须包含 PR、验证结论、completion level、merge SHA、对应 develop/main inclusion 证据；Release/Milestone 还必须包含 Tag readback 和 main->develop sync 结果。

## CI 与验证

- 当前 route 的 validation profile 和任务验收标准决定最小充分验证。
- CI 状态不能替代本地验证，也不能被笼统归类为“与本次无关”。
- 失败必须分类为本次回归、既存缺陷、环境问题或基础设施问题，并附可复核证据。
- 未完成要求验证时不得声明 ready-for-merge。

## 附录 A：Git / workspace 边界（原 `AGENTS.md` §8 全文；#2745 D81-c 下沉）

## 8. Git / workspace 边界

- Owner 根据自己的 ADS Role 负责 canonical branch / PR / lifecycle Authority；HR-DEV-01 只在 execution packet 指定的 branch 临时工作；
- 默认不允许 HR-DEV-01 创建 branch；Owner 可通过 GitHub 直接准备远端 branch；
- **每个 mutable workspace/checkout/index/HEAD 同时只允许一个 source writer**；这不是对 Agent 总数或角色数的限制；
- Huayan reusable workspace 仅限 `[LOCAL_ONLY_HUMAN_AUTHORIZED_WORKSPACE]` 与 `[LOCAL_ONLY_HUMAN_AUTHORIZED_WORKSPACE]`；任何其他 `huayan*` 目录默认不是 ADS capacity；
- 任何角色使用本地 workspace 时都受 exact physical-root / single-writer / clean-baseline 规则约束；
- 任意数量 Agent 可以存在；只有当 Authority/context 不冲突且 source writer 使用不同 Human-authorized workspace 时，才允许并行 source mutation；
- 刷新 accepted control-plane 只允许 fetch/read plumbing，**不得为了获取新规范 merge/rebase/cherry-pick main 到任务分支**；
- terminal 后必须回到 local main 并 FF-only 对齐 accepted origin/main，证明 clean/no-fence 后才 AVAILABLE；
- unknown dirty state / wrong branch / divergent history / corrupt repo => fail-closed并报告对应 Owner；
- 禁止 Agent/Owner 普通路径创建 worktree / secondary clone / repo copy / stash-as-isolation / recovery clone；
- merge/branch cleanup/ref disposition由对应 Authority Owner执行，或由其明确授权的 mechanical executor执行后回归 Owner readback；
- 本地不可逆删除、重命名、覆盖 Human/UNKNOWN 文件必须有 exact Human approval。
