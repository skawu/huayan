# Microservice Architecture Definition

## TL;DR

> **Quick Summary**: 为 Huayan 定义微服务架构，产出架构文档、Topic/消息契约、Docker Compose 模板、多语言构建流水线和服务骨架，不涉及实现代码。
>
> **Deliverables**:
> - 目录骨架: `services/` 下 5 个微服务 + 2 个协议网关
> - 契约文档: Topic 命名规范、Sparkplug proto 导入、_sys/ JSON Schema、RPC 协议定义
> - 架构文档更新: `runtime-frontend-backend-mqtt-architecture.md` 更新 Topic 命名 + MQTT 正式决定
> - 部署模板: Docker Compose (Mosquitto + PG + TDengine + RustFS + 各微服务)
> - 构建流水线: 每个服务独立 build system + CI 多语言矩阵
> - 依赖审核: 更新 THIRD-PARTY-NOTICES.md、DEPENDENCY_REVIEW.md
>
> **Estimated Effort**: Medium
> **Parallel Execution**: YES - 4 waves
> **Critical Path**: Task 1 → Task 5 → Task 10 → Task 12 → F1-F4

---

## Context

### Original Request
用户定义 Huayan 后台微服务架构，完成 5 大域划分、统一 MQTT + Sparkplug 总线、数据存储选型、部署策略和构建流水线的架构定义。

### Interview Summary
**Key Discussions**:
- **统一 MQTT 总线**: 设备数据走 Sparkplug (`spBv1.0/...`)，服务间走 `_sys/` 前缀，统一同个 Broker
- **Broker 可切换**: 开发→Mosquitto，边缘→NanoMQ，服务器→EMQX
- **5 大微服务域**: 实时数据(C++)、历史数据(Python)、工程管理(C++)、用户(Go)、AI(Python)
- **数据存储**: PG(业务) + TDengine(时序，仅隔离给历史服务) + RustFS(对象存储)
- **部署**: 保留单进程 + 新增 Docker Compose，V1.0 再 K8S
- **许可证**: TDengine AGPL-3.0 通过服务边界隔离管理
- **仓库**: 先单仓库后按需拆分
- **基础镜像**: Alpine

**Research Findings**:
- 当前项目零 MQTT、零 Protobuf、零数据库依赖
- 存在 `docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md` 有旧 Topic 方案需覆盖更新
- libmodbus 已作为子模块存在
- `schemas/` 已有 JSON Schema 文件
- `deploy/` 目录存在但为空占位
- RustFS 已列入 THIRD-PARTY-NOTICES.md

### Metis Review
**Identified Gaps** (addressed):
- Topic 命名方案冲突: 在 Scope IN 中标注覆盖旧方案
- TDengine 许可证: 增加服务边界约束，仅历史服务可访问
- 部署策略: 修正为保留单进程 + 新增 Compose 模式
- 测试策略: 增加契约验证策略
- 范围边界: 增加显式 OUT of Scope

---

## Work Objectives

### Core Objective
为 Huayan 定义完整的微服务架构契约，以文档/模板/骨架形式产出，作为 V0.2.3.0 实现的架构基础。

### Concrete Deliverables
- `services/` 目录骨架（5 微服务 + 2 协议网关）
- 更新后的 `runtime-frontend-backend-mqtt-architecture.md`
- 导入的 Sparkplug 标准 proto 文件 (`schemas/sparkplug/sparkplug_b.proto`)
- `_sys/` 消息格式 JSON Schema 定义 (`schemas/sys-message/`)
- 服务 RPC 契约定义文档
- Docker Compose 模板 (`deploy/compose/docker-compose.yml`)
- 各服务 Dockerfile（Alpine base）
- 各服务构建配置文件（CMake/go.mod/pyproject.toml）
- 更新后的 THIRD-PARTY-NOTICES.md、DEPENDENCY_REVIEW.md
- CI 多语言构建矩阵配置

### Definition of Done
- [x] 所有文档产出通过 `check_text_encoding.py` 检查
- [x] `protoc` 编译 Sparkplug proto 通过
- [x] Docker Compose 模板 `config` 验证通过
- [x] CMake build 包含 C++ 服务骨架
- [x] `go build ./...` 通过 Go 服务骨架
- [x] `python -m pytest` 通过 Python 服务骨架
- [x] CI workflow 通过 `yamllint` 验证

### Must Have
- Sparkplug Topic 命名规范作为 canonical doc 的一部分
- _sys/ 消息格式有正式 JSON Schema
- Docker Compose 模板至少包含 Mosquitto + PG + RustFS 可启动
- TDengine 明确约束为仅历史服务可访问
- 单进程模式保留且在部署策略中有说明
- 每个服务有构建系统且 CI 可编译

### Must NOT Have (Guardrails)
- 不写实现代码（不涉及业务逻辑、Tag 处理、数据缓存实现等）
- 不包含 K8S 清单
- 不包含服务间 TLS/安全认证（V0.2.x 仅用 Topic 命名隔离）
- 不引入 Redis 依赖
- 不创建自定义 Sparkplug proto（使用 Eclipse 标准版）
- 不涉及监控/可观测性基础设施
- 不创建独立 API 网关/服务发现

---

## Verification Strategy (MANDATORY)

> **ZERO HUMAN INTERVENTION** - ALL verification is agent-executed.

### Test Decision
- **Infrastructure exists**: NO (no test infra for architecture docs)
- **Automated tests**: None (this is architecture definition, not implementation)
- **Agent QA**: Mandatory for all tasks

### QA Policy
Every task MUST include agent-executed QA scenarios. Evidence saved to `.omo/evidence/task-{N}-{scenario-slug}.{ext}`.

- **Documents check**: `python tools/ai-governance/check_text_encoding.py {file}`
- **Proto validation**: `protoc --proto_path=schemas/sparkplug --python_out=/tmp schemas/sparkplug/sparkplug_b.proto`
- **YAML/Docker Compose validation**: `docker compose -f deploy/compose/docker-compose.yml config`
- **Build check**: `cmake -B build ... && cmake --build build` (C++), `go build ./...` (Go), `pip install -e . && pytest` (Python)
- **CI check**: `yamllint .github/workflows/*.yml`

---

## Execution Strategy

### Parallel Execution Waves

```
Wave 1 (Foundation — ALL parallel, start immediately):
├── Task 1: Services directory skeleton + root build update [quick]
├── Task 2: Update THIRD-PARTY-NOTICES.md + DEPENDENCY_REVIEW.md [quick]
├── Task 3: Import Sparkplug canonical proto [quick]
├── Task 4: Define _sys/ message format JSON schemas [unspecified-high]
├── Task 5: Update canonical architecture doc [deep]

Wave 2 (Contracts + Build — ALL parallel after Wave 1):
├── Task 6: C++ service scafffold (CMake for rt-data + engineering) [unspecified-low]
├── Task 7: Python service scafffold (pyproject.toml for history) [unspecified-low]
├── Task 8: Go service scafffold (go.mod for user) [unspecified-low]
├── Task 9: CI workflow for multi-language builds [unspecified-high]

Wave 3 (Deployment — after Wave 1):
├── Task 10: Docker Compose template (infrastructure services) [unspecified-high]
├── Task 11: Per-service Dockerfiles (Alpine base) [unspecified-low]
├── Task 12: Service RPC contract definitions [unspecified-high]

Wave FINAL (After ALL tasks — 4 parallel reviews):
├── Task F1: Plan compliance audit (oracle)
├── Task F2: Code quality review (unspecified-high)
├── Task F3: Real manual QA (unspecified-high)
└── Task F4: Scope fidelity check (deep)
-> Present results -> Get explicit user okay

Critical Path: Task 1 → Task 5 → Task 10 → Task 12 → F1-F4 → user okay
Parallel Speedup: ~60% faster than sequential
Max Concurrent: 5 (Wave 1)
```

### Dependency Matrix
- **1-5**: None - 6-12
- **6**: 1 - None (parallel with 7-9)
- **7**: 1 - None (parallel with 6, 8-9)
- **8**: 1 - None (parallel with 6-7, 9)
- **9**: 1 - None (parallel with 6-8)
- **10**: 1, 5 - None (parallel with 6-9, 11-12)
- **11**: 1 - 10 (parallel with 6-9, 10, 12)
- **12**: 5 - None (parallel with 6-11)
- **F1-F4**: 1-12 - user okay

### Agent Dispatch Summary
- **Wave 1**: 5 tasks - T1→quick, T2→quick, T3→quick, T4→unspecified-high, T5→deep
- **Wave 2**: 4 tasks - T6→unspecified-low, T7→unspecified-low, T8→unspecified-low, T9→unspecified-high
- **Wave 3**: 3 tasks - T10→unspecified-high, T11→unspecified-low, T12→unspecified-high
- **Wave FINAL**: 4 tasks - F1→oracle, F2→unspecified-high, F3→unspecified-high, F4→deep

- [ ] 1. Services directory skeleton + root CMakeLists.txt update

  **What to do**:
  - Create `services/` top-level directory structure:
    ```
    services/
    ├── rt-data/             ← 实时数据服务 (C++20)
    │   ├── src/
    │   └── CMakeLists.txt
    ├── history/             ← 历史数据服务 (Python)
    │   ├── src/
    │   ├── tests/
    │   └── pyproject.toml
    ├── engineering/         ← 工程管理服务 (C++20)
    │   ├── src/
    │   └── CMakeLists.txt
    ├── user/                ← 用户服务 (Go)
    │   ├── cmd/
    │   ├── internal/
    │   └── go.mod
    ├── ai/                  ← AI 服务 (Python)
    │   ├── src/
    │   ├── tests/
    │   └── pyproject.toml
    └── gateways/
        ├── modbus/          ← Modbus 协议网关
        └── opcua/           ← OPC UA 协议网关
    ```
  - Update root `CMakeLists.txt` with `add_subdirectory(services/rt-data)` and `add_subdirectory(services/engineering)` so C++ services are part of the build
  - Each C++ service CMakeLists.txt should be minimal: `project()`, `add_executable()` with a `main.cpp` stub
  - Python services: minimal `pyproject.toml` with project name, Python version >=3.11, and a stub `src/{service}/__init__.py`
  - Go service: `go mod init github.com/huayan/services/user` with `cmd/main.go` stub
  - Gateway directories: just README.md for now

  **Must NOT do**:
  - Do not write any implementation/business logic code
  - Do not add third-party library dependencies yet
  - Do not copy existing `src/` patterns (that's Runtime code)

  **Recommended Agent Profile**:
  - **Category**: `quick`
    - Reason: Simple directory/file creation, no logic
  - **Skills**: None

  **Parallelization**:
  - **Can Run In Parallel**: NO (creates foundation everything else depends on)
  - **Parallel Group**: Wave 1 (with 2, 3, 4, 5)
  - **Blocks**: Tasks 6, 7, 8, 9, 10, 11
  - **Blocked By**: None (start immediately)

  **References**:
  - `CMakeLists.txt:1-50` - Root CMakeLists.txt structure to follow when adding `add_subdirectory`
  - `schemas/` - Existing schemas directory convention for creating schema files
  - `deploy/` - Existing deploy directory structure for adding compose templates

  **Acceptance Criteria**:
  - [ ] `services/` directory exists with all 7 subdirectories
  - [ ] `cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug && cmake --build build` succeeds with rt-data and engineering targets
  - [ ] `cd services/user && go build ./...` succeeds
  - [ ] `cd services/history && pip install -e . && python -m pytest tests/ -x` succeeds (empty test suite passes)

  **QA Scenarios (MANDATORY)**:
  ```
  Scenario: C++ service skeleton builds
    Tool: Bash
    Preconditions: Task completed
    Steps:
      1. cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
      2. cmake --build build --target rt-data
      3. cmake --build build --target engineering
    Expected Result: Both targets build successfully, exit code 0
    Evidence: .omo/evidence/task-1-cpp-build.log

  Scenario: Go service skeleton builds
    Tool: Bash
    Preconditions: Task completed, working dir = services/user
    Steps:
      1. go build ./...
    Expected Result: Exit code 0, no errors
    Evidence: .omo/evidence/task-1-go-build.log

  Scenario: Python service skeleton builds
    Tool: Bash
    Preconditions: Task completed, working dir = services/history
    Steps:
      1. pip install -e .
      2. python -m pytest tests/ -x
    Expected Result: pip installs package, pytest passes (0 tests or placeholder ok)
    Evidence: .omo/evidence/task-1-py-build.log
  ```

  **Evidence to Capture**:
  - [x] task-1-cpp-build.log
  - [x] task-1-go-build.log
  - [x] task-1-py-build.log

  **Commit**: YES (groups with 2, 3, 4)
  - Message: `docs(arch): add services directory skeleton and root build update`
  - Files: `services/`, `CMakeLists.txt`
  - Pre-commit: `cmake -B build -G Ninja && cmake --build build`

- [ ] 2. Update THIRD-PARTY-NOTICES.md and DEPENDENCY_REVIEW.md

  **What to do**:
  - Read existing `THIRD-PARTY-NOTICES.md` and `DEPENDENCY_REVIEW.md`
  - Add the following new dependencies:
    - **MQTT Client (C++)**: paho.mqtt.cpp (EPL-2.0) — C++ MQTT client library
    - **MQTT Client (Python)**: paho-mqtt (Eclipse-1.0) — Python MQTT client
    - **MQTT Client (Go)**: eclipse/paho.mqtt.golang (EPL-2.0) — Go MQTT client
    - **Protobuf Toolkit**: protobuf (Google-Protobuf) — protoc + C++ runtime
    - **Protobuf (Python)**: protobuf — Python protobuf runtime
    - **Protobuf (Go)**: google.golang.org/protobuf — Go protobuf runtime
    - **Sparkplug**: Eclipse Sparkplug specification (EPL-2.0) — Topic/Protocol spec
    - **PostgreSQL Client (C++)**: libpqxx (BSD-3-Clause) — C++ PG client
    - **PostgreSQL Client (Python)**: psycopg2 (LGPL-3.0) — Python PG client
    - **PostgreSQL Client (Go)**: lib/pq (MIT) — Go PG client
    - **TDengine Client (Python)**: taospy — Python TDengine connector
    - **RustFS Client**: aws-s3-sdk (Apache 2.0) via S3-compatible API
  - For each dependency: name, version (latest stable), license, purpose, note "V0.2.x target"

  **Must NOT do**:
  - Do not install any of these dependencies — this is a documentation task only
  - Do not modify any build files

  **Recommended Agent Profile**:
  - **Category**: `quick`
    - Reason: Simple documentation task
  - **Skills**: None

  **Parallelization**:
  - **Can Run In Parallel**: YES (with 3, 4, 5)
  - **Parallel Group**: Wave 1 (with 1, 3, 4, 5)
  - **Blocks**: None
  - **Blocked By**: None (can start immediately)

  **References**:
  - `THIRD-PARTY-NOTICES.md` — Current license file to extend
  - `DEPENDENCY_REVIEW.md` — Current dependency review to extend
  - `docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md:§14` — MQTT dependencies section

  **Acceptance Criteria**:
  - [ ] `python tools/ai-governance/check_text_encoding.py THIRD-PARTY-NOTICES.md` passes
  - [ ] `python tools/ai-governance/check_text_encoding.py DEPENDENCY_REVIEW.md` passes
  - [ ] All 11 new dependencies listed with name, license, purpose
  - [ ] TDengine noted with AGPL-3.0 license and service boundary constraint

  **QA Scenarios**:
  ```
  Scenario: File encoding check
    Tool: Bash
    Preconditions: Task completed
    Steps:
      1. python tools/ai-governance/check_text_encoding.py THIRD-PARTY-NOTICES.md
      2. python tools/ai-governance/check_text_encoding.py DEPENDENCY_REVIEW.md
    Expected Result: Both pass, exit code 0
    Evidence: .omo/evidence/task-2-encoding.log

  Scenario: Verify TDengine AGPL constraint
    Tool: Bash (grep)
    Preconditions: Task completed
    Steps:
      1. grep -i "AGPL" DEPENDENCY_REVIEW.md | grep -i "TDengine"
    Expected Result: TDengine mentioned with AGPL-3.0 and service boundary note
    Evidence: .omo/evidence/task-2-tdengine-license.log
  ```

  **Evidence to Capture**:
  - [x] task-2-encoding.log
  - [x] task-2-tdengine-license.log

  **Commit**: YES (groups with 1, 3, 4)
  - Message: `docs(arch): update THIRD-PARTY-NOTICES.md and DEPENDENCY_REVIEW.md`
  - Files: `THIRD-PARTY-NOTICES.md`, `DEPENDENCY_REVIEW.md`

- [ ] 3. Import canonical Sparkplug protobuf definition

  **What to do**:
  - Create `schemas/sparkplug/` directory
  - Download the canonical `sparkplug_b.proto` from Eclipse Sparkplug specification v3.0
    - Source: https://github.com/eclipse-sparkplug/sparkplug (official Eclipse repo)
    - File: `sparkplug_b.proto` from the specification
  - Verify the proto file compiles with `protoc`
  - Create a README.md in `schemas/sparkplug/` noting:
    - Source URL and version
    - License (EPL-2.0)
    - How to update (re-download from specified URL)
    - This is the CANONICAL proto — no modifications allowed

  **Must NOT do**:
  - Do NOT modify the proto file in any way
  - Do NOT create custom proto wrappers
  - Do NOT add any implementation code

  **Recommended Agent Profile**:
  - **Category**: `quick`
    - Reason: Simple file import task
  - **Skills**: None

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 1 (with 1, 2, 4, 5)
  - **Blocks**: None
  - **Blocked By**: None (start immediately)

  **References**:
  - https://github.com/eclipse-sparkplug/sparkplug — Official Eclipse Sparkplug repository
  - `schemas/project.schema.json` — Existing schema file structure to follow

  **Acceptance Criteria**:
  - [ ] `schemas/sparkplug/sparkplug_b.proto` exists
  - [ ] `protoc --proto_path=schemas/sparkplug --python_out=/tmp schemas/sparkplug/sparkplug_b.proto` compiles without errors
  - [ ] README.md notes source URL and version

  **QA Scenarios**:
  ```
  Scenario: Proto compilation
    Tool: Bash
    Preconditions: Task completed
    Steps:
      1. protoc --proto_path=schemas/sparkplug --python_out=/tmp schemas/sparkplug/sparkplug_b.proto
    Expected Result: Exit code 0, _pb2.py files generated in /tmp
    Evidence: .omo/evidence/task-3-proto-compile.log

  Scenario: Proto file exists and has payload message types
    Tool: Bash (grep)
    Preconditions: Task completed
    Steps:
      1. grep "message Payload" schemas/sparkplug/sparkplug_b.proto
    Expected Result: Payload message definition found
    Evidence: .omo/evidence/task-3-proto-payload.log
  ```

  **Evidence to Capture**:
  - [x] task-3-proto-compile.log
  - [x] task-3-proto-payload.log

  **Commit**: YES (groups with 1, 2, 4)
  - Message: `feat(schema): import canonical Sparkplug sparkplug_b.proto`
  - Files: `schemas/sparkplug/`

- [ ] 4. Define _sys/ message format JSON schemas

  **What to do**:
  - Create `schemas/sys-message/` directory
  - Define JSON Schema for each `_sys/` topic category:
    - `real-time-tag.json`: Schema for `_sys/huayan/rt/tag/<tag_id>` messages
      - Fields: tagId (string), value (number|string|boolean), timestamp (int64), quality (enum: GOOD/BAD/UNCERTAIN), source (string)
    - `history-alarm.json`: Schema for `_sys/huayan/history/alarm/<alarm_id>` messages
      - Fields: alarmId, tagId, severity, message, timestamp, acknowledged
    - `history-trend.json`: Schema for `_sys/huayan/history/trend/<tag_id>` request/response
      - Request: tagId, startTime, endTime, interval
      - Response: tagId, dataPoints[{timestamp, value}]
    - `service-rpc.json`: Schema for `_sys/huayan/service/rpc/<service_name>` request/response
      - Request: method, params, requestId
      - Response: result, error, requestId
    - `project-deploy.json`: Schema for `_sys/huayan/project/deploy/<proj_id>`
    - `user-auth.json`: Schema for `_sys/huayan/user/auth`
  - Follow JSON Schema 2020-12 format

  **Must NOT do**:
  - Do not write any implementation code that processes these messages
  - Do not create YAML alternatives — JSON Schema only

  **Recommended Agent Profile**:
  - **Category**: `unspecified-high`
    - Reason: Multiple schema files, needs careful definition
  - **Skills**: None

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 1 (with 1, 2, 3, 5)
  - **Blocks**: None
  - **Blocked By**: None (start immediately)

  **References**:
  - `schemas/project.schema.json` — Existing JSON Schema pattern to follow
  - `schemas/tag-service-config.schema.json` — Existing JSON Schema pattern
  - `docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md:§11` — Existing message schema definitions

  **Acceptance Criteria**:
  - [ ] `schemas/sys-message/` directory exists with 6 schema files
  - [ ] `python -m json.tool schemas/sys-message/real-time-tag.json` validates for each file
  - [ ] All schemas use JSON Schema 2020-12 format (`$schema` declared)

  **QA Scenarios**:
  ```
  Scenario: All schema files are valid JSON
    Tool: Bash
    Preconditions: Task completed
    Steps:
      1. for f in schemas/sys-message/*.json; do python -m json.tool "$f" > /dev/null; echo "$f: OK"; done
    Expected Result: All 6 files pass JSON validation
    Evidence: .omo/evidence/task-4-schema-validation.log

  Scenario: All schemas have $schema declaration
    Tool: Bash (grep)
    Preconditions: Task completed
    Steps:
      1. grep -l '\$schema' schemas/sys-message/*.json | wc -l
    Expected Result: 6 files have $schema field
    Evidence: .omo/evidence/task-4-schema-declaration.log
  ```

  **Evidence to Capture**:
  - [x] task-4-schema-validation.log
  - [x] task-4-schema-declaration.log

  **Commit**: YES (groups with 1, 2, 3)
  - Message: `docs(arch): define _sys/ message format JSON schemas`
  - Files: `schemas/sys-message/`

- [ ] 5. Update canonical architecture document

  **What to do**:
  - Read and update `docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md`
  - Section 10 (Topic Convention Draft): Replace old `huayan/{projectId}/{runtimeId}/tags/{tagName}/value` pattern with Sparkplug convention + _sys/ prefix:
    - Device data topics: `spBv1.0/<group_id>/<message_type>/<edge_node_id>/<device_id>`
    - Inter-service topics: `_sys/huayan/<service>/<resource>/<id>`
    - Document the mapping: Huayan projectId → Sparkplug group_id, runtimeId → edge_node_id
  - Section 3 (Non-goals): Remove or update "Do not make MQTT the only runtime communication mechanism before evaluation" — the evaluation is complete, MQTT is now the preferred mechanism
  - Add a new section documenting the formal decision: "MQTT as Primary Communication Bus" with rationale (embedded compatibility, Sparkplug standard, broker switchability)
  - Update Open Questions section to reflect resolved decisions
  - Add a "Related Decisions" section referencing this architecture planning session
  - Ensure the doc header follows the existing convention (Status/Maintainer/Last updated/Issue)
  - Add changelog entry at the bottom

  **Must NOT do**:
  - Do NOT delete the entire document — this is an update, not a rewrite
  - Do NOT remove other valid content (message format, QoS rules, deployment profiles)
  - Do NOT change content outside Topic Convention, Non-goals, and Open Questions sections

  **Recommended Agent Profile**:
  - **Category**: `deep`
    - Reason: Requires careful reading of existing canonical doc and surgical updates
  - **Skills**: None

  **Parallelization**:
  - **Can Run In Parallel**: YES (but must read the doc first)
  - **Parallel Group**: Wave 1 (with 1, 2, 3, 4)
  - **Blocks**: Task 12 (RPC contract definitions depend on updated doc)
  - **Blocked By**: None (can start immediately)

  **References**:
  - `docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md` — The canonical doc to update (must read in full)
  - `docs/README.md` — Documentation conventions
  - `.omo/drafts/microservice-division.md` — Draft of new decisions to incorporate (see sections Topic 命名空间设计, 通信方式)

  **Acceptance Criteria**:
  - [ ] `python tools/ai-governance/check_text_encoding.py docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md` passes
  - [ ] Document header has Status/Maintainer/Last updated/Issue fields
  - [ ] Section 10 topic convention updated to Sparkplug + _sys/ pattern
  - [ ] Section 3 non-goal about "MQTT as candidate" updated to reflect formal decision
  - [ ] New decision record section present
  - [ ] Open Questions section references resolved decisions

  **QA Scenarios**:
  ```
  Scenario: Encoding check
    Tool: Bash
    Preconditions: Task completed
    Steps:
      1. python tools/ai-governance/check_text_encoding.py docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md
    Expected Result: Passes, exit code 0
    Evidence: .omo/evidence/task-5-encoding.log

  Scenario: Topic convention updated
    Tool: Bash (grep)
    Preconditions: Task completed
    Steps:
      1. grep "spBv1.0" docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md
      2. grep "_sys/" docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md
    Expected Result: Both patterns found in the updated doc
    Evidence: .omo/evidence/task-5-topics.log

  Scenario: Old topic pattern removed or deprecated
    Tool: Bash (grep)
    Preconditions: Task completed
    Steps:
      1. grep "huayan/{projectId}/{runtimeId}/tags/{tagName}/value" docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md
    Expected Result: Not found (removed) or has deprecation note (if kept for backward compat)
    Evidence: .omo/evidence/task-5-old-topic.log
  ```

  **Evidence to Capture**:
  - [x] task-5-encoding.log
  - [x] task-5-topics.log
  - [x] task-5-old-topic.log

  **Commit**: YES (groups with 6, 7, 8, 9)
  - Message: `docs(arch): update runtime-frontend-backend-mqtt-architecture.md`
  - Files: `docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md`

- [ ] 6. C++ service skeleton (rt-data + engineering)

  **What to do**:
  - Populate `services/rt-data/` with a real CMakeLists.txt:
    - `project(huayan-rt-data VERSION 0.2.3.0 LANGUAGES CXX)`
    - `set(CMAKE_CXX_STANDARD 20)`
    - `add_executable(rt-data src/main.cpp)`
    - Link to Qt6::Core and required libraries (paho-mqtt3c, protobuf) — use `find_package()`
  - `services/rt-data/src/main.cpp`: Minimal stub that returns 0 with a comment "Real-time Data Service entry point"
  - Populate `services/engineering/` with similar CMakeLists.txt:
    - `project(huayan-engineering VERSION 0.2.4.0 LANGUAGES CXX)`
    - `add_executable(engineering src/main.cpp)`
  - Update root `CMakeLists.txt` to add `add_subdirectory(services/rt-data)` and `add_subdirectory(services/engineering)` if not done in Task 1

  **Must NOT do**:
  - No business logic, no MQTT connection code, no tag management code
  - Do not add third-party dependency installation to the build — just `find_package()` with comments that these are V0.2.3.0 targets

  **Recommended Agent Profile**:
  - **Category**: `unspecified-low`
    - Reason: Simple CMake file creation
  - **Skills**: None

  **Parallelization**:
  - **Can Run In Parallel**: YES (with 7, 8)
  - **Parallel Group**: Wave 2 (with 7, 8, 9)
  - **Blocks**: None
  - **Blocked By**: Task 1 (services/ directory must exist)

  **References**:
  - `CMakeLists.txt:1-30` — Root CMakeLists.txt for `project()` and `set(CMAKE_CXX_STANDARD 20)` patterns
  - `designer/CMakeLists.txt` — Existing Qt CMake pattern (though services should be CMake-only without Qt)

  **Acceptance Criteria**:
  - [ ] `cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug && cmake --build build --target rt-data` succeeds
  - [ ] `cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug && cmake --build build --target engineering` succeeds
  - [ ] Both executables run and exit with 0

  **QA Scenarios**:
  ```
  Scenario: C++ service builds
    Tool: Bash
    Preconditions: Build from scratch
    Steps:
      1. cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
      2. cmake --build build --target rt-data
      3. cmake --build build --target engineering
    Expected Result: Both targets build successfully
    Evidence: .omo/evidence/task-6-cpp-build.log

  Scenario: Executables run
    Tool: Bash
    Preconditions: Build completed
    Steps:
      1. ./build/services/rt-data/rt-data && echo "exit code: $?"
      2. ./build/services/engineering/engineering && echo "exit code: $?"
    Expected Result: Both exit with code 0
    Evidence: .omo/evidence/task-6-exec-run.log
  ```

  **Evidence to Capture**:
  - [x] task-6-cpp-build.log
  - [x] task-6-exec-run.log

  **Commit**: YES (groups with 5, 7, 8, 9)
  - Message: `build(rt-data): add CMakeLists.txt for real-time data and engineering services`
  - Files: `services/rt-data/`, `services/engineering/`, `CMakeLists.txt`

- [ ] 7. Python service skeleton (history + ai)

  **What to do**:
  - Populate `services/history/pyproject.toml`:
    ```toml
    [build-system]
    requires = ["setuptools>=75", "wheel"]
    build-backend = "setuptools.backends._legacy:_Backend"

    [project]
    name = "huayan-history"
    version = "0.2.5"
    requires-python = ">=3.11"
    dependencies = [
        "paho-mqtt",
        "protobuf",
        "psycopg2-binary",
        "taospy",
    ]
    ```
  - `services/history/src/history/__init__.py`: Empty with docstring "History Data Service"
  - `services/history/src/history/main.py`: Minimal "if __name__ == '__main__': print('History Data Service')"
  - `services/history/tests/__init__.py`: Empty
  - Similarly for `services/ai/` with dependencies: `paho-mqtt`, `protobuf`
  - Create `services/ai/pyproject.toml`, stub `src/ai/__init__.py`, stub `tests/__init__.py`

  **Must NOT do**:
  - No real dependencies installed — `pyproject.toml` lists them but `pip install -e .` may fail on unknown packages. This is acceptable for skeleton.

  **Recommended Agent Profile**:
  - **Category**: `unspecified-low`
    - Reason: Simple stub file creation
  - **Skills**: None

  **Parallelization**:
  - **Can Run In Parallel**: YES (with 6, 8)
  - **Parallel Group**: Wave 2 (with 6, 8, 9)
  - **Blocks**: None
  - **Blocked By**: Task 1 (services/ directory must exist)

  **References**:
  - `services/history/pyproject.toml` (to be created patterns)

  **Acceptance Criteria**:
  - [ ] `services/history/pyproject.toml` exists with valid TOML syntax
  - [ ] `services/history/src/history/__init__.py` exists
  - [ ] `services/ai/pyproject.toml` exists with valid TOML syntax
  - [ ] `services/ai/src/ai/__init__.py` exists

  **QA Scenarios**:
  ```
  Scenario: Python skeletons exist
    Tool: Bash
    Preconditions: Task completed
    Steps:
      1. ls services/history/pyproject.toml services/history/src/history/__init__.py services/history/tests/__init__.py
      2. ls services/ai/pyproject.toml services/ai/src/ai/__init__.py services/ai/tests/__init__.py
    Expected Result: All files exist
    Evidence: .omo/evidence/task-7-py-skeleton.log

  Scenario: TOML syntax is valid
    Tool: Bash
    Preconditions: Task completed
    Steps:
      1. python -c "import tomllib; tomllib.load(open('services/history/pyproject.toml', 'rb')); print('OK')"
      2. python -c "import tomllib; tomllib.load(open('services/ai/pyproject.toml', 'rb')); print('OK')"
    Expected Result: Both print OK
    Evidence: .omo/evidence/task-7-toml-valid.log
  ```

  **Evidence to Capture**:
  - [x] task-7-py-skeleton.log
  - [x] task-7-toml-valid.log

  **Commit**: YES (groups with 5, 6, 8, 9)
  - Message: `build(history): add pyproject.toml for history and AI services`
  - Files: `services/history/`, `services/ai/`

- [ ] 8. Go service skeleton (user)

  **What to do**:
  - Initialize `services/user/go.mod` with `module github.com/huayan/user`
  - `services/user/cmd/main.go`:
    ```go
    package main

    func main() {
        // User Service — V0.3.1.0
    }
    ```
  - `services/user/internal/` directory (for future auth/permission packages)
  - Create `services/user/cmd/main.go` with executable stub

  **Must NOT do**:
  - No implementation code
  - No `go get` for dependencies yet
  - Do not add any auth/permission logic — skeleton only

  **Recommended Agent Profile**:
  - **Category**: `unspecified-low`
    - Reason: Simple stub file creation
  - **Skills**: None

  **Parallelization**:
  - **Can Run In Parallel**: YES (with 6, 7)
  - **Parallel Group**: Wave 2 (with 6, 7, 9)
  - **Blocks**: None
  - **Blocked By**: Task 1 (services/ directory must exist)

  **References**:
  - Standard Go project layout: `cmd/` + `internal/` convention

  **Acceptance Criteria**:
  - [ ] `services/user/go.mod` exists
  - [ ] `services/user/cmd/main.go` exists
  - [ ] `go build ./...` in `services/user/` succeeds

  **QA Scenarios**:
  ```
  Scenario: Go skeleton builds
    Tool: Bash
    Preconditions: Task completed, working dir = services/user
    Steps:
      1. go build ./...
    Expected Result: Exit code 0
    Evidence: .omo/evidence/task-8-go-build.log

  Scenario: Go module is valid
    Tool: Bash
    Preconditions: Task completed, working dir = services/user
    Steps:
      1. go mod verify
    Expected Result: Exit code 0
    Evidence: .omo/evidence/task-8-go-mod-verify.log
  ```

  **Evidence to Capture**:
  - [x] task-8-go-build.log
  - [x] task-8-go-mod-verify.log

  **Commit**: YES (groups with 5, 6, 7, 9)
  - Message: `build(user): add go.mod for user service skeleton`
  - Files: `services/user/`

- [ ] 9. CI workflow for multi-language builds

  **What to do**:
  - Create `.github/workflows/microservice-arch.yml` (if it doesn't exist) or update existing CI
  - Workflow triggers: `push` on branches targeting main, `pull_request` targeting main
  - Jobs:
    - `cpp-services`: runs on `ubuntu-latest`
      - Steps: checkout, `cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug`, `cmake --build build`
      - Only builds `rt-data` and `engineering` targets
    - `go-service`: runs on `ubuntu-latest`
      - Steps: checkout, `cd services/user && go build ./...`
    - `python-services`: runs on `ubuntu-latest`
      - Steps: checkout, `cd services/history && pip install -e . && python -m pytest tests/ -x`
      - Note: `pip install` may fail on unavailable packages; this is acceptable — the CI job should have `continue-on-error: true` for V0.2.x
    - `proto-validation`: runs on `ubuntu-latest`
      - Steps: checkout, `apt-get install -y protobuf-compiler`, `protoc --proto_path=schemas/sparkplug --python_out=/tmp schemas/sparkplug/sparkplug_b.proto`
    - `encoding-check`: runs on `ubuntu-latest`
      - Steps: checkout, `python tools/ai-governance/check_text_encoding.py docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md`
  - Yamllint validation on the workflow file

  **Must NOT do**:
  - Do not make C++ services depend on Qt installation in CI (these are pure C++ services)
  - Do not add Docker Compose validation to CI (that's for deployment, not microservice arch CI)

  **Recommended Agent Profile**:
  - **Category**: `unspecified-high`
    - Reason: Multiple jobs, YAML workflow, CI configuration
  - **Skills**: None

  **Parallelization**:
  - **Can Run In Parallel**: YES (with 6, 7, 8)
  - **Parallel Group**: Wave 2 (with 6, 7, 8)
  - **Blocks**: None
  - **Blocked By**: Task 1 (services/ must exist)

  **References**:
  - `.github/workflows/` — Existing CI workflow files to follow naming and structure conventions
  - `.github/workflows/build.yml` — Existing build workflow patterns
  - `AGENTS.md` §构建与测试 — Build commands to include in CI

  **Acceptance Criteria**:
  - [ ] `.github/workflows/microservice-arch.yml` exists
  - [ ] `yamllint .github/workflows/microservice-arch.yml` passes
  - [ ] All 5 jobs defined (cpp, go, python, proto, encoding)
  - [ ] Python job has `continue-on-error: true` for V0.2.x

  **QA Scenarios**:
  ```
  Scenario: Workflow yamllint passes
    Tool: Bash
    Preconditions: Task completed
    Steps:
      1. yamllint .github/workflows/microservice-arch.yml
    Expected Result: Exit code 0
    Evidence: .omo/evidence/task-9-yamllint.log

  Scenario: Job structure is correct
    Tool: Bash (grep)
    Preconditions: Task completed
    Steps:
      1. grep -c "cpp-services:" .github/workflows/microservice-arch.yml
      2. grep -c "go-service:" .github/workflows/microservice-arch.yml
      3. grep -c "python-services:" .github/workflows/microservice-arch.yml
    Expected Result: All 3 counts are 1 (jobs exist)
    Evidence: .omo/evidence/task-9-jobs.log

  Scenario: Python job has continue-on-error
    Tool: Bash (grep)
    Preconditions: Task completed
    Steps:
      1. grep -A5 "python-services:" .github/workflows/microservice-arch.yml | grep "continue-on-error"
    Expected Result: Pattern found
    Evidence: .omo/evidence/task-9-python-continue-on-error.log
  ```

  **Evidence to Capture**:
  - [x] task-9-yamllint.log
  - [x] task-9-jobs.log
  - [x] task-9-python-continue-on-error.log

  **Commit**: YES (groups with 5, 6, 7, 8)
  - Message: `ci: add multi-language build matrix workflow`
  - Files: `.github/workflows/microservice-arch.yml`

- [ ] 10. Docker Compose template (infrastructure services)

  **What to do**:
  - Create `deploy/compose/docker-compose.yml` if not exists, or update existing
  - Services to define:
    - `mosquitto`: Eclipse Mosquitto MQTT Broker (image: `eclipse-mosquitto:2-opensuse`), ports 1883, 9001
      - Volume mount config: `mosquitto/config/mosquitto.conf` (create minimal config allowing anonymous access, listener 1883, protocol websockets for 9001)
    - `postgres`: PostgreSQL 16 (image: `postgres:16-alpine`), ports 5432, volumes for data persistence
    - `rustfs`: RustFS S3-compatible storage (image: `rustfs/rustfs:latest` — check available image), port 9000
    - `tdengine`: TDengine (image: `tdengine/tdengine:3.0`), port 6030
  - Create `deploy/compose/mosquitto/config/mosquitto.conf`
  - Create `deploy/compose/.env.example` with default environment variables
  - Add network definition: `huayan-net` (bridge)
  - All services on `huayan-net` network

  **Must NOT do**:
  - Do not add microservice containers (rt-data, history, engineering, user, ai) — only infrastructure
  - Do not add K8S manifests
  - Do not add healthcheck for services that don't support it

  **Recommended Agent Profile**:
  - **Category**: `unspecified-high`
    - Reason: Docker Compose with multiple services, config files, networking
  - **Skills**: None

  **Parallelization**:
  - **Can Run In Parallel**: YES (with 11, 12)
  - **Parallel Group**: Wave 3 (with 11, 12)
  - **Blocks**: None
  - **Blocked By**: Task 1, Task 5 (need services dir and updated arch doc)

  **References**:
  - `deploy/compose/` — Existing deploy directory structure
  - `docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md:§15` — Deployment profile references
  - `AGENTS.md` §技术栈 — Tech stack for version references

  **Acceptance Criteria**:
  - [ ] `deploy/compose/docker-compose.yml` exists
  - [ ] `docker compose -f deploy/compose/docker-compose.yml config` validates without errors
  - [ ] `docker compose -f deploy/compose/docker-compose.yml pull` succeeds for all referenced images
  - [ ] Mosquitto config file exists with listener and protocol settings
  - [ ] `.env.example` exists with default variables

  **QA Scenarios**:
  ```
  Scenario: Docker Compose config validates
    Tool: Bash
    Preconditions: Task completed
    Steps:
      1. docker compose -f deploy/compose/docker-compose.yml config
    Expected Result: Exit code 0, YAML output printed
    Evidence: .omo/evidence/task-10-compose-config.log

  Scenario: All image references are pullable
    Tool: Bash
    Preconditions: Task completed
    Steps:
      1. docker compose -f deploy/compose/docker-compose.yml pull
    Expected Result: All images pull successfully
    Evidence: .omo/evidence/task-10-compose-pull.log

  Scenario: Mosquitto config exists and has listener
    Tool: Bash (grep)
    Preconditions: Task completed
    Steps:
      1. grep "listener 1883" deploy/compose/mosquitto/config/mosquitto.conf
    Expected Result: Pattern found
    Evidence: .omo/evidence/task-10-mosquitto-config.log
  ```

  **Evidence to Capture**:
  - [x] task-10-compose-config.log
  - [x] task-10-compose-pull.log
  - [x] task-10-mosquitto-config.log

  **Commit**: YES (groups with 11)
  - Message: `deploy(compose): add Docker Compose template with infrastructure services`
  - Files: `deploy/compose/`

- [ ] 11. Per-service Dockerfiles (Alpine base)

  **What to do**:
  - Create `services/rt-data/Dockerfile` (multi-stage):
    ```
    FROM alpine:3.20 AS build
    # CMake, Ninja, g++, protobuf-dev, paho-mqtt-c-dev
    WORKDIR /build
    COPY src/ CMakeLists.txt ./
    RUN cmake -B build -G Ninja && cmake --build build

    FROM alpine:3.20
    RUN apk add --no-cache libstdc++ protobuf paho-mqtt-c
    COPY --from=build /build/build/rt-data /usr/local/bin/rt-data
    ENTRYPOINT ["rt-data"]
    ```
  - `services/engineering/Dockerfile` (similar multi-stage pattern)
  - `services/history/Dockerfile`:
    ```
    FROM python:3.11-alpine3.20
    WORKDIR /app
    COPY pyproject.toml src/ ./
    RUN pip install --no-cache-dir .
    ENTRYPOINT ["python", "-m", "history.main"]
    ```
  - `services/user/Dockerfile`:
    ```
    FROM golang:1.22-alpine3.20 AS build
    WORKDIR /build
    COPY go.mod cmd/ ./
    RUN go build -o /user-service ./cmd

    FROM alpine:3.20
    COPY --from=build /user-service /usr/local/bin/user-service
    ENTRYPOINT ["user-service"]
    ```
  - `services/ai/Dockerfile` (similar to history pattern)
  - All use `alpine:3.20` as base (or `python:3.11-alpine3.20` for Python)

  **Must NOT do**:
  - Do not include implementation-specific runtime dependencies (tag management libraries, MQTT connection code)
  - Do not use non-Alpine bases (exception: Python must use python:*-alpine image)

  **Recommended Agent Profile**:
  - **Category**: `unspecified-low`
    - Reason: Standard Dockerfiles, well-known patterns
  - **Skills**: None

  **Parallelization**:
  - **Can Run In Parallel**: YES (with 10, 12)
  - **Parallel Group**: Wave 3 (with 10, 12)
  - **Blocks**: None
  - **Blocked By**: Task 1 (services/ must exist)

  **References**:
  - Standard Alpine Docker patterns
  - `AGENTS.md` §构建与测试 — Build command patterns

  **Acceptance Criteria**:
  - [ ] 5 Dockerfiles exist (rt-data, engineering, history, user, ai)
  - [ ] All use Alpine base
  - [ ] Each Dockerfile has valid Dockerfile syntax (can be checked with `docker build --check`)
  - [ ] Python service uses `python:*-alpine` base

  **QA Scenarios**:
  ```
  Scenario: Dockerfiles exist for all services
    Tool: Bash
    Preconditions: Task completed
    Steps:
      1. ls services/rt-data/Dockerfile services/engineering/Dockerfile services/history/Dockerfile services/user/Dockerfile services/ai/Dockerfile
    Expected Result: All 5 files exist
    Evidence: .omo/evidence/task-11-dockerfiles-exist.log

  Scenario: All Dockerfiles use Alpine base
    Tool: Bash (grep)
    Preconditions: Task completed
    Steps:
      1. grep "FROM.*alpine" services/*/Dockerfile
    Expected Result: Each Dockerfile has FROM with alpine
    Evidence: .omo/evidence/task-11-alpine-check.log
  ```

  **Evidence to Capture**:
  - [x] task-11-dockerfiles-exist.log
  - [x] task-11-alpine-check.log

  **Commit**: YES (groups with 10)
  - Message: `deploy(docker): add per-service Dockerfiles (Alpine base)`
  - Files: `services/*/Dockerfile`

- [ ] 12. Service RPC contract definitions

  **What to do**:
  - Create `docs/03-architecture/service-rpc-contracts.md`
  - Document the RPC contract for each inter-service interaction:
    - **Real-time Data Service ↔ History Data Service**:
      - Trend data request: `_sys/huayan/service/rpc/history` request/response format
      - Alarm event push: `_sys/huayan/history/alarm/<alarm_id>` publish
    - **Real-time Data Service ↔ Engineering Management Service**:
      - Tag configuration update: `_sys/huayan/project/deploy/<proj_id>` publish
      - Device model query: request/response via `_sys/huayan/service/rpc/engineering`
    - **User Service ↔ All services**:
      - Token validation: `_sys/huayan/user/auth` request/response
    - **AI Service ↔ History Data Service**:
      - Historical data query for AI inference: RPC request/response
  - For each contract, define:
    - Topic pattern
    - QoS level (default: 1, for RPC: 2)
    - Message payload format (reference to JSON Schema defined in Task 4)
    - Response timeout (default: 5s)
    - Error handling (error field in response payload)
    - Versioning strategy (add `version` field to all RPC messages)
  - Follow the doc header convention (Status/Maintainer/Last updated)
  - Reference the updated canonical arch doc from Task 5
  - Reference the JSON Schema files from Task 4

  **Must NOT do**:
  - Do not write any implementation code
  - Do not define Topic patterns that contradict the canonical doc from Task 5
  - Do not commit to specific RPC timeout values without justification

  **Recommended Agent Profile**:
  - **Category**: `unspecified-high`
    - Reason: Multiple contracts, careful cross-referencing
  - **Skills**: None

  **Parallelization**:
  - **Can Run In Parallel**: YES (with 10, 11)
  - **Parallel Group**: Wave 3 (with 10, 11)
  - **Blocks**: None
  - **Blocked By**: Task 5 (needs updated canonical doc for topic references)

  **References**:
  - `docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md` — Updated canonical doc for topic patterns (from Task 5)
  - `schemas/sys-message/*.json` — JSON Schema definitions for message payloads (from Task 4)
  - `.omo/drafts/microservice-division.md` §Topic 命名空间设计 — Topic design

  **Acceptance Criteria**:
  - [ ] `docs/03-architecture/service-rpc-contracts.md` exists
  - [ ] `python tools/ai-governance/check_text_encoding.py docs/03-architecture/service-rpc-contracts.md` passes
  - [ ] Document header has Status/Maintainer/Last updated
  - [ ] 4 inter-service contracts defined (rt↔history, rt↔engineering, user↔all, ai↔history)
  - [ ] Each contract has topic, QoS, payload reference, timeout, error handling
  - [ ] All contract topics match the canonical doc conventions

  **QA Scenarios**:
  ```
  Scenario: Encoding check
    Tool: Bash
    Preconditions: Task completed
    Steps:
      1. python tools/ai-governance/check_text_encoding.py docs/03-architecture/service-rpc-contracts.md
    Expected Result: Exit code 0
    Evidence: .omo/evidence/task-12-encoding.log

  Scenario: All 4 contracts present
    Tool: Bash (grep)
    Preconditions: Task completed
    Steps:
      1. grep -c "RT Data.*History\|History.*RT Data" docs/03-architecture/service-rpc-contracts.md
      2. grep -c "RT Data.*Engineering\|Engineering.*RT Data" docs/03-architecture/service-rpc-contracts.md
      3. grep -c "User Service" docs/03-architecture/service-rpc-contracts.md
      4. grep -c "AI.*History\|History.*AI" docs/03-architecture/service-rpc-contracts.md
    Expected Result: Each pair found at least once
    Evidence: .omo/evidence/task-12-contracts.log

  Scenario: Topics reference _sys/ prefix
    Tool: Bash (grep)
    Preconditions: Task completed
    Steps:
      1. grep "_sys/huayan" docs/03-architecture/service-rpc-contracts.md | head -10
    Expected Result: Topics use correct _sys/ prefix
    Evidence: .omo/evidence/task-12-topics.log
  ```

  **Evidence to Capture**:
  - [x] task-12-encoding.log
  - [x] task-12-contracts.log
  - [x] task-12-topics.log

  **Commit**: YES (groups with 11)
  - Message: `docs(arch): define service RPC contract definitions`
  - Files: `docs/03-architecture/service-rpc-contracts.md`

---

## Final Verification Wave

> 4 review agents run in PARALLEL. ALL must APPROVE. Present consolidated results to user and get explicit "okay" before completing.

- [ ] F1. **Plan Compliance Audit** — `oracle`
  Read the plan end-to-end. For each "Must Have": verify implementation exists (read file, run validation command). For each "Must NOT Have": search codebase for forbidden patterns — reject with file:line if found. Check evidence files exist in .omo/evidence/. Compare deliverables against plan.
  Output: `Must Have [N/N] | Must NOT Have [N/N] | Tasks [N/N] | VERDICT: APPROVE/REJECT`

- [ ] F2. **Code Quality Review** — `unspecified-high`
  Review all new/modified files for: proper formatting, no `TODO/FIXME` placeholders, valid YAML/JSON syntax, consistent naming across service scaffolds. Check AI slop: excessive comments, over-abstraction, generic names.
  Output: `Build [PASS/FAIL] | Encoding check [PASS/FAIL] | Files [N clean/N issues] | VERDICT`

- [ ] F3. **Real Manual QA** — `unspecified-high`
  From clean state: execute EVERY QA scenario from EVERY task — follow exact steps, capture evidence. Test cross-task integration: Docker Compose pulls all services, proto compiles, CI workflow parses. Save to `.omo/evidence/final-qa/`.
  Output: `Scenarios [N/N pass] | Integration [N/N] | VERDICT`

- [ ] F4. **Scope Fidelity Check** — `deep`
  For each task: read "What to do", read actual diff (git log/diff). Verify 1:1 — everything in spec was built (no missing), nothing beyond spec was built (no creep). Check "Must NOT do" compliance. Detect cross-task contamination: Task N touching Task M's files.
  Output: `Tasks [N/N compliant] | Contamination [CLEAN/N issues] | Unaccounted [CLEAN/N files] | VERDICT`

---

## Commit Strategy

- **1**: `docs(arch): add services directory skeleton and root CMakeLists.txt` - services/, CMakeLists.txt
- **2**: `docs(arch): update THIRD-PARTY-NOTICES.md and DEPENDENCY_REVIEW.md for new deps`
- **3**: `feat(schema): import canonical Sparkplug sparkplug_b.proto` - schemas/sparkplug/
- **4**: `docs(arch): define _sys/ message format JSON schemas` - schemas/sys-message/
- **5**: `docs(arch): update runtime-frontend-backend-mqtt-architecture.md` - docs/03-architecture/
- **6**: `build(rt-data): add CMakeLists.txt for real-time data service skeleton`
- **7**: `build(history): add pyproject.toml for history data service skeleton`
- **8**: `build(user): add go.mod for user service skeleton`
- **9**: `ci: add multi-language build matrix workflow` - .github/workflows/
- **10**: `deploy(compose): add Docker Compose template` - deploy/compose/
- **11**: `deploy(docker): add per-service Dockerfiles (Alpine base)` - services/*/Dockerfile
- **12**: `docs(arch): define service RPC contract definitions` - docs/03-architecture/

---

## Success Criteria

### Verification Commands
```bash
# Document encoding check
python tools/ai-governance/check_text_encoding.py docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md

# Proto compilation
protoc --proto_path=schemas/sparkplug --python_out=/tmp schemas/sparkplug/sparkplug_b.proto

# Docker Compose validation
docker compose -f deploy/compose/docker-compose.yml config

# C++ build
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug && cmake --build build

# Go build
cd services/user && go build ./...

# Python build
cd services/history && pip install -e . && python -m pytest tests/ -x

# CI validation
yamllint .github/workflows/*.yml
```

### Final Checklist
- [ ] All "Must Have" present
- [ ] All "Must NOT Have" absent
- [ ] All proto compilation passes
- [ ] All Docker Compose validations pass
- [ ] All build commands pass
- [ ] All CI workflows lint-clean