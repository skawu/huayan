# test_engineering_canonical_contract.cmake — 工程域唯一 canonical 契约门禁（#2714 / TD-03 WBS-02）
#
# 用法： cmake -DHUAYAN_ROOT=<repo> -P cmake/scripts/tests/test_engineering_canonical_contract.cmake
# 退出码 0 = 通过；非 0 = 失败（fail-closed）。
#
# 事实依据（#2714）：`huayan::domain::engineering` 曾有两套互不兼容的同名定义族——
# 专用 canonical 头（ProjectDocument.h / ProjectModel.h / ModelValidationResult.h /
# ProjectMetadata.h / ProjectRevision.h / ProjectSnapshot.h …）与遗留单体
# `EngineeringModels.h` + 11 个两行别名头（均 `#include EngineeringModels.h`）。
# 两族语义不同（如 `ProjectStatus` 遗留族缺 `Frozen`；`isValidationPassed` 遗留族要求
# `valid && blockers.empty()`，canonical 只要求 `blockers.empty()`）。
#
# 本门禁固化收敛结果：遗留族已退役，且每个 canonical 名在整个工程域目录内**只有一处**定义。
cmake_minimum_required(VERSION 3.22)

if(NOT DEFINED HUAYAN_ROOT)
    message(FATAL_ERROR "需提供 -DHUAYAN_ROOT=<仓库根>")
endif()
get_filename_component(HUAYAN_ROOT "${HUAYAN_ROOT}" ABSOLUTE)

set(_dir "${HUAYAN_ROOT}/src/domain/include/huayan/domain/engineering")
if(NOT IS_DIRECTORY "${_dir}")
    message(FATAL_ERROR "[FAIL] 未找到工程域头文件目录：${_dir}")
endif()

# 1. 已退役的遗留族不得重新出现。
set(_retired
    EngineeringModels.h
    AdapterMapping.h
    AssetReferenceItem.h
    DeploymentProfileRef.h
    ModelAction.h
    ModelAlarm.h
    ModelObject.h
    ModelPage.h
    ModelRule.h
    ModelTagBinding.h
    ModelTrendConfig.h
    ProjectStatus.h)
foreach(_f IN LISTS _retired)
    if(EXISTS "${_dir}/${_f}")
        message(FATAL_ERROR
            "[FAIL] 已退役的遗留重复头重新出现：src/domain/include/huayan/domain/engineering/${_f}")
    endif()
endforeach()

file(GLOB _headers "${_dir}/*.h")

# 2. 工程域内的头不得再包含任何已退役头。
foreach(_h IN LISTS _headers)
    file(READ "${_h}" _text)
    foreach(_f IN LISTS _retired)
        string(FIND "${_text}" "domain/engineering/${_f}" _hit)
        if(NOT _hit EQUAL -1)
            get_filename_component(_hn "${_h}" NAME)
            message(FATAL_ERROR "[FAIL] ${_hn} 仍包含已退役头 ${_f}")
        endif()
    endforeach()
endforeach()

# 3. 每个 canonical 名必须**恰好一处**定义，且位于预期的 canonical 文件。
#    每行形如：<Name>=<expected-file>
set(_canonical_pairs
    ValidationSeverity=ModelValidationResult.h
    ValidationItem=ModelValidationResult.h
    ModelValidationResult=ModelValidationResult.h
    ModelObject=ProjectModel.h
    ModelTagBinding=ProjectModel.h
    ModelPage=ProjectModel.h
    ModelAction=ProjectModel.h
    ModelRule=ProjectModel.h
    ModelAlarm=ProjectModel.h
    ModelTrendConfig=ProjectModel.h
    AdapterMapping=ProjectModel.h
    ProjectModel=ProjectModel.h
    AssetReferenceItem=ProjectDocument.h
    DeploymentProfileRef=ProjectDocument.h
    ProjectDocument=ProjectDocument.h
    ProjectStatus=ProjectMetadata.h
    ProjectMetadata=ProjectMetadata.h
    ProjectRevision=ProjectRevision.h
    ProjectSnapshot=ProjectSnapshot.h
    ReferenceSpec=ReferenceSpec.h)

foreach(_pair IN LISTS _canonical_pairs)
    string(REGEX REPLACE "=.*$" "" _name "${_pair}")
    string(REGEX REPLACE "^[^=]*=" "" _expected "${_pair}")

    if(NOT EXISTS "${_dir}/${_expected}")
        message(FATAL_ERROR "[FAIL] canonical 文件缺失：${_expected}")
    endif()

    set(_sites "")
    foreach(_h IN LISTS _headers)
        file(READ "${_h}" _text)
        string(REGEX MATCHALL
               "(^|\n)[ \t]*(class|struct|enum[ \t]+class)[ \t]+${_name}[ \t\r\n{:]"
               _matches "${_text}")
        if(_matches)
            get_filename_component(_hn "${_h}" NAME)
            list(APPEND _sites "${_hn}")
        endif()
    endforeach()

    list(LENGTH _sites _count)
    if(NOT _count EQUAL 1)
        message(FATAL_ERROR
            "[FAIL] canonical 名 '${_name}' 在工程域内有 ${_count} 处定义：${_sites}"
            "（必须恰好 1 处）")
    endif()
    list(GET _sites 0 _actual)
    if(NOT _actual STREQUAL _expected)
        message(FATAL_ERROR
            "[FAIL] canonical 名 '${_name}' 的定义位置为 ${_actual}，期望 ${_expected}")
    endif()
endforeach()

message(NOTICE "[OK]   工程域 canonical 类型唯一性与遗留族退役门禁通过")
message(NOTICE "  [OK] test_engineering_canonical_contract 通过")
