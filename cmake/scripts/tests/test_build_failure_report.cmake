# test_build_failure_report.cmake — 失败路径必须落盘 build/reports/latest.json
#
# 背景（#931 缺陷）：CMake Script Mode 下 message(FATAL_ERROR) 会立即终止脚本，动作末尾的
# report 阶段不会执行 ⇒ 失败的 dev/verify 运行没有任何机器事实。这与构建使用指南
# （HY-DEV-BUILD-001）"无法完成环境修复时，任务状态必须写为 blocked，并附
# build/reports/latest.json 与日志路径"相矛盾。
#
# 本测试固化修复语义：huayan_write_failure_report 必须写出 result=failure + failedStage +
# 运行上下文；成功路径（huayan_write_report 单参调用）保持 result=success 且不含失败字段。
cmake_minimum_required(VERSION 3.22)

if(NOT DEFINED HUAYAN_ROOT)
    message(FATAL_ERROR "需提供 -DHUAYAN_ROOT=<仓库根>")
endif()
get_filename_component(HUAYAN_ROOT "${HUAYAN_ROOT}" ABSOLUTE)

# 报告模块所需的最小上下文（只验证报告结构，不做真实构建）
set(HUAYAN_ACTION "dev")
set(HUAYAN_SCOPE "designer")
set(HUAYAN_CONFIG "Debug")
set(HUAYAN_PLATFORM "win-msvc")
set(HUAYAN_PRESET "win-msvc-debug-designer")
get_filename_component(_tmp "${HUAYAN_ROOT}/build/_failure_report_test" ABSOLUTE)
set(HUAYAN_BUILD_DIR "${_tmp}/build")
set(HUAYAN_INSTALL_DIR "${_tmp}/install")
set(HUAYAN_REPORT_DIR "${_tmp}/reports")

include("${HUAYAN_ROOT}/cmake/scripts/HuayanReport.cmake")

# ── 1. 失败路径：必须先落盘，且带 failedStage ────────────────────────────────
huayan_write_failure_report("unit" "synthetic failure for guard test")
set(_report "${HUAYAN_REPORT_DIR}/latest.json")
if(NOT EXISTS "${_report}")
    message(FATAL_ERROR "失败路径未落盘 ${_report}（#931 回归：FATAL_ERROR 前必须先写报告）")
endif()
file(READ "${_report}" _json)
string(JSON _result GET "${_json}" result)
string(JSON _stage ERROR_VARIABLE _e1 GET "${_json}" failedStage)
string(JSON _msg ERROR_VARIABLE _e2 GET "${_json}" failureMessage)
string(JSON _cmd GET "${_json}" command)
if(NOT _result STREQUAL "failure")
    message(FATAL_ERROR "失败报告 result 应为 failure，实际 '${_result}'")
endif()
if(_e1 OR NOT _stage STREQUAL "unit")
    message(FATAL_ERROR "失败报告 failedStage 应为 unit，实际 '${_stage}'")
endif()
if(_e2 OR _msg STREQUAL "")
    message(FATAL_ERROR "失败报告缺少 failureMessage")
endif()
if(NOT _cmd STREQUAL "dev")
    message(FATAL_ERROR "失败报告缺少运行上下文 command，实际 '${_cmd}'")
endif()
message(NOTICE "[OK]   失败路径已落盘 latest.json（result=failure, failedStage=unit）")

# ── 2. 成功路径：缺省语义不变（无 failedStage/failureMessage）────────────────
huayan_write_report("${_report}")
file(READ "${_report}" _json2)
string(JSON _result2 GET "${_json2}" result)
if(NOT _result2 STREQUAL "success")
    message(FATAL_ERROR "成功路径 result 应为 success，实际 '${_result2}'")
endif()
string(JSON _unused ERROR_VARIABLE _e3 GET "${_json2}" failedStage)
if(NOT _e3)
    message(FATAL_ERROR "成功报告不应包含 failedStage 字段")
endif()
message(NOTICE "[OK]   成功路径 result=success 且不含失败字段")

file(REMOVE_RECURSE "${_tmp}")
message(NOTICE "  [OK] test_build_failure_report 通过")
