# Huayan 项目审计制度

> Status: canonical  
> Target version: V1.1.0.0  
> Scope: AI 全项目开发、PR 合并、Issue 任务池、事故处理、Epic 收口、发布准备  

---

## 1. 目的

本制度用于规范 Huayan 全 AI 开发项目中的审计触发、审计层级、审计范围、输出要求和归档规则。

Huayan 的审计不是事后写报告，而是项目刹车系统。它必须用于约束 AI 执行、控制 PR 合并、重排任务池、处理事故、收口 Epic 和判断版本是否可以发布。

## 2. 总原则

1. GitHub 当前状态是事实源。
2. merged-main 才算完成。
3. 所有重大审计不得只停留在聊天记录中。
4. L3 及以上审计必须归档到 `docs/07-audits/`。
5. 审计结论如产生执行任务，必须进入 GitHub Issue 任务池。
6. 审计发现 P0 阻断时，应暂停相关 PR 合并和非必要扩展。
7. 审计报告不得修改 Qt/QML/C++ 业务代码，除非该审计明确授权修复。
8. 审计应区分事实、判断、风险、建议和待执行动作。

## 3. 审计层级总览

| 层级 | 审计名称 | 触发场景 | 输出 |
| --- | --- | --- | --- |
| L0 | 单点变更审查 | 小改动、小文档、小修复 | PR comment / 简短结论 |
| L1 | PR 合并门禁审计 | 任意 PR 准备合并 | PR Merge Gate 结论 |
| L2 | Issue / 分支 / 状态审计 | 任务池混乱、分支残留、状态不同步 | 审计报告或治理清单 |
| L3 | 专项事故审计 | 乱码、CI 失败、误合并、回归、启动失败 | `docs/07-audits/*.md` |
| L4 | Epic / 阶段收口审计 | Epic 或阶段准备宣布完成 | Epic closeout audit |
| L5 | 项目治理与交付总审计 | 项目跑偏、负责人收不住、优先级失衡 | full project audit |
| L6 | 发布 / 投产级审计 | release、客户演示、现场试点 | release readiness audit |

## 4. L0：单点变更审查

### 触发条件

- 修改错别字。
- 补小段文档。
- 修复单个 QML 显示问题。
- 修复单个测试断言。
- 给 Issue 或 PR 增加少量说明。

### 审计内容

1. 是否符合当前 Issue 范围。
2. 是否误改无关文件。
3. 是否破坏中文编码。
4. 是否需要测试。
5. 是否可以进入 PR。

### 输出要求

通常只需 PR comment 或聊天结论，不需要归档。

## 5. L1：PR 合并门禁审计

### 触发条件

任意 PR 准备进入 ready-to-merge 或合并 main 前，必须执行 L1。

### 审计内容

1. PR 是否关联 GitHub Issue。
2. 是否符合目标版本。
3. changed files 是否在范围内。
4. 是否误改业务代码、文档、workflow 或配置。
5. CI 是否全部 completed 且 success。
6. 分支是否 behind 0。
7. PR 是否 mergeable。
8. 是否需要 GUI 宿主机验收。
9. 是否需要 Owner Review。
10. 是否满足 merged-main 完成口径。

### Huayan 特殊门禁

- docs PR：必须通过 Text Encoding Check。
- AI 治理 PR：必须包含 Source Issue、AI Execution、DoD Gate 或说明。
- Runtime PR：必须提供 Runtime smoke 或等价验证。
- Designer PR：必须提供 Designer smoke 或等价验证。
- workflow PR：必须说明权限边界，尤其是 `pull_request_target`。

### 输出模板

```text
PR Merge Gate Review
- PR:
- Source Issue:
- Changed files:
- CI:
- Behind:
- Mergeable:
- GUI validation:
- Owner review:
- Risk:
- Decision: ready-to-merge / blocked / request changes
```

## 6. L2：Issue / 分支 / 状态审计

### 触发条件

- open Issue 数量增长明显。
- P0 / P1 / P2 混乱。
- 存在重复 Issue。
- 旧版本 target 仍 open。
- 分支残留或 stale。
- current-state 与 GitHub 不一致。
- 新 AI 接手容易误判。

### 审计内容

#### Issue 审计

1. open Issue 总数。
2. P0 / P1 / P2 分布。
3. duplicate / stale / superseded 候选。
4. target version 是否过期。
5. 是否缺少验收标准。
6. 是否缺少 Epic 归属。
7. 是否存在聊天驱动但未入池任务。

#### 分支审计

1. 当前 remote branches。
2. ahead / behind。
3. 是否有 open PR。
4. 是否已被 main 吸收。
5. 是否应删除、rebase、关闭或重建。

#### 状态审计

1. `docs/00-project/current-state.md` 是否准确。
2. `.ai-project` source-of-truth 是否准确。
3. README 与 current-state 是否一致。
4. open PR / open Issue / latest main 是否被同步。

### 输出要求

可输出治理清单，也可归档到 `docs/07-audits/`。

## 7. L3：专项事故审计

### 触发条件

出现以下任意情况，必须执行 L3：

- 中文乱码或编码事故。
- CI 大面积失败。
- Runtime / Designer 启动失败。
- QML 资源缺失。
- PR 误合并。
- AI 未按 Issue 任务池执行。
- 业务代码被 docs PR 误改。
- current-state 严重错误。
- 发布包缺文件。
- 回归测试未发现明显问题。
- Owner Gate / 通知系统误触发。

### 必须回答

1. 发生了什么。
2. 影响范围是什么。
3. 受影响文件、Issue、PR、commit 是哪些。
4. 根因是什么。
5. 为什么合并前没有发现。
6. ChatGPT 项目负责人、Codex / AI 执行者、PR 验收机制分别有什么偏差。
7. 怎么修。
8. 怎么防止再次发生。
9. 是否需要暂停其它 PR。
10. 修复 PR 是哪个。
11. merged-main 后是否可以关闭事故。

### 输出要求

必须归档到：

```text
docs/07-audits/
```

## 8. L4：Epic / 阶段收口审计

### 触发条件

- 一个 Epic 准备宣布完成。
- 一个版本阶段准备 closeout。
- AI Project OS 批次准备收口。
- DataFlow、EventFlow、ProtocolAdapter、Industrial UI 等阶段性任务准备关闭。

### 审计内容

1. Epic 原目标。
2. 实际完成内容。
3. 已 merged-main PR。
4. 已关闭 Issue。
5. 仍 open Issue。
6. 是否满足验收标准。
7. 是否存在 scope creep。
8. 是否引入新技术债。
9. 是否更新 current-state。
10. 是否需要拆分下一阶段 Issue。
11. 是否可以宣布 Epic 完成。

### 输出要求

建议归档到：

```text
docs/07-audits/epic-<name>-closeout-audit-YYYY-MM-DD.md
```

## 9. L5：项目治理与交付总审计

### 触发条件

- 项目负责人认为项目跑偏或难以收住。
- P0 未完成但 P1/P2 继续扩张。
- AI 治理、产品开发、文档迁移、自动化通知混在一起。
- 多个 AI 角色推动方向不一致。
- current-state 与 GitHub 不一致。
- 需要判断哪些 PR 暂停、哪些 Issue 是真正 P0。

### 审计内容

1. 项目定位审计。
2. GitHub 事实源审计。
3. open / merged / closed PR 审计。
4. open Issue 与 P0/P1/P2 审计。
5. 分支生命周期审计。
6. current-state / Project Brain 审计。
7. AI Project OS 审计。
8. Owner Gate / 通知系统审计。
9. DoD Gate / Owner Review Gate 审计。
10. CI / workflow / 权限审计。
11. 文档治理和编码防回归审计。
12. 产品主线审计。
13. Designer / Runtime / Protocol / Alarm / Trend 审计。
14. 治理任务与产品任务冲突审计。
15. 冻结范围。
16. 恢复开发条件。
17. 项目负责人裁决建议。

### 输出要求

必须归档到：

```text
docs/07-audits/full-project-governance-and-delivery-audit-YYYY-MM-DD.md
```

## 10. L6：发布 / 投产级审计

### 触发条件

- 准备 release candidate。
- 准备正式发布。
- 准备客户演示。
- 准备现场试点。
- 准备部署到工控机、Linux、RK3588 或边缘设备。

### 审计内容

#### 产品能力

1. Designer 新建、打开、保存工程。
2. Runtime 加载工程。
3. Binding 编辑、保存、运行。
4. Action 编辑、保存、运行。
5. TagService 稳定性。
6. Modbus / MQTT 真实接入。
7. Alarm / Trend 最小闭环。
8. 示例工程可运行。
9. 用户第一小时体验可完成。

#### 工程质量

1. Windows 构建。
2. Linux 构建。
3. CTest。
4. ProductPipeline。
5. GUI smoke。
6. Runtime smoke。
7. package smoke。
8. qrc / QML import / install structure。
9. Text Encoding Check。
10. CI 全部 success。

#### 发布质量

1. 版本号为四级格式。
2. CHANGELOG / Release notes 准确。
3. 已知问题列出。
4. License 和依赖说明完整。
5. 示例工程入包。
6. 用户文档入包。
7. 离线运行验证。

### 输出要求

归档到：

```text
docs/07-audits/release-readiness-audit-Vx.x.x.x.md
```

结论必须是：

```text
GO / NO-GO / GO WITH RISKS
```

## 11. 最大而全审计范围

最大而全审计等于 L5 + L6，至少包含：

1. 项目定位。
2. 产品路线。
3. Issue 任务池。
4. PR 队列。
5. 分支生命周期。
6. 代码与架构。
7. Designer / Runtime 产品能力。
8. CI / 测试 / 发布。
9. 文档与编码。
10. AI Project OS。
11. Owner Gate / 通知系统。
12. 管理与恢复计划。

## 12. 审计触发规则

| 情况 | 必须触发 |
| --- | --- |
| 小改动 | L0 |
| PR 准备合并 | L1 |
| Issue / 分支 / 状态混乱 | L2 |
| 事故、回归、误合并、乱码 | L3 |
| Epic 或阶段准备完成 | L4 |
| 项目方向或优先级失控 | L5 |
| 发布、演示、试点、部署 | L6 |

## 13. 当前 Huayan 固定节奏

当前阶段固定采用：

```text
每个 PR：L1
每周或每 10 个 Issue：L2
每次事故：L3
每个 Epic 收口：L4
项目负责人感觉失控：L5
每个正式版本前：L6
```

## 14. 与任务池的关系

1. L0 / L1 可以不单独创建 Issue，但必须在 PR 中留痕。
2. L2 及以上建议创建或关联 Issue。
3. L3 及以上必须有审计报告。
4. L4 及以上必须更新相关 Epic / current-state。
5. L5 / L6 的结论应进入项目负责人裁决。

## 15. 禁止事项

1. 禁止重大事故只在聊天中讨论，不归档。
2. 禁止 PR 只因 CI success 就直接合并。
3. 禁止将通知系统误认为审批系统。
4. 禁止 P0 未完成时继续扩展非必要治理功能。
5. 禁止把 ready-to-merge 说成完成。
6. 禁止在审计报告中夹带无关功能实现。
7. 禁止 AI 未读取 current-state、open PR、open Issue 就开始执行。

## 16. 一句话制度

Huayan 所有 AI 开发活动必须按审计层级执行。L1 控 PR，L2 控任务池，L3 控事故，L4 控 Epic，L5 控方向，L6 控发布。L3 及以上审计必须归档到 `docs/07-audits/`，不得只停留在聊天中。
