# Huayan PR Merge Gate

> 目标版本：V1.1.0.0 起适用  
> 用途：每个 PR 合并前必须按本清单判断，避免旧 PR、重复 Issue、传统 SCADA 功能堆砌和未完成 CI 进入 main。

## 1. 必须先判断 PR 类型

| PR 类型 | 示例 | 合并前最低要求 |
|---|---|---|
| docs-only | PRD、Roadmap、治理文档 | docs-check success，内容边界正确 |
| design | 设计系统、高保真说明、模型可视化 | docs-check success，符合 Industrial Design System |
| qml-only | Designer/Runtime QML UI | CI success，必要 GUI 宿主机验收 |
| shared-core | C++ core、RuntimeDataBridge、BindingEngine | 双平台 CI success，单元/最小验证 |
| runtime/release | Runtime、package、install、resources | CI success + GUI 宿主机验收 |

## 2. 合并前硬门禁

任何 PR 合并前必须全部满足：

- [ ] 基于最新 `main`，compare main 为 behind 0。
- [ ] changed files 与任务范围一致。
- [ ] CI 已完成，且结论为 success。
- [ ] 如 CI 为 queued / in_progress / skipped，不得声明 success。
- [ ] 不包含临时脚本、日志、build/dist、字体文件、无关截图。
- [ ] 不直接推 main。
- [ ] 不覆盖已合并的新主线文档。
- [ ] 不引入与 Qt 6.8.3 / QML 主线冲突的技术路线。
- [ ] 不把 V1.0.0.0 包装成完整工业现场 SCADA。

## 3. 模型驱动门禁

V1.1.0.0 以后，所有产品、设计、代码 PR 必须符合模型驱动术语：

| 方向 | 必须使用 | 禁止退化为 |
|---|---|---|
| Binding UI | DataFlow 定义器 | 控件属性配置表 |
| Action UI | EventFlow 定义器 | 按钮行为配置 |
| Modbus / MQTT | ProtocolAdapter 数据源节点 | UI 直连协议 |
| Alarm | AlarmState 规则驱动状态机 | 静态告警列表 |
| Trend | TrendService 数据流观察节点 | 组件内部假曲线 |
| Runtime | RuntimeGraph | 单页面加载结果 |
| UI | Industrial Design System | 随机 QML 样式或截图拼接 |

不符合本表述的 PR 不应合并，应退回重写。

## 4. GUI 宿主机验收门禁

以下 PR 即使 CI success，也必须补 GUI 宿主机验收：

- Designer 首屏、Inspector、组件库、Binding UI、Action UI。
- Runtime 无参数启动、`--project` 启动。
- install/package、resources、QML import、Qt DLL、platform plugin。
- 工业样例可视化加载。
- 任何影响用户首次 1 小时体验的 PR。

宿主机验收至少说明：

```text
Host OS:
Qt version:
Build/package path:
Designer startup: PASS/FAIL/SKIP
Runtime startup: PASS/FAIL/SKIP
Runtime --project: PASS/FAIL/SKIP
Screenshot/recording evidence: yes/no
Known limitations:
```

SKIP 不等于 PASS，必须说明原因。

## 5. PR Owner 模板

每个新 PR 描述必须包含：

```text
Owner:
- PM Owner:
- Design Owner:
- Implementation Owner:
- Review Owner:

Epic:
Target version:
Model object:
Changed files scope:
CI required: yes/no
GUI host verification required: yes/no
Issue link:
```

缺少 Owner 或 Epic 的 PR，不建议合并。

## 6. Open PR 裁决规则

对于历史 open PR：

- 已被新主线覆盖：关闭。
- 基于旧 main 且 mergeable=false：必须 rebase 后重新审查。
- 术语不符合模型驱动：要求重写，不直接合并。
- 体量过大且无法审查：拆分为 docs/design/skeleton/feature 批次。
- 与当前 Epic 无关：关闭或转后续 backlog。

## 7. Open Issue 去重规则

重复 Issue 必须保留一个主入口，其他 Issue 关闭为 duplicate 或 comment 指向主入口。

建议主入口：

| 方向 | 主入口 | 重复项处理 |
|---|---|---|
| DataFlow Binding UI | #44 | #24 拆成 DataFlow/EventFlow 或关闭为 superseded |
| Modbus ProtocolAdapter | #42 | #4、#10 关闭为 duplicate 或保留为历史背景 |
| MQTT ProtocolAdapter | #11 | #3 关闭为 duplicate |
| Industrial Design System | #34 | #1、#6、#8 作为子项或后续细分 |
| ProductPipeline headless | #23 | 归入 CI Governance，不阻断 GUI 发布体验 |
| Runtime startup lifecycle | #35 | 若已完成 V1.0.0.0 闭环，则关闭或改为 V1.1.0.0 Runtime Launcher |

## 8. 合并前最终回复格式

项目负责人或执行者给出合并结论时必须包含：

```text
- PR:
- Head:
- Compare main: ahead <n> / behind <n>
- CI conclusion:
- GUI host verification: required/not required + result
- Changed files:
- Merge decision: merge / request changes / close / split
- Reason:
```
