# 环境与构建基线

> 稳定环境事实。最后更新：2026-08-04（自 `.codebuddy/memory/MEMORY.md` 迁入）

## 工具链版本（固定）

- Qt6 `C:\Qt\6.8.3\msvc2022_64`
- Ninja `C:\Qt\Tools\Ninja`
- CMake 3.30.5
- MSVC 由 qt.toolchain 自动定位（勿手动调 BuildTools 14.44→STL1001）

## 可用配置基线（全绿 70/70）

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
