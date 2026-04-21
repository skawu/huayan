# 骞冲彴涓荤嚎浠诲姟鍒嗚В V1

## 1. 鏂囨。鐩殑

鏈枃浠剁敤浜庢妸骞冲彴涓荤嚎鎷嗘垚鍙墽琛屽伐浣滄祦锛岄伩鍏嶉」鐩€€鍥炲埌鍙仛椤甸潰鐨勮妭濂忋€?

## 2. 宸ョ▼妯″瀷涓荤嚎

### 褰撳墠鐘舵€?

- ProjectDocument / ProjectModel / PageModel / WidgetInstanceModel 宸茶惤鍦?
- BindingModel / ActionModel 宸茶繘鍏ラ棴鐜富閾?
- Designer / Runtime 宸插紑濮嬩紭鍏堟寜缁撴瀯鍖栨ā鍨嬪伐浣?

### 涓嬩竴姝?

- 鎵╂洿澶氱粍浠跺埌缁撴瀯鍖栭棴鐜?
- 鎵╁瓧娈电紪杈戙€乥inding銆乤ction 鐨勭湡瀹炴墽琛屾繁搴?

## 3. 缁勪欢鍏冩暟鎹富绾?

### 褰撳墠鐘舵€?

- ComponentMetadataRegistry 宸插缓绔?
- 澶氭壒娲昏穬缁勪欢宸叉帴鍏ュ厓鏁版嵁
- Library銆両nspector銆丷untime 宸插悇鑷帴鍏ヤ竴閮ㄥ垎鍏冩暟鎹摼

### 涓嬩竴姝?

- 鎵╂洿澶氭椿璺冪粍浠?
- 鎵╁瓧娈电被鍨嬨€佸垎缁勫拰鍔ㄤ綔鎻忚堪
- 璁?Runtime 鏇存繁灞傛秷璐瑰厓鏁版嵁

## 4. Designer 缂栬緫閾句富绾?

### 褰撳墠鐘舵€?

- 妯℃澘鍏ュ彛銆丩ibrary銆両nspector銆佸伐绋嬭鍐欏凡鍙敤
- Inspector 宸插叿澶囨渶灏忓垎缁勫寲瀛楁缂栬緫
- Inspector 宸插叿澶囨渶灏忓彲瑙?binding/action 閰嶇疆閾?
- DesignerTemplateEntryPanel **PR-BI 鏂版帴鍏?* HySharedDesignTokens 鍏变韩浠ょ墝浣撶郴

### 涓嬩竴姝?

- 缁х画鍑忓皯纭紪鐮佸叆鍙?
- 缁х画澧炲己鍙 binding/action 缂栬緫鑳藉姏
- 缁х画鎶婄紪杈戠姸鎬佺洿鎺ュ洖鍐?ProjectDocument

## 5. Runtime 宸ョ▼鎵ц涓荤嚎

### 褰撳墠鐘舵€?

- Runtime 宸蹭紭鍏堣鍙?ProjectDocument
- Runtime 宸叉寜 untimeEntry 鍒涘缓瀹炰緥
- 缁撴瀯鍖?binding/action 宸茶繘鍏ョ涓€闃舵 MVP 鎵ц閾?

### 涓嬩竴姝?

- 鎵?binding 鎵ц娣卞害
- 鎵?action 鎵ц娣卞害
- 鏀瑰杽鏃ュ織涓庤皟璇曞彲瑙佹€?

## 6. 宸ョ▼缁撴瀯涓?Qt 6 / CMake 涓荤嚎

### 褰撳墠鐘舵€?

- 姝ｅ紡鍏ュ彛涓?smoke-test 璺緞宸插尯鍒?
- install / deploy / package 绗竴鐗堥鏋跺凡寤虹珛
- DesignerShell.qml 涓?RuntimeProjectScene.qml 宸插紑濮嬫寔缁媶鍒?
- 	ools/validation/ 宸叉垚涓烘寮忛獙璇佽剼鏈洰褰?
- DesignerBottomPanel 浠?DesignerShell.qml 鎻愬彇涓虹嫭绔嬬粍浠?
- DesignerCanvasToolbar **PR-BI 鏂版彁鍙?*涓虹嫭绔嬬粍浠讹紙鐢诲竷宸ュ叿鏍忕害 40 琛屽唴鑱斾唬鐮侊級

### 涓嬩竴姝?

- 缁х画鎷嗗ぇ鏂囦欢
- 缁х画鏀跺彛 QML root 杩佺Щ鏂瑰悜
- 缁х画鏀跺彛鐩綍涓庤祫婧愬綊灞?

## 7. 瀹夎 / 閮ㄧ讲 / 鎵撳寘涓荤嚎

### 褰撳墠鐘舵€?

- 榛樿 install 鍓嶇紑宸叉敹鍙?
- install 鍚庣洰褰曞凡浣滀负 Runtime 鏈夋晥楠岃瘉璺緞
- deploy 鑴氭湰宸叉帴鍏?CMake

### 涓嬩竴姝?

- 鍥哄寲 install 鍚庨獙璇佽剼鏈?
- 鎵?Windows / Linux 鎵撳寘绛栫暐
- 鎶婁氦浠橀摼杩涗竴姝ョ撼鍏ュ洖褰?

## 8. 绗竴闃舵缁勬€?MVP 鐘舵€?

### 褰撳墠鐘舵€?

- 椤圭洰宸茶繘鍏ョ涓€闃舵缁勬€?MVP 鍐插埡
- 褰撳墠 MVP 宸茶鐩栵細
  - 鎻掑叆鍗冲啓宸ョ▼
  - Inspector 瀛楁鍥炲啓宸ョ▼
  - Runtime 浼樺厛鎸夊伐绋嬪疄渚嬫覆鏌?
  - 缁撴瀯鍖?binding/action 鏈€灏忓彲鐢ㄦ墽琛岄摼
  - 姝ｅ紡鏍蜂緥宸ョ▼鍜岀粺涓€楠岃瘉鑴氭湰

### 涓嬩竴姝?

- 鎵╂洿澶氱粍浠?
- 鎵╂洿澶氬瓧娈?
- 鎵╂洿娣辨墽琛岄摼

## 9. 璁捐浠ょ墝涓庣粍浠跺簱涓荤嚎

### 褰撳墠鐘舵€?

- HyDesignTokens锛圧untime锛夊拰 HySharedDesignTokens锛堝叡浜槧灏勫眰锛夊凡寤虹珛
- Phase 1 鍩虹缁勪欢 5 涓凡钀藉湴
- Phase 2 鏂板 6 涓熀纭€缁勪欢锛圫ection Header銆丼ummary Rail Item銆丅ottom Summary Band銆丄larm Table Row銆乀oolbar Strip銆丏ata Field锛?
- 鍏变韩浠ょ墝鏄犲皠灞傛敮鎸?Designer 涓?Runtime 鍏辩敤
- **Phase BI 浠ょ墝鎵╁睍**锛氫俊鎭瘑搴?鍒嗛殧浠ょ墝锛坉ensityCompactPadding/NormalPadding/RelaxedPadding銆乨ividerHair/Soft/Opacity/Color銆乴ineHeightTight/Normal/Relaxed锛?
- **PR-BI Runtime 鎺ュ叆**锛歚IndustrialOverviewSummaryRail 鎺ュ叆 Phase2.HySectionHeader锛屾浛鎹㈡墜鍔?header 鍖哄潡

### 涓嬩竴姝?

- 缁х画鎵╁ぇ Designer 娲昏穬鍖哄潡鎺ュ叆鍏变韩浠ょ墝
- 缁х画鎵╁ぇ Runtime 娲昏穬鍖哄潡鎺ュ叆鏂颁护鐗屼綋绯?
- Phase 3 缁勪欢缁х画鎵╁厖

## 10. IEC 61499 / eclipse 4diac 闆嗘垚涓荤嚎锛堥鍩嬶級

### 褰撳墠鐘舵€?

- 宸插缓绔?docs/architecture/iec61499-4diac-integration-roadmap-v1.md 璺嚎鍥?
- 鏄庣‘浜嗕笁闃舵闆嗘垚璺嚎锛堟灦鏋勯鍩?-> 鏁版嵁鏄犲皠灞?-> 杩愯鎬侀泦鎴愶級
- 褰撳墠闃舵涓ユ牸涓嶅奖鍝嶄富绾挎帹杩?
- PR-BI 淇濇寔"閲嶈浣嗕笉绱ф€?鐘舵€侊紝鏈柊澧?4diac 鍔熻兘寮€鍙?

### 涓嬩竴姝?

- 缁х画鎸?鏋舵瀯棰勫煁"闃舵鎺ㄨ繘锛屼笉鎺ュ叆 4diac 鍔熻兘
- 绛夊緟宸ョ▼妯″瀷绋冲畾鍚庤繘鍏ョ浜岄樁娈?
- 涓嶅湪褰撳墠闃舵鍋?OPC UA 閫氫俊閫氶亾鎴?FORTE 杩愯鏃舵帴鍏?