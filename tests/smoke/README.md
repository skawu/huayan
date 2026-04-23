# Smoke 基线

这里放当前结构下最小可执行的 smoke 基线入口。

当前入口：

- `Invoke-MinimalBaseline.ps1`

该脚本会串起：

1. Designer smoke
2. Runtime smoke
3. Runtime 加载正式 V1 样例

后续如引入更正式的测试框架，仍以这里作为最外层回归入口之一。
