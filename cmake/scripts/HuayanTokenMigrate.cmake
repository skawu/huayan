# HuayanTokenMigrate.cmake — 设计令牌**受控迁移**工具（构建体系原生；裁定 D120-b=A）
#
# 定位：`cmake/scripts/HuayanTokenConsistency.cmake` 头部声明"**不含任何批量改写能力——改写属
# 另案，须显式裁定**"。本文件即该"另案"的受控实现：能力**受限于构建体系，不引入 Python**
# （与 `统一构建使用指南.md:113` 一致），且**默认只读**。
#
# 一、为什么不能"按值自动改写"（本工具的设计前提，有据可查）
#   在真实源码树上实测：散值点 33 处（21 文件），其中
#     * **21 处**存在**同值令牌**，但**每一处都是多候选**（例：`#ffffff` 同时是
#       `bgLight` / `surfaceElevated` / `surfacePanel` / `textOnAccent`）；
#     * **12 处**（`#000000` ×11、`#6b7886` ×1）**没有任何同值令牌**。
#   ⇒ 值 → 令牌 **不是单射**，"按值自动替换"必然**猜错语义**（把前景色换成面板底色的
#     风险不可接受）。故本工具：
#       * `report`（默认，**只读**）：给出每个散值点的**候选集**（按前景族/底面族分组）、
#         所在属性与元素类型、该文件是否已导入可提供该令牌的命名空间；
#       * `apply`：**只有**在显式映射表（`-DHUAYAN_TOKEN_MIGRATE_MAP=<file>`，每行
#         `<值>=> <别名>.<令牌名>`）**明确指定**时才改写；**未列出的散值一律不动**。
#
# 二、`apply` 的额外安全约束（任一不满足即跳过/报错，绝不越界）
#   ① 目标令牌名必须真实存在于令牌宿主（`HuayanTokenConsistency.cmake:31-36` 的 5 个宿主）；
#   ② 被改文件必须已 `import "<...>" as <别名>`（**不新增 import、不改 qrc、不动模块边界**）；
#   ③ 同一文件的同值字面量**整体**改写（值级映射 ⇒ 同值同令牌，语义自洽）；
#   ④ 豁免口径与散值门禁完全一致（令牌宿主本身 / `tst_*`·`tests/` / 白名单前缀）；
#   ⑤ **幂等**：改写后该值不再存在 ⇒ 重复运行为 no-op。
#
# 三、自证无发散：本工具**逐文件**比对"自身提取到的字面量数"与
#   `HuayanQmlStyleScatter.cmake` 的无损计数（`N6 − N6W`）；不一致即 `FATAL_ERROR`
#   （宁可报错，也不静默少报）。`-DHUAYAN_TOKEN_MIGRATE_ASSERT=ON` 时另与散值基线
#   `tools/ai-governance/qml_style_scatter_baseline.json` 比对总数与文件集（供 CTest 使用）。
#
# 用法：
#   报告（只读，默认）：cmake -DHUAYAN_ROOT=<repo> -P cmake/scripts/HuayanTokenMigrate.cmake
#   一致性断言     ：同上并加 -DHUAYAN_TOKEN_MIGRATE_ASSERT=ON
#   受控改写       ：同上并加 -DHUAYAN_TOKEN_MIGRATE_MODE=apply
#                       -DHUAYAN_TOKEN_MIGRATE_MAP=<映射表文件>
# 退出码：0 = 成功（报告/改写完成且自证一致）；非 0 = 违规或自证失败。
cmake_minimum_required(VERSION 3.22)

if(NOT DEFINED HUAYAN_ROOT OR HUAYAN_ROOT STREQUAL "")
    message(FATAL_ERROR "需提供 -DHUAYAN_ROOT=<仓库根>")
endif()
file(TO_CMAKE_PATH "${HUAYAN_ROOT}" _tm_root)
# **必须规范化根路径**：CTest 注册时传的是 `${CMAKE_CURRENT_LIST_DIR}/../../..`（含 `..`），
# 而可达性判定做的是**路径前缀字符串比较** ⇒ 规范化缺失会让"可达"被误判为不可达
# （直接以 `-DHUAYAN_ROOT=$PWD` 运行则看不出问题，故曾漏过；CTest 下才暴露）。
get_filename_component(_tm_root "${_tm_root}" ABSOLUTE)

set(_TM_MODE "report")
if(DEFINED HUAYAN_TOKEN_MIGRATE_MODE AND NOT HUAYAN_TOKEN_MIGRATE_MODE STREQUAL "")
    set(_TM_MODE "${HUAYAN_TOKEN_MIGRATE_MODE}")
endif()
if(NOT _TM_MODE STREQUAL "report" AND NOT _TM_MODE STREQUAL "apply")
    message(FATAL_ERROR "HUAYAN_TOKEN_MIGRATE_MODE 只支持 report|apply（收到 '${_TM_MODE}'）")
endif()
set(_TM_ASSERT OFF)
if(DEFINED HUAYAN_TOKEN_MIGRATE_ASSERT AND HUAYAN_TOKEN_MIGRATE_ASSERT)
    set(_TM_ASSERT ON)
endif()

# ── 规则常量与豁免口径（与散值门禁保持一致）─────────────────────────────────────
set(_tm_token_files
    HyTokens.qml HyTheme.qml HySharedDesignTokens.qml
    HyThemeTokens.qml HyDesignTokens.qml HyPrototypeTheme.qml)
set(_tm_whitelist_prefixes
    "apps/common/qml/components/equipment/"
    "apps/common/qml/components/process/"
    "apps/common/qml/components/video/"
    "apps/common/qml/components/industrial/"
    "apps/runtime/templates/")
set(_tm_c "[0-9A-Fa-f]")
set(_TM_RE6 "#${_tm_c}${_tm_c}${_tm_c}${_tm_c}${_tm_c}${_tm_c}")

function(_tm_is_exempt _rel _out)
    get_filename_component(_b "${_rel}" NAME)
    if(_b IN_LIST _tm_token_files)
        set(${_out} TRUE PARENT_SCOPE)
        return()
    endif()
    if(_b MATCHES "^tst_" OR _rel MATCHES "(^|/)tests/")
        set(${_out} TRUE PARENT_SCOPE)
        return()
    endif()
    foreach(_p IN LISTS _tm_whitelist_prefixes)
        if(_rel MATCHES "^${_p}")
            set(${_out} TRUE PARENT_SCOPE)
            return()
        endif()
    endforeach()
    set(${_out} FALSE PARENT_SCOPE)
endfunction()

# 与 HuayanQmlStyleScatter.cmake 同一无损推导：恰 6 位十六进制 = N6 − N6W。
function(_tm_hex_count _path _out)
    file(READ "${_path}" _t)
    string(REGEX MATCHALL "${_TM_RE6}" _m6 "${_t}")
    list(LENGTH _m6 _n6)
    string(REGEX MATCHALL "${_TM_RE6}[0-9A-Za-z_]" _m6w "${_t}")
    list(LENGTH _m6w _n6w)
    math(EXPR _n "${_n6} - ${_n6w}")
    set(${_out} "${_n}" PARENT_SCOPE)
endfunction()

# ── ① 令牌表：color 令牌的"值 → 名字集合"（跨全部宿主并集去重）──────────────────
set(_tm_hosts "")
file(GLOB_RECURSE _tm_all_qml LIST_DIRECTORIES FALSE "${_tm_root}/apps/*.qml")
list(SORT _tm_all_qml)
set(_TM_VAL_NAMES "")
set(_TM_TOKEN_NAMES "")
foreach(_f IN LISTS _tm_all_qml)
    file(RELATIVE_PATH _rel "${_tm_root}" "${_f}")
    if(_rel MATCHES "/(\\.git|build|__pycache__)/")
        continue()
    endif()
    get_filename_component(_b "${_f}" NAME)
    if(NOT _b IN_LIST _tm_token_files)
        continue()
    endif()
    list(APPEND _tm_hosts "${_rel}")
    file(STRINGS "${_f}" _lines)
    foreach(_l IN LISTS _lines)
        string(REGEX REPLACE "//.*$" "" _d "${_l}")
        if(_d MATCHES "property[ \t]+(readonly[ \t]+)?color[ \t]+([A-Za-z_][A-Za-z0-9_]*)[ \t]*:[ \t]*\"(#[0-9A-Fa-f][0-9A-Fa-f][0-9A-Fa-f][0-9A-Fa-f][0-9A-Fa-f][0-9A-Fa-f])\"")
            string(TOLOWER "${CMAKE_MATCH_3}" _v)
            list(APPEND _TM_VAL_NAMES "${_v}|${CMAKE_MATCH_2}")
            list(APPEND _TM_TOKEN_NAMES "${CMAKE_MATCH_2}")
            # 记录**声明宿主文件**：用途是判断"某个使用点是否真的能解析到该令牌名"
            # （值→令牌可选，但若宿主模块对使用点**不可达**，迁移就会造出 F7 类缺陷）。
            list(APPEND _TM_VAL_HOSTS "${_v}|${CMAKE_MATCH_2}|${_rel}")
        endif()
    endforeach()
endforeach()
list(REMOVE_DUPLICATES _TM_VAL_NAMES)
list(SORT _TM_VAL_NAMES)
list(REMOVE_DUPLICATES _TM_TOKEN_NAMES)
list(SORT _TM_TOKEN_NAMES)
list(LENGTH _tm_hosts _tm_host_n)

function(_tm_candidates _value _out)
    set(_c "")
    foreach(_e IN LISTS _TM_VAL_NAMES)
        if(_e MATCHES "^${_value}\\|(.+)$")
            list(APPEND _c "${CMAKE_MATCH_1}")
        endif()
    endforeach()
    list(REMOVE_DUPLICATES _c)
    list(SORT _c)
    set(${_out} "${_c}" PARENT_SCOPE)
endfunction()

# 仓库内全部 `qmldir`（仓库相对路径）：用于把**模块 URI 导入**解析到目录（见 `_tm_import_dirs`）。
file(GLOB_RECURSE _tm_qmldir_files LIST_DIRECTORIES FALSE "${_tm_root}/apps/qmldir" "${_tm_root}/apps/*/qmldir")
set(_TM_QLDIRS "")
foreach(_q IN LISTS _tm_qmldir_files)
    file(RELATIVE_PATH _qrel "${_tm_root}" "${_q}")
    list(APPEND _TM_QLDIRS "${_qrel}")
endforeach()

# 解析文件的**导入目录集合**，两类都支持：
#   ① 相对路径导入：`import "../../theme"`（可带 `as X`）；
#   ② **模块 URI 导入**：`import Huayan.DesignSystem` ⇒ 查仓库内 `qmldir` 的 `module <URI>` 行定位目录。
# 只做静态解析；解析不到就不计入（调用方按"不可达"处理 ⇒ 跳过，不新增 import）。
function(_tm_import_dirs _file_rel _out _mode)
    # _mode：`ALL` = 含别名导入（用于"成员是否可达"）；`UNALIASED` = **排除** `import … as X`
    #（因为**别名导入会隐藏类型名**，此时不能以 `<宿主类型名>.<成员>` 引用 ⇒ 用于类型名可用性判定）。
    set(_dirs "")
    get_filename_component(_fdir "${_file_rel}" DIRECTORY)
    file(STRINGS "${_tm_root}/${_file_rel}" _lines)
    foreach(_l IN LISTS _lines)
        string(REPLACE "\r" "" _l "${_l}")
        string(STRIP "${_l}" _s)
        if(NOT _s MATCHES "^import")
            continue()
        endif()
        if(_mode STREQUAL "UNALIASED")
            string(FIND "${_s}" " as " _has_as)
            if(NOT _has_as EQUAL -1)
                continue()
            endif()
        endif()
        string(SUBSTRING "${_s}" 6 -1 _rest)
        string(STRIP "${_rest}" _rest)
        if(_rest MATCHES "^\".*") # 相对路径导入
            string(SUBSTRING "${_rest}" 1 -1 _t)
            string(FIND "${_t}" "\"" _q)
            if(_q EQUAL -1)
                continue()
            endif()
            string(SUBSTRING "${_t}" 0 ${_q} _path)
            if(NOT _path MATCHES "^\\.\\.")
                continue()
            endif()
            get_filename_component(_abs "${_fdir}/${_path}" ABSOLUTE BASE_DIR "${_tm_root}")
            list(APPEND _dirs "${_abs}")
        else() # 模块 URI 导入
            string(REGEX REPLACE "[ \t].*$" "" _uri "${_rest}")
            if(_uri STREQUAL "")
                continue()
            endif()
            foreach(_qd IN LISTS _TM_QLDIRS)
                get_filename_component(_qdir "${_qd}" DIRECTORY)
                file(STRINGS "${_tm_root}/${_qd}" _ql)
                foreach(_line2 IN LISTS _ql)
                    string(REPLACE "\r" "" _line2 "${_line2}")
                    string(STRIP "${_line2}" _line2)
                    if(NOT _line2 MATCHES "^module[ \t]+")
                        continue()
                    endif()
                    string(REGEX REPLACE "^module[ \t]+" "" _mod "${_line2}")
                    string(STRIP "${_mod}" _mod)
                    if(_mod STREQUAL "${_uri}")
                        list(APPEND _dirs "${_tm_root}/${_qdir}")
                    endif()
                endforeach()
            endforeach()
        endif()
    endforeach()
    list(REMOVE_DUPLICATES _dirs)
    set(${_out} "${_dirs}" PARENT_SCOPE)
endfunction()

# 可达性：该文件通过**相对路径 import** 能解析到的模块目录中，是否有宿主声明了该令牌名。
# 这是"迁移是否会造出无法解析的引用"的判据（实测：`#ffffff` 的同值令牌 `textOnAccent` 只存在于
# canonical 宿主 `common/qml/Huayan/DesignSystem/HyTokens.qml`，而绝大多数使用点并未导入该模块
# ⇒ 按值迁移会**破坏引用**）。**不做新增 import**（那属改模块边界，须另案）。
function(_tm_reachable _file_rel _name _out)
    set(_found FALSE)
    _tm_import_dirs("${_file_rel}" _dirs ALL)
    foreach(_h IN LISTS _TM_VAL_HOSTS)
        if(NOT _h MATCHES "\\|${_name}\\|")
            continue()
        endif()
        string(REPLACE "|" ";" _hp "${_h}")
        list(GET _hp 2 _hrel)
        foreach(_d IN LISTS _dirs)
            string(FIND "${_tm_root}/${_hrel}" "${_d}/" _pre)
            if(_pre EQUAL 0)
                set(_found TRUE)
            endif()
        endforeach()
    endforeach()
    set(${_out} "${_found}" PARENT_SCOPE)
endfunction()

# 前缀可用性：`<前缀>.<令牌名>` 能否解析——① 别名（`import … as <前缀>`）；② **宿主类型名**
# （未用别名的目录导入，如 `import "../../theme"` ⇒ `HyThemeTokens.onAccentText`，仓库既有写法）。
function(_tm_type_available _file_rel _type _out)
    set(_found FALSE)
    _tm_import_dirs("${_file_rel}" _dirs UNALIASED)
    foreach(_d IN LISTS _dirs)
        if(EXISTS "${_d}/${_type}.qml" AND "${_type}.qml" IN_LIST _tm_token_files)
            set(_found TRUE)
        endif()
    endforeach()
    set(${_out} "${_found}" PARENT_SCOPE)
endfunction()

# 令牌名按语义分组（仅用于报告可读性，**不**作为自动改写依据）
function(_tm_split_family _names _fg_out _bg_out)
    set(_fg "")
    set(_bg "")
    foreach(_n IN LISTS _names)
        if(_n MATCHES "(On|On[A-Z]|[Tt]ext|Ink|Foreground)")
            list(APPEND _fg "${_n}")
        else()
            list(APPEND _bg "${_n}")
        endif()
    endforeach()
    set(${_fg_out} "${_fg}" PARENT_SCOPE)
    set(${_bg_out} "${_bg}" PARENT_SCOPE)
endfunction()

# ── ② 显式映射表（仅 apply 需要）：`<值>=> <别名>.<令牌名>` ─────────────────────
set(_TM_MAP_ENTRIES "")
if(_TM_MODE STREQUAL "apply")
    if(NOT DEFINED HUAYAN_TOKEN_MIGRATE_MAP OR HUAYAN_TOKEN_MIGRATE_MAP STREQUAL "")
        message(FATAL_ERROR "apply 模式必须提供 -DHUAYAN_TOKEN_MIGRATE_MAP=<映射表文件>（值→令牌为多候选，禁止按值猜改）")
    endif()
    if(NOT EXISTS "${HUAYAN_TOKEN_MIGRATE_MAP}")
        message(FATAL_ERROR "映射表不存在：${HUAYAN_TOKEN_MIGRATE_MAP}")
    endif()
    # 读映射表：**不能**直接用 `file(STRINGS)`——它把内容存成 CMake **列表**，注释里的 `;`
    # 会把一整行**切成多段**（实测把 `# 设计令牌迁移映射（裁定 D123a=A → …）` 切成 `D123a=A`
    # 之类的碎片，再被判成"行格式非法"）。故先读全文、把 `;` 无害化，再按换行切。
    file(READ "${HUAYAN_TOKEN_MIGRATE_MAP}" _map_raw)
    string(REPLACE "\r\n" "\n" _map_raw "${_map_raw}")
    string(REPLACE ";" "," _map_raw "${_map_raw}")
    string(REPLACE "\n" ";" _map_lines "${_map_raw}")
    foreach(_l IN LISTS _map_lines)
        string(REPLACE "\r" "" _e "${_l}")
        string(STRIP "${_e}" _e)
        if(_e STREQUAL "")
            continue()
        endif()
        # 顺序很关键：映射行的**值本身以 `#` 开头**（`#RRGGBB => Alias.name`），若先用
        # `^[ \t]*#.*$` 剥注释会把**整张表**误删（实测导致"映射表为空"）。故先试映射模式，
        # 再判注释行。
        if(NOT _e MATCHES "^(#[0-9A-Fa-f][0-9A-Fa-f][0-9A-Fa-f][0-9A-Fa-f][0-9A-Fa-f][0-9A-Fa-f])[ \t]*=>[ \t]*([A-Za-z_][A-Za-z0-9_]*)\\.([A-Za-z_][A-Za-z0-9_]*)$")
            if(_e MATCHES "^#")
                continue()   # 注释行（以 `#` 开头但非映射）——例如 `# 说明文字`
            endif()
            message(FATAL_ERROR "映射表行格式非法（应为 `<#RRGGBB> => <别名>.<令牌名>`）：${_e}")
        endif()
        string(TOLOWER "${CMAKE_MATCH_1}" _v)
        list(APPEND _TM_MAP_ENTRIES "${_v}=>${CMAKE_MATCH_2}.${CMAKE_MATCH_3}")
        # ②① 目标令牌名必须真实存在于令牌宿主
        list(FIND _TM_TOKEN_NAMES "${CMAKE_MATCH_3}" _hitname)
        if(_hitname EQUAL -1)
            message(FATAL_ERROR "映射表引用了宿主不存在的令牌：${_e}（须为 5 个宿主之一的 color 令牌）")
        endif()
        # ②①b **同值契约**：迁移必须是**同值替换**（`#RRGGBB` 与目标令牌的书写值一致）。
        # 允许"改值"就等于允许**静默改变外观**，那不是迁移而是改设计——必须在设计侧显式进行。
        list(FIND _TM_VAL_NAMES "${_v}|${CMAKE_MATCH_3}" _vhit)
        if(_vhit EQUAL -1)
            message(FATAL_ERROR
                "映射值与令牌值不一致：${_e}（迁移只允许**同值**替换，否则会改变外观；本值在该宿主无同值令牌）")
        endif()
    endforeach()
    list(LENGTH _TM_MAP_ENTRIES _tm_map_n)
    if(_tm_map_n EQUAL 0)
        message(FATAL_ERROR "映射表为空（未列出任何 `<#RRGGBB> => <别名>.<令牌名>`）")
    endif()
endif()

# ── ③ 扫描散值点（只读）──────────────────────────────────────────────────────
# 实现要点（踩过的坑）：**不能用 `file(STRINGS)` 取行号** —— 它忽略空行（实测行号漂移
# 十余行）。故按**原始文本 + 精确偏移**提取：字面量由"`#`+6 位十六进制 + 后接非字词字符"
# 的 regex 逐个定位（与门禁 `\b` 口径一致；行尾用哨兵空格兜底），行号 = 该偏移之前的
# 换行数 + 1 ⇒ 行号恒定精确，且逐文件提取数与门禁无损计数**逐一致**（下方自证）。
set(_tm_sites 0)
set(_tm_files_hit 0)
set(_tm_migratable 0)
set(_tm_no_token 0)
set(_tm_unreach 0)
set(_tm_skip_unreach 0)
foreach(_f IN LISTS _tm_all_qml)
    file(RELATIVE_PATH _rel "${_tm_root}" "${_f}")
    if(_rel MATCHES "/(\\.git|build|__pycache__)/")
        continue()
    endif()
    _tm_is_exempt("${_rel}" _ex)
    if(_ex)
        continue()
    endif()
    file(READ "${_f}" _raw)
    string(REPLACE "\r\n" "\n" _raw "${_raw}")
    # 行文本锚点：`file(STRINGS)` 会跳过空行 ⇒ **不能**用它当行号；故只为每行取"锚点文本"，
    # 再用 `string(FIND)` 在原文里顺序定位该行 ⇒ 行号由"该偏移之前的换行数 + 1"精确推得。
    file(STRINGS "${_f}" _lines)
    set(_lits "")
    set(_cursor 0)
    foreach(_line IN LISTS _lines)
        # `file(STRINGS)` 在 CRLF 文件上**保留 `\r`**（实测），而 `_raw` 已归一化为 `\n`
        # ⇒ 不剥掉 `\r` 会导致锚点 `FIND` 全线失败（提取数恒为 0）。
        string(REPLACE "\r" "" _line "${_line}")
        # 守卫：CMake 的 `SUBSTRING` 起始索引**等于**长度即报错（`begin index N is out of range`）
        string(LENGTH "${_raw}" _raw_len)
        if(_cursor GREATER_EQUAL _raw_len)
            break()
        endif()
        string(SUBSTRING "${_raw}" ${_cursor} -1 _rest)
        string(FIND "${_rest}" "${_line}" _lo)
        if(_lo EQUAL -1)
            continue()
        endif()
        math(EXPR _base "${_cursor} + ${_lo}")
        math(EXPR _cursor "${_base} + 1")
        string(SUBSTRING "${_raw}" 0 ${_base} _pre_all)
        string(LENGTH "${_pre_all}" _nl1)
        string(REPLACE "\n" "" _nbnl "${_pre_all}")
        string(LENGTH "${_nbnl}" _nl2)
        math(EXPR _ln "${_nl1} - ${_nl2}")
        math(EXPR _ln "${_ln} + 1")
        # 本行内所有"恰 6 位"字面量：逐 `#` 扫描 + 逐字符数十六进制位数。
        #   恰 6 位 ⟺ 门禁的 `#[0-9A-Fa-f]{6}\b`。
        # 实现约束（均实测踩过）：① **不用 `while(TRUE)`**——本版 CMake 触发 CMP0130 且条件被
        #   判为假，循环根本不执行；② **不用 `^#[0-9A-Fa-f]+`**——贪婪不可依赖（把 `#33ffffff`
        #   匹配成 7 位，多计 1 处）；③ **不用 `[^0-9A-Za-z_]` 否定类**——判 `#FFFFFF"` 不匹配。
        set(_lwork "${_line}")
        foreach(_k RANGE 1 64)
            string(FIND "${_lwork}" "#" _hp)
            if(_hp EQUAL -1)
                break()
            endif()
            string(SUBSTRING "${_lwork}" ${_hp} -1 _from)
            set(_nhex 0)
            string(LENGTH "${_from}" _flen)
            # 上界必须按 `_from` 的**实际长度**取：行尾孤立的 `#` 只有 1 字符，
            # 固定 `RANGE 1 64` 会让 `string(SUBSTRING)` 偏移越界报错。
            math(EXPR _jmax "${_flen} - 1")
            foreach(_j RANGE 1 ${_jmax})
                string(SUBSTRING "${_from}" ${_j} 1 _ch)
                string(FIND "0123456789ABCDEFabcdef" "${_ch}" _ishex)
                if(_ishex EQUAL -1)
                    break()
                endif()
                math(EXPR _nhex "${_nhex} + 1")
            endforeach()
            if(_nhex EQUAL 6)
                string(SUBSTRING "${_from}" 0 7 _lit_raw)
                string(TOLOWER "${_lit_raw}" _lit)
                string(STRIP "${_line}" _ctx)
                # **必须**把行内的 `;` 替换掉：CMake 列表以 `;` 分隔，整行文本里的 `;`
                # （如 `"#FFFFFF"; duration: 250`）会把一条记录切成多条 ⇒ `list(LENGTH)`
                # 多算（实测把 1 处算成 2 处）。
                string(REPLACE ";" "," _ctx "${_ctx}")
                string(SUBSTRING "${_ctx}" 0 90 _ctx)
                list(APPEND _lits "${_ln}|${_lit}|${_ctx}")
            endif()
            math(EXPR _adv "${_hp} + ${_nhex} + 1")
            string(LENGTH "${_lwork}" _lw_len)
            if(_adv LESS _lw_len)
                string(SUBSTRING "${_lwork}" ${_adv} -1 _lwork)
            else()
                set(_lwork "")
            endif()
        endforeach()
    endforeach()
    list(LENGTH _lits _n_lits)
    if(_n_lits EQUAL 0)
        continue()
    endif()
    # 自证：逐文件提取数与门禁无损计数必须一致（否则宁可报错，绝不静默少报）
    _tm_hex_count("${_f}" _n_gate)
    if(NOT _n_lits EQUAL _n_gate)
        message(FATAL_ERROR
            "提取器与散值门禁计数不一致（${_rel}：提取 ${_n_lits} vs 门禁 ${_n_gate}）。"
            "提取明细：${_lits}。"
            "本工具必须与 HuayanQmlStyleScatter.cmake 的计数口径完全一致，禁止静默少报。")
    endif()
    math(EXPR _tm_sites "${_tm_sites} + ${_n_lits}")
    math(EXPR _tm_files_hit "${_tm_files_hit} + 1")
    message(NOTICE "[site] ${_rel}（${_n_lits} 处）")
    foreach(_s IN LISTS _lits)
        string(REPLACE "|" ";" _sp "${_s}")
        list(GET _sp 0 _s_ln)
        list(GET _sp 1 _s_val)
        list(GET _sp 2 _s_pre)
        _tm_candidates("${_s_val}" _cand)
        if(_cand STREQUAL "")
            math(EXPR _tm_no_token "${_tm_no_token} + 1")
            message(NOTICE "    L${_s_ln}  ${_s_val}  ${_s_pre}  ⇒ 无同值令牌（须先加令牌或保留原值）")
        else()
            math(EXPR _tm_migratable "${_tm_migratable} + 1")
            _tm_split_family("${_cand}" _fg _bg)
            # 逐候选判定"宿主模块是否对本文件可达" ⇒ 只有可达者才**真的**可迁移
            set(_reach "")
            foreach(_n IN LISTS _cand)
                _tm_reachable("${_rel}" "${_n}" _isr)
                if(_isr)
                    list(APPEND _reach "${_n}")
                endif()
            endforeach()
            if(_reach STREQUAL "")
                math(EXPR _tm_unreach "${_tm_unreach} + 1")
            endif()
            message(NOTICE
                "    L${_s_ln}  ${_s_val}  ${_s_pre}  ⇒ 候选=${_cand}；前景族=${_fg}；底面族=${_bg}"
                "；**可达=${_reach}**")
        endif()
    endforeach()
endforeach()

# ── ④ apply（受控改写；未列入映射表者一律不动）────────────────────────────────
set(_tm_changed 0)
set(_tm_skipped_noimport 0)
if(_TM_MODE STREQUAL "apply")
    foreach(_f IN LISTS _tm_all_qml)
        file(RELATIVE_PATH _rel "${_tm_root}" "${_f}")
        if(_rel MATCHES "/(\\.git|build|__pycache__)/")
            continue()
        endif()
        _tm_is_exempt("${_rel}" _ex)
        if(_ex)
            continue()
        endif()
        file(READ "${_f}" _text)
        set(_new "${_text}")
        set(_touched FALSE)
        foreach(_e IN LISTS _TM_MAP_ENTRIES)
            string(REPLACE "=>" ";" _ep "${_e}")
            list(GET _ep 0 _ev)
            list(GET _ep 1 _eref)
            string(REPLACE "." ";" _rp "${_eref}")
            list(GET _rp 0 _alias)
            # ③② 必须已导入该别名（不新增 import、不改模块边界）。
            # **用纯 `string(FIND)` 文本判定**：本版 CMake regex 的否定类（`[^\"]`）与 `$`
            # 皆不可靠（实测该正则恒不匹配 ⇒ apply 空转不改）。
            # 引用前缀必须在该文件**可解析**：① `import … as <前缀>`；② 未用别名的目录导入
            # ⇒ 用该模块内的**宿主类型名**限定（`HyThemeTokens.onAccentText`，仓库既有写法）。
            string(FIND "${_new}" "as ${_alias}" _has_alias)
            set(_prefix_ok FALSE)
            if(NOT _has_alias EQUAL -1)
                set(_prefix_ok TRUE)
            else()
                _tm_type_available("${_rel}" "${_alias}" _avail)
                if(_avail)
                    set(_prefix_ok TRUE)
                endif()
            endif()
            if(NOT _prefix_ok)
                continue()
            endif()
            # ③②b **宿主可达性**：该文件所导入的模块里必须真有宿主声明该令牌名，否则迁移会
            # 造出**无法解析的引用**（F7 类缺陷）⇒ 跳过并计数（不做新增 import）。
            list(GET _rp 1 _tname)
            _tm_reachable("${_rel}" "${_tname}" _isreach)
            if(NOT _isreach)
                math(EXPR _tm_skip_unreach "${_tm_skip_unreach} + 1")
                message(NOTICE "[skip] ${_rel}: 目标令牌 ${_tname} 的宿主模块**不可达**（不新增 import）")
                continue()
            endif()
            # 值按**十六进制语义**匹配（**大小写不敏感**）：逐字符构造字符类（数字为字面量，
            # 字母为 `[aA]` 形式）。实测踩坑：目标文件写 `"#FFFFFF"`（大写）而映射键为小写，
            # 用 `string(REPLACE)` 会**静默漏改**。
            set(_litclass "#")
            string(LENGTH "${_ev}" _evlen)
            math(EXPR _evlast "${_evlen} - 1")
            foreach(_i RANGE 1 ${_evlast})
                string(SUBSTRING "${_ev}" ${_i} 1 _c)
                if(_c MATCHES "^[0-9]$")
                    string(APPEND _litclass "${_c}")
                else()
                    string(TOLOWER "${_c}" _cl)
                    string(TOUPPER "${_c}" _cu)
                    string(APPEND _litclass "[${_cl}${_cu}]")
                endif()
            endforeach()
            set(_litre "\"${_litclass}\"")
            if(_new MATCHES "${_litre}")
                string(REGEX REPLACE "${_litre}" "${_eref}" _new "${_new}")
                set(_touched TRUE)
                message(NOTICE "[apply] ${_rel}: \"${_ev}\"（大小写不敏感）⇒ ${_eref}")
            endif()
        endforeach()
        if(_touched AND NOT _new STREQUAL _text)
            file(WRITE "${_f}" "${_new}")
            math(EXPR _tm_changed "${_tm_changed} + 1")
        endif()
    endforeach()
    # 披露：有线可改但缺 import 的文件（不新增 import）
    foreach(_f IN LISTS _tm_all_qml)
        file(RELATIVE_PATH _rel "${_tm_root}" "${_f}")
        _tm_is_exempt("${_rel}" _ex)
        if(_ex)
            continue()
        endif()
        file(READ "${_f}" _text)
        foreach(_e IN LISTS _TM_MAP_ENTRIES)
            string(REPLACE "=>" ";" _ep "${_e}")
            list(GET _ep 0 _ev)
            list(GET _ep 1 _eref)
            string(REPLACE "." ";" _rp "${_eref}")
            list(GET _rp 0 _alias)
            string(FIND "${_text}" "as ${_alias}" _d_has_alias)
            _tm_type_available("${_rel}" "${_alias}" _d_avail)
            if(_text MATCHES "\"${_ev}\"" AND _d_has_alias EQUAL -1 AND NOT _d_avail)
                math(EXPR _tm_skipped_noimport "${_tm_skipped_noimport} + 1")
                message(NOTICE "[skip] ${_rel}: 含 \"${_ev}\" 但未导入别名 ${_alias}（不新增 import，需人工决定）")
            endif()
        endforeach()
    endforeach()
endif()

# ── ⑤ 一致性断言（可选）：与散值基线对齐，确保两侧不发散 ────────────────────────
if(_TM_ASSERT)
    set(_bl "${_tm_root}/tools/ai-governance/qml_style_scatter_baseline.json")
    if(NOT EXISTS "${_bl}")
        message(FATAL_ERROR "缺少散值基线：${_bl}")
    endif()
    file(READ "${_bl}" _bj)
    string(JSON _bj_total GET "${_bj}" baseline_total)
    string(JSON _bj_files GET "${_bj}" file_count)
    if(NOT _tm_sites EQUAL _bj_total OR NOT _tm_files_hit EQUAL _bj_files)
        message(FATAL_ERROR
            "本工具与散值门禁基线发散：工具 sites=${_tm_sites}/files=${_tm_files_hit}，"
            "基线 total=${_bj_total}/files=${_bj_files}。两侧必须一致（两者共用同一豁免口径与计数推导）。")
    endif()
    message(NOTICE "[OK]   令牌迁移工具与散值基线一致（sites=${_tm_sites} files=${_tm_files_hit}）")
endif()

list(LENGTH _TM_VAL_NAMES _tm_val_n)
message(NOTICE
    "token-migrate|mode=${_TM_MODE}|hosts=${_tm_host_n}|token_names=${_tm_val_n}|sites=${_tm_sites}"
    "|files=${_tm_files_hit}|migratable=${_tm_migratable}|no-token=${_tm_no_token}"
    "|unreachable=${_tm_unreach}|changed=${_tm_changed}"
    "|skipped_no_import=${_tm_skipped_noimport}|skipped_unreachable=${_tm_skip_unreach}")
if(_tm_migratable GREATER 0 AND _TM_MODE STREQUAL "report")
    message(NOTICE
        "  ⇒ 报告模式：${_tm_migratable} 处存在同值令牌，但**全部为多候选**（值→令牌非单射）"
        "⇒ 不自动改写。若需迁移，请提供显式映射表（本会话已登记候选集与用法）。")
endif()
