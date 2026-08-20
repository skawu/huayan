# test_dependency_lock.cmake — 依赖锁 fail-closed 正负向用例（原生脚本测试）
#
# 用法： cmake -DHUAYAN_ROOT=<repo> -P cmake/scripts/tests/test_dependency_lock.cmake
# 退出码 0 = 通过；非 0 = 失败。
#
# 正向：真实锁文件在 backend-local 下应通过（_ok=TRUE）。
# 负向：锁文件不存在 / 非法 JSON / 缺 dependencies / 空数组 / 缺 name /
#       缺 commit / 重复依赖 / 目录缺失 / commit 漂移 —— 均必须 _ok=FALSE。
#
# 注意：huayan_check_dependencies 读取 ${HUAYAN_ROOT}/dependence/dependencies.lock.json。
# 本测试把 HUAYAN_ROOT 指向临时工作区（拷贝真实锁 + 必要 submodule），逐个改写
# 锁文件做负向用例，最后恢复真实锁验证正向。
cmake_minimum_required(VERSION 3.22)

if(NOT DEFINED HUAYAN_ROOT)
    message(FATAL_ERROR "需提供 -DHUAYAN_ROOT=<仓库根>")
endif()

include("${HUAYAN_ROOT}/cmake/scripts/HuayanScriptUtils.cmake")

set(_real_lock "${HUAYAN_ROOT}/dependence/dependencies.lock.json")
if(NOT EXISTS "${_real_lock}")
    message(FATAL_ERROR "缺少真实锁文件： ${_real_lock}")
endif()

# 临时工作区：<tmp>/dependence/dependencies.lock.json，并把真实 submodule 目录
# 以硬链接/拷贝方式放入（dependency 函数只检查目录非空，用占位文件即可满足存在性）。
# 注意：Script Mode（cmake -P）下 CMAKE_CURRENT_BINARY_DIR 就是调用时的工作目录，
# 直接在其下建临时目录会把 dep_test_work/ 拉进仓库工作区（污染 git status）。
# 统一放到系统临时目录，测试自身负责清理。
set(_tmp "$ENV{TEMP}")
if(NOT _tmp)
    set(_tmp "$ENV{TMPDIR}")
endif()
if(NOT _tmp)
    set(_tmp "/tmp")
endif()
set(_tmp "${_tmp}/huayan_dep_test_work")
file(REMOVE_RECURSE "${_tmp}")
file(MAKE_DIRECTORY "${_tmp}/dependence")

# 真实依赖目录名清单（从真实锁解析，避免硬编码）
file(READ "${_real_lock}" _real_json)
string(JSON _n LENGTH "${_real_json}" dependencies)
math(EXPR _last "${_n} - 1")
foreach(_i RANGE ${_last})
    string(JSON _dep GET "${_real_json}" dependencies ${_i})
    string(JSON _ld ERROR_VARIABLE _eld GET "${_dep}" localDir)
    if(NOT _eld AND NOT _ld STREQUAL "")
        file(MAKE_DIRECTORY "${_tmp}/dependence/${_ld}")
        file(WRITE "${_tmp}/dependence/${_ld}/.placeholder" "x")
    endif()
endforeach()

# 覆盖 HUAYAN_ROOT 指向临时工作区（此后所有检查都读临时锁）
set(HUAYAN_ROOT "${_tmp}")

function(_write_lock _content)
    file(WRITE "${_tmp}/dependence/dependencies.lock.json" "${_content}")
endfunction()

# 断言函数：期望 ok 与 _expect 一致
function(_assert_ok _expect _label)
    set(HUAYAN_ROOT "${_tmp}")
    huayan_check_dependencies("backend-local" _ok QUIET)
    if(_expect)
        if(NOT _ok)
            message(FATAL_ERROR "[FAIL] 期望通过却失败： ${_label}")
        endif()
        message(NOTICE "[OK]   通过： ${_label}")
    else()
        if(_ok)
            message(FATAL_ERROR "[FAIL] 期望失败却通过： ${_label}")
        endif()
        message(NOTICE "[OK]   拒绝： ${_label}")
    endif()
endfunction()

# 恢复真实锁（正向基线）
_write_lock("${_real_json}")
_assert_ok(TRUE "真实锁文件（backend-local，必需 submodule 占位存在）")

# ── 1. 锁文件不存在 ────────────────────────────────────────────────────────
file(REMOVE "${_tmp}/dependence/dependencies.lock.json")
_assert_ok(FALSE "锁文件不存在")

# ── 2. 非法 JSON ──────────────────────────────────────────────────────────
_write_lock("{ this is not valid json }")
_assert_ok(FALSE "非法 JSON")

# ── 3. 缺 dependencies 字段 ───────────────────────────────────────────────
_write_lock("{\"foo\":\"bar\"}")
_assert_ok(FALSE "缺 dependencies 字段")

# ── 4. 空数组 ─────────────────────────────────────────────────────────────
_write_lock("{\"dependencies\":[]}")
_assert_ok(FALSE "空 dependencies")

# ── 5. 缺 name / 缺 commit / 缺 localDir ──────────────────────────────────
_write_lock("{\"dependencies\":[{\"localDir\":\"x\",\"version\":\"v1\",\"license\":\"MIT\",\"required\":true,\"sourceType\":\"submodule\",\"scopes\":[\"backend-local\"]}]}")
_assert_ok(FALSE "缺 name")

_write_lock("{\"dependencies\":[{\"name\":\"a\",\"localDir\":\"a\",\"version\":\"v1\",\"license\":\"MIT\",\"required\":true,\"sourceType\":\"submodule\",\"scopes\":[\"backend-local\"]}]}")
_assert_ok(FALSE "required submodule 缺 commit")

_write_lock("{\"dependencies\":[{\"name\":\"a\",\"version\":\"v1\",\"license\":\"MIT\",\"required\":true,\"sourceType\":\"submodule\",\"commit\":\"aaaa\",\"scopes\":[\"backend-local\"]}]}")
_assert_ok(FALSE "缺 localDir")

# ── 6. 重复依赖 name ──────────────────────────────────────────────────────
_write_lock("{\"dependencies\":[{\"name\":\"dup\",\"localDir\":\"a\",\"version\":\"v1\",\"license\":\"MIT\",\"required\":true,\"sourceType\":\"submodule\",\"commit\":\"aaaa\",\"scopes\":[]},{\"name\":\"dup\",\"localDir\":\"b\",\"version\":\"v2\",\"license\":\"MIT\",\"required\":true,\"sourceType\":\"submodule\",\"commit\":\"bbbb\",\"scopes\":[]}]}")
_assert_ok(FALSE "重复依赖 name")

# ── 7. 目录缺失（当前 Scope 必需依赖目录不存在）──────────────────────────
_write_lock("{\"dependencies\":[{\"name\":\"missingdir\",\"localDir\":\"missingdir\",\"version\":\"v1\",\"license\":\"MIT\",\"required\":true,\"sourceType\":\"submodule\",\"commit\":\"cccc\",\"scopes\":[\"backend-local\"]}]}")
_assert_ok(FALSE "必需依赖目录缺失")

# ── 8. scopes 类型非法（必须失败，不得当成「字段缺失 → 全 Scope 通用」）──
#
# 回归防线：曾用 `string(JSON ... LENGTH ... scopes)` 的报错来判断字段是否存在。
# LENGTH 对字符串/对象/数字同样报错，于是类型非法的锁被误判为「无 scopes 字段」
# 并按全 Scope 通用放行（fail-open）。以下用例必须全部被拒绝。
#
# 每个用例都提供完整合法的其余字段，确保失败原因只可能来自 scopes 本身；
# localDir 一律用真实存在的 spdlog 占位目录，避免「目录缺失」抢先判失败而让
# 用例失去针对性。
set(_scope_case_head "{\"dependencies\":[{\"name\":\"scopecase\",\"localDir\":\"spdlog\",\"version\":\"v1\",\"license\":\"MIT\",\"required\":true,\"sourceType\":\"submodule\",\"commit\":\"aaaa\",\"scopes\":")
set(_scope_case_tail "}]}")

_write_lock("${_scope_case_head}\"backend-local\"${_scope_case_tail}")
_assert_ok(FALSE "scopes 为字符串")

_write_lock("${_scope_case_head}{\"name\":\"backend-local\"}${_scope_case_tail}")
_assert_ok(FALSE "scopes 为对象")

_write_lock("${_scope_case_head}1${_scope_case_tail}")
_assert_ok(FALSE "scopes 为数字")

_write_lock("${_scope_case_head}[1]${_scope_case_tail}")
_assert_ok(FALSE "scopes 数组包含数字")

_write_lock("${_scope_case_head}[\"\"]${_scope_case_tail}")
_assert_ok(FALSE "scopes 数组包含空字符串")

_write_lock("${_scope_case_head}[\"not-a-real-scope\"]${_scope_case_tail}")
_assert_ok(FALSE "scopes 数组包含未知 Scope")

# 正向：scopes 字段缺失 → 视为全 Scope 通用，其余字段合法即应通过。
_write_lock("{\"dependencies\":[{\"name\":\"scopecase\",\"localDir\":\"spdlog\",\"version\":\"v1\",\"license\":\"MIT\",\"required\":true,\"sourceType\":\"submodule\",\"commit\":\"aaaa\"}]}")
_assert_ok(TRUE "scopes 字段缺失（视为全 Scope 通用）")

# 正向：合法 scopes 数组（含当前 Scope）应通过。
_write_lock("${_scope_case_head}[\"backend-local\",\"full-platform\"]${_scope_case_tail}")
_assert_ok(TRUE "合法 scopes 数组")

# ── 9. commit 漂移（STRICT）───────────────────────────────────────────────
_write_lock("{\"dependencies\":[{\"name\":\"spdlog\",\"localDir\":\"spdlog\",\"version\":\"v1.17.0\",\"license\":\"MIT\",\"required\":true,\"sourceType\":\"submodule\",\"commit\":\"0000000000000000000000000000000000000000\",\"scopes\":[\"backend-local\"]}]}")
set(HUAYAN_ROOT "${_tmp}")
huayan_check_dependencies("backend-local" _ok STRICT QUIET)
if(_ok)
    message(FATAL_ERROR "[FAIL] STRICT 下 commit 漂移却通过")
endif()
message(NOTICE "[OK]   拒绝： STRICT 下 commit 漂移")

file(REMOVE_RECURSE "${_tmp}")
message(NOTICE "  [OK] test_dependency_lock 通过")
