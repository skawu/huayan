# Chinese First Policy

> Status: scoped-reference
> Language: EN
> Last updated: 2026-06-01
> Pair: docs/00-project/chinese-first-policy.md

## 1. Core Rule

The default language for the Huayan project is Chinese.

Chinese is:

- The first language for product definition
- The first language for project governance
- The first language for PR titles
- The first language for Issue titles
- The preferred language for commit messages
- The preferred language for README
- The preferred language for Project Brain
- The preferred language for new maintainer onboarding

English may serve as a supplement, but it must not take the lead.

## 2. Why Chinese Must Come First

Huayan's current core usage and decision-making context is in Chinese industrial environments, especially coal mining, fully mechanized mining, fully mechanized excavation, belt conveyors, pumping stations, power distribution, video fusion, and emergency communication scenarios.

If project documents, PRs, Issues, and README prioritize English long term, it will cause:

- Higher comprehension cost for maintainers
- Loss of fidelity in industrial context expression
- Difficulty in accumulating Chinese industry experience
- Misjudgment of project positioning when AI agents onboard later

## 3. Scenarios Where English Is Allowed

English is allowed for:

- Code symbols
- API names
- File names
- GitHub Actions names
- Technical term supplements
- Internationalization notes
- English README mirrors

But the Chinese main document and Chinese project entry must come first.

## 4. PR / Issue / Commit Rules

Recommended format:

```text
docs: 增加中文第一项目规则
feature: 增加 DataFlow 编辑器骨架
fix: 修复 Runtime 启动资源路径
```

PR titles should use Chinese as the primary language:

```text
docs: 增加 AI 工程自动化系统
```

Issue titles should use Chinese as the primary language, with necessary English model terms preserved:

```text
[V1.1.0.0][DataFlow] Binding UI 数据流定义器
```

## 5. README Rules

The root README should use Chinese as the primary language.

If English is needed, the following convention applies:

- `README.md`: Chinese primary entry
- `README.en.md`: English version

The English README must not become the only primary entry.

## 6. Requirements for New Maintainers

When a new maintainer takes over, they must first verify:

- Whether the Chinese primary entry exists
- Whether Project Brain uses Chinese first
- Whether PRs / Issues use Chinese first
- Whether the README uses Chinese first
- Whether English has taken the lead over Chinese

If any deviation is found, it must be corrected as a priority.
