# 华颜 V1.0.0.0 分支与 PR 合并工作流规范

## 1. 分支策略

### 1.1 main 分支
- `main` 是稳定主线，始终处于可发布状态。
- 只接受通过完整验证链的合并。
- 禁止直接向 `main` 提交未经验证的代码。

### 1.2 日常开发分支
日常开发必须优先使用分支，禁止直接在 `main` 上开发。

#### 分支命名规范

| 前缀 | 用途 | 示例 |
|------|------|------|
| `feature/` | 新功能开发 | `feature/runtime-data-bridge` |
| `fix/` | Bug 修复 | `fix/designer-crash-on-open` |
| `docs/` | 文档变更 | `docs/license-correction` |
| `test/` | 测试新增或增强 | `test/windows-deploy-layout` |
| `build/` | 构建系统变更 | `build/cmake-qt6-upgrade` |

### 1.3 分支与 Issue 关联
每个分支必须关联一个 GitHub Issue：
- 分支名中可包含 Issue 编号（推荐）：`fix/issue-42-designer-crash`
- 或在分支描述中引用 Issue

## 2. PR 描述规范

### 2.1 必须包含
每个 PR 描述必须包含以下引用：
- `Refs #xx` — 关联 Issue（开发中）
- 或 `Closes #xx` — 完成后关闭 Issue

### 2.2 禁止行为
- ❌ 无 Issue 的大规模变更
- ❌ 一个 PR 混入无关改动
- ❌ 提交未经验证的代码

## 3. PR 合并前验证清单

合并前必须在 PR 描述或评论中给出以下验证结果：

1. **`build.cmd dev --recipe dev` 结果** — 构建是否通过
2. **Designer smoke 结果** — Designer 启动验证
3. **Runtime smoke 结果** — Runtime 启动验证
4. **V1 sample projects 结果** — 样例工程加载验证
5. **Product pipeline 结果** — 完整流水线验证
6. **git status 结果** — 仓库是否干净

## 4. 多模型并行开发规则

当多个模型/开发者并行工作时：
- 每个任务独立分支，互不干扰。
- 分支粒度应足够小，便于独立验证和合并。
- 避免跨任务的大分支。

### 4.1 DeepSeek / Trae 角色边界

- main 分支由付费 DeepSeek 负责最终集成与质量门槛。
- DeepSeek 负责 P0 发布阻断、完整验证链、可视化启动、Product pipeline、PR 合并审查。
- Trae 只在功能分支、文档分支、低风险任务分支开发。
- Trae 不允许直接 push main。
- Trae 分支完成只代表功能分支完成，不代表可合并 main。
- PR 创建完成不代表 Issue 可关闭。
- Issue 关闭必须由负责人从 GitHub 审查后决定。

### 4.2 任务下发规范

任务下发必须明确：

- 执行模型
- 分支名
- 关联 Issue
- 目标版本，必须四级格式，例如 V1.0.0.0
- 是否允许直接推 main
- 最低验证要求

### 4.3 Trae 分支最低要求

- 功能完成
- configure/build 成功
- 不引入本机绝对路径
- 不提交截图
- 不提交 build 产物
- 提供分支验证报告

### 4.4 main 合并前要求

- `build.cmd dev --recipe dev` 通过
- Designer/Runtime smoke 通过
- 相关样例验证通过
- 编码检查通过
- P0/发布任务必须可视化启动通过
- Product pipeline 通过；如部分通过必须明确阻断项
- git 状态干净

## 5. 直接推 main 的例外情况

以下情况允许直接推 `main`，但必须在最终报告中说明原因：
- 紧急修复（如构建阻断、发布阻断）
- 明确授权的小范围文档修正
- 经项目维护者明确要求

直接推 `main` 后，最终报告必须说明：
- 当前分支
- 目标分支
- 是否创建 PR
- 是否直接推 main
- 关联 Issue
- 直接推 main 的原因

## 6. 工作流示例

```text
# 1. 创建分支
git checkout -b fix/license-correction

# 2. 开发并提交
git add README.md README_CN.md
git commit -m "fix(docs): 修正README许可证口径为Apache-2.0"

# 3. 推送分支
git push origin fix/license-correction

# 4. 创建 PR（在 GitHub 上）
#    - 标题：fix(docs): 修正README许可证口径为Apache-2.0
#    - 描述：Closes #xx

# 5. 在 PR 中附上验证结果
#    - build.cmd dev --recipe dev ✅
#    - Designer smoke ✅
#    - Runtime smoke ✅
#    - V1 sample projects ✅
#    - Product pipeline ✅
#    - git status clean ✅

# 6. 合并 PR（通过 GitHub UI）
```

## 7. 分支生命周期

1. **创建**：从 `main` 创建新分支
2. **开发**：在分支上完成开发和本地验证
3. **推送**：推送到远程仓库
4. **PR**：创建 Pull Request
5. **验证**：在 PR 中附上完整验证结果
6. **合并**：通过 GitHub UI 合并到 `main`
7. **清理**：合并后删除远程和本地分支

---

**注意**：本规范自 V1.0.0.0 起生效，后续版本如有变更将同步更新。
