# 原型复刻静态检查说明

## 检查对象

本分支新增以下 QML 原型组件：

- DesignerDeviceModelPrototype.qml
- DesignerPointImportPrototype.qml
- DesignerBindingActionPrototype.qml
- HyRuntimeOverviewPrototype.qml

## 静态检查结论

1. 已新增 QML 文件。
2. 已更新 `resources.qrc`，将新增 QML 文件纳入资源登记。
3. 所有新增组件均以静态高保真原型为目标，不接入真实业务服务。
4. 未新增第三方依赖。
5. 未修改 CMakeLists.txt。

## 未完成验证

当前执行环境为 GitHub contents API 远程提交，未执行以下本地命令：

```bash
python tools/ai-governance/check_text_encoding.py
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
```

需要在本地或 CI 中完成构建与 QML 运行验证。
