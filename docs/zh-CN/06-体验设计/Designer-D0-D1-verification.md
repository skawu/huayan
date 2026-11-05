# Designer D0/D1 验证记录（#1177，2026-11-05）

基线：`develop@7a56792f5a1974a73ab0455bc6e2db8278043ec9`（云端 compare 确认）。
本记录对应 #1177 comment 6648676666 的 D0/D1 任务。状态：**CLOUD OWNER TASK PREPARED / MANUAL TRIGGER REQUIRED / LOCAL GUI EXECUTION NOT YET STARTED**（可见 GUI 未执行）。

## 执行环境与隔离探测
- 机器：Windows 10/11（本机），Qt Kit = `C:/Qt/Tools/CMake_64`，CMake preset `win-msvc-debug-designer`。
- 隔离桌面探测：`qwinsta` 仅 `console`(maoxu, Active) + `services`；无 Hyper-V/VM、无远程交互桌面、无第二会话。
- **结论**：无隔离测试会话。按任务约束（不得未经允许抢焦点/覆盖 Human 桌面），**可见 GUI（D0/D1 真实 Qt 交互）由本 Agent 标 `NOT VERIFIED`，绝不冒充 PASS**；仅完成无头/安装/代码可完成事项，D0 候选交付 Human 独立隔离评审。

## 安装验证（D0 候选）
- `build.cmd dev --scope designer`：构建 + 安装成功，`install-smoke` OK，安装 1540 文件；安装报告 `build/reports/install-report.json`。
- **可运行程序（D0 候选，DEBUG 构建）**：`build/win-msvc-debug-designer/bin/HuayanDesigner.exe`（约 5.5 MB，2026-11-05 构建）。
- 注：当前为 DEBUG 预设；正式 D0/D1 安装候选如需 Release，需另跑 Release 预设（本任务未做，避免越界）。

## 工程闭环验证（无头，D1 可验证部分）
`build.cmd verify --scope designer`：**102 项全过，0 失败**（unit 54 + contract 6 + integration 7 + boundary 35，含 QML lint）。覆盖：
- 保存/退出/重开工程事实一致性（binding_lifecycle 系列：P15 新增→保存→解绑→重开不复活；未访问页投影保真；Qt array-like 缓存分支）。
- Binding 语义与来源/运行模式分离的代码层正确性。

## 产品级缺口盘点（代码层，可见交互 NOT VERIFIED）
| 切片/页面 | 状态 | 说明 |
|----------|------|------|
| P01/P02/P04 首屏/工程/模板 | 已实现（组件存在），**可见交互 NOT VERIFIED** | `DesignerWelcomePage`/`NewProjectDialog`/`DesignerHeaderToolBar` 已实现；视觉/截断/焦点待 Human 真实 GUI 评审 |
| P11 画布 | 已实现（组件存在），**可见交互 NOT VERIFIED** | `DesignerCanvasPanel` 工业资产/选择/属性检查器已实现 |
| P14 点位映射 | 已实现（prototype），**可见交互 NOT VERIFIED** | `point-import` prototype |
| P15 正式 Binding | 已实现 + 保存重开正确性已修复（#3073 已 merged） | 无头测试覆盖；可见交互 NOT VERIFIED |
| **P19 校验与问题中心** | **部分实现** | `runValidation()`（HyDesignerShell.qml:255-282）已能检测**悬空绑定**（sourceRef 不存在于 tagManager/tagCatalog）并报 `objectId` + `targetPageId:"P15"` → 支持“缺失 source 并定位”；但完整 Schema/引用/资产/发布校验仍为 AT-02 壳（`state:"empty"`，注释“将在后续任务接入”） |
| **P20 隔离模拟** | 已实现，来源/运行模式分离正确 | 模拟预览明确标 MOCK、REAL 模式下禁用、不连接现场设备/RTDB（HyP20PreviewSimulationPage.qml:305/285）；满足“Mock 不得显示 REAL/LIVE” |
| P23 构建/发布 | 显式 DEMO/Mock，非 D1 | 界面示例不代表真实产物 |

## D0/D1 可见 GUI（真实 Qt 操作）状态
- **D0（真实 GUI 3–5 分钟首屏/画布/Binding 导航、焦点/截断/误触）**：`NOT VERIFIED`——无隔离桌面，且本 Agent 不得抢 Human 桌面；不冒充 PASS。D0 候选 `HuayanDesigner.exe` 已交付，待 Human 在隔离环境一次关键体验评审。
- **D1（用户无命令行/源码/手工 JSON 的完整工程闭环 5–8 分钟）**：可见操作 `NOT VERIFIED`；其**工程闭环（保存/退出/重开/Binding/来源分离/悬空定位）已由无头测试与代码审查验证**。

## 未验证部分（如实标注）
1. 可见 GUI 交互（D0/D1）——需 Human/未参与开发者在隔离桌面执行。
2. 真实非实现者试用——按任务要求必须由 Human 或独立开发者完成，CodeBuddy 自测不得冒充。
3. P19 完整 Schema/引用/资产校验——AT-02 壳未接入。
4. Release 安装候选——未构建。

## 约束遵守
未启用新增付费 API；未绕过权限；未改动 Designer 生产代码（本分支相对 develop 无源码 diff，仅此验证文档）；未关闭 #1177（仅 Refs）。
