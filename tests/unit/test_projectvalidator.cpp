#include <QTest>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

#include "core/validation/ProjectValidator.h"
#include "core/project/projectmodel.h"
#include "core/project/pagemodel.h"
#include "core/project/widgetinstancemodel.h"
#include "core/project/projecttagmodel.h"
#include "core/project/datasourcenode.h"
#include "core/services/ialarmservice.h"
#include "core/services/ihistoryservice.h"

// #2751（D41）：告警模型已收敛到 huayan::runtime::alarm（原全局定义）。
using huayan::runtime::alarm::AlarmCondition;
using huayan::runtime::alarm::AlarmEvent;
using huayan::runtime::alarm::AlarmPriority;
using huayan::runtime::alarm::AlarmRule;
using huayan::runtime::alarm::AlarmState;

class TestProjectValidator : public QObject
{
    Q_OBJECT

private slots:
    // ValidationResult tests
    void test_validationResult_empty();
    void test_validationResult_hasErrors();
    void test_validationResult_summary();

    // Project-level tests
    void test_validProject_passes();
    void test_emptySchemaVersion_fails();
    void test_emptyProjectId_fails();
    void test_emptyEntryPageId_warns();
    void test_invalidResolution_fails();
    void test_entryPageIdRefersNonexistentPage_warns();

    // Tag tests
    void test_tagValidation();
    void test_tagDuplicateName_fails();

    // Page tests
    void test_emptyPages_fails();
    void test_pageValidation();
    void test_duplicatePageIds_fails();

    // Widget/Binding/Action tests
    void test_bindingValidation();
    void test_actionValidation();
    void test_writeTagMissingParam_fails();
    void test_switchPageMissingParam_fails();
    void test_bindingSourceRefNonexistentTag_warns();

    // Alarm tests
    void test_alarmRuleValidation();

    // Trend tests
    void test_trendConfigValidation();

    // Data source tests
    void test_dataSourceValidation();
    void test_mqttDataSourceValidation();

    // Document-level tests
    void test_documentMetadata_warns();

    // Allowed lists
    void test_allowedDataTypes();
    void test_allowedActionTypes();
};

// ── ValidationResult ──

void TestProjectValidator::test_validationResult_empty()
{
    ValidationResult r;
    QVERIFY(!r.hasErrors());
    QVERIFY(!r.hasWarnings());
    QVERIFY(r.errorMessages().isEmpty());
    QVERIFY(r.warningMessages().isEmpty());
    QCOMPARE(r.summary(), QStringLiteral("Validation: 0 errors, 0 warnings, 0 infos"));
}

void TestProjectValidator::test_validationResult_hasErrors()
{
    ValidationResult r;
    r.entries.append({ValidationEntry::Error, QStringLiteral("tags"),
                      QStringLiteral("tags[0].name"), QStringLiteral("tag name is empty")});
    QVERIFY(r.hasErrors());
    QVERIFY(!r.hasWarnings());
    QCOMPARE(r.errorMessages().size(), 1);
}

void TestProjectValidator::test_validationResult_summary()
{
    ValidationResult r;
    r.entries.append({ValidationEntry::Error, QStringLiteral("t"), QStringLiteral("f1"), QStringLiteral("e1")});
    r.entries.append({ValidationEntry::Warning, QStringLiteral("t"), QStringLiteral("f2"), QStringLiteral("w1")});
    r.entries.append({ValidationEntry::Info, QStringLiteral("t"), QStringLiteral("f3"), QStringLiteral("i1")});
    QCOMPARE(r.summary(), QStringLiteral("Validation: 1 errors, 1 warnings, 1 infos"));
}

// ── Project-level ──

static ProjectModel makeValidProject()
{
    ProjectModel p;
    p.schemaVersion = QStringLiteral("1.0.0");
    p.projectId = QStringLiteral("test-project");
    p.name = QStringLiteral("Test Project");
    p.entryPageId = QStringLiteral("page-main");
    p.designResolution = QSize(1920, 1080);

    PageModel page;
    page.id = QStringLiteral("page-main");
    page.title = QStringLiteral("Main Page");
    page.width = 1920;
    page.height = 1080;

    WidgetInstanceModel widget;
    widget.id = QStringLiteral("widget-1");
    widget.type = QStringLiteral("Label");
    widget.x = 100;
    widget.y = 100;
    widget.width = 200;
    widget.height = 50;
    page.items.append(widget);

    p.pages.append(page);
    p.tags.append({QStringLiteral("temperature"), QStringLiteral("double"), 23.5, {}, true});
    return p;
}

void TestProjectValidator::test_validProject_passes()
{
    const auto p = makeValidProject();
    auto r = ProjectValidator::validate(p);
    QVERIFY(!r.hasErrors());
}

void TestProjectValidator::test_emptySchemaVersion_fails()
{
    auto p = makeValidProject();
    p.schemaVersion.clear();
    auto r = ProjectValidator::validate(p);
    QVERIFY(r.hasErrors());
    QVERIFY(std::any_of(r.entries.begin(), r.entries.end(),
                        [](const ValidationEntry &e){ return e.field == QStringLiteral("schemaVersion"); }));
}

void TestProjectValidator::test_emptyProjectId_fails()
{
    auto p = makeValidProject();
    p.projectId.clear();
    auto r = ProjectValidator::validate(p);
    QVERIFY(r.hasErrors());
    QVERIFY(std::any_of(r.entries.begin(), r.entries.end(),
                        [](const ValidationEntry &e){ return e.field == QStringLiteral("projectId"); }));
}

void TestProjectValidator::test_emptyEntryPageId_warns()
{
    auto p = makeValidProject();
    p.entryPageId.clear();
    auto r = ProjectValidator::validate(p);
    QVERIFY(r.hasWarnings());
}

void TestProjectValidator::test_invalidResolution_fails()
{
    auto p = makeValidProject();
    p.designResolution = QSize(0, 0);
    auto r = ProjectValidator::validate(p);
    QVERIFY(r.hasErrors());
}

void TestProjectValidator::test_entryPageIdRefersNonexistentPage_warns()
{
    auto p = makeValidProject();
    p.entryPageId = QStringLiteral("nonexistent-page");
    auto r = ProjectValidator::validate(p);
    QVERIFY(r.hasWarnings());
}

// ── Tags ──

void TestProjectValidator::test_tagValidation()
{
    QList<ProjectTagModel> tags;
    tags.append({QString(), QStringLiteral("double"), {}, {}, true}); // empty name
    tags.append({QStringLiteral("good_tag"), QStringLiteral("double"), 42.0, {}, true});
    tags.append({QStringLiteral("bad_type"), QStringLiteral("unknown_type"), {}, {}, true});

    auto r = ProjectValidator::validateTags(tags);
    QVERIFY(r.hasErrors()); // empty name is error
    // unknown_type should generate a warning
    QVERIFY(std::any_of(r.entries.begin(), r.entries.end(),
                        [](const ValidationEntry &e){
                            return e.message.contains(QStringLiteral("unknown_type"));
                        }));
}

void TestProjectValidator::test_tagDuplicateName_fails()
{
    QList<ProjectTagModel> tags;
    tags.append({QStringLiteral("same_name"), QStringLiteral("double"), 1.0, {}, true});
    tags.append({QStringLiteral("same_name"), QStringLiteral("double"), 2.0, {}, true});

    auto r = ProjectValidator::validateTags(tags);
    QVERIFY(r.hasErrors());
    QVERIFY(std::any_of(r.entries.begin(), r.entries.end(),
                        [](const ValidationEntry &e){
                            return e.message.contains(QStringLiteral("duplicate"));
                        }));
}

// ── Pages ──

void TestProjectValidator::test_emptyPages_fails()
{
    auto p = makeValidProject();
    p.pages.clear();
    auto r = ProjectValidator::validate(p);
    QVERIFY(r.hasErrors());
}

void TestProjectValidator::test_pageValidation()
{
    PageModel page;
    page.id = QString(); // empty id
    page.width = -100;   // negative width

    auto r = ProjectValidator::validatePage(page);
    QVERIFY(r.hasErrors());
}

void TestProjectValidator::test_duplicatePageIds_fails()
{
    QList<PageModel> pages;
    PageModel p1, p2;
    p1.id = QStringLiteral("same-id");
    p1.width = 800; p1.height = 600;
    p1.items.append({QStringLiteral("w1"), QStringLiteral("Label"), 0, 0, 100, 50, {}, {}, {}, {}, {}});
    p2.id = QStringLiteral("same-id");
    p2.width = 800; p2.height = 600;
    p2.items.append({QStringLiteral("w2"), QStringLiteral("Label"), 0, 0, 100, 50, {}, {}, {}, {}, {}});
    pages.append(p1);
    pages.append(p2);

    auto r = ProjectValidator::validatePages(pages);
    QVERIFY(r.hasErrors());
}

// ── Bindings ──

void TestProjectValidator::test_bindingValidation()
{
    WidgetInstanceModel widget;
    widget.id = QStringLiteral("w1");
    widget.type = QStringLiteral("Label");
    widget.width = 100; widget.height = 50;

    BindingModel b1; // empty id, sourceType, sourceRef, targetProperty
    b1.id = QString();
    b1.sourceType.clear();
    b1.sourceRef.clear();
    b1.targetProperty.clear();
    widget.bindingModels.append(b1);

    BindingModel b2; // valid binding
    b2.id = QStringLiteral("bind-1");
    b2.sourceType = QStringLiteral("tag");
    b2.sourceRef = QStringLiteral("temperature");
    b2.targetProperty = QStringLiteral("text");
    widget.bindingModels.append(b2);

    PageModel page;
    page.id = QStringLiteral("page-1");
    page.width = 800; page.height = 600;
    page.items.append(widget);

    auto r = ProjectValidator::validatePage(page);
    QVERIFY(r.hasErrors());
    QVERIFY(std::any_of(r.entries.begin(), r.entries.end(),
                        [](const ValidationEntry &e){
                            return e.message.contains(QStringLiteral("sourceRef"));
                        }));
}

// ── Actions ──

void TestProjectValidator::test_actionValidation()
{
    ActionModel a1; // empty id, type, trigger
    a1.id.clear();
    a1.type.clear();
    a1.trigger.clear();

    auto p = makeValidProject();
    auto &page = p.pages[0];
    page.items[0].actionModels.append(a1);

    auto r = ProjectValidator::validate(p);
    QVERIFY(r.hasErrors());
    QVERIFY(std::any_of(r.entries.begin(), r.entries.end(),
                        [](const ValidationEntry &e){
                            return e.message.contains(QStringLiteral("not recognized"));
                        }));
}

void TestProjectValidator::test_writeTagMissingParam_fails()
{
    ActionModel a1;
    a1.id = QStringLiteral("act-1");
    a1.type = QStringLiteral("writeTag");
    a1.trigger = QStringLiteral("onClick");
    // missing 'tag' parameter

    auto p = makeValidProject();
    auto &page = p.pages[0];
    page.items[0].actionModels.append(a1);

    auto r = ProjectValidator::validate(p);
    QVERIFY(r.hasErrors());
    QVERIFY(std::any_of(r.entries.begin(), r.entries.end(),
                        [](const ValidationEntry &e){
                            return e.message.contains(QStringLiteral("writeTag action missing"));
                        }));
}

void TestProjectValidator::test_switchPageMissingParam_fails()
{
    ActionModel a1;
    a1.id = QStringLiteral("act-2");
    a1.type = QStringLiteral("switchPage");
    a1.trigger = QStringLiteral("onClick");
    // missing 'pageId' parameter

    auto p = makeValidProject();
    auto &page = p.pages[0];
    page.items[0].actionModels.append(a1);

    auto r = ProjectValidator::validate(p);
    QVERIFY(r.hasErrors());
    QVERIFY(std::any_of(r.entries.begin(), r.entries.end(),
                        [](const ValidationEntry &e){
                            return e.message.contains(QStringLiteral("switchPage action missing"));
                        }));
}

void TestProjectValidator::test_bindingSourceRefNonexistentTag_warns()
{
    BindingModel b1;
    b1.id = QStringLiteral("bind-xyz");
    b1.sourceType = QStringLiteral("tag");
    b1.sourceRef = QStringLiteral("nonexistent-tag");
    b1.targetProperty = QStringLiteral("text");

    auto p = makeValidProject();
    auto &page = p.pages[0];
    page.items[0].bindingModels.append(b1);

    auto r = ProjectValidator::validate(p);
    QVERIFY(r.hasWarnings());
}

// ── Alarms ──

void TestProjectValidator::test_alarmRuleValidation()
{
    QList<AlarmRule> rules;
    rules.append({QString(), QStringLiteral("temp"), AlarmCondition::GreaterThan, 100.0,
                  AlarmPriority::High, QStringLiteral("high temp"), true, 0.0}); // empty id
    rules.append({QStringLiteral("rule-2"), QString(), AlarmCondition::GreaterThan, 100.0,
                  AlarmPriority::High, QString(), true, 0.0}); // empty tagName
    rules.append({QStringLiteral("rule-3"), QStringLiteral("temp"), AlarmCondition::GreaterThan, 100.0,
                  AlarmPriority::High, QString(), true, -1.0}); // negative hysteresis

    auto r = ProjectValidator::validateAlarmRules(rules);
    QVERIFY(r.hasErrors());
    QCOMPARE(r.errorMessages().size(), 3); // rule-1: empty id, rule-2: empty tagName, rule-3: negative hysteresis
}

// ── Trends ──

void TestProjectValidator::test_trendConfigValidation()
{
    QList<TrendConfig> configs;
    TrendConfig tc1; // empty id
    tc1.tagName = QStringLiteral("temp");
    tc1.sampleIntervalMs = 1000;
    tc1.maxSamples = 100;
    configs.append(tc1);

    TrendConfig tc2; // empty tagName
    tc2.id = QStringLiteral("tc-2");
    tc2.sampleIntervalMs = 1000;
    tc2.maxSamples = 100;
    configs.append(tc2);

    TrendConfig tc3; // sampleIntervalMs too low
    tc3.id = QStringLiteral("tc-3");
    tc3.tagName = QStringLiteral("temp");
    tc3.sampleIntervalMs = 50;
    tc3.maxSamples = 100;
    configs.append(tc3);

    TrendConfig tc4; // maxSamples too low
    tc4.id = QStringLiteral("tc-4");
    tc4.tagName = QStringLiteral("temp");
    tc4.sampleIntervalMs = 1000;
    tc4.maxSamples = 5;
    configs.append(tc4);

    auto r = ProjectValidator::validateTrendConfigs(configs);
    QVERIFY(r.hasErrors());
    QVERIFY(r.errorMessages().size() >= 4);
}

// ── Data Sources ──

void TestProjectValidator::test_dataSourceValidation()
{
    QList<DataSourceNode> nodes;

    DataSourceNode ds1; // empty id
    ds1.type = QStringLiteral("mock");
    nodes.append(ds1);

    DataSourceNode ds2; // invalid type
    ds2.id = QStringLiteral("ds-2");
    ds2.type = QStringLiteral("invalid_protocol");
    nodes.append(ds2);

    auto r = ProjectValidator::validateDataSources(nodes);
    QVERIFY(r.hasErrors());
}

void TestProjectValidator::test_mqttDataSourceValidation()
{
    QList<DataSourceNode> nodes;

    DataSourceNode mqtt;
    mqtt.id = QStringLiteral("mqtt-1");
    mqtt.type = QStringLiteral("mqtt");
    // missing brokerUrl and tagMappings
    nodes.append(mqtt);

    auto r = ProjectValidator::validateDataSources(nodes);
    QVERIFY(r.hasErrors());
    QVERIFY(std::any_of(r.entries.begin(), r.entries.end(),
                        [](const ValidationEntry &e){
                            return e.message.contains(QStringLiteral("brokerUrl"));
                        }));
}

// ── Document-level ──

void TestProjectValidator::test_documentMetadata_warns()
{
    ProjectDocument doc;
    doc.documentVersion.clear();
    doc.documentType.clear();

    auto p = makeValidProject();
    doc.project = p;

    auto r = ProjectValidator::validateDocument(doc);
    QVERIFY(r.hasWarnings());
}

// ── Allowed Lists ──

void TestProjectValidator::test_allowedDataTypes()
{
    const auto types = ProjectValidator::allowedTagDataTypes();
    QVERIFY(types.contains(QStringLiteral("double")));
    QVERIFY(types.contains(QStringLiteral("string")));
    QVERIFY(types.contains(QStringLiteral("bool")));
    QVERIFY(types.contains(QStringLiteral("array")));
    QVERIFY(types.contains(QStringLiteral("object")));
}

void TestProjectValidator::test_allowedActionTypes()
{
    const auto types = ProjectValidator::allowedActionTypes();
    QVERIFY(types.contains(QStringLiteral("writeTag")));
    QVERIFY(types.contains(QStringLiteral("switchPage")));
}

QTEST_MAIN(TestProjectValidator)
#include "test_projectvalidator.moc"
