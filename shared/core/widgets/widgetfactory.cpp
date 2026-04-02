#include "widgetfactory.h"

#include "core/project/widgetinstancemodel.h"
#include "widgetmetaregistry.h"

#include <QUuid>

WidgetFactory::WidgetFactory(QObject *parent)
    : QObject(parent)
{
}

QVariantList WidgetFactory::availableWidgets() const
{
    return WidgetMetaRegistry::instance().allMeta();
}

QVariantMap WidgetFactory::widgetMeta(const QString &type) const
{
    if (!WidgetMetaRegistry::instance().has(type)) {
        return {};
    }

    return WidgetMetaRegistry::instance().meta(type).toVariantMap();
}

QVariantMap WidgetFactory::createWidget(const QString &type, double x, double y) const
{
    if (!WidgetMetaRegistry::instance().has(type)) {
        return {};
    }

    const WidgetMeta meta = WidgetMetaRegistry::instance().meta(type);

    WidgetInstanceModel widget;
    widget.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    widget.type = meta.type;
    widget.x = x;
    widget.y = y;
    widget.width = meta.defaultSize.width();
    widget.height = meta.defaultSize.height();
    widget.properties = meta.defaultProperties;
    widget.bindings = {};
    widget.actions = {};
    return widget.toVariantMap();
}
