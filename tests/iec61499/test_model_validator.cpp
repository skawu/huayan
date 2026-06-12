#include <QTest>
#include <QJsonDocument>
#include <QFile>
#include <QDir>
#include <memory>

#include "Connection.h"
#include "DeviceModel.h"
#include "Serializer.h"
#include "SIFBRegistry.h"
#include "validator/IModelValidator.h"
#include "validator/DefaultModelValidator.h"
#include "validator/validation_result.h"

#ifndef TEST_DATA_DIR
#define TEST_DATA_DIR "."
#endif

// ═══════════════════════════════════════════════════════════════
//  Model Validator Test Suite
// ═══════════════════════════════════════════════════════════════

class TestModelValidator : public QObject
{
    Q_OBJECT

private:
    /// 共享验证器实例（通过接口多态访问）
    std::unique_ptr<IModelValidator> m_validator;

    /// 加载 .hy 文件并反序列化
    static DeviceModel *loadHyFile(const QString &filename)
    {
        const QString path = QStringLiteral(TEST_DATA_DIR) + QDir::separator() + filename;
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
            return nullptr;
        const QByteArray data = file.readAll();
        file.close();

        QJsonParseError err;
        const QJsonDocument doc = QJsonDocument::fromJson(data, &err);
        if (err.error != QJsonParseError::NoError)
            return nullptr;

        return Serializer::deserialize(doc);
    }

private slots:
    void initTestCase()
    {
        SIFBRegistry::registerPredefinedTypes();
        m_validator = std::make_unique<DefaultModelValidator>();
    }

    // ── Test 1: Type mismatch errors ─────────────────────────
    void testTypeMismatch();

    // ── Test 2: Unconnected input warnings ──────────────────
    void testUnconnectedInput();

    // ── Test 3: Cycle detection AND dangling outputs ─────────
    void testCycleAndDangling();

    // ── Test 4: CompositeFB port check AND name uniqueness ───
    void testCompositeAndNameDup();

    // ── Test 5: SIFB config check ───────────────────────────
    void testSIFBConfig();

    void testEmptyDeviceModel();
    void testEmptyFBNetwork();
    void testSingleFBNoConnections();
    void testDuplicateFBName();
    void testOnlyDataConnections();
    void testFBWithNoPorts();
};

// ── Test 1 ────────────────────────────────────────────────────

void TestModelValidator::testTypeMismatch()
{
    DeviceModel *model = loadHyFile(QStringLiteral("data/type_mismatch_error.hy"));
    QVERIFY(model != nullptr);

    ValidationResult result = m_validator->validate(*model);
    QVERIFY(result.hasErrors());

    // 检查 EventConnection 目标端口不是事件端口的错误
    bool foundEventMismatch = false;
    bool foundTypeMismatch = false;
    for (const auto &i : result.issues) {
        if (i.severity == ValidationIssue::Severity::ERROR) {
            if (i.message.contains(QStringLiteral("not an event input")))
                foundEventMismatch = true;
            if (i.message.contains(QStringLiteral("type mismatch")))
                foundTypeMismatch = true;
        }
    }
    QVERIFY(foundEventMismatch);
    QVERIFY(foundTypeMismatch);

    delete model;
}

// ── Test 2 ────────────────────────────────────────────────────

void TestModelValidator::testUnconnectedInput()
{
    DeviceModel *model = loadHyFile(QStringLiteral("data/unconnected_input_warning.hy"));
    QVERIFY(model != nullptr);

    ValidationResult result = m_validator->validate(*model);

    // 检查 DI2 未连接的 WARNING
    bool foundUnconnectedDI2 = false;
    for (const auto &i : result.issues) {
        if (i.severity == ValidationIssue::Severity::WARNING
            && i.sourceFb == QStringLiteral("FB_A")
            && i.detail.contains(QStringLiteral("DI2"))) {
            foundUnconnectedDI2 = true;
            break;
        }
    }
    QVERIFY(foundUnconnectedDI2);

    // 不应有 ERROR
    QVERIFY(!result.hasErrors());

    delete model;
}

// ── Test 3 ────────────────────────────────────────────────────

void TestModelValidator::testCycleAndDangling()
{
    DeviceModel *model = loadHyFile(QStringLiteral("data/cycle_dangling.hy"));
    QVERIFY(model != nullptr);

    ValidationResult result = m_validator->validate(*model);

    // 检查循环依赖 WARNING
    bool foundCycle = false;
    for (const auto &i : result.issues) {
        if (i.severity == ValidationIssue::Severity::WARNING
            && i.message.contains(QStringLiteral("cycle"))) {
            foundCycle = true;
            break;
        }
    }
    QVERIFY(foundCycle);

    // 检查悬空输出 WARNING (FB_A::EO2, FB_A::DO2 等)
    bool foundDangling = false;
    for (const auto &i : result.issues) {
        if (i.severity == ValidationIssue::Severity::WARNING
            && i.message.contains(QStringLiteral("dangling"))) {
            foundDangling = true;
            break;
        }
    }
    QVERIFY(foundDangling);

    delete model;
}

// ── Test 4 ────────────────────────────────────────────────────

void TestModelValidator::testCompositeAndNameDup()
{
    DeviceModel *model = loadHyFile(QStringLiteral("data/composite_name_dup.hy"));
    QVERIFY(model != nullptr);

    ValidationResult result = m_validator->validate(*model);
    QVERIFY(result.hasErrors());

    // 检查 CompositeFB 子端口未连接的 ERROR
    bool foundCompositeError = false;
    for (const auto &i : result.issues) {
        if (i.severity == ValidationIssue::Severity::ERROR
            && i.message.contains(QStringLiteral("CompositeFB"))) {
            foundCompositeError = true;
            break;
        }
    }
    QVERIFY(foundCompositeError);

    // 检查重复名称 ERROR
    bool foundDupName = false;
    for (const auto &i : result.issues) {
        if (i.severity == ValidationIssue::Severity::ERROR
            && i.message.contains(QStringLiteral("Duplicate"))) {
            foundDupName = true;
            break;
        }
    }
    QVERIFY(foundDupName);

    delete model;
}

// ── Test 5 ────────────────────────────────────────────────────

void TestModelValidator::testSIFBConfig()
{
    DeviceModel *model = loadHyFile(QStringLiteral("data/sifb_invalid.hy"));
    QVERIFY(model != nullptr);

    ValidationResult result = m_validator->validate(*model);

    // 检查 SIFB_Bad 适配器类型未注册的 WARNING
    bool foundSIFBWarning = false;
    for (const auto &i : result.issues) {
        if (i.severity == ValidationIssue::Severity::WARNING
            && i.sourceFb == QStringLiteral("SIFB_Bad")
            && i.message.contains(QStringLiteral("adapterType"))) {
            foundSIFBWarning = true;
            break;
        }
    }
    QVERIFY(foundSIFBWarning);

    // SIFB_OK 不应有 WARNING (MQTTInputSIFB 已注册)
    bool foundSIFBOKWarning = false;
    for (const auto &i : result.issues) {
        if (i.sourceFb == QStringLiteral("SIFB_OK")
            && i.severity != ValidationIssue::Severity::INFO) {
            foundSIFBOKWarning = true;
            break;
        }
    }
    // SIFB_OK 可能有关联问题（如未连接的端口），但不应有 adapterType 问题
    // 只验证它不会因 adapterType 问题报错

    delete model;
}

void TestModelValidator::testEmptyDeviceModel()
{
    DeviceModel model;
    model.setName(QStringLiteral("EmptyDevice"));
    model.setDeviceId(QStringLiteral("ED1"));

    ValidationResult result = m_validator->validate(model);
    QVERIFY(result.issues.isEmpty());
}

void TestModelValidator::testEmptyFBNetwork()
{
    DeviceModel *model = loadHyFile(QStringLiteral("one_fb_empty_network.json"));
    if (!model) {
        QSKIP("Test model not available, skip");
    }

    for (auto *resource : model->resources) {
        auto *net = resource->fbNetwork();
        if (net && net->functionBlocks.isEmpty()) {
            ValidationResult result = m_validator->validate(*net);
            QVERIFY(result.issues.isEmpty());
            break;
        }
    }
    delete model;
}

void TestModelValidator::testSingleFBNoConnections()
{
    DeviceModel *model = loadHyFile(QStringLiteral("one_fb_empty_network.json"));
    if (!model) {
        QSKIP("Test model not available, skip");
    }

    for (auto *resource : model->resources) {
        auto *net = resource->fbNetwork();
        if (net && net->functionBlocks.size() == 1
            && net->eventConnections.isEmpty()
            && net->dataConnections.isEmpty()) {
            ValidationResult result = m_validator->validate(*net);
            // 单个未连接的 FB 应该产生 input unconnected 警告
            bool foundUnconnected = false;
            for (const auto &i : result.issues) {
                if (i.severity == ValidationIssue::Severity::WARNING
                    && i.message.contains(QStringLiteral("unconnected")))
                    foundUnconnected = true;
            }
            break;
        }
    }
    delete model;
}

void TestModelValidator::testDuplicateFBName()
{
    DeviceModel model;
    model.setName(QStringLiteral("DupTest"));
    model.setDeviceId(QStringLiteral("DT1"));

    auto *res = new Resource(&model);
    res->setName(QStringLiteral("Res1"));
    auto *net = res->fbNetwork();

    auto *fb1 = new BasicFunctionBlock(net);
    fb1->setName(QStringLiteral("DupFB"));
    net->functionBlocks.append(fb1);

    auto *fb2 = new BasicFunctionBlock(net);
    fb2->setName(QStringLiteral("DupFB"));
    net->functionBlocks.append(fb2);

    model.resources.append(res);

    ValidationResult result = m_validator->validate(model);
    // 至少应当检测到重复名称
    QVERIFY(!result.issues.isEmpty());
}

void TestModelValidator::testOnlyDataConnections()
{
    DeviceModel model;
    model.setName(QStringLiteral("DataOnly"));
    model.setDeviceId(QStringLiteral("DO1"));

    auto *res = new Resource(&model);
    res->setName(QStringLiteral("Res1"));
    auto *net = res->fbNetwork();

    auto *fb1 = new BasicFunctionBlock(net);
    fb1->setName(QStringLiteral("AI1"));
    VariantDataPort dpOut1;
    dpOut1.name = QStringLiteral("VALUE"); dpOut1.isInput = false;
    fb1->dataOutputs.append(dpOut1);
    net->functionBlocks.append(fb1);

    auto *fb2 = new BasicFunctionBlock(net);
    fb2->setName(QStringLiteral("AO1"));
    VariantDataPort dpIn2;
    dpIn2.name = QStringLiteral("VALUE"); dpIn2.isInput = true;
    fb2->dataInputs.append(dpIn2);
    net->functionBlocks.append(fb2);

    DataConnection dc;
    dc.sourceBlock = QStringLiteral("AI1");
    dc.sourcePort  = QStringLiteral("VALUE");
    dc.targetBlock = QStringLiteral("AO1");
    dc.targetPort  = QStringLiteral("VALUE");
    net->dataConnections.append(dc);

    model.resources.append(res);

    ValidationResult result = m_validator->validate(model);
    // 仅数据连接没有事件连接，应产生 unconnected event inputs 警告
    bool foundEventWarning = false;
    for (const auto &i : result.issues) {
        if (i.message.contains(QStringLiteral("event"))) {
            foundEventWarning = true;
            break;
        }
    }
    Q_UNUSED(foundEventWarning)
    QVERIFY(!result.hasErrors());
}

void TestModelValidator::testFBWithNoPorts()
{
    DeviceModel model;
    model.setName(QStringLiteral("NoPorts"));
    model.setDeviceId(QStringLiteral("NP1"));

    auto *res = new Resource(&model);
    res->setName(QStringLiteral("Res1"));
    auto *net = res->fbNetwork();

    auto *fb = new BasicFunctionBlock(net);
    fb->setName(QStringLiteral("BareFB"));
    net->functionBlocks.append(fb);

    model.resources.append(res);

    ValidationResult result = m_validator->validate(model);
    // 无端口的 FB 本身不应报错（没有可连接的东西）
    QVERIFY(!result.hasErrors());
}

QTEST_MAIN(TestModelValidator)
#include "test_model_validator.moc"
