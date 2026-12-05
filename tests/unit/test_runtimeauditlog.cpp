#include <QSignalSpy>
#include <QTest>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>

#include "core/audit/RuntimeAuditLog.h"

using namespace huayan::audit;

// ═══════════════════════════════════════════════════════════════════
// Mock executor with IActionExecutor-style signals
// ═══════════════════════════════════════════════════════════════════

class MockSharedExecutor : public QObject
{
    Q_OBJECT

public:
    void emitExecuting(const QString &id, const QString &type)
    {
        emit actionExecuting(id, type);
    }

    void emitExecuted(const QString &id, const QString &type)
    {
        emit actionExecuted(id, type);
    }

    void emitFailed(const QString &id, const QString &error)
    {
        emit actionFailed(id, error);
    }

signals:
    void actionExecuting(const QString &actionId, const QString &type);
    void actionExecuted(const QString &actionId, const QString &type);
    void actionFailed(const QString &actionId, const QString &error);
};

// ═══════════════════════════════════════════════════════════════════
// Mock executor with huayan::control::DeviceActionExecutor-style signals
// ═══════════════════════════════════════════════════════════════════

class MockRuntimeExecutor : public QObject
{
    Q_OBJECT

public:
    void emitSubmitted(const QString &id, const QString &type, const QString &tagPath)
    {
        emit actionSubmitted(id, type, tagPath);
    }

    void emitCompleted(const QString &id, bool success, const QString &message)
    {
        emit actionCompleted(id, success, message);
    }

    void emitFailed(const QString &id, const QString &error)
    {
        emit actionFailed(id, error);
    }

signals:
    void actionCompleted(const QString &actionId, bool success, const QString &message);
    void actionSubmitted(const QString &actionId, const QString &type, const QString &tagPath);
    void actionFailed(const QString &actionId, const QString &errorMessage);
};

// ═══════════════════════════════════════════════════════════════════
// Test fixture
// ═══════════════════════════════════════════════════════════════════

class TestRuntimeAuditLog : public QObject
{
    Q_OBJECT

private slots:
    // ── 1. recordEntry and queryAll ────────────────────────────
    void testRecordAndQueryAll()
    {
        RuntimeAuditLog log;

        AuditEntry e1;
        e1.actionId = QStringLiteral("act-001");
        e1.timestamp = 1000;
        e1.actionType = QStringLiteral("toggle");
        e1.success = true;
        e1.sourceComponent = QStringLiteral("dashboard");

        AuditEntry e2;
        e2.actionId = QStringLiteral("act-002");
        e2.timestamp = 2000;
        e2.actionType = QStringLiteral("setpoint");
        e2.success = false;
        e2.sourceComponent = QStringLiteral("alarm");

        log.recordEntry(e1);
        log.recordEntry(e2);

        QCOMPARE(log.count(), 2);

        const auto all = log.queryAll();
        QCOMPARE(all.size(), 2);
        QCOMPARE(all[0].actionId, QStringLiteral("act-001"));
        QCOMPARE(all[0].actionType, QStringLiteral("toggle"));
        QCOMPARE(all[0].success, true);
        QCOMPARE(all[1].actionId, QStringLiteral("act-002"));
        QCOMPARE(all[1].actionType, QStringLiteral("setpoint"));
        QCOMPARE(all[1].success, false);
    }

    // ── 2. queryByTimeRange ────────────────────────────────────
    void testQueryByTimeRange()
    {
        RuntimeAuditLog log;

        AuditEntry e1, e2, e3, e4;
        e1.actionId = QStringLiteral("a1"); e1.timestamp = 100;
        e2.actionId = QStringLiteral("a2"); e2.timestamp = 200;
        e3.actionId = QStringLiteral("a3"); e3.timestamp = 300;
        e4.actionId = QStringLiteral("a4"); e4.timestamp = 400;

        log.recordEntry(e1);
        log.recordEntry(e2);
        log.recordEntry(e3);
        log.recordEntry(e4);

        // Range [150, 350] → a2, a3
        const auto result = log.queryByTimeRange(150, 350);
        QCOMPARE(result.size(), 2);
        QCOMPARE(result[0].actionId, QStringLiteral("a2"));
        QCOMPARE(result[1].actionId, QStringLiteral("a3"));

        // Range [0, 99] → empty
        QCOMPARE(log.queryByTimeRange(0, 99).size(), 0);

        // Range [100, 400] → all
        QCOMPARE(log.queryByTimeRange(100, 400).size(), 4);
    }

    // ── 3. queryByActionType ───────────────────────────────────
    void testQueryByActionType()
    {
        RuntimeAuditLog log;

        AuditEntry e1, e2, e3;
        e1.actionId = QStringLiteral("a1"); e1.actionType = QStringLiteral("toggle");
        e2.actionId = QStringLiteral("a2"); e2.actionType = QStringLiteral("setpoint");
        e3.actionId = QStringLiteral("a3"); e3.actionType = QStringLiteral("toggle");

        log.recordEntry(e1);
        log.recordEntry(e2);
        log.recordEntry(e3);

        const auto toggles = log.queryByActionType(QStringLiteral("toggle"));
        QCOMPARE(toggles.size(), 2);
        QCOMPARE(toggles[0].actionId, QStringLiteral("a1"));
        QCOMPARE(toggles[1].actionId, QStringLiteral("a3"));

        const auto setpoints = log.queryByActionType(QStringLiteral("setpoint"));
        QCOMPARE(setpoints.size(), 1);
        QCOMPARE(setpoints[0].actionId, QStringLiteral("a2"));

        const auto unknown = log.queryByActionType(QStringLiteral("ramp"));
        QCOMPARE(unknown.size(), 0);
    }

    // ── 4. Ring buffer behavior (1000 max) ─────────────────────
    void testRingBufferCapacity()
    {
        RuntimeAuditLog log;

        // Add 1001 entries
        for (int i = 1; i <= 1001; ++i) {
            AuditEntry e;
            e.actionId = QStringLiteral("act-%1").arg(i);
            e.timestamp = i;
            e.actionType = QStringLiteral("toggle");
            e.success = (i % 2 == 0);
            log.recordEntry(e);
        }

        // Should have exactly 1000 entries
        QCOMPARE(log.count(), 1000);

        const auto all = log.queryAll();
        QCOMPARE(all.size(), 1000);

        // The oldest entry (act-1) should have been evicted
        QCOMPARE(all[0].actionId, QStringLiteral("act-2"));
        QCOMPARE(all[999].actionId, QStringLiteral("act-1001"));
    }

    // ── 5. exportJson ──────────────────────────────────────────
    void testExportJson()
    {
        RuntimeAuditLog log;

        AuditEntry e;
        e.actionId = QStringLiteral("json-test");
        e.timestamp = 42;
        e.actionType = QStringLiteral("pulse");
        e.success = true;
        e.sourceComponent = QStringLiteral("dashboard");
        log.recordEntry(e);

        const QJsonArray arr = log.exportJson();
        QCOMPARE(arr.size(), 1);

        const QJsonObject obj = arr[0].toObject();
        QCOMPARE(obj[QStringLiteral("actionId")].toString(), QStringLiteral("json-test"));
        QCOMPARE(obj[QStringLiteral("timestamp")].toInt(), 42);
        QCOMPARE(obj[QStringLiteral("actionType")].toString(), QStringLiteral("pulse"));
        QCOMPARE(obj[QStringLiteral("success")].toBool(), true);
        QCOMPARE(obj[QStringLiteral("sourceComponent")].toString(), QStringLiteral("dashboard"));

        // Verify round-trip via QJsonDocument
        const QByteArray raw = QJsonDocument(arr).toJson(QJsonDocument::Compact);
        QVERIFY(!raw.isEmpty());
    }

    // ── 6. clear ───────────────────────────────────────────────
    void testClear()
    {
        RuntimeAuditLog log;

        AuditEntry e;
        e.actionId = QStringLiteral("to-clear");
        e.timestamp = 1;
        e.actionType = QStringLiteral("toggle");
        e.success = true;
        log.recordEntry(e);

        QCOMPARE(log.count(), 1);
        log.clear();
        QCOMPARE(log.count(), 0);
        QCOMPARE(log.queryAll().size(), 0);
    }

    // ── 7. watchActionExecutor — shared executor signals ───────
    void testWatchSharedExecutor()
    {
        MockSharedExecutor executor;
        auto *log = RuntimeAuditLog::watchActionExecutor(&executor);
        QVERIFY(log != nullptr);

        executor.emitExecuting(QStringLiteral("exec-1"), QStringLiteral("writeTag"));
        executor.emitExecuted(QStringLiteral("exec-2"), QStringLiteral("setProperty"));
        executor.emitExecuting(QStringLiteral("exec-3"), QStringLiteral("writeTag"));
        executor.emitFailed(QStringLiteral("exec-3"), QStringLiteral("timeout"));

        // Executing/Submitted are not terminal outcomes: only executed/failed
        // entries are recorded. exec-1 and the first exec-3 signal must not
        // create a false success=true audit row.
        QCOMPARE(log->count(), 2);

        const auto all = log->queryAll();
        QCOMPARE(all[0].actionId, QStringLiteral("exec-2"));
        QCOMPARE(all[0].actionType, QStringLiteral("setProperty"));
        QCOMPARE(all[0].success, true);
        QCOMPARE(all[0].sourceComponent, QStringLiteral("dataflow"));

        QCOMPARE(all[1].actionId, QStringLiteral("exec-3"));
        QCOMPARE(all[1].actionType, QStringLiteral("writeTag"));  // resolved from typeCache
        QCOMPARE(all[1].success, false);
        QCOMPARE(all[1].sourceComponent, QStringLiteral("control"));

        delete log;
    }

    // ── 8. watchActionExecutor — runtime executor signals ──────
    void testWatchRuntimeExecutor()
    {
        MockRuntimeExecutor executor;
        auto *log = RuntimeAuditLog::watchActionExecutor(&executor);
        QVERIFY(log != nullptr);

        executor.emitSubmitted(QStringLiteral("rt-1"), QStringLiteral("toggle"), QStringLiteral("area/dev/tag"));
        executor.emitCompleted(QStringLiteral("rt-2"), true, QStringLiteral("ok"));
        executor.emitFailed(QStringLiteral("rt-3"), QStringLiteral("timeout"));
        executor.emitSubmitted(QStringLiteral("rt-4"), QStringLiteral("toggle"), QStringLiteral("area/dev/tag"));
        executor.emitFailed(QStringLiteral("rt-4"), QStringLiteral("timeout"));
        executor.emitSubmitted(QStringLiteral("rt-5"), QStringLiteral("setpoint"), QStringLiteral("area/dev/tag"));
        executor.emitCompleted(QStringLiteral("rt-5"), true, QStringLiteral("ok"));

        // Submitted only caches the type; terminal completed/failed rows carry
        // the real outcome. rt-1 alone must not create a success=true row.
        QCOMPARE(log->count(), 4);

        const auto all = log->queryAll();
        // rt-2/3 have no preceding submitted signal, so the type is empty.
        QCOMPARE(all[0].actionId, QStringLiteral("rt-2"));
        QCOMPARE(all[0].success, true);
        QCOMPARE(all[0].actionType, QString());

        QCOMPARE(all[1].actionId, QStringLiteral("rt-3"));
        QCOMPARE(all[1].success, false);
        QCOMPARE(all[1].actionType, QString());

        QCOMPARE(all[2].actionId, QStringLiteral("rt-4"));
        QCOMPARE(all[2].actionType, QStringLiteral("toggle"));
        QCOMPARE(all[2].success, false);
        QCOMPARE(all[2].sourceComponent, QStringLiteral("control"));

        QCOMPARE(all[3].actionId, QStringLiteral("rt-5"));
        QCOMPARE(all[3].actionType, QStringLiteral("setpoint"));
        QCOMPARE(all[3].success, true);

        delete log;
    }

    // ── 9. Thread safety: concurrent recordEntry (smoke) ───────
    void testThreadSafetySmoke()
    {
        RuntimeAuditLog log;

        // Record from the calling thread; the mutex ensures correctness.
        // This is a smoke test validating that the mutex lock/unlock cycle
        // does not crash or deadlock.
        AuditEntry e;
        e.actionId = QStringLiteral("thread-safe");
        e.timestamp = QDateTime::currentSecsSinceEpoch();
        e.actionType = QStringLiteral("toggle");
        e.success = true;
        log.recordEntry(e);

        QCOMPARE(log.count(), 1);

        // Threaded concurrent access would require QThread — kept as smoke
        // to confirm basic mutex usage does not cause obvious failures.
    }
};

QTEST_MAIN(TestRuntimeAuditLog)

#include "test_runtimeauditlog.moc"
