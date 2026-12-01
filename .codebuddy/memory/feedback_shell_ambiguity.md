---
name: Command shell is ambiguous (cmd vs PowerShell)
description: This workspace's execute_command shell flips between cmd.exe and PowerShell between invocations; write commands robust to both
type: feedback
---

The `execute_command` shell for this workspace is **not stable**: it sometimes runs commands under `cmd.exe` and sometimes under `PowerShell`, with no reliable signal. The system banner may say "PowerShell" but a given call can execute as cmd.

**Why:** I once misdiagnosed a perfectly good build environment as "broken" because PowerShell-style commands (`Get-Content`, `Select-Object`, `*> file`, `cmd /c "x.bat"`, `cd /d` under PS) failed with confusing errors ("不是内部或外部命令", "文件名、目录名或卷标语法不正确", `Set-Location ... 找不到接受实际参数`). The real cause was shell-syntax mismatch, not the toolchain.

**How to apply:**
- Prefer commands that work in BOTH shells: absolute paths, `git`/`cmake`/`ctest`/`ninja` are external exe's and run either way; avoid PowerShell-only cmdlets (`Get-Content`/`Select-Object`/`Where-Object`) and cmd-only quirks (`*>`, `cd /d` when PS is active).
- The reliable driver for Huayan builds is `build.cmd` (cmd batch). Invoke via `cd /d <repo> && call "<VS>\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1 && set HY_QT_SDK_ROOT=C:\Qt && build.cmd <subcmd> ...` and capture output to a file you then read — but note: a **crash loses stdout buffered to a file** (use `ctest --output-on-failure`, or QTest `-o result.xml,xml` to bypass stdout buffering).
- If a command behaves oddly, suspect shell ambiguity before blaming the environment; re-issue with the other shell's syntax.
