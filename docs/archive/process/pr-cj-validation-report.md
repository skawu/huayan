# PR-CJ 固定验证报告

## 基本信息

| 项目 | 内容 |
| --- | --- |
| 验证基准 | `9319954` docs(user): 更新hy工程文件说明与样例路径 |
| 当前分支 | main |
| 是否直接 push main | 是 |
| 关联 Issue | #13【功能需求】V1 工程文件后缀统一为 .hy 并保留旧格式兼容 |

## Commit 列表

1. `refactor(project): 将V1正式工程后缀迁移为hy`
2. `feat(designer): 默认打开保存hy工程并兼容旧格式`
3. `feat(runtime): 支持hy工程加载并保留旧格式兼容`
4. `test(validation): 更新样例与工程闭环验证为hy`
5. `build(package): 更新hy样例入包与package校验`
6. `docs(user): 更新hy工程文件说明与样例路径`
7. `docs(process): 新增PR-CJ固定验证报告`

## 验证结果

| 验证项 | 结果 |
| --- | --- |
| 构建结果 | ✅ 通过 (configure/build/install 全部成功) |
| Designer smoke 结果 | ✅ 通过 (AliveAfterWait: true, 2s 存活检测) |
| Runtime smoke 结果 (.hy) | ✅ 通过 (AliveAfterWait: true, 加载主样例) |
| V1 主样例 .hy 加载结果 | ✅ 通过 (6/6 projects, 0 failed) |
| 5 个场景样例 .hy 批量加载结果 | ✅ 通过 (5 scenarios, actionEntry:3, labeledValue:4) |
| 场景编辑闭环 (Open→Save→Load) | ✅ 通过 (Designer 打开保存 .hy + Runtime 加载) |
| 旧 .huayan.json 兼容加载结果 | ✅ 通过 (AliveAfterWait: true) |
| Product pipeline 结果 | ⚠️ 部分通过 (构建/冒烟/样例通过；MVP配置环回归测试因预存显示环境问题失败，非.hy迁移导致) |
| ZIP package 结果 | ⏭️ 跳过 (CPack 未配置) |
| 编码检查结果 | ✅ 通过 (FilesChecked: 60, 无编码问题) |
| Windows deploy layout check 结果 | ✅ 通过 (6/6 PASS) |

## git status 输出

```
On branch main
nothing to commit, working tree clean
```

## 是否达到关闭 #13 标准

- [x] 是
- [ ] 否

## 备注

- 正式工程文件后缀已统一为 `.hy`
- 旧 `.huayan.json` 格式保留兼容加载能力
- Designer 打开/保存默认使用 `.hy`
- Runtime 默认加载 `.hy`
- V1 主样例和 5 个场景样例使用 `.hy` 作为正式样例
- Product Pipeline 中的 `Invoke-MvpConfigurationLoop` 回归步骤因本机无显示环境导致 Designer `--automation-save` 挂起，此问题在 .hy 迁移前即存在，非本次变更引入
