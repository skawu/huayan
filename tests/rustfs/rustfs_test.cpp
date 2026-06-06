#include <QtTest>
#include <QTemporaryDir>
#include <QDir>
#include <QFile>
#include <QProcessEnvironment>

#include "local_fs_rustfs.h"

class TestRustFSInterface : public QObject
{
    Q_OBJECT

private slots:
    // ── 基本 put/get round-trip ─────────────────────────────

    void testPutGetSmallData();
    void testPutGetLargeData();     // > 1MB
    void testPutOverwrite();        // 覆盖已存在文件

    // ── get 边界 ────────────────────────────────────────────

    void testGetNonExistent();      // get 不存在的 key → 空

    // ── remove ──────────────────────────────────────────────

    void testRemoveExisting();      // remove 后 get 返回空
    void testRemoveNonExistent();   // remove 不存在 key → true

    // ── list ────────────────────────────────────────────────

    void testListWithPrefix();
    void testListAll();             // 空前缀列出全部

    // ── exists ──────────────────────────────────────────────

    void testExists();
    void testExistsNonExistent();
};

// ── 工具函数 ────────────────────────────────────────────────

static QString testRootDir()
{
    // 优先使用 RUSTFS_ROOT 环境变量（已在测试 Property 中设置）
    const auto env = QProcessEnvironment::systemEnvironment();
    if (env.contains(QStringLiteral("RUSTFS_ROOT"))) {
        return env.value(QStringLiteral("RUSTFS_ROOT"));
    }
    return QStringLiteral("/tmp/rustfs_test");
}

// ── 测试实现 ────────────────────────────────────────────────

void TestRustFSInterface::testPutGetSmallData()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());

    LocalFileSystemRustFS fs(tempDir.path());

    const QString key = QStringLiteral("small/test.txt");
    const QByteArray data("Hello, RustFS!");

    QVERIFY(fs.put(key, data));
    QByteArray result = fs.get(key);
    QCOMPARE(result, data);
}

void TestRustFSInterface::testPutGetLargeData()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());

    LocalFileSystemRustFS fs(tempDir.path());

    const QString key = QStringLiteral("large/data.bin");
    // 生成 ~2MB 数据
    QByteArray data;
    data.resize(2 * 1024 * 1024);
    for (int i = 0; i < data.size(); ++i) {
        data[i] = static_cast<char>(i % 256);
    }

    QVERIFY(fs.put(key, data));
    QByteArray result = fs.get(key);
    QCOMPARE(result.size(), data.size());
    QCOMPARE(result, data);
}

void TestRustFSInterface::testPutOverwrite()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());

    LocalFileSystemRustFS fs(tempDir.path());

    const QString key = QStringLiteral("overwrite/data.txt");
    const QByteArray data1("Version 1");
    const QByteArray data2("Version 2 - overwritten");

    QVERIFY(fs.put(key, data1));
    QCOMPARE(fs.get(key), data1);

    // 覆盖写
    QVERIFY(fs.put(key, data2));
    QCOMPARE(fs.get(key), data2);
}

void TestRustFSInterface::testGetNonExistent()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());

    LocalFileSystemRustFS fs(tempDir.path());

    QByteArray result = fs.get(QStringLiteral("nonexistent/key.txt"));
    QVERIFY(result.isEmpty());
}

void TestRustFSInterface::testRemoveExisting()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());

    LocalFileSystemRustFS fs(tempDir.path());

    const QString key = QStringLiteral("toremove/file.txt");
    const QByteArray data("To be removed");

    QVERIFY(fs.put(key, data));
    QVERIFY(fs.exists(key));

    QVERIFY(fs.remove(key));
    QVERIFY(!fs.exists(key));
    QVERIFY(fs.get(key).isEmpty());
}

void TestRustFSInterface::testRemoveNonExistent()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());

    LocalFileSystemRustFS fs(tempDir.path());

    // 删除不存在的 key 应返回 true（幂等）
    QVERIFY(fs.remove(QStringLiteral("nonexistent/removeme.txt")));
}

void TestRustFSInterface::testListWithPrefix()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());

    LocalFileSystemRustFS fs(tempDir.path());

    QVERIFY(fs.put(QStringLiteral("alpha/file1.txt"), QByteArray("data1")));
    QVERIFY(fs.put(QStringLiteral("alpha/sub/file2.txt"), QByteArray("data2")));
    QVERIFY(fs.put(QStringLiteral("beta/file3.txt"), QByteArray("data3")));
    QVERIFY(fs.put(QStringLiteral("gamma/file4.txt"), QByteArray("data4")));

    QStringList alphaList = fs.list(QStringLiteral("alpha"));
    QCOMPARE(alphaList.size(), 2);
    QVERIFY(alphaList.contains(QStringLiteral("alpha/file1.txt")));
    QVERIFY(alphaList.contains(QStringLiteral("alpha/sub/file2.txt")));

    QStringList alphaSubList = fs.list(QStringLiteral("alpha/sub"));
    QCOMPARE(alphaSubList.size(), 1);
    QVERIFY(alphaSubList.contains(QStringLiteral("alpha/sub/file2.txt")));
}

void TestRustFSInterface::testListAll()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());

    LocalFileSystemRustFS fs(tempDir.path());

    QVERIFY(fs.put(QStringLiteral("a.txt"), QByteArray("a")));
    QVERIFY(fs.put(QStringLiteral("b.txt"), QByteArray("b")));
    QVERIFY(fs.put(QStringLiteral("sub/c.txt"), QByteArray("c")));

    QStringList all = fs.list();
    QCOMPARE(all.size(), 3);
    QVERIFY(all.contains(QStringLiteral("a.txt")));
    QVERIFY(all.contains(QStringLiteral("b.txt")));
    QVERIFY(all.contains(QStringLiteral("sub/c.txt")));
}

void TestRustFSInterface::testExists()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());

    LocalFileSystemRustFS fs(tempDir.path());

    QVERIFY(fs.put(QStringLiteral("existing.txt"), QByteArray("hello")));
    QVERIFY(fs.exists(QStringLiteral("existing.txt")));
}

void TestRustFSInterface::testExistsNonExistent()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());

    LocalFileSystemRustFS fs(tempDir.path());

    QVERIFY(!fs.exists(QStringLiteral("not/here.txt")));
}

// ── 主入口 ──────────────────────────────────────────────────

QTEST_MAIN(TestRustFSInterface)
#include "rustfs_test.moc"
