# Build And Resource Layout

This document records the active build and resource layout after PR-02 cleanup.

鏈枃妗ｈ褰?PR-02 娓呯悊鍚庣殑鏈夋晥鏋勫缓涓庤祫婧愬竷灞€銆?
## Goals

- One top-level CMake entry point drives the active applications.
- `shared` is linked as a real target instead of being compiled ad hoc in each app.
- Active QML entry files have one authoritative resource registration path.
- Designer and Runtime use load paths that match the registered resource paths.

## 鐩爣

- 鐢遍《灞?CMake 缁熶竴椹卞姩褰撳墠鏈夋晥搴旂敤銆?- `shared` 浣滀负鐪熷疄鐩爣琚摼鎺ワ紝涓嶅啀鐢卞悇搴旂敤鍚勮嚜鐩存帴缂栬瘧鍏变韩婧愮爜銆?- 褰撳墠鏈夋晥 QML 鍏ュ彛鍙湁涓€濂楁潈濞佽祫婧愭敞鍐岃矾寰勩€?- Designer 鍜?Runtime 鐨勫姞杞借矾寰勫繀椤讳笌璧勬簮娉ㄥ唽璺緞涓€鑷淬€?
## Active Build Graph

- Top-level [`CMakeLists.txt`](/f:/workspace/scada/huayan/CMakeLists.txt) is the active entry point.
- [`shared/CMakeLists.txt`](/f:/workspace/scada/huayan/shared/CMakeLists.txt) now defines `HuayanShared` as a compiled static library target.
- [`designer/CMakeLists.txt`](/f:/workspace/scada/huayan/designer/CMakeLists.txt) builds `SCADADesigner` and links `HuayanShared`.
- [`runtime/CMakeLists.txt`](/f:/workspace/scada/huayan/runtime/CMakeLists.txt) builds `SCADARuntime` and links `HuayanShared`.
- [`build.sh`](/f:/workspace/scada/huayan/build.sh) is retained as a helper script, but it now configures and builds from the repository root instead of configuring `shared`, `designer`, and `runtime` separately.

## 褰撳墠鏈夋晥鏋勫缓鍥?
- 椤跺眰 [`CMakeLists.txt`](/f:/workspace/scada/huayan/CMakeLists.txt) 鏄綋鍓嶆湁鏁堝叆鍙ｃ€?- [`shared/CMakeLists.txt`](/f:/workspace/scada/huayan/shared/CMakeLists.txt) 鐜板湪瀹氫箟浜嗙湡姝ｇ紪璇戠殑 `HuayanShared` 闈欐€佸簱鐩爣銆?- [`designer/CMakeLists.txt`](/f:/workspace/scada/huayan/designer/CMakeLists.txt) 鏋勫缓 `SCADADesigner` 骞堕摼鎺?`HuayanShared`銆?- [`runtime/CMakeLists.txt`](/f:/workspace/scada/huayan/runtime/CMakeLists.txt) 鏋勫缓 `SCADARuntime` 骞堕摼鎺?`HuayanShared`銆?- [`build.sh`](/f:/workspace/scada/huayan/build.sh) 浠嶄繚鐣欎负杈呭姪鑴氭湰锛屼絾宸叉敼涓轰粠浠撳簱鏍圭洰褰曠粺涓€閰嶇疆鍜屾瀯寤猴紝鑰屼笉鏄垎鍒繘鍏?`shared`銆乣designer`銆乣runtime` 鍗曠嫭鎵ц CMake銆?
## Resource Strategy

The active Designer and Runtime applications use one shared qrc file:

- [`resources.qrc`](/f:/workspace/scada/huayan/resources.qrc)

Active entries registered there:

- `qrc:/src/DesignerShell.qml`
- `qrc:/runtime/RuntimeShell.qml`

Supporting registered resources kept for those entries:

- `designer/InfoDialog.qml`
- `shared/resources/icons/huayan_app_logo.svg`
- shared component QML files still referenced by active UI

The following files are treated as legacy, not active entry points for the current build:

- `src/designer_main.qml`
- `src/runtime_main.qml`
- `designer/main.qml`
- `runtime/main.qml`
- `qml.qrc` and the top-level `qml/` tree

## 璧勬簮绛栫暐

褰撳墠鏈夋晥鐨?Designer 涓?Runtime 搴旂敤鍏辩敤涓€浠?qrc锛?
- [`resources.qrc`](/f:/workspace/scada/huayan/resources.qrc)

鍏朵腑淇濈暀鐨勬湁鏁堝叆鍙ｄ负锛?
- `qrc:/src/DesignerShell.qml`
- `qrc:/runtime/RuntimeShell.qml`

涓哄綋鍓嶅叆鍙ｇ户缁繚鐣欑殑閰嶅璧勬簮鍖呮嫭锛?
- `designer/InfoDialog.qml`
- `shared/resources/icons/huayan_app_logo.svg`
- 褰撳墠 UI 浠嶅湪浣跨敤鐨?shared 缁勪欢 QML

浠ヤ笅鏂囦欢瑙嗕负閬楃暀鍐呭锛屼笉鍐嶄綔涓哄綋鍓嶆瀯寤虹殑鏈夋晥鍏ュ彛锛?
- `src/designer_main.qml`
- `src/runtime_main.qml`
- `designer/main.qml`
- `runtime/main.qml`
- `qml.qrc` 浠ュ強椤跺眰 `qml/` 鏍?
## Include Policy

- Application code includes shared headers through the exported include directories of `HuayanShared`.
- Relative includes such as `../../shared/...` and `../shared/...` were removed from active application entry files.

## include 绛栫暐

- 搴旂敤浠ｇ爜閫氳繃 `HuayanShared` 瀵煎嚭鐨?include 鐩綍璁块棶 shared 澶存枃浠躲€?- 褰撳墠娲昏穬鍏ュ彛鏂囦欢涓師鍏堢殑 `../../shared/...` 鍜?`../shared/...` 鐩稿 include 宸茬Щ闄ゃ€?
## Path Fixes In This PR

1. Runtime resource loading now points to `qrc:/runtime/RuntimeShell.qml`, which matches the qrc registration path.
2. Designer and Runtime both link the same compiled shared target.
3. Root-level CMake no longer relies on a global include path for `shared`.
4. `build.sh` no longer configures subprojects independently.
5. The resource file no longer registers multiple competing Designer and Runtime entry QML files.

## 鏈淇鐨勮矾寰勯棶棰?
1. Runtime 鐨勮祫婧愬姞杞借矾寰勬敼涓?`qrc:/runtime/RuntimeShell.qml`锛屼笌 qrc 娉ㄥ唽璺緞涓€鑷淬€?2. Designer 鍜?Runtime 鍧囬摼鎺ュ悓涓€涓紪璇戝悗鐨?shared 鐩爣銆?3. 椤跺眰 CMake 涓嶅啀渚濊禆 `shared` 鐨勫叏灞€ include 璺緞銆?4. `build.sh` 涓嶅啀鍒嗗埆瀵瑰悇瀛愮洰褰曠嫭绔嬮厤缃?CMake銆?5. `resources.qrc` 涓嶅啀缁х画娉ㄥ唽澶氬浜掔浉绔炰簤鐨?Designer / Runtime 鍏ュ彛 QML銆?
## Historical Note

This document captures the PR-02 build/resource cleanup step.

Items that were still marked as follow-up work in PR-02 have since been further reduced by later cleanup:

- retired legacy entry files
- retired `qml.qrc`
- retired large parts of the old monolith and disconnected shared subsystems
- removed the legacy `TagManager` implementation from the active build and then from the repository

The active build/resource view described above remains valid, but references to "later PRs" should be read as already completed cleanup work.

## 鍘嗗彶璇存槑

鏈枃妗ｈ褰曠殑鏄?PR-02 瀵规瀯寤轰笌璧勬簮璺緞鐨勭涓€娆℃敹鍙ｃ€?
褰撴椂浠嶆爣璁颁负鈥滃悗缁?PR 鍐嶅鐞嗏€濈殑鍐呭锛屽湪鍚庣画娓呯悊涓凡缁忚繘涓€姝ユ敹鍙ｏ紝鍖呮嫭锛?
- 閫€浼戞棫鍏ュ彛鏂囦欢
- 閫€浼?`qml.qrc`
- 閫€浼戞棫鍗曚綋涓庤劚閾?shared 瀛愮郴缁熺殑澶ч儴鍒嗗唴瀹?- 鍏堜粠娲诲姩鏋勫缓閾句腑鎽橀櫎銆佸啀浠庝粨搴撲腑鍒犻櫎鏃?`TagManager` 瀹炵幇

鍥犳锛屼笂鏂囧叧浜庢椿鍔ㄦ瀯寤?璧勬簮璺緞鐨勬弿杩颁粛鐒舵湁鏁堬紝浣嗘枃涓彁鍒扮殑鈥滃悗缁?PR鈥濆簲鐞嗚В涓哄凡缁忓畬鎴愮殑鍘嗗彶鏁存敼銆?
