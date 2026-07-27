#include "VersionService.h"
#include "JsonUtils.h"

#include <libpq-fe.h>
#include <cstring>
#include <iostream>

namespace huayan {

VersionService::VersionService(Database& db) : db_(db) {}

std::string VersionService::versionFromRow(PGresult* res, int row) {
    json::Object obj;
    obj.addNum("id", std::atoi(PQgetvalue(res, row, 0)));
    obj.addNum("project_id", std::atoi(PQgetvalue(res, row, 1)));
    obj.addNum("version", std::atoi(PQgetvalue(res, row, 2)));
    obj.addStr("name", PQgetvalue(res, row, 3));
    obj.addStr("description", PQgetvalue(res, row, 4));

    // Snapshot is already JSON — add it as raw
    obj.addRaw("snapshot", PQgetvalue(res, row, 5));

    obj.addStr("created_at", PQgetvalue(res, row, 6));
    return obj.str();
}

std::string VersionService::listVersions(int projectId) {
    auto conn = db_.acquire();

    std::string idStr = std::to_string(projectId);
    const char* paramValues[1] = {idStr.c_str()};

    PGresult* res = PQexecParams(conn.get(),
        "SELECT id, project_id, version, name, description, snapshot, created_at "
        "FROM versions WHERE project_id = $1 ORDER BY version DESC",
        1, nullptr, paramValues, nullptr, nullptr, 0);

    if (PQresultStatus(res) != PGRES_TUPLES_OK) {
        std::string err = PQerrorMessage(conn.get());
        PQclear(res);
        throw std::runtime_error("Failed to list versions: " + err);
    }

    json::Array arr;
    int ntuples = PQntuples(res);
    for (int i = 0; i < ntuples; ++i) {
        arr.add(versionFromRow(res, i));
    }

    PQclear(res);
    return arr.str();
}

std::string VersionService::getVersion(int projectId, int version) {
    auto conn = db_.acquire();

    std::string pidStr = std::to_string(projectId);
    std::string verStr = std::to_string(version);
    const char* paramValues[2] = {pidStr.c_str(), verStr.c_str()};

    PGresult* res = PQexecParams(conn.get(),
        "SELECT id, project_id, version, name, description, snapshot, created_at "
        "FROM versions WHERE project_id = $1 AND version = $2",
        2, nullptr, paramValues, nullptr, nullptr, 0);

    if (PQresultStatus(res) != PGRES_TUPLES_OK) {
        std::string err = PQerrorMessage(conn.get());
        PQclear(res);
        throw std::runtime_error("Failed to get version: " + err);
    }

    if (PQntuples(res) == 0) {
        PQclear(res);
        return "";
    }

    std::string result = versionFromRow(res, 0);
    PQclear(res);
    return result;
}

} // namespace huayan
