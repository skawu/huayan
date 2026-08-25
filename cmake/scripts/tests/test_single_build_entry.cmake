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

# 以 HEX 读取，避免文本模式隐藏 EOL。跨平台契约（EP-04 #2248 已批准
# .gitattributes: build.cmd text eol=native）要求：cmd.exe 得到 CRLF、
# POSIX checkout 得到 LF，二者都是合法的“首逻辑行 #!/bin/sh”。因此这里
# 先做内容归一（剥除所有 CR），再校验逻辑行，避免把宿主 native EOL 误判为入口违规。
file(READ "${_entry}" _entry_hex HEX)
string(TOLOWER "${_entry_hex}" _entry_hex)
string(REPLACE "0d" "" _entry_hex_nocr "${_entry_hex}")
set(_expected_shebang_hex "23212f62696e2f73680a")
string(LENGTH "${_expected_shebang_hex}" _shebang_hex_len)
string(SUBSTRING "${_entry_hex_nocr}" 0 ${_shebang_hex_len} _actual_shebang_hex)
if(NOT _actual_shebang_hex STREQUAL _expected_shebang_hex)
    message(FATAL_ERROR
        "[FAIL] build.cmd 首逻辑行必须精确为 LF 结尾的 #!/bin/sh（剥离 CR 后）；"
        "实际前缀 HEX=${_actual_shebang_hex}")
endif()

# #2190 PRE-REVIEW BLOCKER 固化：第二行 polyglot echo 必须以精确 LF 字节存在，
# 且 ">NUL " 必须紧贴 >/dev/null、不得再带反斜杠转义引号，否则 POSIX 下会把
# ">NUL" 解析为真实重定向从而创建/截断名为 NUL 的文件。这里在入口执行前以
# 静态 HEX 校验前两行逻辑结构（剥离 CR 以兼容 Windows native CRLF），阻断回归。
set(_expected_first2_hex
    "23212f62696e2f73680a6563686f205c22203c3c275f5f48554159414e5f504f4c59474c4f545f5f27203e2f6465762f6e756c6c20223e4e554c20220a")
string(LENGTH "${_expected_first2_hex}" _first2_hex_len)
string(SUBSTRING "${_entry_hex_nocr}" 0 ${_first2_hex_len} _actual_first2_hex)
if(NOT _actual_first2_hex STREQUAL _expected_first2_hex)
    message(FATAL_ERROR
        "[FAIL] build.cmd 前两行逻辑结构必须为 LF polyglot 头（剥离 CR 后）；"
        "实际前缀 HEX=${_actual_first2_hex}")
endif()
# 跨平台契约（EP-04）允许 Windows native CRLF（0d0a 行尾）。这里只拦截真正的
# 缺陷：BOM（efbbbf）与裸 CR（0d 后不是 0a，即非 CRLF 的孤立回车），不拦截正常
# 行尾 CRLF，也不拦截 POSIX LF。
string(FIND "${_entry_hex}" "efbbbf" _bom_index)
if(NOT _bom_index EQUAL -1)
    message(FATAL_ERROR "[FAIL] build.cmd 含 BOM；shebang 前不得有字节序标记")
endif()
# 扫描裸 CR：先剔除所有合法 CRLF 行尾（0d0a），若剩余字节仍含 0d，即为裸 CR
# （非 CRLF 的孤立回车）。cmake 无原生 while，用 string(REPLACE) 一次剥离 CRLF。
string(REPLACE "0d0a" "" _entry_hex_no_crlf "${_entry_hex}")
string(FIND "${_entry_hex_no_crlf}" "0d" _bare_cr_index)
if(NOT _bare_cr_index EQUAL -1)
    message(FATAL_ERROR "[FAIL] build.cmd 含裸 CR（非 CRLF 的孤立回车）；仅允许 0d0a 行尾")
endif()

if(NOT EXISTS "${_attributes}")
    message(FATAL_ERROR "[FAIL] 缺少 .gitattributes，无法稳定保证 build.cmd 换行策略")
endif()
file(READ "${_attributes}" _attributes_text)
# EP-04 (#2248) 已批准 build.cmd text eol=native：cmd.exe 得 CRLF、POSIX 得 LF。
# 这里同时兼容历史 eol=lf 配置；拒绝缺少单文件规则或误配 eol=crlf 等回退。
string(FIND "${_attributes_text}" "build.cmd text eol=native" _eol_native_index)
string(FIND "${_attributes_text}" "build.cmd text eol=lf" _eol_lf_index)
if(_eol_native_index EQUAL -1 AND _eol_lf_index EQUAL -1)
    message(FATAL_ERROR
        "[FAIL] .gitattributes 缺少单文件规则：build.cmd text eol=native（或兼容 eol=lf）")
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
    foreach(_pattern IN LISTS _forbidden_current_entry_patterns)
        string(FIND "${_text}" "${_pattern}" _legacy_ref)
        if(NOT _legacy_ref EQUAL -1)
            message(FATAL_ERROR
                "[FAIL] current 构建入口表面出现旧入口调用模式 '${_pattern}'：${_rel}")
        endif()
    endforeach()
endforeach()

message(NOTICE "[OK] 唯一跨平台 build.cmd 入口回归门禁通过")
message(NOTICE "  [OK] test_single_build_entry 通过")
