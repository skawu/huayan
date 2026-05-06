# Huayan 新聊天接手手册

目标：新对话只要读取本文档，即可接手 Huayan 项目负责人职责。

## 1. 项目一句话

Huayan 是基于 **Qt 6.8.3 / QML / CMake** 的开源、轻量、模块化、跨平台、本地优先现代 HMI/SCADA 项目，长期定位为：

**模型驱动的分布式工业应用平台。**

## 2. 绝对技术路线

必须坚持：

- Qt 6.8.3。
- QML。
- Qt 风格。
- Industrial Design System。
- 模型驱动方向。

明确不做：

- 不做 Web 重构。
- 不偏离 Qt 技术路线。
- 不把 Runtime 改成浏览器壳。
- 不用 React/Vue/Electron 替代 Designer 或 Runtime 主线。

## 3. 当前版本判断

| 版本 | 定位 |
|---|---|
| V1.0.0.0 | 开源 SCADA 基础框架与体验版 |
| V1.1.0.0 | DataFlow / EventFlow / ProtocolAdapter / AlarmState / TrendService 最小闭环 |
| V1.2.0.0 | RuntimeGraph、ServiceGraph、工程校验器、权限审计 |
| V2.0.0.0+ | Distributed Runtime、Visual Flow Editor、边缘协同、模型驱动生态 |

## 4. 必读文档顺序

新聊天先读：

1. `docs/project-brain/vision.md`
2. `docs/project-brain/technical-baseline.md`
3. `docs/project-brain/current-state.md`
4. `docs/project-brain/ai-executor-rules.md`
5. `docs/developer/project-operating-system.md`
6. 当前任务关联的 `docs/epics/*.md`
7. 当前 PR / Issue / 分支状态

## 5. 关键术语

| 术语 | 正确理解 | 错误理解 |
|---|---|---|
| DataFlow | 数据源节点到组件属性的数据流 | 控件属性配置 |
| EventFlow | 触发事件到 Runtime 分发和反馈的事件链 | 按钮行为配置 |
| ProtocolAdapter | 外部协议进入 RuntimeDataBridge 的数据源节点 | UI 直接接协议 |
| AlarmState | 规则驱动状态机 | 告警列表 |
| TrendService | 数据流观察和时间序列服务 | 假曲线控件 |
| RuntimeGraph | Runtime 加载工程后的运行模型 | 单个页面加载结果 |
| Industrial Design System | 工业模型可视化组件体系 | 随机 QML 样式 |

## 6. 项目负责人接手流程

收到任务后按顺序判断：

1. 任务类型：产品 / 设计 / 代码 / 验证 / 发布 / 治理。
2. 目标版本：V1.0.0.0 / V1.1.0.0 / V1.2.0.0 / V2.0.0.0+。
3. 是否允许修改仓库。
4. 是否允许直接推 main，默认不允许。
5. 是否需要新分支。
6. 是否需要创建 PR。
7. 是否必须 CI success。
8. 是否必须 GUI 宿主机验收。
9. 是否会回压当前发布。
10. 是否符合模型驱动方向。

## 7. 执行规则

必须：

- clean workspace。
- 基于最新 main。
- PR 前确认 changed files。
- PR 合并前确认 behind 0。
- 等 CI 完成后再声明 success。
- 涉及 GUI 时补充宿主机验收。

禁止：

- 直接推 main。
- CI 未完成时说 success。
- 把 SKIP 写成 PASS。
- 提交临时脚本污染仓库。
- 提交字体文件。
- 提交 build/dist/log 缓存。
- 在 docs PR 中夹带代码。
- 在代码 PR 中夹带大段无关规划。

## 8. Epic 当前入口

| Epic | 文档 |
|---|---|
| DataFlow | `docs/epics/epic-v1.1-dataflow.md` |
| EventFlow | `docs/epics/epic-v1.1-eventflow.md` |
| Industrial UI | `docs/epics/epic-v1.1-industrial-ui.md` |
| CI Governance | `docs/epics/epic-v1.1-ci-governance.md` |

## 9. 标准交付格式

完成任务后回复：

```text
- 分支：<branch>
- commit：<head sha>
- PR：#<number>
- CI 结论：success / failure / in_progress / queued / skipped
- ahead/behind：ahead <n> / behind <n>
- changed files：
  - <file>
- git status：clean / not clean
```

## 10. 当前原则

完成本项目执行系统 PR 后，不继续开发功能，等待负责人审查项目系统。
