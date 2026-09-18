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

        QCOMPARE(fb.m_currentState, QStringLiteral("RUNNING"));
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

        QCOMPARE(fb.m_currentState, QStringLiteral("IDLE"));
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

        QCOMPARE(fb.m_currentState, QStringLiteral("ACTIVE"));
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

        QCOMPARE(fb.m_currentState, QStringLiteral("S2"));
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

        QCOMPARE(fb.m_currentState, QStringLiteral("S1"));
        QVERIFY(fb.executedAlgorithms.isEmpty());
    }

    // ── 测试 3：无匹配转移 ───────────────────────────────────────────────
    void unknownEventKeepsCurrentState()
    {
        TestFunctionBlock fb;
        setupSimpleECC(&fb);

        ECCEngine engine;
        engine.onEvent(&fb, QStringLiteral("START_EVENT"));
        QCOMPARE(fb.m_currentState, QStringLiteral("RUNNING"));

        const QString savedState = fb.m_currentState;
        const int savedAlgoCount = fb.executedAlgorithms.size();

        engine.onEvent(&fb, QStringLiteral("UNKNOWN_EVENT"));

        QCOMPARE(fb.m_currentState, savedState);
        QCOMPARE(fb.executedAlgorithms.size(), savedAlgoCount);
    }

    void eventMatchesButSourceStateDiffers()
    {
        TestFunctionBlock fb;
        setupSimpleECC(&fb);

        ECCEngine engine;
        engine.onEvent(&fb, QStringLiteral("START_EVENT"));
        QCOMPARE(fb.m_currentState, QStringLiteral("RUNNING"));

        const QString savedState = fb.m_currentState;
        const int savedAlgoCount = fb.executedAlgorithms.size();

        engine.onEvent(&fb, QStringLiteral("START_EVENT"));

        QCOMPARE(fb.m_currentState, savedState);
        QCOMPARE(fb.executedAlgorithms.size(), savedAlgoCount);
    }

    void initialStateIsSetOnFirstEvent()
    {
        TestFunctionBlock fb;
        fb.ecc.initialState = QStringLiteral("RUNNING");

        ECState s;
        s.name = QStringLiteral("RUNNING");
        fb.ecc.states.append(s);

        QVERIFY(fb.m_currentState.isEmpty());

        ECCEngine engine;
        engine.onEvent(&fb, QStringLiteral("ANY_EVENT"));

        QCOMPARE(fb.m_currentState, QStringLiteral("RUNNING"));
    }

    void nullFunctionBlockIsSafe()
    {
        ECCEngine engine;
        engine.onEvent(nullptr, QStringLiteral("EV"));
    }

    // ── 边界/边缘测试 ──────────────────────────────────────────

    void emptyECCIsSafe()
    {
        TestFunctionBlock fb;
        // 不设置任何 ecc 数据 — 空的 states/transitions
        ECCEngine engine;
        engine.onEvent(&fb, QStringLiteral("EV"));
        // 不应崩溃 — 无状态转移，m_currentState 轮空
        QVERIFY(fb.executedAlgorithms.isEmpty());
    }

    void transitionWithEmptyEventName()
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
        t.eventInput.clear(); // 空事件名
        fb.ecc.transitions = { t };

        ECCEngine engine;
        engine.onEvent(&fb, QStringLiteral("EV")); // 任何非空事件都不匹配空名
        QCOMPARE(fb.m_currentState, QStringLiteral("S1"));
        QVERIFY(fb.executedAlgorithms.isEmpty());
    }

    void transitionToMissingTargetState()
    {
        TestFunctionBlock fb;
        fb.ecc.initialState = QStringLiteral("S1");

        ECState s1;
        s1.name = QStringLiteral("S1");
        fb.ecc.states = { s1 };

        ECTransition t;
        t.sourceState = QStringLiteral("S1");
        t.targetState = QStringLiteral("NON_EXISTENT"); // 目标不在 states 中
        t.eventInput = QStringLiteral("EV");
        fb.ecc.transitions = { t };

        ECCEngine engine;
        engine.onEvent(&fb, QStringLiteral("EV"));
        // 状态机改变 m_currentState，但 findState 返回 null，无算法执行
        QCOMPARE(fb.m_currentState, QStringLiteral("NON_EXISTENT"));
        QVERIFY(fb.executedAlgorithms.isEmpty());
    }

    void guardWithNonExistentDataPort()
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
        t.guardCondition = QStringLiteral("ghostVar > 0"); // 不存在的端口
        fb.ecc.transitions = { t };

        ECCEngine engine;
        engine.onEvent(&fb, QStringLiteral("EV"));
        // findDataValue 返回无效 Variant → guard 返回 false → 转移被阻止
        QCOMPARE(fb.m_currentState, QStringLiteral("S1"));
        QVERIFY(fb.executedAlgorithms.isEmpty());
    }

    void guardBooleanCheckTruthyValue()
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
        t.guardCondition = QStringLiteral("flag"); // 无运算符 → 布尔检查
        fb.ecc.transitions = { t };

        VariantDataPort dout;
        dout.name = QStringLiteral("flag");
        dout.value = QVariant(true);
        dout.isInput = false;
        fb.dataOutputs.append(dout);

        ECCEngine engine;
        engine.onEvent(&fb, QStringLiteral("EV"));
        QCOMPARE(fb.m_currentState, QStringLiteral("S2"));
        QCOMPARE(fb.executedAlgorithms.size(), 1);
    }

    void guardBooleanCheckFalsyValue()
    {
        TestFunctionBlock fb;
        fb.ecc.initialState = QStringLiteral("S1");

        ECState s1, s2;
        s1.name = QStringLiteral("S1");
        s2.name = QStringLiteral("S2");
        fb.ecc.states = { s1, s2 };

        ECTransition t;
        t.sourceState = QStringLiteral("S1");
        t.targetState = QStringLiteral("S2");
        t.eventInput = QStringLiteral("EV");
        t.guardCondition = QStringLiteral("flag");
        fb.ecc.transitions = { t };

        VariantDataPort dout;
        dout.name = QStringLiteral("flag");
        dout.value = QVariant(false);
        dout.isInput = false;
        fb.dataOutputs.append(dout);

        ECCEngine engine;
        engine.onEvent(&fb, QStringLiteral("EV"));
        QCOMPARE(fb.m_currentState, QStringLiteral("S1"));
    }

    void firstMatchingTransitionWins()
    {
        TestFunctionBlock fb;
        fb.ecc.initialState = QStringLiteral("S1");

        ECState s1, s2, s3;
        s1.name = QStringLiteral("S1");
        s2.name = QStringLiteral("S2");
        s2.actions = { QStringLiteral("first") };
        s3.name = QStringLiteral("S3");
        s3.actions = { QStringLiteral("second") };
        fb.ecc.states = { s1, s2, s3 };

        // 两个转移都匹配 S1 + EV，只有第一个应生效
        ECTransition t1, t2;
        t1.sourceState = QStringLiteral("S1");
        t1.targetState = QStringLiteral("S2");
        t1.eventInput = QStringLiteral("EV");
        t2.sourceState = QStringLiteral("S1");
        t2.targetState = QStringLiteral("S3");
        t2.eventInput = QStringLiteral("EV");
        fb.ecc.transitions = { t1, t2 };

        ECCEngine engine;
        engine.onEvent(&fb, QStringLiteral("EV"));
        QCOMPARE(fb.m_currentState, QStringLiteral("S2"));
        QCOMPARE(fb.executedAlgorithms.size(), 1);
        QCOMPARE(fb.executedAlgorithms.at(0), QStringLiteral("first"));
    }
};

QTEST_MAIN(TestECCEngine)
#include "test_ecc_engine.moc"
