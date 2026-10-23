# HuayanValidateProjects.cmake — 工程数据 / 契约门禁（CTest label: validate）
#
# 构建体系原生包装：定位 Python3 后运行 tools/validation/validate_v1_0_0.py。
#
# 设计要点（与 D11 一致）：
#   - canonical project-document.schema.json 是严格 JSON-Schema（draft-04，
#     additionalProperties:false），严格校验必须借助 jsonschema（Python）。
#   - 本门禁刻意使用 label `validate`，**不参与** build.cmd verify 的
#     unit/contract/integration/boundary 阶段，从而保持 CMake 原生 verify 链
#     不依赖 Python；仅由 CI / `ctest -L validate` 显式执行——与 D11 既定的
#     Python 校验脚本（如 tools/ai-governance/check_doc_links.py）同属「校验侧 Python」例外登记。
#   - 该例外已在 cmake/scripts/HuayanGateInventory.cmake 的 _GI_ALLOW 中登记披露。

cmake_minimum_required(VERSION 3.22)

if(NOT DEFINED HUAYAN_ROOT OR HUAYAN_ROOT STREQUAL "")
    message(FATAL_ERROR "需提供 -DHUAYAN_ROOT=<仓库根>")
endif()
file(TO_CMAKE_PATH "${HUAYAN_ROOT}" _vp_root)

find_program(_vp_python NAMES python3 python NO_CACHE)
if(NOT _vp_python)
    message(FATAL_ERROR
        "[FAIL] 未找到 Python3，无法运行工程数据 / 契约门禁（需 jsonschema）。\n"
        "       请在 CI / 本地环境安装 python3 与 pip install jsonschema。")
endif()

set(_vp_script "${_vp_root}/tools/validation/validate_v1_0_0.py")
if(NOT EXISTS "${_vp_script}")
    message(FATAL_ERROR "[FAIL] 门禁脚本缺失：${_vp_script}")
endif()

message(NOTICE "==== 工程数据 / 契约门禁（validate）====")
execute_process(
    COMMAND "${_vp_python}" "${_vp_script}"
    WORKING_DIRECTORY "${_vp_root}"
    RESULT_VARIABLE _vp_rc)

if(NOT _vp_rc EQUAL 0)
    message(FATAL_ERROR
        "[FAIL] 工程数据 / 契约门禁未通过（退出码 ${_vp_rc}）。\n"
        "       详见上方 PASS/FAIL 明细；canonical 例必须严格通过 "
        "schemas/project-document.schema.json。")
endif()
message(NOTICE "[ OK ] 工程数据 / 契约门禁通过。")
