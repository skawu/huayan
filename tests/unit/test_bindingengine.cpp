#include <QTest>
#include <QObject>
#include <QSignalSpy>
#include <QCoreApplication>
#include <QDebug>

#include "core/services/TagServiceAdapter.h"
#include "huayan/tagstore/InMemoryTagStore.h"
#include "core/services/runtimedatabridge.h"
#include "core/services/impl/bindingengine.h"

// 用于捕获 TypeMismatch 警告
static bool g_typeMismatchWarningCaught = false;
static void testMessageHandler(QtMsgType type, const QMessageLogContext &, const QString &msg)
{
    if (type == QtWarningMsg && msg.contains(QLatin1String("TypeMismatch"))) {
        g_typeMismatchWarningCaught = true;
    }
}

class TestBindingEngine : public QObject
{
    Q_OBJECT

private:
    huayan::tagstore::InMemoryTagStore *m_tagStore = nullptr;
    TagServiceAdapter *m_tagService = nullptr;
    RuntimeDataBridge *m_dataBridge = nullptr;
    BindingEngine *m_engine = nullptr;

private slots:
    void initTestCase()
    {
        // 创建测试环境
        m_tagStore = new huayan::tagstore::InMemoryTagStore();
        m_tagService = new TagServiceAdapter(*m_tagStore, *m_tagStore, this);
        m_dataBridge = new RuntimeDataBridge(m_tagService, this);
        m_engine = new BindingEngine(this);
        m_engine->setDataBridge(m_dataBridge);
    }

    void cleanupTestCase()
    {
        // 清理测试环境
        m_engine = nullptr;
        m_dataBridge = nullptr;
        delete m_tagService;
        delete m_tagStore;
        m_tagService = nullptr;
        m_tagStore = nullptr;
    }

    void init()
    {
        // 每个测试用例前注册一些测试 tag
        m_tagService->registerTag("test.text", "string");
        m_tagService->updateTagValue("test.text", "hello");

        m_tagService->registerTag("test.visible", "bool");
        m_tagService->updateTagValue("test.visible", true);

        m_tagService->registerTag("test.value", "double");
        m_tagService->updateTagValue("test.value", 42.5);

        m_tagService->registerTag("test.color", "string");
        m_tagService->updateTagValue("test.color", "#ff0000");

        m_tagService->registerTag("test.opacity", "double");
        m_tagService->updateTagValue("test.opacity", 0.8);
    }

    void cleanup()
    {
        // 清理所有绑定
        for (const QString &id : m_engine->bindingIds()) {
            m_engine->unregisterBinding(id);
        }
    }

    // ── 测试：注册绑定后立即读取数据 ───────────────────────
    void testRegisterBindingReadsData()
    {
        // 创建一个假的目标对象
        QObject target;
        target.setObjectName("testTarget");

        QVariantMap binding;
        binding["id"] = "binding_1";
        binding["tagName"] = "test.text";
        binding["property"] = "text";
        binding["sourcePath"] = "value";

        // 注册绑定，应触发 refreshBinding 读取数据
        bool ok = m_engine->registerBinding(binding, &target);
        QVERIFY(ok);

        // 验证数据已读取并写入目标
        QCOMPARE(target.property("text").toString(), QString("hello"));

        // 验证 bindingIds 中包含该绑定
        QVERIFY(m_engine->bindingIds().contains("binding_1"));

        // 验证 bindingConfig 返回正确
        QVariantMap config = m_engine->bindingConfig("binding_1");
        QCOMPARE(config["tagName"].toString(), QString("test.text"));
        QCOMPARE(config["property"].toString(), QString("text"));
    }

    // ── 测试：bindingUpdated 信号 ─────────────────────────────
    void testBindingUpdatedSignal()
    {
        QObject target;
        target.setObjectName("signalTarget");

        QVariantMap binding;
        binding["id"] = "signal_binding";
        binding["tagName"] = "test.value";
        binding["property"] = "value";

        QSignalSpy spy(m_engine, &BindingEngine::bindingUpdated);

        // 注册绑定 — 应触发一次 bindingUpdated
        m_engine->registerBinding(binding, &target);
        QCOMPARE(spy.count(), 1);

        QList<QVariant> arguments = spy.takeFirst();
        QCOMPARE(arguments.at(0).toString(), QString("signal_binding")); // bindingId
        QCOMPARE(arguments.at(1).toString(), QString("test.value"));     // tagName
        QCOMPARE(arguments.at(2).toDouble(), 42.5);                      // value
    }

    // ── 测试：刷新绑定重新读取数据 ──────────────────────────
    void testRefreshBinding()
    {
        QObject target;
        target.setObjectName("refreshTarget");

        QVariantMap binding;
        binding["id"] = "refresh_binding";
        binding["tagName"] = "test.value";
        binding["property"] = "value";

        m_engine->registerBinding(binding, &target);
        QCOMPARE(target.property("value").toDouble(), 42.5);

        // 更新 tag 值
        m_tagService->updateTagValue("test.value", 99.9);

        // 手动刷新绑定
        m_engine->refreshBinding("refresh_binding");

        // 验证绑定已更新
        QCOMPARE(target.property("value").toDouble(), 99.9);
    }

    // ── 测试：批量刷新对象绑定 ────────────────────────────
    void testRefreshBindingsForObject()
    {
        QObject target;
        target.setObjectName("batchTarget");

        QVariantMap binding1;
        binding1["id"] = "batch_1";
        binding1["tagName"] = "test.text";
        binding1["property"] = "text";

        QVariantMap binding2;
        binding2["id"] = "batch_2";
        binding2["tagName"] = "test.value";
        binding2["property"] = "value";

        m_engine->registerBinding(binding1, &target);
        m_engine->registerBinding(binding2, &target);

        QCOMPARE(target.property("text").toString(), QString("hello"));
        QCOMPARE(target.property("value").toDouble(), 42.5);

        // 更新多个 tag
        m_tagService->updateTagValue("test.text", "world");
        m_tagService->updateTagValue("test.value", 100.0);

        // 批量刷新
        m_engine->refreshBindingsForObject(&target);

        QCOMPARE(target.property("text").toString(), QString("world"));
        QCOMPARE(target.property("value").toDouble(), 100.0);
    }

    // ── 测试：5种属性绑定（text, visible, value, color, opacity）──
    void testFivePropertyTypes()
    {
        QObject target;
        target.setObjectName("fivePropsTarget");

        // 为 target 动态添加属性以便测试
        target.setProperty("text", QString(""));
        target.setProperty("visible", false);
        target.setProperty("value", 0.0);
        target.setProperty("color", QString("#000000"));
        target.setProperty("opacity", 1.0);

        QVariantList bindings;
        bindings << QVariantMap{
            {"id", "p_text"},
            {"tagName", "test.text"},
            {"property", "text"}
        };
        bindings << QVariantMap{
            {"id", "p_visible"},
            {"tagName", "test.visible"},
            {"property", "visible"}
        };
        bindings << QVariantMap{
            {"id", "p_value"},
            {"tagName", "test.value"},
            {"property", "value"}
        };
        bindings << QVariantMap{
            {"id", "p_color"},
            {"tagName", "test.color"},
            {"property", "color"}
        };
        bindings << QVariantMap{
            {"id", "p_opacity"},
            {"tagName", "test.opacity"},
            {"property", "opacity"}
        };

        // 批量注册
        m_engine->registerBindings(bindings, &target);

        // 验证5种属性都已正确绑定
        QCOMPARE(target.property("text").toString(), QString("hello"));
        QCOMPARE(target.property("visible").toBool(), true);
        QCOMPARE(target.property("value").toDouble(), 42.5);
        QCOMPARE(target.property("color").toString(), QString("#ff0000"));
        QCOMPARE(target.property("opacity").toDouble(), 0.8);
    }

    // ── 测试：sourcePath 分辨率 ───────────────────────────────
    void testSourcePathResolution()
    {
        // 使用 canonical TagServiceAdapter 测试 sourcePath 嵌套数据
        huayan::tagstore::InMemoryTagStore tagStore;
        TagServiceAdapter tagService(tagStore, tagStore, nullptr);
        const QVariantList tags = {
            QVariantMap{
                {QStringLiteral("name"), QStringLiteral("sensor_data")},
                {QStringLiteral("dataType"), QStringLiteral("object")},
                {QStringLiteral("value"), QVariantMap{
                     {QStringLiteral("temperature"), 36.5},
                     {QStringLiteral("pressure"), 101.3}
                 }}
            }
        };
        QString loadError;
        QVERIFY2(tagService.loadFromVariantList(tags, &loadError), qPrintable(loadError));

        RuntimeDataBridge bridge(&tagService);
        BindingEngine engine;
        engine.setDataBridge(&bridge);

        QObject target;
        target.setObjectName("sensorTarget");
        target.setProperty("temperature", 0.0);

        QVariantMap binding;
        binding["id"] = "sensor_binding";
        binding["tagName"] = "sensor_data";
        binding["sourcePath"] = "value.temperature";
        binding["property"] = "temperature";

        engine.registerBinding(binding, &target);

        // 验证 sourcePath 解析正确
        QCOMPARE(target.property("temperature").toDouble(), 36.5);
    }

    // ── 测试：suspendAll/resumeAll ────────────────────────────
    void testSuspendAndResume()
    {
        QObject target;
        target.setObjectName("suspendTarget");

        QVariantMap binding;
        binding["id"] = "suspend_binding";
        binding["tagName"] = "test.value";
        binding["property"] = "value";

        m_engine->registerBinding(binding, &target);
        QCOMPARE(target.property("value").toDouble(), 42.5);

        // 暂停
        m_engine->suspendAll();

        // 更新 tag 并手动刷新 — 应该被暂停跳过
        m_tagService->updateTagValue("test.value", 77.7);
        m_engine->refreshBinding("suspend_binding");

        // 值应不变
        QCOMPARE(target.property("value").toDouble(), 42.5);

        // 恢复
        m_engine->resumeAll();

        // 恢复后刷新应该生效
        m_engine->refreshBinding("suspend_binding");

        QCOMPARE(target.property("value").toDouble(), 77.7);
    }

    // ── 测试：重复绑定 ID 拒绝 ─────────────────────────────
    void testDuplicateBindingRejected()
    {
        QObject target1;
        QObject target2;

        QVariantMap binding;
        binding["id"] = "dup_binding";
        binding["tagName"] = "test.value";
        binding["property"] = "value";

        // 第一次注册应该成功
        QVERIFY(m_engine->registerBinding(binding, &target1));

        // 第二次注册相同 ID 应该失败
        QVERIFY(!m_engine->registerBinding(binding, &target2));
    }

    // ── 测试：注销绑定 ─────────────────────────────────────
    void testUnregisterBinding()
    {
        QObject target;

        QVariantMap binding;
        binding["id"] = "unreg_binding";
        binding["tagName"] = "test.value";
        binding["property"] = "value";

        m_engine->registerBinding(binding, &target);
        QVERIFY(m_engine->bindingIds().contains("unreg_binding"));

        m_engine->unregisterBinding("unreg_binding");
        QVERIFY(!m_engine->bindingIds().contains("unreg_binding"));
    }

    // ── 测试：注销对象上的所有绑定 ─────────────────────────
    void testUnregisterBindingsForObject()
    {
        QObject target;

        QVariantMap binding1;
        binding1["id"] = "obj_1";
        binding1["tagName"] = "test.text";
        binding1["property"] = "text";

        QVariantMap binding2;
        binding2["id"] = "obj_2";
        binding2["tagName"] = "test.value";
        binding2["property"] = "value";

        m_engine->registerBinding(binding1, &target);
        m_engine->registerBinding(binding2, &target);

        QCOMPARE(m_engine->bindingIds().size(), 2);

        m_engine->unregisterBindingsForObject(&target);
        QCOMPARE(m_engine->bindingIds().size(), 0);
    }

    // ── 测试：空 target 注册被拒绝 ─────────────────────────
    void testNullTargetRejected()
    {
        QVariantMap binding;
        binding["id"] = "null_target";
        binding["tagName"] = "test.value";
        binding["property"] = "value";

        // null target 注册应失败
        QVERIFY(!m_engine->registerBinding(binding, nullptr));
    }

    // ── 测试：空 bindingId 注册被拒绝 ─────────────────────
    void testEmptyBindingIdRejected()
    {
        QObject target;

        QVariantMap binding;
        binding["id"] = "";
        binding["tagName"] = "test.value";
        binding["property"] = "value";

        QVERIFY(!m_engine->registerBinding(binding, &target));
    }

    // ── 测试：tagName 解析（支持 sourceRef 和 sourcePath）───
    void testTagNameResolution()
    {
        QObject target;
        target.setObjectName("tagResolveTarget");

        // 使用 sourceRef 而非 tagName
        QVariantMap binding;
        binding["id"] = "ref_binding";
        binding["sourceRef"] = "test.text";
        binding["property"] = "text";

        m_engine->registerBinding(binding, &target);

        // 应通过 sourceRef 解析到 test.text 并读取数据
        QCOMPARE(target.property("text").toString(), QString("hello"));
    }

    // ── 测试：bindingFailed 信号（tag 不存在）─────────────
    void testBindingFailedSignal()
    {
        QObject target;
        target.setObjectName("failTarget");

        QVariantMap binding;
        binding["id"] = "fail_binding";
        binding["tagName"] = "nonexistent.tag";
        binding["property"] = "text";

        QSignalSpy failSpy(m_engine, &BindingEngine::bindingFailed);

        QVERIFY(m_engine->registerBinding(binding, &target));

        // tag 不存在的绑定应触发 bindingFailed 信号
        QVERIFY(m_engine->bindingIds().contains("fail_binding"));
    }

    // ── 测试：无运行时权威（无 dataBridge）时绑定必须 fail-closed ──
    // #1438 契约：缺少 Runtime 权威时，绑定不得写入任何值——连配置的
    // presentation fallback 也不得被当作真值写入目标，仅显式 emit
    // bindingFailed(RuntimeDataAuthorityUnavailable)，由上层决定降级表现。
    void testFailClosedWithoutRuntimeAuthority()
    {
        BindingEngine standaloneEngine;

        QObject target;
        target.setObjectName("fallbackTarget");
        target.setProperty("text", QString("initial"));

        QVariantMap binding;
        binding["id"] = "fallback_binding";
        binding["tagName"] = "some.tag";
        binding["property"] = "text";
        binding["fallback"] = "default_value";

        QSignalSpy failSpy(&standaloneEngine, &BindingEngine::bindingFailed);

        // 绑定本身注册成功；刷新因缺少 Runtime 权威而 fail-closed
        QVERIFY(standaloneEngine.registerBinding(binding, &target));

        // 1) 必须显式报告：缺少 Runtime 权威
        QVERIFY2(!failSpy.isEmpty(),
                 "bindingFailed must be emitted when no Runtime authority");
        if (!failSpy.isEmpty()) {
            const QString err = failSpy.first().at(1).toString();
            QVERIFY2(err.contains(QLatin1String("RuntimeDataAuthorityUnavailable")),
                     qPrintable(err));
            qDebug() << "  [OK] RuntimeDataAuthorityUnavailable:" << err;
        }

        // 2) fail-closed：绝不将 fallback 当作真值写入目标
        QCOMPARE(target.property("text").toString(), QString("initial"));
    }

    // ── 测试：四种绑定错误诊断类型 ────────────────────────
    void testBindingDiagnosticTypes()
    {
        QObject target;
        target.setObjectName("diagTarget");
        target.setProperty("text", QString("initial"));

        QSignalSpy failSpy(m_engine, &BindingEngine::bindingFailed);

        // 1. 无效 targetProperty（空 property）
        {
            QVariantMap b;
            b["id"] = "diag_invalid_property";
            b["tagName"] = "test.text";
            b["property"] = "";  // 空
            b["pageId"] = "page1";
            b["itemId"] = "item1";
            QVERIFY(m_engine->registerBinding(b, &target));
            QVERIFY(failSpy.size() >= 1);
            if (!failSpy.isEmpty()) {
                const QString err = failSpy.first().at(1).toString();
                QVERIFY2(err.contains("InvalidProperty"), qPrintable(err));
                qDebug() << "  [OK] InvalidProperty:" << err;
            }
            failSpy.clear();
            m_engine->unregisterBinding("diag_invalid_property");
        }

        // 2. 无效 sourcePath（有 sourcePath 但无 tagName/sourceRef，且 sourcePath 非默认值 "value"）
        {
            QVariantMap b;
            b["id"] = "diag_invalid_sourcepath";
            b["sourcePath"] = "metrics.temperature";  // 非 "tags." 开头，无 tagName
            b["property"] = "text";
            QVERIFY(m_engine->registerBinding(b, &target));
            // 注册后刷新会触发 InvalidSourcePath
            QVERIFY(failSpy.size() >= 1);
            if (!failSpy.isEmpty()) {
                const QString err = failSpy.last().at(1).toString();
                QVERIFY2(err.contains("InvalidSourcePath"), qPrintable(err));
                qDebug() << "  [OK] InvalidSourcePath:" << err;
            }
            failSpy.clear();
            m_engine->unregisterBinding("diag_invalid_sourcepath");
        }

        // 3. 缺失 tag（tag 不存在）
        {
            QVariantMap b;
            b["id"] = "diag_missing_tag";
            b["tagName"] = "nonexistent.tag";
            b["property"] = "text";
            b["fallback"] = "fallback_value";
            QVERIFY(m_engine->registerBinding(b, &target));
            QVERIFY(failSpy.size() >= 1);
            if (!failSpy.isEmpty()) {
                const QString err = failSpy.last().at(1).toString();
                QVERIFY2(err.contains("MissingTag"), qPrintable(err));
                qDebug() << "  [OK] MissingTag:" << err;
            }
            // 验证 fallback 被应用
            QCOMPARE(target.property("text").toString(), QString("fallback_value"));
            failSpy.clear();
            m_engine->unregisterBinding("diag_missing_tag");
        }
    }

    // ── 测试：TypeMismatch 类型不匹配警告（不阻断） ──────
    void testTypeMismatchWarning()
    {
        // 安装消息处理钩子捕获 TypeMismatch 警告
        g_typeMismatchWarningCaught = false;
        qInstallMessageHandler(testMessageHandler);

        QObject target;
        target.setObjectName("typeMismatchTarget");
        target.setProperty("visible", true);

        // 使用 QObject::objectName（QString 元属性）
        // 绑定一个 QVariant::List 值 → type mismatch（QString property != QVariantList）
        // QVariant::List cannot convert to QString in Qt6
        // canonical 契约:tag 以其真实类型(array)注册,适配器往返保持 QVariantList。
        m_tagService->registerTag("test.list", "array");
        m_tagService->updateTagValue("test.list", QVariantList{1, 2, 3});

        QVariantMap b;
        b["id"] = "type_mismatch_binding";
        b["tagName"] = "test.list";
        b["property"] = "objectName";  // QString 元属性，但值是 QVariantList
        b["fallback"] = "fallback";

        QSignalSpy failSpy(m_engine, &BindingEngine::bindingFailed);
        QSignalSpy updateSpy(m_engine, &BindingEngine::bindingUpdated);
        const bool registered = m_engine->registerBinding(b, &target);
        qInstallMessageHandler(nullptr);

        QVERIFY(registered);
        QVERIFY2(g_typeMismatchWarningCaught, "TypeMismatch qWarning should have been emitted");
        QCOMPARE(failSpy.size(), 1);
        QCOMPARE(updateSpy.size(), 0);
        QCOMPARE(target.objectName(), QString("typeMismatchTarget"));
        QCOMPARE(target.property("objectNameAvailable").toBool(), false);
    }
    void testMissingSourcePathIsNotLiveFallback()
    {
        QObject target;
        target.setProperty("value", -1.0);
        QVariantMap binding;
        binding["id"] = "missing_path";
        binding["tagName"] = "test.value";
        binding["sourcePath"] = "value.nonexistent";
        binding["property"] = "value";
        binding["fallback"] = 42.5; // same numeric value as the actual Tag
        QSignalSpy failSpy(m_engine, &BindingEngine::bindingFailed);
        QSignalSpy updateSpy(m_engine, &BindingEngine::bindingUpdated);
        QVERIFY(m_engine->registerBinding(binding, &target));
        QCOMPARE(failSpy.size(), 1);
        QVERIFY(failSpy.first().at(1).toString().contains("SourceValueUnavailable"));
        QCOMPARE(updateSpy.size(), 0);
        QCOMPARE(target.property("value").toDouble(), 42.5);
        QCOMPARE(target.property("valueAvailable").toBool(), false);
    }

    void testDynamicPropertyWriteIsActuallyAvailable()
    {
        QObject target;
        QVariantMap binding;
        binding["id"] = "new_dynamic_property";
        binding["tagName"] = "test.value";
        binding["property"] = "reading";
        QSignalSpy failSpy(m_engine, &BindingEngine::bindingFailed);
        QSignalSpy updateSpy(m_engine, &BindingEngine::bindingUpdated);
        QVERIFY(m_engine->registerBinding(binding, &target));
        QCOMPARE(failSpy.size(), 0);
        QCOMPARE(updateSpy.size(), 1);
        QCOMPARE(target.property("reading").toDouble(), 42.5);
        QCOMPARE(target.property("readingAvailable").toBool(), true);
    }

    // ── 测试：tag 处于负态(Bad/Stale/Disconnected)时绑定必须 fail-closed ──
    // #1438 契约：present 但质量为负态的 tag 不得被当作有效值写出；不伪造 Good，
    // 仅显式 emit bindingFailed(TagNotGood)，并标记 <property>Available=false。
    void testTagNotGoodFailClosed()
    {
        QObject target;
        target.setObjectName("notGoodTarget");
        target.setProperty("value", -1.0);  // 初始哨兵值，验证不被覆盖

        // 将 test.value 设为 Bad（负态）
        m_tagService->updateTagQuality("test.value", TagQuality::Bad);

        QVariantMap binding;
        binding["id"] = "notgood_binding";
        binding["tagName"] = "test.value";
        binding["property"] = "value";

        QSignalSpy failSpy(m_engine, &BindingEngine::bindingFailed);
        QVERIFY(m_engine->registerBinding(binding, &target));

        // 1) 必须显式报告：tag 质量为负态
        QVERIFY2(!failSpy.isEmpty(),
                 "bindingFailed must be emitted when tag quality is negative");
        if (!failSpy.isEmpty()) {
            const QString err = failSpy.first().at(1).toString();
            QVERIFY2(err.contains(QLatin1String("TagNotGood")), qPrintable(err));
            qDebug() << "  [OK] TagNotGood:" << err;
        }

        // 2) fail-closed：绝不把 Bad 样本当作有效值写出（哨兵值保持不变）
        QCOMPARE(target.property("value").toDouble(), -1.0);

        // 3) 可用性投影标记为 false
        QCOMPARE(target.property("valueAvailable").toBool(), false);
    }
};

QTEST_MAIN(TestBindingEngine)
#include "test_bindingengine.moc"