# PR-A Designer Error Fixes

## 涓枃

### 1. 璇硶閿欒

- 浣嶇疆锛歔`src/DesignerShell.qml:82`](../../../src/DesignerShell.qml)
- 鎶ラ敊锛歚Expected token ','`
- 鍘熷洜锛歚themeAlert` 鐨勪笁鍏冭〃杈惧紡缂哄皯涓棿鏉′欢鍒嗘敮銆?- 淇锛?
```qml
readonly property color themeAlert: themeIndex === 1 ? "#ff8c42" : themeIndex === 2 ? "#ff9f43" : "#ff8a3d"
```

### 2. `index` 杩愯鏃堕敊璇?
- 浣嶇疆锛歔`src/DesignerShell.qml:1698`](../../../src/DesignerShell.qml) 闄勮繎鐨?Inspector `Repeater` delegate
- 鎶ラ敊锛歚ReferenceError: index is not defined`
- 鍘熷洜锛歞elegate 鍐呬娇鐢ㄤ簡 `index`锛屼絾娌℃湁鏄惧紡澹版槑銆?- 淇锛?
```qml
required property int index
```

璇ヤ慨澶嶅彧鏄湪 delegate 鍚堝悓涓樉寮忓０鏄?Qt 宸茬粡鎻愪緵鐨勭储寮曞€硷紝涓嶆敼鍙樹换浣曚笟鍔￠€昏緫銆?
### 3. standalone context property 缂哄け

- 浣嶇疆锛?  - [`src/DesignerShell.qml:38`](../../../src/DesignerShell.qml)
  - [`src/DesignerShell.qml:55`](../../../src/DesignerShell.qml)
- 闂锛氱洿鎺ヤ娇鐢?`qml.exe` 杩愯鏃讹紝娌℃湁 C++ 渚ф敞鍏ョ殑 `widgetFactory` 涓?`projectDocumentController` 涓婁笅鏂囧睘鎬с€?- 淇锛氬鍔犳渶灏忓洖閫€妗╋細
  - `widgetFactoryRef`
  - `projectDocumentControllerRef`

杩欎袱涓洖閫€妗╁彧鍦ㄤ笂涓嬫枃灞炴€т笉瀛樺湪鏃跺惎鐢紝浣滅敤浠呴檺锛?
- 璁?`addComponent()` 鍦?standalone 鏍￠獙妯″紡涓嬪彲浠ュ垱寤洪瑙堝璞?- 璁╀繚瀛?鎵撳紑鎸夐挳鍦?standalone 鏍￠獙妯″紡涓嬩笉浼氬洜涓哄璞＄己澶辫€岀洿鎺ユ姏寮傚父

### 4. 涓轰粈涔堜笉浼氱牬鍧忔甯?C++ 杩愯

鍥為€€妗╁啓娉曟槸鏉′欢閫夋嫨锛岃€屼笉鏄鐩栨寮忓璞★細

```qml
readonly property var widgetFactoryRef: (typeof widgetFactory !== "undefined" && widgetFactory) ? widgetFactory : ({ ... })
readonly property var projectDocumentControllerRef: (typeof projectDocumentController !== "undefined" && projectDocumentController) ? projectDocumentController : ({ ... })
```

鍥犳锛?
- 姝ｅ父 Designer 鍏ュ彛娉ㄥ叆涓婁笅鏂囧睘鎬ф椂锛屽缁堜紭鍏堜娇鐢ㄧ湡瀹?C++ 瀵硅薄銆?- standalone 鍥為€€瀵硅薄涓嶄細淇敼銆佹浛鎹€佸寘瑁呮寮忎笂涓嬫枃瀵硅薄銆?- 杩欓儴鍒嗛€昏緫鍙负 `qml.exe` 楠岃瘉鎻愪緵鏈€灏忓厹搴曪紝涓嶆敼鍙樻寮忓伐绋嬭涓恒€?
## English

### 1. Syntax Error

- Location: [`src/DesignerShell.qml:82`](../../../src/DesignerShell.qml)
- Error: `Expected token ','`
- Cause: the `themeAlert` ternary expression was missing its middle conditional branch.
- Fix:

```qml
readonly property color themeAlert: themeIndex === 1 ? "#ff8c42" : themeIndex === 2 ? "#ff9f43" : "#ff8a3d"
```

### 2. `index` Runtime Error

- Location: the Inspector `Repeater` delegate around [`src/DesignerShell.qml:1698`](../../../src/DesignerShell.qml)
- Error: `ReferenceError: index is not defined`
- Cause: the delegate used `index` without declaring it.
- Fix:

```qml
required property int index
```

This only makes the delegate contract explicit for an index value already supplied by Qt.

### 3. Missing Standalone Context Properties

- Location:
  - [`src/DesignerShell.qml:38`](../../../src/DesignerShell.qml)
  - [`src/DesignerShell.qml:55`](../../../src/DesignerShell.qml)
- Issue: when the file is run directly by `qml.exe`, the C++-injected `widgetFactory` and `projectDocumentController` context properties are not present.
- Fix: add minimal fallback shims:
  - `widgetFactoryRef`
  - `projectDocumentControllerRef`

They exist only so standalone validation can create preview items and avoid immediate context-property exceptions on save/load actions.

### 4. Why These Fixes Do Not Break the Normal C++ Runtime

The fallback shims are conditional selectors, not overrides:

```qml
readonly property var widgetFactoryRef: (typeof widgetFactory !== "undefined" && widgetFactory) ? widgetFactory : ({ ... })
readonly property var projectDocumentControllerRef: (typeof projectDocumentController !== "undefined" && projectDocumentController) ? projectDocumentController : ({ ... })
```

Therefore:

- the real C++ objects always win when the Designer is launched normally,
- the fallback objects do not mutate or wrap the real runtime objects,
- and the shim exists only to support `qml.exe` validation.

