---
doc_id: "HY-UX-EVID-20261112-ABCD"
title: "#1177 / PR #3077 · A→D 连续整改综合验收（2026-11-12）"
locale: "zh-CN"
document_type: "experience-evidence"
source_role: "canonical"
normative_level: "informative"
generation_mode: "manual"
lifecycle_code: "draft"
lifecycle: "草稿"
implementation_scope: "not-applicable"
document_revision: "1.0"
product_baseline: "历史原型（原文所列基线）"
owner: "ux-owner"
approver: "project-owner"
effective_on: null
approved_on: null
last_reviewed: "—"
review_due: null
classification: "internal"
retention_class: "product-lifecycle"
trace_links: ["#1177"]
---

# #1177 / PR #3077 · A→D 连续整改综合验收（2026-11-12）

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-UX-EVID-20261112-ABCD | 1.0 | 草稿 | 历史原型（原文所列基线） |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 体验设计负责人 | 项目负责人 | — | — |
<!-- DOC-CONTROL:END -->

## 目的

历史 A–D 整改综合验收记录，保留原始历史资料用于追溯。

## 适用范围

原文精确源提交和各组验证结果。

## 目标读者

研发与产品评审人员。

## 约束与限制

不扩展为当前正式验收或合并授权。本次只补充文档控制信息，不重新签认原文，不赋予历史资料当前规范效力。

## 相关文档与追踪

关联历史研发线 #1177；具体源提交、验证与文档引用见下方原文。


- 任务入口：云端 Owner 评论 `6811107917`（独立复核，F 未通过；A～E 连续批量）
- 分支 `feature/1177-workbench`；**PR #3077 保持 Draft / NO MERGE**
- 证据采集基线 exact HEAD **`70e470fa5d8d8502dcb992fb8dbb74ddc7d2e163`**（A/B/C 组完成）
- 提交序列：A `cc749658` → B `3f0d7672` → C `70e470fa` → D（本文档）
- 上一轮证据目录 `ux-review/2026-11-12/MATRIX.md` 的 `g5_*` 旧文件名引用已在本轮修正为实际文件名。

## 环境与取证方式（证据分级）

| 项 | 事实 |
|---|---|
| 机器/工具链 | Windows · Qt 6.8.3 msvc2022_64 · CMake/Ninja · Debug |
| 构建 | `build.cmd dev --scope designer --config Debug`，`[ OK ] dev 流水线完成`，**62/62 tests passed** |
| GUI 取证 | `HuayanDesigner.exe --open <abs .hy> --open-page Pxx --geometry WxH --screenshot-path <png> --screenshot-delay-ms`，真实 `windows` 平台窗口 `grabWindow()`；不抢前台、不注入键鼠、抓完进程自动退出 |
| 边界 | 上述截图是**取证模式**，不是 Human 可操作的 D1 验收；无真人拖放/键盘焦点/独立试用证据，不写 PASS |
| 工程样例 | `examples/projects/pump-station-monitoring-canonical.hy`（泵）、`tank-level-monitoring-canonical.hy`（非泵） |
| 启动日志 | `%TEMP%/huayan-designer-startup.log`；本轮最终运行 **0 条 qml warning** |

## 分组交付

| 组 | 提交 | 内容 | 实证 |
|---|---|---|---|
| A | `cc749658` | ① 从 `assets/branding/huayan-logo-single.png` 重新生成多尺寸 ICO（16/32/48/64/96/128/256），`app_icon.rc` 与 `resources.qrc :/huayan-designer.ico` 共用同一文件；删除未获准的新造立方体 SVG（产品代码零引用）。② `qml/workspaces` 13 个 `HyPxx` 有界 `git mv` 为语义名，修正 P07/P08 历史错位，同步 `designer_shell.qrc` / Shell / PageMatrix | ICO blob `8373cbb4…`（未获准）→ **`4f2c9e91…`**（原版几何，预览见 `huayan_original_logo_ico_preview.png`）；P07 显示浏览器、P08 显示定义编辑器（`f_P07_1920.png` / `f_P08_1920.png`）；PageMatrix PASS；Designer.Shell 15/15 PASS |
| B | `3f0d7672` | ① 全局第二层改为真实工程上下文资源树（画面/点位/数据源随 `currentProject` 变化，含空态），保留工作区页面导航。② P02 重做为真正的新建工程向导（空白/模板/导入三类真实命令）；`main.cpp` 逐级上溯定位样例，dev/安装树均可用。③ `HyPrototypeTheme` 41 个原型页 + P01/P04 统一 `HyTokens` 浅色；P01 重做双栏入口消除文字叠压/大空白；P04 补真实统计与上下文卡 | `f_P01_1920.png`、`f_P02_1920.png`、`f_P04_1920.png`；62/62 单测；P02 空白工程信号→P04 由 PageMatrix 断言 |
| C | `70e470fa` | ① `resolveAssetEntry` 覆盖 7 类工业图元、目录命中但入口空时不再返回空 URI；`HyComponentHost` 未加载时显示带类型的诚实错误态；画布绘制编辑器自有的双行图元信息条 + 状态层；冻结/升级按钮语义化并上移。② P12 组件库从深色共享令牌迁到 `HyTokens` 浅色。③ 清除 4 处 QML undefined 警告 | `f_P11_1920.png`、`f_P12_1920.png`；启动日志 qml warning = 0；62/62 单测 |
| D | 本文档 | 综合验收、证据归集、矩阵、失败反例、未解决问题 | 见下 |

## UX-01～UX-14 逐项判定（对照获批 G2/G3 与真实截图）

| ID | 项 | 判定 | 依据与剩余缺口 |
|---|---|---|---|
| UX-01 | 启动与稳定性 | **PASS**（历史证据；P0 根因仍 UNKNOWN） | 本轮每次 GUI 取证进程正常创建窗口/渲染/退出；旧 `QList !isEmpty()` 无原事故符号化栈，不宣称修复 |
| UX-02 | 第一眼视觉品质 | **PARTIAL（显著改进）** | 深浅混搭基本消除（41 页 + P01/P04/P12 统一浅色 `HyTokens`）；P01 无文字叠压、P04 无大空白。**剩余**：P11 部分图元主体仍白、P19/P02 等仍有留白；无真人 125%/150% DPI 对照 |
| UX-03 | 导航与上下文 | **PARTIAL（改进）** | 全局左栏已从静态 P01–P23 菜单换成随工程变化的资源树（画面 1 页、点位 3 点含单位、数据源 0 源空态）；页签仍无关闭/溢出管理，资源树尚未随工作区/选中对象联动 |
| UX-04 | 工程起步 | **PASS** | 打开工程真实落地 P11（非欢迎页）；P02 已是三类真实入口的工程向导，不再「创建页面」；模板源为随程序只读样例的用户副本，失败给明确状态 |
| UX-05 | 画布编辑 | **PARTIAL** | 图元可选中、几何 HUD、对齐吸附、撤销/重做实现在；真人连续拖放→缩放→跨页→保存链未取证 |
| UX-06 | 工业组件与资产 | **PARTIAL** | P12 浅色统一、7 类工业构件可读；`f_P11_1920.png` 中泵卡有真实状态数据，但**部分图元主体仍白卡**（见 `known_gap_P11_white_cards.png`），真实预览内容对那些实例不可见 |
| UX-07 | 模型复用与差异化 | **PARTIAL** | P07 浏览器 / P08 定义编辑器身份已修正；类型升级、冻结/解冻 UI 在，真人闭环未取证 |
| UX-08 | 属性检查器 | **PARTIAL** | G1 稳定 `w.id` 写回 + 过期代理拒绝，`Designer.Shell.InspectorStaleSelection` 正/负例 PASS；仍需选中才填充，缺单位/校验/错误恢复 |
| UX-09 | 数据/Tag/Binding | **PARTIAL** | P14 预览表行不再叠压；资源树显示真实点位名与单位；存在性/类型/质量校验与编码一致性需真人复验 |
| UX-10 | 操作状态/恢复 | **PARTIAL** | dirty/退出确认在；错误对话与失败恢复未逐项取证 |
| UX-11 | 校验/仿真/诊断 | **PARTIAL** | P19 中性空态（不显示假成功）、P20 明确 mock/offline/real 分层；运行校验与问题定位需真人点击 |
| UX-12 | 发布→Runtime | **PARTIAL（改进）** | CLI 导出真实 `RuntimePackage`（泵 + 非泵），独立 Runtime `--package` 接纳两者、篡改 `contentHash` fail-closed 拒绝；**GUI 发布按钮→包→Runtime 全链未经真人点击**；RuntimeSnapshot/激活/签名/部署未接线 |
| UX-13 | 尺寸/性能/输入 | **NOT VERIFIED** | 1280×720 全 23 页 + 1920×1080 关键页截图已出；125%/150% OS DPI、长驻、真实键鼠、性能数据未测 |
| UX-14 | 产品完整性与诚信 | **PARTIAL（改进）** | 原品牌恢复；煤矿/北翼硬编码与内部 API 泄漏已去除；原型页保留成熟度徽标、P16 明确占位。**剩余**：P11 白卡仍需根治，部分页面仍标 `prototype` |

**汇总：PASS 2（UX-01、UX-04）、PARTIAL 11、NOT VERIFIED 1、FAIL 0（但有明确未解决缺陷）。**
限定 CTest 全绿不等于产品验收；本轮**不宣称 UX/F 综合验收通过**。

## 功能操作证据（可复现）

1. **真实 GUI 截图**：本目录 `f_Pxx_1920.png`（12 张关键页）、`f_Pxx_1280.png`（6 张）；另有 1280 全 23 页于取证运行生成。
2. **页面加载回归**：`ctest -R "^Designer\.Shell"` 15/15 PASS（排除 3 个 offscreen `grabWindow` 挂起项）；`build.cmd dev` 全量 62/62 PASS。
3. **P02 工程创建链**：PageMatrix 通过 `createBlankProjectRequested("未命名工程")` 信号断言跳转 P04 且工程身份生效；模板入口经 `createFromTemplate` → `SampleHelper.ensureUserCopy` → `openProjectAt`。
4. **Designer→Runtime**：
   ```
   HuayanDesigner.exe --open examples/projects/pump-station-monitoring-canonical.hy --export-runtime-package pkg.json
   HuayanRuntime.exe --package pkg.json --screenshot-path rt.png
   ```
   泵包 exit 0（`runtime_pump.png`）、储罐包 exit 0（`runtime_tank.png`）、篡改 `contentHash` 包 exit 1（`runtime_tampered_rejected` — 无截图，即不渲染）。
5. **品牌一致性**：`apps/designer/huayan-designer.ico` blob `4f2c9e91…`，由 `assets/branding/huayan-logo-single.png`（blob `c92958ab…`）生成；EXE/任务栏走 `app_icon.rc`，窗口图标走 `resources.qrc`，应用内 logo 走 `designer_shell.qrc` 同一原图；16/32/48/64/96/128/256 多尺寸齐备。
6. **语义命名**：`apps/designer/qml/workspaces` 现为 `HyP03ProjectImportPage.qml` … `HyP23BuildReleasePage.qml`；P07=`HyP07ModelBrowserPage`、P08=`HyP08ModelDefinitionEditorPage`（错位已修）。

## 失败反例与诚实边界

| 反例 | 结果 |
|---|---|
| Runtime 包 `contentHash` 篡改 | exit 1，fail-closed 拒绝，不渲染、不产出截图（`main.cpp` hash mismatch 分支） |
| P19 未运行校验 | 显示「尚未运行验证」空态与中性「错误(0)」，不显示假成功 |
| P16 逻辑与动作编辑器 | 明确占位页（「占位 · 未实现」徽标），不复用 P15 冒充实现 |
| P11 资产预览缺失 | 显示「预览未加载 · 检查资产入口」与工业类型，不用纯白块冒充组件；**但部分已解析实例仍呈白卡，属未解决缺陷** |
| 模板不可用 | P02 显示「未找到随程序安装的样例模板」并引导空白/导入，不做假按钮 |

## 未解决问题（不冒充已完成）

1. **P11 部分图元主体仍是白色块**：本轮增强了资产入口解析、诚实状态层与图元信息条，但 `HyComponentHost` 已加载的预览组件内容对部分实例仍不可见；根因未收敛，需继续用 Qt 源码级/运行时诊断定位（见 `known_gap_P11_white_cards.png`）。
2. **真人输入链未验收**：所有 GUI 截图均为取证模式（自动退出），无真人拖放/键盘焦点/独立试用；D1 仍 NOT VERIFIED。
3. **Runtime 正式合同未闭合**：GUI 发布按钮 → 包 → Runtime 的真人点击链、RuntimeSnapshot/激活/签名/部署、外部 MQTT 现场接入均未验证。
4. **DPI/长驻/性能**：125%/150% DPI、长时间使用、性能数据 NOT VERIFIED；旧 `QList !isEmpty()` P0 根因 UNKNOWN。
5. **资源树联动深度**：目前随工程变化，未随工作区/选中对象联动；页签无关闭/溢出管理。

## 结论

A/B/C 三组代码整改与 D 组证据已提交推送，**限定工程测试 62/62 全绿、QML 警告 0、真实 Windows GUI 截图与 Runtime 正反例齐备**；但 UX 综合验收（F）仍未通过，PR #3077 维持 **Draft / NO MERGE**。Human 可在空闲时主动运行无 `--screenshot-path` 的 `HuayanDesigner.exe` 进行真实操作评审；取证版会抓图后自动退出，不替代该评审。


## 修订记录

- 1.0（2026-12-22）：仅补齐历史资料的文档外壳；原始正文、结果及证据引用保持不变。未新增批准或验收结论。
