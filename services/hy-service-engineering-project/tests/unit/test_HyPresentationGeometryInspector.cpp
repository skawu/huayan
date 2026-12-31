#include <huayan/infrastructure/engineering/HyPresentationGeometryInspector.h>
#include <huayan/infrastructure/engineering/ProjectRepository.h>

#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

#include <algorithm>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string_view>

namespace {

using huayan::domain::engineering::ProjectDocument;
using huayan::infrastructure::engineering::PresentationGeometryReport;
using huayan::infrastructure::engineering::PresentationRuleFinding;
using huayan::infrastructure::engineering::PresentationRuleState;
using huayan::infrastructure::engineering::ProjectRepository;
using huayan::infrastructure::engineering::inspectPresentationGeometry;
using State = PresentationRuleState;
int passed = 0, failed = 0;

void check(bool value, std::string_view message)
{
    std::cout << (value ? "[PASS] " : "[FAIL] ") << message << '\n';
    value ? ++passed : ++failed;
}

std::string read(const std::string& path)
{
    std::ifstream input(path, std::ios::binary);
    if (!input) throw std::runtime_error("cannot read sample");
    return {std::istreambuf_iterator<char>(input), {}};
}

std::string json(const rapidjson::Value& value)
{
    rapidjson::StringBuffer out;
    rapidjson::Writer<rapidjson::StringBuffer> writer(out);
    value.Accept(writer);
    return {out.GetString(), out.GetSize()};
}

std::size_t results(const PresentationGeometryReport& report, std::string_view rule, State state,
                    std::string_view page = {}, std::string_view item = {}, std::string_view reason = {})
{
    return std::count_if(report.findings.begin(), report.findings.end(), [&](const auto& finding) {
        return finding.ruleId == rule && finding.state == state && finding.pageId == page
            && finding.itemId == item && (reason.empty() || finding.reasonCode == reason);
    });
}

std::size_t violations(const PresentationGeometryReport& report)
{
    return std::count_if(report.findings.begin(), report.findings.end(), [](const auto& finding) {
        return finding.state == State::Violation;
    });
}

ProjectDocument reopened(const ProjectDocument& doc)
{
    return ProjectRepository::deserializeProject(ProjectRepository::serializeProject(doc));
}

void advanceRevision(ProjectDocument& doc)
{
    doc.revision.parentRevision = doc.revision.revisionId;
    doc.revision.revisionId = huayan::domain::engineering::generateCanonicalId();
    ++doc.revision.sequence;
    doc.revision.committedAt = "2026-12-31T00:00:00Z";
    doc.revision.committedBy = "controlled-test";
    doc.revision.changeSummary = "geometry correction qualification";
}

void sampleQualification()
{
    const std::string conveyorPath = std::string(EXAMPLE_PROJECT_DIR) + "/conveyor-monitoring-canonical.hy";
    const std::string tankPath = std::string(EXAMPLE_PROJECT_DIR) + "/tank-level-monitoring-canonical.hy";
    const auto conveyorBytes = read(conveyorPath);
    const auto tankBytes = read(tankPath);
    auto doc = ProjectRepository::deserializeProject(conveyorBytes);
    const auto tank = ProjectRepository::deserializeProject(tankBytes);
    check(violations(inspectPresentationGeometry(doc)) == 0, "actual conveyor sample geometry checked without false issues");
    check(violations(inspectPresentationGeometry(tank)) == 0, "actual tank sample geometry checked without false issues");

    // Isolated in-memory qualification uses both actual non-pump pages, not
    // modified project files or a second engineering serializer.
    rapidjson::Document combined;
    combined.Parse(doc.content.presentation.c_str());
    rapidjson::Document second;
    second.Parse(tank.content.presentation.c_str());
    if (combined.HasParseError() || second.HasParseError()) throw std::runtime_error("sample parse failed");
    rapidjson::Value copiedPage;
    copiedPage.CopyFrom(second["pages"][0], combined.GetAllocator());
    combined["pages"].PushBack(copiedPage, combined.GetAllocator());
    auto& first = combined["pages"][0]["items"][0];
    auto& other = combined["pages"][1]["items"][0];
    first["x"].SetDouble(-0.25);
    other["x"].SetDouble(1488.25); // width 432, page 1920: quarter-pixel overrun.
    doc.content.presentation = json(combined);
    advanceRevision(doc);
    doc = reopened(doc);

    const std::string beforeInspection = ProjectRepository::serializeProject(doc);
    const auto bad = inspectPresentationGeometry(doc);
    check(bad.sourceIdentityVerified && bad.projectId == doc.metadata.id.value
              && bad.revisionId == doc.revision.revisionId.value
              && bad.revisionSequence == doc.revision.sequence,
          "real canonical reader supplies project and revision identities");
    check(violations(bad) == 2, "two actual non-pump pages have exactly two deliberate violations");
    check(results(bad, "presentation.item.bounds", State::Violation, "page-conveyor", "conveyor-1",
                  "OUTSIDE_HORIZONTAL") == 1, "negative subpixel correctly identifies conveyor item");
    check(results(bad, "presentation.item.bounds", State::Violation, "page-tank-level", "metric-level",
                  "OUTSIDE_HORIZONTAL") == 1, "positive subpixel overrun correctly identifies tank page item");
    check(results(bad, "presentation.item.bounds", State::Passed, "page-conveyor", "conveyor-2") == 1,
          "unaffected conveyor item independently checked");
    check(results(bad, "presentation.item.bounds", State::Passed, "page-tank-level", "metric-temperature") == 1,
          "unaffected tank item independently checked");
    check(std::all_of(bad.findings.begin(), bad.findings.end(), [](const PresentationRuleFinding& finding) {
              return !finding.ruleId.empty() && finding.ruleVersion == "1.0.0"
                  && !finding.reasonCode.empty() && !finding.reason.empty()
                  && (finding.state != State::Violation || !finding.suggestion.empty());
          }), "stable rule/version, readable reason and corrective suggestion for every violation");
    check(ProjectRepository::serializeProject(doc) == beforeInspection,
          "inspection does not modify any document field");

    rapidjson::Document corrected;
    corrected.Parse(doc.content.presentation.c_str());
    corrected["pages"][0]["items"][0]["x"].SetDouble(160.0);
    doc.content.presentation = json(corrected);
    const auto priorRevision = bad.revisionId;
    const auto priorSequence = bad.revisionSequence;
    advanceRevision(doc);
    doc = reopened(doc);
    const auto again = inspectPresentationGeometry(doc);
    check(again.projectId == bad.projectId && again.revisionId != priorRevision
              && doc.revision.parentRevision.value == priorRevision
              && again.revisionSequence == priorSequence + 1, "recheck is traceable to a new canonical revision");
    check(violations(again) == 1, "recheck removes exactly one corrected issue and retains the other");
    check(results(again, "presentation.item.bounds", State::Passed, "page-conveyor", "conveyor-1") == 1,
          "corrected stable object is explicitly passed");
    check(results(again, "presentation.item.bounds", State::Violation, "page-tank-level", "metric-level",
                  "OUTSIDE_HORIZONTAL") == 1, "other original rule/object remains unchanged");
    check(results(bad, "presentation.item.bounds", State::Violation, "page-conveyor", "conveyor-1") == 1,
          "previous report remains immutable after correction");
    check(read(conveyorPath) == conveyorBytes && read(tankPath) == tankBytes,
          "both actual example files remained byte-identical");
}

ProjectDocument fixture(std::string presentation)
{
    auto doc = ProjectRepository::deserializeProject(
        read(std::string(EXAMPLE_PROJECT_DIR) + "/conveyor-monitoring-canonical.hy"));
    doc.content.presentation = std::move(presentation);
    return doc;
}

void shapeAndCoverage()
{
    auto doc = fixture(R"({"pages":[{"id":"p-actual","width":100,"height":100,"items":[
      {"id":"zero","x":0,"y":0,"width":0,"height":9},
      {"id":"negative","x":1,"y":1,"width":9,"height":-1},
      {"id":"not-number","x":"1","y":1,"width":9,"height":9},
      {"id":"missing","x":1,"y":1,"width":9},
      {"id":"duplicate-geometry","x":1,"x":2,"y":1,"width":9,"height":9},
      {"id":"negative-y","x":0,"y":-0.125,"width":1,"height":1},
      {"id":"positive-y","x":0,"y":99.25,"width":1,"height":1},
      {"id":"both-axes","x":-0.25,"y":99.25,"width":1,"height":1},
      {"id":"touching","x":90.125,"y":90.125,"width":9.875,"height":9.875},
      {"id":"overlap-back","x":10,"y":10,"width":30,"height":30},
      {"id":"overlap-front","x":20,"y":20,"width":30,"height":30},
      {"id":"large","x":1e308,"y":0,"width":1e308,"height":1},
      {"id":"tiny-over","x":100,"y":0,"width":1e-20,"height":1},
      {"id":"inexact-integer","x":9007199254740993,"y":0,"width":1,"height":1}
    ]},{"id":"invalid-page","width":0,"height":100,"items":[{"id":"good","x":0,"y":0,"width":1,"height":1}]}]})");
    const auto report = inspectPresentationGeometry(doc);
    for (const auto* item : {"zero", "negative", "not-number", "missing", "duplicate-geometry", "inexact-integer", "large"}) {
        check(results(report, "presentation.item.geometry", State::Violation, "p-actual", item) == 1, item);
        check(results(report, "presentation.item.bounds", State::NotChecked, "p-actual", item) == 1,
              std::string(item) + " bounds explicitly not checked");
    }
    check(results(report, "presentation.item.bounds", State::Violation, "p-actual", "negative-y",
                  "OUTSIDE_VERTICAL") == 1, "negative subpixel vertical coordinate");
    check(results(report, "presentation.item.bounds", State::Violation, "p-actual", "positive-y",
                  "OUTSIDE_VERTICAL") == 1, "fractional bottom overrun");
    check(results(report, "presentation.item.bounds", State::Violation, "p-actual", "both-axes",
                  "OUTSIDE_BOTH_AXES") == 1, "both axes explained, no duplicate issue");
    check(results(report, "presentation.item.bounds", State::Passed, "p-actual", "touching") == 1,
          "exact fractional boundary is not a false positive");
    check(results(report, "presentation.item.bounds", State::Violation, "p-actual", "tiny-over") == 1,
          "tiny positive width at the border cannot round back to pass");
    check(results(report, "presentation.page.geometry", State::Violation, "invalid-page") == 1,
          "invalid page dimensions explicitly diagnosed");
    check(results(report, "presentation.item.bounds", State::NotChecked, "invalid-page", "good") == 1,
          "invalid page cannot make valid item bounds falsely pass");
    check(results(report, "presentation.item.bounds", State::Passed, "p-actual", "overlap-back") == 1
              && results(report, "presentation.item.bounds", State::Passed, "p-actual", "overlap-front") == 1,
          "normal layer overlap does not cause false geometry issue");
    check(results(report, "presentation.visual.occlusion", State::NotChecked) == 1
              && results(report, "presentation.interaction.reachability", State::NotChecked) == 1
              && results(report, "presentation.status.semantic", State::NotChecked) == 1,
          "occlusion, interaction and status remain explicitly unsupported, never PASS");
}

void exactNumericDomain()
{
    auto doc = fixture(R"({"pages":[
      {"id":"oversized-token","width":18446744073709551616,"height":10,"items":[
        {"id":"larger-token","x":0,"y":0,"width":18446744073709551617,"height":1}]},
      {"id":"large-exponent","width":1e100,"height":10,"items":[
        {"id":"negative-exponent","x":-1e100,"y":0,"width":1,"height":1}]},
      {"id":"limit","width":9007199254740991,"height":10,"items":[
        {"id":"touch","x":9007199254740990,"y":0,"width":1,"height":1},
        {"id":"subpixel-exceed","x":9007199254740990,"y":0,"width":1.25,"height":1},
        {"id":"double-encoded-too-large","x":0,"y":0,"width":9007199254740992.0,"height":1},
        {"id":"negative-too-large","x":-9007199254740992.0,"y":0,"width":1,"height":1}]}
    ]})");
    const auto report = inspectPresentationGeometry(doc);
    check(results(report, "presentation.page.geometry", State::Violation, "oversized-token") == 1,
          "integer token beyond uint64 cannot round to apparently valid page geometry");
    check(results(report, "presentation.item.geometry", State::Violation, "oversized-token", "larger-token") == 1
              && results(report, "presentation.item.bounds", State::NotChecked, "oversized-token", "larger-token") == 1,
          "adjacent oversized integer tokens no longer round to a false boundary PASS");
    check(results(report, "presentation.page.geometry", State::Violation, "large-exponent") == 1
              && results(report, "presentation.item.geometry", State::Violation, "large-exponent", "negative-exponent") == 1
              && results(report, "presentation.item.bounds", State::NotChecked, "large-exponent", "negative-exponent") == 1,
          "finite exponent tokens outside the domain explicitly rejected");
    check(results(report, "presentation.item.bounds", State::Passed, "limit", "touch") == 1,
          "maximum consecutive integer domain boundary remains valid");
    check(results(report, "presentation.item.bounds", State::Violation, "limit", "subpixel-exceed",
                  "OUTSIDE_HORIZONTAL") == 1, "fractional overrun remains detected at maximum supported domain");
    for (const auto* id : {"double-encoded-too-large", "negative-too-large"}) {
        check(results(report, "presentation.item.geometry", State::Violation, "limit", id) == 1
                  && results(report, "presentation.item.bounds", State::NotChecked, "limit", id) == 1,
              std::string(id) + " explicitly outside supported binary64-safe magnitude");
    }
}

void invalidIdentity()
{
    auto doc = fixture(R"({"pages":[
      {"id":"duplicate","width":100,"height":100,"items":[]},
      {"id":"duplicate","width":100,"height":100,"items":[]},
      {"id":"aliased","id":"victim","width":100,"height":100,"items":[]},
      {"id":"victim","width":100,"height":100,"items":[]},
      {"width":100,"height":100,"items":[]},
      {"id":"real-page","width":100,"height":100,"items":[
        {"id":"A","x":-1,"y":1,"width":1,"height":1},
        {"id":"A","x":0,"y":0,"width":1,"height":1},
        {"id":"X","id":"Y","x":0,"y":0,"width":1,"height":1},
        {"id":"Y","x":-1,"y":0,"width":1,"height":1},
        {"id":" ","x":-1,"y":0,"width":1,"height":1},
        {"id":"unique","x":-1,"y":1,"width":1,"height":1}]},
      {"id":"another-page","width":100,"height":100,"items":[
        {"id":"unique","x":0,"y":0,"width":1,"height":1}]}
    ]})");
    const auto report = inspectPresentationGeometry(doc);
    check(results(report, "presentation.geometry.scope", State::NotChecked, {}, {},
                  "PAGE_ID_UNRESOLVED") == 5, "duplicate/aliased/missing page identities never fabricated");
    check(results(report, "presentation.geometry.scope", State::NotChecked, "real-page", {},
                  "ITEM_ID_UNRESOLVED") == 5, "duplicate/aliased/blank items cannot be falsely located");
    check(violations(report) == 1
              && results(report, "presentation.item.bounds", State::Violation, "real-page", "unique") == 1
              && results(report, "presentation.item.bounds", State::Passed, "another-page", "unique") == 1,
          "same item ID on separate pages uses page-scoped stable location");
    for (const std::string_view badJson : {"", "{bad", "[]", "{\"pages\":[]}", "{\"pages\":[],\"pages\":[]}",
         "{\"pages\":[{\"id\":\"a\",\"width\":1e999,\"height\":100,\"items\":[]}]}"}) {
        doc.content.presentation = badJson;
        const auto bad = inspectPresentationGeometry(doc);
        check(results(bad, "presentation.geometry.scope", State::NotChecked) == 1 && violations(bad) == 0,
              "malformed/empty/duplicate/nonfinite source never reports checked geometry");
    }
    doc.revision.revisionId.value = "unverified";
    const auto unverified = inspectPresentationGeometry(doc);
    check(!unverified.sourceIdentityVerified && unverified.revisionId.empty()
              && results(unverified, "presentation.geometry.scope", State::NotChecked, {}, {},
                         "SOURCE_IDENTITY_UNVERIFIED") == 1,
          "unverified revision cannot masquerade as traceable result");
}

} // namespace

int main()
{
    try {
        sampleQualification();
        shapeAndCoverage();
        exactNumericDomain();
        invalidIdentity();
    } catch (const std::exception& error) {
        std::cerr << "[FAIL] " << error.what() << '\n';
        ++failed;
    }
    std::cout << passed << " passed, " << failed << " failed\n";
    return failed ? 1 : 0;
}
