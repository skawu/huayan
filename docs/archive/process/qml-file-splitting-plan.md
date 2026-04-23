# QML File Splitting Plan

## Why This Exists

Several active QML files are now large enough to slow maintenance, increase validation risk, and blur module boundaries.

Large files are risky because they:

- mix layout, behavior, and documentation-like UI hints in one place
- make review and regression checks slower
- increase the chance of breaking unrelated sections during routine edits
- encourage more growth in already overloaded files

## Current Oversized Or High-Risk QML Files

- [src/DesignerShell.qml](/f:/workspace/scada/huayan/src/DesignerShell.qml)
- [runtime/templates/IndustrialProcessTemplate.qml](/f:/workspace/scada/huayan/runtime/templates/IndustrialProcessTemplate.qml)
- [runtime/RuntimeProjectScene.qml](/f:/workspace/scada/huayan/runtime/RuntimeProjectScene.qml)
- [runtime/components/IndustrialConveyorSegment.qml](/f:/workspace/scada/huayan/runtime/components/IndustrialConveyorSegment.qml)
- [runtime/RuntimeShell.qml](/f:/workspace/scada/huayan/runtime/RuntimeShell.qml)

## Split Priority

### Split first

- `DesignerShell.qml`
  - sidebar helper cards
  - starter / assembly guidance blocks
  - asset and library row delegates where safe
- `IndustrialProcessTemplate.qml`
  - route-note groups
  - section-level supporting layout blocks

### Split later

- `RuntimeProjectScene.qml`
  - only after current page family work stabilizes, because scene bootstrap is central runtime glue
- `IndustrialConveyorSegment.qml`
  - only after the current P0 page freeze work is stable, because mechanical detail is still evolving

## Splitting Principles

- Split by responsibility, not by arbitrary line count.
- Prefer extracting repeatable UI constructs over one-off geometry fragments.
- Do not move runtime behavior into shell files.
- Do not create tiny single-use files that only hide layout without clarifying ownership.
- Shell files should coordinate; templates should arrange pages; components should implement reusable blocks; presets should represent staged assembly logic.

## First Landed Split In This Round

- Extracted [src/components/DesignerInfoCard.qml](/f:/workspace/scada/huayan/src/components/DesignerInfoCard.qml) from [src/DesignerShell.qml](/f:/workspace/scada/huayan/src/DesignerShell.qml)
- Moved repeated sidebar guidance cards into the new component:
  - `Preset Effect`
  - `Assembly Result`

This is the first practical split on the active Designer shell path and establishes the intended split pattern for later rounds.
