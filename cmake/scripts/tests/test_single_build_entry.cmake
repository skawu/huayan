# test_single_build_entry.cmake — 唯一跨平台 build.cmd 入口回归门禁
#
# 用法： cmake -DHUAYAN_ROOT=<repo> -P cmake/scripts/tests/test_single_build_entry.cmake
# 退出码 0 = 通过；非 0 = 失败。
#
# #2190 固化 #948/#949/#1194 已批准基线：
#   - 根 build.cmd 是唯一公开构建入口；
#   - 同一文件同时服务 Windows Batch 与 POSIX Shell；
#   - Git mode=100755，首行 LF shebang；
#   - 根 build.sh 不得重新出现；
#   - current 构建文档、workflow 与任务模板不得重新把 build.sh 当作现行入口。
cmake_minimum_required(VERSION 3.22)

if(NOT DEFINED HUAYAN_ROOT)
    message(FATAL_ERROR "需提供 -DHUAYAN_ROOT=<仓库根>")
endif()

get_filename_component(HUAYAN_ROOT "${HUAYAN_ROOT}" ABSOLUTE)
set(_entry "${HUAYAN_ROOT}/build.cmd")
set(_legacy_entry "${HUAYAN_ROOT}/build.sh")
set(_attributes "${HUAYAN_ROOT}/.gitattributes")

if(NOT EXISTS "${_entry}")
    message(FATAL_ERROR "[FAIL] 根 build.cmd 不存在：${_entry}")
endif()

if(EXISTS "${_legacy_entry}")
    message(FATAL_ERROR "[FAIL] 根 build.sh 被重新引入；公开构建入口必须唯一为 build.cmd")
endif()

# 行尾契约（#2254）：`.gitattributes` 声明 `build.cmd text eol=native`，因此
#   - POSIX checkout = LF（shebang 可直接执行）；
#   - Windows checkout = CRLF（cmd.exe 需要 CRLF 才能解析批处理分支）。
# 本门禁据此校验**契约本身**，而不是写死某一种行尾：
#   1. 工作树首行必须是 `#!/bin/sh` + 当前平台原生行尾（LF 或 CRLF）；
#   2. 除 CRLF 的 CR 外，不得出现游离 CR（混合行尾仍须失败）；
#   3. 第二行 polyglot 头的内容必须逐字节在位（`>NUL ` 紧贴 `>/dev/null`，
#      且不得退化为真实重定向）——内容校验与行尾无关，故对两种 checkout 同样成立。
file(READ "${_entry}" _entry_hex HEX)
string(TOLOWER "${_entry_hex}" _entry_hex)

set(_shebang_content_hex "23212f62696e2f7368")  # '#!/bin/sh'（9 字节）
string(LENGTH "${_shebang_content_hex}" _shebang_content_len)
string(SUBSTRING "${_entry_hex}" 0 ${_shebang_content_len} _actual_shebang_content)
if(NOT _actual_shebang_content STREQUAL _shebang_content_hex)
    message(FATAL_ERROR
        "[FAIL] build.cmd 首行必须以 #!/bin/sh 开头；实际前缀 HEX=${_actual_shebang_content}")
endif()

string(SUBSTRING "${_entry_hex}" ${_shebang_content_len} 2 _shebang_eol_hex)
if(_shebang_eol_hex STREQUAL "0a")
    set(_native_eol "LF")
elseif(_shebang_eol_hex STREQUAL "0d")
    string(SUBSTRING "${_entry_hex}" ${_shebang_content_len} 4 _shebang_eol2_hex)
    if(_shebang_eol2_hex STREQUAL "0d0a")
        set(_native_eol "CRLF")
    else()
        message(FATAL_ERROR
            "[FAIL] build.cmd 首行行尾不是 LF/CRLF；实际 HEX=${_shebang_eol2_hex}")
    endif()
else()
    message(FATAL_ERROR
        "[FAIL] build.cmd 首行缺少行尾（应为当前平台原生行尾）；实际 HEX=${_shebang_eol_hex}")
endif()

# 游离 CR 检查：每个 0d 必须紧跟 0a（即只允许 LF 或成对 CRLF，不允许孤立 CR / 混合行尾）。
set(_cr_rest "${_entry_hex}")
set(_cr_offset 0)
while(TRUE)
    string(FIND "${_cr_rest}" "0d" _cr_rel)
    if(_cr_rel EQUAL -1)
        break()
    endif()
    math(EXPR _cr_abs "${_cr_offset} + ${_cr_rel}")
    math(EXPR _cr_after "${_cr_abs} + 2")
    string(SUBSTRING "${_entry_hex}" ${_cr_after} 2 _cr_next)
    if(NOT _cr_next STREQUAL "0a")
        message(FATAL_ERROR
            "[FAIL] build.cmd 存在游离/混合 CR（字节偏移 ${_cr_abs}，后随 ${_cr_next}）；"
            "只允许 LF 或成对 CRLF")
    endif()
    math(EXPR _cr_offset "${_cr_abs} + 2")
    string(SUBSTRING "${_entry_hex}" ${_cr_offset} -1 _cr_rest)
endwhile()

# 第二行 polyglot 头内容（不含行尾）必须逐字节在位。
set(_expected_line2_hex
    "6563686f205c22203c3c275f5f48554159414e5f504f4c59474c4f545f5f27203e2f6465762f6e756c6c20223e4e554c2022")
string(FIND "${_entry_hex}" "${_expected_line2_hex}" _line2_index)
if(_line2_index EQUAL -1)
    message(FATAL_ERROR
        "[FAIL] build.cmd 缺少精确的 polyglot 第二行内容（>NUL 必须紧贴 >/dev/null 且不得转义引号）")
endif()

if(NOT EXISTS "${_attributes}")
    message(FATAL_ERROR "[FAIL] 缺少 .gitattributes，无法稳定保证 build.cmd 行尾契约")
endif()
file(READ "${_attributes}" _attributes_text)
string(FIND "${_attributes_text}" "build.cmd text eol=native" _eol_rule_index)
if(_eol_rule_index EQUAL -1)
    message(FATAL_ERROR
        "[FAIL] .gitattributes 缺少 build.cmd 行尾契约：build.cmd text eol=native")
endif()

find_program(_git git)
if(NOT _git)
    message(FATAL_ERROR "[FAIL] 未找到 git，无法验证 build.cmd Git mode")
endif()

execute_process(
    COMMAND "${_git}" ls-files -s -- build.cmd
    WORKING_DIRECTORY "${HUAYAN_ROOT}"
    OUTPUT_VARIABLE _entry_index
    ERROR_VARIABLE _entry_index_err
    RESULT_VARIABLE _entry_index_rc
    OUTPUT_STRIP_TRAILING_WHITESPACE
)
if(NOT _entry_index_rc EQUAL 0)
    message(FATAL_ERROR "[FAIL] git ls-files -s build.cmd 失败：${_entry_index_err}")
endif()
if(NOT _entry_index MATCHES "^100755 ")
    message(FATAL_ERROR
        "[FAIL] build.cmd Git mode 必须为 100755；实际索引记录：${_entry_index}")
endif()

execute_process(
    COMMAND "${_git}" ls-files -- build.sh
    WORKING_DIRECTORY "${HUAYAN_ROOT}"
    OUTPUT_VARIABLE _legacy_index
    ERROR_VARIABLE _legacy_index_err
    RESULT_VARIABLE _legacy_index_rc
    OUTPUT_STRIP_TRAILING_WHITESPACE
)
if(NOT _legacy_index_rc EQUAL 0)
    message(FATAL_ERROR "[FAIL] git ls-files build.sh 失败：${_legacy_index_err}")
endif()
if(NOT _legacy_index STREQUAL "")
    message(FATAL_ERROR "[FAIL] 根 build.sh 仍被 Git 跟踪：${_legacy_index}")
endif()

# Linux/macOS 必须验证“直接执行”而不只是 `sh build.cmd`，同时覆盖 executable bit、
# shebang、polyglot shell 分支和 help 基础语义。Windows Batch 分支需要真实 Windows
# 环境单独验证；本脚本在 UNIX 上不推断 Windows PASS。
if(UNIX)
    execute_process(
        COMMAND "${_entry}" help
        WORKING_DIRECTORY "${HUAYAN_ROOT}"
        OUTPUT_VARIABLE _help_out
        ERROR_VARIABLE _help_err
        RESULT_VARIABLE _help_rc
    )
    if(NOT _help_rc EQUAL 0)
        message(FATAL_ERROR
            "[FAIL] POSIX 直接执行 ./build.cmd help 失败（rc=${_help_rc}）：\n${_help_err}")
    endif()
    string(FIND "${_help_out}" "Huayan 统一构建入口" _help_marker)
    if(_help_marker EQUAL -1)
        message(FATAL_ERROR "[FAIL] ./build.cmd help 未输出预期入口标识")
    endif()
endif()

# #2190 搜索分类中的 current-to-fix 表面。历史迁移记录、ADR、治理资产与负向测试 fixture
# 可以保留 build.sh 的可追溯历史，因此这里不做“出现 build.sh 字样即失败”的粗暴检查；
# 只拦截当前公开构建文档、workflow 与任务模板把它重新变成现行入口/命令。
set(_current_entry_surfaces
    "README.md"
    "cmake/scripts/HuayanBuild.cmake"
    "docs/zh-CN/05-软件设计/构建系统设计.md"
    "docs/zh-CN/07-开发指南/统一构建使用指南.md"
    "docs/zh-CN/07-开发指南/开发者快速开始.md"
    "docs/zh-CN/11-版本发布/发布构建与制品验证规范.md"
    ".github/workflows/ci.yml"
    ".github/workflows/nightly.yml"
    ".github/workflows/release.yml"
    ".github/ISSUE_TEMPLATE/dev_task.yml"
    ".github/PULL_REQUEST_TEMPLATE.md"
)

set(_forbidden_current_entry_patterns
    "./build.sh"
    "build.cmd / build.sh"
    "build.cmd/build.sh"
    "build.sh doctor"
    "build.sh dev"
    "build.sh verify"
    "build.sh release"
    "build.sh clean"
    "build.sh help"
)

foreach(_rel IN LISTS _current_entry_surfaces)
    set(_path "${HUAYAN_ROOT}/${_rel}")
    if(NOT EXISTS "${_path}")
        message(FATAL_ERROR "[FAIL] current 构建入口表面不存在：${_rel}")
    endif()
    file(READ "${_path}" _text)

    # 变更记录（changelog）行允许保留历史入口名以保持可追溯——这正是本脚本
    # 头部声明的例外；只有**非历史**的现行内容才不得把 build.sh 重新写成现行入口。
    # 若不排除，`| 1.2 | 2026-07-31 | ... 对齐新入口（build.cmd/build.sh）...` 这类
    # 历史行会被平铺扫描误判为现行入口回归。
    string(REPLACE "\n" ";" _text_lines "${_text}")
    set(_scan_text "")
    foreach(_line IN LISTS _text_lines)
        if(_line MATCHES "20[0-9][0-9]-[0-9][0-9]-[0-9][0-9]")
            continue()
        endif()
        string(APPEND _scan_text "${_line}\n")
    endforeach()

    foreach(_pattern IN LISTS _forbidden_current_entry_patterns)
        string(FIND "${_scan_text}" "${_pattern}" _legacy_ref)
        if(NOT _legacy_ref EQUAL -1)
            message(FATAL_ERROR
                "[FAIL] current 构建入口表面出现旧入口调用模式 '${_pattern}'：${_rel}")
        endif()
    endforeach()
endforeach()

message(NOTICE "[OK] 唯一跨平台 build.cmd 入口回归门禁通过")
message(NOTICE "  [OK] test_single_build_entry 通过")
