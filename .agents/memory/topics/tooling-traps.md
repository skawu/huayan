# 工具环境陷阱（可复用）

> 执行命令 / Git / 构建工具的稳定陷阱与绕过法。最后更新：2026-08-04（自 `.codebuddy/memory/MEMORY.md` 迁入）

## execute_command 硬限制

- **硬上限 300s**：跨平台构建验收（configure+build+test+install+package）单 Scope 都 >300s，本会话跑不通，须交 CI/用户侧。`start /b` 后台分离无效。
- `powershell -Command` 读文件挂起 ~300s；改用纯 cmd 或 `read_file` 工具。PowerShell `Get-Content` 不带 `-Encoding` 会被护栏拦截。
- 环境变量尾随空格致命：`set X=foo&& yyy` 须紧贴 `&&`。
- `%var%` 在 `cmd /c` 整行解析期即展开，跨 `&&` 取输出须用 `for /f %x in ('...') do`。

## Git 陷阱

- **Git LFS smudge 稳定 300s 挂起**：系统 gitconfig 设 `filter.lfs.required=true`。触碰工作树的 `git checkout`/`reset --hard` 会触发。绕过：索引级管线 `git read-tree` → `git apply --3way --cached` → `git write-tree` → `git commit-tree` → `git update-ref`。
- `git status` 不带 `-uno` 在有大量未跟踪文件时会挂起；用 `git diff --cached --name-only` 或 `git status -uno`。
- **`git worktree remove --force` 与 `rmdir /s /q` 实测不挂起**（2026-07-31 验证），可直接用于清理；`delete_file` 工具同样可用。
- `git push` 网络偶发 300s 挂起；代理 TLS 失败时可 `git -c http.https://github.com.proxy= push` 直连绕过。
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

## 仓库特定

- `.gitignore:48` 的 `*.cmake` 会误忽略 cmake/，已加 `!cmake/*.cmake`，新建仍可能须 `git add -f`。
- open62541：submodule init 走代理；MINIMAL 须 `UA_ENABLE_PUBSUB=OFF`、`UA_ENABLE_DISCOVERY=ON`；`UA_NODEID_STRING` 第二参用 `std::string::data()`。
- GitHub Actions 私有仓库配额：免费 2000 分钟/月（Windows 计 2x）；耗尽后 job 数秒内 0 步失败、无日志。用量查 `gh api "/users/skawu/settings/billing/usage?year=Y&month=M"`。
- GitHub API 不能上传本地图片到 PR 评论，需 Web UI 或 Actions artifact。
- `.gitignore:55` 只放行 `cmake/scripts/*.cmake`，`cmake/scripts/tests/*.cmake` 被 `*.cmake` 忽略，需补 `!cmake/scripts/tests/*.cmake`。

## CodeGraph 维护

- `codegraph` npm 包只是转发壳，实现在 `@colbymchenry/codegraph`。升级须 `npm install -g @colbymchenry/codegraph@latest`，否则 `--version` 不变。
- 跨大版本升级后须 `codegraph index` 全量重建（非仅 sync）。`.codegraph/` 被 gitignore，不进仓库。
