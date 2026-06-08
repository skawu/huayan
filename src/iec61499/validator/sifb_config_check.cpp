#include "sifb_config_check.h"

#include "../DeviceModel.h"
#include "../FunctionBlock.h"
#include "../SIFBRegistry.h"

ValidationResult SIFBConfigCheck::validate(const FBNetwork &network)
{
    ValidationResult result;

    // 确保预定义类型已注册，以便验证
    SIFBRegistry::registerPredefinedTypes();

    for (const auto *fb : network.functionBlocks) {
        if (!fb || fb->fbType() != FBType::SERVICE_INTERFACE) continue;

        const auto *sifb = qobject_cast<const ServiceInterfaceFunctionBlock *>(fb);
        if (!sifb) continue;

        const QString &adapterType = sifb->adapterType();
        if (adapterType.isEmpty()) {
            result.addWarning(
                QStringLiteral("SIFB has no adapterType configured"),
                fb->name(),
                QStringLiteral("FB '%1' is SERVICE_INTERFACE but adapterType is empty")
                    .arg(fb->name()));
            continue;
        }

        // 直接检查预定义类型名和注册表
        static const QStringList predefinedTypes = {
            QStringLiteral("MQTTInputSIFB"),
            QStringLiteral("MQTTOutputSIFB"),
            QStringLiteral("InternalAdapterSIFB"),
            QStringLiteral("mqtt_input"),
            QStringLiteral("mqtt_output"),
            QStringLiteral("internal_adapter")
        };

        bool found = SIFBRegistry::instance().contains(adapterType)
                     || predefinedTypes.contains(adapterType);

        if (!found) {
            result.addWarning(
                QStringLiteral("SIFB adapterType is not registered"),
                fb->name(),
                QStringLiteral("FB '%1' adapterType '%2' not found in SIFBRegistry")
                    .arg(fb->name(), adapterType));
        }
    }

    return result;
}
