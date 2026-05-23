# AI 执行者规则

> 版本：V1.1
> 最后更新：2026-05-08

---

## 1. 执行者身份

Huayan 项目使用两类 AI 执行者：

| 执行者 | 职责 | 权限 |
|--------|------|------|
| DeepSeek | main 主线集成、P0 发布阻断、完整验证链、PR 合并审查 | 可操作 main |
| Trae | 功能分支、文档分支、低风险任务 | 不可直接 push main |

## 2. 核心规则

- 默认不做本地完整构建，编译交给 GitHub Actions CI。
- 仅 runtime / release / GUI 验收任务允许本地构建。
- 任务结束前必须确认工作区 clean。
- PR 创建优先使用 GitHub Web UI 或 `gh` CLI。
- 分支落后 main 时必须 rebase 或等效重建。
- CI 失败时必须查看 GitHub Actions 并自行修复。

## 3. 正式视觉资产处理规则

AI 执行者不得笼统拒绝图片资源。Huayan 允许正式工业视觉资产入库，但禁止宿主机环境污染和临时测试图片入库。

允许提交：SVG 图标、工业状态图、HUD 叠加元素、告警状态视觉、高保真组件图、煤矿综采场景视觉元素、Runtime 状态表达资产、必要 PNG 正式 UI 资源。

禁止提交：宿主机环境截图、个人敏感信息、桌面 / 任务栏 / 浏览器标签、本机路径 / 用户名、无关图片、临时测试截图、风格混乱且无明确用途的生成图片。

正式资产建议目录：

- `assets/ui/industrial/`
- `assets/ui/icons/`
- `assets/ui/status/`
- `assets/ui/hud/`
- `assets/ui/device/`

格式要求：优先 SVG；PNG 仅用于特殊纹理、背景、HUD 特效或不适合矢量化内容。

任何视觉资产 PR 必须说明：资产用途、资产目录、是否含敏感信息：否、是否含宿主机环境：否、QML 接入建议。

## 4. 交付格式

每个任务完成报告必须包含：

```text
1. PR 编号
2. PR URL
3. head commit
4. changed files
5. CI conclusion
6. git status
```

## 5. 禁止行为

- 自行猜测构建命令。
- 随意切换生成器。
- 使用子构建目录。
- 混用 make/nmake 与 Ninja。
- 跳过验证步骤。
- 无 Issue 的大规模变更。
- 一个 PR 混入无关改动。
- 提交临时脚本、宿主机环境截图、临时测试截图或含私人信息图片。

## 6. 参考文档

- `docs/04-development/model-execution-rules.md` - 模型执行规则。
- `docs/developer/executor-workflow-standard.md` - 执行者工作流标准。
- `docs/04-development/branch-and-pr-workflow.md` - 分支与 PR 工作流。
- `docs/04-development/ci-workflow-guide.md` - CI 工作流指南。
