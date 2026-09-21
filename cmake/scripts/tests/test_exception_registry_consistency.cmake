# test_exception_registry_consistency.cmake — 例外清单一致性门禁（#2745 P1-5 / 支路 #2745-a）
#
# 用法：
#   cmake -DHUAYAN_ROOT=<repo> -P cmake/scripts/tests/test_exception_registry_consistency.cmake
#   cmake -DHUAYAN_ROOT=<fixture> -DHUAYAN_MIN_*=<n> …   # 哨兵夹具负向证明
# 退出码 0 = 通过；非 0 = 失败（fail-closed）。
#
# 背景（#2745 P1-5）：例外/迁移口径存在**多处维护**且无唯一清单：
#   - `tools/ai-governance/root-directory-manifest.json`：**顶层目录准入**事实源
#     （`directories[].status` ∈ {allowed, legacy-exception}）；
#   - `tools/architecture/boundaries.json`：**边界例外**（`qt_legacy_exceptions`）与
#     **迁移治理**（`source_directory_governance[]`，含 owner / exit_condition / migration_issues）。
#   两者粒度不同（顶层目录 vs 源码子树），因此不能简单互查相等；本门禁把可机械验证的
#   **跨文件一致性**钉住：
#
#   R1（例外必须有主）每个 `qt_legacy_exceptions` 路径必须有一条 `source_directory_governance`
#      登记（否则是"无主的边界例外"）；
#   R2（登记必须完整）每条治理登记必须有非空 `owner`、`exit_condition` 且 `migration_issues` 非空；
#   R3（登记必须落在已准入目录）治理路径的首段必须已在 manifest 中登记，且其 `status`
#      ∈ {allowed, legacy-exception}（否则例外落在未登记目录下）；
#   R4（非真空守卫）各集合数量不得低于下限（防"把清单清空即通过"的假绿）。
#   R5（legacy 必须有主/有期/有退出条件；#2745 P1-7 / 裁定 D79-a=A）`status=legacy-exception`
#      的顶层目录必须同时具备非空 `legacy_policy` / `owner` / `deadline` / `exit_condition` /
#      `owner_gate_evidence`，且 `migration_issues` 至少 1 条（防"无主 legacy 目录"长期存活，
#      与 `final-switch-plan` 的"零无主"表述保持事实一致）。
#
# 仅做可机械验证的一致性；**不**裁决 `qt_legacy_exceptions` 的粒度语义（属 HR-02 架构口径）。
cmake_minimum_required(VERSION 3.22)

if(NOT DEFINED HUAYAN_ROOT)
    message(FATAL_ERROR "需提供 -DHUAYAN_ROOT=<仓库根>")
endif()

set(_HUAYAN_BOUNDARIES "${HUAYAN_ROOT}/tools/architecture/boundaries.json")
set(_HUAYAN_MANIFEST "${HUAYAN_ROOT}/tools/ai-governance/root-directory-manifest.json")
if(NOT EXISTS "${_HUAYAN_BOUNDARIES}")
    message(FATAL_ERROR "[FAIL] 缺失（fail-closed）：${_HUAYAN_BOUNDARIES}")
endif()
if(NOT EXISTS "${_HUAYAN_MANIFEST}")
    message(FATAL_ERROR "[FAIL] 缺失（fail-closed）：${_HUAYAN_MANIFEST}")
endif()

# 非真空下限（可用 -DHUAYAN_MIN_* 覆盖，供夹具负向证明）
if(NOT DEFINED HUAYAN_MIN_FORBIDDEN_ROOTS)
    set(HUAYAN_MIN_FORBIDDEN_ROOTS 10)
endif()
if(NOT DEFINED HUAYAN_MIN_GOVERNANCE)
    set(HUAYAN_MIN_GOVERNANCE 5)
endif()
if(NOT DEFINED HUAYAN_MIN_QT_EXCEPTIONS)
    set(HUAYAN_MIN_QT_EXCEPTIONS 1)
endif()
if(NOT DEFINED HUAYAN_MIN_MANIFEST_DIRS)
    set(HUAYAN_MIN_MANIFEST_DIRS 15)
endif()

file(READ "${_HUAYAN_BOUNDARIES}" _bjson)
file(READ "${_HUAYAN_MANIFEST}" _mjson)

# ⚠️ `string(JSON ... ERROR_VARIABLE <v>)` 在**成功**时会把 <v> 设为 `NOTFOUND`（非空！）
# ⇒ 判错时必须显式排除 `NOTFOUND`，否则会把成功当失败。
foreach(_pair IN ITEMS "qt_forbidden_roots|_n_forbidden" "qt_legacy_exceptions|_n_qtexc"
                       "source_directory_governance|_n_gov")
    string(REPLACE "|" ";" _kv "${_pair}")
    list(GET _kv 0 _key)
    list(GET _kv 1 _var)
    string(JSON ${_var} ERROR_VARIABLE _e LENGTH "${_bjson}" ${_key})
    if(NOT "${_e}" STREQUAL "NOTFOUND" AND NOT "${_e}" STREQUAL "")
        message(FATAL_ERROR "[FAIL] boundaries.json 无法解析 `${_key}`（fail-closed）：${_e}")
    endif()
endforeach()
string(JSON _n_dirs ERROR_VARIABLE _e LENGTH "${_mjson}" directories)
if(NOT "${_e}" STREQUAL "NOTFOUND" AND NOT "${_e}" STREQUAL "")
    message(FATAL_ERROR "[FAIL] root-directory-manifest.json 无法解析 `directories`（fail-closed）：${_e}")
endif()

set(_violations "")

# ── R4 非真空守卫（先判，避免"空清单即通过"）────────────────────────
if(_n_forbidden LESS HUAYAN_MIN_FORBIDDEN_ROOTS)
    list(APPEND _violations "R4 qt_forbidden_roots=${_n_forbidden} < 下限 ${HUAYAN_MIN_FORBIDDEN_ROOTS}")
endif()
if(_n_gov LESS HUAYAN_MIN_GOVERNANCE)
    list(APPEND _violations "R4 source_directory_governance=${_n_gov} < 下限 ${HUAYAN_MIN_GOVERNANCE}")
endif()
if(_n_qtexc LESS HUAYAN_MIN_QT_EXCEPTIONS)
    list(APPEND _violations "R4 qt_legacy_exceptions=${_n_qtexc} < 下限 ${HUAYAN_MIN_QT_EXCEPTIONS}")
endif()
if(_n_dirs LESS HUAYAN_MIN_MANIFEST_DIRS)
    list(APPEND _violations "R4 root-directory-manifest directories=${_n_dirs} < 下限 ${HUAYAN_MIN_MANIFEST_DIRS}")
endif()

# ── manifest：顶层目录 → status ────────────────────────────────────
set(_dir_names "")
set(_n_legacy_dirs 0)
math(EXPR _last "${_n_dirs}-1")
foreach(_i RANGE 0 ${_last})
    string(JSON _dn GET "${_mjson}" directories ${_i} name)
    string(JSON _ds GET "${_mjson}" directories ${_i} status)
    list(APPEND _dir_names "${_dn}")
    set("_STATUS_${_dn}" "${_ds}")
    if(_ds STREQUAL "legacy-exception")
        math(EXPR _n_legacy_dirs "${_n_legacy_dirs} + 1")
    endif()
    if(NOT _ds STREQUAL "allowed" AND NOT _ds STREQUAL "legacy-exception")
        list(APPEND _violations "R3 manifest 目录 '${_dn}' 的 status='${_ds}' 不在 {allowed, legacy-exception}")
    endif()

    # ── R5：legacy-exception 必须有主 / 有期 / 有退出条件（#2745 P1-7）──────
    if(_ds STREQUAL "legacy-exception")
        foreach(_k IN ITEMS legacy_policy owner deadline exit_condition owner_gate_evidence)
            string(JSON _v ERROR_VARIABLE _e GET "${_mjson}" directories ${_i} ${_k})
            if(NOT "${_e}" STREQUAL "NOTFOUND" AND NOT "${_e}" STREQUAL "")
                list(APPEND _violations
                     "R5 legacy-exception 目录 '${_dn}' 缺字段 `${_k}`（无主/无期限/无退出条件）")
            elseif("${_v}" STREQUAL "")
                list(APPEND _violations "R5 legacy-exception 目录 '${_dn}' 的 `${_k}` 为空")
            endif()
        endforeach()
        string(JSON _n_mi ERROR_VARIABLE _e LENGTH "${_mjson}" directories ${_i} migration_issues)
        if(NOT "${_e}" STREQUAL "NOTFOUND" AND NOT "${_e}" STREQUAL "")
            list(APPEND _violations "R5 legacy-exception 目录 '${_dn}' 缺 `migration_issues`（无追踪 Issue）")
        elseif(_n_mi LESS 1)
            list(APPEND _violations "R5 legacy-exception 目录 '${_dn}' 的 `migration_issues` 为空")
        endif()
    endif()
endforeach()

# ── governance：路径集合 + 字段完整性（R1/R2/R3）───────────────────
set(_gov_paths "")
math(EXPR _lastg "${_n_gov}-1")
foreach(_i RANGE 0 ${_lastg})
    string(JSON _gp GET "${_bjson}" source_directory_governance ${_i} path)
    string(JSON _go GET "${_bjson}" source_directory_governance ${_i} owner)
    string(JSON _ge GET "${_bjson}" source_directory_governance ${_i} exit_condition)
    string(JSON _gm ERROR_VARIABLE _gmerr LENGTH "${_bjson}" source_directory_governance ${_i} migration_issues)
    if("${_gmerr}" STREQUAL "NOTFOUND")
        set(_gmerr "")
    endif()
    list(APPEND _gov_paths "${_gp}")
    if("${_go}" STREQUAL "")
        list(APPEND _violations "R2 '${_gp}' 缺 owner（无主的例外/迁移项）")
    endif()
    if("${_ge}" STREQUAL "")
        list(APPEND _violations "R2 '${_gp}' 缺 exit_condition（无退出条件）")
    endif()
    if(NOT "${_gmerr}" STREQUAL "" OR _gm LESS 1)
        list(APPEND _violations "R2 '${_gp}' 的 migration_issues 为空（无追踪 Issue）")
    endif()
    string(REPLACE "/" ";" _seg "${_gp}")
    list(GET _seg 0 _top)
    if(NOT _top IN_LIST _dir_names)
        list(APPEND _violations "R3 治理路径 '${_gp}' 的顶层段 '${_top}' 未在 root-directory-manifest 登记")
    endif()
endforeach()

# ── R1：qt_legacy_exceptions 必须有治理登记 ────────────────────────
math(EXPR _laste "${_n_qtexc}-1")
foreach(_i RANGE 0 ${_laste})
    string(JSON _qp GET "${_bjson}" qt_legacy_exceptions ${_i})
    if(NOT _qp IN_LIST _gov_paths)
        list(APPEND _violations "R1 Qt 边界例外 '${_qp}' 没有 source_directory_governance 登记（无主）")
    endif()
endforeach()

if(_violations)
    list(LENGTH _violations _nv)
    foreach(_v IN LISTS _violations)
        message(SEND_ERROR "[FAIL] 例外清单一致性：${_v}")
    endforeach()
    message(FATAL_ERROR "[FAIL] 检出 ${_nv} 项例外口径不一致（#2745 P1-5 / #2745-a）")
endif()

message(NOTICE
    "[OK]   例外清单一致：qt_forbidden_roots=${_n_forbidden} qt_legacy_exceptions=${_n_qtexc}"
    " governance=${_n_gov} manifest_dirs=${_n_dirs}")
message(NOTICE
    "  [OK] legacy-exception 目录 ${_n_legacy_dirs} 个：均有 policy/owner/deadline/exit_condition/"
    "owner_gate_evidence/migration_issues（R5）")
message(NOTICE "  [OK] test_exception_registry_consistency 通过")
