#include <QTest>
#include <QJsonDocument>

#include "FBTypeDefinition.h"

// ═══════════════════════════════════════════════════════════════
//  FBTypeDefinition 数据模型测试套件
// ═══════════════════════════════════════════════════════════════

class TestFBTypeDefinition : public QObject
{
    Q_OBJECT

private slots:
    // ── 测试 1：构造基础定义 ──
    void testConstruction();

    // ── 测试 2：toJson() 输出正确结构 ──
    void testToJsonStructure();

    // ── 测试 3：fromJson() 正确反序列化 ──
    void testFromJson();

    // ── 测试 4：toJson() → fromJson() 往返一致 ──
    void testRoundTrip();

    // ── 测试 5：isValid() 边界 ──
    void testIsValid();

    // ── 测试 6：operator== 和自动生成的 operator!= ──
    void testEqualityOperators();

private:
    /// 创建一条完整的 R_TRIG 类型定义
    static FBTypeDefinition createRTrigDefinition();
};

// ── 辅助 ──────────────────────────────────────────────────────

FBTypeDefinition TestFBTypeDefinition::createRTrigDefinition()
{
    FBTypeDefinition def;
    def.typeName = QStringLiteral("R_TRIG");
    def.category = QStringLiteral("basic");

    // 事件端口
    FBPortDefinition ei, eo;
    ei.name = QStringLiteral("INIT");  ei.type = QStringLiteral("event");
    eo.name = QStringLiteral("INITO"); eo.type = QStringLiteral("event");
    def.eventInputs.append(ei);
    def.eventOutputs.append(eo);

    // 数据端口
    FBPortDefinition qi, qo;
    qi.name     = QStringLiteral("QI");
    qi.type     = QStringLiteral("data");
    qi.dataType = QStringLiteral("BOOL");
    qo.name     = QStringLiteral("QO");
    qo.type     = QStringLiteral("data");
    qo.dataType = QStringLiteral("BOOL");
    def.dataInputs.append(qi);
    def.dataOutputs.append(qo);

    return def;
}

// ═══════════════════════════════════════════════════════════════
//  测试 1：构造基础定义
// ═══════════════════════════════════════════════════════════════

void TestFBTypeDefinition::testConstruction()
{
    FBTypeDefinition def;
    def.typeName = QStringLiteral("R_TRIG");
    def.category = QStringLiteral("basic");

    FBPortDefinition ei, eo;
    ei.name = QStringLiteral("INIT"); ei.type = QStringLiteral("event");
    eo.name = QStringLiteral("INITO"); eo.type = QStringLiteral("event");
    def.eventInputs.append(ei);
    def.eventOutputs.append(eo);

    FBPortDefinition di, dout;
    di.name = QStringLiteral("QI"); di.type = QStringLiteral("data"); di.dataType = QStringLiteral("BOOL");
    dout.name = QStringLiteral("QO"); dout.type = QStringLiteral("data"); dout.dataType = QStringLiteral("BOOL");
    def.dataInputs.append(di);
    def.dataOutputs.append(dout);

    QCOMPARE(def.typeName, QStringLiteral("R_TRIG"));
    QCOMPARE(def.category, QStringLiteral("basic"));
    QCOMPARE(def.eventInputs.size(), 1);
    QCOMPARE(def.eventOutputs.size(), 1);
    QCOMPARE(def.dataInputs.size(), 1);
    QCOMPARE(def.dataOutputs.size(), 1);

    QCOMPARE(def.eventInputs[0].name, QStringLiteral("INIT"));
    QCOMPARE(def.eventInputs[0].type, QStringLiteral("event"));
    QCOMPARE(def.eventOutputs[0].name, QStringLiteral("INITO"));
    QCOMPARE(def.dataInputs[0].name, QStringLiteral("QI"));
    QCOMPARE(def.dataInputs[0].dataType, QStringLiteral("BOOL"));
    QCOMPARE(def.dataOutputs[0].name, QStringLiteral("QO"));
}

// ═══════════════════════════════════════════════════════════════
//  测试 2：toJson() 输出正确结构
// ═══════════════════════════════════════════════════════════════

void TestFBTypeDefinition::testToJsonStructure()
{
    const FBTypeDefinition def = createRTrigDefinition();
    const QJsonObject json = def.toJson();

    QCOMPARE(json.value(QStringLiteral("typeName")).toString(),
             QStringLiteral("R_TRIG"));
    QCOMPARE(json.value(QStringLiteral("category")).toString(),
             QStringLiteral("basic"));

    // 验证事件输入数组
    const QJsonArray eiArr = json.value(QStringLiteral("eventInputs")).toArray();
    QCOMPARE(eiArr.size(), 1);
    QCOMPARE(eiArr[0].toObject().value(QStringLiteral("name")).toString(),
             QStringLiteral("INIT"));
    QCOMPARE(eiArr[0].toObject().value(QStringLiteral("type")).toString(),
             QStringLiteral("event"));

    // 验证事件输出数组
    const QJsonArray eoArr = json.value(QStringLiteral("eventOutputs")).toArray();
    QCOMPARE(eoArr.size(), 1);
    QCOMPARE(eoArr[0].toObject().value(QStringLiteral("name")).toString(),
             QStringLiteral("INITO"));

    // 验证数据输入数组
    const QJsonArray diArr = json.value(QStringLiteral("dataInputs")).toArray();
    QCOMPARE(diArr.size(), 1);
    QCOMPARE(diArr[0].toObject().value(QStringLiteral("name")).toString(),
             QStringLiteral("QI"));
    QCOMPARE(diArr[0].toObject().value(QStringLiteral("dataType")).toString(),
             QStringLiteral("BOOL"));

    // 验证数据输出数组
    const QJsonArray doArr = json.value(QStringLiteral("dataOutputs")).toArray();
    QCOMPARE(doArr.size(), 1);
    QCOMPARE(doArr[0].toObject().value(QStringLiteral("name")).toString(),
             QStringLiteral("QO"));
}

// ═══════════════════════════════════════════════════════════════
//  测试 3：fromJson() 正确反序列化
// ═══════════════════════════════════════════════════════════════

void TestFBTypeDefinition::testFromJson()
{
    QJsonObject json;
    json[QStringLiteral("typeName")] = QStringLiteral("CTUD");
    json[QStringLiteral("category")] = QStringLiteral("basic");

    QJsonArray eiArr, eoArr;
    QJsonObject ei1, ei2, eo;
    ei1[QStringLiteral("name")] = QStringLiteral("CU");
    ei1[QStringLiteral("type")] = QStringLiteral("event");
    ei2[QStringLiteral("name")] = QStringLiteral("CD");
    ei2[QStringLiteral("type")] = QStringLiteral("event");
    eo[QStringLiteral("name")]  = QStringLiteral("CUO");
    eo[QStringLiteral("type")]  = QStringLiteral("event");
    eiArr.append(ei1);
    eiArr.append(ei2);
    eoArr.append(eo);

    QJsonArray diArr, doArr;
    QJsonObject di, dout;
    di[QStringLiteral("name")]     = QStringLiteral("PV");
    di[QStringLiteral("type")]     = QStringLiteral("data");
    di[QStringLiteral("dataType")] = QStringLiteral("INT");
    dout[QStringLiteral("name")]     = QStringLiteral("CV");
    dout[QStringLiteral("type")]     = QStringLiteral("data");
    dout[QStringLiteral("dataType")] = QStringLiteral("INT");
    diArr.append(di);
    doArr.append(dout);

    json[QStringLiteral("eventInputs")]  = eiArr;
    json[QStringLiteral("eventOutputs")] = eoArr;
    json[QStringLiteral("dataInputs")]   = diArr;
    json[QStringLiteral("dataOutputs")]  = doArr;

    const FBTypeDefinition def = FBTypeDefinition::fromJson(json);

    QCOMPARE(def.typeName, QStringLiteral("CTUD"));
    QCOMPARE(def.category, QStringLiteral("basic"));
    QCOMPARE(def.eventInputs.size(), 2);
    QCOMPARE(def.eventOutputs.size(), 1);
    QCOMPARE(def.dataInputs.size(), 1);
    QCOMPARE(def.dataOutputs.size(), 1);

    QCOMPARE(def.eventInputs[0].name, QStringLiteral("CU"));
    QCOMPARE(def.eventInputs[1].name, QStringLiteral("CD"));
    QCOMPARE(def.eventOutputs[0].name, QStringLiteral("CUO"));
    QCOMPARE(def.dataInputs[0].name, QStringLiteral("PV"));
    QCOMPARE(def.dataInputs[0].dataType, QStringLiteral("INT"));
    QCOMPARE(def.dataOutputs[0].name, QStringLiteral("CV"));
}

// ═══════════════════════════════════════════════════════════════
//  测试 4：toJson() → fromJson() 往返一致
// ═══════════════════════════════════════════════════════════════

void TestFBTypeDefinition::testRoundTrip()
{
    const FBTypeDefinition original = createRTrigDefinition();
    const QJsonObject json = original.toJson();
    const FBTypeDefinition restored = FBTypeDefinition::fromJson(json);

    QVERIFY2(original == restored,
             "Round-tripped FBTypeDefinition must equal original");
    QCOMPARE(restored.typeName, original.typeName);
    QCOMPARE(restored.category, original.category);
    QCOMPARE(restored.eventInputs.size(), original.eventInputs.size());
    QCOMPARE(restored.eventOutputs.size(), original.eventOutputs.size());
    QCOMPARE(restored.dataInputs.size(), original.dataInputs.size());
    QCOMPARE(restored.dataOutputs.size(), original.dataOutputs.size());
}

// ═══════════════════════════════════════════════════════════════
//  测试 5：isValid() 边界
// ═══════════════════════════════════════════════════════════════

void TestFBTypeDefinition::testIsValid()
{
    // 有效定义：typeName 非空
    FBTypeDefinition valid = createRTrigDefinition();
    QVERIFY(valid.isValid());

    // 无效定义：typeName 为空
    FBTypeDefinition invalid;
    QVERIFY(!invalid.isValid());

    // 无效定义：typeName 显式赋空
    FBTypeDefinition alsoInvalid;
    alsoInvalid.typeName = QString();
    QVERIFY(!alsoInvalid.isValid());

    // 空 typeName 但其他字段有值 → 仍然无效
    FBTypeDefinition partial;
    partial.category = QStringLiteral("basic");
    FBPortDefinition p;
    p.name = QStringLiteral("QI");
    p.type = QStringLiteral("data");
    partial.dataInputs.append(p);
    QVERIFY(!partial.isValid());
}

// ═══════════════════════════════════════════════════════════════
//  测试 6：operator== 和自动生成的 operator!=
// ═══════════════════════════════════════════════════════════════

void TestFBTypeDefinition::testEqualityOperators()
{
    const FBTypeDefinition a = createRTrigDefinition();

    // 相同字段相等
    FBTypeDefinition b = createRTrigDefinition();
    QVERIFY(a == b);
    QVERIFY(!(a != b));

    // 不同 typeName
    FBTypeDefinition c = createRTrigDefinition();
    c.typeName = QStringLiteral("F_TRIG");
    QVERIFY(!(a == c));
    QVERIFY(a != c);

    // 不同 category
    FBTypeDefinition d = createRTrigDefinition();
    d.category = QStringLiteral("service");
    QVERIFY(!(a == d));
    QVERIFY(a != d);

    // 不同端口数量
    FBTypeDefinition e = createRTrigDefinition();
    e.eventInputs.clear();
    QVERIFY(!(a == e));
    QVERIFY(a != e);

    // 端口名称不同
    FBTypeDefinition f = createRTrigDefinition();
    if (!f.eventInputs.isEmpty())
        f.eventInputs[0].name = QStringLiteral("OTHER");
    QVERIFY(!(a == f));
    QVERIFY(a != f);
}

// ═══════════════════════════════════════════════════════════════
//  测试入口
// ═══════════════════════════════════════════════════════════════

QTEST_MAIN(TestFBTypeDefinition)
#include "test_fbtype_definition.moc"
