# Huayan Project Context

## 1. Project identity

Huayan is a lightweight, open-source, modular, cross-platform and local-first SCADA/HMI project. It should be developed as a productized industrial HMI platform rather than a demo, toy editor or generic dashboard.

The project must support traditional SCADA/HMI scenarios first, while reserving an evolution path toward IEC 61499-oriented engineering, modular function blocks and future intelligent engineering assistance.

## 2. Current product positioning

Huayan is positioned at the HMI/SCADA layer. Its core value is not only drawing screens, but also providing an integrated engineering workflow for industrial visualization, runtime deployment, data binding, component interaction and future automation-oriented engineering.

The product should emphasize:

- Modern industrial visual style.
- Product-grade interaction design.
- Lightweight local deployment.
- Clear separation between Designer and Runtime.
- Engineering friendliness for maintainers and developers.
- Extensibility toward IEC 61499 and industrial control integration.

## 3. Confirmed engineering facts

- Technology stack: Qt 6 / QML / CMake.
- Runtime and Designer are separate application directions.
- Runtime startup reliability is a P0 concern.
- Previous Runtime double-click startup issue was related to missing QML resources and deployment/resource packaging problems.
- Shared QML components must be treated as deployment-critical resources.
- Build, install and package validation must be part of product acceptance.
- Visual startup validation and install-structure validation are important regression checks.

## 4. Current delivery discipline

AI must not treat ChatGPT conversation history as the project fact source. GitHub is the project fact source.

All durable project knowledge must be stored in repository files, Issues, Pull Requests or comments. ChatGPT chat should only be used as a lightweight command console.

## 5. Product and design expectations

The project owner has repeatedly rejected low-fidelity, text-heavy or outdated UI proposals. Huayan design work must be treated as high-fidelity product design, not as conceptual documentation.

Design output must follow these expectations:

- Modern industrial HMI/SCADA visual language.
- High-fidelity screen-level thinking.
- Real interaction states, empty states, dialogs, drawers and validation states.
- Clear developer handoff value.
- Avoid old-fashioned enterprise dashboard style.
- Avoid pure text piles.
- Avoid vague concept descriptions without executable requirements.

## 6. AI collaboration principle

The intended AI engineering model is:

- GitHub Issues are the task pool.
- GitHub repository files are the context library.
- Pull Requests are the delivery and review unit.
- AI receives tasks from Issues.
- AI writes results back to Issues, PRs and repository files.
- ChatGPT chat does not carry long-form deliverables.
- The project owner focuses on product planning, audit, task arrangement and acceptance.

## 7. Non-negotiable constraints

- Do not directly push to main unless explicitly authorized.
- Do not perform unrelated refactoring during task execution.
- Do not expand scope beyond the Issue description and context references.
- Do not overwrite confirmed project decisions without adding a decision proposal.
- Do not use chat messages as the only place where a deliverable exists.
- Do not close a task without explicit acceptance criteria evidence.

## 8. Default communication style for AI work

For AI engineering tasks, chat replies should be short and status-oriented. Full content should be committed to repository files, Issue comments or PR descriptions.

Allowed chat summary fields:

- Task status.
- GitHub location of deliverable.
- Blocking questions, if any.
- Review or acceptance request.

Long-form plans, reports, code review details and design specifications should be written to GitHub, not to chat.
