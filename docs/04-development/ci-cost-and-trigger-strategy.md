# CI 成本与触发策略

> Status: canonical
> Maintainer: Project Owner
> Last updated: 2026-05-18
> 关联：#236 当前队列规则、#266 发布门槛、#278 本地 Owner Gate 通知

## 1. 当前问题

- GitHub Actions 额度不足，完整 CI 构建消耗过大。
- 文档/治理变更触发完整 CMake + CTest 构建，浪费额度。
- CI failure 无法快速区分代码失败、环境失败、额度失败或治理脚本失败。

## 2. 变更分类

| 类别 | 说明 | 示例 |
|------|------|------|
| docs | Markdown / 文档变更 | README、architecture docs |
| governance | 治理脚本 / workflow 变更 | workflow yml、AI 脚本 |
| code-cpp | C++ 代码变更 | shared/、runtime/、designer/ |
| code-qml | QML 变更 | qml 文件 |
| code-only | 仅文档或治理变更（无代码） | .md / .yml 非业务路径 |
| third-party | 第三方依赖变更 | libmodbus、CMake 配置 |

## 3. 触发策略

| 变更类型 | 门禁要求 | 完整构建 | 说明 |
|----------|----------|----------|------|
| 文档（.md） | text encoding + diff check | 不触发 | 轻量门禁即可 |
| 治理脚本（.yml / .py） | dry-run + syntax check | 不触发 | workflow_dispatch 验证 |
| workflow 变更 | 优先 workflow_dispatch | 不默认全量 | 手动触发验证 |
| C++ 代码 | text encoding + local build | Actions 可用时触发 | 本地 ctest 主路径 |
| QML 代码 | text encoding | Actions 可用时触发 | 本地验证优先 |
| third_party / CMake | text encoding + local build | ✅ 必须完整构建 | 依赖变更需全量验证 |
| 混合变更 | 按最高类别 | 按最高类别 | 包含代码则触发构建 |

## 4. CI failure 分类

| 分类 | 判断依据 | 处理 |
|------|----------|------|
| 代码失败 | 本地可复现 | 返工，不合并 |
| 环境失败 | 本地可构建 | 重试 CI 或人工复核 |
| 额度失败 | GitHub 返回额度耗尽 | 停止 rerun，本地验证后人工复核 |
| 治理脚本失败 | 脚本逻辑错误 | 修复后重试 |
| 路径分类失败 | 门禁误判变更类型 | 调整触发路径分类 |

## 5. Actions 不可用时的人工复核门禁

当 GitHub Actions 额度耗尽时，PR 合并按以下规则执行：

1. **文档 / 治理变更**：本地验证 + 人工复核即可合并，无需 CI 补跑。
2. **C++ / QML 代码变更**：必须本地完成 build + ctest（`cmake -B build && cmake --build build --parallel && ctest --output-on-failure`），并在 PR body 或 comment 回写验证结果。
3. **third_party / CMake 变更**：必须本地完成 build + ctest + 安装验证，并在 PR comment 回写。
4. **合并后补跑**：CI 额度恢复后，人工触发 workflow_dispatch 补跑完整构建验证。
5. **拒绝合并**：如本地验证无法复现、结果不完整、未回写验证命令和结果，Project Owner 代理应拒绝合并。

## 6. 关联 Workflow

| Workflow | 当前触发 | 建议优化 |
|----------|----------|----------|
| AI Governance Check | PR 事件 | 保持，轻量，必过 |
| Text Encoding Check | PR 事件 | 保持，轻量，必过 |
| CI (build + test) | PR 事件 | 按变更类型分类触发 |
| AI PR Batch Review | 手动 | 保持 manual |
| Project State Sync | 定时 | 额度不足时可降低频率 |

## 7. 关联 Issue

- #236 当前队列规则
- #247 WBS 总索引
- #266 V0.1.0.0 发布门槛
- #270 CI 治理专项
- #278 本地 Owner Gate 通知路径
