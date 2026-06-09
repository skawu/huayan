# SBOM 规范 — 软件物料清单

> Status: draft
> Language: CN
> Maintainer: Release Manager
> Last updated: 2026-06-09
> 关联：THIRD-PARTY-NOTICES.md

本文档定义 Huayan 项目的软件物料清单（Software Bill of Materials, SBOM）规范。所有 release 构建必须按本标准生成 SBOM，确保第三方依赖透明、许可证合规、供应链风险可追溯。

---

## 1. 格式选择

### 1.1 选定格式

SPDX 2.3（ISO/IEC 5962:2021）。

### 1.2 选择理由

| 因素 | 说明 |
|---|---|
| 标准地位 | ISO 国际标准，被 Linux Foundation、OpenSSF、NTIA 等组织广泛采用 |
| 许可证表达 | 原生支持 SPDX License Identifier，与 `THIRD-PARTY-NOTICES.md` 的许可证记录方式一致 |
| 关系模型 | 支持 COMPOUND、CONTAINED_BY、DEPENDS_ON 等组件关系，适合 Huayan 多层依赖（C++ 静态链接、Python pip、Go module） |
| 合规集成 | GitHub Dependency Graph、OSS Review Toolkit、FOSSA 等工具原生支持 SPDX |
| 工具生态 | 校验工具（`spdx-validator`、`spdx-sbom-generator`）和生成工具生态成熟 |

不使用 CycloneDX 的主因：CycloneDX 侧重容器和云原生场景生态，Huayan 当前以 C++ 原生二进制 + 微服务容器为主，SPDX 在许可证合规和静态链接场景表达更成熟。

---

## 2. 输出路径

SBOM 文件的输出路径为：

```
build/sbom/huayan-<version>-spdx2.3.json
```

示例：

```
build/sbom/huayan-v0.8.2.0-spdx2.3.json
```

路径约定：

- `build/sbom/` 为固定输出目录，与构建产物隔离但位于构建树内。
- 文件名编码：`huayan-` + semver 版本号 + `-spdx2.3.json`。
- JSON 格式为 SPDX 2.3 的 JSON-LD 序列化（RDF/XML 可接受，但 JSON 为首选）。
- 每次 release 构建完生成最新文件，不保留历史版本（历史版本由 release 归档管理）。

---

## 3. 生成时机

### 3.1 强制生成节点

| 时机 | 说明 |
|---|---|
| 每次 release 构建 | 执行 `cmake --build` 完成、打包前必须生成 SBOM |
| 每次 pre-release（RC/alpha/beta） | 与正式 release 相同要求 |
| 第三方依赖变更时 | 新增、升级、替换依赖后，下次构建自动更新 |

### 3.2 非强制生成节点

- 本地开发构建：不要求生成，但鼓励开发者在修改 `CMakeLists.txt`、`go.mod`、`requirements.txt` 后手动生成验证。
- CI 日常提交构建：不要求，但 PR 涉及依赖变更时应触发 SBOM 验证门禁。

### 3.3 生成流程要求

1. 编译完成后、打包前执行。
2. SBOM 文件必须随 release 产物归档（纳入 zip / installer / container image）。
3. Release 检查清单中新增条目：SBOM 文件存在且格式校验通过。

---

## 4. 必填字段

SPDX 2.3 文档级字段和包级字段的最小必填集如下。

### 4.1 文档级（SPDX Document）

| 字段 | 说明 | 示例值 |
|---|---|---|
| `spdxVersion` | SPDX 规范版本 | `SPDX-2.3` |
| `dataLicense` | SPDX 数据许可证 | `CC0-1.0` |
| `SPDXID` | 文档唯一标识符 | `SPDXRef-DOCUMENT` |
| `name` | 文档名称 | `huayan-v0.8.2.0` |
| `creationInfo.created` | 创建时间（ISO 8601） | `2026-06-09T00:00:00Z` |
| `creationInfo.creators` | 创建者列表 | `Tool: huayan-build-v1.0`, `Organization: ...` |

### 4.2 包级（Package）

每个组件（包括根项目自身）必须包含：

| 字段 | 必填 | 说明 |
|---|---|---|
| `SPDXID` | 是 | 包级唯一标识，格式 `SPDXRef-<name>-<version>` |
| `name` | 是 | 组件名称，与 `THIRD-PARTY-NOTICES.md` 记录一致 |
| `versionInfo` | 是 | 组件版本号（semver / tag / commit hash） |
| `supplier` | 是 | 组件供应商或上游组织 |
| `licenseConcluded` | 是 | 结论许可证（SPDX Identifier），如 `MIT`、`Apache-2.0`、`LGPL-2.1-or-later` |
| `licenseDeclared` | 是 | 声明许可证（从上游许可文件提取） |
| `copyrightText` | 是 | 版权声明，未知时填 `NOASSERTION` |
| `downloadLocation` | 是 | 源码下载位置，未知时填 `NOASSERTION` |
| `checksums` | 推荐 | SHA256 校验和（从 FetchContent / git submodule / go.sum 获取） |
| `externalRef` | 推荐 | PURL（Package URL），用于工具自动识别 |

### 4.3 关系级（Relationship）

| 关系类型 | 说明 | 示例 |
|---|---|---|
| `DESCRIBES` | 文档描述根项目 | `SPDXRef-DOCUMENT` DESCRIBES `SPDXRef-huayan` |
| `CONTAINED_BY` | 子组件包含于父组件 | `SPDXRef-libmodbus` CONTAINED_BY `SPDXRef-huayan-modbus-gateway` |
| `DEPENDS_ON` | 编译或运行依赖（备选） | `SPDXRef-paho-mqtt-c` DEPENDS_ON ... |
| `BUILD_TOOL_OF` | 构建工具关系 | `SPDXRef-cmake` BUILD_TOOL_OF `SPDXRef-huayan` |

建议优先使用 `CONTAINED_BY` + `DEPENDS_ON` 表达依赖树，必要时可扩展为详细关系图。

---

## 5. 组件分类与生命周期阶段标记

每个 SBOM 包记录应附加说明该组件的集成阶段，便于风险分析：

| 阶段 | 标签 | 说明 |
|---|---|---|
| 静态链接 | `static-link` | 编译时链接入二进制，如 libmodbus、open62541、spdlog |
| 动态依赖 | `dynamic-link` | 运行时加载的共享库，如 Qt 运行时库 |
| pip 依赖 | `pip-package` | Python microservice 的 pip 包 |
| go 模块 | `go-module` | Go user-service 的直接依赖 |
| 构建工具 | `build-tool` | 编译期工具，不进入发布包 |
| dev 依赖 | `dev-only` | 仅用于测试/开发，不进入发布包 |
| 外部服务 | `external-service` | 架构级外部服务，不打包 |

组件分类应与 `THIRD-PARTY-NOTICES.md` 的 section 结构保持一致。

---

## 6. 与 THIRD-PARTY-NOTICES.md 的关系

- `THIRD-PARTY-NOTICES.md` 是人工维护的许可通知和合规记录，包含风险评估和决策上下文。
- SBOM 是机器可读的结构化数据，侧重依赖清单和关系表达。
- 两者互为补充：
  - SBOM 发现组件缺失或版本不一致 → 更新 `THIRD-PARTY-NOTICES.md`。
  - `THIRD-PARTY-NOTICES.md` 新增/修改组件 → 下次 release 构建中 SBOM 必须同步反映。
- 两个文件不应矛盾。冲突时以 release 产物的实际二进制为准。

---

## 7. 校验规则

生成 SBOM 后必须通过以下检查：

1. **SPDX 格式校验**：使用 `spdx-validator` 或等价工具验证 JSON 结构符合 SPDX 2.3 schema。
2. **包覆盖率检查**：SBOM 中记录的组件与 release 产物实际包含的二进制 / 容器层依赖匹配。
3. **字段完整性**：所有必填字段非空，`licenseConcluded` 使用有效的 SPDX Identifier。
4. **版本一致性**：SBOM 中版本号与 `THIRD-PARTY-NOTICES.md` 记录一致。

校验不通过时 release 不得继续（Hard Gate）。

---

## 8. 维护规则

本标准在以下场景必须更新：

- SPDX 规范升级到新主版本（如 SPDX 3.0 成为事实标准）。
- Huayan 依赖管理方式发生根本变化（如从 CMake FetchContent 切换到 vcpkg / Conan）。
- 发现字段清单不足以覆盖合规需求。
- 输出路径或文件命名规则变更。

更新本标准需要 Owner Gate 审批。

---

## 附录 A：字段映射参考

SBOM 字段与 `THIRD-PARTY-NOTICES.md` 记录项的对应关系：

| THIRD-PARTY-NOTICES 字段 | SBOM 字段 |
|---|---|
| component name | `name` |
| version, tag, commit | `versionInfo` |
| license | `licenseConcluded` |
| upstream | `supplier` + `downloadLocation` |
| integration method | 按阶段分类标记 |
| bundled in release package | 决定是否需要录入、是否标记为 `static-link` / `dynamic-link` |

---

## 附录 B：最小示例（SPDX 2.3 JSON）

```json
{
  "spdxVersion": "SPDX-2.3",
  "dataLicense": "CC0-1.0",
  "SPDXID": "SPDXRef-DOCUMENT",
  "name": "huayan-v0.8.2.0",
  "creationInfo": {
    "created": "2026-06-09T00:00:00Z",
    "creators": ["Tool: huayan-build-v1.0"]
  },
  "packages": [
    {
      "SPDXID": "SPDXRef-libmodbus-3.1.10",
      "name": "libmodbus",
      "versionInfo": "v3.1.10",
      "supplier": "Organization: https://github.com/stephane/libmodbus",
      "licenseConcluded": "LGPL-2.1-or-later",
      "licenseDeclared": "LGPL-2.1-or-later",
      "copyrightText": "Copyright (C) 2005-2023 The libmodbus authors",
      "downloadLocation": "https://github.com/stephane/libmodbus"
    }
  ],
  "relationships": [
    {
      "spdxElementId": "SPDXRef-DOCUMENT",
      "relatedSpdxElement": "SPDXRef-huayan",
      "relationshipType": "DESCRIBES"
    },
    {
      "spdxElementId": "SPDXRef-libmodbus-3.1.10",
      "relatedSpdxElement": "SPDXRef-huayan-modbus-gateway",
      "relationshipType": "CONTAINED_BY"
    }
  ]
}
```
