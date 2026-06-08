#ifndef HUAYAN_API_ROUTER_H
#define HUAYAN_API_ROUTER_H

#include <string>

#include "Database.h"
#include "ProjectService.h"
#include "VersionService.h"

// Forward declare httplib namespaces
namespace httplib {
class Server;
class Request;
class Response;
} // namespace httplib

namespace huayan {

class ApiRouter {
public:
    ApiRouter(Database& db, ProjectService& projects, VersionService& versions);

    void setupRoutes(httplib::Server& server);

private:
    Database& db_;
    ProjectService& projects_;
    VersionService& versions_;

    // ── Health ──────────────────────────────────────────────────
    void handleHealth(const httplib::Request& req, httplib::Response& res);

    // Route handlers
    void handleCreateProject(const httplib::Request& req, httplib::Response& res);
    void handleListProjects(const httplib::Request& req, httplib::Response& res);
    void handleGetProject(const httplib::Request& req, httplib::Response& res);
    void handleUpdateProject(const httplib::Request& req, httplib::Response& res);
    void handleDeleteProject(const httplib::Request& req, httplib::Response& res);
    void handleListVersions(const httplib::Request& req, httplib::Response& res);
    void handleGetVersion(const httplib::Request& req, httplib::Response& res);

    // Helpers
    int extractId(const httplib::Request& req);
    int extractVersion(const httplib::Request& req);

    // JSON helpers
    void sendJson(httplib::Response& res, int status, const std::string& body);
    void sendError(httplib::Response& res, int status, const std::string& message);
};

} // namespace huayan

#endif // HUAYAN_API_ROUTER_H
