# Huayan 项目风险登记表

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Created: 2026-06-09
> Issue: #281

## 1. 目的

本文记录 Huayan 项目中已知的系统性风险，用于持续跟踪、分级管理和定期复核。

风险更新周期：
- 每轮 Batch 交付结束时复核。
- 发现新风险时立即追加。
- 风险状态变化时更新。

## 2. 风险登记表

| # | 风险项 | 影响 | 概率 | 等级 | 领域 | Owner | 缓解措施 | 状态 | 关联 Issue |
|---|--------|------|------|------|------|-------|---------|------|-----------|
| 1 | 业务定位漂移：将 Huayan 窄化为 SCADA/HMI 平台而非模型驱动工业应用平台 | Product roadmap 偏移，行业投资方向错误 | M | P0 | 产品 | Project Owner | 已输出业务架构文档 #259；AGENTS.md 明确上位定义；每次 PR 需核对产品定位 | monitoring | #259, #260 |
| 2 | 行业模板覆盖不足：仅煤矿有深度模板，其余 13+ 行业无可用工程模板 | 无法向非煤矿行业交付；产品推广受阻 | H | P1 | 产品 | Product Manager | V1.0.0.0 规划 Mining Template #610；行业方案文档基础已建立 #644 | monitoring | #610, #644 |
| 3 | 标准 C++ 后台业务降格：后台/领域逻辑被推入 QML 胶水层或临时脚本 | 架构退化，Runtime 核心不可测试不可维护 | M | P0 | 技术 | Architect | #636 明确 C++ 一等主线；#638 建立分层边界规范；code-review 门禁检查 QML 业务泄漏 | mitigated | #636, #638 |
| 4 | 构建产物污染仓库：build-designer/、build-realtime/、build-project-mgmt/ 等目录和 .deb 包未加入 .gitignore | 仓库体积膨胀；开发者提交产物到跟踪 | M | P2 | 技术 | Developer | #652 F5 指出问题；需更新 `.gitignore` 并清理已跟踪产物 | open | #652 |
| 5 | 文本编码损坏：行业方案文件 GBK→UTF-8 转换导致平假名和 ? 散布 | 文档不可读；行业方案呈现乱码 | H | P1 | 质量 | Developer | #644 修复 14 个文件；check_text_encoding.py 增加平假名检测；后续提交前强制编码检查 | mitigating | #644 |
| 6 | 治理规范深度重复：37+ 份规范文档内容重叠、引用不一致 | 新 Agent 接手成本高；规范冲突导致执行偏差 | H | P2 | 治理 | Project Owner | #614 R1 深层重复合并；#615 R6 文档体积精简；统一 canonical 源 | monitoring | #614, #615 |
| 7 | .omo 历史计划乱码与 AGENTS.md 不对齐：旧计划文件含乱码，且未同步到 AGENTS.md 规范 | 历史计划误导新 Agent；AGENTS.md 变更未反映到所有引用点 | M | P1 | 治理 | Project Owner | #630 处理 .omo 乱码；#628 对齐 AGENTS 到 AI Project OS 制度主链 | monitoring | #630, #628 |
| 8 | 发布流程缺乏自动化：V1.0.0.0 验收与发布仍全人工执行 | 发布周期不可控；人为遗漏风险 | M | P1 | 交付 | Release Manager | #611 规划验收与发布自动化；release-executor 技能已建立 | open | #611 |
| 9 | Designer 导出打包管线缺失：工程模型无法导出为可分发包 | 工程交付链路断裂；用户无法部署已设计工程 | M | P1 | 交付 | Architect | #609 建立 Designer Export Pipeline；V1.0.0.0 目标 | open | #609 |
| 10 | QML 组件资源遗漏：新 QML 组件未注册到 resources.qrc 导致 Runtime 加载失败 | 运行时崩溃，用户无法使用 | H | P0 | 质量 | Developer | #602 修复 TagMetadataDisplay 遗漏；coding 技能强制 qrc 检查；code-review 门禁检测 qrc 变更 | mitigated | #602 |
| 11 | Runtime 诊断面板为占位符：无实际的 Runtime 诊断、错误跟踪、性能视图能力 | 无法定位运行时问题；用户对 Runtime 可信度下降 | H | P2 | 质量 | Developer | #608 规划 Diagnostics Panel；V1.0.0.0 目标 | open | #608 |
| 12 | GitHub Actions 额度严重不足：现有 CI 消耗超标，文档变更触发完整构建 | PR 合并门禁失效；代码变更风险未经 CI 验证 | H | P0 | CI | Project Owner | #275 优化触发策略；区分文档/治理/代码变更路径；建立本地验证回写规则 | monitoring | #275, #652 |
| 13 | Owner Gate 响应能力不足：5+ 个 Issue 等待 Owner 裁决超过 17-20 天 | 关键任务阻塞；AI 执行者等待超时后绕过 | H | P0 | AI 协作 | Project Owner | #652 F3 指出问题；#649 建立 4h bypass-with-record 机制；PO Proxy 可授权 bypass | open | #652, #649, #236 |
| 14 | 工具适配器治理缺口：适配器注册表为 draft，外部工具/技能评估流程未完善 | 开发者使用未授权工具引入安全/合规风险 | M | P1 | AI 协作 | Project Owner | #632 建立注册表；#634 建立执行手册；#571/#580 评估外部 Skill 准入 | monitoring | #632, #634, #571 |
| 15 | Worker 聊天违规与 GitHub 事实源冲突：Worker 在聊天中展开执行明细并绕过 GitHub 回写 | 审计断裂；PO 无法从聊天裁决；任务状态混乱 | M | P1 | AI 协作 | Project Owner | #431/#435/#440 建立 PO-worker 协调硬门禁；worker 三行格式强制执行；PO 代理复核规则 | mitigated | #431, #435, #440, po-worker-coordination-hard-gate.md |

## 3. 风险等级定义

| 等级 | 定义 | 响应要求 |
|------|------|---------|
| P0 | 致命风险，影响核心链路或发布门禁 | 立即响应；当前 Batch 必须处理 |
| P1 | 高风险，影响交付质量或开发效率 | 下个 Batch 必须评估 |
| P2 | 中风险，需要跟踪缓解 | 定期复核，安排缓解 Issue |
| P3 | 低风险，已知但可接受 | 记录即可，无需专项处理 |

## 4. 风险状态定义

| 状态 | 含义 |
|------|------|
| open | 已确认，未开始缓解 |
| mitigating | 缓解措施执行中 |
| monitoring | 缓解措施已就位，需持续观测 |
| mitigated | 风险已消除或降至可接受 |
| closed | 风险不再存在或项目结束 |

## 5. 关联文件

- `docs/05-ai-project-os/governance.md` — 治理规则参考
- `docs/05-ai-project-os/po-worker-coordination-hard-gate.md` — AI 协作硬门禁参考
- `docs/05-ai-project-os/ai-development-standard.md` — 开发标准
- `docs/05-ai-project-os/ai-development-standard-traceability.md` — 可追溯性标准

## 6. 复核记录

| 日期 | 复核人 | 变更 |
|------|--------|------|
| 2026-06-09 | Sisyphus-Junior | 初版建立，登记 15 项已知风险 |
