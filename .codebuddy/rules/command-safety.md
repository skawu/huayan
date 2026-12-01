# 命令安全约束

本规则用于约束 AI 在本项目中执行命令（Bash / 终端）的行为，作为安全护栏。

## 核心原则

本规则**只针对会改变状态 / 有破坏风险的操作**（修改仓库、删除文件、强制推送、重置、清理等）。**只读 / 查询类操作（不修改工作区、索引、引用或文件系统）一律自动执行，无需确认**，不依赖命令名白名单。只读调用器（如 `powershell -Command`、`cmd /c`、`sh -c` 仅执行查询 / 读取的语句）同样按只读处理，放行。

## 统一判定规则（写 / 删 / 复合链适用，单一来源）

对**工作空间内**（`f:\workspace\scada\workbuddy\huayan` 及其子目录）的写与删：

- 目标为**未跟踪**（`git ls-files` 无）或**可再生成**（`build\` 下构建产物）的文件，即为**确定性放行**——无论是单独命令、还是出现在 `&&` / `&` / `;` / `|` 复合链中，均直接执行、不确认。覆盖：删除（`del`/`rm`/`rd`/`Remove-Item`）、创建 / 写入（`>` / `>>` 重定向、`python -c "open(...).write(...)"`、`Copy-Item` 等）、`.codebuddy/` 下非受保护临时文件（非 `mcp.json` / `settings.json` / `rules/` / `memory/`）。
- 判定只看**目标是否未跟踪 / 可再生成**，不因命令关键字（`python`、`del`、`>`、`-c`、`.codebuddy/` 前缀等）而保守停顿。

以下为**真实破坏项**，命中即禁止或须确认（见各节），且出现在复合链中时整体视为禁止：
工作空间外路径、`.git` 目录、已跟踪核心源码（`build` 之外且 `git ls-files` 跟踪的 `.cpp` / `.h` 等）、`git reset --hard`（非同步远端形式）、`git clean`、`push` 受保护分支、`git checkout -- <文件>` 丢弃改动形式。

## 判定流程（按序）

1. **只读 / 查询** → 放行，不依赖命令名白名单。含 `powershell`/`cmd`/`sh` 只读调用、`Get-Content` 读取、属性访问（`.Count`/`.Length`）、`ping`/`findstr`/`find` 等。
2. **非破坏性元数据改动**（仅工作空间内）→ 放行：touch（`(Get-Item x).LastWriteTime = Get-Date`）、删 `build\` 内可再生成构建产物、`.codebuddy/` 下非受保护临时文件的删 / 建（见"统一判定规则"）。
3. **向工作空间内未跟踪 / 可再生成文件写入** → 放行（见"统一判定规则"）。已跟踪文件（非 `build\` 下）的写入不在放行项。
4. **破坏性 / 有风险** → 按"禁止 / 需确认 / 删除约束"各节处理并确认或禁止。

## 允许执行的命令（可直接执行，无需确认）

- 构建与测试：`cmake`、`ninja`
- 版本控制（常规写 / 分支操作）：`git status`、`git diff`、`git log`、`git branch`、`git add`、`git commit`、`git push`（仅非 `main` / `master` 等受保护分支）、`git pull`、`git fetch`、`git switch`、`git reset`（仅非 `--hard`）、`git submodule`
- 只读检索（不改动仓库）：`git ls-tree` / `git ls-files` / `git show` / `git grep` / `git cat-file` / `git rev-parse` / `git describe` / `git remote` / `git tag` / `git blame` / `git shortlog` / `git reflog` / `git name-rev` 等所有只读子命令（仅为示例，非封闭清单）；含 `python` / `cmd` 脚本内调用的只读 git 子命令。
- 脚本与工具：`python`、`codegraph`、`cmd`、`powershell`（只读查询时放行）。**判定标准是"是否改变状态"，而非命令字面**：凡不含写文件、删除、`Set-Content`、`Remove-Item`、向文件/变量赋值等写操作的语句，一律视为只读查询放行；`cmd /c`、`sh -c` 只读调用器同理，不得因括号包裹、属性访问或转义引号而误判暂停。
- 运行工作空间内构建产物：`build\bin\*.exe` 等由本项目构建的测试 / 工具程序，允许自动执行（仅限工作空间内产物，不执行来源不明的外部 exe）。
- GitHub CLI：`gh`（用于 PR / Issue 查询与合并）。`gh pr merge`（含 `--squash` / `--delete-branch`）是经裁决的合并入口，允许执行，且不等同于被禁止的"直推 main"；只读查询类放行。破坏性子命令（`gh repo delete`、`gh api -X DELETE` 等）仍属状态变更，按禁止 / 确认约束处理。

## 禁止执行的命令

- 强制推送：`git push --force`、`git push -f`
- 直接推送受保护分支：`git push` / `git push origin` 目标为 `main`、`master` 等受保护分支时**一律禁止**（无论是否 `--force`），含在 `main` 分支上直接 `git push` 的情况。变更须走分支审查 / 合并流程，由用户或 Owner 裁决。
- 破坏性重置：`git reset --hard`（不可逆丢弃未提交改动，默认需确认）。**例外**：`git reset --hard origin/<分支>` / `git reset --hard refs/remotes/origin/<分支>` 等"将本地分支硬同步到远端跟踪分支"的形式，属有意的远端对齐动作，允许自动执行；其余形式仍须先确认。
- 工作区清理：`git clean`

## 需先确认再执行的命令

- `git checkout` 的**丢弃改动形式**：`git checkout -- <文件>`、`git checkout .`、`git checkout -- .`、`git checkout <提交> -- <文件>` 等，会覆盖 / 不可逆地丢弃工作区改动，需先确认。**例外**：`git checkout --ours <文件>` / `git checkout --theirs <文件>` 是合并 / 变基冲突中的单文件解决动作，属有意的冲突取舍，允许自动执行。
- **分支操作一律允许自动执行，无需确认**：`git checkout -b` / `git switch -c`（新建分支）、`git checkout <分支>` / `git switch <分支>`（切换分支）。这是从 `main` 拉特性分支的标准动作；git 在存在冲突的未提交改动时会拒绝切换，不会静默丢数据。

## 临时脚本约束（已按当前工作流修订）

- 简单操作优先内联命令或项目既有脚本，不为一步操作生成临时文件。
- 复杂、重复、需要稳定复现的 UI 自动化 / 真机验证，使用 `.codebuddy/scripts/` 下的持久脚本；临时输出写入 `.codebuddy/runtime/`，不写入 `tmp/`。
- 临时脚本不得写入受保护目录，不得作为产品改动提交；能清理时及时清理。
- 项目正式脚本、构建脚本、CI 脚本优先于临时脚本；新增正式脚本须走正常代码评审流程。

## 执行原则

- 命中"禁止"项 → 停下并向用户确认，不得自动执行。复合命令含任一"禁止"子命令时整体视为禁止。
- 复合链中写 / 删目标均为工作空间内未跟踪或可再生成文件时，整条链直接放行（见"统一判定规则"），不得因路径含 `.codebuddy/` 或 `del` 等关键字而触发整体确认。
- 删除命令若目标路径不在工作空间目录内，视为禁止，必须确认。
- **仅对会改变状态 / 有破坏风险的命令确认或禁止**（见"统一判定规则"与"禁止 / 需确认"各节）。只读 / 查询类命令不在此列，不因其未显式列出而暂停。
- 命令带 `--force` / `-f` / `--hard` 等参数时，仅当作用于破坏型操作（如 `push --force`、`reset --hard`、`checkout -- <文件>`）才触发禁止 / 确认；纯只读检索即使带参数（如 `git log --format=...`）仍属安全。
