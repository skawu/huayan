#include "bindingengine.h"
#include <QDebug>

BindingEngine::BindingEngine(QObject *parent)
    : IBindingEngine(parent)
{
}

BindingEngine::~BindingEngine() = default;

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

    qDebug() << "BindingEngine: registered binding" << bindingId
             << "for target" << target;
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

    const QString sourcePath = b.value("sourcePath").toString();
    const QString property   = b.value("property").toString();
    const QString tagName    = b.value("tagName").toString();
    const QVariant fallback  = b.value("fallback");

    // ── 模拟执行：打印 sourcePath，模拟写入 ─────────────────
    qDebug().noquote()
        << "[BindingEngine] refreshBinding:"
        << "id =" << bindingId
        << "tag =" << tagName
        << "sourcePath =" << sourcePath
        << "property =" << property;

    // 模拟从数据源读取值（当前使用 fallback 模拟）
    QVariant simulatedValue = fallback.isValid() ? fallback : QVariant("__mock__");

    // 模拟写入目标控件属性
    if (entry.target && !property.isEmpty()) {
        entry.target->setProperty(property.toUtf8().constData(), simulatedValue);
        qDebug().noquote()
            << "[BindingEngine]  >> wrote to target:"
            << "property =" << property
            << "value =" << simulatedValue;
    } else {
        qDebug().noquote()
            << "[BindingEngine]  >> (no target property to write)";
    }

    emit bindingUpdated(bindingId, tagName, simulatedValue);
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
    qDebug() << "BindingEngine: suspended (skeleton: no-op)";
}

void BindingEngine::resumeAll()
{
    m_suspended = false;
    qDebug() << "BindingEngine: resumed (skeleton: no-op)";
}
