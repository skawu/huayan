#include "ApiRouter.h"
#include "JsonUtils.h"

#include <httplib.h>
#include <spdlog/spdlog.h>
#include <regex>
#include <sstream>

namespace huayan {

ApiRouter::ApiRouter(Database& db, ProjectService& projects,
                     VersionService& versions)
    : db_(db), projects_(projects), versions_(versions) {}

void ApiRouter::setupRoutes(httplib::Server& server) {
    // CORS — origin configurable via CORS_ORIGIN env var.
    // Defaults to localhost origins for development; set to specific origin in production.
    const std::string corsOrigin = []() {
        const char* env = std::getenv("CORS_ORIGIN");
        return env ? std::string(env) : std::string("http://localhost:*");
    }();

    auto setCors = [&corsOrigin](httplib::Response& res) {
        res.set_header("Access-Control-Allow-Origin", corsOrigin);
        res.set_header("Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS");
        res.set_header("Access-Control-Allow-Headers", "Content-Type, Authorization");
    };

    // CORS preflight
    server.Options("/api/projects", [setCors](const httplib::Request&, httplib::Response& res) {
        setCors(res);
        res.status = 204;
    });

    server.Options(R"(/api/projects/(\d+))",
        [setCors](const httplib::Request&, httplib::Response& res) {
            setCors(res);
            res.status = 204;
        });

    server.Options(R"(/api/projects/(\d+)/versions)",
        [setCors](const httplib::Request&, httplib::Response& res) {
            setCors(res);
            res.status = 204;
        });

    server.Options(R"(/api/projects/(\d+)/versions/(\d+))",
        [setCors](const httplib::Request&, httplib::Response& res) {
            setCors(res);
            res.status = 204;
        });

    // Project CRUD
    server.Post("/api/projects", [this](const httplib::Request& req, httplib::Response& res) {
        handleCreateProject(req, res);
    });

    server.Get("/api/projects", [this](const httplib::Request& req, httplib::Response& res) {
        handleListProjects(req, res);
    });

    server.Get(R"(/api/projects/(\d+))",
        [this](const httplib::Request& req, httplib::Response& res) {
            handleGetProject(req, res);
        });

    server.Put(R"(/api/projects/(\d+))",
        [this](const httplib::Request& req, httplib::Response& res) {
            handleUpdateProject(req, res);
        });

    server.Delete(R"(/api/projects/(\d+))",
        [this](const httplib::Request& req, httplib::Response& res) {
            handleDeleteProject(req, res);
        });

    // Version history
    server.Get(R"(/api/projects/(\d+)/versions)",
        [this](const httplib::Request& req, httplib::Response& res) {
            handleListVersions(req, res);
        });

    server.Get(R"(/api/projects/(\d+)/versions/(\d+))",
        [this](const httplib::Request& req, httplib::Response& res) {
            handleGetVersion(req, res);
        });

    // Health check
    server.Get("/health", [this](const httplib::Request& req, httplib::Response& res) {
        handleHealth(req, res);
    });

    auto log = spdlog::get("project-mgmt");
    if (log) log->info("Routes registered.");
}

// ── Route handlers ─────────────────────────────────────────────

void ApiRouter::handleHealth(const httplib::Request&, httplib::Response& res) {
    auto log = spdlog::get("project-mgmt");
    bool pgOk = db_.ping();
    if (log) log->info("Health check: postgres={}", pgOk);

    std::string status = pgOk ? "ok" : "degraded";
    int httpStatus = pgOk ? 200 : 503;
    std::string body = R"({"status":")" + status + R"(","version":"0.8.0.0",)"
                       R"("service":"huayan-project-mgmt",)"
                       R"("dependencies":{"postgres":)" + (pgOk ? "true" : "false") + "}}";
    res.status = httpStatus;
    const char* corsOrigin = std::getenv("CORS_ORIGIN");
    res.set_header("Access-Control-Allow-Origin",
                   corsOrigin ? corsOrigin : "http://localhost:*");
    res.set_content(body, "application/json");
}

void ApiRouter::handleCreateProject(const httplib::Request& req,
                                    httplib::Response& res) {
    try {
        std::string name = json::extractString(req.body, "name");
        if (name.empty()) {
            sendError(res, 400, "Missing required field: 'name'");
            return;
        }
        std::string description = json::extractString(req.body, "description");

        std::string json = projects_.createProject(name, description);
        sendJson(res, 201, json);
    } catch (const std::exception& e) {
        auto log = spdlog::get("project-mgmt");
        if (log) log->error("createProject error: {}", e.what());
        sendError(res, 500, "Internal server error");
    }
}

void ApiRouter::handleListProjects(const httplib::Request& req,
                                   httplib::Response& res) {
    try {
        std::string json = projects_.listProjects();
        sendJson(res, 200, json);
    } catch (const std::exception& e) {
        auto log = spdlog::get("project-mgmt");
        if (log) log->error("listProjects error: {}", e.what());
        sendError(res, 500, "Internal server error");
    }
}

void ApiRouter::handleGetProject(const httplib::Request& req,
                                 httplib::Response& res) {
    try {
        int id = extractId(req);
        if (id <= 0) {
            sendError(res, 400, "Invalid project ID");
            return;
        }

        std::string json = projects_.getProject(id);
        if (json.empty()) {
            sendError(res, 404, "Project not found");
            return;
        }

        sendJson(res, 200, json);
    } catch (const std::exception& e) {
        auto log = spdlog::get("project-mgmt");
        if (log) log->error("getProject error: {}", e.what());
        sendError(res, 500, "Internal server error");
    }
}

void ApiRouter::handleUpdateProject(const httplib::Request& req,
                                    httplib::Response& res) {
    try {
        int id = extractId(req);
        if (id <= 0) {
            sendError(res, 400, "Invalid project ID");
            return;
        }

        std::string name = json::extractString(req.body, "name");
        if (name.empty()) {
            sendError(res, 400, "Missing required field: 'name'");
            return;
        }
        std::string description = json::extractString(req.body, "description");

        std::string json = projects_.updateProject(id, name, description);
        if (json.empty()) {
            sendError(res, 404, "Project not found");
            return;
        }

        sendJson(res, 200, json);
    } catch (const std::exception& e) {
        auto log = spdlog::get("project-mgmt");
        if (log) log->error("updateProject error: {}", e.what());
        sendError(res, 500, "Internal server error");
    }
}

void ApiRouter::handleDeleteProject(const httplib::Request& req,
                                    httplib::Response& res) {
    try {
        int id = extractId(req);
        if (id <= 0) {
            sendError(res, 400, "Invalid project ID");
            return;
        }

        bool deleted = projects_.deleteProject(id);
        if (!deleted) {
            sendError(res, 404, "Project not found");
            return;
        }

        sendJson(res, 200, R"({"deleted":true})");
    } catch (const std::exception& e) {
        auto log = spdlog::get("project-mgmt");
        if (log) log->error("deleteProject error: {}", e.what());
        sendError(res, 500, "Internal server error");
    }
}

void ApiRouter::handleListVersions(const httplib::Request& req,
                                    httplib::Response& res) {
    try {
        int id = extractId(req);
        if (id <= 0) {
            sendError(res, 400, "Invalid project ID");
            return;
        }

        std::string json = versions_.listVersions(id);
        sendJson(res, 200, json);
    } catch (const std::exception& e) {
        auto log = spdlog::get("project-mgmt");
        if (log) log->error("listVersions error: {}", e.what());
        sendError(res, 500, "Internal server error");
    }
}

void ApiRouter::handleGetVersion(const httplib::Request& req,
                                 httplib::Response& res) {
    try {
        int id = extractId(req);
        if (id <= 0) {
            sendError(res, 400, "Invalid project ID");
            return;
        }

        int version = extractVersion(req);
        if (version <= 0) {
            sendError(res, 400, "Invalid version number");
            return;
        }

        std::string json = versions_.getVersion(id, version);
        if (json.empty()) {
            sendError(res, 404, "Version not found");
            return;
        }

        sendJson(res, 200, json);
    } catch (const std::exception& e) {
        auto log = spdlog::get("project-mgmt");
        if (log) log->error("getVersion error: {}", e.what());
        sendError(res, 500, "Internal server error");
    }
}

// ── Helpers ────────────────────────────────────────────────────

int ApiRouter::extractId(const httplib::Request& req) {
    if (req.matches.size() >= 2) {
        return std::atoi(req.matches[1].str().c_str());
    }
    return -1;
}

int ApiRouter::extractVersion(const httplib::Request& req) {
    if (req.matches.size() >= 3) {
        return std::atoi(req.matches[2].str().c_str());
    }
    return -1;
}

void ApiRouter::sendJson(httplib::Response& res, int status,
                         const std::string& body) {
    res.status = status;
    const char* corsOrigin = std::getenv("CORS_ORIGIN");
    res.set_header("Access-Control-Allow-Origin",
                   corsOrigin ? corsOrigin : "http://localhost:*");
    res.set_content(body, "application/json");
}

void ApiRouter::sendError(httplib::Response& res, int status,
                          const std::string& message) {
    json::Object obj;
    obj.addStr("error", message);
    sendJson(res, status, obj.str());
}

} // namespace huayan
