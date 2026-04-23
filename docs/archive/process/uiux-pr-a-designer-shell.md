# UI/UX PR-A Designer Shell

This phase restructures the active Designer shell into a clearer IDE-style workspace without changing the shared project model, save/open flow, or runtime contracts.

鏈樁娈靛皢褰撳墠娲诲姩鐨?Designer 澶栧３閲嶆瀯涓烘洿娓呮櫚鐨?IDE 椋庢牸宸ヤ綔鍙帮紝涓嶆敼鍙樺叡浜伐绋嬫ā鍨嬨€佷繚瀛?鎵撳紑閾捐矾鍜岃繍琛屾椂濂戠害銆?
## Scope

- compact the top header and reduce brand weight
- split the left side into `Activity Bar + Secondary Sidebar`
- turn the center workspace into `Page Tabs + Canvas Toolbar + Canvas + Bottom Panel`
- keep the right side as an inspector-oriented property area
- preserve existing project save/open/page-switch behavior

## 鑼冨洿

- 鏀剁缉椤舵爮锛岄檷浣庡搧鐗屽睍绀哄崰姣?- 灏嗗乏渚ф媶鎴?`Activity Bar + Secondary Sidebar`
- 灏嗕腑闂村伐浣滃尯鏀跺彛涓?`Page Tabs + Canvas Toolbar + Canvas + Bottom Panel`
- 淇濇寔鍙充晶涓洪潰鍚?inspector 鐨勫睘鎬у尯
- 淇濈暀鐜版湁宸ョ▼淇濆瓨/鎵撳紑/鍒嗛〉鍒囨崲琛屼负

## Out Of Scope

- runtime fullscreen refactor
- protocol backends
- binding or action engine rewrites
- project schema changes

## 涓嶅湪鏈樁娈?
- Runtime 鍏ㄥ睆鍖栭噸鏋?- 鍗忚鍚庣鎵╁睍
- binding 鎴?action 寮曟搸閲嶅啓
- project schema 鍙樻洿

## Implementation

- [`DesignerShell.qml`](/f:/workspace/scada/huayan/src/DesignerShell.qml)

