# #2745 P0-3 / #2836 —— 过程产物越位门禁（裁定 D54=A / D55）
#
# 判据（与 `test_class_name_duplication.cmake`（#2751-a）同范式：冻结基线 + fail-closed + 非退化下限）：
#   1) **归属**：过程产物只允许位于 `docs/<locale>/13-过程产物/` 之下；
#   2) **零越位**：越位项必须为 0，或已冻结登记于基线（**仅允许减少**：基线中已不再越位的行视为 stale ⇒ FAIL）；
#   3) **非退化**：扫描到的 `docs/**/*.md` 数与 `13-过程产物` 内制品数不得低于下限（防止删文档/删制品逃避门禁）；
#   4) **治理登记**：`tools/docs/rules.json` 必须登记 `13-过程产物`（类别被移出白名单即 FAIL）；
#   5) **fail-closed**：基线文件缺失即 FAIL；基线条目行必须**纯 ASCII**（`file(STRINGS)` 只提取可打印
#      ASCII 串，含中文的行会被切碎 ⇒ 非 ASCII 路径无法登记豁免，须先重命名或改判据）。
#
# 过程产物识别规则（作用于文件名）：
#   R1 TD/WBS 规划与追踪制品：`TD<digits>-WBS<digits>` 前缀或 `WBS<digits>` 前缀
#   R2 审查/复审/评估/评审报告：文件名含 `审查报告`/`复审报告`/`评估报告`/`评审报告`
#   R3 详细设计思维导图：文件名含 `思维导图`
#   R4 迁移/实施方案：文件名含 `实施方案`/`迁移方案`
#
# 用法：
#   cmake -DHUAYAN_ROOT=<repo> -P test_process_artifact_placement.cmake
#   cmake -DHUAYAN_ROOT=<repo> -DHUAYAN_DUMP=1 -P ...                 # 仅打印候选越位项（不判失败）
#   cmake -DHUAYAN_ROOT=<fixture> -DHUAYAN_MIN_DOCS=.. -DHUAYAN_MIN_ARTIFACTS=.. \
#         -DHUAYAN_BASELINE=.. -P ...                                 # 供哨兵夹具的负向证明使用

cmake_minimum_required(VERSION 3.22)

if(NOT DEFINED HUAYAN_ROOT)
    set(HUAYAN_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../..")
endif()
get_filename_component(_root "${HUAYAN_ROOT}" ABSOLUTE)

# 非退化下限（实测：docs/**/*.md = 169、13-过程产物 制品 = 31；低于下限说明扫描失效 ⇒ FAIL）
if(NOT DEFINED HUAYAN_MIN_DOCS)
    set(HUAYAN_MIN_DOCS 150)
endif()
if(NOT DEFINED HUAYAN_MIN_ARTIFACTS)
    set(HUAYAN_MIN_ARTIFACTS 31)
endif()
if(NOT DEFINED HUAYAN_BASELINE)
    set(HUAYAN_BASELINE "${CMAKE_CURRENT_LIST_DIR}/process-artifact-baseline.txt")
endif()
if(NOT DEFINED HUAYAN_DUMP)
    set(HUAYAN_DUMP 0)
endif()

set(_ARTIFACT_DIR "/13-过程产物/")

# ── 1. 扫描 docs/**/*.md，分类 ────────────────────────────────────────────
file(GLOB_RECURSE _docs RELATIVE "${_root}" "${_root}/docs/*.md")
list(LENGTH _docs _n_docs)

set(_out_of_place "")
set(_in_category "")
foreach(_rel IN LISTS _docs)
    string(FIND "${_rel}" "${_ARTIFACT_DIR}" _pos)
    get_filename_component(_name "${_rel}" NAME)
    set(_is_artifact FALSE)
    set(_rule "")
    if(_name MATCHES "^TD[0-9]+-WBS[0-9]+" OR _name MATCHES "^WBS[0-9]+")
        set(_is_artifact TRUE)
        set(_rule "R1")
    elseif(_name MATCHES "审查报告|复审报告|评估报告|评审报告")
        set(_is_artifact TRUE)
        set(_rule "R2")
    elseif(_name MATCHES "思维导图")
        set(_is_artifact TRUE)
        set(_rule "R3")
    elseif(_name MATCHES "实施方案|迁移方案")
        set(_is_artifact TRUE)
        set(_rule "R4")
    endif()
    if(NOT _is_artifact)
        continue()
    endif()
    if(_pos GREATER -1)
        list(APPEND _in_category "${_rel}")
    else()
        list(APPEND _out_of_place "${_rule}|${_rel}")
    endif()
endforeach()
list(LENGTH _in_category _n_in_category)
list(LENGTH _out_of_place _n_out)

if(HUAYAN_DUMP)
    message(STATUS "[DUMP] docs 扫描数=${_n_docs} 类别内制品数=${_n_in_category} 越位候选数=${_n_out}")
    foreach(_e IN LISTS _out_of_place)
        message(STATUS "   ${_e}")
    endforeach()
    return()
endif()

set(_fail FALSE)

# ── 2. 非退化守卫 ────────────────────────────────────────────────────────
if(_n_docs LESS HUAYAN_MIN_DOCS)
    message(SEND_ERROR "[FAIL] docs 扫描退化：仅 ${_n_docs} 个 .md（下限 ${HUAYAN_MIN_DOCS}）⇒ 扫描逻辑或路径失效")
    set(_fail TRUE)
endif()
if(_n_in_category LESS HUAYAN_MIN_ARTIFACTS)
    message(SEND_ERROR
        "[FAIL] 13-过程产物 内制品数退化：${_n_in_category} < 下限 ${HUAYAN_MIN_ARTIFACTS}"
        "⇒ 制品可能被删除或移出类别（迁移完成后下限见基线生成记录）")
    set(_fail TRUE)
endif()

# ── 3. 治理登记守卫 ──────────────────────────────────────────────────────
set(_rules "${_root}/tools/docs/rules.json")
if(NOT EXISTS "${_rules}")
    message(SEND_ERROR "[FAIL] 缺少 tools/docs/rules.json（无法确认类别已登记）")
    set(_fail TRUE)
else()
    file(READ "${_rules}" _rules_text)
    foreach(_locdir "13-过程产物" "13-process-artifacts" "13-prozessartefakte" "13-артефакты-процесса")
        string(FIND "${_rules_text}" "${_locdir}" _hit)
        if(_hit EQUAL -1)
            message(SEND_ERROR "[FAIL] tools/docs/rules.json 未登记类别目录：${_locdir} ⇒ 过程产物无合法归属")
            set(_fail TRUE)
        endif()
    endforeach()
endif()

# ── 4. 基线（越位豁免；仅允许减少）────────────────────────────────────────
if(NOT EXISTS "${HUAYAN_BASELINE}")
    message(FATAL_ERROR "[FAIL] 基线文件缺失（fail-closed）：${HUAYAN_BASELINE}")
endif()
# 严格 REGEX：只放行"纯 ASCII 且形如 <首段>/<…>.md"的片段。
# 为何要这么严：`file(STRINGS)` 只提取可打印 ASCII 串 ⇒ 含中文的注释行会被**切碎成片段**
# 并逐片段做 REGEX 匹配。若正则过宽（如允许以 `/` 开头），注释里的示例路径（例如
# `…/xxxx.md` 这类）就会被误当作基线条目（本载体实测踩到一次假失败）。
# 因此：首字符必须为字母/数字/下划线/点/连字符，且必须含目录分隔符。
file(STRINGS "${HUAYAN_BASELINE}" _baseline
     REGEX "^[A-Za-z0-9_.-]+/[A-Za-z0-9_./-]*\\.md[ \t]*$")
set(_allowed "")
foreach(_b IN LISTS _baseline)
    string(STRIP "${_b}" _b)
    list(APPEND _allowed "${_b}")
endforeach()
list(LENGTH _allowed _n_allowed)

set(_violations "")
foreach(_e IN LISTS _out_of_place)
    string(REPLACE "|" ";" _kv "${_e}")
    list(GET _kv 0 _rule)
    list(GET _kv 1 _path)
    if(_path IN_LIST _allowed)
        continue()
    endif()
    list(APPEND _violations "[${_rule}] ${_path}")
endforeach()

# stale 基线（已不再越位却仍登记）⇒ 要求收缩，避免基线腐化
set(_stale "")
foreach(_a IN LISTS _allowed)
    set(_found FALSE)
    foreach(_e IN LISTS _out_of_place)
        string(REGEX REPLACE "^[^|]*\\|" "" _p "${_e}")
        if(_p STREQUAL _a)
            set(_found TRUE)
            break()
        endif()
    endforeach()
    if(NOT _found)
        list(APPEND _stale "${_a}")
    endif()
endforeach()

if(_violations)
    foreach(_v IN LISTS _violations)
        message(SEND_ERROR "[FAIL] 过程产物越位（不在 docs/<locale>/13-过程产物/ 下）：${_v}")
    endforeach()
    message(SEND_ERROR "修正：移入 docs/<locale>/13-过程产物/ 并在该类别 README 登记；确需豁免才登记基线（仅 ASCII 路径）。")
    set(_fail TRUE)
endif()
if(_stale)
    foreach(_s IN LISTS _stale)
        message(SEND_ERROR "[FAIL] 基线 stale（该项已不再越位，请从基线删除以保持'仅允许减少'）：${_s}")
    endforeach()
    set(_fail TRUE)
endif()

if(_fail)
    return()
endif()

message(STATUS
    "[OK] 过程产物归属与基线一致：docs.md=${_n_docs} 类别内=${_n_in_category} 越位=0 基线豁免=${_n_allowed}")
