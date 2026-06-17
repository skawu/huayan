#include "name_uniqueness_check.h"

#include "../DeviceModel.h"
#include "../FunctionBlock.h"

#include <QSet>

ValidationResult NameUniquenessCheck::validate(const FBNetwork &network)
{
    ValidationResult result;

    QSet<QString> seen;
    QSet<QString> duplicates;

    for (const auto *fb : network.functionBlocks) {
        if (!fb) continue;
        const QString &name = fb->name();
        if (seen.contains(name)) {
            duplicates.insert(name);
        } else {
            seen.insert(name);
        }
    }

    for (const auto &name : duplicates) {
        result.addError(
            QStringLiteral("Duplicate FB name in network"),
            name,
            QStringLiteral("FB name '%1' appears multiple times").arg(name));
    }

    return result;
}
