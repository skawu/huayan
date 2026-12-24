// #1177 运行时场景端到端绑定验证（offscreen，从源树加载真实 HyRuntimeScene.qml）。
//
// 背景：#1177「Runtime 显示 live 值」要求绑定（含 transformExpression）经
// HyRuntimeScene.registerBindings → applyBindingValue 把转换后的 tag 值写入控件属性。
// 此前仅在 BindingSpecBuilder 单点验证了 transformExpression 保真（tst_runtime_binding_spec），
// 真实场景侧的 new Function 求值 + 写入路径未端到端验证。本测试从源树加载真实场景
// （相对导入解析磁盘，无需 qrc/install），注入 mock 上下文后直接调用场景函数，断言：
//   1) transformExpression 被求值（raw 2 → 2*10 = 20）后写入控件 value 属性；
//   2) 普通与转换绑定均由场景唯一求值，不重复注册至 C++ BindingEngine。
//
// 纯 offscreen（QGuiApplication + QT_QPA_PLATFORM=offscreen），不依赖桌面/渲染。
#include <QGuiApplication>
#include <QQmlEngine>
#include <QQmlContext>
#include <QQmlComponent>
#include <QObject>
#include <QQuickItem>
#include <QVariantMap>
#include <QVariantList>
#include <QUrl>
#include <QFileInfo>
#include <cstdio>

// 模拟 runtimeDataBridge / tagManager：提供 hasTag / readTagValue / getTagValue / getTagInfo。
class MockTagBridge : public QObject {
    Q_OBJECT
public:
    Q_INVOKABLE bool hasTag(const QString &name) const { Q_UNUSED(name); return true; }
    Q_INVOKABLE QVariant getTagValue(const QString &name) const {
        return QVariant::fromValue(name == QStringLiteral("T3") ? m_value : 2.0);
    }
    Q_INVOKABLE QVariant readTagValue(const QString &name, const QString &path, const QVariant &fallback) const {
        Q_UNUSED(path); Q_UNUSED(fallback); return getTagValue(name);
    }
    Q_INVOKABLE QVariantMap getTagInfo(const QString &name) const {
        if (!m_live || name != QStringLiteral("T3"))
            return {};
        QVariantMap info{
            {QStringLiteral("observation"), QStringLiteral("observed")},
            {QStringLiteral("freshness"), QStringLiteral("fresh")},
            {QStringLiteral("source"), QStringLiteral("mqtt")},
            {QStringLiteral("connectivity"), m_connectivity},
            {QStringLiteral("sequence"), QVariant::fromValue<qulonglong>(m_sequence)},
            {QStringLiteral("value"), m_value}
        };
        if (!m_sampleQuality.isEmpty())
            info.insert(QStringLiteral("sampleQuality"), m_sampleQuality);
        return info;
    }
    void setSampleQuality(const QString &quality) { m_sampleQuality = quality; }
    void publishStateOnly(const QString &tag, const QString &quality, const QString &connectivity) {
        m_sampleQuality = quality;
        m_connectivity = connectivity;
        emit tagRuntimeStateChanged(tag);
    }
    void setConnectivity(const QString &state) { m_connectivity = state; }
    void publishLegacySample(const QString &tag, double value) {
        emit tagValueChanged(tag, QVariant(value));
    }
    void stageBackendSampleWithoutUiNotification(double value) {
        m_value = value;
        m_live = true;
        ++m_sequence;
        // Deliberately no tagValueChanged: this simulates a canonical store
        // that received MQTT but failed to notify/render its QML binding.
    }
    void publishObservedSample(const QString &tag, double value) {
        m_value = value;
        m_live = true;
        ++m_sequence;
        emit tagValueChanged(tag, QVariant(value));
    }
signals:
    void tagValueChanged(const QString &name, const QVariant &value);
    void tagRuntimeStateChanged(const QString &name);
private:
    bool m_live = false;
    qulonglong m_sequence = 0;
    double m_value = 2.0;
    QString m_sampleQuality;
    QString m_connectivity = QStringLiteral("connected");
};

// 模拟 bindingEngineRef：记录 C++ BindingEngine.registerBinding 被调用次数（用于验证路由）。
class MockBindingEngine : public QObject {
    Q_OBJECT
public:
    int registerBindingCallCount = 0;
    Q_INVOKABLE void registerBinding(const QVariantMap &binding, QObject *target) {
        Q_UNUSED(binding); Q_UNUSED(target); ++registerBindingCallCount;
    }
};

// Detects whether a rejected transformExpression was still evaluated.
class TransformProbe : public QObject {
    Q_OBJECT
public:
    int markCount = 0;
    Q_INVOKABLE void mark() { ++markCount; }
};

// 绑定目标：持有可写 value 属性（场景将转换后的 tag 值写入此处）。
class MockTarget : public QObject {
    Q_OBJECT
    Q_PROPERTY(double value READ value WRITE setValue NOTIFY valueChanged)
public:
    double value() const { return m_value; }
    void setValue(double v) { m_value = v; emit valueChanged(); }
signals:
    void valueChanged();
private:
    double m_value = 0.0;
};

// Actual instantiated Qt Quick item: an ordinary QObject with a value field
// cannot establish the visual-binding proof.
class MockQuickTarget : public QQuickItem {
    Q_OBJECT
    Q_PROPERTY(double value READ value WRITE setValue NOTIFY valueChanged)
    Q_PROPERTY(QString tagName READ tagName WRITE setTagName)
    Q_PROPERTY(QString tagFreshness READ tagFreshness WRITE setTagFreshness)
    Q_PROPERTY(int tagQuality READ tagQuality WRITE setTagQuality)
    Q_PROPERTY(QString tagConnectivity READ tagConnectivity WRITE setTagConnectivity)
    Q_PROPERTY(double tagValue READ tagValue WRITE setTagValue)
public:
    explicit MockQuickTarget(QQuickItem *parent = nullptr) : QQuickItem(parent) {}
    double value() const { return m_value; }
    void setValue(double v) { m_value = v; emit valueChanged(); }
    QString tagName() const { return m_tagName; }
    void setTagName(const QString &tag) { m_tagName = tag; }
    QString tagFreshness() const { return m_tagFreshness; }
    void setTagFreshness(const QString &freshness) { m_tagFreshness = freshness; }
    int tagQuality() const { return m_tagQuality; }
    void setTagQuality(int q) { m_tagQuality = q; }
    QString tagConnectivity() const { return m_tagConnectivity; }
    void setTagConnectivity(const QString &state) { m_tagConnectivity = state; }
    double tagValue() const { return m_tagValue; }
    void setTagValue(double value) { m_tagValue = value; }
signals:
    void valueChanged();
private:
    double m_value = 0.0;
    QString m_tagName;
    QString m_tagFreshness;
    int m_tagQuality = 2;
    QString m_tagConnectivity = QStringLiteral("unknown");
    double m_tagValue = -1.0;
};

int main(int argc, char **argv) {
    QGuiApplication app(argc, argv);

    QQmlEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/"));
    const QString qmlDir = QStringLiteral(HUAYAN_RUNTIME_QML_DIR);
    engine.addImportPath(qmlDir);  // 使模块/目录导入可解析（场景用相对导入，主要由文件位置解析）

    MockTagBridge bridge;
    MockBindingEngine bindingEngine;
    TransformProbe transformProbe;
    QObject dummyFactory;  // widgetFactory 占位（空工程 onCompleted 不会创建控件）

    engine.rootContext()->setContextProperty(QStringLiteral("transformProbe"), &transformProbe);
    engine.rootContext()->setContextProperty(QStringLiteral("runtimeDataBridge"), &bridge);
    engine.rootContext()->setContextProperty(QStringLiteral("tagManager"), &bridge);
    // 场景通过 readonly property bindingEngineRef 读取上下文属性 `bindingEngine`（HyRuntimeScene.qml:46），
    // 故此处须以 `bindingEngine` 为名注入（非 bindingEngineRef）。
    engine.rootContext()->setContextProperty(QStringLiteral("bindingEngine"), &bindingEngine);
    engine.rootContext()->setContextProperty(QStringLiteral("widgetFactory"), &dummyFactory);
    // actionExecutor / flowRuntime 不设置：场景以 typeof 守卫，空工程路径不触发。

    const QString scenePath = qmlDir + QStringLiteral("/HyRuntimeScene.qml");
    if (!QFileInfo::exists(scenePath)) {
        std::printf("FAIL: scene file not found at %s\n", qPrintable(scenePath));
        return 1;
    }

    QQmlComponent component(&engine, QUrl::fromLocalFile(scenePath));
    if (component.isError()) {
        for (const auto &e : component.errors())
            std::printf("LOAD ERROR: %s\n", qPrintable(e.toString()));
        std::printf("FAIL: HyRuntimeScene failed to load\n");
        return 1;
    }
    QObject *sceneRoot = component.create();
    if (!sceneRoot) {
        std::printf("FAIL: sceneRoot is null after create\n");
        return 1;
    }
    std::printf("PASS: HyRuntimeScene loaded offscreen from source tree\n");

    MockTarget target;
    target.setObjectName(QStringLiteral("w1"));

    // 结构化绑定模型：targetProperty=value, tag=T1, transformExpression="value * 10", number 类型。
    QVariantMap bindingModel;
    bindingModel.insert(QStringLiteral("targetProperty"), QStringLiteral("value"));
    bindingModel.insert(QStringLiteral("sourceRef"), QStringLiteral("T1"));
    bindingModel.insert(QStringLiteral("sourcePath"), QStringLiteral("value"));
    bindingModel.insert(QStringLiteral("transformExpression"), QStringLiteral("value * 10"));
    QVariantMap opts;
    opts.insert(QStringLiteral("valueType"), QStringLiteral("number"));
    opts.insert(QStringLiteral("fallback"), 0);
    bindingModel.insert(QStringLiteral("options"), opts);
    bindingModel.insert(QStringLiteral("id"), QStringLiteral("b1"));
    bindingModel.insert(QStringLiteral("enabled"), true);
    QVariantMap itemData;
    itemData.insert(QStringLiteral("id"), QStringLiteral("w1"));
    itemData.insert(QStringLiteral("bindingModels"), QVariantList() << bindingModel);
    QVariantMap componentMeta;  // 空元数据

    bool ok = QMetaObject::invokeMethod(
        sceneRoot, "registerBindings",
        Q_ARG(QVariant, QVariant::fromValue(static_cast<QObject *>(&target))),
        Q_ARG(QVariant, itemData),
        Q_ARG(QVariant, componentMeta));
    if (!ok) {
        std::printf("FAIL: registerBindings invocation failed\n");
        delete sceneRoot;
        return 1;
    }

    bool pass = true;
    // 断言 1：transformExpression 被求值（raw 2 → 2*10 = 20）并写入控件属性。
    if (qAbs(target.value() - 20.0) < 1e-9) {
        std::printf("PASS: transformExpression applied end-to-end (raw 2 -> value %f)\n", target.value());
    } else {
        std::printf("FAIL: target.value=%f, expected 20\n", target.value());
        pass = false;
    }
    // 断言 2：带 transform 的绑定不路由到 C++ BindingEngine（场景侧 JS 求值）。
    if (bindingEngine.registerBindingCallCount == 0) {
        std::printf("PASS: transform binding NOT routed to C++ BindingEngine (scene-side eval, no double-apply)\n");
    } else {
        std::printf("FAIL: bindingEngine.registerBinding called %d times (expected 0 for transform binding)\n",
                    bindingEngine.registerBindingCallCount);
        pass = false;
    }

    // 已批准表达式子集必须继续工作：Number(value).toFixed(n)、字符串、
    // 相等比较与三元表达式均出现在参考泵工程中。
    const auto registerExpressionBinding = [&](const QString &objectName,
                                               const QString &expression,
                                               MockTarget &target) {
        target.setObjectName(objectName);
        QVariantMap model;
        model.insert(QStringLiteral("targetProperty"), QStringLiteral("value"));
        model.insert(QStringLiteral("sourceRef"), QStringLiteral("T1"));
        model.insert(QStringLiteral("sourcePath"), QStringLiteral("value"));
        model.insert(QStringLiteral("transformExpression"), expression);
        QVariantMap options;
        options.insert(QStringLiteral("valueType"), QStringLiteral("number"));
        options.insert(QStringLiteral("fallback"), 0);
        model.insert(QStringLiteral("options"), options);
        model.insert(QStringLiteral("id"), objectName + QStringLiteral("-binding"));
        model.insert(QStringLiteral("enabled"), true);
        QVariantMap item;
        item.insert(QStringLiteral("id"), objectName);
        item.insert(QStringLiteral("bindingModels"), QVariantList() << model);
        return QMetaObject::invokeMethod(
            sceneRoot, "registerBindings",
            Q_ARG(QVariant, QVariant::fromValue(static_cast<QObject *>(&target))),
            Q_ARG(QVariant, QVariant(item)),
            Q_ARG(QVariant, QVariant(componentMeta)));
    };

    MockTarget approvedTarget;
    const bool approvedOk = registerExpressionBinding(
        QStringLiteral("w-approved"),
        QStringLiteral("Number(value).toFixed(2) === \"2.00\" ? 3 : 0"),
        approvedTarget);
    if (!approvedOk || qAbs(approvedTarget.value() - 3.0) > 1e-9) {
        std::printf("FAIL: approved transform subset rejected (value=%f)\n", approvedTarget.value());
        pass = false;
    } else {
        std::printf("PASS: approved transform subset evaluated (toFixed/equality/ternary)\n");
    }

    MockTarget rejectedTarget;
    const bool rejectedOk = registerExpressionBinding(
        QStringLiteral("w-rejected"),
        QStringLiteral("value + transformProbe.mark()"),
        rejectedTarget);
    if (!rejectedOk || transformProbe.markCount != 0
        || qAbs(rejectedTarget.value() - 0.0) > 1e-9) {
        std::printf("FAIL: rejected transformExpression was evaluated (marks=%d, value=%f)\n",
                    transformProbe.markCount, rejectedTarget.value());
        pass = false;
    } else {
        std::printf("PASS: out-of-subset transform rejected; only explicit presentation fallback used\n");
    }

    MockTarget divideByZeroTarget;
    const bool divideByZeroOk = registerExpressionBinding(
        QStringLiteral("w-invalid-result"), QStringLiteral("value / 0"), divideByZeroTarget);
    if (!divideByZeroOk || qAbs(divideByZeroTarget.value()) > 1e-9) {
        std::printf("FAIL: non-finite transform result did not use the presentation fallback\n");
        pass = false;
    }

    // 断言 3：普通绑定与转换绑定共用场景唯一写入路径。
    bindingEngine.registerBindingCallCount = 0;
    MockTarget target2;
    target2.setObjectName(QStringLiteral("w2"));
    QVariantMap bindingModel2;
    bindingModel2.insert(QStringLiteral("targetProperty"), QStringLiteral("value"));
    bindingModel2.insert(QStringLiteral("sourceRef"), QStringLiteral("T2"));
    bindingModel2.insert(QStringLiteral("sourcePath"), QStringLiteral("value"));
    QVariantMap opts2;
    opts2.insert(QStringLiteral("valueType"), QStringLiteral("number"));
    opts2.insert(QStringLiteral("fallback"), 0);
    bindingModel2.insert(QStringLiteral("options"), opts2);
    bindingModel2.insert(QStringLiteral("id"), QStringLiteral("b2"));
    bindingModel2.insert(QStringLiteral("enabled"), true);
    QVariantMap itemData2;
    itemData2.insert(QStringLiteral("id"), QStringLiteral("w2"));
    itemData2.insert(QStringLiteral("bindingModels"), QVariantList() << bindingModel2);
    bool ok2 = QMetaObject::invokeMethod(
        sceneRoot, "registerBindings",
        Q_ARG(QVariant, QVariant::fromValue(static_cast<QObject *>(&target2))),
        Q_ARG(QVariant, itemData2),
        Q_ARG(QVariant, componentMeta));
    if (!ok2) {
        std::printf("FAIL: registerBindings(itemData2) invocation failed\n");
        pass = false;
    } else {
        if (bindingEngine.registerBindingCallCount == 0) {
            std::printf("PASS: non-transform binding has only the scene writer\n");
        } else {
            std::printf("FAIL: duplicate binding engine registration count=%d (expected 0)\n",
                        bindingEngine.registerBindingCallCount);
            pass = false;
        }
        if (qAbs(target2.value() - 2.0) < 1e-9) {
            std::printf("PASS: non-transform binding initial value applied (tag T2 -> %f)\n", target2.value());
        } else {
            std::printf("FAIL: target2.value=%f, expected 2\n", target2.value());
            pass = false;
        }
    }

    // ── GUI live-value proof: one real QQuickItem and actual scene binding ──
    // The canonical example embeds 1.28, so visual proof must distinguish a
    // static fallback from a newly observed MQTT sample (here 1.37).
    auto *visualItem = new MockQuickTarget(qobject_cast<QQuickItem *>(sceneRoot));
    visualItem->setObjectName(QStringLiteral("metric-pressure"));
    visualItem->setWidth(120);
    visualItem->setHeight(48);
    QVariantMap liveBinding;
    liveBinding.insert(QStringLiteral("targetProperty"), QStringLiteral("value"));
    liveBinding.insert(QStringLiteral("sourceRef"), QStringLiteral("T3"));
    liveBinding.insert(QStringLiteral("sourcePath"), QStringLiteral("value"));
    liveBinding.insert(QStringLiteral("id"), QStringLiteral("live-pressure-binding"));
    liveBinding.insert(QStringLiteral("enabled"), true);
    QVariantMap liveOptions;
    liveOptions.insert(QStringLiteral("valueType"), QStringLiteral("number"));
    liveOptions.insert(QStringLiteral("fallback"), 2.0);
    liveBinding.insert(QStringLiteral("options"), liveOptions);
    QVariantMap liveItem;
    liveItem.insert(QStringLiteral("id"), QStringLiteral("metric-pressure"));
    liveItem.insert(QStringLiteral("bindingModels"), QVariantList{liveBinding});
    const bool bound = QMetaObject::invokeMethod(
        sceneRoot, "registerBindings",
        Q_ARG(QVariant, QVariant::fromValue(static_cast<QObject *>(visualItem))),
        Q_ARG(QVariant, QVariant(liveItem)),
        Q_ARG(QVariant, QVariant(componentMeta)));
    QVariantList visualItems;
    visualItems.append(QVariant::fromValue(static_cast<QObject *>(visualItem)));
    sceneRoot->setProperty("runtimeWidgets", visualItems);
    sceneRoot->setProperty("currentPage",
        QVariantMap{{QStringLiteral("id"), QStringLiteral("live-proof-page")}});
    if (!bound || qAbs(visualItem->value() - 2.0) > 1e-9) {
        std::printf("FAIL: actual QQuickItem binding fixture invalid\n");
        pass = false;
    }

    if (visualItem->tagFreshness() != QStringLiteral("never-observed")
        || visualItem->tagQuality() != 2) {
        std::printf("FAIL: initial sourceRef freshness not projected\n");
        pass = false;
    } else {
        std::printf("PASS: sourceRef binding starts never-observed/Uncertain\n");
    }

    const auto visualProof = [&](const QString &tag, double value, qulonglong sequence) {
        QVariant outcome;
        const bool invoked = QMetaObject::invokeMethod(
            sceneRoot, "renderedLiveTagMatches",
            Q_RETURN_ARG(QVariant, outcome),
            Q_ARG(QVariant, QVariant(tag)),
            Q_ARG(QVariant, QVariant(value)),
            Q_ARG(QVariant, QVariant::fromValue<qulonglong>(sequence)));
        if (!invoked) {
            std::printf("FAIL: renderedLiveTagMatches QML method unavailable\n");
            pass = false;
        }
        return invoked && outcome.toBool();
    };
    if (visualProof(QStringLiteral("T3"), 2.0, 1)) {
        std::printf("FAIL: static default value incorrectly established live GUI proof\n");
        pass = false;
    } else {
        std::printf("PASS: static default does not establish live GUI proof\n");
    }

    // The backend can observe MQTT without the UI binding ever receiving
    // a signal. Do not accept that as a successful on-screen live sample.
    // Use the SAME value as the visible static fallback. Matching pixels or
    // a matching numeric property alone must still not pass the generation gate.
    bridge.stageBackendSampleWithoutUiNotification(2.0);
    if (visualProof(QStringLiteral("T3"), 2.0, 1)) {
        std::printf("FAIL: backend-only MQTT fact passed visual proof\n");
        pass = false;
    } else {
        std::printf("PASS: backend-only MQTT fact rejected until QML notification\n");
    }

    bridge.publishObservedSample(QStringLiteral("T3"), 1.37);
    QCoreApplication::processEvents();
    if (bindingEngine.registerBindingCallCount != 0
        || qAbs(visualItem->value() - 1.37) > 1e-9
        || !visualProof(QStringLiteral("T3"), 1.37, 2)
        || visualItem->tagFreshness() != QStringLiteral("fresh")
        || visualItem->tagQuality() != 2) {
        std::printf("FAIL: real sample not applied to visible QQuickItem with matching sequence\n");
        pass = false;
    } else {
        std::printf("PASS: current MQTT generation projected to visible QQuickItem\n");
    }

    if (visualProof(QStringLiteral("T3"), 2.0, 2)
        || visualProof(QStringLiteral("T3"), 1.37, 1)
        || visualProof(QStringLiteral("WRONG"), 1.37, 2)) {
        std::printf("FAIL: wrong value/sequence/tag passed live visual proof\n");
        pass = false;
    } else {
        std::printf("PASS: wrong value, sequence and tag each rejected\n");
    }
    visualItem->setVisible(false);
    if (visualProof(QStringLiteral("T3"), 1.37, 2)) {
        std::printf("FAIL: invisible QQuickItem passed live visual proof\n");
        pass = false;
    } else {
        std::printf("PASS: hidden widget rejected\n");
    }

    // A live tag with missing sample-quality metadata must never be displayed
    // as Good. This exercises the real scene-level quality projection.
    visualItem->setVisible(true);
    visualItem->setTagName(QStringLiteral("T3"));
    visualItem->setTagQuality(0); // deliberately seed a false Good
    const bool qualityInvoked = QMetaObject::invokeMethod(
        sceneRoot, "applyTagState",
        Q_ARG(QVariant, QVariant::fromValue(static_cast<QObject *>(visualItem))));
    if (!qualityInvoked || visualItem->tagQuality() != 2
        || visualItem->tagFreshness() != QStringLiteral("fresh")) {
        std::printf("FAIL: unknown sample quality promoted to Good\n");
        pass = false;
    } else {
        std::printf("PASS: missing sample quality stays Uncertain, not Good\n");
    }

    bridge.setSampleQuality(QStringLiteral("good"));
    bridge.publishObservedSample(QStringLiteral("T3"), 1.38);
    QCoreApplication::processEvents();
    if (visualItem->tagFreshness() != QStringLiteral("fresh")
        || visualItem->tagQuality() != 0
        || qAbs(visualItem->value() - 1.38) > 1e-9) {
        std::printf("FAIL: fresh Good sourceRef did not restore value/quality\n");
        pass = false;
    } else {
        std::printf("PASS: fresh Good sourceRef restores value and quality\n");
    }
    // A state-only event must update presentation without any numeric write.
    int stateOnlyValueWrites = 0;
    const auto stateConnection = QObject::connect(visualItem, &MockQuickTarget::valueChanged,
        visualItem, [&]() { ++stateOnlyValueWrites; });
    bridge.publishStateOnly(QStringLiteral("T3"), QStringLiteral("bad"), QStringLiteral("disconnected"));
    QCoreApplication::processEvents();
    if (visualItem->tagQuality() != 1
        || visualItem->tagConnectivity() != QStringLiteral("disconnected")
        || qAbs(visualItem->value() - 1.38) > 1e-9 || stateOnlyValueWrites != 0) {
        std::printf("FAIL: state-only notification did not refresh axes independently of value\n");
        pass = false;
    } else {
        std::printf("PASS: state-only notification refreshes axes without numeric write\n");
    }
    QObject::disconnect(stateConnection);
    bridge.setSampleQuality(QStringLiteral("bad"));
    bridge.publishObservedSample(QStringLiteral("T3"), 1.39);
    QCoreApplication::processEvents();
    if (visualItem->tagQuality() != 1) {
        std::printf("FAIL: fresh Bad sourceRef did not revoke Good\n");
        pass = false;
    } else {
        std::printf("PASS: fresh Bad sourceRef stays Bad\n");
    }

    // A legacy tagName must not override explicit project binding state.
    bridge.setSampleQuality(QStringLiteral("good"));
    bridge.setConnectivity(QStringLiteral("connecting"));
    bridge.publishObservedSample(QStringLiteral("T3"), 1.4);
    QCoreApplication::processEvents();
    visualItem->setTagName(QStringLiteral("legacy"));
    visualItem->setTagValue(-1.0);
    bridge.publishLegacySample(QStringLiteral("legacy"), 99.0);
    QCoreApplication::processEvents();
    if (visualItem->tagFreshness() != QStringLiteral("fresh")
        || visualItem->tagQuality() != 0
        || visualItem->tagConnectivity() != QStringLiteral("connecting")
        || visualItem->tagValue() != -1.0
        || qAbs(visualItem->value() - 1.4) > 1e-9) {
        std::printf("FAIL: legacy update overrode explicit binding state or value\n");
        pass = false;
    }
    MockQuickTarget legacy;
    legacy.setTagName(QStringLiteral("missing"));
    legacy.setTagFreshness(QStringLiteral("fresh"));
    legacy.setTagQuality(0);
    legacy.setTagConnectivity(QStringLiteral("connected"));
    const bool resetInvoked = QMetaObject::invokeMethod(
        sceneRoot, "applyTagState",
        Q_ARG(QVariant, QVariant::fromValue(static_cast<QObject *>(&legacy))));
    if (!resetInvoked || legacy.tagFreshness() != QStringLiteral("never-observed")
        || legacy.tagQuality() != 2 || legacy.tagConnectivity() != QStringLiteral("unknown")) {
        std::printf("FAIL: missing legacy metadata retained stale state axes\n");
        pass = false;
    }

    delete sceneRoot;
    std::printf("\nSCENE-BINDING: %s\n", pass ? "ALL PASS" : "FAILURES PRESENT");
    return pass ? 0 : 1;
}

#include "tst_runtime_scene_binding.moc"
