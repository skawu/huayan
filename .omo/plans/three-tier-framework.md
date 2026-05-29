# Plan 2: 涓夊眰鍦烘櫙妗嗘灦瀹炴柦

## TL;DR

> **Quick Summary**: 鍩轰簬 `scenario-three-tier-framework.md` 鐨勪笁灞備綋绯伙紝濉ˉ褰撳墠浠ｇ爜搴撲笌妗嗘灦瀹氫箟涔嬮棿鐨勫叏閮ㄥ樊璺濄€傛牳蹇冨伐浣滐細鍒涘缓 coal-mining/ 琛屼笟鐩綍缁撴瀯 鈫?瀹氫箟 Industrial Design System 鍜?Industrial Components 缁勪欢鐩綍瑙勮寖 鈫?瀹炵幇鍩虹 QML 缁勪欢搴?鈫?璁捐 SceneGraph 鍦烘櫙鐢熸垚鏈哄埗 鈫?闆嗘垚鐜版湁 .hy 鍩虹嚎銆?
>
> **Deliverables**:
> - `examples/projects/industry/coal-mining/` 瀹屾暣鐩綍缁撴瀯锛?涓瓙鍦烘櫙锛?
> - 鍓╀綑琛屼笟瀛愬満鏅?skeleton锛坰teel/chemical/water/transportation锛?
> - 姣忎釜瀛愬満鏅殑 README.md锛堝満鏅鏄?tags+椤甸潰杈圭晫锛? checklist.md锛堥獙璇侀」锛?
> - Industrial Design System QML 缁勪欢搴擄紙Button/Panel/Card/Table/Trend/AlarmBar/MetricCard/SummaryStrip锛?
> - Industrial Components QML 缁勪欢搴擄紙Pump/Valve/Motor/Belt/Camera/PipeAnimation/Tank锛?
> - StateExpression QML 鐘舵€佺郴缁燂紙杩愯/鍋滄/鍛婅/绂荤嚎/鏁版嵁杩囨湡锛?
> - SceneGraph 鍦烘櫙鐢熸垚鏈哄埗锛堝満鏅ā鏉垮畾涔?鈫?Runtime 瀹炰緥鍖栵級
> - 鐜版湁 6 涓?.hy 鍩虹嚎鏂囦欢閾炬帴鍒版柊琛屼笟鐩綍
>
> **Estimated Effort**: Large锛?4 涓换鍔★紝4 涓?Wave锛?
> **Parallel Execution**: YES - 3-5 涓苟琛屾瘡缁?
> **Critical Path**: Task 1 鈫?Task 6 鈫?Task 10 鈫?Task 12 鈫?F1-F4

---

## Context

### Original Request
鐢ㄦ埛瀹屾垚鏂囨。娌荤悊鍜?Coding Agent 鑳藉姏娌荤悊鍚庯紝鎻愬嚭涓変釜鏂伴渶姹備箣涓€锛?
> **闇€姹?3**: 鍒嗘瀽涓夊眰鍦烘櫙妗嗘灦骞惰鍒掕惤鍦?鈥斺€?鍩轰簬 `scenario-three-tier-framework.md`锛?72琛岋級瀹氫箟鐨勪笁灞備綋绯伙紙閮ㄧ讲灞?/ 琛屼笟灞?/ 骞冲彴鑳藉姏灞傦級锛岃鍒掍粠褰撳墠浠ｇ爜搴撶姸鎬佸埌妗嗘灦瀹氫箟鐩爣鐘舵€佺殑钀藉湴璺緞銆?

### Interview Summary
**Key Decisions**:
- P0 鐓ょ熆鍏堣锛氭鏋舵槑纭?鐓ょ熆鍏堝仛娣憋紝鍐嶆í鍚戞墿灞?锛屾湰璁″垝鑱氱劍 P0 鐭夸笟鍦烘櫙
- 鐩綍鍏堣锛氬厛寤哄畬鏁寸殑琛屼笟鍦烘櫙鐩綍缁撴瀯锛圧EADME + checklist锛夛紝鍐嶅仛 QML 缁勪欢
- 澶嶇敤浼樺厛锛氬伐涓氱粍浠舵彁鐐间负 shared QML锛屼笉鍐欏湪鍗曚釜 .hy 涓?
- 鍩虹嚎琛旀帴锛氬凡鏈?6 涓?.hy 鍩虹嚎鏂囦欢锛坈onveyor-line-monitoring.hy 绛夛級椤婚摼鎺ュ埌鏂扮洰褰?
- 涓嶈鐩栵細AlarmState銆乀rendService銆乂ideo Fusion 鏈樁娈典笉瀹炵幇锛堝睘 V1.1+锛?

**Research Findings**:
- coal-mining/ 鐩綍锛?*瀹屽叏涓嶅瓨鍦?*锛圧EADME.md 涓彁鍙婄粨鏋勪絾鏈垱寤猴級
- 鍏朵粬琛屼笟鐩綍锛歱ower-grid/ / energy-management/ / oil-gas/ / security/ / factory/ 鍧囦负绌虹洰褰?
- steel/ / chemical/ / water/ / transportation/锛氱洰褰曞畬鍏ㄤ笉瀛樺湪
- Industrial Design System QML锛?*涓嶅瓨鍦?*锛堟鏋跺畾涔?Button/Panel/Card/Table/Trend/AlarmBar 绛夛級
- Industrial Components QML锛?*涓嶅瓨鍦?*锛堟鏋跺畾涔?Pump/Valve/Motor/Belt/Camera 绛夛級
- StateExpression 鐘舵€佺郴缁燂細**涓嶅瓨鍦?*锛堟鏋跺畾涔?running/stopped/alarm/offline 绛夌姸鎬佽〃杈撅級
- SceneGraph锛?*涓嶅瓨鍦?*锛堟鏋跺畾涔夌殑"宸ヤ笟鍦烘櫙浣滀负杩愯妯″瀷"鏈哄埗鏈疄鐜帮級
- .hy 鍩虹嚎锛? 涓枃浠跺湪 `examples/projects/v1/scenarios/` 涓嬶紝鍏朵腑 4 涓洿鎺ュ搴旂叅鐭垮瓙鍦烘櫙

### Metis Review
Metis 宸插湪 Plan 1 闃舵瀹屾垚鍜ㄨ銆傛湰璁″垝鏄嫭绔嬬殑绗簩宸ヤ綔娴侊紝鏍稿績闂宸查€氳繃涓婅堪璋冩煡瑕嗙洊銆?

---

## Work Objectives

### Core Objective
瀹炵幇涓夊眰鍦烘櫙妗嗘灦瀹氫箟鐨?P0 鐓ょ熆鍦烘櫙鍩虹锛屽寘鎷細琛屼笟鐩綍缁撴瀯銆佸満鏅鏍兼枃妗ｃ€両ndustrial Design System 鍜?Industrial Components QML 缁勪欢搴撱€丼ceneGraph 鍦烘櫙鐢熸垚鏈哄埗闆忓舰锛屽苟灏嗙幇鏈?6 涓?.hy 鍩虹嚎閾炬帴鍒版柊缁撴瀯涓€?

### Concrete Deliverables
- `examples/projects/industry/coal-mining/` 瀹屾暣鐩綍锛?涓瓙鍦烘櫙 脳 README + checklist + assets/ + docs/锛?
- `examples/projects/industry/{steel,chemical,water,transportation}/` skeleton 鐩綍
- `docs/01-product/industrial-design-system-catalog.md` 鈥?IDS 缁勪欢鐩綍瑙勮寖
- `docs/01-product/industrial-components-catalog.md` 鈥?宸ヤ笟缁勪欢鐩綍瑙勮寖
- `docs/01-product/scene-graph-architecture.md` 鈥?SceneGraph 鏋舵瀯璁捐
- `src/IndustrialDesignSystem/` 鈥?IDS QML 缁勪欢搴擄紙8+ 缁勪欢锛?
- `src/IndustrialComponents/` 鈥?宸ヤ笟缁勪欢 QML 搴擄紙7+ 缁勪欢锛?
- `src/StateExpression/` 鈥?鐘舵€佽〃杈?QML 绯荤粺
- 6 涓?.hy 鍩虹嚎鍦?industry 鐩綍涓殑绗﹀彿閾炬帴鎴栧紩鐢?

### Definition of Done
- [x] coal-mining/ 7 涓瓙鍦烘櫙鐩綍鍏ㄩ儴鍖呭惈 README.md 鍜?checklist.md
- [x] 4 涓柊澧炶涓氱洰褰曞叏閮ㄥ寘鍚?README.md
- [x] IDS 鍜?Industrial Components 缁勪欢鐩綍瑙勮寖鏂囨。宸插垱寤?
- [x] SceneGraph 鏋舵瀯璁捐鏂囨。宸插垱寤?
- [x] 8 涓?IDS QML 缁勪欢鍏ㄩ儴瀹炵幇涓斿彲閫氳繃 Qt 6.8 QML 寮曟搸鍔犺浇
- [x] 7 涓?Industrial Components QML 缁勪欢鍏ㄩ儴瀹炵幇涓斿彲鍔犺浇
- [x] StateExpression 瑕嗙洊 5 绉嶇姸鎬侊紙杩愯/鍋滄/鍛婅/绂荤嚎/鏁版嵁杩囨湡锛?
- [x] 6 涓?.hy 鍩虹嚎宸查摼鎺ュ埌 industry/ 鐩綍缁撴瀯涓?

### Must Have
- coal-mining/ 鐩綍缁撴瀯蹇呴』涓?README.md 涓畾涔夌殑 7 涓瓙鍦烘櫙瀹屽叏涓€鑷?
- 姣忎釜 README.md 蹇呴』鍖呭惈锛氬満鏅鏄庛€乼ags 娓呭崟銆侀〉闈㈣竟鐣屽畾涔?
- 姣忎釜 checklist.md 蹇呴』鍖呭惈鍙獙璇佺殑楠屾敹椤?
- QML 缁勪欢蹇呴』绗﹀悎 Qt 6.8/CMake 鐨勬瀯寤虹郴缁熻鍒?
- 鏂?.qml 鏂囦欢蹇呴』鍦?`resources.qrc` 鎴?`qmldir` 涓敞鍐?
- 蹇呴』閬靛畧璁捐绾︽潫锛氱姝㈢鎶€椋?澶ф暟鎹/澶у睆椋?SaaS 椋?

### Must NOT Have (Guardrails)
- 涓嶄慨鏀圭幇鏈?v1/.hy 鍩虹嚎鏂囦欢
- 涓嶅疄鐜板叏鍔熻兘 AlarmState 寮曟搸锛堜粎瀹氫箟鐘舵€佽〃杈捐瑙夊眰锛?
- 涓嶅疄鐜?TrendService 寮曟搸锛堜粎瀹氫箟瓒嬪娍灞曠ず缁勪欢锛?
- 涓嶈Е鍙?V2.x 鑳藉姏锛堟祦濯掍綋/VoIP/璋冨害绯荤粺锛?
- 涓嶅垹闄ゆ垨淇敼 `.agents/` 涓嬩换浣曟枃浠?
- 涓嶅紩鍏?GPL-only 鎴?Commercial-only 渚濊禆
- 涓嶅垱寤?鎶€鏈?Demo 椋庢牸"鐨勭畝鍗曞嚑浣曞浘褰㈢粍浠?

---

## Verification Strategy

> **ZERO HUMAN INTERVENTION** 鈥?ALL verification is agent-executed.

### Test Decision
- **Infrastructure exists**: YES锛圕Make + CTest锛?
- **Automated tests**: 涓嶉€傜敤锛圦ML 缁勪欢楠岃瘉閫氳繃缂栬瘧+鍔犺浇娴嬭瘯锛?
- **楠岃瘉鏂规硶**: QML 寮曟搸鍔犺浇娴嬭瘯 + Visual inspection锛堟埅鍥撅級

### QA Policy
Every task MUST include agent-executed QA scenarios. Evidence saved to `.omo/evidence/task-{N}-{scenario-slug}.{ext}`.

- **QML 缁勪欢**: 浣跨敤 `qmlscene` 鎴?`qt6/qml` 杩愯鏃跺姞杞界粍浠跺苟鎴浘
- **鐩綍缁撴瀯**: 浣跨敤 `Get-ChildItem` 楠岃瘉鐩綍瀛樺湪
- **鏂囨。**: 浣跨敤 `Get-Content` + regex 楠岃瘉蹇呴渶绔犺妭瀛樺湪

---

## Execution Strategy

### Parallel Execution Waves

```
Wave 1 (Foundation - 4 tasks, PARALLEL):
鈹溾攢鈹€ Task 1: 鍒涘缓 coal-mining/ 鐩綍缁撴瀯 + README + checklist [quick]
鈹溾攢鈹€ Task 2: 鍒涘缓鍓╀綑琛屼笟瀛愬満鏅?skeleton [quick]
鈹溾攢鈹€ Task 3: 瀹氫箟 Industrial Design System 缁勪欢鐩綍瑙勮寖 [deep]
鈹斺攢鈹€ Task 4: 瀹氫箟 Industrial Components 缁勪欢鐩綍瑙勮寖 [deep]

Wave 2 (Architecture - 3 tasks, PARALLEL):
鈹溾攢鈹€ Task 5: 璁捐 SceneGraph 鏋舵瀯 [deep]
鈹溾攢鈹€ Task 6: 璁捐 StateExpression 鐘舵€佽〃杈捐鑼?[deep]
鈹斺攢鈹€ Task 7: 瀹炵幇 IDS 鍩虹 QML 缁勪欢搴?[visual-engineering]

Wave 3 (Components - 4 tasks, PARALLEL):
鈹溾攢鈹€ Task 8: 瀹炵幇 IDS 鏁版嵁灞曠ず QML 缁勪欢 [visual-engineering]
鈹溾攢鈹€ Task 9: 瀹炵幇 Industrial Components batch A [visual-engineering]
鈹溾攢鈹€ Task 10: 瀹炵幇 Industrial Components batch B [visual-engineering]
鈹斺攢鈹€ Task 11: 瀹炵幇 StateExpression QML 鐘舵€佺郴缁?[visual-engineering]

Wave 4 (Integration - 3 tasks, sequential dependencies):
鈹溾攢鈹€ Task 12: 閾炬帴鐜版湁 .hy 鍩虹嚎鍒版柊琛屼笟鐩綍 [quick]
鈹溾攢鈹€ Task 13: 瀹炵幇 SceneGraph 鍦烘櫙婵€娲诲師鍨?[deep]
鈹斺攢鈹€ Task 14: 鍒涘缓 belt-conveyor 瀹屾暣宸ヤ笟鍦烘櫙 [visual-engineering]

Wave FINAL (Verification - 4 parallel reviews):
鈹溾攢鈹€ Task F1: 璁″垝鍚堣瀹¤ (oracle)
鈹溾攢鈹€ Task F2: 浠ｇ爜璐ㄩ噺瀹℃煡 (unspecified-high)
鈹溾攢鈹€ Task F3: 鐪熷疄 QA 鎵ц (unspecified-high + qmlskill)
鈹斺攢鈹€ Task F4: 鑼冨洿蹇犺瘹搴︽鏌?(deep)

Critical Path: T1 鈫?T5 鈫?T7 鈫?T8 鈫?T12 鈫?T14 鈫?F1-F4 鈫?user okay
Parallel Speedup: ~65% faster than sequential
Max Concurrent: 4 (Waves 1 & 3)
```

### Dependency Matrix
- **1**: 鈥?T3, 5
- **2**: 鈥?T3, 5
- **3**: 鈥?5, 7
- **4**: 鈥?5, 9, 10
- **5**: 1, 2, 3 鈥?T13
- **6**: 3, 4 鈥?T11, 13
- **7**: 3, 6 鈥?T8, 13
- **8**: 7 鈥?T14
- **9**: 4, 6 鈥?T14
- **10**: 4, 6 鈥?T14
- **11**: 6 鈥?T13, 14
- **12**: 1 鈥?F1, F4
- **13**: 5, 6, 7, 11 鈥?F1, F2, F3
- **14**: 8, 9, 10, 11, 12, 13 鈥?F1, F4

---

## TODOs

- [x] 1. 鍒涘缓 coal-mining/ 鐩綍缁撴瀯 + 7 涓瓙鍦烘櫙 README + checklist.md

  **What to do**:
  - 鍒涘缓 `examples/projects/industry/coal-mining/` 鍙?7 涓瓙鍦烘櫙鐩綍锛?
    - `fully-mechanized/`锛堢患閲囧伐浣滈潰锛?
    - `driving/`锛堢患鎺樺伐浣滈潰锛?
    - `belt-conveyor/`锛堜富杩愮毊甯︼級
    - `pump-station/`锛堟帓姘存车鎴匡級
    - `air-compressor/`锛堝帇椋庢満鎴匡級
    - `power-supply/`锛堜緵鐢电瀹わ級
    - `ventilation-gas/`锛堥€氶鐡︽柉锛?
  - 姣忎釜瀛愬満鏅垱寤?README.md锛堟牸寮忚 industry/README.md 妯℃澘瑕佹眰锛夛細
    - 鍦烘櫙璇存槑锛堜腑鏂囷紝2-3鍙ユ弿杩拌宸ヤ笟鍦烘櫙鐨勭敤閫斿拰鑼冨洿锛?
    - Tag 娓呭崟锛堝叧閿暟鎹偣鍚嶇О銆佺被鍨嬨€佸崟浣嶏級
    - 椤甸潰杈圭晫瀹氫箟锛堢敾闈㈠竷灞€銆佷富瑙嗚鍖哄煙銆佹暟鎹潰鏉垮垎甯冿級
  - 姣忎釜瀛愬満鏅垱寤?checklist.md锛堝彲楠岃瘉楠屾敹椤癸級锛?
    - 鏁版嵁娴侀獙璇侀」锛坱ag 鍊兼洿鏂伴鐜囥€佽寖鍥达級
    - 浜嬩欢娴侀獙璇侀」锛堝憡璀﹁Е鍙戙€佸姩浣滃搷搴旓級
    - 瑙嗚楠岃瘉椤癸紙缁勪欢娓叉煋銆佺姸鎬佽〃杈撅級
    - 浜や粯鐗╂鏌ラ」锛堟枃妗ｅ畬鏁淬€佽祫浜ц矾寰勬纭級
  - 姣忎釜瀛愬満鏅垱寤?`assets/` 鍜?`docs/` 绌虹洰褰曚綔涓哄崰浣?

  **Must NOT do**:
  - 涓嶅湪姝ら樁娈靛垱寤?.hy 宸ョ▼鏂囦欢锛堜粎鐩綍 + README + checklist锛?
  - 涓嶅鍒剁幇鏈?v1/.hy 鍩虹嚎鍒版柊鐩綍锛圱ask 12 璐熻矗閾炬帴锛?

  **Recommended Agent Profile**:
  - **Category**: `quick`
    - Reason: 鐩綍鍒涘缓 + 鏂囨。濉厖锛屾爣鍑嗗寲鎿嶄綔锛屾棤闇€澶嶆潅鍐崇瓥
  - **Skills**: 鏃犵壒娈?Skills 闇€姹?
  - **Skills Evaluated but Omitted**: N/A

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 1锛坵ith Tasks 2, 3, 4锛?
  - **Blocks**: Tasks 3, 5
  - **Blocked By**: None

  **References**:
  - `examples/projects/industry/README.md:44-63` 鈥?鐩綍缁撴瀯妯℃澘鍜屽懡鍚嶈鍒?
  - `docs/01-product/scenario-three-tier-framework.md:89-140` 鈥?鐓ょ熆 7 瀛愬満鏅畾涔夛紙缂栧彿 CM-01 鍒?CM-07锛?
  - `docs/01-product/scenario-three-tier-framework.md:306-314` 鈥?鍦烘櫙璧勪骇缁撴瀯妯℃澘

  **Acceptance Criteria**:
  - [x] `Get-ChildItem -Path "examples/projects/industry/coal-mining" -Directory | Measure-Object | % { $_.Count -eq 7 }` 鈫?TRUE
  - [x] 鎵€鏈?7 涓瓙鍦烘櫙鐩綍瀛樺湪 README.md 涓?鈮?1KB
  - [x] 鎵€鏈?7 涓瓙鍦烘櫙鐩綍瀛樺湪 checklist.md 涓?鈮?500B
  - [x] 鎵€鏈夊瓙鍦烘櫙瀛樺湪 assets/ 鍜?docs/ 鐩綍

  **QA Scenarios**:
  ```
  Scenario: 楠岃瘉 coal-mining/ 鐩綍缁撴瀯瀹屾暣
    Tool: Bash锛坕nteractive_bash锛?
    Preconditions: 鏃?
    Steps:
      1. `Get-ChildItem -Path "examples/projects/industry/coal-mining" -Directory | Select-Object Name`
      2. 棰勬湡杈撳嚭鍖呭惈 7 涓悕瀛楋細fully-mechanized, driving, belt-conveyor, pump-station, air-compressor, power-supply, ventilation-gas
      3. 瀵规瘡涓瓙鐩綍锛歚Test-Path "examples/projects/industry/coal-mining/$name/README.md"` 鈫?True
      4. 瀵规瘡涓瓙鐩綍锛歚Test-Path "examples/projects/industry/coal-mining/$name/checklist.md"` 鈫?True
      5. 瀵规瘡涓瓙鐩綍锛歚Test-Path "examples/projects/industry/coal-mining/$name/assets"` 鈫?True
      6. 瀵规瘡涓瓙鐩綍锛歚Test-Path "examples/projects/industry/coal-mining/$name/docs"` 鈫?True
    Expected Result: 鎵€鏈夋鏌ラ€氳繃
    Evidence: .omo/evidence/task-1-coal-mining-dirs.txt
  ```

- [x] 2. 鍒涘缓鍓╀綑琛屼笟瀛愬満鏅?skeleton

  **What to do**:
  - 鍒涘缓 4 涓柊琛屼笟鐩綍鍙婂瓙鍦烘櫙 skeleton锛?
    - `examples/projects/industry/steel/rolling-monitoring/`锛堣涧绾跨洃鎺э級
    - `examples/projects/industry/chemical/reactor-monitoring/`锛堝弽搴旈嚋鐩戞帶锛?
    - `examples/projects/industry/water/water-treatment/`锛堟按澶勭悊鐩戞帶锛?
    - `examples/projects/industry/transportation/tunnel-monitoring/`锛堥毀閬撶洃鎺э級
  - 姣忎釜鍒涘缓 README.md锛堝満鏅鏄?+ tags + 椤甸潰杈圭晫锛孭2 绾у埆鍙畝鍖栵級
  - 姣忎釜鍒涘缓 `assets/` 鍜?`docs/` 绌虹洰褰?

  **Must NOT do**:
  - 涓嶇粰 P2 琛屼笟鍒涘缓 checklist.md锛堜繚鎸?P2 楠ㄦ灦锛?
  - 涓嶄慨鏀圭幇鏈夌┖鐩綍锛坧ower-grid/energy-management/oil-gas/security/factory锛?

  **Recommended Agent Profile**:
  - **Category**: `quick`
    - Reason: 鏍囧噯 skeleton 鍒涘缓
  - **Skills**: 鏃?

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 1锛坵ith Tasks 1, 3, 4锛?
  - **Blocks**: Tasks 3, 5
  - **Blocked By**: None

  **References**:
  - `examples/projects/industry/README.md` 鈥?琛屼笟鐩綍缁撴瀯瀹氫箟
  - `docs/01-product/scenario-three-tier-framework.md:163-174` 鈥?閽㈤搧/鍏朵粬琛屼笟瀹氫箟

  **Acceptance Criteria**:
  - [x] 4 涓柊琛屼笟鐩綍 + 瀛愬満鏅洰褰曞叏閮ㄥ瓨鍦?
  - [x] 姣忎釜鍖呭惈 README.md 鈮?500B
  - [x] 姣忎釜鍖呭惈 assets/ 鍜?docs/ 鐩綍

  **QA Scenarios**:
  ```
  Scenario: 楠岃瘉鏂板琛屼笟鐩綍
    Tool: Bash
    Steps:
      1. 瀵?steel/chemical/water/transportation 鍚勮涓氾細
         Test-Path "examples/projects/industry/$industry/*/README.md" 鈫?True
    Expected Result: 4 涓涓氬叏閮ㄩ獙璇侀€氳繃
    Evidence: .omo/evidence/task-2-industry-skeletons.txt
  ```

- [x] 3. 瀹氫箟 Industrial Design System 缁勪欢鐩綍瑙勮寖

  **What to do**:
  - 鍒涘缓 `docs/01-product/industrial-design-system-catalog.md`
  - 瀹氫箟浠ヤ笅缁勪欢瑙勮寖锛屾瘡涓寘鍚細缁勪欢鍚嶇О锛圚yXxx.qml锛夈€佸姛鑳芥弿杩般€丳rops 鎺ュ彛銆佺姸鎬佽鐩栥€佷娇鐢ㄧず渚嬶細
    - HyButton锛堝伐涓氭寜閽細姝ｅ父/hover/鎸変笅/绂佺敤/鍔犺浇涓級
    - HyPanel锛堥潰鏉垮鍣細鏍囬鏍?鍐呭鍖?鐘舵€佽竟妗嗭級
    - HyCard锛堟暟鎹崱鐗囷細鏍囬+涓诲€?鍗曚綅+瓒嬪娍灏忓浘+鐘舵€佹潯锛?
    - HyTable锛堝伐涓氭暟鎹〃锛氳鏍峰紡+鐘舵€佽壊+鍐荤粨鍒?铏氭嫙婊氬姩锛?
    - HyTrend锛堟椂搴忚秼鍔垮浘锛氱嚎鍥?鏌卞浘+鍖洪棿+娓告爣+鍘嗗彶鍥炴斁锛?
    - HyAlarmBar锛堝憡璀︽潯锛氱骇鍒壊+闂儊+纭/闈欓煶/鎭㈠锛?
    - HyMetricCard锛堟寚鏍囧崱锛氬ぇ鍙锋暟瀛?瓒嬪娍绠ご+鐘舵€佽儗鏅級
    - HySummaryStrip锛堟瑙堟潯锛氭按骞虫帓鍒楀叧閿寚鏍?鐘舵€佺偣锛?
  - 姣忎釜缁勪欢娉ㄦ槑瀵瑰簲鐨勬鏋惰姹傛潵婧?
  - 瀹氫箟 QML 鎺ュ彛瑙勮寖锛堝睘鎬у懡鍚嶃€佷俊鍙峰懡鍚嶃€佺姸鎬佹灇涓撅級

  **Must NOT do**:
  - 涓嶅湪姝ら樁娈靛垱寤?.qml 鏂囦欢锛圱ask 7-8 璐熻矗瀹炵幇锛?
  - 涓嶅畾涔夐潪妗嗘灦鐩稿叧缁勪欢锛堥伩鍏?scope creep锛?

  **Recommended Agent Profile**:
  - **Category**: `deep`
    - Reason: 闇€瑕佹繁鍏ョ悊瑙ｆ鏋惰璁″拰 QML 缁勪欢鏋舵瀯锛屽畾涔夊彲瀹炵幇鐨勮鑼?
  - **Skills**: 鏃狅紙绾枃妗ｈ鑼冿級

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 1
  - **Blocks**: Tasks 5, 6, 7
  - **Blocked By**: Tasks 1, 2

  **References**:
  - `docs/01-product/scenario-three-tier-framework.md:200-228` 鈥?Runtime 浜烘満浜や簰鐣岄潰 + 璁捐绾︽潫
  - `docs/01-product/scenario-three-tier-framework.md:82-85` 鈥?鍦烘櫙瀹氫箟锛圛ndustrial Scene锛?
  - `docs/01-product/industrial-visual-strategy.md` 鈥?宸ヤ笟瑙嗚绛栫暐
  - `docs/01-product/design-language.md` 鈥?璁捐璇█瑙勮寖

  **Acceptance Criteria**:
  - [x] `industrial-design-system-catalog.md` 鏂囦欢瀛樺湪涓?鈮?5KB
  - [x] 瑕嗙洊鍏ㄩ儴 8 涓粍浠?
  - [x] 姣忎釜缁勪欢鍖呭惈锛氬悕绉般€丳rops 鎺ュ彛銆佺姸鎬佽鐩栥€佷娇鐢ㄧず渚?
  - [x] 鍖呭惈 QML 鎺ュ彛瑙勮寖绔犺妭

  **QA Scenarios**:
  ```
  Scenario: 楠岃瘉 IDS 鐩綍鏂囨。
    Tool: Bash
    Steps:
      1. `Test-Path "docs/01-product/industrial-design-system-catalog.md"` 鈫?True
      2. `(Get-Item "docs/01-product/industrial-design-system-catalog.md").Length -gt 5120` 鈫?True
      3. `Select-String -Path "docs/01-product/industrial-design-system-catalog.md" -Pattern "Hy(Button|Panel|Card|Table|Trend|AlarmBar|MetricCard|SummaryStrip)" | Measure-Object | % { $_.Count -ge 8 }` 鈫?True
    Expected Result: 鏂囨。瀹屾暣锛? 涓粍浠跺畾涔夐綈鍏?
    Evidence: .omo/evidence/task-3-ids-catalog.txt
  ```

- [x] 4. 瀹氫箟 Industrial Components 缁勪欢鐩綍瑙勮寖

  **What to do**:
  - 鍒涘缓 `docs/01-product/industrial-components-catalog.md`
  - 瀹氫箟浠ヤ笅宸ヤ笟缁勪欢瑙勮寖锛屾瘡涓寘鍚細缁勪欢鍚嶇О锛圚yXxx.qml锛夈€佸伐涓氶鍩熷搴斻€丼VG 璧勪骇闇€姹傘€丳rops 鎺ュ彛銆佺姸鎬佽鐩栥€佸姩鐢荤瓥鐣ワ細
    - HyPump锛堟按娉?娌规车锛氭棆杞彾鐗囧姩鐢?+ 杩涘嚭鍙ｆ祦鍚戞寚绀猴級
    - HyValve锛堥榾闂細寮€搴︽寚绀?+ 鎵嬭嚜鍔ㄧ姸鎬?+ 瀵嗗皝鐘舵€侊級
    - HyMotor锛堢數鏈猴細鏃嬭浆鎸囩ず + 娓╁害/鎸姩 + 鍚仠鐘舵€侊級
    - HyBelt锛堢毊甯︼細杩愯鏂瑰悜鍔ㄧ敾 + 璺戝亸鎸囩ず + 鎾曡妫€娴嬬姸鎬侊級
    - HyCamera锛堟憚鍍忓ご锛氳棰戝崰浣?+ PTZ 鎺у埗鍖?+ 棰勭疆浣嶅垪琛級
    - HyPipeAnimation锛堢閬擄細娴佸悜鍔ㄧ敾 + 浠嬭川棰滆壊 + 娴侀噺鎸囩ず锛?
    - HyTank锛堝偍缃?鏂欎粨锛氭恫浣?鏂欎綅鍔ㄧ敾 + 杩涘嚭绠″彛 + 娓╁害/鍘嬪姏鍙犲姞锛?
    - HyGauge锛堜华琛ㄧ洏锛氭寚閽?+ 鍒诲害 + 閲忕▼ + 鍛婅鍖洪棿锛?
  - 浼樺厛涓虹叅鐭?P0 鍦烘櫙璁捐锛堢患閲?鐨甫/娉电珯/鍘嬮/渚涚數/閫氶鐡︽柉锛?

  **Must NOT do**:
  - 涓嶅湪姝ら樁娈靛垱寤?.qml 鏂囦欢锛圱ask 9-10 璐熻矗瀹炵幇锛?
  - 涓嶅寘鍚?SVG 璧勪骇鍒朵綔锛堜粎瀹氫箟璧勪骇闇€姹傦級

  **Recommended Agent Profile**:
  - **Category**: `deep`
    - Reason: 宸ヤ笟棰嗗煙鐭ヨ瘑瀵嗛泦锛岄渶瑕佸畾涔夊彲宸ョ▼鍖栫殑缁勪欢鎺ュ彛
  - **Skills**: 鏃?

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 1
  - **Blocks**: Tasks 5, 6, 9, 10
  - **Blocked By**: None

  **References**:
  - `docs/01-product/scenario-three-tier-framework.md:200-236` 鈥?宸ヤ笟缁勪欢瀹氫箟 + 璁捐绾︽潫
  - `docs/01-product/mining-industry-strategy.md` 鈥?鐓ょ熆琛屼笟绛栫暐
  - `docs/01-product/industrial-visual-strategy.md` 鈥?瑙嗚绛栫暐涓殑 Asset 鈮?State 鍘熷垯

  **Acceptance Criteria**:
  - [x] `industrial-components-catalog.md` 鏂囦欢瀛樺湪涓?鈮?5KB
  - [x] 瑕嗙洊鍏ㄩ儴 8 涓粍浠?
  - [x] 姣忎釜缁勪欢鍖呭惈锛氬伐涓氶鍩熷搴斻€丳rops 鎺ュ彛銆佺姸鎬佽鐩栥€佸姩鐢荤瓥鐣?
  - [x] 鏄庣‘鏍囨敞 P0 鐓ょ熆浼樺厛缁勪欢

  **QA Scenarios**:
  ```
  Scenario: 楠岃瘉宸ヤ笟缁勪欢鐩綍鏂囨。
    Tool: Bash
    Steps:
      1. `Test-Path "docs/01-product/industrial-components-catalog.md"` 鈫?True
      2. `(Get-Item "docs/01-product/industrial-components-catalog.md").Length -gt 5120` 鈫?True
      3. `Select-String -Path "docs/01-product/industrial-components-catalog.md" -Pattern "Hy(Pump|Valve|Motor|Belt|Camera|PipeAnimation|Tank|Gauge)" | Measure-Object | % { $_.Count -ge 8 }` 鈫?True
    Expected Result: 鏂囨。瀹屾暣锛? 涓粍浠跺畾涔夐綈鍏?
    Evidence: .omo/evidence/task-4-components-catalog.txt
  ```

- [x] 5. 璁捐 SceneGraph 鏋舵瀯

  **What to do**:
  - 鍒涘缓 `docs/01-product/scene-graph-architecture.md`
  - 瀹氫箟 SceneGraph 鐨勬牳蹇冩蹇靛拰鏋舵瀯锛?
    - SceneNode锛堝満鏅妭鐐癸細浣嶇疆 + 灏哄 + 鏃嬭浆 + 灞傜骇 + 鍙鎬э級
    - SceneTemplate锛堝満鏅ā鏉匡細棰勫畾涔夌殑缁勪欢缁勫悎 + 鏁版嵁缁戝畾鏄犲皠锛?
    - SceneInstance锛堣繍琛屾椂瀹炰緥锛氭ā鏉?+ 鏁版嵁婧愮粦瀹?+ 浜や簰鐘舵€侊級
    - 鍦烘櫙婵€娲绘祦绋嬶細SceneType 鈫?TemplateSelector 鈫?DataBinder 鈫?Renderer
    - 鏁版嵁缁戝畾鏈哄埗锛歵ag path 鈫?component property 鏄犲皠
  - 瀹氫箟 scene definition JSON/yaml schema锛堣〃杈句竴涓満鏅寘鍚摢浜涚粍浠躲€佷綅缃€佺粦瀹氾級
  - 璁捐浠?`IndustrialScene` 鍒?QML View 鐨勬覆鏌撶閬?
  - 鍙傝€?framework.md 涓殑鍦烘櫙瀹氫箟鍏紡

  **Must NOT do**:
  - 涓嶆秹鍙?AlarmState/TrendService 鐨勯泦鎴愯璁★紙V1.1+锛?
  - 涓嶆秹鍙婅棰戣瀺鍚堝満鏅殑 SceneGraph 鎵╁睍锛圴1.2+锛?

  **Recommended Agent Profile**:
  - **Category**: `deep`
    - Reason: 鏋舵瀯璁捐锛岄渶瑕佸叏鐩樿€冭檻 Runtime 娓叉煋鏋舵瀯
  - **Skills**: 鏃?

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 2锛坵ith Tasks 6, 7锛?
  - **Blocks**: Task 13
  - **Blocked By**: Tasks 1, 2, 3

  **References**:
  - `docs/01-product/scenario-three-tier-framework.md:75-85` 鈥?鍦烘櫙瀹氫箟鍏紡
  - `docs/01-product/scenario-three-tier-framework.md:200-210` 鈥?Runtime 浜烘満浜や簰涓殑 Industrial Scene
  - `docs/01-product/business-architecture.md` 鈥?涓氬姟鏋舵瀯涓殑 ProjectDocument 妯″瀷

  **Acceptance Criteria**:
  - [x] `scene-graph-architecture.md` 鏂囦欢瀛樺湪涓?鈮?5KB
  - [x] 鍖呭惈 SceneNode / SceneTemplate / SceneInstance 瀹氫箟
  - [x] 鍖呭惈 scene definition schema
  - [x] 鍖呭惈娓叉煋绠￠亾璁捐鍥撅紙鏂囧瓧鎻忚堪锛?

  **QA Scenarios**:
  ```
  Scenario: 楠岃瘉 SceneGraph 鏋舵瀯鏂囨。
    Tool: Bash
    Steps:
      1. `Test-Path "docs/01-product/scene-graph-architecture.md"` 鈫?True
      2. 妫€鏌ユ枃浠跺ぇ灏?鈮?5120B
      3. 妫€鏌ュ叧閿瘝锛歋ceneNode, SceneTemplate, SceneInstance, schema
    Expected Result: 鏂囨。瀹屾暣
    Evidence: .omo/evidence/task-5-scenegraph.txt
  ```

- [x] 6. 璁捐 StateExpression 鐘舵€佽〃杈捐鑼?

  **What to do**:
  - 鍒涘缓 `docs/01-product/state-expression-spec.md`
  - 瀹氫箟缁熶竴鐨勭姸鎬佽〃杈剧郴缁燂紝鏍稿績姒傚康锛?
    - Asset 鈮?State 鍘熷垯锛圫VG 璧勪骇涓?QML 鐘舵€佸眰鍒嗙锛?
    - 5 绉嶅熀纭€鐘舵€侊細running / stopped / alarm / offline / data-expired
    - 鐘舵€佽鐩栫煩闃碉細姣忕鐘舵€佸湪涓嶅悓缁勪欢涓婄殑瑙嗚琛ㄨ揪鏂瑰紡
    - 鐘舵€佷紭鍏堢骇锛坅larm > offline > data-expired > running > stopped锛?
    - 杩囨浮鍔ㄧ敾锛堢姸鎬佸垏鎹㈡椂鐨勯鑹叉笎鍙?闂儊/鍛煎惛锛?
    - 鐘舵€侀鑹茶鑼冿紙绗﹀悎宸ヤ笟瑙嗚绛栫暐锛夛細
      - running: 缁胯壊绯?
      - stopped: 鐏拌壊绯?
      - alarm: 绾㈣壊绯伙紙楂樹紭鍏堢骇闂儊锛?
      - offline: 榛勮壊绯?
      - data-expired: 姗欒壊绯?

  **Must NOT do**:
  - 涓嶅畾涔?AlarmState 寮曟搸閫昏緫锛堜粎瑙嗚琛ㄨ揪灞傦級
  - 涓嶅畾涔変簨浠堕┍鍔ㄧ殑鐘舵€佽浆鎹紙灞?EventFlow 鑼冨洿锛?

  **Recommended Agent Profile**:
  - **Category**: `deep`
    - Reason: 闇€瑕佺粺涓€璺ㄧ粍浠剁殑鐘舵€佽〃杈句綋绯?
  - **Skills**: 鏃?

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 2锛坵ith Tasks 5, 7锛?
  - **Blocks**: Task 11
  - **Blocked By**: Tasks 3, 4

  **References**:
  - `docs/01-product/industrial-visual-strategy.md` 鈥?Asset 鈮?State 鍘熷垯
  - `docs/01-product/design-language.md` 鈥?璁捐璇█瑙勮寖
  - `docs/01-product/scenario-three-tier-framework.md:200-236` 鈥?璁捐绾︽潫鍏紡

  **Acceptance Criteria**:
  - [x] `state-expression-spec.md` 鏂囦欢瀛樺湪涓?鈮?3KB
  - [x] 瑕嗙洊 5 绉嶅熀纭€鐘舵€佺殑瑙嗚瀹氫箟
  - [x] 鍖呭惈鐘舵€佷紭鍏堢骇鍜岃繃娓″姩鐢昏鑼?
  - [x] 瀹氫箟鐘舵€侀鑹叉爣鍑嗭紙绗﹀悎宸ヤ笟瑙嗚绛栫暐锛?

  **QA Scenarios**:
  ```
  Scenario: 楠岃瘉 StateExpression 瑙勮寖
    Tool: Bash
    Steps:
      1. `Test-Path "docs/01-product/state-expression-spec.md"` 鈫?True
      2. 妫€鏌?5 绉嶇姸鎬佸叧閿瘝鍏ㄩ儴鍑虹幇
    Expected Result: 瑙勮寖瀹屾暣
    Evidence: .omo/evidence/task-6-state-expr.txt
  ```

- [x] 7. 瀹炵幇 IDS 鍩虹 QML 缁勪欢搴?

  **What to do**:
  - 鍩轰簬 Task 3 鐨?IDS 缁勪欢鐩綍瑙勮寖锛屽垱寤?`src/IndustrialDesignSystem/` 鐩綍
  - 瀹炵幇浠ヤ笅 .qml 缁勪欢锛堝惈 QML 娉ㄥ唽鍒?resources.qrc 鎴?qmldir锛夛細
    - `HyButton.qml` 鈥?宸ヤ笟鎸夐挳缁勪欢锛氭甯?hover/鎸変笅/绂佺敤/鍔犺浇涓姸鎬?
    - `HyPanel.qml` 鈥?闈㈡澘瀹瑰櫒锛氭爣棰樻爮 + 鍐呭鍖?+ 鐘舵€佽竟妗?+ 鍙姌鍙?
    - `HyCard.qml` 鈥?鏁版嵁鍗＄墖锛氭爣棰?+ 涓诲€?+ 鍗曚綅 + 瓒嬪娍灏忓浘 + 鐘舵€佹潯
    - `HyStateIndicator.qml` 鈥?鐘舵€佹寚绀哄櫒锛氬渾鐐?鏂圭偣/鏂囧瓧涓夌褰㈡€侊紝鏀寔 5 绉嶇姸鎬侀鑹?
  - 姣忎釜缁勪欢蹇呴』瑕嗙洊鎵€鏈夊畾涔夌殑鐘舵€?
  - 閬靛惊 Asset 鈮?State 鍘熷垯锛圫VG 璧勬簮涓庣姸鎬侀€昏緫鍒嗙锛?
  - 缁勪欢鍛藉悕鎸?Huayan 瑙勮寖锛歚Hy<ComponentName>.qml`
  - 鏇存柊 `resources.qrc` 鍖呭惈鏂扮粍浠舵枃浠?

  **Must NOT do**:
  - 涓嶅垱寤?HyTable/HyTrend/HyAlarmBar锛圱ask 8 璐熻矗锛?
  - 涓嶄娇鐢ㄥ閮?QML 缁勪欢搴撲緷璧栵紙绾?Qt 6.8 Quick锛?
  - 涓嶅寘鍚伐涓氱粍浠讹紙HyPump/HyValve 绛夊睘 Task 9-10锛?

  **Recommended Agent Profile**:
  - **Category**: `visual-engineering`
    - Reason: QML UI 缁勪欢瀹炵幇锛岄渶瑕佽瑙夎川閲忓拰 Qt 宸ョ▼鑳藉姏
  - **Skills**: 鏃?

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 2锛坵ith Tasks 5, 6锛?
  - **Blocks**: Task 8
  - **Blocked By**: Task 3

  **References**:
  - `docs/01-product/industrial-design-system-catalog.md` 鈥?IDS 缁勪欢鎺ュ彛瑙勮寖锛堝垰鍒涘缓鐨?Task 3 浜х墿锛?
  - `docs/01-product/state-expression-spec.md` 鈥?鐘舵€侀鑹插拰鍔ㄧ敾瑙勮寖锛堝垰鍒涘缓鐨?Task 6 浜х墿锛?
  - `docs/01-product/industrial-visual-strategy.md` 鈥?璁捐绾︽潫
  - 鐜版湁 .qml 鏂囦欢鎼滅储锛歚qmlscene` 鍔犺浇绀轰緥鍜?QML 妯″潡鍖栨ā寮?

  **Acceptance Criteria**:
  - [x] `src/IndustrialDesignSystem/HyButton.qml` 瀛樺湪涓?鈮?200 琛?
  - [x] `src/IndustrialDesignSystem/HyPanel.qml` 瀛樺湪涓?鈮?150 琛?
  - [x] `src/IndustrialDesignSystem/HyCard.qml` 瀛樺湪涓?鈮?200 琛?
  - [x] `src/IndustrialDesignSystem/HyStateIndicator.qml` 瀛樺湪涓?鈮?100 琛?
  - [x] 鎵€鏈夌粍浠跺湪 resources.qrc 涓凡娉ㄥ唽
  - [x] `qmlscene src/IndustrialDesignSystem/HyButton.qml` 鍙姞杞芥棤鎶ラ敊

  **QA Scenarios**:
  ```
  Scenario: IDS 缁勪欢 QML 鍔犺浇楠岃瘉
    Tool: Bash
    Preconditions: Qt 6.8 鍦?PATH 涓?
    Steps:
      1. 瀵规瘡涓?.qml 鏂囦欢杩愯 `qmlscene --quit -- ${file}`锛堟棤鎶ラ敊閫€鍑猴級
      2. 楠岃瘉 resources.qrc 鍖呭惈 4 涓柊鏂囦欢
    Expected Result: 鎵€鏈夌粍浠跺彲鍔犺浇锛屾棤 QML 閿欒
    Evidence: .omo/evidence/task-7-ids-load.txt

  Scenario: IDS 缁勪欢鐘舵€佽鐩栭獙璇?
    Tool: Bash
    Steps:
      1. grep -c "running\|stopped\|alarm\|offline\|data-expired" 姣忎釜 .qml 鏂囦欢
      2. 姣忎釜鏂囦欢鑷冲皯瑕嗙洊 3 绉嶇姸鎬?
    Expected Result: 缁勪欢鐘舵€佽鐩栬揪鏍?
    Evidence: .omo/evidence/task-7-ids-states.txt
  ```

- [x] 8. 瀹炵幇 IDS 鏁版嵁灞曠ず QML 缁勪欢

  **What to do**:
  - 鍦?`src/IndustrialDesignSystem/` 涓嬬户缁疄鐜版暟鎹睍绀虹粍浠讹細
    - `HyTable.qml` 鈥?宸ヤ笟鏁版嵁琛細琛屾潯绾?+ 鐘舵€佽壊鍒?+ 鍒楀喕缁?+ 鎺掑簭 + 铏氭嫙婊氬姩
    - `HyTrend.qml` 鈥?鏃跺簭瓒嬪娍鍥撅細绾垮浘 + 鍖洪棿濉厖 + 娓告爣 + 鏃堕棿鑼冨洿閫夋嫨
    - `HyAlarmBar.qml` 鈥?鍛婅鏉★細绾у埆鑹?+ 闂儊鍔ㄧ敾 + 纭/闈欓煶/鎭㈠鎿嶄綔
    - `HyMetricCard.qml` 鈥?鎸囨爣鍗★細澶у彿鏁板€?+ 瓒嬪娍绠ご + 鐘舵€佽儗鏅壊
    - `HySummaryStrip.qml` 鈥?姒傝鏉★細姘村钩鎺掑垪鐨勭揣鍑戞寚鏍囪
  - 鏇存柊 `resources.qrc` 鍖呭惈鏂扮粍浠舵枃浠?
  - 閬靛惊 StateExpression 瑙勮寖鐨勭姸鎬侀鑹?

  **Must NOT do**:
  - 涓嶅疄鐜?TrendService 鍚庣锛堜粎鍓嶇灞曠ず缁勪欢锛?
  - 涓嶅疄鐜?AlarmState 寮曟搸锛堜粎鍛婅鏉?UI 缁勪欢锛?

  **Recommended Agent Profile**:
  - **Category**: `visual-engineering`
    - Reason: 澶嶆潅 QML 鏁版嵁鍙鍖栫粍浠?
  - **Skills**: 鏃?

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 3锛坵ith Tasks 9, 10, 11锛?
  - **Blocks**: Task 14
  - **Blocked By**: Task 7

  **References**:
  - `docs/01-product/industrial-design-system-catalog.md` 鈥?缁勪欢瑙勮寖
  - `docs/01-product/state-expression-spec.md` 鈥?鐘舵€侀鑹?
  - `src/IndustrialDesignSystem/HyCard.qml` 鈥?鐜版湁缁勪欢妯″紡鍙傝€?

  **Acceptance Criteria**:
  - [x] 5 涓?QML 缁勪欢鍏ㄩ儴瀛樺湪涓斿彲鍔犺浇
  - [x] 鍏ㄩ儴鍦?resources.qrc 涓敞鍐?
  - [x] `qmlscene` 鍔犺浇鏃?QML 閿欒

  **QA Scenarios**:
  ```
  Scenario: QML 鍔犺浇楠岃瘉
    Tool: Bash
    Steps: 瀵?5 涓粍浠惰繍琛?qmlscene --quit 楠岃瘉
    Expected Result: 鍏ㄩ儴鏃犳姤閿?
    Evidence: .omo/evidence/task-8-ids-data-load.txt
  ```

- [x] 9. 瀹炵幇 Industrial Components batch A

  **What to do**:
  - 鍩轰簬 Task 4 鐨勭粍浠剁洰褰曪紝鍒涘缓 `src/IndustrialComponents/` 鐩綍
  - 瀹炵幇鐓ょ熆 P0 浼樺厛缁勪欢 batch A锛?
    - `HyPump.qml` 鈥?姘存车缁勪欢锛氭棆杞彾鐗囧姩鐢?+ 杩涘嚭鍙ｆ祦鍚?+ 杩愯/鍋滄/鍛婅鐘舵€?
    - `HyValve.qml` 鈥?闃€闂ㄧ粍浠讹細寮€搴︽寚绀哄櫒 + 鎵嬭嚜鍔ㄧ姸鎬?+ 瀵嗗皝鐘舵€?
    - `HyMotor.qml` 鈥?鐢垫満缁勪欢锛氭棆杞寚绀?+ 娓╁害/鎸姩鏍囩 + 鍚仠鐘舵€?
    - `HyBelt.qml` 鈥?鐨甫缁勪欢锛氳繍鍔ㄦ柟鍚戠澶村姩鐢?+ 璺戝亸鎸囩ず + 鎾曡鐘舵€?
  - 浣跨敤 HyStateIndicator 鏉ユ樉绀虹粍浠剁姸鎬?
  - 鏇存柊 `resources.qrc` 鍖呭惈鏂扮粍浠?

  **Must NOT do**:
  - 涓嶄娇鐢ㄥ閮?SVG 璧勪骇锛堢敤 QML Canvas/Paint 缁樺埗绀烘剰鍥惧舰锛?
  - 涓嶅垱寤哄姩鐢诲抚瓒呭嚭 Qt Quick 鍘熺敓鑳藉姏

  **Recommended Agent Profile**:
  - **Category**: `visual-engineering`
    - Reason: 宸ヤ笟棰嗗煙鐭ヨ瘑 + QML 鍥惧舰娓叉煋
  - **Skills**: 鏃?

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 3锛坵ith Tasks 8, 10, 11锛?
  - **Blocks**: Task 14
  - **Blocked By**: Tasks 4, 6

  **References**:
  - `docs/01-product/industrial-components-catalog.md` 鈥?缁勪欢瑙勮寖
  - `docs/01-product/state-expression-spec.md` 鈥?鐘舵€佷綋绯?
  - `src/IndustrialDesignSystem/HyStateIndicator.qml` 鈥?鐘舵€佹寚绀哄櫒閲嶇敤

  **Acceptance Criteria**:
  - [x] 4 涓粍浠跺叏閮ㄥ瓨鍦ㄤ笖 鈮?150 琛?
  - [x] 鍦?resources.qrc 涓敞鍐?
  - [x] `qmlscene` 鍔犺浇鏃犳姤閿?

  **QA Scenarios**:
  ```
  Scenario: 宸ヤ笟缁勪欢鍔犺浇楠岃瘉
    Tool: Bash
    Steps: 瀵?4 涓粍浠惰繍琛?qmlscene --quit 楠岃瘉
    Expected Result: 鍏ㄩ儴鏃犳姤閿?
    Evidence: .omo/evidence/task-9-components-a.txt
  ```

- [x] 10. 瀹炵幇 Industrial Components batch B

  **What to do**:
  - 缁х画鍦?`src/IndustrialComponents/` 涓嬪疄鐜?batch B锛?
    - `HyCamera.qml` 鈥?鎽勫儚澶寸粍浠讹細瑙嗛鍗犱綅鍖?+ PTZ 鎺у埗鎸夐挳 + 棰勭疆浣嶅垪琛?
    - `HyPipeAnimation.qml` 鈥?绠￠亾鍔ㄧ敾缁勪欢锛氭祦鍚戠矑瀛?绠ご + 浠嬭川棰滆壊 + 娴侀噺鎸囩ず
    - `HyTank.qml` 鈥?鍌ㄧ綈缁勪欢锛氭恫浣?鏂欎綅濉厖鍔ㄧ敾 + 杩涘嚭绠″彛 + 娑蹭綅鏍囩
    - `HyGauge.qml` 鈥?浠〃鐩樼粍浠讹細鎸囬拡鍔ㄧ敾 + 鍒诲害绾?+ 閲忕▼鍖洪棿鑹?+ 鍛婅闃堝€兼爣璁?
  - 鏇存柊 `resources.qrc` 鍖呭惈鏂扮粍浠?

  **Must NOT do**:
  - 涓嶅垱寤烘壒閲?SVG 璧勪骇

  **Recommended Agent Profile**:
  - **Category**: `visual-engineering`
  - **Skills**: 鏃?

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 3
  - **Blocks**: Task 14
  - **Blocked By**: Tasks 4, 6

  **References**:
  - `docs/01-product/industrial-components-catalog.md` 鈥?缁勪欢瑙勮寖
  - `src/IndustrialComponents/HyPump.qml` 鈥?Batch A 缁勪欢妯″紡鍙傝€?

  **Acceptance Criteria**:
  - [x] 4 涓粍浠跺叏閮ㄥ瓨鍦ㄤ笖 鈮?150 琛?
  - [x] 鍦?resources.qrc 涓敞鍐?
  - [x] `qmlscene` 鍔犺浇鏃犳姤閿?

  **QA Scenarios**:
  ```
  Scenario: 宸ヤ笟缁勪欢鍔犺浇楠岃瘉
    Tool: Bash
    Steps: 瀵?4 涓粍浠惰繍琛?qmlscene --quit 楠岃瘉
    Expected Result: 鍏ㄩ儴鏃犳姤閿?
    Evidence: .omo/evidence/task-10-components-b.txt
  ```

- [x] 11. 瀹炵幇 StateExpression QML 鐘舵€佺郴缁?

  **What to do**:
  - 鍦?`src/StateExpression/` 鐩綍涓嬪疄鐜帮細
    - `HyStateColors.qml`锛圦tObject 鍗曚緥锛夆€?5 绉嶇姸鎬侀鑹插畾涔?
    - `HyStateAnimations.qml`锛圦tObject 鍗曚緥锛夆€?鐘舵€佸垏鎹㈣繃娓″姩鐢婚璁?
    - `HyStateLayer.qml` 鈥?鐘舵€佸彔鍔犲眰缁勪欢锛堝彲闄勫姞鍒颁换鎰?Item 涓婏紝瑕嗙洊鐘舵€佽壊+闂儊锛?
  - 鏇存柊 `resources.qrc` 鍖呭惈鏂扮粍浠?
  - 纭繚鎵€鏈?IDS 鍜?Industrial Components 鍙互寮曠敤杩欎簺鐘舵€佸熀绫?

  **Must NOT do**:
  - 涓嶄慨鏀圭幇鏈?IDS/Industrial Components锛堜笅娓哥粍浠堕€愭杩佺Щ寮曠敤锛?

  **Recommended Agent Profile**:
  - **Category**: `visual-engineering`
    - Reason: QML 鍩虹被鏋舵瀯
  - **Skills**: 鏃?

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 3
  - **Blocks**: Tasks 13, 14
  - **Blocked By**: Task 6

  **References**:
  - `docs/01-product/state-expression-spec.md` 鈥?鐘舵€佽鑼?
  - `docs/01-product/industrial-visual-strategy.md` 鈥?Asset 鈮?State 鍘熷垯

  **Acceptance Criteria**:
  - [x] 3 涓?QML 鏂囦欢鍏ㄩ儴瀛樺湪
  - [x] 鍦?resources.qrc 涓敞鍐?
  - [x] HyStateColors 鍖呭惈鎵€鏈?5 绉嶇姸鎬侀鑹?

  **QA Scenarios**:
  ```
  Scenario: StateExpression QML 鍔犺浇
    Tool: Bash
    Steps: qmlscene --quit 楠岃瘉 3 涓粍浠?
    Expected Result: 鍏ㄩ儴鏃犳姤閿?
    Evidence: .omo/evidence/task-11-state-expr.txt
  ```

- [x] 12. 閾炬帴鐜版湁 .hy 鍩虹嚎鍒版柊琛屼笟鐩綍

  **What to do**:
  - 妫€鏌?`examples/projects/v1/scenarios/` 涓?6 涓?.hy 鏂囦欢涓庣叅鐭垮瓙鍦烘櫙鐨勫搴斿叧绯伙細
    - `conveyor-line-monitoring.hy` 鈫?`coal-mining/belt-conveyor/`锛圕M-03锛?
    - `pump-station-monitoring.hy` 鈫?`coal-mining/pump-station/`锛圕M-04锛?
    - `air-compressor-station-monitoring.hy` 鈫?`coal-mining/air-compressor/`锛圕M-05锛?
    - `power-environment-monitoring.hy` 鈫?`coal-mining/power-supply/`锛圕M-06锛?
    - `silo-storage-monitoring.hy` 鈫?娉涘伐涓氭枡浠擄紙鏆備笉鏄犲皠锛屼繚鐣欏湪 v1/锛?
    - `video-joint-monitoring.hy` 鈫?鑳藉姏楠岃瘉鍦烘櫙锛堟殏涓嶆槧灏勶級
  - 鍦ㄥ搴斿瓙鍦烘櫙 README.md 鐨?鍏宠仈鏂囦欢"绔犺妭涓紩鐢?v1/.hy 璺緞
  - 鍒涘缓 README.md 鐨?鍩虹嚎宸ョ▼鏄犲皠"绔犺妭琛ㄦ牸

  **Must NOT do**:
  - 涓嶅鍒舵垨绉诲姩 .hy 鏂囦欢锛堜粎寮曠敤锛屼繚鎸佸師鏈変綅缃級
  - 涓嶄慨鏀圭幇鏈?v1/.hy 鏂囦欢

  **Recommended Agent Profile**:
  - **Category**: `quick`
    - Reason: 鏂囨。鏇存柊 + 鐩綍寮曠敤锛岀畝鍗曟搷浣?
  - **Skills**: 鏃?

  **Parallelization**:
  - **Can Run In Parallel**: NO锛堥渶瑕?Task 1 鐩綍灏变綅锛?
  - **Parallel Group**: Wave 4锛坰equential锛?
  - **Blocks**: F1, F4
  - **Blocked By**: Task 1锛坈oal-mining 鐩綍锛?

  **References**:
  - `examples/projects/v1/scenarios/` 鈥?6 涓?.hy 鍩虹嚎鏂囦欢
  - `docs/01-product/scenario-three-tier-framework.md:327-348` 鈥?闄勫綍 A 鍩虹嚎瀵瑰簲琛?

  **Acceptance Criteria**:
  - [x] 4 涓叅鐭垮瓙鍦烘櫙 README.md 鍖呭惈"鍩虹嚎宸ョ▼鏄犲皠"绔犺妭
  - [x] 鏄犲皠琛ㄥ噯纭紩鐢?v1/.hy 璺緞
  - [x] 涓嶅垱寤?.hy 鍓湰

  **QA Scenarios**:
  ```
  Scenario: 鍩虹嚎閾炬帴楠岃瘉
    Tool: Bash
    Steps:
      1. 妫€鏌?coal-mining/belt-conveyor/README.md 鍖呭惈 "conveyor-line-monitoring"
      2. 妫€鏌?coal-mining/pump-station/README.md 鍖呭惈 "pump-station-monitoring"
      3. 纭鍘?.hy 鏂囦欢鏈澶嶅埗锛歷1/scenarios/conveyor-line-monitoring.hy 浠嶇劧瀛樺湪
    Expected Result: 寮曠敤姝ｇ‘锛屾棤閲嶅
    Evidence: .omo/evidence/task-12-baselines.txt
  ```

- [x] 13. 瀹炵幇 SceneGraph 鍦烘櫙婵€娲诲師鍨?

  **What to do**:
  - 鍩轰簬 Task 5 鐨勬灦鏋勮璁★紝瀹炵幇鍦烘櫙婵€娲诲師鍨嬶細
    - 鍒涘缓 `src/SceneGraph/` 鐩綍
    - `SceneTemplate.qml` 鈥?鍦烘櫙妯℃澘鍔犺浇鍣細璇诲彇鍦烘櫙瀹氫箟锛圝SON/YAML锛夛紝瀹炰緥鍖栫粍浠舵爲
    - `SceneInstance.qml` 鈥?杩愯鏃跺満鏅疄渚嬶細鎸佹湁鏁版嵁缁戝畾鏄犲皠锛岄┍鍔ㄧ粍浠剁姸鎬佹洿鏂?
    - `SceneDataBinder.qml` 鈥?鏁版嵁缁戝畾绠＄悊鍣細tag path 鈫?component property 鏄犲皠
    - `SceneRenderer.qml` 鈥?鍦烘櫙娓叉煋鍣細灏?SceneInstance 娓叉煋鍒?QML View
    - 鍒涘缓 simple scene schema 楠岃瘉绀轰緥锛圝SON 鏍煎紡锛?
  - 瀹炵幇涓€涓渶灏忓彲琛屽師鍨嬶細浠?JSON 瀹氫箟鍔犺浇 HyButton + HyPanel 缁勫悎
  - 鏇存柊 `resources.qrc`

  **Must NOT do**:
  - 涓嶅疄鐜板畬鏁寸殑鏁版嵁娴佸紩鎿庯紙浠呭墠绔満鏅縺娲荤閬擄級
  - 涓嶆敮鎸佸祵濂?澶嶅悎鍦烘櫙妯℃澘

  **Recommended Agent Profile**:
  - **Category**: `deep`
    - Reason: 鏍稿績鏋舵瀯瀹炵幇锛屾秹鍙?QML 鍔ㄦ€佺粍浠跺姞杞藉拰杩愯鏃剁粦瀹?
  - **Skills**: 鏃?

  **Parallelization**:
  - **Can Run In Parallel**: NO
  - **Parallel Group**: Wave 4锛坰equential锛?
  - **Blocks**: Task 14
  - **Blocked By**: Tasks 5, 6, 7, 11

  **References**:
  - `docs/01-product/scene-graph-architecture.md` 鈥?鏋舵瀯璁捐
  - `src/IndustrialDesignSystem/` 鈥?闇€鍔犺浇鐨勭粍浠跺簱
  - `src/StateExpression/` 鈥?鐘舵€佸紩鐢?
  - Qt QML `Qt.createComponent()` / `IncubatorObject` API

  **Acceptance Criteria**:
  - [x] `src/SceneGraph/` 鐩綍瀛樺湪涓斿寘鍚?4+ QML 鏂囦欢
  - [x] 鍙粠 JSON 瀹氫箟鍔ㄦ€佸姞杞?HyButton + HyPanel
  - [x] `qmlscene` 鍔犺浇鍦烘櫙绀轰緥鏃犳姤閿?

  **QA Scenarios**:
  ```
  Scenario: SceneGraph 鍔ㄦ€佺粍浠跺姞杞?
    Tool: Bash
    Steps:
      1. qmlscene --quit src/SceneGraph/SceneRenderer.qml
      2. 妫€鏌ユ槸鍚︿粠 JSON 鎴愬姛瀹炰緥鍖栫粍浠?
    Expected Result: 鏃犳姤閿欓€€鍑?
    Evidence: .omo/evidence/task-13-scenegraph.txt
  ```

- [x] 14. 鍒涘缓 belt-conveyor 瀹屾暣宸ヤ笟鍦烘櫙

  **What to do**:
  - 鍦?`examples/projects/industry/coal-mining/belt-conveyor/` 涓嬮泦鎴愬畬鏁村満鏅細
    - 鍒涘缓 `belt-conveyor-scene.json`锛堝満鏅畾涔夛細缁勪欢甯冨眬 + 鏁版嵁缁戝畾 + 鐘舵€佹槧灏勶級
    - 鍒涘缓 `BeltConveyorScene.qml`锛堝満鏅?QML锛欻yBelt + HyMotor + HyCamera + HyPanel + HyMetricCard 缁勫悎锛?
    - 鍦?README.md 涓洿鏂板満鏅ず鎰忓浘鍜屾搷浣滆鏄?
    - 鍦烘櫙鏁版嵁娴侊細鐨甫閫熷害銆佺數鏈虹數娴併€佽窇鍋忕姸鎬併€佹挄瑁傚憡璀︺€佹憚鍍忓ご鐢婚潰鍗犱綅
    - 鍦烘櫙蹇呴』浣跨敤 SceneGraph 鍦烘櫙婵€娲绘満鍒?
  - 寮曠敤 `conveyor-line-monitoring.hy` 鐨?tag 鐐硅〃

  **Must NOT do**:
  - 涓嶅仛瀹炴椂鏁版嵁椹卞姩鐨勫畬鏁?.hy 椤圭洰锛堜粎闈欐€佸満鏅紨绀猴級
  - 涓嶅寘鍚棰戣瀺鍚堢殑瀹炴椂瑙嗛娴?

  **Recommended Agent Profile**:
  - **Category**: `visual-engineering`
    - Reason: 鍦烘櫙闆嗘垚 + QML 澶嶅悎缁勪欢 + 瑙嗚楠岃瘉
  - **Skills**: 鏃?

  **Parallelization**:
  - **Can Run In Parallel**: NO
  - **Parallel Group**: Wave 4锛坒inal integration锛?
  - **Blocks**: F1, F4
  - **Blocked By**: Tasks 8, 9, 10, 11, 12, 13

  **References**:
  - `examples/projects/v1/scenarios/conveyor-line-monitoring.hy` 鈥?鍩虹嚎宸ョ▼
  - `examples/projects/industry/coal-mining/belt-conveyor/README.md` 鈥?鍦烘櫙瑙勬牸锛圱ask 1锛?
  - `src/IndustrialComponents/HyBelt.qml` 鈥?鐨甫缁勪欢
  - `src/IndustrialComponents/HyMotor.qml` 鈥?鐢垫満缁勪欢
  - `src/IndustrialComponents/HyCamera.qml` 鈥?鎽勫儚澶寸粍浠?

  **Acceptance Criteria**:
  - [x] `belt-conveyor-scene.json` 瀛樺湪涓旀湁鏁?JSON
  - [x] `BeltConveyorScene.qml` 瀛樺湪涓?鈮?300 琛?
  - [x] 鍦烘櫙鍖呭惈 HyBelt + HyMotor + HyCamera + HyPanel + HyMetricCard 缁勫悎
  - [x] `qmlscene BeltConveyorScene.qml` 鍙姞杞芥棤鎶ラ敊
  - [x] 鎴浘纭瑙嗚鏁堟灉绗﹀悎宸ヤ笟椋庢牸锛堟棤绉戞妧椋?澶ф暟鎹锛?

  **QA Scenarios**:
  ```
  Scenario: 鐨甫鍦烘櫙鍔犺浇楠岃瘉
    Tool: Bash
    Steps:
      1. qmlscene --quit coal-mining/belt-conveyor/BeltConveyorScene.qml
      2. 楠岃瘉 JSON schema 鏈夋晥
    Expected Result: 鏃犳姤閿?
    Evidence: .omo/evidence/task-14-belt-conveyor-load.txt

  Scenario: 瑙嗚椋庢牸妫€鏌?
    Tool: Bash / screenshot
    Steps:
      1. 鎴浘鍦烘櫙娓叉煋缁撴灉
      2. 妫€鏌ユ槸鍚︽湁绂佹瑙嗚鍏冪礌锛堣摑鑹插厜鏁堛€侀湏铏圭嚎鏉°€佸叏灞廗PI鍗＄墖锛?
    Expected Result: 绗﹀悎宸ヤ笟瑙嗚绛栫暐
    Evidence: .omo/evidence/task-14-belt-conveyor-screenshot.png
  ```

---

## Final Verification Wave

- [x] F1. **璁″垝鍚堣瀹¤** 鈥?`oracle`
  閫愭潯鏍稿锛歁ust Have 鍏ㄩ儴瀹炵幇锛坈oal-mining 7 瀛愬満鏅€丷EADME/checklist 鏂囨。銆丵ML 缁勪欢銆丼ceneGraph銆佸熀绾块摼鎺ワ級銆侻ust NOT Have 涓嶅瓨鍦紙涓嶈Е鍙?v1/.hy銆丄larmState銆乀rendService锛夈€傛鏌?`.omo/evidence/` 璇佹嵁鏂囦欢銆?
  杈撳嚭锛歚Must Have [N/N] | Must NOT Have [N/N] | Tasks [N/N] | VERDICT: APPROVE/REJECT`

- [x] F2. **璐ㄩ噺瀹℃煡** 鈥?`unspecified-high`
  妫€鏌ユ墍鏈?.qml 鏂囦欢锛歈t 6.8 QML 璇硶銆乣resources.qrc` 娉ㄥ唽銆佺粍浠跺懡鍚嶈鑼冿紙HyXxx锛夈€傛鏌ユ枃妗ｅ畬鏁存€с€傛鏌ユ棤 AI 濂楄瘽銆傛鏌ヨ璁＄害鏉熷悎瑙勶紙绂佹绉戞妧椋?澶ф暟鎹锛夈€?
  杈撳嚭锛歚QML Syntax [PASS/FAIL] | Resources [N/N] | Design [PASS/FAIL] | VERDICT`

- [x] F3. **鐪熷疄 QA 鎵ц** 鈥?`unspecified-high`锛? qmlscene 鎶€鑳斤級
  浠庢暣娲佺姸鎬佸紑濮嬫墽琛屾墍鏈?QA 鍦烘櫙銆傞€愪换鍔℃墽琛?Evidence 瑕佹眰銆傛崟鑾锋埅鍥鹃獙璇佽瑙夐鏍笺€傛鏌ヨ法浠诲姟闆嗘垚锛歋ceneGraph 鑳藉惁鍔犺浇 IDS + Industrial Components銆?
  杈撳嚭锛歚Scenarios [N/N pass] | Integration [N/N] | VERDICT`

- [x] F4. **鑼冨洿蹇犺瘹搴︽鏌?* 鈥?`deep`
  楠岃瘉 diff锛歍ask 1-2 鍙垱寤?docs+鐩綍锛汿ask 3-6 鍙垱寤?docs锛汿ask 7-11 鍙搷浣?`src/{IndustrialDesignSystem,IndustrialComponents,StateExpression}/`锛汿ask 12鍙慨鏀?README锛汿ask 13-14 鍙垱寤?SceneGraph + belt-conveyor 鍦烘櫙銆傛娴嬭法浠诲姟姹℃煋銆?
  杈撳嚭锛歚Tasks [N/N compliant] | Contamination [CLEAN/N issues] | VERDICT`

---

## Commit Strategy

| 鍚堝苟缁?| Task | Message | 鑼冨洿 |
|--------|------|---------|------|
| 1 | 1, 2 | `feat(examples): create industry scenario directories with README and checklist` | examples/projects/industry/ |
| 2 | 3 | `docs(product): add Industrial Design System component catalog` | docs/01-product/ |
| 3 | 4 | `docs(product): add Industrial Components catalog` | docs/01-product/ |
| 4 | 5 | `docs(product): add SceneGraph architecture document` | docs/01-product/ |
| 5 | 6 | `docs(product): add StateExpression specification` | docs/01-product/ |
| 6 | 7, 8, 11 | `feat(ui): implement Industrial Design System QML component library` | src/IndustrialDesignSystem/ + src/StateExpression/ |
| 7 | 9, 10 | `feat(ui): implement Industrial Components QML library` | src/IndustrialComponents/ |
| 8 | 12 | `docs(examples): link v1 .hy baselines to coal-mining sub-scenarios` | coal-mining/ README.md |
| 9 | 13, 14 | `feat(scene): implement SceneGraph engine and belt-conveyor scene` | src/SceneGraph/ + coal-mining/belt-conveyor/ |

---

## Success Criteria

### 楠岃瘉鍛戒护
```powershell
# 鐩綍缁撴瀯楠岃瘉
Get-ChildItem -Path "examples/projects/industry/coal-mining" -Directory
# 棰勬湡: 7 涓瓙鐩綍

# 鏂囨。瀹屾暣鎬?
Get-ChildItem -Recurse -Filter "README.md" "examples/projects/industry/" | Measure-Object
# 棰勬湡: >= 11 (coal-mining 7 + 4 鏂拌涓?+ 宸叉湁)

# QML 缁勪欢楠岃瘉
Get-ChildItem -Recurse -Filter "*.qml" "src/IndustrialDesignSystem/" | Measure-Object
# 棰勬湡: 9 涓?

# resources.qrc 娉ㄥ唽楠岃瘉
Select-String -Path "*.qrc" -Pattern "Hy(Button|Panel|Card|StateIndicator|Table|Trend|AlarmBar|MetricCard|SummaryStrip|Pump|Valve|Motor|Belt|Camera|PipeAnimation|Tank|Gauge)"
# 棰勬湡: 鍏ㄩ儴鍖归厤

# QML 璇硶楠岃瘉
Get-ChildItem -Recurse -Filter "*.qml" "src/" | ForEach-Object { qmlscene --quit $_.FullName }
# 棰勬湡: 鍏ㄩ儴鏃犳姤閿?
```

### 鏈€缁堟鏌ユ竻鍗?
- [x] coal-mining/ 7 涓瓙鍦烘櫙鐩綍鍏ㄩ儴鍒涘缓
- [x] 4 涓柊琛屼笟鐩綍鍏ㄩ儴鍒涘缓
- [x] 鎵€鏈?README.md 鍖呭惈鍦烘櫙璇存槑 + tags + 椤甸潰杈圭晫
- [x] 4 涓彲鏄犲皠鐓ょ熆瀛愬満鏅殑 README 鍖呭惈鍩虹嚎鏄犲皠琛?
- [x] `industrial-design-system-catalog.md` 瀛樺湪
- [x] `industrial-components-catalog.md` 瀛樺湪
- [x] `scene-graph-architecture.md` 瀛樺湪
- [x] `state-expression-spec.md` 瀛樺湪
- [x] 9 涓?IDS QML 缁勪欢鍏ㄩ儴瀹炵幇
- [x] 8 涓?Industrial Components QML 缁勪欢鍏ㄩ儴瀹炵幇
- [x] 3 涓?StateExpression QML 鍩虹被鍏ㄩ儴瀹炵幇
- [x] 鎵€鏈夋柊 .qml 鍦?resources.qrc 涓敞鍐?
- [x] `qmlscene` 楠岃瘉鍏ㄩ儴缁勪欢鍙姞杞?
- [x] SceneGraph 鍘熷瀷鍙粠 JSON 鍔犺浇鍦烘櫙
- [x] belt-conveyor 瀹屾暣鍦烘櫙鍙繍琛?
- [x] 鏃?GPL-only/Commercial-only 渚濊禆寮曞叆
- [x] `.agents/` 鏈彈褰卞搷

---

---

---
