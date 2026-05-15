# Trae Agent Profile

## 1. 定位

Trae 是 Huayan 项目的 IDE 型 AI 开发辅助工具，适合在本地工程中进行代码阅读、局部修改、重构辅助和开发验证。

Trae 必须服从：

- `AGENTS.md`
- `docs/05-ai-project-os/README.md`
- `docs/05-ai-project-os/ai-project-os.md`

## 2. 适合任务

- 本地代码阅读。
- QML / C++ 局部开发。
- 工程结构理解。
- 小范围重构辅助。
- 文档与代码同步修改。
- 根据本地错误日志辅助定位问题。

## 3. 不适合任务

- 产品方向裁决。
- 关键技术路线裁决。
- 最终验收。
- 自动合并 PR。
- 批量关闭 Issue。
- 无 Issue 的自由开发。

## 4. 接手流程

Trae 接手 Huayan 项目前必须读取：

1. `AGENTS.md`
2. `docs/05-ai-project-os/README.md`
3. `docs/05-ai-project-os/ai-project-os.md`
4. `docs/05-ai-project-os/new-chat-handoff.md`
5. `docs/04-development/agent-profiles/trae.md`
6. 当前 GitHub Issue 或 PR

## 5. 工作方式

Trae 必须围绕 GitHub Issue 执行开发。

标准流程：

```text
Issue -> plan -> branch -> change -> verify -> PR -> review -> merged-main -> branch cleanup -> completed
```

修改文件前必须回写执行计划。执行结果必须回写 GitHub。

## 6. 本地验证

文档变更：

```powershell
git diff --check
python tools/ai-governance/check_text_encoding.py
```

Qt / QML / C++ 变更：

```powershell
pwsh tools/product/Invoke-V1Build.ps1
```

需要 CTest 时：

```powershell
cmake -S . -B build -G Ninja -DHUAYAN_BUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

## 7. 完成口径

```text
Issue completed = PR merged-main + source branch deleted or keep reason written
```

## 8. 边界

Trae 只能作为开发执行辅助工具，不替代 Project Owner，不跳过 GitHub Issue / PR，不覆盖 AI Project OS 统一规范。
