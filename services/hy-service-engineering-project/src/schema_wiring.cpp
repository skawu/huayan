#include "schema_wiring.h"

#include <huayan/foundation/schema/SchemaRegistry.h>

#include <iostream>
#include <vector>

namespace huayan::service::engineeringproject {

std::vector<std::pair<std::string, std::string>> schemaWiringCases()
{
    std::vector<std::pair<std::string, std::string>> v;
    v.emplace_back("project.schema.json",
        R"({"schemaVersion":"1.0.0","projectId":"p1","name":"demo","entryPageId":"pg1","designResolution":{"width":1920,"height":1080},"pages":[],"theme":{}})");
    // 真实落盘格式（draft-04，无 $defs/$ref，走完整 rapidjson 校验路径）
    v.emplace_back("project-document.schema.json",
        R"({"metadata":{"id":"p1","name":"demo","version":"1.0.0","status":0},"model":{"objects":[],"pages":[{"id":"pg1","title":"t","layoutPath":"l.json","componentIds":[]}],"actions":[]},"assetReferences":[],"deploymentProfileRef":{"profileId":"","profileVersion":""},"revisions":[],"revisionNumber":0})");
    v.emplace_back("project/project.schema.json",
        R"({"id":"p1","name":"demo","version":"1.0.0"})");
    v.emplace_back("page.schema.json",
        R"({"id":"pg1","title":"t","width":1920,"height":1080,"background":{},"items":[{"id":"i1","type":"Text","x":0,"y":0,"width":10,"height":10,"properties":{},"bindings":{},"actions":{}}]})");
    v.emplace_back("tag/tag.schema.json",
        R"({"id":"t1","name":"temp","dataType":"double","quality":"good","timestamp":"2026-01-01T00:00:00Z"})");
    v.emplace_back("tag-service-config.schema.json",
        R"({"tags":[{"name":"t1"}]})");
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

}  // namespace huayan::service::engineeringproject
