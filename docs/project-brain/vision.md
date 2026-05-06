# Huayan Project Brain：愿景

## 1. 长期定位

Huayan 是开源、轻量、模块化、跨平台、本地优先的现代 HMI/SCADA 平台，长期定位为：

**模型驱动的分布式工业应用平台。**

Huayan 不以传统 SCADA 功能堆砌作为主线，而以工程模型、运行模型、数据流、事件流、服务图和工业设计系统作为核心资产。

## 2. 产品方向

Huayan 的长期演进路径：

```text
V1.0.0.0：开源 SCADA 基础框架与体验版
V1.1.0.0：DataFlow / EventFlow / ProtocolAdapter / AlarmState / TrendService 最小闭环
V1.2.0.0：ServiceGraph、工程校验器、运行模型增强、权限审计
V2.0.0.0+：Distributed Runtime、Visual Flow Editor、边缘协同、模型驱动工业应用生态
```

## 3. 模型驱动原则

Huayan 的产品和技术设计必须优先回答：

1. 这个能力是否能沉淀为工程模型。
2. 这个模型是否可被 Designer 编辑。
3. 这个模型是否可被 Runtime 加载和诊断。
4. 这个模型是否可被 CI、校验器或宿主机验收验证。
5. 这个模型是否为未来分布式 Runtime 和边缘协同留出边界。

## 4. 不做方向

- 不做 Web 重构。
- 不偏离 Qt 技术路线。
- 不把 V1.0.0.0 包装成完整工业现场 SCADA。
- 不用传统功能堆砌替代模型驱动路线。
- 不让 QML 组件直接耦合真实协议。
- 不跳过 ProjectDocument、RuntimeDataBridge、RuntimeGraph 形成私有逻辑。

## 5. 长期兼容方向

Huayan 当前不把某个工业标准作为产品卖点。

未来可研究工业标准模型导入/导出能力，用于提升与外部工业建模工具、工程文件和行业生态的互操作性。
