---
name: huayan-designer
description: This skill is the default entry for Huayan product work. Huayan Designer is the configuration designer of the Huayan product: it carries Huayan product concepts, engineering workflows, configuration semantics, Designer/Runtime screens, model-driven industrial application design, QML/C++ implementation, build, test, and governance. Use it for any Huayan product design, implementation, build, fix, review, or delivery task.
agent_created: true
---

# Huayan Designer

## Overview

This skill guides the agent through the Huayan product and its main configuration designer.

Huayan Designer is not a generic monitoring tool label. It is the configuration designer of the Huayan product. It expresses Huayan product ideas, engineering concepts, configuration workflows, model-driven industrial application semantics, Designer interaction, Runtime presentation, and the QML/C++ implementation behind them.

Use this skill whenever the user asks to design, build, fix, review, or deliver anything in the Huayan repository or Huayan product surface, including:

- Huayan product concepts, positioning, capability boundaries, and design philosophy.
- Designer product structure, workspaces, workflows, navigation, pages, panels, controls, and interaction states.
- Configuration design: component instances, symbols, ports, connections, bindings, kits, templates, rules, preview, validation, and engineering facts.
- Runtime presentation and the boundary between design-time definitions and runtime facts.
- Model-driven industrial application concepts: objects, members, commands, events, capabilities, data sources, actions, alarms, trends, assets, and packages.
- Designer/Runtime QML, C++20, CMake, tests, governance documents, and evidence collection.

## Product framing

Always frame Huayan Designer as the configuration designer of the Huayan product:

- It is an engineering product for building model-driven industrial applications.
- Its core value is configuration semantics made visible and usable: objects, components, bindings, connections, layers, templates, validation, preview, and delivery.
- UI work must serve engineering usability, state clarity, operator safety, and maintainable implementation.
- Do not reduce Huayan Designer to a drawing board, a dashboard, a static prototype, or a generic industrial monitoring label.
- Do not describe the product with generic consumer-app or Web/Mobile assumptions.

## Quick Start

1. Ensure the repository is available at `<workspace>/huayan`.
2. Verify build dependencies:
   - CMake 3.22+
   - Ninja (`C:/Qt/Tools/Ninja/ninja.exe`)
   - Qt 6.8.3 (`C:/Qt/6.8.3/mingw_64`)
   - MinGW g++ 13.x (`C:/Qt/Tools/mingw1310_64/bin`)
3. Read governance and product sources in this order when they exist:
   - `AGENTS.md`
   - `.agents/README.md`
   - `.agents/rules/`
   - `docs/README.md`
   - `docs/zh-CN/02-产品定义/`
   - `docs/zh-CN/04-系统架构/`
   - `docs/zh-CN/06-体验设计/`
   - `docs/zh-CN/07-开发指南/`
4. Use `build.cmd` as the only supported build entry. Do not invent alternate build trees.
5. Run only risk-proportionate verification: affected target build, directly related tests, counterexample tests, and necessary evidence. Do not default to full CTest in Draft work.

## Project Structure

| Directory | Purpose |
|---|---|
| `apps/designer/qml/` | Designer QML pages and interaction components |
| `apps/designer/qml/app/` | Top-level Designer app and pages |
| `apps/designer/qml/shell/` | Designer shell, navigation, intent routing, workspace coordination |
| `apps/designer/qml/components/` | Reusable Designer components, canvas, inspector, panels |
| `apps/designer/qml/workspaces/` | Designer workspaces: model, data, binding, validation, preview, diagnostics |
| `apps/runtime/qml/` | Runtime QML pages and presentation |
| `src/` | C++20 core: domain, application, runtime, gateways, protocols, model, foundation |
| `services/` | Service entry points |
| `schemas/` | Canonical contracts, asset schemas, validation schemas |
| `docs/zh-CN/` | Canonical product, architecture, UX, and developer documentation |
| `tests/` | Unit, integration, contract, boundary, and smoke tests |

## Designer priorities

When implementing or reviewing Designer work, evaluate in this order:

1. **Product semantics** — Does the screen or change express Huayan product concepts and configuration meaning?
2. **Engineering workflow** — Can a user complete a real configuration task: select object, place symbol, connect, bind, validate, preview, save, reopen?
3. **Visible configuration capability** — Are component identity, object binding, connections, ports, kits, templates, validation, and preview discoverable in the UI?
4. **Design/runtime boundary** — Are design facts, simulation facts, and runtime facts clearly separated?
5. **State ownership** — Are domain facts in C++/Controller, screen state in ViewModel, and presentation in QML View?
6. **Maintainability** — Does the change reduce or at least not worsen god objects and scattered state?
7. **Evidence** — Is the result supported by build, direct tests, counterexample, and running-ui evidence where needed?

## Meaning of “detail work”

When Human asks for “专项细节处理”, “细节调整”, “交互体验不对”, or similar, treat it as **user-visible interaction polishing on the running Designer**, not as architecture cleanup, i18n, SDK work, test infrastructure, or technical-debt work.

Detail work means walking real user flows in the running product and improving one observable interaction detail at a time:

- layout density and visual hierarchy;
- labels, status text, and error language;
- empty, loading, disabled, selected, hover, pressed, alarm, warning, and offline states;
- drag, drop, select, resize, connect, bind, validate, preview, save, and reopen feedback;
- inspector/canvas/resource-tree synchronization;
- keyboard focus, non-drag alternatives, and error recovery;
- whether a user can understand what happened and what to do next.

Do not substitute CTest results, code volume, commit count, or architecture diagrams for Human-perceivable UX improvement. For each detail slice, state the user action before and after, show running-ui evidence, and explicitly name the remaining gap.

## Rules

- Read canonical docs before making product or architecture judgements.
- Treat `AGENTS.md` and `docs/zh-CN/` as fact sources over old memories or stale prototypes.
- QML must not own domain rules, deep ProjectDocument mutation, protocol access, or runtime authority.
- Do not use mock values as if they were live data. Clearly label simulation, draft, and offline states.
- Do not claim a configuration capability from source code alone; verify through user-visible workflow and evidence.
- When a term is ambiguous, use Huayan canonical terminology: objects, members, component instances, bindings, actions, pages, workspaces, kits, templates, runtime packages.
- Keep process notes in GitHub Issues/PRs, not in canonical docs.

## Governance Constraints

- Branch naming must follow the repository rule.
- Do not push directly to `main`.
- Each PR must be independent and linked to a GitHub Issue.
- Major product positioning, architecture boundary, plugin/script/sandbox decisions require explicit Human decision.
- Keep changes reviewable and evidence-backed.

## Common Commands

Use the repository command entry points, not ad hoc build commands:

```bash
build.cmd dev --scope designer --config Debug
build.cmd test --scope designer --config Debug
```

For direct tests where appropriate:

```bash
ctest --test-dir build/win-msvc-debug-designer -R '<direct-test-regex>' --output-on-failure
```

## Resources

- `references/project-facts.md` — key paths, IDs, and baseline module list.
