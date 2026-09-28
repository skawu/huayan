# Git 与 Pull Request 治理规则

本规则细化根 `AGENTS.md` 的 GitHub 红线。任务路由、Skill 生命周期和 validation profile 以 `.agents/registry.json` 为机器事实源；破坏性 Git 操作的安全边界以 `.agents/rules/security-rules.md` 为准；角色语义由 #2944 与 `.agents/roles/**` 唯一定义。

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
- `feature/*` 从 fresh `develop` 创建，PR 目标为 `develop`。只有精确 delivery 已通过当前 development merge gate、PR 已 merged，且 merge result 是 current `develop` 的可证明 ancestor，才形成 `DEVELOPMENT_ACCEPTED`；ordinary development Work Goal / Issue 才允许形成 `DEVELOPMENT_COMPLETE`。
- feature/PR head、尚未合入 develop 的 review head 都只是候选，不能替代 Development Truth。
- `DEVELOPMENT_COMPLETE` 只说明该开发任务已经进入当前开发基线；它**不等于版本已发布**，也不解除其所属 release / milestone / version projection。
- 后续普通开发必须 fresh-read current `develop`；不得以 stale feature base 或 `main` 的旧发布快照替代当前开发事实。

### Level 2 — Release Truth / 发布事实

- **`main` 是最稳定发布基线和 release history。** 普通 feature PR 不得直接进入 `main`；`main` 只接收合法 `release/*` 和 approved `hotfix/*` 路径。
- `release/*` 从经过验收的 `develop` milestone/version candidate 创建并 PR 到 `main`；`hotfix/*` 从 fresh current `main` 创建并 PR 到 `main`。
- release/hotfix 的精确 accepted delivery 已 merge 且 merge result 是 current `main` 的可证明 ancestor 后，只形成 `RELEASE_ACCEPTED`。
- 对于声明需要发布 Tag 的版本/发布里程碑，只有在 current `main` 的 exact accepted release commit 上创建并 readback **immutable annotated Tag** 后，才能形成 `RELEASED`。
- Tag 不能替代 main inclusion；未进入 main 的 release head 不能打 completion/release Tag；Tag 也不能反向把未发布内容变成发布事实。
- release/hotfix 进入 `main` 后必须执行受控 `main -> develop` 同步，使 Development Truth 包含最新 Release Truth。

### Completion level 不得混淆

- `DEVELOPMENT_COMPLETE != RELEASED`。
- 普通 Atomic Task / feature Work Goal 可以在 develop 层闭环；版本、Release、要求发布 Tag 的 Milestone 必须在 main + Tag 层闭环。
- PR Review PASS / Owner Acceptance PASS 本身都不是 merge 事实。开发完成必须证明 develop inclusion；发布完成必须证明 main inclusion + required Tag readback。
- 如果无法判断当前工作要求的是 development-level 还是 release-level completion，必须 fail-closed 并由其 Accountable Owner Profile 明确 Work/Milestone 类型，不能默认升级或降级。

### ADS control-plane

- ADS 规则开发同样遵循双层事实：未合入 `develop` 的 feature/PR head 永远不是 Authority；已经 development-accepted 的 ADS 可作为开发期事实；V4.0 Freeze / release Authority 最终必须来自 release-grade accepted `main` + legal release/tag readback。
- 当前 #2772 Human development-phase override 将 NON_SOURCE canary 与 build/test/runtime proof 延后到统一本地验证阶段；这不改变 Development Truth 的 merge/inclusion 规则，也不允许在 deferred debt 未关闭时创建 release Tag 或宣布 Freeze。

## 仓库根目录硬门禁

- `tools/ai-governance/root-directory-manifest.json` 是 repository top-level directory 的唯一机器分类事实源；目录当前已经存在，不代表未来自动获准新增同级目录。
- 所有 Agent 默认**禁止新增 repository top-level directory**。确需新增时，当前 GitHub Issue 必须先有对应 Accountable Owner 对 **exact directory name + purpose** 的明确 Owner Gate，且同一变更必须同步更新 manifest；Agent、Reviewer 或工具不得自行批准。
- 临时、生成、测试、缓存和构建目录必须进入 manifest 已允许的既定位置或仓库工作区外；不得落到 repository root。不得通过脚本、CMake、Git 操作、工具 Adapter、`git add` 或其它间接方式绕过。
- manifest 外的 top-level directory 一律 hard fail；例如 `domain/`、`tmp-dir/` 不因局部实现方便、名称合理或已有相似代码而获得例外。
- `legacy-exception` 不是通用写入口：历史/归档目录不得成为 active Authority；需要违反该限制时必须有当前 Owner Gate 的明确证据。
- PR Review 必须检查 changed files 的首路径段；发现 manifest 外新增 root 或 legacy-exception 新增 active content 时，在修正前不得 Development Accept/merge。

## Pull Request

- PR 必须引用真实 GitHub Issue，并明确范围、非范围、变更文件、验证证据/验证债务、风险和 Owner Gate 状态。
- 实现任务默认先创建 Draft PR；source/function review 收敛后由持有对应 Authority 的 Owner 判断是否转 Ready。
- PR 不得因工具可调用 merge API 而自动获得合并资格；只有持有该任务 merge Authority 的 canonical Owner 才可裁决 merge。
- `EXECUTOR.DEVELOPER`、Reviewer、Worker/runtime instance 不会因 GitHub 权限、运行位置或模型获得 merge Authority。
- 不得以聊天、工具草稿、本地日志路径或 memory 替代 GitHub 正式回写。

## 审查

PR 审查使用 Registry 的 `review.pr` route。审查至少覆盖：

- Issue 与 diff 的范围映射；
- 无关变更和范围漂移；
- 验收标准与测试/验证计划；
- 已执行证据与 deferred verification debt；
- 文档、Schema、代码和 CMake 一致性；
- 安全、凭据、许可证和依赖边界；
- Qt/QML/CMake 合规；
- workflow 权限、Secret、Runner 和触发器（仅当本次 source scope 修改这些面时做静态审查；development merge 不以 CI runtime 红绿为 Gate）。

Reviewer 只给 finding、严重度和建议，不得借审查扩大实现范围、直接修改代码或自行获得 merge Authority。

## 合并后

- 只有授权 Owner 可以裁决合并。
- feature/ordinary task 合入 `develop` 后，只有在 development Review/Acceptance binding 与 develop ancestry 都可证明时，才允许记录 `DEVELOPMENT_COMPLETE`。
- release/hotfix 合入 `main` 后只能记录 `RELEASE_ACCEPTED`；若对应版本/里程碑要求发布 Tag，只有 deferred verification debt=0 且 immutable annotated Tag 在 exact main release commit 上创建/readback 后，才允许记录 `RELEASED`。
- `main -> develop` 同步是发布闭环的一部分；同步失败必须保持 release follow-up/blocker，不得把 develop 长期留在不含最新发布事实的状态。
- 合并后源分支按当前 branch lifecycle policy 安全处置；不可逆删除仍服从相应 Authority。
- Issue 完成记录必须包含 PR、development 验收结论、completion level、merge SHA、对应 develop/main inclusion 证据；Release/Milestone 还必须包含统一验证结论、Tag readback 和 main->develop sync 结果。

## CI 与验证

当前 Human development-phase 决策：

- GitHub CI/Actions/Checks **不是**功能开发 merge Gate；
- 当前阶段不为 CI-only failure、runner allocation、quota/billing 等基础设施状态投入功能开发资源，除非 Human 后续重新排序；
- build/test/runtime verification 统一后置为 `DEFERRED LOCAL VERIFICATION`；
- development PR 可在 exact-head source/function review、Scope/DoD 静态闭合、Owner development acceptance 与合法 Git Flow 满足后照常 merge；
- 后置验证不得伪造 PASS；统一验证发现失败时必须回流正式 remediation work；
- deferred verification debt 未清零前：**禁止 Tag、Release、ADS V4.0 Freeze**。

这项 Human 决策只改变验证时序，不放宽安全/Authority/Scope/单写者/Result binding 等语义规则。

## 附录 A：Git / workspace 边界

- Owner 根据 canonical Owner Profile 负责 branch / PR / lifecycle Authority；`EXECUTOR.DEVELOPER` 只在 Task Pool Claim 后生成的 bounded Assignment 指定 work context 内执行；
- Executor 是否允许创建 branch 由 Assignment/Git Flow policy 决定，不能因 Profile 或工具能力自行推断；
- **每个 mutable workspace/checkout/index/HEAD 同时只允许一个 source writer**；这不是对 Agent 总数或角色数的限制；
- Huayan reusable workspace 只允许 Human 明确授权的 physical roots；任何其它目录默认不是 ADS capacity；
- 任何角色使用本地 workspace 时都受 exact physical-root / single-writer / clean-baseline 规则约束；
- 任意数量 Agent 可以存在；只有当 Authority/context 不冲突且 source writer 使用不同 Human-authorized workspace 时，才允许并行 source mutation；
- 刷新 accepted control-plane 只允许 fetch/read plumbing，**不得为了获取新规范 merge/rebase/cherry-pick accepted branch 到任务分支**；
- terminal 后按当前 stage-aware policy recycle 到合法基线，证明 clean/no-fence 后才 AVAILABLE；
- unknown dirty state / wrong branch / divergent history / corrupt repo => fail-closed 并报告对应 Owner；
- 禁止 Agent/Owner ordinary path 创建未经 Human physical-root policy 授权的 worktree / secondary clone / repo copy / stash-as-isolation / recovery clone；
- merge/branch cleanup/ref disposition 由对应 Authority Owner 执行，或由其明确授权的 bounded mechanical Executor 执行后回归 Owner readback；
- 本地不可逆删除、重命名、覆盖 Human/UNKNOWN 文件必须有 exact Human approval。
