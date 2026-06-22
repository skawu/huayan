# AI 开发规范追溯矩阵

> Status: canonical
> Scope: 记录 AI 开发规范从哪些 Issue / PR / 裁决抽取而来

本文件用于解释 `docs/05-ai-project-os/ai-development-standard.md` 的规则来源，避免后续 AI 只看到规范结论，却不知道它解决了哪些历史问题。

## 1. 项目定义与技术主线

| 来源 | 抽取规则 | 进入规范 |
|------|----------|----------|
| #247 | WBS 总索引要求 Huayan 围绕模型驱动工业应用平台展开 | 项目定义、Atomic Task Gate |
| #259 | 业务架构纠正：Huayan 不是 SCADA/HMI 平台 | 项目定义 |
| #260 | 技术架构主线：Qt/QML/C++/CMake、ProjectDocument、RuntimeGraph、DataFlow/EventFlow | 固定技术主线 |
| #265 | 产品定义、目标用户、核心使用路径 | 项目定义、GitHub 事实源 |

## 2. Issue / Roadmap 污染治理

| 来源 | 抽取规则 | 进入规范 |
|------|----------|----------|
| #142 | 批量 Roadmap 创建任务暴露旧版本叙事、旧标题格式、批量创建风险 | Issue 标题与模板、禁止事项 |
| #209 | 乱码 Roadmap Issue 清理，明确批量任务污染风险 | 风险与回滚 |
| #210 | 旧裁决被新裁决覆盖，要求修复 Roadmap 污染 | 当前有效裁决区、旧正文不可直接执行 |
| #211 | Issue 标题三段式标准化 | Issue 标题与模板规则 |
| #212 | 新 AI 接手初始化、标签缺失、裁决覆盖链、治理任务替代流程等系统性问题 | Issue Intake、当前有效裁决、治理类任务替代流程 |
| #215 | open Issue 标签基线 | Issue Intake 标签检查 |
| #216 | 当前有效裁决区规范 | 当前有效裁决区 |
| #217 comments | 已通过 #223 合入治理类任务替代执行流程，并在评论链确认 completed | 治理类任务替代流程 |
| #218 | current-state.md 降级为参考源 | GitHub 实时状态优先 |

## 3. Atomic Task 与任务粒度

| 来源 | 抽取规则 | 进入规范 |
|------|----------|----------|
| #247 | Epic / Parent Task / Atomic Task 三层结构 | Atomic Task Gate |
| #284 | 明确 Atomic Task 粒度门禁，避免 DeepSeek TUI 频繁被打回 | Atomic Task Gate、必须拆分信号 |
| #245 | 可执行 Issue 示例：一个目标、一个主链路、明确不做范围、本地验证命令 | Atomic Task 模板与 DoD |
| #278 | 可执行治理任务示例：本地通知路径、dry-run、secret 边界 | Owner Gate、本地验证、Secret 安全 |
| Project Owner 最新裁决 | work 必须按不会产生合并冲突的批量任务执行 | 无合并冲突批量任务规则 |

## 4. 执行者职责与队列治理

| 来源 | 抽取规则 | 进入规范 |
|------|----------|----------|
| #121 | DeepSeek TUI 标准二次开发环境、Issue→PR→本地验证→回写流程 | 执行者职责、本地验证 |
| #213 comments | 已通过 #223 合入 Project Owner 复核后下一步回流规则，并在评论链确认 completed | 回流规则、最小聊天格式 |
| #236 | Project Owner 代理裁决队列、DeepSeek TUI 不停留在聊天、分支清理队列 | 执行者职责、分支清理、最小聊天格式 |
| #247 | DeepSeek 不跟随代理即时任务，而服从整体 WBS | 执行者职责边界 |

## 5. 分支、PR 与完成定义

| 来源 | 抽取规则 | 进入规范 |
|------|----------|----------|
| #122 | PR 合并与源分支清理硬门禁 | 分支与 PR 生命周期 |
| #220 comments | 已执行 merged-main 分支扫描、删除和回写闭环 | Branch Cleanup 执行说明 |
| #236 | 合并后源分支删除由执行队列处理并回写 | 分支与 PR 生命周期 |
| #245 | PR body 必须包含 source branch closeout | PR Body 必填内容 |
| Project Owner 最新裁决 | 合并后源分支删除是必选项，不再允许 keep reason 作为默认完成口径 | 完成定义、Branch Cleanup Task |

## 6. CI、Actions 与本地验证

| 来源 | 抽取规则 | 进入规范 |
|------|----------|----------|
| #121 | 本地开发环境必须记录构建与验证链 | 本地验证优先 |
| #155 | CMake / CTest 最小测试基线 | 本地验证优先 |
| #221 comments | 已通过 #223 合入 Issue Intake 标签规则，并确认源分支已删除 | Issue Intake、完成闭环 |
| #275 | GitHub Actions 额度不足，需要区分轻量门禁、完整构建和本地验证 | 本地验证优先、Actions 失败分类 |
| #278 | Owner Gate 通知不能只依赖 GitHub Actions | Owner Gate、本地执行路径 |
| Project Owner 最新裁决 | 未定版开源前不要依赖 CI，当前私有仓库 Actions 一定失败或不稳定 | Actions 非唯一硬门禁 |

## 7. Owner Gate 与通知

| 来源 | 抽取规则 | 进入规范 |
|------|----------|----------|
| #117 | Owner Gate 企业微信通知可操作化增强，GitHub 留痕闭环 | Owner Gate 通知处理方式 |
| #219 | Owner Gate 企业微信通知触发规则与消息模板 | Owner Gate 通知模板 |
| #231 | 企业微信通知最小闭环、Secret 不入库 | Owner Gate、Secret 安全 |
| #278 | Actions 不可用时本地/DeepSeek TUI 可执行通知命令 | Owner Gate、本地通知路径 |
| #236 | Owner Gate 异步通知，不立即阻塞整个队列 | Owner Gate、执行队列 |

## 8. 资产、依赖与开源边界

| 来源 | 抽取规则 | 进入规范 |
|------|----------|----------|
| #229 | 煤矿素材目录、命名、license、禁止未授权素材 | 资产、依赖与开源边界 |
| #280 | 开源核心、行业应用包、私有资产边界 | 资产、依赖与开源边界 |
| #272 | 协议适配路线不能变成大而全协议平台 | 固定技术主线、协议边界 |

## 9. 预研、风险和回滚

| 来源 | 抽取规则 | 进入规范 |
|------|----------|----------|
| #203-#208 | V3 预研任务必须提交结论、证据、拆分建议 | 预研任务规则 |
| #281 | 项目风险登记表 | 风险与回滚 |
| #210/#212 | 标题正文错位、旧裁决链、旧 Roadmap 污染 | 风险与回滚 |

## 10. 后续待补

以下规则已识别，但建议后续再拆单独 Atomic Task 完善：

- branch-cleanup 自动脚本可在后续实现，本 PR 先固化人工/gh 执行说明。
- current-state.md 顶部提示可后续单独补丁同步。
