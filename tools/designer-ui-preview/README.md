# Huayan Designer · 界面交互设计候选 UI-first / 第一轮自审
**非产品安装件，不读写实际工程、不连接现场、无业务后端。未通过 Human 体验评审。**

依据：Huayan develop `b9e5f3d32c2074c5dbb4f2868eadddb04f5bb1d8` 当前 IA；G2 冻结视觉参考、HY-UX-DES-001 / 002、HY-UX-DS-001；候选设计合同 `2417d054519d763203e4bb63c15845997048c6ac`。
所有文件为隔离预览，仅用于交互视觉与任务流审查。三枚工业图元来自该 develop 下 assets/primitives/devices/fluid，保留原 SVG 内容（文件名缩短）：
- device-pump-industrial.svg → 同名
- device-tank-neutral.svg → device-tank.svg
- device-valve-industrial-neutral-candidate.svg → device-valve-ball.svg

## 运行（Local CodeBuddy 执行，不要求 Human 手工配置）
使用现有 Qt 6.12.1 Qt Quick 工具，进入本目录，运行 `qml Main.qml`（工具名按已安装 Kit）；若已有 PySide6 6.12.1，可运行 `python run.py`。
使用 Qt Quick Controls、Layouts、Window；资产均相对本目录。无额外第三方业务组件或数据库。未验证 Windows Qt SDK 实际工具路径，必须在 Local 真实环境确认后交 Human 体验。
云端实际测试：PySide6 6.12.1 offscreen/software。命令：
`QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software python run.py --audit`
`QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software python interaction.py`
两份日志与运行截图见 evidence/、audit.log、interaction.log。

## 当前实证边界
- 7 工作区、23 路由，1920×1080 / 1280×720 / 640×480 真实 Qt 渲染；23 路由直接调用不等于全部交互与页面验收。每个尺寸 9 个代表场景截图（启动、创建、总览、定义、画布、点位、逻辑、校验、发布）。
- 主要界面：启动/创建、总览、模型定义/实例、画布/资源/检查器、数据点位、逻辑、校验、趋势、离线模拟、部署/发布，均采用模拟工程事实；部分次级页面仍处于基础表格与状态表达，需逐页专用化。
- 当前实际验证覆盖鼠标开工/新建、键盘 Ctrl+3、图元选择、页签关闭恢复、工作区切换、跨页选中对象、点位选择、错误确认弹窗取消、脏修改退出取消、Ctrl+S/O；没有实际保存、设备控制、运行、构建或发布。
- 仍需：逐页专业设计确认；项目创建/迁移、工程结构设置、模型浏览、页面/资产管理、数据源/绑定、告警/诊断等任务状态进一步丰富；实际 Windows 125%/150% DPI、键盘完整焦点顺序、真实任务可达、自主用户操作、设计系统正式 token/图标治理。现有选择/拖动仅设计态模拟，不宣称真实工业连接对象/端口语义正确。
- 这是第一轮真实运行自审候选，不等于功能开发已开工，不允许合入产品或作为发行。

## R02 — 对象上下文与真实交互深化（未审候选）
在 R01 持久分支候选 ea777c19260af878a59d88ae31064d8ffb97060d 基础上：
- 真实两步命名、选择泵房/双储罐示例、返回保留、空名禁用；独立的 RAM 模拟工程身份/输入参数、定位与保存状态，不连接业务后端。
- 画布按现有 SVG 左/上/右实际端口作示意正交连接；拖动真实位置并更新连接、Inspector 坐标；放大改变实际 viewport，支持滚动，不宣称工业连接业务模型。
- 640 窄窗实际折叠菜单，保存、校验预检、模拟、发布预检、导入、资源与返回；表格滚动，修正向导宽度与上下文。
- 23 个实际输入/状态断言：双储罐工程创建、选中/实际拖动/放大、实例与点位跨页选择、3.90 参数真实键入后返回、窄窗菜单、脏态取消及 RAM 模拟保存、另一个泵房项目独立状态；另外 23 路由直接调用。32 张 PNG（27 个多尺寸代表场景 + 5 个真实交互状态）。
- 仍有剩余页面深度设计、正式 token/图标治理、真实 Windows DPI 和独立工程师任务未验。本候选不申请 Human 验收，不合入产品。
