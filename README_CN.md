# 鍗庨 SCADA 绯荤粺

Huayan 鏄竴涓熀浜?Qt 6.8 LTS 鐨?SCADA 椤圭洰锛屽綋鍓嶉噰鐢?Designer / Runtime 鍒嗙鏋舵瀯銆?
## 褰撳墠娲诲姩鏋舵瀯

- 椤跺眰鏋勫缓鍏ュ彛锛歚CMakeLists.txt`
- 鍏变韩搴擄細`shared/`
- Designer 鍙墽琛岀洰鏍囷細`designer/`
- Runtime 鍙墽琛岀洰鏍囷細`runtime/`
- 褰撳墠娲诲姩 Designer 澹冲眰锛歚src/DesignerShell.qml`
- 褰撳墠娲诲姩 Runtime 澹冲眰锛歚runtime/RuntimeShell.qml`
- Runtime 椤甸潰瑁呴厤灞傦細`runtime/RuntimeProjectScene.qml`
- 鍏变韩宸ョ▼ schema锛歚schemas/`

## 浠撳簱缁撴瀯

```text
huayan/
鈹溾攢鈹€ CMakeLists.txt
鈹溾攢鈹€ designer/
鈹?  鈹溾攢鈹€ CMakeLists.txt
鈹?  鈹斺攢鈹€ src/designer_entry.cpp
鈹溾攢鈹€ runtime/
鈹?  鈹溾攢鈹€ CMakeLists.txt
鈹?  鈹溾攢鈹€ src/main.cpp
鈹?  鈹溾攢鈹€ RuntimeShell.qml
鈹?  鈹斺攢鈹€ RuntimeProjectScene.qml
鈹溾攢鈹€ shared/
鈹?  鈹溾攢鈹€ core/services/
鈹?  鈹溾攢鈹€ core/project/
鈹?  鈹溾攢鈹€ core/widgets/
鈹?  鈹斺攢鈹€ resources/
鈹溾攢鈹€ src/DesignerShell.qml
鈹溾攢鈹€ qml/plugins/
鈹溾攢鈹€ schemas/
鈹溾攢鈹€ docs/architecture/
鈹溾攢鈹€ docs/schema/
鈹溾攢鈹€ examples/
鈹斺攢鈹€ tests/qml/
```

## 褰撳墠鑳藉姏

- 鍏变韩宸ョ▼妯″瀷涓?JSON 鏂囦欢璇诲啓
- 鎺т欢鍏冩暟鎹敞鍐岃〃涓庢帶浠跺伐鍘?- 鍩轰簬 `pages[].items[]` 鐨?Runtime 椤甸潰瑁呴厤
- 鏈€灏?Runtime 缁戝畾锛歚tag -> property`
- 鏈€灏?Runtime 鍔ㄤ綔锛歚writeTag`銆乣setProperty`銆乣switchPage`
- Designer 鐨勪繚瀛?鎵撳紑閾捐矾宸插榻愬埌鍏变韩宸ョ▼妯″瀷

## 鏋勫缓

椤圭洰閰嶇疆涓庢瀯寤洪€氳繃褰撳墠娲诲姩鐨勯《灞?CMake 鍏ュ彛椹卞姩銆?
```bash
./build.sh
```

鍦ㄦ湰浠撳簱宸ヤ綔娴佷腑锛屾瀯寤轰笌杩愯鐢变娇鐢ㄨ€呮墜鍔ㄦ墽琛屻€?
## 鏂囨。

- 鏂囨。瀵艰埅锛歚docs/documentation-map.md`
- 鏋舵瀯瀹¤锛歚docs/architecture/current-state-audit.md`
- 鏈€缁堟灦鏋勭姸鎬侊細`docs/architecture/final-state-summary.md`
- 閬楃暀浠ｇ爜閫€浼戣鏄庯細`docs/architecture/legacy-code-retirement.md`
- 宸ョ▼ schema锛歚docs/schema/project-schema.md`
- 椤甸潰 schema锛歚docs/schema/page-schema.md`

## 宸ュ叿鑴氭湰

- 褰撳墠鏋勫缓杈呭姪鑴氭湰锛歚build.sh`
- 褰撳墠 Windows 鏋勫缓鑴氭湰锛歚build.bat`
- 褰撳墠鍚姩鍣細`scada_launcher.sh`
- 褰撳墠鐜閰嶇疆鑴氭湰锛歚setup_env.sh`

## 褰撳墠鐘舵€?
鏃х殑鍗曚綋鍏ュ彛銆佸凡鎻愪氦鐨勭敓鎴愪骇鐗┿€佷粛鐒朵緷璧栨棫 `src/core` 鐨?C++ 绀轰緥/娴嬭瘯鑴氭墜鏋躲€佸凡缁忚劚绂绘椿鍔ㄩ摼璺殑 shared 閬楃暀妯″潡锛屼互鍙婅繃鏃剁殑閲嶆瀯/楠屾敹鑴氭湰锛屽凡缁忎粠褰撳墠娲诲姩浠撳簱璺緞涓€€浼戙€?
