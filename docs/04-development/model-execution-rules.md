# 华颜 V1.0.0.0 模型执行规则

> ⚠️ 兼容性说明：本文为 `docs/04-development/` 遗留执行规则快照，非 canonical 事实源。构建体系以 `docs/zh-CN/05-软件设计/构建系统设计.md` 与 `docs/zh-CN/07-开发指南/统一构建使用指南.md` 为准；唯一公开入口为 `build.cmd`（Linux/macOS 等价入口 `python3 tools/build/huayan_build.py`）。

## 1. 面向不同模型/IDE 执行者的统一规则

### 1.1 构建命令统一
- **唯一公开构建入口**：`build.cmd`（Windows 唯一公开入口）；Linux / macOS 等价调用为 `python3 tools/build/huayan_build.py`（非独立公开入口，`build.sh` 已退役）。两者均转发到 `tools/build/huayan_build.py`
- **固定构建链**：Qt 6.8.3 + MinGW 13.1.0 + Ninja + CMake
- **固定路径**：`C:/Qt/6.8.3/mingw_64`
- **构建目录**：顶层 `build/`，禁止子构建目录

### 1.2 禁止命令
- ❌ `cmake ..`
- ❌ `make`
- ❌ `nmake`
- ❌ Visual Studio 生成器
- ❌ 子构建目录

### 1.3 环境要求
- CMake 3.25+
- Ninja 1.11+
- Qt 6.8.3 MinGW 套件
- MinGW 13.1.0 编译器

## 2. 执行流程规范

### 2.1 任务执行前
1. 阅读本文件
2. 检查环境：
   - `cmake --version`
   - `ninja --version`
   - `Test-Path "C:/Qt/6.8.3/mingw_64"`
   - `Test-Path "C:/Qt/Tools/mingw1310_64/bin/g++.exe"`
3. 确保 Git 仓库干净：`git status --short --branch`

### 2.2 构建执行
1. **推荐方式**：
   ```powershell
   build.cmd dev --recipe dev
   ```
   或 Linux / macOS 下 `python3 tools/build/huayan_build.py dev --recipe dev`；CI 使用 `python3 tools/build/huayan_build.py ci --recipe ci-linux-gcc`（Linux）/ `build.cmd ci --recipe ci-windows-msvc`（Windows）/ `build.cmd ci --recipe ci-windows-mingw`（Windows MinGW）。
2. **备选方式**（仅用于调试）：
   - VSCode + CMake Tools：
     - CMake: 清理
     - CMake: 配置
     - CMake: 生成
     - CMake: 安装

### 2.3 验证执行
执行完整验证链：
```powershell
# Smoke 测试
powershell -ExecutionPolicy Bypass -File tools/validation/smoke/Invoke-DesignerSmoke.ps1 -InstallRoot build/install
powershell -ExecutionPolicy Bypass -File tools/validation/smoke/Invoke-RuntimeSmoke.ps1 -InstallRoot build/install -ProjectPath examples/projects/v1/huayan-v1-baseline.hy

# 回归测试
powershell -ExecutionPolicy Bypass -File tools/validation/regression/Invoke-V1SampleProjects.ps1 -InstallRoot build/install
powershell -ExecutionPolicy Bypass -File tools/validation/regression/Invoke-V1RuntimeDataBridgeCheck.ps1
powershell -ExecutionPolicy Bypass -File tools/validation/regression/Invoke-V1ScenarioEditLoop.ps1

# Windows 部署布局检查
powershell -ExecutionPolicy Bypass -File tools/validation/regression/Invoke-WindowsDeployLayoutCheck.ps1 -InstallRoot build/install -PackageRoot build

# 资源与编码检查
powershell -ExecutionPolicy Bypass -File tools/validation/regression/Invoke-V1ResourceAssetsCheck.ps1
python tools/ai-governance/check_text_encoding.py docs/ examples/ tools/

# 产品流水线（统一入口）
build.cmd release --recipe release
```

## 2.4 分支与 PR 规则
1. 执行任务前必须确认当前分支：`git branch --show-current`。
2. 非明确要求不要直接 push main。
3. 日常开发必须优先使用分支，分支命名规范见 `docs/04-development/branch-and-pr-workflow.md`。
4. 每个分支必须关联 GitHub Issue。
5. PR 合并前必须给出完整验证链结果。
6. 禁止无 Issue 的大规模变更。
7. 禁止一个 PR 混入无关改动。
8. 多模型并行开发时，每个任务独立分支。
9. main 只接受通过验证的合并。
10. 如果任务被明确授权直接推 main，最终报告必须说明原因。

### 2.5 截图规则
1. 自动化 smoke / regression 测试默认不生成截图。
2. 截图只允许通过显式参数 `-CaptureScreenshot` 生成。
3. 截图必须只包含产品窗口内容，不得包含桌面、IDE、本机路径、用户名、终端命令、个人信息或无关窗口。
4. 不合格截图不得入库。
5. 详细规则见 `docs/07-release/screenshot-and-visual-evidence-policy.md`。

## 3. 任务最终报告要求

### 3.1 必须包含内容
1. **最终 SHA**：完整 40 位 Git commit SHA
2. **commit 列表**：本轮所有 commit 信息
3. **构建结果**：`build.cmd dev --recipe dev`（或对应 CI recipe）执行结果
4. **Designer 验证**：`Invoke-DesignerSmoke.ps1` 结果
5. **Runtime 验证**：`Invoke-RuntimeSmoke.ps1` 结果
6. **Product pipeline**：`build.cmd release --recipe release` 结果
7. **Git 状态**：`git status --short --branch` 输出

### 3.2 报告格式
```
1. 新 commit SHA（完整 40 位，合法十六进制）
2. 本轮一句话结论
3. 本轮 commit 列表
4. 静态检查是否通过
5. Runtime 验证是否通过
6. Designer 验证是否通过
7. 当前还差什么（最多 3 条）
8. 是否可进入下一轮
9. License 口径如何修正
10. Windows install/package 启动路径如何强验收
11. branch-and-pr-workflow.md 落了什么
12. screenshot-and-visual-evidence-policy.md 落了什么
13. 自动化测试是否仍会默认截图
14. 本轮创建或建议了哪些 GitHub Issue
15. 构建层验证结果是什么
16. 运行层验证结果是什么
17. 交付层验证结果是什么
18. git status --short --branch 的最终实际输出是什么
```

## 4. 常见问题处理

### 4.1 找不到构建工具
- **cmake/ninja**：添加到系统 PATH 或使用完整路径
- **Qt 套件**：确保安装了 Qt 6.8.3 MinGW 版本
- **MinGW 编译器**：确保安装了 MinGW 13.1.0 工具链

### 4.2 构建失败
- 检查环境变量：`PATH` 和 `CMAKE_PREFIX_PATH`
- 检查构建目录：确保顶层 `build/` 目录不存在或为空
- 检查 Qt 路径：确保 `C:/Qt/6.8.3/mingw_64` 存在

### 4.3 验证失败
- 检查安装目录：`build/install` 是否存在
- 检查可执行文件：`build/install/bin/SCADADesigner.exe` 和 `build/install/bin/SCADARuntime.exe`
- 检查 QML 目录：`build/install/qml` 是否存在

## 5. 禁止行为

1. ❌ 自行猜测构建命令
2. ❌ 随意切换生成器
3. ❌ 把“找不到 Visual Studio”当成项目失败
4. ❌ 使用子构建目录
5. ❌ 混用 make/nmake 与 Ninja
6. ❌ 跳过验证步骤

## 6. 责任与要求

- **所有模型执行者**：执行任务前必须阅读本文件
- **所有提交者**：确保构建通过 `build.cmd dev --recipe dev`（或对应 CI recipe）
- **所有验证者**：确保完整执行验证链
- **GitHub Issue #14**：本规则用于关闭 #14 工程治理问题

## 7. DeepSeek / Trae 并行执行边界

- DeepSeek 负责 main 主线集成、P0 发布阻断、完整验证链、可视化启动、Product pipeline、PR 合并审查。
- Trae 负责功能分支、文档分支、低风险任务。
- Trae 不允许直接 push main。
- Trae 分支完成只代表功能分支完成，不代表可合并 main。
- PR 创建完成不代表 Issue 可关闭。
- Issue 关闭必须由负责人从 GitHub 审查后决定。
- 任务下发必须明确：执行模型、分支名、关联 Issue、目标版本、是否允许直接推 main、最低验证要求。
- 目标版本必须使用四级格式，例如 V1.0.0.0。
- main 合并前必须由 DeepSeek 或主线集成任务执行完整验证。

---

**注意**：本规则自 V1.0.0.0 起生效，后续版本如有变更将同步更新。
