---
name: 堆叠/并行 PR 合并的 CMake 测试目标冲突
description: 多个 PR 各自向同一 CMake endif() 区段加 CTest 目标块时，顺序合并会三方冲突；解决=后合的分支 rebase 到 develop 并保留两个目标块
type: feedback
---

当多个（堆叠或并行）PR 各自向 **同一个 `CMakeLists.txt` 的同一 `endif()`/尾部区段** 添加一个 CTest 目标块（如 `qt_add_executable`+`add_test`）时，先合并的 PR 已进入 develop，后合并的 PR 与 develop 在该区段三方合并会报 `merge conflicts`。

**Why:** #1177 阶段② 中 #3037（runtime-widget-freshness 测试块）先合入 develop，随后 #3040（runtime-action-button 测试块）直接 `gh pr merge` 时报 "Pull Request has merge conflicts"——两者都向 `apps/runtime/CMakeLists.txt` 的 statusbar 块之后插入相邻目标块，GitHub 三方合并无法自动取舍。

**How to apply:** 顺序合并多个在同一 CMake 区段加测试目标的 PR 时，对后合并的分支先 `git rebase origin/develop`（或 `rebase --onto`），在冲突区**手动保留两个（全部）测试目标块**再继续 rebase，然后 force-push 并 `gh pr edit <n> --base develop` + `gh pr merge --squash`。不要用 GitHub 网页 merge 按钮硬合（会失败）。单 PR 内新增目标块无此问题。
