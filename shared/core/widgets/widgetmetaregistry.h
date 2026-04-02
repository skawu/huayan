#ifndef HUAYAN_CORE_WIDGETS_WIDGETMETAREGISTRY_H
#define HUAYAN_CORE_WIDGETS_WIDGETMETAREGISTRY_H

#include "widgetmeta.h"

#include <QMap>
#include <QString>
#include <QStringList>
#include <QVariantList>

class WidgetMetaRegistry
{
public:
    static const WidgetMetaRegistry &instance();

    bool has(const QString &type) const;
    WidgetMeta meta(const QString &type) const;
    QStringList types() const;
    QVariantList allMeta() const;

private:
    WidgetMetaRegistry();

    void registerBuiltins();
    void registerWidget(const WidgetMeta &meta);

    QMap<QString, WidgetMeta> m_registry;
};

#endif // HUAYAN_CORE_WIDGETS_WIDGETMETAREGISTRY_H
