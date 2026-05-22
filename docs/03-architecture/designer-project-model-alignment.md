# Designer Project Model Alignment

This phase aligns the active Designer save and load path with the new shared project model.

鏈樁娈靛皢褰撳墠娲诲姩鐨?Designer 淇濆瓨涓庡姞杞介摼璺榻愬埌鏂扮殑鍏变韩宸ョ▼妯″瀷銆?
## Scope

- Designer library entries now use widget types recognized by `WidgetFactory`
- New components are created through `widgetFactory.createWidget(...)`
- Page state is stored as `PageModel`-shaped objects
- Saved documents use the shared `ProjectModel` shape
- Loaded documents are read back into the designer canvas without using the legacy custom format

## 鑼冨洿

- Designer 缁勪欢搴撴潯鐩敼涓轰娇鐢?`WidgetFactory` 鍙瘑鍒殑鎺т欢绫诲瀷
- 鏂板鎺т欢閫氳繃 `widgetFactory.createWidget(...)` 鍒涘缓
- 椤甸潰鐘舵€佹寜 `PageModel` 缁撴瀯淇濆瓨
- 宸ョ▼淇濆瓨鏃朵娇鐢ㄥ叡浜?`ProjectModel` 缁撴瀯
- 宸ョ▼鎵撳紑鏃朵笉鍐嶄緷璧栨棫鐨勮嚜瀹氫箟鏂囨。鏍煎紡

## Current Limits

- The designer canvas is still a simplified visual shell, not a real widget renderer
- Property editing is still limited to the current lightweight inspector
- Binding and action authoring UI are not implemented yet

## 褰撳墠闄愬埗

- Designer 鐢诲竷浠嶇劧鏄畝鍖栬瑙夊３灞傦紝涓嶆槸鐪熸鐨勬帶浠舵覆鏌撳櫒
- 灞炴€х紪杈戜粛鍋滅暀鍦ㄥ綋鍓嶈交閲?inspector
- 缁戝畾涓庡姩浣滅紪鎺?UI 浠嶆湭瀹炵幇

## Implementation

- [`DesignerShell.qml`](/f:/workspace/scada/huayan/src/DesignerShell.qml)
- [`projectdocumentcontroller.cpp`](/f:/workspace/scada/huayan/designer/src/projectdocumentcontroller.cpp)
- [`widgetfactory.cpp`](/f:/workspace/scada/huayan/shared/core/widgets/widgetfactory.cpp)

