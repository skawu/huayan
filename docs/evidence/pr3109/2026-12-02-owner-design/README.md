# Designer 云端 Owner 设计增量 · 2026-12-02

本包沿用 [#1177](https://github.com/skawu/huayan/issues/1177)、[#930](https://github.com/skawu/huayan/issues/930) 与唯一 [PR #3109](https://github.com/skawu/huayan/pull/3109)。**直接在原有 Qt 原型增量迭代，未重编总体方案。设计候选、D06 未通过；Human 实机 NOT ACCEPTED 不变。**

## 本轮实际变化

- `graphics/` 新增泵、储罐、阀门、仪表、文本五类独立 SVG：材质、设备结构、法兰与执行器可辨；双泵夹具包含供水罐、双泵、出口阀和压力仪表，管线从设备锚点连接。均为本轮绘制的设计候选，不替换已冻结正式资产。
- 画布新增手动缩放、平移、尺寸手柄、Ctrl 多选、左对齐、复制、删除、端口连接与撤销；“更多”菜单提供低频命令。副本保留设备关联，删除同步处理连线。
- 同一工程导航可进入设备实例、数据、逻辑、告警、历史和发布配置。可建立两个独立设备实例、分别改参数、关联图元与成员；拒绝类型不匹配关联。数据源名称、规则、告警上限、采样间隔和目标可在设计会话编辑，未接生产后端。
- 来源返回恢复手动缩放与平移；保存/恢复会话包含设备、连接和上述配置。首次创建重置工程配置，避免不同工程的夹具状态串入。
- 最终 QtTest：**9 个测试方法，含 init/cleanup 共 11 passed，0 failed**。新增合成指针拖动/尺寸手柄、实际文本键盘输入、参数独立与类型拒绝、跨域视口恢复、配置与连接恢复。仍有部分夹具直接设置与函数调用，不是全黑盒或人工试用。
- 本地重新生成三档工作台截图及 `graphic-families.png` 并实际阅图；中文无缺字。截图为 Qt offscreen 渲染，未冒充产品 EXE 或真实桌面。

剩余限制：类型定义/应用角色完整编辑、稳定身份页签与关闭、交互中的拖放预览、全快捷键/焦点、保存失败/修订冲突尚未完成；会话保存仍为内存。工程任务目前只在独立设计夹具中验证，不能称真实 .hy 往返、RuntimePackage 发布或完整七域产品验收通过。原 [DESIGN.md](DESIGN.md) 保留为上一轮设计快照，其中“图元共用轮廓、手动视口/尺寸/多选未做”等描述以本轮可运行源及上述结果为更新；不重复改写该总体文件。

## 文件与复现

- [设计与反对性自审](DESIGN.md)：五项问题、23 页面能力映射、A/B 导航、上下文合同、UI 与图元、边界及缺口。
- [独立 Qt 工作台](Workbench.qml) 与 [窗口入口](Main.qml)：中保真可操作原型，无产品代码引用。
- [任务检查](tst_workbench.qml) 与 [最终结果](test-results.txt)：Qt 6.8.3 / Windows 11 / offscreen / Basic；9 个测试方法，另含 init/cleanup，总计 11 passed。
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
