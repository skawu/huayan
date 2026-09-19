#ifndef HUAYAN_IEC61499_DEVICEMODEL_H
#define HUAYAN_IEC61499_DEVICEMODEL_H

#include "huayan_iec61499_model_export.h"

#include "Connection.h"
#include "FunctionBlock.h"
#include "FbTypes.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QString>

/// @brief 功能块网络
///
/// 在一个 Resource 内部，包含一组功能块实例及其连接关系。
/// 对应 IEC 61499 中 Resource 下的一层 FB 网络。
class HUAYAN_IEC61499_MODEL_EXPORT FBNetwork : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString name READ name WRITE setName NOTIFY nameChanged)

public:
    explicit FBNetwork(QObject *parent = nullptr)
        : QObject(parent), m_name(QStringLiteral("FBNetwork")) {}
    ~FBNetwork() override = default;

    QString name() const { return m_name; }
    void setName(const QString &n) { m_name = n; emit nameChanged(); }

    QList<FunctionBlock *> functionBlocks;      ///< 功能块实例列表（QObject 子对象）
    QList<EventConnection> eventConnections;    ///< 事件连接列表
    QList<DataConnection> dataConnections;      ///< 数据连接列表

    void addFunctionBlock(FunctionBlock *fb)
    {
        if (fb) { fb->setParent(this); functionBlocks.append(fb); }
    }

    QJsonObject toJson() const
    {
        QJsonObject obj;
        obj[QStringLiteral("name")] = m_name;
        QJsonArray fbArr, ecArr, dcArr;
        for (const auto *fb : functionBlocks)
            if (fb) fbArr.append(fb->toJson());
        for (const auto &c : eventConnections)  ecArr.append(c.toJson());
        for (const auto &c : dataConnections)   dcArr.append(c.toJson());
        obj[QStringLiteral("functionBlocks")]   = fbArr;
        obj[QStringLiteral("eventConnections")] = ecArr;
        obj[QStringLiteral("dataConnections")]  = dcArr;
        return obj;
    }

    void fromJson(const QJsonObject &json)
    {
        m_name = json.value(QStringLiteral("name")).toString(QStringLiteral("FBNetwork"));
        const QJsonArray ecArr = json.value(QStringLiteral("eventConnections")).toArray();
        const QJsonArray dcArr = json.value(QStringLiteral("dataConnections")).toArray();
        eventConnections.clear();
        dataConnections.clear();
        for (const auto &v : ecArr) eventConnections.append(EventConnection::fromJson(v.toObject()));
        for (const auto &v : dcArr) dataConnections.append(DataConnection::fromJson(v.toObject()));
    }

signals:
    void nameChanged();

protected:
    QString m_name;
};

/// @brief 资源（Resource）
///
/// 设备内部的一个逻辑执行容器。
/// 每个 Resource 包含一个功能块网络（FBNetwork），
/// 拥有独立的执行线程或调度上下文。
class HUAYAN_IEC61499_MODEL_EXPORT Resource : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString name READ name WRITE setName NOTIFY nameChanged)

public:
    explicit Resource(QObject *parent = nullptr)
        : QObject(parent), m_name(QStringLiteral("Resource")), fbNetwork_(nullptr) {}
    ~Resource() override = default;

    QString name() const { return m_name; }
    void setName(const QString &n) { m_name = n; emit nameChanged(); }

    FBNetwork *fbNetwork()
    {
        if (!fbNetwork_) fbNetwork_ = new FBNetwork(this);
        return fbNetwork_;
    }

    QJsonObject toJson() const
    {
        QJsonObject obj;
        obj[QStringLiteral("name")] = m_name;
        if (fbNetwork_) obj[QStringLiteral("fbNetwork")] = fbNetwork_->toJson();
        return obj;
    }

    void fromJson(const QJsonObject &json)
    {
        m_name = json.value(QStringLiteral("name")).toString(QStringLiteral("Resource"));
        if (json.contains(QStringLiteral("fbNetwork")))
            fbNetwork()->fromJson(json.value(QStringLiteral("fbNetwork")).toObject());
    }

signals:
    void nameChanged();

protected:
    QString m_name;
    FBNetwork *fbNetwork_;
};

/// @brief 设备模型（Device Model）
///
/// IEC 61499 系统模型的顶层容器。
/// 一个 Device 包含多个 Resource，形成 Device → Resource → FBNetwork 三层结构。
///
/// Level 1 范围：
/// - 定义 Device 的类型结构和序列化接口
/// - 不实现设备通信或远程管理
class HUAYAN_IEC61499_MODEL_EXPORT DeviceModel : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString name READ name WRITE setName NOTIFY nameChanged)
    Q_PROPERTY(QString deviceId READ deviceId WRITE setDeviceId NOTIFY deviceIdChanged)

public:
    explicit DeviceModel(QObject *parent = nullptr)
        : QObject(parent), m_name(QStringLiteral("Device")), m_deviceId(QStringLiteral("")) {}
    ~DeviceModel() override = default;

    QString name() const { return m_name; }
    void setName(const QString &n) { m_name = n; emit nameChanged(); }

    QString deviceId() const { return m_deviceId; }
    void setDeviceId(const QString &id) { m_deviceId = id; emit deviceIdChanged(); }

    QString description;
    QList<Resource *> resources;

    void addResource(Resource *r)
    {
        if (r) { r->setParent(this); resources.append(r); }
    }

    QJsonObject toJson() const
    {
        QJsonObject obj;
        obj[QStringLiteral("name")] = m_name;
        obj[QStringLiteral("deviceId")] = m_deviceId;
        obj[QStringLiteral("description")] = description;
        QJsonArray rArr;
        for (const auto *r : resources)
            if (r) rArr.append(r->toJson());
        obj[QStringLiteral("resources")] = rArr;
        return obj;
    }

    void fromJson(const QJsonObject &json)
    {
        m_name       = json.value(QStringLiteral("name")).toString(QStringLiteral("Device"));
        m_deviceId   = json.value(QStringLiteral("deviceId")).toString();
        description = json.value(QStringLiteral("description")).toString();
        qDeleteAll(resources);
        resources.clear();
        const QJsonArray rArr = json.value(QStringLiteral("resources")).toArray();
        for (const auto &v : rArr) {
            auto *r = new Resource(this);
            r->fromJson(v.toObject());
            resources.append(r);
        }
    }

signals:
    void nameChanged();
    void deviceIdChanged();

protected:
    QString m_name;
    QString m_deviceId;
};

#endif // HUAYAN_IEC61499_DEVICEMODEL_H
