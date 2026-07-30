---
title: Huayan Design System Specification
version: 1.0.0
status: draft
domain: design
maintainer: Project Owner
sources:
  - docs/zh-CN/06-体验设计/体验设计原则.md
  - docs/zh-CN/06-体验设计/设计系统.md
  - docs/zh-CN/06-体验设计/Designer交互设计入口.md
  - docs/zh-CN/06-体验设计/Runtime交互设计入口.md
  - docs/zh-CN/05-软件设计/模型与资产详细设计.md
---

# Huayan Design System Specification

## 1. Authority Boundary

This OpenSpec file is an execution-oriented index, not an independent visual baseline. Current product and experience decisions are owned by the effective Chinese documents listed in `sources`. Actual token values, component availability, resource paths, and asset inventory are machine or code facts and must be verified in the current repository.

## 2. Product Experience

Huayan is a model-driven industrial application platform, not a conventional SCADA/HMI dashboard. Designer is the engineering environment; Runtime is the runtime interaction surface. Both must preserve model semantics, state visibility, traceable actions, and clear recovery paths.

The current Designer workspace and interaction boundary is G1–G7. Runtime rules define stable interaction semantics without freezing a historical QML layout or introducing unapproved pages.

## 3. Design-System Rules

1. Use semantic tokens and shared components; do not copy fixed color, spacing, typography, or path values into specifications.
2. State semantics must remain distinguishable without relying on color alone.
3. Product icons and industrial graphics are separate asset classes and follow their approved ownership and usage boundaries.
4. Component or asset availability is proven by current code and inventories, not by screenshots or planning documents.
5. The Alpha baseline is light theme. Dark theme, new workspaces, and additional visual variants remain proposals until explicitly approved.
6. Historical Runtime screenshots and prototype review records are not current acceptance evidence.

## 4. Designer and Runtime Boundaries

- Designer interaction changes must trace to the effective Designer interaction entry and its approved G1–G7 baseline.
- Runtime interaction changes must trace to the effective Runtime interaction entry and must not promote a historical candidate layout to current.
- Model, asset, component, page, action, binding, and data-source semantics belong to the effective software design and machine contracts.
- Examples and screenshots are evidence only when an effective document explicitly identifies them as approved evidence.

## 5. Change Control

A change that introduces a new page, workspace, theme, token contract, component family, asset taxonomy, or product commitment requires the corresponding product/UX approval. Implementation work must cite the owning effective document and verify current machine facts before editing code or assets.
