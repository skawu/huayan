# Huayan 仓库目录结构专项治理

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-06-15
> Issue: #687, #690, #691, #692, #693, #695, #697

## 1. 目标

本文档把 Huayan 的仓库目录结构从早期 SCADA/HMI 工程形态，收敛到“模型驱动工业应用平台”的业务架构和技术架构表达。

本轮治理先建立事实源、目标结构、命名边界和迁移规则，不直接执行大规模源码迁移。

## 2. 上位原则

Huayan 的目录结构必须服务以下架构事实：

1. Huayan 是模型驱动工业应用平台，不是传统 SCADA/HMI 画面工具。
2. ProjectDocument / ProjectModel 是工程事实源。
3. Designer 是工业应用工程 IDE，负责离线建模、在线调试、部署配置和交付资产管理。
4. Runtime Frontend 只负责交互、呈现和用户操作入口，不拥有协议接入和业务执行规则。
5. Runtime Backend Services 负责 Tag、Binding、Action、Alarm、Trend、History、Audit、Diagnostics、Adapter 和 Deployment 等业务执行边界。
6. ProtocolAdapter / DataSource / Gateway 必须受控接入，QML 不得直连设备或协议。
7. AI 只参与工程辅助、诊断和 sensor-like 分析结果，不参与 Runtime 控制。
8. 工具输出必须通过 Issue / PR 或 canonical 文档进入事实源，不能自动覆盖项目规则。

## 3. 当前目录状态分类

| 状态 | 含义 | 处理规则 |
|---|---|---|
| current | 当前事实源或当前有效实现入口 | 可继续维护，但新增内容仍需符合边界 |
| compatibility | 兼容历史构建、target、安装包或路径 | 保留兼容，不扩大使用范围 |
| adapter | 工具适配或外部工具工作区 | 不得成为 canonical 事实源 |
| migration-candidate | 目标上需要迁移、拆分或重命名 | 通过独立 Issue / PR 分批处理 |
| archive-candidate | 历史过程材料或 superseded 内容 | 后续归档，不作为当前任务源 |
| delete-candidate | 无事实源价值且经审查可删除 | 必须单独 PR，保留可回滚证据 |

## 4. 当前目录专项审计

| 目录 / 文件 | 当前判断 | 状态 | 风险 | 后续处理 |
|---|---|---|---|---|
| `AGENTS.md` | AI Agent 唯一根入口 | current | 低 | 保持根入口，不新增第二入口 |
| `.agents/` | AI 资产主目录 | current | 中 | 继续作为 AI 资产目录，外部工具不得绕过 |
| `docs/` | 文档事实源目录 | current | 低 | 继续按 00-07 + archive 分类维护 |
| `docs/archive/` | 历史资料 | current | 中 | 只读追溯，不可直接领取任务 |
| `README.md` / `README_CN.md` | 项目入口 | current | 低 | 继续强调平台定位 |
| `CMakeLists.txt` | 根构建入口 | current | 中 | 后续引入 profile 规则 |
| `designer/` | Designer 当前实现入口 | current | 中 | 长期目标映射到 `apps/designer/` |
| `runtime/` | Runtime 当前实现入口 | current | 中 | 长期目标映射到 `apps/runtime-desktop/` 和 Runtime Frontend |
| `shared/` | 共享模型、服务、QML、资源混合目录 | migration-candidate | 高 | 需要按 core / services / adapters / ui / infrastructure 拆分 |
| `src/iec61499` → `src/runtime/iec61499` | IEC 61499 模型库 | migrated (2026-07-21, ADR-002) | 低 | 已整体迁入 `src/runtime/iec61499`，保留 `huayan_iec61499_model` 目标名（内部相对 include 不变） |
| `src/rustfs` | RustFS 相关适配 | migration-candidate | 中 | 长期进入 `adapters/storage/rustfs` 或 `infrastructure/storage/rustfs` |
| `src/i18n` | 国际化模块 | migration-candidate | 低 | 长期进入 `platform/i18n` 或 `infrastructure/i18n` |
| `src/runtime/qml` | 疑似历史 Runtime QML 路径 | archive-candidate | 高 | 需与 `runtime/qml` 对比后归档或删除候选 |
| `services/` | 服务化实现入口 | current | 中 | 后续按 build profile 显式启用 |
| `gateways/` | 协议网关入口 | current | 中 | 与 adapters/protocol 分清进程边界 |
| `examples/` | 示例工程和行业模板 | current | 中 | 不应默认混入 Runtime 主资源 |
| `resources.qrc` | 当前全局 QML/资源注册 | migration-candidate | 高 | 拆分 Designer / Runtime / shared UI / examples 资源 |
| `schemas/` | 模型 schema | current | 低 | 属于工程模型事实源支撑 |
| `tests/` | 测试入口 | current | 低 | 继续按模块扩展 |
| `tools/` | 工程工具和验证脚本 | current | 低 | 继续承载治理检查和验证脚本 |
| `cmake/` | 目标依赖与构建模块目录 | migration-candidate | 中 | 应集中依赖入口和 build profile 逻辑 |
| `third_party/` | 第三方依赖目录 | current | 中 | 应补充 README、许可证和供应链规则 |
| `openspec/` | OpenSpec 工具适配工作区 | adapter | 中 | 不能绕过 GitHub Issue / PR 事实源 |
| `.omo/` | OMO 工具过程材料 | adapter / archive-candidate | 中 | 不能覆盖 canonical 文档 |

## 5. 主要风险结论

### 5.1 `SCADA` 上位命名风险

当前根工程、target、安装包和部分 UI 标题仍残留 `SCADA` 命名。短期可以保留兼容，但新代码、新文档、新 target 不得继续把 SCADA/HMI 作为 Huayan 上位定义。

处理策略：

1. 保留 `SCADARuntime` / `SCADADesigner` 的二进制兼容，直到发布策略明确。
2. 新增平台化命名建议使用 `HuayanRuntime`、`HuayanDesigner`、`HuayanPlatform`、`HuayanGateway`。
3. 文档和产品表达统一使用 Huayan / OpenHuayan。
4. 历史 archive 不强行清洗，但不得覆盖 current 文档。

### 5.2 `shared/` 过重风险

`shared/` 当前混合了工程模型、运行服务、协议适配、QML、资源和审计日志。后续必须限制新增内容，并按以下目标拆分：

| 当前内容 | 目标归属 |
|---|---|
| ProjectModel / ProjectDocument | `core/model/` |
| ProjectValidator | `core/validation/` |
| service interface | `core/services/contracts/` |
| embedded service implementation | `core/runtime/embedded/` 或 `services/runtime-backend/embedded/` |
| ProtocolAdapter / Modbus / MockAdapter | `adapters/protocol/` 或 `adapters/datasource/` |
| Widget / Component metadata | `core/model/components/` 或 `ui/shared-qml/metadata/` |
| QML shared components | `ui/shared-qml/` |
| icons / visual assets | `ui/resources/` 或 `assets/` |
| Audit / diagnostics | `core/runtime/audit/` 或 `services/diagnostics/` |

### 5.3 `resources.qrc` 混包风险

`resources.qrc` 不应长期同时承载 Designer、Runtime、shared UI、examples、industry templates。目标拆分：

| 资源类别 | 目标注册入口 |
|---|---|
| Designer QML | `apps/designer/resources.qrc` 或 `designer/resources.qrc` |
| Runtime QML | `apps/runtime-desktop/resources.qrc` 或 `runtime/resources.qrc` |
| Shared UI QML | `ui/shared-qml/resources.qrc` |
| Icons / theme / assets | `ui/resources/resources.qrc` |
| Examples / industry templates | 独立 examples 资源或运行包导出流程 |

新增 examples 不得默认进入 Runtime 主资源。

### 5.4 第三方依赖入口分散风险

业务目录不应各自新增未登记 `FetchContent` 或硬编码临时依赖路径。目标规则：

1. `cmake/Dependencies.cmake` 统一注册依赖。
2. `cmake/PahoMqtt.cmake`、`cmake/Spdlog.cmake`、`cmake/PostgreSQL.cmake` 等集中维护查找和 fallback 逻辑。
3. `third_party/README.md` 记录 vendored、bundled、system dependency 规则。
4. 依赖变更必须同步许可证审查、THIRD-PARTY-NOTICES 和 SBOM 计划。

### 5.5 AI / 工具目录多事实源风险

AI 与工具目录边界：

| 目录 | 规则 |
|---|---|
| `AGENTS.md` | AI Agent 唯一根入口 |
| `.agents/` | 唯一 AI 资产主目录 |
| `docs/05-ai-project-os/` | AI Project OS 制度事实源 |
| `openspec/` | 工具适配工作区，不能绕过 Issue / PR |
| `.omo/` | 工具适配或过程材料，不能覆盖 canonical 文档 |

外部 Skill、Plugin、MCP、hooks、webhook 默认不得启用。

## 6. 目标目录结构

```text
huayan/
  AGENTS.md
  README.md
  README_CN.md
  CMakeLists.txt

  apps/
    designer/
    runtime-desktop/
    diagnostics-console/

  core/
    model/
    validation/
    domain/
    runtime/
    services/
      contracts/

  adapters/
    protocol/
    storage/
    datasource/

  services/
    runtime-backend/
    realtime/
    project-management/
    diagnostics/
    deployment/

  gateways/
  ui/
    shared-qml/
    designer-qml/
    runtime-qml/
    resources/
    themes/

  deployment/
    profiles/
    packaging/
    docker/
    k3s/

  examples/
  sdk/
  schemas/
  tests/
  tools/
  cmake/
  third_party/
  docs/
```

该结构是目标方向，不要求本 PR 创建所有目录。

## 7. 构建 Profile 目标

当前 `HUAYAN_BUILD_*` 选项应逐步映射为 profile：

| Profile | 用途 | 默认建议 |
|---|---|---|
| `runtime-minimal` | V0.1/V0.2 最小可信 Runtime 闭环 | 新 Worker 默认 |
| `designer` | Designer 工程 IDE 本地构建 | 按需 |
| `desktop-core` | Designer + Runtime + shared core | 开发主线 |
| `backend-local` | 本地 Backend Services 原型 | 按需 |
| `gateway-dev` | 协议网关开发 | 按需 |
| `full-platform` | 完整平台开发构建 | 发布前 |
| `ci-smoke` | CI 低成本 smoke | CI 默认候选 |

服务、网关和外部依赖不得无条件进入最小 Runtime 验证链路。

## 8. 后续执行顺序

1. 完成目录事实源审计与目标结构规范：#690、#691。
2. 制定 `shared/` 拆分策略：#692。
3. 制定资源拆分策略：#693。
4. 统一依赖入口和供应链目录：#694。
5. 建立 SCADA 命名兼容策略：#695。
6. 建立构建 Profile 治理策略：#696。
7. 明确 AI / 工具目录边界：#697。

## 9. PR 约束

目录治理 PR 必须遵守：

1. 文档先行，代码迁移后置。
2. 每次源码移动必须有单独 Issue、单独 PR、可回滚证据和本地验证。
3. CMake target 重命名必须保留兼容计划。
4. qrc 拆分必须验证 Designer / Runtime 启动链路。
5. 依赖入口调整必须同步许可证审查。
6. AI 工具目录调整不得启用外部执行链路。

## 10. 本轮不做范围

- 不直接移动源码。
- 不删除历史目录。
- 不改变默认构建行为。
- 不重命名 `SCADARuntime` / `SCADADesigner`。
- 不拆分 `resources.qrc`。
- 不新增第三方依赖。
- 不启用外部工具链。
