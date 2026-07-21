> Status: canonical-draft
> History: 2026-06-06 created for V0.8.1.0 documentation supplementation
> Language: EN
> Pair: docs/04-development/extending-components.md

# Extending Huayan Components

This guide explains how to add new industrial components to the Huayan platform. It covers QML components, IEC 61499 function block types, and SIFB adapter extension paths.

## 1. Adding New QML Components

The Huayan Runtime uses QML to build industrial monitoring interfaces. Components are organized in three layers:

| Layer | Directory | Purpose | Examples |
|-------|-----------|---------|----------|
| Base | `runtime/qml/components/base/` | Atomic UI units | HyPanelContainer, HyInfoCard |
| Common | `runtime/qml/components/common/` | Industrial panels | HyAlarmTable, IndustrialRegionPanel |
| Dashboard | `runtime/qml/dashboard/` | Data monitoring | HyGauge, HyTrend, HyButton |

### 1.1 Component Structure Pattern

The dashboard `HyGauge.qml` serves as a reference:

```qml
pragma ComponentBehavior: Bound  // Enforce component scope safety
import QtQuick 6.8
import QtQuick.Controls 6.8

/*!
  \qmltype HyGauge
  \inqmlmodule Huayan.Dashboard
  \brief Analog gauge with industrial quality stamp overlay

  Properties:
    value    - current value (real)
    min/max  - range
    unit     - unit string
    quality  - quality stamp (0=Good, 1=Bad, 2=Uncertain)
*/
Item {
    id: root
    property real value: 0
    property real minValue: 0
    property real maxValue: 100
    property string unit: ""
    property int quality: 0

    Canvas {
        anchors.fill: parent
        onPaint: {
            var ctx = getContext("2d");
            // Gauge drawing logic
        }
    }

    Rectangle {
        visible: root.quality !== 0
        color: root.quality === 1 ? "red" : "yellow"
        // Quality overlay
    }
}
```

### 1.2 Component Registration

All QML files must be registered in `resources.qrc`. Group entries by functional area:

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

If using `qmldir`, add to the directory's `qmldir`:

```
MyNewPanel 1.0 MyNewPanel.qml
```

### 1.3 Component Design Principles

- Use `pragma ComponentBehavior: Bound` for component safety
- Follow design tokens in `HyDesignTokens.qml` (colors, fonts, spacing)
- Industrial components should support the quality stamp property
- Data-driven, not logic-driven: components render, data passes through properties
- Keep single-file components under 400 lines; split into subcomponents beyond that

## 2. Adding New IEC 61499 Function Block Types

Huayan implements Basic and Service Interface function blocks based on the IEC 61499 standard.

### 2.1 Creating the Block Class

Create a new block in `src/runtime/iec61499/blocks/`. Follow the `AIBlock` pattern:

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

The implementation file includes:
- Define event ports (eventInputs / eventOutputs) and data ports (dataInputs / dataOutputs) in the constructor
- Implement `executeAlgorithm()` for IEC 61499 algorithm logic
- Implement `toJson()` / `fromJson()` for custom property serialization

### 2.2 Registering in the Serializer Factory

In `src/runtime/iec61499/Serializer.cpp`:

```cpp
#include "blocks/MyNewBlock.h"

// In createFBFromJson(), BASIC branch:
} else if (blockType == QLatin1StringView(MyNewBlock::BLOCK_TYPE)) {
    fb = new MyNewBlock(parent);
}
```

### 2.3 Registering in FbTypes.h (if needed)

If your block represents a new FB category, add to the `FBType` enum in `FbTypes.h`:

```cpp
enum class FBType {
    BASIC,
    COMPOSITE,
    SERVICE_INTERFACE,
    MY_NEW_CATEGORY
};
```

Add corresponding serialization in `fbTypeToString()` / `fbTypeFromString()`.

## 3. Adding New SIFB Adapters

SIFBs (Service Interface Function Blocks) bridge external protocols or services.

### 3.1 Creating the SIFB Class

Follow the `MQTTInputSIFB` and `MQTTOutputSIFB` pattern:

```cpp
// In SIFBRegistry.h
class MyProtocolSIFB : public ServiceInterfaceFunctionBlock
{
    Q_OBJECT
public:
    explicit MyProtocolSIFB(QObject *parent = nullptr);
};

// Implementation
MyProtocolSIFB::MyProtocolSIFB(QObject *parent)
    : ServiceInterfaceFunctionBlock(parent)
{
    adapterType_ = QStringLiteral("my_protocol");
    eventInputs.append({QStringLiteral("REQUEST"), true});
    eventOutputs.append({QStringLiteral("RESPONSE"), false});
    eventOutputs.append({QStringLiteral("ERROR"), false});
    dataInputs.append({QStringLiteral("inputData"), QVariant(), QVariant(), true});
    dataOutputs.append({QStringLiteral("outputData"), QVariant(), QVariant(), false});
}
```

### 3.2 Registering in SIFBRegistry

In `SIFBRegistry::registerPredefinedTypes()`:

```cpp
reg.registerType(QStringLiteral("MyProtocolSIFB"), []() -> ServiceInterfaceFunctionBlock * {
    return new MyProtocolSIFB();
});
```

The new SIFB can then be created dynamically via `SIFBRegistry::instance().create("MyProtocolSIFB")`.

## 4. Verification

After adding new components or function blocks, run:

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```
