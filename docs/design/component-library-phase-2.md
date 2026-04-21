# 缁勪欢搴?Phase 2锛堝崕棰滐級

## 1. 绗簩鎵逛骇鍝佸寲鍩虹缁勪欢

| 缁勪欢鍚?| 璺緞 | 璇存槑 |
|--------|------|------|
| HySectionHeader | untime/qml/components/phase2/ | Section Header / 鏍囬鏉″３ |
| HySummaryRailItem | untime/qml/components/phase2/ | Summary Rail Item / 渚ф爮鎽樿椤瑰３ |
| HyBottomSummaryBand | untime/qml/components/phase2/ | Bottom Summary Band / 搴曢儴鎽樿甯﹀３ |
| HyAlarmTableRow | untime/qml/components/phase2/ | Table / Alarm Row 鍩虹澹?|
| HyToolbarStrip | untime/qml/components/phase2/ | Toolbar / Info Strip 鍩虹澹?|
| HyDataField | untime/qml/components/phase2/ | Data Field / Labeled Value 澹?|

## 2. 鍏变韩浠ょ墝鏄犲皠灞?

璺緞锛歚shared/designtokens/HySharedDesignTokens.qml

Designer 涓?Runtime 鍏辩敤鍚屼竴濂楄涔夊寲浠ょ墝锛孭hase 2 鏂板锛?
- 闃村奖 / 灞傜骇瀵规瘮浠ょ墝锛坄shadowElevation*銆乣shadowBlur*銆乣shadowAlpha*锛?
- 閫忔槑搴﹀眰绾т护鐗岋紙opacityDisabled銆乣opacityIdle銆乣opacityNormal銆乣opacityHover銆乣opacityActive銆乣opacityEmphasis*锛?
- 鐘舵€佹€佸彉鍖栦护鐗岋紙stateNormal銆乣stateSuccess銆乣stateWarning銆乣stateDanger銆乣statePulseSpeed銆乣stateTransitionMs锛?

## 3. Phase BI 浠ょ墝鎵╁睍

Phase BI 鏂板淇℃伅瀵嗗害 / 鍒嗛殧鐩稿叧浠ょ墝锛?
- densityCompactPadding: 4銆乣densityNormalPadding: 8銆乣densityRelaxedPadding: 12
- dividerHair: 1銆乣dividerSoft: 2銆乣dividerOpacity: 0.15銆乣dividerColor
- lineHeightTight: 14銆乣lineHeightNormal: 18銆乣lineHeightRelaxed: 24

鍚屾椂鍦?HyDesignTokens.qml锛圧untime 渚э級鍚屾鎵╁睍锛孌esigner 渚ч€氳繃 HySharedDesignTokens.qml 鏄犲皠浣跨敤銆?

## 4. 娲昏穬鍖哄潡鎺ュ叆缁撴灉

### Designer 娲昏穬鍖哄潡
- DesignerInfoCard锛氬凡鎺ュ叆 HySharedDesignTokens锛屾浛鎹㈢‖缂栫爜棰滆壊/鍦嗚/瀛楀彿銆?
- DesignerBottomPanel锛氫粠 DesignerShell.qml 鎻愬彇涓虹嫭绔嬬粍浠讹紝鎺ュ叆鍏变韩浠ょ墝銆?
- DesignerTemplateEntryPanel锛?*PR-BI 鏂版帴鍏?* HySharedDesignTokens锛屾浛鎹㈠叏閮ㄧ‖缂栫爜棰滆壊/瀛楀彿/闂磋窛銆?
- DesignerCanvasToolbar锛?*PR-BI 鏂版彁鍙?*涓虹嫭绔嬬粍浠讹紝浠?DesignerShell.qml 绾?40 琛屽唴鑱斾唬鐮佹媶鍑恒€?

### Runtime 娲昏穬鍖哄潡
- IndustrialOverviewSummaryRail锛?*PR-BI 鏂版帴鍏?* Phase2.HySectionHeader 缁勪欢锛屾浛鎹㈡墜鍔?header 鍖哄潡锛堢涓€寮?P0 鎬昏椤?State Rail 鍖哄潡锛夈€?
- IndustrialOverviewBottomSummary锛氬凡鎺ュ叆 HyDesignTokens锛屾浛鎹㈢‖缂栫爜瑙嗚鍊笺€?

## 5. Designer 缁勪欢鍒楄〃

| 缁勪欢鍚?| 璺緞 | 璇存槑 |
|--------|------|------|
| DesignerInfoCard | designer/qml/components/ | 淇℃伅鍗＄墖澹筹紝宸叉帴浠ょ墝 |
| DesignerBottomPanel | designer/qml/components/ | 搴曢儴闈㈡澘锛屽凡鎻愬彇骞舵帴浠ょ墝 |
| DesignerTemplateEntryPanel | designer/qml/components/ | 妯℃澘鍏ュ彛闈㈡澘锛孭R-BI 鏂版帴浠ょ墝 |
| DesignerBindingsActionsPanel | designer/qml/components/ | 缁戝畾/鍔ㄤ綔闈㈡澘 |
| DesignerPresetStatusCards | designer/qml/components/ | 棰勭疆鐘舵€佸崱鐗?|
| DesignerCanvasToolbar | designer/qml/components/ | **PR-BI 鏂版彁鍙?*锛岀敾甯冨伐鍏锋爮 |

## 6. IEC 61499 / 4diac 璺嚎

IEC 61499 / eclipse 4diac 闆嗘垚璺嚎宸茶惤搴撲簬 docs/architecture/iec61499-4diac-integration-roadmap-v1.md锛屼负涓暱鏈熶富绾块鍩嬪唴瀹广€侾R-BI 鏈柊澧?4diac 鍔熻兘寮€鍙戙€?

## 7. 涓嬩竴杞鍒?
1. 缁х画鎵╁ぇ Runtime 娲昏穬鍖哄潡鎺ュ叆鑼冨洿锛堢涓夊紶 P0 瑙嗛椤电殑 Operations Rail 鎴?Joint Band锛夈€?
2. 绗簩鎵圭粍浠跺湪鏇村 Runtime 椤甸潰涓浛浠ｆ棫纭紪鐮佸尯鍧椼€?
3. 缁勪欢鍏冩暟鎹户缁ˉ榻愮浜屾壒缁勪欢鐨勬牱寮忔帹鑽愬瓧娈点€?
4. IEC 61499 / 4diac 璺嚎淇濇寔"閲嶈浣嗕笉绱ф€?鐘舵€併€?