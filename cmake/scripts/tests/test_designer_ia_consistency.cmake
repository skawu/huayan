# cmake/scripts/tests/test_designer_ia_consistency.cmake
#
# Designer 页面一致性门禁（#1177 / HY-UX-DES-002）。
#
# 核验依据必须是"已批准文档"本身（normative / effective），不能是与实现共用的
# 注册表——否则实现与测试对同一份错误数据自证正确，设计漂移永远发现不了。
# 因此本测试直接解析：
#   docs/zh-CN/06-体验设计/Designer信息架构与页面基线.md   ← 独立期望值
#   apps/designer/qml/shell/HyDesignerShell.qml            ← 实现事实
# 分别校验：页面身份（id→名称）、页面归属（七工作区）、路由契约（每页独立组件，
# 禁止 case 穿透共用）、实现成熟度（real/prototype/placeholder，real 集必须等于
# 批准清单）、导航契约（新建→projectOverview、编辑器页签、顶栏命令化）。

cmake_minimum_required(VERSION 3.21)
cmake_policy(SET CMP0007 NEW)

if(NOT DEFINED HUAYAN_ROOT)
    message(FATAL_ERROR "HUAYAN_ROOT 未设置")
endif()

set(_doc "${HUAYAN_ROOT}/docs/zh-CN/06-体验设计/Designer信息架构与页面基线.md")
set(_shell "${HUAYAN_ROOT}/apps/designer/qml/shell/HyDesignerShell.qml")
foreach(_f IN ITEMS "${_doc}" "${_shell}")
    if(NOT EXISTS "${_f}")
        message(FATAL_ERROR "缺少一致性核验输入：${_f}")
    endif()
endforeach()

file(READ "${_doc}" _doc_text)
file(READ "${_shell}" _shell_text)
# 统一换行，避免 CRLF 影响单元格与行内匹配。
string(REPLACE "\r" "" _doc_text "${_doc_text}")
string(REPLACE "\r" "" _shell_text "${_shell_text}")

set(_failures "")
macro(_fail _msg)
    list(APPEND _failures "${_msg}")
endmacro()

# ---------------------------------------------------------------- 0. 文档权威性
if(NOT _doc_text MATCHES "normative_level: normative")
    _fail("基线文档未声明 normative_level: normative，不能作为核验依据")
endif()
if(NOT _doc_text MATCHES "lifecycle_code: effective")
    _fail("基线文档未声明 lifecycle_code: effective，不能作为核验依据")
endif()

# ------------------------------------------------- 1. 文档：23 页身份（id→名称）
set(_doc_ids "")
set(_doc_ids_ordered "")
string(REGEX MATCHALL "\\|[ \t]*[a-z][A-Za-z0-9]*[ \t]*\\|[^|\n]*\\|[^|\n]*\\|" _rows "${_doc_text}")
foreach(_row IN LISTS _rows)
    string(REGEX MATCH "\\|[ \t]*([a-z][A-Za-z0-9]*)[ \t]*\\|" _tmp "${_row}")
    set(_pid "${CMAKE_MATCH_1}")
    if(DEFINED _DOC_NAME_${_pid})
        continue()
    endif()
    string(REPLACE "|" ";" _cells "${_row}")
    list(LENGTH _cells _n)
    if(_n GREATER 2)
        list(GET _cells 2 _name)
        string(STRIP "${_name}" _name)
        set(_DOC_NAME_${_pid} "${_name}")
        list(APPEND _doc_ids "${_pid}")
        list(APPEND _doc_ids_ordered "${_pid}")
    endif()
endforeach()
list(SORT _doc_ids)
list(LENGTH _doc_ids _doc_count)
if(NOT _doc_count EQUAL 23)
    _fail("已批准文档应登记 23 个页面，实际解析到 ${_doc_count} 个：${_doc_ids}")
endif()

# ------------------------------------- 2. 文档：七工作区 → 页面区间 → 期望集合
string(REGEX MATCHALL "\\|[ \t]*[0-9]+[ \t]*\\|[^|]*\\|[^|]*\\|[ \t]*[a-z][A-Za-z0-9]*[^|\n]*\\|" _ws_rows "${_doc_text}")
set(_doc_ws_count 0)
foreach(_row IN LISTS _ws_rows)
    # 只从第四列「主页面」取区间端点，避免职责列中的英文词被误当页面。
    string(REPLACE "|" ";" _ws_cells "${_row}")
    list(GET _ws_cells 4 _pages_cell)
    string(REGEX MATCHALL "[a-z][A-Za-z0-9]*" _pids "${_pages_cell}")
    list(LENGTH _pids _pn)
    if(_pn LESS 2)
        continue()
    endif()
    list(GET _pids 0 _a)
    list(GET _pids 1 _b)
    math(EXPR _doc_ws_count "${_doc_ws_count}+1")
    # 语义区间：在工作区表的起止语义键之间取页面表顺序子列表（不再做 P## 数值展开）。
    list(FIND _doc_ids_ordered "${_a}" _an)
    list(FIND _doc_ids_ordered "${_b}" _bn)
    if(_an LESS 0 OR _bn LESS 0 OR _bn LESS _an)
        _fail("工作区 ${_doc_ws_count} 的语义页面区间 ${_a}–${_b} 无法在批准页面表中定位")
        set(_expect "")
    else()
        math(EXPR _len "${_bn}-${_an}+1")
        list(SUBLIST _doc_ids_ordered ${_an} ${_len} _expect)
    endif()
    list(SORT _expect)
    string(REPLACE ";" "," _expect_str "${_expect}")
    set(_DOC_WS_${_doc_ws_count} "${_expect_str}")
endforeach()
if(NOT _doc_ws_count EQUAL 7)
    _fail("已批准文档应登记 7 个工作区的页面区间，实际解析到 ${_doc_ws_count} 个")
endif()

# ------------------------------- 3. 实现：按工作区标记切片解析页面注册表
set(_marker_names project model screen data logic run publish)
set(_starts "")
foreach(_m IN LISTS _marker_names)
    string(FIND "${_shell_text}" "id: \"${_m}\"," _p)
    list(APPEND _starts "${_p}")
endforeach()
string(FIND "${_shell_text}" "readonly property var activeWorkspace" _tail)
list(APPEND _starts "${_tail}")

set(_reg_ids "")
set(_reg_order "")
set(_ws_no 0)
foreach(_idx RANGE 0 6)
    math(EXPR _nxt "${_idx}+1")
    list(GET _starts ${_idx} _s)
    list(GET _starts ${_nxt} _e)
    if(_s LESS 0 OR _e LESS_EQUAL _s)
        _fail("无法定位第 ${_idx} 个工作区的页面块（工作区标记缺失或被移动）")
        continue()
    endif()
    math(EXPR _len "${_e}-${_s}")
    string(SUBSTRING "${_shell_text}" ${_s} ${_len} _block)
    math(EXPR _ws_no "${_ws_no}+1")
    string(REGEX MATCHALL "\\{ id: \"[a-z][A-Za-z0-9]*\", title:[^}]*\\}" _entries "${_block}")
    set(_block_ids "")
    foreach(_ent IN LISTS _entries)
        string(REGEX MATCH "id: \"([a-z][A-Za-z0-9]*)\"" _tmp "${_ent}")
        set(_pid "${CMAKE_MATCH_1}")
        string(REGEX MATCH "title: \"([^\"]*)\"" _tmp "${_ent}")
        set(_REG_TITLE_${_pid} "${CMAKE_MATCH_1}")
        set(_REG_WS_${_pid} "${_ws_no}")
        if(_ent MATCHES "maturity: \"([a-z]+)\"")
            set(_REG_MAT_${_pid} "${CMAKE_MATCH_1}")
        else()
            set(_REG_MAT_${_pid} "")
        endif()
        list(APPEND _block_ids "${_pid}")
        list(APPEND _reg_ids "${_pid}")
        list(APPEND _reg_order "${_pid}")
    endforeach()
    list(SORT _block_ids)
    string(REPLACE ";" "," _bi "${_block_ids}")
    set(_REG_WS_SET_${_ws_no} "${_bi}")
endforeach()
list(SORT _reg_ids)
list(LENGTH _reg_ids _reg_count)
if(NOT _reg_count EQUAL 23)
    _fail("QML 页面注册表应含 23 页，实际解析到 ${_reg_count} 页")
endif()

# ---------------------------------------------------- 4. 实现：页面路由（禁穿透）
set(_p_router_begin -1)
set(_p_router_end -1)
string(FIND "${_shell_text}" "switch (root.activePageId)" _p_router_begin)
string(FIND "${_shell_text}" "default: return placeholderPageComponent" _p_router_end)
if(_p_router_begin LESS 0 OR _p_router_end LESS_EQUAL _p_router_begin)
    _fail("未找到页面路由入口 switch (root.activePageId)")
    set(_router "")
else()
    math(EXPR _router_len "${_p_router_end}-${_p_router_begin}")
    string(SUBSTRING "${_shell_text}" ${_p_router_begin} ${_router_len} _router)
endif()
string(REPLACE "\n" " " _router_flat "${_router}")
string(REPLACE ";" " " _router_flat "${_router_flat}")
string(REGEX MATCHALL "case \"[a-z][A-Za-z0-9]*\":" _case_hits "${_router_flat}")
list(LENGTH _case_hits _case_count)
string(REGEX MATCHALL "case \"[a-z][A-Za-z0-9]*\": +return +[A-Za-z0-9_]+" _route_hits "${_router_flat}")
foreach(_h IN LISTS _route_hits)
    string(REGEX MATCH "case \"([a-z][A-Za-z0-9]*)\": +return +([A-Za-z0-9_]+)" _hm "${_h}")
    set(_ROUTE_${CMAKE_MATCH_1} "${CMAKE_MATCH_2}")
endforeach()
list(LENGTH _route_hits _route_count)
if(NOT _case_count EQUAL _route_count)
    _fail("路由存在 case 穿透（${_case_count} 个 case 只有 ${_route_count} 个独立 return）——每个页面必须有独立组件，不得复用相邻页")
endif()

# ---------------------------------------------------------------- 5. 断言：身份
foreach(_id IN LISTS _doc_ids)
    if(NOT DEFINED _REG_TITLE_${_id})
        _fail("${_id} 在 QML 页面注册表中缺失（文档要求：${_DOC_NAME_${_id}}）")
        continue()
    endif()
    if(NOT "${_DOC_NAME_${_id}}" STREQUAL "${_REG_TITLE_${_id}}")
        _fail("${_id} 页面名称与已批准文档不一致：文档=「${_DOC_NAME_${_id}}」 实现=「${_REG_TITLE_${_id}}」")
    endif()
endforeach()
foreach(_id IN LISTS _reg_ids)
    if(NOT DEFINED _DOC_NAME_${_id})
        _fail("${_id} 存在于 QML 注册表但未在已批准文档登记（实现超出批准范围）")
    endif()
endforeach()

# ------------------------------------------ 6. 断言：页面总数与首页顺序（含归属）
if(_reg_count EQUAL _doc_count)
    # 期望顺序直接来自批准文档的页面表（语义键的业务顺序，非字母序）。
    if(NOT "${_reg_order}" STREQUAL "${_doc_ids_ordered}")
        _fail("页面在注册表中的顺序/工作区归属与批准基线不一致：实现=[${_reg_order}] 期望=[${_doc_ids_ordered}]")
    endif()
endif()

# ------------------------------------------------------------ 7. 断言：工作区归属
foreach(_ord RANGE 1 7)
    if(NOT DEFINED _DOC_WS_${_ord})
        continue()
    endif()
    string(REPLACE "," ";" _exp "${_DOC_WS_${_ord}}")
    list(SORT _exp)
    set(_got "")
    if(DEFINED _REG_WS_SET_${_ord})
        string(REPLACE "," ";" _got "${_REG_WS_SET_${_ord}}")
        list(SORT _got)
    endif()
    if(NOT "${_got}" STREQUAL "${_exp}")
        _fail("工作区 ${_ord} 页面归属不一致：文档=[${_exp}] 实现=[${_got}]")
    endif()
endforeach()

# --------------------------------------------------------------- 8. 断言：路由
foreach(_id IN LISTS _doc_ids)
    if(NOT DEFINED _ROUTE_${_id})
        _fail("${_id} 没有独立页面路由（Router 未覆盖该页）")
    endif()
endforeach()
# 任意两个页面 id 不得显式共用同一组件（actionEditor 复用 bindings 即属此类）。
foreach(_id IN LISTS _doc_ids)
    if(NOT DEFINED _ROUTE_${_id})
        continue()
    endif()
    foreach(_id2 IN LISTS _doc_ids)
        if("${_id}" STRLESS "${_id2}" AND DEFINED _ROUTE_${_id2})
            if("${_ROUTE_${_id}}" STREQUAL "${_ROUTE_${_id2}}")
                _fail("${_id} 与 ${_id2} 共用同一页面组件 ${_ROUTE_${_id}}——每个页面必须有独立身份，能力未完成须明确占位")
            endif()
        endif()
    endforeach()
endforeach()

# ----------------------------------------------------------- 9. 断言：实现成熟度
set(_allowed_maturity real prototype placeholder)
foreach(_id IN LISTS _doc_ids)
    if(NOT DEFINED _REG_MAT_${_id})
        continue()
    endif()
    set(_m "${_REG_MAT_${_id}}")
    if(_m STREQUAL "")
        _fail("${_id} 未声明实现成熟度（需 maturity: real|prototype|placeholder）")
    elseif(NOT _m IN_LIST _allowed_maturity)
        _fail("${_id} 的实现成熟度取值非法：${_m}")
    endif()
endforeach()

# "真实实现"集合必须等于批准清单；任何页想升级为 real 都必须先改本清单，
# 在评审中显式暴露，防止把交互原型悄悄当成已完成能力。
# publish real 的范围：真实页面、真实工程副本导出、真实 verify-only 签名 bundle
# 验签/目录包链路与缺 bundle 的受控拒绝。它不等于正式签发、现场授权、GA
# 或生产发布验收；这些仍由独立 RuntimePackage/发布证据判定。
# ZT-Story-9 / #1177 的工程闭环批准范围已包含真实驾驶舱。候选实现由
# RealUIJourney 核验当前工程 ID/名称/路径、页面、点位与主画面入口的实际投影。
# 本次清单差异随正常 PR 显式审查；real 表示真实实现，不代表 Windows 产品验收。
set(_approved_real welcome projectOverview modelBrowser modelDefinition modelInstances canvas library bindings validation publish)
set(_reg_real "")
foreach(_id IN LISTS _reg_ids)
    if("${_REG_MAT_${_id}}" STREQUAL "real")
        list(APPEND _reg_real "${_id}")
    endif()
endforeach()
list(SORT _approved_real)
list(SORT _reg_real)
if(NOT "${_reg_real}" STREQUAL "${_approved_real}")
    _fail("real（真实实现）页面集合与批准清单不一致：实现=[${_reg_real}] 批准=[${_approved_real}]")
endif()

# --------------------------------------------------------- 10. 断言：导航契约
# 10.1 新建工程成功后进入 projectOverview（驾驶舱），不是直接进 canvas（画布）。
string(FIND "${_shell_text}" "function createAndOpenNewProject" _np)
if(_np LESS 0)
    _fail("未找到 createAndOpenNewProject，无法校验新建工程落地页")
else()
    # 不能用固定字节窗口：函数含中文注释，CMake SUBSTRING 按 UTF-8 字节计，
    # projectOverview 导航会被截断。改用下一个顶层函数边界提取完整函数体。
    string(SUBSTRING "${_shell_text}" ${_np} -1 _np_tail)
    string(FIND "${_np_tail}" "\n    function openProjectAt" _np_end)
    if(_np_end LESS 0)
        set(_npblock "${_np_tail}")
    else()
        string(SUBSTRING "${_np_tail}" 0 ${_np_end} _npblock)
    endif()
    if(NOT _npblock MATCHES "activatePage\\(\"projectOverview\"\\)")
        _fail("新建工程成功后未进入 projectOverview（项目驾驶舱），违反已批准基线")
    endif()
endif()

# 10.2 编辑器页签绑定统一会话投影；投影必须继续消费已打开页面和对象会话。
# 不把旧的直接 openTabs model 绑定当成唯一合法实现，也不允许仅删除第三层导航。
if(NOT _shell_text MATCHES "objectName: \"editorTabBar\""
        OR NOT _shell_text MATCHES "model: root\\.editorSessions"
        OR NOT _shell_text MATCHES "readonly property var editorSessions:"
        OR NOT _shell_text MATCHES "const pages = root\\.openTabs"
        OR NOT _shell_text MATCHES "const objects = root\\.objectTabs")
    _fail("编辑器页签或统一会话投影缺失（editorTabBar / editorSessions / openTabs / objectTabs）")
endif()

# 10.3 顶栏必须是"命令或明确导航"：打开=真实命令，发布=显式导航到 publish 发布工作区。
# 顶栏为始终实例化的独立按钮（稳定 objectName），门禁检查按钮存在且调用真实命令/导航。
if(NOT _shell_text MATCHES "objectName: \"topbar-openFile\"")
    _fail("顶栏「打开」按钮缺失（topbar-openFile）")
endif()
if(NOT _shell_text MATCHES "requestOpenProjectFile\\(\\)")
    _fail("顶栏「打开」必须调用真实打开命令 requestOpenProjectFile()，不能只跳转欢迎页")
endif()
if(NOT _shell_text MATCHES "objectName: \"topbar-publish\"")
    _fail("顶栏「发布」按钮缺失（topbar-publish）")
endif()
if(NOT _shell_text MATCHES "navigateTo\\(\"publish\"")
    _fail("顶栏「发布」必须显式导航到 publish 正式发布工作区，不得伪装为未实现或跳转到其他页")
endif()

# ------------------------------- 11. 声明与证明同步：real 页必须有行为探针
# 只把页面标成 real 不算数：必须在 real_page_behavior_main.cpp 里存在 PROBE(Pxx)
# 探针（运行时读写工程事实）。这条把"成熟度声明"与"可运行证据"绑死。
set(_probe_file "${HUAYAN_ROOT}/apps/designer/tests/qml/real_page_behavior_main.cpp")
if(NOT EXISTS "${_probe_file}")
    _fail("缺少真实页面行为探针文件：apps/designer/tests/qml/real_page_behavior_main.cpp")
    set(_probe_ids "")
else()
    file(READ "${_probe_file}" _probe_text)
    string(REPLACE "\r" "" _probe_text "${_probe_text}")
    string(REGEX MATCHALL "PROBE\\([a-z][A-Za-z0-9]*\\)" _probe_hits "${_probe_text}")
    set(_probe_ids "")
    foreach(_h IN LISTS _probe_hits)
        string(REGEX MATCH "[a-z][A-Za-z0-9]*" _p "${_h}")
        list(APPEND _probe_ids "${_p}")
    endforeach()
    list(SORT _probe_ids)
    list(REMOVE_DUPLICATES _probe_ids)
endif()

set(_real_without_probe "")
foreach(_id IN LISTS _reg_real)
    if(NOT _id IN_LIST _probe_ids)
        list(APPEND _real_without_probe "${_id}")
    endif()
endforeach()
if(_real_without_probe)
    _fail("以下页面声明为 real 但没有行为探针（PROBE 标记）：${_real_without_probe}")
endif()

# 原型页允许有「局部行为探针」：证明该页某条链路已接上工程事实，
# 但不因此把整页升级为 real（升级仍需显式改 _approved_real 清单）。
set(_allowed_prototype_probes tags publish)
set(_probe_without_real "")
foreach(_id IN LISTS _probe_ids)
    if(NOT _id IN_LIST _reg_real AND NOT _id IN_LIST _allowed_prototype_probes)
        list(APPEND _probe_without_real "${_id}")
    endif()
endforeach()
if(_probe_without_real)
    _fail("以下页面有行为探针但未声明为 real（探针与成熟度不一致）：${_probe_without_real}")
endif()

# ---------------------------------------------------------------------- 汇总
if(_failures)
    string(REPLACE ";" "\n  - " _out "${_failures}")
    message(FATAL_ERROR "Designer 页面一致性门禁未通过：\n  - ${_out}")
endif()

message(STATUS "Designer 页面一致性门禁通过：23 页身份/工作区归属/独立路由/实现成熟度/导航契约与已批准文档一致，且 real 页均有可运行行为探针")
