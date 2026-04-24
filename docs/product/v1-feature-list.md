# 华颜 V1.0.0.0 功能清单（开箱即用）

## 1. 版本边界
- 版本号：`V1.0.0.0`
- 项目定位：开源工业 SCADA 第一版
- 目标：用户解压 ZIP 后可直接启动 Designer/Runtime、打开主样例与 5 个场景样例。

## 2. V1.0.0.0 必做功能与状态

| 功能项 | 完成标准 | 当前状态 |
| --- | --- | --- |
| 工程打开 | Designer 可打开 `.huayan.json` 工程 | Done |
| 工程保存 | Designer 可保存工程且结构合法 | Done |
| Runtime 加载工程 | Runtime 支持 `--project` 加载工程并显示页面 | Done |
| RuntimeDataBridge 最小数据链 | Runtime 通过 bridge 统一读取 tags，QML 不直连设备 | Done |
| RuntimeDataBridge 数据展示增强 | 支持 `string/number/bool/array/object` 与 `sourcePath` 读取 | Done |
| V1 样例数据驱动可见化 | 至少一组组件字段由运行态 tag 驱动并可验证 | Done |
| 三张核心 P0 页面 | 总览/视频/详情可运行 | Done |
| 基础组件集 | 基础控件清单可查，主链组件可复用 | Done |
| 5 个工业场景样例 | `examples/projects/v1/scenarios/` 下不少于 5 个可加载工程 | Done |
| 样例进入 package | ZIP 内包含主样例、场景样例与样例说明 | Done |
| package 快速开始说明 | ZIP 根目录含 `README_CN.md`，并可引导启动与样例加载 | Done |
| 构建/install/ZIP | 顶层 `build/` 可完成 configure/build/install/package | Done |
| 正式 exe 可视启动 | Designer 与 Runtime 正式 exe 可启动 | Done |
| 用户手册与样例说明 | 用户文档含样例打开、运行说明 | Done |
| 二次开发文档骨架 | 二开文档包含 ProjectDocument/Metadata/Bridge 关系 | Done |
| 最小测试/回归入口 | 至少有工程闭环与样例批量验证入口 | Done |
| Designer 基础属性编辑 | Inspector 支持编辑组件基础属性 | Done |
| 场景样例可编辑闭环 | 打开样例 → 编辑属性 → 保存 → Runtime 加载 | Done |
| 保存后 Runtime 加载 | 保存的工程可被 Runtime 正确加载 | Done |

## 3. 本轮功能包完成标准（PR-CC）
1. 发布包包含 quick start、主样例、5 个场景样例、样例说明。
2. `HyActionEntry` 与 `HyLabeledValue` 可被场景样例实际使用。
3. 至少 2 个场景样例完成 tags / bindingModels / actionModels 增强。
4. `Invoke-V1SampleProjects.ps1` 与 `Invoke-V1RuntimeDataBridgeCheck.ps1` 可覆盖关键结构。

## 4. 安装器与发布形式结论
1. ZIP package 是 `V1.0.0.0` 必需发布形态。
2. NSIS installer 在缺少 `makensis` 环境时不阻断 `V1.0.0.0` 发布。
3. 后续补齐 NSIS 时需保持与 ZIP 同步的样例与说明资产。

## 5. 非功能底线
1. 文档/脚本/样例统一 UTF-8（无 BOM）。
2. 验证链统一使用顶层 `build/`。
3. 发布结论必须基于真实命令输出，不使用“理论通过”。
4. 最终提交必须 push 且仓库状态干净。

## 6. V1.0.0.0 不做内容
1. 第四张页面与无边界页面扩张。
2. 真实设备协议驱动实现。
3. IEC 61499 / 4diac 功能实现。
4. 与版本目标无关的大面积视觉重做。

## 7. 封版阻断项
1. 工程打开/保存/Runtime 加载闭环任一失败。
2. 场景样例少于 5 个，或任一场景不可加载。
3. ZIP 未包含 `README_CN.md`、主样例、场景样例、样例说明。
4. pipeline/package/编码检查任一失败。
5. 最终未 push 或仓库状态不干净。
