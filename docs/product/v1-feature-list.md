# 华颜 V1.0.0.0 功能清单

## 1. 版本边界
- 版本号：`V1.0.0.0`
- 项目定位：开源工业 SCADA 第一版
- 目标：用户解压 ZIP 后可直接启动 Designer/Runtime，打开主样例与场景样例并完成最小编辑闭环。

## 2. 功能状态定义
- `Done`：已完成并纳入当前验证链。
- `In Progress`：已进入主线实现，功能可用但仍有收口项。
- `Blocked`：存在阻断问题，暂不能进入发布准入。
- `Not Started`：尚未开始。

## 3. V1.0.0.0 必做功能与状态
| 功能项 | 完成标准 | 状态 |
| --- | --- | --- |
| 工程打开 | Designer 可打开 `.hy` 工程（兼容旧 `.huayan.json`） | Done |
| 工程保存 | Designer 可保存工程且结构合法 | Done |
| Runtime 加载工程 | Runtime 支持 `--project` 加载并显示页面 | Done |
| RuntimeDataBridge 最小数据链 | Runtime 通过 bridge 统一读取 tags，QML 不直连设备 | Done |
| V1 样例数据驱动可见化 | 至少一组字段由运行态 tag 驱动并可验证 | Done |
| 三张核心 P0 页面可运行 | 总览/视频/详情页面在 Runtime 可加载 | Done |
| 不少于 5 个工业场景样例 | `examples/projects/v1/scenarios/` 下不少于 5 个可加载工程 | Done |
| 样例进入 ZIP 包 | ZIP 包内包含主样例、场景样例、样例说明与快速开始 | Done |
| 构建/安装/打包主链 | 顶层 `build/` 可完成 configure/build/install/package | Done |
| 正式 exe 可视启动 | Designer 与 Runtime 正式 exe 可启动 | Done |
| 用户手册骨架 | 用户文档包含样例打开与运行入口 | Done |
| 二次开发文档骨架 | 包含 ProjectDocument/Metadata/Bridge 关系 | Done |
| 最小测试基线 | 回归脚本可覆盖主样例与场景样例加载 | Done |
| 场景编辑闭环自动化 | 场景打开→保存→Runtime 加载闭环脚本稳定通过 | Done |
| **共享资源体系收口** | shared/resources/ 主路径确立，命名规范统一，Designer/Runtime 共用 | Done |
| **第一批正式基础资源** | 20 个基础图标、10 个工业设备图标、5 个占位图、3 个背景、3 个流程资源 | Done |
| **共享组件接入正式资源** | 状态类/告警类/设备类/视频类组件全部接入 shared/resources/ | Done |
| **5 个场景样例视觉质量** | 每个样例使用正式资源，统一风格，无粗糙占位 | Done |
| **资源体系文档** | resource-system-v1.md、icon-and-asset-guidelines-v1.md | Done |
| **资源入包验证** | Invoke-V1ResourceAssetsCheck.ps1 检查资源完整性与引用正确性 | Done |

## 4. 本版不做内容
1. 第四张页面与无边界页面扩张。
2. 真实设备协议驱动实现。
3. IEC 61499 / 4diac 功能实现。
4. 与版本目标无关的大面积视觉重绘。

## 5. 当前封版阻断项
1. 工程打开/保存/Runtime 加载闭环任一失败。
2. 场景样例少于 5 个或任一场景不可加载。
3. ZIP 包缺少主样例、场景样例、快速开始或样例说明。
4. pipeline/package/编码检查任一失败。
5. 最终提交未 push 或仓库状态不干净。
