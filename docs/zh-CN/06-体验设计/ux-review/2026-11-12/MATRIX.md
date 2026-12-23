---
doc_id: "HY-UX-EVID-20261112-MATRIX"
title: "Designer G4/G5 验收证据 · 2026-11-12（真实 Windows GUI）"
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

# Designer G4/G5 验收证据 · 2026-11-12（真实 Windows GUI）

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-UX-EVID-20261112-MATRIX | 1.0 | 草稿 | 历史原型（原文所列基线） |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 体验设计负责人 | 项目负责人 | — | — |
<!-- DOC-CONTROL:END -->

## 目的

历史 G4/G5 实机取证矩阵，保留原始历史资料用于追溯。

## 适用范围

原文候选、页面与分辨率。

## 目标读者

研发与产品评审人员。

## 约束与限制

抓图模式不等于独立用户操作。本次只补充文档控制信息，不重新签认原文，不赋予历史资料当前规范效力。

## 相关文档与追踪

关联历史研发线 #1177；具体源提交、验证与文档引用见下方原文。


- 分支：`feature/1177-workbench`（PR #3077，Draft / NO MERGE）
- 方式：真实 `HuayanDesigner.exe --open <pump.hy> --open-page Pxx --geometry WxH --screenshot-path`，默认 `windows` 平台（非 offscreen），窗口抓完即退出，不抢前台/键鼠焦点。
- 分辨率：1280×720 全 23 页 + 关键页 1920×1080。
- 本目录 `.png` 为真实 `grabWindow()` 原图；脱敏样例工程 `examples/projects/pump-station-monitoring-canonical.hy`。

## G4 工业数据 / 校验 / 仿真 / 发布（本轮）

| 项 | 结论 | 证据 |
|---|---|---|
| P14 数据预览表行叠压 | **FIXED**（`09f209df`）| `P14_fixed.png`；根因：delegate 仅 `Layout.fillWidth`（ListView 内无效）致宽度塌缩→改 `width: ListView.view.width`；PageMatrix PASS |
| P19「错误(0)」红条 | **FIXED**（`79b57b96`）| `P19_1280.png`：0 计数页签中性灰 |
| P20 mock/offline/real 分层 | PASS | `P20_1920.png`：`quality=unbound / source=connected(sim)` + 橙色「演示数据/非真实采集，非 RuntimeSnapshot/RuntimePackage 激活」 |
| P23 RuntimePackage 真实产物 | PASS | `P23_1920.png`：`huayan-runtime-package/1.0`（contentHash+manifest），未发布时诚实空态 |
| Runtime 泵包接纳（正例） | PASS | `rt_pump.png`：`--package` exit0，渲染参考标签 pressure/flow_rate/motor_status，SIMULATED·PROTOTYPE 标注，离线 fail-closed |
| Runtime 非泵（储罐）包 | PASS | `rt_tank.png`：exit0，渲染 3 组件 + 温度 38.6，未冒充泵 |
| Runtime 篡改 contentHash（负例） | PASS | exit1，fail-closed 拒绝（`main.cpp` contentHash mismatch → return 1） |

## G5 UX-01～UX-14 逐项判定

| ID | 项 | 判定 | 说明 |
|---|---|---|---|
| UX-01 | 启动与稳定性 | **PASS**（P0 根因 UNKNOWN）| 历史 20s 驻留/26s 退出、无 ASSERT；本轮取证模式同 |
| UX-02 | 第一眼视觉品质 | **FAIL** | P01/P02/P04 深色面板 vs 浅色壳混搭仍在；P15/P19 大片空白 |
| UX-03 | 导航与上下文 | **PARTIAL** | 全局左栏仍固定 P01–P23 目录（非真实资源树）；P05 已读真实工程结构（`P05_1280.png`，北翼硬编码去除）|
| UX-04 | 工程起步 | **PARTIAL** | 打开工程后真实落地 **P11 工作台**（`landing_default_P11.png`，非 P01 欢迎页，此项 PASS）；**P02 新建向导弹窗内容仍稀疏**（仅标题+底部按钮，`P02_1280.png`）→ 该子项 FAIL |
| UX-05 | 画布编辑 | **PARTIAL** | P11 加载真实图元、可选中、真实工业泵；fit/连续拖放缩放未取证 |
| UX-06 | 工业组件与资产 | **PARTIAL（改进）** | P11 真实「1#排水泵 压力1.28MPa/流量86.5m³/h/运行」（`P11_1920.png`）；仍有空白组件框 |
| UX-07 | 模型复用 | **PARTIAL** | P07/P08/P09 存在；UI 级升级/冻结闭环未取证 |
| UX-08 | 属性检查器 | **PARTIAL** | 选中填充真实属性，未选中空提示；G1 已修跨图元误写 |
| UX-09 | 数据/Tag/Binding | **PARTIAL** | P14 真实点位表已修不重叠；P15 用真实标签（`P15_1280.png`）；存在性/类型/质量校验待人机复验 |
| UX-10 | 操作状态/恢复 | **PARTIAL** | dirty/退出确认在；失败恢复未逐项取证 |
| UX-11 | 校验/仿真与诊断 | **PARTIAL** | P19 校验页 0/0/0 中性空态；P20 分层诚实；运行验证需真人点 |
| UX-12 | 发布→Runtime | **PARTIAL（改进）** | P23 真实 RuntimePackage + Runtime 接纳/非泵/篡改负例已验证；完整 Baseline→Snapshot→激活未接线，正文仍露 contentHash/manifest |
| UX-13 | 尺寸/性能/输入 | **NOT VERIFIED** | 多分辨率截图已出；DPI/持续性能未测 |
| UX-14 | 产品完整性与诚信 | **PARTIAL（改进）** | P04 煤矿、P05 北翼、P13 北翼串硬编码均已去除并读真实工程；P01 未见内部 API；残留深色面板（UX-02）仍在 |

## 未通过项（如实列出，不冒充 PASS）
- UX-02 视觉一致性/密度/深色混搭（P0，视觉/IA 整改）。
- UX-03 全局左栏真实资源树（P05 已改，但全局导航仍固定目录）。
- UX-04 P02 新建向导弹窗内容稀疏（打开工程已正确落地 P11 工作台）。

## 复现命令
```
$env:PATH="C:/Qt/6.8.3/msvc2022_64/bin;$env:PATH"
./build/win-msvc-debug-designer/bin/HuayanDesigner.exe --open examples/projects/pump-station-monitoring-canonical.hy \
  --open-page P14 --geometry 1920x1080 --screenshot-path out.png --screenshot-delay-ms 3000
./build/win-msvc-debug-designer/bin/HuayanDesigner.exe --open examples/projects/pump-station-monitoring-canonical.hy \
  --export-runtime-package pkg.json
./build/win-msvc-debug-desktop-core/install/bin/HuayanRuntime.exe --package pkg.json --screenshot-path rt.png --screenshot-delay-ms 3000
```


## 修订记录

- 1.0（2026-12-22）：仅补齐历史资料的文档外壳；原始正文、结果及证据引用保持不变。未新增批准或验收结论。
