---
name: huayan-pm-inspection
description: huayan（skawu/huayan 私有仓库）项目治理巡检工作流。用于周期性只读拉取 Issue/Milestone/Label/ProjectV2/Actions 实时状态，核销上期门禁、识别新门禁、更新 ROADMAP.md 与 owner 审核包。当需要对 huayan 做项目管理巡检、状态盘点、门禁审查或路线图更新时使用。
agent_created: true
---

# huayan 项目治理巡检

## 红线（不可协商）

- **对 `skawu/huayan` 只做只读操作**。不创建仓库、不改 Issue/Milestone/Label/Project 字段、不配分支保护、不合 PR。
- 所有仓库侧变更必须整理成「owner 审核包」交由 owner 本人执行。
- PAT / token 等凭据**永不**写入任何文件或记忆。

## 通道与环境

| 事项 | 结论 |
|---|---|
| 访问通道 | **`gh` CLI**（本机已以 `skawu` 登录，scopes 含 `repo`/`project`/`workflow`）。**不要用 GitHub MCP 连接器**——对该私有库返回 404。 |
| JSON 处理 | 本机**无 `jq`、无 `bc`** → 一律用 Python：`C:\Users\maoxu\.workbuddy\binaries\python\versions\3.13.12\python.exe` |
| API 抖动 | GitHub search/issues/graphql/actions 会间歇返回 `unexpected EOF` → **脚本内固定加 3–6 次重试** |
| CI 日志 | 超保留期后 `gh run view --log-failed` 返回 `log not found` → 改用 job/step 状态反推根因 |
| 临时文件 | 放 `<workspace>/.workbuddy/tmp/` |

## ⚠️ 头号陷阱：先拉字段定义，再统计

Project #2 的字段名会被 owner 重命名（已发生一次 v1 英文 → v2 中文迁移）。**直接按记忆中的字段名查询会得到「字段全部为空」的假阴性结论。**

**强制第一步**：

```bash
gh api graphql -f query='
{ user(login:"skawu"){ projectV2(number:2){ title
    fields(first:50){ nodes{
      ... on ProjectV2FieldCommon { name dataType }
      ... on ProjectV2SingleSelectField { name options{ name } }
    }}}}}'
```

拿到真实字段名后再做统计。当前（2026-08-24）v2 字段：
`ProductStage` / `产品版本` / `WorkType`(7 值) / `Planning Maturity`(7 阶段) / `Gate`(`DetailedDesign`=DDG，`ImplementationReady`=IRG) / `优先级` / `风险` / `领域` / `开始日期` / `目标日期`。看板名 `Huayan 产品开发`。

## 治理语义（Owner 冻结裁决 #1458）

1. Product Stage / Product Version / GitHub Milestone / WBS / Atomic Task **必须分离**。
2. Product Version 为四段式 `major.minor.functional_revision.maintenance_revision`。
3. `V0.0` 只有 `V0.0.0.0 技术详细设计与工程基线`；**不存在 `V0.0.0.1`**。
4. `V0.1~V0.6` 是成熟度阶段，**不作为 GitHub Milestone**。
5. Milestone 仅保留交付节点：**V0.7 Alpha · V0.8 Beta · V0.9 RC · V1.0 GA**。
6. 版本事实源 = 正式版本规划 + **Project #2 的 ProductStage / 产品版本 字段**。
7. 分支保护不可用的真实原因是 **GitHub Free plan 私有库限制**（403 "Upgrade to GitHub Pro"），**不是权限问题**。

## 执行流程

### 1. 读本地上下文
`ROADMAP.md`、`.workbuddy/memory/MEMORY.md`、最近 1–2 份 `.workbuddy/memory/YYYY-MM-DD.md`、`.workbuddy/automations/<id>/memory.md`、`TaskList`。重点取出**上期门禁清单**，本期必须逐条核销。

### 2. 拉实时状态

```bash
# 仓库概览
gh api repos/skawu/huayan --jq '{pushed_at,open_issues_count}'
# open issue（排除 PR），分页拉全量
gh issue list -R skawu/huayan --state open --limit 1000 --json number,title,labels,milestone,updatedAt
# 里程碑
gh api repos/skawu/huayan/milestones --paginate --jq '.[]|{number,title,due_on,open_issues,closed_issues}'
# CI 健康度（近 50 次）
gh run list -R skawu/huayan --limit 50 --json name,conclusion,createdAt,headBranch
# Project #2 全量（先拉字段定义！）→ 见上文
```

Project 分页用 GraphQL `items(first:100, after:$cursor)`，配重试循环写入 `proj2.json` 再离线统计。

### 3. 交叉分析（必查的四类问题）

- **CI 是否真在跑**：只看 `conclusion` 不够 —— 前置 `Classify changes` 类步骤失败会导致 build/test 全部 `skipped`，结论可能不是 failure 但**等于零校验**。要下钻 job/step。
- **父子状态一致性**：TD-xx 父 Issue 仍 open 但其下 WBS 全 done → 状态漂移。
- **事实源覆盖**：`open issues` 与 `Project#2 items` 求差集，特别标出**近期有更新的（= 在办工作）**却在看板外的条目。
- **规划 vs 排期**：基线未冻结（Critical 未清 / GATE 全 Not Ready）却已排下一阶段启动日 = 高风险门禁。

### 4. 门禁分级
`红线`（主干无校验、数据丢失风险）> `高`（阶段冲突、事实源脱节）> `中` > `低`（可直接推导、无争议，如里程碑 due date）。低风险项**附上可直接粘贴执行的 `gh api -X PATCH` 命令**，降低 owner 执行成本。

### 5. 产出
- 重写 `ROADMAP.md`：上期→本期差异表、上期门禁核销复盘、字段覆盖率、风险根因、排期表、本期门禁表、方法论修正。
- 新建 `proposals/YYYY-MM-DD-review-gate-package.md`：owner 审核包。
- 重建 `TaskList`，一门禁一任务。
- **发现旧文误报时必须显式更正并留痕**，不要静默改掉。

### 6. 通知 owner
存在门禁时通知，无门禁静默。

```bash
wecom-cli auth show --status      # 注意：整体 authorized ≠ 消息权限有效
wecom-cli identity whoami
wecom-cli message send --chat-id <id> --markdown ...
```

**已知失效（截至 2026-08-24，连续两期）**：
- wecom 整体 `authorized`，但**消息权限单独过期** → `errcode 850003`。需 owner 到 work.weixin.qq.com「工作台-智能机器人」重新授权。
- agent-mail `GetMe` 返回 `not_bound`。

两条渠道都不通时：**门禁摘要必须直接写进对话回复正文**，并 `present_files` 交付产物 —— 绝不能因通道失败而让门禁静默消失。

### 7. 落记忆
追加当日 `.workbuddy/memory/YYYY-MM-DD.md`；长期事实（字段迁移、通道状态、仓库快照）更新 `.workbuddy/memory/MEMORY.md`；高层摘要写 `.workbuddy/automations/<id>/memory.md`（**不要**把完整正文塞进去）。
