#ifndef HUAYAN_CORE_WIDGETS_WIDGETFACTORY_H
#define HUAYAN_CORE_WIDGETS_WIDGETFACTORY_H

#include "huayanshared_export.h"

#include <QObject>
#include <QVariantList>
#include <QVariantMap>

class HUAYANSHARED_EXPORT WidgetFactory : public QObject
{
    Q_OBJECT

public:
    explicit WidgetFactory(QObject *parent = nullptr);

    Q_INVOKABLE QVariantList availableWidgets() const;
    Q_INVOKABLE QVariantMap widgetMeta(const QString &type) const;
    Q_INVOKABLE QVariantMap componentMetadata(const QString &type) const;
    Q_INVOKABLE QVariantMap createWidget(const QString &type, double x = 0.0, double y = 0.0) const;
};

#endif // HUAYAN_CORE_WIDGETS_WIDGETFACTORY_H
