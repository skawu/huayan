#include <QTest>

#include "ECCEngine.h"
#include "FunctionBlock.h"
#include "Serializer.h"
#include "DeviceModel.h"
#include "blocks/AIBlock.h"
#include "blocks/AOBlock.h"
#include "blocks/DIBlock.h"
#include "blocks/DOBlock.h"
#include "blocks/PIDBlock.h"

// ═══════════════════════════════════════════════════════════════
//  AIBlock 测试
// ═══════════════════════════════════════════════════════════════

class TestAIBlock : public QObject
{
    Q_OBJECT

private slots:
    void normalScaling();
    void scalingWithRange();
    void lowPassFilter();
    void errorOnInvalidRange();
    void serializationRoundTrip();

    void rawValueAtZero();
    void rawValueAboveRange();
    void filterTcAtZero();
    void filterTcZeroThenNonZero();
};

void TestAIBlock::normalScaling()
{
    AIBlock fb;
    ECCEngine engine;

    for (auto &dout : fb.dataOutputs) {
        if (dout.name == QStringLiteral("RAW_VALUE"))
            dout.value = QVariant(50.0);
    }
    engine.onEvent(&fb, QStringLiteral("UPDATE"));

    double value = 0.0;
    bool quality = false;
    for (const auto &dout : fb.dataOutputs) {
        if (dout.name == QStringLiteral("VALUE"))
            value = dout.value.toDouble();
        else if (dout.name == QStringLiteral("QUALITY"))
            quality = dout.value.toBool();
    }
    QCOMPARE(value, 50.0);
    QVERIFY(quality);
}

void TestAIBlock::scalingWithRange()
{
    AIBlock fb;
    ECCEngine engine;

    for (auto &di : fb.dataInputs) {
        if (di.name == QStringLiteral("SCALING_MIN"))
            di.value = QVariant(4.0);
        else if (di.name == QStringLiteral("SCALING_MAX"))
            di.value = QVariant(20.0);
    }
    for (auto &dout : fb.dataOutputs) {
        if (dout.name == QStringLiteral("RAW_VALUE"))
            dout.value = QVariant(50.0);
    }
    engine.onEvent(&fb, QStringLiteral("UPDATE"));

    double value = 0.0;
    for (const auto &dout : fb.dataOutputs) {
        if (dout.name == QStringLiteral("VALUE"))
            value = dout.value.toDouble();
    }
    QCOMPARE(value, 12.0);
}

void TestAIBlock::lowPassFilter()
{
    AIBlock fb;
    ECCEngine engine;

    for (auto &di : fb.dataInputs) {
        if (di.name == QStringLiteral("FILTER_TC"))
            di.value = QVariant(3.0);
    }
    for (auto &dout : fb.dataOutputs) {
        if (dout.name == QStringLiteral("RAW_VALUE"))
            dout.value = QVariant(100.0);
    }
    engine.onEvent(&fb, QStringLiteral("UPDATE"));

    double value = 0.0;
    for (const auto &dout : fb.dataOutputs) {
        if (dout.name == QStringLiteral("VALUE"))
            value = dout.value.toDouble();
    }
    QVERIFY(qAbs(value - 25.0) < 0.001);
}

void TestAIBlock::errorOnInvalidRange()
{
    AIBlock fb;
    ECCEngine engine;

    for (auto &di : fb.dataInputs) {
        if (di.name == QStringLiteral("SCALING_MIN"))
            di.value = QVariant(100.0);
        else if (di.name == QStringLiteral("SCALING_MAX"))
            di.value = QVariant(0.0);
    }
    for (auto &dout : fb.dataOutputs) {
        if (dout.name == QStringLiteral("RAW_VALUE"))
            dout.value = QVariant(50.0);
    }
    engine.onEvent(&fb, QStringLiteral("UPDATE"));

    for (const auto &dout : fb.dataOutputs) {
        if (dout.name == QStringLiteral("QUALITY")) {
            QVERIFY(!dout.value.toBool());
            break;
        }
    }
    QCOMPARE(fb.m_lastOutputEvent, QStringLiteral("ERROR"));
}

void TestAIBlock::serializationRoundTrip()
{
    AIBlock fb;
    QJsonObject json = fb.toJson();
    QCOMPARE(json.value(QStringLiteral("blockType")).toString(), QStringLiteral("AIBlock"));

    AIBlock restored;
    restored.fromJson(json);
    QCOMPARE(restored.scalingMin(), 0.0);
    QCOMPARE(restored.scalingMax(), 100.0);
}

void TestAIBlock::rawValueAtZero()
{
    AIBlock fb;
    ECCEngine engine;

    for (auto &dout : fb.dataOutputs) {
        if (dout.name == QStringLiteral("RAW_VALUE"))
            dout.value = QVariant(0.0);
    }
    engine.onEvent(&fb, QStringLiteral("UPDATE"));

    double value = 999.0;
    bool quality = false;
    for (const auto &dout : fb.dataOutputs) {
        if (dout.name == QStringLiteral("VALUE"))
            value = dout.value.toDouble();
        else if (dout.name == QStringLiteral("QUALITY"))
            quality = dout.value.toBool();
    }
    QCOMPARE(value, 0.0);
    QVERIFY(quality);
    QCOMPARE(fb.m_lastOutputEvent, QStringLiteral("UPDATED"));
}

void TestAIBlock::rawValueAboveRange()
{
    AIBlock fb;
    ECCEngine engine;

    for (auto &dout : fb.dataOutputs) {
        if (dout.name == QStringLiteral("RAW_VALUE"))
            dout.value = QVariant(200.0);
    }
    engine.onEvent(&fb, QStringLiteral("UPDATE"));

    double value = 0.0;
    for (const auto &dout : fb.dataOutputs) {
        if (dout.name == QStringLiteral("VALUE"))
            value = dout.value.toDouble();
    }
    QCOMPARE(value, 100.0);
}

void TestAIBlock::filterTcAtZero()
{
    AIBlock fb;
    ECCEngine engine;

    for (auto &di : fb.dataInputs) {
        if (di.name == QStringLiteral("FILTER_TC"))
            di.value = QVariant(0.0);
    }
    for (auto &dout : fb.dataOutputs) {
        if (dout.name == QStringLiteral("RAW_VALUE"))
            dout.value = QVariant(80.0);
    }
    engine.onEvent(&fb, QStringLiteral("UPDATE"));

    double value = 0.0;
    for (const auto &dout : fb.dataOutputs) {
        if (dout.name == QStringLiteral("VALUE"))
            value = dout.value.toDouble();
    }
    QCOMPARE(value, 80.0);
}

void TestAIBlock::filterTcZeroThenNonZero()
{
    AIBlock fb;
    ECCEngine engine;

    for (auto &dout : fb.dataOutputs) {
        if (dout.name == QStringLiteral("RAW_VALUE"))
            dout.value = QVariant(100.0);
    }
    engine.onEvent(&fb, QStringLiteral("UPDATE"));

    double v1 = 0.0;
    for (const auto &dout : fb.dataOutputs) {
        if (dout.name == QStringLiteral("VALUE"))
            v1 = dout.value.toDouble();
    }
    QCOMPARE(v1, 100.0);

    for (auto &di : fb.dataInputs) {
        if (di.name == QStringLiteral("FILTER_TC"))
            di.value = QVariant(3.0);
    }
    for (auto &dout : fb.dataOutputs) {
        if (dout.name == QStringLiteral("RAW_VALUE"))
            dout.value = QVariant(0.0);
    }
    engine.onEvent(&fb, QStringLiteral("UPDATE"));

    double v2 = 0.0;
    for (const auto &dout : fb.dataOutputs) {
        if (dout.name == QStringLiteral("VALUE"))
            v2 = dout.value.toDouble();
    }
    QVERIFY(v2 > 0.0);
    QVERIFY(v2 < 100.0);
}


// ═══════════════════════════════════════════════════════════════
//  AOBlock 测试
// ═══════════════════════════════════════════════════════════════

class TestAOBlock : public QObject
{
    Q_OBJECT

private slots:
    void normalOutput();
    void lowerClamp();
    void upperClamp();
    void customRangeClamp();
    void errorOnInvalidRange();
    void propertyAccessors();

    void outputTypeArbitrary();
    void zeroValueWithAsymmetricRange();
    void negativeValueWithNegativeRange();
};

void TestAOBlock::normalOutput()
{
    AOBlock fb;
    ECCEngine engine;

    for (auto &di : fb.dataInputs) {
        if (di.name == QStringLiteral("VALUE"))
            di.value = QVariant(50.0);
    }
    engine.onEvent(&fb, QStringLiteral("WRITE"));

    double output = 0.0;
    bool quality = false;
    for (const auto &dout : fb.dataOutputs) {
        if (dout.name == QStringLiteral("CURRENT_OUTPUT"))
            output = dout.value.toDouble();
        else if (dout.name == QStringLiteral("QUALITY"))
            quality = dout.value.toBool();
    }
    QCOMPARE(output, 50.0);
    QVERIFY(quality);
    QCOMPARE(fb.m_lastOutputEvent, QStringLiteral("WRITTEN"));
}

void TestAOBlock::lowerClamp()
{
    AOBlock fb;
    ECCEngine engine;

    for (auto &di : fb.dataInputs) {
        if (di.name == QStringLiteral("VALUE"))
            di.value = QVariant(-10.0);
    }
    engine.onEvent(&fb, QStringLiteral("WRITE"));

    for (const auto &dout : fb.dataOutputs) {
        if (dout.name == QStringLiteral("CURRENT_OUTPUT")) {
            QCOMPARE(dout.value.toDouble(), 0.0);
            break;
        }
    }
}

void TestAOBlock::upperClamp()
{
    AOBlock fb;
    ECCEngine engine;

    for (auto &di : fb.dataInputs) {
        if (di.name == QStringLiteral("VALUE"))
            di.value = QVariant(200.0);
    }
    engine.onEvent(&fb, QStringLiteral("WRITE"));

    for (const auto &dout : fb.dataOutputs) {
        if (dout.name == QStringLiteral("CURRENT_OUTPUT")) {
            QCOMPARE(dout.value.toDouble(), 100.0);
            break;
        }
    }
}

void TestAOBlock::customRangeClamp()
{
    AOBlock fb;
    ECCEngine engine;

    for (auto &di : fb.dataInputs) {
        if (di.name == QStringLiteral("VALUE"))
            di.value = QVariant(100.0);
        else if (di.name == QStringLiteral("RANGE_MIN"))
            di.value = QVariant(-50.0);
        else if (di.name == QStringLiteral("RANGE_MAX"))
            di.value = QVariant(50.0);
    }
    engine.onEvent(&fb, QStringLiteral("WRITE"));

    for (const auto &dout : fb.dataOutputs) {
        if (dout.name == QStringLiteral("CURRENT_OUTPUT")) {
            QCOMPARE(dout.value.toDouble(), 50.0);
            break;
        }
    }
}

void TestAOBlock::errorOnInvalidRange()
{
    AOBlock fb;
    ECCEngine engine;

    for (auto &di : fb.dataInputs) {
        if (di.name == QStringLiteral("VALUE"))
            di.value = QVariant(50.0);
        else if (di.name == QStringLiteral("RANGE_MIN"))
            di.value = QVariant(100.0);
        else if (di.name == QStringLiteral("RANGE_MAX"))
            di.value = QVariant(0.0);
    }
    engine.onEvent(&fb, QStringLiteral("WRITE"));

    QCOMPARE(fb.m_lastOutputEvent, QStringLiteral("ERROR"));
}

void TestAOBlock::propertyAccessors()
{
    AOBlock fb;
    QCOMPARE(fb.rangeMin(), 0.0);
    QCOMPARE(fb.rangeMax(), 100.0);
    QCOMPARE(fb.outputType(), QStringLiteral("0-10V"));

    fb.setRangeMin(-10.0);
    fb.setRangeMax(10.0);
    fb.setOutputType(QStringLiteral("4-20mA"));

    QCOMPARE(fb.rangeMin(), -10.0);
    QCOMPARE(fb.rangeMax(), 10.0);
    QCOMPARE(fb.outputType(), QStringLiteral("4-20mA"));
}

void TestAOBlock::outputTypeArbitrary()
{
    AOBlock fb;
    fb.setOutputType(QStringLiteral("CUSTOM_TYPE"));
    QCOMPARE(fb.outputType(), QStringLiteral("CUSTOM_TYPE"));

    ECCEngine engine;
    for (auto &di : fb.dataInputs) {
        if (di.name == QStringLiteral("VALUE"))
            di.value = QVariant(50.0);
    }
    engine.onEvent(&fb, QStringLiteral("WRITE"));
    QCOMPARE(fb.m_lastOutputEvent, QStringLiteral("WRITTEN"));
}

void TestAOBlock::zeroValueWithAsymmetricRange()
{
    AOBlock fb;
    ECCEngine engine;

    for (auto &di : fb.dataInputs) {
        if (di.name == QStringLiteral("VALUE"))
            di.value = QVariant(0.0);
        else if (di.name == QStringLiteral("RANGE_MIN"))
            di.value = QVariant(-100.0);
        else if (di.name == QStringLiteral("RANGE_MAX"))
            di.value = QVariant(100.0);
    }
    engine.onEvent(&fb, QStringLiteral("WRITE"));

    double output = 999.0;
    for (const auto &dout : fb.dataOutputs) {
        if (dout.name == QStringLiteral("CURRENT_OUTPUT"))
            output = dout.value.toDouble();
    }
    QCOMPARE(output, 0.0);
    QCOMPARE(fb.m_lastOutputEvent, QStringLiteral("WRITTEN"));
}

void TestAOBlock::negativeValueWithNegativeRange()
{
    AOBlock fb;
    ECCEngine engine;

    for (auto &di : fb.dataInputs) {
        if (di.name == QStringLiteral("VALUE"))
            di.value = QVariant(-75.0);
        else if (di.name == QStringLiteral("RANGE_MIN"))
            di.value = QVariant(-100.0);
        else if (di.name == QStringLiteral("RANGE_MAX"))
            di.value = QVariant(0.0);
    }
    engine.onEvent(&fb, QStringLiteral("WRITE"));

    double output = 999.0;
    for (const auto &dout : fb.dataOutputs) {
        if (dout.name == QStringLiteral("CURRENT_OUTPUT"))
            output = dout.value.toDouble();
    }
    QCOMPARE(output, -75.0);
}


// ═══════════════════════════════════════════════════════════════
//  DIBlock 测试
// ═══════════════════════════════════════════════════════════════

class TestDIBlock : public QObject
{
    Q_OBJECT

private slots:
    void directPass();
    void invert();
    void debounce();
    void errorOnNegativeDebounce();
    void propertyAccessors();

    void rapidTogglingRawValue();
    void debounceWithZeroMs();
};

void TestDIBlock::directPass()
{
    DIBlock fb;
    ECCEngine engine;

    for (auto &di : fb.dataInputs) {
        if (di.name == QStringLiteral("DEBOUNCE_MS"))
            di.value = QVariant(0);
        else if (di.name == QStringLiteral("INVERT"))
            di.value = QVariant(false);
    }
    for (auto &dout : fb.dataOutputs) {
        if (dout.name == QStringLiteral("RAW_VALUE"))
            dout.value = QVariant(true);
    }
    engine.onEvent(&fb, QStringLiteral("UPDATE"));

    bool value = false;
    for (const auto &dout : fb.dataOutputs) {
        if (dout.name == QStringLiteral("VALUE"))
            value = dout.value.toBool();
    }
    QVERIFY(value);
    QCOMPARE(fb.m_lastOutputEvent, QStringLiteral("UPDATED"));
}

void TestDIBlock::invert()
{
    DIBlock fb;
    ECCEngine engine;

    for (auto &di : fb.dataInputs) {
        if (di.name == QStringLiteral("DEBOUNCE_MS"))
            di.value = QVariant(0);
        else if (di.name == QStringLiteral("INVERT"))
            di.value = QVariant(true);
    }
    for (auto &dout : fb.dataOutputs) {
        if (dout.name == QStringLiteral("RAW_VALUE"))
            dout.value = QVariant(true);
    }
    engine.onEvent(&fb, QStringLiteral("UPDATE"));

    for (const auto &dout : fb.dataOutputs) {
        if (dout.name == QStringLiteral("VALUE")) {
            QVERIFY(!dout.value.toBool());
            break;
        }
    }
}

void TestDIBlock::debounce()
{
    DIBlock fb;
    ECCEngine engine;

    for (auto &di : fb.dataInputs) {
        if (di.name == QStringLiteral("DEBOUNCE_MS"))
            di.value = QVariant(5);
        else if (di.name == QStringLiteral("INVERT"))
            di.value = QVariant(false);
    }
    for (auto &dout : fb.dataOutputs) {
        if (dout.name == QStringLiteral("RAW_VALUE"))
            dout.value = QVariant(true);
    }
    for (int i = 0; i < 4; ++i) {
        engine.onEvent(&fb, QStringLiteral("UPDATE"));
        for (const auto &dout : fb.dataOutputs) {
            if (dout.name == QStringLiteral("VALUE")) {
                QVERIFY(!dout.value.toBool());
                break;
            }
        }
    }
    engine.onEvent(&fb, QStringLiteral("UPDATE"));
    for (const auto &dout : fb.dataOutputs) {
        if (dout.name == QStringLiteral("VALUE")) {
            QVERIFY(dout.value.toBool());
            break;
        }
    }
}

void TestDIBlock::errorOnNegativeDebounce()
{
    DIBlock fb;
    ECCEngine engine;

    for (auto &di : fb.dataInputs) {
        if (di.name == QStringLiteral("DEBOUNCE_MS"))
            di.value = QVariant(-1);
    }
    engine.onEvent(&fb, QStringLiteral("UPDATE"));

    QCOMPARE(fb.m_lastOutputEvent, QStringLiteral("ERROR"));
}

void TestDIBlock::propertyAccessors()
{
    DIBlock fb;
    QCOMPARE(fb.debounceMs(), 10);
    QVERIFY(!fb.invert());

    fb.setDebounceMs(20);
    fb.setInvert(true);
    QCOMPARE(fb.debounceMs(), 20);
    QVERIFY(fb.invert());
}

void TestDIBlock::rapidTogglingRawValue()
{
    DIBlock fb;
    ECCEngine engine;

    for (auto &di : fb.dataInputs) {
        if (di.name == QStringLiteral("DEBOUNCE_MS"))
            di.value = QVariant(0);
    }

    for (auto &dout : fb.dataOutputs) {
        if (dout.name == QStringLiteral("RAW_VALUE"))
            dout.value = QVariant(true);
    }
    engine.onEvent(&fb, QStringLiteral("UPDATE"));
    bool first = false;
    for (const auto &dout : fb.dataOutputs) {
        if (dout.name == QStringLiteral("VALUE"))
            first = dout.value.toBool();
    }
    QVERIFY(first);

    for (auto &dout : fb.dataOutputs) {
        if (dout.name == QStringLiteral("RAW_VALUE"))
            dout.value = QVariant(false);
    }
    engine.onEvent(&fb, QStringLiteral("UPDATE"));
    bool second = true;
    for (const auto &dout : fb.dataOutputs) {
        if (dout.name == QStringLiteral("VALUE"))
            second = dout.value.toBool();
    }
    QVERIFY(!second);

    for (auto &dout : fb.dataOutputs) {
        if (dout.name == QStringLiteral("RAW_VALUE"))
            dout.value = QVariant(true);
    }
    engine.onEvent(&fb, QStringLiteral("UPDATE"));
    bool third = false;
    for (const auto &dout : fb.dataOutputs) {
        if (dout.name == QStringLiteral("VALUE"))
            third = dout.value.toBool();
    }
    QVERIFY(third);
}

void TestDIBlock::debounceWithZeroMs()
{
    DIBlock fb;
    ECCEngine engine;

    for (auto &di : fb.dataInputs) {
        if (di.name == QStringLiteral("DEBOUNCE_MS"))
            di.value = QVariant(0);
    }
    for (auto &dout : fb.dataOutputs) {
        if (dout.name == QStringLiteral("RAW_VALUE"))
            dout.value = QVariant(true);
    }
    engine.onEvent(&fb, QStringLiteral("UPDATE"));

    bool value = false;
    for (const auto &dout : fb.dataOutputs) {
        if (dout.name == QStringLiteral("VALUE"))
            value = dout.value.toBool();
    }
    QVERIFY(value);
    QCOMPARE(fb.m_lastOutputEvent, QStringLiteral("UPDATED"));
}


// ═══════════════════════════════════════════════════════════════
//  DOBlock 测试
// ═══════════════════════════════════════════════════════════════

class TestDOBlock : public QObject
{
    Q_OBJECT

private slots:
    void normalOutput();
    void invertOutput();
    void propertyAccessors();
    void serializationRoundTrip();

    void initialStatePersistsInDataInput();
    void writeFalseWithInvertOff();
};

void TestDOBlock::normalOutput()
{
    DOBlock fb;
    ECCEngine engine;

    for (auto &di : fb.dataInputs) {
        if (di.name == QStringLiteral("VALUE"))
            di.value = QVariant(true);
        else if (di.name == QStringLiteral("INVERT"))
            di.value = QVariant(false);
    }
    engine.onEvent(&fb, QStringLiteral("WRITE"));

    bool output = false;
    bool quality = false;
    for (const auto &dout : fb.dataOutputs) {
        if (dout.name == QStringLiteral("CURRENT_OUTPUT"))
            output = dout.value.toBool();
        else if (dout.name == QStringLiteral("QUALITY"))
            quality = dout.value.toBool();
    }
    QVERIFY(output);
    QVERIFY(quality);
    QCOMPARE(fb.m_lastOutputEvent, QStringLiteral("WRITTEN"));
}

void TestDOBlock::invertOutput()
{
    DOBlock fb;
    ECCEngine engine;

    for (auto &di : fb.dataInputs) {
        if (di.name == QStringLiteral("VALUE"))
            di.value = QVariant(true);
        else if (di.name == QStringLiteral("INVERT"))
            di.value = QVariant(true);
    }
    engine.onEvent(&fb, QStringLiteral("WRITE"));

    for (const auto &dout : fb.dataOutputs) {
        if (dout.name == QStringLiteral("CURRENT_OUTPUT")) {
            QVERIFY(!dout.value.toBool());
            break;
        }
    }
}

void TestDOBlock::propertyAccessors()
{
    DOBlock fb;
    QVERIFY(!fb.invert());
    QVERIFY(!fb.initialState());

    fb.setInvert(true);
    fb.setInitialState(true);
    QVERIFY(fb.invert());
    QVERIFY(fb.initialState());
}

void TestDOBlock::serializationRoundTrip()
{
    DOBlock fb;
    QJsonObject json = fb.toJson();
    QCOMPARE(json.value(QStringLiteral("blockType")).toString(), QStringLiteral("DOBlock"));

    DOBlock restored;
    restored.fromJson(json);
    QCOMPARE(restored.invert(), false);
}

void TestDOBlock::initialStatePersistsInDataInput()
{
    DOBlock fb;

    for (auto &di : fb.dataInputs) {
        if (di.name == QStringLiteral("INITIAL_STATE"))
            di.value = QVariant(true);
    }
    QVERIFY(fb.initialState());

    ECCEngine engine;
    for (auto &di : fb.dataInputs) {
        if (di.name == QStringLiteral("VALUE"))
            di.value = QVariant(false);
    }
    engine.onEvent(&fb, QStringLiteral("WRITE"));

    bool output = true;
    for (const auto &dout : fb.dataOutputs) {
        if (dout.name == QStringLiteral("CURRENT_OUTPUT"))
            output = dout.value.toBool();
    }
    QVERIFY(!output);
    QCOMPARE(fb.m_lastOutputEvent, QStringLiteral("WRITTEN"));
}

void TestDOBlock::writeFalseWithInvertOff()
{
    DOBlock fb;
    ECCEngine engine;

    for (auto &di : fb.dataInputs) {
        if (di.name == QStringLiteral("VALUE"))
            di.value = QVariant(false);
        else if (di.name == QStringLiteral("INVERT"))
            di.value = QVariant(false);
    }
    engine.onEvent(&fb, QStringLiteral("WRITE"));

    bool output = true, quality = true;
    for (const auto &dout : fb.dataOutputs) {
        if (dout.name == QStringLiteral("CURRENT_OUTPUT"))
            output = dout.value.toBool();
        else if (dout.name == QStringLiteral("QUALITY"))
            quality = dout.value.toBool();
    }
    QVERIFY(!output);
    QVERIFY(quality);
}


// ═══════════════════════════════════════════════════════════════
//  PIDBlock 测试
// ═══════════════════════════════════════════════════════════════

class TestPIDBlock : public QObject
{
    Q_OBJECT

private slots:
    void pOnly();
    void piWithIntegralClamp();
    void pdController();
    void setpointTracking();
    void errorOnNegativeKp();
    void serializationWithState();

    void zeroSetpointAndPV();
    void negativeKdIsError();
    void allZeroGains();
};

void TestPIDBlock::pOnly()
{
    PIDBlock fb;
    ECCEngine engine;

    for (auto &di : fb.dataInputs) {
        if (di.name == QStringLiteral("KP"))         di.value = QVariant(2.0);
        else if (di.name == QStringLiteral("KI"))     di.value = QVariant(0.0);
        else if (di.name == QStringLiteral("KD"))     di.value = QVariant(0.0);
        else if (di.name == QStringLiteral("SETPOINT")) di.value = QVariant(100.0);
        else if (di.name == QStringLiteral("PV"))     di.value = QVariant(80.0);
    }
    engine.onEvent(&fb, QStringLiteral("CYCLE"));

    double output = 0.0, pTerm = 0.0, error = 0.0;
    for (const auto &dout : fb.dataOutputs) {
        if (dout.name == QStringLiteral("OUTPUT"))    output = dout.value.toDouble();
        else if (dout.name == QStringLiteral("P_TERM")) pTerm = dout.value.toDouble();
        else if (dout.name == QStringLiteral("ERROR_VAL")) error = dout.value.toDouble();
    }
    QCOMPARE(error, 20.0);
    QCOMPARE(pTerm, 40.0);
    QCOMPARE(output, 40.0);
    QCOMPARE(fb.m_lastOutputEvent, QStringLiteral("CYCLED"));
}

void TestPIDBlock::piWithIntegralClamp()
{
    PIDBlock fb;
    ECCEngine engine;

    for (auto &di : fb.dataInputs) {
        if (di.name == QStringLiteral("KP"))         di.value = QVariant(1.0);
        else if (di.name == QStringLiteral("KI"))     di.value = QVariant(2.0);
        else if (di.name == QStringLiteral("KD"))     di.value = QVariant(0.0);
        else if (di.name == QStringLiteral("SETPOINT")) di.value = QVariant(100.0);
        else if (di.name == QStringLiteral("PV"))     di.value = QVariant(80.0);
        else if (di.name == QStringLiteral("INTEGRAL_LIMIT_MIN")) di.value = QVariant(-50.0);
        else if (di.name == QStringLiteral("INTEGRAL_LIMIT_MAX")) di.value = QVariant(50.0);
    }

    engine.onEvent(&fb, QStringLiteral("CYCLE"));
    double pTerm = 0.0, iTerm = 0.0, output = 0.0;
    for (const auto &dout : fb.dataOutputs) {
        if (dout.name == QStringLiteral("P_TERM"))   pTerm = dout.value.toDouble();
        else if (dout.name == QStringLiteral("I_TERM")) iTerm = dout.value.toDouble();
        else if (dout.name == QStringLiteral("OUTPUT")) output = dout.value.toDouble();
    }
    QCOMPARE(pTerm, 20.0);
    QCOMPARE(iTerm, 40.0);
    QCOMPARE(output, 60.0);

    engine.onEvent(&fb, QStringLiteral("CYCLE"));
    for (const auto &dout : fb.dataOutputs) {
        if (dout.name == QStringLiteral("I_TERM")) iTerm = dout.value.toDouble();
        else if (dout.name == QStringLiteral("OUTPUT")) output = dout.value.toDouble();
    }
    QCOMPARE(iTerm, 50.0);
    QCOMPARE(output, 70.0);
}

void TestPIDBlock::pdController()
{
    PIDBlock fb;
    ECCEngine engine;

    for (auto &di : fb.dataInputs) {
        if (di.name == QStringLiteral("KP"))         di.value = QVariant(1.0);
        else if (di.name == QStringLiteral("KI"))     di.value = QVariant(0.0);
        else if (di.name == QStringLiteral("KD"))     di.value = QVariant(3.0);
        else if (di.name == QStringLiteral("SETPOINT")) di.value = QVariant(100.0);
        else if (di.name == QStringLiteral("PV"))     di.value = QVariant(80.0);
    }

    engine.onEvent(&fb, QStringLiteral("CYCLE"));
    double dTerm1 = 0.0;
    for (const auto &dout : fb.dataOutputs) {
        if (dout.name == QStringLiteral("D_TERM")) dTerm1 = dout.value.toDouble();
    }
    QCOMPARE(dTerm1, 0.0);

    for (auto &di : fb.dataInputs) {
        if (di.name == QStringLiteral("PV")) di.value = QVariant(90.0);
    }
    engine.onEvent(&fb, QStringLiteral("CYCLE"));
    double dTerm2 = 0.0;
    for (const auto &dout : fb.dataOutputs) {
        if (dout.name == QStringLiteral("D_TERM")) dTerm2 = dout.value.toDouble();
    }
    QCOMPARE(dTerm2, -30.0);
}

void TestPIDBlock::setpointTracking()
{
    PIDBlock fb;
    ECCEngine engine;

    for (auto &di : fb.dataInputs) {
        if (di.name == QStringLiteral("KP"))         di.value = QVariant(0.0);
        else if (di.name == QStringLiteral("KI"))     di.value = QVariant(1.0);
        else if (di.name == QStringLiteral("KD"))     di.value = QVariant(0.0);
        else if (di.name == QStringLiteral("SETPOINT")) di.value = QVariant(100.0);
        else if (di.name == QStringLiteral("PV"))     di.value = QVariant(0.0);
    }

    for (int i = 0; i < 5; ++i)
        engine.onEvent(&fb, QStringLiteral("CYCLE"));

    double output = 0.0;
    for (const auto &dout : fb.dataOutputs) {
        if (dout.name == QStringLiteral("OUTPUT"))
            output = dout.value.toDouble();
    }
    QCOMPARE(output, 100.0);
}

void TestPIDBlock::errorOnNegativeKp()
{
    PIDBlock fb;
    ECCEngine engine;

    for (auto &di : fb.dataInputs) {
        if (di.name == QStringLiteral("KP")) di.value = QVariant(-1.0);
    }
    engine.onEvent(&fb, QStringLiteral("CYCLE"));

    QCOMPARE(fb.m_lastOutputEvent, QStringLiteral("ERROR"));
}

void TestPIDBlock::serializationWithState()
{
    PIDBlock fb;
    ECCEngine engine;

    for (auto &di : fb.dataInputs) {
        if (di.name == QStringLiteral("KP"))         di.value = QVariant(1.0);
        else if (di.name == QStringLiteral("KI"))     di.value = QVariant(1.0);
        else if (di.name == QStringLiteral("SETPOINT")) di.value = QVariant(100.0);
        else if (di.name == QStringLiteral("PV"))     di.value = QVariant(0.0);
    }
    engine.onEvent(&fb, QStringLiteral("CYCLE"));

    QJsonObject json = fb.toJson();
    QCOMPARE(json.value(QStringLiteral("blockType")).toString(), QStringLiteral("PIDBlock"));

    PIDBlock restored;
    restored.fromJson(json);
    QCOMPARE(restored.integralAccum(), fb.integralAccum());
    QCOMPARE(restored.prevError(), fb.prevError());

    for (auto &di : restored.dataInputs) {
        if (di.name == QStringLiteral("PV")) di.value = QVariant(50.0);
    }
    engine.onEvent(&restored, QStringLiteral("CYCLE"));

    double output = 0.0;
    for (const auto &dout : restored.dataOutputs) {
        if (dout.name == QStringLiteral("OUTPUT")) {
            output = dout.value.toDouble();
            break;
        }
    }
    QVERIFY(output > 0.0);
}

void TestPIDBlock::zeroSetpointAndPV()
{
    PIDBlock fb;
    ECCEngine engine;

    for (auto &di : fb.dataInputs) {
        if (di.name == QStringLiteral("KP"))         di.value = QVariant(2.0);
        else if (di.name == QStringLiteral("KI"))     di.value = QVariant(0.5);
        else if (di.name == QStringLiteral("SETPOINT")) di.value = QVariant(0.0);
        else if (di.name == QStringLiteral("PV"))     di.value = QVariant(0.0);
    }
    engine.onEvent(&fb, QStringLiteral("CYCLE"));

    double error = 999.0, output = 999.0;
    for (const auto &dout : fb.dataOutputs) {
        if (dout.name == QStringLiteral("ERROR_VAL")) error = dout.value.toDouble();
        else if (dout.name == QStringLiteral("OUTPUT")) output = dout.value.toDouble();
    }
    QCOMPARE(error, 0.0);
    QCOMPARE(output, 0.0);
    QCOMPARE(fb.m_lastOutputEvent, QStringLiteral("CYCLED"));
}

void TestPIDBlock::negativeKdIsError()
{
    PIDBlock fb;
    ECCEngine engine;

    for (auto &di : fb.dataInputs) {
        if (di.name == QStringLiteral("KD")) di.value = QVariant(-0.1);
    }
    engine.onEvent(&fb, QStringLiteral("CYCLE"));

    QCOMPARE(fb.m_lastOutputEvent, QStringLiteral("ERROR"));
}

void TestPIDBlock::allZeroGains()
{
    PIDBlock fb;
    ECCEngine engine;

    for (auto &di : fb.dataInputs) {
        if (di.name == QStringLiteral("KP"))         di.value = QVariant(0.0);
        else if (di.name == QStringLiteral("KI"))     di.value = QVariant(0.0);
        else if (di.name == QStringLiteral("KD"))     di.value = QVariant(0.0);
        else if (di.name == QStringLiteral("SETPOINT")) di.value = QVariant(100.0);
        else if (di.name == QStringLiteral("PV"))     di.value = QVariant(0.0);
    }
    engine.onEvent(&fb, QStringLiteral("CYCLE"));

    double output = 999.0;
    for (const auto &dout : fb.dataOutputs) {
        if (dout.name == QStringLiteral("OUTPUT")) output = dout.value.toDouble();
    }
    QCOMPARE(output, 0.0);
    QCOMPARE(fb.m_lastOutputEvent, QStringLiteral("CYCLED"));
}


// ═══════════════════════════════════════════════════════════════
//  Serializer 工厂测试（集成）
// ═══════════════════════════════════════════════════════════════

class TestSerializerFactory : public QObject
{
    Q_OBJECT

private:
    static DeviceModel *createModelWithBlock(const QJsonObject &fbJson)
    {
        QJsonObject root;
        root[QStringLiteral("name")] = QStringLiteral("TestDevice");
        root[QStringLiteral("deviceId")] = QStringLiteral("D1");
        root[QStringLiteral("description")] = QStringLiteral("Test");

        QJsonObject resource;
        resource[QStringLiteral("name")] = QStringLiteral("R1");

        QJsonObject network;
        network[QStringLiteral("name")] = QStringLiteral("Net1");
        QJsonArray fbArr;
        fbArr.append(fbJson);
        network[QStringLiteral("functionBlocks")] = fbArr;
        network[QStringLiteral("eventConnections")] = QJsonArray();
        network[QStringLiteral("dataConnections")] = QJsonArray();
        resource[QStringLiteral("fbNetwork")] = network;

        QJsonArray resources;
        resources.append(resource);
        root[QStringLiteral("resources")] = resources;

        return Serializer::deserialize(QJsonDocument(root), nullptr);
    }

private slots:
    void createAIBlockFromJson();
    void createPIDBlockFromJson();
    void unknownBlockTypeFallsback();
    void createAllBlockTypes();
};

void TestSerializerFactory::createAIBlockFromJson()
{
    QJsonObject json;
    json[QStringLiteral("fbType")] = QStringLiteral("BASIC");
    json[QStringLiteral("blockType")] = QStringLiteral("AIBlock");
    json[QStringLiteral("name")] = QStringLiteral("AI_1");

    DeviceModel *model = createModelWithBlock(json);
    QVERIFY(model != nullptr);

    auto *aiBlock = qobject_cast<AIBlock *>(
        model->resources.first()->fbNetwork()->functionBlocks.first());
    QVERIFY(aiBlock != nullptr);
    QCOMPARE(aiBlock->name(), QStringLiteral("AI_1"));

    delete model;
}

void TestSerializerFactory::createPIDBlockFromJson()
{
    QJsonObject json;
    json[QStringLiteral("fbType")] = QStringLiteral("BASIC");
    json[QStringLiteral("blockType")] = QStringLiteral("PIDBlock");
    json[QStringLiteral("name")] = QStringLiteral("PID_1");

    DeviceModel *model = createModelWithBlock(json);
    QVERIFY(model != nullptr);

    auto *pidBlock = qobject_cast<PIDBlock *>(
        model->resources.first()->fbNetwork()->functionBlocks.first());
    QVERIFY(pidBlock != nullptr);
    QCOMPARE(pidBlock->name(), QStringLiteral("PID_1"));

    delete model;
}

void TestSerializerFactory::unknownBlockTypeFallsback()
{
    QJsonObject json;
    json[QStringLiteral("fbType")] = QStringLiteral("BASIC");
    json[QStringLiteral("blockType")] = QStringLiteral("UnknownType");
    json[QStringLiteral("name")] = QStringLiteral("Generic");

    DeviceModel *model = createModelWithBlock(json);
    QVERIFY(model != nullptr);

    FunctionBlock *fb = model->resources.first()->fbNetwork()->functionBlocks.first();
    QVERIFY(fb != nullptr);
    QCOMPARE(fb->name(), QStringLiteral("Generic"));

    QVERIFY(qobject_cast<AIBlock *>(fb) == nullptr);
    QVERIFY(qobject_cast<PIDBlock *>(fb) == nullptr);

    delete model;
}

void TestSerializerFactory::createAllBlockTypes()
{
    const QStringList types = {QStringLiteral("AIBlock"), QStringLiteral("AOBlock"),
                               QStringLiteral("DIBlock"), QStringLiteral("DOBlock"),
                               QStringLiteral("PIDBlock")};
    for (const auto &type : types) {
        QJsonObject json;
        json[QStringLiteral("fbType")] = QStringLiteral("BASIC");
        json[QStringLiteral("blockType")] = type;
        json[QStringLiteral("name")] = type;

        DeviceModel *model = createModelWithBlock(json);
        QVERIFY(model != nullptr);

        FunctionBlock *fb = model->resources.first()->fbNetwork()->functionBlocks.first();
        QVERIFY(fb != nullptr);
        QCOMPARE(fb->name(), type);

        delete model;
    }
}


// ═══════════════════════════════════════════════════════════════
//  Main
// ═══════════════════════════════════════════════════════════════

int main(int argc, char *argv[])
{
    int failures = 0;

    TestAIBlock   tcAI;
    TestAOBlock   tcAO;
    TestDIBlock   tcDI;
    TestDOBlock   tcDO;
    TestPIDBlock  tcPID;
    TestSerializerFactory tcFactory;

    failures += QTest::qExec(&tcAI,      argc, argv);
    failures += QTest::qExec(&tcAO,      argc, argv);
    failures += QTest::qExec(&tcDI,      argc, argv);
    failures += QTest::qExec(&tcDO,      argc, argv);
    failures += QTest::qExec(&tcPID,     argc, argv);
    failures += QTest::qExec(&tcFactory, argc, argv);

    return failures;
}

#include "test_basic_blocks.moc"
