# 璁捐浠ょ墝 V1锛堝崕棰滐級

## 1. 鐩爣
- 寤虹珛鍙鐢ㄣ€佸彲钀藉湴鐨勬牱寮忎护鐗屽叆鍙ｏ紝閬垮厤椤甸潰鍐呯‖缂栫爜瑙嗚鍊笺€?
- 涓?Runtime 涓?Designer 缁熶竴瑙嗚璇箟鎻愪緵鍩虹銆?

## 2. 浠ょ墝鍏ュ彛

| 灞傜骇 | 璺緞 | 璇存槑 |
|------|------|------|
| Runtime 浠ょ墝 | untime/qml/theme/HyDesignTokens.qml | Runtime 娲昏穬璺緞浣跨敤 |
| 鍏变韩浠ょ墝鏄犲皠灞?| shared/designtokens/HySharedDesignTokens.qml | Designer 涓?Runtime 鍏辩敤 |

## 3. 浠ょ墝鍒嗗眰涓庡懡鍚?Phase 2

### 棰滆壊
- 鑳屾櫙鑹诧細colorBgBase / colorBgPanel / colorBgPanelAlt
- 杈规鑹诧細colorBorder / colorBorderSoft
- 寮鸿皟鑹诧細colorAccent
- 璇箟鑹诧細colorSuccess / colorWarning / colorDanger
- 鏂囨湰鑹诧細colorTextPrimary / colorTextSecondary

### 闂磋窛
- spaceXs / spaceSm / spaceMd / spaceLg / spaceXl

### 鍦嗚
- adiusSm / radiusMd / radiusLg / radiusXl

### 鎻忚竟
- orderThin / dividerThin

### 瀛楀彿
- ontXs / fontSm / fontMd / fontLg / fontXl

### 闃村奖 / 灞傜骇瀵规瘮 Phase 2 鏂板
- shadowElevationLow / shadowElevationMid / shadowElevationHigh / shadowElevationHighest
- shadowBlurLow / shadowBlurMid / shadowBlurHigh
- shadowColorBase
- shadowAlphaLow / shadowAlphaMid / shadowAlphaHigh

### 閫忔槑搴﹀眰绾?Phase 2 鏂板
- opacityDisabled / opacityIdle / opacityNormal / opacityHover / opacityActive
- opacityEmphasisHigh / opacityEmphasisMid / opacityEmphasisLow / opacityOverlay

### 鐘舵€佸彉鍖?Phase 2 鏂板
- stateNormal / stateSuccess / stateWarning / stateDanger
- statePulseSpeed / stateTransitionMs

## 4. Phase BI 浠ょ墝鎵╁睍

### 淇℃伅瀵嗗害 / 鍒嗛殧 Phase BI 鏂板
- densityCompactPadding: 4銆乣densityNormalPadding: 8銆乣densityRelaxedPadding: 12
- dividerHair: 1銆乣dividerSoft: 2銆乣dividerOpacity: 0.15銆乣dividerColor
- lineHeightTight: 14銆乣lineHeightNormal: 18銆乣lineHeightRelaxed: 24

鍙岀鍚屾锛歚HyDesignTokens.qml锛圧untime 渚э級鎵╁睍鍚庯紝鍚屾鏄犲皠鍒?HySharedDesignTokens.qml锛圖esigner 鍏辩敤锛夈€?

## 5. 浣跨敤瑙勫垯
- 鏂板熀纭€缁勪欢蹇呴』浼樺厛浣跨敤浠ょ墝锛屼笉鍏佽鍐欐棰滆壊鍜屽渾瑙掋€?
- 椤甸潰灞傜粍浠跺厑璁镐繚鐣欏皯閲忚繃娓″€硷紝浣嗛渶閫愭鏇挎崲鍒颁护鐗屻€?
- 鍚屼竴璇箟锛堜緥濡傜姸鎬佽壊锛夊彧鑳戒娇鐢ㄧ粺涓€浠ょ墝锛岄伩鍏嶅悓涔夊鍊笺€?
- 鍏变韩浠ょ墝鏄犲皠灞傦紙HySharedDesignTokens锛変负 Designer 涓?Runtime 鍏辩敤锛屼紭鍏堜粠 Runtime 浠ょ墝鍚屾銆?

## 6. PR-BI 钀藉湴缁撴灉
- DesignerTemplateEntryPanel 鎺ュ叆 HySharedDesignTokens锛屾浛鎹㈠叏閮ㄧ‖缂栫爜棰滆壊/瀛楀彿/闂磋窛銆?
- IndustrialOverviewSummaryRail 鎺ュ叆 Phase2.HySectionHeader锛屾浛鎹㈡墜鍔?header 鍖哄潡銆?
- Designer 缁勪欢寮€濮嬪叡浜悓涓€浠ょ墝浣撶郴锛屼笉鍐嶅悇鑷嫭绔嬬‖缂栫爜銆?

## 7. 涓嬩竴杞鍒?
1. 缁х画鎵╁ぇ Runtime 娲昏穬鍖哄潡鎺ュ叆鑼冨洿銆?
2. Designer 娲昏穬淇℃伅闈㈡澘鍏ㄩ潰鎺ュ叆鍚屼竴濂楀叡浜护鐗屽叆鍙ｃ€?
3. 鎵╁睍闃村奖浠ょ墝鍦ㄩ潰鏉跨粍浠朵腑鐨勫疄闄呭簲鐢ㄣ€?
4. 缁欑粍浠跺厓鏁版嵁澧炲姞"鏍峰紡浠ょ墝鎺ㄨ崘椤?瀛楁銆?