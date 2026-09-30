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
    v.emplace_back("runtime/runtime-package-manifest.schema.json",
        R"({"contract":"huayan.runtime-package-manifest/1","package":{"id":"pkg-A","version":"0.0.0-poc.1"},"source":{"projectId":"project-pump","projectRevision":1,"releaseBaselineId":"baseline-A"},"runtime":{"product":"Huayan Runtime","contract":"huayan.runtime/1"},"snapshot":{"snapshotId":"snapshot-A","path":"runtime-snapshot.json","size":1,"sha256":"0000000000000000000000000000000000000000000000000000000000000000"},"integrity":{"algorithm":"SHA-256","contract":"huayan.runtime-package-integrity/1","packageDigest":"0000000000000000000000000000000000000000000000000000000000000000"},"dependencies":[],"resources":[],"adapters":[],"environmentRequirements":[{"requirementKey":"pump-source","kind":"mqtt","contract":"huayan.mqtt/1"}]})");
    v.emplace_back("runtime/runtime-snapshot.schema.json",
        R"({"contract":"huayan.runtime-snapshot/1","snapshotId":"snapshot-A","source":{"projectId":"project-pump","projectRevision":1,"releaseBaselineId":"baseline-A"},"runtimeMarker":"A","objects":[],"bindings":[],"dataConnections":[],"environmentRequirements":[{"requirementKey":"pump-source","kind":"mqtt","contract":"huayan.mqtt/1"}]})");
    v.emplace_back("runtime/environment-binding-set.schema.json",
        R"({"contract":"huayan.environment-binding-set/1","bindingSetId":"local-trial","revision":1,"runtimeProfileId":"local-runtime","bindings":[{"requirementKey":"pump-source","kind":"mqtt","enabled":true,"nonSecretValues":{"endpoint":"tcp://localhost:1883"}}],"updatedAt":"2026-09-30T08:30:00+08:00"})");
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
