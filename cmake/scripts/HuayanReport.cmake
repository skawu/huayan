# HuayanReport.cmake — 构建报告 / SBOM / 许可证 / 校验和（CMake Script Mode）
#
# 替代旧 Python 编排器的：
#   report.py（BuildReport / write_report / write_install_report / write_release_report）
#   orchestrator._generate_sbom
#   orchestrator._stage_license
#   orchestrator._stage_checksum
#
# 报告的 JSON 结构与旧 report.py 等价（键名、类型、语义一一对应），但落盘
# 布局做了一处有意的调整：旧体系把可发布制品散在 build/packages/，又把 sbom
# 与 checksums 混进 build/reports/，导致「哪些文件是要发出去的」没有单一位置。
# 新布局按用途二分——build/artifacts/ 是可发布制品，tmp/reports/ 是过程报告：
#
#   tmp/reports/latest.json           （旧：build/reports/ 同路径）
#   tmp/reports/install-report.json   （旧：build/reports/ 同路径）
#   tmp/reports/release-report.json   （旧：build/reports/ 同路径）
#   build/artifacts/<包文件>            （旧：build/packages/*）
#   build/artifacts/sbom.json           （旧：build/reports/sbom.json）
#   build/artifacts/SHA256SUMS.txt      （旧：build/reports/checksums.sha256）
#   build/artifacts/licenses/           （旧：无，许可证未归档）
#
# 消费方（release workflow 的 upload-artifact、发布规范文档）已同步到新路径。

include_guard(GLOBAL)

set(HUAYAN_REPORT_SCHEMA_VERSION "1.0")

# ── JSON 字符串转义 ─────────────────────────────────────────────────────────
function(huayan_json_escape _in _out)
    set(_s "${_in}")
    string(REPLACE "\\" "\\\\" _s "${_s}")
    string(REPLACE "\"" "\\\"" _s "${_s}")
    string(REPLACE "\n" "\\n" _s "${_s}")
    string(REPLACE "\r" "" _s "${_s}")
    string(REPLACE "\t" "\\t" _s "${_s}")
    set(${_out} "${_s}" PARENT_SCOPE)
endfunction()

# 把 CMake list 转成 JSON 字符串数组
function(huayan_json_string_array _list _out)
    set(_items "")
    set(_first TRUE)
    foreach(_v IN LISTS _list)
        huayan_json_escape("${_v}" _e)
        if(_first)
            set(_items "\"${_e}\"")
            set(_first FALSE)
        else()
            string(APPEND _items ", \"${_e}\"")
        endif()
    endforeach()
    set(${_out} "[${_items}]" PARENT_SCOPE)
endfunction()

function(huayan_now_iso _out)
    string(TIMESTAMP _ts "%Y-%m-%dT%H:%M:%SZ" UTC)
    set(${_out} "${_ts}" PARENT_SCOPE)
endfunction()

# ── 仓库信息（替代 report.gather_repository_info）───────────────────────────
function(huayan_gather_repository _root _o_commit _o_branch _o_dirty)
    set(${_o_commit} "" PARENT_SCOPE)
    set(${_o_branch} "" PARENT_SCOPE)
    set(${_o_dirty} "false" PARENT_SCOPE)

    find_program(_git NAMES git NO_CACHE)
    if(NOT _git)
        return()
    endif()

    execute_process(COMMAND "${_git}" rev-parse HEAD
                    WORKING_DIRECTORY "${_root}" OUTPUT_VARIABLE _c
                    RESULT_VARIABLE _rc OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
    if(_rc EQUAL 0)
        set(${_o_commit} "${_c}" PARENT_SCOPE)
    endif()

    execute_process(COMMAND "${_git}" rev-parse --abbrev-ref HEAD
                    WORKING_DIRECTORY "${_root}" OUTPUT_VARIABLE _b
                    RESULT_VARIABLE _rc2 OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
    if(_rc2 EQUAL 0)
        set(${_o_branch} "${_b}" PARENT_SCOPE)
    endif()

    execute_process(COMMAND "${_git}" status --porcelain
                    WORKING_DIRECTORY "${_root}" OUTPUT_VARIABLE _s
                    RESULT_VARIABLE _rc3 OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
    if(_rc3 EQUAL 0 AND NOT _s STREQUAL "")
        set(${_o_dirty} "true" PARENT_SCOPE)
    endif()
endfunction()

# ── 主报告（替代 report.write_report → tmp/reports/latest.json）─────────────
function(huayan_write_report _out_path)
    get_filename_component(_dir "${_out_path}" DIRECTORY)
    file(MAKE_DIRECTORY "${_dir}")

    # 可选参数 ARGV1/ARGV2/ARGV3：result / failedStage / failureMessage。
    # 缺省即成功路径（保持既有调用语义：huayan_write_report(<path>)）。
    # 失败路径同样必须落盘——构建使用指南要求不可修复的环境/任务必须能附上
    # tmp/reports/latest.json；CMake Script Mode 下 FATAL_ERROR 会立即终止脚本，
    # 因此阶段失败时必须先写报告再失败（见 huayan_stage_fail）。
    set(_result "${ARGV1}")
    if(_result STREQUAL "")
        set(_result "success")
    endif()
    set(_failure_json "")
    if(NOT _result STREQUAL "success")
        huayan_json_escape("${ARGV2}" _failed_stage_e)
        huayan_json_escape("${ARGV3}" _failed_message_e)
        set(_failure_json
",\n  \"failedStage\": \"${_failed_stage_e}\",\n  \"failureMessage\": \"${_failed_message_e}\"")
    endif()

    huayan_now_iso(_ts)
    huayan_gather_repository("${HUAYAN_ROOT}" _commit _branch _dirty)

    cmake_host_system_information(RESULT _host_os QUERY OS_NAME)
    cmake_host_system_information(RESULT _host_ver QUERY OS_RELEASE)
    cmake_host_system_information(RESULT _host_arch QUERY OS_PLATFORM)

    get_property(_stages GLOBAL PROPERTY HUAYAN_COMPLETED_STAGES)
    huayan_json_string_array("${_stages}" _stages_json)

    huayan_json_escape("${HUAYAN_TARGET}" _target_e)
    huayan_json_escape("${HUAYAN_ROOT}" _root_e)
    huayan_json_escape("${HUAYAN_BUILD_DIR}" _bdir_e)
    huayan_json_escape("${HUAYAN_INSTALL_DIR}" _idir_e)
    huayan_json_escape("${_commit}" _commit_e)
    huayan_json_escape("${_branch}" _branch_e)
    huayan_json_escape("${_host_os}" _os_e)
    huayan_json_escape("${_host_ver}" _ver_e)
    huayan_json_escape("${_host_arch}" _arch_e)

    string(TOLOWER "${_os_e}" _os_lower)

    file(WRITE "${_out_path}"
"{
  \"schemaVersion\": \"${HUAYAN_REPORT_SCHEMA_VERSION}\",
  \"command\": \"${HUAYAN_ACTION}\",
  \"scope\": \"${HUAYAN_SCOPE}\",
  \"buildTarget\": \"${_target_e}\",
  \"buildType\": \"${HUAYAN_CONFIG}\",
  \"platform\": \"${HUAYAN_PLATFORM}\",
  \"preset\": \"${HUAYAN_PRESET}\",
  \"timestamp\": \"${_ts}\",
  \"repository\": {
    \"root\": \"${_root_e}\",
    \"commit\": \"${_commit_e}\",
    \"branch\": \"${_branch_e}\",
    \"dirty\": ${_dirty}
  },
  \"host\": {
    \"os\": \"${_os_lower}\",
    \"version\": \"${_ver_e}\",
    \"architecture\": \"${_arch_e}\",
    \"cmakeVersion\": \"${CMAKE_VERSION}\"
  },
  \"buildDir\": \"${_bdir_e}\",
  \"installDir\": \"${_idir_e}\",
  \"stages\": ${_stages_json},
  \"result\": \"${_result}\"${_failure_json}
}
")
    message(NOTICE "  报告已写入： ${_out_path}")
endfunction()

# 失败路径报告（写同一路径 tmp/reports/latest.json）。
#
# CMake Script Mode 下 message(FATAL_ERROR) 会立即终止脚本，末尾的 report 阶段永远不会
# 执行；若不在这里落盘，失败运行就没有任何机器事实，违反构建使用指南"无法修复环境/任务
# 时必须能附 tmp/reports/latest.json"的要求。阶段失败统一由 huayan_stage_fail 调用本函数。
function(huayan_write_failure_report _stage _message)
    huayan_write_report("${HUAYAN_REPORT_DIR}/latest.json" "failure" "${_stage}" "${_message}")
endfunction()

# ── 安装报告（替代 report.write_install_report）─────────────────────────────
function(huayan_write_install_report _install _out_path)
    get_filename_component(_dir "${_out_path}" DIRECTORY)
    file(MAKE_DIRECTORY "${_dir}")

    huayan_now_iso(_ts)
    huayan_collect_installed_executables("${_install}" _exes)
    huayan_json_string_array("${_exes}" _exes_json)

    file(GLOB_RECURSE _all LIST_DIRECTORIES false "${_install}/*")
    list(LENGTH _all _count)

    huayan_scan_dev_paths("${_install}" _leaks)
    huayan_json_string_array("${_leaks}" _leaks_json)
    list(LENGTH _leaks _nl)

    set(_ok "true")
    if(_nl GREATER 0)
        set(_ok "false")
    endif()

    huayan_json_escape("${_install}" _install_e)

    file(WRITE "${_out_path}"
"{
  \"schemaVersion\": \"${HUAYAN_REPORT_SCHEMA_VERSION}\",
  \"command\": \"install\",
  \"ok\": ${_ok},
  \"installDir\": \"${_install_e}\",
  \"fileCount\": ${_count},
  \"executables\": ${_exes_json},
  \"devPathLeaks\": ${_leaks_json},
  \"cleanDirOk\": ${_ok},
  \"generatedAt\": \"${_ts}\"
}
")
    message(NOTICE "  安装报告已写入： ${_out_path}")
endfunction()

# ── 发布报告（替代 report.write_release_report）─────────────────────────────
function(huayan_write_release_report _artifacts _out_path)
    get_filename_component(_dir "${_out_path}" DIRECTORY)
    file(MAKE_DIRECTORY "${_dir}")

    huayan_now_iso(_ts)

    file(GLOB _pkgs LIST_DIRECTORIES false "${_artifacts}/*")
    set(_entries "")
    set(_first TRUE)
    foreach(_p IN LISTS _pkgs)
        if(_p MATCHES "SHA256SUMS" OR _p MATCHES "\\.sha256$" OR _p MATCHES "sbom\\.json$")
            continue()
        endif()
        get_filename_component(_name "${_p}" NAME)
        file(SIZE "${_p}" _size)
        file(SHA256 "${_p}" _sha)
        huayan_json_escape("${_name}" _name_e)
        if(NOT _first)
            string(APPEND _entries ",\n")
        endif()
        set(_first FALSE)
        string(APPEND _entries
               "    { \"name\": \"${_name_e}\", \"size\": ${_size}, \"sha256\": \"${_sha}\" }")
    endforeach()

    huayan_json_escape("${HUAYAN_INSTALL_DIR}" _install_e)

    file(WRITE "${_out_path}"
"{
  \"schemaVersion\": \"${HUAYAN_REPORT_SCHEMA_VERSION}\",
  \"command\": \"release\",
  \"ok\": true,
  \"installDir\": \"${_install_e}\",
  \"packages\": [
${_entries}
  ],
  \"checksumsFile\": \"SHA256SUMS.txt\",
  \"unpackedVerified\": true,
  \"generatedAt\": \"${_ts}\"
}
")
    message(NOTICE "  发布报告已写入： ${_out_path}")
endfunction()

# ── SBOM（SPDX 2.3 JSON，替代 orchestrator._generate_sbom）──────────────────
#
# 正式发布规范要求 build/artifacts/sbom.json 为 SPDX JSON SBOM（不可改为 CycloneDX）。
# 数据源为版本库内的 dependencies.lock.json，全程离线，不访问网络、不调用外部
# 包管理器。生成后立即用 CMake 原生 string(JSON) 自校验，非法即失败。
#
# SPDXID 只允许合法字符；依赖名中的非法字符会被规范化后再嵌入 SPDXID。
# documentNamespace 每次构建唯一（产品版本 + git commit + UTC 时间 + Scope）。
function(huayan_spdx_id_sanitize _in _out)
    # SPDXID 允许：字母、数字、'.'、'-'。其余一律替换为 '-'
    string(REGEX REPLACE "[^A-Za-z0-9.-]" "-" _s "${_in}")
    if(_s STREQUAL "")
        set(_s "unnamed")
    endif()
    set(${_out} "${_s}" PARENT_SCOPE)
endfunction()

function(huayan_write_sbom _root _out_path)
    get_filename_component(_dir "${_out_path}" DIRECTORY)
    file(MAKE_DIRECTORY "${_dir}")

    huayan_now_iso(_ts)
    huayan_gather_repository("${_root}" _commit _branch _dirty)

    # documentNamespace：唯一 URI，含版本/commit/时间/Scope，绝不能为空。
    huayan_spdx_id_sanitize("${HUAYAN_SCOPE}" _scope_id)
    string(REGEX REPLACE "[^A-Za-z0-9.-]" "-" _commit_id "${_commit}")
    string(REGEX REPLACE "[^A-Za-z0-9.-]" "-" _ts_id "${_ts}")
    set(_document_namespace
        "https://huayan.example.com/spdx/${HUAYAN_PRODUCT_VERSION}/${_commit_id}/${_ts_id}-${_scope_id}")

    set(_packages "")
    set(_relationships "")
    set(_n_deps 0)
    set(_all_spdxids "")
    # 根产品 package 已作为 packages 数组的第一项；此后追加的依赖 package
    # 都必须先补逗号。_first_pkg 从 FALSE 起，保证每个依赖都带前导逗号。
    set(_first_pkg FALSE)
    set(_first_rel TRUE)

    # ── 根产品 package ───────────────────────────────────────────────────
    set(_pkg_count 1)
    set(_root_spdxid "SPDXRef-Package-Huayan")
    huayan_json_escape("${HUAYAN_PRODUCT_VERSION}" _ver_e)
    set(_packages
"    {
      \"SPDXID\": \"${_root_spdxid}\",
      \"name\": \"HuayanSCADA\",
      \"versionInfo\": \"${_ver_e}\",
      \"downloadLocation\": \"NOASSERTION\",
      \"filesAnalyzed\": false,
      \"licenseConcluded\": \"NOASSERTION\",
      \"licenseDeclared\": \"NOASSERTION\",
      \"copyrightText\": \"NOASSERTION\"
    }")
    list(APPEND _all_spdxids "${_root_spdxid}")

    # ── 锁定依赖 packages ────────────────────────────────────────────────
    set(_lock "${_root}/depends/dependencies.lock.json")
    set(_dep_source_type "")
    set(_dep_local_dir "")
    if(EXISTS "${_lock}")
        file(READ "${_lock}" _json)
        string(JSON _n ERROR_VARIABLE _e LENGTH "${_json}" dependencies)
        if(NOT _e AND _n GREATER 0)
            math(EXPR _last "${_n} - 1")
            foreach(_i RANGE ${_last})
                string(JSON _dep GET "${_json}" dependencies ${_i})

                string(JSON _name ERROR_VARIABLE _e1 GET "${_dep}" name)
                if(_e1)
                    set(_name "unknown")
                endif()
                string(JSON _ver ERROR_VARIABLE _e2 GET "${_dep}" version)
                if(_e2)
                    set(_ver "")
                endif()
                string(JSON _lic ERROR_VARIABLE _e3 GET "${_dep}" license)
                if(_e3)
                    set(_lic "")
                endif()
                string(JSON _commit_dep ERROR_VARIABLE _e4 GET "${_dep}" commit)
                if(_e4)
                    set(_commit_dep "")
                endif()
                string(JSON _src_type ERROR_VARIABLE _e5 GET "${_dep}" sourceType)
                if(NOT _e5)
                    set(_dep_source_type "${_src_type}")
                else()
                    set(_dep_source_type "")
                endif()
                string(JSON _loc ERROR_VARIABLE _e6 GET "${_dep}" localDir)
                if(NOT _e6)
                    set(_dep_local_dir "${_loc}")
                else()
                    set(_dep_local_dir "")
                endif()

                huayan_json_escape("${_name}" _name_e)
                huayan_json_escape("${_ver}" _ver_e)
                huayan_json_escape("${_lic}" _lic_e)
                huayan_json_escape("${_commit_dep}" _cm_e)
                huayan_json_escape("${_dep_source_type}" _src_e)
                huayan_json_escape("${_dep_local_dir}" _loc_e)

                # SPDXID 规范化并保证唯一
                huayan_spdx_id_sanitize("${_name}" _dep_id_base)
                set(_dep_spdxid "SPDXRef-Package-${_dep_id_base}")
                # 规范化后可能与根产品/其他依赖撞名，追加序号保证唯一
                set(_suffix 0)
                while(_dep_spdxid IN_LIST _all_spdxids)
                    math(EXPR _suffix "${_suffix} + 1")
                    set(_dep_spdxid "SPDXRef-Package-${_dep_id_base}-${_suffix}")
                endwhile()
                list(APPEND _all_spdxids "${_dep_spdxid}")

                # SPDX 要求合法许可证表达式；锁文件用 '/' 表示“或”，转成 SPDX 'OR'
                if(_lic MATCHES "/")
                    string(REPLACE "/" " OR " _lic "${_lic}")
                endif()
                huayan_json_escape("${_lic}" _lic_e)
                if(_lic STREQUAL "")
                    set(_lic_declared "NOASSERTION")
                else()
                    set(_lic_declared "${_lic}")
                endif()
                huayan_json_escape("${_lic_declared}" _lic_declared_e)

                # version 为空时省略（空版本号是比缺字段更糟的输入）
                set(_ver_field "")
                if(NOT _ver STREQUAL "")
                    set(_ver_field "      \"versionInfo\": \"${_ver_e}\",\n")
                endif()

                # packageComment 记录锁定 commit 与 sourceType/localDir
                set(_comment "locked commit ${_cm_e}")
                if(NOT _dep_source_type STREQUAL "")
                    string(APPEND _comment " (sourceType=${_src_e})")
                endif()
                if(NOT _dep_local_dir STREQUAL "")
                    string(APPEND _comment " localDir=${_loc_e}")
                endif()
                huayan_json_escape("${_comment}" _comment_e)

                if(NOT _first_pkg)
                    string(APPEND _packages ",\n")
                endif()
                set(_first_pkg FALSE)
                math(EXPR _pkg_count "${_pkg_count} + 1")
                math(EXPR _n_deps "${_n_deps} + 1")

                string(APPEND _packages
"    {
      \"SPDXID\": \"${_dep_spdxid}\",
      \"name\": \"${_name_e}\",
${_ver_field}      \"downloadLocation\": \"NOASSERTION\",
      \"filesAnalyzed\": false,
      \"licenseConcluded\": \"${_lic_declared_e}\",
      \"licenseDeclared\": \"${_lic_declared_e}\",
      \"copyrightText\": \"NOASSERTION\",
      \"packageComment\": \"${_comment_e}\"
    }")

                # relationships：根产品 DEPENDS_ON 每个依赖
                if(NOT _first_rel)
                    string(APPEND _relationships ",\n")
                endif()
                set(_first_rel FALSE)
                string(APPEND _relationships
"    {
      \"spdxElementId\": \"${_root_spdxid}\",
      \"relationshipType\": \"DEPENDS_ON\",
      \"relatedSpdxElement\": \"${_dep_spdxid}\"
    }")
            endforeach()
        endif()
    endif()

    # 根产品补 DESCRIBES 关系（SPDX 要求 DOCUMENT DESCRIBES 至少一个 package）
    set(_describes
"    {
      \"spdxElementId\": \"SPDXRef-DOCUMENT\",
      \"relationshipType\": \"DESCRIBES\",
      \"relatedSpdxElement\": \"${_root_spdxid}\"
    }")
    if(_relationships STREQUAL "")
        set(_relationships "${_describes}")
    else()
        string(APPEND _relationships ",\n${_describes}")
    endif()

    huayan_json_escape("${_document_namespace}" _ns_e)

    file(WRITE "${_out_path}"
"{
  \"spdxVersion\": \"SPDX-2.3\",
  \"dataLicense\": \"CC0-1.0\",
  \"SPDXID\": \"SPDXRef-DOCUMENT\",
  \"name\": \"HuayanSCADA SBOM\",
  \"documentNamespace\": \"${_ns_e}\",
  \"creationInfo\": {
    \"created\": \"${_ts}\",
    \"creators\": [
      \"Tool: Huayan Native CMake Build\"
    ]
  },
  \"packages\": [
${_packages}
  ],
  \"relationships\": [
${_relationships}
  ]
}
")

    # ── 生成后自校验（CMake 原生 string(JSON)，不调用 Python）────────────
    set(_ok TRUE)
    file(READ "${_out_path}" _out_json)
    string(JSON _sv ERROR_VARIABLE _je GET "${_out_json}" spdxVersion)
    if(_je OR NOT _sv STREQUAL "SPDX-2.3")
        set(_ok FALSE)
        message(NOTICE "  [FAIL] SBOM spdxVersion != SPDX-2.3（${_sv}）")
    endif()
    string(JSON _dl ERROR_VARIABLE _je2 GET "${_out_json}" dataLicense)
    if(_je2 OR NOT _dl STREQUAL "CC0-1.0")
        set(_ok FALSE)
        message(NOTICE "  [FAIL] SBOM dataLicense != CC0-1.0（${_dl}）")
    endif()
    string(JSON _did ERROR_VARIABLE _je3 GET "${_out_json}" SPDXID)
    if(_je3 OR NOT _did STREQUAL "SPDXRef-DOCUMENT")
        set(_ok FALSE)
        message(NOTICE "  [FAIL] SBOM SPDXID != SPDXRef-DOCUMENT（${_did}）")
    endif()
    string(JSON _n_doc ERROR_VARIABLE _je4 LENGTH "${_out_json}" packages)
    if(_je4)
        set(_ok FALSE)
        message(NOTICE "  [FAIL] SBOM packages 无法解析")
    elseif(NOT _n_doc EQUAL _pkg_count)
        set(_ok FALSE)
        message(NOTICE
            "  [FAIL] SBOM packages 数量 ${_n_doc} != 锁依赖数+1（${_pkg_count}）")
    endif()
    string(JSON _n_deps_doc ERROR_VARIABLE _je5 LENGTH "${_out_json}" relationships)
    if(_je5)
        set(_ok FALSE)
        message(NOTICE "  [FAIL] SBOM relationships 无法解析")
    else()
        # 校验每个依赖都有 DEPENDS_ON，且存在 DESCRIBES
        set(_depends_seen 0)
        set(_describes_seen FALSE)
        if(_n_deps_doc GREATER 0)
            math(EXPR _rlast "${_n_deps_doc} - 1")
            foreach(_r RANGE ${_rlast})
                string(JSON _rel GET "${_out_json}" relationships ${_r})
                string(JSON _rt GET "${_rel}" relationshipType)
                if(_rt STREQUAL "DEPENDS_ON")
                    math(EXPR _depends_seen "${_depends_seen} + 1")
                elseif(_rt STREQUAL "DESCRIBES")
                    string(JSON _rel_src GET "${_rel}" spdxElementId)
                    if(_rel_src STREQUAL "SPDXRef-DOCUMENT")
                        set(_describes_seen TRUE)
                    endif()
                endif()
            endforeach()
        endif()
        if(NOT _depends_seen EQUAL _n_deps)
            set(_ok FALSE)
            message(NOTICE
                "  [FAIL] DEPENDS_ON 关系数 ${_depends_seen} != 锁依赖数 ${_n_deps}")
        endif()
        if(NOT _describes_seen)
            set(_ok FALSE)
            message(NOTICE "  [FAIL] SBOM 缺少 DOCUMENT DESCRIBES 关系")
        endif()
    endif()

    if(NOT _ok)
        message(FATAL_ERROR
            "[FAIL] 生成的 SPDX SBOM 自校验未通过： ${_out_path}")
    endif()

    message(NOTICE
        "  SBOM 已写入： ${_out_path}（SPDX-2.3，${_pkg_count} 个 package，${_n_deps} 个依赖）")
endfunction()

# ── 许可证收集（替代 orchestrator._stage_license）───────────────────────────
function(huayan_collect_licenses _root _out_dir _out_count)
    file(MAKE_DIRECTORY "${_out_dir}")
    set(_n 0)

    # 1. 本项目许可证与第三方声明
    foreach(_f "LICENSE" "LICENSE.txt" "LICENSE.md" "THIRD-PARTY-NOTICES.md" "NOTICE")
        if(EXISTS "${_root}/${_f}")
            file(COPY "${_root}/${_f}" DESTINATION "${_out_dir}")
            math(EXPR _n "${_n} + 1")
        endif()
    endforeach()

    # 2. 各依赖 submodule 自带的许可证
    file(GLOB _deps LIST_DIRECTORIES true "${_root}/depends/*")
    foreach(_d IN LISTS _deps)
        if(NOT IS_DIRECTORY "${_d}")
            continue()
        endif()
        get_filename_component(_dep_name "${_d}" NAME)
        file(GLOB _lic_files "${_d}/LICENSE*" "${_d}/COPYING*" "${_d}/NOTICE*")
        foreach(_lf IN LISTS _lic_files)
            get_filename_component(_lf_name "${_lf}" NAME)
            file(COPY "${_lf}" DESTINATION "${_out_dir}/${_dep_name}")
            math(EXPR _n "${_n} + 1")
        endforeach()
    endforeach()

    set(${_out_count} "${_n}" PARENT_SCOPE)
endfunction()

# ── SHA-256 校验和（替代 orchestrator._stage_checksum）──────────────────────
function(huayan_write_checksums _dir _out_file _out_count)
    file(GLOB _files LIST_DIRECTORIES false "${_dir}/*")
    set(_lines "")
    set(_n 0)

    foreach(_f IN LISTS _files)
        get_filename_component(_name "${_f}" NAME)
        if(_name STREQUAL "SHA256SUMS.txt" OR _name MATCHES "\\.sha256$")
            continue()
        endif()
        file(SHA256 "${_f}" _sha)
        string(APPEND _lines "${_sha}  ${_name}\n")
        # 同时产出逐文件 .sha256，便于单件校验
        file(WRITE "${_f}.sha256" "${_sha}  ${_name}\n")
        math(EXPR _n "${_n} + 1")
    endforeach()

    file(WRITE "${_out_file}" "${_lines}")
    message(NOTICE "  校验和已写入： ${_out_file}")
    set(${_out_count} "${_n}" PARENT_SCOPE)
endfunction()
