#include "ProjectService.h"
#include "JsonUtils.h"

#include <libpq-fe.h>
#include <cstring>
#include <iostream>
#include <sstream>

namespace huayan {

ProjectService::ProjectService(Database& db) : db_(db) {}

std::string ProjectService::projectFromRow(PGresult* res, int row) {
    json::Object obj;
    obj.addNum("id", std::atoi(PQgetvalue(res, row, 0)));
    obj.addStr("name", PQgetvalue(res, row, 1));
    obj.addStr("description", PQgetvalue(res, row, 2));
    obj.addStr("created_at", PQgetvalue(res, row, 3));
    obj.addStr("updated_at", PQgetvalue(res, row, 4));
    return obj.str();
}

std::string ProjectService::createProject(const std::string& name,
                                           const std::string& description) {
    auto conn = db_.acquire();

    const char* paramValues[2] = {name.c_str(), description.c_str()};
    PGresult* res = PQexecParams(conn.get(),
        "INSERT INTO projects (name, description) VALUES ($1, $2) "
        "RETURNING id, name, description, created_at, updated_at",
        2, nullptr, paramValues, nullptr, nullptr, 0);

    if (PQresultStatus(res) != PGRES_TUPLES_OK) {
        std::string err = PQerrorMessage(conn.get());
        PQclear(res);
        throw std::runtime_error("Failed to create project: " + err);
    }

    std::string result = projectFromRow(res, 0);
    PQclear(res);
    return result;
}

std::string ProjectService::listProjects() {
    auto conn = db_.acquire();

    PGresult* res = PQexec(conn.get(),
        "SELECT id, name, description, created_at, updated_at "
        "FROM projects ORDER BY id");

    if (PQresultStatus(res) != PGRES_TUPLES_OK) {
        std::string err = PQerrorMessage(conn.get());
        PQclear(res);
        throw std::runtime_error("Failed to list projects: " + err);
    }

    json::Array arr;
    int ntuples = PQntuples(res);
    for (int i = 0; i < ntuples; ++i) {
        arr.add(projectFromRow(res, i));
    }

    PQclear(res);
    return arr.str();
}

std::string ProjectService::getProject(int id) {
    auto conn = db_.acquire();

    std::string idStr = std::to_string(id);
    const char* paramValues[1] = {idStr.c_str()};

    PGresult* res = PQexecParams(conn.get(),
        "SELECT id, name, description, created_at, updated_at "
        "FROM projects WHERE id = $1",
        1, nullptr, paramValues, nullptr, nullptr, 0);

    if (PQresultStatus(res) != PGRES_TUPLES_OK) {
        std::string err = PQerrorMessage(conn.get());
        PQclear(res);
        throw std::runtime_error("Failed to get project: " + err);
    }

    if (PQntuples(res) == 0) {
        PQclear(res);
        return ""; // not found
    }

    std::string result = projectFromRow(res, 0);
    PQclear(res);
    return result;
}

std::string ProjectService::updateProject(int id,
                                          const std::string& name,
                                          const std::string& description) {
    auto conn = db_.acquire();

    // Get current project data for snapshot
    std::string idStr = std::to_string(id);
    const char* getIdParams[1] = {idStr.c_str()};

    PGresult* oldRes = PQexecParams(conn.get(),
        "SELECT id, name, description, created_at, updated_at "
        "FROM projects WHERE id = $1",
        1, nullptr, getIdParams, nullptr, nullptr, 0);

    if (PQresultStatus(oldRes) != PGRES_TUPLES_OK) {
        std::string err = PQerrorMessage(conn.get());
        PQclear(oldRes);
        throw std::runtime_error("Failed to fetch project for update: " + err);
    }

    if (PQntuples(oldRes) == 0) {
        PQclear(oldRes);
        return ""; // not found
    }

    // Build snapshot from old values
    std::string oldJson = projectFromRow(oldRes, 0);
    std::string oldName = PQgetvalue(oldRes, 0, 1);
    std::string oldDesc = PQgetvalue(oldRes, 0, 2);
    int oldVersion = 0;
    PQclear(oldRes);

    // Get current version number
    PGresult* verRes = PQexecParams(conn.get(),
        "SELECT COALESCE(MAX(version), 0) FROM versions WHERE project_id = $1",
        1, nullptr, getIdParams, nullptr, nullptr, 0);

    if (PQresultStatus(verRes) == PGRES_TUPLES_OK) {
        oldVersion = std::atoi(PQgetvalue(verRes, 0, 0));
    }
    PQclear(verRes);

    int newVersion = oldVersion + 1;

    // Insert version snapshot (before update)
    const char* insVerParams[5] = {
        idStr.c_str(),
        std::to_string(newVersion).c_str(),
        oldName.c_str(),
        oldDesc.c_str(),
        oldJson.c_str()
    };

    PGresult* insRes = PQexecParams(conn.get(),
        "INSERT INTO versions (project_id, version, name, description, snapshot) "
        "VALUES ($1, $2, $3, $4, $5::jsonb)",
        5, nullptr, insVerParams, nullptr, nullptr, 0);

    if (PQresultStatus(insRes) != PGRES_COMMAND_OK) {
        std::string err = PQerrorMessage(conn.get());
        PQclear(insRes);
        throw std::runtime_error("Failed to create version: " + err);
    }
    PQclear(insRes);

    // Update project
    const char* updParams[3] = {name.c_str(), description.c_str(), idStr.c_str()};
    PGresult* updRes = PQexecParams(conn.get(),
        "UPDATE projects SET name = $1, description = $2, updated_at = NOW() "
        "WHERE id = $3 "
        "RETURNING id, name, description, created_at, updated_at",
        3, nullptr, updParams, nullptr, nullptr, 0);

    if (PQresultStatus(updRes) != PGRES_TUPLES_OK) {
        std::string err = PQerrorMessage(conn.get());
        PQclear(updRes);
        throw std::runtime_error("Failed to update project: " + err);
    }

    std::string result = projectFromRow(updRes, 0);
    PQclear(updRes);
    return result;
}

bool ProjectService::deleteProject(int id) {
    auto conn = db_.acquire();

    std::string idStr = std::to_string(id);
    const char* paramValues[1] = {idStr.c_str()};

    PGresult* res = PQexecParams(conn.get(),
        "DELETE FROM projects WHERE id = $1",
        1, nullptr, paramValues, nullptr, nullptr, 0);

    if (PQresultStatus(res) != PGRES_COMMAND_OK) {
        std::string err = PQerrorMessage(conn.get());
        PQclear(res);
        throw std::runtime_error("Failed to delete project: " + err);
    }

    int deleted = std::atoi(PQcmdTuples(res));
    PQclear(res);
    return deleted > 0;
}

} // namespace huayan
