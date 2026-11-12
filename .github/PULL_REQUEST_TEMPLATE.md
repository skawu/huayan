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

### Atomic Task Gate

- [ ] Issue 已分类为 Atomic Task，或已获得治理授权。
- [ ] 目标单一，一个 PR 可完成。
- [ ] 前置依赖明确；无依赖写 none。
- [ ] 不跨模型 / Runtime / UI / 协议 / 部署多个层级。
- [ ] 如不是 Atomic Task，已回写 `needs-splitting`，本 PR 不继续扩大实现。

### Non-conflicting batch work

<!-- 若本 PR 是批量任务，必须填写；非批量任务写 N/A。 -->

- **Batch scope**：
- **File/section ownership**：
- **Conflict avoidance**：
- **Open PR overlap check**：
- **Mergeability check before merge**：

### DoD Gate

- [ ] PR 关联 GitHub Issue。
- [ ] 变更范围与 Issue 一致。
- [ ] 不做范围未被违反。
- [ ] 未修改 Qt / QML / C++ / CMake 业务代码（如适用）。
- [ ] 所有变更文件通过文本编码检查。

### 产品身份一致性（所有文案与交接摘要）

- [ ] Huayan 继续定义为「面向工业现场与工程交付的开源模型驱动工业应用平台」，未误用「Huayan SCADA/HMI」等旧称作为上位产品定位。
- [ ] SCADA/HMI 仅用于真实行业场景、传统系统对照或保留兼容的机器标识；对外内容、项目交接不以旧文件名或构建 target 推断产品定位。
- **检查结果**：`python tools/docs/check_product_identity.py`（未运行须注明 NOT VERIFIED）

### 文档治理不变量影响

- **是否影响 DOC-INV-01～DOC-INV-04**：否 / 是（列出编号）
- **影响说明**：
- **是否修改受 CODEOWNERS 保护的治理路径**：否 / 是
- **是否删除、跳过或弱化文档门禁**：否 / 是（“是”必须说明替代控制）

### 文档事实源与迁移影响

- **事实主题 / canonical topic**：
- **变更类型**：N/A / 新增 / 重写 / 迁移 / 合并 / 拆分 / 外置 / 归档 / 删除
- **旧路径与目标路径**：
- **迁移台账是否更新**：N/A / 是 / 否（说明原因）
- **机器源 / Schema 一致性验证**：
- **译文影响**：N/A / 无 / 有（列出语言和处理计划）

### 文档治理批准

- **文档治理负责人审查**：N/A / 待审 / 已通过
- **项目负责人批准**：N/A / 待审 / 已通过
- **批准证据**：PR Review / Issue 裁决链接
- **说明**：任何影响 DOC-INV-01～DOC-INV-04 或受控路径的变更，不得以自填“已通过”替代 CODEOWNERS 审查。

### Owner Review Gate

- [ ] 是否需要 Project Owner 裁决：是 / 否
- [ ] 如需要，Owner Gate 是否已获裁决：是 / 否
- [ ] 是否修改业务代码：是 / 否
- [ ] 是否影响当前目标版本：是 / 否

### 本地验证

- **验证命令**：
<!-- 例如：git diff --check / python tools/ai-governance/check_text_encoding.py / build.cmd dev --scope desktop-core / ./build.cmd verify --scope desktop-core -->

- **验证结果**：
<!-- 粘贴验证命令的实际输出；如无法执行，写 blocked / skip reason，不得伪造通过。 -->

### Actions / CI 分类

- **CI 状态**：
<!-- CI run 链接及状态；如无 CI 或 Actions 不可用，写 N/A。 -->

- **Actions 失败分类**：
<!-- N/A / quota-limited / ci-baseline-failure / environment-failure / code-failure -->

- **是否阻止合并**：
<!-- 只有 code-failure 默认阻止合并；其它类型需结合本地验证和 Owner 裁决。 -->

### 完成定义

- **merged-main 完成口径**：`Issue completed = PR merged-main + source branch deleted + result written back`

### 源分支收口计划

- **source branch**：
- **merge 后动作**：删除源分支
- **若无法删除**：必须创建或领取 branch-cleanup Atomic Task，并回写 GitHub

### 额外说明

<!-- 任何 Reviewer 或 Project Owner 需要注意的事项 -->
