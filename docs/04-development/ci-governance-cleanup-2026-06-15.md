# GitHub CI/CD 治理记录（2026-06-15）

## 背景

GitHub Actions 中存在多条无效或低价值流水线，尤其是 dry-run 型治理流水线和缺少外部密钥的通知流水线，容易造成失败噪音，干扰真正需要修复的构建问题。

## 本次治理目标

1. 保留必要的 PR / main 验证入口。
2. 修复路径分类错误，避免 docs / governance 变更误跑完整 Qt 构建。
3. 将 dry-run 型治理任务改为手动触发。
4. 没有配置外部通知密钥时，通知类 workflow 跳过并成功退出，不再制造红叉。
5. 保留 Windows 全量构建能力，但改为 release/deploy 或手动 full matrix 场景触发。
6. 文本编码检查只保留一个独立门禁入口，避免主 CI 与 Text Encoding Check 重复执行。
7. Owner Gate 通知只对显式 Owner Gate 标签或手动触发响应，避免后续配置 webhook 后产生通知噪音。

## 已调整 workflow

| 文件 | 调整内容 |
|---|---|
| `.github/workflows/ci.yml` | 简化为 `classify` + `light-check` + Linux 构建 + 手动/发布 Windows 构建；修复变更文件输出字段错误；移除重复文本编码检查。 |
| `.github/workflows/text-encoding-check.yml` | 作为唯一文本编码门禁；PR 只检查变更文本文件；手动触发支持 `scope=changed/full`。 |
| `.github/workflows/ai-governance-check.yml` | 仅对 AI/Agent 分支、bot actor 或带 `ai-governance-required` 标签的 PR 强制检查治理字段。 |
| `.github/workflows/ai-branch-lifecycle.yml` | 移除定时触发，保留手动触发。 |
| `.github/workflows/ai-baseline-snapshot.yml` | 移除每日定时触发，保留手动触发，并去除 BOM。 |
| `.github/workflows/ai-post-merge-sync.yml` | 移除 PR merged 自动触发，保留手动 dry-run，并去除 BOM。 |
| `.github/workflows/project-state-sync.yml` | 移除每日定时触发，保留手动触发。 |
| `.github/workflows/owner-gate-wecom-notify.yml` | 未配置 WeCom webhook 时成功跳过；配置 webhook 后也只对 Owner Gate 标签或手动触发响应。 |

## 后续规则

- 日常 PR：只跑轻量检查；涉及 C++ / CMake / QML / Runtime / Designer / tests 时跑 Linux 构建与测试。
- Windows 构建：仅 release/deploy 变更或手动 `workflow_dispatch` 选择 `full_matrix=true` 时执行。
- 文本编码检查：由独立 `Text Encoding Check` 负责；PR 默认只检查变更文本文件；全仓检查必须手动选择 `scope=full`。
- dry-run 治理任务：不再定时消耗 Actions 配额。
- 通知任务：外部 webhook 未配置时不视为失败；配置后也只对 Owner Gate 标签或手动触发通知。

## 仍需人工确认

- GitHub Branch Protection 中如果把旧 job 名称设成 required check，需要同步调整到新的 job 名称。
- 如果后续确实需要每日项目状态快照，应在确认脚本稳定、输出有实际消费方后再恢复 schedule。
