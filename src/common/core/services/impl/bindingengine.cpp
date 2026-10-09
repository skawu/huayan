#include "bindingengine.h"
#include "../runtimedatabridge.h"
#include "../tagquality.h"
#include <QDebug>
#include <QMetaProperty>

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
    QString tagName = binding.value("tagName").toString();
    if (tagName.isEmpty()) {
        tagName = binding.value("sourceRef").toString();
    }
    if (tagName.isEmpty()) {
        const QString sourcePath = binding.value("sourcePath").toString();
        if (sourcePath.startsWith("tags.")) {
            tagName = sourcePath.mid(5);
        }
    }
    return tagName;
}

QString BindingEngine::resolveSourcePath(const QVariantMap &binding) const
{
    QString sourcePath = binding.value("sourcePath").toString();
    if (sourcePath.isEmpty()) {
        sourcePath = QStringLiteral("value");
    }
    return sourcePath;
}

static QString diagnosticContext(const QVariantMap &binding)
{
    const QString pageId = binding.value(QStringLiteral("pageId")).toString();
    const QString itemId = binding.value(QStringLiteral("itemId")).toString();
    const QString bindId = binding.value(QStringLiteral("id")).toString();
    QString ctx;
    if (!pageId.isEmpty()) ctx += QStringLiteral(" page=") + pageId;
    if (!itemId.isEmpty()) ctx += QStringLiteral(" item=") + itemId;
    if (!bindId.isEmpty()) ctx += QStringLiteral(" binding=") + bindId;
    return ctx;
}

bool BindingEngine::registerBinding(const QVariantMap &binding, QObject *target)
{
    if (!target) {
        qWarning().noquote()
            << "[BindingEngine]" << diagnosticContext(binding)
            << "registerBinding: target is null";
        return false;
    }

    const QString bindingId = binding.value("id").toString();
    if (bindingId.isEmpty()) {
        qWarning().noquote()
            << "[BindingEngine]" << diagnosticContext(binding)
            << "registerBinding: binding id is empty";
        return false;
    }

    if (m_bindings.contains(bindingId)) {
        qWarning().noquote()
            << "[BindingEngine]" << diagnosticContext(binding)
            << "registerBinding: duplicate binding id:" << bindingId;
        return false;
    }

    m_bindings.insert(bindingId, {binding, target});
    m_targetIndex[target].insert(bindingId);

    qDebug().noquote()
        << "[BindingEngine] registered binding" << bindingId
        << diagnosticContext(binding)
        << "for target" << target
        << "tagName =" << resolveTagName(binding)
        << "property =" << binding.value("property").toString()
        << "sourcePath =" << resolveSourcePath(binding);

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

    // Per-binding availability projection flag on the bound target. A transient
    // projection of whether the binding currently has a valid Runtime fact. It
    // never stores a value and never promotes a fallback into truth; the UI
    // derives its no-data/unavailable presentation from this flag instead of
    // inferring validity from a residual numeric value.
    const auto markAvailable = [&](bool available) {
        if (entry.target && !property.isEmpty()) {
            entry.target->setProperty((property + QStringLiteral("Available")).toUtf8().constData(),
                                     available);
        }
    };

    if (property.isEmpty()) {
        const QString error = QStringLiteral("InvalidProperty: targetProperty is empty");
        qWarning().noquote()
            << "[BindingEngine]" << diagnosticContext(b)
            << error;
        emit bindingFailed(bindingId, error);
        markAvailable(false);
        return;
    }

    if (entry.target && !entry.target->dynamicPropertyNames().contains(property.toUtf8())) {
        qDebug().noquote()
            << "[BindingEngine]" << diagnosticContext(b)
            << "DynamicProperty:" << property
            << "(will be created dynamically)";
    }

    if (tagName.isEmpty() && !sourcePath.isEmpty() && sourcePath != QStringLiteral("value")) {
        const QString error = QStringLiteral("InvalidSourcePath: cannot extract tag from sourcePath=")
            + sourcePath;
        qWarning().noquote()
            << "[BindingEngine]" << diagnosticContext(b)
            << error;
        emit bindingFailed(bindingId, error);
        markAvailable(false);
        return;
    }

    if (!m_dataBridge) {
        const QString error = QStringLiteral("RuntimeDataAuthorityUnavailable: RuntimeDataBridge is null");
        qWarning().noquote()
            << "[BindingEngine]" << diagnosticContext(b)
            << error;
        emit bindingFailed(bindingId, error);
        markAvailable(false);
        return;
    }

    if (tagName.isEmpty()) {
        const QString error = QStringLiteral("MissingSource: binding has no resolvable tag source");
        qWarning().noquote()
            << "[BindingEngine]" << diagnosticContext(b)
            << error;
        emit bindingFailed(bindingId, error);
        markAvailable(false);
        return;
    }

    if (!m_dataBridge->hasTag(tagName)) {
        const QString error = QStringLiteral("MissingTag: tag not found: ") + tagName;
        qWarning().noquote()
            << "[BindingEngine]" << diagnosticContext(b)
            << "error =" << error;
        emit bindingFailed(bindingId, error);

        // A configured fallback is a presentation fallback only. The missing
        // Runtime fact remains explicit through bindingFailed and is never
        // promoted into the Runtime authority.
        if (fallback.isValid()) {
            const bool ok = entry.target
                ? entry.target->setProperty(property.toUtf8().constData(), fallback)
                : false;
            emit bindingUpdated(bindingId, tagName, fallback);
            qDebug().noquote()
                << "[BindingEngine] presentation fallback for" << bindingId
                << "property =" << property
                << "fallback =" << fallback
                << "ok =" << ok;
        }
        // Fallback is presentation-only; the missing Runtime fact stays explicit
        // and the binding is NOT authoritative, so mark it unavailable.
        markAvailable(false);
        return;
    }

    // #1438 fail-closed guard: a tag that is present but in a clearly negative
    // state (Bad / Stale / Disconnected) must NOT be projected as a valid value.
    // Presentation is a projection of the Runtime authority, never a second
    // state store; we never fabricate Good from a stale/bad/offline sample.
    const TagQuality quality = m_dataBridge->tagQuality(tagName);
    if (quality == TagQuality::Bad
        || quality == TagQuality::Stale
        || quality == TagQuality::Disconnected) {
        const QString state = tagQualityState(quality);
        const QString error = QStringLiteral("TagNotGood: tag=") + tagName
                              + QStringLiteral(" quality=") + state;
        qWarning().noquote()
            << "[BindingEngine]" << diagnosticContext(b)
            << "error =" << error;
        emit bindingFailed(bindingId, error);

        // A configured fallback is presentation-only; the negative Runtime fact
        // stays explicit through bindingFailed and is never promoted to truth.
        if (fallback.isValid()) {
            const bool ok = entry.target
                ? entry.target->setProperty(property.toUtf8().constData(), fallback)
                : false;
            emit bindingUpdated(bindingId, tagName, fallback);
            qDebug().noquote()
                << "[BindingEngine] presentation fallback for" << bindingId
                << "property =" << property
                << "fallback =" << fallback
                << "ok =" << ok;
        }
        markAvailable(false);
        return;
    }

    const QVariant value = m_dataBridge->readTagValue(tagName, sourcePath, fallback);
    qDebug().noquote()
        << "[BindingEngine] refreshBinding:"
        << diagnosticContext(b)
        << "tag =" << tagName
        << "sourcePath =" << sourcePath
        << "property =" << property
        << "value =" << value
        << "(from RuntimeDataBridge)";

    if (entry.target) {
        entry.target->setProperty(property.toUtf8().constData(), value);
        markAvailable(true);
        qDebug().noquote()
            << "[BindingEngine]  >> setProperty: target =" << entry.target
            << "property =" << property
            << "value =" << value;
    }

    if (entry.target) {
        const int propIndex = entry.target->metaObject()->indexOfProperty(property.toUtf8().constData());
        if (propIndex >= 0) {
            const QMetaProperty metaProp = entry.target->metaObject()->property(propIndex);
            const QVariant::Type expectedType = static_cast<QVariant::Type>(metaProp.type());
            if (expectedType != QVariant::Invalid && value.isValid()
                && value.type() != expectedType
                && !value.canConvert(static_cast<int>(expectedType))) {
                const QString error = QStringLiteral("TypeMismatch: property=")
                    + property + QStringLiteral(" expected=") + QString::number(expectedType)
                    + QStringLiteral(" got=") + value.typeName();
                qWarning().noquote()
                    << "[BindingEngine]" << diagnosticContext(b)
                    << "warn =" << error;
            }
        }
    }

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
