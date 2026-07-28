#include "schema_wiring.h"

#include <huayan/foundation/schema/SchemaRegistry.h>

#include <iostream>
#include <vector>

namespace huayan::service::runtimeengine {

std::vector<std::pair<std::string, std::string>> schemaWiringCases()
{
    std::vector<std::pair<std::string, std::string>> v;
    v.emplace_back("runtime/runtime-session.schema.json",
        R"({"projectId":"p1","state":"created","tagCount":0})");
    v.emplace_back("alarm/alarm.schema.json",
        R"({"id":"a1","ruleId":"r1","tagId":"t1","severity":"info","state":"active"})");
    return v;
}

void runSchemaWiringSelfCheck()
{
    using namespace huayan::foundation::schema;
    for (const auto& [schema, doc] : schemaWiringCases()) {
        std::string detail;
        const auto st = validateDocument(schema, doc, detail);
        std::cout << "[schema-wiring] " << schema << " -> "
                  << schemaCheckStatusName(st)
                  << (st == SchemaCheckStatus::Invalid ? " (" + detail + ")" : "")
                  << '\n';
    }
}

}  // namespace huayan::service::runtimeengine
