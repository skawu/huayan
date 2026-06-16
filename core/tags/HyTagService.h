#pragma once

#include "HyTagValue.h"
#include "../messaging/bus/HyBusMessage.h"

#include <QObject>
#include <QHash>
#include <QString>
#include <QVariant>

namespace Huayan::Tags {

class HyTagService : public QObject {
    Q_OBJECT

public:
    explicit HyTagService(QObject* parent = nullptr);

    bool hasTag(const QString& tagId) const;
    QVariant value(const QString& tagId) const;
    HyTagValue tagValue(const QString& tagId) const;

public slots:
    void consumeBusMessage(const Huayan::Messaging::HyBusMessage& message);

signals:
    void tagValueChanged(const QString& tagId, const QVariant& value);

private:
    QHash<QString, HyTagValue> m_values;
};

} // namespace Huayan::Tags
