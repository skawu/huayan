# Huayan 产品定义

> Status: canonical
> Maintainer: Project Owner
> Last updated: 2026-05-18

## 项目定义

Huayan 是**模型驱动工业应用平台**，不是传统 SCADA/HMI 平台。

SCADA/HMI 在 Huayan 中只是运行展示和监控交互形态之一，不是项目边界本身。

## 目标用户

| 用户角色 | 说明 |
|----------|------|
| 工业应用开发者 | 使用 Huayan 模型和组件库构建工业监控应用 |
| 自动化工程师 | 配置数据源、定义数据流和事件流、调试运行态 |
| 项目交付人员 | 基于行业模板快速交付工程项目 |
| 现场调试人员 | 现场部署 Runtime、连接设备、验证数据链路 |
| 行业模板开发者 | 创建可复用的煤矿/电力/水务等行业应用模板 |
| 平台扩展开发者 | 扩展协议适配器、自定义组件、服务插件 |

## 核心价值

- **工程模型驱动**：ProjectDocument、DataFlow、EventFlow、ProtocolAdapter 构成统一模型，Designer 和 Runtime 共享同一事实源
- **Runtime First**：Runtime 是产品核心，Designer 服务于 Runtime，不把 Designer 做成孤立演示工具
- **本地优先**：工程文件本地存储，不依赖云端，适合边缘和现场部署
- **跨平台**：基于 Qt 6 / QML，支持 Windows、Linux，可扩展到 ARM64
- **行业应用可复用**：煤矿、电力、水务等场景模板可复用，避免从零开始
- **协议适配可扩展**：通过 IProtocolAdapter 接口接入 Modbus、MQTT、OPC UA 等协议
- **可验证可交付**：每个 Issue 可验证、每个 PR 有门禁、每个发布可回滚

## 第一条核心使用路径

```text
创建工程模型 → 定义数据源与 tag → 建立 DataFlow / EventFlow → Runtime 加载 → 行业应用样板验证
```

1. 在 Designer 中创建工程，定义页面和组件布局
2. 配置数据源（Static / Mock / Modbus TCP），定义 tag 映射
3. 建立 DataFlow：tag → BindingModel → UI 属性
4. 建立 EventFlow：UI 信号 → ActionModel → tag 写入
5. Runtime 加载工程，连接数据源，实时驱动 UI
6. 通过行业样板验证链路完整性

## 不做范围

- 不做传统 Web SCADA 替代（Huayan 是本地优先的模型驱动平台，不是浏览器 SCADA）
- 不做云平台（不依赖云端，不要求在线）
- 不做纯画面编辑器（Designer 服务于 Runtime 模型，不是独立画图工具）
- 不做大而全协议平台（协议适配按需扩展，不追求支持所有工业协议）

## 关联 Issue

- #247：产品架构基线
- #259：业务架构与模型驱动主线
- #260：技术架构与组件目录
