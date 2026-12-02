# Designer 云端 Owner 设计增量 · 2026-12-02

本包沿用 [#1177](https://github.com/skawu/huayan/issues/1177)、[#930](https://github.com/skawu/huayan/issues/930) 与唯一 [PR #3109](https://github.com/skawu/huayan/pull/3109)。**D01–D04 合同候选 + D05 关键路径验证件已保存；D05 高保真未完成、D06 未通过；Human 实机 NOT ACCEPTED 不变。**

- [设计与反对性自审](DESIGN.md)：五项问题、23 页面能力映射、A/B 导航、上下文合同、UI 与图元、边界及缺口。
- [独立 Qt 工作台](Workbench.qml) 与 [窗口入口](Main.qml)：中保真可操作原型，无产品代码引用。
- [任务检查](tst_workbench.qml) 与 [最终结果](test-results.txt)：Qt 6.8.3 / Windows 11 / offscreen / Basic；5 个测试方法，另含 init/cleanup，总计 7 passed。
- `workbench-1920.png` / `workbench-1366.png` / `workbench-1280.png`：本地 Qt offscreen 截图，非真实 Designer EXE。见交付目录与 SHA256 清单；若未上传，不视作远端附件。

## 打开验证件

已安装 Qt 6.8.3 MSVC 版本的本机可在本目录运行：

```powershell
$env:QT_QUICK_CONTROLS_STYLE='Basic'
& 'C:/Qt/6.8.3/msvc2022_64/bin/qml.exe' Main.qml
```

该命令由用户主动运行时显示窗口。本轮没有强制前台或占用 Human 鼠标键盘。欢迎入口选择双泵站，点击“编辑主画面”；选择泵后用检查器追踪绑定、点位、设备，再“返回来源”。“校验”打开问题区，可注入引用错误并定位修复。“视图”菜单比较七区活动栏与融合导航候选。原型所有数据虚构；保存/恢复仅限会话内存，退出不会生成工程文件。

## 复现检查与截图

```powershell
$env:QT_QPA_PLATFORM='offscreen'
$env:QT_QUICK_CONTROLS_STYLE='Basic'
$env:QT_QPA_FONTDIR='C:/Windows/Fonts'
& 'C:/Qt/6.8.3/msvc2022_64/bin/qmltestrunner.exe' -input . -o test-results.txt,txt
```

运行位置需要可写，以保存截图和日志。测试使用合成指针和部分直接夹具设置，不能标为人工操作或完整黑盒验收。原型中的色值为对照 HyTokens 的设计映射，产品实现需复用正式 DesignSystem。

设计源读取锚点为 #3109 `e22969a8801ca950aeb102b31bbabcf47d7f918a`。PR 正文旧 SHA 与本地未推送回执分别记录，不混同。没有读取 GitHub Actions/Checks，没有新建 PR/分支/clone/worktree。正式基线原文未修改。
