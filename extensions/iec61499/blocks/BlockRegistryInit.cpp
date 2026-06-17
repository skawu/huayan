#include "FBTypeRegistry.h"
#include "FunctionBlock.h"
#include "blocks/AIBlock.h"
#include "blocks/AOBlock.h"
#include "blocks/DIBlock.h"
#include "blocks/DOBlock.h"
#include "blocks/PIDBlock.h"

namespace {

// Static initialization — runs before main()
// Ensures blocks are registered before Serializer uses the registry
bool registered = []() {
    auto &reg = FBTypeRegistry::instance();
    reg.registerType(QStringLiteral("AIBlock"),  []() -> FunctionBlock* { return new AIBlock(); });
    reg.registerType(QStringLiteral("AOBlock"),  []() -> FunctionBlock* { return new AOBlock(); });
    reg.registerType(QStringLiteral("DIBlock"),  []() -> FunctionBlock* { return new DIBlock(); });
    reg.registerType(QStringLiteral("DOBlock"),  []() -> FunctionBlock* { return new DOBlock(); });
    reg.registerType(QStringLiteral("PIDBlock"), []() -> FunctionBlock* { return new PIDBlock(); });
    return true;
}();

} // anonymous namespace

void forceLinkBlockRegistryInit() {}
