# 华颜 V1.0.0.0 功能清单（开箱即用）

## 1. 版本边界
- 版本号：`V1.0.0.0`
- 项目定位：开源工业 SCADA 第一版
- 版本目标：用户下载后可直接打开样例工程、运行样例工程，并理解基础控件组合方式。

## 2. V1.0.0.0 必做功能与状态

| 功能项 | 完成标准 | 当前状态 |
| --- | --- | --- |
| 工程打开 | Designer 可打开 `.huayan.json` 工程 | In Progress |
| 工程保存 | Designer 可保存工程且结构合法 | In Progress |
| Runtime 加载工程 | Runtime 支持 `--project` 加载工程并显示页面 | Done |
| RuntimeDataBridge 最小数据链 | Runtime 通过 bridge 统一读取 tags，QML 不直连设备 | Done |
| RuntimeDataBridge 数据展示增强（PR-CA） | 支持 `string/number/bool/array/object` 与 `sourcePath` 读取 | Done |
| V1 样例数据驱动可见化（PR-CA） | 至少一组组件字段由运行态 tag 驱动并可验证 | Done |
| 三张核心 P0 页面 | 总览/视频/详情可运行 | Done |
| 基础组件集 | 基础控件清单可查，主链组件可复用 | In Progress |
| 不少于 5 个工业场景样例（PR-CB） | `examples/projects/v1/scenarios/` 下不少于 5 个可加载工程 | Done |
| 样例进入 package（PR-CB） | ZIP 内包含主样例、场景样例与样例说明 | Done |
| 构建/install/ZIP | 顶层 `build/` 可完成 configure/build/install/package | Done |
| 正式 exe 可视启动 | Designer 与 Runtime 正式 exe 可启动 | Done |
| 用户手册与样例说明 | 用户文档含样例打开、运行说明 | In Progress |
| 二次开发文档骨架 | 二开文档包含 ProjectDocument/Metadata/Bridge 关系 | In Progress |
| 最小测试/回归入口 | 至少有工程闭环与样例批量验证入口 | Done |

## 3. PR-CB 功能包完成标准
1. RuntimeDataBridge 可提供多类型 tags（含 array/object）。
2. V1 主样例与 5 个场景样例可被 Runtime 加载。
3. 场景样例满足：至少 5 个组件、3 条绑定、1 条动作。
4. `Invoke-V1SampleProjects.ps1` 批量验证通过。
5. ZIP 包含主样例、场景样例与样例说明文档。

## 4. 非功能底线
1. 文档/脚本/样例统一 UTF-8（无 BOM）。
2. 验证链统一使用顶层 `build/`。
3. 发布结论必须基于真实命令输出，不使用“理论通过”。
4. 最终提交必须 push 且仓库状态干净。

## 5. V1.0.0.0 不做内容
1. 第四张页面与无边界页面扩张。
2. 真实设备协议驱动实现。
3. IEC 61499 / 4diac 功能实现。
4. 与版本目标无关的大面积视觉重做。

## 6. 封版阻断项
1. 工程打开/保存/Runtime 加载闭环任一失败。
2. 场景样例少于 5 个，或任一场景不可加载。
3. ZIP 未包含样例工程与样例说明。
4. pipeline/package/编码检查任一失败。
5. 最终未 push 或仓库状态不干净。
