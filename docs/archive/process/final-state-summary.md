# Final State Summary

This document records the active architecture after the PR-01 to PR-10 refactor sequence.

鏈枃妗ｈ褰?PR-01 鍒?PR-10 閲嶆瀯搴忓垪瀹屾垚鍚庣殑娲诲姩鏋舵瀯鐘舵€併€?
## Active Build Path

- Top-level `CMakeLists.txt` is the only active build entry
- `shared/` provides the shared static library
- `designer/` builds the active Designer executable
- `runtime/` builds the active Runtime executable
- Active tooling helpers are `build.sh`, `build.bat`, `scada_launcher.sh`, and `setup_env.sh`

## 娲诲姩鏋勫缓閾?
- 椤跺眰 `CMakeLists.txt` 鏄敮涓€娲诲姩鏋勫缓鍏ュ彛
- `shared/` 鎻愪緵鍏变韩闈欐€佸簱
- `designer/` 鏋勫缓褰撳墠娲诲姩 Designer 鍙墽琛岀▼搴?- `runtime/` 鏋勫缓褰撳墠娲诲姩 Runtime 鍙墽琛岀▼搴?- 褰撳墠淇濈暀鐨勫伐鍏疯剼鏈负 `build.sh`銆乣build.bat`銆乣scada_launcher.sh`銆乣setup_env.sh`

## Active UI Entry Points

- Designer entry C++: [`designer_entry.cpp`](/f:/workspace/scada/huayan/designer/src/designer_entry.cpp)
- Designer QML shell: [`DesignerShell.qml`](/f:/workspace/scada/huayan/src/DesignerShell.qml)
- Runtime entry C++: [`main.cpp`](/f:/workspace/scada/huayan/runtime/src/main.cpp)
- Runtime QML shell: [`RuntimeShell.qml`](/f:/workspace/scada/huayan/runtime/RuntimeShell.qml)
- Runtime page assembly: [`RuntimeProjectScene.qml`](/f:/workspace/scada/huayan/runtime/RuntimeProjectScene.qml)

## 娲诲姩鐣岄潰鍏ュ彛

- Designer C++ 鍏ュ彛锛歔`designer_entry.cpp`](/f:/workspace/scada/huayan/designer/src/designer_entry.cpp)
- Designer QML 澹冲眰锛歔`DesignerShell.qml`](/f:/workspace/scada/huayan/src/DesignerShell.qml)
- Runtime C++ 鍏ュ彛锛歔`main.cpp`](/f:/workspace/scada/huayan/runtime/src/main.cpp)
- Runtime QML 澹冲眰锛歔`RuntimeShell.qml`](/f:/workspace/scada/huayan/runtime/RuntimeShell.qml)
- Runtime 椤甸潰瑁呴厤灞傦細[`RuntimeProjectScene.qml`](/f:/workspace/scada/huayan/runtime/RuntimeProjectScene.qml)

## Active Data Path

- Project files use the shared `ProjectModel`
- Designer saves and loads through `ProjectDocumentController`
- Shared JSON persistence is owned by `ProjectFileReader`
- Runtime reads project files and assembles widgets from `pages[].items[]`
- Runtime supports minimal bindings and actions
- Active tag access is provided through `ITagService` / `MockTagService`

## 娲诲姩鏁版嵁閾捐矾

- 宸ョ▼鏂囦欢浣跨敤鍏变韩 `ProjectModel`
- Designer 閫氳繃 `ProjectDocumentController` 淇濆瓨鍜岃鍙栧伐绋?- 鍏变韩 JSON 鎸佷箙鍖栫敱 `ProjectFileReader` 璐熻矗
- Runtime 浠?`pages[].items[]` 璇诲彇骞惰閰嶆帶浠?- Runtime 宸叉敮鎸佹渶灏?binding 涓?action
- 褰撳墠娲诲姩鐐逛綅璁块棶閫氳繃 `ITagService` / `MockTagService` 鎻愪緵

## Retired Artifacts

The following files were retired from the repository because they were no longer part of the active architecture:

- `designer/src/main.cpp`
- `designer/main.qml`
- `runtime/main.qml`
- `qml.qrc`
- `src/CMakeLists.txt`
- `src/designer_main.qml`
- `src/runtime_main.qml`
- `test_install/`
- `src/core/`
- `src/3d/`
- `shared/models/editor/core/`
- `shared/models/core/tagmanager.cpp`
- `shared/models/core/tagmanager.h`
- `shared/models/communication/`
- `shared/models/datasource/`
- `shared/models/hmi/`
- `examples/second_development_scaffold/`
- `examples/steel_plant_monitoring/`
- `tests/unit/`
- `tests/integration/`
- `acceptance_test.sh`
- `refactor.sh`
- `MIGRATION_GUIDE.md`
- `Dockerfile`
- `docker-compose.yml`
- `package.json`
- `run.sh`
- `scripts/package_with_deps.sh`
- `scripts/run.sh.in`
- `scripts/run.bat.in`
- `docs/developer_guide.md`
- `docs/api/api_reference.md`
- `SCADA_浣跨敤鎸囧崡.md`
- `鐢ㄦ埛浣跨敤鎵嬪唽.md`
- `浜屾寮€鍙戞墜鍐?md`
- `鍗庨杞欢璁捐鏂囨。.md`

## 宸查€€浼戝唴瀹?
浠ヤ笅鏂囦欢鎴栫洰褰曞凡浠庝粨搴撲腑閫€浼戯紝鍥犱负瀹冧滑宸蹭笉鍐嶅睘浜庡綋鍓嶆椿鍔ㄦ灦鏋勶細

- `designer/src/main.cpp`
- `designer/main.qml`
- `runtime/main.qml`
- `qml.qrc`
- `src/CMakeLists.txt`
- `src/designer_main.qml`
- `src/runtime_main.qml`
- `test_install/`
- `src/core/`
- `src/3d/`
- `shared/models/editor/core/`
- `shared/models/core/tagmanager.cpp`
- `shared/models/core/tagmanager.h`
- `shared/models/communication/`
- `shared/models/datasource/`
- `shared/models/hmi/`
- `examples/second_development_scaffold/`
- `examples/steel_plant_monitoring/`
- `tests/unit/`
- `tests/integration/`
- `acceptance_test.sh`
- `refactor.sh`
- `MIGRATION_GUIDE.md`
- `Dockerfile`
- `docker-compose.yml`
- `package.json`
- `run.sh`
- `scripts/package_with_deps.sh`
- `scripts/run.sh.in`
- `scripts/run.bat.in`
- `docs/developer_guide.md`
- `docs/api/api_reference.md`
- `SCADA_浣跨敤鎸囧崡.md`
- `鐢ㄦ埛浣跨敤鎵嬪唽.md`
- `浜屾寮€鍙戞墜鍐?md`
- `鍗庨杞欢璁捐鏂囨。.md`

