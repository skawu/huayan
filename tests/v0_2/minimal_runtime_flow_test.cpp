#include "../../core/project-model/HyProjectModelEngine.h"
#include "../../core/project-model/HyProjectDocument.h"
#include "../../core/project-model/HyRuntimeModelSnapshot.h"
#include "../../core/messaging/bus/HyEmbeddedBus.h"
#include "../../core/adapters/mock-sparkplug/HyMockSparkplugAdapter.h"
#include "../../core/tags/HyTagService.h"
#include "../../core/binding/HyBindingService.h"
#include "../../core/binding/HyBindingUpdate.h"

#include <QSignalSpy>
#include <QTest>

class HyV02MinimalRuntimeFlowTest : public QObject {
    Q_OBJECT

private slots:
    void initTestCase()
    {
        qRegisterMetaType<Huayan::Binding::HyBindingUpdate>("Huayan::Binding::HyBindingUpdate");
    }

    void mockSparkplugValueUpdatesBoundRuntimeProperty()
    {
        Huayan::Project::HyProjectDocument doc;
        doc.projectId = QStringLiteral("demo-project");
        doc.name = QStringLiteral("Demo Project");
        doc.schemaVersion = QStringLiteral("0.2");
        doc.pages.push_back({QStringLiteral("main"), QStringLiteral("Main")});
        doc.tags.push_back({QStringLiteral("demo.motor.current"), QStringLiteral("Motor Current"), QStringLiteral("double")});
        doc.bindings.push_back({
            QStringLiteral("binding-1"),
            QStringLiteral("demo.motor.current"),
            QStringLiteral("main"),
            QStringLiteral("motorCurrentText"),
            QStringLiteral("text")
        });

        Huayan::Project::HyProjectModelEngine engine;
        QVERIFY(engine.validateProject(doc));
        auto snapshot = engine.buildRuntimeSnapshot(doc);
        QVERIFY(snapshot);
        QCOMPARE(snapshot->bindings.size(), 1);

        Huayan::Messaging::HyEmbeddedBus bus;
        Huayan::Adapters::HyMockSparkplugAdapter adapter(&bus);
        Huayan::Tags::HyTagService tagService;
        Huayan::Binding::HyBindingService bindingService;
        bindingService.loadSnapshot(*snapshot);

        QObject::connect(&bus, &Huayan::Messaging::HyEmbeddedBus::messagePublished,
                         &tagService, &Huayan::Tags::HyTagService::consumeBusMessage);
        QObject::connect(&tagService, &Huayan::Tags::HyTagService::tagValueChanged,
                         &bindingService, &Huayan::Binding::HyBindingService::onTagValueChanged);

        QSignalSpy spy(&bindingService, SIGNAL(bindingUpdated(Huayan::Binding::HyBindingUpdate)));

        adapter.publishSampleValue(QStringLiteral("demo.motor.current"), 12.5);

        QCOMPARE(spy.count(), 1);
        const auto args = spy.takeFirst();
        const auto update = qvariant_cast<Huayan::Binding::HyBindingUpdate>(args.at(0));
        QCOMPARE(update.pageId, QStringLiteral("main"));
        QCOMPARE(update.componentId, QStringLiteral("motorCurrentText"));
        QCOMPARE(update.propertyName, QStringLiteral("text"));
        QCOMPARE(update.value.toDouble(), 12.5);
    }
};

QTEST_MAIN(HyV02MinimalRuntimeFlowTest)
#include "minimal_runtime_flow_test.moc"
