#include "schema_wiring.h"

#include <huayan/foundation/schema/SchemaRegistry.h>

#include <iostream>
#include <vector>

namespace huayan::service::engineeringasset {

std::vector<std::pair<std::string, std::string>> schemaWiringCases()
{
    std::vector<std::pair<std::string, std::string>> v;
    v.emplace_back("assets/component.schema.json",
        R"({"id":"c1","type":"gauge","name":"Gauge","version":"1.0.0","category":"display","runtimeEntryUri":"qrc:/Gauge.qml"})");
    v.emplace_back("assets/kit.schema.json",
        R"({"id":"k1","name":"Kit","version":"1.0.0","components":[{"id":"c1","version":"1.0.0"}]})");
    v.emplace_back("assets/template.schema.json",
        R"({"id":"tmpl1","name":"Tmpl","version":"1.0.0","kind":"project","requiredKits":[],"pages":[{"id":"p1","title":"t","templateType":"blank"}]})");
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

}  // namespace huayan::service::engineeringasset
