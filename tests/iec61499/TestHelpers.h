#ifndef HUAYAN_IEC61499_TESTHELPERS_H
#define HUAYAN_IEC61499_TESTHELPERS_H

#include <QTest>
#include <QString>

#include "DeviceModel.h"
#include "FBPort.h"
#include "FunctionBlock.h"

// ═══════════════════════════════════════════════════════════════
//  端口结构
// ═══════════════════════════════════════════════════════════════

/// @brief 标准测试用端口样本（1x EI + 1x EO + 1x DI + 1x DO）
///
/// 合并自 test_fbnetwork_serializer.cpp::createTestFB() 和
/// test_integration.cpp::createSimpleFB() 的端口创建逻辑。
struct SamplePortList
{
    QList<EventPort> eventInputs;
    QList<EventPort> eventOutputs;
    QList<VariantDataPort> dataInputs;
    QList<VariantDataPort> dataOutputs;

    /// @brief 将本结构中的端口列表应用到指定功能块
    void applyTo(FunctionBlock *fb) const
    {
        if (!fb) return;
        fb->eventInputs  = eventInputs;
        fb->eventOutputs = eventOutputs;
        fb->dataInputs   = dataInputs;
        fb->dataOutputs  = dataOutputs;
    }
};

// ═══════════════════════════════════════════════════════════════
//  辅助函数
// ═══════════════════════════════════════════════════════════════

/// @brief 创建标准测试端口样本（1 事件输入 EI1 + 1 事件输出 EO1
///        + 1 数据输入 DI1 + 1 数据输出 DO1）
inline SamplePortList createSamplePortList()
{
    SamplePortList ports;

    EventPort ei, eo;
    ei.name = QStringLiteral("EI1"); ei.isInput = true;
    eo.name = QStringLiteral("EO1"); eo.isInput = false;
    ports.eventInputs.append(ei);
    ports.eventOutputs.append(eo);

    VariantDataPort di, dout;
    di.name = QStringLiteral("DI1"); di.isInput = true;
    dout.name = QStringLiteral("DO1"); dout.isInput = false;
    ports.dataInputs.append(di);
    ports.dataOutputs.append(dout);

    return ports;
}

/// @brief 创建 BasicFunctionBlock 并安装标准端口（1 EI + 1 EO + 1 DI + 1 DO）
///
/// 等价于 test_fbnetwork_serializer.cpp::createTestFB()
/// 和 test_integration.cpp::createSimpleFB() 的合并版本。
///
/// @param typeName  功能块名称
/// @param parent    QObject 父对象（通常为 FBNetwork*）
/// @return 创建的 BasicFunctionBlock*（调用方负责管理生命周期，
///         设置 parent 后由 Qt 父子链自动管理）
inline BasicFunctionBlock *createBasicFB(const QString &typeName,
                                         QObject *parent = nullptr)
{
    auto *fb = new BasicFunctionBlock(parent);
    fb->setName(typeName);

    auto ports = createSamplePortList();
    ports.applyTo(fb);

    return fb;
}

/// @brief 创建 DeviceModel，包含 1 个 Resource 和 1 个 BasicFunctionBlock
///
/// 构建 Device → Resource("MainResource") → FBNetwork("TestNetwork")
/// → BasicFunctionBlock(由 createBasicFB 创建) 三层结构。
///
/// @param deviceName  设备名称
/// @param fbTypeName  功能块类型名称
/// @return 创建的 DeviceModel*（调用方负责 delete）
inline DeviceModel *createDeviceWithFB(const QString &deviceName,
                                       const QString &fbTypeName)
{
    auto *device = new DeviceModel;
    device->setName(deviceName);
    device->setDeviceId(QStringLiteral("%1-device").arg(deviceName));

    auto *res = new Resource(device);
    res->setName(QStringLiteral("MainResource"));
    device->resources.append(res);

    FBNetwork *net = res->fbNetwork();
    net->setName(QStringLiteral("TestNetwork"));

    auto *fb = createBasicFB(fbTypeName, net);
    net->addFunctionBlock(fb);

    return device;
}

#endif // HUAYAN_IEC61499_TESTHELPERS_H
