# 华颜 V1.0.0.0 模型执行规则

## 1. 面向不同模型/IDE 执行者的统一规则

### 1.1 构建命令统一
- **唯一推荐构建入口**：`tools/product/Invoke-V1Build.ps1`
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
   powershell -ExecutionPolicy Bypass -File tools/product/Invoke-V1Build.ps1
   ```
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
powershell -ExecutionPolicy Bypass -File tools/validation/smoke/Invoke-RuntimeSmoke.ps1 -InstallRoot build/install -ProjectPath examples/projects/v1/huayan-v1-baseline.huayan.json

# 回归测试
powershell -ExecutionPolicy Bypass -File tools/validation/regression/Invoke-V1SampleProjects.ps1 -InstallRoot build/install
powershell -ExecutionPolicy Bypass -File tools/validation/regression/Invoke-V1RuntimeDataBridgeCheck.ps1
powershell -ExecutionPolicy Bypass -File tools/validation/regression/Invoke-V1ScenarioEditLoop.ps1

# 资源与编码检查
powershell -ExecutionPolicy Bypass -File tools/validation/regression/Invoke-V1ResourceAssetsCheck.ps1
powershell -ExecutionPolicy Bypass -File tools/validation/Invoke-EncodingCheck.ps1

# 产品流水线
powershell -ExecutionPolicy Bypass -File tools/product/Invoke-ProductPipeline.ps1 -BuildDir build -ProjectPath examples/projects/v1/huayan-v1-baseline.huayan.json
```

## 3. 任务最终报告要求

### 3.1 必须包含内容
1. **最终 SHA**：完整 40 位 Git commit SHA
2. **commit 列表**：本轮所有 commit 信息
3. **构建结果**：`Invoke-V1Build.ps1` 执行结果
4. **Designer 验证**：`Invoke-DesignerSmoke.ps1` 结果
5. **Runtime 验证**：`Invoke-RuntimeSmoke.ps1` 结果
6. **Product pipeline**：`Invoke-ProductPipeline.ps1` 结果
7. **Git 状态**：`git status --short --branch` 输出

### 3.2 报告格式
```
1. 新 commit SHA
2. 本轮一句话结论
3. 本轮 commit 列表
4. 静态检查是否通过
5. Runtime 验证是否通过
6. Designer 验证是否通过
7. 当前还差什么（最多 3 条）
8. 是否可进入下一轮
9. 构建层验证结果
10. 运行层验证结果
11. 交付层验证结果
12. git status 输出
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
- **所有提交者**：确保构建通过 `Invoke-V1Build.ps1`
- **所有验证者**：确保完整执行验证链
- **GitHub Issue #14**：本规则用于关闭 #14 工程治理问题

---

**注意**：本规则自 V1.0.0.0 起生效，后续版本如有变更将同步更新。
