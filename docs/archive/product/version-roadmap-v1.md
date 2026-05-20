# 华颜 V1 版本路线图

## 重要说明

本文档为 V1.x 版本的短期路线。长期的多年期产品愿景与演进策略请查看：
- **[产品长期路线图](product-roadmap.md)**

每个版本的详细范围与完成条件，请查看：
- **[V1.0.0.0 版本范围](../release/version-scope/v1.0.0.0.md)**
- **[V1.1 版本范围](../release/version-scope/v1.1.md)**
- **[V1.2 版本范围](../release/version-scope/v1.2.md)**

---

## 1. 当前版本目标
- 当前版本：`V1.0.0.0`
- 版本定位：开源工业 SCADA 第一版
- 核心要求：开箱即用，用户可直接启动程序并运行样例。

## 2. V1.0.0.0 交付边界
1. 工程打开/保存/Runtime 加载闭环可用。
2. RuntimeDataBridge 提供最小运行态数据入口。
3. 三张核心 P0 页面可运行。
4. 主样例 + 不少于 5 个工业场景样例可加载。
5. 样例工程进入 package，且 package 内含 quick start 与样例说明。
6. 用户手册骨架、样例说明、二开文档骨架可查。
7. 顶层 `build/` 的 configure/build/install/pipeline/package 可复现。

## 3. 发布形式判断
1. ZIP package：`V1.0.0.0` 必须项。
2. NSIS installer：当前阶段非阻断项；如环境缺少 `makensis`，允许先以 ZIP 发布。
3. 后续版本继续推进 NSIS 自动化生成与验收脚本。

## 4. 当前冲刺阶段
### 阶段 A：基础闭环（已完成）
- 完成 ProjectDocument 主链与 RuntimeDataBridge 基础链。
- 建立主样例并打通最小回归入口。

### 阶段 B：开箱即用能力包（进行中）
- 补齐基础控件覆盖清单。
- 增加并维护 5 个工业场景样例。
- 样例进入 ZIP 产物并可批量验证。
- 补齐 package quick start 与样例使用说明。

## 5. 后续版本占位
### V1.1（占位）
1. 扩展 binding/action 可视编辑能力。
2. 扩展更多组件与样例覆盖。
3. 增强自动化回归与测试覆盖。

### V1.2（占位）
1. 协议接入前置能力增强。
2. 测试体系进一步完善。
3. 工程与运行时能力深化。
