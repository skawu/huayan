# Release Philosophy

## 核心原则

Huayan release-ready 不仅是 CI PASS。

必须同时满足：

- GUI 可运行
- Runtime 可运行
- Scene 可运行
- Industrial Credibility 可接受
- Runtime 气质正确

## 验收分层

### CI

负责：

- 编译
- 单元验证
- Package
- 基础流程

### 宿主机 GUI 验收

负责：

- Runtime 启动
- Scene 验收
- 工业状态表达
- Industrial Runtime 气质
- 视频 Runtime

## 不允许

不允许：

- 只有 CI PASS
- Runtime 无工业可信度
- Runtime Demo 化
- Scene 缺失

## Release 定义

Huayan release 必须：

```text
看起来像工业系统
+
运行起来像工业系统
```
