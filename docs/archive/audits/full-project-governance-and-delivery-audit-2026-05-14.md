# Huayan 全项目治理与交付状态总审计报告

> 日期：2026-05-14  
> 审计类型：全项目治理、交付状态、AI 协作与优先级专项审计  
> 审计范围：PR / Issue / 分支 / CI / AI Project OS / Owner Gate / current-state / 产品主线  
> 当前目标版本：V1.1.0.0  
> 报告性质：P0 级项目止血与重排建议  

---

## 1. 审计背景

Huayan 已经从单一 Qt/QML SCADA 项目，演进为包含产品路线、Designer / Runtime、模型驱动 DataFlow / EventFlow、AI Project OS、Owner Gate、企业微信通知、文档治理、审计归档和自动化规则的复合项目。

当前问题不是“没有治理”，而是治理体系增长速度已经明显快于产品闭环速度。项目中已经存在多个治理机制，但这些机制尚未完全形成硬门禁，导致治理自动化、文档迁移、通知增强、角色规则等工作不断扩张，而 Designer、Runtime、Protocol、Alarm、Trend 等产品主线仍有关键 P0 / P1 未完成。

本审计目标是确认当前项目真实状态、识别优先级偏移和管理风险，并给出可执行的止血方案。

---

## 2. 当前事实快照

### 2.1 仓库与 main 状态

- 仓库：`skawu/huayan`
- 默认分支：`main`
- 当前 main 最近事实：以 GitHub 为准
- 项目可见定位：开源、轻量、本地优先，面向工业 HMI/SCADA 与边缘运行场景的模型驱动工业应用平台
- 固定技术路线：Qt 6.8.3 / QML / CMake / C++ / Runtime First / 模型驱动

### 2.2 当前 open PR

当前 open PR：

- #118 `chore(governance): improve actionable WeCom owner gate messages`

该 PR 继续推进 Owner Gate 企业微信通知可操作化增强，属于治理增强任务，关联 #117，优先级为 P1.1。它当前不是产品功能闭环，也不是 P0 质量修复。

### 2.3 当前重要已合并/已关闭 PR

- #112 已合并：修复 AI Project OS 批次文档乱码，新增编码检查。
- #113 已合并：Designer Bindings Tab 最小编辑闭环第一版。
- #110 已关闭未合并：AI Project OS 批次收口 PR 被暂停并关闭。
- #115 已合并：Owner Gate 企业微信通知 workflow。
- #118 仍 open：Owner Gate 通知可操作化增强。

### 2.4 当前 open Issue 结构

当前 open Issue 中既有产品主线，也有治理主线：

产品 / 工程主线 P0：

- #42 Modbus TCP 只读点位接入最小闭环
- #24 Designer 绑定 / 动作编辑 UI 与预览模式
- #23 ProductPipeline headless 挂起
- #21 CMake / CTest 测试基线
- #18 StaticTagService 类型校验
- #17 ProjectFileReader 错误诊断
- #15 跨平台统一构建 / 运行入口
- #16 Designer / Runtime 分离部署
- #29 统一错误处理与结构化日志

治理主线：

- #114 AI 静默自治与 Owner Gate 通知门禁
- #117 Owner Gate 企业微信通知可操作化增强
- #119 AI 项目开发规范强制入口与 DoD Gate
- #116 Owner Gate WeCom Notify 测试 Issue

### 2.5 当前分支状态

当前远程分支较之前已经明显收敛，但仍存在：

- `main`
- `chore/owner-gate-actionable-wecom-message`
- `feature/owner-gate-wecom-notify`
- `feature/v1.1-designer-binding-action-ui`
- `docs/project-audit-2026-05-14`

其中 `feature/v1.1-designer-binding-action-ui` 相对 main 已明显落后，仍 ahead 1 / behind 20，属于 stale / diverged 分支候选。`feature/owner-gate-wecom-notify` 也已经被 #115 主线吸收，仍保留会造成误判。

---

## 3. 总体审计结论

### 3.1 项目确实出现优先级偏移

Huayan 当前最大问题不是没有规则，而是规则没有形成强制顺序。

项目本应按以下顺序执行：

```text
P0 质量与状态一致性
→ V1.1 产品最小闭环
→ 治理自动化增强
→ 通知与体验增强
```

但实际出现了并行推进：

```text
P0 质量债未全部关闭
+ V1.1 产品闭环未完成
+ AI Project OS 扩张
+ Owner Gate / 企业微信通知增强
+ 状态同步仍滞后
```

这会让负责人感觉“项目快收不住”。

### 3.2 治理自动化开始抢占产品主线

#114、#117、#118 继续围绕 Owner Gate / 企业微信 / AI 静默自治扩展，而 #42、#24、#23、#21、#17、#18、#15、#16 等产品和质量主线仍未全部收口。

当前不应继续扩大治理自动化功能。治理系统应先满足：

- 不引入错误
- 不制造新文档债
- 不绕过任务池
- 不抢占 P0 资源
- 能真实约束 AI 执行

### 3.3 状态同步仍是硬伤

`docs/00-project/current-state.md` 仍写着 #111 是当前 P0 阻断、#110 等待重新评估，但 #112 已合并、#111 已关闭、#110 已关闭未合并、#113 已合并。

这说明：

```text
GitHub 事实源更新了，但 Project Brain 状态没有同步。
```

这会导致新 AI 接手时继续基于过期状态做判断。

### 3.4 AI Project OS 已经有框架，但没有硬门禁

`docs/05-ai-project-os/ai-project-os.md` 已经明确：所有任务先进入 GitHub Issue 任务池，所有执行围绕 Issue、PR、CI 和 latest main，重大审计进入 docs，merged-main 才能称为完成。

但当前 #119 仍指出：AI 项目开发规范尚未进入所有角色的强制入口，PR 模板、Issue 模板、DoD Gate、Owner Review Gate 尚未形成可拦截机制。

这意味着规范存在，但还不能稳定约束所有 AI 角色。

### 3.5 编码事故已修复，但暴露出验收体系不足

#112 已修复文档乱码，并新增 `tools/ai-governance/check_text_encoding.py` 与 `text-encoding-check.yml`。当前 main 搜索连续问号乱码已无结果。

但事故说明：

- docs-only PR 不能只看 CI success。
- 文档可读性必须是验收项。
- AI 批量生成文档必须有编码检查。
- 审计结论不能晚于大批 PR 合并。

---

## 4. 分项审计

## 4.1 PR 治理审计

### 现状

当前 open PR #118 是治理增强类 PR，CI 显示已成功，mergeable 为 true，但它不是当前最重要的 P0 修复。

### 风险

如果继续合并 #118，会释放一个信号：

```text
即使 P0 DoD Gate 尚未落地，治理通知增强也可以继续前进。
```

这会与 #119 的 P0 结论冲突。

### 建议

- #118 暂不合并。
- #118 可保留 open，但应转入 waiting-for-#119 或 blocked-by-#119 状态。
- 在 #119 完成前，不再新增 Owner Gate / WeCom / 自动化增强 PR。

## 4.2 Issue 治理审计

### 现状

Issue 标题已经较规范，普遍包含领域、优先级和版本。但治理类 Issue 和产品类 Issue 并行打开，缺少全局优先级排序。

### 风险

AI 会优先执行最近更新、描述更清楚、自动化更容易实现的治理任务，而不是更困难但更关键的产品 P0。

### 建议

建立 Issue 队列分层：

```text
Queue A：P0 Stop-the-line
Queue B：V1.1 Product Core
Queue C：Quality / CI / Release Reliability
Queue D：Governance Enhancement
Queue E：Examples / UI polish / Nice-to-have
```

当前应只允许 Queue A 和部分 Queue B 进入开发。

## 4.3 分支治理审计

### 现状

分支数量已经从之前较多状态收敛到少数几个，但仍存在过期分支。

### 风险

- 过期分支可能被误认为可继续开发。
- 已被合并吸收的分支继续存在，会误导 compare 结果。
- 旧分支可能在 rebase 后重新引入过期文档或逻辑。

### 建议

- 删除或关闭 `feature/owner-gate-wecom-notify`。
- 审查并关闭或重建 `feature/v1.1-designer-binding-action-ui`。
- 每次 PR merged-main 后必须执行 branch lifecycle check。

## 4.4 Project Brain / current-state 审计

### 现状

存在两个状态入口：

- `docs/00-project/current-state.md`
- `docs/project-brain/current-state.md`

两者均存在状态滞后风险。前者已进入新目录体系，后者仍被 `.ai-project` 的 source-of-truth 引用。

### 风险

- 新 AI 可能读取旧 `docs/project-brain/current-state.md`。
- `.ai-project` 仍指向旧路径。
- current-state 更新依赖人工，不能及时反映 PR 合并、Issue 关闭、P0 状态变化。

### 建议

- 选择唯一 canonical current-state：建议 `docs/00-project/current-state.md`。
- `.ai-project` 中 source-of-truth 更新为新路径。
- 旧路径保留，但标记 superseded 并指向新路径。
- 每个 P0 / release / governance PR 合并后，必须同步 current-state。

## 4.5 AI Project OS 审计

### 现状

AI Project OS 已具备基本框架：GitHub 事实源、Issue 任务池、PR 门禁、审计归档、Action Plan、merged-main 完成定义。

### 风险

- 它仍偏文档约束，不是硬门禁。
- PR 模板和 Issue 模板尚未强制包含 AI 执行字段、DoD Gate、Owner Review Gate。
- CI 能跑，但不能充分判断 AI 执行是否符合任务池规范。

### 建议

优先完成 #119，不再继续扩展 #117/#118 这类体验增强任务。

#119 应成为 AI Project OS 恢复开发的前置门禁。

## 4.6 Owner Gate / 企业微信审计

### 现状

Owner Gate workflow 已经合并，支持 issues labeled、pull_request_target labeled / ready_for_review 和 workflow_dispatch，并使用 GitHub Secrets 读取企业微信 webhook。

### 优点

- 权限配置相对克制。
- checkout 默认分支脚本，避免直接执行 PR head 代码。
- 通知成功后写审计评论。
- 有 dedupe 机制。

### 风险

- 它是通知系统，不是决策系统。
- 目前无法替代 Owner Review Gate。
- 若被误用，会让负责人以为“企业微信通知 = 审批闭环”。
- #118 继续增强通知体验，但 #119 的 DoD Gate 还没落地。

### 建议

- 暂停 #118 合并，等 #119 完成。
- 明确 Owner Gate 只提醒，不完成审批。
- 所有 `/approve`、`/pause` 等指令只作为 GitHub 评论模板，不能当成自动状态机。

## 4.7 CI / Workflow 审计

### 现状

已有：

- `CI/CD 流水线`
- `Text Encoding Check`
- `AI Governance Check`
- `Owner Gate WeCom Notify`

#118 最新 commit 的三个检查均为 success。

### 风险

- CI success 仍不能代表治理符合 DoD。
- AI Governance Check 目前偏 dry-run 和脚本存在性检查。
- 缺少 PR 模板字段检查、Issue 来源检查、DoD Gate 检查。

### 建议

在 #119 中实现最小硬门禁：

- PR body 必须包含 Source Issue。
- PR body 必须包含 AI Execution。
- PR body 必须包含 DoD Gate。
- PR body 必须包含 Owner Review Gate。
- 治理类 PR 必须标明是否影响 workflow 权限。
- 无 Issue 来源的 PR 不得进入 ready-to-merge。

## 4.8 产品主线审计

### 现状

正向进展：

- DataFlow Runtime 真闭环已进入主线。
- EventFlow Runtime 闭环已有合并记录。
- Designer Bindings Tab 最小闭环 #113 已合并。
- CTest 基线已有扩展。
- 编码检查已加入。

仍缺关键闭环：

- Action UI / EventFlow 编辑入口仍未完整闭环。
- Modbus TCP 只读接入 #42 未完成。
- MQTT #11 未完成。
- Alarm / Trend 最小服务仍未完成。
- ProductPipeline headless #23 未关闭。
- Runtime 真实工业数据质量模型仍不足。

### 结论

Huayan 仍不能被认为是可投产 SCADA。它目前是模型驱动 HMI/SCADA 基础平台，正在向 V1.1 最小真实数据闭环推进。

---

## 5. 项目主要风险矩阵

| 风险 | 等级 | 表现 | 建议 |
| --- | --- | --- | --- |
| 治理扩张抢占产品主线 | P0 | #118 仍在推进，而 #119 未完成 | 暂停治理增强，先完成 #119 |
| current-state 滞后 | P0 | #111/#112/#113/#110 状态已变化但文档未同步 | 统一 current-state 入口并强制 PR 后更新 |
| AI 规范非硬门禁 | P0 | #119 已指出 AI 规范未进入强制入口 | #119 作为恢复自动化开发前置 |
| P0 产品债长期 open | P0 | #42/#24/#23/#21/#17/#18 等仍 open | 重排为 V1.1 产品核心队列 |
| 分支残留 | P1 | 旧治理分支和旧功能分支仍存在 | Branch Lifecycle Review |
| Owner Gate 被误解为审批系统 | P1 | 通知增强继续推进 | 明确只提醒，不审批 |
| 文档入口重复 | P1 | docs/00-project 与 docs/project-brain 并存 | 定义 canonical / superseded |
| CI 成功含义不足 | P1 | CI success 不代表 DoD success | 增加 DoD Gate 检查 |

---

## 6. 立即止血方案

### 6.1 冻结范围

立即冻结以下类型任务：

- 新增 AI Project OS 功能。
- 新增 Owner Gate 通知体验增强。
- 新增企业微信相关增强。
- 新增文档目录治理。
- 新增非必要审计框架。
- 新增非 P0 的自动化 worker 设计。

### 6.2 允许继续的任务

只允许：

1. #119 AI 项目开发规范强制入口与 DoD Gate。
2. current-state 同步修复。
3. 分支生命周期清理。
4. #24 / #44 后续 Designer Action UI 与编辑闭环。
5. #42 Modbus TCP 只读最小闭环。
6. #23 ProductPipeline headless。
7. #17 / #18 / #21 / #29 核心质量债。

### 6.3 对 #118 的裁决建议

#118 当前不建议合并。

建议状态：

```text
open but blocked by #119
```

或者转 draft，等待 #119 完成后再重新判断是否仍需要。

---

## 7. 恢复开发条件

恢复普通 V1.1 新功能开发前，必须满足：

1. #119 merged-main。
2. current-state 与 GitHub 当前状态一致。
3. open PR 数量 ≤ 1，且没有治理增强 PR 抢占 P0。
4. stale branch review 完成。
5. Issue 队列完成 P0 / P1 重排。
6. Owner Gate 被明确定义为通知，不是审批或自动执行系统。
7. DoD Gate 能至少检查 PR body 中的 Source Issue、AI Execution、Validation、Owner Review 字段。

---

## 8. 建议重排后的执行顺序

### 第一优先级：治理硬门禁

- 完成 #119。
- 更新 PR 模板。
- 更新 Issue 模板。
- 增加 DoD Gate 检查。
- 更新 `.ai-project` source-of-truth 路径。
- 统一 current-state canonical 路径。

### 第二优先级：状态与分支清理

- 更新 `docs/00-project/current-state.md`。
- 将 `docs/project-brain/current-state.md` 标记为 superseded 或同步到新入口。
- 删除或关闭已吸收分支。
- 处理 `feature/v1.1-designer-binding-action-ui`。

### 第三优先级：V1.1 产品闭环

- #24 Action UI / Preview / Designer Save Load。
- #42 Modbus TCP 只读。
- AlarmState 最小服务。
- TrendService 最小服务。
- ProductPipeline headless。

### 第四优先级：治理增强恢复

- 重新审查 #118。
- 只有在 #119 完成后，才允许继续 WeCom 可操作化增强。

---

## 9. 对项目负责人的结论

Huayan 当前不是代码层面完全混乱，而是项目管理层面出现了“治理增长过快、产品闭环滞后、状态同步落后”的结构性问题。

好消息是：

- main 仍然可控。
- 分支数量已经收敛。
- 编码事故已修复。
- DataFlow / EventFlow / Designer Binding 已有真实进展。
- GitHub 事实源意识已经建立。

坏消息是：

- AI Project OS 尚未形成硬门禁。
- Owner Gate / WeCom 正在继续扩张。
- current-state 再次滞后。
- P0 产品债仍未收口。
- 新 AI 仍可能被文档入口和任务优先级误导。

因此，当前最重要的不是继续写更多治理功能，而是暂停治理增强，完成 #119、状态同步和任务队列重排。

---

## 10. 审计建议的一句话版本

Huayan 现在必须从“继续增加治理能力”切回“让治理能力真正约束 AI 执行”。在 #119、current-state 同步、分支清理和 P0 产品主线重排完成前，不应继续合并 Owner Gate / 企业微信 / AI Project OS 增强类 PR。

---

## 11. 后续建议动作清单

建议项目负责人执行：

1. 将 #118 转为 draft 或标记 blocked by #119。
2. 以 #119 为当前唯一治理 P0。
3. 更新 current-state，反映 #112/#113/#110/#111 的真实状态。
4. 统一 current-state canonical 路径。
5. 清理 stale branches。
6. 重排 open Issue 队列。
7. 恢复 V1.1 产品主线：Action UI、Modbus TCP、Alarm、Trend、ProductPipeline。
8. 后续所有治理增强必须先通过 DoD Gate。

---

## 12. 本报告边界

本报告未修改 Qt/QML/C++ 业务代码，未合并 PR，未关闭 Issue，未删除分支。所有结论基于 GitHub 当前可见事实、PR / Issue / workflow / 文档状态进行静态审计。