// 校验本服务归属的 schema 均可被 rapidjson 加载并端到端校验通过。
// 通过编译期传入 SCHEMA_DIR（仓库 schemas/ 绝对路径）并设置 HUAYAN_SCHEMA_DIR 环境变量。
#include "schema_wiring.h"

#include <huayan/foundation/schema/SchemaRegistry.h>

#include <cstdlib>
#include <iostream>
#include <string>

int main()
{
#ifdef SCHEMA_DIR
    const std::string env = std::string("HUAYAN_SCHEMA_DIR=") + SCHEMA_DIR;
#ifdef _WIN32
    _putenv(env.c_str());
#else
    putenv(const_cast<char*>(env.c_str()));
#endif
#endif

    using namespace huayan::foundation::schema;
    const auto cases = huayan::service::engineeringproject::schemaWiringCases();
    int failed = 0;
    for (const auto& [schema, doc] : cases) {
        std::string detail;
        const auto st = validateDocument(schema, doc, detail);
        if (st != SchemaCheckStatus::Valid) {
            std::cerr << "FAIL " << schema << " -> "
                      << schemaCheckStatusName(st) << " " << detail << '\n';
            ++failed;
        }
    }
    if (failed != 0) {
        std::cerr << failed << " 个 schema 接线自检失败\n";
        return 1;
    }
    std::cout << "OK: " << cases.size() << " 个 schema 接线自检通过\n";
    return 0;
}
