> Status: superseded-entry  
> New canonical handoff: docs/05-ai-project-os/new-chat-handoff.md  
> This file is kept for backward compatibility during document governance migration.  

# Huayan 新聊天接手手册

> 版本：V1.6  
> 最后更新：2026-05-12

---

## 1. 一句话定位

Huayan 当前以工业 HMI/SCADA 为切入点，但长期定位不是普通 SCADA，而是：

**基于 Qt 6.8.3 / QML 的模型驱动分布式工业应用平台。**

## 2. 最高执行规则

任何 AI / 执行者不得将 Huayan 简化定义为：

- “SCADA 页面项目”
- “监控面板项目”
- “工业页面原型工程”

统一口径必须是：

**SCADA 是入口形态，模型驱动分布式工业应用平台是长期定位。**

## 3. GitHub 是事实源

当前项目执行系统要求：

- open PR 来自 GitHub
- open Issue 来自 GitHub
- latest main 来自 Git commit
- CI 状态来自 GitHub Actions
- remote branches 来自 GitHub branch 状态
- 重大审计结论来自 `docs/project-brain/audits/`

AI 不应只依赖聊天历史。

## 4. 必读顺序

新聊天先读：

1. `docs/project-brain/project-constitution.md`
2. `docs/project-brain/vision.md`
3. `docs/project-brain/technical-baseline.md`
4. `docs/project-brain/current-state.md`
5. `docs/05-ai-project-os/project-acceleration-rules.md`
6. `docs/05-ai-project-os/ai-engineering-automation.md`
7. `docs/archive/developer/project-operating-system.md`
8. `docs/project-brain/audits/README.md`
9. 当前任务关联的 `docs/epics/*.md`
10. 当前 open PR / open Issue / workflow 状态

如果当前任务涉及 AI 项目治理、分支治理、Issue/PR 治理、状态同步或审计追溯，必须优先读取 `docs/project-brain/audits/` 下最新审计报告。

## 5. 接手流程

收到任务后：

1. 读取 `current-state.md`
2. 检查 open PR
3. 检查 open Issue
4. 检查 latest main
5. 判断当前 Epic
6. 判断任务状态：drafted / reviewing / ready-to-merge / merged-main / closed
7. 检查是否触发 PR Batch Review
8. 检查是否存在相关审计归档
9. 建立执行计划

目标：

- 不需要用户反复补充当前 PR/Issue 状态
- AI 能快速进入负责人口径
- 所有执行都服从最高定位口径
- 重大治理结论可从 docs 追溯，而不是依赖聊天记录

## 6. 接手校验报告

新 AI / 新聊天接手 Huayan 时，应先输出接手校验报告，至少包含：

```text
- latest main:
- open PR:
- open Issue:
- active Epic:
- 当前禁止事项:
- 当前可执行任务:
- current-state 与 GitHub 是否一致:
- 是否存在相关审计归档:
```

如果发现 `current-state.md` 与 GitHub 当前事实不一致，应先报告不一致点，不应直接基于过期状态推进。

## 7. 完成定义

Huayan 只承认：

```text
merged-main = 完成
```

以下状态不得说成完成：

- 已写入分支
- 已创建 PR
- CI success 但未合并
- ready-to-merge
- 文档存在于 feature branch

AI 每次汇报必须显式说明：

```text
- 是否写入分支
- 是否创建 PR
- 是否 CI success
- 是否 merged-main
- 是否需要负责人操作
```

## 8. PR WIP 限制

- 同时 open PR 建议不超过 2 个。
- 超过 2 个时，默认暂停新功能开发，先做 PR Batch Review。
- 同一 Epic 同时 active PR 不超过 1 个。

## 9. Rebase 与 CI 责任

- 分支落后 main 时，Owner 必须自行 rebase。
- 不允许把“等待负责人处理 rebase”作为阻塞理由。
- 执行者必须自行等待 CI 终态。
- 不能提交 queued / in_progress 作为完成结果。
- 不能用旧 head 的 CI success 证明新 head 完成。

## 10. GitHub 写操作集中确认规则

ChatGPT / AI 涉及 GitHub 写操作时，必须采用：

```text
先审查、后方案、再集中确认、最后批量执行。
```

规则：

1. 读取、审查、分析阶段可直接执行。
2. 创建 Issue、创建 PR、写文件、更新文件、添加评论、合并 PR 等写操作前，必须先输出拟执行 GitHub 操作清单。
3. 用户一次性确认后，再集中执行。
4. 禁止一边分析一边零散触发多个确认。
5. 执行完成后必须汇报分支、Issue、PR、changed files、CI 状态和 merged-main 状态。

## 11. 审计归档规则

重大治理审计、阶段复盘、分支治理审计、Issue/PR 治理审计、AI 执行规范调整，必须归档到：

```text
docs/project-brain/audits/
```

不得只保留在聊天记录中。

审计归档至少应包含：

- 审计背景
- 审计范围
- 主要发现
- 风险判断
- 整改建议
- 验收标准
- 关联 Issue / PR

## 12. 路线约束

必须坚持：

- Qt 6.8.3
- QML
- CMake
- Industrial Design System
- 模型驱动

明确不做：

- 不做 Web 重构
- 不偏离 Qt 技术路线
- 不把 Runtime 改成浏览器壳
- 不用 React / Vue / Electron 替代 Designer 或 Runtime 主线

## 13. 新概念冻结

当前阶段禁止继续引入新的战略概念。

只围绕已确定主线推进：

- DataFlow
- EventFlow
- RuntimeGraph
- Industrial Design System
- ProtocolAdapter
- AlarmState
- TrendService

## 14. 视觉资产入库检查

Huayan 不再笼统禁止图片资源。新负责人 / 新 AI 必须区分正式工业视觉资产与环境污染内容。

允许提交：SVG 图标、工业状态图、HUD 叠加元素、告警状态视觉、高保真组件图、煤矿综采场景视觉元素、Runtime 状态表达资产、必要 PNG 正式 UI 资源。

禁止提交：宿主机环境截图、个人敏感信息、桌面 / 任务栏 / 浏览器标签、本机路径 / 用户名、无关图片、临时测试截图、风格混乱且无明确用途的生成图片。

正式资产建议目录：

- `assets/ui/industrial/`
- `assets/ui/icons/`
- `assets/ui/status/`
- `assets/ui/hud/`
- `assets/ui/device/`

视觉资产 PR 必须说明：资产用途、资产目录、是否含敏感信息：否、是否含宿主机环境：否、QML 接入建议。

## 15. GUI 证据规则

允许提交纯 Huayan 界面截图。

禁止提交包含以下内容的截图：

- 宿主机桌面
- 私人信息
- 本地路径
- 浏览器标签
- 聊天窗口
- 账号信息
- 与 Huayan 无关的应用窗口

## 16. PR Batch Review 固定格式

```text
- PR:
- Branch:
- Compare main: ahead <n> / behind <n>
- CI conclusion:
- GUI host verification:
- Changed files:
- Epic:
- Task status: drafted / reviewing / ready-to-merge / merged-main / closed
- Branch lifecycle:
- Decision: merge / rebase / close / split / request changes
- Reason:
```

## 17. 恢复开发条件

恢复 V1.1.0.0 新功能开发前必须满足：

1. #76 合并 main。
2. open PR ≤ 2。
3. branch review 清理完成。
4. `current-state.md` 与 GitHub 状态一致。

## 18. 负责人裁决原则

当页面需求、组件需求、Runtime 需求、架构需求冲突时，裁决顺序是：

1. 是否符合“模型驱动分布式工业应用平台”定位
2. 是否符合 Qt/QML 主路线
3. 是否能沉淀到 ProjectDocument / Metadata / DataFlow / EventFlow / RuntimeGraph
4. 页面是否只是入口形态，而不是主线本身

任何与这套原则冲突的表述或任务拆分，都应被修正。

## 19. 执行规则

必须：

- clean workspace
- 基于最新 main
- PR 前确认 changed files
- PR 合并前确认 behind 0
- 等 CI 完成后再声明 success
- 涉及 GUI 时补充宿主机验收
- 区分 drafted / reviewing / ready-to-merge / merged-main / closed
- 重大审计结论进入 `docs/project-brain/audits/`

禁止：

- 直接推 main
- CI 未完成时说 success
- 把 SKIP 写成 PASS
- 把 ready-to-merge 说成完成
- 长期保留无 open PR 的 feature/fix/docs/test/release 分支
- 提交 build/dist/log 缓存
- 在 docs PR 中夹带代码
- 重大治理结论只停留在聊天记录中
