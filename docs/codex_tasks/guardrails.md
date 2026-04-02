# Guardrails

This document is the standing execution constraint for Codex work in `huayan`.

本文档是 `huayan` 仓库内 Codex 执行任务时的长期约束。

## Architecture Constraints

1. Runtime must not depend on designer-only modules.
2. QML must not read or write project files directly.
3. All page definitions must be serializable to JSON.
4. All widgets must be registered through a metadata registry.
5. Property panels must be generated from metadata, not hand-written per widget.
6. Editing actions must move incrementally into a command-based system.
7. Service access must be abstracted behind interfaces.
8. Do not introduce temporary global singletons to bypass architecture boundaries.
9. Add the new skeleton first, then migrate old logic.
10. Each step must leave the project in a buildable state.

## 架构约束

1. Runtime 不得依赖设计器专用模块。
2. QML 不直接读写项目文件。
3. 所有页面定义必须可序列化为 JSON。
4. 所有组件必须通过元数据注册体系统一注册。
5. 属性面板必须基于 metadata 自动生成，而不是为单个组件手写。
6. 编辑动作必须逐步进入命令系统。
7. 服务访问必须通过接口抽象。
8. 不允许通过新增临时全局单例绕过架构边界。
9. 先新增骨架，再迁移旧逻辑。
10. 每一步都必须保持项目可构建。

## Code Constraints

1. Prefer C++ for models, services, serialization, and orchestration.
2. QML should focus on presentation and light interaction.
3. Avoid fragile relative include paths.
4. Avoid duplicating shared logic separately in Designer and Runtime.
5. Each PR should solve one problem class only.
6. Every new class should have a clear single responsibility.
7. Documentation must be updated in the same PR.

## 代码约束

1. 模型、服务、序列化和调度逻辑优先放在 C++。
2. QML 负责表现层和轻交互，不承载复杂工程模型。
3. 避免脆弱的相对 `#include` 路径。
4. 避免 Designer 和 Runtime 各自复制一套共享逻辑。
5. 每个 PR 只解决一类问题。
6. 所有新增类都要有清晰且单一的职责。
7. 每个阶段完成后同步更新文档。

## Delivery Constraints

1. Always list changed files.
2. Always describe how the result should be validated.
3. Always state unresolved issues or gaps.
4. Always recommend the next smallest follow-up step.

## 交付约束

1. 必须给出变更文件列表。
2. 必须给出验证方式。
3. 必须说明未解决问题或当前缺口。
4. 必须给出下一个最小建议步骤。

