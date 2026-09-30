# test_doc_exception_vacuum.cmake — 文档域例外清单「非真空 / 废弃键 / 跨域交叉」守卫
# （#2745 P1-5 残余；裁定 D77-a=A）
#
# 用法：
#   cmake -DHUAYAN_ROOT=<repo> -P cmake/scripts/tests/test_doc_exception_vacuum.cmake
#   cmake -DHUAYAN_ROOT=<fixture> -DHUAYAN_MIN_*=<n> -P …   # 哨兵夹具负向证明
# 退出码 0 = 通过；非 0 = 失败（fail-closed）。
#
# 背景：#2745-a（#2832）已钉住 `tools/project-gates/root-directory-manifest.json` ↔
# `tools/architecture/boundaries.json` 的跨文件一致性（R1–R4）。但**文档域**例外事实源
# `tools/docs/rules.json` 的清单此前**没有下限断言**（把清单清空即"通过"），且 docs 域
# `retired_roots` 与源码域 `qt_forbidden_roots` / `source_directory_governance` 之间
# **没有重叠校验**。本门禁补齐可机械验证的部分：
#
#   V1（非真空守卫）`retired_roots` / `forbidden_path_fragments` 数量不得低于下限
#      （防"清空清单即通过"的假绿，与 #2832 R4 同范式）；
#   V2（废弃键守卫）`legacy_roots` 必须为**空**，且必须被**显式标记为已废弃**
#      （`_deprecated_keys.legacy_roots` 非空）⇒ 拒绝对该键新增条目而无需删除历史键；
#   V3（跨域交叉守卫）docs 域 `retired_roots` 与源码域治理路径（`qt_forbidden_roots`
#      ∪ `source_directory_governance[].path`）**不得互为前缀/后代**（同一路径不得
#      既被文档域宣告下线、又被源码域宣称为受治理子树）。
#
# 仅做可机械验证的一致性；**不**裁决例外粒度语义或是否合并事实源（属 HR-02 架构口径）。
cmake_minimum_required(VERSION 3.22)

if(NOT DEFINED HUAYAN_ROOT)
    message(FATAL_ERROR "需提供 -DHUAYAN_ROOT=<仓库根>")
endif()

set(_HUAYAN_RULES "${HUAYAN_ROOT}/tools/docs/rules.json")
set(_HUAYAN_BOUNDARIES "${HUAYAN_ROOT}/tools/architecture/boundaries.json")
foreach(_f IN ITEMS "${_HUAYAN_RULES}" "${_HUAYAN_BOUNDARIES}")
    if(NOT EXISTS "${_f}")
        message(FATAL_ERROR "[FAIL] 缺失（fail-closed）：${_f}")
    endif()
endforeach()

# 非真空下限（可用 -DHUAYAN_MIN_* 覆盖，供夹具负向证明）
if(NOT DEFINED HUAYAN_MIN_RETIRED_ROOTS)
    set(HUAYAN_MIN_RETIRED_ROOTS 8)
endif()
if(NOT DEFINED HUAYAN_MIN_FORBIDDEN_FRAGMENTS)
    set(HUAYAN_MIN_FORBIDDEN_FRAGMENTS 2)
endif()

file(READ "${_HUAYAN_RULES}" _rjson)
file(READ "${_HUAYAN_BOUNDARIES}" _bjson)

# ⚠️ `string(JSON ... ERROR_VARIABLE <v>)` 在**成功**时会把 <v> 设为 `NOTFOUND`（非空！）
# ⇒ 判错时必须显式排除 `NOTFOUND`，否则会把成功当失败。
foreach(_pair IN ITEMS "retired_roots|_n_retired" "forbidden_path_fragments|_n_frag"
                       "legacy_roots|_n_legacy")
    string(REPLACE "|" ";" _kv "${_pair}")
    list(GET _kv 0 _key)
    list(GET _kv 1 _var)
    string(JSON ${_var} ERROR_VARIABLE _e LENGTH "${_rjson}" ${_key})
    if(NOT "${_e}" STREQUAL "NOTFOUND" AND NOT "${_e}" STREQUAL "")
        message(FATAL_ERROR "[FAIL] rules.json 无法解析 `${_key}`（fail-closed）：${_e}")
    endif()
endforeach()
foreach(_pair IN ITEMS "qt_forbidden_roots|_n_forbidden" "source_directory_governance|_n_gov")
    string(REPLACE "|" ";" _kv "${_pair}")
    list(GET _kv 0 _key)
    list(GET _kv 1 _var)
    string(JSON ${_var} ERROR_VARIABLE _e LENGTH "${_bjson}" ${_key})
    if(NOT "${_e}" STREQUAL "NOTFOUND" AND NOT "${_e}" STREQUAL "")
        message(FATAL_ERROR "[FAIL] boundaries.json 无法解析 `${_key}`（fail-closed）：${_e}")
    endif()
endforeach()

set(_violations "")

# ── V1 非真空守卫（先判，避免"空清单即通过"）──────────────────────
if(_n_retired LESS HUAYAN_MIN_RETIRED_ROOTS)
    list(APPEND _violations
         "V1 retired_roots=${_n_retired} < 下限 ${HUAYAN_MIN_RETIRED_ROOTS}（清单疑似被清空）")
endif()
if(_n_frag LESS HUAYAN_MIN_FORBIDDEN_FRAGMENTS)
    list(APPEND _violations
         "V1 forbidden_path_fragments=${_n_frag} < 下限 ${HUAYAN_MIN_FORBIDDEN_FRAGMENTS}")
endif()

# ── V2 废弃键守卫：legacy_roots 必须为空且显式标记已废弃 ────────────
if(NOT _n_legacy EQUAL 0)
    list(APPEND _violations "V2 legacy_roots 必须为空（该键已废弃，不得新增条目）")
endif()
string(JSON _deprecated ERROR_VARIABLE _e GET "${_rjson}" _deprecated_keys legacy_roots)
if(NOT "${_e}" STREQUAL "NOTFOUND" AND NOT "${_e}" STREQUAL "")
    list(APPEND _violations "V2 缺少 `_deprecated_keys.legacy_roots` 废弃标记（无法拒绝对已废弃键新增）")
elseif("${_deprecated}" STREQUAL "")
    list(APPEND _violations "V2 `_deprecated_keys.legacy_roots` 为空串（废弃说明必须写明原因）")
endif()

# ── V3 跨域交叉守卫：docs 域 retired_roots ↔ 源码域治理路径 不得互为前缀/后代 ──
# 前缀判定：把两侧都补一个 '/' 后做字符串前缀比较，避免 'docs/00-project' 与
# 'docs/00-project-x' 这类"看似前缀"的误判。
function(_huayan_prefix_or_equal _a _b _out)
    string(FIND "${_a}/" "${_b}/" _pos)
    if(_pos EQUAL 0)
        set(${_out} TRUE PARENT_SCOPE)
    else()
        set(${_out} FALSE PARENT_SCOPE)
    endif()
endfunction()

set(_src_paths "")
math(EXPR _lastf "${_n_forbidden}-1")
foreach(_i RANGE 0 ${_lastf})
    string(JSON _p GET "${_bjson}" qt_forbidden_roots ${_i})
    list(APPEND _src_paths "${_p}")
endforeach()
math(EXPR _lastg "${_n_gov}-1")
foreach(_i RANGE 0 ${_lastg})
    string(JSON _p GET "${_bjson}" source_directory_governance ${_i} path)
    list(APPEND _src_paths "${_p}")
endforeach()

math(EXPR _lastr "${_n_retired}-1")
foreach(_i RANGE 0 ${_lastr})
    string(JSON _r GET "${_rjson}" retired_roots ${_i})
    foreach(_s IN LISTS _src_paths)
        _huayan_prefix_or_equal("${_r}" "${_s}" _ab)
        _huayan_prefix_or_equal("${_s}" "${_r}" _ba)
        if(_ab OR _ba)
            list(APPEND _violations
                 "V3 跨域冲突：docs retired_roots '${_r}' 与源码域治理路径 '${_s}' 互为前缀/后代")
        endif()
    endforeach()
endforeach()

if(_violations)
    list(LENGTH _violations _nv)
    foreach(_v IN LISTS _violations)
        message(SEND_ERROR "[FAIL] 文档域例外清单守卫：${_v}")
    endforeach()
    message(FATAL_ERROR "[FAIL] 检出 ${_nv} 项（#2745 P1-5 残余 / D77-a=A）")
endif()

message(NOTICE
    "[OK]   文档域例外清单守卫：retired_roots=${_n_retired} forbidden_path_fragments=${_n_frag}"
    " legacy_roots=${_n_legacy}(deprecated) 跨域比对=${_n_forbidden}+${_n_gov}")
message(NOTICE "  [OK] test_doc_exception_vacuum 通过")
