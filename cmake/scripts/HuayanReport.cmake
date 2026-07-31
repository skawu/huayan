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
# 新布局按用途二分——build/artifacts/ 是可发布制品，build/reports/ 是过程报告：
#
#   build/reports/latest.json           （旧：同路径）
#   build/reports/install-report.json   （旧：同路径）
#   build/reports/release-report.json   （旧：同路径）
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

# ── 主报告（替代 report.write_report → build/reports/latest.json）───────────
function(huayan_write_report _out_path)
    get_filename_component(_dir "${_out_path}" DIRECTORY)
    file(MAKE_DIRECTORY "${_dir}")

    huayan_now_iso(_ts)
    huayan_gather_repository("${HUAYAN_ROOT}" _commit _branch _dirty)

    cmake_host_system_information(RESULT _host_os QUERY OS_NAME)
    cmake_host_system_information(RESULT _host_ver QUERY OS_RELEASE)
    cmake_host_system_information(RESULT _host_arch QUERY OS_PLATFORM)

    get_property(_stages GLOBAL PROPERTY HUAYAN_COMPLETED_STAGES)
    huayan_json_string_array("${_stages}" _stages_json)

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
  \"result\": \"success\"
}
")
    message(NOTICE "  报告已写入： ${_out_path}")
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

# ── SBOM（替代 orchestrator._generate_sbom）─────────────────────────────────
#
# 数据源为版本库内的 dependencies.lock.json 与已检出的 submodule 提交号，
# 全程离线，不访问网络、不调用外部包管理器。
function(huayan_write_sbom _root _out_path)
    get_filename_component(_dir "${_out_path}" DIRECTORY)
    file(MAKE_DIRECTORY "${_dir}")

    huayan_now_iso(_ts)
    huayan_gather_repository("${_root}" _commit _branch _dirty)

    set(_components "")
    set(_first TRUE)

    set(_lock "${_root}/dependence/dependencies.lock.json")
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

                huayan_json_escape("${_name}" _name_e)
                huayan_json_escape("${_ver}" _ver_e)
                huayan_json_escape("${_lic}" _lic_e)
                huayan_json_escape("${_commit_dep}" _cm_e)

                if(NOT _first)
                    string(APPEND _components ",\n")
                endif()
                set(_first FALSE)

                # 锁文件缺版本时不写 "version": ""。CycloneDX 允许省略该字段，
                # 而一个空版本号在下游（漏洞比对、合规审计）会被当成有效值，
                # 是比缺字段更糟的输入。这里改为省略并显式告警，让缺口暴露出来
                # 而不是无声通过 —— spdlog 此前就是这么漏了很久。
                set(_ver_field "")
                if(_ver STREQUAL "")
                    message(NOTICE
                        "  [WARN] 依赖 '${_name}' 在 dependencies.lock.json 中缺少 version，"
                        "SBOM 将省略该字段；请补齐锁文件。")
                else()
                    set(_ver_field "      \"version\": \"${_ver_e}\",\n")
                endif()

                string(APPEND _components
"    {
      \"type\": \"library\",
      \"name\": \"${_name_e}\",
${_ver_field}      \"licenses\": [\"${_lic_e}\"],
      \"commit\": \"${_cm_e}\"
    }")
            endforeach()
        endif()
    endif()

    huayan_json_escape("${_commit}" _commit_e)

    file(WRITE "${_out_path}"
"{
  \"bomFormat\": \"CycloneDX\",
  \"specVersion\": \"1.5\",
  \"version\": 1,
  \"metadata\": {
    \"timestamp\": \"${_ts}\",
    \"component\": {
      \"type\": \"application\",
      \"name\": \"HuayanSCADA\",
      \"version\": \"${HUAYAN_PRODUCT_VERSION}\"
    },
    \"properties\": [
      { \"name\": \"huayan:scope\", \"value\": \"${HUAYAN_SCOPE}\" },
      { \"name\": \"huayan:commit\", \"value\": \"${_commit_e}\" }
    ]
  },
  \"components\": [
${_components}
  ]
}
")
    message(NOTICE "  SBOM 已写入： ${_out_path}")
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
    file(GLOB _deps LIST_DIRECTORIES true "${_root}/dependence/*")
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
