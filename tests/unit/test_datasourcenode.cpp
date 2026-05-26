#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QTest>

#include "core/project/projectfilereader.h"
#include "core/project/projectmodel.h"

#include "core/project/datasourcenode.h"

class TestDataSourceNode : public QObject
{
    Q_OBJECT

private slots:
    void testDefaultConstruction()
    {
        DataSourceNode node;
        QVERIFY(node.id.isEmpty());
        QVERIFY(node.type.isEmpty());
        QVERIFY(node.enabled);
        QCOMPARE(node.pollingIntervalMs, 1000);
    }

    void testToFromJsonRoundTrip()
    {
        DataSourceNode node;
        node.type = QStringLiteral("modbusTcp");
        node.id = QStringLiteral("plc-1");
        node.label = QStringLiteral("Main PLC");
        node.enabled = true;
        node.config = { { "host", "192.168.1.100" }, { "port", 502 } };

        QVariantMap tagMapping;
        tagMapping["tagName"] = QStringLiteral("temperature");
        tagMapping["address"] = 0;
        tagMapping["dataType"] = QStringLiteral("uint16");
        node.tagMappings.append(tagMapping);

        node.pollingIntervalMs = 500;

        QJsonObject json = node.toJson();
        DataSourceNode restored = DataSourceNode::fromJson(json);

        QCOMPARE(restored.type, node.type);
        QCOMPARE(restored.id, node.id);
        QCOMPARE(restored.label, node.label);
        QCOMPARE(restored.enabled, node.enabled);
        QCOMPARE(restored.config.value("host").toString(), QStringLiteral("192.168.1.100"));
        QCOMPARE(restored.config.value("port").toInt(), 502);
        QCOMPARE(restored.pollingIntervalMs, 500);
        QCOMPARE(restored.tagMappings.size(), 1);
    }

    void testToFromVariantMap()
    {
        DataSourceNode node;
        node.type = QStringLiteral("mqtt");
        node.id = QStringLiteral("mqtt-broker");
        node.config = { { "brokerUrl", "tcp://mqtt.local:1883" } };

        QVariantMap map = node.toVariantMap();
        DataSourceNode restored = DataSourceNode::fromVariantMap(map);

        QCOMPARE(restored.type, QStringLiteral("mqtt"));
        QCOMPARE(restored.id, QStringLiteral("mqtt-broker"));
        QCOMPARE(restored.config.value("brokerUrl").toString(), QStringLiteral("tcp://mqtt.local:1883"));
    }

    void testIsValidType()
    {
        DataSourceNode node;
        node.type = QStringLiteral("modbusTcp");
        QVERIFY(node.isValidType());

        node.type = QStringLiteral("invalid");
        QVERIFY(!node.isValidType());

        node.type = QStringLiteral("mock");
        QVERIFY(node.isValidType());

        node.type = QStringLiteral("opcua");
        QVERIFY(node.isValidType());
    }

    void testSupportedTypes()
    {
        QStringList types = DataSourceNode::supportedTypes();
        QVERIFY(types.contains("mock"));
        QVERIFY(types.contains("static"));
        QVERIFY(types.contains("modbusTcp"));
        QVERIFY(types.contains("modbusRtu"));
        QVERIFY(types.contains("mqtt"));
        QVERIFY(types.contains("opcua"));
        QCOMPARE(types.size(), 6);
    }

    void testListFromJsonEmpty()
    {
        QJsonArray empty;
        QList<DataSourceNode> nodes = DataSourceNode::listFromJson(empty);
        QCOMPARE(nodes.size(), 0);
    }

    void testListRoundTrip()
    {
        DataSourceNode node1;
        node1.type = QStringLiteral("modbusTcp");
        node1.id = QStringLiteral("plc-main");

        DataSourceNode node2;
        node2.type = QStringLiteral("mqtt");
        node2.id = QStringLiteral("mqtt-broker");

        QList<DataSourceNode> original = { node1, node2 };
        QJsonArray array = DataSourceNode::listToJson(original);
        QList<DataSourceNode> restored = DataSourceNode::listFromJson(array);

        QCOMPARE(restored.size(), 2);
        QCOMPARE(restored[0].id, QStringLiteral("plc-main"));
        QCOMPARE(restored[0].type, QStringLiteral("modbusTcp"));
        QCOMPARE(restored[1].id, QStringLiteral("mqtt-broker"));
        QCOMPARE(restored[1].type, QStringLiteral("mqtt"));
    }

    void testDisabledNode()
    {
        DataSourceNode node;
        node.type = QStringLiteral("mock");
        node.enabled = false;

        QJsonObject json = node.toJson();
        DataSourceNode restored = DataSourceNode::fromJson(json);

        QVERIFY(!restored.enabled);
    }

    void testMqttTagMappingWithWriteFields()
    {
        DataSourceNode node;
        node.type = QStringLiteral("mqtt");
        node.id = QStringLiteral("ds-factory");
        node.label = QStringLiteral("Factory MQTT");
        node.config = { { "brokerUrl", "tcp://localhost:1883" } };

        QVariantMap mapping;
        mapping["tagName"] = QStringLiteral("temperature");
        mapping["topic"] = QStringLiteral("sensor/temp");
        mapping["payloadPath"] = QStringLiteral("data.value");
        mapping["dataType"] = QStringLiteral("number");
        mapping["qos"] = 1;
        mapping["readOnly"] = true;
        mapping["writeTopic"] = QStringLiteral("actuator/temp/cmd");
        mapping["writePayloadTemplate"] = QStringLiteral("{\"val\": ${value}}");
        node.tagMappings.append(mapping);

        QJsonObject json = node.toJson();
        DataSourceNode restored = DataSourceNode::fromJson(json);

        QCOMPARE(restored.type, QStringLiteral("mqtt"));
        QCOMPARE(restored.tagMappings.size(), 1);
        QVariantMap restoredMapping = restored.tagMappings[0].toMap();
        QCOMPARE(restoredMapping.value("tagName").toString(), QStringLiteral("temperature"));
        QCOMPARE(restoredMapping.value("writeTopic").toString(), QStringLiteral("actuator/temp/cmd"));
    }

    void testProjectModelMqttDataSourceRoundTrip()
    {
        ProjectModel model;
        model.schemaVersion = QStringLiteral("1.2");
        model.projectId = QStringLiteral("mqtt-roundtrip");
        model.name = QStringLiteral("MQTT Round Trip");
        model.entryPageId = QStringLiteral("page-1");

        ProjectTagModel tag;
        tag.name = QStringLiteral("temperature");
        tag.dataType = QStringLiteral("double");
        tag.value = 0.0;
        model.tags.append(tag);

        DataSourceNode ds;
        ds.type = QStringLiteral("mqtt");
        ds.id = QStringLiteral("ds-broker");
        ds.label = QStringLiteral("Main Broker");
        ds.config = { { "brokerUrl", "tcp://mqtt:1883" } };
        QVariantMap mapping;
        mapping["tagName"] = QStringLiteral("temperature");
        mapping["topic"] = QStringLiteral("sensor/temp");
        mapping["dataType"] = QStringLiteral("number");
        ds.tagMappings.append(mapping);
        model.dataSources.append(ds);

        QJsonObject json = model.toJson();
        ProjectModel restored = ProjectModel::fromJson(json);

        QCOMPARE(restored.projectId, QStringLiteral("mqtt-roundtrip"));
        QCOMPARE(restored.dataSources.size(), 1);
        QCOMPARE(restored.dataSources[0].id, QStringLiteral("ds-broker"));
        QCOMPARE(restored.dataSources[0].type, QStringLiteral("mqtt"));

        QVERIFY(json.contains(QStringLiteral("dataSources")));
        QJsonArray dsArray = json.value(QStringLiteral("dataSources")).toArray();
        QCOMPARE(dsArray.size(), 1);
    }

    void testConfigPreservesNestedValues()
    {
        DataSourceNode node;
        node.type = QStringLiteral("modbusTcp");
        node.config = {
            { "host", "10.0.0.1" },
            { "port", 502 },
            { "timeoutMs", 2000 },
            { "retryCount", 3 }
        };

        QJsonObject json = node.toJson();
        DataSourceNode restored = DataSourceNode::fromJson(json);

        QCOMPARE(restored.config.value("host").toString(), QStringLiteral("10.0.0.1"));
        QCOMPARE(restored.config.value("port").toInt(), 502);
        QCOMPARE(restored.config.value("timeoutMs").toInt(), 2000);
        QCOMPARE(restored.config.value("retryCount").toInt(), 3);
    }
};

QTEST_MAIN(TestDataSourceNode)
#include "test_datasourcenode.moc"
