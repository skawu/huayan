# test_root_namespace_case.cmake — 根命名空间大小写门禁（#2751 P1-5，裁定 D29）
#
# 用法：
#   cmake -DHUAYAN_ROOT=<repo> -P cmake/scripts/tests/test_root_namespace_case.cmake
#   cmake -DHUAYAN_ROOT=<fixture> -DHUAYAN_MIN_FILES=0 -DHUAYAN_MIN_LOWER=0 -P ...
# 退出码 0 = 通过；非 0 = 失败（fail-closed）。
#
# 判据（裁定 D29 = 统一小写 `huayan`，以现有主流为准）：
#   活动代码根内**不得**出现 `Huayan::`（含 `namespace Huayan…` / `using namespace Huayan…`
#   / 限定引用 `Huayan::X` / 收尾注释 `} // namespace Huayan::X`）；根命名空间必须为小写 `huayan::`。
#
# 事实依据（#2751 P1-5）：归一前 `namespace Huayan` 62 行 vs `namespace huayan` 211 行，
#   两套根大小写并存且子组件命名族不同（`Huayan::Gateway` vs `huayan::gateway`）。
#   本轮把活动代码根的 134 处 `Huayan::` 归一到 `huayan::`（37 文件）。
#
# 扫描根与排除：
#   - 扫描 `apps/`、`src/`、`services/`、`tests/`（源码后缀 + `.md`，因 `src/**` 下存在
#     与代码同步的 README 命名空间说明）；
#   - **排除** `archive/**`（冻结的历史遗存）与 `docs/**`（文档面，属 HR-04 线）——
#     两者不在扫描根内；如需例外必须经 ADR / Owner Gate 后在此登记。
#
# 反假绿：必须同时满足 ① 扫描文件数下限 ② 小写 `huayan::` 命中数下限
#   （后者证明扫描确实读到了命名空间文本，而非"什么都匹配不到"）。
cmake_minimum_required(VERSION 3.22)

if(NOT DEFINED HUAYAN_ROOT)
    message(FATAL_ERROR "需提供 -DHUAYAN_ROOT=<仓库根>")
endif()

if(NOT DEFINED HUAYAN_MIN_FILES)
    set(HUAYAN_MIN_FILES 300)
endif()
if(NOT DEFINED HUAYAN_MIN_LOWER)
    set(HUAYAN_MIN_LOWER 500)
endif()
set(_HUAYAN_MIN_FILES "${HUAYAN_MIN_FILES}")
set(_HUAYAN_MIN_LOWER "${HUAYAN_MIN_LOWER}")

set(_HUAYAN_ROOTS apps src services tests)
set(_HUAYAN_SUFFIXES .h .hh .hpp .hxx .c .cc .cpp .cxx .md)
set(_HUAYAN_SKIP_NAMES build depends thirdpart third_party .git)

# 经 ADR / Owner Gate 授权的例外（当前为空；archive/docs 不在扫描根内）。
set(_HUAYAN_ALLOWED_UPPER_ROOT "")

set(_files "")
foreach(_root IN LISTS _HUAYAN_ROOTS)
    if(NOT IS_DIRECTORY "${HUAYAN_ROOT}/${_root}")
        message(SEND_ERROR "[FAIL] 扫描根缺失：${HUAYAN_ROOT}/${_root}")
        continue()
    endif()
    file(GLOB_RECURSE _cand RELATIVE "${HUAYAN_ROOT}" "${HUAYAN_ROOT}/${_root}/*")
    foreach(_f IN LISTS _cand)
        string(REPLACE "\\" "/" _f "${_f}")
        get_filename_component(_ext "${_f}" EXT)
        if(NOT _ext IN_LIST _HUAYAN_SUFFIXES)
            continue()
        endif()
        set(_skip FALSE)
        foreach(_s IN LISTS _HUAYAN_SKIP_NAMES)
            if(_f MATCHES "(^|/)${_s}/")
                set(_skip TRUE)
            endif()
        endforeach()
        if(_skip)
            continue()
        endif()
        list(APPEND _files "${_f}")
    endforeach()
endforeach()
list(LENGTH _files _n_files)

set(_violations "")
set(_n_lower 0)
foreach(_f IN LISTS _files)
    file(READ "${HUAYAN_ROOT}/${_f}" _c)
    string(REGEX MATCHALL "huayan::" _lo "${_c}")
    list(LENGTH _lo _nlo)
    math(EXPR _n_lower "${_n_lower}+${_nlo}")
    # 大写根：`Huayan::` 是精确标记（`HUAYAN_*` 宏与 `HuayanDesigner`/`Hy*` 等标识符不会命中）
    string(REGEX MATCHALL "Huayan::" _up "${_c}")
    list(LENGTH _up _nup)
    if(_nup GREATER 0 AND NOT _f IN_LIST _HUAYAN_ALLOWED_UPPER_ROOT)
        list(APPEND _violations "${_f}|${_nup}")
    endif()
endforeach()

if(_n_files LESS _HUAYAN_MIN_FILES OR _n_lower LESS _HUAYAN_MIN_LOWER)
    message(SEND_ERROR
        "[FAIL] 扫描退化（防恒真假绿）：files=${_n_files}（下限 ${_HUAYAN_MIN_FILES}）"
        " lower_huayan_hits=${_n_lower}（下限 ${_HUAYAN_MIN_LOWER}）")
endif()

if(_violations)
    list(LENGTH _violations _nv)
    foreach(_v IN LISTS _violations)
        string(REPLACE "|" " x" _v "${_v}")
        message(SEND_ERROR
            "[FAIL] 根命名空间大小写：'${_v}' 出现 `Huayan::`（D29：根命名空间必须小写 `huayan::`）。"
            " 若属冻结遗存/文档面，必须移出扫描根或经 ADR 登记例外。")
    endforeach()
    message(FATAL_ERROR "[FAIL] 检出 ${_nv} 个文件仍使用大写根命名空间（#2751 P1-5 / D29）")
endif()

message(NOTICE "[OK]   活动代码根内无 `Huayan::`（小写 huayan:: 命中 ${_n_lower}；files=${_n_files}）")
message(NOTICE "  [OK] test_root_namespace_case 通过")
