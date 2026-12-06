// S0 Trial Bundle admission — actual four-tag MQTT binding coverage.
#include "project/S0PackageAdmission.h"

#include <functional>
#include <iostream>
#include <stdexcept>
#include <string>

#include <rapidjson/document.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

using ::huayan::domain::engineering::RuntimePackage;
using ::huayan::runtime::s0::s0AssessPackageAdmission;

namespace {
constexpr const char* kValid = R"JSON({
  "schema": "s0-runtime-package/1.0",
  "metrics": [
    {"name":"pump.running","dataType":"bool"},
    {"name":"pump.fault","dataType":"bool"},
    {"name":"pump.pressure","dataType":"double"},
    {"name":"pump.flow","dataType":"double"}
  ],
  "alarms":[{"id":"pump-fault"}],
  "mqttBindings":[
    {"tagName":"pump.running","topic":"huayan/v1/tags/pump.running","qos":1,"direction":"subscribe"},
    {"tagName":"pump.fault","topic":"huayan/v1/tags/pump.fault","qos":1,"direction":"subscribe"},
    {"tagName":"pump.pressure","topic":"huayan/v1/tags/pump.pressure","qos":1,"direction":"subscribe"},
    {"tagName":"pump.flow","topic":"huayan/v1/tags/pump.flow","qos":1,"direction":"subscribe"}
  ]
})JSON";

int checks = 0, failures = 0;
void check(bool ok, const char* message) {
    ++checks;
    if (!ok) ++failures;
    std::cout << (ok ? "[PASS] " : "[FAIL] ") << message << '\n';
}
bool accepted(const std::string& manifest) {
    RuntimePackage pkg;
    pkg.manifestJson = manifest;
    return s0AssessPackageAdmission(pkg).admissible;
}
std::string mutate(const std::function<void(rapidjson::Document&)>& transform) {
    rapidjson::Document doc;
    doc.Parse(kValid);
    if (doc.HasParseError() || !doc.IsObject()) {
        throw std::runtime_error("invalid test fixture");
    }
    transform(doc);
    rapidjson::StringBuffer buffer;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
    doc.Accept(writer);
    return std::string(buffer.GetString(), buffer.GetSize());
}
} // namespace

int main() {
    check(accepted(kValid), "valid four-tag S0 binding admits");

    check(!accepted(mutate([](auto& d) {
        d["mqttBindings"].SetArray();
    })), "empty MQTT bindings must not admit");

    check(!accepted(mutate([](auto& d) {
        d["mqttBindings"].GetArray().PopBack();
    })), "missing one of four monitored tags must not admit");

    check(!accepted(mutate([](auto& d) {
        d["mqttBindings"][0].RemoveMember("tagName");
    })), "missing tagName must not admit");

    check(!accepted(mutate([](auto& d) {
        d["mqttBindings"][0]["tagName"].SetString(rapidjson::StringRef(""));
    })), "empty tagName must not admit");

    check(!accepted(mutate([](auto& d) {
        d["mqttBindings"][1]["tagName"].SetString(rapidjson::StringRef("pump.running"));
    })), "duplicate MQTT tagName must not admit");

    check(!accepted(mutate([](auto& d) {
        d["mqttBindings"][2]["topic"].SetString(rapidjson::StringRef("huayan/v1/tags/other"));
    })), "wrong MQTT topic must not admit");

    check(!accepted(mutate([](auto& d) {
        d["mqttBindings"][2].RemoveMember("topic");
    })), "missing MQTT topic must not admit");

    check(!accepted(mutate([](auto& d) {
        d["mqttBindings"][3]["qos"].SetInt(0);
    })), "invalid QoS must not admit");

    check(!accepted(mutate([](auto& d) {
        d["mqttBindings"][3]["direction"].SetString(rapidjson::StringRef("publish"));
    })), "publish-only binding must not admit");

    check(!accepted(mutate([](auto& d) {
        d["mqttBindings"][2].SetNull();
    })), "malformed binding entry must not admit");

    check(!accepted(mutate([](auto& d) {
        d.RemoveMember("mqttBindings");
    })), "missing bindings field must not admit");

    check(!accepted(mutate([](auto& d) {
        d["schema"].SetString(rapidjson::StringRef("huayan.runtime-package-manifest/1"));
    })), "formal manifest and S0 trial contract are not interchangeable");

    std::cout << "S0_BINDING_ADMISSION: " << checks - failures << "/"
              << checks << " checks passed\n";
    return failures ? 1 : 0;
}
