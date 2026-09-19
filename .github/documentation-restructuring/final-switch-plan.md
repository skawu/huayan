# 阶段 F 最终切换处置基线

> Tracking: #1046 / #1047  
> 状态：F1～F6 completed；文档事实与治理证据已闭环  
> 本文件是迁移控制记录，不是产品或 AI 执行事实源。
> F1：PR #1049 merged-main（2dac82f0）  
> F2-A1：PR #1054 merged-main（878d34a9）  
> F2-A2：PR #1056 merged-main（3c49db75）  
> F2-A3：PR #1058 merged-main（6b96b83f）  
> F2-A4：PR #1064 merged-main（b4a42be）  
> F2-A5：PR #1067 merged-main（7a38d727）  
> F2-A6：PR #1070 merged-main（08acaa69）  
> F2-A7：PR #1072 merged-main（0c023f36）  
> F3-A1：PR #1074 merged-main（814c0e48）  
> F3-A2：PR #1079 merged-main（ff5f7f49）  
> F3-A3：PR #1081 merged-main（84ceeae9）  
> F3-A4：PR #1087 merged-main（594f3dc3）  
> F3-A5：PR #1093 merged-main（cfcc76a9）  
> F3-B1：PR #1099 merged-main（4ae53622）  
> F3-B1b：PR #1102 merged-main（eeaed14c）  
> F3-B2：PR #1105 merged-main（1bc2f3a1）  
> F3-C1：PR #1108 merged-main（d63d8932）  
> F3-C2：PR #1111 merged-main（d609a70f）  
> F3-C3：PR #1115 merged-main（9024358f）  
> F3-C4：PR #1119 merged-main（d6c3e252）  
> F3-C5：PR #1123 merged-main（d297728b）  
> F3-C corrective：PR #1125 merged-main（b19d3442）  
> F3：completed（docs-unclassified 100/100；code-adjacent 470/470）  
> F4：PR #1128 merged-main（461e7f6a）  
> F5：PR #1133 merged-main（31a8f768）  
> F5 corrective：PR #1135 merged-main（196f3e2）  
> F5b：PR #1138 merged-main（65a3a521）  
> F6：PR #1140 merged-main（5cf4432e）；control-only completion record  
> F6 evidence corrective：PR #1144 merged-main（a62e8fc4）；真实断链、无主项与重复事实源已闭环  
> F6 P1 residual corrective：PR #1143 merged-main（1cb65f2f）；回流快照、台账外旧文档与孤立元数据已移除  
> F6：completed（1192/1192 closed；零真实断链、零无主、零重复中央事实源、零非法文档目录）
> ⚠️ 后续复核修正（`#2745` P1-7 / 裁定 D79-a=A，2026-09-19）：上文"零无主"为 **F6 时点结论**；彼时三个
> `legacy-exception` 顶层目录（`architecture-blueprint` / `archive` / `logo`）**未登记 owner / 期限 / 退出条件**（`owner_gate_evidence` 为 `null`）。
> 该缺口已在 `tools/ai-governance/root-directory-manifest.json` 补齐（`owner` / `deadline` / `exit_condition` /
> `migration_issues` / `owner_gate_evidence`），并由 `script-test_exception_registry_consistency` 的新增 **R5** 规则持续守卫。  
> F6 post-review corrective：#1146（archive 增量冻结与 OpenSpec 活动上下文修正，随纠正 PR 合入完成）

## 目标

把 C1～C16 建立的新文档基线从迁移态切换为唯一当前体系。最终验收以“根入口只导向一套事实源”为准，不再以 P0 covered 代替阶段 F 完成。

## 来源区处置矩阵

| 来源区 | 当前规模 | 最终处置 | 波次 |
|---|---:|---|---|
| docs/05-ai-project-os/ | 49 | 稳定规则映射到 AGENTS.md/.agents/ 或中央正式文档；动态/历史材料退出当前树；目录整体下线 | F1 |
| docs/00-project～07-release、docs/architecture | 357 | 已替代正文与迁移壳删除；独立有效内容先吸收到唯一目标；历史证据回归 Git/Issue | F2 |
| docs/huayan/ | 101 | 按主题合并到十三类中央文档或删除；不得保留第二产品/架构树 | F3 |
| docs/ 未分类资产 | 100 | 中央事实归入十三类；组件事实归代码旁；过程/历史材料删除或外置 | F3 |
| 代码邻近文档 | 470 | 仅保留组件局部事实；中央事实和任务状态不得停留 | F3 |
| 根与导航入口 | — | 只指向新体系、机器事实和当前 Issue/PR | F4 |
| manifest/门禁/台账 | — | 关闭迁移模式、移除 legacy roots、阻止已下线路径回归 | F5 |
| 全仓验收 | — | 零冲突、零断链、零无主、零非法目录、干净入口通过 | F6 |

## AI 制度映射

| 旧内容类型 | 唯一目标 |
|---|---|
| 根规则、Owner Gate、安全与架构边界 | AGENTS.md |
| 任务门禁、分支、验证、评审、提交、清理 | .agents/skills/ |
| 长期项目、Qt/QML、文档、安全规则 | .agents/rules/ |
| Issue/PR/评审模板和命令 | .agents/templates/、.agents/commands/ |
| 外部工具、Skill、Plugin 的评估与许可边界 | .agents/external/ |
| 产品、架构、开发、安全、发布事实 | docs/zh-CN/00-文档治理～12-用户文档 对应生效文档 |
| 动态交接、上下文包、阶段状态、评审记录 | GitHub Issue/PR；当前树不保留 |
| 过期报告和历史试验 | Git 历史；当前树不保留 |

## 删除与历史保留

阶段 F 删除的是当前树中的重复、过期或迁移壳，不删除 Git 历史。任何仍有独立规范价值的内容必须在删除前完成目标映射；不得为“保留历史”在正常导航中建立第二事实源。

## 执行门禁

1. F1～F6 强依赖顺序；每项独立 Issue、分支和 Draft PR。
2. 每批同时处理正文、旧裁决、入口、manifest、台账、门禁和验证。
3. 已下线目录进入 retired_roots，任何 PR 均不得恢复。
4. 最终切换前 migration_mode 保持 true；只有 F5 在 F1～F4 全部合并后关闭。
5. F6 只做终验与可核验修复，不新增产品、架构或体验裁决。
