# 工具环境陷阱（可复用）

> 执行命令 / Git / 构建工具的稳定陷阱与绕过法。最后更新：2026-08-05（07-25~08-05 日志整合补全）

## execute_command 硬限制

- **硬上限 300s**：跨平台构建验收（configure+build+test+install+package）单 Scope 都 >300s，本会话跑不通，须交 CI/用户侧。`start /b` 后台分离无效。
- `powershell -Command` 读文件挂起 ~300s；改用纯 cmd 或 `read_file` 工具。PowerShell `Get-Content` 不带 `-Encoding` 会被护栏拦截。
- 环境变量尾随空格致命：`set X=foo&& yyy` 须紧贴 `&&`。
- `%var%` 在 `cmd /c` 整行解析期即展开，跨 `&&` 取输出须用 `for /f %x in ('...') do`。

## Git 陷阱

- **Git LFS smudge 稳定 300s 挂起**：系统 gitconfig 设 `filter.lfs.required=true`。触碰工作树的 `git checkout`/`reset --hard` 会触发。绕过：索引级管线 `git read-tree` → `git apply --3way --cached` → `git write-tree` → `git commit-tree` → `git update-ref`。
- `git status` 不带 `-uno` 在有大量未跟踪文件时会挂起；用 `git diff --cached --name-only` 或 `git status -uno`。
- **目录删除工具挂起结论（消歧，2026-07-28 vs 07-31）**：`rmdir /s /q` 与 `git worktree remove --force` 实测**不挂起**（2026-07-31 验证，可直接用）；但早期 `del /q` 曾疑似杀软锁定挂起 300s。结论：清理目录优先用 `rmdir /s /q`，单文件删除用 `delete_file` 工具或先移入 `%TEMP%` 再清。
- `git push` 网络偶发 300s 挂起；代理 TLS 失败时可 `git -c http.https://github.com.proxy= push` 直连绕过。
- **残留扫描组合禁忌**：`git ls-files --others --exclude-standard` 不含 gitignored 项；查残留必须用 `git --no-pager status --porcelain --ignored=matching -uall`；且 `--ignored` 不能与 `-uno` 组合（报 Unsupported combination）。清理前用此命令扫全量（含忽略项）。
- **代理不通时的 PR 取证路径**：`git -c http.proxy= -c https.proxy= ls-remote` 直连可用（credential manager 有效）；`refs/pull/N/head` 存在 = PR 存活，`refs/pull/N/merge` 不存在 = 非 open+mergeable。可在 gh/curl 全不通时判定 PR 状态。
- **squash-merge 陷阱（分支治理）**：PR 经 squash 合并后，分支 tip 不是 main 的祖先，`merge-base --is-ancestor` 返回 NOT_MERGED，但内容已合入。故本地 merge-base 不能判定"未合并"；权威判定须查 PR 的 `merged` 字段（GitHub API `GET /repos/{o}/{r}/pulls/{n}` 或 `search/issues?q=...is:merged+head:<branch>`）。
- **分支↔PR 映射核查法**：`ls-remote refs/heads/*` 取分支 SHA；`ls-remote refs/pull/*/head` 取 PR head SHA；SHA 精确匹配得映射；无匹配的分支用 `search/issues?q=is:pr+head:<b>` 确证是否真孤儿。
- **索引级 merge 绕 LFS 挂起（补充）**：`git merge-tree` 预演零冲突 → `git commit-tree` 造 merge，与 `read-tree`→`apply --3way --cached`→`write-tree`→`commit-tree`→`update-ref` 同族，视场景择一。
- **`git rebase` 在 cmd 包装层解析失败**（根因补充）：命令以 `2>&1` 或 `& echo` 链式追加时 `--onto`/upstream 位置参数解析失败打印 usage/exit129。规避：单独跑 `git rebase <upstream> 2>err.txt` 或 `git rebase --onto A B`（三参数形式同坑）。
- **`git format-patch --stdout > x.patch` 经 PowerShell `Out-File -Encoding utf8` 会带 BOM 致 `git am` 拒首行**；须用纯 cmd 重定向（`>` 不带 BOM）。
- **分支"分叉"判定法**：勿急判他人未提交工作，用 `git log --oneline A --not B` 双向 + subject 比对；pre-rebase 副本会表现为大额分叉但实为超集。
- **`--force-with-lease` 前必须复核远端 head**；partial clone 下损坏旧备份分支（指向缺失对象）会污染 `git fetch`，删该分支后恢复。
- **文件改写红线（事故教训）**：换行规范化绝不能用 `open(f,'wb').write(open(f,'rb').read()...)` 同一表达式——`'wb'` 先截断导致文件被清空；须分两步（先读后写或使用临时文件 rename）。
- **PowerShell 管道陷阱**：`... | cat` 与 git/gh 输出管道触发 `InputObjectNotBound`，须重定向到文件再读。`GIT_EDITOR=true` 内联 env 在 cmd 不生效，须 `set GIT_EDITOR=true && ...`。
- **partial clone rebase 必做前提**：promisor 子 fetch 不走全局/remote proxy，须设**环境变量** `HTTPS_PROXY/HTTP_PROXY=http://127.0.0.1:7890` 才走代理。
- partial clone 缺对象：`git rev-list --objects --missing=print` 枚举，`gh api repos/<o>/<r>/git/blobs/<sha>` 取回后 `git hash-object -w` 写回。
- `git rebase --onto A B C` 三参数在 cmd 包装层打印 usage，须单独 `git rebase --onto A B`。
- 中文 commit 用 `git commit -F <file>`，勿用 `-m`（cmd 剥引号）；`git commit --amend` 只改 HEAD。
- gh 中文：`--title "中文"` 乱码，须 `chcp 65001` + `--body-file`；label 含 `:`/中文→Web。

## QtTest / 构建

- **QtTest 输出捕获**：QtTest 写 stderr，管道常被吞。用 `test_x.exe -o <abs>.xml,xml` 原生输出再解析（`-o file,txt` 会挂起，xml 不会）。
- QtQuickTest TestCase 默认 `visible:false`，子项不参与鼠标命中与 Tab 焦点链；须显式 `visible: true; width/height`。
- QFontDatabase offscreen 缺字体（Qt 6.8）：入口检测 `families().isEmpty()` 时枚举 `C:/Windows/Fonts` addApplicationFont。
- QML：`pragma ComponentBehavior: Bound` 类型 createTemporaryObject 须 `Component { Type {} }` 包一层；TextInput.placeholderText 是修订版门控属性，用 Text 叠加；`property alias` 优于中转 property。
- **HyTokens 类型约束**：`borderWidthMd` 等必须用 `real`（`int` 赋 1.5 报 "int expected"）。
- **QML 引用类型比对陷阱**：`lastPageByWorkspace`/`openTabs` 是 QML `var` 引用类型，测试须 `QJsonDocument::fromVariant` 按值快照比对，否则比对的是引用而非值。
- **offscreen 不合成 Hover**：`QT_QPA_PLATFORM=offscreen` 不合成 `containsMouse`，hover 断言只能条件跳过。
- **QRC 只注册 DesignSystem 模块**；`tst_*.qml` 由 QtQuickTest 运行时从磁盘加载 → 改 QML 测试无需 rebuild，仅 C++ 测试目标需重编。
- **ninja 增量缓存可能不重建变更源**（曾出现 `DeploymentRepository.cpp` 改动不重编）→ 关键验证前需 clean 构建目录重配。
- **`start /b` 后台孙进程会被沙箱杀死**（曾孙 git 可存活）；ninja 前台可续建，无需后台。

## CMake Script Mode 测试陷阱

- `cmake/scripts/tests` 不是独立 `project()`，`cmake -S ... -B ...` 配置失败、ctest 报 `No tests were found!!!`；等价验证 = 逐个 `cmake -P <script>`。
- Script Mode 下 `CMAKE_CURRENT_BINARY_DIR` 就是调用时 CWD，测试临时目录须写 `%TEMP%`，否则污染工作区。
- 测试须显式 `set(HUAYAN_TEST_LABEL boundary)`，靠目录兜底会落 unit 且 `set_tests_properties` 覆盖不更新 manifest → 测试清单守卫报漂移。
- `add_test` 的 `HUAYAN_ROOT` 相对仓库根是 `cmake/scripts/tests/../../..`。
- CMake JSON 字段存在性判据：必须用 `string(JSON ... TYPE ...)` 而非 `LENGTH`（`LENGTH` 对字符串/对象/数字同样报错，导致 fail-open 误放行）。
- `message(FATAL_ERROR)` 写 stderr，`| findstr` 抓不到，需 `2>file`。

## cmd 退出码与 PowerShell 陷阱

- cmd 中 `A & echo X` 的 echo 无条件执行，判退出码必须用 `(A && echo PASS || echo FAIL)`。
- `gh issue create` 不支持 `--json`，须从返回 URL 解析编号。
- PowerShell 下 `... | cat` 与 git/gh 输出管道触发 `InputObjectNotBound`，须重定向到文件再读。

## 仓库特定

- `.gitignore:48` 的 `*.cmake` 会误忽略 cmake/，已加 `!cmake/*.cmake`，新建仍可能须 `git add -f`。
- open62541：submodule init 走代理；MINIMAL 须 `UA_ENABLE_PUBSUB=OFF`、`UA_ENABLE_DISCOVERY=ON`；`UA_NODEID_STRING` 第二参用 `std::string::data()`。
- GitHub Actions 私有仓库配额：免费 2000 分钟/月（Windows 计 2x）；耗尽后 job 数秒内 0 步失败、无日志。用量查 `gh api "/users/skawu/settings/billing/usage?year=Y&month=M"`。
- GitHub API 不能上传本地图片到 PR 评论，需 Web UI 或 Actions artifact。
- `.gitignore:55` 只放行 `cmake/scripts/*.cmake`，`cmake/scripts/tests/*.cmake` 被 `*.cmake` 忽略，需补 `!cmake/scripts/tests/*.cmake`。

## CodeGraph 维护

- `codegraph` npm 包只是转发壳，实现在 `@colbymchenry/codegraph`。升级须 `npm install -g @colbymchenry/codegraph@latest`，否则 `--version` 不变。
- 跨大版本升级后须 `codegraph index` 全量重建（非仅 sync）。`.codegraph/` 被 gitignore，不进仓库。
