#include "SIFBRegistry.h"

#include <QTest>
#include <QSignalSpy>

// ═══════════════════════════════════════════════════════════════
//  测试 SIFB 注册表与预定义类型
// ═══════════════════════════════════════════════════════════════

class TestSIFB : public QObject
{
    Q_OBJECT

private slots:
    /// 注册全部 3 种预定义 SIFB 类型后验证列表完整性
    void testRegisterAllTypes();
    /// 创建 MQTTInputSIFB → 验证类型、事件端口及数据端口
    void testCreateMQTTInputSIFB();
    /// 创建 InternalAdapterSIFB → 验证事件端口及数据端口
    void testCreateInternalAdapterSIFB();
};

// ── 1. 注册全部类型 ──────────────────────────────────────────

void TestSIFB::testRegisterAllTypes()
{
    // 确保已注册 3 种预定义类型
    SIFBRegistry::registerPredefinedTypes();

    QStringList types = SIFBRegistry::instance().availableTypes();
    QVERIFY2(types.contains(QStringLiteral("MQTTInputSIFB")),
             "MQTTInputSIFB should be registered");
    QVERIFY2(types.contains(QStringLiteral("MQTTOutputSIFB")),
             "MQTTOutputSIFB should be registered");
    QVERIFY2(types.contains(QStringLiteral("InternalAdapterSIFB")),
             "InternalAdapterSIFB should be registered");
    QCOMPARE(types.size(), 3);
}

// ── 2. 创建 MQTTInputSIFB ─────────────────────────────────────

void TestSIFB::testCreateMQTTInputSIFB()
{
    auto *sifb = SIFBRegistry::instance().create(QStringLiteral("MQTTInputSIFB"));
    QVERIFY2(sifb != nullptr, "MQTTInputSIFB creation should succeed");
    QVERIFY2(sifb->fbType() == FBType::SERVICE_INTERFACE,
             "FB type should be SERVICE_INTERFACE");

    // 验证事件端口：无输入事件，1 个输出事件（DATA_RECEIVED）
    QCOMPARE(sifb->eventInputs.size(),  0);
    QCOMPARE(sifb->eventOutputs.size(), 1);
    QCOMPARE(sifb->eventOutputs[0].name, QStringLiteral("DATA_RECEIVED"));
    QVERIFY(!sifb->eventOutputs[0].isInput);

    // 验证数据端口：2 个输入，2 个输出
    QCOMPARE(sifb->dataInputs.size(),  2);
    QCOMPARE(sifb->dataOutputs.size(), 2);

    QCOMPARE(sifb->dataInputs[0].name,  QStringLiteral("topic"));
    QVERIFY(sifb->dataInputs[0].isInput);
    QCOMPARE(sifb->dataInputs[1].name,  QStringLiteral("payload"));
    QVERIFY(sifb->dataInputs[1].isInput);

    QCOMPARE(sifb->dataOutputs[0].name, QStringLiteral("receivedPayload"));
    QVERIFY(!sifb->dataOutputs[0].isInput);
    QCOMPARE(sifb->dataOutputs[1].name, QStringLiteral("timestamp"));
    QVERIFY(!sifb->dataOutputs[1].isInput);

    // 验证适配器类型
    auto *inputSifb = qobject_cast<MQTTInputSIFB *>(sifb);
    QVERIFY2(inputSifb != nullptr, "Should be castable to MQTTInputSIFB");
    QCOMPARE(inputSifb->m_adapterType, QStringLiteral("mqtt_input"));

    delete sifb;
}

// ── 3. 创建 InternalAdapterSIFB ───────────────────────────────

void TestSIFB::testCreateInternalAdapterSIFB()
{
    auto *sifb = SIFBRegistry::instance().create(QStringLiteral("InternalAdapterSIFB"));
    QVERIFY2(sifb != nullptr, "InternalAdapterSIFB creation should succeed");

    // 验证事件端口：1 个输入（REQUEST），2 个输出（RESPONSE, ERROR）
    QCOMPARE(sifb->eventInputs.size(),  1);
    QCOMPARE(sifb->eventOutputs.size(), 2);

    QCOMPARE(sifb->eventInputs[0].name,  QStringLiteral("REQUEST"));
    QVERIFY(sifb->eventInputs[0].isInput);

    QCOMPARE(sifb->eventOutputs[0].name, QStringLiteral("RESPONSE"));
    QVERIFY(!sifb->eventOutputs[0].isInput);
    QCOMPARE(sifb->eventOutputs[1].name, QStringLiteral("ERROR"));
    QVERIFY(!sifb->eventOutputs[1].isInput);

    // 验证数据端口：2 个输入，2 个输出
    QCOMPARE(sifb->dataInputs.size(),  2);
    QCOMPARE(sifb->dataOutputs.size(), 2);

    QCOMPARE(sifb->dataInputs[0].name,  QStringLiteral("adapterType"));
    QVERIFY(sifb->dataInputs[0].isInput);
    QCOMPARE(sifb->dataInputs[1].name,  QStringLiteral("requestData"));
    QVERIFY(sifb->dataInputs[1].isInput);

    QCOMPARE(sifb->dataOutputs[0].name, QStringLiteral("responseData"));
    QVERIFY(!sifb->dataOutputs[0].isInput);
    QCOMPARE(sifb->dataOutputs[1].name, QStringLiteral("statusCode"));
    QVERIFY(!sifb->dataOutputs[1].isInput);

    // 验证适配器类型
    auto *adapterSifb = qobject_cast<InternalAdapterSIFB *>(sifb);
    QVERIFY2(adapterSifb != nullptr, "Should be castable to InternalAdapterSIFB");
    QCOMPARE(adapterSifb->m_adapterType, QStringLiteral("internal_adapter"));

    delete sifb;
}

// ── 测试入口 ──────────────────────────────────────────────────

QTEST_MAIN(TestSIFB)
#include "test_sifb.moc"
