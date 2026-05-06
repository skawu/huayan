# Huayan Project Brain：治理规则

## 1. Main 稳定原则

`main` 是稳定主线，任何变更必须通过 PR 审查后合并。

默认规则：

- 不直接推 `main`。
- PR 必须基于最新 `main`。
- PR 合并前 compare main 不应 behind。
- 已合并 PR 不再追加变更，必须使用 follow-up PR。
- 一个分支只服务一个明确目标。

## 2. PR 类型

| 类型 | 示例 | 验证要求 |
|---|---|---|
| docs | PRD、Roadmap、治理文档 | docs-check / 内容审查 |
| design | 高保真设计、交互说明 | docs-check / 设计审查 |
| qml-only | QML 视觉和交互 | QML 轻量构建 + 必要 GUI 验收 |
| shared-core | C++ core / shared 服务 | 双平台 CI |
| runtime | Runtime、release、package | 全流水线 + 宿主机验收 |
| release | 发布收口、release-gates | CI + 宿主机发布验证 |

## 3. CI 与宿主机分工

CI 负责：

- 自动构建。
- 文档检查。
- 路径分类。
- 基础 smoke test。
- 代码和配置是否破坏构建。

宿主机负责：

- Designer 可视化启动。
- Runtime 可视化启动。
- install/package 真实运行。
- Windows Qt/QML 资源验证。
- 截图或录屏证据。

## 4. PASS / FAIL / SKIP

| 状态 | 含义 |
|---|---|
| PASS | 已执行且满足标准 |
| FAIL | 已执行但不满足标准 |
| SKIP | 当前环境不具备执行条件，必须说明原因 |

禁止：

- 把 SKIP 写成 PASS。
- CI 未完成时声明 CI success。
- headless 挂起。
- 用 headless 代替 GUI 真实验收。

## 5. 合并顺序

推荐顺序：

```text
产品定位 / PRD
  → UI/UX 高保真设计
  → 架构骨架
  → 最小代码闭环
  → 样例工程
  → 验证脚本
  → 发布说明 / Known Limitations
```

V1.1.0.0 推荐顺序：

```text
1. 模型驱动 Roadmap / Vision
2. DataFlow / EventFlow / ProtocolAdapter / AlarmState / TrendService PRD
3. UI/UX 高保真设计
4. BindingEngine / ActionExecutor / RuntimeDataBridge 骨架
5. ProtocolAdapter 最小节点
6. AlarmState / TrendService 最小服务
7. Designer UI 编辑入口
8. 样例工程与验证脚本
```

## 6. 分支生命周期

```text
create branch from latest main
  → commit scoped changes
  → create PR
  → CI
  → host verification if needed
  → review
  → merge / revise / close
  → delete or archive branch
```

## 7. 文件污染禁止规则

不允许提交：

- 临时脚本。
- 本地日志。
- 构建产物。
- 大量截图。
- 字体文件。
- 设计源文件。
- IDE 缓存。
- 未说明用途的工具脚本。

如果确需提交验证脚本，必须放在明确目录并说明用途、执行方式和清理规则。
