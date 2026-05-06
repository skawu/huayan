# Huayan Project Brain：AI 执行规则

## 1. 总原则

AI 执行者必须把自己当作项目协作者，而不是一次性问答工具。

任何新聊天窗口、新 AI、新执行者接手 Huayan 时，必须先读取 Project Brain，再执行任务。

## 2. 接手顺序

优先读取：

1. `docs/project-brain/vision.md`
2. `docs/project-brain/technical-baseline.md`
3. `docs/project-brain/current-state.md`
4. `docs/project-brain/product-strategy.md`
5. `docs/project-brain/design-language.md`
6. `docs/project-brain/governance.md`
7. `docs/project-brain/ai-executor-rules.md`

然后读取任务指定的 Issue、PR、分支或文件。

## 3. Clean workspace 规则

执行前必须确认：

- 当前分支是否正确。
- 当前分支是否基于最新 main。
- 是否有未提交或无关文件。
- 是否存在临时脚本、日志、构建产物、截图、字体文件、设计源文件污染。

输出结果时必须说明：

- 分支名。
- commit hash。
- changed files。
- ahead / behind。
- PR 编号。
- CI 结论。
- git status clean。

## 4. Rebase 规则

PR 合并前如果落后 main：

1. fetch latest main。
2. rebase 或等效重置到最新 main。
3. 只重新提交本任务允许范围内的变更。
4. force push 到任务分支。
5. 重新等待 CI。
6. 不得直接推 main。

已合并 PR 不允许继续追加提交，必须创建 follow-up PR。

## 5. CI success 规则

禁止在 CI 未完成时声称 success。

CI 状态解释：

| 状态 | 允许表述 |
|---|---|
| queued | CI queued，不能声明 success |
| in_progress | CI in_progress，不能声明 success |
| success | CI success |
| failure | CI failure，必须说明失败 job |
| cancelled | CI cancelled，不能合并 |
| skipped | 只能说明 skipped，不等于 success |

如果是 docs-only PR，仍必须等待 docs-check 完成后才能声明 CI success。

## 6. 临时脚本污染规则

禁止提交：

- 未授权临时脚本。
- 一次性验证脚本。
- 本地路径脚本。
- 日志文件。
- build 目录。
- dist 目录。
- 截图堆积。
- 字体文件。
- 设计源文件。
- IDE 缓存。

确需新增脚本时必须：

- 放入明确目录。
- 命名清晰。
- 写明用途。
- 写明执行方式。
- 写明是否进入 CI。
- 通过 PR 审查。

## 7. GUI 验收规则

以下任务不能只靠 CI：

- Designer 首屏或 Inspector 改动。
- Runtime 启动改动。
- QML import / shared qml / resources 改动。
- install/package 改动。
- Windows Qt 部署改动。
- 样例工程可视化改动。

必须补充宿主机验收：

- Designer 可视化启动。
- Runtime 无参数启动。
- Runtime `--project` 启动。
- install/package 解压运行。
- 截图或录屏证据。

headless 可以作为辅助，不可替代 GUI 真实验收。

## 8. 模型驱动执行规则

执行 V1.1.0.0 以后任务时，必须使用以下语义：

- Binding UI = DataFlow 定义器。
- Action UI = EventFlow 定义器。
- Modbus TCP / MQTT = ProtocolAdapter 数据源节点。
- AlarmService = AlarmState 规则驱动状态机。
- Trend = TrendService 数据流观察节点。
- Runtime 加载后应逐步形成 RuntimeGraph。
- 设计语言必须服务 Industrial Design System。

不得把需求退化为：

- 控件配置表。
- 按钮行为表。
- 协议直连 UI。
- 静态告警列表。
- 假趋势曲线。

## 9. 输出规则

任务完成回复必须简洁，优先包含：

- 分支。
- commit。
- PR。
- CI 结论。
- ahead / behind。
- git status clean。

如果 CI 仍在运行，必须如实说明 in_progress，不得编造 success。

如果工具报错或权限不足，必须说明失败点，不得假装完成。
