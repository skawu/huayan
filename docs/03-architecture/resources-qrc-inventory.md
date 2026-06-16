# Huayan resources.qrc 资源清单与分组策略

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-06-16
> Issue: #713, #693, #687

## 1. 目标

本文记录 `resources.qrc` 第一阶段审计结果，并给出 Designer、Runtime、shared UI、shared assets、examples 和 legacy candidates 的分组策略。

本阶段只输出资源清单和最小分组策略，不切换 Runtime / Designer 构建入口，不删除 QML 文件，不拆分现有 `resources.qrc`。

## 2. 当前结论

`resources.qrc` 当前是全局混合入口，至少包含以下类别：

| 类别 | 当前路径特征 | 当前状态 | 后续目标 |
|---|---|---|---|
| Designer QML | `designer/qml/...` | current | 迁移到 Designer 专属 qrc |
| Runtime QML | `runtime/qml/...` | current | 迁移到 Runtime 专属 qrc |
| Runtime templates | `runtime/templates/...` | current | Runtime package 或 template package 独立管理 |
| Shared icons/assets | `shared/resources/...` | current | 迁移到 shared assets qrc |
| Shared UI QML | `shared/qml/...` | current | 迁移到 shared UI qrc |
| SceneGraph legacy | `src/SceneGraph/...` | migration-candidate | 需确认是否仍被 Runtime 使用 |
| Industry examples | `examples/projects/industry/...` | current examples | 不应默认进入 Runtime 主资源 |
| V1 examples | `examples/projects/v1/...` | current examples | 不应默认进入 Runtime 主资源 |
| Design docs | `docs/06-design/...` | questionable | 不建议进入 Runtime / Designer qrc |

## 3. 已识别风险

### 3.1 Runtime 主资源与 examples 耦合

`examples/projects/industry/...` 和 `examples/projects/v1/...` 当前进入全局 `resources.qrc`。这会导致 Runtime 主程序与示例工程、行业模板强耦合。

后续应将 examples 资源改为：

1. demo profile 显式启用；或
2. 运行包导出流程复制；或
3. RuntimePackage 按工程引用动态加载。

### 3.2 Designer 与 Runtime 资源共用同一个 qrc

Designer QML 和 Runtime QML 当前共用同一个 `resources.qrc`，导致两个应用的资源边界不清晰。后续应拆分为：

```text
designer/resources.qrc
runtime/resources.qrc
ui/shared-qml/resources.qrc
ui/resources/assets.qrc
examples/resources.qrc
```

上述路径是目标方向，不要求一次性创建全部目录。

### 3.3 可疑格式问题

当前 `resources.qrc` 中存在可疑格式问题：

1. 文件开头包含 BOM 标记。
2. 存在乱码注释，应恢复为可读中文或英文。
3. 存在一行内串联两个 `<file>` 标签的情况，后续拆分前应先修复格式。
4. 文件末尾存在 `</qresource>` 与 `<file>` 在同一行的情况，后续拆分前应先格式化。

这些问题不在本阶段直接修复，避免在清单 PR 中改变构建行为。

## 4. 建议分组

### 4.1 Designer qrc

候选内容：

```text
designer/qml/app/
designer/qml/components/
designer/qml/dialogs/
designer/qml/canvas/
designer/qml/online/
designer/qml/ai/
designer/qml/integration/
```

### 4.2 Runtime qrc

候选内容：

```text
runtime/qml/app/
runtime/qml/theme/
runtime/qml/dashboard/
runtime/qml/alarm/
runtime/qml/components/
runtime/templates/
```

### 4.3 Shared UI qrc

候选内容：

```text
shared/qml/theme/
shared/qml/components/
```

### 4.4 Shared assets qrc

候选内容：

```text
shared/resources/icons/
shared/resources/devices/
shared/resources/process/
shared/resources/placeholders/
shared/resources/backgrounds/
```

### 4.5 Examples qrc

候选内容：

```text
examples/projects/industry/
examples/projects/v1/
```

规则：examples 不应默认进入 Runtime 主 qrc。

### 4.6 Legacy candidates

候选内容：

```text
src/SceneGraph/
docs/06-design/industrial-asset-guidelines.md
```

处理规则：先确认引用关系，再决定迁移、归档或从 qrc 移除。

## 5. 后续 PR 顺序

建议分 5 个后续 PR：

1. 格式修复 PR：修复 BOM、乱码注释、一行多标签和末尾标签格式。
2. Shared assets qrc PR：先拆图标、设备、背景、占位资源。
3. Shared UI qrc PR：拆 shared QML 组件。
4. Designer / Runtime qrc PR：拆 Designer 与 Runtime 主资源。
5. Examples qrc PR：将 examples 从 Runtime 主资源中移出，改为 demo profile 或运行包导出流程。

## 6. 验证要求

只改文档时执行：

```bash
python tools/ai-governance/check_text_encoding.py
```

任何 qrc 改动必须执行：

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
python tools/validation/validate_v0_1.py --build-dir build
```

并补充 Designer / Runtime 启动 smoke 记录。

## 7. 本轮不做范围

- 不拆分现有 `resources.qrc`。
- 不删除 QML 文件。
- 不改变 Runtime 当前入口。
- 不改变 Designer 当前入口。
- 不改变 examples 打包逻辑。
