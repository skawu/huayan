# Legacy Code Retirement

This cleanup phase removes repository content that no longer belongs to the active Designer/Runtime architecture.

本轮清理移除了已经不再属于当前 Designer/Runtime 活动架构的仓库内容。

## Removed In This Phase

- Legacy monolith sources under `src/core/`
- Legacy 3D helpers under `src/3d/`
- Legacy editor-only shell code:
  - `shared/components/editor.qml`
  - `shared/components/main.qml`
  - `shared/models/editor/core/`
- Legacy tag manager implementation:
  - `shared/models/core/tagmanager.cpp`
  - `shared/models/core/tagmanager.h`
- Stale C++ example scaffolding tied to the retired monolith
- Stale unit/integration test scaffolding tied to the retired monolith
- Disconnected legacy shared modules:
  - `shared/models/communication/`
  - `shared/models/datasource/`
  - `shared/models/hmi/`
- Obsolete repository maintenance scripts and migration notes:
  - `acceptance_test.sh`
  - `refactor.sh`
  - `MIGRATION_GUIDE.md`
- Obsolete packaging and single-binary tooling:
  - `Dockerfile`
  - `docker-compose.yml`
  - `package.json`
  - `run.sh`
  - `scripts/package_with_deps.sh`
  - `scripts/run.sh.in`
  - `scripts/run.bat.in`
- Retired C++ sample applications:
  - `examples/second_development_scaffold/`
  - `examples/steel_plant_monitoring/`
- Retired outdated manuals and pre-refactor references:
  - `docs/developer_guide.md`
  - `docs/api/api_reference.md`
  - `SCADA_使用指南.md`
  - `用户使用手册.md`
  - `二次开发手册.md`
  - `华颜软件设计文档.md`

## 本轮移除内容

- `src/core/` 下的旧单体源码
- `src/3d/` 下的旧 3D 辅助代码
- 旧的 editor 壳层代码：
  - `shared/components/editor.qml`
  - `shared/components/main.qml`
  - `shared/models/editor/core/`
- 已退休的旧 TagManager 实现：
  - `shared/models/core/tagmanager.cpp`
  - `shared/models/core/tagmanager.h`
- 仍依赖旧单体实现的 C++ 示例脚手架
- 仍依赖旧单体实现的单元/集成测试脚手架
- 已经脱离活动构建链的 shared 遗留模块：
  - `shared/models/communication/`
  - `shared/models/datasource/`
  - `shared/models/hmi/`
- 过时的仓库维护脚本与迁移说明：
  - `acceptance_test.sh`
  - `refactor.sh`
  - `MIGRATION_GUIDE.md`
- 已退休的旧打包与单体启动工具：
  - `Dockerfile`
  - `docker-compose.yml`
  - `package.json`
  - `run.sh`
  - `scripts/package_with_deps.sh`
  - `scripts/run.sh.in`
  - `scripts/run.bat.in`
- 已退休的 C++ 示例应用：
  - `examples/second_development_scaffold/`
  - `examples/steel_plant_monitoring/`
- 已退休的旧手册与重构前参考文档：
  - `docs/developer_guide.md`
  - `docs/api/api_reference.md`
  - `SCADA_使用指南.md`
  - `用户使用手册.md`
  - `二次开发手册.md`
  - `华颜软件设计文档.md`

## Retained

- Active Designer/Runtime build path
- Active top-level tooling scripts:
  - `build.sh`
  - `build.bat`
  - `scada_launcher.sh`
  - `setup_env.sh`
- Shared project/services/widgets core
- Retained QML widget plugins
- Retained QML tests under `tests/qml/`
- QML example assets that do not force the retired monolith back into the build path

## 保留内容

- 当前活动的 Designer/Runtime 构建链
- 当前保留的顶层工具脚本：
  - `build.sh`
  - `build.bat`
  - `scada_launcher.sh`
  - `setup_env.sh`
- `shared/core` 下的工程/服务/控件核心
- 保留的 QML 控件插件
- `tests/qml/` 下保留的 QML 测试
- 不再强制旧单体回流到构建链的 QML 示例资产
