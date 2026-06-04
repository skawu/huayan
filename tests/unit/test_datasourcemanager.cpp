#include <QObject>
#include <QTest>
#include <QSignalSpy>

#include "core/services/datasourcemanager.h"
#include "core/services/runtimedatabridge.h"
#include "core/services/mocktagservice.h"

/// @brief DataSourceManager 单元测试
///
/// 验证 ProtocolAdapterRegistry 注册、DataSourceManager 加载/启动/停止，
/// 以及错误场景（空列表、未知类型、按 ID 查找）。
class TestDataSourceManager : public QObject
{
    Q_OBJECT

private slots:
    /// @brief 验证 modbusTcp 和 modbusRtu 已在 Registry 中注册
    void initDefaultRegistry()
    {
        const QStringList types = ProtocolAdapterRegistry::availableAdapters();
        QVERIFY(types.contains(QStringLiteral("modbusTcp")));
        QVERIFY(types.contains(QStringLiteral("modbusRtu")));
    }

    /// @brief 验证已注册的适配器可通过 createAdapter 创建
    /// @note modbusTcp/modbusRtu 共用同一个 ModbusAdapter 类，adapterType() 均返回 "modbusTcp"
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

    /// @brief 加载含 2 个节点的列表，验证 adapter 创建成功
    void loadFromNodes()
    {
        MockTagService tagService;
        RuntimeDataBridge bridge(&tagService);
        DataSourceManager dsManager(&bridge);

        QList<DataSourceNode> nodes;
        DataSourceNode node1;
        node1.type = QStringLiteral("modbusTcp");
        node1.id = QStringLiteral("ds1");
        node1.label = QStringLiteral("PLC-1");
        node1.enabled = true;
        node1.pollingIntervalMs = 1000;
        nodes.append(node1);

        DataSourceNode node2;
        node2.type = QStringLiteral("modbusRtu");
        node2.id = QStringLiteral("ds2");
        node2.label = QStringLiteral("PLC-2");
        node2.enabled = true;
        node2.pollingIntervalMs = 500;
        nodes.append(node2);

        QVERIFY(dsManager.loadFromNodes(nodes));
        QCOMPARE(dsManager.adapters().size(), 2);
    }

    /// @brief 空列表加载，验证不 crash 且返回 false
    void emptyList()
    {
        MockTagService tagService;
        RuntimeDataBridge bridge(&tagService);
        DataSourceManager dsManager(&bridge);

        QList<DataSourceNode> empty;
        QVERIFY(!dsManager.loadFromNodes(empty));
        QVERIFY(dsManager.adapters().isEmpty());
    }

    /// @brief 未知类型节点，验证优雅处理
    void unknownType()
    {
        MockTagService tagService;
        RuntimeDataBridge bridge(&tagService);
        DataSourceManager dsManager(&bridge);

        QList<DataSourceNode> nodes;
        DataSourceNode node;
        node.type = QStringLiteral("nonexistent");
        node.id = QStringLiteral("bad");
        node.enabled = true;
        nodes.append(node);

        // Unknown type should not crash, loadFromNodes returns false if no valid adapters
        QVERIFY(!dsManager.loadFromNodes(nodes));
        QVERIFY(dsManager.adapters().isEmpty());
    }

    /// @brief 验证按 ID 查找适配器
    void adapterById()
    {
        MockTagService tagService;
        RuntimeDataBridge bridge(&tagService);
        DataSourceManager dsManager(&bridge);

        QList<DataSourceNode> nodes;
        DataSourceNode node1;
        node1.type = QStringLiteral("modbusTcp");
        node1.id = QStringLiteral("plc1");
        node1.enabled = true;
        nodes.append(node1);

        DataSourceNode node2;
        node2.type = QStringLiteral("modbusTcp");
        node2.id = QStringLiteral("plc2");
        node2.enabled = true;
        nodes.append(node2);

        QVERIFY(dsManager.loadFromNodes(nodes));

        IProtocolAdapter *found = dsManager.adapterById(QStringLiteral("plc1"));
        QVERIFY(found != nullptr);
        QCOMPARE(found->adapterType(), QStringLiteral("modbusTcp"));

        // Non-existent ID → nullptr
        QVERIFY(dsManager.adapterById(QStringLiteral("ghost")) == nullptr);
    }

    /// @brief 验证 disabled 的节点被跳过
    void disabledNode()
    {
        MockTagService tagService;
        RuntimeDataBridge bridge(&tagService);
        DataSourceManager dsManager(&bridge);

        QList<DataSourceNode> nodes;
        DataSourceNode node1;
        node1.type = QStringLiteral("modbusTcp");
        node1.id = QStringLiteral("active");
        node1.enabled = true;
        nodes.append(node1);

        DataSourceNode node2;
        node2.type = QStringLiteral("modbusRtu");
        node2.id = QStringLiteral("disabled");
        node2.enabled = false;
        nodes.append(node2);

        QVERIFY(dsManager.loadFromNodes(nodes));
        QCOMPARE(dsManager.adapters().size(), 1);
        QVERIFY(dsManager.adapterById(QStringLiteral("active")) != nullptr);
        QVERIFY(dsManager.adapterById(QStringLiteral("disabled")) == nullptr);
    }
};

QTEST_MAIN(TestDataSourceManager)
#include "test_datasourcemanager.moc"
