#pragma once

#include <QAbstractItemModel>
#include <QObject>
#include <QString>
#include <QStandardItemModel>
#include <QVariantList>
#include <QJsonDocument>

class DeviceModel;
class Resource;
class FBNetwork;
class FunctionBlock;

/// @brief 设备模型编辑器控制器
///
/// 桥接 IEC 61499 DeviceModel 与 QML 之间，提供设备树数据、属性编辑、
/// 序列化保存/加载和预保存验证功能。
///
/// 使用方式（QML）：
/// @code
///   deviceModelEditor.loadFromFile("path/to/model.hy")
///   deviceModelEditor.runValidation()
///   deviceModelEditor.saveToFile("path/to/model.hy")
/// @endcode
class DeviceModelEditorController : public QObject {
    Q_OBJECT
    /// @brief 当前设备模型名称
    Q_PROPERTY(QString currentDeviceName READ currentDeviceName NOTIFY deviceModelChanged)
    /// @brief 设备树模型（QStandardItemModel，供 TreeView 使用）
    Q_PROPERTY(QAbstractItemModel *treeModel READ treeModel CONSTANT)
    /// @brief 是否已加载设备模型
    Q_PROPERTY(bool hasDevice READ hasDevice NOTIFY deviceModelChanged)
    /// @brief 设备摘要列表（当前设备的名称、类型、资源数量等）
    Q_PROPERTY(QVariantList deviceList READ deviceList NOTIFY deviceModelChanged)
    /// @brief 当前选中功能块的类型信息（端口定义等）
    Q_PROPERTY(QVariantMap selectedFBTypeInfo READ selectedFBTypeInfo NOTIFY selectedFBTypeInfoChanged)
    /// @brief 当前选中功能块网络的全部数据（FB 列表 + 连接列表）
    Q_PROPERTY(QVariantMap selectedFBNetworkData READ selectedFBNetworkData NOTIFY selectedFBNetworkChanged)

public:
    explicit DeviceModelEditorController(QObject *parent = nullptr);
    ~DeviceModelEditorController() override;

    QString currentDeviceName() const;
    QAbstractItemModel *treeModel() const { return m_treeModel; }
    bool hasDevice() const { return m_device != nullptr; }
    QVariantMap selectedFBTypeInfo() const { return m_selectedFBTypeInfo; }
    QVariantMap selectedFBNetworkData() const { return m_selectedFBNetworkData; }

    /// @brief 从 JSON 字符串加载设备模型
    Q_INVOKABLE bool loadFromJson(const QString &jsonStr);
    /// @brief 将当前设备模型序列化为 JSON 字符串
    Q_INVOKABLE QString saveToJson() const;
    /// @brief 从文件加载设备模型
    Q_INVOKABLE bool loadFromFile(const QString &filePath);
    /// @brief 将当前设备模型保存到文件
    Q_INVOKABLE bool saveToFile(const QString &filePath);

    /// @brief 运行全部验证规则
    Q_INVOKABLE void runValidation();
    /// @brief 新建一个空白设备模型
    Q_INVOKABLE void newDeviceModel(const QString &name);

    /// @brief 创建设备，包含名称和类型
    Q_INVOKABLE void createDevice(const QString &name, const QString &deviceType);

    /// @brief 添加资源到当前设备
    Q_INVOKABLE void addResource(const QString &name);
    /// @brief 删除当前选中的树节点
    Q_INVOKABLE void removeSelectedNode();

    /// @brief 获取设备摘要列表
    QVariantList deviceList() const;

    /// @brief 获取验证结果中的错误列表（QVariantList of {severity, message, sourceFb, detail}）
    Q_INVOKABLE QVariantList validationErrors() const;
    /// @brief 获取验证结果中的警告列表
    Q_INVOKABLE QVariantList validationWarnings() const;
    /// @brief 获取验证结果中的信息列表
    Q_INVOKABLE QVariantList validationInfos() const;

signals:
    /// @brief 设备模型内容发生变化
    void deviceModelChanged();
    /// @brief 验证完成
    void validationCompleted();
    /// @brief 树节点选中状态变化
    void treeSelectionChanged(const QString &itemName, int itemType);
    /// @brief 选中功能块的类型信息变化
    void selectedFBTypeInfoChanged();
    /// @brief 选中功能块网络数据变化
    void selectedFBNetworkChanged();
    /// @brief 错误消息
    void errorMessage(const QString &message);

public slots:
    /// @brief 响应树视图选中变化
    void onTreeSelectionChanged(const QModelIndex &current, const QModelIndex &previous);

private:
    /// @brief 重建树模型
    void rebuildTree();
    /// @brief 向树模型添加设备子项
    void populateDeviceNode(QStandardItem *parentItem, DeviceModel *device);
    /// @brief 向树模型添加资源子项
    void populateResourceNode(QStandardItem *parentItem, Resource *resource);
    /// @brief 更新选中功能块的类型信息
    void updateSelectedFBTypeInfo(const QString &fbName);
    /// @brief 更新选中功能块网络的数据
    void updateSelectedFBNetworkData(const QString &resourceName);

    DeviceModel *m_device = nullptr;
    QStandardItemModel *m_treeModel = nullptr;
    QStandardItem *m_selectedItem = nullptr;
    QByteArray m_lastValidationJson;
    QVariantMap m_selectedFBTypeInfo;
    QVariantMap m_selectedFBNetworkData;
    QString m_selectedParentResourceName;
};
