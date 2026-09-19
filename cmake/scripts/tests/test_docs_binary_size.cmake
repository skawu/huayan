# test_docs_binary_size.cmake — `docs/` 二进制入库「上限」门禁（#2745 P1-6；裁定 D77-b=A）
#
# 用法：
#   cmake -DHUAYAN_ROOT=<repo> -P cmake/scripts/tests/test_docs_binary_size.cmake
#   cmake -DHUAYAN_ROOT=<repo> -DHUAYAN_MAX_DOC_BINARY_KB=1 -P …   # 负向证明（阈值收紧）
# 退出码 0 = 通过；非 0 = 失败（fail-closed）。
#
# 口径（见 `docs/README.md` 事实源规则第 7 条）：
#   - `docs/` **允许**入库"对外正式稿"类二进制（如 `HY-OD-002` 的 PDF/DOCX）；
#   - 但必须同时满足：① **单文件** ≤ HUAYAN_MAX_DOC_BINARY_KB（默认 5120 KB = 5 MB）；
#     ② `docs/` 二进制**总量** ≤ HUAYAN_MAX_DOCS_BINARY_TOTAL_KB（默认 10240 KB = 10 MB）；
#   - 超限或**过程性**二进制必须走发布附件 / 制品库，不得入库。
#
# 说明：本门禁是**上限**门禁，不要求二进制必须存在（正式稿的存在性由 `docs/manifest.yaml`
# 与 lifecycle 元数据治理），因此"二进制数为 0"是**合法**通过状态（仅提示，不失败）。
cmake_minimum_required(VERSION 3.22)

if(NOT DEFINED HUAYAN_ROOT)
    message(FATAL_ERROR "需提供 -DHUAYAN_ROOT=<仓库根>")
endif()

set(_HUAYAN_DOCS "${HUAYAN_ROOT}/docs")
if(NOT IS_DIRECTORY "${_HUAYAN_DOCS}")
    message(FATAL_ERROR "[FAIL] 缺失（fail-closed）：${_HUAYAN_DOCS}")
endif()

if(NOT DEFINED HUAYAN_MAX_DOC_BINARY_KB)
    set(HUAYAN_MAX_DOC_BINARY_KB 5120)
endif()
if(NOT DEFINED HUAYAN_MAX_DOCS_BINARY_TOTAL_KB)
    set(HUAYAN_MAX_DOCS_BINARY_TOTAL_KB 10240)
endif()

# 二进制扩展名白名单（覆盖 common 文档/图像/压缩格式）
#
# ⚠️ 实测坑 2（同一原因族）：**`get_filename_component(<含中文的路径> EXT)` 解析错误** ——
# 对 `…文档_正式稿_V2.1.pdf` 返回 `1.pdf`（多字节文件名被截断），导致扩展名匹配全部落空。
# 因此这里**不使用** `get_filename_component`，改为对**整条路径**做正则匹配（`string()` 系按字节
# 处理，安全）。注意 `MATCHES` 区分大小写 ⇒ 先 `TOLOWER`（仅影响 ASCII 字节，安全）。
set(_HUAYAN_BIN_RE "\\.(pdf|docx|doc|xlsx|pptx|ppt|png|jpg|jpeg|gif|bmp|tif|tiff|zip|7z|rar)$")

# ⚠️ 实测坑（本载体踩到）：`file(GLOB_RECURSE "${docs}/*")` **不会递归进入非 ASCII 目录名**
# （例如 `docs/zh-CN/04-系统架构/…`）⇒ 会静默漏检 `HY-OD-002` 的 PDF/DOCX，使本门禁变成
# "永远通过"的假绿。因此这里改用**显式深度通配**（`*` 通配符可匹配非 ASCII 目录名，已实测），
# 并把两种口径的计数都打印出来以便发现回归。
file(GLOB_RECURSE _recursive_files "${_HUAYAN_DOCS}/*")
file(GLOB _depth_files
    "${_HUAYAN_DOCS}/*/*"
    "${_HUAYAN_DOCS}/*/*/*"
    "${_HUAYAN_DOCS}/*/*/*/*"
    "${_HUAYAN_DOCS}/*/*/*/*/*"
    "${_HUAYAN_DOCS}/*/*/*/*/*/*")
list(LENGTH _recursive_files _n_recursive)
set(_all_files ${_depth_files})
list(REMOVE_DUPLICATES _all_files)
list(LENGTH _all_files _n_depth)
if(_n_depth LESS _n_recursive)
    set(_all_files ${_recursive_files} ${_depth_files})
    list(REMOVE_DUPLICATES _all_files)
endif()

set(_violations "")
set(_bin_count 0)
set(_total_kb 0)

foreach(_f IN LISTS _all_files)
    if(IS_DIRECTORY "${_f}")
        continue()
    endif()
    string(TOLOWER "${_f}" _f_lower)
    if(NOT _f_lower MATCHES "${_HUAYAN_BIN_RE}")
        continue()
    endif()

    file(SIZE "${_f}" _bytes)
    math(EXPR _kb "${_bytes} / 1024")
    math(EXPR _total_kb "${_total_kb} + ${_kb}")
    math(EXPR _bin_count "${_bin_count} + 1")

    file(RELATIVE_PATH _rel "${HUAYAN_ROOT}" "${_f}")
    if(_kb GREATER HUAYAN_MAX_DOC_BINARY_KB)
        list(APPEND _violations
             "单文件超限：${_rel} = ${_kb} KB > 上限 ${HUAYAN_MAX_DOC_BINARY_KB} KB")
    endif()
endforeach()

list(LENGTH _all_files _n_all)

if(_total_kb GREATER HUAYAN_MAX_DOCS_BINARY_TOTAL_KB)
    list(APPEND _violations
         "总量超限：docs/ 二进制合计 ${_total_kb} KB > 上限 ${HUAYAN_MAX_DOCS_BINARY_TOTAL_KB} KB")
endif()

if(_violations)
    list(LENGTH _violations _nv)
    foreach(_v IN LISTS _violations)
        message(SEND_ERROR "[FAIL] docs 二进制入库上限：${_v}")
    endforeach()
    message(FATAL_ERROR
        "[FAIL] 检出 ${_nv} 项二进制入库超限（#2745 P1-6 / D77-b=A）——"
        "超限或过程性二进制请走发布附件/制品库，勿入库。")
endif()

message(NOTICE
    "[OK]   docs 二进制入库上限：件数=${_bin_count} 合计=${_total_kb} KB"
    "（单文件上限 ${HUAYAN_MAX_DOC_BINARY_KB} KB / 总量上限 ${HUAYAN_MAX_DOCS_BINARY_TOTAL_KB} KB）")
message(NOTICE
    "  扫描口径：GLOB_RECURSE=${_n_recursive} 件 · 显式深度通配=${_n_depth} 件 · 实际取用=${_n_all} 件"
    "（两者不一致时取并集，防非 ASCII 目录漏检）")
message(NOTICE "  [OK] test_docs_binary_size 通过")
