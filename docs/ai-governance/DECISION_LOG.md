# Huayan Decision Log

This file records confirmed project decisions that AI assistants and maintainers must respect.

Do not silently reverse decisions. If a task requires changing a decision, create a decision proposal in the relevant Issue or PR.

## Decision record format

```markdown
## D-YYYYMMDD-NN: Title

- Status: Accepted / Proposed / Deprecated / Rejected
- Date: YYYY-MM-DD
- Owner: name or role
- Scope: product / design / architecture / runtime / build / governance
- Decision:
- Rationale:
- Consequences:
```

---

## D-20260512-01: GitHub is the durable project fact source

- Status: Accepted
- Date: 2026-05-12
- Owner: Project owner
- Scope: governance
- Decision: Huayan project tasks, durable context, deliverables, reviews and acceptance evidence should be stored in GitHub Issues, Pull Requests, comments and repository files rather than relying on long ChatGPT conversations.
- Rationale: Long ChatGPT conversations cause browser performance issues, make context hard to audit and make project memory fragile.
- Consequences: AI assistants must write full outputs back to GitHub and keep chat replies short unless explicitly instructed otherwise.

## D-20260512-02: AI must use Issue-driven task execution

- Status: Accepted
- Date: 2026-05-12
- Owner: Project owner
- Scope: governance
- Decision: AI engineering work should be initiated from explicit GitHub Issues or Pull Requests whenever possible.
- Rationale: Issue-driven execution creates a task pool, enables audit, and prevents uncontrolled chat-driven scope expansion.
- Consequences: New Huayan tasks should include goal, scope, context references, delivery location and acceptance criteria.

## D-20260512-03: Do not directly push to main by default

- Status: Accepted
- Date: 2026-05-12
- Owner: Project owner
- Scope: governance / engineering
- Decision: AI assistants must not directly push to `main` unless explicitly authorized for a specific task.
- Rationale: Huayan needs reviewable, auditable engineering changes.
- Consequences: AI should create branches and Pull Requests for durable changes.

## D-20260512-04: ChatGPT chat is a lightweight command console

- Status: Accepted
- Date: 2026-05-12
- Owner: Project owner
- Scope: governance
- Decision: ChatGPT chat should not carry long-form project deliverables during AI engineering work.
- Rationale: Keeping long content in chat causes performance problems and weakens traceability.
- Consequences: Chat replies should mainly show task status, GitHub location, short summary and requested next action.

## D-20260512-05: Huayan UI/UX output must be product-grade and high-fidelity

- Status: Accepted
- Date: 2026-05-12
- Owner: Project owner
- Scope: design / product
- Decision: Huayan UI/UX work must be treated as product-grade modern industrial design, not as low-fidelity conceptual documentation.
- Rationale: The project owner has repeatedly rejected text-heavy, old-fashioned, non-productized or purely conceptual UI output.
- Consequences: Design tasks must include realistic states, interaction flows, empty/error states, developer handoff information and modern industrial HMI/SCADA visual direction.

## D-20260512-06: Runtime startup reliability remains P0 discipline

- Status: Accepted
- Date: 2026-05-12
- Owner: Project owner
- Scope: runtime / build / release
- Decision: Runtime startup reliability, QML resource completeness, install packaging and deployment validation are P0-level concerns.
- Rationale: Previous startup failures showed that missing QML resources and deployment dependencies can break product usability.
- Consequences: Runtime/build changes must consider startup regression validation and deployment/install structure.
