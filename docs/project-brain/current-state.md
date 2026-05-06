# Huayan 当前状态

> 版本：V1.0
> 最后更新：2026-05-06

---

## 版本状态

| 项目 | 状态 |
|------|------|
| 当前版本 | V1.1.0.0（开发中） |
| 上一个发布 | V1.0.0.0 |
| 下一个里程碑 | V1.1.0.0 Beta |

## 已完成功能

### V1.0.0.0（已发布）
- [x] SCADA Designer 基础框架
- [x] SCADA Runtime 基础框架
- [x] 项目创建/打开/保存
- [x] 基础 QML 组件库
- [x] Windows 安装包部署

### V1.1.0.0（开发中）
- [x] FlowRuntime 数据流引擎骨架
- [x] BindingEngine 绑定引擎骨架
- [x] ActionExecutor 动作执行器骨架
- [x] CI 路径感知优化（PR #68）
- [ ] 数据流完整实现
- [ ] 事件流机制
- [ ] 工业 UI 组件升级
- [ ] 协议适配器集成

## 当前 Epic

| Epic | 分支 | 状态 |
|------|------|------|
| 数据流引擎 | `feature/v1.1-binding-engine-*` | 🔄 开发中 |
| 事件流 | `feature/v1.1-eventflow-*` | 📋 待开始 |
| 工业 UI | `feature/v1.1-industrial-ui-*` | 📋 待开始 |
| CI 治理 | `feature/v1.1-ci-*` | ✅ 已完成 |

## 开放 PR

| PR | 分支 | 状态 |
|----|------|------|
| #68 | `feature/v1.1-ci-path-aware-optimization` | ✅ CI 通过，待合并 |
| - | `docs/dev-workflow-standardization` | 📋 待创建 |

## 已知问题

- 详见 `docs/release/v1.0.0.0-known-limitations.md`
- BindingEngine 尚在骨架阶段，未接入真实数据
- ActionExecutor 尚在骨架阶段，未接入真实动作
- 协议适配器尚未实现

## 技术债务

- 单元测试覆盖率不足
- 缺少集成测试
- 文档部分落后于代码
