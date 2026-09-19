#include "HyRuntimeBridge.h"

namespace huayan::Runtime {

HyRuntimeBridge::HyRuntimeBridge(QObject* parent)
    : QObject(parent)
{
}

void HyRuntimeBridge::onBindingUpdated(const huayan::Binding::HyBindingUpdate& update)
{
    emit propertyUpdateRequested(QString::fromStdString(update.pageId),
                                 QString::fromStdString(update.componentId),
                                 QString::fromStdString(update.propertyName),
                                 toQVariant(update.value));
}

QVariant HyRuntimeBridge::toQVariant(const huayan::Core::HyValue& value)
{
    if (std::holds_alternative<std::monostate>(value)) {
        return {};
    }
    if (const auto* boolValue = std::get_if<bool>(&value)) {
        return QVariant::fromValue(*boolValue);
    }
    if (const auto* intValue = std::get_if<std::int64_t>(&value)) {
        return QVariant::fromValue(static_cast<qlonglong>(*intValue));
    }
    if (const auto* doubleValue = std::get_if<double>(&value)) {
        return QVariant::fromValue(*doubleValue);
    }
    if (const auto* stringValue = std::get_if<std::string>(&value)) {
        return QVariant::fromValue(QString::fromStdString(*stringValue));
    }
    return {};
}

} // namespace huayan::Runtime
