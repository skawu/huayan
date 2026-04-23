# Current State Audit

This document preserves the PR-01 repository audit as a historical snapshot and records which findings have since been resolved.

鏈枃妗ｄ繚鐣?PR-01 鐨勪粨搴撳璁″揩鐓э紝骞惰ˉ鍏呰鏄庡叾涓摢浜涢棶棰樺凡缁忓湪鍚庣画閲嶆瀯涓畬鎴愭敹鍙ｃ€?
## Status

- Audit origin: PR-01
- Purpose today: historical baseline, not the authoritative description of the current repository state
- Current authoritative documents:
  - [`final-state-summary.md`](/f:/workspace/scada/huayan/docs/architecture/final-state-summary.md)
  - [`build-and-resource-layout.md`](/f:/workspace/scada/huayan/docs/architecture/build-and-resource-layout.md)
  - [`legacy-code-retirement.md`](/f:/workspace/scada/huayan/docs/architecture/legacy-code-retirement.md)

## 褰撳墠鐘舵€?
- 瀹¤鏉ユ簮锛歅R-01
- 褰撳墠鐢ㄩ€旓細浣滀负鍘嗗彶鍩虹嚎淇濈暀锛屼笉鍐嶄綔涓轰粨搴撶幇鐘剁殑鏉冨▉鎻忚堪
- 褰撳墠搴斾紭鍏堟煡鐪嬬殑鏉冨▉鏂囨。锛?  - [`final-state-summary.md`](/f:/workspace/scada/huayan/docs/architecture/final-state-summary.md)
  - [`build-and-resource-layout.md`](/f:/workspace/scada/huayan/docs/architecture/build-and-resource-layout.md)
  - [`legacy-code-retirement.md`](/f:/workspace/scada/huayan/docs/architecture/legacy-code-retirement.md)

## PR-01 Findings And Resolution

### 1. Split build ownership

PR-01 finding:
- `shared` was not yet the real compiled core
- application targets still compiled shared implementation files directly

Resolved:
- `HuayanShared` is now the active compiled shared target
- Designer and Runtime link the shared target instead of compiling duplicate core sources
- legacy `TagManager` implementation has been removed from the repository

### 2. Competing UI entrypoints

PR-01 finding:
- Designer and Runtime had parallel entry files and mismatched resource paths
- the repository still carried multiple generations of QML entry shells

Resolved:
- active entrypoints were reduced to:
  - Designer: [`designer_entry.cpp`](/f:/workspace/scada/huayan/designer/src/designer_entry.cpp) + [`DesignerShell.qml`](/f:/workspace/scada/huayan/src/DesignerShell.qml)
  - Runtime: [`main.cpp`](/f:/workspace/scada/huayan/runtime/src/main.cpp) + [`RuntimeShell.qml`](/f:/workspace/scada/huayan/runtime/RuntimeShell.qml)
- obsolete Designer/Runtime entry files and `qml.qrc` were retired

### 3. Duplicate legacy subsystems

PR-01 finding:
- repository contained overlapping legacy subsystems under `src/`, `shared/models/*`, examples, tests, and manuals

Resolved:
- retired:
  - `src/core/`, `src/3d/`
  - `shared/models/editor/core/`
  - `shared/models/communication/`
  - `shared/models/datasource/`
  - `shared/models/hmi/`
  - legacy C++ examples and unit/integration tests
  - outdated manuals, API references, migration notes, packaging scripts, and single-binary launchers

### 4. Missing service boundary

PR-01 finding:
- there was no single authoritative service abstraction for tag access

Resolved:
- `ITagService` and `MockTagService` now define the active tag-access path
- active QML still receives the object under the stable `tagManager` context property, but ownership is service-based

### 5. Missing project/runtime model path

PR-01 finding:
- project persistence, widget metadata, runtime assembly, bindings, and actions were not yet organized around a shared model

Resolved:
- shared project models and schemas were added
- widget metadata/factory were introduced
- runtime page assembly, minimal bindings, and minimal actions now run through the shared project path

## What Still Matters From The Audit

The audit remains useful for two reasons:

- it explains why the repository needed aggressive retirement work
- it documents the architectural problems that the refactor sequence was designed to eliminate

The old point-by-point observations should therefore be interpreted as historical evidence, not as the current state of the tree.

## 杩欎唤瀹¤浠婂ぉ浠嶇劧鏈変环鍊肩殑鍘熷洜

杩欎唤鏂囨。浠嶆湁淇濈暀浠峰€硷紝涓昏鍥犱负锛?
- 瀹冭В閲婁簡涓轰粈涔堜粨搴撳繀椤昏繘琛屽ぇ瑙勬ā閬楃暀鍐呭閫€浼?- 瀹冭褰曚簡鏁磋疆閲嶆瀯鏈€鍒濊瑙ｅ喅鐨勬灦鏋勯棶棰樻潵婧?
鍥犳锛屽師濮嬪璁＄粨璁哄簲琚悊瑙ｄ负鈥滃巻鍙查棶棰樿瘉鎹€濓紝鑰屼笉鏄綋鍓嶄粨搴撶幇鐘躲€?
