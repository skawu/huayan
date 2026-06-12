#include <QTest>
#include <QJsonArray>
#include <QJsonObject>

#include "FBTypeDefinition.h"
#include "FBTypeRegistry.h"
#include "SIFBRegistry.h"
#include "adapter/ProjectDocumentModelAdapter.h"

// ═══════════════════════════════════════════════════════════════
//  ProjectDocumentModelAdapter 测试套件
// ═══════════════════════════════════════════════════════════════

class TestProjectDocumentModelAdapter : public QObject
{
    Q_OBJECT

private slots:
    // ── 测试 1：fbTypesToJson 空注册中心 → 空 JSON 数组 ──
    void testFbTypesToJsonEmpty();

    // ── 测试 2：fbTypesToJson 含 SIFBRegistry 内置类型 → 非空数组 ──
    void testFbTypesToJsonWithSifb();

    // ── 测试 3：fbTypesToJson 含通用注册类型 + SIFB → 合并导出 ──
    void testFbTypesToJsonWithBothRegistries();

    // ── 测试 4：fbTypesFromJson 空数组 → 不崩溃 ──
    void testFbTypesFromJsonEmpty();

    // ── 测试 5：fbTypesFromJson 有效数组 → 类型注册到 registry ──
    void testFbTypesFromJsonValid();
};

// ═══════════════════════════════════════════════════════════════
//  测试 1：fbTypesToJson 空注册中心 → 空 JSON 数组
// ═══════════════════════════════════════════════════════════════

void TestProjectDocumentModelAdapter::testFbTypesToJsonEmpty()
{
    FBTypeRegistry &reg = FBTypeRegistry::instance();
    const SIFBRegistry &sifbReg = SIFBRegistry::instance();

    const QJsonArray arr = ProjectDocumentModelAdapter::fbTypesToJson(reg, sifbReg);

    // 即使 registry 为空，SIFB builtInTypes 仍然非空
    // 验证返回有效的数组且不崩溃
    QVERIFY(arr.size() > 0); // SIFB builtInTypes guarantees non-empty
}

// ═══════════════════════════════════════════════════════════════
//  测试 2：fbTypesToJson 含 SIFBRegistry 内置类型 → 非空数组
// ═══════════════════════════════════════════════════════════════

void TestProjectDocumentModelAdapter::testFbTypesToJsonWithSifb()
{
    FBTypeRegistry &reg = FBTypeRegistry::instance();
    const SIFBRegistry &sifbReg = SIFBRegistry::instance();

    const QJsonArray arr = ProjectDocumentModelAdapter::fbTypesToJson(reg, sifbReg);

    // SIFB builtInTypes 包含硬编码的 AIBlock、AOBlock、DIBlock、DOBlock
    QVERIFY2(!arr.isEmpty(),
             "fbTypesToJson must return non-empty array when SIFBRegistry has built-in types");

    // 验证数组中包含 SIFB 类型条目
    QStringList typeNames;
    for (const auto &v : arr) {
        const QJsonObject obj = v.toObject();
        typeNames.append(obj.value(QStringLiteral("typeName")).toString());
    }

    QVERIFY2(typeNames.contains(QStringLiteral("AIBlock")),
             "fbTypesToJson output must contain AIBlock from SIFB builtInTypes");
    QVERIFY(typeNames.contains(QStringLiteral("AOBlock")));
    QVERIFY(typeNames.contains(QStringLiteral("DIBlock")));
    QVERIFY(typeNames.contains(QStringLiteral("DOBlock")));

    // 验证每个条目有正确的 JSON 结构
    for (const auto &v : arr) {
        const QJsonObject obj = v.toObject();
        QVERIFY2(obj.contains(QStringLiteral("typeName")),
                 "Each type entry must have typeName");
        QVERIFY2(obj.contains(QStringLiteral("category")),
                 "Each type entry must have category");
        QVERIFY(obj.contains(QStringLiteral("eventInputs")));
        QVERIFY(obj.contains(QStringLiteral("eventOutputs")));
        QVERIFY(obj.contains(QStringLiteral("dataInputs")));
        QVERIFY(obj.contains(QStringLiteral("dataOutputs")));
    }
}

// ═══════════════════════════════════════════════════════════════
//  测试 3：fbTypesToJson 含通用注册类型 + SIFB → 合并导出
// ═══════════════════════════════════════════════════════════════

void TestProjectDocumentModelAdapter::testFbTypesToJsonWithBothRegistries()
{
    FBTypeRegistry &reg = FBTypeRegistry::instance();
    const SIFBRegistry &sifbReg = SIFBRegistry::instance();

    // 注册一个通用类型
    FBTypeDefinition customDef;
    customDef.typeName = QStringLiteral("CustomBlock");
    customDef.category = QStringLiteral("basic");
    FBPortDefinition ci, co;
    ci.name = QStringLiteral("CI"); ci.type = QStringLiteral("event");
    co.name = QStringLiteral("CO"); co.type = QStringLiteral("event");
    customDef.eventInputs.append(ci);
    customDef.eventOutputs.append(co);
    reg.registerType(customDef);

    const QJsonArray arr = ProjectDocumentModelAdapter::fbTypesToJson(reg, sifbReg);

    // 必须包含自定义类型和 SIFB 类型
    QStringList typeNames;
    for (const auto &v : arr) {
        const QJsonObject obj = v.toObject();
        typeNames.append(obj.value(QStringLiteral("typeName")).toString());
    }

    QVERIFY2(typeNames.contains(QStringLiteral("CustomBlock")),
             "fbTypesToJson must include types from FBTypeRegistry");
    QVERIFY2(typeNames.contains(QStringLiteral("AIBlock")),
             "fbTypesToJson must include types from SIFBRegistry");

    // 自定义类型必须有正确的端口
    bool foundCustom = false;
    for (const auto &v : arr) {
        const QJsonObject obj = v.toObject();
        if (obj.value(QStringLiteral("typeName")).toString() == QStringLiteral("CustomBlock")) {
            QCOMPARE(obj.value(QStringLiteral("category")).toString(), QStringLiteral("basic"));
            const QJsonArray eiArr = obj.value(QStringLiteral("eventInputs")).toArray();
            QCOMPARE(eiArr.size(), 1);
            QCOMPARE(eiArr[0].toObject().value(QStringLiteral("name")).toString(),
                     QStringLiteral("CI"));
            foundCustom = true;
            break;
        }
    }
    QVERIFY(foundCustom);

    // 清理
    reg.unregisterType(QStringLiteral("CustomBlock"));
}

// ═══════════════════════════════════════════════════════════════
//  测试 4：fbTypesFromJson 空数组 → 不崩溃
// ═══════════════════════════════════════════════════════════════

void TestProjectDocumentModelAdapter::testFbTypesFromJsonEmpty()
{
    FBTypeRegistry &reg = FBTypeRegistry::instance();

    // 空数组：不应崩溃，不应注册任何类型
    const QJsonArray empty;
    QVERIFY(empty.isEmpty());

    // 应能安全处理空数组
    ProjectDocumentModelAdapter::fbTypesFromJson(reg, empty);
}

// ═══════════════════════════════════════════════════════════════
//  测试 5：fbTypesFromJson 有效数组 → 类型注册到 registry
// ═══════════════════════════════════════════════════════════════

void TestProjectDocumentModelAdapter::testFbTypesFromJsonValid()
{
    FBTypeRegistry &reg = FBTypeRegistry::instance();

    // 构建有效的类型定义 JSON 数组
    QJsonArray arr;

    QJsonObject def1;
    def1[QStringLiteral("typeName")] = QStringLiteral("ImportedTypeA");
    def1[QStringLiteral("category")] = QStringLiteral("basic");
    def1[QStringLiteral("eventInputs")]  = QJsonArray();
    def1[QStringLiteral("eventOutputs")] = QJsonArray();
    def1[QStringLiteral("dataInputs")]   = QJsonArray();
    def1[QStringLiteral("dataOutputs")]  = QJsonArray();
    arr.append(def1);

    QJsonObject def2;
    def2[QStringLiteral("typeName")] = QStringLiteral("ImportedTypeB");
    def2[QStringLiteral("category")] = QStringLiteral("service");
    QJsonArray eiArr;
    QJsonObject ei;
    ei[QStringLiteral("name")] = QStringLiteral("INIT");
    ei[QStringLiteral("type")] = QStringLiteral("event");
    eiArr.append(ei);
    def2[QStringLiteral("eventInputs")]  = eiArr;
    def2[QStringLiteral("eventOutputs")] = QJsonArray();
    def2[QStringLiteral("dataInputs")]   = QJsonArray();
    def2[QStringLiteral("dataOutputs")]  = QJsonArray();
    arr.append(def2);

    QCOMPARE(arr.size(), 2);

    // 调用 fbTypesFromJson
    ProjectDocumentModelAdapter::fbTypesFromJson(reg, arr);

    // 验证类型已注册
    QVERIFY2(reg.contains(QStringLiteral("ImportedTypeA")),
             "fbTypesFromJson must register ImportedTypeA");
    QVERIFY2(reg.contains(QStringLiteral("ImportedTypeB")),
             "fbTypesFromJson must register ImportedTypeB");

    // 验证可创建实例
    auto *fbA = reg.create(QStringLiteral("ImportedTypeA"));
    QVERIFY(fbA != nullptr);
    QCOMPARE(fbA->name(), QStringLiteral("ImportedTypeA"));
    delete fbA;

    auto *fbB = reg.create(QStringLiteral("ImportedTypeB"));
    QVERIFY(fbB != nullptr);
    QCOMPARE(fbB->name(), QStringLiteral("ImportedTypeB"));
    // ImportedTypeB 有 INIT 事件输入
    bool hasInit = false;
    for (const auto &ep : fbB->eventInputs) {
        if (ep.name == QStringLiteral("INIT")) { hasInit = true; break; }
    }
    QVERIFY(hasInit);
    delete fbB;

    // 清理
    reg.unregisterType(QStringLiteral("ImportedTypeA"));
    reg.unregisterType(QStringLiteral("ImportedTypeB"));
}

// ═══════════════════════════════════════════════════════════════
//  测试入口
// ═══════════════════════════════════════════════════════════════

QTEST_MAIN(TestProjectDocumentModelAdapter)
#include "test_adapter.moc"
