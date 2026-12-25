# HuayanQmlLint.cmake — QML 静态检查门禁（构建体系原生，qmllint 驱动；裁定 D121-a=A）
#
# 契约：
#   * **只挡新增 / 只挡超基线**：存量按 (文件, 类别) 计数冻结在
#     `cmake/qml_lint_baseline.json`，本检查器**只读**基线（不改写）。
#   * **规则集限定为"不依赖类型解析"的类别**。理由（实测取证）：本仓库尚无 QML 类型信息
#     （`.qmltypes`），qmllint 对自研组件的属性一无所知，`missing-property`(1053)/
#     `unresolved-type`(73)/`import`(170) 绝大多数是**伪报**（报错打的都是 `panelColor`/
#     `lineColor`/`title` 等我们自己的属性）；把伪报固化进基线会掩盖真实回归。
#     纯风格类 `unqualified`(2327) 亦不计入门禁（量大且属风格选择）。
#     **`signal-handler-parameters` 亦已移除（2026-09-20 取证决定）**：该族 5 处**全部是伪报** ——
#     宿主 `HyWorkspacePane.qml` 的 `designerContext` 是 `property var`（动态注入、无静态类型），
#     qmllint 无从得知信号签名，于是把带参 handler（如 `function(name)`）判为"形参多于信号"；
#     按它"修"会**删掉真实参数、破坏行为**。⇒ 规则集只保留**不依赖类型解析**的类别。
#   * **类型信息工程（生成/维护 `.qmltypes`）是后续立项**——它能解锁 `missing-property`/
#     `unresolved-type` 的真实检测能力，届时再把这两类纳入规则集。
#   * 与非 Qt Scope 无关：仅对 `HUAYAN_SCOPE_QT_USAGE_<scope>` 非空的 Scope 注册（见
#     `HuayanTestLabels.cmake::huayan_register_source_gates`）。
#
# 用法：
#   检查（默认）：cmake -DHUAYAN_ROOT=<repo> [-DHUAYAN_QMLLINT=<path>] \
#                      -P cmake/scripts/HuayanQmlLint.cmake
#   导出基线    ：同上并加 -DHUAYAN_QML_LINT_MODE=baseline （打印基线 JSON，经人工审阅后落盘）
#   计数导出    ：同上并加 -DHUAYAN_QML_LINT_MODE=counts   （供守卫/诊断逐条比对）
# 退出码：0 = 通过；非 0 = 存在新增/超基线（QML001）。
cmake_minimum_required(VERSION 3.22)

if(NOT DEFINED HUAYAN_ROOT OR HUAYAN_ROOT STREQUAL "")
    message(FATAL_ERROR "需提供 -DHUAYAN_ROOT=<仓库根>")
endif()
file(TO_CMAKE_PATH "${HUAYAN_ROOT}" _ql_root)

# ── 规则集（唯一事实源；基线文件内的 "ruleset" 必须与此完全一致，否则 FAIL）────────
set(_ql_ruleset
    "duplicate-property-binding"
    "var-used-before-declaration"
    "unused-imports"
    "use-proper-function"
    "Quick.layout-positioning"
    "Quick.property-changes-parsed"
    # ── 类型检查（2026-09-20 自决纳入）：此前因"qrc 与文件系统两套路径约定"导致大量伪报
    #    （`missing-property` 996 / `import` 170）。根因已治（qrc 与 fs **同一约定**：`/apps/...`；
    #    见 `resources.qrc` 与 `apps/runtime/tests/tst_qml_shell_construction.cpp` 的单约定回归断言），
    #    伪报降至可判定规模 ⇒ 纳入规则集、按存量基线**只挡新增**（真正的类型/成员检查）。
    "missing-property"
    "unresolved-type")

set(_ql_excluded_dirs ".git" "build" "__pycache__")
set(_ql_baseline_file "${_ql_root}/cmake/qml_lint_baseline.json")

# ── 定位 qmllint：显式路径 > Qt bin 环境变量 > PATH（doctor 已注入 Qt Kit bin）──────
set(_ql_exe "")
if(DEFINED HUAYAN_QMLLINT AND NOT HUAYAN_QMLLINT STREQUAL "" AND EXISTS "${HUAYAN_QMLLINT}")
    file(TO_CMAKE_PATH "${HUAYAN_QMLLINT}" _ql_exe)
else()
    foreach(_cand "qmllint" "qmllint.exe")
        find_program(_ql_found NAMES "${_cand}")
        if(_ql_found)
            set(_ql_exe "${_ql_found}")
            break()
        endif()
    endforeach()
endif()
if(_ql_exe STREQUAL "")
    message(FATAL_ERROR
        "未找到 qmllint（QML 静态检查门禁不可静默跳过）。请确认 Qt Kit 完整安装，"
        "或经 build.cmd 运行（doctor 会把 Qt Kit bin 注入子进程 PATH）")
endif()

# ── 收集 QML 文件 ────────────────────────────────────────────────────────────
file(GLOB_RECURSE _ql_files LIST_DIRECTORIES FALSE "${_ql_root}/apps/*.qml")
list(SORT _ql_files)
set(_ql_inputs "")
foreach(_f IN LISTS _ql_files)
    file(RELATIVE_PATH _rel "${_ql_root}" "${_f}")
    file(TO_CMAKE_PATH "${_rel}" _rel)
    set(_skip FALSE)
    foreach(_d IN LISTS _ql_excluded_dirs)
        if(_rel MATCHES "(^|/)${_d}/")
            set(_skip TRUE)
        endif()
    endforeach()
    # 测试文件豁免（与散值门禁 D114-c=A 口径一致）：`tst_*` / `tests/` 下的是**测试夹具**，
    # 其布局/颜色写法属harness 代码而非产品样式（例：`HyStateMatrixPage.qml` 单行紧凑夹具）。
    get_filename_component(_ql_base "${_rel}" NAME)
    if(_ql_base MATCHES "^tst_" OR _rel MATCHES "(^|/)tests/")
        set(_skip TRUE)
    endif()
    if(NOT _skip)
        list(APPEND _ql_inputs "${_f}")
    endif()
endforeach()
list(LENGTH _ql_inputs _ql_input_count)

# ── 导入根（`-I`）：由每个 `module A.B.C` 反推（模块目录 = <根>/A/B/C ⇒ 根为其前缀）──
# 实测：不传 `-I` 时 `import Huayan.DesignSystem` 会被判为 "Failed to import … import paths
# set up properly" 而污染结果（例如 HyBadge.qml 的 2 条导入告警在传入根后归零）。
# 目录式导入（qmldir 无 `module` 行，如 theme/）不受 `-I` 影响，其告警由声明一致性解决。
set(_ql_import_roots "")
file(GLOB_RECURSE _ql_qmldirs LIST_DIRECTORIES FALSE "${_ql_root}/apps/qmldir")
foreach(_qd IN LISTS _ql_qmldirs)
    file(STRINGS "${_qd}" _ql_mod_lines REGEX "^[ \t]*module[ \t]+[A-Za-z0-9_.]+")
    if(_ql_mod_lines STREQUAL "")
        continue()
    endif()
    string(REGEX REPLACE "^[ \t]*module[ \t]+([A-Za-z0-9_.]+).*$" "\\1" _ql_mod "${_ql_mod_lines}")
    string(REPLACE "." "/" _ql_modpath "${_ql_mod}")
    get_filename_component(_ql_dir "${_qd}" DIRECTORY)
    string(LENGTH "${_ql_modpath}" _ql_modlen)
    string(LENGTH "${_ql_dir}" _ql_dirlen)
    math(EXPR _ql_cut "${_ql_dirlen} - ${_ql_modlen}")
    if(_ql_cut GREATER 0)
        string(SUBSTRING "${_ql_dir}" 0 ${_ql_cut} _ql_rootcand)
        string(REGEX REPLACE "/$" "" _ql_rootcand "${_ql_rootcand}")
        list(APPEND _ql_import_roots "${_ql_rootcand}")
    endif()
endforeach()
if(_ql_import_roots)
    list(REMOVE_DUPLICATES _ql_import_roots)
endif()
set(_ql_iargs "")
foreach(_r IN LISTS _ql_import_roots)
    list(APPEND _ql_iargs "-I" "${_r}")
endforeach()

# ── 运行 qmllint（一次，全部文件；两路输出都合并）──────────────────────────────
# Pass the real production resource aliases to the type checker. In particular,
# absolute qrc:/ JS imports must be resolved against the same resource surface
# actually installed by the product, not treated as an undefined JS namespace.
set(_ql_resource_args "")
foreach(_ql_resource IN ITEMS resources.qrc apps/designer/qml/shell/designer_shell.qrc)
    if(EXISTS "${_ql_root}/${_ql_resource}")
        list(APPEND _ql_resource_args "--resource" "${_ql_root}/${_ql_resource}")
    endif()
endforeach()
execute_process(
    COMMAND "${_ql_exe}" ${_ql_iargs} ${_ql_resource_args} ${_ql_inputs}
    OUTPUT_VARIABLE _ql_stdout ERROR_VARIABLE _ql_stderr RESULT_VARIABLE _ql_rc
    WORKING_DIRECTORY "${_ql_root}")
set(_ql_out "${_ql_stdout}${_ql_stderr}")
string(REPLACE "\r\n" "\n" _ql_out "${_ql_out}")
string(REPLACE "\\" "/" _ql_out "${_ql_out}")
if(DEFINED HUAYAN_QML_LINT_DUMP AND NOT HUAYAN_QML_LINT_DUMP STREQUAL "")
    file(WRITE "${HUAYAN_QML_LINT_DUMP}" "${_ql_out}")
endif()

# ── 解析：`<Severity>: <path>:<line>:<col>: <message> [<category>]` ────────────
# **必须用行导向原语**：CMake 的 `.` 可跨行匹配、`$` 指整串末尾，且把长文本按 `;` 切列表会
# 被消息里的 `;`（如 `Quick.layout-positioning` 的 "…undefined behavior; use…"）破坏
# （实测两种写法分别漏计 62/191 与 24/85 键）。故先用 `file(STRINGS ... REGEX)` 把
# **匹配规则集类别的行**逐行取出（该原语按行解析并正确转义行内 `;`），再逐行解析。
# 注意：Script Mode 下 `CMAKE_CURRENT_BINARY_DIR` = 当前工作目录（即被调用处的 cwd，通常是仓库根），
# 故显式落在 `build/`（已被 .gitignore 覆盖），避免在仓库根产生游离文件。
set(_ql_tmp "${_ql_root}/build/huayan-qml-lint-raw.txt")
file(WRITE "${_ql_tmp}" "${_ql_out}")
set(_ql_ruleset_alt "")
foreach(_r IN LISTS _ql_ruleset)
    string(REPLACE "." "\\." _r_esc "${_r}")
    if(_ql_ruleset_alt STREQUAL "")
        set(_ql_ruleset_alt "${_r_esc}")
    else()
        set(_ql_ruleset_alt "${_ql_ruleset_alt}|${_r_esc}")
    endif()
endforeach()
file(STRINGS "${_ql_tmp}" _ql_lines REGEX "\\[(${_ql_ruleset_alt})\\]")

set(_ql_rel_counts "")   # 形如 "<rel>|<category>=<n>"
set(_ql_total 0)
foreach(_line IN LISTS _ql_lines)
    if(NOT _line MATCHES "^[ \t]*(Warning|Error|Info):[ \t]+(.*):([0-9]+):([0-9]+):[ \t]+(.*)$")
        continue()
    endif()
    set(_ql_path "${CMAKE_MATCH_2}")
    set(_ql_body "${CMAKE_MATCH_5}")
    if(NOT _ql_body MATCHES "\\[([A-Za-z0-9.\\-]+)\\][ \t]*$")
        continue()
    endif()
    set(_ql_cat "${CMAKE_MATCH_1}")
    if(NOT _ql_cat IN_LIST _ql_ruleset)
        continue()
    endif()
    # 归一为仓库相对路径：qmllint 回显的是**我们传入的绝对路径**，故直接剥离根前缀
    # （比 `file(RELATIVE_PATH)` 更稳：后者在某些路径形态下会静默返回 `../..` 形式而漏计）。
    if(NOT _ql_path MATCHES "^${_ql_root}/")
        continue()   # 不在本仓库内，与本门禁无关
    endif()
    string(REPLACE "${_ql_root}/" "" _ql_rel "${_ql_path}")
    set(_ql_key "${_ql_rel}|${_ql_cat}")
    set(_ql_found FALSE)
    set(_ql_new "")
    foreach(_pair IN LISTS _ql_rel_counts)
        string(REGEX REPLACE "^(.*)=([0-9]+)$" "\\1" _k "${_pair}")
        string(REGEX REPLACE "^(.*)=([0-9]+)$" "\\2" _v "${_pair}")
        if(_k STREQUAL "${_ql_key}")
            math(EXPR _v "${_v} + 1")
            set(_ql_found TRUE)
        endif()
        list(APPEND _ql_new "${_k}=${_v}")
    endforeach()
    if(NOT _ql_found)
        list(APPEND _ql_new "${_ql_key}=1")
    endif()
    set(_ql_rel_counts "${_ql_new}")
endforeach()
list(LENGTH _ql_rel_counts _ql_key_count)
foreach(_pair IN LISTS _ql_rel_counts)
    string(REGEX REPLACE "^(.*)=([0-9]+)$" "\\2" _v "${_pair}")
    math(EXPR _ql_total "${_ql_total} + ${_v}")
endforeach()

# ── 计数导出模式 ─────────────────────────────────────────────────────────────
if(DEFINED HUAYAN_QML_LINT_MODE AND HUAYAN_QML_LINT_MODE STREQUAL "counts")
    foreach(_pair IN LISTS _ql_rel_counts)
        string(REGEX REPLACE "^(.*)=([0-9]+)$" "\\1" _k "${_pair}")
        string(REGEX REPLACE "^(.*)=([0-9]+)$" "\\2" _v "${_pair}")
        message(NOTICE "QLCOUNT ${_k} ${_v}")
    endforeach()
    message(NOTICE "QLTOTAL ${_ql_total}")
    message(NOTICE "QLKEYS ${_ql_key_count}")
    message(NOTICE "QLINPUTS ${_ql_input_count}")
    return()
endif()

# ── 基线导出模式（供人工审阅后落盘）──────────────────────────────────────────
if(DEFINED HUAYAN_QML_LINT_MODE AND HUAYAN_QML_LINT_MODE STREQUAL "baseline")
    set(_ql_ruleset_json "")
    foreach(_r IN LISTS _ql_ruleset)
        if(_ql_ruleset_json STREQUAL "")
            set(_ql_ruleset_json "\"${_r}\"")
        else()
            set(_ql_ruleset_json "${_ql_ruleset_json}, \"${_r}\"")
        endif()
    endforeach()
    set(_ql_files_json "")
    foreach(_pair IN LISTS _ql_rel_counts)
        string(REGEX REPLACE "^(.*)=([0-9]+)$" "\\1" _k "${_pair}")
        string(REGEX REPLACE "^(.*)=([0-9]+)$" "\\2" _v "${_pair}")
        string(REGEX REPLACE "^(.*)\\|([^|]+)$" "\\1" _rel "${_k}")
        string(REGEX REPLACE "^(.*)\\|([^|]+)$" "\\2" _cat "${_k}")
        list(APPEND _ql_files_json "    \"${_rel}|${_cat}\": ${_v}")
    endforeach()
    string(REPLACE ";" ",\n" _ql_files_json "${_ql_files_json}")
    set(_ql_payload "{\n  \"ruleset\": [${_ql_ruleset_json}],\n  \"baseline_total\": ${_ql_total},\n  \"key_count\": ${_ql_key_count},\n  \"keys\": {\n${_ql_files_json}\n  }\n}\n")
    # 仅当显式给出输出路径时才写盘（默认只打印）——"检查器不改写基线"是硬契约：
    # 基线更新必须由人显式给出路径、审阅 diff 后提交。
    if(DEFINED HUAYAN_QML_LINT_BASELINE_OUT AND NOT HUAYAN_QML_LINT_BASELINE_OUT STREQUAL "")
        file(WRITE "${HUAYAN_QML_LINT_BASELINE_OUT}" "${_ql_payload}")
        message(NOTICE "baseline written: ${HUAYAN_QML_LINT_BASELINE_OUT} (total=${_ql_total}, keys=${_ql_key_count})")
    else()
        message(NOTICE "${_ql_payload}")
    endif()
    return()
endif()

# ── 判定：只挡新增 / 只挡超基线 ───────────────────────────────────────────────
set(_ql_allowed "")
set(_ql_allowed_total 0)
set(_ql_baseline_ruleset "")
if(EXISTS "${_ql_baseline_file}")
    file(READ "${_ql_baseline_file}" _ql_bjson)
    # 注意：`string(JSON ... GET ...)` 对**数组**返回原始 JSON 文本而非列表，
    # 故必须用 `LENGTH` + `MEMBER <i>` 枚举（与 keys 的取法一致）。
    string(JSON _ql_rslen ERROR_VARIABLE _ql_rserr LENGTH "${_ql_bjson}" ruleset)
    if(_ql_rserr)
        message(FATAL_ERROR "基线缺少 ruleset 字段：${_ql_baseline_file}（${_ql_rserr}）")
    endif()
    set(_ql_baseline_ruleset "")
    if(_ql_rslen GREATER 0)
        math(EXPR _ql_rslast "${_ql_rslen} - 1")
        foreach(_i RANGE 0 ${_ql_rslast})
            # 数组元素用**数字索引路径**取（`MEMBER` 只适用于对象）。
            string(JSON _ql_r GET "${_ql_bjson}" ruleset ${_i})
            list(APPEND _ql_baseline_ruleset "${_ql_r}")
        endforeach()
    endif()
    string(JSON _ql_blen ERROR_VARIABLE _ql_berr LENGTH "${_ql_bjson}" keys)
    if(_ql_berr)
        message(FATAL_ERROR "基线缺少 keys 字段：${_ql_baseline_file}（${_ql_berr}）")
    endif()
    if(_ql_blen GREATER 0)
        math(EXPR _ql_blast "${_ql_blen} - 1")
        foreach(_i RANGE 0 ${_ql_blast})
            string(JSON _k MEMBER "${_ql_bjson}" keys ${_i})
            string(JSON _v GET "${_ql_bjson}" keys "${_k}")
            list(APPEND _ql_allowed "${_k}=${_v}")
            math(EXPR _ql_allowed_total "${_ql_allowed_total} + ${_v}")
        endforeach()
    endif()
else()
    message(FATAL_ERROR
        "缺少 QML 静态检查基线：${_ql_baseline_file}。"
        "请用 -DHUAYAN_QML_LINT_MODE=baseline 导出并**经人工审阅**后落盘")
endif()

# 规则集一致性守卫：防止有人悄悄缩小规则集（那会让门禁"变绿"而不被发现）。
list(SORT _ql_ruleset)
list(SORT _ql_baseline_ruleset)
if(NOT "${_ql_ruleset}" STREQUAL "${_ql_baseline_ruleset}")
    message(FATAL_ERROR
        "基线 ruleset 与本脚本内置规则集不一致（禁止静默缩小规则集）：\n"
        "  脚本: ${_ql_ruleset}\n  基线: ${_ql_baseline_ruleset}\n"
        "  如需变更规则集，请同步改写两处并在 PR 说明理由")
endif()

set(_ql_violations "")
foreach(_pair IN LISTS _ql_rel_counts)
    string(REGEX REPLACE "^(.*)=([0-9]+)$" "\\1" _k "${_pair}")
    string(REGEX REPLACE "^(.*)=([0-9]+)$" "\\2" _n "${_pair}")
    set(_limit 0)
    foreach(_apair IN LISTS _ql_allowed)
        string(REGEX REPLACE "^(.*)=([0-9]+)$" "\\1" _ak "${_apair}")
        if(_ak STREQUAL "${_k}")
            string(REGEX REPLACE "^(.*)=([0-9]+)$" "\\2" _limit "${_apair}")
        endif()
    endforeach()
    if(_n GREATER _limit)
        list(APPEND _ql_violations "${_k}: ${_n} > baseline ${_limit}")
    endif()
endforeach()

list(LENGTH _ql_violations _ql_nv)
foreach(_v IN LISTS _ql_violations)
    message(NOTICE "[ERROR] QML001 ${_v}")
endforeach()
message(NOTICE
    "summary: qmllint rule-hits=${_ql_total} (baseline ${_ql_allowed_total}) \
keys=${_ql_key_count} inputs=${_ql_input_count} violations=${_ql_nv}")

if(_ql_nv GREATER 0)
    message(FATAL_ERROR
        "QML 静态检查门禁失败：${_ql_nv} 处新增/超基线（QML001）。规则集 = 不依赖类型解析的类别；\
修好后用 -DHUAYAN_QML_LINT_MODE=baseline 导出并人工审阅落盘新基线。")
endif()
message(NOTICE "  [OK] QML 静态检查门禁通过（只挡新增；基线只读）")
