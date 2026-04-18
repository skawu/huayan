# Documentation Map

This repository keeps only documentation that matches the current Designer/Runtime architecture.

本仓库只保留与当前 Designer/Runtime 架构一致的文档。

## Start Here

- Repository overview:
  - `README.md`
  - `README_CN.md`
- Active architecture summary:
  - `docs/architecture/final-state-summary.md`
- Legacy retirement summary:
  - `docs/architecture/legacy-code-retirement.md`

## Architecture

- Current-state audit snapshot:
  - `docs/architecture/current-state-audit.md`
- Build and resource layout:
  - `docs/architecture/build-and-resource-layout.md`
- Core services:
  - `docs/architecture/core-services.md`
- Tag service backends:
  - `docs/architecture/tag-service-backends.md`
- Project loading:
  - `docs/architecture/project-loading.md`
- Widget meta and factory:
  - `docs/architecture/widget-meta-and-factory.md`
- Runtime page assembly:
  - `docs/architecture/runtime-page-assembly.md`
- Runtime bindings:
  - `docs/architecture/runtime-bindings.md`
- Runtime actions:
  - `docs/architecture/runtime-actions.md`
- Designer alignment:
  - `docs/architecture/designer-project-model-alignment.md`
- Component catalog:
  - `docs/architecture/component-catalog.md`
- Project structure and naming:
  - `docs/architecture/project-structure-and-naming.md`
- Application entry and launch flow:
  - `docs/architecture/application-entry-and-launch-flow.md`
- QML file splitting plan:
  - `docs/architecture/qml-file-splitting-plan.md`
- Repository structure audit:
  - `docs/architecture/repository-structure-audit.md`
- Repository structure optimization plan:
  - `docs/architecture/repository-structure-optimization-plan.md`
- Platform workstreams V1:
  - `docs/architecture/platform-workstreams-v1.md`
- Project model V1:
  - `docs/architecture/project-model-v1.md`
- Project model integration phase 1:
  - `docs/architecture/project-model-integration-phase-1.md`
- Component metadata integration phase 1:
  - `docs/architecture/component-metadata-integration-phase-1.md`
- Component metadata integration phase 2:
  - `docs/architecture/component-metadata-integration-phase-2.md`
- Component metadata integration phase 3:
  - `docs/architecture/component-metadata-integration-phase-3.md`
- Component metadata integration phase 4:
  - `docs/architecture/component-metadata-integration-phase-4.md`
- Component metadata integration phase 5:
  - `docs/architecture/component-metadata-integration-phase-5.md`
- Validation evidence policy:
  - `docs/architecture/validation-evidence-policy.md`
- QML root ownership decision:
  - `docs/architecture/qml-root-ownership-decision.md`
- Qt 6 / CMake target structure:
  - `docs/architecture/qt6-cmake-target-structure.md`

## Design

- Industrial asset guidelines:
  - `docs/design/industrial-asset-guidelines.md`
- Product visual baseline:
  - `docs/design/product-visual-baseline.md`

## Schema

- Project schema:
  - `docs/schema/project-schema.md`
  - `schemas/project.schema.json`
- Page schema:
  - `docs/schema/page-schema.md`
  - `schemas/page.schema.json`
- Tag service config schema:
  - `schemas/tag-service-config.schema.json`

## Task Guardrails

- Codex execution guardrails:
  - `docs/codex_tasks/guardrails.md`

## Retirement Policy

The following document categories were retired because they described deleted modules, unsupported features, or pre-refactor workflows:

- product manuals tied to the old monolith
- API references for removed `HY*` classes
- developer guides that referenced retired entrypoints and scripts

以下文档类别已退休，因为它们描述的是已删除模块、未支持能力或重构前工作流：

- 面向旧单体架构的产品手册
- 已删除 `HY*` 类的 API 参考
- 仍引用旧入口和旧脚本的开发指南
- Configuration loop phase 1:
  - `docs/architecture/configuration-loop-phase-1.md`

- Configuration loop phase 2:
  - `docs/architecture/configuration-loop-phase-2.md`
- Configuration loop phase 3:
  - `docs/architecture/configuration-loop-phase-3.md`
- Document encoding policy:
  - `docs/architecture/document-encoding-policy.md`
