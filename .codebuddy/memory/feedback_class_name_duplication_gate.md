---
name: C++ class/struct 同名门禁 script-test_class_name_duplication
description: 新增 C++ 测试/源文件定义 struct/class 需避开既有同名（尤其 struct Case），否则触发 class-name 重复门禁 R1/R2
type: feedback
---

`cmake/scripts/tests/test_class_name_duplication.cmake` 扫描 `apps/**` 下 `.cpp/.h` 的
`class`/`struct` 定义，与基线 `class-name-duplication-baseline.txt` 比对：同名定义数≥2 的集合
与基线不一致即 FAIL（R1=新增同名类未登记；R2=已登记同名类定义数增长）。

**Why:** 2026-10-27 新增 `tst_runtime_widget_freshness.cpp` 时，内部 `struct Case` 与既有
`tst_runtime_statusbar.cpp` 的 `struct Case` 同名→`Case` 计数越过基线阈值→门禁 FAIL，verify 红。
**How to apply:** 写新的 C++ 测试/源文件时，局部 `struct`/`class`（哪怕在匿名 namespace 内、脚本
不识别匿名 ns）**必须用唯一名**（如 `FreshnessCase`），不要复用 `Case`/常见名；改完跑
`build.cmd verify`（boundary 含该门禁）确认。注意脚本把匿名 namespace 内的 struct 当作 global 处理。
