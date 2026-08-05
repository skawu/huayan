# 环境与构建基线

> 稳定环境事实。最后更新：2026-08-05（07-25~08-05 日志整合补全）

## 工具链版本（固定）

- Qt6 `C:\Qt\6.8.3\msvc2022_64`
- Ninja `C:\Qt\Tools\Ninja`
- CMake 3.30.5
- MSVC 由 qt.toolchain 自动定位（勿手动调 BuildTools 14.44→STL1001）

## 可用配置基线（分 Scope 并列，避免二义）

- **裸 cmake 基线（全绿 70/70）**：

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug \
  -DHUAYAN_BUILD_MQTT=ON -DHUAYAN_BUILD_REALTIME=OFF \
  -DFETCHCONTENT_SOURCE_DIR_SPDLOG=<repo>/dependence/spdlog \
  -DCMAKE_TOOLCHAIN_FILE=C:/Qt/6.8.3/msvc2022_64/lib/cmake/Qt6/qt.toolchain.cmake
```

- **designer Scope CTest 基线（47 例）**：unit 37 / contract 1 / integration 2 / boundary 6 / smoke 1（与上方 70/70 是不同 Scope，勿误判为回归）。
- **`build.cmd` 入口坑**：默认 Qt 解析会命中 `mingw_64`（缺 `QTDIR`），须 `--qt-prefix C:\Qt\6.8.3\msvc2022_64` + 设 `$env:QTDIR`，且 `C:\Qt\Tools\Ninja` 须入 PATH。

## Kit / 工具链回退

- Kit 附带目录回退：`<QtRoot>/Tools/Ninja`、`<QtRoot>/Tools/CMake_64/bin` 不在 PATH 时的解析回退路径。
- `qt_kit.kit_id_from_prefix` 需编码架构后缀并区分 llvm-mingw（否则官方 Qt 4 Kit 并存时 ambiguity 失败）。
- **本机能力边界（稳定）**：Windows MSVC 宿主，无 Linux / GCC / Clang / 显示器；三平台矩阵与人工截图目检本机永不可达，相关验收须交 CI/用户侧。

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug \
  -DHUAYAN_BUILD_MQTT=ON -DHUAYAN_BUILD_REALTIME=OFF \
  -DFETCHCONTENT_SOURCE_DIR_SPDLOG=<repo>/dependence/spdlog \
  -DCMAKE_TOOLCHAIN_FILE=C:/Qt/6.8.3/msvc2022_64/lib/cmake/Qt6/qt.toolchain.cmake
```

## 运行 / ctest 环境

- 须把 `C:\Qt\6.8.3\msvc2022_64\bin` 加 PATH（否则 0xc0000135）。
- QML2_IMPORT_PATH 指 Qt qml 目录。
- 缓存污染：删 `build/CMakeCache.txt` + `build/_deps` 重配。
- spdlog 需离线源 `-DFETCHCONTENT_SOURCE_DIR_SPDLOG=<repo>/dependence/spdlog`（partial clone 无网络时必带）。
- **worktree submodule 物化**：worktree 中 5 个本地 submodule 工作树为空，须 `git -C dependence/<m> checkout -f <sha>` 物化，否则 FetchContent 联网卡死。
- **clean worktree submodule 克隆法**：`-c protocol.file.allow=always -c submodule.<path>.url=<主检出本地路径>` 从本地克隆；libmodbus 首次克隆后目录空需 `git submodule update --force --checkout`。
- **GitCode 远程治理约束**：`gitcode.com/api/v4` 被 CloudWAF 稳定返回 418（三种客户端均如此）；`api.gitcode.com/api/v5` 可用；官方 GitCode MCP 无 `delete_branch`，删分支只能走 `git push origin --delete`。
