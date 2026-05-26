# repo-cartographer（仓库制图）

## 用途
生成项目代码地图，涵盖 Designer、Runtime、shared/core、docs、tests、CMake、qrc、QML 关系。

## 执行步骤
1. 扫描仓库目录结构。
2. 识别关键目录：runtime/、designer/、shared/core/、docs/、.agents/、tests/。
3. 梳理 CMakeLists.txt 与 target 关系。
4. 梳理 resources.qrc 与 QML 文件关系。
5. 输出代码地图。

## 输出
```markdown
## 仓库代码地图
### 目录结构
### CMake target 关系
### QML / qrc 关系
### 模块依赖
```

## 注意
- .agents/skills/（共享 AI 技能）与 .opencode/skills/（OpenCode 技能）需区分。
- docs/ 是规范文档源。
