#include <QtTest>
#include <QSignalSpy>
#include "../shared/core/services/impl/modbusadapter.h"

#include <sys/socket.h>
#include <unistd.h>
#include <thread>

// ── Socket-pair test helper ─────────────────────────────────

/**
 * Creates a connected socket pair. One end is given to ModbusAdapter
 * via setTestSocket, the other end is used by the test to simulate
 * Modbus TCP responses.
 */
struct ModbusTestPair {
    int testFd = -1;   // test side (reads requests, writes responses)
    int adapterFd = -1; // adapter side (to be injected via setTestSocket)
    std::thread thr;

    bool create() {
        int fds[2];
        if (socketpair(AF_UNIX, SOCK_STREAM, 0, fds) < 0)
            return false;
        testFd = fds[0];
        adapterFd = fds[1];
        return true;
    }

    void startResponder() {
        thr = std::thread([this]() {
            uint8_t buf[256];
            for (int i = 0; i < 3; i++) {
                ssize_t n = read(testFd, buf, sizeof(buf));
                if (n < 8) break;
                uint16_t tid = (buf[0] << 8) | buf[1];
                uint8_t fc = buf[7];
                uint8_t ui = buf[6];
                uint16_t val;
                if (fc == 0x03) val = 100;      // holding → temp
                else if (fc == 0x04) val = 300;  // input → pres
                else if (fc == 0x01) val = 1;    // coil
                else break;
                uint8_t rsp[12];
                int byteCount = (fc == 0x01) ? 1 : 2; // coil=1 byte, register=2 bytes
                rsp[0] = (tid >> 8) & 0xFF; rsp[1] = tid & 0xFF;
                rsp[2] = 0; rsp[3] = 0;
                rsp[4] = 0; rsp[5] = 5;
                rsp[6] = ui; rsp[7] = fc;
                rsp[8] = byteCount;
                if (fc == 0x01) {
                    rsp[9] = val & 0xFF; // coil: single byte
                    write(testFd, rsp, 10);
                } else {
                    rsp[9] = (val >> 8) & 0xFF; rsp[10] = val & 0xFF;
                    write(testFd, rsp, 11);
                }
            }
        });
    }

    void closeFds() {
        if (testFd >= 0) { close(testFd); testFd = -1; }
        if (adapterFd >= 0) { close(adapterFd); adapterFd = -1; }
    }

    void stop() {
        closeFds();
        if (thr.joinable()) thr.join();
    }
};

// ── Tests ───────────────────────────────────────────────────

class TestModbusAdapter : public QObject
{
    Q_OBJECT

private slots:
    void testConfigureThreePoints();
    void testAdapterType();
    void testReadTagUnconfigured();
    void testThreePointsReadSuccess();
    void testQualityOnReadFailure();
};

void TestModbusAdapter::testConfigureThreePoints()
{
    ModbusAdapter a;
    QVariantMap c; c["host"] = "127.0.0.1"; c["port"] = 502;
    QVariantList m;
    QVariantMap p;
    p["tagName"] = "t1"; p["address"] = 0; p["registerType"] = "holding"; p["dataType"] = "uint16"; p["quantity"] = 1; m.append(p);
    p["tagName"] = "t2"; p["address"] = 10; p["registerType"] = "input"; p["quantity"] = 1; m.append(p);
    p["tagName"] = "t3"; p["address"] = 0; p["registerType"] = "coil"; p["quantity"] = 1; m.append(p);
    c["tagMappings"] = m;
    a.configure(c);
    QCOMPARE(a.adapterType(), QString("modbusTcp"));
    QCOMPARE(a.readTag("nonexistent"), false);
}

void TestModbusAdapter::testAdapterType()
{
    ModbusAdapter a;
    QCOMPARE(a.adapterType(), QString("modbusTcp"));
}

void TestModbusAdapter::testReadTagUnconfigured()
{
    ModbusAdapter a;
    QCOMPARE(a.readTag("any"), false);
}

void TestModbusAdapter::testThreePointsReadSuccess()
{
    ModbusTestPair pair;
    QVERIFY(pair.create());
    pair.startResponder();

    ModbusAdapter adapter;
    QSignalSpy vs(&adapter, SIGNAL(tagValueReceived(QString,QVariant)));
    QSignalSpy qs(&adapter, SIGNAL(tagQualityReceived(QString,int,QString)));

    QVariantMap c; c["host"] = "127.0.0.1"; c["port"] = 502; c["timeoutMs"] = 5000;
    QVariantList m;
    QVariantMap p;
    p["tagName"] = "temp"; p["address"] = 0; p["registerType"] = "holding"; p["dataType"] = "uint16"; p["quantity"] = 1; m.append(p);
    p["tagName"] = "pres"; p["address"] = 10; p["registerType"] = "input"; p["quantity"] = 1; m.append(p);
    p["tagName"] = "coil"; p["address"] = 0; p["registerType"] = "coil"; p["quantity"] = 1; m.append(p);
    c["tagMappings"] = m;
    adapter.configure(c);

    adapter.setTestSocket(pair.adapterFd);
    pair.adapterFd = -1; // ownership transferred to adapter
    QVERIFY(adapter.isConnected());

    QVERIFY(adapter.readTag("temp"));
    QTest::qWait(50);
    QVERIFY(adapter.readTag("pres"));
    QTest::qWait(50);
    QVERIFY(adapter.readTag("coil"));

    QTest::qWait(200);
    pair.stop();

    QCOMPARE(vs.count(), 3);
    bool r1=false, r2=false, r3=false;
    for (int i = 0; i < vs.count(); i++) {
        QString n = vs.at(i).at(0).toString();
        QVariant v = vs.at(i).at(1);
        if (n == "temp" && v.toUInt() == 100) r1 = true;
        if (n == "pres" && v.toUInt() == 300) r2 = true;
        if (n == "coil" && v.toUInt() == 1) r3 = true;
    }
    QVERIFY(r1); QVERIFY(r2); QVERIFY(r3);
    QVERIFY(qs.count() >= 3);
}

void TestModbusAdapter::testQualityOnReadFailure()
{
    ModbusAdapter a;
    QSignalSpy qs(&a, SIGNAL(tagQualityReceived(QString,int,QString)));

    QVariantMap c; c["host"] = "127.0.0.1"; c["port"] = 1; c["timeoutMs"] = 100;
    QVariantList m;
    QVariantMap p; p["tagName"] = "f"; p["address"] = 0; p["registerType"] = "holding"; p["dataType"] = "uint16"; p["quantity"] = 1; m.append(p);
    c["tagMappings"] = m;
    a.configure(c);

    QCOMPARE(a.connect(), false);
    QCOMPARE(a.readTag("f"), false);
    QVERIFY(qs.count() > 0);
    int qv = qs.at(0).at(1).toInt();
    QVERIFY2(qv == 2 || qv == 3, QString("q=%1").arg(qv).toLatin1());
}

QTEST_MAIN(TestModbusAdapter)
#include "test_modbusadapter.moc"
