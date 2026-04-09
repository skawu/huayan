# Runtime Page Assembly

This phase introduces the first minimal runtime page assembly path based on `ProjectModel`.

鏈樁娈靛紩鍏ヤ簡鍩轰簬 `ProjectModel` 鐨勭涓€鐗堟渶灏?Runtime 椤甸潰瑁呴厤璺緞銆?
## Scope

- Select the runtime page from `projectDocument.entryPageId`
- Fall back to the first page if the entry page is missing
- Instantiate widgets from `pages[].items[]`
- Apply widget geometry and property maps
- Push initial tag values into widgets that expose `tagName` and `tagValue`
- Keep widget `tagValue` updated from `tagManager.tagValueChanged`

## 鑼冨洿

- 鏍规嵁 `projectDocument.entryPageId` 閫夋嫨 Runtime 椤甸潰
- 褰撳叆鍙ｉ〉涓嶅瓨鍦ㄦ椂鍥為€€鍒扮涓€椤?- 鏍规嵁 `pages[].items[]` 瀹炰緥鍖栨帶浠?- 搴旂敤鎺т欢鍑犱綍淇℃伅涓庡睘鎬ц〃
- 瀵规毚闇蹭簡 `tagName` 鍜?`tagValue` 鐨勬帶浠舵敞鍏ュ垵濮?tag 鍊?- 閫氳繃 `tagManager.tagValueChanged` 鎸佺画鏇存柊鎺т欢 `tagValue`

## Design Notes

- Runtime instantiation uses `WidgetMetaRegistry` metadata instead of hardcoding QML paths in the scene.
- The renderer is still page-oriented and read-only.
- No binding execution, action execution, or designer interaction is included in this phase.

## 璁捐璇存槑

- Runtime 瀹炰緥鍖栦緷璧?`WidgetMetaRegistry` 鍏冩暟鎹紝鑰屼笉鏄湪鍦烘櫙閲岀‖缂栫爜 QML 璺緞銆?- 褰撳墠娓叉煋鍣ㄤ粛鐒舵槸闈㈠悜椤甸潰鐨勫彧璇昏閰嶅眰銆?- 鏈樁娈典笉鍖呭惈 binding 鎵ц銆乤ction 鎵ц鎴?Designer 浜や簰閫昏緫銆?
## Implementation

- [`RuntimeProjectScene.qml`](/f:/workspace/scada/huayan/runtime/RuntimeProjectScene.qml)
- [`RuntimeShell.qml`](/f:/workspace/scada/huayan/runtime/RuntimeShell.qml)
- [`widgetmetaregistry.cpp`](/f:/workspace/scada/huayan/shared/core/widgets/widgetmetaregistry.cpp)

