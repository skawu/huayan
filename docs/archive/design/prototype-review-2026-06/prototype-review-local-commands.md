# 原型复刻本地验证命令

## 1. 检出分支

```bash
git fetch origin
git checkout feature/prototype-entry-793
```

## 2. 构建

```bash
cmake -B build \
  -DCMAKE_BUILD_TYPE=Release \
  -DHUAYAN_BUILD_CORE=ON \
  -DHUAYAN_BUILD_GATEWAYS=ON \
  -DHUAYAN_BUILD_REALTIME=OFF \
  -DHUAYAN_BUILD_PROJECT_MGMT=OFF \
  -DHUAYAN_BUILD_MODBUS=OFF \
  -DHUAYAN_BUILD_MQTT=OFF \
  -DHUAYAN_BUILD_TESTS=ON

cmake --build build --config Release --parallel
```

## 3. 测试

```bash
ctest --test-dir build -C Release --output-on-failure
```

## 4. 原型入口

建议在本地 Qt 环境加载：

```text
qrc:/designer/qml/app/HyPrototypeReviewApp.qml
```

该入口用于查看：

- 设备模型编辑器
- 点表导入与字段映射
- 绑定与动作编辑器
- Runtime 总览

## 5. 审核输出

建议截图输出：

```text
prototype-review-device-model.png
prototype-review-point-import.png
prototype-review-binding-action.png
prototype-review-runtime-overview.png
```

并与确认原型图逐页对比。
