# Memory Index

物理存储权威位置：`F:\workspace\scada\workbuddy\huayan\.codebuddy\memory\`。用户目录中的同名路径只是兼容 Junction。

权威顺序：当前用户指令/显式上下文 > 当前仓库与真机证据 > `.codebuddy/rules/` > 本 MEMORY.md > Skills/MCP/Hooks。Human 的反馈按意图理解并合理化执行，不按字面机械执行。日期日志、状态快照和已被新规则取代的历史内容不保留在活跃记忆中。

## 协作与执行

- [工作优先级](feedback_operating_priorities.md) — 效率/Token/质量/规范/约束优先，不做展示性复盘。
- [产品要求与 UI/UX 细节边界](feedback_product_scope_vs_uiux_details.md) — 首页字段/布局细节不是产品决策，不得当约束排除审计项。
- [失败任务处置规则](../../rules/failed-task-disposition.md) — failed 必须判定不再执行/前置完成后再执行/修复后重跑，禁止悬空。
- [耗时来源约束](../../rules/codebuddy-resource-authority.md) — 总耗时只认 IDE 可见计时，禁止 Agent 自造起止或输出耗时分析段。
- [本地 Owner 自主连续推进](feedback_local_cloud_owner_split.md) — 既定目标内自主推进；仅具体阻塞提一次请求；NOT VERIFIED 不外包为授权请求。
- [优先推进功能开发](feedback_prefer_feature_dev.md) — 不为非必要测试拖慢功能交付；测试与契约对齐后可以调整。
- [命令 shell 可能切换](feedback_shell_ambiguity.md) — 写健壮命令，不把环境语法差异误判为执行失败。
- [自主构建与验证](feedback_build_autonomously.md) — build/test 自行执行，不把常规验证变成问题。
- [构建体系必须可用](feedback_build_system_usability.md) — 单命令构建并支持真实 GUI 体验。
- [验证以运行为准](feedback_verify_by_running.md) — 编译绿灯不等于工作台可加载。
- [验证后继续推进](feedback_verify_wrap_continue.md) — 构建验证、收口，然后继续下一片，不以收尾为由停下。
- [Owner 授权与角色](feedback_owner_authority.md) / [Owner role](feedback_owner_role.md) — 已授权范围内完成交付，不把决策权外包。
- [需要时才确认](feedback_ask_with_necessity.md) — 决策点用可点击选项并带推荐；常规执行不打断。
- [不要偷偷停下](feedback_no_sneaky_stop.md) — 停止前必须自审并交付结果。
- [不要把 NOT VERIFIED 伪装成授权请求](feedback_no_standing_authorization_asks.md) — 如实标注后继续可做事项。
- [工作空间沙箱边界](feedback_workspace_sandbox.md) — 工作区内放开，工作区外仅拒有风险操作。
- [优先采用成熟方案](feedback_mature_practices_no_reinvention.md) — 不发明替代体系，注释写 WHAT/WHY。
- [测试按风险相称](feedback_test_proportionality.md) — Draft 阶段跑受影响测试与反例，不默认全量。
- [C++ class/struct 同名门禁](feedback_class_name_duplication_gate.md) — 新增同名类型会触发治理门禁。
- [堆叠 PR 的 CMake 目标冲突](feedback_stacked_pr_cmake_conflict.md) — 同一区段追加测试目标会冲突。
- [QML qmllint 避坑](feedback_qml_lint_gotchas.md) — Popup、枚举、布局 anchors 的常见伪报与定位方式。
- [headless QML 实例化](feedback_headless_qml_instantiation.md) — QQuickItem 派生树需要 QGuiApplication。
- [截图小字不可靠](feedback_screenshot_text_reliability.md) — 文字级结论必须高清裁剪或源码/断言核验。
- [桌面自动化坐标与 UIA](reference_desktop_automation.md) — 缩放坐标、原生对话框、UIA 缺口处理。
- [构建 preset 与 qrc 重嵌](reference_build_preset_and_qrc.md) — QML 改动需 touch qrc 再构建。
- [保护性门禁不可绕过](feedback_owner_override_stale_governance.md) — 形式流程可省，质量门禁与真机证据不可省。

## Huayan 产品与 Designer

- [Huayan Designer 术语与定位](feedback_huayan_designer_terminology.md) — 模型驱动工业应用组态设计器；禁旧英文监控缩写。
- [正式设计文档基线](project_design_doc_baseline.md) — 签署/正式稿确认的布局、生命周期、模板、发布与验收边界。
- [以真实任务/领域职责组织 Designer](feedback_domain_tasks_not_p_pages.md) — Pxx 只是兼容路由键，表达用领域意图。
- [Runtime 数据状态 canonical 契约](project_runtime_data_state_contract.md) — Tag 三轴状态、七态、断连/历史/无值规则。
- [工程闭环以真实可用衡量](feedback_configuration_editor_must_work.md) — 创建→配置→绑定→保存→退出→重开。
- [真实桌面可达与后台抓图](project_gui_env_real_desktop.md) / [后台窗口捕获](feedback_background_window_capture.md) / [Designer 真机 GUI 验证](feedback_desktop_gui_verification.md) — 真机窗口可用；不抢前台，PrintWindow/UIA 取证。
- [设计层级必须落到交互](feedback_design_hierarchy_serves_ux.md) — 元素/套件/组合/模板要形成组态动作。
- [稳定容器与状态单点表达](feedback_stable_widget_interaction.md) — 模式切换只换内容，工程状态只说一次。
- [设计必须有依据](feedback_design_must_have_basis.md) — 规范、Human 决策、推断、未确认项分开。
- [Human 建议需合理化](feedback_rationalize_human_suggestions.md) — 先抽象设计问题，再按语义/事实/规范改进。
- [系统性理解 Human 意图](feedback_systematic_human_intent.md) — 不逐句打补丁，先建立统一交互模型。
- [UI 必须由设计 Skill 加持](feedback_use_design_skills.md) — 加载 huayan/ui-ux/design-system-gate/ux-audit。
- [首页设计决策](project_home_design_decisions.md) — 三模式、唯一工程状态、可读摘要、顶部对齐。
- [Shell 单元契约](feedback_shell_unit_contract.md) — 全局/工程/工作区/选择单元边界清楚。
- [桌面 IDE 视觉语言](feedback_no_html_web_style_prototype.md) — 禁 Web dashboard 大卡片、大留白、右上 CTA 组。
- [细节工作等于用户交互打磨](feedback_detail_work_means_user_interaction_polishing.md) — 在运行界面逐点改善可见体验。
<!-- ide-memory-index:start -->
- [本地 Git 异常时使用 7890 代理](ide-e3098452-f746-4ae6-8050-beb29165c2f6.md)
<!-- ide-memory-index:end -->
