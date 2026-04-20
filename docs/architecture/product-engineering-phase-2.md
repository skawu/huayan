# 浜у搧宸ョ▼楠ㄦ灦 Phase 2锛圥R-BE锛?
## 鏈疆鐩爣
- 鍦ㄤ笉鍋氶〉闈㈡柊寮€鍙戠殑鍓嶆彁涓嬶紝缁х画鏀跺彛浜у搧宸ョ▼楠ㄦ灦銆?- 璁╂寮忔椿璺?root 鎵挎媴鏇村鍏ュ彛鑱岃矗锛岄檷浣庢棫鍏煎澹宠礋鎷呫€?- 鍦?ZIP 鍩虹嚎涔嬩笂琛ュ畨瑁呭櫒绾т氦浠橀鏋躲€?- 缁х画鎺ㄨ繘 install/deploy/package 涓婚摼鐨勫彲楠岃瘉鎬с€?
## 鍏煎澹充笅娌夌粨鏋?- Runtime锛氱獥鍙ｇ骇鍏ュ彛閰嶇疆锛坄title / visibility / flags`锛変粠 `runtime/RuntimeShell.qml` 涓嬫矇鍒?`runtime/qml/app/RuntimeApp.qml`銆?- Designer锛氱獥鍙ｆ爣棰橀厤缃紙`title`锛変粠 `src/DesignerShell.qml` 涓嬫矇鍒?`designer/qml/app/DesignerApp.qml`銆?- 鏃у３淇濈暀鍏煎鑱岃矗锛屾寮忔椿璺?root 涓嶅啀鍙槸绌?wrapper銆?
## 瀹夎鍣ㄧ骇楠ㄦ灦璺嚎
- 閲囩敤 **CPack + NSIS skeleton** 璺嚎锛圵indows锛夈€?- 鍦?`CMakeLists.txt` 涓皢 `CPACK_GENERATOR` 鏀跺彛涓?`ZIP;NSIS`锛屽苟琛ユ渶灏?NSIS 閰嶇疆锛?  - `CPACK_NSIS_DISPLAY_NAME`
  - `CPACK_NSIS_PACKAGE_NAME`
  - `CPACK_NSIS_CONTACT`
  - `CPACK_NSIS_ENABLE_UNINSTALL_BEFORE_INSTALL`
  - `CPACK_NSIS_MODIFY_PATH`
- 褰撳墠瀹氫綅鏄€滃畨瑁呭櫒楠ㄦ灦钀藉湴鈥濓紝鍚庣画鍐嶈ˉ瀹夎鍣?UI銆佺鍚嶅拰鍙戣绛栫暐銆?
## install/deploy/package 鏈疆鏀跺彛
- 鍦?`tools/product/Invoke-ProductPipeline.ps1` 澧炲姞 deploy 瀹屾暣鎬ф鏌ワ細
  - `SCADADesigner.exe`
  - `SCADARuntime.exe`
  - `qml/`
  - `plugins/platforms/qwindows.dll`
  - `dxcompiler.dll`
  - `dxil.dll`
- 澧炲姞 ZIP 鍖呰В鍘嬫牎楠岋紙鏍稿績鍙墽琛屽拰鎻掍欢鏄惁榻愬叏锛夈€?- 澧炲姞鍙€夊畨瑁呭櫒灏濊瘯鍙傛暟 `-EnableInstallerPackage`锛岀粺涓€杈撳嚭瀹夎鍣ㄧ敓鎴愮粨鏋滄垨閿欒銆?
## 鏈疆鐪熷疄宸ョ▼缁撴瀯鍔ㄤ綔
- 鏀跺彛 `designer/qml/app/` 涓?`runtime/qml/app/` 娲昏穬鍏ュ彛鑱岃矗锛氬叆鍙ｇ骇閰嶇疆闆嗕腑鍒?app root锛屾棫澹抽€愭閫€鍖栦负鍏煎灞傘€?- 鏀跺彛 `tools/product/` 涓?`tools/validation/` 鍏崇郴锛氫骇鍝佹祦姘寸嚎鑴氭湰缁熶竴涓叉帴楠岃瘉鑴氭湰锛屽苟杈撳嚭缁熶竴鎽樿瀵硅薄銆?
## UTF-8 鏃?BOM 鎵ц瑕佹眰
- 鏈疆鏂板/淇敼鐨勪腑鏂囨枃妗ｇ粺涓€ UTF-8 鏃?BOM銆?- 瀵规椿璺冩牱渚嬪拰鏂囨。鎵ц缂栫爜妫€鏌ワ紝閬垮厤鍚庣画缁堢鎴?CI 鍑虹幇涔辩爜鍥為€€銆?
## 涓嬩竴杞缓璁?- 缁х画涓嬫矇涓€鍧楀叆鍙ｉ偦杩戦€昏緫锛堢姸鎬佸垵濮嬪寲鎴栧弬鏁扮粍缁囷級鍒?app root銆?- 灏?NSIS 浠?skeleton 鎺ㄨ繘鍒板彲鐢熸垚绋冲畾瀹夎鍖咃紙鑻ョ幆澧冨叿澶?makensis锛夈€?- 鍦ㄦ祦姘寸嚎鑴氭湰涓鍔犫€減ackage 瀹夎鍚庡彲杩愯鈥濊嚜鍔ㄦ牎楠屾楠ゃ€?