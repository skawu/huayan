# PR-A Designer QML Validation

## 涓枃

### 楠岃瘉鐩爣

- 楠岃瘉 [`src/DesignerShell.qml`](../../../src/DesignerShell.qml) 鑳借鏈満 Qt 6.8.3 QML 宸ュ叿鐩存帴鍔犺浇銆?- 楠岃瘉 PR-A 鐨勫叚鍖?IDE 澹冲眰鍙互瀹為檯鏄剧ず锛岃€屼笉鏄彧鍋滅暀鍦ㄩ潤鎬佷唬鐮佹敼鍔ㄣ€?- 楠岃瘉 standalone 鍥為€€妗╁彧鏈嶅姟浜?`qml.exe` 鏍￠獙锛屼笉鏀瑰彉姝ｅ父 C++ 娉ㄥ叆杩愯璺緞銆?
### 宸ュ叿璺緞

- `C:\Qt\6.8.3\mingw_64\bin\qml.exe`
- `C:\Qt\6.8.3\mingw_64\bin\qmlscene.exe`
- `C:\Qt\6.8.3\mingw_64\bin\qmllint.exe`

### 鎵ц鍛戒护

鏈€缁堥€氳繃楠岃瘉鐨勫懡浠わ細

```powershell
$env:QT_QUICK_CONTROLS_STYLE='Basic'
& 'C:\Qt\6.8.3\mingw_64\bin\qml.exe' 'f:\workspace\scada\huayan\src\DesignerShell.qml'
```

鐢ㄤ簬瀹氫綅鏃╂湡閿欒鐨勮緟鍔╁懡浠わ細

```powershell
& 'C:\Qt\6.8.3\mingw_64\bin\qmlscene.exe' -platform offscreen 'file:///f:/workspace/scada/huayan/src/DesignerShell.qml'
& 'C:\Qt\6.8.3\mingw_64\bin\qmllint.exe' 'f:\workspace\scada\huayan\src\DesignerShell.qml'
```

### 楠岃瘉鐜璇存槑

- 鎿嶄綔绯荤粺锛歐indows
- Qt 鐗堟湰锛?.8.3 MinGW 64-bit
- 宸ョ▼璺緞锛歚f:\workspace\scada\huayan`
- 楠岃瘉瀵硅薄锛歈ML 澹冲眰锛屼笉缂栬瘧瀹屾暣 C++ 宸ョ▼

### 涓轰粈涔堥渶瑕?`QT_QUICK_CONTROLS_STYLE=Basic`

褰撳墠 Designer 澹冲眰瀵?`Button`銆乣ComboBox`銆乣TextField` 绛夋帶浠跺仛浜嗘槑纭殑 `background`銆乣contentItem`銆乣indicator` 鑷畾涔夈€傚湪榛樿鍘熺敓 style 涓嬶紝Qt 浼氭彁绀哄綋鍓?style 涓嶆敮鎸佽繖浜涜嚜瀹氫箟锛屽鑷撮獙璇佹棩蹇楁贩鍏ュぇ閲忎笌澹冲眰缁撴瀯鏃犲叧鐨?style 鍣煶銆?
璁剧疆 `QT_QUICK_CONTROLS_STYLE=Basic` 鐨勭洰鐨勪笉鏄敼鍙樹骇鍝佽涓猴紝鑰屾槸璁?Qt Quick Controls 浣跨敤瀹樻柟鏀寔鑷畾涔夊瑙傜殑闈炲師鐢?style锛屼粠鑰屽噯纭獙璇侊細

- QML 鏄惁鑳芥甯稿姞杞?- 瀵硅薄鏄惁鑳芥甯稿垱寤?- 澹冲眰甯冨眬鏄惁鑳藉疄闄呮樉绀?- 鏄惁浠嶆湁鐪熷疄杩愯鏃堕敊璇?
### 鏈€缁堢粨鏋?
- `DesignerShell.qml` 鍙互琚?`qml.exe` 鐩存帴鍔犺浇銆?- 鏈€缁堥獙璇佸懡浠よ繍琛屽悗锛岀獥鍙ｈ繘鍏ヨ繍琛岀姸鎬侊紝`stdout` 鍜?`stderr` 鍧囦负绌恒€?- 鐩稿叧閿欒淇璁板綍瑙?[`designer-error-fixes.md`](designer-error-fixes.md)銆?- 鏈瀹為檯杩愯鎴浘宸叉彁浜ゅ埌褰撳墠鐩綍銆?
## English

### Validation Target

- Verify that [`src/DesignerShell.qml`](../../../src/DesignerShell.qml) can be loaded directly by the local Qt 6.8.3 QML tool.
- Verify that the PR-A six-zone IDE shell is actually runnable and visible, not just statically edited.
- Verify that the standalone fallback shims exist only for `qml.exe` validation and do not alter the normal C++-injected runtime path.

### Tool Path

- `C:\Qt\6.8.3\mingw_64\bin\qml.exe`
- `C:\Qt\6.8.3\mingw_64\bin\qmlscene.exe`
- `C:\Qt\6.8.3\mingw_64\bin\qmllint.exe`

### Commands

Final successful validation command:

```powershell
$env:QT_QUICK_CONTROLS_STYLE='Basic'
& 'C:\Qt\6.8.3\mingw_64\bin\qml.exe' 'f:\workspace\scada\huayan\src\DesignerShell.qml'
```

Auxiliary commands used to diagnose earlier failures:

```powershell
& 'C:\Qt\6.8.3\mingw_64\bin\qmlscene.exe' -platform offscreen 'file:///f:/workspace/scada/huayan/src/DesignerShell.qml'
& 'C:\Qt\6.8.3\mingw_64\bin\qmllint.exe' 'f:\workspace\scada\huayan\src\DesignerShell.qml'
```

### Environment

- OS: Windows
- Qt: 6.8.3 MinGW 64-bit
- Workspace: `f:\workspace\scada\huayan`
- Scope: QML shell validation only, without building the full C++ application

### Why `QT_QUICK_CONTROLS_STYLE=Basic` Was Required

The current Designer shell explicitly customizes `background`, `contentItem`, and `indicator` on several Qt Quick Controls. Under the default native style, Qt emits style-support warnings that are unrelated to the structural validity of the PR-A shell.

Using `QT_QUICK_CONTROLS_STYLE=Basic` keeps the validation focused on actual shell correctness:

- whether the QML loads,
- whether objects are created,
- whether the shell layout is displayed,
- and whether any real runtime errors remain.

### Final Result

- `DesignerShell.qml` loads directly through `qml.exe`.
- The final validation run entered the running state with empty `stdout` and `stderr`.
- Detailed fixes are documented in [`designer-error-fixes.md`](designer-error-fixes.md).
- The four validation screenshots are committed in this directory.

