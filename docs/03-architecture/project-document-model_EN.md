# ProjectDocument Top-level Model Specification (Superseded)

> Status: superseded
> Language: EN
> Last updated: 2026-07-29
> Superseded by: ADR-HY-008 and schemas/project-document.schema.json

This page previously mixed current implementation, target design, planned fields, and concrete project instances. It is no longer normative.

## Current decision

- ProjectDocument is the editable engineering fact carrier used for continued editing, persistence, and version migration.
- `schemas/project-document.schema.json` is the single target machine source of truth for the persistent format.
- `schemas/project.schema.json` is limited to legacy Runtime and legacy project compatibility.
- `schemas/project/project.schema.json` is a metadata compatibility candidate pending final disposition; it is not a second root Schema.
- Formal documentation may define fields, types, constraints, versions, and compatibility rules only. Complete or partial project instances are prohibited.
- RuntimeModelSnapshot and RuntimePackage are derived runtime artifacts and do not replace ProjectDocument.

## Usage restriction

This page remains only as a compatibility pointer for old links. Read ADR-HY-008 for architecture semantics and the target Schema for field-level facts. Historical content remains available through Git history and is not duplicated in the documentation tree.
