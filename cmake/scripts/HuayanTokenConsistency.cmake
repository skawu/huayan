# HuayanTokenConsistency.cmake — 设计令牌一致性门禁（构建体系原生；裁定 D122-a=A）
#
# 三项**只读**检查（不含任何批量改写能力——改写属另案，须显式裁定）：
#   ① **三宿主同值**：`page*` / `state*` / `chart*` 族在三个令牌宿主中必须**齐全且同值**：
#      `apps/runtime/qml/theme/HyDesignTokens.qml` · `apps/common/qml/theme/HySharedDesignTokens.qml`
#      · `apps/common/qml/theme/HyThemeTokens.qml`（三者互为重复源，历史上靠人工保持同步）。
#   ② **引用可解析**：QML 中的 `Alias.<name>` 令牌引用（`name` 为小写开头 ⇒ 属性/函数引用；
#      大写开头是**类型**引用如 `SharedTokens.HySharedDesignTokens {}`，不计）必须能在
#      **任一令牌宿主**（上述三者 + canonical `HyTokens`/`HyTheme`）中以属性或函数形式找到。
#      这是 **F7 同类缺陷**（"引用了宿主没有的成员"）的回归门禁；测试文件（`tst_*`/`tests/`）
#      豁免（其引用属断言上下文，与散值门禁的豁免口径一致）。
#   ③ **命名与族完整性**：族内令牌名必须 camelCase（`^[a-z][A-Za-z0-9]*$`）；每族至少 3 个名字
#      （防止族被整体误删）。
#
# 用法：cmake -DHUAYAN_ROOT=<repo> -P cmake/scripts/HuayanTokenConsistency.cmake
# 退出码：0 = 通过；非 0 = 存在违规（TOK001/TOK002/TOK003）。
#
# 实现注意（踩过的坑）：解析多行文本必须用 **`file(STRINGS)` 行导向原语** —— CMake regex 的 `.`
# 可跨行匹配、`$` 指整串末尾，且按 `;` 切列表会被行内 `;`（注释里的中文分号/英文分号）破坏。
cmake_minimum_required(VERSION 3.22)

if(NOT DEFINED HUAYAN_ROOT OR HUAYAN_ROOT STREQUAL "")
    message(FATAL_ERROR "需提供 -DHUAYAN_ROOT=<仓库根>")
endif()
file(TO_CMAKE_PATH "${HUAYAN_ROOT}" _tc_root)

set(_tc_hosts
    "apps/runtime/qml/theme/HyDesignTokens.qml"
    "apps/common/qml/theme/HySharedDesignTokens.qml"
    "apps/common/qml/theme/HyThemeTokens.qml")
set(_tc_all_hosts
    "apps/runtime/qml/theme/HyDesignTokens.qml"
    "apps/common/qml/theme/HySharedDesignTokens.qml"
    "apps/common/qml/theme/HyThemeTokens.qml"
    "apps/common/qml/Huayan/DesignSystem/HyTokens.qml"
    "apps/common/qml/Huayan/DesignSystem/HyTheme.qml")
set(_tc_families "page" "state" "chart")
set(_tc_excluded_dirs ".git" "build" "__pycache__")

foreach(_h IN LISTS _tc_all_hosts)
    if(NOT EXISTS "${_tc_root}/${_h}")
        message(FATAL_ERROR "缺少令牌宿主：${_h}")
    endif()
endforeach()

# ── 采集：三宿主的 color 令牌（名→值）与全部宿主的属性/函数名（可解析引用域）────────
set(_tc_color_names "")      # "<host>|<name>=<value>"
set(_tc_union "")            # 所有宿主里可作为 `<Alias>.<name>` 被引用的成员名（去重）
foreach(_h IN LISTS _tc_all_hosts)
    file(STRINGS "${_tc_root}/${_h}" _lines)
    foreach(_l IN LISTS _lines)
        if(_l MATCHES "readonly property[ \t]+[A-Za-z_][A-Za-z0-9_]*[ \t]+([A-Za-z_][A-Za-z0-9_]*)[ \t]*:")
            list(APPEND _tc_union "${CMAKE_MATCH_1}")
        endif()
        if(_l MATCHES "function[ \t]+([A-Za-z_][A-Za-z0-9_]*)[ \t]*\\(")
            list(APPEND _tc_union "${CMAKE_MATCH_1}")
        endif()
        # 收集 color 令牌的**书写值**（字面量 `"#RRGGBB"` 或别名表达式 `HyTokens.x` 皆可）：
        # 同值比对按"书写形式"进行 ⇒ 别名与字面量不一致也会被判定为不一致（这正是要防的漂移）。
        # 末尾 `//` 注释先剥掉，避免把注释差异误判为值差异。
        set(_decl "${_l}")
        string(REGEX REPLACE "//.*$" "" _decl "${_decl}")
        string(STRIP "${_decl}" _decl)
        if(_decl MATCHES "readonly property color[ \t]+([A-Za-z_][A-Za-z0-9_]*)[ \t]*:[ \t]*(.+)$")
            list(APPEND _tc_color_names "${_h}|${CMAKE_MATCH_1}=${CMAKE_MATCH_2}")
        endif()
    endforeach()
endforeach()
list(REMOVE_DUPLICATES _tc_union)
list(LENGTH _tc_union _tc_union_n)

# ── ① 三宿主 page/state/chart 族：齐全 + 同值 ────────────────────────────────
set(_tc_violations "")
set(_tc_host_count 3)
# 族名范围 = **仅三 page 宿主**的族内名字（canonical `HyTokens`/`HyTheme` 独有名不在本契约内：
# 例如 `stateGood`/`stateBad` 属 canonical 语义层，不应被要求在三 page 宿主重复定义）。
set(_tc_family_names "")
foreach(_pair IN LISTS _tc_color_names)
    string(REGEX REPLACE "^([^|]+)\\|([^=]+)=.*$" "\\1" _host "${_pair}")
    if(NOT _host IN_LIST _tc_hosts)
        continue()
    endif()
    string(REGEX REPLACE "^([^|]+)\\|([^=]+)=.*$" "\\2" _name "${_pair}")
    set(_is_family FALSE)
    foreach(_f IN LISTS _tc_families)
        if(_name MATCHES "^${_f}")
            set(_is_family TRUE)
        endif()
    endforeach()
    if(_is_family)
        list(APPEND _tc_family_names "${_name}")
    endif()
endforeach()
list(REMOVE_DUPLICATES _tc_family_names)
list(SORT _tc_family_names)

foreach(_name IN LISTS _tc_family_names)
    set(_vals "")
    set(_defined 0)
    foreach(_h IN LISTS _tc_hosts)
        set(_found "")
        foreach(_pair IN LISTS _tc_color_names)
            if(_pair MATCHES "^${_h}\\|${_name}=(.*)$")
                set(_found "${CMAKE_MATCH_1}")
            endif()
        endforeach()
        if(NOT _found STREQUAL "")
            math(EXPR _defined "${_defined} + 1")
            list(APPEND _vals "${_found}")
        endif()
    endforeach()
    list(REMOVE_DUPLICATES _vals)
    list(LENGTH _vals _n)
    # 必须**三宿主都定义**（`_defined == 3`）且值唯一（`_n == 1`）。
    # 注意：不能只判"去重后是否唯一"——三者**全缺失**时 `_vals` 为空 ⇒ 会误判为一致（本门禁初版即踩此坑）。
    if(NOT _defined EQUAL 3 OR NOT _n EQUAL 1)
        set(_vals_text "${_vals}")
        if(_vals_text STREQUAL "")
            set(_vals_text "<三宿主均未定义>")
        endif()
        list(APPEND _tc_violations
             "TOK001 ${_name}: 需三宿主同值（实为 ${_defined}/3 定义，值集合 [${_vals_text}]）")
    endif()
endforeach()

# ── ③ 命名（camelCase）+ ④ 族完整性（每族 ≥3 名）────────────────────────────
foreach(_name IN LISTS _tc_family_names)
    if(NOT _name MATCHES "^[a-z][A-Za-z0-9]*$")
        list(APPEND _tc_violations "TOK003 ${_name}: 令牌名必须 camelCase（^[a-z][A-Za-z0-9]*$）")
    endif()
endforeach()
foreach(_f IN LISTS _tc_families)
    set(_cnt 0)
    foreach(_name IN LISTS _tc_family_names)
        if(_name MATCHES "^${_f}")
            math(EXPR _cnt "${_cnt} + 1")
        endif()
    endforeach()
    if(_cnt LESS 3)
        list(APPEND _tc_violations "TOK003 族 '${_f}*' 仅 ${_cnt} 个名字（<3，疑被误删）")
    endif()
endforeach()

# ── ② 引用可解析（`Alias.<lowercaseName>` ∈ 宿主成员域）────────────────────────
file(GLOB_RECURSE _tc_qml LIST_DIRECTORIES FALSE "${_tc_root}/apps/*.qml")
list(SORT _tc_qml)
set(_tc_ref_count 0)
set(_tc_ref_files 0)
foreach(_f IN LISTS _tc_qml)
    file(RELATIVE_PATH _rel "${_tc_root}" "${_f}")
    file(TO_CMAKE_PATH "${_rel}" _rel)
    set(_skip FALSE)
    foreach(_d IN LISTS _tc_excluded_dirs)
        if(_rel MATCHES "(^|/)${_d}/")
            set(_skip TRUE)
        endif()
    endforeach()
    get_filename_component(_base "${_rel}" NAME)
    if(_base MATCHES "^tst_" OR _rel MATCHES "(^|/)tests/")
        set(_skip TRUE)   # 测试文件豁免（与散值门禁口径一致）
    endif()
    if(_skip)
        continue()
    endif()
    set(_file_hit FALSE)
    file(STRINGS "${_f}" _flines)
    foreach(_l IN LISTS _flines)
        # 只检查**令牌宿主类型名**后面的成员访问（小写开头）：
        #   `HyThemeTokens.x` / `HyDesignTokens.x` / `HySharedDesignTokens.x` / `HyTokens.x` / `HyTheme.x`
        # 其它 `X.y`（`Math.max`/`root.tone`/`row.implicitWidth`）与类型名访问
        # （`SharedTokens.HySharedDesignTokens {}`，大写开头）都不是令牌成员引用。
        # 实测：别名式令牌成员引用（`Theme.xxx`/`SharedTokens.xxx`）为 0 处，故不引入按文件解析 import 的复杂度。
        string(REGEX MATCHALL
               "(HyThemeTokens|HyDesignTokens|HySharedDesignTokens|HyTokens|HyTheme)\\.[a-z][A-Za-z0-9_]*"
               _toks "${_l}")
        foreach(_t IN LISTS _toks)
            string(REGEX REPLACE "^[A-Za-z_][A-Za-z0-9_]*\\.(.*)$" "\\1" _member "${_t}")
            math(EXPR _tc_ref_count "${_tc_ref_count} + 1")
            if(NOT _member IN_LIST _tc_union)
                list(APPEND _tc_violations "TOK002 ${_rel}: 引用 '${_t}' 的成员在任一令牌宿主中不存在（F7 同类）")
                set(_file_hit TRUE)
            endif()
        endforeach()
    endforeach()
    if(_file_hit)
        math(EXPR _tc_ref_files "${_tc_ref_files} + 1")
    endif()
endforeach()

# ── 报告 ────────────────────────────────────────────────────────────────────
list(LENGTH _tc_family_names _tc_family_n)
list(LENGTH _tc_violations _tc_nv)
foreach(_v IN LISTS _tc_violations)
    message(NOTICE "[ERROR] ${_v}")
endforeach()
message(NOTICE
    "summary: token-families=${_tc_family_n} union-members=${_tc_union_n} \
qualified-refs=${_tc_ref_count} ref-files-with-issues=${_tc_ref_files} violations=${_tc_nv}")

if(_tc_nv GREATER 0)
    message(FATAL_ERROR
        "设计令牌一致性门禁失败：${_tc_nv} 处（TOK001 三宿主不一致 / TOK002 引用不可解析 / TOK003 命名与族完整性）。\
三宿主同值契约见各宿主头部注释；引用不可解析属 F7 同类缺陷，须补宿主成员或修正引用。")
endif()
message(NOTICE "  [OK] 设计令牌一致性门禁通过（三宿主同值 / 引用可解析 / 命名与族完整性）")
