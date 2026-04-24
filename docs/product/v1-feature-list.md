# 华颜 V1.0.0.0 功能清单

## 1. 版本范围
- 版本号：`V1.0.0.0`
- 项目定位：开源工业 SCADA 第一版
- 本清单用途：锁定封版范围、完成标准、阻断项与状态

## 2. 必做功能清单与状态
| 功能项 | 完成标准 | 当前状态 |
| --- | --- | --- |
| 工程打开 | Designer 可打开 `.huayan.json`，页面/组件/标签恢复到可编辑状态 | In Progress |
| 工程保存 | Designer 可保存到指定路径，输出合法 `ProjectDocument` | In Progress |
| Runtime 加载工程 | Runtime 可通过 `--project` 加载工程并启动页面 | Done |
| 三张核心 P0 页面可运行 | Overview / Video / Detail 三页可在 Runtime 启动与切换 | Done |
| RuntimeDataBridge 最小数据链 | Runtime 可通过桥接层读取 tag 并驱动 binding | Done |
| 正式 V1 样例工程 | `examples/projects/v1/huayan-v1-baseline.huayan.json` 可被 Runtime 加载 | In Progress |
| 基础组件集 | 共用基础组件与页面组件可被模板与样例复用 | In Progress |
| 构建 / install / package | 顶层 `build/` 可完成 configure/build/install/zip | Done |
| 正式 exe 可视界面启动 | Designer/Runtime 正式 exe 可见启动并有验收截图 | Done |
| 版本截图与 release 资料 | `docs/release/screenshots/v1.0.0.0/` 与 release 文档齐备 | In Progress |
| 用户手册骨架 | 用户手册骨架可指导基本操作 | In Progress |
| 二次开发文档骨架 | 二开文档说明入口、模型、桥接、扩展路径 | In Progress |
| 最小测试基线 | 新 `tests/` 目录具备 smoke+unit 最小基线入口 | In Progress |

## 3. 非功能底线
1. 文档、样例、脚本统一 UTF-8（无 BOM）。
2. 所有主链验证只使用顶层 `build/`。
3. 版本验收必须包含：configure/build/install、Designer smoke、Runtime smoke、样例加载、pipeline、zip、编码检查。
4. 发布结论必须基于真实命令输出，不接受“理论通过”。

## 4. 明确不做内容（V1.0.0.0）
1. 第四张页面与更多页面扩张。
2. 大面积视觉重做。
3. 真实工业协议驱动实现。
4. IEC 61499 / 4diac 功能实现。
5. 脱离 `ProjectDocument` 的旁路工程链路。

## 5. 封版阻断项
1. Designer 无法打开正式 V1 样例并保存可用工程。
2. 保存后的工程无法被 Runtime 加载。
3. 样例工程缺少 `pages/items/tags/bindingModels/actionModels` 任一核心结构。
4. 顶层 `build/` 任一步失败，或 pipeline/zip/编码检查失败。
5. 最终未 push，或仓库状态不干净。

## 6. 当前重点收口项
1. 工程打开/保存闭环脚本化验收。
2. 正式 V1 样例字段命名与页面职责继续收口。
3. 用户与二开文档补齐“打开→保存→Runtime 加载”最小操作路径。

## 7. 后续版本占位
### V1.1（占位）
- 闭环能力扩展（更多 binding/action 场景）
- 运行态数据能力增强
- 自动化回归范围扩展

### V1.2（占位）
- 协议接入前置能力
- 更完整测试体系
- 工程能力扩展
