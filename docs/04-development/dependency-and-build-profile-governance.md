# Huayan 依赖入口与构建 Profile 治理

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-06-16
> Issue: #694, #696, #711

## 1. 目标

本文定义 Huayan 第三方依赖入口、供应链目录和构建 Profile 的治理规则。

本文件先建立规则与第一阶段兼容入口，不立即修改 CMake 默认行为，不升级第三方依赖，不新增依赖。

## 2. 当前问题

当前依赖和构建入口存在以下风险：

1. 多个业务目录各自处理第三方依赖。
2. Paho MQTT、spdlog、PostgreSQL/libpq 等依赖入口分散。
3. 部分 fallback 逻辑使用临时路径，不适合长期离线构建和跨平台构建。
4. 根 CMake 默认构建范围偏大，新 Worker 或 CI 做最小验证时容易被服务、网关和外部依赖拖累。
5. 构建选项已经存在，但缺少面向业务架构和部署模式的 Profile 规则。

## 3. 依赖统一入口规则

### 3.1 目录职责

| 目录 | 职责 |
|---|---|
| `cmake/` | 统一维护依赖发现、fallback、构建 profile 和平台差异处理 |
| `third_party/` | 保存 vendored 或 bundled 的第三方代码、补丁、许可证说明和本地镜像说明 |
| `docs/04-development/` | 保存依赖审查、供应链、安全门禁、SBOM 和构建规则 |
| 业务目录 | 只声明使用依赖，不自行引入未登记依赖 |

### 3.2 第一阶段 CMake 模块

#711 第一阶段已经建立以下兼容入口草案：

```text
cmake/
  Dependencies.cmake
  DependencyOptions.cmake
  PahoMqtt.cmake
  Spdlog.cmake
  PostgreSQL.cmake
  LibModbus.cmake
```

这些模块当前用于集中表达依赖发现和离线 fallback 策略。业务目录仍可保持现有逻辑，后续通过独立 PR 逐个迁移。

尚未落地但仍建议保留的后续模块：

```text
cmake/
  BuildProfiles.cmake
  QtModules.cmake
```

### 3.3 依赖登记字段

每个第三方依赖至少应登记：名称、版本、来源、许可证、使用模块、是否默认启用、离线构建策略、安全审查状态、THIRD-PARTY-NOTICES 状态和 SBOM 状态。

### 3.4 禁止事项

1. 业务目录不得新增未登记 `FetchContent`。
2. 不得在业务目录硬编码临时依赖路径作为长期方案。
3. 不得引入 GPL-only 或 Commercial-only 依赖污染核心项目。
4. 不得通过删除日志、断言、错误处理来绕过依赖失败。
5. 不得把本地临时依赖包路径写成唯一构建路径。

## 4. 当前依赖入口初步清单

| 依赖 | 当前使用位置 | 当前风险 | 第一阶段入口 |
|---|---|---|---|
| Qt 6.8+ | root / designer / runtime / shared | 需要持续审查模块许可证 | 后续 `cmake/QtModules.cmake` |
| spdlog | shared / services | 多处 FetchContent 可能重复 | `cmake/Spdlog.cmake` |
| Paho MQTT | runtime / realtime / gateways | fallback 重复，路径治理不足 | `cmake/PahoMqtt.cmake` |
| libpq | services/project-mgmt | 本地路径硬编码风险 | `cmake/PostgreSQL.cmake` |
| libmodbus | third_party / shared | 与 shared 耦合过深 | `cmake/LibModbus.cmake` |

## 5. 构建 Profile 规则

| Profile | 目标 | 包含范围 | 默认建议 |
|---|---|---|---|
| `runtime-minimal` | V0.1/V0.2 最小 Runtime 闭环 | Runtime、shared core、mock/static、smoke tests | 新 Worker 默认 |
| `designer` | Designer 工程 IDE | Designer、shared model、必要 QML | 按需 |
| `desktop-core` | 桌面核心开发 | Designer + Runtime + shared core | 开发主线 |
| `backend-local` | 后端服务原型 | selected services | 按需 |
| `gateway-dev` | 协议网关开发 | gateways + adapter deps | 按需 |
| `full-platform` | 完整平台构建 | core + apps + services + gateways + tests | 发布前 |
| `ci-smoke` | 低成本 CI 验证 | 编码、最小构建、关键测试 | CI 候选 |

## 6. 与现有选项的映射

| 现有选项 | 目标 Profile 关系 |
|---|---|
| `HUAYAN_BUILD_CORE` | `runtime-minimal`、`designer`、`desktop-core`、`full-platform` |
| `HUAYAN_BUILD_REALTIME` | `backend-local`、`full-platform` |
| `HUAYAN_BUILD_PROJECT_MGMT` | `backend-local`、`full-platform` |
| `HUAYAN_BUILD_GATEWAYS` | `gateway-dev`、`full-platform` |
| `HUAYAN_BUILD_TESTS` | 所有 profile 可选择启用，CI profile 必须启用必要子集 |

## 7. 默认构建原则

1. 默认构建应优先服务最小可信闭环。
2. 服务、网关、外部数据库、外部 broker 不应无条件进入最小 Runtime 验证链路。
3. release 前可以使用 `full-platform`。
4. CI 应按 PR 影响范围选择 profile，避免无意义消耗。
5. 后续修改默认构建行为必须单独 Issue / PR，并附本地验证证据。

## 8. 验证要求

文档类变更至少执行：

```bash
python tools/ai-governance/check_text_encoding.py
```

真正修改 CMake 时，必须至少执行：

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
cd build && ctest --output-on-failure
python tools/validation/validate_v0_1.py --build-dir build
```

如果只是新增未被主构建 include 的兼容草案，也必须至少通过 CMake 语法审查或后续本地 configure 验证后再关闭任务。

## 9. 后续任务

1. 新增 `cmake/BuildProfiles.cmake` 草案。
2. 新增 `cmake/QtModules.cmake` 草案。
3. 将 Runtime 的 Paho MQTT 逻辑迁移到 `cmake/PahoMqtt.cmake`。
4. 将 Realtime Service 的 Paho MQTT / spdlog 逻辑迁移到统一入口。
5. 将 Gateways 的 Paho MQTT 逻辑迁移到统一入口。
6. 将 libpq 路径切换为 `HUAYAN_LIBPQ_ROOT` 或系统 PostgreSQL 查找。
7. 为 `third_party/` 补充 README 和许可证登记。
8. 建立 advisory 级依赖入口检查脚本。

## 10. 本轮不做范围

- 不修改现有 CMake 默认值。
- 不替换依赖版本。
- 不新增第三方依赖。
- 不生成正式 SBOM。
- 不改变 CI workflow。
- 不一次性替换所有业务目录依赖逻辑。
