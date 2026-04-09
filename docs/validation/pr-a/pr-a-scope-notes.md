# PR-A Scope Notes

## 涓枃

### 1. PR-A 鍘熺洰鏍?
PR-A 鐨勫師鐩爣鏄?Designer 绾?UI 鏋舵瀯閲嶆瀯锛屼篃灏辨槸鎶?[`src/DesignerShell.qml`](../../../src/DesignerShell.qml) 浠庡亸浜у搧灞曠ず鐨勫伐涓氬ぇ灞忓澹筹紝閲嶆瀯鎴愭洿鎺ヨ繎 IDE 鐨勫叚鍖哄伐浣滃彴锛?
- 椤舵爮鏀剁缉
- 宸︿晶 `Activity Bar + Sidebar`
- 涓ぎ `Tabs + Canvas Toolbar + Canvas + Bottom Panel`
- 鍙充晶 Inspector 鏀跺彛涓轰笓涓氭鏌ュ櫒甯冨眬

### 2. 鏈疆瀹為檯鏀瑰姩

鏈疆瀹為檯鏀瑰姩鍖呮嫭锛?
- 鍏尯甯冨眬閲嶆瀯
- 椤堕儴銆佷晶杈广€佸簳閮ㄣ€両nspector 鐨勮瑙変笌缁撴瀯閲嶆帓
- standalone QML validation 鎵€闇€鐨勬渶灏忓洖閫€妗?- 涓鸿 PR-A 鑳藉疄闄呰繍琛岃€岃ˉ鐨勮娉曞拰 delegate 杩愯鏃堕敊璇慨澶?
### 3. 鍝簺鏀瑰姩灞炰簬鈥滀负浜嗚 PR-A 鑳借繍琛岃€屽繀椤诲仛鐨勪慨澶嶁€?
浠ヤ笅鏀瑰姩灞炰簬杩愯淇锛屼笉灞炰簬鍔熻兘鎵╁紶锛?
- `themeAlert` 涓夊厓琛ㄨ揪寮忚娉曚慨澶?- Inspector `Repeater` delegate 澧炲姞 `required property int index`
- `widgetFactoryRef` 鍥為€€妗?- `projectDocumentControllerRef` 鍥為€€妗?
杩欎簺鏀瑰姩鐨勭洰鐨勯兘鏄 `qml.exe` 鑳界洿鎺ュ姞杞?Designer 澹冲眰骞跺畬鎴愬疄闄呴獙璇併€?
### 4. 鍝簺鍐呭宸茬粡寮€濮嬭Е纰?PR-B 鎴栧悗缁樁娈?
`projectTags` 鐩稿叧 Inspector 鍖哄潡宸茬粡杞诲井瓒婅繃浜?PR-A 鐨勨€滅函 UI 鏋舵瀯閲嶆瀯鈥濊竟鐣屻€傚畠娑夊強锛?
- `projectTags`
- `selectedProjectTagIndex`
- tag 鍒楄〃閫夋嫨
- tag 鏄庣粏缂栬緫瀛楁

杩欎簺鍐呭宸茬粡涓嶅彧鏄３灞傜粨鏋勯棶棰橈紝鑰屾槸鍏蜂綋缂栬緫鑳藉姏鍜?Inspector 鏁版嵁琛屼负銆?
### 5. 鏄惁鍦?PR-A 涓紩鍏ヤ簡棰濆鑼冨洿

鏄紝寮曞叆浜嗛澶栬寖鍥淬€傛渶鏄庢樉鐨勫氨鏄?`projectTags / tag inspector` 鐩稿叧 UI銆?
### 6. 杩欎簺棰濆鑼冨洿鏄惁搴旇淇濈暀

鏄庣‘缁撹锛?
- `projectTags` Inspector 鍖哄潡涓嶅睘浜?PR-A 鐨勭函 UI 鏋舵瀯閲嶆瀯鑼冨洿銆?- 杩欐鎶婂畠涓€璧峰甫杩涙潵锛屾槸鍥犱负 PR-A 閲嶆瀯鏃剁洿鎺ユ部鐢ㄤ簡褰撴椂娲诲姩 Designer 澹冲眰閲屽凡缁忓瓨鍦ㄧ殑 Inspector 鍐呭锛屾病鏈夊厛鎶婄粨鏋勯噸鏋勪笌缂栬緫鍣ㄧ粏鑺傚仛涓ユ牸鎷嗗垎銆?- 褰撳墠寤鸿鏄€滀繚鐣欙紝浣嗗喕缁撯€濓紝涓嶅湪 PR-A 鍐嶇户缁墿灞曞畠銆?
鍘熷洜鏄細

- 鐜板湪鍐嶅洖閫€瀹冿紝浼氬啀娆℃壈鍔ㄥ凡缁忛獙璇侀€氳繃鐨勫３灞傜粨鏋勩€?- 瀹冪洰鍓嶆病鏈夐樆鏂?PR-A 鐨?UI 鏋舵瀯楠屾敹銆?- 浣嗗悗缁瘎瀹″繀椤绘妸瀹冩槑纭涓鸿寖鍥村亸绉伙紝涓嶈兘鎶婅繖閮ㄥ垎褰撴垚 PR-A 鐨勬牳蹇冧氦浠樻垚鏋溿€?
濡傛灉鍚庣画闇€瑕佹洿涓ユ牸鐨勯樁娈甸殧绂伙紝搴斿湪涓撻棬鐨?Inspector/Tag 缂栬緫闃舵鍐嶅仛鏁寸悊锛岃€屼笉鏄湪 PR-A 閲岀户缁墿寮犮€?
## English

### 1. Original Goal of PR-A

The original goal of PR-A was a pure Designer UI architecture refactor: convert [`src/DesignerShell.qml`](../../../src/DesignerShell.qml) from a product-style industrial dashboard shell into a six-zone IDE-like workspace.

### 2. What Was Actually Changed

The actual changes included:

- the six-zone shell refactor,
- the top/left/center/right/bottom layout reorganization,
- the minimal standalone validation shims,
- and the syntax/runtime fixes required to make the shell actually runnable.

### 3. What Was Strictly Required to Make PR-A Runnable

The following changes were necessary runtime fixes rather than feature expansion:

- the `themeAlert` ternary syntax fix,
- adding `required property int index` in the Inspector delegate,
- the `widgetFactoryRef` fallback shim,
- the `projectDocumentControllerRef` fallback shim.

### 4. What Already Touches PR-B or Later Phases

The `projectTags` Inspector area already crosses the boundary of a pure UI shell refactor. It introduces concrete editing behavior and inspector data handling, not just shell architecture.

### 5. Was Extra Scope Introduced in PR-A

Yes. The clearest example is the `projectTags / tag inspector` UI.

### 6. Keep or Split/Revert

Explicit conclusion:

- The `projectTags` Inspector block is not part of PR-A's pure UI architecture scope.
- It was carried into PR-A because the refactor reused the active Designer shell state instead of first separating shell architecture from editor-detail logic.
- The recommendation is to keep it in place for now, but freeze it and treat it as scope drift rather than a core PR-A deliverable.

If stricter stage isolation is required later, this area should be cleaned up in a dedicated Inspector/Tag-editing pass, not by expanding PR-A further.

