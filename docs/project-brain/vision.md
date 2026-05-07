# Huayan Project Brain：愿景

> 版本：V1.1
> 最后更新：2026-05-07

---

## 1. 长期定位

Huayan 是基于 **Qt 6.8.3 / QML / CMake** 的开源、轻量、模块化、跨平台、本地优先现代 HMI/SCADA 项目，长期定位为：

**模型驱动的分布式工业应用平台。**

Huayan 不以传统 SCADA 功能堆砌作为主线，而以工程模型、运行模型、数据流、事件流、服务图和工业设计系统作为核心资产。

## 2. 技术路线边界

必须坚持：

- Qt 6.8.3。
- QML。
- CMake。
- Qt 风格。
- Industrial Design System。
- 本地优先。
- 模型驱动。

明确不做：

- 不做 Web 重构。
- 不偏离 Qt 技术路线。
- 不把 Designer 改成 Web 应用。
- 不把 Runtime 改成浏览器壳。
- 不用 React / Vue / Electron 替代 Designer 或 Runtime 主线。

Web、远程访问、云边协同等方向未来只能作为可选扩展或集成能力研究，不能改变 Qt/QML 主线。

## 3. 模型驱动主线

Huayan 的核心演进路径：

```text
ProjectDocument
  → DataFlow
  → EventFlow
  → ProtocolAdapter
  → AlarmState
  → TrendService
  → RuntimeGraph
  → ServiceGraph
  → Distributed Runtime
```

关键术语：

| 术语 | 正确理解 | 错误理解 |
|---|---|---|
| DataFlow | 数据源节点到组件属性的数据流 | 控件属性配置 |
| EventFlow | 触发事件到 Runtime 分发和反馈的事件链 | 按钮行为配置 |
| ProtocolAdapter | 外部协议进入 RuntimeDataBridge 的数据源节点 | UI 直接接协议 |
| AlarmState | 规则驱动状态机 | 告警列表 |
| TrendService | 数据流观察和时间序列服务 | 假曲线控件 |
| RuntimeGraph | Runtime 加载工程后的运行模型 | 单个页面加载结果 |
| Industrial Design System | 工业模型可视化组件体系 | 随机 QML 样式 |

## 4. 版本路线

| 版本 | 定位 | 重点 |
|---|---|---|
| V1.0.0.0 | 开源 SCADA 基础框架与体验版 | Designer / Runtime / `.hy` / 样例 / package 可运行 |
| V1.1.0.0 | 模型驱动最小闭环 | DataFlow / EventFlow / ProtocolAdapter / AlarmState / TrendService |
| V1.2.0.0 | 运行模型增强与工程治理 | RuntimeGraph / ServiceGraph / 工程校验器 / 权限审计 |
| V2.0.0.0+ | 分布式工业应用平台 | Distributed Runtime / Visual Flow Editor / 边缘协同 / 模型驱动生态 |

## 5. 决策原则

所有新需求必须回答：

1. 是否符合 Qt/QML 技术路线。
2. 是否符合模型驱动方向。
3. 是否沉淀为 ProjectDocument / RuntimeGraph 可识别的模型。
4. 是否需要 Designer 可视化编辑。
5. 是否需要 Runtime 可诊断运行。
6. 是否需要 CI 或 GUI 宿主机验收。
7. 是否会把项目拉回传统 SCADA 功能堆砌。

## 6. 长期兼容方向

Huayan 当前不把某个工业标准作为产品卖点。

未来可研究工业标准模型导入/导出能力，以提升与外部工业建模工具、工程文件和行业生态的互操作性。

该方向属于长期研究，不作为 V1.1.0.0 或 V1.2.0.0 发布承诺。
