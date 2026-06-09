## 1. codegraph-index — 代码索引查询管线

- [ ] 1.1 Create `.opencode/skills/codegraph/SKILL.md` skill file
  - **Effort**: M
  - **Dependencies**: spec (done), design (done)
  - **Deliverable**: `.opencode/skills/codegraph/SKILL.md`
  - **Acceptance**: File defines 4 operations (`pre_search`, `find_symbols`, `trace_references`, `codegraph_query`) with parameters and usage examples matching spec §Skill file exposure scenarios

- [ ] 1.2 Create `docs/05-ai-project-os/codegraph-index.md` documentation
  - **Effort**: S
  - **Dependencies**: 1.1
  - **Deliverable**: `docs/05-ai-project-os/codegraph-index.md`
  - **Acceptance**: Doc covers pipeline architecture diagram, each operation's parameters and return format, at least one complete query example per stage combination (per spec §Documentation coverage)

- [ ] 1.3 Agent QA: Verify codegraph-index deliverables
  - **Effort**: S
  - **Dependencies**: 1.1, 1.2
  - **Acceptance**: Both files exist and are readable; skill file operations reference correct tools (ast_grep_search, lsp_symbols, lsp_find_references); doc references match actual tool names

## 2. ci-cd-strategy — CI/CD 管线策略

- [ ] 2.1 Create `docs/05-ai-project-os/ci-cd-strategy.md` strategy document
  - **Effort**: M
  - **Dependencies**: spec (done), design (done)
  - **Deliverable**: `docs/05-ai-project-os/ci-cd-strategy.md`
  - **Acceptance**: Doc covers: pipeline architecture diagram for feature/main/release branches, each stage's responsibilities and gate conditions, trigger strategy and quota considerations, workflow ownership matrix covering all 9 existing workflows, naming convention with examples, and rollback procedure (per spec §Documentation coverage)

- [ ] 2.2 Audit `.github/workflows/` naming alignment against strategy
  - **Effort**: S
  - **Dependencies**: 2.1
  - **Deliverable**: Audit findings (appended to strategy doc or as comments)
  - **Acceptance**: Each existing workflow file in `.github/workflows/` is checked against the `<scope>-<action>.yml` convention; deviations are documented with recommended rename targets (per spec §Existing workflow alignment)

- [ ] 2.3 Agent QA: Verify ci-cd-strategy deliverables
  - **Effort**: S
  - **Dependencies**: 2.1, 2.2
  - **Acceptance**: Strategy doc exists and covers all required sections; workflow audit lists each workflow file with compliance status; no CI behavior changes introduced

## 3. atomic-task-gate — 原子任务门禁制度

- [ ] 3.1 Create `docs/05-ai-project-os/atomic-task-gate.md` gate document
  - **Effort**: M
  - **Dependencies**: spec (done), design (done)
  - **Deliverable**: `docs/05-ai-project-os/atomic-task-gate.md`
  - **Acceptance**: Doc covers: five-stage lifecycle diagram with entry/exit criteria for each stage, Atomic Task granularity definition and examples, verification evidence checklist with pass/fail criteria, micro-change exemption criteria and process, and integration flow with issue-triage and issue-splitter (per spec §Documentation coverage)

- [ ] 3.2 Agent QA: Verify atomic-task-gate deliverables
  - **Effort**: S
  - **Dependencies**: 3.1
  - **Acceptance**: Gate doc exists and covers all required sections; examples demonstrate correct granularity; checklist items match spec scenarios (build, test, LSP, encoding, QRC, branch cleanup)

## 4. batch-pipeline — 批量执行管线

- [ ] 4.1 Create `docs/05-ai-project-os/batch-pipeline.md` pipeline document
  - **Effort**: M
  - **Dependencies**: spec (done), design (done)
  - **Deliverable**: `docs/05-ai-project-os/batch-pipeline.md`
  - **Acceptance**: Doc covers: five-stage architecture diagram with data flow, DAG dependency resolution with examples, parallel execution with configurable maxParallel, error handling and retry decision matrix, and result report JSON schema (per spec §Documentation coverage)

- [ ] 4.2 Agent QA: Verify batch-pipeline deliverables
  - **Effort**: S
  - **Dependencies**: 4.1
  - **Acceptance**: Pipeline doc exists and covers all required sections; retry matrix matches spec table (timeout 2 retries, network 3 retries, non-retryable 0); batch size limit of 20 documented

## 5. po-agent — 产品负责人代理角色

- [ ] 5.1 Create `docs/05-ai-project-os/po-agent.md` role document
  - **Effort**: M
  - **Dependencies**: spec (done), design (done)
  - **Deliverable**: `docs/05-ai-project-os/po-agent.md`
  - **Acceptance**: Doc covers: PO Agent role definition and boundary, Decision Authority Matrix with all decision types and authorization levels, workflow integration points with Issue/PR/Owner Gate flows, escalation procedures with MCP/webhook pathway, and Human PO collaboration model with escalation and handoff protocols (per spec §Documentation coverage)

- [ ] 5.2 Agent QA: Verify po-agent deliverables
  - **Effort**: S
  - **Dependencies**: 5.1
  - **Acceptance**: Role doc exists and covers all required sections; authority matrix matches design §Decision Authority Matrix table; whitelist strategy clearly documented; confidence threshold (default 0.7) mentioned

## 6. Integration Validation

- [ ] 6.1 Verify all 5 deliverable files exist and pass openspec status
  - **Effort**: S
  - **Dependencies**: 1.3, 2.3, 3.2, 4.2, 5.2
  - **Acceptance**: `openspec status --change "v0-1-1-0-supplement" --json` shows all artifacts complete; all 5 doc files exist under `docs/05-ai-project-os/`; skill file exists under `.opencode/skills/codegraph/`

- [ ] 6.2 Update AI Project OS directory README if needed
  - **Effort**: S
  - **Dependencies**: 6.1
  - **Acceptance**: `docs/05-ai-project-os/README.md` or `README_CN.md` references all new documents (if not already auto-discoverable)
