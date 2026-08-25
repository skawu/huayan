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
    // 真实落盘格式（canonical 1.0.0，7 envelopes，draft-04 无 $defs/$ref，走完整 rapidjson 校验）
    // content 一级 exactly 12 opaque-object slots（R5：data/behavior/monitoring 不拆子一级）。
    v.emplace_back("project-document.schema.json",
        R"({"schemaVersion":"1.0.0","metadata":{"id":"3f2504e0-4f89-41d3-9a0c-0305e82c3301","name":"demo"},"revision":{"revisionId":"4f2504e0-4f89-41d3-9a0c-0305e82c3302","sequence":0,"parentRevision":null,"committedAt":"2026-08-24T00:00:00Z","committedBy":"tester","changeSummary":"initial"},"content":{"objects":{"items":[]},"presentation":{"items":[]},"data":{"items":[]},"behavior":{"items":[]},"monitoring":{"items":[]}}})");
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
