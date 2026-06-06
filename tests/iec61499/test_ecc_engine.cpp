#include <QTest>

#include "ECCEngine.h"
#include "FunctionBlock.h"

// ── 测试用具体功能块子类 ───────────────────────────────────────────────────

class TestFunctionBlock : public BasicFunctionBlock
{
    Q_OBJECT

public:
    using BasicFunctionBlock::BasicFunctionBlock;

    QStringList executedAlgorithms;

    void executeAlgorithm(const QString &name) override
    {
        executedAlgorithms.append(name);
    }
};

// ── 辅助 ────────────────────────────────────────────────────────────────────

static void setupSimpleECC(BasicFunctionBlock *fb)
{
    fb->ecc.initialState = QStringLiteral("START");

    ECState s1;
    s1.name = QStringLiteral("START");
    fb->ecc.states.append(s1);

    ECState s2;
    s2.name = QStringLiteral("RUNNING");
    s2.actions = { QStringLiteral("runAlgo") };
    fb->ecc.states.append(s2);

    ECTransition t1;
    t1.sourceState = QStringLiteral("START");
    t1.targetState = QStringLiteral("RUNNING");
    t1.eventInput = QStringLiteral("START_EVENT");
    fb->ecc.transitions.append(t1);
}

static void setupGuardedECC(BasicFunctionBlock *fb)
{
    fb->ecc.initialState = QStringLiteral("IDLE");

    ECState s1;
    s1.name = QStringLiteral("IDLE");
    fb->ecc.states.append(s1);

    ECState s2;
    s2.name = QStringLiteral("ACTIVE");
    s2.actions = { QStringLiteral("activateAlgo") };
    fb->ecc.states.append(s2);

    ECTransition t1;
    t1.sourceState = QStringLiteral("IDLE");
    t1.targetState = QStringLiteral("ACTIVE");
    t1.eventInput = QStringLiteral("TRIGGER");
    t1.guardCondition = QStringLiteral("sensorValue > 10");
    fb->ecc.transitions.append(t1);

    VariantDataPort dataPort;
    dataPort.name = QStringLiteral("sensorValue");
    dataPort.value = QVariant(0);
    dataPort.isInput = true;
    fb->dataInputs.append(dataPort);
}

// ── 测试类 ──────────────────────────────────────────────────────────────────

class TestECCEngine : public QObject
{
    Q_OBJECT

private slots:
    // ── 测试 1：基本转移 ─────────────────────────────────────────────────
    void basicTransitionChangesStateAndExecutesActions()
    {
        TestFunctionBlock fb;
        setupSimpleECC(&fb);

        ECCEngine engine;
        engine.onEvent(&fb, QStringLiteral("START_EVENT"));

        QCOMPARE(fb.currentState_, QStringLiteral("RUNNING"));
        QCOMPARE(fb.executedAlgorithms.size(), 1);
        QCOMPARE(fb.executedAlgorithms.at(0), QStringLiteral("runAlgo"));
    }

    // ── 测试 2：守卫条件 ─────────────────────────────────────────────────
    void guardBlocksTransitionWhenConditionFalse()
    {
        TestFunctionBlock fb;
        setupGuardedECC(&fb);

        ECCEngine engine;
        engine.onEvent(&fb, QStringLiteral("TRIGGER"));

        QCOMPARE(fb.currentState_, QStringLiteral("IDLE"));
        QVERIFY(fb.executedAlgorithms.isEmpty());
    }

    void guardAllowsTransitionWhenConditionTrue()
    {
        TestFunctionBlock fb;
        setupGuardedECC(&fb);

        for (auto &di : fb.dataInputs) {
            if (di.name == QStringLiteral("sensorValue"))
                di.value = QVariant(25);
        }

        ECCEngine engine;
        engine.onEvent(&fb, QStringLiteral("TRIGGER"));

        QCOMPARE(fb.currentState_, QStringLiteral("ACTIVE"));
        QCOMPARE(fb.executedAlgorithms.size(), 1);
        QCOMPARE(fb.executedAlgorithms.at(0), QStringLiteral("activateAlgo"));
    }

    void guardEqualsOperatorOnDataOutput()
    {
        TestFunctionBlock fb;
        fb.ecc.initialState = QStringLiteral("S1");

        ECState s1, s2;
        s1.name = QStringLiteral("S1");
        s2.name = QStringLiteral("S2");
        s2.actions = { QStringLiteral("algo") };
        fb.ecc.states = { s1, s2 };

        ECTransition t;
        t.sourceState = QStringLiteral("S1");
        t.targetState = QStringLiteral("S2");
        t.eventInput = QStringLiteral("EV");
        t.guardCondition = QStringLiteral("flag == true");
        fb.ecc.transitions = { t };

        VariantDataPort dout;
        dout.name = QStringLiteral("flag");
        dout.value = QVariant(true);
        dout.isInput = false;
        fb.dataOutputs.append(dout);

        ECCEngine engine;
        engine.onEvent(&fb, QStringLiteral("EV"));

        QCOMPARE(fb.currentState_, QStringLiteral("S2"));
        QCOMPARE(fb.executedAlgorithms.size(), 1);
    }

    void guardNotEqualsOperatorRejectsTransition()
    {
        TestFunctionBlock fb;
        fb.ecc.initialState = QStringLiteral("S1");

        ECState s1, s2;
        s1.name = QStringLiteral("S1");
        s2.name = QStringLiteral("S2");
        s2.actions = { QStringLiteral("algo") };
        fb.ecc.states = { s1, s2 };

        ECTransition t;
        t.sourceState = QStringLiteral("S1");
        t.targetState = QStringLiteral("S2");
        t.eventInput = QStringLiteral("EV");
        t.guardCondition = QStringLiteral("count != 42");
        fb.ecc.transitions = { t };

        VariantDataPort di;
        di.name = QStringLiteral("count");
        di.value = QVariant(42);
        di.isInput = true;
        fb.dataInputs.append(di);

        ECCEngine engine;
        engine.onEvent(&fb, QStringLiteral("EV"));

        QCOMPARE(fb.currentState_, QStringLiteral("S1"));
        QVERIFY(fb.executedAlgorithms.isEmpty());
    }

    // ── 测试 3：无匹配转移 ───────────────────────────────────────────────
    void unknownEventKeepsCurrentState()
    {
        TestFunctionBlock fb;
        setupSimpleECC(&fb);

        ECCEngine engine;
        engine.onEvent(&fb, QStringLiteral("START_EVENT"));
        QCOMPARE(fb.currentState_, QStringLiteral("RUNNING"));

        const QString savedState = fb.currentState_;
        const int savedAlgoCount = fb.executedAlgorithms.size();

        engine.onEvent(&fb, QStringLiteral("UNKNOWN_EVENT"));

        QCOMPARE(fb.currentState_, savedState);
        QCOMPARE(fb.executedAlgorithms.size(), savedAlgoCount);
    }

    void eventMatchesButSourceStateDiffers()
    {
        TestFunctionBlock fb;
        setupSimpleECC(&fb);

        ECCEngine engine;
        engine.onEvent(&fb, QStringLiteral("START_EVENT"));
        QCOMPARE(fb.currentState_, QStringLiteral("RUNNING"));

        const QString savedState = fb.currentState_;
        const int savedAlgoCount = fb.executedAlgorithms.size();

        engine.onEvent(&fb, QStringLiteral("START_EVENT"));

        QCOMPARE(fb.currentState_, savedState);
        QCOMPARE(fb.executedAlgorithms.size(), savedAlgoCount);
    }

    void initialStateIsSetOnFirstEvent()
    {
        TestFunctionBlock fb;
        fb.ecc.initialState = QStringLiteral("RUNNING");

        ECState s;
        s.name = QStringLiteral("RUNNING");
        fb.ecc.states.append(s);

        QVERIFY(fb.currentState_.isEmpty());

        ECCEngine engine;
        engine.onEvent(&fb, QStringLiteral("ANY_EVENT"));

        QCOMPARE(fb.currentState_, QStringLiteral("RUNNING"));
    }

    void nullFunctionBlockIsSafe()
    {
        ECCEngine engine;
        engine.onEvent(nullptr, QStringLiteral("EV"));
    }
};

QTEST_MAIN(TestECCEngine)
#include "test_ecc_engine.moc"
