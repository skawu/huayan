# 测试目录

## 目的

`tests/` 承载 Huayan 仓库级测试、夹具、基准与测试支持资产。本 README 只提供**当前目录导航、受支持执行入口和验收结果解释规则**；具体测试是否进入某个 Scope 的构建/CTest 图，以当前 CMake 注册和实际配置结果为准。

不要根据目录存在、源文件数量或本 README 的静态清单推断“当前共有 N 个测试”。测试集合会随 CMake 选项、Scope、平台和版本演进。

## 当前目录导航

当前仓库 `tests/` 下包含以下测试域/支持域：

| 目录 | 主要用途 | 是否自动获得 Acceptance credit |
|---|---|---|
| `assets/` | 资产合同、目录/包等相关测试资产 | 否；取决于实际注册与执行 |
| `benchmark/` | 性能/基准测试 | 否；需要明确基准场景与结果 |
| `contracts/` | 合同/golden/候选夹具 | 否；夹具存在不等于测试已执行 |
| `gateways/` | Gateway/协议相关测试 | 否；取决于对应 Scope/选项 |
| `iec61499/` | IEC 61499 模型、功能块、运行语义相关测试 | 否；以 CTest 注册与结果为准 |
| `runtime_bridge/` | Runtime Bridge 边界测试 | 否；以实际注册与结果为准 |
| `runtime_e2e/` | Runtime 端到端/生产链路测试 | 否；必须实际执行对应链路 |
| `rustfs/` | RustFS/存储相关测试 | 否；以实际注册与结果为准 |
| `smoke/` | 最小启动/装载等 smoke 资产 | 否；未运行不得写 PASS |
| `support/` | 测试支持代码/公共夹具 | 不适用；不是独立测试结论 |
| `unit/` | 仓库级单元测试 | 否；以当前 CMake/CTest 注册为准 |
| `v0_2/` | 历史版本/阶段相关测试资产 | 否；不得自动作为当前版本验收 |

目录导航是文件系统事实，不表示每个目录都在每种 build Scope 中加入 CTest。

## 统一验证入口

Huayan 当前唯一公开构建/验证入口为仓库根 `build.cmd`：

```text
build.cmd -> CMake Script Mode -> CMakePresets -> CMake / CTest / CPack
```

### Windows / MSVC 示例

```bat
build.cmd verify --scope runtime-minimal --platform win-msvc --config Debug
```

### Linux / GCC 示例

```bash
./build.cmd verify --scope runtime-minimal --platform linux-gcc --config Debug
```

`verify` 应作为受支持 affected-scope 验证入口。实际 Scope 应根据当前任务受影响产品/模块选择，不要机械把 `runtime-minimal` 用于所有改动。

当前合法 Scope、平台和配置组合由 `build.cmd`、`cmake/scope-targets.cmake` 与 `CMakePresets.json` 定义；README 不复制固定测试数量或完整动态 target 清单。

## 定向 CTest 调查

当对应 preset 已经由受支持构建链配置/构建后，可以在其 build directory 做定向诊断，例如：

```text
ctest --test-dir build/<platform>-<config-lower>-<scope> --output-on-failure
ctest --test-dir build/<platform>-<config-lower>-<scope> --output-on-failure -R <registered-test-regex>
```

例如 Windows/MSVC Debug `runtime-minimal` 的 build directory 为：

```text
build/win-msvc-debug-runtime-minimal/
```

是否存在某个 CTest 名称必须从当前配置的 CTest/CMake 注册读取；不要从历史 README、文件名或旧测试数量推断。

## 如何确认测试是否真正参与验证

对一个希望计入验收的测试，至少确认：

1. **Registered**：当前目标 Scope/配置确实把测试注册进可执行验证图；
2. **Executed**：目标配置下实际执行，而不是只编译、只存在源文件或只在另一个配置运行；
3. **Fail-capable**：测试在该配置具有始终有效的失败路径，不能依赖 Release/NDEBUG 下被移除的唯一断言；
4. **Production-contract relevance**：测试确实观察所声称的当前产品/架构合同，而不是只证明对象可构造或 `check(true)`；
5. **Evidence**：命令、配置、退出码、PASS/FAIL/SKIP/NOT-RUN 与必要日志可追溯。

仅满足“文件存在”“target 能构建”“CTest 有名字”中的任一项，都不足以获得 Release Acceptance credit。

## 结果语义

质量与发布判断必须区分：

- **PASS**：目标合同在已接受配置中实际执行且满足判据；
- **FAIL**：实际执行并观察到合同不满足；
- **SKIP**：测试被框架明确跳过，必须说明原因；
- **NOT-RUN**：因为环境、依赖、前置 blocker 或本轮未执行而没有结果。

`SKIP` 和 `NOT-RUN` 不能写成 PASS。私有仓库 CI/Actions/Checks 状态也不替代本地/正式验收证据。

## 添加或修改测试

新增测试时应遵循当前所属模块/域的 CMake helper 和注册方式，而不是从本 README 复制历史 target 模板。修改前读取：

- 对应目录的 `CMakeLists.txt`；
- 根 `CMakeLists.txt` 与当前 Scope 产品边界；
- `cmake/scope-targets.cmake`；
- 当前 Atomic Task 的 required validation；
- 如涉及 Qt/QML，使用与项目要求一致的 Qt 6.8 Kit/编译器。

新测试必须能够在其声称支持的配置中真实失败；禁止通过删除断言、改成无条件成功或把失败降级为日志来制造绿色结果。

## 相关事实源

- `build.cmd` — 唯一公开构建/验证入口；
- `CMakePresets.json` — preset 组合；
- `cmake/scope-targets.cmake` — Scope → 产品目标；
- `cmake/scripts/HuayanBuild.cmake` — verify/dev/release 执行阶段；
- 各测试域与产品模块 `CMakeLists.txt` — 当前测试注册事实；
- Issue #2719 — false-green / mandatory Acceptance 质量规则；
- Issue #2754 — 本 README 的事实一致性整改。
