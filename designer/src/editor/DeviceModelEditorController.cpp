#include "DeviceModelEditorController.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardItemModel>
#include <QStandardItem>
#include <QModelIndex>
#include <QDir>
#include <QFileInfo>
#include <QDateTime>
#include <QDebug>

// IEC 61499 model headers
#include <DeviceModel.h>
#include <FunctionBlock.h>
#include <Serializer.h>
#include <FBTypeRegistry.h>
#include <SIFBRegistry.h>
#include <adapter/ProjectDocumentModelAdapter.h>
#include <validator/validator.h>
#include <validator/validation_result.h>

// ── Custom data roles for tree items ──
enum TreeItemRole {
    ItemTypeRole = Qt::UserRole + 1  // "device" | "resource" | "fbnetwork" | "functionblock"
};

// ── Construction ──

DeviceModelEditorController::DeviceModelEditorController(QObject *parent)
    : QObject(parent)
    , m_treeModel(new QStandardItemModel(this))
{
    m_treeModel->setHorizontalHeaderLabels({tr("设备模型树")});
    connect(m_treeModel, &QStandardItemModel::itemChanged, this, [this]() {
        emit deviceModelChanged();
    });
}

DeviceModelEditorController::~DeviceModelEditorController()
{
    if (m_device) {
        // DeviceModel is a QObject, deletion handled via parent or manually
        delete m_device;
    }
}

// ── Properties ──

QString DeviceModelEditorController::currentDeviceName() const
{
    return m_device ? m_device->name() : QString();
}

// ── Public methods ──

bool DeviceModelEditorController::loadFromJson(const QString &jsonStr)
{
    QJsonParseError error;
    QJsonDocument doc = QJsonDocument::fromJson(jsonStr.toUtf8(), &error);
    if (error.error != QJsonParseError::NoError) {
        emit errorMessage(tr("JSON 解析失败: %1").arg(error.errorString()));
        return false;
    }

    DeviceModel *newDevice = Serializer::deserialize(doc);
    if (!newDevice) {
        emit errorMessage(tr("反序列化失败：无法创建设备模型"));
        return false;
    }

    // Replace current device
    if (m_device) {
        delete m_device;
    }
    m_device = newDevice;
    rebuildTree();
    emit deviceModelChanged();
    return true;
}

QString DeviceModelEditorController::saveToJson() const
{
    if (!m_device) {
        return QString();
    }

    QJsonDocument doc = Serializer::serialize(m_device);
    return QString::fromUtf8(doc.toJson(QJsonDocument::Indented));
}

bool DeviceModelEditorController::loadFromFile(const QString &filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        emit errorMessage(tr("无法打开文件: %1").arg(filePath));
        return false;
    }

    const QByteArray content = file.readAll();
    file.close();

    QJsonParseError error;
    QJsonDocument doc = QJsonDocument::fromJson(content, &error);
    if (error.error != QJsonParseError::NoError) {
        emit errorMessage(tr("JSON 解析失败: %1").arg(error.errorString()));
        return false;
    }

    if (!doc.isObject()) {
        emit errorMessage(tr("文件 JSON 不是对象格式"));
        return false;
    }

    const QJsonObject root = doc.object();

    // ── Format detection ──
    // ProjectDocument format: has "documentVersion" or "schemaVersion" field
    // Standalone format: direct DeviceModel JSON (legacy)
    if (root.contains(QStringLiteral("documentVersion"))
        || root.contains(QStringLiteral("schemaVersion"))) {
        qInfo() << "DeviceModelEditorController: detected ProjectDocument format";

        // Extract deviceModel via adapter
        const QJsonObject dmObj = root.value(QStringLiteral("deviceModel")).toObject();
        DeviceModel *newDevice = ProjectDocumentModelAdapter::deviceModelFromJson(dmObj);
        if (!newDevice) {
            emit errorMessage(tr("ProjectDocument 格式中未找到 deviceModel"));
            return false;
        }

        // Extract FB type definitions from fbTypes.entries
        const QJsonObject fbTypesObj = root.value(QStringLiteral("fbTypes")).toObject();
        const QJsonArray fbEntries = fbTypesObj.value(QStringLiteral("entries")).toArray();
        if (!fbEntries.isEmpty()) {
            ProjectDocumentModelAdapter::fbTypesFromJson(FBTypeRegistry::instance(), fbEntries);
            qInfo() << "DeviceModelEditorController: loaded" << fbEntries.size()
                     << "FB type definitions from ProjectDocument";
        }

        // Replace current device
        if (m_device)
            delete m_device;
        m_device = newDevice;
        rebuildTree();
        emit deviceModelChanged();
        return true;
    }

    // Legacy standalone DeviceModel format
    qInfo() << "DeviceModelEditorController: detected standalone DeviceModel format";

    DeviceModel *newDevice = Serializer::deserialize(doc);
    if (!newDevice) {
        emit errorMessage(tr("反序列化失败：无法创建设备模型"));
        return false;
    }

    if (m_device)
        delete m_device;
    m_device = newDevice;
    rebuildTree();
    emit deviceModelChanged();
    return true;
}

bool DeviceModelEditorController::saveToFile(const QString &filePath)
{
    if (!m_device) {
        emit errorMessage(tr("没有加载设备模型"));
        return false;
    }

    QFile file(filePath);
    QFileInfo info(file);
    if (!info.dir().exists() && !info.dir().mkpath(QStringLiteral("."))) {
        emit errorMessage(tr("无法创建目标目录"));
        return false;
    }

    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        emit errorMessage(tr("无法写入文件: %1").arg(filePath));
        return false;
    }

    // ── Build ProjectDocument-format JSON ──
    QJsonObject root;
    root[QStringLiteral("documentVersion")] = QStringLiteral("1.0.0");
    root[QStringLiteral("documentType")]    = QStringLiteral("huayan-project");
    root[QStringLiteral("storageFormat")]    = QStringLiteral("json");

    // Serialize deviceModel via adapter
    const QJsonObject dmObj =
        ProjectDocumentModelAdapter::deviceModelToJson(m_device);
    if (!dmObj.isEmpty())
        root[QStringLiteral("deviceModel")] = dmObj;

    // Serialize FB type definitions via adapter (merged from both registries)
    const QJsonArray fbArr =
        ProjectDocumentModelAdapter::fbTypesToJson(
            FBTypeRegistry::instance(),
            SIFBRegistry::instance());
    if (!fbArr.isEmpty()) {
        QJsonObject fbTypesObj;
        fbTypesObj[QStringLiteral("entries")] = fbArr;
        root[QStringLiteral("fbTypes")] = fbTypesObj;
    }

    QJsonDocument doc(root);
    file.write(doc.toJson(QJsonDocument::Indented));
    file.close();
    return true;
}

void DeviceModelEditorController::runValidation()
{
    if (!m_device) {
        emit errorMessage(tr("没有加载设备模型，无法验证"));
        return;
    }

    // Run validation using the Validator
    ValidationResult result = Validator::validate(*m_device);
    m_lastValidationJson = QJsonDocument(result.toJson()).toJson();

    emit validationCompleted();
}

void DeviceModelEditorController::newDeviceModel(const QString &name)
{
    if (m_device) {
        delete m_device;
    }

    m_device = new DeviceModel(this);
    m_device->setName(name);
    rebuildTree();
    emit deviceModelChanged();
}

void DeviceModelEditorController::addResource(const QString &name)
{
    if (!m_device) {
        emit errorMessage(tr("没有加载设备模型"));
        return;
    }

    auto *resource = new Resource(m_device);
    resource->setName(name);
    m_device->resources.append(resource);
    rebuildTree();
    emit deviceModelChanged();
}

void DeviceModelEditorController::removeSelectedNode()
{
    if (!m_selectedItem || !m_device) {
        return;
    }

    QString type = m_selectedItem->data(ItemTypeRole).toString();

    if (type == "resource") {
        QString name = m_selectedItem->text();
        for (int i = 0; i < m_device->resources.size(); ++i) {
            if (m_device->resources[i]->name() == name) {
                m_device->resources[i]->deleteLater();
                m_device->resources.removeAt(i);
                break;
            }
        }
    }

    m_selectedItem = nullptr;
    rebuildTree();
    emit deviceModelChanged();
}

QVariantList DeviceModelEditorController::validationErrors() const
{
    QVariantList result;
    if (m_lastValidationJson.isEmpty())
        return result;

    QJsonDocument doc = QJsonDocument::fromJson(m_lastValidationJson);
    QJsonArray issues = doc.object().value("issues").toArray();
    for (const QJsonValue &val : issues) {
        QJsonObject obj = val.toObject();
        QString severity = obj.value("severity").toString();
        if (severity == "error") {
            QVariantMap item;
            item["severity"] = severity;
            item["message"] = obj.value("message").toString();
            item["sourceFb"] = obj.value("sourceFb").toString();
            item["detail"] = obj.value("detail").toString();
            result.append(item);
        }
    }
    return result;
}

QVariantList DeviceModelEditorController::validationWarnings() const
{
    QVariantList result;
    if (m_lastValidationJson.isEmpty())
        return result;

    QJsonDocument doc = QJsonDocument::fromJson(m_lastValidationJson);
    QJsonArray issues = doc.object().value("issues").toArray();
    for (const QJsonValue &val : issues) {
        QJsonObject obj = val.toObject();
        QString severity = obj.value("severity").toString();
        if (severity == "warning") {
            QVariantMap item;
            item["severity"] = severity;
            item["message"] = obj.value("message").toString();
            item["sourceFb"] = obj.value("sourceFb").toString();
            item["detail"] = obj.value("detail").toString();
            result.append(item);
        }
    }
    return result;
}

QVariantList DeviceModelEditorController::validationInfos() const
{
    QVariantList result;
    if (m_lastValidationJson.isEmpty())
        return result;

    QJsonDocument doc = QJsonDocument::fromJson(m_lastValidationJson);
    QJsonArray issues = doc.object().value("issues").toArray();
    for (const QJsonValue &val : issues) {
        QJsonObject obj = val.toObject();
        QString severity = obj.value("severity").toString();
        if (severity != "error" && severity != "warning") {
            QVariantMap item;
            item["severity"] = severity;
            item["message"] = obj.value("message").toString();
            item["sourceFb"] = obj.value("sourceFb").toString();
            item["detail"] = obj.value("detail").toString();
            result.append(item);
        }
    }
    return result;
}

// ── Slots ──

void DeviceModelEditorController::onTreeSelectionChanged(const QModelIndex &current, const QModelIndex &previous)
{
    Q_UNUSED(previous);

    if (!current.isValid()) {
        m_selectedItem = nullptr;
        emit treeSelectionChanged(QString(), -1);
        return;
    }

    m_selectedItem = m_treeModel->itemFromIndex(current);
    if (!m_selectedItem) {
        return;
    }

    QString type = m_selectedItem->data(ItemTypeRole).toString();
    int typeId = 0;
    if (type == "device") typeId = 0;
    else if (type == "resource") typeId = 1;
    else if (type == "fbnetwork") typeId = 2;
    else if (type == "functionblock") typeId = 3;

    emit treeSelectionChanged(m_selectedItem->text(), typeId);
}

// ── Private methods ──

void DeviceModelEditorController::rebuildTree()
{
    m_treeModel->clear();
    m_treeModel->setHorizontalHeaderLabels({tr("设备模型树")});

    if (!m_device) {
        return;
    }

    QStandardItem *rootItem = m_treeModel->invisibleRootItem();
    populateDeviceNode(rootItem, m_device);
}

void DeviceModelEditorController::populateDeviceNode(QStandardItem *parentItem, DeviceModel *device)
{
    auto *deviceItem = new QStandardItem(device->name());
    deviceItem->setData("device", ItemTypeRole);
    deviceItem->setEditable(false);
    parentItem->appendRow(deviceItem);

    for (const auto *resource : device->resources) {
        populateResourceNode(deviceItem, const_cast<Resource *>(resource));
    }
}

void DeviceModelEditorController::populateResourceNode(QStandardItem *parentItem, Resource *resource)
{
    auto *resourceItem = new QStandardItem(resource->name());
    resourceItem->setData("resource", ItemTypeRole);
    resourceItem->setEditable(false);
    parentItem->appendRow(resourceItem);

    // Add FBNetwork node under resource
    auto *fbNetworkItem = new QStandardItem(tr("功能块网络"));
    fbNetworkItem->setData("fbnetwork", ItemTypeRole);
    fbNetworkItem->setEditable(false);
    resourceItem->appendRow(fbNetworkItem);

    // Add all function blocks in the network
    if (resource->fbNetwork()) {
        for (const auto *fb : resource->fbNetwork()->functionBlocks) {
            auto *fbItem = new QStandardItem(fb->name());
            fbItem->setData("functionblock", ItemTypeRole);
            fbItem->setEditable(false);
            fbNetworkItem->appendRow(fbItem);
        }
    }
}
