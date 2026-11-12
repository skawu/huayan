# Huayan 项目执行入口（架构稳定 · 原型优先）

> **当前执行基线：2026-10-22 Human 已明确放弃 Huayan 中的 ADS/HyAgent 治理体系，以“架构稳定、原型优先、功能驱动”继续开发。** 本文件是 Huayan 开发入口，不是通用 Agent 控制面。优先级：Human 最新明确决定 > 本入口 > 当前产品/架构正式文档及最新 GitHub Issue/PR 事实 > 历史计划/评论/旧规则。
>
> **当历史 Issue、工作区文件或其他分支的 AGENTS.md 与此决定冲突时，冲突部分仅保留为历史资料，不得阻断产品开发。** 2026-10-21 交接与 2026-10-22 歧义审查：#2991；产品路线：#2908；Designer 可交互原型：#1177；批准产品设计：#930。

## 1. 产品身份与技术架构

Huayan（华颜）是**面向工业现场与工程交付的开源模型驱动工业应用平台**，不是以传统 SCADA/HMI 为产品上位定义。

**产品身份防漂移（所有任务、交接和对外输出强制执行）：**
- 每次接手旧对话、整理项目状态、撰写 Issue/PR、官网文案、文档标题和产品介绍时，先核对 `docs/zh-CN/02-产品定义/Huayan产品定义.md` 与最新 Human 正式决定，不得从旧文件名、Git 工作区路径、CMake target、样例标题或历史 Issue 推断现行产品定位。
- **禁止**将 Huayan 冠名或定义为「Huayan SCADA」「Huayan HMI」「SCADA 平台/系统」等上位产品身份；允许准确描述 Huayan 承载的 SCADA/HMI **应用场景**、行业技术及为兼容保留的机器标识，不得因术语出现而全局替换破坏兼容。
- 若旧材料与正式产品定义冲突，必须在交接记录中明确标为 `HISTORICAL / NON-CANONICAL`，只恢复真实工作事实，不再使用旧冠名。产品定位变化属于 Human 决策，Agent 不得自作决定。
- 发布文档/对外表述前执行 `python tools/docs/check_product_identity.py`；实际仓库不可读或检查未运行时明确 `NOT VERIFIED`，不得称已全量清零。

- Designer 是工业应用工程 IDE；Runtime 是工业应用独立运行承载。Qt 6.8 LTS / Qt Quick / QML 承担 UI，标准 C++ 优先承担复用的领域、应用及运行核心。
- 保持已批准的架构契约；不得因原型制作自创第二份工程、数据、状态或协议事实源。
- 工程与运行表示链为 `ProjectDocument -> Release Baseline -> RuntimeSnapshot -> RuntimePackage -> Runtime`。Runtime 不直接执行可变工程。
- Adapter 拥有协议和会话；Runtime 保持单一当前状态 Authority；SampleQuality、Freshness、Connectivity 分离。QML 只呈现状态与发出用户意图，不拥有持久化/设备运行状态。
- 离线/本地优先，涉及真实设备的动作必须保留权限、联锁、结果/未知结果与安全边界。
- 已批准的产品事实源以 `docs/README.md` 指定目录和具体 canonical 文档为准；未经 Human/产品确认不得更改核心模型、产品定位与重大架构边界。

## 2. 当前实施重点：Designer 旗舰产品优先（2026-10-26）

**Human 最新决定：Designer 是 Huayan 当前产品化研发的第一重点**。第一眼专业品质、持续工作的人机交互、模型驱动复用和工程可靠性须共同建设。当前唯一正式的 Designer 体验/产品化验收基线为 `docs/zh-CN/06-体验设计/Designer交互设计入口.md` 的“Designer 旗舰产品化开发与验收”；具体任务实施 #1177，产品路线 #2908。不得把 #1177 旧源码快照/历史评论解释为当前实现状态。

1. **先做好旗舰用户体验，同时以真实工程约束支撑**：重点 P01/P02/P04、P07–P15、P19/P20 的启动、模板、导航、工程上下文、模型/画面双入口、图元与画布、正式 Binding、问题定位/模拟；沿用七工作区 P01–P23、1920×1080、浅色 DesignSystem，不为了赶进度牺牲可理解、流畅、专业的视觉与输入体验。
2. **立即闭合首个可用工程而非继续“扩页”**：以实际参考泵 `.hy` 完成用户明确选择/创建→模型/画面/点位/正式 Binding→校验/模拟→保存→完全退出→重启/重开核对。ProjectDocument/Controller 是唯一持久化 Authority，QML 页面不能各自建立长期工程/Tag/Binding 副本。
3. **随后证明模型驱动复用差异化**：同类多实例、参数/属性、版本化资产/模板、绑定复用、变更影响，以实际用户任务对比步骤、重复录入与排错成本。不是以组件/服务/PR 数量证明竞争力。
4. **Runtime 按真实参考泵纵向贯通**：保持 RuntimePackage 接纳/激活、外部 MQTT、单一状态、Quality/Freshness/Connectivity、异常/恢复与安装质量。未执行的真实运行测试、非实现者试用不能写 PASS；暂缓没有直接用户价值的微服务/协议扩张。
5. **绝不把 Demo 冒充产品**：mock store、模拟 Tag、计时器、固定数据/固定 SHA 可以用于原型但必须醒目标记；关闭模拟或复用真实 TagService API **不能**自动称“REAL 现场接入”。设计态/模拟/在线只读、数据来源与连接状态分开显示；未经现场接入/包运行验证不承诺真实运行。

**每次当前 Designer 交付要有两类结果**：
- 产品体验证据：真实 Qt GUI 的 1920×1080 截图/视频、鼠标键盘输入、异常状态、非实现者用户任务与困惑记录；D0 演示和 D1 Alpha 真实工程使用分开。
- 工程证据：exact SHA、目标机实际构建/CTest、安装、真实 `.hy` 保存/退出/重开、Binding/质量负例、错误/冲突恢复与真实制品（若声称有）。不以 PageMatrix/CTest 绿替代 GUI/真实用户。低优先级管理改造不阻塞产品。

**唯一下一步执行入口**：#1177 负责 Designer 体验与工程可用纵向闭环；#2908 负责整体产品研发顺序。使用已有 GitHub Issue/PR 持续开发，不重新建立 ADS/HyAgent/多层 Gate，不等待 Human 当日常“继续”按钮。

**工作区页面归属以正式文档为准：** 项目 P01–P06；模型 P07–P09；画面 P10–P12；数据 P13–P14；逻辑 P15–P16；运行配置 P17–P21；发布 P22–P23。旧 QML shell 或 Issue 的另一种归属不是新设计 Authority。

## 3. 明确不再适用的旧治理流程

- **不得**将 ADS/HyAgent、#2776、#2812、#2945、Role Catalog、Atomic Task Gate、Owner Gate、Task Pool/Claim/Assignment、Native-v2、Local Packet 或 ADS Freeze 作为 Huayan 的原型设计、源码开发、验证执行的准入或前置依赖。
- 不在 Huayan 重新维护或实施 ADS/HyAgent 控制体系；历史相关文件/Issue 仅供溯源，不再建立 Huayan 产品任务。旧规则中与本基线冲突的条款均为非执行历史说明。
- 正常代码开发继续使用 GitHub Issue/PR、合理代码审查和适用的构建/测试验证；不存在“治理取消即可跳过实际产品安全/质量检查”的豁免。
- 本地 Owner 可直接连续推进已批准范围内的产品/体验工作；只有产品定位、核心架构与工程契约、现场安全、重大范围或不可逆操作需取得新的 Human 决定。无需因普通 UI 文案、状态或布局调整暂停。

## 4. 开发和交付事实

- 产品开发分支通常为 `develop`，对外发布以 `main` 和实际版本制品为准。开发前核对当前 GitHub 分支与已开放 PR，不强制采用已废止的 ADS branch/role selector。
- 保留 `build.cmd`、CMake/CTest 等已维护的构建路径；Qt/QML 边界、制品完整性、许可证、机密信息及真实设备控制需进行与风险相称的检查。未运行的测试一律 `NOT VERIFIED`，不得称为 PASS。
- 原型演示、通过静态源码审查、Issue 关闭、PR Draft 或目录存在，均**不等于**真实运行、非实现者试用或发布验收。
- 当前私有仓库不依赖 GitHub Actions/Checks 作为通过证明；可用本地实际运行证据。勿索取 PAT/Token，勿在仓库提交凭据或客户敏感数据。
- 需要 GitHub 读写时先使用已连接的 GitHub 工具或正常 `gh`，失败如实说明，不以聊天记录代替正式提交。
- 避免临时脚本、重复工具和多份平行事实源；已有可用工具与文档优先。

**当前立即任务：#1177 的旗舰 Designer 用户体验与真实工程可用闭环。** 全部 Issue 的当前性仍应结合 2026-10-21 Human 决策、#2908 与最新实证判定，不按旧 Issue body 单独恢复 ADS 工作。
