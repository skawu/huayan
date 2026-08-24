// T6-4 真实数据校验打通：用 ProjectRepository 公开 API 真实落盘一个工程，
// 读取磁盘 project.json，再经 SchemaRegistry 校验应得到 Valid（完整 rapidjson 校验路径）。
#include <huayan/foundation/schema/SchemaRegistry.h>
#include <huayan/infrastructure/engineering/ProjectRepository.h>
#include <huayan/domain/engineering/ProjectDocument.h>

#include <cstdlib>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#ifdef _WIN32
#include <process.h>
#define HUAYAN_GETPID _getpid
#else
#include <unistd.h>
#define HUAYAN_GETPID getpid
#endif

int main()
{
    try {
#ifdef SCHEMA_DIR
    const std::string env = std::string("HUAYAN_SCHEMA_DIR=") + SCHEMA_DIR;
#ifdef _WIN32
    _putenv(env.c_str());
#else
    putenv(const_cast<char*>(env.c_str()));
#endif
#endif

    using namespace huayan::domain::engineering;

    const auto stamp = std::to_string(
        std::chrono::duration_cast<std::chrono::nanoseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count());
    const auto tmpRoot = std::filesystem::temp_directory_path()
        / ("huayan_proj_schema_test_" + stamp + "_" + std::to_string(HUAYAN_GETPID()));
    std::filesystem::create_directories(tmpRoot);

    huayan::infrastructure::engineering::ProjectRepository repo(tmpRoot);

    ProjectDocument doc;
    doc.metadata.id.value = "3f2504e0-4f89-41d3-9a0c-0305e82c3301";  // 合法 lowercase RFC 9562 UUIDv4
    doc.metadata.name = "Real Demo";
    doc.metadata.createdBy = "tester";
    doc.schemaVersion = "1.0.0";
    doc.revision.revisionId.value = "4f2504e0-4f89-41d3-9a0c-0305e82c3302";
    doc.revision.sequence = 0;
    doc.revision.committedAt = "2026-08-24T00:00:00Z";
    doc.revision.committedBy = "tester";
    doc.revision.changeSummary = "initial";

    ModelPage page;
    page.id = "pg1";
    page.title = "Main";
    page.layoutPath = "layouts/main.json";
    page.componentIds.push_back("c1");
    doc.model.pages.push_back(page);

    ModelObject obj;
    obj.id = "o1";
    obj.name = "Screen";
    obj.type = "screen";
    doc.model.objects.push_back(obj);

    repo.createProject(doc);

    const auto projJson = tmpRoot / doc.metadata.id.value / "project.json";
    std::ifstream in(projJson, std::ios::binary);
    const std::string json((std::istreambuf_iterator<char>(in)),
                            std::istreambuf_iterator<char>());

    using namespace huayan::foundation::schema;
    std::string detail;
    const auto st = validateDocument("project-document.schema.json", json, detail);
    try { std::filesystem::remove_all(tmpRoot); } catch (...) {}
    if (st != SchemaCheckStatus::Valid) {
        std::cerr << "FAIL project-document.schema.json -> "
                  << schemaCheckStatusName(st) << " " << detail << '\n';
        std::cerr << "serialized: " << json << '\n';
        return 1;
    }
    std::cout << "OK: 真实 project.json 通过 schema 校验\n";
    return 0;
    } catch (const std::exception& e) {
        std::cerr << "EXCEPTION: " << e.what() << '\n';
        return 2;
    } catch (...) {
        std::cerr << "UNKNOWN EXCEPTION\n";
        return 2;
    }
}
