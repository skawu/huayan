# Huayan Project Structure V0.3 (Refactor Baseline)

## 1. 当前问题（已确认）

当前仓库结构存在三个问题：

### 1.1 分层语义混乱

- `core/` 是平台内核 ✔
- `gateways/` 是协议框架 ✔
- `services/` 已出现，但边界未统一 ❌
- `tests/services/...` 路径结构不一致 ❌

---

### 1.2 服务与库混合

当前状态：

```text
gateways/         = library + runtime + adapter
services/         = deployable runtime
runtime/designer  = Qt UI
```

但问题是：

- service 既引用 gateway 又直接持有 runtime
- gateway 同时承担 framework + adapter + runtime

---

### 1.3 命名体系不一致

当前混用：

- hy_*
- Huayan::
- Hy*

缺乏统一规则。

---

## 2. 推荐目标结构（V0.3 收敛版）

```text
core/                 # 平台内核（纯 C++）
gateways/            # 协议接入框架（库）
services/            # 可部署服务（C++ runtime）
designer/            # Qt UI
runtime/             # Qt runtime UI
shared/              # UI共享模型
examples/            # 示例
scripts/             # 构建/部署工具
tests/               # 测试
```

---

## 3. services 规范（关键）

### 3.1 services 只做三件事

每个 service 必须满足：

1. 生命周期（start/stop）
2. 配置加载（config）
3. 组合 core + gateways

---

### 3.2 services 禁止行为

❌ 不允许：

- 写 UI
- 写 Qt
- 直接操作 TagService
- 绕过 gateway

---

## 4. gateways 规范

### 4.1 gateways 是“库”，不是服务

```text
gateways = protocol translation layer
```

职责：

- protocol -> HyProtocolMessage
- 不包含部署逻辑
- 不包含 service 生命周期

---

## 5. 推荐依赖方向

```text
UI (Qt)
  ↓
runtime/service
  ↓
gateways
  ↓
core
```

禁止反向依赖：

```text
core → gateways ❌
gateway → service ❌
```

---

## 6. 当前已存在结构评估

### 已正确部分

- gateway runtime 已抽象 ✔
- adapter model 已清晰 ✔
- service 已形成入口 ✔

---

### 需要下一阶段修正

- gateway 与 service 边界进一步收敛
- service 引入 config loader 标准化
- tests/services 目录统一

---

## 7. 下一阶段方向（V0.3）

### 必须完成：

- service config loader 标准化
- gateway runtime 生命周期统一
- services/hy-* 命名统一

---

## 8. 总结

当前 Huayan 已进入：

> 从“能跑的系统” → “结构可扩展的平台”

但仍未进入：

> 可规模化工程化阶段（V1 Ready）
