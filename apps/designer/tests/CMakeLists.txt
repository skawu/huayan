# HuayanDesigner 测试目标
#
# 三类：
#   1. DesignSystem 状态矩阵/模块链路（QtQuickTest 与渲染证据，独立依赖）
#   2. Shell/QML 契约与闭环（offscreen 驱动真实壳 + 真实持久化 Authority）
#   3. 纯 C++ 持久化/投影契约（不加载 QML）
# 目标名、CTest 名、工作目录与 include/链接清单由 cmake/DesignerCommon.cmake 统一收敛，
# 新增用例只需一行 huayan_designer_add_qml_test / _add_unit_test。

find_package(Qt6 6.8 REQUIRED COMPONENTS QuickTest)

huayan_designer_create_test_objects()

set(_ds_test_src "${HUAYAN_DESIGNER_TESTS_QML_DIR}")
set(_ds_module_src "${HUAYAN_REPO_ROOT}/apps/common/qml/Huayan/DesignSystem")

# ── 1) DesignSystem：QML 状态矩阵（驱动真实事件与公共属性） ──
add_executable(HuayanDesignerStateMatrix
    "${_ds_test_src}/tst_controls_main.cpp"
    "${_ds_test_src}/designsystem.qrc"
)
target_link_libraries(HuayanDesignerStateMatrix PRIVATE
    Qt6::Core Qt6::Quick Qt6::Qml Qt6::QuickTest
)
target_compile_definitions(HuayanDesignerStateMatrix PRIVATE
    DS_DESIGN_SYSTEM_SRC="${_ds_module_src}"
)
add_test(NAME Designer.DesignSystem.StateMatrix
    COMMAND HuayanDesignerStateMatrix
    WORKING_DIRECTORY "${_ds_test_src}")
set_tests_properties(Designer.DesignSystem.StateMatrix PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# ── 1b) DesignSystem：模块/导入链路与样式散值检查（C++） ──
add_executable(HuayanDesignerModuleCheck
    "${_ds_test_src}/tst_designsystem_module.cpp"
    "${_ds_test_src}/designsystem.qrc"
)
target_link_libraries(HuayanDesignerModuleCheck PRIVATE
    Qt6::Core Qt6::Quick Qt6::Qml Qt6::Test
)
target_compile_definitions(HuayanDesignerModuleCheck PRIVATE
    DS_DESIGN_SYSTEM_DIR="${_ds_module_src}"
)
add_test(NAME Designer.DesignSystem.ModuleCheck
    COMMAND HuayanDesignerModuleCheck
    WORKING_DIRECTORY "${_ds_test_src}")
set_tests_properties(Designer.DesignSystem.ModuleCheck PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# ── 1c) DesignSystem：1920x1080 状态矩阵证据渲染（offscreen 截图，仅用于验收） ──
add_executable(HuayanDesignerStateMatrixEvidence
    "${_ds_test_src}/evidence_main.cpp"
    "${_ds_test_src}/designsystem.qrc"
)
target_link_libraries(HuayanDesignerStateMatrixEvidence PRIVATE
    Qt6::Core Qt6::Quick Qt6::Qml
)
target_compile_definitions(HuayanDesignerStateMatrixEvidence PRIVATE
    DS_TEST_QML_DIR="${_ds_test_src}"
    DS_DESIGN_SYSTEM_SRC="${HUAYAN_REPO_ROOT}/apps/common/qml"
)
add_test(NAME Designer.DesignSystem.Evidence
    COMMAND HuayanDesignerStateMatrixEvidence
            "$<TARGET_FILE_DIR:HuayanDesignerStateMatrixEvidence>/design-system-state-matrix.png"
    WORKING_DIRECTORY "${_ds_test_src}")
set_tests_properties(Designer.DesignSystem.Evidence PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# ── 2) 应用壳契约：7 工作区、welcome-publish 路由和工作区上下文恢复（AT-02） ──
huayan_designer_add_qml_test(RouteContract tst_shell_contract.cpp)

# #132: opt-in candidate resource, never loaded by the default product shell.
huayan_designer_add_qml_test(CanvasCenteredA0 canvas_centered_a0_main.cpp
    "${HUAYAN_DESIGNER_QML_DIR}/shell/canvas_a0.qrc")
target_compile_definitions(HuayanDesignerCanvasCenteredA0 PRIVATE
    A0_PUMP_SAMPLE="${HUAYAN_REPO_ROOT}/examples/projects/pump-station-monitoring-canonical.hy"
    A0_TANK_SAMPLE="${HUAYAN_REPO_ROOT}/examples/projects/tank-level-monitoring-canonical.hy"
    A1_DUAL_PUMP_SAMPLE="${HUAYAN_REPO_ROOT}/examples/projects/dual-pump-monitoring-canonical.hy")
target_sources(HuayanDesignerCanvasCenteredA0 PRIVATE "${HUAYAN_DESIGNER_DIR}/src/hydesignerappearance.h")
add_test(NAME Designer.Shell.CanvasCenteredA1
    COMMAND HuayanDesignerCanvasCenteredA0 --a1)
set_tests_properties(Designer.Shell.CanvasCenteredA1 PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
add_test(NAME Designer.Shell.CanvasCenteredB1a COMMAND HuayanDesignerCanvasCenteredA0 --b1a)
set_tests_properties(Designer.Shell.CanvasCenteredB1a PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")



# ── 2b) #1177/#2991：23 页全路由机械走查（IA 归属 + 死链 + 上下文保持） ──
huayan_designer_add_qml_test(PageMatrix shell_page_matrix_main.cpp)
target_compile_definitions(HuayanDesignerPageMatrix PRIVATE
    PAGE_MATRIX_SAMPLE_PATH="${HUAYAN_REPO_ROOT}/examples/projects/pump-station-monitoring-canonical.hy")

# ── 2c) 应用壳 1920x1080 截图证据（带输出路径与 Head 溯源） ──
add_executable(HuayanDesignerShellEvidence
    "${_ds_test_src}/shell_evidence_main.cpp"
    ${HUAYAN_DESIGNER_QRC_RESOURCES}
)
target_link_libraries(HuayanDesignerShellEvidence PRIVATE
    Qt6::Core Qt6::Quick Qt6::Qml Qt6::QuickControls2 Qt6::QuickLayouts
)
add_test(NAME Designer.Shell.Evidence
    COMMAND HuayanDesignerShellEvidence
            "$<TARGET_FILE_DIR:HuayanDesignerShellEvidence>/designer-at02-shell-1920x1080.png"
    WORKING_DIRECTORY "${_ds_test_src}")
# 记录当前 git Head 供视觉证据 manifest 溯源（配置期读取，失败则留空）。
find_package(Git QUIET)
if(NOT GIT_EXECUTABLE)
    set(GIT_EXECUTABLE "git")
endif()
execute_process(
    COMMAND "${GIT_EXECUTABLE}" rev-parse HEAD
    WORKING_DIRECTORY "${HUAYAN_DESIGNER_DIR}"
    OUTPUT_VARIABLE _at02_evidence_head
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET)
if(NOT _at02_evidence_head)
    set(_at02_evidence_head "unknown")
endif()
set_tests_properties(Designer.Shell.Evidence PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;AT02_EVIDENCE_HEAD=${_at02_evidence_head}")

# ── 首次使用闭环专项（任务 A-D）：落 projectOverview + 概览事实 + 验证失效 + 复制画面 + 重开保真 ──
huayan_designer_add_qml_test(FirstuseFlow firstuse_flow_main.cpp)
target_compile_definitions(HuayanDesignerFirstuseFlow PRIVATE
    PUMP_SAMPLE_PATH="${HUAYAN_DESIGNER_DIR}/../../examples/projects/pump-station-monitoring-canonical.hy")

# ── 领域导航：用真实业务流证明设备复用/定位/绑定不靠 Pxx 页面跳转串联 ──
huayan_designer_add_qml_test(DomainNavigation domain_navigation_main.cpp)
target_compile_definitions(HuayanDesignerDomainNavigation PRIVATE
    PUMP_SAMPLE_PATH="${HUAYAN_DESIGNER_DIR}/../../examples/projects/pump-station-monitoring-canonical.hy")

# ── 2d) #1177/#2991 闭环真实运行证据：加载生产壳 → 建工程 → 加图元+绑定 → 保存 → 重开 → 断言恢复 ──
huayan_designer_add_qml_test(ClosedLoop closed_loop_main.cpp)

# ── 2e) #1177：真实页面行为探针（注册表 maturity: real 的每页必须有对应运行时证据） ──
huayan_designer_add_qml_test(RealPageBehavior real_page_behavior_main.cpp)

# ── 2f) #1177 P0-B：真实工程路径验证（真实 canonical .hy，6 个画面对象几何/属性/Binding 往返） ──
huayan_designer_add_qml_test(RealPumpStation real_pump_station_main.cpp)

# ── 2g) #1177 ENG-P0：bindings Binding 完整生命周期（新增/修改/解除/双对象/稳定 id） ──
huayan_designer_create_qml_test(BindingLifecycle binding_lifecycle_main.cpp)
# Four independent processes preserve all 449 original assertions in order
# after removing the 21 repeated setup assertions (Windows qualification
# run 52714274048). Each retains the original CI 180s limit.
foreach(_binding_group IN ITEMS 6 7 3 4)
    huayan_designer_register_qml_test(BindingLifecycle.G${_binding_group}
        HuayanDesignerBindingLifecycle --qualification-group=${_binding_group})
    set_tests_properties(Designer.Shell.BindingLifecycle.G${_binding_group}
        PROPERTIES TIMEOUT 180)
endforeach()
# Full-platform verify (including nightly) and release retain the integrated
# original no-argument entry in addition to the independent gate. Legacy
# explicit builds without a scope retain that original entry as well.
if(HUAYAN_SCOPE STREQUAL "full-platform" OR NOT HUAYAN_SCOPE)
    huayan_designer_register_qml_test(BindingLifecycle HuayanDesignerBindingLifecycle)
    set_tests_properties(Designer.Shell.BindingLifecycle PROPERTIES TIMEOUT 180)
endif()

# ── 2h) #1177：右侧检查器真实可操作验证（真实控件路径，不用内部 apply 函数） ──
huayan_designer_add_qml_test(InspectorEdit inspector_edit_main.cpp)
huayan_designer_add_qml_test(DesktopAppearance desktop_appearance_main.cpp "${HUAYAN_DESIGNER_DIR}/src/hydesignerappearance.h")
huayan_designer_add_qml_test(ModernPresentationAsset modern_presentation_asset_main.cpp "${HUAYAN_DESIGNER_DIR}/src/hydesignerappearance.h")

# ── 2i) #1177：画布「再制（Ctrl+D）」在删除图元后不得生成重复 objectId ──
huayan_designer_add_qml_test(DuplicateId duplicate_id_main.cpp)

# ── 2j) #1177 P0：首次保存保留 behavior/monitoring 全 slot ──
huayan_designer_add_qml_test(FirstSaveBehavior first_save_behavior_main.cpp)

# ── 2j) #1177 P0：首次保存→完全退出→独立进程重开一致 ──
huayan_designer_add_qml_test(FirstSaveProcess first_save_process_main.cpp)

# ── 2j) #1177 S2：P20 生产页面成员引用同源模拟证据 ──
huayan_designer_add_qml_test(P20MemberSimulation p20_member_simulation_main.cpp)
huayan_designer_add_qml_test(AlarmConditionOffline alarm_condition_offline_main.cpp)

# ── 2j) #1177 S3：真实 GUI 点击复用 + 保存退出重开 ──
huayan_designer_add_qml_test(ModelReuseGui model_reuse_gui_main.cpp "${HUAYAN_DESIGNER_DIR}/src/hydesignerappearance.h")

# ── 2j) #1177：工业预览缺值/合法零值/非法值语义反例 ──
huayan_designer_add_qml_test(IndustrialPreviewState industrial_preview_state_main.cpp)

# ── 2j) #1177：画布放置（library→canvas）保存 → 整进程退出 → 重开核对 ──
huayan_designer_add_qml_test(PlacementRoundtrip placement_roundtrip_main.cpp)

# #1177 UX-P0: chosen widget identity, failed drop, canonical kit geometry/undo.
# QML METHOD-LEVEL regression; does not certify actual Windows GUI UX.
huayan_designer_add_qml_test(CanvasInsertContract canvas_insert_contract_main.cpp)

# ── 2k) #1177：Inspector / bindings Binding 真实合成输入事件验证（SYNTHETIC-INPUT 等级） ──
huayan_designer_add_qml_test(InspectorSyntheticInput inspector_synthetic_input_main.cpp)

# ── 2k2) #1177 云端复审 6909509364：真实控件事件驱动的用户旅程 ──
# projectOverview 上下文 → canvas 画布选中 + Inspector 键入 → validation 真实校验按钮 → bindings 真实绑定按钮
# → 真实保存按钮 → publish 真实发布按钮拒绝；仅文件选择用 openProjectAt 替身。
huayan_designer_add_qml_test(RealUIJourney real_ui_journey_main.cpp)

# ── 2l) #1177 P0-B 数据安全：保存 → 全新实例重开，字段级保真（跨实例等价） ──
huayan_designer_add_qml_test(SaveRestore save_restore_main.cpp)

# ── 2m) #1177/#3073：独立 OS 进程保存—退出—重启—恢复（防同进程内存态假 PASS） ──
huayan_designer_add_qml_test(CrossProcess crossprocess_verify_main.cpp)

# ── 2n) #1177 P0-B：工程切换与失败回滚 / 新建工程可编辑性 / 画布→canonical 保真 / 检查器过期选择 ──
foreach(_t ProjectSession:project_session_main
          NewProject:new_project_main
          CanvasFidelity:canvas_fidelity_main
          InspectorStaleSelection:inspector_stale_selection_main
          TemplateInstantiation:template_instantiation_main
          PanelDrag:panel_drag_main
          IndustrialModelWorkspace:industrial_model_workspace_main
          DataWorkspaceLoop:data_workspace_loop_main
          MemberDataSourceFlow:member_data_source_flow_main
          MemberMqttSourceFlow:member_mqtt_source_flow_main
          ContinuousJourney:continuous_journey_main
          BlankNonPumpJourney:blank_non_pump_journey_main
          UiCanvasJourney:ui_canvas_journey_main
          ModelDiscoverability:model_discoverability_main)
    string(REPLACE ":" ";" _pair "${_t}")
    list(GET _pair 0 _suffix)
    list(GET _pair 1 _src)
    huayan_designer_add_qml_test(${_suffix} ${_src}.cpp)
endforeach()

# ── 2o) #1222 Round-5：生产级会话污染回归（真实 HyDesignerWindow.qml 路径） ──
add_executable(HuayanDesignerSessionContamination
    "${HUAYAN_DESIGNER_TESTS_DIR}/tst_session_contamination.cpp"
    $<TARGET_OBJECTS:HuayanDesignerTestAuthority>
)
huayan_designer_test_common(HuayanDesignerSessionContamination)
target_compile_definitions(HuayanDesignerSessionContamination PRIVATE
    DS_DESIGNER_QML_DIR="${HUAYAN_DESIGNER_QML_DIR}/app"
    DS_DESIGNER_TESTS_DIR="${HUAYAN_DESIGNER_QML_DIR}/app"
)
add_test(NAME Designer.Persistence.SessionContamination
    COMMAND HuayanDesignerSessionContamination)
set_tests_properties(Designer.Persistence.SessionContamination PROPERTIES
    TIMEOUT 90
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# ── 2p) #2717 TD-05：单一生产壳 Authority 分类 + 文档会话/仓库生命周期 + 乐观锁 ──
add_executable(HuayanDesignerShellAuthoritySession
    "${HUAYAN_DESIGNER_TESTS_DIR}/tst_shell_authority_session.cpp"
    $<TARGET_OBJECTS:HuayanDesignerTestAuthority>
)
huayan_designer_test_common(HuayanDesignerShellAuthoritySession)
target_compile_definitions(HuayanDesignerShellAuthoritySession PRIVATE
    HUAYAN_REPO_ROOT="${HUAYAN_REPO_ROOT}")
add_test(NAME Designer.Shell.AuthoritySession
    COMMAND HuayanDesignerShellAuthoritySession)
set_tests_properties(Designer.Shell.AuthoritySession PROPERTIES TIMEOUT 60)

# ── 3) 纯 C++ 持久化/投影契约 ──
# #1222 TD-05：canonical 三态 / recovery-required 状态契约（HR-02 blocker 1/2、HR-06 八态）
huayan_designer_add_unit_test(StateContract tst_persistence_state.cpp TIMEOUT 60)

# #3073 / #1177 ENG-P0：C++ 合并器字段保真反例
huayan_designer_add_unit_test(BindingMergeFidelity tst_binding_merge_fidelity.cpp TIMEOUT 60)

# #1177 (review 7009338326)：projectSettings 工程设置数据契约负例（target 枚举/缺失事实/theme 保型）
huayan_designer_add_unit_test(ProjectSettingsContract tst_project_settings_contract.cpp TIMEOUT 60)

# #1222 R7：17 项 mandatory regression matrix 的可执行证据
huayan_designer_add_unit_test(MatrixEvidence tst_matrix_evidence.cpp TIMEOUT 60)

# #1222 Round-3 production-flow 证据
huayan_designer_add_unit_test(ProductionFlow tst_production_flow.cpp TIMEOUT 60)

# Story 47 AC02: actual page action edit/save/reopen and fail-closed references
huayan_designer_add_unit_test(PageNavigationAction tst_page_navigation_action.cpp TIMEOUT 60)
target_sources(HuayanDesignerPageNavigationAction PRIVATE ${HUAYAN_DESIGNER_QRC_RESOURCES})
target_link_libraries(HuayanDesignerPageNavigationAction PRIVATE Qt6::Test HuayanUiBridge)
set_tests_properties(Designer.Persistence.PageNavigationAction PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QML2_IMPORT_PATH=$<TARGET_FILE_DIR:Qt6::Core>/../qml;QML_IMPORT_PATH=$<TARGET_FILE_DIR:Qt6::Core>/../qml")
if(WIN32)
    set_property(TEST Designer.Persistence.PageNavigationAction APPEND PROPERTY
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
endif()

# #1177 ENG-P0：Designer 加载「参考泵」canonical 样例保真回归
huayan_designer_add_unit_test(PumpSample tst_pump_sample_fidelity.cpp TIMEOUT 60)
target_compile_definitions(HuayanDesignerPumpSample PRIVATE
    HUAYAN_DESIGNER_SOURCE_DIR="${HUAYAN_DESIGNER_DIR}")

# #1177 validation：Designer 工程校验分级规则回归（纯 C++ 投影层）
huayan_designer_add_unit_test(Validation tst_designer_validation.cpp TIMEOUT 60)

# #1177：新建点位垂直切片——UI 携带 tags 须收敛进编辑文档（不另建事实源）
huayan_designer_add_unit_test(TagsConvergence tst_designer_tags_convergence.cpp TIMEOUT 60)

# SR74 AC01: process-isolated startup diagnostics, without loading the GUI.
add_executable(HuayanDesignerStartupTrace tst_startup_trace.cpp)
target_link_libraries(HuayanDesignerStartupTrace PRIVATE Qt6::Core)
add_test(NAME Designer.Diagnostics.StartupTrace COMMAND HuayanDesignerStartupTrace)
set_tests_properties(Designer.Diagnostics.StartupTrace PROPERTIES TIMEOUT 30)
if(WIN32)
    set_property(TEST Designer.Diagnostics.StartupTrace APPEND PROPERTY
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
endif()

# ZT-122: native application model identity/reference contract, no Shell/QML.
huayan_designer_add_unit_test(ApplicationIdentity tst_application_identity.cpp TIMEOUT 60)

# ZT-123: read-only canonical asset impact and real repository record lifecycle.
huayan_designer_add_unit_test(AssetUpgradeImpact tst_asset_upgrade_impact.cpp TIMEOUT 60)
target_sources(HuayanDesignerAssetUpgradeImpact PRIVATE
    "${HUAYAN_REPO_ROOT}/services/hy-service-engineering-asset/src/AssetServiceImpl.cpp")
