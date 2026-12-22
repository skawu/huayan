---
doc_id: "HY-UX-EVID-20261111-INDEX"
title: "UX 专项审查 · 真实窗口界面证据（2026-11-11）"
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

# UX 专项审查 · 真实窗口界面证据（2026-11-11）

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-UX-EVID-20261111-INDEX | 1.0 | 草稿 | 历史原型（原文所列基线） |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 体验设计负责人 | 项目负责人 | — | — |
<!-- DOC-CONTROL:END -->

## 目的

真实窗口截图证据索引，保留原始历史资料用于追溯。

## 适用范围

原文记录的 SHA、窗口尺寸及取证方法。

## 目标读者

研发与产品评审人员。

## 约束与限制

截图不能代替真实操作验收。本次只补充文档控制信息，不重新签认原文，不赋予历史资料当前规范效力。

## 相关文档与追踪

关联历史研发线 #1177；具体源提交、验证与文档引用见下方原文。


- 审查对象：PR #3077（Draft）exact HEAD `5b586ca7cba952abe4e79e7a5d097218fafa9d6b`
- 程序：`build/2716/bin/HuayanDesigner.exe` / `HuayanRuntime.exe`（Debug，真实 Windows 平台插件，非 offscreen）
- 分辨率：全部 **1904 × 1041**（客户区；窗口经 `SetWindowPos(SWP_NOACTIVATE)` 置于 1920×1080，无焦点抢占）
- 截图来源：程序自身 `QQuickWindow::grabWindow()`（`--screenshot-path`），非 AI / 非原型图
- Mock/Real：泵/储罐为参考工程（模拟数据）；Runtime 明确标注 `模拟数据 SIMULATED · 原型 PROTOTYPE`、`S0 Trial Bundle`

## 取图命令（普通驻留启动与取证启动分离）
```
# 普通驻留（不自动退出，供 Human 操作）：
.\build\2716\bin\HuayanDesigner.exe
# 逐页取证（应用自身抓图后退出，属取证模式）：
.\build\2716\bin\HuayanDesigner.exe --open <工程.hy> [--open-page Pxx] [--select-widget <id>] [--run-validation] --screenshot-path <png> --screenshot-delay-ms 3200
.\build\2716\bin\HuayanRuntime.exe --package <pkg.json> --screenshot-path <png> --screenshot-delay-ms 2500
```

## 图片清单
| 文件 | 页面 | 工程 | 分辨率 | SHA-256 | 说明 |
|---|---|---|---|---|---|
| ux_welcome.png | 欢迎/落地（无工程） | — | 1904×1041 | 3DFFF6C865E6BF467A2E9CA84002B743B2701132FA004CC2A9B53CFC8F8C5D1B | Human 首屏；含“能力边界”泄露内部 API |
| ux_P01.png | P01 启动/工作台 | 泵站监控样例 | 1904×1041 | 6D4560F17A9C39AAAF2A620ED7C006CD2C9F3E9A86FCD692AB34F192B86BA4EA | 工程已开仍显示开始/继续 |
| ux_P02.png | P02 新建工程向导 | 泵站监控样例 | 1904×1041 | 1A3619E613D4F243A2DA6595AD01C2E29BF40EC977DD6C2017BA4CAF82F6FE04 | 近空白“模板 页面” |
| ux_P04.png | P04 项目驾驶舱 | 泵站监控样例 | 1904×1041 | E034F8557ED5C09CF906F90FD7C741C587C6A91F4ED3703680401E3A8AB50DC4 | 硬编码“煤矿皮带运输总览/PLC/温度/压力” |
| ux_P05.png | P05 工程结构与导航 | 泵站监控样例 | 1904×1041 | 5654481739D86A35FB1368AA0A1756EA27B074461BDCAA3C367AB90593289583 | 硬编码“北翼中央泵站监控工程”树 |
| ux_P07.png | P07 模型浏览 | 泵站监控样例 | 1904×1041 | CE2F1804C9D879355EFB96043F76BC303CC9BA25EC4248A82D1FC33EC4580170 | 4 类工业构件可实例化 |
| ux_P08.png | P08 模型定义编辑器 | 泵站监控样例 | 1904×1041 | DD067D7224EB1605BFD3A1A627C3644D87B48E18B7471B5F4CC59586E7FDB2D5 | 可复用类型定义表单 |
| ux_P10.png | P10 画面编辑器 | 泵站监控样例 | 1904×1041 | 3226AFB8FD2FEA5B8E98958A3E284A7B6A3AB9AF032A9EA1E87117865AC6A135 | 画面页 |
| ux_P11.png | P11 画布（未选中） | 泵站监控样例 | 1904×1041 | 4F5D762E4C8EF753CB3900E76476FBD217D55675A178F2318262BEE8E2EBC607 | 图元加载；Inspector 空 |
| ux_P11_selected.png | P11 画布（选中 pump-01） | 泵站监控样例 | 1904×1041 | 5B59F0F8188F9290DC9E67EB32D3ED8CB31426C4EFE04AF8D0C434691C082C17 | 选中后 Inspector 填充 |
| ux_P13.png | P13 数据管理 | 泵站监控样例 | 1904×1041 | 271C942CA66D5253D6788EB3C36D29894594677037E74DA918467E3317F5BB2C | 数据源；含“北翼皮带”域串 |
| ux_P14.png | P14 Tag 与点位 | 泵站监控样例 | 1904×1041 | B13DD8A5A2566CBB71EF942437736B483B87B9FBEAEEDAA34551B2A9702D27BD | 点位定义/未选中提示/数据预览 |
| ux_P15.png | P15 Binding/动作 | 泵站监控样例 | 1904×1041 | FD26E5EEBEE7D46D0DD2D6047A9B57C47F32AE9806577D447FB06C0BFDA9295F | 绑定与动作配置 |
| ux_P19.png | P19 校验与问题 | 泵站监控样例 | 1904×1041 | 93424D872864F093F9838BA05C90BDCAD1CDC319F459B7CFD99A5408DFDECC18 | 真实校验：1页/6图元/3点位；阻断0 警告1(缺单位) |
| ux_P20.png | P20 预演与仿真 | 泵站监控样例 | 1904×1041 | 4565C2867C83FC9D3B68C2734517C37CD9A0AE88EC6D70501DBCFFDEC1710386 | 隔离仿真，诚实标注非现场 |
| ux_P22.png | P22 部署目标与发布配置 | 泵站监控样例 | 1904×1041 | 3A46A3E18D205F2C4873A04D29FFFD39F11A54FA1CB39C9C11B49E2E403274AD | 目标/依赖清单(outdated) |
| ux_P23.png | P23 构建、发布与证据 | 泵站监控样例 | 1904×1041 | F7E393A5128A627EC57AB64E7B66356AD0D1DCD71201A75BC5F3E27D37C7DB39 | 已接回 RuntimePackage 发布 UI |
| ux_P11_tank.png | P11 画布（非泵） | 储罐液位监控样例 | 1904×1041 | B735E33C0200A992E170F61225991E1046042AB4588BCB8051BE6D4A559C8D53 | 非泵工程；图元聚左上、未 fit |
| ux_P23_tank.png | P23 发布（非泵） | 储罐液位监控样例 | 1904×1041 | 1F557960E51D635F16CDAA21F66715EF729FB71E12CC7509AF8984C642B397AC | 非泵发布页 |
| ux_runtime.png | Runtime 运行 | 泵站运行包 | 1904×1041 | 31C8C30BBD9810CFEC00A8A7A5840B155801310C9344E24F1E5FEB21C0C09D03 | SIMULATED；深色低对比；连接面板 |

> 未覆盖：1280×720 与 125%/150% DPI（需改系统缩放/分辨率，会干扰 Human 当前办公 → 标 `UI-SCALE NOT VERIFIED`，非未做）。


## 修订记录

- 1.0（2026-12-22）：仅补齐历史资料的文档外壳；原始正文、结果及证据引用保持不变。未新增批准或验收结论。
