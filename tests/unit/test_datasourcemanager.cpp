#include <QObject>
#include <QTest>
#include <QSignalSpy>

#include "core/services/datasourcemanager.h"
#include "core/services/runtimedatabridge.h"
#include "core/services/TagServiceAdapter.h"
#include "huayan/tagstore/InMemoryTagStore.h"

#include "huayan/infrastructure/engineering/CanonicalProjectReader.h"

using huayan::infrastructure::engineering::CanonicalDataSourceNode;

/// @brief DataSourceManager 单元测试（canonical CanonicalDataSourceNode 输入）
///
/// 验证 ProtocolAdapterRegistry 注册、DataSourceManager 加载/启动/停止，
/// 以及错误场景（空列表、未知类型、按 ID 查找）。
class TestDataSourceManager : public QObject
{
    Q_OBJECT

private slots:
    void initDefaultRegistry()
    {
        const QStringList types = ProtocolAdapterRegistry::availableAdapters();
        QVERIFY(types.contains(QStringLiteral("modbusTcp")));
        QVERIFY(types.contains(QStringLiteral("modbusRtu")));
    }

    void createModbusAdapter()
    {
        IProtocolAdapter *tcp = ProtocolAdapterRegistry::createAdapter(QStringLiteral("modbusTcp"));
        QVERIFY(tcp != nullptr);
        QCOMPARE(tcp->adapterType(), QStringLiteral("modbusTcp"));
        delete tcp;

        IProtocolAdapter *rtu = ProtocolAdapterRegistry::createAdapter(QStringLiteral("modbusRtu"));
        QVERIFY(rtu != nullptr);
        // modbusTcp/modbusRtu 共用 ModbusAdapter 类，transport 通过 configure() 区分
        QCOMPARE(rtu->adapterType(), QStringLiteral("modbusTcp"));
        delete rtu;
    }

    void loadFromNodes()
    {
        huayan::tagstore::InMemoryTagStore tagStore;
        TagServiceAdapter tagService(tagStore, tagStore, nullptr);
        RuntimeDataBridge bridge(&tagService);
        DataSourceManager dsManager(&bridge);

        std::vector<CanonicalDataSourceNode> nodes;
        CanonicalDataSourceNode node1;
        node1.type = "modbusTcp";
        node1.id = "ds1";
        node1.label = "PLC-1";
        node1.enabled = true;
        node1.pollingIntervalMs = 1000;
        nodes.push_back(node1);

        CanonicalDataSourceNode node2;
        node2.type = "modbusRtu";
        node2.id = "ds2";
        node2.label = "PLC-2";
        node2.enabled = true;
        node2.pollingIntervalMs = 500;
        nodes.push_back(node2);

        QVERIFY(dsManager.loadFromNodes(nodes));
        QCOMPARE(dsManager.adapters().size(), 2);
    }

    void emptyList()
    {
        huayan::tagstore::InMemoryTagStore tagStore;
        TagServiceAdapter tagService(tagStore, tagStore, nullptr);
        RuntimeDataBridge bridge(&tagService);
        DataSourceManager dsManager(&bridge);

        std::vector<CanonicalDataSourceNode> empty;
        QVERIFY(!dsManager.loadFromNodes(empty));
        QVERIFY(dsManager.adapters().isEmpty());
    }

    void unknownType()
    {
        huayan::tagstore::InMemoryTagStore tagStore;
        TagServiceAdapter tagService(tagStore, tagStore, nullptr);
        RuntimeDataBridge bridge(&tagService);
        DataSourceManager dsManager(&bridge);

        std::vector<CanonicalDataSourceNode> nodes;
        CanonicalDataSourceNode node;
        node.type = "nonexistent";
        node.id = "bad";
        node.enabled = true;
        nodes.push_back(node);

        // Unknown type should not crash, loadFromNodes returns false if no valid adapters
        QVERIFY(!dsManager.loadFromNodes(nodes));
        QVERIFY(dsManager.adapters().isEmpty());
    }

    void adapterById()
    {
        huayan::tagstore::InMemoryTagStore tagStore;
        TagServiceAdapter tagService(tagStore, tagStore, nullptr);
        RuntimeDataBridge bridge(&tagService);
        DataSourceManager dsManager(&bridge);

        std::vector<CanonicalDataSourceNode> nodes;
        CanonicalDataSourceNode node1;
        node1.type = "modbusTcp";
        node1.id = "plc1";
        node1.enabled = true;
        nodes.push_back(node1);

        CanonicalDataSourceNode node2;
        node2.type = "modbusTcp";
        node2.id = "plc2";
        node2.enabled = true;
        nodes.push_back(node2);

        QVERIFY(dsManager.loadFromNodes(nodes));

        IProtocolAdapter *found = dsManager.adapterById(QStringLiteral("plc1"));
        QVERIFY(found != nullptr);
        QCOMPARE(found->adapterType(), QStringLiteral("modbusTcp"));

        // Non-existent ID → nullptr
        QVERIFY(dsManager.adapterById(QStringLiteral("ghost")) == nullptr);
    }

    void disabledNode()
    {
        huayan::tagstore::InMemoryTagStore tagStore;
        TagServiceAdapter tagService(tagStore, tagStore, nullptr);
        RuntimeDataBridge bridge(&tagService);
        DataSourceManager dsManager(&bridge);

        std::vector<CanonicalDataSourceNode> nodes;
        CanonicalDataSourceNode node1;
        node1.type = "modbusTcp";
        node1.id = "active";
        node1.enabled = true;
        nodes.push_back(node1);

        CanonicalDataSourceNode node2;
        node2.type = "modbusRtu";
        node2.id = "disabled";
        node2.enabled = false;
        nodes.push_back(node2);

        QVERIFY(dsManager.loadFromNodes(nodes));
        QCOMPARE(dsManager.adapters().size(), 1);
        QVERIFY(dsManager.adapterById(QStringLiteral("active")) != nullptr);
        QVERIFY(dsManager.adapterById(QStringLiteral("disabled")) == nullptr);
    }
};

QTEST_MAIN(TestDataSourceManager)
#include "test_datasourcemanager.moc"
