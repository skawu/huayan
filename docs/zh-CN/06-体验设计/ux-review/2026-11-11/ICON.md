# 包 A · Designer 应用图标与品牌一致性（2026-11-11）

## 交付物
- **可编辑矢量源**：`assets/branding/huayan-designer-icon.svg`
  - 母题取自已批准品牌 `assets/branding/huayan-logo-single.png`（蓝色等轴立方体 + 开口门洞），
    **仅派生应用图标，未改动公司正式商标**（顶栏 Logo 仍用正式图）。
  - 品牌蓝：顶 `#2E9BFF` / 左 `#1B4FD8` / 右 `#2E7BF0`；透明底，粗几何面 + 白色“门洞”负空间。
- **多尺寸透明 ICO**：`apps/designer/huayan-designer.ico`
  - 含 **16/20/24/32/48/64/128/256** 真实逐尺寸帧（非单图缩小），脚本解析确认 8 条目。

## 一致性入口（同一 .ico，杜绝多图标）
- `apps/designer/app_icon.rc`：`IDI_ICON1 ICON "huayan-designer.ico"` → EXE 资源（Explorer / 任务栏 / Alt-Tab）。
- `resources.qrc:232`：`alias huayan-designer.ico` → `:/huayan-designer.ico`。
- `apps/designer/src/main.cpp:101`：`app.setWindowIcon(QIcon(":/huayan-designer.ico"))`（Qt 窗口图标）。
- 工作台顶栏 Logo：仍为正式品牌图 `huayan-logo-single.png`（未改；同源同色，视觉一致）。
- 打包（可选 NSIS，仅当存在 `makensis`）：`cmake/package/Packaging.cmake` 已设
  `CPACK_NSIS_MUI_ICON` / `CPACK_NSIS_MUI_UNIICON` 指向该 .ico；快捷方式指向 exe，自动继承新图标。

## 验证（真实 Windows exe，构建 `17:40:46`）
- ICO 结构：8 尺寸 + 透明底（脚本头解析）。
- **EXE 内嵌图标**：`System.Drawing.Icon.ExtractAssociatedIcon(HuayanDesigner.exe)` → 32×32，
  白/深底样张确认为新图形（`exe_icon_white.png` / `exe_icon_dark.png`）。
- **小尺寸真像素样张**：`icon_evidence_white.png` / `icon_evidence_dark.png`（16/20/24/32/48/64），
  `icon_256.png`。旧图标为“深黑实心底 + 细蓝线微缩”，新图标为透明底粗几何蓝色立方体 + 白色门洞，16px 仍可辨。
- **真实任务栏固定/未固定 + Alt-Tab 实时抓取**：**NOT VERIFIED**（需前台焦点；按指示不抢 Human 桌面，
  先验证 EXE/Qt 图标资源）。安装包图标：已配置，若未运行 `makensis` 则 **NOT VERIFIED**。
