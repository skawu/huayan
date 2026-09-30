# test_doc_links.cmake — 文档本地链接门禁（strict；#2745 D83-a 防回流）
#
# 复用 maintained 工具 `tools/project-gates/check_doc_links.py --strict`：
# 只要存在 broken local link 即返回非零（advisory 模式不再被默认使用）。
cmake_minimum_required(VERSION 3.22)
if(NOT DEFINED HUAYAN_ROOT)
    message(FATAL_ERROR "需提供 -DHUAYAN_ROOT=<仓库根>")
endif()
find_program(HUAYAN_PYTHON NAMES python python3)
if(NOT HUAYAN_PYTHON)
    message(FATAL_ERROR "[FAIL] 未找到 python（fail-closed）")
endif()
execute_process(
    COMMAND "${HUAYAN_PYTHON}" "${HUAYAN_ROOT}/tools/project-gates/check_doc_links.py" --strict
    WORKING_DIRECTORY "${HUAYAN_ROOT}"
    RESULT_VARIABLE _rc
    OUTPUT_VARIABLE _out
    ERROR_VARIABLE _err)
message(NOTICE "${_out}${_err}")
if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "[FAIL] 文档本地链接存在问题（strict mode；#2745 D83-a）")
endif()
message(NOTICE "  [OK] test_doc_links 通过（strict）")
