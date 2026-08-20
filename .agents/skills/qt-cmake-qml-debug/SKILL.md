---
name: qt-cmake-qml-debug
description: Troubleshoot Huayan Qt, QML and CMake failures without becoming a parallel build or validation owner.
---

# qt-cmake-qml-debug

## Purpose

定位 HuayanDesigner、HuayanRuntime 或任务指定 Qt/QML target 的构建、资源、import、启动和运行故障。

本 Skill 只负责复现、缩小范围、确认根因和验证修复方向；最终 required checks、失败分类、Evidence 和 Ready 判断必须移交 `validation`。

## When to use

仅在 Registry 的条件触发满足时使用：

- Qt/CMake 配置、构建或部署失败；
- QML 模块、类型、资源或 import path 无法加载；
- `resources.qrc` / `qmldir` 注册缺失；
- HuayanDesigner、HuayanRuntime 或任务 target 启动失败、白屏、`rootObjects()` 为空或错误页异常；
- 需要定向诊断 ABI、Kit、target、resource、plugin 或运行时依赖。

正常实现和最终验证不默认加载本 Skill。

## Inputs

- 当前 Issue/PR、Route ID、任务 Scope 和 target；
- Registry validation profile 与统一构建指南；
- 当前平台、Qt Kit、编译器、生成器和工具可用性；
- 失败命令、退出码、关键日志和复现步骤；
- 相关 QML、`resources.qrc`、`qmldir`、CMake、启动代码和测试；
- 当前 preset/Scope 报告的实际构建目录，不假设固定 `build/`。

## Outputs

- 可复现故障描述与最小失败条件；
- 根因分类：配置、工具链、target、source/resource 注册、import、ABI、部署、运行时或环境；
- 根因证据和排除过的假设；
- 最小修复建议或任务范围内修复；
- 移交 `validation` 的修复后 changed files、Scope、target、task-specific checks 和限制。

调试成功不等于最终 PASS。

## Steps

1. **确认条件与边界**
   - 确认本 Skill 的 Registry `when` 已命中；
   - 读取 Issue、统一构建指南、当前 Scope/target 和失败证据；
   - 不改变产品流程、架构边界、技术栈或默认构建方法。

2. **使用统一入口复现**
   - 先运行根 `build.cmd` 统一入口：
     - Windows：`build.cmd doctor --scope <scope>`，必要时 `build.cmd dev --scope <scope>`；
     - Linux/macOS：`./build.cmd doctor --scope <scope>`，必要时 `./build.cmd dev --scope <scope>`；
   - 使用 Issue/Registry 指定的实际 Scope；
   - 记录工具链解析、preset、构建目录、target 和失败阶段。

3. **定位 QML 与资源链**
   - 核对 QML 文件路径、module URI、`qmldir`、`resources.qrc` 和 CMake 资源声明；
   - 核对 import path、插件部署、大小写和运行时可达性；
   - 启动问题检查 engine warnings、`rootObjects()`、错误页和任务 target 日志。

4. **定位 CMake 与 target 链**
   - 核对 source/resource 是否加入正确 target；
   - 核对 link、include、compile definitions、install/deploy 和条件开关；
   - 检查 Qt 与标准 C++ 边界、Kit/ABI 和生成器是否与 Scope 一致。

5. **执行定向诊断**
   - 只有统一构建指南允许或定位问题确有必要时，才使用 raw CMake/CTest 查询 target、cache、test 或依赖；
   - 每条 raw 命令必须标注“诊断目的”，不得沉淀为第二默认构建流程；
   - 不固定构建目录，使用统一入口报告的实际目录。

6. **实施或提出最小修复**
   - 只修改 Issue 与 Preflight 允许的文件；
   - 不通过关闭警告、吞异常、删除测试或硬编码本机路径掩盖问题；
   - 范围外根因回写 Issue 并停止扩张。

7. **复现修复并移交**
   - 使用同一复现路径确认原故障不再出现；
   - 记录调试结果和剩余风险；
   - 交给 `validation` 执行完整 profile 和 task-specific checks。

## QA Scenarios

### Scenario: QML 类型在 HuayanRuntime 启动时不可达

- **Preconditions**：任务 target 构建完成，但 engine 报 module/type not found；
- **Method**：使用统一入口确认 Scope 与构建目录，再核对 module URI、`qmldir`、资源声明和 import path；
- **Expected**：定位到唯一注册或部署缺口，并以任务范围内最小修改修复；
- **Evidence**：原始错误摘要、相关 diff、同路径复现结果和移交 Validation 的启动检查。

### Scenario: Qt target 配置后缺少 source/resource

- **Preconditions**：统一入口在指定 Scope 下报告 target/source/resource 错误；
- **Method**：核对 CMake target 图；必要时使用标注目的的 raw CMake target 查询；
- **Expected**：确认路径、条件或 target 归属根因，不切换工具链或创建平行构建入口；
- **Evidence**：doctor/dev 输出摘要、根因文件、修复 diff 和 Validation profile 指针。

## Validation

本 Skill 只验证调试闭环：

- 使用统一入口复现或明确记录无法复现原因；
- 根因有日志、配置或机器事实支持；
- raw CMake/CTest 仅作为有目的诊断；
- 未固定本机构建目录、Qt Kit 或临时路径；
- 修复未越过 Issue 范围；
- 已把最终验证所需输入移交 `validation`。

## GitHub write-back

在当前 Issue/PR 记录：

- 复现命令/方法、环境和失败摘要；
- 根因、排除项、最小修复与 changed files；
- 调试结果与限制；
- `validation` 需要执行的 profile 和 task-specific checks。

调试日志可作为附件；正式结论必须写回 GitHub。

## Forbidden

- 将本 Skill 当作最终 Validation Owner；
- 使用旧产品名、固定 V0.1 smoke 或固定 `build/` 路径；
- 把 `cmake -B ...`、`cmake --build ...`、`ctest ...` 设为默认流程；
- 静默切换 Qt、编译器、生成器、ABI、Scope 或技术栈；
- 删除 warning、日志、错误页、测试或断言来掩盖故障；
- 写入本机绝对路径、凭据、生产配置或客户数据；
- 在无 Owner Gate 时改变产品交互、架构或依赖边界。

## Stop conditions

- 统一入口或 Scope 定义缺失/互斥；
- 需要未批准工具链切换、新依赖、网络或凭据；
- 根因属于产品、模型、架构、冻结 UX 或跨进程契约决策；
- 必须越过 Atomic Task 文件范围；
- 当前证据无法区分环境、基础设施和实现问题；
- 前置 PR、运行环境或目标制品不可用且无法安全复现。

## 3O alignment

- Coding 负责实现；
- 本 Skill 负责故障诊断；
- Validation 负责最终 profile、分类和正式证据；
- Code Review 只审查修复与证据，不替代上述职责。
