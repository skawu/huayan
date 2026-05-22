# VSCode + CMake Tools 本地工作流（V1）

## 1. 定位

本流程是华颜 V1 在本地开发中的基础可靠路径，优先级高于手工命令拼接。

## 2. 环境前提

- VSCode
- CMake Tools 扩展
- 可被 CMake Tools 探测的 Qt Kit（Qt 6.8.3 + MinGW 13.1.0）

## 3. 标准操作

在 VSCode 中按 `Ctrl+Shift+P`，执行：

1. `CMake: 配置`
2. `CMake: 生成`
3. `CMake: 安装`
4. `CMake: 清理`

## 4. 目录约束

- 构建目录固定为顶层 `build/`
- install 输出由 `cmake --install build` 产生
- 验证与交付脚本默认消费 install 后目录

## 5. 与脚本体系关系

- IDE 工作流：面向日常开发、快速迭代
- 脚本工作流：面向 smoke/regression/pipeline/package 的自动化验收

建议开发者先用 VSCode 跑通，再用脚本做批量验收。
