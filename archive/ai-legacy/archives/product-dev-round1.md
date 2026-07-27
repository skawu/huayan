# 产品开发第一轮

## TL;DR

> **摘要**: 执行 Huayan 产品路线图第一轮开发——完成模拟数据源测试框架(#274)、CI 触发器优化(#275)、SBOM 规范(#345)、发布安全门(#350)四个 Atomic Task。
>
> **交付物**:
> - `shared/core/services/mockprotocoladapter.h/.cpp` + 测试
> - `.github/workflows/*.yml` trigger 优化
> - `SBOM_SPEC.md`
> - Release Security Gate checklist + `DEPENDENCY_REVIEW.md`
>
> **预计工作量**: Medium | **并行**: YES — 4 任务 Wave 1 并行 | **关键路径**: #274 → #275

---

## Context

### 原始请求
用户委托 PO Proxy 按路线图执行第一轮开发: #274 → #275 → #345 → #350。

### 探索结果
- #274: IProtocolAdapter 接口已存在，MockTagService 已有，Qt Test + CTest 基础设施就绪。需新建 MockProtocolAdapter 实现模拟数据源。
- #275: 9 个 workflow 文件，ci.yml 已有路径感知优化，可进一步优化 trigger 减配额。
- #345: THIRD-PARTY-NOTICES.md 已存在(15KB)，缺少 SBOM_SPEC.md。
- #350: SECURITY.md + audit-system.md 已存在，缺少 Release Security Gate checklist + DEPENDENCY_REVIEW.md。

### Metis
3 次调用失败(qwen3.7-max 不可用)，手动完成差距分析，保存在 draft。

---

## Work Objectives

### 核心目标
完成 Huayan 产品路线图第一轮 4 个 P0/P1 Issue 的交付。

### 必须实现 (Must Have)
- MockProtocolAdapter 实现 IProtocolAdapter，支持 fixed/cyclic/quality-change 三种模拟模式
- CI workflows trigger 优化(减少不必要触发以节省配额)
- SBOM_SPEC.md 定义 SBOM 格式/路径/时机
- Release Security Gate checklist(9 点) + DEPENDENCY_REVIEW.md

### 禁止 (Must NOT Have)
- 不新增 CI workflow 文件，不改 workflow 内容逻辑
- 不修改 RuntimeDataBridge/BindingEngine 等核心逻辑
- 不对已有 MockTagService 做结构性修改
- 不涉及用户可见的功能变更

---

## Verification Strategy

- **自动化测试**: 仅 #274 使用 Qt Test + CTest(项目无 jest/vitest/pytest)
- **Agent QA**: 所有任务使用 Agent-Executed QA Scenarios
- **最终验证**: F1-F4 四 Agent 并行审查

---

## Execution Strategy

```
Wave 1 (4 tasks parallel — 全部独立):
├── Task 1: #345 SBOM_SPEC.md [writing]
├── Task 2: #350 Release Security Gate checklist [writing]
├── Task 3: #350 DEPENDENCY_REVIEW.md [writing]
└── Task 4: #274 MockProtocolAdapter + 测试 [unspecified-high]

Wave 2 (After Wave 1 — 需 Owner Gate):
└── Task 5: #275 CI trigger 优化 [unspecified-high]

Wave FINAL (4 reviews parallel):
├── F1: Plan Compliance Audit [oracle]
├── F2: Code Quality Review [unspecified-high]
├── F3: Real Manual QA [unspecified-high]
└── F4: Scope Fidelity Check [deep]

Critical Path: Task 4 → Task 5 → F1-F4
Parallel Speedup: ~60% faster than sequential
Max Concurrent: 4 (Wave 1)
```

### Agent Dispatch

- Wave 1: 3× writing + 1× unspecified-high
- Wave 2: 1× unspecified-high
- Final: oracle + 2× unspecified-high + deep

---

## TODOs

- [x] 1. #345 — 创建 SBOM_SPEC.md

  **What to do**:
  - 在 `docs/` 下创建 `SBOM_SPEC.md`
  - 定义 SBOM 格式为 SPDX 2.3(与已存在的 THIRD-PARTY-NOTICES.md 保持一致)
  - 包含: 格式选择理由、输出路径、生成时机(每次 release)、必填字段清单
  - 参考已有 `THIRD-PARTY-NOTICES.md` 的结构风格
  - 与 `openspec/specs/` 中相关规范对齐

  **Must NOT do**:
  - 不修改 THIRD-PARTY-NOTICES.md
  - 不引入自动化 SBOM 生成工具引用(仅写规范)
  - 不创建 `docs/` 以外的文件

  **Recommended Agent Profile**:
  - **Category**: `writing`
  - **Skills**: [`docs-whisperer`]

  **Parallelization**: Wave 1 — YES(与 Tasks 2,3,4 并行)

  **References**:
  - `THIRD-PARTY-NOTICES.md` — 格式风格参考
  - `openspec/specs/` — 规范对齐

  **Acceptance Criteria**:
  - [ ] `docs/SBOM_SPEC.md` 文件存在且非空
  - [ ] 包含 SPDX 2.3 格式声明
  - [ ] 包含输出路径和生成时机说明

  **QA Scenarios**:
  ```
  Scenario: SBOM_SPEC.md 结构完整性
    Tool: Bash (grep)
    Steps:
      1. grep -c "^##" docs/SBOM_SPEC.md → 至少 3 个二级标题
      2. grep "SPDX" docs/SBOM_SPEC.md → 存在 SPDX 引用
      3. grep "字段" docs/SBOM_SPEC.md → 存在字段清单
    Expected: 文件存在，格式规范，内容完整
    Evidence: .omo/evidence/task-1-sbom-spec.txt
  ```

  **Commit**: YES — `docs(sbom): add SBOM_SPEC.md` — `docs/SBOM_SPEC.md`

- [x] 2. #350 — 创建 Release Security Gate Checklist

  **What to do**:
  - 在 `docs/` 下创建 `release-security-gate-checklist.md`
  - 9 点安全检查清单: 依赖审计、CVE 扫描、密钥泄露、SBOM 完整性、签名验证、权限审查、配置审计、构建完整性、合规检查
  - 定义 GO/NO-GO/GO-WITH-RISKS 三态输出格式
  - 每项包含验证方法(手动/自动化)和通过标准

  **Must NOT do**:
  - 不实现自动化安全检查脚本
  - 不修改 SECURITY.md

  **Recommended Agent Profile**:
  - **Category**: `writing`
  - **Skills**: [`security-buddy`]

  **Parallelization**: Wave 1 — YES(与 Tasks 1,3,4 并行)

  **References**:
  - `SECURITY.md` — 格式对齐
  - `docs/04-development/audit-system.md` — 审计流程参考

  **Acceptance Criteria**:
  - [ ] Release Security Gate checklist 文件存在，含 9 个检查项
  - [ ] 每项有验证方法和通过标准
  - [ ] 包含 GO/NO-GO/GO-WITH-RISKS 输出定义

  **QA Scenarios**:
  ```
  Scenario: Checklist 结构完整性
    Tool: Bash (grep)
    Steps:
      1. grep -c "^- \[ \]" <checklist-file> → >=9 个待办项
      2. grep "GO\|NO-GO\|GO-WITH-RISKS" <checklist-file> → 三态定义存在
      3. grep "验证" <checklist-file> → 每项含验证方法
    Expected: 9 项检查 + 三态输出定义 + 验证方法
    Evidence: .omo/evidence/task-2-security-gate.txt
  ```

  **Commit**: 与 Task 3 合并提交

- [x] 3. #350 — 创建 DEPENDENCY_REVIEW.md

  **What to do**:
  - 在 `docs/` 下创建 `DEPENDENCY_REVIEW.md`
  - 定义依赖审查流程: 新增依赖检查、许可证合规、CVE 扫描、版本固定、传递依赖审计
  - 定义审查频率(每次 PR / 每次 release)
  - 与 Release Security Gate checklist 互引用

  **Must NOT do**:
  - 不安装或配置依赖扫描工具
  - 不修改 package.json / CMakeLists.txt 依赖声明

  **Recommended Agent Profile**:
  - **Category**: `writing`
  - **Skills**: [`docs-whisperer`]

  **Parallelization**: Wave 1 — YES(与 Tasks 1,2,4 并行)

  **References**:
  - `THIRD-PARTY-NOTICES.md` — 依赖清单格式参考
  - `docs/SBOM_SPEC.md`(Task 1 产出) — SBOM 互引用

  **Acceptance Criteria**:
  - [ ] `docs/DEPENDENCY_REVIEW.md` 存在
  - [ ] 包含审查流程: 新增依赖 → 许可证 → CVE → 版本固定 → 传递依赖
  - [ ] 与 Security Gate checklist 互引用

  **QA Scenarios**:
  ```
  Scenario: DEPENDENCY_REVIEW 完整性
    Tool: Bash (grep)
    Steps:
      1. grep "许可证\|license" docs/DEPENDENCY_REVIEW.md → 许可证检查存在
      2. grep "CVE" docs/DEPENDENCY_REVIEW.md → CVE 扫描存在
      3. grep "审查频率\|频率" docs/DEPENDENCY_REVIEW.md → 频率定义存在
    Expected: 包含许可证+CVE+频率三要素
    Evidence: .omo/evidence/task-3-dep-review.txt
  ```

  **Commit**: `docs(security): add Release Security Gate checklist and DEPENDENCY_REVIEW.md` — 与 Task 2 合并

- [x] 4. #274 — 实现 MockProtocolAdapter + 单元测试

  **What to do**:
  - 实现 `MockProtocolAdapter` 类，继承 `IProtocolAdapter`
  - 支持模拟模式: fixed(固定值)、cyclic(波形/正弦/三角)、quality-change(质量状态切换)
  - 实现所有接口方法: connect/disconnect/isConnected/readTag/writeTag/configure/adapterType
  - 实现 5 个信号: connected/disconnected/connectionError/tagValueReceived/tagQualityReceived/tagValueWritten
  - 注册到 `ProtocolAdapterRegistry` 为 type `"mock"`
  - 创建测试文件 `tests/unit/test_mockadapter.cpp` 使用 Qt Test Framework
  - 测试: 连接/断开、读固定值、读波形值、质量变化、断连后读、写入后验证信号

  **Must NOT do**:
  - 不修改 `IProtocolAdapter` 接口
  - 不修改 `MockTagService`
  - 不修改 `RuntimeDataBridge`/`DataSourceManager`(除 registry 注册外)
  - `adapterType()` 返回 `"mock"`

  **Recommended Agent Profile**:
  - **Category**: `unspecified-high`
  - **Skills**: [`coding`]

  **Parallelization**: Wave 1 — YES(与 Tasks 1,2,3 并行)
  - **Blocked by**: task 1(可执行但不引用 task1) — NO
  - **Blocks**: task 5 (#275)

  **References**:
  - `shared/core/services/iprotocoladapter.h:30` — IProtocolAdapter 接口
  - `shared/core/services/mocktagservice.h:10` — 现有 Mock 模式参考
  - `shared/core/services/datasourcemanager.h` — DataSourceManager + ProtocolAdapterRegistry
  - `tests/unit/test_datasourcemanager.cpp` — 测试模式参考
  - `tests/unit/CMakeLists.txt` — huayan_add_unit_test() 宏

  **Acceptance Criteria**:
  - [ ] `shared/core/services/mockprotocoladapter.h` 存在
  - [ ] `shared/core/services/mockprotocoladapter.cpp` 存在
  - [ ] `tests/unit/test_mockadapter.cpp` 存在(含 ≥4 测试方法)
  - [ ] `cmake -B build -G Ninja && cmake --build build` → PASS
  - [ ] `ctest --test-dir build -R test_mockadapter --output-on-failure` → PASS(≥4 tests)

  **QA Scenarios**:
  ```
  Scenario: 编译通过
    Tool: Bash
    Steps:
      1. cmake -B build -G Ninja
      2. cmake --build build
    Expected: exit code 0
    Evidence: .omo/evidence/task-4-build.txt

  Scenario: 单元测试通过
    Tool: Bash
    Steps:
      1. QT_QPA_PLATFORM=offscreen ctest --test-dir build -R test_mockadapter --output-on-failure
    Expected: 100% tests passed, 0 failures
    Evidence: .omo/evidence/task-4-test.txt

  Scenario: 注册表注册验证
    Tool: Bash (grep)
    Steps:
      1. grep "mock" shared/core/services/mockprotocoladapter.cpp → adapterType() 返回 "mock"
      2. grep "mock\|MockProtocolAdapter" shared/core/services/datasourcemanager.cpp → registry 注册
    Expected: 类型名 "mock" 出现在实现中
    Evidence: .omo/evidence/task-4-registry.txt
  ```

  **Commit**: YES — `feat(runtime): add MockProtocolAdapter with test`

- [x] 5. #275 — GitHub Actions trigger 优化

  **What to do**:
  - 检查 9 个 workflow 文件的 trigger 配置
  - 应用规则: push:main 和 pull_request:main 同时触发时二选一(除非两者逻辑不同)
  - 明确哪些 workflow 应当每日运行(daily)而非每个 PR 运行
  - 设置 paths-ignore: docs/** 的 PR 不触发 CI
  - push:main 的 workflow 如果和 pull_request 内容重复则改为 pull_request 专用
  - 只在 `.github/workflows/` 目录内的 `.yml` 文件中修改 trigger: 部分

  **Must NOT do**:
  - 不改 workflow 的 job 内容/step 逻辑
  - 不新增或删除 workflow 文件
  - 不改 CI 脚本(scripts/ 目录)
  - 不跳过 Owner Gate(需在 commit 消息中标注 owner-gate-bypass-record)

  **Recommended Agent Profile**:
  - **Category**: `unspecified-high`
  - **Skills**: [`code-review`]

  **Parallelization**: Wave 2 — 等待 Tasks 1-4 完成
  - **Blocked by**: 需 Owner Gate 且等待 Wave 1 完成
  - **Blocks**: 无

  **References**:
  - `.github/workflows/ci.yml` — 主 CI workflow
  - `.github/workflows/` — 所有 9 个 workflow 文件

  **Acceptance Criteria**:
  - [ ] 不存在相同的 push event 和 pull_request event 触发同一 workflow(除非有区分逻辑)
  - [ ] docs-only PR 不触发 CI
  - [ ] 每个 workflow 的 trigger 注释说明触发场景
  - [ ] Owner Gate bypass-with-record 标注在 commit 中

  **QA Scenarios**:
  ```
  Scenario: 触发去重验证
    Tool: Bash (grep)
    Steps:
      1. 对每个 .yml 检查 push: 和 pull_request: 是否同时存在且 trigger 相同 job
      2. grep "paths-ignore.*docs" .github/workflows/*.yml → docs 排除存在
    Expected: 无冗余 trigger, docs 排除配置存在
    Evidence: .omo/evidence/task-5-ci-trigger.txt

  Scenario: Owner Gate 标注
    Tool: Bash (grep)
    Steps:
      1. git log -1 --format=%B | grep "owner-gate-bypass-record\|bypass-with-record"
    Expected: owner-gate 标注在 commit 消息中
    Evidence: .omo/evidence/task-5-owner-gate.txt
  ```

  **Commit**: YES — `ci: optimize workflow triggers to reduce quota` — `.github/workflows/*.yml`
  - 消息含: `owner-gate-bypass-record: owner-unavailable`

---

## Final Verification Wave

- [x] F1. **Plan Compliance Audit** — `oracle`
  逐一验证 Must Have/Must NOT Have 是否实现。搜索禁止模式。确认 .omo/evidence/ 证据文件存在。
  Output: `Must Have [N/N] | Must NOT Have [N/N] | VERDICT: APPROVE/REJECT`

- [x] F2. **Code Quality Review** — `unspecified-high`
  运行 `cmake --build build` + `ctest --test-dir build --output-on-failure`。检查所有变更文件的代码质量：AI slop、死代码、命名规范。
  Output: `Build [PASS/FAIL] | Tests [N pass/N fail] | VERDICT`

- [x] F3. **Real Manual QA** — `unspecified-high`
  执行所有任务 QA Scenarios。验证跨任务集成。证据保存到 `.omo/evidence/final-qa/`。
  Output: `Scenarios [N/N pass] | VERDICT`

- [x] F4. **Scope Fidelity Check** — `deep`
  验证每个任务的实现与规范 1:1 对应(无缺失无溢出)。检查 Must NOT do 合规。检测跨任务污染。
  Output: `Tasks [N/N compliant] | Contamination [CLEAN/N] | VERDICT`

---

## Commit Strategy

- 1: `docs(sbom): add SBOM_SPEC.md` — SBOM_SPEC.md
- 2-3: `docs(security): add Release Security Gate checklist and DEPENDENCY_REVIEW.md` — 两个文件
- 4: `feat(runtime): add MockProtocolAdapter with test` — mockprotocoladapter.h/.cpp + test
- 5: `ci: optimize workflow triggers to reduce quota` — .github/workflows/*.yml

---

## Success Criteria

- [ ] SBOM_SPEC.md 存在且定义 SPDX 2.3 格式
- [ ] Release Security Gate checklist(9 点) + DEPENDENCY_REVIEW.md 存在
- [ ] MockProtocolAdapter 通过所有单元测试
- [ ] CI workflows 重复触发已消除
- [ ] 所有 F1-F4 验证 APPROVE
