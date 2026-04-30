# PR-CL: 真实可视化启动验收 + Qt 运行库部署完整性修复 — 验证报告

## 元数据

| 字段 | 值 |
|------|-----|
| **分支** | `fix/validation-p3-cleanup` |
| **基分支** | `main` (6662c4f) |
| **构建链** | Qt 6.8.3 + MinGW 13.1.0 + Ninja |
| **验证环境** | Windows 11 专业版 (GUI) |
| **验证时间** | 2026-04-30 07:49 ~ 07:52 CST |
| **报告版本** | v1.0 |

---

## 修复清单

### #45 — VisualStartupCheck 汇总统计显示 0/0 passed

**根因**: 第 638 行 `$_.Passed -ne "skip"` 中，PowerShell 将字符串 `"skip"` 隐式转换为布尔值 `$true`，导致 `$true -ne $true` 为 `$false`，所有项被过滤。

**修复**: `-ne "skip"` → `-is [bool]`，第 644-645 行状态判断同步修复。

**涉及文件**: `tools/validation/visual/Invoke-VisualStartupCheck.ps1`

### #46 — ProductPipeline PackageCheck 不应假设 ZIP 解压后必有顶层子目录

**根因**: 第 170 行 `Get-ChildItem -Path $checkRoot -Directory | Select-Object -First 1` 期望 ZIP 解压后有一个顶层子目录，但 `Compress-Archive -Path "$dir\*"` 解压后内容直接在根目录。

**修复**: 先检查是否有顶层子目录且包含 `bin/`，若无则直接使用 `$checkRoot`（如果它包含 `bin/`）。

**涉及文件**:
- `tools/product/Invoke-ProductPipeline.ps1`（PackageCheck 逻辑）
- `tools/validation/visual/Invoke-VisualStartupCheck.ps1`（package 端 ZIP 解压逻辑）

### #23 — headless 策略明确

**策略**:
1. ProductPipeline 添加 `Test-IsHeadless` 函数，检测 `QT_QPA_PLATFORM=offscreen` 和 SessionId=0
2. Summary 输出添加 `IsHeadless` 字段（true/false）
3. VisualStartupCheck 已有 headless 检测：headless 时输出 `[VisualCheckSkippedDueToHeadless]` 且不 throw
4. headless 下可视化检查明确 SKIP 而非挂起，JSON 输出 `Passed: false` + `Headless: true`

**涉及文件**: `tools/product/Invoke-ProductPipeline.ps1`

---

## 验证结果

### 1. Invoke-ProductPipeline.ps1（产品流水线）

| 检查项 | 结果 |
|--------|------|
| configure | ✅ |
| build | ✅ |
| install | ✅ |
| DeployCheck (5/5) | ✅ HasDesignerExe, HasRuntimeExe, HasQtConf, HasQmlRoot, HasPlatformPlugin |
| DesignerSmoke | ✅ AliveAfterWait=true |
| RuntimeSmoke | ✅ AliveAfterWait=true |
| Regression | ✅ DesignerCompleted=true, RuntimeAlive=true |
| V1Samples (6/6) | ✅ Passed=true |
| EncodingCheck (56/56) | ✅ Passed=true |
| PackageGenerated | ✅ |
| **PackageCheck (11/11)** | **✅ Checked=true, 全部通过** |
| IsHeadless | false |
| **Pipeline 总体** | **✅ PASS** |

### 2. Invoke-VisualStartupCheck.ps1（可视化启动验收）

| 检查项 | 结果 |
|--------|------|
| install/Designer | ✅ PASS (Handle=43981358, 4.4s) |
| install/Runtime (--project) | ✅ PASS (Handle=12257730, 0.4s) |
| install/Runtime (no-arg) | ✅ PASS (Handle=14623010, 0.9s) |
| package/Designer | ✅ PASS (Handle=4524884, 6.0s) |
| package/Runtime (--project) | ✅ PASS (Handle=1707658, 0.7s) |
| package/Runtime (no-arg) | ✅ PASS (Handle=25566680, 0.4s) |
| **汇总** | **✅ 6/6 PASS**（不再是 0/0） |

### 3. Invoke-WindowsDeployLayoutCheck.ps1（部署布局检查）

| 端 | 结果 |
|----|------|
| install (11项) | ✅ 11/11 PASS |
| package (11项) | ✅ 11/11 PASS |
| **总计** | **✅ 22/22 PASS** |

### 4. Invoke-EncodingCheck.ps1（编码检查）

| 检查项 | 结果 |
|--------|------|
| 文件数 | 56 |
| **总体** | **✅ PASS** |

---

## 文件变更

| 文件 | 变更类型 | 说明 |
|------|----------|------|
| `tools/validation/visual/Invoke-VisualStartupCheck.ps1` | 修改 | #45 修复（汇总逻辑）+ #46 修复（ZIP 布局兼容） |
| `tools/product/Invoke-ProductPipeline.ps1` | 修改 | #46 修复（PackageCheck 布局兼容）+ #23 headless 检测 |
| `docs/archive/process/pr-cl-validation-report.md` | 新增 | 本验证报告 |

---

## 关闭建议

| Issue | 状态 | 说明 |
|-------|------|------|
| #45 | **已修复** | VisualStartupCheck 汇总统计 0/0 → 6/6 |
| #46 | **已修复** | PackageCheck 支持两种 ZIP 解压布局 |
| #23 | **已明确** | ProductPipeline 添加 headless 检测，Summary 输出 IsHeadless 字段 |

---

## 验证结论

**VALIDATION-P3-CLEANUP 全部通过。** 所有 3 个 Issue 已修复/明确，4 项验证全部 PASS，git status clean（未跟踪文件已清理）。
