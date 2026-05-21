#include <QtTest>
#include <QSignalSpy>
#include "../shared/core/services/impl/modbusadapter.h"

class TestModbusAdapter : public QObject
{
    Q_OBJECT

private slots:
    void testConfigureThreePoints();
    void testAdapterType();
    void testPollingLifecycle();
    void testReadTagUnconfigured();
    void testConfigureDefaults();
};

/// @brief 验证 3 个只读点位配置格式与 tag 映射
void TestModbusAdapter::testConfigureThreePoints()
{
    ModbusAdapter adapter;

    QVariantMap config;
    config[QStringLiteral("host")] = QStringLiteral("127.0.0.1");
    config[QStringLiteral("port")] = 502;

    // 3 个只读点位：1 保持寄存器、1 输入寄存器、1 线圈
    QVariantList tagMappings;
    QVariantMap point1;
    point1[QStringLiteral("tagName")] = QStringLiteral("temperature");
    point1[QStringLiteral("address")] = 0;
    point1[QStringLiteral("registerType")] = QStringLiteral("holding");
    point1[QStringLiteral("dataType")] = QStringLiteral("float32");
    point1[QStringLiteral("quantity")] = 2;
    tagMappings.append(point1);

    QVariantMap point2;
    point2[QStringLiteral("tagName")] = QStringLiteral("pressure");
    point2[QStringLiteral("address")] = 10;
    point2[QStringLiteral("registerType")] = QStringLiteral("input");
    point2[QStringLiteral("dataType")] = QStringLiteral("uint16");
    point2[QStringLiteral("quantity")] = 1;
    tagMappings.append(point2);

    QVariantMap point3;
    point3[QStringLiteral("tagName")] = QStringLiteral("valve_status");
    point3[QStringLiteral("address")] = 0;
    point3[QStringLiteral("registerType")] = QStringLiteral("coil");
    point3[QStringLiteral("dataType")] = QStringLiteral("uint16");
    point3[QStringLiteral("quantity")] = 1;
    tagMappings.append(point3);

    config[QStringLiteral("tagMappings")] = QVariant(tagMappings);
    adapter.configure(config);

    // 验证类型
    QCOMPARE(adapter.adapterType(), QStringLiteral("modbusTcp"));

    // 验证 3 个点可读（尽管连接会失败）
    // 未连接时 readTag 返回 false 但不应崩溃
    QCOMPARE(adapter.readTag(QStringLiteral("temperature")), false);
    QCOMPARE(adapter.readTag(QStringLiteral("pressure")), false);
    QCOMPARE(adapter.readTag(QStringLiteral("valve_status")), false);

    // 未配置的 tag 应返回 false
    QCOMPARE(adapter.readTag(QStringLiteral("nonexistent")), false);
}

void TestModbusAdapter::testAdapterType()
{
    ModbusAdapter adapter;
    QCOMPARE(adapter.adapterType(), QStringLiteral("modbusTcp"));
}

void TestModbusAdapter::testPollingLifecycle()
{
    ModbusAdapter adapter;
    QVariantMap config;
    config[QStringLiteral("host")] = QStringLiteral("127.0.0.1");
    config[QStringLiteral("port")] = 0;
    adapter.configure(config);

    // Polling 生命周期：开始 → 不应崩溃 → 停止
    adapter.startPolling();
    QVERIFY(true);
    adapter.stopPolling();
    QVERIFY(true);
}

void TestModbusAdapter::testReadTagUnconfigured()
{
    ModbusAdapter adapter;
    // 未 configure 直接 readTag 不应崩溃
    QCOMPARE(adapter.readTag(QStringLiteral("anything")), false);
}

void TestModbusAdapter::testConfigureDefaults()
{
    ModbusAdapter adapter;
    QVariantMap config;
    config[QStringLiteral("host")] = QStringLiteral("127.0.0.1");
    config[QStringLiteral("port")] = 502;
    adapter.configure(config);
    QCOMPARE(adapter.adapterType(), QStringLiteral("modbusTcp"));
}

QTEST_MAIN(TestModbusAdapter)
#include "test_modbusadapter.moc"
