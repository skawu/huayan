# 华颜 V1.0.0.0 功能清单

## 1. 版本范围
- 版本号：`V1.0.0.0`
- 项目定位：开源工业 SCADA 第一版
- 清单用途：锁定功能边界、完成标准、阻断项与状态

## 2. 必做功能与状态
| 功能项 | 完成标准 | 状态 |
| --- | --- | --- |
| 工程打开 | Designer 可打开 `.huayan.json` 并恢复页面/组件/标签 | In Progress |
| 工程保存 | Designer 可保存到指定路径并输出合法 `ProjectDocument` | In Progress |
| Runtime 加载工程 | Runtime 可通过 `--project` 加载工程并启动页面 | Done |
| 三张核心 P0 页面运行 | Overview / Video / Detail 可启动与切换 | Done |
| RuntimeDataBridge 最小数据链 | Runtime 通过桥接层读写 tags，QML 不直连设备 | Done |
| RuntimeDataBridge 数据展示增强（本轮功能包） | 支持 `string/number/bool/array/object` 组合场景，支持 `sourcePath` 路径读取并驱动页面字段 | Done |
| V1 样例数据驱动可见化（本轮功能包） | V1 样例中至少一组组件字段由运行时 tag 直接驱动并在 Runtime 生效 | Done |
| 正式 V1 样例工程 | `examples/projects/v1/huayan-v1-baseline.huayan.json` 可稳定加载与回归 | In Progress |
| 基础组件集 | 共用基础组件可被模板与样例复用 | In Progress |
| 构建 / install / package | 顶层 `build/` 可完成 configure/build/install/zip | Done |
| 正式 exe 可视启动 | Designer/Runtime 正式 exe 可见启动 | Done |
| release 资料基线 | release 文档、资产规则、校验链可用 | In Progress |
| 用户手册骨架 | 用户可按文档完成基本操作 | In Progress |
| 二次开发文档骨架 | 二开文档覆盖入口、模型、桥接、扩展路径 | In Progress |
| 最小测试基线 | `tests/` 与 `tools/validation/regression/` 提供最小可重复验证入口 | In Progress |

## 3. 本轮功能包完成标准
1. RuntimeDataBridge 能提供并管理 tags，包含 `string/number/bool/array/object` 组合数据。
2. V1 样例 `bindingModels` 能消费 bridge 管理的 tags（含 `sourcePath`）。
3. 页面上至少一组字段/状态/指标由运行态数据驱动并可在 Runtime 验证。

## 4. 非功能底线
1. 文档、样例、脚本统一 UTF-8（无 BOM）。
2. 主链验证只使用顶层 `build/`。
3. 版本验收必须包含：configure/build/install、Designer smoke、Runtime smoke、样例加载、pipeline、zip、编码检查。
4. 发布结论必须基于真实命令输出，不接受“理论通过”。

## 5. 明确不做内容（V1.0.0.0）
1. 第四张页面与更多页面扩张。
2. 大面积视觉重做。
3. 真实设备协议驱动实现。
4. IEC 61499 / 4diac 功能实现。

## 6. 封版阻断项
1. Designer 无法打开正式 V1 样例并保存可用工程。
2. 保存后的工程无法被 Runtime 加载。
3. 样例缺少 `pages/items/tags/bindingModels/actionModels` 任一核心结构。
4. 顶层 `build/` 任一步失败，或 pipeline/zip/编码检查失败。
5. 最终未 push，或仓库状态不干净。
