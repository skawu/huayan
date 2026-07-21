> Status: canonical-draft
> History: 2026-06-06 created for V0.8.1.0 documentation supplementation
> Language: CN
> Pair: docs/04-development/extending-components_EN.md

# 扩展华颜组件指南

本文档介绍如何向华颜平台添加新的工业组件。涵盖 QML 组件、IEC 61499 功能块类型以及 SIFB 适配器的扩展路径。

## 1. 添加新的 QML 组件

华颜 Runtime 使用 QML 构建工业监控界面，组件分为三个层级：

| 层级 | 目录 | 用途 | 示例 |
|------|------|------|------|
| 基础组件 | `runtime/qml/components/base/` | 原子级 UI 单元 | HyPanelContainer, HyInfoCard |
| 通用组件 | `runtime/qml/components/common/` | 工业通用面板 | HyAlarmTable, IndustrialRegionPanel |
| 仪表盘 | `runtime/qml/dashboard/` | 数据监控专用 | HyGauge, HyTrend, HyButton |

### 1.1 组件结构模式

以仪表盘组件 `HyGauge.qml` 为例：

```qml
pragma ComponentBehavior: Bound  // 强制绑定组件作用域安全性
import QtQuick 6.8
import QtQuick.Controls 6.8

/*!
  \qmltype HyGauge
  \inqmlmodule Huayan.Dashboard
  \brief 模拟仪表盘，支持工业质量戳记显示

  属性:
    value    - 当前值 (real)
    min/max  - 量程范围
    unit     - 单位字符串
    quality  - 质量戳记 (0=Good, 1=Bad, 2=Uncertain)
*/
Item {
    id: root
    property real value: 0
    property real minValue: 0
    property real maxValue: 100
    property string unit: ""
    property int quality: 0  // 0=Good, 1=Bad, 2=Uncertain

    // Canvas 绘制仪表盘
    Canvas {
        anchors.fill: parent
        onPaint: {
            var ctx = getContext("2d");
            // 仪表盘绘制逻辑
        }
    }

    // 质量戳记覆盖层
    Rectangle {
        visible: root.quality !== 0
        color: root.quality === 1 ? "red" : "yellow"
        // 标记位置
    }
}
```

### 1.2 组件注册

所有 QML 文件必须注册到 `resources.qrc`。按功能区域分组添加：

```xml
<RCC>
    <qresource prefix="/">
        <!-- dashboard components (V0.5.1.0) -->
        <file>runtime/qml/dashboard/MyNewGauge.qml</file>
        <!-- base components -->
        <file>runtime/qml/components/base/qmldir</file>
        <!-- common components -->
        <file>runtime/qml/components/common/MyNewPanel.qml</file>
        <file>runtime/qml/components/common/qmldir</file>
    </qresource>
</RCC>
```

如果使用 `qmldir` 方式，则在对应目录的 `qmldir` 中添加：

```
MyNewPanel 1.0 MyNewPanel.qml
```

### 1.3 组件设计原则

- 使用 `pragma ComponentBehavior: Bound` 确保组件安全
- 遵循 `HyDesignTokens.qml` 中的设计令牌（颜色、字体、间距）
- 工业组件应包含质量戳记（quality）属性支持
- 数据驱动而非逻辑驱动：组件只做呈现，数据通过属性传递
- 单文件组件不超过 400 行，超过则拆分子组件

## 2. 添加新的 IEC 61499 功能块类型

华颜实现了基于 IEC 61499 标准的 Basic 和 Service Interface 功能块。

### 2.1 创建块类

在 `src/runtime/iec61499/blocks/` 目录下创建新块。以模拟量输入块 `AIBlock` 为参考：

```cpp
// src/runtime/iec61499/blocks/MyNewBlock.h
#ifndef HUAYAN_IEC61499_BLOCKS_MYNEWBLOCK_H
#define HUAYAN_IEC61499_BLOCKS_MYNEWBLOCK_H

#include "../FunctionBlock.h"

class MyNewBlock : public BasicFunctionBlock
{
    Q_OBJECT
    Q_PROPERTY(double param1 READ param1 WRITE setParam1 NOTIFY param1Changed)

public:
    explicit MyNewBlock(QObject *parent = nullptr);

    double param1() const;
    void setParam1(double v);

    void executeAlgorithm(const QString &name) override;
    QJsonObject toJson() const override;
    void fromJson(const QJsonObject &json) override;

    static constexpr const char *BLOCK_TYPE = "MyNewBlock";

signals:
    void param1Changed();

private:
    double param1_ = 0.0;
};

#endif
```

实现文件包含：
- 构造函数中定义事件端口（eventInputs / eventOutputs）和数据端口（dataInputs / dataOutputs）
- `executeAlgorithm()` 实现 IEC 61499 算法逻辑
- `toJson()` / `fromJson()` 序列化自定义属性

### 2.2 注册到 Serializer 工厂

在 `src/runtime/iec61499/Serializer.cpp` 中添加：

```cpp
#include "blocks/MyNewBlock.h"

// 在 createFBFromJson() 的 BASIC 分支中添加：
} else if (blockType == QLatin1StringView(MyNewBlock::BLOCK_TYPE)) {
    fb = new MyNewBlock(parent);
}
```

### 2.3 在 FbTypes.h 中注册枚举（如需要）

如果新块属于新的功能块类别，在 `FbTypes.h` 的 `FBType` 枚举中添加：

```cpp
enum class FBType {
    BASIC,
    COMPOSITE,
    SERVICE_INTERFACE,
    MY_NEW_CATEGORY  // 新类别
};
```

并在 `fbTypeToString()` / `fbTypeFromString()` 中添加对应序列化逻辑。

## 3. 添加新的 SIFB 适配器

SIFB（服务接口功能块）用于桥接外部协议或服务。

### 3.1 创建 SIFB 类

参考 `MQTTInputSIFB` 和 `MQTTOutputSIFB` 的模式：

```cpp
// 在 SIFBRegistry.h 中添加
class MyProtocolSIFB : public ServiceInterfaceFunctionBlock
{
    Q_OBJECT
public:
    explicit MyProtocolSIFB(QObject *parent = nullptr);
};

// 实现
MyProtocolSIFB::MyProtocolSIFB(QObject *parent)
    : ServiceInterfaceFunctionBlock(parent)
{
    adapterType_ = QStringLiteral("my_protocol");
    // 定义事件端口
    eventInputs.append({QStringLiteral("REQUEST"), true});
    eventOutputs.append({QStringLiteral("RESPONSE"), false});
    eventOutputs.append({QStringLiteral("ERROR"), false});
    // 定义数据端口
    dataInputs.append({QStringLiteral("inputData"), QVariant(), QVariant(), true});
    dataOutputs.append({QStringLiteral("outputData"), QVariant(), QVariant(), false});
}
```

### 3.2 注册到 SIFBRegistry

在 `SIFBRegistry::registerPredefinedTypes()` 中添加：

```cpp
reg.registerType(QStringLiteral("MyProtocolSIFB"), []() -> ServiceInterfaceFunctionBlock * {
    return new MyProtocolSIFB();
});
```

这样新 SIFB 就可以通过 `SIFBRegistry::instance().create("MyProtocolSIFB")` 动态创建。

## 4. 验证

新增组件或功能块后，运行以下验证：

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```
