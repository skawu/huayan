# Designer 原型工程截图

本目录存放 HyPrototypeReviewApp 各页面截图。

## 截图说明

截图需在具备图形显示环境的机器上采集。当前环境为 headless 构建环境，无 X11/Wayland 支持。

## 采集命令（在显示环境执行）

```bash
# 启动原型审查应用
./build/bin/HuayanPrototypeReview &

# 切换到对应 Tab 后截取窗口画面
# Linux: gnome-screenshot -w 或 flameshot gui
# Windows: Snipping Tool 或 ShareX

# 保存到本目录
```

## 页面列表

| Tab | 页面 | 文件名 |
|-----|------|--------|
| 1 | 设计器总览 | designer-overview.png |
| 2 | 设备模型编辑器 | designer-device-model.png |
| 3 | 点表导入映射 | designer-point-import.png |
| 4 | 绑定与动作编辑器 | designer-binding-action.png |
| 5 | 设备库 | designer-device-library.png |
| 6 | 绑定动作编辑器 | designer-binding-action-editor.png |
| 7 | 模板市场 | designer-template-market.png |

## 构建验证

- 构建: 0 errors
- 测试: 38/38 passed
- 应用启动: Prototype review window shown (offscreen mode)
