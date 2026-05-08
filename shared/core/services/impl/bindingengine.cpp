#include "bindingengine.h"
#include "../runtimedatabridge.h"
#include <QDebug>

BindingEngine::BindingEngine(QObject *parent)
    : IBindingEngine(parent)
{
}

BindingEngine::~BindingEngine() = default;

void BindingEngine::setDataBridge(RuntimeDataBridge *dataBridge)
{
    m_dataBridge = dataBridge;
    qDebug().noquote()
        << "[BindingEngine] RuntimeDataBridge set:" << (m_dataBridge ? "connected" : "null");
}

QStringList BindingEngine::bindingIds() const
{
    return m_bindings.keys();
}

QVariantMap BindingEngine::bindingConfig(const QString &bindingId) const
{
    auto it = m_bindings.find(bindingId);
    if (it == m_bindings.end()) {
        return {};
    }
    return it.value().binding;
}

QString BindingEngine::resolveTagName(const QVariantMap &binding) const
{
    // 支持三种格式：tagName（旧）、sourceRef（BindingModel 标准）、sourceRef 后备
    QString tagName = binding.value("tagName").toString();
    if (tagName.isEmpty()) {
        tagName = binding.value("sourceRef").toString();
    }
    if (tagName.isEmpty()) {
        // 尝试从 sourcePath 提取：格式如 "tags.temperature" → "temperature"
        const QString sourcePath = binding.value("sourcePath").toString();
        if (sourcePath.startsWith("tags.")) {
            tagName = sourcePath.mid(5); // 去掉 "tags." 前缀
        }
    }
    return tagName;
}

QString BindingEngine::resolveSourcePath(const QVariantMap &binding) const
{
    // 支持两种格式：sourcePath 直读、没有时默认 "value"
    QString sourcePath = binding.value("sourcePath").toString();
    if (sourcePath.isEmpty()) {
        sourcePath = QStringLiteral("value");
    }
    return sourcePath;
}

bool BindingEngine::registerBinding(const QVariantMap &binding, QObject *target)
{
    if (!target) {
        qWarning() << "BindingEngine::registerBinding: target is null";
        return false;
    }

    const QString bindingId = binding.value("id").toString();
    if (bindingId.isEmpty()) {
        qWarning() << "BindingEngine::registerBinding: binding id is empty";
        return false;
    }

    if (m_bindings.contains(bindingId)) {
        qWarning() << "BindingEngine::registerBinding: duplicate binding id:" << bindingId;
        return false;
    }

    m_bindings.insert(bindingId, {binding, target});
    m_targetIndex[target].insert(bindingId);

    qDebug().noquote()
        << "[BindingEngine] registered binding" << bindingId
        << "for target" << target
        << "tagName =" << resolveTagName(binding)
        << "property =" << binding.value("property").toString()
        << "sourcePath =" << resolveSourcePath(binding);

    // 注册成功后立即刷新一次，获取初始值
    refreshBinding(bindingId);

    return true;
}

void BindingEngine::registerBindings(const QVariantList &bindings, QObject *target)
{
    if (!target) {
        qWarning() << "BindingEngine::registerBindings: target is null";
        return;
    }

    int successCount = 0;
    for (const QVariant &v : bindings) {
        if (registerBinding(v.toMap(), target)) {
            ++successCount;
        }
    }

    qDebug() << "BindingEngine: registered" << successCount
             << "of" << bindings.size() << "bindings for target" << target;
}

void BindingEngine::unregisterBinding(const QString &bindingId)
{
    auto it = m_bindings.find(bindingId);
    if (it == m_bindings.end()) {
        qWarning() << "BindingEngine::unregisterBinding: binding not found:" << bindingId;
        return;
    }

    QObject *target = it.value().target;
    if (target) {
        m_targetIndex[target].remove(bindingId);
        if (m_targetIndex[target].isEmpty()) {
            m_targetIndex.remove(target);
        }
    }

    m_bindings.erase(it);
    qDebug() << "BindingEngine: unregistered binding" << bindingId;
}

void BindingEngine::unregisterBindingsForObject(QObject *target)
{
    if (!target) {
        qWarning() << "BindingEngine::unregisterBindingsForObject: target is null";
        return;
    }

    auto it = m_targetIndex.find(target);
    if (it == m_targetIndex.end()) {
        return;
    }

    const QSet<QString> bindingIds = it.value();
    for (const QString &id : bindingIds) {
        m_bindings.remove(id);
    }
    m_targetIndex.erase(it);

    qDebug() << "BindingEngine: unregistered" << bindingIds.size()
             << "bindings for target" << target;
}

void BindingEngine::refreshBinding(const QString &bindingId)
{
    if (m_suspended) {
        qDebug() << "BindingEngine::refreshBinding: suspended, skipping" << bindingId;
        return;
    }

    auto it = m_bindings.find(bindingId);
    if (it == m_bindings.end()) {
        qWarning() << "BindingEngine::refreshBinding: binding not found:" << bindingId;
        return;
    }

    const BindingEntry &entry = it.value();
    const QVariantMap &b = entry.binding;
    const QString property = b.value("property").toString();

    const QString tagName = resolveTagName(b);
    const QString sourcePath = resolveSourcePath(b);
    const QVariant fallback = b.value("fallback");

    // ── 从 RuntimeDataBridge 读取真实数据 ────────────────────
    QVariant value;

    if (m_dataBridge && !tagName.isEmpty()) {
        value = m_dataBridge->readTagValue(tagName, sourcePath, fallback);
        qDebug().noquote()
            << "[BindingEngine] refreshBinding:"
            << "id =" << bindingId
            << "tag =" << tagName
            << "sourcePath =" << sourcePath
            << "property =" << property
            << "value =" << value
            << "(from RuntimeDataBridge)";
    } else {
        // 没有数据桥接时使用 fallback 或模拟值
        value = fallback.isValid() ? fallback : QVariant("__mock__");
        qDebug().noquote()
            << "[BindingEngine] refreshBinding:"
            << "id =" << bindingId
            << "property =" << property
            << "value =" << value
            << "(mock, no RuntimeDataBridge)";
    }

    // ── 写入目标控件属性 ─────────────────────────────────────
    if (entry.target && !property.isEmpty()) {
        entry.target->setProperty(property.toUtf8().constData(), value);
        qDebug().noquote()
            << "[BindingEngine]  >> setProperty: target =" << entry.target
            << "property =" << property
            << "value =" << value;
    }

    // ── 发射 bindingUpdated 信号 ─────────────────────────────
    emit bindingUpdated(bindingId, tagName, value);
}

void BindingEngine::refreshBindingsForObject(QObject *target)
{
    if (!target) {
        qWarning() << "BindingEngine::refreshBindingsForObject: target is null";
        return;
    }

    auto it = m_targetIndex.find(target);
    if (it == m_targetIndex.end()) {
        return;
    }

    const QSet<QString> &bindingIds = it.value();
    for (const QString &id : bindingIds) {
        refreshBinding(id);
    }

    qDebug() << "BindingEngine::refreshBindingsForObject: refreshed"
             << bindingIds.size() << "bindings for target" << target;
}

void BindingEngine::suspendAll()
{
    m_suspended = true;
    qDebug() << "BindingEngine: suspended";
}

void BindingEngine::resumeAll()
{
    m_suspended = false;
    qDebug() << "BindingEngine: resumed";
}
