# Huayan Context Index

This file is the entry point for AI assistants and maintainers to find the correct project context before executing tasks.

Do not put long duplicated project content here. This index should only point to authoritative context files.

## 1. AI governance

| File | Purpose | When to read |
| --- | --- | --- |
| `docs/archive/ai-governance/PROJECT_CONTEXT.md` | Stable project identity, product positioning and core constraints | Before any Huayan task |
| `docs/archive/ai-governance/AI_WORKFLOW.md` | Required AI task-pool workflow | Before executing or reviewing AI work |
| `docs/archive/ai-governance/DECISION_LOG.md` | Confirmed decisions that must not be silently reversed | Before product/design/architecture changes |
| `docs/archive/ai-governance/ACCEPTANCE_STANDARD.md` | General acceptance standards | Before delivery and review |
| `docs/archive/ai-governance/REVIEW_CHECKLIST.md` | Owner/maintainer review checklist | During PR/Issue review |

## 2. Product context

Recommended product context files:

| File | Purpose |
| --- | --- |
| `docs/product/ROADMAP.md` | Product roadmap and phased direction |
| `docs/product/VERSION_PLAN.md` | Version-specific planning |
| `docs/product/PRODUCT_POSITIONING.md` | Product positioning and target users |

If these files do not exist yet, product tasks should create or update them through a PR.

## 3. Design context

Recommended design context files:

| File | Purpose |
| --- | --- |
| `docs/design/UI_STYLE_GUIDE.md` | Modern industrial visual style rules |
| `docs/design/UX_PRINCIPLES.md` | Interaction principles and UX constraints |
| `docs/design/COMPONENT_SPEC.md` | Shared component behavior and states |

Design tasks must avoid pure conceptual text and should include state-level design requirements.

## 4. Architecture context

Recommended architecture context files:

| File | Purpose |
| --- | --- |
| `docs/architecture/TECH_ARCHITECTURE.md` | Overall technical architecture |
| `docs/architecture/QT6_QML_GUIDE.md` | Qt 6 / QML engineering conventions |
| `docs/architecture/RUNTIME_DESIGN.md` | Runtime architecture and startup behavior |

Architecture tasks must check confirmed decisions before proposing structural changes.

## 5. Task-level context references

Every executable Issue should include a `context_refs` section.

Example:

```markdown
## context_refs
- docs/archive/ai-governance/PROJECT_CONTEXT.md
- docs/archive/ai-governance/AI_WORKFLOW.md
- docs/archive/ai-governance/DECISION_LOG.md
- docs/archive/ai-governance/ACCEPTANCE_STANDARD.md
- docs/design/UI_STYLE_GUIDE.md
```

AI assistants must read all listed files before execution. If a listed file does not exist, the AI must report the missing context in the Issue comment and mark the task as blocked or propose creating the missing file.

## 6. Minimal context sets by task type

### Product task

```text
docs/archive/ai-governance/PROJECT_CONTEXT.md
docs/archive/ai-governance/AI_WORKFLOW.md
docs/archive/ai-governance/DECISION_LOG.md
docs/archive/ai-governance/ACCEPTANCE_STANDARD.md
```

Add product files when they exist.

### Design / UIUX task

```text
docs/archive/ai-governance/PROJECT_CONTEXT.md
docs/archive/ai-governance/AI_WORKFLOW.md
docs/archive/ai-governance/DECISION_LOG.md
docs/archive/ai-governance/ACCEPTANCE_STANDARD.md
docs/design/UI_STYLE_GUIDE.md
docs/design/UX_PRINCIPLES.md
```

### Development task

```text
docs/archive/ai-governance/PROJECT_CONTEXT.md
docs/archive/ai-governance/AI_WORKFLOW.md
docs/archive/ai-governance/DECISION_LOG.md
docs/archive/ai-governance/ACCEPTANCE_STANDARD.md
```

Add architecture or module-specific files depending on the task.

### Review / acceptance task

```text
docs/archive/ai-governance/AI_WORKFLOW.md
docs/archive/ai-governance/DECISION_LOG.md
docs/archive/ai-governance/ACCEPTANCE_STANDARD.md
docs/archive/ai-governance/REVIEW_CHECKLIST.md
```

## 7. Chat usage rule

When the project owner asks ChatGPT to execute a Huayan task, the preferred prompt is:

```text
Execute Huayan Issue #<number>. Follow docs/archive/ai-governance/AI_WORKFLOW.md. Write full results back to GitHub. Keep chat response short.
```

The AI response in chat should not include the full deliverable unless explicitly requested.
